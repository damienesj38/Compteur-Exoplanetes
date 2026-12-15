#include "dessins.h"

#include <cmath>

#include "polices.h"

namespace {

void bandesH(Canevas& c, int x, int y, int w, int h, std::initializer_list<uint32_t> cols) {
    const int n = cols.size();
    int i = 0;
    for (uint32_t col : cols) {
        const int y0 = y + h * i / n, y1 = y + h * (i + 1) / n;
        c.fillRect(x, y0, w, y1 - y0, C(col));
        ++i;
    }
}

void bandesV(Canevas& c, int x, int y, int w, int h, std::initializer_list<uint32_t> cols) {
    const int n = cols.size();
    int i = 0;
    for (uint32_t col : cols) {
        const int x0 = x + w * i / n, x1 = x + w * (i + 1) / n;
        c.fillRect(x0, y, x1 - x0, h, C(col));
        ++i;
    }
}

// Croix scandinave (croix décalée vers la hampe).
void croixNordique(Canevas& c, int x, int y, int w, int h, uint32_t fond, uint32_t croix, uint32_t interieur = 0,
                   bool double_ = false) {
    c.fillRect(x, y, w, h, C(fond));
    const int e = std::max(2, h / 4), cx = x + w * 5 / 14;
    c.fillRect(cx - e / 2, y, e, h, C(croix));
    c.fillRect(x, y + h / 2 - e / 2, w, e, C(croix));
    if (double_) {
        const int e2 = std::max(1, e / 2);
        c.fillRect(cx - e2 / 2, y, e2, h, C(interieur));
        c.fillRect(x, y + h / 2 - e2 / 2, w, e2, C(interieur));
    }
}

void etoile5(Canevas& c, float cx, float cy, float r, uint32_t col) {
    float px[10], py[10];
    for (int i = 0; i < 10; ++i) {
        const float a = -M_PI / 2 + i * M_PI / 5;
        const float rr = (i % 2) ? r * 0.40f : r;
        px[i] = cx + std::cos(a) * rr;
        py[i] = cy + std::sin(a) * rr;
    }
    for (int i = 0; i < 10; ++i) {
        const int j = (i + 1) % 10;
        c.fillTriangle(cx, cy, px[i], py[i], px[j], py[j], C(col));
    }
}

void croissant(Canevas& c, float cx, float cy, float r, uint32_t col, uint32_t fond, float decal) {
    c.fillSmoothCircle(cx, cy, r, C(col));
    c.fillSmoothCircle(cx + r * decal, cy, r * 0.8f, C(fond));
}

void unionJack(Canevas& c, int x, int y, int w, int h) {
    c.fillRect(x, y, w, h, C(0x012169));
    const float e = std::max(1.5f, h / 6.0f);
    c.setClipRect(x, y, w, h);
    c.drawWideLine(x, y, x + w, y + h, e, C(0xFFFFFF));
    c.drawWideLine(x + w, y, x, y + h, e, C(0xFFFFFF));
    c.drawWideLine(x, y, x + w, y + h, e / 3, C(0xC8102E));
    c.drawWideLine(x + w, y, x, y + h, e / 3, C(0xC8102E));
    const int b = std::max(2, h / 3), r = std::max(1, h / 5);
    c.fillRect(x + w / 2 - b / 2, y, b, h, C(0xFFFFFF));
    c.fillRect(x, y + h / 2 - b / 2, w, b, C(0xFFFFFF));
    c.fillRect(x + w / 2 - r / 2, y, r, h, C(0xC8102E));
    c.fillRect(x, y + h / 2 - r / 2, w, r, C(0xC8102E));
    c.clearClipRect();
}

}  // namespace

