// Compteur d'exoplanètes : écran Elecrow CrowPanel Advance 7" (ESP32-S3).
//
// Page 1 : accueil (météo de la nuit, compteur, Lune, chiffre du jour, heure, prochain lancement)
// Page 2 : compteur seul, avec l'alerte « nouvelle exoplanète »
// Page 3 : météo heure par heure, jour et nuit
// On passe d'une page à l'autre en balayant l'écran. La roue dentée de l'accueil ouvre
// les réglages (luminosité, mode nuit, alerte, affichage, Wi-Fi et ville). Un appui de
// 5 secondes permet aussi de changer de Wi-Fi ou de ville.
// Sur l'accueil, chaque case ouvre une fiche détaillée : aurores, humains dans l'espace,
// dernières exoplanètes, Lune, chiffre du jour, lancements.

#include <Arduino.h>
#include <memory>
#include <Preferences.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <WiFi.h>
#include <WiFiManager.h>
#include <Wire.h>

#include "astro.h"
#include "board_pins.h"
#include "config.h"
#include "ecran.h"
#include "fiches.h"
#include "maj.h"
#include "miniatures.h"
#include "pages.h"
#include "panel_mcu.h"
#include "polices.h"
#include "reseau.h"
#include "tactile.h"

namespace {

Preferences prefs;
DonneesCompteur donnees;
Meteo meteo;
Reglages reglages;
EtatEcran etat;
PrefsUtilisateur pu;
int affichageAuDemarrage = 0;
int imageAnim = 0;
// Saisie de la ville au clavier
bool saisieVille = false;
std::string saisie, infoSaisie;
uint32_t couleurInfo = coul::GRIS;
time_t derniereSeconde = 0;
uint32_t tAnim = 0;
uint32_t tPage = 0;  // dernier changement d'écran (défilement)
uint32_t tReveil = 0;           // écran rallumé un instant la nuit (luminosité 0)
bool reveilActif = false;

uint32_t tInteraction = 0, tAlerte = 0, tClignote = 0, tWifi = 0;
// Échanges avec la tâche réseau, qui télécharge sur le cœur 0 sans jamais bloquer l'écran ni le tactile
DonneesCompteur donneesRecues;
Meteo meteoRecue;
volatile bool nouvellesDonnees = false, nouvelleMeteo = false, nouvelleMiniature = false, relancerMeteo = false;
bool aRedessiner = true, alerteEnAttente = false, menuReinit = false;
int dernierTotalVu = VALEUR_ABSENTE;
int derniereMinute = -1, derniereLuminosite = -1;
std::string versionEchouee;
uint32_t tVersionEchouee = 0;

// Geste en cours
bool doigtPose = false;
bool balayageFait = false;  // changement d'écran déjà fait pendant ce geste
int16_t xDepart = 0, yDepart = 0, xDernier = 0, yDernier = 0;
uint32_t tDepart = 0;

// Coordonnées tactiles dans le repère de l'image (inversées si l'écran est retourné).
int16_t toucheX() { return pu.rotation ? 799 - tactileX() : tactileX(); }
int16_t toucheY() { return pu.rotation ? 479 - tactileY() : tactileY(); }

bool heureCalme(time_t maintenant) {
    if (pu.nuitDebut == pu.nuitFin) return false;
    const int h = heureLocale(maintenant, meteo.decalageUtc).tm_hour;
    return pu.nuitDebut < pu.nuitFin ? (h >= pu.nuitDebut && h < pu.nuitFin) : (h >= pu.nuitDebut || h < pu.nuitFin);
}

std::string fmtDuree(uint32_t ms) {
    const uint32_t min = ms / 60000;
    if (min < 1) return "à l'instant";
    if (min < 60) return "il y a " + std::to_string(min) + " min";
    return "il y a " + std::to_string(min / 60) + " h " + std::to_string(min % 60);
}

void dessinerReglages() {
    std::string infos1 = std::string("Version " FW_VERSION " · carte ") +
                         (CROWPANEL_ADVANCE_REV >= 130 ? "V1.3 à V1.5" : "V1.2") + " · Wi-Fi « " +
                         std::string(WiFi.SSID().c_str()) + " » · " + reglages.ville;
    std::string infos2 = donnees.recuLe > 0 ? "Données reçues " + fmtDuree(1000UL * (time(nullptr) - donnees.recuLe)) +
                                          " · mises à jour automatiques du programme activées"
                                    : std::string("Données pas encore reçues");
    char nom[40];
    snprintf(nom, sizeof nom, "n°%d · %s", pu.affichage + 1, nomReglageAffichage(pu.affichage));
    ecranReglages(canevas, pu, nom, pu.affichage != affichageAuDemarrage, infos1, infos2);
}

void dessiner() {
    const time_t maintenant = time(nullptr);
    xSemaphoreTake(verrouDonnees, portMAX_DELAY);  // miniatures YouTube : pas d'échange pendant le dessin
    if (menuReinit) ecranReinitialisation(canevas);
    else if (saisieVille) ecranSaisieVille(canevas, saisie, infoSaisie, couleurInfo);
    else if (etat.reglages) dessinerReglages();
    else if (etat.vue == 1) ficheLune(canevas, meteo, maintenant);
    else if (etat.vue == 8) ficheLuneSchema(canevas, meteo, maintenant);
    else if (etat.vue == 2) ficheLancements(canevas, donnees, meteo, maintenant);
    else if (etat.vue == 3) ficheAurores(canevas, donnees, meteo, maintenant, imageAnim);
    else if (etat.vue == 4) ficheAstronautes(canevas, donnees);
    else if (etat.vue == 5) ficheExoplanetes(canevas, donnees);
    else if (etat.vue == 6) ficheChiffre(canevas, donnees);
    else if (etat.vue == 7) ficheYoutube(canevas, donnees);
    else if (etat.page == 0) pageAccueil(canevas, donnees, meteo, reglages, maintenant, etat);
    else if (etat.page == 1) pageCompteur(canevas, donnees, meteo, maintenant, etat);
    else if (etat.page == 3) schemaLune(canevas, meteo, maintenant, true);
    else if (etat.page == 4) pageEvenements(canevas, donnees, meteo, maintenant);
    else pageMeteo(canevas, meteo, reglages, maintenant);
    xSemaphoreGive(verrouDonnees);
    afficher();
    aRedessiner = false;
}

void message(const std::string& titre, const std::vector<std::string>& lignes, uint32_t couleur = coul::CYAN) {
    ecranMessage(canevas, titre, lignes, couleur);
    afficher();
}

void demarrerAlerte() {
    etat.alerte = true;
    etat.vue = 0;
    etat.page = 1;
    etat.clignote = true;
    tAlerte = tClignote = millis();
    alerteEnAttente = false;
    aRedessiner = true;
}

// Écran affiché au repos : l'écran fixe choisi dans les réglages, sinon celui du défilement en cours.
int pageRepos() { return pu.ecran > 0 ? pu.ecran - 1 : etat.page; }

void finirAlerte() {
    etat.alerte = false;
    etat.page = pu.ecran > 0 ? pu.ecran - 1 : 0;
    tPage = millis();
    aRedessiner = true;
}

void reglerLuminosite() {
    int l = heureCalme(time(nullptr)) ? pu.lumNuit : pu.lumJour;
    if (reveilActif) l = std::max(l, 30);
    if (l != derniereLuminosite) {
        panel_mcu::backlightLevel(static_cast<uint8_t>(l));
        derniereLuminosite = l;
    }
}

void chargerPrefs() {
    pu.lumJour = prefs.getInt("lum_jour", LUMINOSITE_JOUR);
    pu.lumNuit = prefs.getInt("lum_nuit", LUMINOSITE_NUIT);
    pu.nuitDebut = prefs.getInt("nuit_deb", HEURE_DEBUT_NUIT);
    pu.nuitFin = prefs.getInt("nuit_fin", HEURE_FIN_NUIT);
    pu.alerte = prefs.getBool("alerte", true);
    pu.logo = prefs.getBool("logo", true);
    pu.rotation = prefs.getBool("rotation", false);
    pu.ecran = std::min(NB_PAGES, std::max(0, static_cast<int>(prefs.getInt("ecran", 0))));
    etat.page = pu.ecran > 0 ? pu.ecran - 1 : 0;
    etat.logo = pu.logo;
    pu.affichage = prefs.getInt("affichage4", 0) % nombreReglagesAffichage();
    affichageAuDemarrage = pu.affichage;
}

void ouvrirReglages() {
    etat.reglages = true;
    aRedessiner = true;
}

void fermerReglages() {
    etat.reglages = false;
    if (pu.ecran > 0) etat.page = pu.ecran - 1;  // écran fixe choisi : on y va directement
    tPage = millis();
    derniereLuminosite = -1;
    reglerLuminosite();
    aRedessiner = true;
    if (pu.affichage != affichageAuDemarrage) {
        message("Nouveau réglage d'affichage", {"Redémarrage pour l'appliquer."}, coul::ORANGE);
        delay(1200);
        ESP.restart();
    }
}

// Enlève le dernier caractère UTF-8 de la saisie.
void effacerCaractere(std::string& s) {
    while (!s.empty()) {
        const unsigned char ch = s.back();
        s.pop_back();
        if ((ch & 0xC0) != 0x80) break;  // début de caractère atteint
    }
}

// Applique un appui sur le clavier de saisie de la ville.
void toucherClavier(int x, int y) {
    const char k = toucheClavier(x, y);
    if (!k) return;
    aRedessiner = true;
    if (k == 27) {  // Annuler
        saisieVille = false;
        ouvrirReglages();
        return;
    }
    if (k == '\b') {
        effacerCaractere(saisie);
        return;
    }
    if (k == '\n') {
        std::string v = saisie;
        while (!v.empty() && v.back() == ' ') v.pop_back();
        if (v.empty()) {
            infoSaisie = "Tape d'abord le nom de ta ville.";
            couleurInfo = coul::ORANGE;
            return;
        }
        message("Recherche de la ville…", {"« " + v + " »"});
        Reglages essai = reglages;
        String trouve;
        if (geocoder(String(v.c_str()), essai, trouve)) {
            prefs.putString("ville", v.c_str());
            prefs.putDouble("lat", essai.lat);
            prefs.putDouble("lon", essai.lon);
            prefs.putString("nom", trouve);
            xSemaphoreTake(verrouDonnees, portMAX_DELAY);  // la tâche réseau lit ces réglages
            reglages.lat = essai.lat;
            reglages.lon = essai.lon;
            reglages.ville = trouve.c_str();
            xSemaphoreGive(verrouDonnees);
            relancerMeteo = true;  // nouvelle météo dès que possible
            saisieVille = false;
            message("Ville enregistrée", {std::string("Météo et ciel pour ") + trouve.c_str() + "."}, coul::VERT);
            delay(1500);
            ouvrirReglages();
        } else {
            infoSaisie = "« " + v + " » introuvable. Vérifie l'orthographe, ou essaie une ville voisine.";
            couleurInfo = coul::ORANGE;
        }
        return;
    }
    if (saisie.size() >= 40) return;
    // Majuscule en début de mot, minuscules ensuite (« Saint-Martin-d'Hères »)
    const bool debutMot = saisie.empty() || saisie.back() == ' ' || saisie.back() == '-' || saisie.back() == '\'';
    if (k >= 1 && k <= 4) saisie += accentClavier(k, !debutMot);
    else if (k == ' ' && (saisie.empty() || saisie.back() == ' ')) return;  // pas d'espace au début ni double
    else saisie += debutMot || !isalpha(static_cast<unsigned char>(k)) ? k : static_cast<char>(tolower(k));
}

// Applique un appui sur la page Réglages.
void toucherReglages(int x, int y) {
    const int z = zoneReglages(x, y);
    if (z == Z_AUCUNE) return;
    if (z == Z_RETOUR) { fermerReglages(); return; }
    if (z == Z_WIFI) { etat.reglages = false; menuReinit = true; aRedessiner = true; return; }
    if (z == Z_VILLE) {
        etat.reglages = false;
        saisieVille = true;
        saisie.clear();
        infoSaisie = "Ville actuelle : " + reglages.ville + ". Tape le nom de la nouvelle, puis Valider.";
        couleurInfo = coul::GRIS;
        aRedessiner = true;
        return;
    }
    if (z == Z_ROTATION) {
        pu.rotation = !pu.rotation;
        prefs.putBool("rotation", pu.rotation);
        reglerRotation(pu.rotation);
        aRedessiner = true;
        return;
    }
    if (z == Z_LOGO) {
        pu.logo = !pu.logo;
        etat.logo = pu.logo;
        prefs.putBool("logo", pu.logo);
        aRedessiner = true;
        return;
    }
    if (z == Z_ALERTE) {
        pu.alerte = !pu.alerte;
        prefs.putBool("alerte", pu.alerte);
        if (!pu.alerte) alerteEnAttente = false;
        aRedessiner = true;
        return;
    }
    const int ligne = z >= Z_PLUS ? z - Z_PLUS : z - Z_MOINS;
    const int sens = z >= Z_PLUS ? 1 : -1;
    switch (ligne) {
        case 0:
            pu.lumJour = std::min(100, std::max(10, pu.lumJour + 10 * sens));
            prefs.putInt("lum_jour", pu.lumJour);
            panel_mcu::backlightLevel(pu.lumJour);  // aperçu immédiat
            derniereLuminosite = pu.lumJour;
            break;
        case 1:
            pu.lumNuit = std::min(100, std::max(0, pu.lumNuit + (pu.lumNuit < 10 || (pu.lumNuit == 10 && sens < 0) ? 5 : 10) * sens));
            prefs.putInt("lum_nuit", pu.lumNuit);
            panel_mcu::backlightLevel(std::max(pu.lumNuit, 5));  // aperçu (jamais tout noir ici)
            derniereLuminosite = -1;
            break;
        case 2:
            pu.nuitDebut = (pu.nuitDebut + sens + 24) % 24;
            prefs.putInt("nuit_deb", pu.nuitDebut);
            break;
        case 3:
            pu.nuitFin = (pu.nuitFin + sens + 24) % 24;
            prefs.putInt("nuit_fin", pu.nuitFin);
            break;
        case 5:
            pu.affichage = (pu.affichage + sens + nombreReglagesAffichage()) % nombreReglagesAffichage();
            prefs.putInt("affichage4", pu.affichage);
            break;
        case 8:
            pu.ecran = (pu.ecran + sens + NB_PAGES + 1) % (NB_PAGES + 1);
            prefs.putInt("ecran", pu.ecran);
            break;
    }
    aRedessiner = true;
}

// ------------------------------------------------------------------ Wi-Fi et ville

// Le réseau et son mot de passe sont rangés dans la mémoire de l'écran (Preferences),
// pour se reconnecter seul après une coupure de courant. Ils ne quittent jamais l'écran.
bool connecterReseauConnu(const String& ssid, const String& mdp, uint32_t delaiMs) {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), mdp.c_str());
    const uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < delaiMs) delay(250);
    return WiFi.status() == WL_CONNECTED;
}

