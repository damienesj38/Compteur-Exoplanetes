// Fiches détaillées ouvertes depuis l'accueil en touchant une case :
// le ciel (indice Kp et aurores), la Lune (calendrier du mois) et les lancements.
#pragma once

#include "model.h"
#include "rendu.h"

void ficheAurores(Canevas& c, const DonneesCompteur& d, const Meteo& m, time_t maintenant, int image);
// Fiche Lune ; image : étape de la petite animation Soleil-Terre-Lune (en bas à gauche)
void ficheLune(Canevas& c, const Meteo& m, time_t maintenant, int image = 1000);
// Petite animation Soleil-Terre-Lune de la fiche Lune (zone MINI_*), redessinée seule pendant l'animation
void miniSchemaLune(Canevas& c, time_t maintenant, int image);
constexpr int MINI_X0 = 8, MINI_Y0 = 272, MINI_X1 = 398, MINI_Y1 = 476;
// Schéma Soleil-Terre-Lune expliquant la phase. image : 0 à IMAGES_SCHEMA_LUNE (fin de l'animation).
constexpr int IMAGES_SCHEMA_LUNE = 28, SCHEMA_Y0 = 64, SCHEMA_Y1 = 330;
void ficheLuneSchema(Canevas& c, const Meteo& m, time_t maintenant, int image, bool complet = true);
inline bool toucheLuneDetail(int x, int y) { return x < 402 && y > 64; }
void ficheLancements(Canevas& c, const DonneesCompteur& d, const Meteo& m, time_t maintenant);
void ficheAstronautes(Canevas& c, const DonneesCompteur& d);
void ficheExoplanetes(Canevas& c, const DonneesCompteur& d);
void ficheChiffre(Canevas& c, const DonneesCompteur& d);
void ficheYoutube(Canevas& c, const DonneesCompteur& d);

// Fiches : 1 Lune, 2 lancements, 3 aurores, 4 astronautes, 5 exoplanètes, 6 chiffre du jour, 7 YouTube,
// 8 schéma de la phase de la Lune (ouvert depuis la fiche Lune).

// Redessine seulement le paysage animé de la fiche aurores (lignes AURORE_Y0 à AURORE_Y1).
constexpr int AURORE_Y0 = 78, AURORE_Y1 = 301;
void animerAurores(Canevas& c, const DonneesCompteur& d, int image);

// Logo « Escale sous les étoiles », teinté.
void logoEscale(Canevas& c, int x, int y, uint32_t couleur, uint32_t fond);

// Pastille « KP 3 » de l'accueil.
void pastilleKp(Canevas& c, int xDroite, int y, float kp);
uint32_t couleurKp(float kp);

// Zone du compte à rebours de la fiche lancements (rafraîchie chaque seconde).
constexpr int ZONE_REBOURS_X0 = 16, ZONE_REBOURS_Y0 = 178, ZONE_REBOURS_X1 = 508, ZONE_REBOURS_Y1 = 230;

// Bouton « Retour » commun aux fiches (en haut à droite).
constexpr int RETOUR_X = 650, RETOUR_Y = 12, RETOUR_L = 130, RETOUR_H = 40;
inline bool toucheRetour(int x, int y) { return x >= RETOUR_X - 10 && y <= RETOUR_Y + RETOUR_H + 10; }

// Zones de l'accueil qui ouvrent une fiche.
inline int zoneFicheAccueil(int x, int y, bool logo) {
    if (logo && x >= 300 && x < 500 && y >= 252 && y < 324) return 7;  // logo Escale sous les étoiles
    if (x >= 119 && x < 229 && y >= 205 && y < 329) return 4;  // humains dans l'espace -> astronautes
    if (x < 229 && y < 329) return 3;   // ciel cette nuit -> aurores
    if (x < 229) return 6;              // chiffre du jour
    if (x < 569 && y < 329) return 5;   // compteur -> dernières exoplanètes
    if (x >= 569 && y < 329) return 1;  // Lune
    if (x >= 569 && y >= 329) return 2; // prochain lancement
    return 0;
}
