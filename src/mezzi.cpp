// MEZZI (vedi mezzi.h)
#include "mezzi.h"
#include "cose.h"
#include <algorithm>
#include <cmath>

namespace mezzi {
namespace {
using scu::Modello; using scu::Pelle;
const float TAU = 6.2831853f;
const Color GOMMA{ 34, 34, 38, 255 }, ACCIAIO{ 150, 156, 166, 255 }, SCURO{ 52, 54, 62, 255 };
float Lim(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
Color Mix(Color a, Color b, float t) { t = Lim(t, 0, 1); return { (unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t), (unsigned char)(a.b + (b.b - a.b) * t), 255 }; }
float Solco(float x, float passo) { float q = x / passo; q -= std::floor(q + 0.5f); return std::fabs(q) * passo; }
// lamiera: giunte fra i pannelli e sporco verso il basso
std::function<Color(Vector3, Vector3, Color)> Lamiera(float px, float pz, float sporco = 0.25f, float y0 = 0) {
    return [=](Vector3 p, Vector3 n, Color b) {
        float g = std::min(Solco(p.x + 0.013f, px), Solco(p.z + 0.5f * pz, pz)), v = std::sin(p.x * 23 + 2 * std::sin(p.z * 17)) * std::sin(p.y * 19 + p.x * 7);
        b = Mix(b, BLACK, 0.42f * Lim(1 - g / 0.011f, 0, 1)); b = Mix(b, { 70, 60, 50, 255 }, sporco * Lim(0.4f + 0.6f * v - n.y * 0.4f + (y0 - p.y), 0, 1)); return b; };
}
void Ruota(Modello& M, float x, float y, float z, float r, float larga, Color cerchio = ACCIAIO) {
    Pelle& g = M.Nuova(scu::PELLE, 0.020f, 0.85f, 1.4f); g.Cilindro(0, { x, y, z }, r, r, larga, 0.03f, GOMMA, 0.01f, { 90, 0, 0 });
    Pelle& c = M.Nuova(scu::METALLO, 0.016f, 0.25f, 0.4f); c.Cilindro(0, { x, y, z }, r * 0.58f, r * 0.58f, larga + 0.012f, 0.01f, cerchio, 0.01f, { 90, 0, 0 });
    for (int i = 0; i < 5; i++) { float a = i * TAU / 5; for (float s : { 1.0f, -1.0f }) c.Togli({ x + r * 0.36f * std::cos(a), y + r * 0.36f * std::sin(a), z + s * (larga + 0.02f) }, { r * 0.13f, r * 0.13f, 0.03f }, 0.004f); }
}
void Luce(Modello& M, Vector3 p, Vector3 s, Color c) { Pelle& l = M.Nuova(scu::LUCE, 0.016f, 0.1f, 0.1f); l.Uovo(0, p, s, c, 0.004f); }
void Getto(Modello& M, float x, float y, float z, float r, Color c = { 120, 210, 255, 255 }) {      // ugello acceso
    Pelle& o = M.Nuova(scu::METALLO, 0.016f, 0.35f, 0.5f); o.Arto(0, { x + 0.12f, y, z }, { x, y, z }, r, r * 1.12f, SCURO, 0.01f);
    Pelle& l = M.Nuova(scu::LUCE, 0.016f, 0.1f, 0.1f); l.Uovo(0, { x - r * 0.72f, y, z }, { r * 0.5f, r * 0.78f, r * 0.78f }, c, 0.01f);
}
// ala sottile: dal bordo della fusoliera alla punta, con la corda che si stringe
void Ala(Pelle& p, Vector3 r, Vector3 q, float cr, float cq, float sp, Color c, float k = 0.03f) {
    const int N = 34; for (int i = 0; i <= N; i++) { float t = i / (float)N, w = cr + (cq - cr) * t; Vector3 a{ r.x + (q.x - r.x) * t, r.y + (q.y - r.y) * t, r.z + (q.z - r.z) * t }; float h = std::sqrt((q.z - r.z) * (q.z - r.z) + (q.y - r.y) * (q.y - r.y)) / N; bool su = std::fabs(q.y - r.y) > std::fabs(q.z - r.z); p.Cassa(0, a, su ? Vector3{ w, h * 0.9f, sp } : Vector3{ w, sp, h * 0.9f }, sp * 0.8f, c, k); }
}
void Elica(Modello& M, float x, float y, float z, float r) {
    Pelle& e = M.Nuova(scu::METALLO, 0.014f, 0.3f, 0.5f); e.Uovo(0, { x + 0.03f, y, z }, { 0.09f, 0.055f, 0.055f }, { 210, 60, 40, 255 }, 0.01f);
    for (int i = 0; i < 3; i++) { float a = i * TAU / 3 + 0.5f; e.Arto(0, { x + 0.02f, y, z }, { x + 0.02f, y + r * std::cos(a), z + r * std::sin(a) }, 0.030f, 0.020f, SCURO, 0.01f); }
}
void Auto(Modello& M, const Tinte& t, bool bassa) {
    const float h = bassa ? -0.05f : 0; Color c = t.corpo;
    Pelle& p = M.Nuova(scu::GUSCIO, 0.022f, 0.10f, 0.15f);
    p.Cassa(0, { 0, 0.30f + h, 0 }, { 0.98f, 0.15f, 0.41f }, 0.12f, c, 0.02f); p.Cassa(0, { 0.55f, 0.36f + h, 0 }, { 0.38f, 0.11f, 0.37f }, 0.10f, c, 0.06f); p.Cassa(0, { -0.68f, 0.40f + h, 0 }, { 0.26f, 0.11f, 0.37f }, 0.09f, c, 0.06f);
    p.Uovo(0, { -0.10f, 0.52f + h, 0 }, { bassa ? 0.50f : 0.55f, bassa ? 0.22f : 0.30f, 0.34f }, c, 0.05f);
    for (float x : { 0.60f, -0.60f }) for (float z : { 1.0f, -1.0f }) p.Togli({ x, 0.18f, 0.40f * z }, { 0.225f, 0.225f, 0.17f }, 0.012f);
    p.dipingi = [=](Vector3 q, Vector3 n, Color b) {
        float y = q.y - h; bool cab = y > 0.47f && q.x > -0.66f && q.x < 0.44f;
        if (cab && n.y < 0.80f) { bool mont = (std::fabs(q.x + 0.12f) < 0.025f && std::fabs(n.z) > 0.5f) || (std::fabs(std::fabs(q.z) - 0.27f) < 0.020f && std::fabs(n.x) > 0.55f); if (!mont && y > 0.485f) return Mix({ 26, 36, 48, 255 }, t.vetro, Lim(0.25f + n.y * 0.7f, 0, 1)); }
        if (std::fabs(n.z) > 0.6f && y < 0.47f && y > 0.20f && (std::fabs(q.x + 0.13f) < 0.010f || std::fabs(q.x - 0.30f) < 0.010f || std::fabs(q.x + 0.55f) < 0.010f)) return Mix(b, BLACK, 0.7f);
        if (n.y > 0.7f && (std::fabs(q.x - 0.34f) < 0.010f || std::fabs(q.x + 0.66f) < 0.010f)) return Mix(b, BLACK, 0.6f);
        if (bassa && std::fabs(std::fabs(q.z) - 0.10f) < 0.045f && n.y > 0.3f) return t.ali;
        if (y < 0.20f) return Mix(b, { 30, 30, 34, 255 }, 0.7f); return b; };
    for (float x : { 0.60f, -0.60f }) for (float z : { 1.0f, -1.0f }) Ruota(M, x, 0.185f, 0.34f * z, 0.185f, 0.075f);
    for (float z : { 1.0f, -1.0f }) { Luce(M, { 0.93f, 0.35f + h, 0.27f * z }, { 0.045f, 0.045f, 0.075f }, { 255, 246, 210, 255 }); Luce(M, { -0.94f, 0.38f + h, 0.29f * z }, { 0.035f, 0.035f, 0.075f }, { 230, 30, 26, 255 }); }
    Pelle& g = M.Nuova(scu::METALLO, 0.018f, 0.2f, 0.3f); g.Cassa(0, { 0.97f, 0.24f + h, 0 }, { 0.045f, 0.035f, 0.38f }, 0.03f, bassa ? SCURO : ACCIAIO, 0.01f); g.Cassa(0, { -0.97f, 0.25f + h, 0 }, { 0.045f, 0.035f, 0.38f }, 0.03f, bassa ? SCURO : ACCIAIO, 0.01f);
    for (float z : { 1.0f, -1.0f }) g.Uovo(0, { 0.27f, 0.50f + h, 0.42f * z }, { 0.045f, 0.035f, 0.05f }, c, 0.01f);
    if (bassa) { Pelle& a = M.Nuova(scu::METALLO, 0.018f, 0.2f, 0.2f); a.Cassa(0, { -0.86f, 0.60f + h, 0 }, { 0.08f, 0.016f, 0.40f }, 0.014f, c, 0.01f); for (float z : { 0.28f, -0.28f }) a.Arto(0, { -0.86f, 0.46f + h, z }, { -0.86f, 0.60f + h, z }, 0.025f, 0.025f, SCURO, 0.01f); }
}
void Cingoli(Modello& M, float larga, float z0, float l, float h) {
    for (float z : { 1.0f, -1.0f }) {
        Pelle& g = M.Nuova(scu::METALLO, 0.022f, 0.7f, 1.2f); g.Cassa(0, { 0, h, z0 * z }, { l, h, larga }, h * 0.92f, { 60, 58, 56, 255 }, 0.01f);
        g.dipingi = [](Vector3 q, Vector3, Color b) { return Solco(q.x, 0.085f) < 0.014f ? Color{ 24, 22, 20, 255 } : Mix(b, { 120, 96, 70, 255 }, 0.35f + 0.3f * std::sin(q.x * 31)); };
        Pelle& r = M.Nuova(scu::METALLO, 0.018f, 0.4f, 0.6f); for (int i = 0; i < 5; i++) r.Cilindro(0, { -l * 0.78f + i * l * 0.39f, h * 0.92f, (z0 + larga * 0.25f) * z }, h * 0.60f, h * 0.60f, larga * 0.85f, 0.02f, { 96, 98, 90, 255 }, 0.01f, { 90, 0, 0 });
    }
}
void Scafo(Modello& M, const Tinte& t) {
    Cingoli(M, 0.15f, 0.47f, 0.96f, 0.17f); Pelle& p = M.Nuova(scu::METALLO, 0.022f, 0.6f, 0.9f);
    p.Cassa(0, { 0, 0.31f, 0 }, { 0.84f, 0.13f, 0.36f }, 0.05f, t.corpo, 0.02f); p.Cassa(0, { 0, 0.385f, 0 }, { 0.90f, 0.030f, 0.63f }, 0.025f, t.corpo, 0.02f); p.Cassa(0, { 0.74f, 0.33f, 0 }, { 0.22f, 0.10f, 0.36f }, 0.03f, t.corpo, 0.03f, { 0, 0, -28 });
    for (int i = 0; i < 4; i++) p.Cassa(0, { -0.62f, 0.44f, -0.24f + 0.16f * i }, { 0.17f, 0.025f, 0.05f }, 0.015f, SCURO, 0.004f);
    p.Cassa(0, { 0.10f, 0.45f, 0.54f }, { 0.26f, 0.045f, 0.075f }, 0.02f, t.corpo, 0.004f); p.Cassa(0, { -0.10f, 0.45f, -0.54f }, { 0.32f, 0.045f, 0.075f }, 0.02f, t.corpo, 0.004f); p.Arto(0, { -0.5f, 0.44f, 0.50f }, { -0.86f, 0.44f, 0.50f }, 0.05f, 0.05f, { 90, 60, 44, 255 }, 0.004f);
    p.dipingi = Lamiera(0.42f, 0.36f, 0.5f, 0.30f);
    for (float z : { 0.27f, -0.27f }) Luce(M, { 0.93f, 0.37f, z }, { 0.03f, 0.04f, 0.04f }, { 255, 240, 200, 255 });
}
void Torretta(Modello& M, const Tinte& t, float y) {
    Pelle& p = M.Nuova(scu::METALLO, 0.020f, 0.6f, 0.9f);
    p.Uovo(0, { 0, y, 0 }, { 0.42f, 0.18f, 0.36f }, t.corpo, 0.04f); p.Cassa(0, { -0.34f, y + 0.01f, 0 }, { 0.17f, 0.10f, 0.25f }, 0.04f, t.corpo, 0.04f); p.Cassa(0, { 0.36f, y, 0 }, { 0.10f, 0.09f, 0.14f }, 0.03f, t.corpo, 0.03f);
    p.Cilindro(0, { -0.07f, y + 0.18f, 0.13f }, 0.13f, 0.12f, 0.045f, 0.02f, t.corpo, 0.01f); p.Cilindro(0, { -0.07f, y + 0.22f, 0.13f }, 0.10f, 0.10f, 0.02f, 0.01f, Mix(t.corpo, BLACK, 0.35f), 0.01f); p.dipingi = Lamiera(0.30f, 0.28f, 0.45f, y);
    Pelle& c = M.Nuova(scu::METALLO, 0.016f, 0.4f, 0.5f); c.Arto(0, { 0.36f, y, 0 }, { 1.22f, y, 0 }, 0.062f, 0.048f, Mix(t.corpo, SCURO, 0.55f), 0.01f); c.Arto(0, { 1.14f, y, 0 }, { 1.30f, y, 0 }, 0.078f, 0.078f, SCURO, 0.01f); c.Togli({ 1.40f, y, 0 }, { 0.09f, 0.045f, 0.045f }, 0.004f);
    c.Arto(0, { 0.05f, y + 0.26f, -0.10f }, { 0.44f, y + 0.27f, -0.10f }, 0.024f, 0.018f, SCURO, 0.01f); c.Arto(0, { -0.42f, y + 0.08f, -0.16f }, { -0.48f, y + 0.56f, -0.16f }, 0.012f, 0.008f, SCURO, 0.004f);
}
void Fusoliera(Pelle& p, Color c, float r, float coda) { p.Arto(0, { 0.55f, 0, 0 }, { -0.10f, 0.01f, 0 }, r * 0.90f, r, c, 0.05f); p.Arto(0, { -0.10f, 0.01f, 0 }, { coda, 0.05f, 0 }, r, r * 0.30f, c, 0.05f); }
void AereoElica(Modello& M, const Tinte& t, int motori, bool doppia) {
    Pelle& p = M.Nuova(scu::METALLO, 0.020f, 0.35f, 0.5f); const float r = motori > 2 ? 0.13f : motori == 2 ? 0.12f : 0.145f, ap = motori > 2 ? 1.45f : motori == 2 ? 1.12f : 0.98f;
    Fusoliera(p, t.corpo, r, -0.95f); if (motori != 1) p.Uovo(0, { 0.62f, 0, 0 }, { 0.26f, r * 0.9f, r * 0.9f }, t.corpo, 0.05f);
    for (float z : { 1.0f, -1.0f }) {
        Ala(p, { 0.16f, doppia ? -0.12f : -0.03f, 0.05f * z }, { doppia ? 0.16f : 0.06f, doppia ? -0.09f : 0.05f, ap * z }, 0.24f, doppia ? 0.20f : 0.12f, 0.024f, t.ali); if (doppia) Ala(p, { 0.22f, 0.30f, 0 }, { 0.22f, 0.30f, ap * z }, 0.21f, 0.18f, 0.022f, t.ali);
        Ala(p, { -0.82f, 0.05f, 0.02f * z }, { -0.88f, 0.05f, 0.40f * z }, 0.14f, 0.08f, 0.018f, t.ali);
    }
    Ala(p, { -0.84f, 0.06f, 0 }, { -0.95f, 0.40f, 0 }, 0.15f, 0.08f, 0.020f, t.ali);
    Pelle& m = M.Nuova(scu::METALLO, 0.018f, 0.3f, 0.5f); std::vector<float> zz; if (motori == 1) zz = { 0 }; else for (int i = 0; i < motori / 2; i++) { zz.push_back(0.36f + 0.36f * i); zz.push_back(-0.36f - 0.36f * i); }
    for (float z : zz) { float x0 = motori == 1 ? 0.58f : 0.36f - 0.05f * std::fabs(z), rr = motori == 1 ? r * 1.02f : 0.088f, y = motori == 1 ? 0 : 0.02f; m.Arto(0, { x0 - (motori == 1 ? 0.05f : 0.42f), y, z }, { x0 + 0.06f, y, z }, motori == 1 ? rr : 0.03f, rr, motori == 1 ? Mix(t.corpo, SCURO, 0.4f) : t.corpo, 0.02f); m.Togli({ x0 + 0.06f + rr, y, z }, { 0.055f, rr * 0.80f, rr * 0.80f }, 0.006f); Elica(M, x0 + 0.08f + rr, y, z, motori == 1 ? 0.33f : 0.21f); }
    if (doppia) { Pelle& f = M.Nuova(scu::CUOIO, 0.014f, 0.6f, 0.6f); for (float z : { 0.70f, -0.70f }) for (float x : { 0.06f, 0.30f }) f.Arto(0, { x, -0.09f, z }, { x + 0.05f, 0.30f, z }, 0.017f, 0.017f, { 130, 90, 50, 255 }, 0.004f); for (float z : { 0.12f, -0.12f }) f.Arto(0, { 0.25f, 0.08f, z }, { 0.25f, 0.30f, z * 1.6f }, 0.017f, 0.017f, { 130, 90, 50, 255 }, 0.004f); }
    for (float z : { 0.20f, -0.20f }) if (motori == 1) Ruota(M, 0.30f, -0.30f, z, 0.085f, 0.03f);
    p.dipingi = [=](Vector3 q, Vector3 n, Color b) { b = Lamiera(0.20f, 0.22f, 0.22f)(q, n, b); float d = std::hypot(q.x - 0.12f, std::fabs(q.z) - ap * 0.74f); if (std::fabs(q.z) > 0.3f && d < 0.13f) return d < 0.055f ? t.vetro : d < 0.095f ? Color{ 244, 244, 240, 255 } : t.vetro; if (q.y < -0.04f && n.y < -0.3f) return Mix(b, { 190, 206, 214, 255 }, 0.6f); return b; };
    Pelle& v = M.Nuova(scu::GUSCIO, 0.016f, 0.04f, 0.05f); if (doppia) { v.Palla(0, { -0.10f, 0.17f, 0 }, 0.075f, { 120, 76, 44, 255 }, 0.01f); v.Uovo(0, { 0.08f, 0.15f, 0 }, { 0.03f, 0.06f, 0.08f }, { 150, 200, 220, 255 }, 0.004f); } else v.Uovo(0, { motori > 1 ? 0.52f : -0.04f, r * 0.80f, 0 }, { 0.22f, 0.095f, 0.080f }, { 70, 120, 150, 255 }, 0.01f);
    if (motori > 1) v.Uovo(0, { 0.86f, -0.01f, 0 }, { 0.07f, r * 0.72f, r * 0.72f }, { 70, 120, 150, 255 }, 0.01f);
}
void Astro(Modello& M, const Tinte& t, int stile) {        // 0 navetta tonda, 1 caccia, 2 cuneo, 3 jet, 4 incrociatore
    Pelle& p = M.Nuova(scu::METALLO, 0.020f, 0.28f, 0.45f), &a = M.Nuova(scu::METALLO, 0.018f, 0.3f, 0.5f), &d = M.Nuova(scu::METALLO, 0.016f, 0.35f, 0.6f);
    Vector3 cab{ 0.25f, 0.15f, 0 }; Vector3 cs{ 0.26f, 0.12f, 0.12f };
    if (stile == 0) {
        p.Uovo(0, { 0, 0, 0 }, { 0.90f, 0.27f, 0.44f }, t.corpo, 0.05f); p.Uovo(0, { -0.35f, 0.03f, 0 }, { 0.50f, 0.25f, 0.36f }, t.corpo, 0.05f); p.Togli({ 0.98f, -0.03f, 0 }, { 0.14f, 0.05f, 0.30f }, 0.02f);
        for (float z : { 1.0f, -1.0f }) { Ala(a, { -0.30f, -0.05f, 0.34f * z }, { -0.72f, -0.16f, 0.88f * z }, 0.28f, 0.12f, 0.030f, t.ali); Ala(a, { -0.52f, 0.12f, 0.26f * z }, { -0.88f, 0.52f, 0.40f * z }, 0.17f, 0.08f, 0.024f, t.ali); Getto(M, -0.90f, 0, 0.18f * z, 0.115f); d.Arto(0, { 0.10f, -0.12f, 0.42f * z }, { 0.72f, -0.12f, 0.42f * z }, 0.035f, 0.024f, SCURO, 0.01f); }
        cab = { 0.30f, 0.17f, 0 }; cs = { 0.33f, 0.16f, 0.21f };
    } else if (stile == 1) {
        p.Arto(0, { 1.0f, -0.02f, 0 }, { 0.20f, 0, 0 }, 0.022f, 0.15f, t.corpo, 0.05f); p.Arto(0, { 0.20f, 0, 0 }, { -0.75f, 0, 0 }, 0.15f, 0.17f, t.corpo, 0.05f);
        for (float z : { 1.0f, -1.0f }) { Ala(a, { -0.15f, 0, 0.10f * z }, { -0.62f, -0.04f, 0.92f * z }, 0.38f, 0.13f, 0.026f, t.ali); Ala(a, { -0.62f, 0.05f, 0.14f * z }, { -0.92f, 0.44f, 0.24f * z }, 0.17f, 0.08f, 0.020f, t.ali); p.Arto(0, { 0.12f, -0.02f, 0.20f * z }, { -0.78f, 0, 0.20f * z }, 0.085f, 0.115f, t.corpo, 0.04f); p.Togli({ 0.24f, -0.01f, 0.21f * z }, { 0.08f, 0.055f, 0.055f }, 0.01f); d.Arto(0, { -0.62f, -0.04f, 0.92f * z }, { 0.16f, -0.05f, 0.92f * z }, 0.036f, 0.020f, SCURO, 0.01f); Getto(M, -0.84f, 0, 0.20f * z, 0.10f); }
    } else if (stile == 2) {
        const int N = 46; for (int i = 0; i < N; i++) { float q = i / (N - 1.0f); p.Cassa(0, { 0.92f - 1.60f * q, 0, 0 }, { 0.03f, 0.018f + 0.105f * std::pow(q, 0.8f), 0.02f + 0.50f * q }, 0.016f, t.corpo, 0.03f); }
        for (float z : { 1.0f, -1.0f }) { Ala(a, { -0.46f, 0.08f, 0.34f * z }, { -0.86f, 0.46f, 0.50f * z }, 0.20f, 0.09f, 0.022f, t.ali); Ala(a, { -0.42f, -0.02f, 0.48f * z }, { -0.70f, -0.12f, 0.86f * z }, 0.24f, 0.10f, 0.024f, t.ali); Getto(M, -0.78f, 0, 0.24f * z, 0.105f); d.Arto(0, { -0.30f, 0.02f, 0.50f * z }, { 0.40f, 0, 0.44f * z }, 0.032f, 0.022f, SCURO, 0.01f); }
        p.Cassa(0, { -0.40f, 0.12f, 0 }, { 0.30f, 0.05f, 0.14f }, 0.03f, t.corpo, 0.04f); cab = { 0.02f, 0.10f, 0 }; cs = { 0.26f, 0.095f, 0.10f };
    } else if (stile == 3) {
        p.Arto(0, { 1.05f, -0.01f, 0 }, { 0.45f, 0, 0 }, 0.012f, 0.105f, t.corpo, 0.05f); p.Arto(0, { 0.45f, 0, 0 }, { -0.72f, 0, 0 }, 0.115f, 0.135f, t.corpo, 0.05f); Getto(M, -0.88f, 0, 0, 0.115f, { 255, 170, 70, 255 });
        for (float z : { 1.0f, -1.0f }) { p.Cassa(0, { 0.02f, -0.02f, 0.14f * z }, { 0.30f, 0.080f, 0.06f }, 0.03f, t.corpo, 0.04f); p.Togli({ 0.36f, -0.02f, 0.155f * z }, { 0.08f, 0.055f, 0.038f }, 0.008f); Ala(a, { -0.10f, -0.02f, 0.10f * z }, { -0.52f, -0.03f, 0.80f * z }, 0.36f, 0.10f, 0.018f, t.ali); Ala(a, { -0.72f, 0, 0.08f * z }, { -0.92f, 0, 0.42f * z }, 0.16f, 0.07f, 0.016f, t.ali); d.Arto(0, { -0.62f, -0.07f, 0.52f * z }, { -0.02f, -0.07f, 0.52f * z }, 0.030f, 0.026f, { 226, 226, 230, 255 }, 0.01f); d.Arto(0, { -0.02f, -0.07f, 0.52f * z }, { 0.08f, -0.07f, 0.52f * z }, 0.026f, 0.006f, { 200, 40, 30, 255 }, 0.01f); }
        Ala(a, { -0.62f, 0.10f, 0 }, { -0.94f, 0.52f, 0 }, 0.24f, 0.10f, 0.018f, t.ali); cab = { 0.42f, 0.10f, 0 }; cs = { 0.26f, 0.095f, 0.082f };
    } else {
        for (int i = 0; i < 46; i++) { float q = i / 45.0f; p.Cassa(0, { 1.05f - 1.9f * q, -0.02f, 0 }, { 0.035f, 0.05f + 0.15f * q, 0.05f + 0.30f * q }, 0.03f, t.corpo, 0.02f); }
        p.Cassa(0, { -0.45f, 0.22f, 0 }, { 0.36f, 0.08f, 0.18f }, 0.03f, t.corpo, 0.02f); p.Cassa(0, { -0.58f, 0.36f, 0 }, { 0.14f, 0.10f, 0.26f }, 0.03f, t.corpo, 0.02f); for (int i = 0; i < 14; i++) d.Cassa(0, { 0.70f - 0.11f * i, 0.10f + 0.05f * (i / 14.0f), (0.05f + 0.013f * i) * (i % 2 ? 1 : -1) }, { 0.045f, 0.035f, 0.03f }, 0.01f, i % 3 ? SCURO : ACCIAIO, 0.004f);
        for (float z : { 1.0f, -1.0f }) { Ala(a, { -0.55f, 0, 0.30f * z }, { -0.85f, 0, 0.75f * z }, 0.26f, 0.16f, 0.05f, t.ali); for (int k = 0; k < 3; k++) { float x = 0.35f - 0.35f * k, zz = (0.20f + 0.05f * k) * z; d.Palla(0, { x, 0.12f, zz }, 0.055f, SCURO, 0.01f); d.Arto(0, { x, 0.14f, zz }, { x + 0.18f, 0.16f, zz }, 0.018f, 0.014f, ACCIAIO, 0.01f); } Getto(M, -0.98f, 0, 0.20f * z, 0.12f, { 255, 150, 60, 255 }); }
        Getto(M, -0.98f, 0.02f, 0, 0.12f, { 255, 150, 60, 255 }); cab = { -0.42f, 0.40f, 0 }; cs = { 0.05f, 0.04f, 0.20f };
    }
    p.dipingi = Lamiera(0.19f, 0.17f, 0.18f, -0.1f); a.dipingi = Lamiera(0.17f, 0.19f, 0.15f, -0.2f);
    Pelle& v = M.Nuova(scu::GUSCIO, 0.016f, 0.03f, 0.04f); v.Uovo(0, cab, cs, t.vetro, 0.01f); v.dipingi = [cab](Vector3 q, Vector3, Color b) { return Solco(q.x - cab.x + 0.09f, 0.18f) < 0.010f ? Color{ 40, 44, 54, 255 } : b; };
}
void Fronde(Modello& M, const std::vector<Vector4>& palle, Color v, int foglie, float lungo) {
    Pelle& p = M.Nuova(scu::PELO, 0.045f, 0.9f, 1); for (auto& q : palle) p.Uovo(0, { q.x, q.y, q.z }, { q.w, q.w * 0.86f, q.w }, v, 0.08f);
    p.aculei.push_back({ foglie, lungo, lungo * 0.34f, { 0, 0.15f, 0 }, 0.35f, Color{ 0, 0, 0, 0 }, Mix(v, { 214, 230, 120, 255 }, 0.38f), nullptr });
    p.dipingi = [v](Vector3 q, Vector3 n, Color) { float r = 0.5f + 0.5f * std::sin(q.x * 13 + 3 * std::sin(q.z * 9)) * std::sin(q.y * 11 + q.z * 8); return Mix(Mix(v, BLACK, 0.62f), Mix(v, { 196, 214, 96, 255 }, 0.25f), Lim(0.45f + 0.45f * n.y + 0.25f * (r - 0.5f), 0, 1)); };
}
}  // namespace

void Scolpisci(Modello& M, int k, Tinte t) {
    if (k == RUOTA) { Ruota(M, 0, 0, 0, 0.5f, 0.16f, t.corpo); return; }
    if (k == BICI) { for (float x : { 0.56f, -0.56f }) { Ruota(M, x, 0.30f, 0, 0.30f, 0.022f, t.ali); } }
    if (k >= TARTARUGA) { Scolpisci3(M, k, t); return; }
    if (k >= SATELLITE) { Scolpisci2(M, k, t); return; }
    switch (k) {
    case BERLINA: Auto(M, t, false); break;
    case SPORTIVA: Auto(M, t, true); break;
    case FURGONE: case CAMION: {
        bool cam = k == CAMION; const float L = cam ? 1.45f : 0.98f; Pelle& p = M.Nuova(scu::GUSCIO, 0.024f, 0.12f, 0.15f), &q = M.Nuova(scu::METALLO, 0.026f, 0.45f, 0.6f);
        float xc = L - 0.24f; p.Cassa(0, { xc, 0.46f, 0 }, { 0.26f, 0.30f, 0.39f }, 0.09f, t.corpo, 0.03f); p.Cassa(0, { xc + 0.02f, 0.26f, 0 }, { 0.28f, 0.10f, 0.41f }, 0.05f, t.corpo, 0.03f); if (cam) p.Cassa(0, { xc - 0.12f, 0.82f, 0 }, { 0.12f, 0.09f, 0.33f }, 0.06f, t.corpo, 0.04f);
        p.dipingi = [=](Vector3 w, Vector3 n, Color b) { if (w.y > 0.50f && w.y < 0.72f && (n.x > 0.6f || (std::fabs(n.z) > 0.6f && w.x > xc - 0.10f && w.x < xc + 0.18f)) && std::fabs(w.z) < (n.x > 0.6f ? 0.33f : 9.f)) return Mix({ 28, 38, 50, 255 }, t.vetro, 0.35f); if (n.x > 0.6f && w.y > 0.28f && w.y < 0.42f && std::fabs(w.z) < 0.24f) return Solco(w.y, 0.04f) < 0.011f ? BLACK : ACCIAIO; return b; };
        q.Cassa(0, { -0.26f, 0.60f, 0 }, { L - 0.30f, 0.38f, 0.42f }, 0.03f, cam ? t.ali : t.corpo, 0.01f); q.Cassa(0, { -0.1f, 0.20f, 0 }, { L - 0.12f, 0.05f, 0.30f }, 0.03f, SCURO, 0.01f); q.dipingi = [=](Vector3 w, Vector3 n, Color b) { if (cam && std::fabs(n.z) > 0.6f && std::fabs(w.y - 0.62f) < 0.10f) return t.corpo; return Lamiera(cam ? 0.11f : 0.45f, 0.42f, 0.25f, 0.3f)(w, n, b); };
        for (float z : { 1.0f, -1.0f }) { Ruota(M, xc, 0.18f, 0.34f * z, 0.18f, 0.08f); Ruota(M, -L * 0.62f, 0.18f, 0.34f * z, 0.18f, 0.09f); if (cam) { Ruota(M, -L * 0.62f + 0.40f, 0.18f, 0.34f * z, 0.18f, 0.09f); } Luce(M, { L + 0.05f, 0.27f, 0.30f * z }, { 0.03f, 0.05f, 0.06f }, { 255, 246, 210, 255 }); Luce(M, { -L - 0.02f, 0.30f, 0.33f * z }, { 0.03f, 0.05f, 0.05f }, { 230, 30, 26, 255 }); } break; }
    case TRATTORE: {
        Pelle& p = M.Nuova(scu::METALLO, 0.022f, 0.35f, 0.5f); p.Cassa(0, { 0.42f, 0.50f, 0 }, { 0.46f, 0.17f, 0.20f }, 0.06f, t.corpo, 0.02f); p.Cassa(0, { -0.40f, 0.42f, 0 }, { 0.40f, 0.12f, 0.26f }, 0.05f, t.corpo, 0.03f); for (float z : { 1.0f, -1.0f }) p.Uovo(0, { -0.50f, 0.68f, 0.44f * z }, { 0.40f, 0.10f, 0.13f }, t.corpo, 0.03f); p.dipingi = [=](Vector3 q, Vector3 n, Color b) { return n.x > 0.6f && Solco(q.y, 0.05f) < 0.013f ? Color{ 24, 24, 26, 255 } : std::fabs(q.y - 0.50f) < 0.025f && std::fabs(n.z) > 0.6f ? t.ali : b; };
        Pelle& s = M.Nuova(scu::CUOIO, 0.018f, 0.6f, 0.8f); s.Cassa(0, { -0.48f, 0.66f, 0 }, { 0.16f, 0.05f, 0.17f }, 0.04f, { 60, 44, 36, 255 }, 0.02f); s.Cassa(0, { -0.64f, 0.82f, 0 }, { 0.04f, 0.16f, 0.17f }, 0.03f, { 60, 44, 36, 255 }, 0.03f); Pelle& m = M.Nuova(scu::METALLO, 0.014f, 0.3f, 0.5f); m.Arto(0, { 0.55f, 0.60f, 0.10f }, { 0.55f, 1.02f, 0.10f }, 0.035f, 0.035f, SCURO, 0.01f); m.Arto(0, { -0.08f, 0.60f, 0 }, { -0.20f, 0.86f, 0 }, 0.02f, 0.02f, SCURO, 0.01f); for (int i = 0; i < 12; i++) { float a = i * TAU / 12, b = a + TAU / 12; m.Arto(0, { -0.21f + 0.03f * std::cos(a), 0.87f + 0.05f * std::cos(a), 0.12f * std::sin(a) }, { -0.21f + 0.03f * std::cos(b), 0.87f + 0.05f * std::cos(b), 0.12f * std::sin(b) }, 0.016f, 0.016f, SCURO, 0.004f); }
        for (float z : { 1.0f, -1.0f }) { Ruota(M, -0.50f, 0.36f, 0.44f * z, 0.37f, 0.11f, t.ali); Ruota(M, 0.62f, 0.20f, 0.34f * z, 0.20f, 0.07f, t.ali); Luce(M, { 0.89f, 0.54f, 0.13f * z }, { 0.03f, 0.05f, 0.05f }, { 255, 244, 200, 255 }); } break; }
    case MOTO: {
        for (float x : { 0.62f, -0.62f }) { Ruota(M, x, 0.26f, 0, 0.26f, 0.06f); } Pelle& p = M.Nuova(scu::GUSCIO, 0.018f, 0.10f, 0.15f); p.Uovo(0, { 0.10f, 0.62f, 0 }, { 0.28f, 0.13f, 0.12f }, t.corpo, 0.04f); p.Uovo(0, { -0.62f, 0.56f, 0 }, { 0.26f, 0.05f, 0.09f }, t.corpo, 0.04f); p.Uovo(0, { 0.64f, 0.54f, 0 }, { 0.20f, 0.04f, 0.08f }, t.corpo, 0.04f);
        Pelle& m = M.Nuova(scu::METALLO, 0.016f, 0.3f, 0.6f); m.Cassa(0, { 0.02f, 0.34f, 0 }, { 0.20f, 0.15f, 0.11f }, 0.04f, ACCIAIO, 0.02f); for (float z : { 0.09f, -0.09f }) { m.Arto(0, { 0.62f, 0.26f, z }, { 0.40f, 0.82f, z }, 0.024f, 0.024f, ACCIAIO, 0.01f); m.Arto(0, { -0.62f, 0.26f, z }, { -0.10f, 0.40f, z }, 0.026f, 0.026f, SCURO, 0.01f); } m.Arto(0, { 0.12f, 0.24f, 0.13f }, { -0.74f, 0.28f, 0.14f }, 0.035f, 0.055f, ACCIAIO, 0.01f); m.Arto(0, { 0.36f, 0.86f, 0.30f }, { 0.40f, 0.84f, 0 }, 0.022f, 0.022f, SCURO, 0.01f); m.Arto(0, { 0.36f, 0.86f, -0.30f }, { 0.40f, 0.84f, 0 }, 0.022f, 0.022f, SCURO, 0.01f);
        Pelle& s = M.Nuova(scu::CUOIO, 0.016f, 0.6f, 0.8f); s.Uovo(0, { -0.32f, 0.63f, 0 }, { 0.26f, 0.06f, 0.11f }, { 40, 34, 32, 255 }, 0.03f); Luce(M, { 0.56f, 0.74f, 0 }, { 0.07f, 0.07f, 0.07f }, { 255, 244, 200, 255 });
        Pelle& c = M.Nuova(scu::CUOIO, 0.018f, 0.6f, 0.7f); c.Arto(0, { -0.26f, 0.72f, 0 }, { -0.04f, 1.12f, 0 }, 0.13f, 0.15f, t.ali, 0.05f); for (float z : { 1.0f, -1.0f }) { c.Arto(0, { -0.02f, 1.12f, 0.15f * z }, { 0.12f, 0.92f, 0.25f * z }, 0.06f, 0.05f, t.ali, 0.03f); c.Arto(0, { 0.12f, 0.92f, 0.25f * z }, { 0.34f, 0.87f, 0.26f * z }, 0.05f, 0.04f, t.ali, 0.03f); c.Arto(0, { -0.22f, 0.70f, 0.10f * z }, { 0.14f, 0.58f, 0.17f * z }, 0.09f, 0.07f, { 50, 56, 80, 255 }, 0.03f); c.Arto(0, { 0.14f, 0.58f, 0.17f * z }, { -0.02f, 0.26f, 0.17f * z }, 0.07f, 0.05f, { 50, 56, 80, 255 }, 0.03f); } Pelle& h = M.Nuova(scu::GUSCIO, 0.016f, 0.08f, 0.1f); h.Uovo(0, { 0.05f, 1.36f, 0 }, { 0.155f, 0.155f, 0.135f }, t.corpo, 0.01f); h.dipingi = [](Vector3 q, Vector3, Color b) { return q.x > 0.10f && q.y > 1.31f && q.y < 1.41f ? Color{ 26, 32, 44, 255 } : b; }; break; }
    case MONOPOSTO: {
        Pelle& p = M.Nuova(scu::GUSCIO, 0.020f, 0.10f, 0.15f); p.Arto(0, { 1.02f, 0.17f, 0 }, { 0.10f, 0.26f, 0 }, 0.045f, 0.15f, t.corpo, 0.05f); p.Cassa(0, { -0.28f, 0.24f, 0 }, { 0.50f, 0.13f, 0.17f }, 0.07f, t.corpo, 0.05f); for (float z : { 1.0f, -1.0f }) { p.Cassa(0, { -0.22f, 0.20f, 0.27f * z }, { 0.34f, 0.10f, 0.12f }, 0.05f, t.corpo, 0.04f); p.Togli({ 0.14f, 0.20f, 0.28f * z }, { 0.06f, 0.07f, 0.08f }, 0.01f); } p.Arto(0, { -0.20f, 0.48f, 0 }, { -0.75f, 0.32f, 0 }, 0.10f, 0.08f, t.corpo, 0.05f); p.Togli({ 0.06f, 0.44f, 0 }, { 0.17f, 0.12f, 0.11f }, 0.01f);
        p.dipingi = [=](Vector3 q, Vector3 n, Color b) { if (std::fabs(q.z) < 0.035f && n.y > 0.2f) return t.ali; float d = std::hypot(q.x - 0.52f, q.z); if (d < 0.095f && n.y > 0.3f) return Color{ 250, 250, 250, 255 }; return b; };
        Pelle& a = M.Nuova(scu::METALLO, 0.018f, 0.2f, 0.2f); a.materia = scu::GUSCIO; a.Cassa(0, { 0.94f, 0.10f, 0 }, { 0.13f, 0.018f, 0.50f }, 0.015f, t.ali, 0.01f); a.Cassa(0, { -0.92f, 0.60f, 0 }, { 0.12f, 0.022f, 0.46f }, 0.018f, t.ali, 0.01f); a.Cassa(0, { -0.82f, 0.50f, 0 }, { 0.08f, 0.015f, 0.44f }, 0.012f, t.ali, 0.01f); for (float z : { 1.0f, -1.0f }) { a.Cassa(0, { 0.94f, 0.15f, 0.50f * z }, { 0.14f, 0.07f, 0.014f }, 0.012f, t.corpo, 0.01f); a.Cassa(0, { -0.90f, 0.50f, 0.46f * z }, { 0.16f, 0.14f, 0.014f }, 0.012f, t.corpo, 0.01f); }
        Pelle& s = M.Nuova(scu::METALLO, 0.014f, 0.3f, 0.4f); for (float x : { 0.62f, -0.66f }) for (float z : { 1.0f, -1.0f }) { s.Arto(0, { x + 0.10f, 0.24f, 0.08f * z }, { x, 0.23f, 0.46f * z }, 0.017f, 0.017f, SCURO, 0.004f); s.Arto(0, { x - 0.12f, 0.20f, 0.08f * z }, { x, 0.18f, 0.46f * z }, 0.017f, 0.017f, SCURO, 0.004f); Ruota(M, x, 0.21f, 0.50f * z, x > 0 ? 0.20f : 0.22f, x > 0 ? 0.09f : 0.12f); } for (float z : { 0.10f, -0.10f }) s.Arto(0, { -0.60f, 0.24f, z }, { -0.98f, 0.27f, z * 1.4f }, 0.035f, 0.045f, ACCIAIO, 0.01f);
        Pelle& h = M.Nuova(scu::GUSCIO, 0.015f, 0.06f, 0.1f); h.Uovo(0, { 0.0f, 0.49f, 0 }, { 0.115f, 0.115f, 0.10f }, t.vetro, 0.01f); h.dipingi = [](Vector3 q, Vector3, Color b) { return q.x > 0.04f && q.y > 0.46f && q.y < 0.54f ? Color{ 24, 30, 40, 255 } : b; }; Luce(M, { -1.0f, 0.22f, 0 }, { 0.03f, 0.04f, 0.06f }, { 255, 40, 30, 255 }); break; }
    case TAGLIAERBA: {
        Pelle& p = M.Nuova(scu::METALLO, 0.020f, 0.2f, 0.3f); p.Uovo(0, { 0.15f, 0.26f, 0 }, { 0.52f, 0.15f, 0.42f }, t.corpo, 0.03f); p.Cilindro(0, { 0.15f, 0.44f, 0 }, 0.20f, 0.17f, 0.10f, 0.03f, SCURO, 0.02f); p.Cilindro(0, { 0.15f, 0.56f, 0 }, 0.12f, 0.10f, 0.03f, 0.02f, t.corpo, 0.01f); for (float z : { 0.26f, -0.26f }) { p.Arto(0, { -0.26f, 0.28f, z }, { -0.98f, 0.98f, z }, 0.026f, 0.026f, ACCIAIO, 0.01f); } p.Arto(0, { -0.98f, 0.98f, 0.26f }, { -0.98f, 0.98f, -0.26f }, 0.034f, 0.034f, SCURO, 0.01f);
        Pelle& s = M.Nuova(scu::STOFFA, 0.022f, 0.8f, 1); s.Uovo(0, { -0.52f, 0.40f, 0 }, { 0.26f, 0.20f, 0.24f }, { 70, 90, 70, 255 }, 0.03f); for (float x : { 0.52f, -0.22f }) for (float z : { 1.0f, -1.0f }) Ruota(M, x, 0.13f, 0.40f * z, 0.13f, 0.045f); break; }
    case CARRO: Scafo(M, t); Torretta(M, t, 0.56f); break;
    case SCAFO: Scafo(M, t); break;
    case TORRETTA: Torretta(M, t, 0); break;
    case ELICOTTERO: {
        Pelle& p = M.Nuova(scu::METALLO, 0.022f, 0.35f, 0.5f); p.Uovo(0, { 0.32f, 0, 0 }, { 0.46f, 0.25f, 0.24f }, t.corpo, 0.06f); p.Arto(0, { 0, 0.08f, 0 }, { -1.05f, 0.16f, 0 }, 0.16f, 0.045f, t.corpo, 0.06f); p.Cassa(0, { 0.10f, 0.24f, 0 }, { 0.26f, 0.08f, 0.13f }, 0.05f, t.corpo, 0.05f); Ala(p, { -1.0f, 0.16f, 0 }, { -1.15f, 0.44f, 0 }, 0.12f, 0.07f, 0.02f, t.ali); p.dipingi = [=](Vector3 q, Vector3 n, Color b) { if (q.x > 0.42f && q.y > -0.08f && !(std::fabs(q.z) < 0.014f) && Solco(q.x - 0.44f, 0.20f) > 0.012f) return Mix({ 26, 40, 52, 255 }, t.vetro, Lim(0.3f + n.y * 0.6f, 0, 1)); return Lamiera(0.24f, 0.22f, 0.3f)(q, n, b); };
        Pelle& m = M.Nuova(scu::METALLO, 0.016f, 0.35f, 0.6f); m.Arto(0, { 0.10f, 0.30f, 0 }, { 0.10f, 0.42f, 0 }, 0.035f, 0.030f, SCURO, 0.01f); for (int i = 0; i < 4; i++) { float a = i * TAU / 4 + 0.35f; m.Arto(0, { 0.10f, 0.42f, 0 }, { 0.10f + 1.05f * std::cos(a), 0.40f, 1.05f * std::sin(a) }, 0.028f, 0.024f, SCURO, 0.01f); } for (int i = 0; i < 3; i++) { float a = i * TAU / 3; m.Arto(0, { -1.12f, 0.30f, 0.05f }, { -1.12f + 0.20f * std::cos(a), 0.30f + 0.20f * std::sin(a), 0.05f }, 0.016f, 0.014f, SCURO, 0.01f); }
        for (float z : { 1.0f, -1.0f }) { m.Arto(0, { 0.66f, -0.40f, 0.24f * z }, { -0.24f, -0.40f, 0.24f * z }, 0.024f, 0.024f, SCURO, 0.01f); for (float x : { 0.46f, 0.06f }) m.Arto(0, { x, -0.18f, 0.12f * z }, { x, -0.40f, 0.24f * z }, 0.018f, 0.018f, SCURO, 0.01f); m.Arto(0, { 0.02f, -0.08f, 0.34f * z }, { 0.40f, -0.08f, 0.34f * z }, 0.065f, 0.055f, ACCIAIO, 0.01f); m.Arto(0, { 0.18f, -0.06f, 0.18f * z }, { 0.18f, -0.06f, 0.34f * z }, 0.03f, 0.03f, SCURO, 0.01f); } break; }
    case MOTOSCAFO: case CANNONIERA: {
        bool g = k == CANNONIERA; Pelle& p = M.Nuova(scu::METALLO, 0.024f, g ? 0.5f : 0.10f, g ? 0.8f : 0.15f); const int N = 44; for (int i = 0; i < N; i++) { float q = i / (N - 1.0f), w = 0.02f + (g ? 0.25f : 0.31f) * std::pow(std::sin(std::min(1.0f, q * 1.25f) * 1.5708f), 0.8f); p.Cassa(0, { 1.15f - 2.1f * q, 0.02f * (1 - q), 0 }, { 0.04f, 0.13f + 0.05f * (1 - q), w }, 0.05f, t.corpo, 0.03f); }
        p.dipingi = [=](Vector3 q, Vector3 n, Color b) { if (q.y < -0.06f) return Mix(b, { 130, 34, 28, 255 }, 0.8f); if (n.y > 0.75f) return Solco(q.z, 0.05f) < 0.007f ? Color{ 84, 58, 36, 255 } : g ? Mix({ 150, 142, 126, 255 }, { 120, 112, 100, 255 }, 0.5f + 0.5f * std::sin(q.x * 40)) : Mix({ 178, 122, 70, 255 }, { 150, 96, 52, 255 }, 0.5f + 0.5f * std::sin(q.x * 25 + q.z * 60)); if (!g && std::fabs(q.y - 0.05f) < 0.025f) return t.ali; return b; };
        Pelle& c = M.Nuova(scu::METALLO, 0.020f, 0.35f, 0.5f); Pelle& v = M.Nuova(scu::GUSCIO, 0.016f, 0.04f, 0.05f);
        if (g) { c.Cassa(0, { -0.10f, 0.26f, 0 }, { 0.34f, 0.12f, 0.17f }, 0.03f, t.ali, 0.01f); c.Cassa(0, { 0.02f, 0.44f, 0 }, { 0.16f, 0.09f, 0.14f }, 0.03f, t.ali, 0.01f); c.Cilindro(0, { -0.26f, 0.48f, 0 }, 0.08f, 0.07f, 0.13f, 0.02f, SCURO, 0.01f); c.Arto(0, { 0, 0.5f, 0 }, { 0, 0.92f, 0 }, 0.018f, 0.012f, SCURO, 0.01f); v.Cassa(0, { 0.16f, 0.46f, 0 }, { 0.03f, 0.035f, 0.12f }, 0.01f, { 50, 80, 100, 255 }, 0.004f); for (float x : { 0.62f, -0.70f }) { c.Uovo(0, { x, 0.22f, 0 }, { 0.14f, 0.09f, 0.12f }, Mix(t.corpo, SCURO, 0.4f), 0.02f); for (float z : { 0.04f, -0.04f }) c.Arto(0, { x + (x > 0 ? 0.10f : -0.10f), 0.24f, z }, { x + (x > 0 ? 0.42f : -0.42f), 0.27f, z }, 0.022f, 0.018f, SCURO, 0.004f); } }
        else { c.Cassa(0, { -0.02f, 0.18f, 0 }, { 0.26f, 0.06f, 0.20f }, 0.05f, t.corpo, 0.03f); v.Uovo(0, { 0.14f, 0.26f, 0 }, { 0.07f, 0.10f, 0.22f }, t.vetro, 0.01f); Pelle& s = M.Nuova(scu::CUOIO, 0.018f, 0.5f, 0.6f); for (float z : { 0.11f, -0.11f }) s.Cassa(0, { -0.28f, 0.22f, z }, { 0.05f, 0.09f, 0.08f }, 0.03f, { 236, 228, 212, 255 }, 0.02f); c.Cassa(0, { -0.98f, 0.12f, 0 }, { 0.10f, 0.14f, 0.12f }, 0.04f, SCURO, 0.01f); } break; }
    case ROVER: {
        Pelle& p = M.Nuova(scu::METALLO, 0.022f, 0.3f, 0.5f); p.Cassa(0, { 0, 0.48f, 0 }, { 0.90f, 0.13f, 0.34f }, 0.08f, t.corpo, 0.03f); p.Cassa(0, { -0.52f, 0.62f, 0 }, { 0.30f, 0.10f, 0.28f }, 0.05f, t.corpo, 0.03f); p.dipingi = [=](Vector3 q, Vector3 n, Color b) { if (std::fabs(n.z) > 0.6f && std::fabs(q.y - 0.45f) < 0.035f) return t.ali; return Lamiera(0.30f, 0.34f, 0.3f, 0.4f)(q, n, b); };
        Pelle& v = M.Nuova(scu::GUSCIO, 0.018f, 0.03f, 0.04f); v.Uovo(0, { 0.18f, 0.66f, 0 }, { 0.34f, 0.25f, 0.25f }, t.vetro, 0.01f); v.dipingi = [](Vector3 q, Vector3, Color b) { return Solco(q.x, 0.18f) < 0.012f ? Color{ 200, 204, 212, 255 } : b; };
        Pelle& m = M.Nuova(scu::METALLO, 0.016f, 0.35f, 0.6f); m.Arto(0, { -0.55f, 0.72f, 0 }, { -0.50f, 1.04f, 0 }, 0.045f, 0.035f, SCURO, 0.01f); m.Arto(0, { 0.62f, 0.58f, 0 }, { 1.12f, 0.60f, 0 }, 0.05f, 0.036f, SCURO, 0.01f); m.Arto(0, { -0.80f, 0.70f, 0.18f }, { -0.88f, 1.22f, 0.18f }, 0.012f, 0.009f, ACCIAIO, 0.004f); m.Palla(0, { -0.88f, 1.23f, 0.18f }, 0.03f, { 220, 50, 40, 255 }, 0.004f); m.Cassa(0, { 0, 0.34f, 0 }, { 0.72f, 0.03f, 0.26f }, 0.02f, SCURO, 0.01f);
        Luce(M, { 0.90f, 0.50f, 0.20f }, { 0.03f, 0.06f, 0.06f }, { 255, 246, 210, 255 }); Luce(M, { 0.90f, 0.50f, -0.20f }, { 0.03f, 0.06f, 0.06f }, { 255, 246, 210, 255 }); break; }
    case BIPLANO: AereoElica(M, t, 1, true); break;
    case CACCIA_ELICA: AereoElica(M, t, 1, false); break;
    case BIMOTORE: AereoElica(M, t, 2, false); break;
    case BOMBARDIERE: AereoElica(M, t, 6, false); break;
    case JET: Astro(M, t, 3); break;
    case NAVETTA: Astro(M, t, 0); break;
    case CACCIA_STELLARE: Astro(M, t, 1); break;
    case CUNEO: Astro(M, t, 2); break;
    case INCROCIATORE: Astro(M, t, 4); break;
    case DISCO: {
        Pelle& p = M.Nuova(scu::METALLO, 0.022f, 0.15f, 0.3f); p.Uovo(0, { 0, 0, 0 }, { 1.0f, 0.17f, 1.0f }, t.corpo, 0.02f); p.Uovo(0, { 0, 0.10f, 0 }, { 0.56f, 0.13f, 0.56f }, t.corpo, 0.04f); p.Uovo(0, { 0, -0.12f, 0 }, { 0.42f, 0.13f, 0.42f }, SCURO, 0.04f); p.dipingi = [](Vector3 q, Vector3, Color b) { float a = std::atan2(q.z, q.x), r = std::hypot(q.x, q.z); if (Solco(a, TAU / 16) * r < 0.012f || std::fabs(r - 0.72f) < 0.012f) return Mix(b, BLACK, 0.55f); return b; };
        Pelle& v = M.Nuova(scu::GUSCIO, 0.018f, 0.03f, 0.04f); v.Uovo(0, { 0, 0.18f, 0 }, { 0.34f, 0.27f, 0.34f }, t.vetro, 0.01f); Pelle& l = M.Nuova(scu::LUCE, 0.016f, 0.1f, 0.1f); for (int i = 0; i < 12; i++) { float a = i * TAU / 12 + 0.1f; l.Palla(0, { 0.90f * std::cos(a), 0.035f, 0.90f * std::sin(a) }, 0.055f, t.ali, 0.004f); } break; }
    case RAZZO: { Pelle& p = M.Nuova(scu::METALLO, 0.020f, 0.2f, 0.3f); p.Arto(0, { -0.72f, 0, 0 }, { 0.35f, 0, 0 }, 0.17f, 0.19f, t.corpo, 0.03f); p.Arto(0, { 0.35f, 0, 0 }, { 1.0f, 0, 0 }, 0.19f, 0.012f, t.corpo, 0.03f); p.dipingi = [=](Vector3 q, Vector3 n, Color b) { if (q.x > 0.52f || std::fabs(q.x + 0.30f) < 0.07f) return t.ali; return Lamiera(0.24f, 0.5f, 0.2f)(q, n, b); }; Pelle& a = M.Nuova(scu::METALLO, 0.018f, 0.25f, 0.4f); for (int i = 0; i < 4; i++) { float b = i * TAU / 4 + 0.785f; for (int j = 0; j < 5; j++) { float q = j / 4.0f; a.Palla(0, { -0.52f - 0.36f * q, (0.18f + 0.28f * q) * std::cos(b), (0.18f + 0.28f * q) * std::sin(b) }, 0.075f - 0.03f * q, t.ali, 0.05f); a.Palla(0, { -0.72f - 0.12f * q, (0.18f + 0.28f * q) * std::cos(b), (0.18f + 0.28f * q) * std::sin(b) }, 0.075f - 0.03f * q, t.ali, 0.05f); } } Getto(M, -0.96f, 0, 0, 0.14f, { 255, 170, 70, 255 }); break; }
    case STAZIONE: {
        Pelle& p = M.Nuova(scu::METALLO, 0.026f, 0.35f, 0.6f), &d = M.Nuova(scu::METALLO, 0.022f, 0.3f, 0.6f); p.Uovo(0, { 0, 0, 0 }, { 0.36f, 0.24f, 0.36f }, t.corpo, 0.04f); for (int i = 0; i < 24; i++) { float a = i * TAU / 24, b = a + TAU / 24; p.Arto(0, { 0.68f * std::cos(a), 0, 0.68f * std::sin(a) }, { 0.68f * std::cos(b), 0, 0.68f * std::sin(b) }, 0.115f, 0.115f, t.corpo, 0.02f); } for (int i = 0; i < 6; i++) { float a = i * TAU / 6; p.Arto(0, { 0.2f * std::cos(a), 0, 0.2f * std::sin(a) }, { 0.95f * std::cos(a), 0, 0.95f * std::sin(a) }, 0.07f, 0.06f, SCURO, 0.03f); d.Palla(0, { 0.95f * std::cos(a), 0.02f, 0.95f * std::sin(a) }, 0.145f, t.ali, 0.01f); d.Togli({ 0.95f * std::cos(a), 0.17f, 0.95f * std::sin(a) }, { 0.08f, 0.07f, 0.08f }, 0.01f); }
        p.dipingi = [](Vector3 q, Vector3, Color b) { float a = std::atan2(q.z, q.x), r = std::hypot(q.x, q.z); if (Solco(a, TAU / 24) * r < 0.011f || std::fabs(r - 0.68f) < 0.012f) return Mix(b, BLACK, 0.6f); if (r > 0.6f && q.y > 0.04f && std::sin(a * 48) > 0.75f && r > 0.72f) return Color{ 255, 230, 140, 255 }; return b; }; Luce(M, { 0, 0.20f, 0 }, { 0.16f, 0.10f, 0.16f }, t.vetro); break; }
    case ANELLO: { Pelle& p = M.Nuova(scu::METALLO, 0.020f, 0.15f, 0.3f); for (int i = 0; i < 28; i++) { float a = i * TAU / 28, b = a + TAU / 28; p.Arto(0, { 0.76f * std::cos(a), 0, 0.76f * std::sin(a) }, { 0.76f * std::cos(b), 0, 0.76f * std::sin(b) }, 0.15f, 0.15f, t.corpo, 0.02f); } for (int i = 0; i < 4; i++) { float a = i * TAU / 4 + 0.785f; p.Arto(0, { 0, 0, 0 }, { 0.72f * std::cos(a), 0, 0.72f * std::sin(a) }, 0.07f, 0.05f, SCURO, 0.03f); } p.dipingi = [](Vector3 q, Vector3, Color b) { float a = std::atan2(q.z, q.x); return Solco(a, TAU / 12) * 0.8f < 0.014f ? Mix(b, BLACK, 0.6f) : b; }; Luce(M, { 0, 0.02f, 0 }, { 0.24f, 0.17f, 0.24f }, t.ali); break; }
    case SONDA: { Pelle& p = M.Nuova(scu::METALLO, 0.020f, 0.2f, 0.4f); p.Palla(0, { 0, 0, 0 }, 0.42f, t.corpo, 0.03f); for (int i = 0; i < 4; i++) { float a = i * TAU / 4 + 0.785f; p.Arto(0, { 0.3f * std::cos(a), 0, 0.3f * std::sin(a) }, { 0.92f * std::cos(a), 0.05f, 0.92f * std::sin(a) }, 0.13f, 0.03f, t.ali, 0.05f); p.Uovo(0, { 0.72f * std::cos(a), 0.03f, 0.72f * std::sin(a) }, { 0.22f, 0.035f, 0.22f }, t.ali, 0.03f); } p.dipingi = [](Vector3 q, Vector3, Color b) { return std::fabs(q.y) < 0.018f && std::hypot(q.x, q.z) < 0.5f ? Color{ 30, 30, 36, 255 } : b; }; Luce(M, { 0, 0.33f, 0 }, { 0.17f, 0.13f, 0.17f }, t.vetro); Luce(M, { 0.36f, 0.08f, 0 }, { 0.10f, 0.12f, 0.14f }, t.vetro); break; }
    case CANNONE: { Pelle& p = M.Nuova(scu::METALLO, 0.022f, 0.45f, 0.7f); p.Cilindro(0, { 0, -0.10f, 0 }, 0.62f, 0.52f, 0.12f, 0.03f, Mix(t.corpo, BLACK, 0.2f), 0.02f); p.Uovo(0, { 0, 0.10f, 0 }, { 0.42f, 0.36f, 0.42f }, t.corpo, 0.03f); p.dipingi = Lamiera(0.26f, 0.26f, 0.4f, 0); Pelle& c = M.Nuova(scu::METALLO, 0.018f, 0.35f, 0.5f); for (float z : { 0.13f, -0.13f }) { c.Arto(0, { 0.2f, 0.16f, z }, { 0.98f, 0.20f, z }, 0.070f, 0.055f, SCURO, 0.01f); c.Arto(0, { 0.90f, 0.20f, z }, { 1.02f, 0.20f, z }, 0.080f, 0.080f, ACCIAIO, 0.01f); } Luce(M, { 0.30f, 0.30f, 0 }, { 0.09f, 0.07f, 0.09f }, t.ali); break; }
    case QUERCIA: { Pelle& l = M.Nuova(scu::CUOIO, 0.030f, 0.8f, 2); const Color le{ 104, 76, 52, 255 }; l.Arto(0, { 0, 0, 0 }, { 0.02f, 0.62f, 0 }, 0.13f, 0.085f, le, 0.04f); for (int i = 0; i < 5; i++) { float a = i * TAU / 5; l.Arto(0, { 0.02f, 0.5f, 0 }, { 0.34f * std::cos(a), 0.92f, 0.34f * std::sin(a) }, 0.055f, 0.03f, le, 0.04f); l.Arto(0, { 0, 0.05f, 0 }, { 0.22f * std::cos(a + 0.5f), -0.01f, 0.22f * std::sin(a + 0.5f) }, 0.07f, 0.02f, le, 0.05f); } std::vector<Vector4> f{ { 0, 1.22f, 0, 0.42f } }; for (int i = 0; i < 7; i++) { float a = i * TAU / 7; f.push_back({ 0.42f * std::cos(a), 1.02f + 0.10f * (i % 3), 0.42f * std::sin(a), 0.30f + 0.03f * (i % 2) }); } for (int i = 0; i < 4; i++) { float a = i * TAU / 4 + 0.5f; f.push_back({ 0.24f * std::cos(a), 1.44f, 0.24f * std::sin(a), 0.27f }); } Fronde(M, f, t.corpo, 2600, 0.13f); break; }
    case PINO: { Pelle& l = M.Nuova(scu::CUOIO, 0.030f, 0.8f, 2); l.Arto(0, { 0, 0, 0 }, { 0, 0.5f, 0 }, 0.10f, 0.07f, { 96, 66, 44, 255 }, 0.02f); Pelle& p = M.Nuova(scu::PELO, 0.040f, 0.9f, 1); for (int i = 0; i < 6; i++) { float y = 0.42f + 0.27f * i, r = 0.52f - 0.080f * i; p.Arto(0, { 0, y, 0 }, { 0, y + 0.34f, 0 }, r, 0.05f, t.corpo, 0.03f); } p.dipingi = [=](Vector3 q, Vector3 n, Color) { float v = 0.5f + 0.5f * std::sin(std::atan2(q.z, q.x) * 11 + q.y * 9); return Mix(Mix(t.corpo, BLACK, 0.65f), t.corpo, Lim(0.5f + 0.6f * n.y + 0.3f * (v - 0.5f), 0, 1)); }; p.aculei.push_back({ 2600, 0.15f, 0.030f, { 0, -0.35f, 0 }, 0.4f, Color{ 0, 0, 0, 0 }, Mix(t.corpo, { 170, 206, 130, 255 }, 0.35f), nullptr }); break; }
    case PALMA: { Pelle& l = M.Nuova(scu::CUOIO, 0.024f, 0.8f, 1.6f); Vector3 a{ 0, 0, 0 }; for (int i = 1; i <= 9; i++) { Vector3 b{ 0.020f * i * i * 0.5f, 0.165f * i, 0 }; l.Arto(0, a, b, 0.082f - 0.004f * i, 0.066f - 0.003f * i, { 140, 108, 72, 255 }, 0.004f); a = b; } Pelle& f = M.Nuova(scu::UMIDO, 0.020f, 0.45f, 0.5f); for (int i = 0; i < 10; i++) { float an = i * TAU / 10 + 0.2f * (i % 2), su = 0.26f - 0.13f * (i % 3); Vector3 p0 = a; for (int j = 1; j <= 9; j++) { float q = j / 9.0f, r = 0.88f * q; Vector3 p1{ a.x + r * std::cos(an), a.y + su * std::sin(q * 3.0f) * 1.3f - 0.62f * q * q, a.z + r * std::sin(an) }; f.Arto(0, p0, p1, 0.022f, 0.016f, t.corpo, 0.004f); for (float s : { 1.0f, -1.0f }) { float w = 0.25f * std::sin(q * 2.7f + 0.25f); f.Arto(0, p1, { p1.x - std::sin(an) * w * s + std::cos(an) * 0.09f, p1.y - 0.10f, p1.z + std::cos(an) * w * s + std::sin(an) * 0.09f }, 0.022f, 0.006f, t.corpo, 0.004f); } p0 = p1; } } f.dipingi = [=](Vector3 q, Vector3 n, Color b) { return Mix(Mix(b, BLACK, 0.45f), Mix(b, { 220, 220, 100, 255 }, 0.25f), Lim(0.5f + 0.5f * n.y + 0.2f * std::sin(q.x * 40), 0, 1)); }; Pelle& c = M.Nuova(scu::PELO, 0.018f, 0.7f, 0.8f); for (int i = 0; i < 3; i++) c.Palla(0, { a.x + 0.10f * std::cos(i * 2.1f), a.y - 0.08f, 0.10f * std::sin(i * 2.1f) }, 0.075f, { 100, 66, 38, 255 }, 0.004f); break; }
    case CESPUGLIO: { std::vector<Vector4> f{ { 0, 0.26f, 0, 0.32f } }; for (int i = 0; i < 6; i++) { float a = i * TAU / 6; f.push_back({ 0.40f * std::cos(a), 0.18f + 0.05f * (i % 2), 0.32f * std::sin(a), 0.23f }); } Fronde(M, f, t.corpo, 1500, 0.11f); break; }
    case ROCCE: { Pelle& p = M.Nuova(scu::PELLE, 0.026f, 0.8f, 2); const float r[5][6] = { { 0, 0.20f, 0, 0.55f, 0.36f, 0.42f }, { 0.44f, 0.12f, 0.16f, 0.32f, 0.23f, 0.28f }, { -0.46f, 0.10f, 0.12f, 0.27f, 0.20f, 0.25f }, { 0.14f, 0.05f, 0.42f, 0.20f, 0.13f, 0.17f }, { -0.12f, 0.36f, -0.10f, 0.32f, 0.26f, 0.27f } }; for (int i = 0; i < 5; i++) p.Cassa(0, { r[i][0], r[i][1], r[i][2] }, { r[i][3] * 0.8f, r[i][4] * 0.8f, r[i][5] * 0.8f }, 0.10f, t.corpo, 0.02f, { 14.0f * i, 37.0f * i, 11.0f * i - 20 }); p.dipingi = [](Vector3 q, Vector3 n, Color b) { float v = std::sin(q.x * 14 + 3 * std::sin(q.y * 11 + q.z * 7)); b = Mix(b, BLACK, Lim(0.35f - 0.35f * n.y + 0.18f * v, 0, 0.7f)); return Mix(b, { 96, 116, 56, 255 }, Lim((n.y - 0.75f) * 3 + v * 0.4f, 0, 0.5f)); }; break; }
    case SACCHI: { Pelle& p = M.Nuova(scu::STOFFA, 0.022f, 0.9f, 1.2f); for (int r = 0; r < 3; r++) for (int i = 0; i < 5 - (r % 2); i++) p.Uovo(0, { -0.84f + 0.42f * i + 0.21f * (r % 2), 0.10f + 0.155f * r, 0.02f * ((i + r) % 2) }, { 0.235f, 0.105f, 0.16f }, Mix(t.corpo, BLACK, 0.08f * ((i * 3 + r) % 3)), 0.004f); p.dipingi = [](Vector3 q, Vector3, Color b) { return Mix(b, { 90, 72, 46, 255 }, Lim(0.25f + 0.3f * std::sin(q.x * 9 + q.y * 21) * std::sin(q.x * 31), 0, 0.5f)); }; break; }
    default: Auto(M, t, false); break;
    }
}
const char* NomeMezzo(int m) {
    static const char* n[] = { "Berlina", "Sportiva", "Furgone", "Camion", "Trattore", "Moto", "Monoposto", "Tagliaerba", "Carro armato", "Scafo", "Torretta", "Elicottero", "Motoscafo", "Cannoniera", "Rover", "Biplano", "Caccia a elica", "Bimotore", "Bombardiere", "Jet",
                               "Navetta", "Caccia stellare", "Cuneo", "Disco volante", "Razzo", "Stazione spaziale", "Anello", "Sonda", "Cannone", "Incrociatore", "Quercia", "Pino", "Palma", "Cespuglio", "Rocce", "Sacchi di sabbia",
                               "Satellite", "Cristallo", "Asteroide", "Mina", "Cisterna", "Cassa", "Fortezza", "Antenna", "Portello", "Girandola", "Camminatore", "Sciame", "Prisma", "Citta'", "Rovine", "Fenice", "Fenice senza ali", "Ala di fuoco", "Ape", "Farfalla", "Coccinella", "Casamatta", "Forte", "Baracca", "Tempio", "Fusto", "Obelisco", "Dirigibile", "Robot", "Colosso", "Ruota",
                               "Tartaruga", "Tronco", "Ninfea", "Luccio", "Girino", "Casa", "Bicicletta", "Faro", "Lampione", "Ombrellone", "Spillatrice", "Granita", "Ostacolo", "Grifone con cavaliere", "Mano di lava", "Gufo", "Petardo",
                               "Grillo", "Zanzara", "Cuore", "Fungo", "Fiore", "Pacco", "Barattolo", "Carota", "Melanzana", "Zucca", "Peperone", "Bocconcino", "Portale", "Stella", "Falco di fuoco", "Pomodoro", "Lucciola" };
    return m >= 0 && m < MEZZI ? n[m] : ""; }
Image Ritratto(int k, Tinte t, float giro, float inclina, int lato, float rolla) {
    const bool albero = k >= QUERCIA && k <= PALMA;
    float basso = albero ? 0.85f : k <= MOTO || k == ROVER || k == CITTA || k == FORTEZZA || (k >= CASAMATTA && k != TARTARUGA && k != LUCCIO && k != GIRINO) ? 0.45f : 0.25f, mezzo = albero ? 1.5f : 1.7f;
    if (k == FARO || k == LAMPIONE) { basso = 1.4f; mezzo = 1.9f; } if (k == OMBRELLONE) basso = 0.9f; if (k == PORTALE) mezzo = 2.25f; if (k >= CAROTA && k <= PEPERONE) basso = 0;
    return cose::Ritratto([&](Modello& M) { Scolpisci(M, k, t); }, mezzo, giro, inclina, lato, rolla, basso);
}
Texture2D Quadro(int l, int a, int k, Tinte t, float giro, float inclina, float riempi, float rolla) {
    Image im = Ritratto(k, t, giro, inclina, std::min(1400, std::max(256, std::max(l, a) * 2)), rolla);
    float s = std::min(l * riempi / im.width, a * riempi / im.height); int w = std::max(1, (int)(im.width * s)), h = std::max(1, (int)(im.height * s)); ImageResize(&im, w, h);
    Image q = GenImageColor(l, a, BLANK); ImageDraw(&q, im, { 0, 0, (float)w, (float)h }, { (l - w) * 0.5f, (a - h) * 0.5f, (float)w, (float)h }, WHITE); UnloadImage(im);
    Texture2D x = LoadTextureFromImage(q); UnloadImage(q); GenTextureMipmaps(&x); SetTextureFilter(x, TEXTURE_FILTER_TRILINEAR); return x;
}
}  // namespace mezzi