void configurerWifi() {
    const String ssidConnu = prefs.getString("wifi_ssid", "");
    const String mdpConnu = prefs.getString("wifi_mdp", "");

    // 1. Réseau déjà connu : on insiste environ 2 minutes, le temps qu'une box
    //    redémarre après une coupure de courant.
    if (!ssidConnu.isEmpty()) {
        const int ESSAIS = 6;
        for (int essai = 1; essai <= ESSAIS; ++essai) {
            std::string ligne2 = essai == 1 ? "Patiente quelques secondes."
                                            : "Nouvel essai " + std::to_string(essai) + "/" + std::to_string(ESSAIS) + "…";
            message("Connexion au Wi-Fi…", {std::string("Réseau « ") + ssidConnu.c_str() + " »", ligne2});
            if (connecterReseauConnu(ssidConnu, mdpConnu, 20000)) return;
            WiFi.disconnect(true);
            delay(1000);
        }
    }

    // 2. Premier démarrage, ou réseau introuvable : page de configuration.
    WiFi.mode(WIFI_STA);
    WiFiManager wm;
    String villeActuelle = prefs.getString("ville", "");
    WiFiManagerParameter champVille("ville", "Ta ville (pour la météo)", villeActuelle.c_str(), 60,
                                    "placeholder=\"ex. Lyon\"");
    wm.addParameter(&champVille);
    wm.setTitle("Compteur d'exoplanètes");
    wm.setClass("invert");
    std::vector<const char*> menu = {"wifi", "exit"};
    wm.setMenu(menu);
    // Réseau déjà connu mais absent (box en panne, coupure) : la page reste ouverte
    // 5 minutes, puis l'écran redémarre et réessaie le réseau connu.
    wm.setConfigPortalTimeout(ssidConnu.isEmpty() ? 0 : 300);
    wm.setConnectTimeout(20);
    wm.setAPCallback([](WiFiManager*) {
        ecranConfiguration(canevas, NOM_WIFI_CONFIG);
        afficher();
    });

    message("Connexion au Wi-Fi…", {"Patiente quelques secondes."});
    if (!wm.autoConnect(NOM_WIFI_CONFIG)) ESP.restart();

    // Mémoriser le réseau qui vient de fonctionner.
    const String ssid = WiFi.SSID();
    const String mdp = WiFi.psk();
    if (!ssid.isEmpty() && (ssid != ssidConnu || mdp != mdpConnu)) {
        prefs.putString("wifi_ssid", ssid);
        prefs.putString("wifi_mdp", mdp);
    }

    String villeSaisie = champVille.getValue();
    villeSaisie.trim();
    if (villeSaisie.length() > 0 && villeSaisie != villeActuelle) {
        prefs.putString("ville", villeSaisie);
        prefs.remove("lat");  // à géolocaliser à nouveau
    }
}

