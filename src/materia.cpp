// MATERIA (vedi materia.h)
#include "materia.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace materia {
namespace {
const int N = 512;
Texture2D gT[TIPI], gO[ORLI]; bool gFatti[TIPI], gOrliFatti[ORLI]; std::vector<Color> gPunti[TIPI];
float Lim(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
float Liscia(float a, float b, float x) { float t = Lim((x - a) / (b - a)); return t * t * (3 - 2 * t); }
float Misto(float a, float b, float t) { return a + (b - a) * t; }
float H(int x, int y, int s) { unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xffffff) / 16777216.0f; }
int Giro(int a, int p) { a %= p; return a < 0 ? a + p : a; }
// rumore che si ripete ogni px * py caselle
float Rum(float x, float y, int px, int py, int s) {
    int i = (int)std::floor(x), j = (int)std::floor(y); float u = x - i, v = y - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    int a = Giro(i, px), b = Giro(i + 1, px), c = Giro(j, py), d = Giro(j + 1, py);
    return Misto(Misto(H(a, c, s), H(b, c, s), u), Misto(H(a, d, s), H(b, d, s), u), v);
}
float Fb(float u, float v, int px, int py, int s, int ott = 5) {
    float r = 0, a = 0.5f, t = 0; for (int k = 0; k < ott; k++) { r += a * Rum(u * px, v * py, px, py, s + k * 17); t += a; a *= 0.5f; px *= 2; py *= 2; } return r / t;
}
// distanza dal bordo fra le pietre (celle irregolari): x = distanza dal bordo, y = numero della cella
void Celle(float u, float v, int px, int py, int s, float& bordo, float& id) {
    float x = u * px, y = v * py; int i = (int)std::floor(x), j = (int)std::floor(y); float d1 = 9, d2 = 9; id = 0;
    for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) {
        int ci = Giro(i + a, px), cj = Giro(j + b, py);
        float qx = i + a + 0.15f + 0.7f * H(ci, cj, s) - x, qy = j + b + 0.15f + 0.7f * H(ci, cj, s + 5) - y, d = std::sqrt(qx * qx + qy * qy);
        if (d < d1) { d2 = d1; d1 = d; id = H(ci, cj, s + 9); } else if (d < d2) d2 = d;
    }
    bordo = d2 - d1;
}
struct P { float h = 0.5f, l = 0.8f, r = 1, g = 1, b = 1, luc = 0; };    // altezza, chiarezza, tinta propria, lucido
P Punto(int tipo, float u, float v) {
    P p; float gr = Fb(u, v, 24, 24, 3, 4), mac = Fb(u, v, 4, 4, 8, 5);
    switch (tipo) {
    case ASSI: {
        float y = v * 5; int k = (int)y; float f = y - k, sp = H(k, 0, 4); float x = u + sp; float giu = std::fabs(std::fmod(x, 1.0f) - 0.5f);   // una giunta per asse
        float ve = Fb(u, v + 0.02f * Fb(u, v, 3, 5, 31, 3), 3, 60, 11 + k, 4), nod = 0;
        float nx = std::fmod(u + H(k, 3, 9), 1.0f) - 0.5f, ny = f - 0.3f - 0.4f * H(k, 5, 9), nr = std::sqrt(nx * nx * 260 + ny * ny * 14); nod = 1 - Liscia(0.10f, 0.42f, nr);
        float an = 0.5f + 0.5f * std::sin(nr * 24); float bordo = std::min(Liscia(0, 0.05f, std::min(f, 1 - f)), Liscia(0, 0.006f, giu));
        p.h = bordo * 0.8f + ve * 0.22f - nod * 0.06f; p.l = (0.62f + 0.42f * ve + 0.12f * (sp - 0.5f)) * Misto(0.30f, 1, bordo) * (1 - nod * (0.25f + 0.2f * an));
        for (int q = -1; q <= 1; q += 2) { float cx = (giu - 0.025f) * 512, cy = (f - 0.5f - q * 0.27f) * 102; float d = std::sqrt(cx * cx + cy * cy); if (d < 4) { p.l = 0.34f; p.h -= 0.2f; } }
        p.b = 0.94f + 0.06f * ve; break; }
    case TRONCHI: {
        float y = v * 4; int k = (int)y; float f = y - k, c = std::sin(f * 3.14159f); float ve = Fb(u, v, 5, 80, 21 + k, 4), cr = Fb(u, v, 12, 90, 77, 3);
        p.h = std::pow(c, 0.5f) * 2.6f + ve * 0.3f; p.l = (0.45f + 0.55f * ve) * (0.35f + 0.65f * std::sqrt(c)) * (cr > 0.62f ? 0.7f : 1); break; }
    case PIETRA: {
        float b, id; Celle(u, v, 6, 6, 41, b, id); b += 0.10f * (gr - 0.5f); float s = Liscia(0.02f, 0.20f, b);
        p.h = s * 1.1f + gr * 0.35f; p.l = Misto(0.28f, 0.62f + 0.32f * id, s) * (0.72f + 0.5f * gr); float mu = Liscia(0.55f, 0.72f, mac) * 0.5f; p.r = 1 - 0.18f * mu; p.b = 1 - 0.35f * mu; break; }
    case ROCCIA: {
        float a = Fb(u, v, 5, 5, 51, 6), b, id; Celle(u + 0.05f * a, v + 0.05f * gr, 4, 5, 57, b, id); float cre = Liscia(0, 0.05f, b);
        float cresta = 1 - std::fabs(2 * a - 1); p.h = cresta * 1.6f + gr * 0.4f + cre * 0.3f; p.l = (0.45f + 0.5f * a + 0.18f * (id - 0.5f)) * Misto(0.55f, 1, cre) * (0.75f + 0.5f * gr); break; }
    case TERRA: {
        float b, id; Celle(u, v, 11, 11, 61, b, id); float sas = id > 0.72f ? Liscia(0.18f, 0.42f, b) : 0; float gra = Fb(u, v, 60, 60, 66, 2);
        p.h = gr * 0.7f + gra * 0.25f + sas * 1.1f; p.l = Misto((0.48f + 0.36f * mac) * (0.65f + 0.7f * gr), 0.85f + 0.2f * id, sas) * (0.8f + 0.4f * gra); if (sas > 0) { p.b = Misto(1, 1.22f, sas); p.g = Misto(1, 1.1f, sas); } break; }
    case SABBIA: {
        float gra = H((int)(u * N), (int)(v * N), 71); float on = 0.5f + 0.5f * std::sin((v * 14 + 1.6f * Fb(u, v, 3, 3, 72, 3)) * 6.28318f);
        p.h = on * 0.35f + gr * 0.35f; p.l = 0.72f + 0.14f * mac + 0.10f * on + 0.14f * (gra - 0.5f); if (gra > 0.994f) p.l = 0.5f; break; }
    case METALLO: {
        float y = v * 4, x = u * 2 + 0.5f * ((int)y % 2); float fx = x - std::floor(x), fy = y - std::floor(y); float bx = std::min(fx, 1 - fx) * 256, by = std::min(fy, 1 - fy) * 128;
        float bo = Liscia(0, 4, std::min(bx, by)); float str = Fb(u, v, 4, 120, 81, 3); float ru = Liscia(0.52f, 0.70f, mac * 0.7f + gr * 0.3f);
        float dx = std::fabs(bx - 14), dy = std::fmod(by + 3, 38.0f) - 17; float ch = 1 - Liscia(4, 6, std::sqrt(dx * dx + dy * dy));
        p.h = bo * 0.8f + ch * 1.3f + ru * gr * 0.5f; p.l = Misto(0.35f, 0.70f + 0.22f * str, bo) * (1 - 0.32f * ru); p.r = 1 + 0.18f * ru; p.g = 1 - 0.14f * ru; p.b = 1 - 0.34f * ru; p.luc = 0.35f * (1 - ru); break; }
    case MATTONI: {
        float y = v * 10; int k = (int)y; float x = u * 5 + 0.5f * (k % 2); int c = Giro((int)std::floor(x), 5); float fx = x - std::floor(x), fy = y - k;
        float d = std::min(std::min(fx, 1 - fx) * 102, std::min(fy, 1 - fy) * 51) + (gr - 0.5f) * 5; float s = Liscia(2.0f, 5.5f, d), id = H(c, k, 91);
        p.h = s * 1.1f + gr * 0.45f; p.l = Misto(0.42f + 0.2f * gr, (0.58f + 0.34f * id) * (0.72f + 0.5f * gr), s); if (s < 0.5f) { p.g = 1.15f; p.b = 1.2f; } break; }
    case CEMENTO: {
        float b, id; Celle(u + 0.06f * mac, v + 0.06f * gr, 3, 3, 97, b, id); float cre = id > 0.45f ? 1 : Liscia(0, 0.02f, b); float fu = Fb(u, v, 90, 90, 98, 2);
        p.h = gr * 0.25f + fu * 0.2f + cre * 0.5f; p.l = (0.62f + 0.3f * mac) * (0.86f + 0.28f * fu) * Misto(0.5f, 1, cre); break; }
    case PIASTRELLE: {
        float x = u * 8, y = v * 8; int i = (int)x, j = (int)y; float fx = x - i, fy = y - j; float d = std::min(std::min(fx, 1 - fx), std::min(fy, 1 - fy)) * 64; float s = Liscia(1, 3.5f, d), id = H(i, j, 101);
        p.h = s * 0.9f; p.l = Misto(0.45f, ((i + j) % 2 ? 0.66f : 0.92f) + 0.06f * id, s) * (0.88f + 0.24f * mac); p.luc = 0.4f * s; break; }
    case LASTRICO: {
        float y = v * 4; int k = (int)y; float x = u * 3 + 0.5f * (k % 2) + 0.12f * H(k, 1, 7); int c = Giro((int)std::floor(x), 3); float fx = x - std::floor(x), fy = y - k;
        float d = std::min(std::min(fx, 1 - fx) * 170, std::min(fy, 1 - fy) * 128) + (gr - 0.5f) * 6; float s = Liscia(2, 9, d), id = H(c, k, 111);
        p.h = s * 1.2f + gr * 0.4f; p.l = Misto(0.26f, (0.60f + 0.26f * id) * (0.74f + 0.45f * gr), s); break; }
    case FOGLIE: {      // tre strati di foglie, le piu' alte coprono le altre
        p.h = 0; p.l = 0.16f + 0.12f * gr; for (int st = 0; st < 3; st++) {
            int n = 17 + st * 3; float x = u * n, y = v * n; int i = (int)std::floor(x), j = (int)std::floor(y);
            for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) {
                int ci = Giro(i + a, n), cj = Giro(j + b, n), se = 121 + st * 7; float an = H(ci, cj, se) * 6.28318f, qx = x - (i + a + 0.2f + 0.6f * H(ci, cj, se + 1)), qy = y - (j + b + 0.2f + 0.6f * H(ci, cj, se + 2));
                float lu = qx * std::cos(an) + qy * std::sin(an), la = -qx * std::sin(an) + qy * std::cos(an), w = 0.34f * (1 - lu * lu / 0.42f); if (w <= 0 || std::fabs(la) > w) continue;
                float k = std::fabs(la) / w, h = 0.5f + st * 0.7f + 0.5f * H(ci, cj, se + 3) + 0.45f * (1 - k * k) - 0.18f * Liscia(0.10f, 0, k); if (h < p.h) continue;
                p.h = h; float id = H(ci, cj, se + 4); p.l = (0.34f + 0.17f * st + 0.24f * id) * (0.8f + 0.4f * mac) * (k < 0.09f ? 1.18f : 1); p.r = 0.86f + 0.36f * id; p.b = 0.9f - 0.2f * id; } }
        p.h *= 0.8f; break; }
    case PRATO: {      // l'erba vista dall'alto: fili piegati, a ciuffi, con la terra che si intravede
        p.h = 0; p.l = 0.46f + 0.20f * gr; p.r = 1.12f; p.b = 0.86f; for (int st = 0; st < 3; st++) {
            int n = 44 + st * 6; float x = u * n, y = v * n; int i = (int)std::floor(x), j = (int)std::floor(y);
            for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) {
                int ci = Giro(i + a, n), cj = Giro(j + b, n), se = 221 + st * 7; float an = -1.57f + (H(ci, cj, se) - 0.5f) * 2.6f, qx = x - (i + a + H(ci, cj, se + 1)), qy = y - (j + b + H(ci, cj, se + 2));
                float L = 0.9f + 0.9f * H(ci, cj, se + 5), lu = (qx * std::cos(an) + qy * std::sin(an)) / L, la = std::fabs(-qx * std::sin(an) + qy * std::cos(an) + 0.16f * lu * lu); if (lu < 0 || lu > 1) continue; float w = 0.15f * (1 - lu * lu); if (la > w) continue;
                float h = 0.2f + st * 0.35f + 0.5f * lu + 0.3f * H(ci, cj, se + 3); if (h < p.h) continue;
                p.h = h; float id = H(ci, cj, se + 4); p.l = (0.70f + 0.34f * lu + 0.20f * id + 0.06f * st) * (0.80f + 0.40f * mac); p.r = 0.86f + 0.34f * id; p.b = 0.95f - 0.25f * id; } }
        p.h *= 0.40f; break; }
    case ONDE: {       // acqua vista dall'alto: maglie di luce sulle increspature
        float b, id, b2, id2; Celle(u + 0.22f * mac, v + 0.20f * Fb(u, v, 5, 5, 231, 3), 5, 11, 233, b, id); Celle(u + 0.10f * gr, v + 0.12f * mac, 11, 19, 237, b2, id2);
        float m1 = 1 - Liscia(0, 0.22f, b), m2 = 1 - Liscia(0, 0.20f, b2); p.h = 0.5f * Fb(u, v, 9, 14, 239, 4) + 0.12f * m1; p.l = 0.62f + 0.24f * mac + 0.14f * m1 * m1 * m1 + 0.10f * m2 * m2; p.r = 0.92f + 0.14f * m1; p.luc = 0.9f; break; }
    case ASFALTO: {
        float gra = H((int)(u * N), (int)(v * N), 241), fu = Fb(u, v, 110, 110, 243, 2), b, id; Celle(u + 0.07f * mac, v + 0.07f * gr, 3, 3, 247, b, id); float cre = id > 0.35f ? 1 : Liscia(0, 0.012f, b);
        p.h = fu * 0.35f + 0.25f * cre; p.l = (0.60f + 0.22f * mac + 0.16f * (gra - 0.5f)) * (0.82f + 0.36f * fu) * Misto(0.45f, 1, cre); break; }
    case GHIACCIO: {
        float b, id, b2, id2; Celle(u + 0.05f * mac, v + 0.05f * gr, 4, 4, 141, b, id); Celle(u + 0.03f * gr, v + 0.04f * mac, 9, 9, 147, b2, id2); float cre = id > 0.35f ? 0 : 1 - Liscia(0, 0.035f, b), fi = id2 > 0.3f ? 0 : 1 - Liscia(0, 0.03f, b2);
        float bo = Liscia(0.70f, 0.74f, Fb(u, v, 40, 40, 149, 2)), ne = Liscia(0.50f, 0.68f, mac); p.h = 0.25f * mac + 0.12f * gr - 0.12f * cre; p.l = 0.66f + 0.16f * mac + 0.20f * cre + 0.12f * fi + 0.16f * bo + 0.14f * ne; p.r = 0.90f + 0.10f * ne; p.luc = 0.8f; break; }
    }
    return p;
}
void Crea(int tipo) {
    gFatti[tipo] = true;
    std::vector<P> q(N * N); for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) q[y * N + x] = Punto(tipo, (x + 0.5f) / N, (y + 0.5f) / N);
    std::vector<Color> c(N * N);
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        const P& p = q[y * N + x]; auto A = [&](int a, int b) { return q[Giro(y + b, N) * N + Giro(x + a, N)].h; };
        float nx = (A(-1, 0) - A(1, 0)) * 3.0f, ny = (A(0, -1) - A(0, 1)) * 3.0f, nz = 1, l = std::sqrt(nx * nx + ny * ny + nz * nz); nx /= l; ny /= l; nz /= l;
        float di = std::max(0.0f, -nx * 0.42f - ny * 0.66f + nz * 0.62f); float ri = std::pow(std::max(0.0f, -nx * 0.25f - ny * 0.40f + nz * 0.88f), 40.0f) * p.luc;
        float ve = (0.36f + 1.02f * di) * p.l * 0.94f; auto B = [&](float t) { return (unsigned char)(255 * Lim(ve * t + ri * 0.4f)); };
        c[y * N + x] = { B(p.r), B(p.g), B(p.b), 255 };
    }
    gPunti[tipo] = c;
    Image im{ c.data(), N, N, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    gT[tipo] = LoadTextureFromImage(im); GenTextureMipmaps(&gT[tipo]); SetTextureFilter(gT[tipo], TEXTURE_FILTER_TRILINEAR); SetTextureWrap(gT[tipo], TEXTURE_WRAP_REPEAT);
}
// il ciglio: 1024 x 128, il bordo del terreno sta a meta' altezza; sopra i ciuffi, sotto le frange che scendono
void CreaOrlo(int o) {
    gOrliFatti[o] = true; const int L = 1024, A = 128; std::vector<Color> c(L * A, Color{ 255, 255, 255, 0 });
    auto Metti = [&](int x, int y, float l, float al, float gi = 0) { if (y < 0 || y >= A || al <= 0) return; Color& d = c[y * L + Giro(x, L)]; float a0 = d.a / 255.0f, a = al + a0 * (1 - al); auto M = [&](unsigned char v, float t) { return (unsigned char)Lim((255 * Lim(l * t) * al + v * a0 * (1 - al)) / std::max(a, 0.001f), 0, 255); }; d = { M(d.r, 1 + gi), M(d.g, 1), M(d.b, 1 - gi), (unsigned char)(a * 255) }; };
    if (o == ERBA || o == MUSCHIO) {
        for (int x = 0; x < L; x++) { float g = 14 + 16 * Fb(x / (float)L, 0, 40, 1, 5, 4); for (int y = 54; y < 64 + g; y++) Metti(x, y, (0.34f + 0.3f * H(x, y, 3)) * (1.15f - (y - 54) / 60.0f), Lim(64 + g - y), 0.05f); }
        int n = o == ERBA ? 1500 : 700;
        for (int i = 0; i < n; i++) {
            float x = H(i, 1, 7) * L, sotto = H(i, 2, 7) < 0.45f ? 1.0f : 0.0f, h = (o == ERBA ? 14 + 40 * H(i, 3, 7) * H(i, 8, 7) : 8 + 12 * H(i, 3, 7)), pi = (H(i, 4, 7) - 0.5f) * 1.5f, l = 0.5f + 0.5f * (i / (float)n) * (0.7f + 0.3f * H(i, 5, 7)), gi = 0.25f * (H(i, 6, 7) - 0.4f);
            float y0 = sotto > 0 ? 60 + 12 * H(i, 9, 7) : 66; int pas = (int)h * 2; for (int k = 0; k < pas; k++) { float t = k / (float)pas, w = 2.3f * (1 - t) + 0.3f; float xx = x + pi * h * t * t, yy = sotto > 0 ? y0 + h * 0.6f * t : y0 - h * t; for (int q = -3; q <= 3; q++) { int px = (int)std::floor(xx) + q; float al = Lim(w - std::fabs(px + 0.5f - xx) + 0.5f); Metti(px, (int)yy, l * (sotto > 0 ? 0.8f - 0.3f * t : 0.62f + 0.42f * t) * (q < 0 ? 1.1f : 0.86f), al, gi); } }
        }
    } else {
        bool neve = o == NEVE;
        for (int x = 0; x < L; x++) {
            float u = x / (float)L, su = 64 - (neve ? 16 : 7) * Fb(u, 0, 10, 1, 13, 3), giu = 64 + (neve ? 8 + 34 * std::pow(Fb(u, 0, 34, 1, 14, 3), 2.0f) * 1.6f : 6 + 16 * Fb(u, 0, 24, 1, 15, 4));
            for (int y = (int)su - 1; y <= (int)giu + 1; y++) { float t = (y - su) / (giu - su); float al = std::min(Lim(y - su + 1), Lim(giu - y + 1)); float l = neve ? 1.05f - 0.34f * std::pow(t, 1.6f) : (0.98f - 0.42f * t) * (0.9f + 0.2f * H(x, y, 16)); Metti(x, y, l, al, neve ? -0.05f * t : 0.02f); }
        }
    }
    Image im{ c.data(), L, A, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    gO[o] = LoadTextureFromImage(im); SetTextureFilter(gO[o], TEXTURE_FILTER_BILINEAR); SetTextureWrap(gO[o], TEXTURE_WRAP_REPEAT);
}
unsigned char C8(float v) { return (unsigned char)Lim(v, 0, 255); }
Color Per(Color c, float k) { k = std::min(k, 255.0f / std::max(1, (int)std::max(c.r, std::max(c.g, c.b)))); return { C8(c.r * k), C8(c.g * k), C8(c.b * k), c.a }; }
void V(Vector2 p, float u, float v, Color c) { rlColor4ub(c.r, c.g, c.b, c.a); rlTexCoord2f(u, v); rlVertex2f(p.x, p.y); }
// quattro angoli in senso antiorario: alto-sinistra, basso-sinistra, basso-destra, alto-destra
void Quad(const Texture2D& t, Vector2 a, Vector2 b, Vector2 c, Vector2 d, Vector2 ua, Vector2 ub, Vector2 uc, Vector2 ud, Color ca, Color cb, Color cc, Color cd) {
    rlSetTexture(t.id); rlBegin(RL_QUADS); rlNormal3f(0, 0, 1); V(a, ua.x, ua.y, ca); V(b, ub.x, ub.y, cb); V(c, uc.x, uc.y, cc); V(d, ud.x, ud.y, cd); rlEnd(); rlSetTexture(0);
}
void Pieno(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color ca, Color cb, Color cc, Color cd) {
    Texture2D t{}; t.id = rlGetTextureIdDefault(); Vector2 m{ 0.5f, 0.5f }; Quad(t, a, b, c, d, m, m, m, m, ca, cb, cc, cd);
}
}  // namespace

