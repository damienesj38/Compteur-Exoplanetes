#include "fiches.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "astro.h"
#include "dessins.h"
#include "logo_escale.h"
#include "miniatures.h"
#include "polices.h"

namespace {

std::string dateHeure(time_t utc, int dec) {
    struct tm t = heureLocale(utc, dec);
    char b[48];
    snprintf(b, sizeof b, "%s %d %s à %02d:%02d", JOURS_COURTS[t.tm_wday], t.tm_mday, MOIS_COURTS[t.tm_mon], t.tm_hour,
             t.tm_min);
    return b;
}

std::string virgule(float v) {
    char b[16];
    snprintf(b, sizeof b, "%.1f", v);
    std::string s = b;
    for (char& ch : s)
        if (ch == '.') ch = ',';
    return s;
}

void boutonRetour(Canevas& c) {
    c.fillSmoothRoundRect(RETOUR_X, RETOUR_Y, RETOUR_L, RETOUR_H, 8, C(0x1F3A5C));
    texte(c, "Retour", RETOUR_X + RETOUR_L / 2, RETOUR_Y + 10, S17, coul::BLANC, CENTRE);
}

void enTete(Canevas& c, const std::string& titre, uint32_t couleur) {
    c.fillScreen(C(coul::FOND));
    etiquette(c, titre, 24, 20, B24, couleur, 3);
    c.drawFastHLine(0, 63, 800, C(coul::LIGNE));
    boutonRetour(c);
}

// ------------------------------------------------------------------ Kp

const uint32_t COULEURS_KP[9] = {0x2FBF71, 0x3DDC84, 0x7BE07A, 0xB5E853, 0xFFD36B,
                                 0xFF9F43, 0xFF7A45, 0xFF4D5E, 0xE040FB};

const char* verdictKp(float kp) {
    if (kp < 4) return "Calme : pas d'aurore visible en France.";
    if (kp < 5) return "Activité agitée : pas d'aurore attendue en France.";
    if (kp < 7) return "Orage magnétique : aurores possibles en Scandinavie et en Écosse, très peu probables chez nous.";
    if (kp < 8) return "Orage fort : aurores possibles dans le nord de la France, surtout en photo, en regardant vers le nord.";
    return "Orage très fort : aurores possibles dans toute la France. Regarde vers le nord !";
}

// Scène de montagnes sous un ciel d'aurore, dont l'intensité suit le Kp.
void sceneAurore(Canevas& c, int x0, int y0, int w, int h, float kp, int image) {
    for (int y = 0; y < h; ++y)
        c.drawFastHLine(x0, y0 + y, w, C(melange(0x020409, 0x0A1630, static_cast<float>(y) / h)));
    ciel(c, x0 + 4, y0 + 4, w - 8, h * 2 / 3, 46, 7);
    const float f = std::min(1.0f, std::max(0.06f, (kp - 2.0f) / 6.0f));  // intensité 0,06 à 1
    const int horizon = y0 + h - 46;
    const float ph = image * 0.55f;
    for (int x = 0; x < w; x += 2) {
        const float u = static_cast<float>(x) / w;
        const float onde = 0.55f + 0.25f * std::sin(u * 9.0f + ph) + 0.20f * std::sin(u * 23.0f - ph * 1.7f);
        const int haut = static_cast<int>((h - 70) * f * onde);
        for (int k = 0; k < haut; k += 2) {
            const float t = static_cast<float>(k) / std::max(1, haut);
            uint32_t col = t < 0.65f ? melange(0x52FFA8, 0x2DE07A, t / 0.65f) : melange(0x2DE07A, 0xC060FF, (t - 0.65f) / 0.35f);
            const float a = (1.0f - t) * (0.35f + 0.65f * f);
            c.fillRect(x0 + x, horizon - k, 2, 2,
                       C(melange(melange(0x020409, 0x0A1630, static_cast<float>(horizon - k - y0) / h), col, a)));
        }
    }
    // Silhouette de montagnes
    const int pts[] = {0, 30, 40, 12, 75, 26, 110, 4, 150, 22, 190, 10, 230, 28, 270, 14, 310, 30, 356, 18};
    for (int i = 0; i + 3 < static_cast<int>(sizeof pts / sizeof pts[0]); i += 2) {
        const int xa = x0 + pts[i] * w / 356, ya = horizon + pts[i + 1] - 6;
        const int xb = x0 + pts[i + 2] * w / 356, yb = horizon + pts[i + 3] - 6;
        c.fillTriangle(xa, ya, xb, yb, xa, y0 + h, C(0x05070C));
        c.fillTriangle(xb, yb, xb, y0 + h, xa, y0 + h, C(0x05070C));
    }
    c.drawRoundRect(x0, y0, w, h, 8, C(coul::LIGNE));
}

}  // namespace

void animerAurores(Canevas& c, const DonneesCompteur& d, int image) {
    if (d.kp < 0) return;
    sceneAurore(c, 410, AURORE_Y0, 366, AURORE_Y1 - AURORE_Y0 - 1, std::max(d.kp, d.kpMax24), image);
}

void logoEscale(Canevas& c, int x, int y, uint32_t col, uint32_t fond) {
    for (int j = 0; j < LOGO_H; ++j)
        for (int i = 0; i < LOGO_L; ++i) {
            const int k = j * LOGO_L + i;
            const int a = (k & 1) ? (LOGO_MASQUE[k >> 1] & 0x0F) : (LOGO_MASQUE[k >> 1] >> 4);
            if (a) c.drawPixel(x + i, y + j, C(melange(fond, col, a / 15.0f)));
        }
}

uint32_t couleurKp(float kp) {
    return COULEURS_KP[std::min(8, std::max(0, static_cast<int>(kp)))];
}

void pastilleKp(Canevas& c, int xDroite, int y, float kp) {
    if (kp < 0) return;
    const std::string s = "KP " + std::to_string(static_cast<int>(std::lround(kp)));
    c.setFont(police(B12));
    const int w = c.textWidth(s.c_str()) + 14;
    const uint32_t col = couleurKp(kp);
    c.fillSmoothRoundRect(xDroite - w, y, w, 18, 9, C(melange(coul::FOND, col, 0.22f)));
    c.drawRoundRect(xDroite - w, y, w, 18, 9, C(col));
    texte(c, s, xDroite - w / 2, y + 3, B12, col, CENTRE);
}

