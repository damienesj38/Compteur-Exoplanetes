// Petits dessins des fiches : drapeaux simplifiés et stations spatiales.
#pragma once

#include <string>

#include "rendu.h"

// Drapeau simplifié (code ISO à 2 lettres). Pays inconnu : rectangle gris avec le code.
void drapeau(Canevas& c, int x, int y, int w, int h, const std::string& code);

// Silhouettes vues de face, centrées sur (cx, cy), largeur totale d'environ « largeur ».
void dessinISS(Canevas& c, int cx, int cy, int largeur);
void dessinTiangong(Canevas& c, int cx, int cy, int largeur);

// Petite planète illustrant une famille d'exoplanètes : « terre », « super_terre », « brulante »,
// « mini_neptune », « neptune », « geante », « jupiter_chaud » (autre : planète grise « ? »).
void planeteType(Canevas& c, int cx, int cy, int r, const std::string& type, uint32_t fond);
