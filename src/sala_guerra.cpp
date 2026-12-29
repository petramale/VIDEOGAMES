// Vista dall'alto a tre quarti: figure voltabili, terreni, acqua, nuvole (vedi sala_guerra.h)
#include "sala_guerra.h"
#include "bestiario.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {

void Girevole::Butta() { for (auto& t : v) if (t.id) UnloadTexture(t); v.clear(); }
static Texture2D Stampa(Image im, int lato) { if (im.width != lato) ImageResize(&im, lato, lato); Texture2D t = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&t); SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR); SetTextureWrap(t, TEXTURE_WRAP_CLAMP); return t; }
static void Scatta(std::vector<scu::Attore>& at, std::vector<Texture2D>& v, int lato) {      // a gruppi, per non stringere le foto
    rlDrawRenderBatchActive(); unsigned fbo = rlGetActiveFramebuffer();
    const int posto = std::max(1, 2040 / (lato * 2 + 2)), n = posto * posto;
    { scu::Palco P;
    for (size_t i = 0; i < at.size(); i += n) { P.luci.forza = 1.35f; P.luci.cielo = { 176, 190, 214, 255 }; P.luci.terra = { 110, 100, 86, 255 }; P.Inizia(); for (size_t k = i; k < std::min(at.size(), i + n); k++) P.Aggiungi(at[k]); P.Recita(0); for (Image& im : P.FotoTutte()) v.push_back(Stampa(im, lato)); } }      // il palco si chiude prima di tornare alla tela di chi disegna
    if (fbo) rlEnableFramebuffer(fbo); else rlDisableFramebuffer();
}
void Girevole::Scolpito(const std::function<void(scu::Modello&)>& f, int d, float mz, float yC, int lato, float inclina) {
    Butta(); if (!IsWindowReady()) return;
    dir = std::max(1, d); pose = 1; mezzo = mz; alto = yC * std::cos(inclina * DEG2RAD);
    scu::Modello M; M.ossa.push_back({ -1, { 0, 0, 0 } }); f(M); M.Costruisci(); std::vector<scu::Attore> at;
    for (int i = 0; i < dir; i++) { scu::Attore a; a.modello = &M; a.posa.Azzera(1); a.giro = i * 360.0f / dir; a.inclina = inclina; a.unita = lato * 0.5f / mz; a.centro = { 0, yC }; a.mezzo = mz; at.push_back(a); }
    Scatta(at, v, lato); M.Libera();
}
void Girevole::Mezzo(int m, mezzi::Tinte t, int d, float meta, float yC, int lato, float inclina, int np) {
    if (Uguale(TextFormat("%d %d %.2f %.2f %d %.1f %d %d %d %.2f %d ", m, d, meta, yC, lato, inclina, ColorToInt(t.corpo), ColorToInt(t.ali), ColorToInt(t.vetro), t.fase, np) + std::to_string(ColorToInt(t.altro)) + std::to_string(sbieco))) return;
    if (np <= 1) { Scolpito([&](scu::Modello& M) { mezzi::Scolpisci(M, m, t); }, d, meta, yC, lato, inclina); return; }
    Butta(); if (!IsWindowReady()) return;
    dir = std::max(1, d); pose = np; mezzo = meta; alto = yC * std::cos(inclina * DEG2RAD); std::vector<std::unique_ptr<scu::Modello>> M; std::vector<scu::Attore> at;
    for (int i = 0; i < np; i++) { M.emplace_back(new scu::Modello()); M.back()->ossa.push_back({ -1, { 0, 0, 0 } }); t.fase = i / (float)np; mezzi::Scolpisci(*M.back(), m, t); M.back()->Costruisci(); }
    for (int k = 0; k < dir; k++) for (int i = 0; i < np; i++) { scu::Attore a; a.modello = M[i].get(); a.posa.Azzera(1); a.giro = k * 360.0f / dir + (dir == 2 ? (k ? -sbieco : sbieco) : 0); a.inclina = inclina; a.unita = lato * 0.5f / meta; a.centro = { 0, yC }; a.mezzo = meta; at.push_back(a); }
    Scatta(at, v, lato); for (auto& x : M) x->Libera();
}
void Girevole::Bestia(int sp, Color a, Color b, int d, int n, int lato, float inclina) {
    if (Uguale(TextFormat("bestia %d %d %d %d %d %d %.1f", sp, ColorToInt(a), ColorToInt(b), d, n, lato, inclina))) return;
    Butta(); if (!IsWindowReady()) return;
    dir = std::max(1, d); pose = n; std::vector<std::unique_ptr<bestie::Vivo>> q; std::vector<scu::Attore> pz, at; float yC = 0; mezzo = 0;
    for (int i = 0; i < n; i++) { bool salto = i == n - 2, fermo = i == n - 1; q.push_back(PosaBestia(sp, a, b, fermo ? 0 : salto ? 2 : 1, fermo || salto ? 0.0f : i / (float)(n - 2))); pz.push_back(q.back()->Attore()); const scu::Attore& z = pz.back(); if (!salto) mezzo = std::max(mezzo, z.mezzo); if (fermo) yC = z.centro.y; }
    mezzo *= 1.06f; alto = yC * std::cos(inclina * DEG2RAD);
    for (int k = 0; k < dir; k++) for (auto z : pz) { z.giro = k * 360.0f / dir; z.inclina = inclina; z.centro = { 0, yC }; z.mezzo = mezzo; z.unita = lato * 0.5f / mezzo; at.push_back(z); }
    Scatta(at, v, lato);
}
float Volta::Verso(int chi, float ang, float t, float sv) {
    auto it = a.find(chi); if (it == a.end()) { a[chi] = { ang, t }; return ang; } Vector2& s = it->second; float dt = t - s.y, d = std::remainder(ang - s.x, 2 * PI); s.y = t; if (dt < 0 || dt > 0.5f) s.x = ang; else s.x += d * std::min(1.0f, dt * sv); return s.x;
}
void Girevole::Disegna(float x, float y, float u, float ang, float fase, Color c, float rot) const {
    if (v.empty()) return;
    int d = dir > 1 ? (int)std::floor(ang / (2 * PI) * dir + 0.5f) % dir : 0; if (d < 0) d += dir; int p = pose > 1 ? (int)std::floor(fase) % pose : 0; if (p < 0) p += pose;
    size_t k = (size_t)d * pose + p; if (k >= v.size()) return;
    const Texture2D& t = v[k]; float l = 2 * mezzo * u; DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { x, y - alto * u, l, l }, { l / 2, l / 2 }, rot, c);
}
Persona Soldato(const std::string& di, const std::string& el, const std::string& pe, const std::string& arma, const std::string& fascia, bool capelli, bool donna) {
    Persona p; p.pelle = pe; p.maglia = arte::sh(di, 0.18f); p.pantaloni = arte::sh(di, 0.02f); p.scarpe = "#3a2a1c"; p.cintura = "#4a3a26"; p.guanti = capelli ? "" : "#5a4a34"; p.oggetto = arma; p.ciglia = donna;
    if (capelli) { p.capelli = el; p.stileCapelli = donna ? 1 : 3; p.cappello = "fascia"; p.coloreCappello = fascia; p.braccia_nude = true; p.gilet = arte::sh(di, -0.1f); }
    else { p.capelli = "#3a2a1a"; p.cappello = "elmetto"; p.coloreCappello = el; if (!fascia.empty()) p.sciarpa = fascia; }
    return p;
}