void ficheAurores(Canevas& c, const DonneesCompteur& d, const Meteo& m, time_t maintenant, int image) {
    enTete(c, "AURORES · ACTIVITÉ GÉOMAGNÉTIQUE", 0x52FFA8);
    if (d.kp < 0) {
        texte(c, "Indice Kp indisponible pour le moment", 400, 220, S21, coul::GRIS, CENTRE);
        return;
    }
    // Jauge 0 à 9
    const int cx = 205, cy = 300, r1 = 108, r2 = 150;
    for (int i = 0; i < 9; ++i) {
        const float a0 = 180.0f + i * 20.0f + 1.0f, a1 = 180.0f + (i + 1) * 20.0f - 1.0f;
        const uint32_t col = i < d.kp ? COULEURS_KP[i] : melange(coul::FOND, COULEURS_KP[i], 0.28f);
        c.fillArc(cx, cy, r1, r2, a0, a1, C(col));
        const float am = (180.0f + i * 20.0f) * M_PI / 180.0f;
        texte(c, std::to_string(i), cx + std::cos(am) * (r2 + 14), cy + std::sin(am) * (r2 + 14) - 7, B12, coul::GRIS, CENTRE);
    }
    texte(c, "9", cx + r2 + 14, cy - 7, B12, coul::GRIS, CENTRE);
    const float an = (180.0f + std::min(9.0f, d.kp) * 20.0f) * M_PI / 180.0f;
    // Repère sur l'arc (pas d'aiguille, pour laisser la valeur lisible)
    c.drawWideLine(cx + std::cos(an) * (r1 - 12), cy + std::sin(an) * (r1 - 12), cx + std::cos(an) * (r2 + 6),
                   cy + std::sin(an) * (r2 + 6), 3.0f, C(coul::BLANC));
    c.fillSmoothCircle(cx + std::cos(an) * (r1 - 12), cy + std::sin(an) * (r1 - 12), 5, C(coul::BLANC));
    const std::string v = virgule(d.kp);
    const int vw = segments(c, v, 0, 0, 30, 52, 7, 0, true, true, false);
    segments(c, v, cx - vw / 2, cy - 72, 30, 52, 7, couleurKp(d.kp));
    etiquette(c, "KP ACTUEL", cx, cy + 6, B15, coul::GRIS, 2, CENTRE);

    // Scène et prévision
    animerAurores(c, d, image);
    const float prev = std::max(d.kp, d.kpMax24);
    etiquette(c, "PRÉVISION 24 H", 410, 318, B15, coul::GRIS, 2);
    texte(c, "Kp max " + virgule(prev), 776, 314, B18, couleurKp(prev), DROITE);
    texteMultiligne(c, verdictKp(prev), 410, 344, 366, S17, couleurKp(prev), 21, 3);
    texteMultiligne(c, "Le Kp mesure l'agitation du champ magnétique terrestre, de 0 (calme) à 9 (tempête extrême).",
                    24, 360, 360, S16, coul::GRIS, 19, 3);
    texte(c, "Données NOAA SWPC · indice planétaire Kp, mis à jour chaque heure · seuils indicatifs pour la France",
          24, 452, B12, coul::GRIS_FONCE);
}


void ficheLune(Canevas& c, const Meteo& m, time_t maintenant) {
    const int dec = m.decalageUtc;
    struct tm lt = heureLocale(maintenant, dec);
    enTete(c, "LUNE · " + majuscules(std::string(MOIS_LONGS[lt.tm_mon]) + " " + std::to_string(lt.tm_year + 1900)),
           coul::JAUNE);

    // La Lune ce soir
    Lune l = calculerLune(maintenant, dec);
    {
        const double el = elongation(maintenant);
        luneRealiste(c, 200, 146, 68, std::sin(el * M_PI / 180), 0, -std::cos(el * M_PI / 180), 0.07f, coul::FOND);
    }
    texte(c, nomPhase(l), 200, 222, S21, coul::BLANC, CENTRE);
    char b[64];
    snprintf(b, sizeof b, "Éclairée à %d %% · âge %s jours", static_cast<int>(std::lround(l.eclairement * 100)),
             virgule(static_cast<float>(ageLune(maintenant))).c_str());
    texte(c, b, 200, 248, S16, coul::GRIS, CENTRE);
    {   // bouton vers le schéma « Pourquoi cette phase ? »
        const char* t = "Pourquoi cette phase ?";
        c.setFont(police(B15));
        const int tw = c.textWidth(t) + 40, x0 = 200 - tw / 2;
        c.fillSmoothRoundRect(x0, 272, tw, 28, 12, C(melange(coul::FOND, coul::JAUNE, 0.18f)));
        c.fillTriangle(x0 + 14, 280, x0 + 14, 292, x0 + 24, 286, C(coul::JAUNE));
        texte(c, t, x0 + 30, 278, B15, coul::JAUNE);
    }
    etiquette(c, "PROCHAINES PHASES", 24, 318, B15, coul::JAUNE, 2);
    texte(c, "calendrier : Lune à 21 h", 390, 319, B12, coul::GRIS_FONCE, DROITE);
    static const char* const NOMS[4] = {"Nouvelle lune", "Premier quartier", "Pleine lune", "Dernier quartier"};
    PhaseLune p[6];
    const int n = phasesPrincipales(maintenant, maintenant + 40L * 86400, p, 6);
    for (int i = 0; i < std::min(n, 4); ++i) {
        const int y = 342 + i * 32;
        const double kk = p[i].type == 0 ? 0 : p[i].type == 2 ? 1 : 0.5;
        lune(c, 36, y + 9, 9, kk, p[i].type == 1);
        texte(c, NOMS[p[i].type], 54, y, S16, coul::BLANC);
        texte(c, dateHeure(p[i].t, dec), 390, y + 1, S14, coul::GRIS, DROITE);
    }

    // Calendrier du mois (semaines du lundi au dimanche)
    const int gx = 410, gy = 76, cw = 54;
    static const char* const INITIALES[7] = {"L", "M", "M", "J", "V", "S", "D"};
    for (int j = 0; j < 7; ++j) texte(c, INITIALES[j], gx + j * cw + cw / 2, gy, B15, coul::GRIS, CENTRE);
    struct tm premier = lt;
    premier.tm_mday = 1;
    const time_t minuitLocal = maintenant + dec - ((lt.tm_hour * 3600L + lt.tm_min * 60L + lt.tm_sec)) -
                               (lt.tm_mday - 1) * 86400L;  // 1er du mois à 0 h, heure locale exprimée en « UTC + dec »
    const int col0 = ((heureLocale(minuitLocal - dec, dec).tm_wday) + 6) % 7;
    static const int JOURS_MOIS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int nbJours = JOURS_MOIS[lt.tm_mon];
    const int an = lt.tm_year + 1900;
    if (lt.tm_mon == 1 && ((an % 4 == 0 && an % 100 != 0) || an % 400 == 0)) nbJours = 29;
    const int nbLignes = (col0 + nbJours + 6) / 7;
    const int ch = std::min(60, 380 / nbLignes);
    PhaseLune pm[8];
    const int npm = phasesPrincipales(minuitLocal - dec - 3600, minuitLocal - dec + nbJours * 86400L, pm, 8);
    for (int jour = 1; jour <= nbJours; ++jour) {
        const int idx = col0 + jour - 1, colonne = idx % 7, ligne = idx / 7;
        const int x = gx + colonne * cw, y = gy + 22 + ligne * ch;
        const time_t soir = minuitLocal - dec + (jour - 1) * 86400L + 21 * 3600L;  // 21 h locale
        const Lune lj = calculerLune(soir, dec);
        const bool aujourdhui = jour == lt.tm_mday;
        c.fillSmoothRoundRect(x + 2, y + 2, cw - 4, ch - 4, 8, C(aujourdhui ? 0x2A2410 : coul::CASE));
        if (aujourdhui) c.drawRoundRect(x + 2, y + 2, cw - 4, ch - 4, 8, C(coul::JAUNE));
        texte(c, std::to_string(jour), x + 8, y + 6, B12, aujourdhui ? coul::JAUNE : coul::GRIS);
        lune(c, x + cw / 2 + 3, y + ch / 2 + 6, ch >= 58 ? 14 : 12, lj.eclairement, lj.croissante);
        for (int i = 0; i < npm; ++i) {
            if (heureLocale(pm[i].t, dec).tm_mday == jour && heureLocale(pm[i].t, dec).tm_mon == lt.tm_mon) {
                static const char* const AB[4] = {"NL", "PQ", "PL", "DQ"};
                texte(c, AB[pm[i].type], x + cw - 8, y + 6, B12, coul::JAUNE, DROITE);
            }
        }
    }
}