void localiserVille() {
    String ville = prefs.getString("ville", "");
    if (ville.isEmpty()) {
        reglages.ville = "Ville non définie";
        return;
    }
    reglages.ville = prefs.getString("nom", ville).c_str();
    if (prefs.isKey("lat")) {
        reglages.lat = prefs.getDouble("lat", reglages.lat);
        reglages.lon = prefs.getDouble("lon", reglages.lon);
        return;
    }
    String trouve;
    if (geocoder(ville, reglages, trouve)) {
        prefs.putDouble("lat", reglages.lat);
        prefs.putDouble("lon", reglages.lon);
        prefs.putString("nom", trouve);
        reglages.ville = trouve.c_str();
    } else {
        message("Ville introuvable", {"Je n'ai pas trouvé « " + std::string(ville.c_str()) + " ».",
                                      "Corrige-la dans Réglages, « Changer de ville ». En attendant, la météo reste indisponible."},
                coul::ORANGE);
        meteo.ok = false;
        reglages.ville = ville.c_str();
        reglages.lat = NAN;
        delay(8000);
    }
}

// ------------------------------------------------------------------ données

// Tâche réseau : tous les téléchargements, en parallèle de l'affichage. Les résultats sont déposés
// dans donneesRecues / meteoRecue, puis repris par la boucle principale (recevoir()).
void tacheReseau(void*) {
    uint32_t tD = 0, tM = 0, tA = 0, tMin = 0;
    bool premD = true, premM = true, premA = true, okD = false, okM = false, okA = false;
    std::unique_ptr<DonneesCompteur> derniere(new DonneesCompteur());
    std::unique_ptr<Meteo> mt(new Meteo());
    xSemaphoreTake(verrouDonnees, portMAX_DELAY);
    *mt = meteo;
    xSemaphoreGive(verrouDonnees);
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(250));
        if (WiFi.status() != WL_CONNECTED) continue;
        const uint32_t t = millis();
        if (relancerMeteo) {
            relancerMeteo = false;
            premM = premA = true;
        }
        if (premD || t - tD > (okD ? INTERVALLE_DONNEES : NOUVEL_ESSAI)) {
            premD = false;
            tD = t;
            std::unique_ptr<DonneesCompteur> n(new DonneesCompteur());
            if (lireDonneesCompteur(*n)) {
                okD = true;
                xSemaphoreTake(verrouDonnees, portMAX_DELAY);
                donneesRecues = *n;
                nouvellesDonnees = true;
                xSemaphoreGive(verrouDonnees);
                derniere = std::move(n);
            }
        }
        // Miniatures YouTube : une à la fois
        if (okD && t - tMin > 2000) {
            tMin = t;
            if (majUneMiniature(*derniere)) nouvelleMiniature = true;
        }
        xSemaphoreTake(verrouDonnees, portMAX_DELAY);
        const Reglages r = reglages;
        xSemaphoreGive(verrouDonnees);
        if (std::isnan(r.lat)) continue;
        bool change = false;
        if (premM || t - tM > (okM ? INTERVALLE_METEO : NOUVEL_ESSAI)) {
            premM = false;
            tM = t;
            if (lireMeteo(r, *mt)) okM = change = true;
        }
        if (premA || t - tA > (okA ? INTERVALLE_ASTRO : NOUVEL_ESSAI)) {
            premA = false;
            tA = t;
            if (lireAstro(r, *mt)) okA = change = true;
        }
        if (change) {
            xSemaphoreTake(verrouDonnees, portMAX_DELAY);
            meteoRecue = *mt;
            nouvelleMeteo = true;
            xSemaphoreGive(verrouDonnees);
        }
    }
}

