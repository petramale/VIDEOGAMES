// Parti in comune fra i file del bestiario.
#pragma once
#include "bestiario.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <string>

namespace bestie {
using scu::Modello;
using scu::Pelle;
constexpr float TAU = 6.2831853f;
// le ossa delle persone
namespace um { enum { BAC, ADD, TOR, COL, TES, MAN, CDX, SDX, PDX, CSX, SSX, PSX, BDX, ADX, HDX, BSX, ASX, HSX, Q1, Q2, SC1, SC2, BOR, PAL, TOT }; }
// le ossa dei quadrupedi (volpe, orso, cane, topo, gatto...)
namespace vo { enum { BAC, SCH, TOR, COL, TES, MAN, ORD, ORS, K1, K2, K3, K4, CDX, SDX, PDX, CSX, SSX, PSX, BDX, ADX, HDX, BSX, ASX, HSX, PAL, TOT }; }
void Corredo(Modello& M, const Aspetto& A);     // cappelli, attrezzi, armature, grembiuli (bestiario5.cpp)
inline float Lim(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline std::string Chiave(Color c) { return "_" + std::to_string(c.r) + "." + std::to_string(c.g) + "." + std::to_string(c.b); }
std::map<std::string, std::shared_ptr<Modello>>& Archivio();
// I conti di un modello avviati prima, in un altro filo; Ritira aspetta che siano finiti (vuoto = nessuno li aveva chiesti).
void InAnticipo(const std::string& nome, const std::function<void(Modello&)>& f);
std::shared_ptr<Modello> Ritira(const std::string& nome);
// Il modello si scolpisce una volta sola e lo usano tutte le creature uguali.
inline std::shared_ptr<Modello> Condiviso(const std::string& nome, const std::function<void(Modello&)>& f) {
    auto& a = Archivio(); auto it = a.find(nome); if (it != a.end()) return it->second;
    auto m = Ritira(nome); if (m) m->Invia(); else { m = std::make_shared<Modello>(); f(*m); m->Costruisci(); } a[nome] = m; return m;
}
std::unique_ptr<Vivo> SuQuattroZampe(std::shared_ptr<Modello> m, float scala, float passo, bool ritto, float altezza, float lunghezza);
}  // namespace bestie
namespace bestie {
// Un ciclo di passo per una zampa (coscia c, stinco c+1, piede c+2) legata al bacino 'bac', nel piano x-y.
// ph = fase 0..1, k = quanto corre, amp = mezza falcata, alza = quanto alza il piede; volo = dove va la caviglia in aria.
inline void Zampa(const Modello& M, scu::Posa& P, int bac, int c, float ph, float k, float w, float amp, float alza, Vector2 volo, float angVolo, float spostaRiposo, float verso = 1) {
    ph -= std::floor(ph);
    const float ap = 0.5f; float px, py, ang;
    if (ph < ap) { float u = ph / ap; px = amp * (1 - 2 * u); py = alza * 0.25f * std::pow(u, 4.0f); ang = 14 * (1 - Lim(u * 4, 0, 1)) - 34 * std::pow(u, 3.0f); }
    else { float u = (ph - ap) / (1 - ap), e = u * u * (3 - 2 * u); px = -amp + 2 * amp * e; py = alza * 0.25f * (1 - u) + alza * std::sin(PI * std::pow(u, 0.8f)); ang = -40 * (1 - e) - 20 * std::sin(PI * u) + 14 * e; }
    Vector2 A{ M.ossa[c].pos.x, M.ossa[c].pos.y }, G{ M.ossa[c + 1].pos.x, M.ossa[c + 1].pos.y }, C{ M.ossa[c + 2].pos.x, M.ossa[c + 2].pos.y }, b{ M.ossa[bac].pos.x, M.ossa[bac].pos.y };
    Vector2 meta{ C.x + px * k + spostaRiposo * (1 - k), C.y + py * k };
    float fa = ang * k;
    meta.x += (volo.x - meta.x) * w; meta.y += (volo.y - meta.y) * w; fa += (angVolo - fa) * w;
    float an = -P.rot[bac].z * DEG2RAD, dx = meta.x - b.x - P.sposta[bac].x, dy = meta.y - b.y - P.sposta[bac].y;
    Vector2 mt{ b.x + dx * std::cos(an) - dy * std::sin(an), b.y + dx * std::sin(an) + dy * std::cos(an) };
    float r1, r2; scu::Gamba(A, G, C, mt, verso, r1, r2);
    P.rot[c].z = r1; P.rot[c + 1].z = r2; P.rot[c + 2].z = fa - r1 - r2 - P.rot[bac].z; P.rot[c].x = -P.rot[bac].x;
}
inline Color Mescola(Color a, Color b, float k) { k = Lim(k, 0, 1); return Color{ (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k), (unsigned char)(a.b + (b.b - a.b) * k), 255 }; }
}  // namespace bestie