void ficheLancements(Canevas& c, const DonneesCompteur& d, const Meteo& m, time_t maintenant) {
    const int dec = m.decalageUtc;
    enTete(c, "LANCEMENTS", coul::CORAIL);
    // Lancements à venir
    const Lancement* liste[NB_LANCEMENTS];
    int n = 0;
    for (int i = 0; i < d.nbLancements; ++i)
        if (d.lancements[i].net > maintenant - 1800) liste[n++] = &d.lancements[i];
    if (n == 0) {
        texte(c, "Aucun lancement connu pour l'instant", 400, 200, S21, coul::GRIS, CENTRE);
    } else {
        const Lancement& la = *liste[0];
        c.fillSmoothRoundRect(16, 74, 492, 340, 10, C(coul::CASE));
        iconeFusee(c, 30, 88, coul::CORAIL);
        etiquette(c, "PROCHAIN", 54, 91, B15, coul::CORAIL, 2);
        texteLimite(c, la.fuseeComplete.empty() ? la.fusee : la.fuseeComplete, 30, 118, 462, B24, coul::BLANC);
        texteLimite(c, la.mission, 30, 150, 462, S21, coul::CYAN);
        const long s = static_cast<long>(la.net - maintenant);
        if (s > 0) compteRebours(c, s, 30, 182, 462, 44, coul::CORAIL);
        else etiquette(c, "DÉCOLLAGE !", 30, 190, B24, coul::ORANGE, 2);
        texte(c, dateHeure(la.net, dec), 30, 234, S16, coul::BLANC);
        texte(c, la.statut, 492, 234, S16, la.statut == "Feu vert" ? coul::VERT : coul::ORANGE, DROITE);
        std::string ligne1 = la.operateur;
        std::string ligne2 = la.lieu + (la.pasDeTir.empty() ? "" : " · " + la.pasDeTir);
        std::string ligne3 = la.typeMission + (la.typeMission.empty() || la.orbite.empty() ? "" : " · ") + la.orbite;
        texteLimite(c, ligne1, 30, 256, 462, S16, coul::GRIS);
        if (!la.pays.empty()) {
            drapeau(c, 30, 280, 27, 18, la.pays);
            texteLimite(c, ligne2, 66, 278, 426, S16, coul::GRIS);
        } else {
            texteLimite(c, ligne2, 30, 278, 462, S16, coul::GRIS);
        }
        texteLimite(c, ligne3, 30, 300, 462, S16, coul::BLANC);
        if (!la.descriptionEn.empty())
            texteMultiligne(c, "EN · " + la.descriptionEn, 30, 330, 462, S14, coul::GRIS_FONCE, 17, 4);

        etiquette(c, "ENSUITE", 526, 80, B15, coul::CORAIL, 2);
        for (int i = 1; i < std::min(n, 5); ++i) {
            const int y = 106 + (i - 1) * 76;
            const Lancement& x = *liste[i];
            c.drawFastHLine(526, y - 6, 254, C(coul::LIGNE));
            texteLimite(c, x.fusee, 526, y, 254, S17, coul::BLANC);
            texteLimite(c, x.mission, 526, y + 22, 254, S16, coul::CYAN);
            const int dx = x.pays.empty() ? 0 : 28;
            if (dx) drapeau(c, 526, y + 46, 21, 14, x.pays);
            texteLimite(c, x.lieu + " · " + dateHeure(x.net, dec), 526 + dx, y + 44, 254 - dx, S14, coul::GRIS);
        }
    }
    // Humains dans l'espace
    c.drawFastHLine(0, 424, 800, C(coul::LIGNE));
    etiquette(c, "HUMAINS DANS L'ESPACE", 24, 444, B15, coul::CYAN, 2);
    if (d.espaceTotal == VALEUR_ABSENTE) {
        texte(c, "indisponible", 300, 442, S16, coul::GRIS);
    } else {
        const int sw = segments(c, std::to_string(d.espaceTotal), 280, 432, 20, 36, 5, coul::CYAN);
        std::string st;
        for (int i = 0; i < d.nbStations; ++i)
            st += (i ? " · " : "") + d.stations[i].nom + " " + std::to_string(d.stations[i].equipage);
        texteLimite(c, st, 280 + sw + 18, 442, 776 - 298 - sw, S17, coul::BLANC);
    }
}

// ------------------------------------------------------------------ Astronautes