// Reprend ce que la tâche réseau a reçu, puis alerte et mise à jour du programme si besoin.
void recevoir() {
    if (!nouvellesDonnees && !nouvelleMeteo && !nouvelleMiniature) return;
    xSemaphoreTake(verrouDonnees, portMAX_DELAY);
    const bool d = nouvellesDonnees, me = nouvelleMeteo, mi = nouvelleMiniature;
    if (d) donnees = donneesRecues;
    if (me) meteo = meteoRecue;
    nouvellesDonnees = nouvelleMeteo = nouvelleMiniature = false;
    xSemaphoreGive(verrouDonnees);
    if (me) {
        prefs.putInt("decalage", meteo.decalageUtc);
        aRedessiner = true;
    }
    if (mi && etat.vue == 7) aRedessiner = true;
    if (!d) return;
    aRedessiner = true;
    const time_t maintenant = time(nullptr);
    if (donnees.total != VALEUR_ABSENTE) {
        if (pu.alerte && dernierTotalVu != VALEUR_ABSENTE && donnees.total > dernierTotalVu) {
            if (heureCalme(maintenant)) alerteEnAttente = true;
            else demarrerAlerte();
        }
        if (donnees.total != dernierTotalVu) {
            dernierTotalVu = donnees.total;
            prefs.putInt("total", dernierTotalVu);
        }
    }
    // Mise à jour du programme (pas pendant une alerte), en évitant de réessayer sans cesse une version qui échoue.
    if (!etat.alerte && !(donnees.firmwareVersion == versionEchouee && millis() - tVersionEchouee < 6UL * 3600 * 1000)) {
        verifierMiseAJour(donnees.firmwareVersion, donnees.firmwareUrl);
        if (versionPlusRecente(donnees.firmwareVersion, FW_VERSION)) {  // toujours là : échec
            versionEchouee = donnees.firmwareVersion;
            tVersionEchouee = millis();
            aRedessiner = true;
        }
    }
}