void drapeau(Canevas& c, int x, int y, int w, int h, const std::string& p) {
    const uint32_t ROUGE = 0xD52B1E, BLANC = 0xFFFFFF, BLEU = 0x0033A0, VERT = 0x007A3D, NOIR = 0x101010,
                   JAUNE = 0xFFCD00;
    if (p == "US") {
        for (int i = 0; i < 13; ++i)
            c.fillRect(x, y + h * i / 13, w, h * (i + 1) / 13 - h * i / 13, C(i % 2 ? BLANC : 0xB22234));
        const int cw = w * 2 / 5, chh = h * 7 / 13;
        c.fillRect(x, y, cw, chh, C(0x3C3B6E));
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i < 5; ++i)
                c.drawPixel(x + 2 + i * (cw - 4) / 4, y + 2 + j * (chh - 4) / 3, C(BLANC));
    } else if (p == "RU") bandesH(c, x, y, w, h, {BLANC, 0x0039A6, ROUGE});
    else if (p == "CN") {
        c.fillRect(x, y, w, h, C(0xEE1C25));
        etoile5(c, x + w * 0.17f, y + h * 0.28f, h * 0.17f, 0xFFDE00);
        for (int i = 0; i < 4; ++i)
            etoile5(c, x + w * (0.33f + (i == 1 || i == 2) * 0.04f), y + h * (0.12f + i * 0.13f), h * 0.06f, 0xFFDE00);
    } else if (p == "JP") {
        c.fillRect(x, y, w, h, C(BLANC));
        c.fillSmoothCircle(x + w / 2, y + h / 2, h * 0.3f, C(0xBC002D));
    } else if (p == "CA") {
        c.fillRect(x, y, w, h, C(BLANC));
        c.fillRect(x, y, w / 4, h, C(ROUGE));
        c.fillRect(x + w - w / 4, y, w / 4, h, C(ROUGE));
        const float mx = x + w / 2.0f, my = y + h / 2.0f, r = h * 0.32f;
        c.fillTriangle(mx, my - r, mx - r, my + r * 0.3f, mx + r, my + r * 0.3f, C(ROUGE));
        c.fillTriangle(mx - r * 0.6f, my - r * 0.2f, mx + r * 0.6f, my - r * 0.2f, mx, my + r * 0.7f, C(ROUGE));
        c.fillRect(mx - 1, my + r * 0.5f, 2, r * 0.5f, C(ROUGE));
    } else if (p == "FR") bandesV(c, x, y, w, h, {0x0055A4, BLANC, 0xEF4135});
    else if (p == "IT") bandesV(c, x, y, w, h, {0x009246, BLANC, 0xCE2B37});
    else if (p == "BE") bandesV(c, x, y, w, h, {NOIR, 0xFDDA24, 0xEF3340});
    else if (p == "IE") bandesV(c, x, y, w, h, {0x169B62, BLANC, 0xFF883E});
    else if (p == "RO") bandesV(c, x, y, w, h, {0x002B7F, 0xFCD116, 0xCE1126});
    else if (p == "MX") bandesV(c, x, y, w, h, {0x006847, BLANC, 0xCE1126});
    else if (p == "DE") bandesH(c, x, y, w, h, {NOIR, 0xDD0000, 0xFFCE00});
    else if (p == "NL") bandesH(c, x, y, w, h, {0xAE1C28, BLANC, 0x21468B});
    else if (p == "LU") bandesH(c, x, y, w, h, {0xED2939, BLANC, 0x00A1DE});
    else if (p == "HU") bandesH(c, x, y, w, h, {0xCE2939, BLANC, 0x477050});
    else if (p == "AT") bandesH(c, x, y, w, h, {0xED2939, BLANC, 0xED2939});
    else if (p == "BG") bandesH(c, x, y, w, h, {BLANC, 0x00966E, 0xD62612});
    else if (p == "LT") bandesH(c, x, y, w, h, {0xFDB913, 0x006A44, 0xC1272D});
    else if (p == "EE") bandesH(c, x, y, w, h, {0x0072CE, NOIR, BLANC});
    else if (p == "UA") bandesH(c, x, y, w, h, {0x0057B7, 0xFFD700});
    else if (p == "PL") bandesH(c, x, y, w, h, {BLANC, 0xDC143C});
    else if (p == "ES") {
        bandesH(c, x, y, w, h, {0xAA151B, 0xF1BF00, 0xF1BF00, 0xAA151B});
    } else if (p == "CZ") {
        bandesH(c, x, y, w, h, {BLANC, 0xD7141A});
        c.fillTriangle(x, y, x, y + h, x + w / 2, y + h / 2, C(0x11457E));
    } else if (p == "SE") croixNordique(c, x, y, w, h, 0x006AA7, 0xFECC00);
    else if (p == "DK") croixNordique(c, x, y, w, h, 0xC8102E, BLANC);
    else if (p == "FI") croixNordique(c, x, y, w, h, BLANC, 0x002F6C);
    else if (p == "NO") croixNordique(c, x, y, w, h, 0xBA0C2F, BLANC, 0x00205B, true);
    else if (p == "CH") {
        c.fillRect(x, y, w, h, C(ROUGE));
        const int a = h / 2, e = std::max(2, h / 6);
        c.fillRect(x + w / 2 - e / 2, y + h / 2 - a / 2, e, a, C(BLANC));
        c.fillRect(x + w / 2 - a / 2, y + h / 2 - e / 2, a, e, C(BLANC));
    } else if (p == "GB") unionJack(c, x, y, w, h);
    else if (p == "AU" || p == "NZ") {
        c.fillRect(x, y, w, h, C(0x012169));
        unionJack(c, x, y, w / 2, h / 2);
        const uint32_t e = p == "AU" ? BLANC : 0xC8102E;
        etoile5(c, x + w * 0.25f, y + h * 0.75f, h * 0.12f, BLANC);
        etoile5(c, x + w * 0.75f, y + h * 0.25f, h * 0.08f, e);
        etoile5(c, x + w * 0.75f, y + h * 0.78f, h * 0.08f, e);
        etoile5(c, x + w * 0.88f, y + h * 0.45f, h * 0.07f, e);
    } else if (p == "IN") {
        bandesH(c, x, y, w, h, {0xFF9933, BLANC, 0x138808});
        c.drawCircle(x + w / 2, y + h / 2, std::max(2, h / 7), C(0x000080));
    } else if (p == "PK") {
        c.fillRect(x, y, w, h, C(0x01411C));
        c.fillRect(x, y, w / 4, h, C(BLANC));
        croissant(c, x + w * 0.6f, y + h * 0.5f, h * 0.3f, BLANC, 0x01411C, 0.35f);
        etoile5(c, x + w * 0.72f, y + h * 0.36f, h * 0.1f, BLANC);
    } else if (p == "TR") {
        c.fillRect(x, y, w, h, C(0xE30A17));
        croissant(c, x + w * 0.38f, y + h * 0.5f, h * 0.28f, BLANC, 0xE30A17, 0.3f);
        etoile5(c, x + w * 0.58f, y + h * 0.5f, h * 0.12f, BLANC);
    } else if (p == "AE") {
        bandesH(c, x + w / 4, y, w - w / 4, h, {0x00732F, BLANC, NOIR});
        c.fillRect(x, y, w / 4, h, C(0xFF0000));
    } else if (p == "SA") {
        c.fillRect(x, y, w, h, C(0x006C35));
        c.fillRect(x + w / 5, y + h * 2 / 5, w * 3 / 5, std::max(1, h / 10), C(BLANC));
        c.fillRect(x + w / 5, y + h * 3 / 5 + 1, w * 3 / 5, 1, C(BLANC));
    } else if (p == "KZ") {
        c.fillRect(x, y, w, h, C(0x00AFCA));
        c.fillSmoothCircle(x + w / 2, y + h * 0.45f, h * 0.2f, C(0xFEC50C));
    } else if (p == "BY") {
        bandesH(c, x, y, w, h, {0xC8313E, 0xC8313E, 0x4AA657});
        c.fillRect(x, y, std::max(2, w / 9), h, C(BLANC));
    } else if (p == "IL") {
        c.fillRect(x, y, w, h, C(BLANC));
        c.fillRect(x, y + h / 8, w, std::max(1, h / 9), C(0x0038B8));
        c.fillRect(x, y + h - h / 8 - std::max(1, h / 9), w, std::max(1, h / 9), C(0x0038B8));
        const float mx = x + w / 2.0f, my = y + h / 2.0f, r = h * 0.2f;
        c.drawTriangle(mx, my - r, mx - r * 0.87f, my + r / 2, mx + r * 0.87f, my + r / 2, C(0x0038B8));
        c.drawTriangle(mx, my + r, mx - r * 0.87f, my - r / 2, mx + r * 0.87f, my - r / 2, C(0x0038B8));
    } else if (p == "BR") {
        c.fillRect(x, y, w, h, C(0x009C3B));
        c.fillTriangle(x + 3, y + h / 2, x + w / 2, y + 2, x + w - 3, y + h / 2, C(0xFFDF00));
        c.fillTriangle(x + 3, y + h / 2, x + w / 2, y + h - 2, x + w - 3, y + h / 2, C(0xFFDF00));
        c.fillSmoothCircle(x + w / 2, y + h / 2, h * 0.22f, C(0x002776));
    } else if (p == "KR") {
        c.fillRect(x, y, w, h, C(BLANC));
        const float r = h * 0.24f;
        c.fillArc(x + w / 2, y + h / 2, 0, r, 180, 360, C(0xCD2E3A));
        c.fillArc(x + w / 2, y + h / 2, 0, r, 0, 180, C(0x0047A0));
    } else if (p == "VN") {
        c.fillRect(x, y, w, h, C(0xDA251D));
        etoile5(c, x + w / 2.0f, y + h / 2.0f, h * 0.3f, 0xFFFF00);
    } else if (p == "MN") {
        bandesV(c, x, y, w, h, {0xC4272F, 0x015197, 0xC4272F});
    } else {
        c.fillRect(x, y, w, h, C(0x3A4458));
        texte(c, p.empty() ? "?" : p, x + w / 2, y + h / 2 - 6, B12, BLANC, CENTRE);
    }
    c.drawRect(x, y, w, h, C(0x5A6478));
    (void)JAUNE;
    (void)VERT;
    (void)BLEU;
}