void ficheAstronautes(Canevas& c, const DonneesCompteur& d) {
    enTete(c, "HUMAINS DANS L'ESPACE", coul::CYAN);
    if (d.espaceTotal == VALEUR_ABSENTE || d.nbStations == 0) {
        texte(c, "Données indisponibles pour le moment", 400, 220, S21, coul::GRIS, CENTRE);
        return;
    }
    const int sw = segments(c, std::to_string(d.espaceTotal), 0, 0, 20, 36, 5, 0, true, true, false);
    segments(c, std::to_string(d.espaceTotal), RETOUR_X - 24 - sw, 16, 20, 36, 5, coul::CYAN);
    const int n = std::min(d.nbStations, 3);
    const int colL = 800 / n;
    for (int s = 0; s < n; ++s) {
        const Station& st = d.stations[s];
        const int x0 = s * colL, cx = x0 + colL / 2;
        if (s) c.drawFastVLine(x0, 72, 400, C(coul::LIGNE));
        const bool tiangong = st.nom.find("Tiangong") != std::string::npos;
        if (tiangong) dessinTiangong(c, cx, 114, 132);
        else if (st.nom == "ISS") dessinISS(c, cx, 112, std::min(200, colL - 60));
        else c.fillSmoothCircle(cx, 112, 20, C(coul::GRIS_FONCE));
        etiquette(c, majuscules(st.nom == "ISS" ? "Station spatiale internationale" : st.nom), cx, 162, B15,
                  coul::CYAN, 1, CENTRE);
        texte(c, std::to_string(st.equipage) + (st.equipage > 1 ? " personnes à bord" : " personne à bord"), cx, 180,
              S14, coul::GRIS, CENTRE);
        if (st.nbAstronautes == 0) continue;
        const int pas = std::min(38, 254 / st.nbAstronautes);
        for (int i = 0; i < st.nbAstronautes; ++i) {
            const Astronaute& a = st.astronautes[i];
            const int y = 204 + i * pas, x = x0 + 22;
            drapeau(c, x, y + 3, 30, 20, a.pays);
            texteLimite(c, a.nom, x + 40, y, colL - 70, S17, a.role == "Commandant" ? coul::JAUNE : coul::BLANC);
            std::string sous = a.agence;
            if (a.jours >= 0) sous += (sous.empty() ? "" : " · ") + std::to_string(a.jours) + (a.jours > 1 ? " jours" : " jour");
            if (pas >= 34) texteLimite(c, sous, x + 40, y + 19, colL - 70, S14, coul::GRIS);
        }
    }
    texte(c, "Équipages en cours selon Launch Library 2 (The Space Devs) · en jaune : commandant", 24, 464, B12,
          coul::GRIS_FONCE);
}

// ------------------------------------------------------------------ Dernières exoplanètes

void ficheExoplanetes(Canevas& c, const DonneesCompteur& d) {
    enTete(c, "DERNIÈRES EXOPLANÈTES AJOUTÉES", coul::CYAN);
    if (d.nbExoRecentes == 0) {
        texte(c, "Liste indisponible pour le moment", 400, 220, S21, coul::GRIS, CENTRE);
        return;
    }
    const int pas = 38;
    for (int i = 0; i < d.nbExoRecentes; ++i) {
        const ExoRecente& p = d.exoRecentes[i];
        const int y = 74 + i * pas, x0 = 62;
        if (i) c.drawFastHLine(16, y - 4, 768, C(coul::LIGNE));
        planeteType(c, 36, y + 15, 14, p.type, coul::FOND);
        c.setFont(police(B18));
        const int nw = std::min(300, static_cast<int>(c.textWidth(p.nom.c_str())));
        texteLimite(c, p.nom, x0, y, 300, B18, coul::CYAN);
        texteLimite(c, p.methode, x0 + nw + 12, y + 2, 560 - nw - 12 - x0, S14, coul::GRIS);
        // Distance en années-lumière, à droite
        if (p.distanceAl > 0) {
            char b[40];
            if (p.distanceAl >= 1000) snprintf(b, sizeof b, "%d %03d années-lumière", p.distanceAl / 1000, p.distanceAl % 1000);
            else snprintf(b, sizeof b, "%d années-lumière", p.distanceAl);
            texte(c, b, 784, y + 1, S16, coul::BLANC, DROITE);
        } else {
            texte(c, "distance inconnue", 784, y + 2, S14, coul::GRIS_FONCE, DROITE);
        }
        if (p.ajoutee.size() >= 10)
            texte(c, "ajoutée le " + p.ajoutee.substr(8, 2) + "/" + p.ajoutee.substr(5, 2), 784, y + 20, S14,
                  coul::GRIS_FONCE, DROITE);
        texteLimite(c, p.description, x0, y + 19, 600, S14, 0xD6DCE6);
    }
    texte(c, "Source : " + (d.exoSource.empty() ? std::string("exoplanet.eu") : d.exoSource) +
                 " · type et description déduits de la taille, de la masse et de la période",
          24, 462, B12, coul::GRIS_FONCE);
}

// ------------------------------------------------------------------ Chiffre du jour

void ficheChiffre(Canevas& c, const DonneesCompteur& d) {
    enTete(c, "CHIFFRE DU JOUR", coul::VIOLET);
    if (d.chiffreValeur.empty()) {
        texte(c, "Indisponible pour le moment", 400, 220, S21, coul::GRIS, CENTRE);
        return;
    }
    int cw = 44, ch = 76, ce = 10;
    int largeur = segments(c, d.chiffreValeur, 0, 0, cw, ch, ce, 0, true, true, false);
    if (largeur > 520) {
        const float k = 520.0f / largeur;
        cw = static_cast<int>(cw * k);
        ch = static_cast<int>(ch * k);
        ce = std::max(5, static_cast<int>(ce * k));
        largeur = segments(c, d.chiffreValeur, 0, 0, cw, ch, ce, 0, true, true, false);
    }
    c.setFont(police(S21));
    const int uw = std::min(220, static_cast<int>(c.textWidth(d.chiffreUnite.c_str())));
    const int x0 = 400 - (largeur + 14 + uw) / 2;
    segments(c, d.chiffreValeur, x0, 84 + (76 - ch), cw, ch, ce, coul::VIOLET);
    texteLimite(c, d.chiffreUnite, x0 + largeur + 14, 84 + 76 - 26, 230, S21, 0xE9DCFF);
    etiquette(c, majuscules(d.chiffreLegende), 400, 182, B15, coul::VIOLET, 1, CENTRE);
    int y = 212;
    if (!d.chiffreTexte.empty()) y += texteMultiligne(c, d.chiffreTexte, 60, y, 680, S21, coul::BLANC, 26, 3) + 14;
    if (!d.chiffreExplication.empty())
        texteMultiligne(c, d.chiffreExplication, 60, y, 680, S17, coul::GRIS, 22, (452 - y) / 22);
}

