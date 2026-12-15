#include "miniatures.h"

#include <Arduino.h>
#include <HTTPClient.h>

#include "config.h"
#include "reseau.h"

namespace {
Miniature cache[NB_VIDEOS];
constexpr size_t TAILLE_MAX = 200 * 1024;

// Vidéos dont le téléchargement a échoué : on passe à la suivante et on réessaie plus tard.
struct Echec {
    std::string id;
    uint32_t t = 0;
};
Echec echecs[NB_VIDEOS];
int nbEchecsTotal = 0;

bool echecRecent(const std::string& id) {
    for (const Echec& e : echecs)
        if (e.id == id && millis() - e.t < 120000) return true;
    return false;
}

void noterEchec(const std::string& id) {
    ++nbEchecsTotal;
    Echec* plusVieux = &echecs[0];
    for (Echec& e : echecs) {
        if (e.id == id || e.id.empty()) { plusVieux = &e; break; }
        if (e.t < plusVieux->t) plusVieux = &e;
    }
    plusVieux->id = id;
    plusVieux->t = millis();
}

bool telechargerJpeg(const std::string& id, const String& url, uint8_t*& buf, size_t& taille) {
    NetworkClientSecure client;
    preparerClient(client);
    HTTPClient http;
    http.setTimeout(10000);
    if (!http.begin(client, url)) return false;
    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        Serial.printf("miniature %s : HTTP %d\n", id.c_str(), code);
        http.end();
        return false;
    }
    const int annonce = http.getSize();
    if (annonce > static_cast<int>(TAILLE_MAX)) {
        Serial.printf("miniature %s : trop grosse (%d o)\n", id.c_str(), annonce);
        http.end();
        return false;
    }
    const size_t max = annonce > 0 ? annonce : TAILLE_MAX;
    buf = static_cast<uint8_t*>(ps_malloc(max));
    if (!buf) {
        http.end();
        return false;
    }
    NetworkClient* flux = http.getStreamPtr();
    taille = 0;
    const uint32_t debut = millis();
    while (taille < max && millis() - debut < 15000 && (http.connected() || flux->available())) {
        const int n = flux->available();
        if (n > 0) taille += flux->readBytes(buf + taille, std::min<size_t>(n, max - taille));
        else delay(2);
    }
    http.end();
    // Un JPEG commence par FF D8 ; on refuse un fichier tronqué ou autre chose.
    if (taille < 500 || buf[0] != 0xFF || buf[1] != 0xD8 || (annonce > 0 && taille != static_cast<size_t>(annonce))) {
        Serial.printf("miniature %s : fichier incomplet (%u o)\n", id.c_str(), static_cast<unsigned>(taille));
        free(buf);
        buf = nullptr;
        return false;
    }
    return true;
}
}  // namespace

const Miniature* miniature(const std::string& id) {
    for (const Miniature& m : cache)
        if (m.jpg && m.id == id) return &m;
    return nullptr;
}

void etatMiniatures(int& chargees, int& nbEchecs) {
    chargees = 0;
    for (const Miniature& m : cache) chargees += (m.jpg && !m.illisible);
    nbEchecs = nbEchecsTotal;
}

bool majUneMiniature(const DonneesCompteur& d) {
    for (int i = 0; i < d.nbVideos; ++i) {
        const std::string& id = d.videos[i].id;
        if (id.empty() || echecRecent(id)) continue;
        Miniature* libre = const_cast<Miniature*>(miniature(id));
        // Déjà là, sauf une miniature YouTube illisible qu'on peut remplacer par la version préparée
        if (libre && !(libre->illisible && !libre->petite && !d.videos[i].miniature.empty())) continue;
        // Sinon, case libre : une case vide ou une miniature de vidéo qui n'est plus dans la liste
        for (Miniature& m : cache) {
            if (libre) break;
            bool utile = false;
            for (int j = 0; j < d.nbVideos; ++j) utile |= (m.jpg && m.id == d.videos[j].id);
            if (!utile) { libre = &m; break; }
        }
        if (!libre) return false;
        uint8_t* buf = nullptr;
        size_t taille = 0;
        // Miniature préparée par le script GitHub (petite, JPEG classique), sinon celle de YouTube
        const bool petite = !d.videos[i].miniature.empty();
        const String url = petite ? String(URL_SITE) + d.videos[i].miniature.c_str()
                                  : String("https://i.ytimg.com/vi/") + id.c_str() + "/mqdefault.jpg";
        if (!telechargerJpeg(id, url, buf, taille)) {
            noterEchec(id);  // on passera à la suivante au prochain appel
            return false;
        }
        xSemaphoreTake(verrouDonnees, portMAX_DELAY);  // l'écran ne doit pas lire cette case pendant l'échange
        if (libre->jpg) free(libre->jpg);
        libre->id = id;
        libre->jpg = buf;
        libre->taille = taille;
        libre->illisible = false;
        libre->petite = petite;
        xSemaphoreGive(verrouDonnees);
        return true;
    }
    return false;
}
