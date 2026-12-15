#include <chrono>
// Simulateur : dessine les pages de l'écran sur ordinateur et les enregistre en
// images brutes RGB565 (converties en PNG par sim.py). Sert à vérifier la mise en
// page sans la carte.
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include <cmath>
#include <cstdio>
#include <string>

#include "../../src/model.h"
#include "../../src/pages.h"
#include "../../src/fiches.h"
#include "../../src/dessins.h"
#include "../../src/miniatures.h"

// Version simulateur : miniatures lues dans tools/simulateur/miniatures/<id>.jpg
const Miniature* miniature(const std::string& id) {
    static Miniature cache[NB_VIDEOS];
    for (Miniature& m : cache) if (m.jpg && m.id == id) return &m;
    for (Miniature& m : cache) {
        if (m.jpg) continue;
        FILE* f = fopen(("miniatures/" + id + ".jpg").c_str(), "rb");
        if (!f) return nullptr;
        m.jpg = new uint8_t[80000];
        m.taille = fread(m.jpg, 1, 80000, f);
        fclose(f);
        m.id = id;
        return &m;
    }
    return nullptr;
}
void etatMiniatures(int& ok, int& echecs) { ok = 9; echecs = 0; }
#include "../../src/polices.h"

#include "sim_evenements.h"

static void enregistrer(lgfx::LGFX_Sprite& s, const char* nom) {
    std::string chemin = std::string("out/") + nom + ".rgb565";
    FILE* f = fopen(chemin.c_str(), "wb");
    for (int y = 0; y < 480; ++y)
        for (int x = 0; x < 800; ++x) {
            uint16_t p = s.readPixel(x, y);
            fwrite(&p, 2, 1, f);
        }
    fclose(f);
}