// ------------------------------------------------------------------ Stations

namespace {
const uint32_t MODULE = 0xC9CED8, MODULE_OMBRE = 0x7D8594, PANNEAU = 0xC8902E, PANNEAU_CLAIR = 0xE6B04A,
               RADIATEUR = 0xE8ECF2, PANNEAU_BLEU = 0x2C4F8C, PANNEAU_BLEU_CLAIR = 0x4C76B8;

void panneauSolaire(Canevas& c, int x, int y, int w, int h, uint32_t fonce, uint32_t clair) {
    c.fillRect(x, y, w, h, C(fonce));
    for (int i = 1; i < 4; ++i) c.drawFastVLine(x + w * i / 4, y, h, C(clair));
    for (int j = 1; j < h / 6 + 1; ++j) c.drawFastHLine(x, y + h * j / (h / 6 + 1), w, C(clair));
    c.drawRect(x, y, w, h, C(clair));
}

void cylindre(Canevas& c, int x, int y, int w, int h) {  // module horizontal ou vertical
    c.fillSmoothRoundRect(x, y, w, h, std::min(w, h) / 3, C(MODULE));
    if (w >= h) c.fillRect(x + 2, y + h * 2 / 3, w - 4, std::max(1, h / 4), C(MODULE_OMBRE));
    else c.fillRect(x + w * 2 / 3, y + 2, std::max(1, w / 4), h - 4, C(MODULE_OMBRE));
}
}  // namespace

