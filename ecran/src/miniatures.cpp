#include "miniatures.h"

#include <Arduino.h>
#include <HTTPClient.h>

#include "config.h"
#include "reseau.h"

namespace {
Miniature cache[NB_VIDEOS];
uint32_t tEchec = 0;
constexpr size_t TAILLE_MAX = 60 * 1024;

bool telechargerJpeg(const std::string& id, uint8_t*& buf, size_t& taille) {
    NetworkClientSecure client;
    preparerClient(client);
    HTTPClient http;
    http.setTimeout(10000);
    const String url = String("https://i.ytimg.com/vi/") + id.c_str() + "/mqdefault.jpg";
    if (!http.begin(client, url)) return false;
    if (http.GET() != HTTP_CODE_OK) {
        http.end();
        return false;
    }
    const int annonce = http.getSize();
    const size_t max = annonce > 0 ? std::min<size_t>(annonce, TAILLE_MAX) : TAILLE_MAX;
    buf = static_cast<uint8_t*>(ps_malloc(max));
    if (!buf) {
        http.end();
        return false;
    }
    NetworkClient* flux = http.getStreamPtr();
    taille = 0;
    const uint32_t debut = millis();
    while (taille < max && millis() - debut < 10000 && (http.connected() || flux->available())) {
        const int n = flux->available();
        if (n > 0) taille += flux->readBytes(buf + taille, std::min<size_t>(n, max - taille));
        else delay(2);
        if (annonce > 0 && taille >= static_cast<size_t>(annonce)) break;
    }
    http.end();
    // Un JPEG commence par FF D8 ; on refuse un fichier tronqué ou autre chose.
    if (taille < 1000 || buf[0] != 0xFF || buf[1] != 0xD8 || (annonce > 0 && taille != static_cast<size_t>(annonce))) {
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

bool majUneMiniature(const DonneesCompteur& d) {
    if (tEchec && millis() - tEchec < 60000) return false;  // après un échec, on patiente une minute
    for (int i = 0; i < d.nbVideos; ++i) {
        const std::string& id = d.videos[i].id;
        if (id.empty() || miniature(id)) continue;
        // Case libre : une case vide ou une miniature de vidéo qui n'est plus dans la liste
        Miniature* libre = nullptr;
        for (Miniature& m : cache) {
            bool utile = false;
            for (int j = 0; j < d.nbVideos; ++j) utile |= (m.jpg && m.id == d.videos[j].id);
            if (!utile) { libre = &m; break; }
        }
        if (!libre) return false;
        uint8_t* buf = nullptr;
        size_t taille = 0;
        if (!telechargerJpeg(id, buf, taille)) {
            tEchec = millis();
            return false;
        }
        if (libre->jpg) free(libre->jpg);
        libre->id = id;
        libre->jpg = buf;
        libre->taille = taille;
        return true;
    }
    return false;
}
