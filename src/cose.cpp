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
const Color VERDE{ 74, 116, 44, 255 }, LEGNO{ 92, 66, 38, 255 };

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
    default: Ampolla(M, { 226, 160, 30, 255 }); break;
    }
}
}  // namespace

const char* NomeCosa(int c) { static const char* n[COSE] = { "Ciliegie", "Banana", "Anguria", "Mela", "Uva", "Arancia", "Pera", "Fragola", "Rubino", "Zaffiro", "Smeraldo", "Pietra", "Ampolla rossa", "Ampolla blu", "Ampolla d'oro" }; return c >= 0 && c < COSE ? n[c] : ""; }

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