void dessinISS(Canevas& c, int cx, int cy, int L) {
    const float k = L / 300.0f;
    auto X = [&](float v) { return static_cast<int>(cx + v * k); };
    auto Y = [&](float v) { return static_cast<int>(cy + v * k); };
    auto D = [&](float v) { return std::max(1, static_cast<int>(v * k)); };
    // Poutre principale
    c.fillRect(X(-150), Y(-3), D(300), D(6), C(0x9AA2B0));
    for (int i = -150; i < 150; i += 8) c.drawLine(X(i), Y(-3), X(i + 8), Y(3), C(0x6E7684));
    // 4 paires de panneaux de chaque côté (2 ailes haut/bas par paire)
    for (int s = -1; s <= 1; s += 2)
        for (int p = 0; p < 2; ++p) {
            const float x0 = s > 0 ? 92 + p * 30 : -92 - p * 30 - 24;
            panneauSolaire(c, X(x0), Y(-58), D(24), D(52), PANNEAU, PANNEAU_CLAIR);
            panneauSolaire(c, X(x0), Y(6), D(24), D(52), PANNEAU, PANNEAU_CLAIR);
            c.fillRect(X(x0 + 11), Y(-6), D(2), D(12), C(0x9AA2B0));
        }
    // Radiateurs
    for (int s = -1; s <= 1; s += 2) {
        c.fillRect(X(s * 38 - 6), Y(8), D(12), D(30), C(RADIATEUR));
        c.fillRect(X(s * 58 - 6), Y(-38), D(12), D(30), C(RADIATEUR));
    }
    // Modules pressurisés (chaîne perpendiculaire à la poutre)
    cylindre(c, X(-9), Y(-46), D(18), D(92));
    cylindre(c, X(-34), Y(-36), D(68), D(14));  // nœud et laboratoires latéraux
    cylindre(c, X(-7), Y(46), D(14), D(18));
    // Panneaux du segment russe
    panneauSolaire(c, X(-44), Y(56), D(30), D(10), PANNEAU_BLEU, PANNEAU_BLEU_CLAIR);
    panneauSolaire(c, X(14), Y(56), D(30), D(10), PANNEAU_BLEU, PANNEAU_BLEU_CLAIR);
}

void dessinTiangong(Canevas& c, int cx, int cy, int L) {
    const float k = L / 300.0f;
    auto X = [&](float v) { return static_cast<int>(cx + v * k); };
    auto Y = [&](float v) { return static_cast<int>(cy + v * k); };
    auto D = [&](float v) { return std::max(1, static_cast<int>(v * k)); };
    // Module central Tianhe (horizontal) et ses panneaux
    cylindre(c, X(-20), Y(-9), D(110), D(18));
    panneauSolaire(c, X(40), Y(-46), D(16), D(36), PANNEAU_BLEU, PANNEAU_BLEU_CLAIR);
    panneauSolaire(c, X(40), Y(10), D(16), D(36), PANNEAU_BLEU, PANNEAU_BLEU_CLAIR);
    // Nœud et laboratoires Wentian (haut) et Mengtian (bas) : le « T »
    c.fillSmoothCircle(X(-26), Y(0), D(13), C(MODULE));
    cylindre(c, X(-36), Y(-92), D(20), D(80));
    cylindre(c, X(-36), Y(12), D(20), D(80));
    // Grandes ailes solaires des laboratoires
    panneauSolaire(c, X(-150), Y(-96), D(110), D(16), PANNEAU_BLEU, PANNEAU_BLEU_CLAIR);
    panneauSolaire(c, X(-12), Y(-96), D(110), D(16), PANNEAU_BLEU, PANNEAU_BLEU_CLAIR);
    panneauSolaire(c, X(-150), Y(80), D(110), D(16), PANNEAU_BLEU, PANNEAU_BLEU_CLAIR);
    panneauSolaire(c, X(-12), Y(80), D(110), D(16), PANNEAU_BLEU, PANNEAU_BLEU_CLAIR);
    c.fillRect(X(-40), Y(-90), D(28), D(4), C(0x9AA2B0));
    c.fillRect(X(-40), Y(86), D(28), D(4), C(0x9AA2B0));
    // Vaisseaux amarrés (Shenzhou à l'avant, Tianzhou à l'arrière)
    cylindre(c, X(-62), Y(-6), D(24), D(12));
    cylindre(c, X(90), Y(-7), D(30), D(14));
}

// ------------------------------------------------------------------ Familles d'exoplanètes

namespace {
uint32_t teinte(uint32_t col, float k) {  // assombrit (k < 1) ou éclaircit (k > 1)
    if (k <= 1) return melange(0x000000, col, std::max(0.0f, k));
    return melange(col, 0xFFFFFF, std::min(1.0f, k - 1));
}
}  // namespace

