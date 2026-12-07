#include "astro.h"

#include <cmath>

const char* const JOURS_COURTS[7] = {"dim.", "lun.", "mar.", "mer.", "jeu.", "ven.", "sam."};
const char* const MOIS_COURTS[12] = {"janv.", "févr.", "mars", "avr.", "mai", "juin",
                                     "juil.", "août", "sept.", "oct.", "nov.", "déc."};
const char* const MOIS_LONGS[12] = {"janvier", "février", "mars", "avril", "mai", "juin",
                                    "juillet", "août", "septembre", "octobre", "novembre", "décembre"};

namespace {

constexpr double DEG = M_PI / 180.0;

double norm360(double x) {
    x = std::fmod(x, 360.0);
    return x < 0 ? x + 360.0 : x;
}

// Angle de phase i (degrés) et élongation D, d'après Meeus, chap. 48 (version courte).
void phase(time_t utc, double& eclairement, bool& croissante) {
    const double jd = utc / 86400.0 + 2440587.5;
    const double T = (jd - 2451545.0) / 36525.0;
    const double D = norm360(297.8501921 + 445267.1114034 * T);
    const double M = norm360(357.5291092 + 35999.0502909 * T);
    const double Mp = norm360(134.9633964 + 477198.8675055 * T);
    const double i = 180.0 - D
        - 6.289 * std::sin(Mp * DEG)
        + 2.100 * std::sin(M * DEG)
        - 1.274 * std::sin((2 * D - Mp) * DEG)
        - 0.658 * std::sin(2 * D * DEG)
        - 0.214 * std::sin(2 * Mp * DEG)
        - 0.110 * std::sin(D * DEG);
    eclairement = (1.0 + std::cos(i * DEG)) / 2.0;
    croissante = D < 180.0;
}

}  // namespace

// Élongation Lune-Soleil en longitude (degrés, 0 = nouvelle lune, 180 = pleine lune).
// Longitude de la Lune : principaux termes de Meeus (table 47.A) ; Soleil : Meeus chap. 25.
// Précision de l'ordre de quelques minutes sur l'heure des phases.
double elongation(time_t utc) {
    const double jd = utc / 86400.0 + 2440587.5;
    const double T = (jd - 2451545.0) / 36525.0;
    const double Lp = 218.3164477 + 481267.88123421 * T;
    const double D = norm360(297.8501921 + 445267.1114034 * T) * DEG;
    const double M = norm360(357.5291092 + 35999.0502909 * T) * DEG;
    const double Mp = norm360(134.9633964 + 477198.8675055 * T) * DEG;
    const double F = norm360(93.2720950 + 483202.0175233 * T) * DEG;
    const double E = 1.0 - 0.002516 * T;
    const double lune = Lp + 6.288774 * std::sin(Mp) + 1.274027 * std::sin(2 * D - Mp) + 0.658314 * std::sin(2 * D)
        + 0.213618 * std::sin(2 * Mp) - 0.185116 * E * std::sin(M) - 0.114332 * std::sin(2 * F)
        + 0.058793 * std::sin(2 * D - 2 * Mp) + 0.057066 * E * std::sin(2 * D - M - Mp)
        + 0.053322 * std::sin(2 * D + Mp) + 0.045758 * E * std::sin(2 * D - M) - 0.040923 * E * std::sin(M - Mp)
        - 0.034720 * std::sin(D) - 0.030383 * E * std::sin(M + Mp) + 0.015327 * std::sin(2 * D - 2 * F)
        - 0.012528 * std::sin(Mp + 2 * F) + 0.010980 * std::sin(Mp - 2 * F) + 0.010675 * std::sin(4 * D - Mp)
        + 0.010034 * std::sin(3 * Mp) + 0.008548 * std::sin(4 * D - 2 * Mp) - 0.007888 * E * std::sin(2 * D + M - Mp)
        - 0.006766 * E * std::sin(2 * D + M) - 0.005163 * std::sin(D - Mp) + 0.004987 * E * std::sin(D + M)
        + 0.004036 * E * std::sin(2 * D - M + Mp) + 0.003994 * std::sin(2 * D + 2 * Mp) + 0.003861 * std::sin(4 * D)
        + 0.003665 * std::sin(2 * D - 3 * Mp) - 0.002689 * E * std::sin(M - 2 * Mp);
    const double L0 = 280.46646 + 36000.76983 * T;
    const double C = (1.914602 - 0.004817 * T) * std::sin(M) + 0.019993 * std::sin(2 * M) + 0.000289 * std::sin(3 * M);
    const double soleil = L0 + C - 0.00569;  // aberration (la nutation s'annule dans la différence)
    return norm360(lune - soleil);
}

