#include "fiches.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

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

void miniSchemaLune(Canevas& c, time_t maintenant, int image) {
    const int x0 = MINI_X0, y0 = MINI_Y0, w = MINI_X1 - MINI_X0, h = MINI_Y1 - MINI_Y0;
    // La Lune part de la nouvelle lune et rejoint sa place du jour
    const double f = std::min(1.0, static_cast<double>(image) / IMAGES_SCHEMA_LUNE);
    const double lisse = f < 0.5 ? 2 * f * f : 1 - std::pow(-2 * f + 2, 2) / 2;
    const double e = elongation(maintenant) * lisse;
    const double k = (1 - std::cos(e * M_PI / 180)) / 2;
    c.fillSmoothRoundRect(x0, y0, w, h, 12, C(coul::CASE));
    c.setClipRect(x0 + 1, y0 + 1, w - 2, h - 2);
    ciel(c, x0 + 6, y0 + 26, w - 12, h - 32, 26, 23);
    soleilRealiste(c, x0 - 50, y0 + 116, 84, coul::CASE);
    c.clearClipRect();
    etiquette(c, "POURQUOI CETTE PHASE ?", x0 + 14, y0 + 8, B12, coul::JAUNE, 2);
    texte(c, "touche pour agrandir", x0 + w - 12, y0 + 9, B12, coul::GRIS_FONCE, DROITE);
    for (int i = 0; i < 3; ++i) {  // rayons du Soleil
        const int y = y0 + 76 + i * 40;
        c.drawFastHLine(x0 + 48, y, 34, C(0x6B5A2A));
        c.fillTriangle(x0 + 82, y - 4, x0 + 82, y + 4, x0 + 88, y, C(0x6B5A2A));
    }
    const int cx = x0 + 190, cy = y0 + 116, R = 70, rl = 11;
    for (int a = 0; a < 360; a += 6) c.drawPixel(cx + R * std::cos(a * M_PI / 180), cy + R * std::sin(a * M_PI / 180), C(0x3A4A68));
    terreDessus(c, cx, cy, 17, coul::CASE);
    const int mx = cx - R * std::cos(e * M_PI / 180), my = cy + R * std::sin(e * M_PI / 180);
    luneRealiste(c, mx, my, rl, -1, 0, 0, 0.06f, coul::CASE);
    const double vers = std::atan2(cy - my, cx - mx) * 180 / M_PI;
    const float debutArc = static_cast<float>(std::fmod(vers - 90 + 720, 360));
    c.fillArc(mx, my, rl + 2, rl + 4, debutArc, debutArc + 180, C(coul::CYAN));
    // Ce qu'on voit depuis la Terre
    luneRealiste(c, x0 + 330, cy - 10, 38, std::sin(e * M_PI / 180), 0, -std::cos(e * M_PI / 180), 0.08f, coul::CASE);
    char b[12];
    snprintf(b, sizeof b, "%d %%", static_cast<int>(std::lround(k * 100)));
    texte(c, b, x0 + 330, cy + 36, B15, coul::JAUNE, CENTRE);
    texte(c, "vue de la Terre", x0 + 330, cy + 58, B12, coul::GRIS, CENTRE);
}