void taches() {
    const uint32_t t = millis();
    if (WiFi.status() != WL_CONNECTED) {
        if (etat.wifiOk) aRedessiner = true;
        etat.wifiOk = false;
        if (t - tWifi > 30000) {
            tWifi = t;
            WiFi.reconnect();
        }
        return;
    }
    if (!etat.wifiOk) aRedessiner = true;
    etat.wifiOk = true;
    if (!doigtPose) recevoir();
}

// ------------------------------------------------------------------ gestes

void gestes() {
    lireTactile();
    const bool appuye = tactileAppuye();
    const uint32_t t = millis();
    if (appuye) {
        if (!doigtPose) {
            doigtPose = true;
            xDepart = xDernier = toucheX();
            yDepart = yDernier = toucheY();
            tDepart = t;
        } else {
            xDernier = toucheX();
            yDernier = toucheY();
        }
        // Balayage : on change d'écran dès que le doigt a assez glissé, sans attendre qu'il se lève.
        const int bx = xDernier - xDepart, by = yDernier - yDepart;
        const bool eteint = heureCalme(time(nullptr)) && pu.lumNuit == 0 && !reveilActif;
        if (!balayageFait && !eteint && !menuReinit && !etat.reglages && !saisieVille && !etat.alerte && abs(bx) > 90 &&
            abs(bx) > 2 * abs(by)) {
            balayageFait = true;
            tInteraction = t;
            if (etat.vue != 0) etat.vue = 0;
            else {
                etat.page = bx < 0 ? (etat.page + 1) % NB_PAGES : (etat.page + NB_PAGES - 1) % NB_PAGES;
                tPage = t;
            }
            aRedessiner = true;
        }
        // Appui long immobile : menu de réinitialisation.
        if (!menuReinit && t - tDepart > 5000 && abs(xDernier - xDepart) < 30 && abs(yDernier - yDepart) < 30) {
            menuReinit = true;
            aRedessiner = true;
        }
        return;
    }
    if (!doigtPose) return;
    doigtPose = false;
    tInteraction = t;
    if (balayageFait) {  // déjà traité pendant le geste
        balayageFait = false;
        return;
    }
    const int dx = xDernier - xDepart, dy = yDernier - yDepart;

    if (menuReinit) {
        if (t - tDepart > 4000) return;  // relâchement de l'appui long qui a ouvert le menu
        const bool dansY = yDernier >= BOUTON_Y && yDernier <= BOUTON_Y + BOUTON_H;
        if (dansY && xDernier >= BOUTON_OUI_X && xDernier <= BOUTON_OUI_X + BOUTON_L) {
            message("Réinitialisation…", {"L'écran va redémarrer sur la page de configuration."}, coul::ORANGE);
            WiFiManager wm;
            wm.resetSettings();
            prefs.remove("wifi_ssid");
            prefs.remove("wifi_mdp");
            delay(1500);
            ESP.restart();
        } else if (dansY && xDernier >= BOUTON_NON_X && xDernier <= BOUTON_NON_X + BOUTON_L) {
            menuReinit = false;
            aRedessiner = true;
        }
        return;
    }
    const bool appuiCourt = abs(dx) < 25 && abs(dy) < 25 && t - tDepart < 800;
    // La nuit, écran éteint (luminosité 0) : un toucher le rallume une minute.
    if (heureCalme(time(nullptr)) && pu.lumNuit == 0 && !reveilActif) {
        reveilActif = true;
        tReveil = t;
        derniereLuminosite = -1;
        reglerLuminosite();
        return;
    }
    if (reveilActif) tReveil = t;
    if (etat.reglages) {
        if (appuiCourt) toucherReglages(xDernier, yDernier);
        return;
    }
    if (saisieVille) {
        if (appuiCourt) toucherClavier(xDernier, yDernier);
        return;
    }
    if (etat.alerte) {  // un toucher arrête l'alerte
        finirAlerte();
        return;
    }
    if (etat.vue == 2 && appuiCourt && yDernier >= 424) {  // bandeau « humains dans l'espace »
        etat.vue = 4;
        aRedessiner = true;
        return;
    }
    if (etat.vue == 1 && appuiCourt && toucheLuneDetail(xDernier, yDernier)) {  // « pourquoi cette phase ? »
        etat.vue = 8;
        aRedessiner = true;
        return;
    }
    if (etat.vue == 8 && appuiCourt && toucheRetour(xDernier, yDernier)) {  // retour à la fiche Lune
        etat.vue = 1;
        aRedessiner = true;
        return;
    }
    if (etat.vue != 0) {  // fiche ouverte : « Retour » ou un balayage la referme
        if ((appuiCourt && toucheRetour(xDernier, yDernier)) || (abs(dx) > 90 && abs(dx) > abs(dy))) {
            etat.vue = 0;
            aRedessiner = true;
        }
        return;
    }
    if (appuiCourt && etat.page == 0 && toucheEngrenage(xDernier, yDernier)) {
        ouvrirReglages();
        return;
    }
    if (appuiCourt && etat.page == 0) {
        const int f = zoneFicheAccueil(xDernier, yDernier, etat.logo);
        if (f) {
            etat.vue = f;
            imageAnim = 0;
            aRedessiner = true;
            return;
        }
    }
    if (abs(dx) > 90 && abs(dx) > abs(dy)) {
        etat.page = dx < 0 ? (etat.page + 1) % NB_PAGES : (etat.page + NB_PAGES - 1) % NB_PAGES;
        tPage = millis();
        aRedessiner = true;
    }
}

}  // namespace

