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
};

// Miniature en mémoire pour cette vidéo, ou nullptr.
const Miniature* miniature(const std::string& id);

// Télécharge au plus une miniature manquante. Renvoie true si une nouvelle est arrivée.
bool majUneMiniature(const DonneesCompteur& d);
