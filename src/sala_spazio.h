// Aiuti comuni agli sparatutto spaziali della Sala giochi (categoria 3): cielo stellato a strati,
// nebulose, navi a fumetto disegnate in HD e piccoli calcoli per i mondi che si avvolgono.
// Gioco originale di Mario Petramale - Elvantis.
#pragma once
#include "arcade_sala.h"
#include <cmath>
#include <vector>
#include "rlgl.h"
#include <string>

namespace arcade {
namespace sala {

// numero "casuale" fisso da un intero (per stelle e decorazioni che non devono cambiare)
inline float Hash01(unsigned k) {
    k ^= k >> 16; k *= 0x7feb352du; k ^= k >> 15; k *= 0x846ca68bu; k ^= k >> 16;
    return (k & 0xffffff) / 16777216.0f;
}
using arte::sh; using arte::lg; using arte::V;

inline float Avvolgi(float v, float w) { v = std::fmod(v, w); return v < 0 ? v + w : v; }
// differenza piu' corta fra due punti in un mondo largo w che si avvolge
inline float DiffAvvolta(float a, float b, float w) { float d = Avvolgi(a - b, w); return d > w / 2 ? d - w : d; }

// Cielo stellato a strati: ox, oy = quanto si e' scorso (le stelle lontane scorrono piu' piano).
inline void Stelle(float ox, float oy, float t, int n = 260, float top = HUD, Color tinta = WHITE) {
    float H = 1080 - top;
    for (int i = 0; i < n; i++) {
        float pr = Hash01(i * 7 + 3);
        float prof = 0.12f + 0.88f * pr * pr;
        float x = Avvolgi(Hash01(i * 7) * 1920 - ox * prof, 1920);
        float y = top + Avvolgi(Hash01(i * 7 + 1) * H - oy * prof, H);
        float r = 0.8f + 2.4f * prof;
        float a = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(t * (1.5f + 3 * Hash01(i * 7 + 5)) + i));
        Color c = tinta;
        if (Hash01(i * 7 + 6) < 0.15f) c = Color{ 255, 220, 160, 255 };
        else if (Hash01(i * 7 + 6) > 0.88f) c = Color{ 170, 210, 255, 255 };
        DrawCircleV({ x, y }, r, ConAlfa(c, a * (0.4f + 0.6f * prof)));
        if (prof > 0.8f) Bagliore(x, y, r * 5, ConAlfa(c, 0.25f * a));
    }
}
// Nebulosa di fondo: sfumatura e qualche nube di luce che scorre piano.
inline void Nebulosa(Color alto, Color basso, Color nube, float ox, float t, float top = HUD) {
    DrawRectangleGradientV(0, (int)top, 1920, (int)(1080 - top), alto, basso);
    for (int i = 0; i < 6; i++) {
        float x = Avvolgi(Hash01(i * 13 + 1) * 2600 - ox * 0.06f, 2600) - 340;
        float y = top + 120 + Hash01(i * 13 + 2) * 760 + std::sin(t * 0.2f + i) * 20;
        Bagliore(x, y, 380 + 260 * Hash01(i * 13 + 3), ConAlfa(nube, 0.22f + 0.12f * Hash01(i * 13 + 4)));
    }
}

// Una nave a fumetto vista di lato che punta a destra, centrata in (cx, cy), lunga circa 200*s.
// stile: 0 caccia (ali a freccia), 1 navetta tonda, 2 jet con deriva, 3 incursore a cuneo
inline void DipingiNave(K& c, float cx, float cy, float s, const std::string& corpo, const std::string& ali,
                        const std::string& vetro, int stile = 0, bool fiamma = true) {
    auto X = [&](float v) { return cx + v * s; };
    auto Y = [&](float v) { return cy + v * s; };
    if (fiamma) {
        Alone(c, X(-96), Y(4), 40 * s, "#7ad8ff", 0.8f);
        Poli(c, { X(-80), Y(-10), X(-130), Y(4), X(-80), Y(18) }, "#bff4ff", false);
    }
    if (stile == 1) {   // navetta tonda
        Poli(c, { X(-40), Y(10), X(-86), Y(52), X(-30), Y(40), X(10), Y(16) }, ali);
        Ovale(c, X(0), Y(4), 92 * s, 34 * s, corpo);
        Ovale(c, X(18), Y(-18), 40 * s, 22 * s, vetro);
        Lucido(c, X(6), Y(-26), 16 * s, 7 * s);
        Rett(c, X(-60), Y(10), 100 * s, 10 * s, 4 * s, ali, false);
        Poli(c, { X(-60), Y(-14), X(-92), Y(-50), X(-56), Y(-46), X(-30), Y(-20) }, ali);
        Lucido(c, X(-20), Y(-8), 40 * s, 8 * s, 0, 0.35f);
        return;
    }
    if (stile == 3) {   // cuneo
        Poli(c, { X(-80), Y(-30), X(100), Y(4), X(-80), Y(36), X(-60), Y(4) }, corpo);
        Poli(c, { X(-70), Y(14), X(-20), Y(60), X(30), Y(14) }, ali);
        Poli(c, { X(-70), Y(-8), X(-40), Y(-56), X(0), Y(-8) }, sh(ali, 0.2f));
        Ovale(c, X(10), Y(-2), 30 * s, 12 * s, vetro);
        Lucido(c, X(2), Y(-8), 12 * s, 5 * s);
        return;
    }
    // caccia e jet
    Poli(c, { X(-60), Y(-6), X(-100), Y(-60), X(-70), Y(-60), X(-20), Y(-8) }, ali);       // deriva
    Poli(c, { X(-40), Y(10), X(-90), Y(64), X(-50), Y(64), X(30), Y(12) }, sh(ali, -0.15f));   // ala sotto
    c.beginPath();
    c.moveTo(X(-86), Y(-16)); c.quadraticCurveTo(X(10), Y(-34), X(110), Y(6)); c.quadraticCurveTo(X(10), Y(30), X(-86), Y(22)); c.closePath();
    c.fillStyle(lg(0, Y(-30), 0, Y(30), { sh(corpo, 0.45f), corpo, sh(corpo, -0.35f) })); c.fill();
    c.strokeStyle(V(OL)); c.lineWidth(LW * s * 1.6f); c.stroke();
    Rett(c, X(-60), Y(2), 120 * s, 9 * s, 4 * s, ali, false);
    Ovale(c, X(28), Y(-12), 34 * s, 13 * s, vetro);
    Lucido(c, X(20), Y(-17), 14 * s, 5 * s);
    if (stile == 2) Poli(c, { X(-10), Y(12), X(-50), Y(46), X(-20), Y(46), X(26), Y(14) }, ali);
    else Poli(c, { X(-30), Y(-10), X(-60), Y(-40), X(-36), Y(-40), X(10), Y(-12) }, sh(ali, 0.15f));
    Lucido(c, X(-10), Y(-14), 50 * s, 6 * s, 0, 0.35f);
}

// Una fascia di terreno: il profilo 'alto' (punti da sinistra a destra) riempito fino a 'fondo', sfumato.
inline void Terreno(const std::vector<Vector2>& alto, float fondo, Color cAlto, Color cFondo) {
    rlBegin(RL_TRIANGLES);
    for (size_t i = 0; i + 1 < alto.size(); i++) {
        Vector2 a = alto[i], b = alto[i + 1];
        Vector2 q[6] = { a, { a.x, fondo }, b, b, { a.x, fondo }, { b.x, fondo } };
        for (int w = 0; w < 2; w++)
            for (int k = 0; k < 6; k++) {
                int kk = w == 0 ? k : (k / 3) * 3 + (2 - k % 3);
                Color c = q[kk].y >= fondo - 0.5f ? cFondo : cAlto;
                rlColor4ub(c.r, c.g, c.b, c.a); rlVertex2f(q[kk].x, q[kk].y);
            }
    }
    rlEnd();
}

// Linea al neon (con alone) per i giochi a linee luminose.
inline void LineaNeon(Vector2 a, Vector2 b, float w, Color col) {
    DrawLineEx(a, b, w * 3.2f, ConAlfa(col, 0.18f));
    DrawLineEx(a, b, w * 1.8f, ConAlfa(col, 0.35f));
    DrawLineEx(a, b, w, col);
    DrawLineEx(a, b, std::max(1.0f, w * 0.35f), ConAlfa(WHITE, 0.7f));
}

}  // namespace sala
}  // namespace arcade