// ------------------------------------------------------------------ YouTube

void ficheYoutube(Canevas& c, const DonneesCompteur& d) {
    c.fillScreen(C(coul::FOND));
    logoEscale(c, 24, 10, 0xE6EAF2, coul::FOND);
    c.drawFastHLine(0, 63, 800, C(coul::LIGNE));
    boutonRetour(c);
    c.fillSmoothRoundRect(222, 22, 34, 24, 7, C(0xFF0033));
    c.fillTriangle(234, 28, 234, 40, 245, 34, C(0xFFFFFF));
    if (d.nbVideos == 0) {
        texte(c, "Aucune émission pour le moment", 400, 200, S21, coul::GRIS, CENTRE);
        texteMultiligne(c, "Indique l'adresse de la chaîne dans config/reglages.json (rubrique youtube) sur GitHub.", 120,
                        236, 560, S16, coul::GRIS_FONCE, 20, 2);
        return;
    }
    // Mosaïque 3 × 3 des dernières émissions
    constexpr int MW = 182, MH = 102, PX = 192, PY = 128, X0 = 12, Y0 = 72;
    for (int i = 0; i < std::min(d.nbVideos, 9); ++i) {
        const Video& v = d.videos[i];
        const int x = X0 + (i % 3) * PX, y = Y0 + (i / 3) * PY;
        const Miniature* m = miniature(v.id);
        bool dessinee = false;
        if (m && !m->illisible) {
            dessinee = m->petite ? c.drawJpg(m->jpg, m->taille, x, y, MW, MH)
                                 : c.drawJpg(m->jpg, m->taille, x, y, MW, MH, 0, 0, MW / 320.0f, MH / 180.0f);
            if (!dessinee) m->illisible = true;
        }
        if (!dessinee) {
            c.fillRect(x, y, MW, MH, C(0x1A2436));
            texteMultiligne(c, v.titre, x + 8, y + 8, MW - 16, S14, coul::GRIS, 17, 5);
        }
        c.drawRect(x, y, MW, MH, C(0x2A3446));
        texteLimite(c, v.titre, x, y + MH + 4, MW, S14, 0xD6DCE6);
    }
    // QR code vers la page des vidéos de la chaîne
    c.drawFastVLine(590, 72, 396, C(coul::LIGNE));
    const std::string url = d.urlChaine.empty() ? std::string("https://www.youtube.com") : d.urlChaine;
    c.fillSmoothRoundRect(606, 96, 178, 178, 10, C(0xFFFFFF));
    c.qrcode(url.c_str(), 615, 105, 160, 3);
    texte(c, "Toutes nos émissions", 695, 292, S17, coul::BLANC, CENTRE);
    texteMultiligne(c, "Scanne le code avec ton téléphone pour ouvrir la chaîne YouTube.", 606, 320, 178, S14,
                    coul::GRIS, 17, 4);
    int ok = 0, echecs = 0;
    etatMiniatures(ok, echecs);
    if (ok < std::min(d.nbVideos, 9)) {
        char b[64];
        snprintf(b, sizeof b, "Miniatures : %d/%d chargées%s", ok, std::min(d.nbVideos, 9), echecs ? " (nouvel essai)" : "");
        texte(c, b, 695, 452, B12, coul::GRIS_FONCE, CENTRE);
    }
}

// ------------------------------------------------------------------ Pourquoi cette phase ?

namespace {
// Lune vue du dessus : la moitié tournée vers le Soleil (à gauche) est éclairée.
void luneDessus(Canevas& c, int x, int y, int r) {
    c.fillSmoothCircle(x, y, r, C(0x1F2638));
    c.fillArc(x, y, 0, r, 90, 270, C(0xF2EAD2));
}
}  // namespace