void ficheLune(Canevas& c, const Meteo& m, time_t maintenant, int image) {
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
    miniSchemaLune(c, maintenant, image);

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

void ficheLuneSchema(Canevas& c, const Meteo& m, time_t maintenant, int image, bool complet) {
    const double eNow = elongation(maintenant);
    // Animation : la Lune part de la dernière nouvelle lune et rejoint sa place du jour
    const double f = std::min(1.0, static_cast<double>(image) / IMAGES_SCHEMA_LUNE);
    const double lisse = f < 0.5 ? 2 * f * f : 1 - std::pow(-2 * f + 2, 2) / 2;
    const double e = eNow * lisse;
    const double k = (1 - std::cos(e * M_PI / 180)) / 2;

    if (complet) {  // cadre, texte, ciel étoilé et Soleil : dessinés une fois
        enTete(c, "POURQUOI CETTE PHASE ?", coul::JAUNE);
        ciel(c, 0, SCHEMA_Y0 + 4, 150, SCHEMA_Y1 - SCHEMA_Y0 - 8, 12, 11);
        c.setClipRect(0, SCHEMA_Y0 + 1, 150, SCHEMA_Y1 - SCHEMA_Y0 - 1);  // le halo ne déborde pas sur le titre
        soleilRealiste(c, -70, 197, 135, coul::FOND);
        c.clearClipRect();
        texte(c, "Soleil", 8, 306, B12, 0xFFD36B);
        texteMultiligne(c, "Le Soleil éclaire toujours la moitié de la Lune qui lui fait face. Depuis la Terre, on ne "
                           "voit que la moitié tournée vers nous (arc bleu) : la part éclairée qu'on aperçoit dépend de la "
                           "place de la Lune sur son orbite.", 24, 340, 752, S17, coul::BLANC, 22, 4);
        texte(c, "Vue au-dessus du pôle Nord. En réalité, le Soleil est environ 400 fois plus loin que la Lune. Touche pour rejouer.",
              24, 452, B12, coul::GRIS_FONCE);
    }
    // Zone animée (à droite du Soleil)
    c.fillRect(150, SCHEMA_Y0 + 1, 650, SCHEMA_Y1 - SCHEMA_Y0 - 1, C(coul::FOND));
    ciel(c, 150, SCHEMA_Y0 + 4, 650, SCHEMA_Y1 - SCHEMA_Y0 - 8, 45, 23);  // étoiles fixes (même graine)
    for (int i = 0; i < 5; ++i) {  // rayons du Soleil
        const int y = 104 + i * 46;
        c.drawFastHLine(150, y, 46, C(0x6B5A2A));
        c.fillTriangle(196, y - 4, 196, y + 4, 203, y, C(0x6B5A2A));
    }
    const int cx = 330, cy = 197, R = 108, rl = 17;
    for (int a = 0; a < 360; a += 4) c.drawPixel(cx + R * std::cos(a * M_PI / 180), cy + R * std::sin(a * M_PI / 180), C(0x3A4A68));
    terreDessus(c, cx, cy, 27, coul::FOND);
    texte(c, "Terre", cx, cy + 32, B12, coul::GRIS, CENTRE);
    // Lune sur son orbite (sens inverse des aiguilles d'une montre, Soleil à gauche)
    const int mx = cx - R * std::cos(e * M_PI / 180), my = cy + R * std::sin(e * M_PI / 180);
    for (int i = 0; i < 20; i += 2)
        c.drawLine(cx + (mx - cx) * i / 20, cy + (my - cy) * i / 20, cx + (mx - cx) * (i + 1) / 20,
                   cy + (my - cy) * (i + 1) / 20, C(0x2E5A70));
    luneRealiste(c, mx, my, rl, -1, 0, 0, 0.05f, coul::FOND);  // vue du dessus : éclairée par la gauche
    const double vers = std::atan2(cy - my, cx - mx) * 180 / M_PI;  // direction Lune -> Terre
    const float debutArc = static_cast<float>(std::fmod(vers - 90 + 720, 360));
    c.fillArc(mx, my, rl + 3, rl + 6, debutArc, debutArc + 180, C(coul::CYAN));
    texte(c, "Lune", mx, my - rl - 24, B12, 0xF2EAD2, CENTRE);
    // Ce qu'on voit depuis la Terre
    const float se = std::sin(e * M_PI / 180), ce = -std::cos(e * M_PI / 180);
    luneRealiste(c, 650, 160, 62, se, 0, ce, 0.07f, coul::FOND);
    texte(c, "Vue depuis la Terre", 650, 236, S16, coul::BLANC, CENTRE);
    char b[16];
    snprintf(b, sizeof b, "%d %%", static_cast<int>(std::lround(k * 100)));
    texte(c, b, 650, 262, B24, coul::JAUNE, CENTRE);
    if (f >= 1) {
        const Lune l = calculerLune(maintenant, m.decalageUtc);
        texte(c, "aujourd'hui · " + nomPhase(l), 650, 296, S14, coul::GRIS, CENTRE);
    }
}