// ------------------------------------------------------------------ Arduino

void setup() {
    verrouDonnees = xSemaphoreCreateMutex();
    Serial.begin(115200);
    Serial.printf("\nCompteur d'exoplanètes %s (carte %s)\n", FW_VERSION, VERSION_CARTE);
    Wire.begin(board::I2C_SDA, board::I2C_SCL, board::I2C_HZ);
    panel_mcu::begin();
    initPolices();
    prefs.begin("compteur", false);
    chargerPrefs();
    if (!initEcran(pu.affichage)) {
        delay(5000);
        ESP.restart();
    }
    reglerRotation(pu.rotation);
    message("Compteur d'exoplanètes", {"Démarrage… (version " FW_VERSION ")"});
    delay(200);  // laisser l'horloge de l'écran se stabiliser avant d'allumer
    panel_mcu::backlightLevel(pu.lumJour);
    initTactile();

    dernierTotalVu = prefs.getInt("total", VALEUR_ABSENTE);
    meteo.decalageUtc = prefs.getInt("decalage", 3600);

    configurerWifi();
    etat.wifiOk = true;

    configTime(0, 0, "pool.ntp.org", "time.google.com");
    message("Mise à l'heure…", {"Récupération de l'heure sur internet."});
    for (int i = 0; i < 40 && time(nullptr) < 1700000000; ++i) delay(250);

    localiserVille();
    message("Chargement des données…", {"Compteur, chiffre du jour, lancements et météo."});
    tInteraction = millis();
    // Téléchargements sur le cœur 0 : l'écran et le tactile restent réactifs pendant les échanges réseau
    xTaskCreatePinnedToCore(tacheReseau, "reseau", 16384, nullptr, 1, nullptr, 0);
}