void schemaLune(Canevas& c, const Meteo& m, time_t maintenant, bool page) {
    const double e = elongation(maintenant);  // angle Soleil-Terre-Lune vu du pôle Nord, 0 à 360°
    const double k = (1 - std::cos(e * M_PI / 180)) / 2;
    const Lune l = calculerLune(maintenant, m.decalageUtc);
    if (page) {
        c.fillScreen(C(coul::FOND));
        etiquette(c, "LA LUNE AUJOURD'HUI · POURQUOI CETTE PHASE ?", 24, 20, B24, coul::JAUNE, 3);
        c.drawFastHLine(0, 63, 800, C(coul::LIGNE));
    } else {
        enTete(c, "POURQUOI CETTE PHASE ?", coul::JAUNE);
    }
    ciel(c, 0, SCHEMA_Y0 + 4, 800, SCHEMA_Y1 - SCHEMA_Y0 - 8, 60, 23);
    c.setClipRect(0, SCHEMA_Y0 + 1, 150, SCHEMA_Y1 - SCHEMA_Y0 - 1);  // le halo ne déborde pas sur le titre
    soleilRealiste(c, -70, 197, 135, coul::FOND);
    c.clearClipRect();
    texte(c, "Soleil", 8, 306, B12, 0xFFD36B);
    for (int i = 0; i < 5; ++i) {  // rayons du Soleil
        const int y = 105 + i * 46;
        c.drawFastHLine(152, y, 40, C(0x6B5A2A));
        c.fillTriangle(192, y - 4, 192, y + 4, 199, y, C(0x6B5A2A));
    }
    // Orbite vue au-dessus du pôle Nord : la Lune tourne dans le sens inverse des aiguilles d'une montre
    const int cx = 360, cy = 197, R = 112, rl = 19;
    for (int a = 0; a < 360; a += 4) c.drawPixel(cx + R * std::cos(a * M_PI / 180), cy + R * std::sin(a * M_PI / 180), C(0x3A4A68));
    c.fillTriangle(cx + R - 6, cy - 46, cx + R + 6, cy - 46, cx + R, cy - 58, C(0x3A4A68));  // sens de rotation
    // Repères des quatre phases principales (à l'intérieur de l'orbite)
    static const char* const REPERES[4] = {"Nouvelle lune", "Premier quartier", "Pleine lune", "Dernier quartier"};
    for (int i = 0; i < 4; ++i) {
        const double a = i * 90.0;
        double d = std::fabs(std::fmod(e - a + 540, 360) - 180);
        if (d < 28) continue;  // la Lune du jour est à cet endroit
        const int px = cx - (R - 4) * std::cos(a * M_PI / 180), py = cy + (R - 4) * std::sin(a * M_PI / 180);
        c.fillSmoothCircle(px, py, 4, C(0x55627A));
        const int tx = i == 0 ? px + 10 : i == 2 ? px - 10 : px;
        const int ty = i == 1 ? py - 22 : i == 3 ? py + 8 : py - 7;
        texte(c, REPERES[i], tx, ty, B12, 0x7F8AA0, i == 0 ? GAUCHE : i == 2 ? DROITE : CENTRE);
    }
    terreDessus(c, cx, cy, 30, coul::FOND);
    texte(c, "Terre", cx, cy + 36, B12, coul::GRIS, CENTRE);
    const int mx = cx - R * std::cos(e * M_PI / 180), my = cy + R * std::sin(e * M_PI / 180);
    for (int i = 0; i < 20; i += 2)  // ligne de visée Terre -> Lune
        c.drawLine(cx + (mx - cx) * i / 20, cy + (my - cy) * i / 20, cx + (mx - cx) * (i + 1) / 20,
                   cy + (my - cy) * (i + 1) / 20, C(0x2E5A70));
    luneRealiste(c, mx, my, rl, -1, 0, 0, 0.05f, coul::FOND);  // vue du dessus : éclairée par la gauche
    const double vers = std::atan2(cy - my, cx - mx) * 180 / M_PI;  // direction Lune -> Terre
    const float debutArc = static_cast<float>(std::fmod(vers - 90 + 720, 360));
    c.fillArc(mx, my, rl + 3, rl + 6, debutArc, debutArc + 180, C(coul::CYAN));
    // étiquette « Lune aujourd'hui » à l'extérieur de l'orbite
    const int lx = cx - (R + rl + 26) * std::cos(e * M_PI / 180), ly = cy + (R + rl + 22) * std::sin(e * M_PI / 180);
    texte(c, "Lune", lx, ly - 8, B15, 0xF2EAD2, CENTRE);
    // Ce qu'on voit depuis la Terre
    luneRealiste(c, 668, 156, 68, std::sin(e * M_PI / 180), 0, -std::cos(e * M_PI / 180), 0.07f, coul::FOND);
    texte(c, "Vue depuis la Terre", 668, 234, S16, coul::BLANC, CENTRE);
    char b[16];
    snprintf(b, sizeof b, "%d %%", static_cast<int>(std::lround(k * 100)));
    texte(c, b, 668, 258, B24, coul::JAUNE, CENTRE);
    texte(c, nomPhase(l), 668, 292, S16, coul::GRIS, CENTRE);

    texteMultiligne(c, "Le Soleil éclaire toujours la moitié de la Lune tournée vers lui. Depuis la Terre, on ne voit que "
                       "la moitié tournée vers nous (arc bleu) : la part éclairée qu'on aperçoit dépend de la place de la "
                       "Lune sur son orbite, qu'elle parcourt en 29,5 jours.", 24, 340, 752, S17, coul::BLANC, 22, 4);
    texte(c, "Vue au-dessus du pôle Nord, distances pas à l'échelle : le Soleil est environ 400 fois plus loin que la Lune.",
          24, 452, B12, coul::GRIS_FONCE);
    if (page) pointsPage(c, 748, 464, 3);
}

void ficheLuneSchema(Canevas& c, const Meteo& m, time_t maintenant) { schemaLune(c, m, maintenant, false); }

// ------------------------------------------------------------------ Événements du ciel