long jourLocal(time_t utc, int decalage) {
    return static_cast<long>(std::floor((utc + decalage) / 86400.0));
}


struct tm heureLocale(time_t utc, int decalageUtc) {
    time_t t = utc + decalageUtc;
    struct tm r {};
    gmtime_r(&t, &r);
    return r;
}

Lune calculerLune(time_t utc, int decalageUtc) {
    Lune l;
    phase(utc, l.eclairement, l.croissante);

    // Recherche heure par heure du prochain maximum et du prochain minimum d'éclairement.
    double prec = l.eclairement;
    bool montant = l.croissante;
    bool pleineTrouvee = false, nouvelleTrouvee = false;
    for (int h = 1; h <= 24 * 31 && !(pleineTrouvee && nouvelleTrouvee); ++h) {
        double k;
        bool c;
        phase(utc + h * 3600, k, c);
        if (montant && k < prec) {  // on vient de passer le maximum
            if (!pleineTrouvee) {
                l.joursAvantPleine = static_cast<int>(jourLocal(utc + (h - 1) * 3600, decalageUtc) - jourLocal(utc, decalageUtc));
                pleineTrouvee = true;
            }
            montant = false;
        } else if (!montant && k > prec) {  // on vient de passer le minimum
            if (!nouvelleTrouvee) {
                l.joursAvantNouvelle = static_cast<int>(jourLocal(utc + (h - 1) * 3600, decalageUtc) - jourLocal(utc, decalageUtc));
                nouvelleTrouvee = true;
            }
            montant = true;
        }
        prec = k;
    }
    return l;
}

std::string nomPhase(const Lune& l) {
    const double k = l.eclairement;
    // La veille de la pleine lune, l'éclairement dépasse déjà 97 % : on attend le jour J.
    if (k < 0.03 && (l.croissante || l.joursAvantNouvelle == 0 || k < 0.005)) return "Nouvelle lune";
    if (k > 0.97 && (!l.croissante || l.joursAvantPleine == 0 || k > 0.995)) return "Pleine lune";
    if (l.croissante) {
        if (k < 0.45) return "Premier croissant";
        if (k < 0.55) return "Premier quartier";
        return "Gibbeuse croissante";
    }
    if (k < 0.45) return "Dernier croissant";
    if (k < 0.55) return "Dernier quartier";
    return "Gibbeuse décroissante";
}

int phasesPrincipales(time_t debut, time_t fin, PhaseLune* sortie, int max) {
    int n = 0;
    double prec = elongation(debut);
    for (time_t t = debut + 3600; t <= fin && n < max; t += 3600) {
        const double e = elongation(t);
        for (int q = 0; q < 4; ++q) {
            const double cible = q * 90.0;
            const double a = norm360(prec - cible), b = norm360(e - cible);
            if (a > 270.0 && b < 90.0) {  // la cible est franchie dans cette heure
                time_t lo = t - 3600, hi = t;
                while (hi - lo > 30) {
                    const time_t mi = lo + (hi - lo) / 2;
                    if (norm360(elongation(mi) - cible) > 180.0) lo = mi; else hi = mi;
                }
                if (n < max) sortie[n++] = {q, hi};
            }
        }
        prec = e;
    }
    return n;
}

double ageLune(time_t utc) {
    // jours écoulés depuis la dernière nouvelle lune (recherche en arrière, au plus 31 jours)
    PhaseLune p[8];
    const int n = phasesPrincipales(utc - 31L * 86400, utc, p, 8);
    for (int i = n - 1; i >= 0; --i)
        if (p[i].type == 0) return (utc - p[i].t) / 86400.0;
    return 0;
}