void planeteType(Canevas& c, int cx, int cy, int r, const std::string& t, uint32_t fond) {
    const bool chaude = t == "jupiter_chaud" || t == "brulante";
    if (chaude)  // halo de chaleur
        for (int i = 5; i >= 1; --i)
            c.fillSmoothCircle(cx, cy, r + i, C(melange(fond, t == "brulante" ? 0xFF5A1F : 0xFF8A3D, 0.10f * (6 - i))));
    const float lx = -0.55f, ly = -0.6f, lz = 0.58f;  // lumière venant du haut à gauche
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            const float d = std::sqrt(static_cast<float>(x * x + y * y));
            if (d > r + 0.5f) continue;
            const float u = x / static_cast<float>(r), v = y / static_cast<float>(r);
            const float w = std::sqrt(std::max(0.0f, 1 - u * u - v * v));
            const float eclair = 0.25f + 0.85f * std::max(0.0f, u * lx + v * ly + w * lz);
            uint32_t col;
            bool emissif = false;
            if (t == "geante" || t == "jupiter_chaud") {
                const float b = std::sin(v * 10.5f + 0.6f * std::sin(u * 3.0f));
                const uint32_t a = t == "geante" ? 0xE8D2B0 : 0xFFB066, z = t == "geante" ? 0xB07A4E : 0xC4402A;
                col = melange(z, a, 0.5f + 0.5f * b);
                const float du = u + 0.3f, dv = v - 0.35f;
                if (t == "geante" && du * du / 0.06f + dv * dv / 0.02f < 1) col = 0xC0502E;
            } else if (t == "neptune" || t == "mini_neptune") {
                const float b = std::sin(v * 7.0f);
                col = t == "neptune" ? melange(0x2A4FC8, 0x4C7AE8, 0.5f + 0.5f * b)
                                     : melange(0x5EC8D8, 0x9BE4EC, 0.5f + 0.5f * b);
            } else if (t == "terre") {
                const float n = std::sin(u * 3.1f + 1.0f) * std::cos(v * 2.7f - 0.4f) + 0.45f * std::sin(u * 7.3f + v * 5.1f) +
                                0.25f * std::sin(v * 11.0f - u * 4.0f);
                col = n > 0.45f ? (n > 0.8f ? 0x8C7A4A : 0x3E8F48) : 0x1F5FB8;
                if (std::fabs(v) > 0.84f) col = 0xF0F4F8;
                const float nu = std::sin(u * 6.0f + 2.2f * std::sin(v * 3.0f)) * std::sin(v * 9.0f + u * 2.0f);
                if (nu > 0.55f) col = melange(col, 0xFFFFFF, 0.75f);  // nuages
            } else if (t == "super_terre") {
                const float n = std::sin(u * 6.0f + v * 2.0f) + std::sin(v * 8.0f - u * 3.0f);
                col = n > 0.4f ? 0xB98A5A : n > -0.6f ? 0x9A6B45 : 0x7B5236;
                const float cu = u - 0.25f, cv = v + 0.2f;
                if (cu * cu + cv * cv < 0.04f) col = 0x6A4630;
            } else if (t == "brulante") {
                const float n = std::sin(u * 9.0f + 1.5f * std::sin(v * 4.0f)) * std::sin(v * 8.0f + 1.3f * std::sin(u * 5.0f)) +
                                0.3f * std::sin(u * 17.0f - v * 13.0f);
                if (std::fabs(n) < 0.09f) { col = 0xFFB02E; emissif = true; }        // fissures incandescentes
                else if (n > 0.75f) { col = melange(0xC8301A, 0xFF6A1A, (n - 0.75f) * 3); emissif = true; }  // lacs de lave
                else col = 0x2E2422;
            } else {
                col = 0x7A8294;
            }
            uint32_t px = emissif ? col : teinte(col, eclair);
            const uint32_t bord = chaude ? melange(fond, t == "brulante" ? 0xFF5A1F : 0xFF8A3D, 0.5f) : fond;
            if (d > r - 0.5f) px = melange(bord, px, std::max(0.0f, r + 0.5f - d));  // bord adouci
            c.drawPixel(cx + x, cy + y, C(px));
        }
    if (t != "geante" && t != "jupiter_chaud" && t != "neptune" && t != "mini_neptune" && t != "terre" &&
        t != "super_terre" && t != "brulante")
        texte(c, "?", cx, cy - 7, B12, 0xFFFFFF, CENTRE);
}

// ------------------------------------------------------------------ Rendus réalistes (schéma de la Lune)