namespace {
long joursCivils(int a, int m, int j) {  // jours depuis le 1er janvier 1970 (calendrier grégorien)
    a -= m <= 2;
    const long ere = (a >= 0 ? a : a - 399) / 400;
    const long ae = a - ere * 400;
    const long aj = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + j - 1;
    const long ee = ae * 365 + ae / 4 - ae / 100 + aj;
    return ere * 146097 + ee - 719468;
}

struct LigneCiel {
    long jour = 0;          // jours depuis 1970 (date locale)
    int minutes = -1;       // heure locale en minutes, -1 si sans heure
    std::string type, titre, detail;
    bool nuit = false;
    double k = 0;           // Lune : éclairement
};

uint32_t couleurType(const std::string& t) {
    if (t == "eclipse") return 0xFF9F43;
    if (t == "meteores") return 0x7FD3FF;
    if (t == "planete") return 0xFFB86B;
    if (t == "conjonction") return 0xC9A7FF;
    if (t == "saison") return 0xFFD36B;
    return 0xF2EAD2;  // Lune
}

bool contient(const std::string& s, const char* m) { return s.find(m) != std::string::npos; }

// Grand titre de la case, lisible de loin
std::string categorie(const LigneCiel& l) {
    if (l.type == "lune") return l.k > 0.5 ? "PLEINE LUNE" : "NOUVELLE LUNE";
    if (l.type == "meteores") return "ÉTOILES FILANTES";
    if (l.type == "eclipse") return contient(l.titre, "Lune") ? "ÉCLIPSE DE LUNE" : "ÉCLIPSE DE SOLEIL";
    if (l.type == "conjonction") return "CONJONCTION";
    if (l.type == "saison") {
        if (contient(l.titre, "plus près")) return "PÉRIHÉLIE";
        if (contient(l.titre, "plus loin")) return "APHÉLIE";
        return contient(l.titre, "olstice") ? "SOLSTICE" : "ÉQUINOXE";
    }
    if (contient(l.titre, "opposition")) return "OPPOSITION";
    return "PLANÈTE VISIBLE";
}

// Planètes citées dans le titre, dans l'ordre où elles apparaissent
int planetesCitees(const std::string& t, Astre* out, bool& lune) {
    struct Nom { const char* n; Astre a; };
    static const Nom NOMS[] = {{"Mercure", Astre::Mercure}, {"Vénus", Astre::Venus}, {"Mars", Astre::Mars},
                               {"Jupiter", Astre::Jupiter}, {"Saturne", Astre::Saturne}};
    lune = contient(t, "Lune");
    size_t pos[5];
    int n = 0;
    for (const Nom& x : NOMS) {
        const size_t p = t.find(x.n);
        if (p == std::string::npos) continue;
        int i = n++;
        while (i > 0 && pos[i - 1] > p) { pos[i] = pos[i - 1]; out[i] = out[i - 1]; --i; }
        pos[i] = p;
        out[i] = x.a;
    }
    return n;
}

void etoilesFilantes(Canevas& c, int cx, int cy, uint32_t fond) {
    static const int T[4][3] = {{-40, -36, 56}, {-8, -44, 66}, {-44, -2, 46}, {4, -10, 60}};  // départ et longueur
    for (const auto& t : T) {
        const int x0 = cx + t[0], y0 = cy + t[1], L = t[2];
        for (int i = 0; i < L; ++i) {  // traînée qui s'éclaircit vers la tête
            const float f = static_cast<float>(i) / L;
            const int x = x0 + i * 7 / 10, y = y0 + i * 7 / 10;
            c.drawPixel(x, y, C(melange(fond, 0xBFE8FF, f * f)));
            c.drawPixel(x + 1, y, C(melange(fond, 0x7FD3FF, f * f * 0.6f)));
            c.drawPixel(x, y + 1, C(melange(fond, 0x7FD3FF, f * f * 0.4f)));
        }
        const int hx = x0 + L * 7 / 10, hy = y0 + L * 7 / 10;
        c.fillSmoothCircle(hx, hy, 4, C(0xE6F7FF));
        c.fillSmoothCircle(hx, hy, 2, C(0xFFFFFF));
    }
}

void saison(Canevas& c, int cx, int cy, int r, uint32_t fond) {
    // Soleil posé sur l'horizon
    c.setClipRect(cx - 2 * r, cy - 2 * r, 4 * r, 2 * r + 10);
    soleilRealiste(c, cx, cy + 10, r, fond);
    c.clearClipRect();
    c.fillRect(cx - 2 * r, cy + 10, 4 * r, 3, C(0x5A6A88));
}

void pictoEvenement(Canevas& c, int cx, int cy, const LigneCiel& l, uint32_t fond) {
    if (l.type == "lune") {
        if (l.k > 0.5) luneRealiste(c, cx, cy, 38, 0, 0, 1, 0.1f, fond);
        else luneRealiste(c, cx, cy, 38, 0, 0, -1, 0.14f, fond);  // nouvelle lune : à peine visible
        return;
    }
    if (l.type == "meteores") { etoilesFilantes(c, cx, cy, fond); return; }
    if (l.type == "eclipse") {
        if (contient(l.titre, "Lune")) eclipseLune(c, cx, cy, 38, fond);
        else eclipseSoleil(c, cx, cy, 30, contient(l.titre, "annulaire"), fond);
        return;
    }
    if (l.type == "saison") {
        const bool pres = contient(l.titre, "plus près"), loin = contient(l.titre, "plus loin");
        if (pres || loin) {  // la Terre au plus près ou au plus loin du Soleil
            soleilRealiste(c, cx - 50, cy, 26, fond);
            const int tx = cx + (pres ? 20 : 58);
            for (int x = cx - 14; x < tx - 14; x += 6) c.drawPixel(x, cy, C(0x55627A));
            terreDessus(c, tx, cy, 13, fond);
        } else {
            saison(c, cx, cy, 30, fond);
        }
        return;
    }
    Astre p[5];
    bool lune = false;
    const int n = planetesCitees(l.titre, p, lune);
    if (l.type == "planete" && n > 0) {
        planeteRealiste(c, cx, cy, p[0] == Astre::Saturne ? 22 : 38, p[0], fond);
        return;
    }
    // Conjonction : les astres rapprochés côte à côte
    if (lune && contient(l.titre, "Pléiades")) {  // la Lune et l'amas des Pléiades
        static const int8_t P[7][3] = {{20, -30, 3}, {34, -22, 4}, {28, -12, 3}, {44, -34, 3}, {48, -18, 2}, {38, -40, 2}, {54, -28, 2}};
        for (const auto& e : P) {
            c.fillSmoothCircle(cx + e[0], cy + e[1], e[2] + 3, C(melange(fond, 0x6FA8FF, 0.25f)));
            c.fillSmoothCircle(cx + e[0], cy + e[1], e[2], C(0xDDEBFF));
        }
        luneRealiste(c, cx - 22, cy + 8, 30, -0.6f, -0.2f, 0.77f, 0.1f, fond);
        return;
    }
    if (lune && n == 1) {
        luneRealiste(c, cx - 18, cy + 6, 32, -0.6f, -0.2f, 0.77f, 0.1f, fond);
        planeteRealiste(c, cx + 36, cy - 22, p[0] == Astre::Saturne ? 8 : 15, p[0], fond);
    } else if (lune && n >= 2) {
        luneRealiste(c, cx - 22, cy + 10, 28, 0.95f, 0, -0.3f, 0.12f, fond);  // fin croissant
        planeteRealiste(c, cx + 18, cy - 22, 13, p[0], fond);
        planeteRealiste(c, cx + 42, cy + 4, 11, p[1], fond);
    } else if (n <= 1 && (lune || n == 1)) {  // un astre (Lune ou planète) près d'une étoile brillante
        const bool rouge = contient(l.titre, "Antarès") || contient(l.titre, "Aldébaran");
        const uint32_t ce = rouge ? 0xFF9A6A : 0xDDEBFF;
        const int ex = cx + 34, ey = cy - 20;
        for (int i = 4; i >= 1; --i) c.fillSmoothCircle(ex, ey, 3 + i * 3, C(melange(fond, ce, 0.08f * (5 - i))));
        c.drawFastHLine(ex - 16, ey, 33, C(melange(fond, ce, 0.6f)));
        c.drawFastVLine(ex, ey - 16, 33, C(melange(fond, ce, 0.6f)));
        c.fillSmoothCircle(ex, ey, 4, C(0xFFFFFF));
        if (lune) luneRealiste(c, cx - 18, cy + 8, 30, -0.6f, -0.2f, 0.77f, 0.1f, fond);
        else planeteRealiste(c, cx - 16, cy + 8, p[0] == Astre::Saturne ? 13 : 24, p[0], fond);
    } else if (n >= 2) {
        planeteRealiste(c, cx - 18, cy + 8, p[0] == Astre::Saturne ? 12 : 26, p[0], fond);
        planeteRealiste(c, cx + 26, cy - 16, p[1] == Astre::Saturne ? 10 : 18, p[1], fond);
    } else {
        etoile(c, cx, cy, 20, fond);
    }
}

void texteCentreLimite(Canevas& c, const std::string& s, int cx, int y, int largeur, Police p, uint32_t col) {
    c.setFont(police(p));
    const int w = c.textWidth(s.c_str());
    if (w <= largeur) texte(c, s, cx, y, p, col, CENTRE);
    else texteLimite(c, s, cx - largeur / 2, y, largeur, p, col);
}
}  // namespace

