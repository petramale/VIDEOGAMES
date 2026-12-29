// Lo spazio della Sala giochi: nebulose, pianeti, scie dei motori, terreni con la loro materia (vedi sala_spazio.h)
#include "sala_spazio.h"
#include <map>
#include <tuple>

namespace arcade {
namespace sala {
namespace {
float Lim(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
float Ru(float x, float y, int px, int py, unsigned s) {
    int i = (int)std::floor(x), j = (int)std::floor(y); float u = x - i, v = y - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    auto H = [&](int a, int b) { a = ((a % px) + px) % px; b = ((b % py) + py) % py; return Hash01((unsigned)a * 7919u + (unsigned)b * 104729u + s * 31337u); };
    return (H(i, j) * (1 - u) + H(i + 1, j) * u) * (1 - v) + (H(i, j + 1) * (1 - u) + H(i + 1, j + 1) * u) * v;
}
float Fb(float u, float v, int px, int py, unsigned s, int n) { float r = 0, a = 0.5f, t = 0; for (int k = 0; k < n; k++) { r += a * Ru(u * px, v * py, px, py, s + k); t += a; a *= 0.52f; px *= 2; py *= 2; } return r / t; }
Texture2D gGas[2]{}, gPolvere{};
void Prepara() {
    if (gPolvere.id) return;
    const int L = 1024, A = 512;
    for (int q = 0; q < 2; q++) {
        Image im = GenImageColor(L, A, BLANK); Color* p = (Color*)im.data;
        for (int y = 0; y < A; y++) for (int x = 0; x < L; x++) {
            float u = x / (float)L, v = y / (float)A, w1 = Fb(u, v, 4, 2, 3 + q * 50, 4) - 0.5f, w2 = Fb(u, v, 4, 2, 23 + q * 50, 4) - 0.5f;
            float g = Fb(u + 0.16f * w1, v + 0.30f * w2, 5, 3, 7 + q * 50, 6), f = 1 - std::fabs(2 * Fb(u + 0.10f * w2, v + 0.2f * w1, 7, 4, 90 + q * 50, 6) - 1);
            float d = Lim((g - 0.42f) * 2.6f); d = d * d * (3 - 2 * d) * (0.35f + 0.65f * f * f * f); unsigned char c = (unsigned char)(255 * Lim(0.55f + 0.6f * d)); p[y * L + x] = { c, c, c, (unsigned char)(255 * Lim(d * 1.25f)) };
        }
        gGas[q] = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&gGas[q]); SetTextureFilter(gGas[q], TEXTURE_FILTER_TRILINEAR); SetTextureWrap(gGas[q], TEXTURE_WRAP_REPEAT);
    }
    Image im = GenImageColor(1024, 1024, BLANK); Color* p = (Color*)im.data;
    for (int i = 0; i < 5200; i++) { int x = (int)(Hash01(i * 3) * 1024), y = (int)(Hash01(i * 3 + 1) * 1024); float l = Hash01(i * 3 + 2); l = 0.10f + 0.75f * l * l * l; Color c = Hash01(i + 90001) < 0.3f ? Color{ 255, 214, 170, 255 } : Hash01(i + 90001) > 0.7f ? Color{ 176, 204, 255, 255 } : WHITE; c.a = (unsigned char)(255 * l); p[(y & 1023) * 1024 + (x & 1023)] = c; }
    gPolvere = LoadTextureFromImage(im); UnloadImage(im); SetTextureFilter(gPolvere, TEXTURE_FILTER_BILINEAR); SetTextureWrap(gPolvere, TEXTURE_WRAP_REPEAT);
}
std::map<std::tuple<unsigned, int, int>, Texture2D> gPianeti;
Texture2D CreaPianeta(Color c, int tipo, int seme) {
    const int N = 512; Image im = GenImageColor(N, N, BLANK); Color* p = (Color*)im.data; const float R = N * 0.455f; Vector3 sole = Vector3Normalize({ -0.62f, -0.48f, 0.62f }); unsigned s = (unsigned)seme * 101 + 5;
    Vector3 crat[42]; float cr[42]; for (int i = 0; i < 42; i++) { float a = Hash01(s + i) * TAU, z = Hash01(s + i + 50) * 2 - 1, q = std::sqrt(1 - z * z); crat[i] = { q * std::cos(a), q * std::sin(a), z }; cr[i] = 0.05f + 0.20f * std::pow(Hash01(s + i + 99), 3.0f); }
    Vector3 base{ (float)c.r, (float)c.g, (float)c.b };
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float dx = (x + 0.5f - N / 2) / R, dy = (y + 0.5f - N / 2) / R, d2 = dx * dx + dy * dy, d = std::sqrt(d2);
        if (d > 1.09f) continue;
        float luce0 = Lim(0.5f - 0.9f * (dx * 0.62f + dy * 0.48f) / std::max(0.2f, d));
        if (d >= 1) { float a = std::pow(Lim(1 - (d - 1) / 0.09f), 2.2f) * 0.55f * luce0; p[y * N + x] = { (unsigned char)Lim(base.x * 0.6f + 90, 0, 255), (unsigned char)Lim(base.y * 0.6f + 100, 0, 255), (unsigned char)Lim(base.z * 0.6f + 110, 0, 255), (unsigned char)(255 * a) }; continue; }
        Vector3 n{ dx, dy, std::sqrt(1 - d2) }; float lon = std::atan2(n.x, n.z) / TAU + 0.5f, lat = std::asin(Lim(n.y, -1, 1)) / PI + 0.5f, l = 1; Vector3 k = base, nn = n;
        auto Mi = [](Vector3 a, Vector3 b, float t) { return Vector3Lerp(a, b, Lim(t)); };
        if (tipo == 1) { float w = Fb(lon, lat, 6, 8, s, 5) - 0.5f, b = std::sin(lat * 34 + w * 5) * 0.5f + 0.5f, t = Fb(lon + w * 0.1f, lat, 10, 40, s + 9, 4); k = Mi(Vector3Scale(base, 0.62f), Mi(base, { 255, 244, 224 }, 0.55f), b * 0.65f + t * 0.45f); float oc = std::hypot((lon - 0.60f) * 7, (lat - 0.62f) * 17); if (oc < 1) k = Mi({ 214, 110, 70 }, k, oc * oc); }
        else if (tipo == 2) { float g = Fb(lon, lat, 8, 6, s, 6); k = Mi(Vector3Scale(base, 0.55f), base, Lim(g * 2.2f - 0.5f)); for (int i = 0; i < 42; i++) { Vector3 v = Vector3Subtract(n, crat[i]); float q = Vector3Length(v) / cr[i]; if (q < 1.25f) { float r = q < 0.85f ? 0.9f * q : -2.4f * (1.25f - q); nn = Vector3Add(nn, Vector3Scale(v, -r / cr[i] * 0.22f * (q < 0.85f ? -1.0f : 1.0f))); if (q < 0.8f) l *= 0.90f; else l *= 1.05f; } } }
        else if (tipo == 4) { float g = Fb(lon, lat, 9, 7, s, 6), ve = std::fabs(Fb(lon, lat, 12, 9, s + 30, 5) - 0.5f); k = Mi(Vector3Scale(base, 0.22f), Vector3Scale(base, 0.6f), g); if (ve < 0.022f) { float q = 1 - ve / 0.022f; k = Mi(k, { 255, 150 + 80 * q, 50 }, q); l = 1.6f + 2 * q; } }
        else { float w = Fb(lon, lat, 5, 4, s + 60, 4) - 0.5f, g = Fb(lon + 0.12f * w, lat + 0.2f * w, 6, 4, s, 6); bool mare = g < 0.50f; float dg = Fb(lon + 0.004f, lat, 6, 4, s, 6) - Fb(lon - 0.004f, lat, 6, 4, s, 6); if (tipo == 3) { k = Mi({ 236, 246, 255 }, Mi(base, { 120, 170, 210 }, 0.5f), Lim(std::fabs(g - 0.5f) < 0.018f ? 1.0f : (0.5f - g) * 2.4f)); } else { k = mare ? Mi({ 16, 44, 92 }, { 40, 110, 150 }, Lim(1 - (0.50f - g) * 9)) : Mi(base, Mi(base, { 150, 120, 80 }, 0.6f), Lim((g - 0.5f) * 7)); if (!mare) nn.x -= dg * 4; } float nu = Lim((Fb(lon + 0.2f * w, lat, 8, 9, s + 77, 6) - 0.52f) * 5); k = Mi(k, { 250, 250, 252 }, nu * 0.85f); if (lat < 0.11f || lat > 0.90f) k = Mi(k, { 244, 248, 255 }, 0.8f); if (mare && nu < 0.2f && tipo == 0) { Vector3 h = Vector3Normalize(Vector3Add(sole, { 0, 0, 1 })); l += 0.8f * std::pow(Lim(Vector3DotProduct(n, h)), 60.0f); } }
        float df = Vector3DotProduct(Vector3Normalize(nn), sole), a = Lim(df * 1.25f + 0.10f); float lu = 0.045f + 1.12f * a; if (tipo == 4) lu = std::max(lu, l > 1.2f ? 0.9f : 0.05f);
        float bo = std::pow(1 - n.z, 3.0f) * (tipo == 2 ? 0.10f : 0.55f) * Lim(df + 0.35f); Vector3 at = Mi(base, { 150, 200, 255 }, 0.6f);
        p[y * N + x] = { (unsigned char)Lim(k.x * lu * l + at.x * bo, 0, 255), (unsigned char)Lim(k.y * lu * l + at.y * bo, 0, 255), (unsigned char)Lim(k.z * lu * l + at.z * bo, 0, 255), (unsigned char)(255 * Lim((1 - d) * R)) };
    }
    Texture2D t = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&t); SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR); return t;
}
}  // namespace

