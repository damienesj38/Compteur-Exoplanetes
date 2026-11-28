// Écran RGB 800 × 480 de la CrowPanel Advance 7" et canevas hors écran en PSRAM.
// Depuis la version 1.0.4, l'affichage passe par le pilote esp_lcd d'Espressif,
// réglé comme dans les exemples ESP-IDF d'Elecrow : petit tampon intermédiaire en
// mémoire interne (« bounce buffer ») pour que l'image ne décroche plus quand la
// PSRAM est sollicitée, et deux images en alternance pour changer de page sans
// déchirure. LovyanGFX ne sert plus qu'à dessiner dans le canevas.
#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

extern lgfx::LGFX_Sprite canevas;

// Réglages du signal vidéo à essayer (horloge pixel, niveau de repos des synchros).
int nombreReglagesAffichage();
const char* nomReglageAffichage(int n);

bool initEcran(int reglage = 0);
void afficher();
// Retourne l'image de 180° (et le tactile doit l'être aussi, voir main.cpp).
void reglerRotation(bool retournee);
// Ne recopie que les lignes y0 à y1 (animation). Retombe sur une copie complète tant
// que les deux images de l'écran ne contiennent pas encore la même page.
void afficherLignes(int y0, int y1);
// Ne recopie qu'un rectangle (compte à rebours). Même règle que afficherLignes.
void afficherZone(int x0, int y0, int x1, int y1);  // copie le canevas à l'écran, au prochain changement d'image
