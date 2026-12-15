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

// Rendus réalistes pour le schéma de la phase de la Lune (mêmes textures que la version web).
// Lune vue de face : lumière venant de la direction (lx, ly, lz) en repère écran (x droite, y bas,
// z vers l'observateur). Les textures sont calculées une fois puis gardées en mémoire.
void luneRealiste(Canevas& c, int cx, int cy, int r, float lx, float ly, float lz, float ambiant, uint32_t fond);
// Terre vue au-dessus du pôle Nord, éclairée par la gauche.
void terreDessus(Canevas& c, int cx, int cy, int r, uint32_t fond);
// Soleil (granulation, assombrissement centre-bord, deux taches), avec halo.
void soleilRealiste(Canevas& c, int cx, int cy, int r, uint32_t fond);

// Planètes dessinées pixel par pixel, ressemblantes (bandes de Jupiter, calotte de Mars, anneaux de Saturne…).
enum class Astre { Mercure, Venus, Mars, Jupiter, Saturne };
void planeteRealiste(Canevas& c, int cx, int cy, int r, Astre a, uint32_t fond);
// Éclipse de Soleil : la Lune (disque noir) passe devant. annulaire : anneau de feu, sinon partielle.
void eclipseSoleil(Canevas& c, int cx, int cy, int r, bool annulaire, uint32_t fond);
// Pleine lune assombrie d'un côté (éclipse par la pénombre de la Terre).
void eclipseLune(Canevas& c, int cx, int cy, int r, uint32_t fond);