void Nebulosa(Color alto, Color basso, Color nube, float ox, float t, float top, float oy) {
    Prepara(); Rectangle d{ 0, top, 1920, 1080 - top };
    DrawRectangleGradientV(0, (int)top, 1920, (int)d.height, alto, basso);
    DrawTexturePro(gPolvere, { ox * 0.05f, oy * 0.05f, 1440, d.height * 0.75f }, d, { 0, 0 }, 0, WHITE);
    Color due{ (unsigned char)(nube.b * 0.55f + nube.r * 0.25f), (unsigned char)(nube.r * 0.30f + nube.g * 0.35f), (unsigned char)(nube.g * 0.45f + nube.b * 0.55f), 255 }; float f = nube.a / 255.0f;
    DrawTexturePro(gGas[1], { ox * 0.03f + t * 0.6f, oy * 0.03f + 60, 900, d.height * 0.47f }, d, { 0, 0 }, 0, ConAlfa(Mescola(basso, BLACK, 0.55f), 0.75f));     // polvere scura
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(gGas[0], { ox * 0.045f - t * 0.8f, oy * 0.045f, 860, d.height * 0.45f }, d, { 0, 0 }, 0, ConAlfa(nube, 0.62f * f));
    DrawTexturePro(gGas[1], { ox * 0.07f + 300 + t * 1.1f, oy * 0.07f + 180, 640, d.height * 0.33f }, d, { 0, 0 }, 0, ConAlfa(due, 0.42f * f));
    EndBlendMode();
}
void Pianeta(float x, float y, float r, Color c, int tipo, int seme, float anello, float alfa) {
    if (x + r * 3 < 0 || x - r * 3 > 1920) return;
    auto k = std::make_tuple(((unsigned)c.r << 16) | ((unsigned)c.g << 8) | c.b, tipo, seme);
    auto it = gPianeti.find(k); if (it == gPianeti.end()) { if (gPianeti.size() > 24) { rlDrawRenderBatchActive(); for (auto& q : gPianeti) UnloadTexture(q.second); gPianeti.clear(); } it = gPianeti.emplace(k, CreaPianeta(c, tipo, seme)).first; }
    auto Mezzo = [&](bool dietro) { if (anello <= 0) return; const int N = 72; for (int b = 0; b < 9; b++) { float ra = r * (1.28f + (anello - 1.28f) * b / 8.0f), l = r * (anello - 1.28f) / 9.5f; Color cc = Mescola(Mescola(c, WHITE, 0.45f), Hex(0x6a5a50), Hash01(seme * 13 + b) * 0.7f); for (int i = 0; i < N / 2; i++) { float a0 = i * TAU / N + (dietro ? PI : 0), a1 = a0 + TAU / N * 1.05f; Vector2 p0{ std::cos(a0) * ra, std::sin(a0) * ra * 0.24f }, p1{ std::cos(a1) * ra, std::sin(a1) * ra * 0.24f }; const float cs = 0.970f, sn = -0.242f; bool ombra = dietro && p0.x > r * 0.1f && p0.x < r * 1.5f; DrawLineEx({ x + p0.x * cs - p0.y * sn, y + p0.x * sn + p0.y * cs }, { x + p1.x * cs - p1.y * sn, y + p1.x * sn + p1.y * cs }, std::max(1.0f, l * (0.30f + 0.70f * std::fabs(std::cos(a0)))), ConAlfa(ombra ? Mescola(cc, BLACK, 0.8f) : cc, alfa * (0.35f + 0.5f * Hash01(seme * 7 + b * 3)))); } } };
    Mezzo(true); const Texture2D& q = it->second; float l = r / 0.455f; DrawTexturePro(q, { 0, 0, (float)q.width, (float)q.height }, { x - l / 2, y - l / 2, l, l }, { 0, 0 }, 0, ConAlfa(WHITE, alfa)); Mezzo(false);
}
void Scarico(float x, float y, float gradi, float lunga, float larga, float t, Color c) {
    float a = gradi * DEG2RAD, ca = std::cos(a), sa = std::sin(a); BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < 14; i++) { float q = i / 13.0f, tr = std::sin(t * 47 + i * 1.7f) * 0.10f + std::sin(t * 31 + i) * 0.06f, d = lunga * q * (1 + tr), r = larga * (1.05f - 0.85f * q) * (1 + tr); Color k = q < 0.25f ? Mescola(WHITE, c, q * 3) : Mescola(c, { 60, 50, 200, 255 }, (q - 0.25f) * 0.7f); DrawCircleGradient((int)(x + ca * d), (int)(y + sa * d), r * 1.7f, ConAlfa(k, 0.55f * (1 - q * 0.8f)), ConAlfa(k, 0)); }
    EndBlendMode();
}
void PosaMezzo(K& c, int m, const std::string& corpo, const std::string& ali, const std::string& vetro, float x, float y, float lato, float giro, float inclina, float rolla, float fase) {
    if (!IsWindowReady()) return;
    mezzi::Tinte t; t.corpo = HexS(corpo); t.ali = HexS(ali); t.vetro = HexS(vetro); t.fase = fase;
    Image im = mezzi::Ritratto(m, t, giro, inclina, std::max(200, std::min(1400, (int)(lato * 1.7f))), rolla); float s = lato / std::max(im.width, im.height), w = im.width * s, h = im.height * s;
    c.t.Incolla(im, x - w / 2, y - h / 2, w, h); UnloadImage(im);
}
void Terreno(const std::vector<Vector2>& alto, float fondo, Color cA, Color cF, int mat, float mx, float scala) {
    if (alto.size() < 2) return; bool sotto = fondo > alto[0].y; const float K = 512.0f * scala;
    const Texture2D* T = mat >= 0 ? &materia::Di(mat) : nullptr; if (T) { cA = Mescola(cA, WHITE, 0.30f); cF = Mescola(cF, WHITE, 0.10f); }
    rlSetTexture(T ? T->id : 0); rlBegin(T ? RL_QUADS : RL_TRIANGLES);
    auto V = [&](Vector2 p, Color c) { rlColor4ub(c.r, c.g, c.b, c.a); if (T) rlTexCoord2f((p.x + mx) / K, p.y / K); rlVertex2f(p.x, p.y); };
    for (size_t i = 0; i + 1 < alto.size(); i++) {
        Vector2 a = alto[i], b = alto[i + 1], fa{ a.x, fondo }, fb{ b.x, fondo };
        if (T) { if (sotto) { V(a, cA); V(fa, cF); V(fb, cF); V(b, cA); } else { V(fa, cF); V(a, cA); V(b, cA); V(fb, cF); } }
        else if (sotto) { V(a, cA); V(fa, cF); V(b, cA); V(b, cA); V(fa, cF); V(fb, cF); } else { V(fa, cF); V(a, cA); V(b, cA); V(fa, cF); V(b, cA); V(fb, cF); }
    }
    rlEnd(); rlSetTexture(0);
    if (!T) return;
    for (size_t i = 0; i + 1 < alto.size(); i++) {      // la cresta: luce dove il pendio guarda a sinistra, ombra sotto l'orlo
        Vector2 a = alto[i], b = alto[i + 1]; float p = std::atan2(b.y - a.y, b.x - a.x), l = sotto ? 0.55f - p * 0.55f : 0.25f, v = sotto ? 1.0f : -1.0f; Color lu = ConAlfa(Mescola(cA, WHITE, 0.55f), Lim(l)), om = ConAlfa(BLACK, 0.30f);
        for (int k = 1; k <= 5; k++) DrawLineEx({ a.x, a.y + v * (4 + k * 5) }, { b.x, b.y + v * (4 + k * 5) }, 5.5f, ConAlfa(om, 0.20f * (1 - k / 6.0f)));
        DrawLineEx({ a.x, a.y + v * 2 }, { b.x, b.y + v * 2 }, 5, lu);
    }
}
}  // namespace sala
}  // namespace arcade