void pageEvenements(Canevas& c, const DonneesCompteur& d, const Meteo& m, time_t maintenant) {
    const int dec = m.decalageUtc;
    c.fillScreen(C(coul::FOND));
    etiquette(c, "ÉVÉNEMENTS DU CIEL À NE PAS RATER", 24, 18, B24, 0xC9A7FF, 3);
    c.drawFastHLine(0, 58, 800, C(coul::LIGNE));
    const struct tm auj = heureLocale(maintenant, dec);
    const long aujourdhui = joursCivils(auj.tm_year + 1900, auj.tm_mon + 1, auj.tm_mday);

    std::vector<LigneCiel> lignes;
    for (int i = 0; i < d.nbEvenements; ++i) {
        const Evenement& e = d.evenements[i];
        int a = 0, mo = 0, j = 0, h = -1, mi = 0;
        if (sscanf(e.date.c_str(), "%d-%d-%d", &a, &mo, &j) != 3) continue;
        LigneCiel l;
        l.jour = joursCivils(a, mo, j);
        if (l.jour < aujourdhui) continue;
        if (sscanf(e.heure.c_str(), "%d:%d", &h, &mi) == 2) l.minutes = h * 60 + mi;
        l.type = e.type;
        l.titre = e.titre;
        l.detail = e.detail;
        l.nuit = e.nuit;
        if (l.type == "lune") l.k = contient(l.titre, "leine") ? 1 : 0;  // pleine ou nouvelle lune remarquable
        lignes.push_back(l);
    }
    // Nouvelles et pleines lunes, calculées par l'écran
    PhaseLune p[12];
    const int n = phasesPrincipales(maintenant - 86400, maintenant + 120L * 86400, p, 12);
    for (int i = 0; i < n; ++i) {
        if (p[i].type != 0 && p[i].type != 2) continue;
        const struct tm t = heureLocale(p[i].t, dec);
        LigneCiel l;
        l.jour = joursCivils(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
        if (l.jour < aujourdhui) continue;
        // Pas de doublon avec une éclipse le même jour ou la veille (pleine lune : éclipse de Lune ; nouvelle lune : de Soleil)
        bool eclipse = false;
        for (const LigneCiel& e : lignes)
            if ((e.type == "eclipse" && std::labs(e.jour - l.jour) <= 1 && (contient(e.titre, "Lune") == (p[i].type == 2))) ||
                (e.type == "lune" && e.jour == l.jour))  // déjà dans le calendrier, avec plus de détails
                eclipse = true;
        if (eclipse) continue;
        l.minutes = t.tm_hour * 60 + t.tm_min;
        l.type = "lune";
        l.k = p[i].type == 2 ? 1 : 0;
        l.titre = p[i].type == 2 ? "Pleine lune" : "Nouvelle lune";
        l.detail = p[i].type == 2 ? "La Lune se lève vers le coucher du Soleil et éclaire le ciel toute la nuit."
                                  : "Pas de Lune dans le ciel de la nuit : le moment idéal pour la Voie lactée et les galaxies.";
        lignes.push_back(l);
    }
    std::stable_sort(lignes.begin(), lignes.end(), [](const LigneCiel& x, const LigneCiel& y) {
        return x.jour != y.jour ? x.jour < y.jour : (x.minutes < 0 ? 1200 : x.minutes) < (y.minutes < 0 ? 1200 : y.minutes);
    });

    if (lignes.empty()) {
        texte(c, d.ok ? "Aucun événement à venir pour le moment" : "Données pas encore reçues", 400, 220, S21, coul::GRIS, CENTRE);
    }
    // Six grandes cases (3 en haut, 3 en bas) : pictogramme, type en gros, nom et date
    const int cw = 250, chh = 190, gx = 14, gy = 66, ecart = 11, ecartY = 7;
    for (size_t i = 0; i < lignes.size() && i < 6; ++i) {
        const LigneCiel& l = lignes[i];
        const int x = gx + static_cast<int>(i % 3) * (cw + ecart), y = gy + static_cast<int>(i / 3) * (chh + ecartY);
        const uint32_t col = couleurType(l.type);
        const uint32_t fond = 0x0B111C;
        c.fillSmoothRoundRect(x, y, cw, chh, 14, C(fond));
        c.drawRoundRect(x, y, cw, chh, 14, C(melange(fond, col, 0.35f)));
        const int cx = x + cw / 2;
        pictoEvenement(c, cx, y + 52, l, fond);
        // Type d'événement, en gros
        const std::string cat = categorie(l);
        c.setFont(police(B28));
        const Police pc = c.textWidth(cat.c_str()) <= cw - 14 ? B28 : B24;
        texte(c, cat, cx, y + 97, pc, col, CENTRE);
        const bool phaseCalculee = l.type == "lune" && l.titre.size() < 16;  // « Pleine lune », « Nouvelle lune »
        texteCentreLimite(c, phaseCalculee ? (l.k > 0.5 ? "La Lune éclaire toute la nuit" : "Nuit noire, idéale pour observer")
                                           : l.titre,
                          cx, y + 129, cw - 20, S16, coul::BLANC);
        // Date et compte à rebours
        const time_t midi = static_cast<time_t>(l.jour) * 86400 + 12 * 3600;
        struct tm dt;
        gmtime_r(&midi, &dt);
        std::string date = std::string(JOURS_COURTS[dt.tm_wday]) + " " + std::to_string(dt.tm_mday) + " " + MOIS_COURTS[dt.tm_mon];
        if (l.nuit) {
            const time_t lendemain = midi + 86400;
            struct tm d2;
            gmtime_r(&lendemain, &d2);
            date = "nuit du " + std::to_string(dt.tm_mday) + " au " + std::to_string(d2.tm_mday) + " " + MOIS_COURTS[d2.tm_mon];
        } else if (l.minutes >= 0) {
            date += " · " + std::to_string(l.minutes / 60) + " h " + (l.minutes % 60 < 10 ? "0" : "") + std::to_string(l.minutes % 60);
        }
        const long dj = l.jour - aujourdhui;
        const std::string quand = dj == 0 ? (l.nuit ? "CETTE NUIT" : "AUJOURD'HUI") : dj == 1 ? (l.nuit ? "DEMAIN SOIR" : "DEMAIN")
                                                                                          : "J-" + std::to_string(dj);
        c.fillSmoothRoundRect(x + 8, y + 153, cw - 16, 30, 10, C(melange(fond, col, 0.16f)));
        c.setFont(police(B15));
        const int qw = c.textWidth(quand.c_str());
        texteLimite(c, date, x + 18, y + 159, cw - 46 - qw, B15, coul::BLANC);
        texte(c, quand, x + cw - 18, y + 159, B15, dj <= 7 ? coul::JAUNE : col, DROITE);
    }
    texte(c, "Sources : astrofiles, IMO, IMCCE, NASA, NAOJ, go-astronomy · heures de Paris", 24, 462, B12, coul::GRIS_FONCE);
    pointsPage(c, 748, 468, 4);
}
