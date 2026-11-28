// Miniatures des vidéos YouTube (JPEG 320 × 180 de i.ytimg.com), gardées en PSRAM.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "model.h"

struct Miniature {
    std::string id;
    uint8_t* jpg = nullptr;
    size_t taille = 0;
    bool petite = false;             // déjà à la taille de l'écran (préparée sur GitHub)
    mutable bool illisible = false;  // le décodeur JPEG l'a refusée (format progressif, par exemple)
};

// Miniature en mémoire pour cette vidéo, ou nullptr.
const Miniature* miniature(const std::string& id);

// Télécharge au plus une miniature manquante. Renvoie true si une nouvelle est arrivée.
bool majUneMiniature(const DonneesCompteur& d);

// Pour le diagnostic affiché sur la fiche : miniatures chargées et échecs de téléchargement.
void etatMiniatures(int& chargees, int& echecs);