void loop() {
    gestes();
    taches();
    const uint32_t t = millis();
    const time_t maintenant = time(nullptr);

    if (etat.alerte) {
        if (t - tClignote > 500) {
            tClignote = t;
            etat.clignote = !etat.clignote;
            aRedessiner = true;
        }
        if (t - tAlerte > DUREE_ALERTE) finirAlerte();
    } else if (alerteEnAttente && !heureCalme(maintenant)) {
        demarrerAlerte();
    } else if ((etat.page != pageRepos() || etat.reglages || etat.vue || saisieVille) && !menuReinit &&
               t - tInteraction > RETOUR_ACCUEIL) {
        saisieVille = false;
        if (etat.reglages) fermerReglages();
        etat.page = pageRepos();
        etat.vue = 0;
        tPage = t;
        aRedessiner = true;
    } else if (pu.ecran == 0 && !etat.reglages && !etat.vue && !saisieVille && !menuReinit && !doigtPose &&
               t - tPage > DUREE_ECRAN && t - tInteraction > DUREE_ECRAN) {
        // Défilement : on passe à l'écran suivant toutes les minutes
        etat.page = (etat.page + 1) % NB_PAGES;
        tPage = t;
        aRedessiner = true;
    }
    if (reveilActif && t - tReveil > 60000) {
        reveilActif = false;
        derniereLuminosite = -1;
        reglerLuminosite();
    }

    const int minute = heureLocale(maintenant, meteo.decalageUtc).tm_min;
    if (minute != derniereMinute) {
        derniereMinute = minute;
        // Les écrans sans horloge (météo, Lune, événements) ne sont redessinés qu'une fois par heure :
        // moins de recopies complètes de l'image, donc moins d'occasions de petits sauts d'image.
        const bool sansHorloge = etat.page >= 2 && !etat.vue && !etat.reglages && !saisieVille && !menuReinit && !etat.alerte;
        if (!sansHorloge || minute == 0) aRedessiner = true;
        reglerLuminosite();
    }
    const bool ecranEteint = heureCalme(maintenant) && pu.lumNuit == 0 && !reveilActif;
    if (aRedessiner && (!doigtPose || balayageFait)) {
        dessiner();
        derniereSeconde = maintenant;
    } else if (maintenant != derniereSeconde && !doigtPose && !menuReinit && !saisieVille && !etat.reglages && !etat.alerte &&
               !ecranEteint && ((etat.page == 0 && etat.vue == 0) || etat.vue == 2)) {
        // Compte à rebours du prochain lancement, à la seconde : seule sa zone est recopiée.
        derniereSeconde = maintenant;
        if (etat.vue == 2) {
            ficheLancements(canevas, donnees, meteo, maintenant);
            afficherZone(ZONE_REBOURS_X0, ZONE_REBOURS_Y0, ZONE_REBOURS_X1, ZONE_REBOURS_Y1);
        } else {
            blocLancement(canevas, donnees, meteo, maintenant);
            afficherZone(ZONE_LANCEMENT_X0, ZONE_LANCEMENT_Y0, ZONE_LANCEMENT_X1, ZONE_LANCEMENT_Y1);
        }
    } else if (etat.vue == 3 && !etat.reglages && !menuReinit && !doigtPose && t - tAnim > 250) {
        // Aurore animée : seul le paysage est redessiné et recopié.
        tAnim = t;
        imageAnim = (imageAnim + 1) % 1000;
        animerAurores(canevas, donnees, imageAnim);
        afficherLignes(AURORE_Y0, AURORE_Y1);
    }
    delay(5);
}