namespace {
float hasard(float x, float y) {  // hachage entier : rapide sur l'ESP32 (pas de sinus en double précision)
    uint32_t h = static_cast<uint32_t>(static_cast<int32_t>(x)) * 374761393u + static_cast<uint32_t>(static_cast<int32_t>(y)) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>(h ^ (h >> 16)) * (1.0f / 4294967296.0f);
}
float bruitLisse(float x, float y) {
    const float xi = std::floor(x), yi = std::floor(y), xf = x - xi, yf = y - yi;
    const float u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf);
    const float a = hasard(xi, yi), b = hasard(xi + 1, yi), c = hasard(xi, yi + 1), d = hasard(xi + 1, yi + 1);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
float fbm(float x, float y, int oct = 4) {
    float s = 0, amp = 0.5f, f = 1;
    for (int i = 0; i < oct; ++i) {
        s += amp * bruitLisse(x * f, y * f);
        f *= 2.03f;
        amp *= 0.5f;
    }
    return s;
}
float lisse(float a, float b, float x) {
    const float t = std::max(0.0f, std::min(1.0f, (x - a) / (b - a)));
    return t * t * (3 - 2 * t);
}

// Mers lunaires : taches gaussiennes qui se fondent (est à droite, sud en bas), comme dans la version web
const float MERS[][4] = {{-0.60f, 0.02f, 0.34f, 1}, {-0.35f, -0.38f, 0.27f, 1}, {-0.62f, -0.42f, 0.18f, 0.7f},
                         {-0.22f, 0.40f, 0.18f, 0.9f}, {-0.48f, 0.42f, 0.12f, 0.8f}, {0.15f, -0.38f, 0.17f, 1},
                         {0.34f, -0.05f, 0.22f, 1}, {0.55f, 0.18f, 0.15f, 0.9f}, {0.33f, 0.30f, 0.10f, 0.8f},
                         {0.70f, -0.30f, 0.11f, 1.1f}, {0.02f, -0.12f, 0.10f, 0.7f}, {-0.05f, -0.70f, 0.30f, 0.45f}};
const float CRATERES[][3] = {{-0.15f, 0.72f, 0.05f}, {-0.32f, -0.10f, 0.045f}, {0.62f, 0.50f, 0.05f}};

float albedoLune(float u, float v) {
    float a = 0.70f + 0.16f * (fbm(u * 6 + 11, v * 6 + 4) - 0.5f);
    float champ = 0;
    for (const auto& m : MERS) {
        const float dx = (u - m[0]) / m[2], dy = (v - m[1]) / (m[2] * 0.9f);
        champ += m[3] * std::exp(-(dx * dx + dy * dy));
    }
    const float mer = lisse(0.42f, 0.72f, champ + 0.45f * (fbm(u * 4 + 3, v * 4 + 7) - 0.5f));
    a = a + 0.06f - 0.30f * mer * (0.85f + 0.3f * fbm(u * 9, v * 9));
    for (const auto& k : CRATERES) {
        const float d = std::hypot(u - k[0], v - k[1]) / k[2];
        if (d < 1.3f) a += d < 0.8f ? -0.03f : 0.05f * (1 - std::fabs(d - 1) / 0.3f);
    }
    const float t = std::hypot(u + 0.15f, v - 0.72f);  // rayons de Tycho
    if (t < 0.45f) a += 0.10f * (1 - t / 0.45f) * (1 - t / 0.45f);
    return std::max(0.18f, std::min(1.0f, a));
}

// Texture de la Lune gardée en mémoire pour un rayon donné (octets 0-255, hors disque = 0)
struct TextureLune {
    int r = 0;
    uint8_t* a = nullptr;
};
TextureLune cacheLune[6];

const uint8_t* texture(int r) {
    for (auto& t : cacheLune)
        if (t.r == r && t.a) return t.a;
    TextureLune* libre = &cacheLune[0];
    for (auto& t : cacheLune)
        if (!t.a) { libre = &t; break; }
    delete[] libre->a;
    const int n = 2 * r + 1;
    libre->a = new uint8_t[n * n];
    libre->r = r;
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x)
            libre->a[(y + r) * n + (x + r)] = static_cast<uint8_t>(255 * albedoLune(static_cast<float>(x) / r, static_cast<float>(y) / r));
    return libre->a;
}

uint32_t rvb(float r, float g, float b) {
    auto o = [](float x) { return static_cast<uint32_t>(std::max(0.0f, std::min(255.0f, x))); };
    return (o(r) << 16) | (o(g) << 8) | o(b);
}
}  // namespace

void luneRealiste(Canevas& c, int cx, int cy, int r, float lx, float ly, float lz, float ambiant, uint32_t fond) {
    const uint8_t* tex = texture(r);
    const int n = 2 * r + 1;
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            const float u = static_cast<float>(x) / r, v = static_cast<float>(y) / r, d2 = u * u + v * v;
            if (d2 > 1) continue;
            const float w = std::sqrt(1 - d2);
            const float e = std::max(ambiant, lisse(-0.04f, 0.06f, u * lx + v * ly + w * lz));
            const float a = tex[(y + r) * n + (x + r)] * e;
            uint32_t px = rvb(a, a * 0.97f, a * 0.9f);
            const float bord = (1 - std::sqrt(d2)) * r;
            if (bord < 1) px = melange(fond, px, bord);
            c.drawPixel(cx + x, cy + y, C(px));
        }
}