int main() {
    initPolices();
    lgfx::LGFX_Sprite c;
    c.setColorDepth(16);
    c.createSprite(800, 480);

    const time_t maintenant = 1795424100;  // 23/11/2026 08:55 UTC (09:55 à Paris)

    // data.json réel du 23/11/2026 (compteur, chiffre du jour, lancements)
    DonneesCompteur d;
    d.ok = true;
    d.total = 8540;
    d.majCatalogue = "2026-11-21";
    d.nouvelles24h = 1;
    d.chiffreValeur = "99,86";
    d.chiffreUnite = "%";
    d.chiffreLegende = "Part de la masse du Système solaire dans le Soleil";
    auto L = [&](int i, const char* f, const char* m, const char* lieu, const char* st, time_t t) {
        Lancement x; x.fusee = f; x.mission = m; x.lieu = lieu; x.statut = st; x.net = t; d.lancements[i] = x;
    };
    L(0, "Soyuz 2.1b", "Progress MS-36 (97P)", "Baïkonour", "À confirmer", 1795515180);
    L(1, "Ariane 64", "Amazon Leo (LE-04)", "Kourou", "À confirmer", 1795518540);
    L(2, "Falcon 9", "USSF-266", "Vandenberg", "Feu vert", 1795535700);
    d.nbLancements = 3;
    {
        auto& a = d.lancements[0];
        a.fuseeComplete = "Soyuz 2.1b"; a.operateur = "Progress State Research and Production Space Center";
        a.pasDeTir = "Site 31/6"; a.typeMission = "Ravitaillement"; a.orbite = "Orbite basse";
        a.descriptionEn = "Progress cargo ship delivering fuel, food, water and equipment to the International Space Station.";
        auto& b = d.lancements[1];
        b.fuseeComplete = "Ariane 64"; b.operateur = "Arianespace"; b.pasDeTir = "ELA-4";
        b.typeMission = "Communications"; b.orbite = "Orbite basse";
        a.pays = "KZ"; b.pays = "FR"; d.lancements[2].pays = "US";
    }
    d.kp = 3.3f; d.kpMax24 = 4.0f;
    d.espaceTotal = 10; d.nbStations = 2;
    // Équipages réels du 28/11/2026 selon Launch Library 2 (relève en cours sur Tiangong)
    auto A = [](Station& s, const char* n, const char* p, const char* ag, const char* r, int j) {
        Astronaute& a = s.astronautes[s.nbAstronautes++];
        a.nom = n; a.pays = p; a.agence = ag; a.role = r; a.jours = j;
    };
    d.stations[0].nom = "ISS"; d.stations[0].equipage = 7;
    A(d.stations[0], "Pyotr Dubrov", "RU", "Roscosmos", "Commandant", 136);
    A(d.stations[0], "Anil Menon", "US", "NASA", "Ingénieur de vol", 136);
    A(d.stations[0], "Anna Kikina", "RU", "Roscosmos", "Ingénieur de vol", 136);
    A(d.stations[0], "Joshua Kutryk", "CA", "ASC (Canada)", "Ingénieur de vol", 57);
    A(d.stations[0], "Luke Delaney", "US", "NASA", "Ingénieur de vol", 57);
    A(d.stations[0], "Sergey Teteryatnikov", "RU", "Roscosmos", "Ingénieur de vol", 57);
    A(d.stations[0], "Jessica Watkins", "US", "NASA", "Ingénieur de vol", 57);
    d.stations[1].nom = "Tiangong"; d.stations[1].equipage = 6;
    A(d.stations[1], "Zhu Yangzhu", "CN", "CMSA (Chine)", "Commandant", 187);
    A(d.stations[1], "Tang Hongbo", "CN", "CMSA (Chine)", "Commandant", 3);
    A(d.stations[1], "Lai Ka-ying", "CN", "CMSA (Chine)", "Opérateur", 187);
    A(d.stations[1], "Zhang Zhiyuan", "CN", "CMSA (Chine)", "Opérateur", 187);
    A(d.stations[1], "Muhammad Zeeshan Ali", "PK", "SUPARCO", "Opérateur", 3);
    A(d.stations[1], "Wu Yi", "CN", "CMSA (Chine)", "Opérateur", 3);
    d.espaceTotal = 13;
    // Exoplanètes : exemples fictifs, seulement pour la mise en page
    const char* ex[][5] = {
        {"TOI-6894 b", "transit", "Jupiter chaud, géante gazeuse (0,86 fois le rayon de Jupiter), fait le tour de son étoile en 3,4 jours.", "2026-11-27", "241"},
        {"Kepler-139 f", "variations de transit", "Planète de type Neptune (36,1 fois la masse de la Terre), fait le tour de son étoile en 355 jours.", "2026-11-26", "1305"},
        {"HD 20794 d", "vitesses radiales", "Super-Terre (6,6 fois la masse de la Terre), fait le tour de son étoile en 648 jours.", "2026-11-25", "20"},
        {"OGLE-2024-BLG-0142L b", "microlentille", "Géante gazeuse (1,2 fois la masse de Jupiter).", "2026-11-25", "21530"},
        {"TOI-2015 c", "transit", "Super-Terre (1,8 fois le rayon de la Terre), fait le tour de son étoile en 6 jours.", "2026-11-24", "155"},
        {"GJ 251 c", "vitesses radiales", "Super-Terre brûlante (4 fois la masse de la Terre), fait le tour de son étoile en 19 heures.", "2026-11-22", "18"},
        {"WISPIT 2 b", "imagerie directe", "Géante gazeuse (4,9 fois la masse de Jupiter).", "2026-11-21", "432"},
        {"TOI-512 b", "transit", "Mini-Neptune (2,6 fois le rayon de la Terre), fait le tour de son étoile en 7,2 jours.", "2026-11-20", "220"},
        {"K2-18 c", "vitesses radiales", "Planète de type Neptune (8 fois la masse de la Terre), fait le tour de son étoile en 9 jours.", "2026-11-19", "124"},
        {"LHS 1140 c", "transit", "Planète de la taille de la Terre (1,3 fois le rayon de la Terre), fait le tour de son étoile en 3,8 jours.", "2026-11-18", "49"},
    };
    for (auto& e : ex) {
        ExoRecente& x = d.exoRecentes[d.nbExoRecentes++];
        x.nom = e[0]; x.methode = e[1]; x.description = e[2]; x.ajoutee = e[3]; x.distanceAl = atoi(e[4]);
        static const char* types[] = {"jupiter_chaud", "neptune", "super_terre", "geante", "super_terre",
                                      "brulante", "geante", "mini_neptune", "neptune", "terre"};
        x.type = types[d.nbExoRecentes - 1];
    }
    d.exoSource = "exoplanet.eu";
    d.chiffreTexte = "Le Soleil concentre 99,86 % de la masse du Système solaire.";
    d.chiffreExplication = "Jupiter représente à elle seule plus des deux tiers de la masse qui reste. Les autres planètes, les lunes, les astéroïdes et les comètes se partagent quelques millièmes de pourcent. C'est cette énorme masse qui tient tout le Système solaire en orbite, jusqu'aux lointaines comètes.";

    Reglages r;
    r.ville = "Lyon";

    // Météo : seeing/transparence réels de 7Timer (prévision du 23/11 00 h UTC) ;
    // valeurs Météo-France illustratives (non récupérables depuis l'atelier).
    Meteo m;
    m.ok = true;
    m.decalageUtc = 3600;
    m.n = 48;
    const time_t t0 = 1795392000;  // 23/11/2026 00:00 UTC
    const int nuagesTp[] = {97, 97, 97, 97, 88, 75, 62, 62, 88, 97, 97};  // tous les 3 h depuis 00 UTC
    for (int i = 0; i < 48; ++i) {
        Heure& h = m.h[i];
        h.t = t0 + i * 3600;
        int loc = (i + 1) % 24;
        h.jour = loc >= 8 && loc < 17;
        float k = i / 3.0f;
        int a = std::min(10, static_cast<int>(k)), b = std::min(10, a + 1);
        h.nuages = static_cast<int>(nuagesTp[a] + (nuagesTp[b] - nuagesTp[a]) * (k - a));
        h.temp = 4.0f + 4.5f * std::sin((loc - 9) * M_PI / 12.0f) - (i > 24 ? 1.0f : 0.0f);
        h.pluie = (i >= 9 && i <= 17) || (i >= 23 && i <= 25) ? 0.6f : 0.0f;
        h.code = h.pluie > 0 ? 61 : (h.nuages > 85 ? 3 : 2);
        h.vent = 8 + (i % 7);
        h.ventDir = i < 15 ? 330 : 100;
    }
    m.astroOk = true;
    m.astroInit = t0;
    const int tp[] = {3, 6, 9, 12, 15, 18, 21, 24, 27, 30}, see[] = {4, 5, 2, 2, 3, 5, 2, 2, 3, 4},
              tr[] = {4, 4, 4, 3, 4, 8, 8, 4, 3, 3};
    m.nAstro = 10;
    for (int i = 0; i < 10; ++i) {
        m.astroHeure[i] = tp[i];
        m.seeing[i] = see[i];
        m.transparence[i] = tr[i];
    }

    EtatEcran e;
    e.wifiOk = true;
    ficheLuneSchema(c, m, maintenant);
    enregistrer(c, "lune_schema");
    schemaLune(c, m, 1796893200, true);
    enregistrer(c, "page4_lune");
    remplirEvenements(d, "2026-12-15");
    pageEvenements(c, d, m, 1797350400);  // 15/12/2026
    enregistrer(c, "page5_evenements");
    remplirEvenements(d, "2027-02-04");
    pageEvenements(c, d, m, 1801731600);
    enregistrer(c, "page5_evenements_fevrier");
    remplirEvenements(d, "2027-10-15");
    pageEvenements(c, d, m, 1823590800);
    enregistrer(c, "page5_evenements_octobre");
    remplirEvenements(d, "2027-11-20");
    pageEvenements(c, d, m, 1826701200);
    enregistrer(c, "page5_evenements_novembre");
    remplirEvenements(d, "2027-06-05");
    pageEvenements(c, d, m, 1812186000);
    enregistrer(c, "page5_evenements_juin");
    ficheLune(c, m, maintenant);
    enregistrer(c, "fiche_lune");
    ficheLancements(c, d, m, maintenant);
    enregistrer(c, "fiche_lancements");
    ficheAstronautes(c, d);
    enregistrer(c, "fiche_astronautes");
    ficheExoplanetes(c, d);
    enregistrer(c, "fiche_exoplanetes");
    {   // Galerie des familles de planètes (aperçu seulement)
        c.fillScreen(C(coul::FOND));
        const char* t[] = {"terre", "super_terre", "brulante", "mini_neptune", "neptune", "geante", "jupiter_chaud"};
        const char* n[] = {"Taille Terre", "Super-Terre", "Brûlante", "Mini-Neptune", "Type Neptune", "Géante gazeuse", "Jupiter chaud"};
        for (int i = 0; i < 7; ++i) {
            planeteType(c, 60 + i * 113, 200, 44, t[i], coul::FOND);
            texte(c, n[i], 60 + i * 113, 270, S16, coul::BLANC, CENTRE);
        }
        enregistrer(c, "galerie_planetes");
    }
    ficheChiffre(c, d);
    enregistrer(c, "fiche_chiffre");
    {   // Vidéos : titres et miniatures repris de la page de la chaîne (capture du 28/11/2026)
        const char* t[] = {"ASTÉROÏDES : peut-on vraiment protéger la Terre d'un impact ? | Patrick Michel",
                           "Les Exoplanètes : ces mondes incroyables qui existent ailleurs dans l'Univers !",
                           "Il découvre une forme géométrique sur Saturne. L'interview de l'astronome amateur Jean-Paul Oger",
                           "ECLIPSE 2026 : Les Mythes et Légendes avec l'astrophysicienne Yaël Nazé",
                           "On observe Jupiter depuis Paris avec l'un des meilleurs astrophotographes au monde",
                           "Explor'Espace 2025 (avec Jean-François Clervoy / Yaël Nazé / David Elbaz / François Forget)",
                           "De pilote de chasse à astronaute français : l'incroyable parcours de Philippe Perrin",
                           "On prend la voie lactée en photo avec Aurélien Fontenoy",
                           "On observe Jupiter avec l'humoriste Gérémy Crédeville au Festival de l'Alpe d'Huez 2025"};
        for (int i = 0; i < 9; ++i) {
            Video& v = d.videos[d.nbVideos++];
            v.id = "v" + std::to_string(i); v.titre = t[i];
        }
        d.urlChaine = "https://www.youtube.com/@Escalesouslesetoiles/videos";
        ficheYoutube(c, d);
        enregistrer(c, "fiche_youtube");
    }

    pageAccueil(c, d, m, r, maintenant, e);
    enregistrer(c, "page1_accueil");
    pageCompteur(c, d, m, maintenant, e);
    enregistrer(c, "page2_compteur");
    e.alerte = true;
    e.clignote = true;
    pageCompteur(c, d, m, maintenant, e);
    enregistrer(c, "page2_alerte");
    pageMeteo(c, m, r, maintenant);
    enregistrer(c, "page3_meteo");
    ecranConfiguration(c, "Compteur-Exoplanetes");
    enregistrer(c, "ecran_configuration");
    ecranReinitialisation(c);
    enregistrer(c, "reinit_tmp");
    {
        PrefsUtilisateur pu;
        ecranReglages(c, pu, "n°1 · 21 MHz", false,
                      "Version 1.1.0 · carte V1.3 à V1.5 · Wi-Fi « Livebox-1234 » · Lyon",
                      "Données reçues il y a 4 min · mises à jour automatiques du programme activées");
        enregistrer(c, "reglages");
        pu.lumNuit = 0; pu.alerte = false; pu.rotation = true; pu.nuitDebut = pu.nuitFin = 7; pu.ecran = 5;
        ecranReglages(c, pu, "n°2 · 24 MHz", true, "Version 1.1.0", "Données pas encore reçues");
        enregistrer(c, "reglages2");
    }
    ecranReinitialisation(c);
    enregistrer(c, "ecran_reinitialisation");
    ecranSaisieVille(c, "Saint-Martin-d'Hères", "Ville actuelle : Ville non définie. Tape le nom de la nouvelle, puis Valider.", coul::GRIS);
    enregistrer(c, "saisie_ville");
    ecranMiseAJour(c, 42, "1.0.1");
    enregistrer(c, "ecran_mise_a_jour");
    // Cas limites : données absentes
    DonneesCompteur vide;
    Meteo sansMeteo;
    e.alerte = false;
    pageAccueil(c, vide, sansMeteo, r, maintenant, e);
    enregistrer(c, "page1_sans_donnees");
    // Fiche aurores : trois niveaux d'activité, et 12 images d'animation à Kp 7
    {
        const float kps[3] = {2.3f, 5.0f, 7.3f};
        const float maxs[3] = {3.0f, 5.7f, 8.0f};
        for (int k = 0; k < 3; ++k) {
            d.kp = kps[k]; d.kpMax24 = maxs[k];
            ficheAurores(c, d, m, maintenant, 0);
            char nom[32]; snprintf(nom, sizeof nom, "aurores_kp%d", k);
            enregistrer(c, nom);
        }
        d.kp = 6.7f; d.kpMax24 = 7.3f;
        for (int i = 0; i < 12; ++i) {
            ficheAurores(c, d, m, maintenant, i);
            char nom[32]; snprintf(nom, sizeof nom, "anim_%02d", i);
            enregistrer(c, nom);
        }
    }
    puts("ok");
    if (getenv("BANC")) {  // temps de rendu de chaque écran
        auto mesure = [&](const char* nom, auto f) {
            f();
            const auto t0 = std::chrono::steady_clock::now();
            for (int k = 0; k < 5; ++k) f();
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 5;
            printf("%-14s %7.2f ms\n", nom, ms);
        };
        mesure("accueil", [&] { pageAccueil(c, d, m, r, maintenant, e); });
        mesure("compteur", [&] { pageCompteur(c, d, m, maintenant, e); });
        mesure("meteo", [&] { pageMeteo(c, m, r, maintenant); });
        mesure("lune", [&] { schemaLune(c, m, maintenant, true); });
        mesure("evenements", [&] { pageEvenements(c, d, m, maintenant); });
        mesure("fiche_lune", [&] { ficheLune(c, m, maintenant); });
    }
    return 0;
}