void Corazzato::Crea(Color corpo) {
    mezzi::Tinte t; t.corpo = corpo; scafo.Mezzo(mezzi::SCAFO, t, 24, 1.25f, 0.25f, 256); torre.Mezzo(mezzi::TORRETTA, t, 24, 1.55f, 0.05f, 288);
}
void Corazzato::Disegna(float x, float y, float h, float th, float lungo, float rin) const {
    float u = lungo / 1.9f, c = std::cos(h), s = std::sin(h);
    OmbraATerra(x + 8, y + 10, u * (0.75f + 0.45f * std::fabs(c)), u * (0.55f + 0.35f * std::fabs(s)), 0.6f);
    scafo.Disegna(x, y, u, h); torre.Disegna(x - std::cos(th) * rin, y - 0.56f * std::cos(VISTA * DEG2RAD) * u - std::sin(th) * rin, u, th);
}
void OmbraATerra(float x, float y, float rx, float ry, float f) {
    static Texture2D g{}; if (!g.id) { Image im = GenImageColor(64, 64, BLANK); Color* q = (Color*)im.data; for (int j = 0; j < 64; j++) for (int i = 0; i < 64; i++) { float d = std::hypot(i - 31.5f, j - 31.5f) / 31.5f, a = std::max(0.0f, 1 - d); a = a * a * (3 - 2 * a); q[j * 64 + i] = { 0, 0, 0, (unsigned char)(255 * a) }; } g = LoadTextureFromImage(im); UnloadImage(im); SetTextureFilter(g, TEXTURE_FILTER_BILINEAR); }
    DrawTexturePro(g, { 0, 0, 64, 64 }, { x - rx * 1.35f, y - ry * 1.35f, rx * 2.7f, ry * 2.7f }, { 0, 0 }, 0, Color{ 255, 255, 255, (unsigned char)(255 * std::min(1.0f, std::max(0.0f, f))) });
}
// chiazze larghe e morbide che rompono la ripetizione del suolo (chiaro e scuro)
static const Texture2D& Chiazze() {
    static Texture2D g{}; if (g.id) return g;
    const int N = 256; Image im = GenImageColor(N, N, BLANK); Color* q = (Color*)im.data;
    auto R = [](int x, int y, int p, int s) { x = ((x % p) + p) % p; y = ((y % p) + p) % p; return Hash01((unsigned)(x * 73 + y * 1511 + s * 7919 + 17)); };
    auto V = [&](float x, float y, int p, int s) { int i = (int)std::floor(x), j = (int)std::floor(y); float a = x - i, b = y - j; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); return (R(i, j, p, s) * (1 - a) + R(i + 1, j, p, s) * a) * (1 - b) + (R(i, j + 1, p, s) * (1 - a) + R(i + 1, j + 1, p, s) * a) * b; };
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { float r = 0, a = 0.5f; int p = 5; for (int k = 0; k < 5; k++) { r += a * V(i * p / (float)N, j * p / (float)N, p, k); a *= 0.55f; p *= 2; } r = (r / 1.05f - 0.5f) * 3.2f; float m = std::min(1.0f, std::fabs(r)); unsigned char c = r > 0 ? 255 : 0; q[j * N + i] = { c, c, (unsigned char)(c * 0.75f), (unsigned char)(m * (r > 0 ? 70 : 130)) }; }
    g = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&g); SetTextureFilter(g, TEXTURE_FILTER_TRILINEAR); SetTextureWrap(g, TEXTURE_WRAP_REPEAT); return g;
}
static void Tappeto(const Texture2D& t, Rectangle r, float u0, float v0, float K, Color c) {
    rlSetTexture(t.id); rlBegin(RL_QUADS); rlNormal3f(0, 0, 1); rlColor4ub(c.r, c.g, c.b, c.a); auto P = [&](float x, float y) { rlTexCoord2f((x + u0) / K, (y + v0) / K); rlVertex2f(x, y); };
    P(r.x, r.y); P(r.x, r.y + r.height); P(r.x + r.width, r.y + r.height); P(r.x + r.width, r.y); rlEnd(); rlSetTexture(0);
}
struct Minuzie { Texture2D erba[4]{}, fiore[4]{}, sasso[3]{}; };
static const Minuzie& Piccole() {
    static Minuzie m; if (m.erba[0].id) return m;
    for (int k = 0; k < 4; k++) {
        m.erba[k] = Dipinto(96, 96, [&](K& c) { for (int i = 0; i < 26; i++) { float a = -1.57f + (Hash01(k * 91 + i * 3) - 0.5f) * 2.4f, l = 22 + 26 * Hash01(k * 91 + i * 3 + 1), x = 48 + (Hash01(k * 91 + i * 3 + 2) - 0.5f) * 26; Color g = Mescola(Hex(0x909090), WHITE, Hash01(i * 7 + k)); c.beginPath(); c.moveTo(x - 2.4f, 70); c.quadraticCurveTo(x + std::cos(a) * l * 0.4f, 70 - l * 0.7f, x + std::cos(a) * l, 70 + std::sin(a) * l); c.quadraticCurveTo(x + std::cos(a) * l * 0.4f + 4, 70 - l * 0.6f, x + 2.4f, 71); c.closePath(); c.fillStyle(V(Esa(g))); c.fill(); } });
        const char* F[4] = { "#ffffff", "#ffd84a", "#ff7a9a", "#b89aff" };
        m.fiore[k] = Dipinto(64, 64, [&](K& c) { for (int j = 0; j < 3; j++) { float x = 18 + 14 * j, y = 24 + 12 * (j % 2); Linea(c, x, y, 32, 58, 1.6f, "#4a7a34"); for (int i = 0; i < 6; i++) Tondo(c, x + std::cos(i * 1.047f) * 4.6f, y + std::sin(i * 1.047f) * 3.6f, 3.2f, arte::sh(F[k], i % 2 ? -0.08f : 0.0f), false); Tondo(c, x, y, 2.4f, k == 1 ? "#a8641a" : "#f0b428", false); } });
        if (k < 3) m.sasso[k] = mezzi::Quadro(96, 96, mezzi::ROCCE, { Hex(0xc8c4bc), WHITE, WHITE, 0.3f * k }, 70.0f * k, 50);
    }
    return m;
}
void Suolo(int mat, Color tinta, float ox, float oy, float scala, unsigned seme, float vita) {
    Rectangle r{ 0, HUD, 1920, 1080 - HUD }; Color c = Mescola(tinta, WHITE, 0.22f); Tappeto(materia::Di(mat), r, ox, oy, 512 * scala, c);
    BeginBlendMode(BLEND_ALPHA); Tappeto(Chiazze(), r, ox + seme * 311.0f, oy + seme * 173.0f, 2300, Color{ 255, 255, 255, 95 }); Tappeto(Chiazze(), r, ox + 900, oy + 400, 910, Color{ 255, 255, 255, 50 }); EndBlendMode();
    if (vita <= 0) return;
    const float T = 150; const Minuzie& M = Piccole(); bool erba = mat == materia::PRATO; int i0 = (int)std::floor((ox - 60) / T), i1 = (int)std::floor((ox + 1980) / T), j0 = (int)std::floor((oy + HUD - 60) / T), j1 = (int)std::floor((oy + 1140) / T);
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
        unsigned h = (unsigned)(i * 7349 + j * 9151) * 31u + seme * 977u; float q = Hash01(h); if (q > 0.75f * vita) continue;
        float x = (i + Hash01(h + 1)) * T - ox, y = (j + Hash01(h + 2)) * T - oy, g = Hash01(h + 3); if (y < HUD - 40) continue;
        if (q < 0.10f) { const Texture2D& t = M.sasso[h % 3]; float s = 0.30f + 0.35f * g; OmbraATerra(x + 3, y + 5 * s, 34 * s, 18 * s, 0.6f); arcade::Sprite(t, x, y - 8 * s, s, 0, Mescola(WHITE, tinta, 0.35f)); }
        else if (erba && q < 0.24f) arcade::Sprite(M.fiore[(h >> 3) % 4], x, y - 16, 0.55f + 0.25f * g);
        else arcade::Sprite(M.erba[(h >> 4) % 4], x, y - 14, 0.5f + 0.45f * g, 0, erba ? Mescola(Mescola(tinta, Hex(0xa8d040), 0.3f), WHITE, 0.12f * g) : ConAlfa(Mescola(tinta, Hex(0x6a7a30), 0.55f), 0.9f), g > 0.5f);
    }
}
void Nastro(int mat, Color tinta, const std::function<float(float)>& X, float mezza, float y0, float y1, float oy, float sf, float scala, float scorre) { Nastro(mat, tinta, X, [=](float) { return mezza; }, y0, y1, oy, sf, scala, scorre); }
void Nastro(int mat, Color tinta, const std::function<float(float)>& X, const std::function<float(float)>& Mz, float y0, float y1, float oy, float sf, float scala, float scorre) {
    Color c = Mescola(tinta, WHITE, 0.22f), z = c; z.a = 0; const float K = 512 * scala, P = 12; float a = std::floor((y0 + oy) / P) * P - oy;
    // bordo irregolare: la stessa y del mondo da' sempre la stessa frangia
    auto fr = [&](float wy, float s) { return sf * (0.30f * std::sin(wy * 0.021f + s) + 0.22f * std::sin(wy * 0.057f + 2 * s) + 0.14f * std::sin(wy * 0.131f + 3 * s)); };
    rlSetTexture(materia::Di(mat).id); rlBegin(RL_QUADS); rlNormal3f(0, 0, 1);
    auto Vx = [&](float x, float y, Color k) { rlColor4ub(k.r, k.g, k.b, k.a); rlTexCoord2f(x / K, (y + oy + scorre) / K); rlVertex2f(x, y); };
    for (float y = a; y < y1; y += P) {
        float b = y + P, xa = X(y + oy), xb = X(b + oy), ma = Mz(y + oy), mb = Mz(b + oy), la = fr(y + oy, 0), lb = fr(b + oy, 0), ra = fr(y + oy, 1.7f), rb = fr(b + oy, 1.7f), ya = std::max(y, y0), yb = std::min(b, y1); if (yb <= ya) continue;
        float A[4] = { xa - ma - sf * 0.5f + la, xa - ma + sf * 0.5f + la, xa + ma - sf * 0.5f + ra, xa + ma + sf * 0.5f + ra }, B[4] = { xb - mb - sf * 0.5f + lb, xb - mb + sf * 0.5f + lb, xb + mb - sf * 0.5f + rb, xb + mb + sf * 0.5f + rb };
        for (int k = 0; k < 3; k++) { Color s = k == 0 ? z : c, d = k == 2 ? z : c; Vx(A[k], ya, s); Vx(B[k], yb, s); Vx(B[k + 1], yb, d); Vx(A[k + 1], ya, d); }
    }
    rlEnd(); rlSetTexture(0);
}
void Riga(const std::function<float(float)>& X, float l, float y0, float y1, float oy, Color c, float tratto) {
    const float P = 12; for (float y = std::floor((y0 + oy) / P) * P - oy; y < y1; y += P) { if (tratto > 0 && ((int)std::floor((y + oy) / tratto)) % 2) continue; float b = std::min(y + P, y1), a = std::max(y, y0); if (b > a) DrawLineEx({ X(a + oy), a }, { X(b + oy), b + 0.5f }, l, c); }
}
void QuadMateria(int mat, Color t, Vector2 a, Vector2 b, Vector2 c, Vector2 d, Vector2 ua, Vector2 ub, Vector2 uc, Vector2 ud) {
    if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0) { std::swap(b, d); std::swap(ub, ud); } Color k = Mescola(t, WHITE, 0.22f); k.a = t.a;
    rlSetTexture(materia::Di(mat).id); rlBegin(RL_QUADS); rlNormal3f(0, 0, 1); rlColor4ub(k.r, k.g, k.b, k.a); auto V = [](Vector2 p, Vector2 u) { rlTexCoord2f(u.x / 512, u.y / 512); rlVertex2f(p.x, p.y); }; V(a, ua); V(b, ub); V(c, uc); V(d, ud); rlEnd(); rlSetTexture(0);
}
void DipingiCiclista(K& c, const Persona& p, int anim, float f, mezzi::Tinte t) {
    if (!IsWindowReady()) return;
    t.fase = f; Image im = mezzi::Ritratto(mezzi::BICI, t, 0, 6, 640); float a = 251.0f * im.height / im.width; c.t.Incolla(im, 38.5f, 292 - a, 251, a); UnloadImage(im);
    c.save(); c.translate(26, -18); DipingiPersona(c, p, anim, f); c.restore();
}
void Sbuffo(float x, float y, float r, Color c, float gira) {
    static Texture2D g{}; if (!g.id) { Image im = GenImageColor(128, 128, BLANK); Color* q = (Color*)im.data; for (int j = 0; j < 128; j++) for (int i = 0; i < 128; i++) {
        float x2 = (i - 63.5f) / 63.5f, y2 = (j - 63.5f) / 63.5f, h = 0, l = 0; for (int k = 0; k < 17; k++) { float an = k * 2.4f, d = 0.13f * std::sqrt((float)k), u = 0.24f + 0.16f * Hash01(k * 5 + 3), dx = x2 - d * std::cos(an), dy = y2 - d * std::sin(an), z = 1 - (dx * dx + dy * dy) / (u * u); if (z > 0) { float w = std::sqrt(z); h += z * 0.9f; l = std::max(l, w * (0.86f - 0.55f * (dy * 0.8f + dx * 0.5f) / u)); } }
        h = std::min(1.0f, h) * std::max(0.0f, std::min(1.0f, (1 - std::hypot(x2, y2)) * 3)); unsigned char v = (unsigned char)(255 * std::min(1.0f, 0.55f + 0.45f * l)); q[j * 128 + i] = { v, v, v, (unsigned char)(230 * h) }; } g = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&g); SetTextureFilter(g, TEXTURE_FILTER_TRILINEAR); }
    DrawTexturePro(g, { 0, 0, 128, 128 }, { x, y, 2 * r, 2 * r }, { r, r }, gira, c);
}
void AcquaAlta(Rectangle r, float ox, float oy, float t, Color tinta, float scala, float alfa) {
    Color c = Mescola(tinta, WHITE, 0.30f), d = Mescola(tinta, WHITE, 0.70f); c.a = (unsigned char)(255 * alfa); d.a = (unsigned char)(90 * alfa); const Texture2D& m = materia::Di(materia::ONDE);
    Tappeto(m, r, ox + t * 14, oy + t * 9 + 4 * std::sin(t), 640 * scala, c); Tappeto(m, r, ox - t * 21 + 130, oy + 70 - t * 12, 410 * scala, d); Tappeto(Chiazze(), r, ox * 1.0f + t * 6, oy, 1900 * scala, Color{ 255, 255, 255, (unsigned char)(80 * alfa) });
}
void FiumeAlto(float y, float mezza, float oy, float t, Color acqua, Color riva, unsigned seme) {
    const float P = 24; auto o = [&](float x, float s) { return 9 * std::sin(x * 0.011f + s + seme) + 6 * std::sin(x * 0.029f + 2 * s + seme) + 3 * std::sin(x * 0.083f + s); };
    Color ri = Mescola(riva, WHITE, 0.15f), z = ri; z.a = 0; Color a = Mescola(acqua, WHITE, 0.12f), b = Mescola(acqua, WHITE, 0.6f); b.a = 90; const Texture2D& R = materia::Di(materia::TERRA); const Texture2D& W = materia::Di(materia::ONDE);
    auto Fascia = [&](const Texture2D& T, float m0, float s0, float m1, float s1, Color c0, Color c1, float K, float su, float sv) {
        rlSetTexture(T.id); rlBegin(RL_QUADS); rlNormal3f(0, 0, 1); auto Vx = [&](float x, float yy, Color k) { rlColor4ub(k.r, k.g, k.b, k.a); rlTexCoord2f((x + su) / K, (yy + oy + sv) / K); rlVertex2f(x, yy); };
        for (float x = 0; x < 1920; x += P) { float e = x + P; Vx(x, std::max(HUD, y + m0 + o(x, s0)), c0); Vx(x, std::max(HUD, y + m1 + o(x, s1)), c1); Vx(e, std::max(HUD, y + m1 + o(e, s1)), c1); Vx(e, std::max(HUD, y + m0 + o(e, s0)), c0); } rlEnd(); rlSetTexture(0); };
    Fascia(R, -mezza - 44, 0, -mezza - 10, 0, z, ri, 420, 0, 0); Fascia(R, -mezza - 10, 0, -mezza + 12, 0, ri, Mescola(ri, BLACK, 0.55f), 420, 0, 0); Fascia(R, mezza - 8, 1, mezza + 14, 1, Mescola(ri, BLACK, 0.3f), ri, 420, 0, 0); Fascia(R, mezza + 14, 1, mezza + 48, 1, ri, z, 420, 0, 0);
    Fascia(W, -mezza + 10, 0, mezza - 6, 1, a, a, 560, -t * 60, 0); Fascia(W, -mezza + 10, 0, mezza - 6, 1, b, b, 380, -t * 95, 60 + 6 * std::sin(t));
    Fascia(W, -mezza + 10, 0, -mezza + 34, 0, ConAlfa(BLACK, 0.45f), ConAlfa(BLACK, 0), 380, 0, 0);
    for (int s = 0; s < 2; s++) for (float x = 0; x < 1920; x += P) { float m = s ? mezza - 8 : -mezza + 12, k = 0.35f + 0.25f * std::sin(x * 0.05f + t * 3 + s * 2); if (y + m > HUD + 10) DrawLineEx({ x, y + m + o(x, (float)s) }, { x + P, y + m + o(x + P, (float)s) }, 4, ConAlfa(WHITE, k)); }
}
Texture2D Isola(unsigned s, Color prato) {
    const int L = 512, A = 420; Image im = GenImageColor(L, A, BLANK); Color* q = (Color*)im.data; const Color *sa = materia::Punti(materia::SABBIA), *er = materia::Punti(materia::PRATO), *ro = materia::Punti(materia::ROCCIA);
    auto R = [&](float a) { return 0.62f + 0.10f * std::sin(a * 2 + s * 1.7f) + 0.08f * std::sin(a * 3 + s * 2.9f) + 0.05f * std::sin(a * 5 + s) + 0.025f * std::sin(a * 11 + s * 3) + 0.015f * std::sin(a * 19 + s); };
    for (int j = 0; j < A; j++) for (int i = 0; i < L; i++) {
        float x = (i - L / 2) / (L * 0.5f), y = (j - A / 2) / (A * 0.5f), d = std::hypot(x, y), r = R(std::atan2(y, x)), t = d / r; float luce = 1.12f - 0.22f * (x * 0.5f + y * 0.8f);
        Color c{ 0, 0, 0, 0 }; auto M = [&](Color m, Color k, float l) { auto F = [&](int a, int b) { return (unsigned char)std::min(255.0f, a * b / 255.0f * l); }; return Color{ F(m.r, k.r), F(m.g, k.g), F(m.b, k.b), 255 }; }; int k = ((j * 2) & 511) * 512 + ((i * 2) & 511);
        float g = 0.70f + 0.06f * std::sin(x * 21 + s) + 0.05f * std::sin(y * 27 + x * 9);
        if (t < g) c = M(er[k], Mescola(prato, WHITE, 0.2f), luce * (1.05f - 0.25f * std::max(0.0f, (t - g + 0.10f) / 0.10f) * 0.8f)); else if (t < 1) { float u = (t - g) / (1 - g); c = M(sa[k], Mescola(Hex(0xf4e2b0), Hex(0xa88a5c), std::max(0.0f, u * 3 - 2)), luce * 1.15f); if (t < g + 0.03f) c = Mescola(c, BLACK, 0.25f); }
        if (s % 3 == 2 && t < 0.42f) { float u = t / 0.42f, h = std::sin((1 - u) * 1.57f); c = M(ro[k], Hex(0xc0b0a0), luce * (0.7f + 0.6f * h - 0.5f * (x * 1.6f + y * 1.8f))); if (u < 0.30f) c = u < 0.2f ? Mescola(Hex(0xff7a20), Hex(0x501408), u * 5) : Hex(0x3a2a24); }
        if (t >= 1 && t < 1.32f) { float u = (t - 1) / 0.32f, on = std::max(0.0f, 1 - std::fabs(u - 0.10f - 0.05f * std::sin(x * 30 + y * 22)) / 0.07f); c = Mescola(Hex(0x7ae0dc), WHITE, on); c.a = (unsigned char)(255 * std::min(1.0f, std::max(on * 0.9f, 0.72f * (1 - u) * (1 - u)))); }
        q[j * L + i] = c;
    }
    Texture2D t = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&t); SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR); return t;
}
void Nuvola(float x, float y, float larga, unsigned seme, float alfa, Color col) {
    static Texture2D g[3]{}; if (!g[0].id) for (int k = 0; k < 3; k++) {
        const int L = 512, A = 256; Image im = GenImageColor(L, A, BLANK); Color* q = (Color*)im.data; std::vector<float> h(L * A, 0.0f);
        struct B { float x, y, r; }; std::vector<B> b; for (int i = 0; i < 46; i++) { float u = (Hash01(k * 200 + i * 4) - 0.5f) * 2, r = (22 + 46 * Hash01(k * 200 + i * 4 + 1)) * (1 - 0.55f * std::fabs(u)); b.push_back({ 256 + u * 185, 150 - (1 - u * u) * 62 * Hash01(k * 200 + i * 4 + 2), r }); }
        for (int j = 0; j < A; j++) for (int i = 0; i < L; i++) { float n = 0, a = 0.5f, f = 0.045f; for (int o = 0; o < 4; o++) { n += a * (std::sin(i * f + o * 2.1f + 3 * std::sin(j * f * 1.3f + k)) * std::cos(j * f * 1.1f + o + 2 * std::sin(i * f * 0.7f))); a *= 0.5f; f *= 2.1f; } float m = 0; for (auto& c : b) { float d = 1 - (std::hypot(i - c.x, (j - c.y) * 1.12f) + n * 9) / c.r; if (d > 0) m = std::max(m, std::sqrt(d)); } h[j * L + i] = m; }
        for (int j = 0; j < A; j++) for (int i = 0; i < L; i++) { auto E = [&](int x2, int y2) { return h[std::min(A - 1, std::max(0, y2)) * L + std::min(L - 1, std::max(0, x2))]; }; float m = h[j * L + i]; float nx = E(i - 5, j) - E(i + 5, j), ny = E(i, j - 5) - E(i, j + 5); float l = 0.97f - 0.20f * nx - 0.34f * ny - 0.14f * (j - 90) / 90.0f; l = std::min(1.0f, std::max(0.66f, l)); float al = std::min(1.0f, m * 1.7f); al = al * al * (3 - 2 * al); q[j * L + i] = { (unsigned char)(255 * l), (unsigned char)(255 * std::min(1.0f, l * 1.01f)), (unsigned char)(255 * std::min(1.0f, l * 1.05f)), (unsigned char)(245 * al) }; }
        g[k] = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&g[k]); SetTextureFilter(g[k], TEXTURE_FILTER_TRILINEAR);
    }
    float a = larga * 0.5f; DrawTexturePro(g[seme % 3], { 0, 0, (seme / 3) % 2 ? -512.0f : 512.0f, 256 }, { x - larga / 2, y - a / 2, larga, a }, { 0, 0 }, 0, ConAlfa(col, alfa));
}
void Pallottola(Vector2 q, Vector2 v, Color c) {
    float l = std::hypot(v.x, v.y); if (l < 1) return; Vector2 d{ v.x / l, v.y / l }; BeginBlendMode(BLEND_ADDITIVE); DrawLineEx({ q.x - d.x * 34, q.y - d.y * 34 }, q, 8, ConAlfa(c, 0.18f)); DrawLineEx({ q.x - d.x * 24, q.y - d.y * 24 }, q, 4, ConAlfa(c, 0.6f)); EndBlendMode(); DrawLineEx({ q.x - d.x * 10, q.y - d.y * 10 }, q, 4, Mescola(c, WHITE, 0.7f)); Bagliore(q.x, q.y, 12, ConAlfa(c, 0.5f));
}
void Granata(Vector2 g, float alto, float gira) {
    static Texture2D f{}; if (!f.id) f = cose::Fotografa([](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::METALLO, 0.018f, 0.5f, 0.6f); p.Uovo(0, { 0, 0, 0 }, { 0.34f, 0.44f, 0.34f }, { 78, 98, 54, 255 }, 0.01f); p.dipingi = [](Vector3 q, Vector3, Color b) { float a = std::atan2(q.z, q.x), s = std::fabs(std::sin(a * 4)), t = std::fabs(std::sin(q.y * 14)); return s < 0.22f || t < 0.22f ? Color{ 36, 46, 26, 255 } : b; }; p.Cilindro(0, { 0, 0.46f, 0 }, 0.12f, 0.12f, 0.07f, 0.02f, { 150, 150, 156, 255 }, 0.01f); p.Arto(0, { 0.06f, 0.54f, 0 }, { 0.36f, 0.22f, 0 }, 0.035f, 0.035f, { 150, 150, 156, 255 }, 0.01f); }, 0.62f, 25, 14, 96);
    OmbraATerra(g.x, g.y, 14, 8, 0.7f); arcade::Sprite(f, g.x, g.y - alto, 0.36f, gira);
}
// La persona che corre: le stesse pose delle altre persone della Sala, guardate dall'alto in otto direzioni.
void Girevole::Gente(const Persona& p, int n, int lato) {
    if (Uguale(TextFormat("%d %d ", n, lato) + p.pelle + p.capelli + p.maglia + p.pantaloni + p.scarpe + p.guanti + p.salopette + p.cintura + p.sciarpa + p.gilet + p.cappello + p.coloreCappello + p.oggetto + std::to_string(p.stileCapelli) + (p.ciglia ? "d" : "u") + (p.baffi ? "b" : ""))) return;
    Butta(); if (!IsWindowReady()) return;
    dir = 8; pose = n; mezzo = 0.72f; float yC = 0.50f; alto = yC * std::cos(VISTA * DEG2RAD); std::vector<scu::Attore> pz;
    for (int i = 0; i < n; i++) { bestie::Vivo* v = nullptr; std::unique_ptr<bestie::Vivo> q = PosaPersona(p, i == n - 1 ? 0 : 1, i == n - 1 ? 0.0f : i / (float)(n - 1)); v = q.get(); pz.push_back(v->Attore()); }
    std::vector<scu::Attore> at; for (int d = 0; d < dir; d++) for (auto a : pz) { a.giro = d * 360.0f / dir; a.inclina = VISTA; a.centro = { 0, yC }; a.mezzo = mezzo; a.unita = lato * 0.5f / mezzo; at.push_back(a); }
    Scatta(at, v, lato);
}

}  // namespace sala
}  // namespace arcade
