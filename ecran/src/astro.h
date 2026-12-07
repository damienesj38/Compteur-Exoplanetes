// Calculs locaux : phase de la Lune (formules simplifiées de Meeus, précision de
// l'ordre du pour cent) et petits utilitaires de date en français.
#pragma once

#include <ctime>
#include <string>

struct Lune {
    double eclairement = 0;   // 0 à 1
    bool croissante = true;   // vrai entre nouvelle et pleine lune
    int joursAvantPleine = 0; // en jours calendaires locaux
    int joursAvantNouvelle = 0;
};

Lune calculerLune(time_t utc, int decalageUtc);

// Phases principales : 0 nouvelle lune, 1 premier quartier, 2 pleine lune, 3 dernier quartier.
struct PhaseLune {
    int type;
    time_t t;  // UTC
};
int phasesPrincipales(time_t debut, time_t fin, PhaseLune* sortie, int max);
double ageLune(time_t utc);  // jours depuis la dernière nouvelle lune
double elongation(time_t utc);  // angle Lune-Soleil vu de la Terre, en degrés (0 = nouvelle lune)
std::string nomPhase(const Lune& l);

// Date/heure locale décomposée (sans dépendre du fuseau du système).
struct tm heureLocale(time_t utc, int decalageUtc);

extern const char* const JOURS_COURTS[7];   // « dim. », « lun. »…
extern const char* const MOIS_COURTS[12];   // « janv. »…
extern const char* const MOIS_LONGS[12];    // « janvier »…