void terreDessus(Canevas& c, int cx, int cy, int r, uint32_t fond) {
    // Image de la Terre calculée une fois (elle ne change pas pendant l'animation)
    static uint32_t* image = nullptr;
    static int rImage = 0;
    const int n = 2 * r + 1;
    if (image && rImage == r) {
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x)
                if (image[y * n + x] != 0xFF000000u) c.drawPixel(cx - r + x, cy - r + y, C(image[y * n + x]));
        return;
    }
    delete[] image;
    image = new uint32_t[n * n];
    rImage = r;
    for (int i = 0; i < n * n; ++i) image[i] = 0xFF000000u;  // hors du disque
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            const float u = static_cast<float>(x) / r, v = static_cast<float>(y) / r, d2 = u * u + v * v;
            if (d2 > 1) continue;
            const float rr = std::sqrt(d2);
            const float sol = fbm(u * 2.6f + 5, v * 2.6f + 9, 5) + 0.18f * std::cos(rr * 3);
            float R = 24, G = 78, B = 168 + 30 * (1 - rr);
            if (sol > 0.62f) { if (sol > 0.74f) { R = 138; G = 120; B = 82; } else { R = 58; G = 128; B = 66; } }
            if (rr < 0.2f + 0.08f * fbm(u * 8, v * 8)) { R = 236; G = 242; B = 250; }  // banquise
            const float nuage = 0.85f * lisse(0.55f, 0.75f, fbm(u * 4 + 30, v * 4 + 2));
            R = R * (1 - nuage) + 240 * nuage; G = G * (1 - nuage) + 240 * nuage; B = B * (1 - nuage) + 240 * nuage;
            const float e = std::max(0.05f, lisse(-0.08f, 0.12f, -u));  // Soleil à gauche
            uint32_t px = rvb(R * e, G * e, B * e);
            const float bord = (1 - rr) * r;
            if (bord < 1) px = melange(fond, px, bord);
            image[(y + r) * n + (x + r)] = px;
        }
    terreDessus(c, cx, cy, r, fond);
}

void soleilRealiste(Canevas& c, int cx, int cy, int r, uint32_t fond) {
    for (int i = 10; i >= 1; --i)  // halo
        c.fillSmoothCircle(cx, cy, r + i * r / 19, C(melange(fond, 0xFF9A3C, 0.045f * (11 - i))));
    // Surface calculée une fois par taille (granulation, assombrissement centre-bord, taches)
    struct Cache { int r = 0; uint16_t* px = nullptr; };
    static Cache caches[3];
    Cache* k = nullptr;
    for (auto& e : caches) if (e.r == r && e.px) k = &e;
    const int n = 2 * r + 1;
    if (!k) {
        k = &caches[0];
        for (auto& e : caches) if (!e.px) { k = &e; break; }
        delete[] k->px;
        k->px = new uint16_t[n * n];
        k->r = r;
        for (int y = -r; y <= r; ++y)
            for (int x = -r; x <= r; ++x) {
                const float u = static_cast<float>(x) / r, v = static_cast<float>(y) / r, d2 = u * u + v * v;
                uint16_t p = 0;
                if (d2 <= 1) {
                    const float m = 0.6f + 0.4f * std::sqrt(1 - d2);
                    const float g = 0.94f + 0.10f * (fbm(u * 18, v * 18, 3) - 0.5f);
                    const float t = (std::hypot(u - 0.82f, v + 0.25f) < 0.025f || std::hypot(u - 0.86f, v - 0.3f) < 0.018f) ? 0.5f : 1;
                    const uint32_t q = rvb(255 * m * g * t, 205 * m * m * g * t, 90 * m * m * g * t);
                    p = static_cast<uint16_t>(((q >> 8) & 0xF800) | ((q >> 5) & 0x07E0) | ((q >> 3) & 0x1F));
                    if (p == 0) p = 1;
                }
                k->px[(y + r) * n + x + r] = p;
            }
    }
    const int x0 = std::max(-r, -cx), x1 = std::min(r, 799 - cx);
    for (int y = -r; y <= r; ++y)
        for (int x = x0; x <= x1; ++x) {
            const uint16_t p = k->px[(y + r) * n + x + r];
            if (p) c.drawPixel(cx + x, cy + y, p);
        }
}

// ------------------------------------------------------------------ Planètes pour les pictogrammes

namespace {
struct Rvb { float r, g, b; };
Rvb melangeRvb(Rvb a, Rvb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }

// Couleur de surface (avant éclairage) au point (u, v) du disque, v vers le bas.
Rvb surface(Astre a, float u, float v) {
    switch (a) {
        case Astre::Mars: {
            Rvb base{196, 92, 52};
            const float tache = lisse(0.5f, 0.68f, fbm(u * 3 + 7, v * 3 + 2, 4));  // régions sombres
            base = melangeRvb(base, {110, 52, 36}, 0.75f * tache);
            if (v < -0.78f + 0.06f * fbm(u * 6, v * 6)) base = {245, 240, 235};  // calotte polaire
            return base;
        }
        case Astre::Jupiter: {
            const float t = v + 0.05f * (fbm(u * 5 + 3, v * 9 + 1, 3) - 0.5f);
            const float bande = 0.5f + 0.5f * std::sin(t * 13.0f);
            Rvb base = melangeRvb({236, 222, 196}, {176, 122, 84}, lisse(0.45f, 0.9f, bande) * (std::fabs(t) < 0.85f ? 1 : 0.4f));
            const float dx = (u - 0.32f) / 0.2f, dy = (v - 0.32f) / 0.11f;  // Grande Tache rouge
            if (dx * dx + dy * dy < 1) base = melangeRvb(base, {196, 96, 66}, 0.85f * (1 - (dx * dx + dy * dy) * 0.6f));
            return base;
        }
        case Astre::Saturne: {
            const float bande = 0.5f + 0.5f * std::sin(v * 10.0f + 0.6f);
            return melangeRvb({236, 214, 160}, {200, 166, 110}, 0.6f * bande);
        }
        case Astre::Venus: {
            const float n = fbm(u * 2.5f + 4, v * 2.5f + 1, 3);
            return melangeRvb({250, 240, 205}, {226, 204, 150}, 0.6f * n);
        }
        default: {  // Mercure
            const float n = fbm(u * 6 + 2, v * 6 + 5, 4);
            return melangeRvb({170, 164, 158}, {96, 92, 90}, lisse(0.35f, 0.75f, n));
        }
    }
}
}  // namespace