const Texture2D& Di(int t) { t = t < 0 ? 0 : t >= TIPI ? TIPI - 1 : t; if (!gFatti[t]) Crea(t); return gT[t]; }

const Color* Punti(int t) { Di(t); return gPunti[t < 0 ? 0 : t >= TIPI ? TIPI - 1 : t].data(); }

void Lastra(int tipo, Rectangle r, Color tinta, Vector2 m, float scala, float s, float fondo) {
    if (r.width <= 0 || r.height <= 0) return;
    // solo la parte che si vede
    float x0 = std::max(r.x, -8.0f), x1 = std::min(r.x + r.width, 1928.0f), y0 = std::max(r.y, -8.0f), y1 = std::min(r.y + r.height, 1088.0f); if (x0 >= x1 || y0 >= y1) return;
    const Texture2D& t = Di(tipo); float k = 1.0f / (N * scala); Color c = Per(tinta, 1.24f), g = Per(c, 1 - fondo);
    auto U = [&](float x, float y) { return Vector2{ (x + m.x) * k, (y + m.y) * k }; };
    Quad(t, { x0, y0 }, { x0, y1 }, { x1, y1 }, { x1, y0 }, U(x0, y0), U(x0, y1), U(x1, y1), U(x1, y0), c, g, g, c);
    if (s <= 0) return;
    float a = r.x, b = r.x + r.width, u = r.y, v = r.y + r.height; s = std::min(s, std::min(r.width, r.height) * 0.4f);
    Color lu{ 255, 255, 255, 120 }, l0{ 255, 255, 255, 0 }, bu{ 0, 0, 0, 150 }, b0{ 0, 0, 0, 0 };
    Pieno({ a, u }, { a + s, u + s * 1.6f }, { b - s, u + s * 1.6f }, { b, u }, lu, l0, l0, lu);
    Pieno({ a, u }, { a, v }, { a + s, v - s }, { a + s, u + s }, Color{ 255, 255, 255, 70 }, Color{ 255, 255, 255, 40 }, l0, l0);
    Pieno({ b - s, u + s }, { b - s, v - s }, { b, v }, { b, u }, b0, b0, bu, Color{ 0, 0, 0, 90 });
    Pieno({ a + s, v - s * 1.8f }, { a, v }, { b, v }, { b - s, v - s * 1.8f }, b0, bu, bu, b0);
}
void Striscia(int tipo, Vector2 a, Vector2 b, float h, Color tinta, float scala, float in) {
    const Texture2D& t = Di(tipo); float k = 1.0f / (N * scala), L = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)); Color c = Per(tinta, 1.24f), g = Per(tinta, 0.95f);
    Quad(t, a, { a.x, a.y + h }, { b.x, b.y + h }, b, { in * k, 0 }, { in * k, h * k }, { (in + L) * k, h * k }, { (in + L) * k, 0 }, c, g, g, c);
    Color lu{ 255, 255, 255, 130 }, l0{ 255, 255, 255, 0 }, bu{ 0, 0, 0, 140 }, b0{ 0, 0, 0, 0 }; float s = std::min(7.0f, h * 0.35f);
    Pieno(a, { a.x, a.y + s }, { b.x, b.y + s }, b, lu, l0, l0, lu); Pieno({ a.x, a.y + h - s }, { a.x, a.y + h }, { b.x, b.y + h }, { b.x, b.y + h - s }, b0, bu, bu, b0);
}
void Asta(Vector2 a, Vector2 b, float sp, Color c) {
    float dx = b.x - a.x, dy = b.y - a.y, l = std::sqrt(dx * dx + dy * dy); if (l < 0.01f) return; float nx = -dy / l, ny = dx / l; if (nx * 0.5f + ny * 0.85f > 0) { nx = -nx; ny = -ny; }   // n guarda la luce (in alto a sinistra)
    float r = sp * 0.5f; auto P2 = [&](Vector2 p, float k) { return Vector2{ p.x + nx * r * k, p.y + ny * r * k }; };
    const float K[5] = { 1, 0.45f, -0.1f, -0.6f, -1 }, L[5] = { 0.80f, 1.40f, 1.0f, 0.60f, 0.36f };
    for (int i = 0; i < 4; i++) { Color u = Per(c, L[i]), v = Per(c, L[i + 1]); Vector2 A = P2(a, K[i]), B = P2(a, K[i + 1]), C = P2(b, K[i + 1]), D = P2(b, K[i]);
        // il verso dei vertici dipende dalla direzione: si disegnano entrambi i lati
        float ar = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x); if (ar < 0) Pieno(A, B, C, D, u, v, v, u); else Pieno(D, C, B, A, u, v, v, u); }
}
void Scala(float x, float su, float giu, float w, Color c) {
    float sp = std::max(5.0f, w * 0.17f);
    for (float y = giu - 12; y > su + 4; y -= 22) Asta({ x - w * 0.5f + sp * 0.5f, y }, { x + w * 0.5f - sp * 0.5f, y }, sp * 0.8f, Per(c, 0.86f));
    Asta({ x - w * 0.5f, giu }, { x - w * 0.5f, su }, sp, c); Asta({ x + w * 0.5f, giu }, { x + w * 0.5f, su }, sp, c);
}
void Ciglio(int o, float x0, float x1, float y, float mx, Color tinta, float alto) {
    if (o < 0 || o >= ORLI) return;
    if (!gOrliFatti[o]) CreaOrlo(o);
    x0 = std::max(x0, -8.0f); x1 = std::min(x1, 1928.0f); if (x0 >= x1) return; float k = 1.0f / (alto * 16); Color c = Per(tinta, 1.3f);
    Quad(gO[o], { x0, y - alto }, { x0, y + alto }, { x1, y + alto }, { x1, y - alto }, { (x0 + mx) * k, 0 }, { (x0 + mx) * k, 1 }, { (x1 + mx) * k, 1 }, { (x1 + mx) * k, 0 }, c, c, c, c);
}
void Ombra(Rectangle r, float f, float s) {
    Color o{ 0, 0, 0, (unsigned char)(255 * Lim(f)) }, z{ 0, 0, 0, 0 }; float a = r.x, b = r.x + r.width, u = r.y, v = r.y + r.height;
    Pieno({ a, u }, { a, v }, { b, v }, { b, u }, o, o, o, o); Pieno({ a, v }, { a, v + s }, { b, v + s }, { b, v }, o, z, z, o); Pieno({ a - s, u }, { a - s, v }, { a, v }, { a, u }, z, z, o, o); Pieno({ b, u }, { b, v }, { b + s, v }, { b + s, u }, o, o, z, z);
    Pieno({ a - s, v }, { a - s, v + s }, { a, v + s }, { a, v }, z, z, z, o); Pieno({ b, v }, { b, v + s }, { b + s, v + s }, { b + s, v }, o, z, z, z);
}
void Acqua(float x0, float x1, float y, float fondo, float tempo, float mondoX, Color t) {
    auto onda = [&](float x, int k) { float m = x + mondoX * (1 - 0.25f * k); return std::sin(m * 0.011f + tempo * (1.1f + 0.3f * k) + k * 2) * 4.5f + std::sin(m * 0.027f - tempo * 1.7f + k) * 2.2f; };
    auto C = [&](float l, int a) { return Color{ (unsigned char)std::min(255.0f, t.r * l), (unsigned char)std::min(255.0f, t.g * l), (unsigned char)std::min(255.0f, t.b * l), (unsigned char)a }; };
    const float passo = 16;
    for (int k = 2; k >= 0; k--) {                      // tre veli d'acqua, dal piu' lontano al piu' vicino
        float yk = y - 9.0f * k + 6; Color su = C(1.55f - 0.22f * (2 - k), 150 + 30 * (2 - k)), giu = C(0.42f, 245);
        rlSetTexture(0); rlBegin(RL_TRIANGLES);
        for (float x = x0; x < x1; x += passo) {
            float a = yk + onda(x, k), b = yk + onda(x + passo, k);
            rlColor4ub(su.r, su.g, su.b, su.a); rlVertex2f(x, a); rlColor4ub(giu.r, giu.g, giu.b, giu.a); rlVertex2f(x, fondo); rlVertex2f(x + passo, fondo);
            rlColor4ub(su.r, su.g, su.b, su.a); rlVertex2f(x, a); rlColor4ub(giu.r, giu.g, giu.b, giu.a); rlVertex2f(x + passo, fondo); rlColor4ub(su.r, su.g, su.b, su.a); rlVertex2f(x + passo, b);
        }
        rlEnd();
        for (float x = x0; x < x1; x += passo) { float r = 0.5f + 0.5f * std::sin((x + mondoX) * 0.021f + tempo * 1.3f + k * 1.9f); DrawLineEx({ x, yk + onda(x, k) }, { x + passo + 1, yk + onda(x + passo, k) }, 1.5f + 1.5f * r, Color{ 226, 244, 255, (unsigned char)(60 + 130 * r * r) }); }
    }
    float primo = std::floor((x0 + mondoX) / 74.0f);
    for (int i = 0; i * 74.0f < x1 - x0 + 74; i++) {    // luccichii che scorrono
        float q = primo + i, h = std::sin(q * 12.9898f) * 43758.547f; h -= std::floor(h);
        float x = q * 74 - mondoX + h * 50 + std::sin(tempo * 0.7f + q) * 12, yy = y + 14 + h * std::max(4.0f, fondo - y - 20), a = std::sin(tempo * (1.4f + h) + q * 2.3f);
        if (a > 0 && yy < fondo - 3) DrawEllipse((int)x, (int)yy, 10 + 22 * a, 1.6f, Color{ 214, 240, 255, (unsigned char)(130 * a) });
    }
}
void Bandiera(float x, float y, float alta, Color s, float tempo) {
    Asta({ x, y }, { x, y - alta }, 9, Color{ 150, 112, 70, 255 }); DrawCircleGradient((int)x, (int)(y - alta - 4), 9, Color{ 255, 226, 130, 255 }, Color{ 160, 104, 20, 255 });
    const int N = 22; const float L = alta * 0.52f, H = alta * 0.32f;
    rlSetTexture(0); rlBegin(RL_TRIANGLES);
    for (int i = 0; i < N; i++) {
        float u0 = i / (float)N, u1 = (i + 1) / (float)N; auto onda = [&](float u) { return std::sin(u * 7.5f - tempo * 5.5f) * 11 * u + u * u * 14; }; auto lu = [&](float u) { return 0.82f + 0.36f * std::cos(u * 7.5f - tempo * 5.5f) * std::min(1.0f, u * 2.5f); };
        float ya = y - alta + 8 + onda(u0), yb = y - alta + 8 + onda(u1), xa = x + 4 + L * u0, xb = x + 4 + L * u1;
        auto V = [&](float l, float px, float py) { rlColor4ub((unsigned char)std::min(255.0f, s.r * l + 14 * l), (unsigned char)std::min(255.0f, s.g * l + 14 * l), (unsigned char)std::min(255.0f, s.b * l + 14 * l), 255); rlVertex2f(px, py); };
        float a = lu(u0), b = lu(u1); V(a, xa, ya); V(a * 0.86f, xa, ya + H); V(b * 0.86f, xb, yb + H); V(a, xa, ya); V(b * 0.86f, xb, yb + H); V(b, xb, yb);
    }
    rlEnd();
}
void Traliccio(Vector2 a, Vector2 b, float h, Color c, float passo) {
    float L = b.x - a.x; int n = std::max(1, (int)(L / passo)); auto Y = [&](float x) { return a.y + (b.y - a.y) * (x - a.x) / std::max(1.0f, L); };
    Color sc = Per(c, 0.72f); float al = h * 0.26f;
    Pieno({ a.x, a.y + 4 }, { a.x, a.y + h }, { b.x, b.y + h }, { b.x, b.y + 4 }, Color{ 0, 0, 0, 90 }, Color{ 0, 0, 0, 60 }, Color{ 0, 0, 0, 60 }, Color{ 0, 0, 0, 90 });
    for (int i = 0; i < n; i++) { float x = a.x + L * i / n, m = x + L / n * 0.5f, z = x + L / n; Asta({ x, Y(x) + h - 4 }, { m, Y(m) + 4 }, h * 0.17f, sc); Asta({ m, Y(m) + 4 }, { z, Y(z) + h - 4 }, h * 0.17f, sc); }
    Striscia(METALLO, a, b, al, c, 0.5f, a.x); Striscia(METALLO, { a.x, a.y + h - al }, { b.x, b.y + h - al }, al, Per(c, 0.86f), 0.5f, a.x + 90);
    for (int i = 0; i <= n; i++) { float x = std::min(b.x - 6, std::max(a.x + 6, a.x + L * i / n)); for (int k = 0; k < 2; k++) { float y = Y(x) + (k ? h - al * 0.5f : al * 0.5f); DrawCircleV({ x, y + 1 }, 3, Color{ 0, 0, 0, 120 }); DrawCircleV({ x, y }, 2.4f, Per(c, 1.35f)); } }
}
void Chiudi() {
    for (int i = 0; i < TIPI; i++) { if (gT[i].id) UnloadTexture(gT[i]); gT[i] = Texture2D{}; gFatti[i] = false; }
    for (int i = 0; i < ORLI; i++) { if (gO[i].id) UnloadTexture(gO[i]); gO[i] = Texture2D{}; gOrliFatti[i] = false; }
}
}  // namespace materia
