// Aiuti comuni ai giochi di guerra e azione della Sala giochi (categoria 4): soldati, carri, alberi e sacchetti
// visti dall'alto e disegnati a fumetto in HD (rivolti verso destra: si girano con lo Sprite).
// Gioco originale di Mario Petramale - Elvantis.
#pragma once
#include "sala_spazio.h"

namespace arcade {
namespace sala {

// Soldato visto dall'alto, rivolto a destra, centrato in (64, 64) di una tela 128x128.
// passo: -1..1 (gambe), arma: 0 fucile, 1 mitra corto, 2 coltello
inline void DipingiSoldatoAlto(K& c, const std::string& divisa, const std::string& elmetto, const std::string& pelle, float passo, int arma = 0,
                               const std::string& fascia = "") {
    // gambe e scarponi
    Ovale(c, 52 + 16 * passo, 46, 14, 9, "#3a2a1a");
    Ovale(c, 52 - 16 * passo, 82, 14, 9, "#3a2a1a");
    // zaino e corpo
    Rett(c, 26, 40, 24, 48, 8, sh(divisa, -0.25f));
    Ovale(c, 60, 64, 22, 30, divisa);
    // braccia e arma
    if (arma == 2) { Arto(c, 62, 40, 92, 44, 10, divisa); Tondo(c, 94, 44, 7, pelle); Linea(c, 96, 44, 118, 40, 5, "#d8e0e8"); Arto(c, 62, 88, 82, 84, 10, divisa); Tondo(c, 84, 84, 7, pelle); }
    else {
        float l = arma == 1 ? 104 : 116;
        Rett(c, 70, 58, l - 70, 10, 4, "#3a3a44");
        if (arma == 0) Rett(c, 66, 56, 20, 14, 4, "#8a5a2a");
        Arto(c, 62, 40, 90, 58, 10, divisa); Tondo(c, 90, 60, 7, pelle);
        Arto(c, 62, 88, 78, 70, 10, divisa); Tondo(c, 78, 68, 7, pelle);
    }
    // elmetto con faccia appena visibile davanti
    Ovale(c, 70, 64, 10, 12, pelle, 0, false);
    Tondo(c, 62, 64, 19, elmetto);
    c.beginPath(); c.arc(62, 64, 13, -0.4f, 0.4f); c.strokeStyle(V(sh(elmetto, -0.3f))); c.lineWidth(3); c.stroke();
    if (!fascia.empty()) Rett(c, 52, 47, 8, 34, 3, fascia, false);
    Lucido(c, 56, 56, 7, 4);
}

// Carro armato visto dall'alto, rivolto a destra, centrato in (128, 96) di una tela 256x192. torretta a parte se separata.
inline void DipingiScafoAlto(K& c, const std::string& corpo, float cingoli) {
    for (int lato = 0; lato < 2; lato++) {
        float y = lato ? 140 : 18;
        Rett(c, 26, y, 204, 34, 12, "#3a3a40");
        for (int i = 0; i < 11; i++) { float x = 32 + std::fmod(i * 19 + cingoli * 19, 209.0f); if (x < 220) Rett(c, x, y + 3, 8, 28, 2, "#6a6a72", false); }
    }
    Rett(c, 34, 44, 188, 104, 18, corpo);
    Rett(c, 44, 54, 168, 20, 8, sh(corpo, 0.15f), false);
    Rett(c, 40, 118, 30, 22, 5, sh(corpo, -0.25f), false);
    Lucido(c, 70, 60, 26, 6, 0);
}
inline void DipingiTorretta(K& c, const std::string& corpo, float canna = 1) {   // centrata in (64, 64) di 192x128, canna verso destra
    Rett(c, 80, 56, 100 * canna, 16, 6, sh(corpo, -0.3f));
    Rett(c, 168 * canna + 4, 52, 18, 24, 5, sh(corpo, -0.4f));
    Tondo(c, 64, 64, 44, sh(corpo, 0.1f));
    Tondo(c, 50, 56, 14, sh(corpo, -0.15f));
    Lucido(c, 50, 44, 14, 8);
}

// Albero visto dall'alto (chioma a ciuffi), centrato in una tela 192x192.
inline void DipingiChioma(K& c, const std::string& verde, unsigned seme) {
    Tondo(c, 104, 108, 70, "rgba(0,0,0,0.25)", false);
    for (int i = 0; i < 7; i++) {
        float a = i * 0.9f + Hash01(seme + i) * 0.5f;
        float r = 30 + 12 * Hash01(seme + i * 3);
        Tondo(c, 96 + std::cos(a) * 34, 96 + std::sin(a) * 34, r, sh(verde, -0.12f + 0.12f * Hash01(seme + i * 7)));
    }
    Tondo(c, 96, 96, 40, sh(verde, 0.1f));
    Lucido(c, 80, 76, 18, 10);
}
inline void DipingiSassi(K& c, const std::string& col) {   // 128x128
    Ovale(c, 64, 70, 50, 38, sh(col, -0.1f));
    Ovale(c, 52, 58, 28, 22, col, 0, false);
    Ovale(c, 84, 82, 18, 12, sh(col, 0.1f), 0, false);
    Lucido(c, 46, 48, 12, 6);
}
inline void DipingiSacchi(K& c, const std::string& col, int n) {   // muretto orizzontale: n sacchetti, tela (n*56+16) x 72
    for (int r = 0; r < 2; r++) for (int i = 0; i < n - r; i++) Ovale(c, 36 + i * 56 + r * 28, 46 - r * 16, 30, 18, r ? sh(col, 0.1f) : col);
}

}  // namespace sala
}  // namespace arcade