void planeteRealiste(Canevas& c, int cx, int cy, int r, Astre a, uint32_t fond) {
    const float lx = -0.55f, ly = -0.35f, lz = 0.76f;  // lumière venant du haut à gauche
    const bool anneaux = a == Astre::Saturne;
    const float ca = std::cos(-0.32f), sa = std::sin(-0.32f);  // inclinaison des anneaux
    const int ext = anneaux ? static_cast<int>(r * 2.25f) : r;
    auto anneau = [&](float x, float y, float& t) {  // renvoie la densité des anneaux en (x, y) (repère disque)
        const float xr = x * ca - y * sa, yr = x * sa + y * ca;
        const float d = std::sqrt((xr / 2.2f) * (xr / 2.2f) + (yr / 0.5f) * (yr / 0.5f));
        t = yr;
        if (d < 0.58f || d > 1) return 0.0f;
        if (d > 0.80f && d < 0.84f) return 0.08f;  // division de Cassini
        return d < 0.66f ? 0.45f : 0.9f;
    };
    for (int y = -ext; y <= ext; ++y)
        for (int x = -ext; x <= ext; ++x) {
            const float u = static_cast<float>(x) / r, v = static_cast<float>(y) / r, d2 = u * u + v * v;
            float yr = 0;
            const float dens = anneaux ? anneau(u, v, yr) : 0;
            const bool corps = d2 <= 1;
            const bool devant = dens > 0 && (!corps || yr > 0);  // l'anneau passe devant la moitié basse
            if (!corps && !devant) continue;
            uint32_t px;
            if (devant) {
                const Rvb k = melangeRvb({120, 104, 80}, {226, 206, 160}, dens);
                px = melange(corps ? 0 : fond, rvb(k.r, k.g, k.b), std::min(1.0f, dens + 0.1f));
                if (corps) {  // anneau devant le disque : on voit un peu la planète à travers
                    const float w = std::sqrt(1 - d2);
                    const float e = std::max(0.08f, u * lx + v * ly + w * lz);
                    const Rvb s = surface(a, u, v);
                    px = melange(rvb(s.r * e, s.g * e, s.b * e), rvb(k.r, k.g, k.b), dens);
                }
            } else {
                const float w = std::sqrt(1 - d2);
                float e = std::max(0.06f, u * lx + v * ly + w * lz);
                e = 0.25f + 0.85f * e;
                if (anneaux && yr < 0 && yr > -0.18f) e *= 0.55f;  // ombre des anneaux sur le globe
                const Rvb s = surface(a, u, v);
                px = rvb(s.r * e, s.g * e, s.b * e);
                const float bord = (1 - std::sqrt(d2)) * r;
                if (bord < 1) px = melange(fond, px, bord);
            }
            c.drawPixel(cx + x, cy + y, C(px));
        }
}

void eclipseSoleil(Canevas& c, int cx, int cy, int r, bool annulaire, uint32_t fond) {
    for (int i = 8; i >= 1; --i)  // couronne lumineuse
        c.fillSmoothCircle(cx, cy, r + i * r / 10, C(melange(fond, 0xFFB050, 0.06f * (9 - i))));
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            const float u = static_cast<float>(x) / r, v = static_cast<float>(y) / r, d2 = u * u + v * v;
            if (d2 > 1) continue;
            const float m = 0.65f + 0.35f * std::sqrt(1 - d2);
            uint32_t px = rvb(255 * m, 200 * m * m, 80 * m * m);
            const float bord = (1 - std::sqrt(d2)) * r;
            if (bord < 1) px = melange(fond, px, bord);
            c.drawPixel(cx + x, cy + y, C(px));
        }
    if (annulaire) c.fillSmoothCircle(cx, cy, r * 82 / 100, C(0x05070C));
    else c.fillSmoothCircle(cx + r * 45 / 100, cy - r * 30 / 100, r * 102 / 100, C(0x05070C));
}

void eclipseLune(Canevas& c, int cx, int cy, int r, uint32_t fond) {
    const uint8_t* tex = texture(r);
    const int n = 2 * r + 1;
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            const float u = static_cast<float>(x) / r, v = static_cast<float>(y) / r, d2 = u * u + v * v;
            if (d2 > 1) continue;
            // Pénombre de la Terre : centre de l'ombre en haut à gauche, hors du disque
            const float dOmbre = std::hypot(u + 1.1f, v + 0.5f);
            const float ombre = 1 - 0.8f * lisse(1.75f, 0.85f, dOmbre);
            const float a = tex[(y + r) * n + (x + r)] * ombre;
            uint32_t px = rvb(a, a * (0.85f + 0.12f * ombre), a * (0.72f + 0.2f * ombre));
            const float bord = (1 - std::sqrt(d2)) * r;
            if (bord < 1) px = melange(fond, px, bord);
            c.drawPixel(cx + x, cy + y, C(px));
        }
}
