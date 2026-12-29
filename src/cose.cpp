// COSE: vedi cose.h.
#include "cose.h"
#include "rlgl.h"
#include <cmath>

namespace cose {
namespace {
using scu::Modello;
using scu::Pelle;
Texture2D gFig[COSE]{};
constexpr float TAU = 6.2831853f;
float Lim(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
Color Mix(Color a, Color b, float k) { k = Lim(k, 0, 1); return Color{ (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k), (unsigned char)(a.b + (b.b - a.b) * k), 255 }; }
const Color ORO{ 226, 176, 62, 255 }, VERDE{ 74, 116, 44, 255 }, LEGNO{ 92, 66, 38, 255 };

void Foglia(Modello& M, Vector3 c, Vector3 r, float lungo) { Pelle& f = M.Nuova(scu::UMIDO, 0.02f, 0.45f, 0.4f); f.Uovo(0, c, { lungo, 0.018f, lungo * 0.42f }, VERDE, 0.01f, r); f.dipingi = [c](Vector3 p, Vector3, Color b) { return Mix(b, { 150, 178, 84, 255 }, std::exp(-std::pow((p.z - c.z) / 0.018f, 2.0f)) * 0.7f); }; }
void Gemma(Modello& M, Color c) {
    Pelle& p = M.Nuova(scu::GUSCIO, 0.022f, 0.04f, 0.2f); p.Cassa(0, { 0, 0.02f, 0 }, { 0.27f, 0.27f, 0.27f }, 0.02f, c, 0.01f, { 45, 0, 45 }); p.Cassa(0, { 0, 0.10f, 0 }, { 0.30f, 0.14f, 0.30f }, 0.02f, Mix(c, WHITE, 0.25f), 0.01f, { 0, 30, 0 });
    p.dipingi = [c](Vector3 q, Vector3 n, Color) { return Mix(Mix(c, BLACK, 0.35f), Mix(c, WHITE, 0.6f), 0.5f + 0.5f * std::sin(n.x * 9 + n.y * 7 + q.y * 5)); };
}
void Ampolla(Modello& M, Color c) {
    Pelle& p = M.Nuova(scu::GUSCIO, 0.022f, 0.05f, 0.2f); p.Palla(0, { 0, -0.08f, 0 }, 0.30f, c, 0.02f); p.Arto(0, { 0, 0.15f, 0 }, { 0, 0.34f, 0 }, 0.10f, 0.085f, c, 0.06f);
    p.dipingi = [c](Vector3 q, Vector3 n, Color) { return q.y > 0.06f ? Color{ 176, 196, 204, 255 } : Mix(Mix(c, BLACK, 0.4f), Mix(c, WHITE, 0.5f), Lim(0.35f - n.y * 0.5f + 0.2f * std::sin(q.x * 20 + q.y * 14), 0, 1)); };
    Pelle& t = M.Nuova(scu::CUOIO, 0.02f, 0.8f, 1); t.Arto(0, { 0, 0.33f, 0 }, { 0, 0.44f, 0 }, 0.075f, 0.09f, { 150, 104, 62, 255 }, 0.01f);
    Pelle& o = M.Nuova(scu::METALLO, 0.018f, 0.3f, 0.5f); o.Uovo(0, { 0, 0.26f, 0 }, { 0.125f, 0.03f, 0.125f }, { 196, 150, 64, 255 }, 0.01f);
}
void Scolpisci(Modello& M, int k) {
    switch (k) {
    case CILIEGIE: {
        Pelle& p = M.Nuova(scu::UMIDO, 0.018f, 0.10f, 0.3f); p.Palla(0, { -0.19f, -0.18f, 0 }, 0.20f, { 150, 12, 20, 255 }, 0.01f); p.Palla(0, { 0.20f, -0.23f, 0.08f }, 0.19f, { 172, 18, 24, 255 }, 0.01f); p.Togli({ -0.19f, 0.03f, 0 }, { 0.05f, 0.05f, 0.05f }, 0.05f); p.Togli({ 0.20f, -0.03f, 0.08f }, { 0.05f, 0.05f, 0.05f }, 0.05f);
        Pelle& g = M.Nuova(scu::PELLE, 0.012f, 0.6f, 0.5f); Vector3 a{ -0.19f, -0.02f, 0 }, b{ -0.10f, 0.22f, 0 }, c{ 0.06f, 0.42f, 0 }, d{ 0.20f, -0.07f, 0.08f }, e{ 0.17f, 0.20f, 0.05f }; g.Arto(0, a, b, 0.017f, 0.015f, VERDE, 0.01f); g.Arto(0, b, c, 0.015f, 0.024f, VERDE, 0.01f); g.Arto(0, d, e, 0.017f, 0.015f, VERDE, 0.01f); g.Arto(0, e, c, 0.015f, 0.024f, VERDE, 0.01f);
        Foglia(M, { 0.21f, 0.40f, 0.02f }, { 30, 0, -12 }, 0.17f); break; }
    case BANANA: {
        Pelle& p = M.Nuova(scu::PELLE, 0.020f, 0.5f, 0.35f); Vector3 pr{ -0.40f, 0.24f, 0 }; for (int i = 1; i <= 8; i++) { float a = 3.6f + i * 0.26f; Vector3 q{ std::cos(a) * 0.46f, 0.36f + std::sin(a) * 0.52f, 0 }; float r = 0.045f + 0.075f * std::sin(Lim(i / 8.0f, 0, 1) * 2.7f + 0.2f); p.Arto(0, pr, q, i == 1 ? 0.04f : 0.045f + 0.075f * std::sin(Lim((i - 1) / 8.0f, 0, 1) * 2.7f + 0.2f), r, { 226, 178, 40, 255 }, 0.02f); pr = q; }
        p.dipingi = [](Vector3 q, Vector3 n, Color b) { float m = std::sin(q.x * 41 + 2 * std::sin(q.y * 33)) * std::sin(q.z * 37 + q.y * 29); b = Mix(b, { 110, 70, 26, 255 }, Lim(m * 4 - 2.7f, 0, 0.8f)); b = Mix(b, { 160, 170, 60, 255 }, Lim(-0.3f - q.x, 0, 0.12f) * 6); return Mix(b, { 60, 42, 24, 255 }, q.x < -0.40f || q.x > 0.44f ? 1.0f : Lim(std::fabs(n.z) * 0.12f, 0, 0.1f)); }; break; }
    case ANGURIA: {
        Pelle& p = M.Nuova(scu::UMIDO, 0.018f, 0.25f, 0.4f); p.Palla(0, { 0, 0.22f, 0 }, 0.56f, WHITE, 0.01f); p.Togli({ 0, 0.62f, 0 }, { 0.9f, 0.42f, 0.9f }, 0.01f); p.Togli({ 0, 0, 0.62f }, { 0.9f, 0.9f, 0.46f }, 0.01f); p.Togli({ 0, 0, -0.62f }, { 0.9f, 0.9f, 0.46f }, 0.01f);
        p.dipingi = [](Vector3 q, Vector3, Color) { float r = std::hypot(q.x, q.y - 0.22f); Color c{ 206, 38, 44, 255 }; c = Mix(c, { 236, 224, 190, 255 }, Lim((r - 0.44f) * 28, 0, 1)); c = Mix(c, { 40, 92, 40, 255 }, Lim((r - 0.500f) * 60, 0, 1)); if (r > 0.51f) c = Mix(c, { 20, 50, 24, 255 }, std::sin(q.x * 40) > 0.2f ? 0.8f : 0.0f); float a = std::atan2(q.y - 0.22f, q.x), u = a * 5.5f; float d = std::hypot((u - std::floor(u) - 0.5f) * 0.12f, (r - 0.32f) * 0.6f); return r < 0.42f ? Mix(c, { 24, 16, 14, 255 }, Lim((0.022f - d) * 120, 0, 1)) : c; }; break; }
    case MELA: {
        Pelle& p = M.Nuova(scu::UMIDO, 0.020f, 0.16f, 0.3f); for (int i = 0; i < 5; i++) { float a = i * TAU / 5; p.Uovo(0, { std::cos(a) * 0.10f, -0.05f, std::sin(a) * 0.10f }, { 0.28f, 0.31f, 0.28f }, WHITE, 0.06f); } p.Togli({ 0, 0.30f, 0 }, { 0.10f, 0.13f, 0.10f }, 0.10f);
        p.dipingi = [](Vector3 q, Vector3, Color) { float a = std::atan2(q.z, q.x); float s = std::sin(a * 23 + q.y * 5) * 0.5f + std::sin(a * 41) * 0.3f; Color c = Mix({ 150, 18, 20, 255 }, { 214, 120, 50, 255 }, Lim(s * 0.35f + (q.y - 0.12f) * 2.2f, 0, 0.8f)); return Mix(c, { 200, 180, 90, 255 }, Lim((q.y - 0.18f) * 7, 0, 0.8f)); };
        Pelle& g = M.Nuova(scu::PELLE, 0.014f, 0.8f, 1); g.Arto(0, { 0, 0.14f, 0 }, { 0.05f, 0.42f, 0 }, 0.018f, 0.026f, LEGNO, 0.01f); Foglia(M, { 0.19f, 0.36f, 0.03f }, { 24, 0, 16 }, 0.16f); break; }
    case UVA: {
        Pelle& p = M.Nuova(scu::UMIDO, 0.018f, 0.22f, 0.4f); const int fila[5] = { 5, 5, 4, 3, 1 }; for (int r = 0; r < 5; r++) for (int i = 0; i < fila[r]; i++) { float a = i * TAU / fila[r] + r * 0.7f, q = 0.055f * fila[r] - 0.05f; p.Palla(0, { std::cos(a) * q, 0.22f - r * 0.155f, std::sin(a) * q }, 0.112f, { 74, 30, 86, 255 }, 0.004f); }
        p.dipingi = [](Vector3, Vector3 n, Color b) { return Mix(b, { 150, 130, 176, 255 }, Lim(n.y * 0.4f + 0.05f, 0, 0.4f)); };
        Pelle& g = M.Nuova(scu::PELLE, 0.014f, 0.8f, 1); g.Arto(0, { 0, 0.22f, 0 }, { 0.03f, 0.46f, 0 }, 0.022f, 0.026f, LEGNO, 0.01f); Foglia(M, { 0.18f, 0.40f, 0.05f }, { 30, 0, 4 }, 0.18f); break; }
    case ARANCIA: {
        Pelle& p = M.Nuova(scu::UMIDO, 0.020f, 0.38f, 1.6f); p.Uovo(0, { 0, 0, 0 }, { 0.38f, 0.36f, 0.38f }, { 224, 112, 20, 255 }, 0.01f); p.Togli({ 0, 0.39f, 0 }, { 0.06f, 0.05f, 0.06f }, 0.06f);
        p.dipingi = [](Vector3 q, Vector3, Color b) { return Mix(b, { 240, 150, 40, 255 }, 0.5f + 0.5f * std::sin(q.x * 9 + q.y * 5) * std::sin(q.z * 7)); }; Foglia(M, { 0.13f, 0.40f, 0 }, { 10, 0, 14 }, 0.16f); break; }
    case PERA: {
        Pelle& p = M.Nuova(scu::PELLE, 0.020f, 0.42f, 0.5f); p.Uovo(0, { 0, -0.14f, 0 }, { 0.31f, 0.29f, 0.31f }, WHITE, 0.02f); p.Uovo(0, { 0.02f, 0.20f, 0 }, { 0.17f, 0.21f, 0.17f }, WHITE, 0.16f);
        p.dipingi = [](Vector3 q, Vector3, Color) { float m = std::sin(q.x * 60 + 3 * std::sin(q.y * 51)) * std::sin(q.z * 57 + q.y * 47); Color c = Mix({ 164, 170, 60, 255 }, { 190, 104, 44, 255 }, Lim(q.x * 1.6f + 0.15f, 0, 0.65f)); return Mix(c, { 104, 80, 36, 255 }, Lim(m * 3 - 1.9f, 0, 0.7f)); };
        Pelle& g = M.Nuova(scu::PELLE, 0.014f, 0.8f, 1); g.Arto(0, { 0.02f, 0.38f, 0 }, { 0.08f, 0.52f, 0 }, 0.020f, 0.026f, LEGNO, 0.01f); break; }
    case FRAGOLA: {
        Pelle& p = M.Nuova(scu::UMIDO, 0.017f, 0.18f, 0.4f); p.Uovo(0, { 0, 0.06f, 0 }, { 0.32f, 0.25f, 0.30f }, { 190, 20, 26, 255 }, 0.02f); p.Uovo(0, { 0, -0.18f, 0 }, { 0.19f, 0.26f, 0.18f }, { 190, 20, 26, 255 }, 0.16f);
        p.dipingi = [](Vector3 q, Vector3, Color b) { float r = std::floor(q.y * 11), a = std::atan2(q.z, q.x) * 1.9f + (((int)r & 1) ? 0.5f : 0), u = a - std::floor(a) - 0.5f, v = q.y * 11 - r - 0.5f; float d = std::hypot(u * 0.9f, v * 0.7f); return Mix(Mix(b, { 226, 60, 40, 255 }, Lim((q.y - 0.1f) * 3, 0, 0.5f)), { 226, 176, 84, 255 }, Lim((0.17f - d) * 14, 0, 1)); };
        for (int i = 0; i < 6; i++) { float a = i * TAU / 6 + 0.3f; Pelle& f = M.Nuova(scu::PELLE, 0.018f, 0.6f, 0.5f); f.Uovo(0, { std::cos(a) * 0.14f, 0.28f, std::sin(a) * 0.14f }, { 0.15f, 0.020f, 0.055f }, VERDE, 0.01f, { 0, -a * RAD2DEG, -16 }); } break; }
    case GEMMA_ROSSA: Gemma(M, { 190, 16, 40, 255 }); break;
    case GEMMA_BLU: Gemma(M, { 24, 80, 200, 255 }); break;
    case GEMMA_VERDE: Gemma(M, { 20, 150, 80, 255 }); break;
    case PIETRA: { Pelle& p = M.Nuova(scu::PELLE, 0.022f, 0.85f, 2.0f); p.Cassa(0, { 0, 0, 0 }, { 0.26f, 0.20f, 0.24f }, 0.10f, { 122, 114, 104, 255 }, 0.05f, { 20, 30, 14 }); p.Uovo(0, { 0.10f, 0.08f, 0.05f }, { 0.22f, 0.17f, 0.20f }, { 132, 124, 112, 255 }, 0.05f); p.Togli({ -0.28f, 0.20f, 0.1f }, { 0.16f, 0.14f, 0.2f }, 0.03f); p.dipingi = [](Vector3 q, Vector3 n, Color b) { float m = std::sin(q.x * 21 + 2 * std::sin(q.y * 17)) * std::sin(q.z * 23 + q.y * 13); return Mix(Mix(b, { 60, 54, 50, 255 }, Lim(m, 0, 0.6f)), { 96, 112, 60, 255 }, Lim(n.y * 1.5f - 0.9f, 0, 0.6f)); }; break; }
    case AMPOLLA_ROSSA: Ampolla(M, { 200, 24, 40, 255 }); break;
    case AMPOLLA_BLU: Ampolla(M, { 30, 100, 220, 255 }); break;
    case QUADRO: {
        Pelle& c = M.Nuova(scu::METALLO, 0.016f, 0.35f, 0.8f); for (int i = 0; i < 4; i++) { bool o = i < 2; float g = i % 2 ? 1.0f : -1.0f; c.Cassa(0, o ? Vector3{ 0, 0.36f * g, 0 } : Vector3{ 0.46f * g, 0, 0 }, o ? Vector3{ 0.52f, 0.065f, 0.055f } : Vector3{ 0.065f, 0.42f, 0.055f }, 0.03f, ORO, 0.01f); }
        for (int i = 0; i < 4; i++) c.Palla(0, { i % 2 ? 0.46f : -0.46f, i / 2 ? 0.36f : -0.36f, 0.03f }, 0.085f, ORO, 0.02f); c.dipingi = [](Vector3 q, Vector3, Color b) { return Mix(b, { 120, 74, 20, 255 }, 0.4f * Lim(std::sin(q.x * 60) * std::sin(q.y * 60) + 0.2f, 0, 1)); };
        Pelle& t = M.Nuova(scu::PELLE, 0.018f, 0.5f, 0.5f); t.Cassa(0, { 0, 0, -0.01f }, { 0.42f, 0.32f, 0.02f }, 0.005f, WHITE, 0.01f);
        t.dipingi = [](Vector3 q, Vector3, Color) { float co = 0.02f + 0.07f * std::sin(q.x * 7 + 1) + 0.03f * std::sin(q.x * 17); Color cielo = Mix({ 240, 176, 96, 255 }, { 70, 110, 170, 255 }, Lim(q.y * 3.4f + 0.1f, 0, 1)); float so = std::hypot(q.x - 0.16f, q.y - 0.14f); cielo = Mix({ 255, 236, 180, 255 }, cielo, Lim((so - 0.045f) * 40, 0, 1)); Color terra = Mix({ 60, 92, 54, 255 }, { 30, 44, 34, 255 }, Lim((co - q.y) * 4, 0, 1)); Color ac = Mix({ 90, 130, 150, 255 }, { 220, 170, 110, 255 }, 0.5f + 0.5f * std::sin(q.y * 90)); return q.y > co ? cielo : q.y < -0.18f ? ac : terra; }; break; }
    case STATUA: {
        const Color ma{ 232, 226, 214, 255 }; Pelle& p = M.Nuova(scu::PELLE, 0.013f, 0.35f, 0.7f); p.Cassa(0, { 0, -0.50f, 0 }, { 0.22f, 0.05f, 0.18f }, 0.01f, ma, 0.01f); p.Arto(0, { 0, -0.46f, 0 }, { 0, -0.34f, 0 }, 0.13f, 0.09f, ma, 0.03f);
        p.Uovo(0, { 0, -0.14f, 0 }, { 0.17f, 0.18f, 0.27f }, ma, 0.06f); p.Uovo(0, { 0.04f, 0.0f, 0 }, { 0.12f, 0.10f, 0.29f }, ma, 0.06f); p.Arto(0, { 0, 0.02f, 0 }, { 0.02f, 0.18f, 0 }, 0.075f, 0.07f, ma, 0.05f); p.Uovo(0, { 0.03f, 0.31f, 0 }, { 0.135f, 0.165f, 0.12f }, ma, 0.03f);
        p.Uovo(0, { 0.155f, 0.30f, 0 }, { 0.030f, 0.050f, 0.022f }, ma, 0.02f, { 0, 0, 12 }); p.Uovo(0, { 0.13f, 0.225f, 0 }, { 0.035f, 0.016f, 0.04f }, ma, 0.012f); p.Uovo(0, { 0.11f, 0.185f, 0 }, { 0.045f, 0.035f, 0.045f }, ma, 0.03f); for (float z : { 1.0f, -1.0f }) p.Togli({ 0.15f, 0.325f, 0.05f * z }, { 0.03f, 0.022f, 0.03f }, 0.015f);
        for (int i = 0; i < 46; i++) { float a = i * 2.399f, h = 0.12f + 0.36f * ((i * 13) % 46) / 46.0f; float r = std::sqrt(std::max(0.0f, 1 - std::pow((h - 0.27f) / 0.21f, 2.0f))); float x = 0.01f + 0.15f * r * std::cos(a), z = 0.135f * r * std::sin(a); if (x > 0.09f && h + 0.0f < 0.37f) continue; p.Palla(0, { x, h + 0.06f, z }, 0.034f, ma, 0.008f); }
        p.dipingi = [](Vector3 q, Vector3 n, Color b) { float v = std::fabs(std::sin(q.x * 9 + 3 * std::sin(q.y * 7) + 2 * std::sin(q.z * 11))); return Mix(Mix(b, { 150, 150, 158, 255 }, Lim((0.10f - v) * 6, 0, 0.6f)), { 120, 108, 92, 255 }, Lim(-n.y * 0.5f, 0, 0.35f)); }; break; }
    case VASO: {
        Pelle& p = M.Nuova(scu::GUSCIO, 0.015f, 0.10f, 0.15f); p.Uovo(0, { 0, -0.02f, 0 }, { 0.29f, 0.33f, 0.29f }, WHITE, 0.05f); p.Arto(0, { 0, -0.46f, 0 }, { 0, -0.36f, 0 }, 0.17f, 0.13f, WHITE, 0.05f); p.Arto(0, { 0, 0.28f, 0 }, { 0, 0.44f, 0 }, 0.105f, 0.10f, WHITE, 0.05f); p.Uovo(0, { 0, 0.49f, 0 }, { 0.17f, 0.035f, 0.17f }, WHITE, 0.03f); p.Togli({ 0, 0.54f, 0 }, { 0.12f, 0.07f, 0.12f }, 0.01f);
        for (float z : { 1.0f, -1.0f }) { p.Arto(0, { 0.10f * z, 0.40f, 0 }, { 0.27f * z, 0.34f, 0 }, 0.025f, 0.022f, WHITE, 0.01f); p.Arto(0, { 0.27f * z, 0.34f, 0 }, { 0.26f * z, 0.14f, 0 }, 0.022f, 0.026f, WHITE, 0.01f); }
        p.dipingi = [](Vector3 q, Vector3, Color) { const Color bl{ 26, 52, 140, 255 }, bi{ 236, 238, 240, 255 }; float a = std::atan2(q.z, q.x); if (std::fabs(q.y - 0.21f) < 0.012f || std::fabs(q.y + 0.27f) < 0.012f || std::fabs(q.y - 0.49f) < 0.02f || q.y < -0.44f) return bl; float u = a * 4 / TAU * 1.0f; u -= std::floor(u) + 0.5f; float r = std::hypot(u * 0.42f, q.y + 0.02f), t = std::atan2(q.y + 0.02f, u * 0.42f); if (q.y < 0.2f && q.y > -0.26f && r < 0.085f + 0.035f * std::cos(t * 6) && r > 0.030f) return Mix(bl, { 90, 130, 210, 255 }, r * 8); if (std::fabs(q.y + 0.02f - 0.11f * std::sin(a * 8)) < 0.013f && r > 0.13f && std::fabs(q.y) < 0.22f) return bl; return bi; }; break; }
    case OROLOGIO: {
        Pelle& c = M.Nuova(scu::METALLO, 0.015f, 0.25f, 0.5f); c.Uovo(0, { 0, -0.06f, 0 }, { 0.43f, 0.43f, 0.12f }, ORO, 0.01f); c.Togli({ 0, -0.06f, 0.14f }, { 0.36f, 0.36f, 0.08f }, 0.01f); c.Arto(0, { 0, 0.36f, 0 }, { 0, 0.44f, 0 }, 0.05f, 0.045f, ORO, 0.02f); for (int i = 0; i < 12; i++) { float a = i * TAU / 12, b = a + TAU / 12; c.Arto(0, { 0.095f * std::cos(a), 0.55f + 0.085f * std::sin(a), 0 }, { 0.095f * std::cos(b), 0.55f + 0.085f * std::sin(b), 0 }, 0.020f, 0.020f, ORO, 0.01f); }
        Pelle& q0 = M.Nuova(scu::PELLE, 0.013f, 0.25f, 0.2f); q0.Uovo(0, { 0, -0.06f, 0.065f }, { 0.365f, 0.365f, 0.03f }, { 246, 240, 224, 255 }, 0.005f);
        q0.dipingi = [](Vector3 q, Vector3, Color b) { float x = q.x, y = q.y + 0.06f, r = std::hypot(x, y), a = std::atan2(x, y); if (a < 0) a += TAU; float u = a * 12 / TAU, d = std::fabs(u - std::floor(u + 0.5f)); if (r > 0.25f && r < 0.325f && d * r < 0.035f + (((int)(u + 0.5f)) % 3 == 0 ? 0.02f : 0.0f)) return Color{ 24, 22, 30, 255 }; if (std::fabs(r - 0.34f) < 0.006f) return Color{ 24, 22, 30, 255 }; return b; };
        Pelle& l = M.Nuova(scu::METALLO, 0.010f, 0.3f, 0.2f); const Color ne{ 26, 28, 40, 255 }; l.Arto(0, { 0, -0.06f, 0.105f }, { 0.11f, 0.08f, 0.105f }, 0.020f, 0.010f, ne, 0.004f); l.Arto(0, { 0, -0.06f, 0.112f }, { -0.14f, 0.13f, 0.112f }, 0.016f, 0.007f, ne, 0.004f); l.Palla(0, { 0, -0.06f, 0.11f }, 0.032f, ORO, 0.004f); break; }
    case SCRIGNO: {
        const Color le{ 122, 72, 34, 255 }; Pelle& p = M.Nuova(scu::CUOIO, 0.018f, 0.6f, 1); p.Cassa(0, { 0, -0.18f, 0 }, { 0.46f, 0.20f, 0.30f }, 0.02f, le, 0.01f); p.Uovo(0, { 0, 0.04f, 0 }, { 0.001f, 0.001f, 0.001f }, le, 0.001f); p.Cassa(0, { 0, 0.10f, 0 }, { 0.46f, 0.06f, 0.30f }, 0.03f, le, 0.01f); p.Cassa(0, { 0, 0.17f, 0 }, { 0.455f, 0.08f, 0.22f }, 0.06f, le, 0.05f);
        p.dipingi = [](Vector3 q, Vector3 n, Color b) { float u = std::fabs(n.y) > 0.6f ? q.z * 8 : q.y * 8, f = u - std::floor(u); b = Mix(b, { 62, 34, 16, 255 }, Lim(0.35f + 0.35f * std::sin(q.x * 13 + std::floor(u) * 2 + 2 * std::sin(q.x * 5 + u)), 0, 0.6f)); return f < 0.08f ? Color{ 34, 18, 10, 255 } : b; };
        Pelle& f = M.Nuova(scu::METALLO, 0.015f, 0.4f, 0.8f); for (float x : { -0.43f, -0.20f, 0.20f, 0.43f }) { f.Cassa(0, { x, -0.18f, 0 }, { 0.035f, 0.205f, 0.315f }, 0.01f, ORO, 0.01f); f.Cassa(0, { x, 0.11f, 0 }, { 0.035f, 0.075f, 0.315f }, 0.02f, ORO, 0.01f); f.Cassa(0, { x, 0.18f, 0 }, { 0.035f, 0.085f, 0.235f }, 0.05f, ORO, 0.03f); }
        for (float y : { -0.36f, 0.025f }) f.Cassa(0, { 0, y, 0 }, { 0.475f, 0.024f, 0.318f }, 0.01f, ORO, 0.01f); f.Cassa(0, { 0, 0.0f, 0.32f }, { 0.075f, 0.095f, 0.03f }, 0.02f, Mix(ORO, WHITE, 0.2f), 0.01f); f.Togli({ 0, 0.01f, 0.36f }, { 0.018f, 0.040f, 0.03f }, 0.005f); break; }
    case CORONA: {
        Pelle& c = M.Nuova(scu::METALLO, 0.014f, 0.22f, 0.4f); for (int i = 0; i < 24; i++) { float a = i * TAU / 24, b = a + TAU / 24; for (int k = 0; k < 2; k++) c.Arto(0, { 0.36f * std::cos(a), -0.24f + 0.15f * k, 0.36f * std::sin(a) }, { 0.36f * std::cos(b), -0.24f + 0.15f * k, 0.36f * std::sin(b) }, 0.032f, 0.032f, ORO, 0.01f); c.Uovo(0, { 0.36f * std::cos(a), -0.165f, 0.36f * std::sin(a) }, { 0.022f, 0.08f, 0.06f }, ORO, 0.02f, { 0, -a * 57.3f, 0 }); }
        for (int i = 0; i < 8; i++) { float a = i * TAU / 8 + 0.2f, h = i % 2 ? 0.12f : 0.26f; c.Arto(0, { 0.36f * std::cos(a), -0.10f, 0.36f * std::sin(a) }, { 0.40f * std::cos(a), h, 0.40f * std::sin(a) }, 0.065f, 0.018f, ORO, 0.02f); c.Palla(0, { 0.405f * std::cos(a), h + 0.03f, 0.405f * std::sin(a) }, 0.045f, Mix(ORO, WHITE, 0.3f), 0.005f); }
        Pelle& v = M.Nuova(scu::GUSCIO, 0.012f, 0.05f, 0.2f); const Color g[3] = { { 196, 20, 44, 255 }, { 30, 90, 214, 255 }, { 24, 160, 90, 255 } }; for (int i = 0; i < 8; i++) { float a = i * TAU / 8 + 0.2f; v.Uovo(0, { 0.385f * std::cos(a), -0.165f, 0.385f * std::sin(a) }, { 0.030f, 0.048f, 0.048f }, g[i % 3], 0.002f, { 0, -a * 57.3f, 0 }); }
        Pelle& t = M.Nuova(scu::PELO, 0.020f, 0.9f, 1); t.Uovo(0, { 0, -0.10f, 0 }, { 0.30f, 0.20f, 0.30f }, { 130, 16, 40, 255 }, 0.02f); break; }
    case CHIAVE: {
        Pelle& c = M.Nuova(scu::METALLO, 0.013f, 0.28f, 0.6f); for (int i = 0; i < 16; i++) { float a = i * TAU / 16, b = a + TAU / 16, r = 0.17f, q = 0.17f; if (i % 4 == 0) c.Palla(0, { -0.32f + 0.22f * std::cos(a), 0.22f * std::sin(a), 0 }, 0.055f, ORO, 0.02f); c.Arto(0, { -0.32f + r * std::cos(a), r * std::sin(a), 0 }, { -0.32f + q * std::cos(b), q * std::sin(b), 0 }, 0.045f, 0.045f, ORO, 0.01f); }
        c.Arto(0, { -0.14f, 0, 0 }, { 0.50f, 0, 0 }, 0.045f, 0.042f, ORO, 0.01f); for (float x : { -0.10f, -0.02f }) c.Uovo(0, { x, 0, 0 }, { 0.022f, 0.075f, 0.075f }, ORO, 0.01f); c.Cassa(0, { 0.44f, -0.13f, 0 }, { 0.040f, 0.12f, 0.025f }, 0.008f, ORO, 0.01f); c.Cassa(0, { 0.33f, -0.10f, 0 }, { 0.035f, 0.09f, 0.025f }, 0.008f, ORO, 0.01f); c.Cassa(0, { 0.40f, -0.21f, 0 }, { 0.075f, 0.030f, 0.025f }, 0.008f, ORO, 0.01f); break; }
    case COSCIOTTO: {
        Pelle& p = M.Nuova(scu::UMIDO, 0.018f, 0.22f, 1.2f); p.Uovo(0, { -0.12f, 0.02f, 0 }, { 0.34f, 0.25f, 0.24f }, { 164, 84, 34, 255 }, 0.08f, { 0, 0, -14 }); p.Arto(0, { 0.02f, -0.02f, 0 }, { 0.26f, -0.12f, 0 }, 0.17f, 0.075f, { 164, 84, 34, 255 }, 0.08f);
        p.dipingi = [](Vector3 q, Vector3 n, Color b) { float r = std::sin(q.x * 19 + 3 * std::sin(q.y * 15)) * std::sin(q.z * 21 + q.y * 9); b = Mix(b, { 92, 36, 14, 255 }, Lim(r * 0.6f + 0.15f - n.y * 0.3f, 0, 0.75f)); return Mix(b, { 226, 150, 70, 255 }, Lim(r * -0.7f + n.y * 0.25f, 0, 0.5f)); };
        Pelle& o = M.Nuova(scu::PELLE, 0.014f, 0.5f, 0.6f); const Color os{ 240, 230, 206, 255 }; o.Arto(0, { 0.22f, -0.10f, 0 }, { 0.46f, -0.19f, 0 }, 0.042f, 0.040f, os, 0.01f); o.Palla(0, { 0.49f, -0.16f, 0 }, 0.062f, os, 0.02f); o.Palla(0, { 0.47f, -0.235f, 0 }, 0.058f, os, 0.02f); break; }
    case UOVO: { Pelle& p = M.Nuova(scu::PELLE, 0.017f, 0.35f, 0.7f); p.Uovo(0, { 0, -0.06f, 0 }, { 0.33f, 0.36f, 0.33f }, WHITE, 0.02f); p.Uovo(0, { 0, 0.10f, 0 }, { 0.26f, 0.36f, 0.26f }, WHITE, 0.12f);
        p.dipingi = [](Vector3 q, Vector3 n, Color) { Color b = Mix({ 226, 236, 240, 255 }, { 176, 200, 214, 255 }, Lim(-n.y * 0.6f + 0.2f, 0, 1)); float m = std::sin(q.x * 17 + 2 * std::sin(q.y * 13)) * std::sin(q.z * 16 + 2 * std::sin(q.y * 11 + 1)); return Mix(b, { 60, 110, 150, 255 }, Lim((m - 0.42f) * 6, 0, 0.8f)); }; break; }
    case BIDONE: {
        const Color ro{ 168, 44, 30, 255 }; Pelle& p = M.Nuova(scu::METALLO, 0.018f, 0.45f, 1); for (int i = 0; i < 9; i++) p.Uovo(0, { 0, -0.42f + i * 0.105f, 0 }, { 0.33f, 0.115f, 0.33f }, ro, 0.02f); for (float y : { -0.48f, -0.16f, 0.16f, 0.46f }) p.Uovo(0, { 0, y, 0 }, { 0.365f, 0.030f, 0.365f }, ro, 0.012f); p.Togli({ 0, 0.54f, 0 }, { 0.30f, 0.12f, 0.30f }, 0.01f);
        p.dipingi = [](Vector3 q, Vector3, Color b) { float r = std::sin(q.x * 9 + 2 * std::sin(q.y * 13)) * std::sin(q.z * 11 + q.y * 7) + 0.3f * std::sin(q.x * 41) * std::sin(q.y * 37); b = Mix(b, { 92, 52, 28, 255 }, Lim((r - 0.15f) * 3, 0, 0.85f)); return q.y > 0.47f ? Mix(b, { 20, 12, 10, 255 }, 0.7f) : b; }; break; }
    case CHIAVE_INGLESE: {
        const Color ac{ 176, 182, 194, 255 }; Pelle& p = M.Nuova(scu::METALLO, 0.014f, 0.25f, 0.7f); p.Cassa(0, { 0, 0, 0 }, { 0.36f, 0.055f, 0.030f }, 0.02f, ac, 0.02f); p.Uovo(0, { 0.42f, 0, 0 }, { 0.15f, 0.15f, 0.050f }, ac, 0.03f); p.Togli({ 0.52f, 0.02f, 0 }, { 0.12f, 0.062f, 0.2f }, 0.005f); p.Uovo(0, { -0.42f, 0, 0 }, { 0.13f, 0.13f, 0.050f }, ac, 0.03f); p.Togli({ -0.42f, 0, 0 }, { 0.060f, 0.060f, 0.2f }, 0.005f); p.Togli({ 0, 0, 0.045f }, { 0.28f, 0.026f, 0.025f }, 0.008f); break; }
    case TUBO: {
        const Color gr{ 150, 156, 168, 255 }; Pelle& p = M.Nuova(scu::METALLO, 0.018f, 0.35f, 0.9f); for (int i = 0; i < 20; i++) { float a = i * TAU / 20, b = a + TAU / 20; p.Arto(0, { 0.32f * std::cos(a), 0.32f * std::sin(a), 0 }, { 0.32f * std::cos(b), 0.32f * std::sin(b), 0 }, 0.115f, 0.115f, gr, 0.01f); } for (int i = 0; i < 8; i++) { float a = i * TAU / 8 + 0.2f; p.Palla(0, { 0.32f * std::cos(a), 0.32f * std::sin(a), 0.11f }, 0.030f, Mix(gr, WHITE, 0.3f), 0.01f); }
        p.dipingi = [](Vector3 q, Vector3, Color b) { float r = std::sin(q.x * 13 + 2 * std::sin(q.y * 9)) * std::sin(q.y * 11 + 1); return Mix(b, { 140, 84, 44, 255 }, Lim((r - 0.35f) * 3, 0, 0.8f)); }; break; }
    case LAPIDE: {
        const Color pi{ 138, 136, 130, 255 }; Pelle& p = M.Nuova(scu::PELLE, 0.017f, 0.85f, 2); p.Cassa(0, { 0, -0.08f, 0 }, { 0.30f, 0.34f, 0.085f }, 0.03f, pi, 0.02f, { 0, 0, 2 }); p.Uovo(0, { 0, 0.25f, 0 }, { 0.32f, 0.27f, 0.095f }, pi, 0.02f); p.Cassa(0, { 0, -0.45f, 0 }, { 0.38f, 0.07f, 0.15f }, 0.03f, pi, 0.02f); p.Cassa(0, { 0, 0.27f, 0.09f }, { 0.028f, 0.14f, 0.022f }, 0.01f, pi, 0.01f); p.Cassa(0, { 0, 0.31f, 0.09f }, { 0.09f, 0.028f, 0.022f }, 0.01f, pi, 0.01f);
        for (int i = 0; i < 3; i++) p.Togli({ 0, 0.05f - 0.10f * i, 0.09f }, { 0.19f - 0.03f * i, 0.016f, 0.02f }, 0.004f); p.Togli({ 0.33f, 0.34f, 0 }, { 0.10f, 0.09f, 0.2f }, 0.02f);
        p.dipingi = [](Vector3 q, Vector3 n, Color b) { float r = std::sin(q.x * 23 + 2 * std::sin(q.y * 19)) * std::sin(q.y * 21 + q.z * 13), k = std::fabs(std::sin(q.x * 5 + 2.4f * std::sin(q.y * 6 + 1))); b = Mix(b, { 70, 68, 66, 255 }, Lim(r * 0.6f, 0, 0.5f)); b = Mix(b, { 40, 38, 36, 255 }, Lim((0.035f - k) * 20, 0, 0.7f)); return Mix(b, { 84, 108, 52, 255 }, Lim(n.y * 0.7f + r * 0.4f - 0.05f + Lim(-0.25f - q.y, 0, 1) * 2, 0, 0.75f)); }; break; }
    case PIGNA: {
        Pelle& p = M.Nuova(scu::PELLE, 0.015f, 0.7f, 0.8f); p.Uovo(0, { 0, 0, 0 }, { 0.24f, 0.38f, 0.24f }, { 70, 42, 22, 255 }, 0.02f); for (int i = 0; i < 90; i++) { float a = i * 2.399f, y = -0.36f + 0.74f * i / 90, r = 0.27f * std::sqrt(std::max(0.02f, 1 - std::pow((y + 0.04f) / 0.42f, 2.0f))); p.Uovo(0, { r * std::cos(a), y, r * std::sin(a) }, { 0.070f, 0.022f, 0.050f }, { 128, 82, 44, 255 }, 0.004f, { 0, -a * 57.3f, 34 }); }
        p.dipingi = [](Vector3 q, Vector3, Color b) { float r = std::hypot(q.x, q.z) / (0.30f * std::sqrt(std::max(0.05f, 1 - q.y * q.y / 0.19f))); return Mix({ 52, 30, 16, 255 }, Mix(b, { 196, 146, 90, 255 }, 0.35f), Lim((r - 0.72f) * 3, 0, 1)); }; break; }
    case CAMPANA: {
        const Color br{ 196, 140, 56, 255 }; Pelle& p = M.Nuova(scu::METALLO, 0.016f, 0.25f, 0.6f); const float rr[8] = { 0.40f, 0.345f, 0.30f, 0.272f, 0.256f, 0.245f, 0.225f, 0.15f }; for (int i = 0; i < 7; i++) p.Uovo(0, { 0, -0.32f + 0.095f * i, 0 }, { rr[i], 0.085f, rr[i] }, br, 0.05f); p.Uovo(0, { 0, 0.30f, 0 }, { 0.17f, 0.08f, 0.17f }, br, 0.04f); p.Uovo(0, { 0, -0.36f, 0 }, { 0.42f, 0.035f, 0.42f }, br, 0.02f); p.Uovo(0, { 0, 0.10f, 0 }, { 0.268f, 0.014f, 0.268f }, br, 0.008f); p.Togli({ 0, -0.44f, 0 }, { 0.33f, 0.24f, 0.33f }, 0.01f);
        for (int i = 0; i < 8; i++) { float a = i * PI / 8, b = a + PI / 8; p.Arto(0, { 0.09f * std::cos(a), 0.35f + 0.12f * std::sin(a), 0 }, { 0.09f * std::cos(b), 0.35f + 0.12f * std::sin(b), 0 }, 0.030f, 0.030f, br, 0.01f); } p.Palla(0, { 0.03f, -0.42f, 0 }, 0.085f, { 90, 66, 40, 255 }, 0.004f); break; }
    default: Ampolla(M, { 226, 160, 30, 255 }); break;
    }
}
}  // namespace

const char* NomeCosa(int c) { static const char* n[COSE] = { "Ciliegie", "Banana", "Anguria", "Mela", "Uva", "Arancia", "Pera", "Fragola", "Rubino", "Zaffiro", "Smeraldo", "Pietra", "Ampolla rossa", "Ampolla blu", "Ampolla d'oro",
    "Quadro", "Statua", "Vaso", "Orologio", "Scrigno", "Corona", "Chiave", "Cosciotto", "Uovo", "Bidone", "Chiave inglese", "Tubo", "Lapide", "Pigna", "Campana" }; return c >= 0 && c < COSE ? n[c] : ""; }

Texture2D Fotografa(const std::function<void(Modello&)>& f, float mezzo, float giro, float inclina, int lato) {
    rlDrawRenderBatchActive(); unsigned fbo = rlGetActiveFramebuffer(); Image im;
    {
    Modello M; M.ossa.push_back({ -1, { 0, 0, 0 } }); f(M); M.Costruisci();
    scu::Palco P; scu::Attore a; a.modello = &M; a.posa.Azzera(1); a.giro = giro; a.inclina = inclina; a.unita = lato * 0.5f / mezzo; a.centro = { 0, 0 }; a.mezzo = mezzo;
    P.Inizia(); P.Aggiungi(a); P.Recita(0);
    im = P.Foto(0); M.Libera();
    }
    if (fbo) rlEnableFramebuffer(fbo); else rlDisableFramebuffer();      // si puo' chiamare anche mentre si disegna dentro una tela
    ImageAlphaCrop(&im, 0.0f); int q = std::max(im.width, im.height) + 4; Image tela = GenImageColor(q, q, BLANK); ImageDraw(&tela, im, { 0, 0, (float)im.width, (float)im.height }, { (q - im.width) * 0.5f, (q - im.height) * 0.5f, (float)im.width, (float)im.height }, WHITE); UnloadImage(im);
    ImageResize(&tela, lato, lato); Texture2D t = LoadTextureFromImage(tela); UnloadImage(tela); GenTextureMipmaps(&t); SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR); return t;
}
const Texture2D& Figura(int c) {
    c = std::max(0, std::min((int)COSE - 1, c));
    if (!gFig[c].id) gFig[c] = Fotografa([c](Modello& M) { Scolpisci(M, c); }, 0.72f);
    return gFig[c];
}
void Disegna(int c, Vector2 p, float l, float g, Color t) { const Texture2D& f = Figura(c); DrawTexturePro(f, { 0, 0, (float)f.width, (float)f.height }, { p.x, p.y, l, l }, { l / 2, l / 2 }, g, t); }
void Chiudi() { for (auto& t : gFig) { if (t.id) UnloadTexture(t); t = Texture2D{}; } }
}  // namespace cose
