// Aiuti comuni agli sparatutto spaziali della Sala giochi (categoria 3): cielo stellato a strati,
// nebulose, navi a fumetto disegnate in HD e piccoli calcoli per i mondi che si avvolgono.
// Gioco originale di Mario Petramale - Elvantis.
#pragma once
#include "arcade_sala.h"
#include "materia.h"
#include "mezzi.h"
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
// Nebulosa di fondo: nubi di gas vere, polvere scura e un velo di stelle lontane, che scorrono piano (sala_spazio.cpp).
void Nebulosa(Color alto, Color basso, Color nube, float ox, float t, float top = HUD, float oy = 0);
// Un pianeta illuminato di lato, con nubi o crateri e la sua atmosfera. tipo: 0 roccioso con mari, 1 gassoso a fasce, 2 luna coi crateri,
// 3 ghiacciato, 4 di lava. 'anello' > 0 = raggio dell'anello rispetto al pianeta.
void Pianeta(float x, float y, float r, Color c, int tipo, int seme, float anello = 0, float alfa = 1);
// Il fondo delle esplosioni e dei motori: una fiamma che esce verso 'gradi' (0 = destra).
void Scarico(float x, float y, float gradi, float lunga, float larga, float t, Color c = { 110, 200, 255, 255 });
// Incolla in un disegno la figura di un mezzo scolpito, larga al piu' 'lato', col centro in (x, y).
void PosaMezzo(K& c, int mezzo, const std::string& corpo, const std::string& ali, const std::string& vetro, float x, float y, float lato,
               float giro = 0, float inclina = 12, float rolla = 0, float fase = 0);

// Una nave scolpita che punta a destra, centrata in (cx, cy), lunga circa 200*s.
// stile: 0 caccia, 1 navetta tonda, 2 jet con deriva, 3 incursore a cuneo; dallAlto = vista da sopra invece che di lato
inline void DipingiNave(K& c, float cx, float cy, float s, const std::string& corpo, const std::string& ali,
                        const std::string& vetro, int stile = 0, bool fiamma = true, bool dallAlto = false) {
    static const int M[4] = { mezzi::CACCIA_STELLARE, mezzi::NAVETTA, mezzi::JET, mezzi::CUNEO }; (void)fiamma;
    PosaMezzo(c, M[stile & 3], corpo, ali, vetro, cx, cy, 215 * s, dallAlto ? 0 : 12, dallAlto ? 90 : 24);
}

// Una fascia di terreno: il profilo 'alto' (punti da sinistra a destra) riempito fino a 'fondo', sfumato.
// 'materia' >= 0 (materia::TERRA, ROCCIA...) gli da' grana e rilievo, che scorrono con mondoX, e una cresta illuminata.
void Terreno(const std::vector<Vector2>& alto, float fondo, Color cAlto, Color cFondo, int materia = -1, float mondoX = 0, float scala = 1);

// Linea al neon (con alone) per i giochi a linee luminose.
inline void LineaNeon(Vector2 a, Vector2 b, float w, Color col) {
    DrawLineEx(a, b, w * 3.2f, ConAlfa(col, 0.18f));
    DrawLineEx(a, b, w * 1.8f, ConAlfa(col, 0.35f));
    DrawLineEx(a, b, w, col);
    DrawLineEx(a, b, std::max(1.0f, w * 0.35f), ConAlfa(WHITE, 0.7f));
}

}  // namespace sala
}  // namespace arcade
