// SCULTURA: modellazione, pelle, scheletro e luce dei personaggi realistici (vedi scultura.h).
#include "scultura.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace scu {

static Vector3 V3(float x, float y, float z) { return Vector3{ x, y, z }; }
static float Lung(Vector3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
static float LimF(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float SMin(float a, float b, float k) {
    if (k <= 0) return std::min(a, b);
    float h = std::max(k - std::fabs(a - b), 0.0f) / k;
    return std::min(a, b) - h * h * k * 0.25f;
}
static void Assi(Vector3 g, Vector3& x, Vector3& y, Vector3& z) {   // colonne della rotazione
    Matrix m = MatrixMultiply(MatrixMultiply(MatrixRotateX(g.x * DEG2RAD), MatrixRotateY(g.y * DEG2RAD)), MatrixRotateZ(g.z * DEG2RAD));
    x = Vector3Transform(V3(1, 0, 0), m); y = Vector3Transform(V3(0, 1, 0), m); z = Vector3Transform(V3(0, 0, 1), m);
}

// ===================== le forme =====================
Pelle& Pelle::Palla(int o, Vector3 c, float r, Color col, float k) { return Uovo(o, c, V3(r, r, r), col, k); }
Pelle& Pelle::Uovo(int o, Vector3 c, Vector3 s, Color col, float k, Vector3 g) {
    Prim p{}; p.osso = o; p.tipo = 0; p.a = c; p.b = s; p.k = k; p.col = col; Assi(g, p.x, p.y, p.z); forme.push_back(p); return *this;
}
Pelle& Pelle::Arto(int o, Vector3 a, Vector3 b, float ra, float rb, Color col, float k) {
    Prim p{}; p.osso = o; p.tipo = 1; p.a = a; p.b = b; p.r1 = ra; p.r2 = rb; p.k = k; p.col = col; forme.push_back(p); return *this;
}
Pelle& Pelle::Cassa(int o, Vector3 c, Vector3 s, float t, Color col, float k, Vector3 g) {
    Prim p{}; p.osso = o; p.tipo = 2; p.a = c; p.b = s; p.r1 = t; p.k = k; p.col = col; Assi(g, p.x, p.y, p.z); forme.push_back(p); return *this;
}
Pelle& Pelle::Cilindro(int o, Vector3 c, float giu, float su, float m, float t, Color col, float k, Vector3 g) {
    float r = std::max(giu, su); Prim p{}; p.osso = o; p.tipo = 3; p.a = c; p.b = V3(r, m, r); p.r1 = t; p.r2 = (su - giu) / 2; p.k = k; p.col = col; Assi(g, p.x, p.y, p.z); forme.push_back(p); return *this;
}
Pelle& Pelle::Togli(Vector3 c, Vector3 s, float k, Vector3 g) {
    Prim p{}; p.osso = -1; p.tipo = 0; p.a = c; p.b = s; p.k = k; p.togli = true; Assi(g, p.x, p.y, p.z); forme.push_back(p); return *this;
}
static float DistPrim(const Pelle::Prim& f, Vector3 p) {
    if (f.tipo == 1) {   // cono tondo (approssimato: raggio che cambia lungo l'asse)
        Vector3 ab = Vector3Subtract(f.b, f.a), ap = Vector3Subtract(p, f.a);
        float t = LimF(Vector3DotProduct(ap, ab) / std::max(1e-9f, Vector3DotProduct(ab, ab)), 0, 1);
        return Lung(Vector3Subtract(ap, Vector3Scale(ab, t))) - (f.r1 + (f.r2 - f.r1) * t);
    }
    Vector3 d = Vector3Subtract(p, f.a), q = V3(Vector3DotProduct(d, f.x), Vector3DotProduct(d, f.y), Vector3DotProduct(d, f.z));
    if (f.tipo == 0) {
        Vector3 u = V3(q.x / f.b.x, q.y / f.b.y, q.z / f.b.z), w = V3(u.x / f.b.x, u.y / f.b.y, u.z / f.b.z);
        float k0 = Lung(u), k1 = Lung(w);
        if (k1 < 1e-6f) return -std::min(f.b.x, std::min(f.b.y, f.b.z));
        return k0 * (k0 - 1) / k1;
    }
    if (f.tipo == 3) {
        float r = f.b.x - std::fabs(f.r2) + f.r2 * LimF(q.y / f.b.y, -1, 1), dx = std::hypot(q.x, q.z) - r + f.r1, dy = std::fabs(q.y) - f.b.y + f.r1;
        return std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - f.r1;
    }
    Vector3 e = V3(std::fabs(q.x) - f.b.x + f.r1, std::fabs(q.y) - f.b.y + f.r1, std::fabs(q.z) - f.b.z + f.r1);
    Vector3 m = V3(std::max(e.x, 0.0f), std::max(e.y, 0.0f), std::max(e.z, 0.0f));
    return Lung(m) + std::min(std::max(e.x, std::max(e.y, e.z)), 0.0f) - f.r1;
}
float Pelle::Distanza(Vector3 p) const {
    float d = 1e6f;
    for (auto& f : forme) {
        float q = DistPrim(f, p);
        if (f.togli) d = -SMin(-d, q, f.k);
        else d = SMin(d, q, f.k);
    }
    return d;
}
Vector3 Pelle::Normale(Vector3 p) const {
    float e = passo * 0.35f;
    Vector3 n = V3(Distanza(V3(p.x + e, p.y, p.z)) - Distanza(V3(p.x - e, p.y, p.z)), Distanza(V3(p.x, p.y + e, p.z)) - Distanza(V3(p.x, p.y - e, p.z)),
                   Distanza(V3(p.x, p.y, p.z + e)) - Distanza(V3(p.x, p.y, p.z - e)));
    return Vector3Normalize(n);
}
void Pelle::Pesi(Vector3 p, int o[3], float w[3]) const {
    float som[MAX_OSSA] = { 0 };
    float dm = 1e6f;
    for (auto& f : forme) if (!f.togli) dm = std::min(dm, DistPrim(f, p));
    for (auto& f : forme) {
        if (f.togli) continue;
        float s = std::max(0.018f, f.k * 0.55f), d = (DistPrim(f, p) - dm) / s;
        som[f.osso] = std::max(som[f.osso], std::exp(-d * d));
    }
    for (int i = 0; i < 3; i++) {
        int b = 0; for (int k = 1; k < MAX_OSSA; k++) if (som[k] > som[b]) b = k;
        o[i] = b; w[i] = som[b]; som[b] = -1;
        if (w[i] <= 0) { w[i] = 0; o[i] = o[0]; }
    }
    float t = w[0] + w[1] + w[2]; for (int i = 0; i < 3; i++) w[i] /= std::max(1e-6f, t);
}
Color Pelle::Colore(Vector3 p) const {
    float r = 0, g = 0, b = 0, t = 0, dm = 1e6f;
    for (auto& f : forme) if (!f.togli) dm = std::min(dm, DistPrim(f, p));
    for (auto& f : forme) {
        if (f.togli) continue;
        float w = std::exp(-(DistPrim(f, p) - dm) / std::max(0.01f, f.k * 0.3f));
        r += f.col.r * w; g += f.col.g * w; b += f.col.b * w; t += w;
    }
    return Color{ (unsigned char)(r / t), (unsigned char)(g / t), (unsigned char)(b / t), 255 };
}
int Pelle::Vertice(Dati& d, Vector3 p, Vector3 n, Color c, const int o[3], const float w[3]) const {
    d.v.insert(d.v.end(), { p.x, p.y, p.z }); d.n.insert(d.n.end(), { n.x, n.y, n.z });
    d.c.insert(d.c.end(), { c.r, c.g, c.b, c.a });
    d.t.insert(d.t.end(), { (float)o[0], (float)o[1], (float)o[2], w[2] }); d.w.insert(d.w.end(), { w[0], w[1] });
    return (int)d.v.size() / 3 - 1;
}
template <class T> static T* Copia(const std::vector<T>& v) { T* p = (T*)MemAlloc((unsigned)(v.size() * sizeof(T))); std::memcpy(p, v.data(), v.size() * sizeof(T)); return p; }
void Pelle::Carica(Dati& d) {
    if (d.i.empty()) return;
    Mesh m{};
    m.vertexCount = (int)d.v.size() / 3; m.triangleCount = (int)d.i.size() / 3;
    m.vertices = Copia(d.v); m.normals = Copia(d.n); m.colors = Copia(d.c); m.tangents = Copia(d.t); m.texcoords = Copia(d.w); m.indices = Copia(d.i);
    triangoli += m.triangleCount;
    mesh.push_back(m);
    d = Dati{};
}
void Pelle::Libera() { for (auto& m : mesh) UnloadMesh(m); mesh.clear(); triangoli = 0; }

static float H(unsigned& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s % 1000003u) / 1000003.0f; }

void Pelle::Invia() { for (auto& m : mesh) if (m.vaoId == 0 && !m.vboId) UploadMesh(&m, false); }
void Pelle::Calcola() {
    Libera();
    Dati d;
    // ---- la pelle delle forme: surface nets ----
    if (!forme.empty()) {
        Vector3 lo = V3(1e6f, 1e6f, 1e6f), hi = V3(-1e6f, -1e6f, -1e6f);
        auto Allarga = [&](Vector3 c, float r) {
            lo = V3(std::min(lo.x, c.x - r), std::min(lo.y, c.y - r), std::min(lo.z, c.z - r)); hi = V3(std::max(hi.x, c.x + r), std::max(hi.y, c.y + r), std::max(hi.z, c.z + r));
        };
        for (auto& f : forme) {
            if (f.togli) continue;
            if (f.tipo == 1) { Allarga(f.a, f.r1 + f.k * 0.3f); Allarga(f.b, f.r2 + f.k * 0.3f); }
            else if (f.tipo == 0) {
                Vector3 e = V3(std::fabs(f.x.x) * f.b.x + std::fabs(f.y.x) * f.b.y + std::fabs(f.z.x) * f.b.z, std::fabs(f.x.y) * f.b.x + std::fabs(f.y.y) * f.b.y + std::fabs(f.z.y) * f.b.z,
                               std::fabs(f.x.z) * f.b.x + std::fabs(f.y.z) * f.b.y + std::fabs(f.z.z) * f.b.z);
                Allarga(Vector3Add(f.a, e), f.k * 0.3f); Allarga(Vector3Subtract(f.a, e), f.k * 0.3f);
            } else Allarga(f.a, Lung(f.b));
        }
        float h = passo;
        for (int giro = 0; giro < 6; giro++, h *= 1.25f) {
            Vector3 o = V3(lo.x - h * 2, lo.y - h * 2, lo.z - h * 2);
            int nx = (int)((hi.x - lo.x) / h) + 5, ny = (int)((hi.y - lo.y) / h) + 5, nz = (int)((hi.z - lo.z) / h) + 5;
            if ((double)nx * ny * nz > 6e6) continue;
            std::vector<float> g((size_t)nx * ny * nz, 1.0f);
            auto I = [&](int x, int y, int z) { return ((size_t)z * ny + y) * nx + x; };
            // prima una griglia grossa, poi solo vicino alla superficie
            const int S = 4;
            for (int z = 0; z < nz; z += S) for (int y = 0; y < ny; y += S) for (int x = 0; x < nx; x += S) {
                float c = Distanza(V3(o.x + (x + S * 0.5f) * h, o.y + (y + S * 0.5f) * h, o.z + (z + S * 0.5f) * h));
                bool lontano = std::fabs(c) > h * S * 1.6f;
                for (int k = z; k < std::min(nz, z + S); k++) for (int j = y; j < std::min(ny, y + S); j++) for (int i = x; i < std::min(nx, x + S); i++)
                    g[I(i, j, k)] = lontano ? c : Distanza(V3(o.x + i * h, o.y + j * h, o.z + k * h));
            }
            std::vector<int> cella((size_t)nx * ny * nz, -1);
            std::vector<Vector3> pv;
            for (int z = 0; z < nz - 1; z++) for (int y = 0; y < ny - 1; y++) for (int x = 0; x < nx - 1; x++) {
                float q[8]; int neg = 0;
                for (int k = 0; k < 8; k++) { q[k] = g[I(x + (k & 1), y + (k >> 1 & 1), z + (k >> 2 & 1))]; neg += q[k] < 0; }
                if (neg == 0 || neg == 8) continue;
                Vector3 s = V3(0, 0, 0); int n = 0;
                static const int E[12][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
                for (auto& e : E) {
                    float a = q[e[0]], b = q[e[1]];
                    if ((a < 0) == (b < 0)) continue;
                    float t = a / (a - b);
                    s.x += (e[0] & 1) + t * ((e[1] & 1) - (e[0] & 1)); s.y += (e[0] >> 1 & 1) + t * ((e[1] >> 1 & 1) - (e[0] >> 1 & 1)); s.z += (e[0] >> 2 & 1) + t * ((e[1] >> 2 & 1) - (e[0] >> 2 & 1)); n++;
                }
                Vector3 p = V3(o.x + (x + s.x / n) * h, o.y + (y + s.y / n) * h, o.z + (z + s.z / n) * h);
                cella[I(x, y, z)] = (int)pv.size(); pv.push_back(p);
            }
            if (pv.size() > 64000) continue;
            for (auto& p : pv) {
                Vector3 n = Normale(p);
                p = Vector3Subtract(p, Vector3Scale(n, LimF(Distanza(p), -h, h) * 0.8f));
                n = Normale(p);
                float ao = 1;
                for (int k = 1; k <= 4; k++) { float r = 0.045f * k * k * 0.6f + 0.02f; ao -= std::max(0.0f, r - Distanza(Vector3Add(p, Vector3Scale(n, r)))) * (1.5f / k); }
                Color c = Colore(p);
                if (dipingi) c = dipingi(p, n, c);
                c.a = (unsigned char)(LimF(ao, 0.18f, 1) * 255);
                int os[3]; float w[3]; Pesi(p, os, w);
                Vertice(d, p, n, c, os, w);
            }
            auto Quad = [&](int a, int b, int c, int e, bool gira) {
                if (a < 0 || b < 0 || c < 0 || e < 0) return;
                if (gira) std::swap(b, e);
                for (int k : { a, b, c, a, c, e }) d.i.push_back((unsigned short)k);
            };
            for (int z = 1; z < nz - 1; z++) for (int y = 1; y < ny - 1; y++) for (int x = 1; x < nx - 1; x++) {
                bool s = g[I(x, y, z)] < 0;
                if (s != (g[I(x + 1, y, z)] < 0)) Quad(cella[I(x, y - 1, z - 1)], cella[I(x, y, z - 1)], cella[I(x, y, z)], cella[I(x, y - 1, z)], !s);
                if (s != (g[I(x, y + 1, z)] < 0)) Quad(cella[I(x - 1, y, z - 1)], cella[I(x - 1, y, z)], cella[I(x, y, z)], cella[I(x, y, z - 1)], !s);
                if (s != (g[I(x, y, z + 1)] < 0)) Quad(cella[I(x - 1, y - 1, z)], cella[I(x, y - 1, z)], cella[I(x, y, z)], cella[I(x - 1, y, z)], !s);
            }
            break;
        }
    }
    Dati base = d;
    if (conForme) Carica(d); else d = Dati{};
    // ---- aculei, peli, ciuffi ----
    unsigned seme = 12345;
    if (!aculei.empty() && !base.i.empty()) {
        std::vector<float> area; float tot = 0;
        auto P = [&](int k) { return V3(base.v[k * 3], base.v[k * 3 + 1], base.v[k * 3 + 2]); };
        auto N = [&](int k) { return V3(base.n[k * 3], base.n[k * 3 + 1], base.n[k * 3 + 2]); };
        for (size_t t = 0; t + 2 < base.i.size(); t += 3) {
            Vector3 a = P(base.i[t]), b = P(base.i[t + 1]), c = P(base.i[t + 2]);
            tot += Lung(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a))) * 0.5f; area.push_back(tot);
        }
        for (auto& ac : aculei) {
            for (int q = 0; q < ac.quanti; q++) {
                float x = H(seme) * tot;
                size_t t = std::lower_bound(area.begin(), area.end(), x) - area.begin(); if (t >= area.size()) t = area.size() - 1;
                float u = H(seme), v = H(seme); if (u + v > 1) { u = 1 - u; v = 1 - v; }
                int i0 = base.i[t * 3], i1 = base.i[t * 3 + 1], i2 = base.i[t * 3 + 2];
                Vector3 p = Vector3Add(Vector3Scale(P(i0), 1 - u - v), Vector3Add(Vector3Scale(P(i1), u), Vector3Scale(P(i2), v)));
                Vector3 n = Vector3Normalize(Vector3Add(Vector3Scale(N(i0), 1 - u - v), Vector3Add(Vector3Scale(N(i1), u), Vector3Scale(N(i2), v))));
                float f = ac.dove ? ac.dove(p, n) : 1; if (f <= 0.02f || H(seme) > f + 0.35f) continue;
                float L = ac.lungo * (0.65f + 0.6f * H(seme)) * (0.4f + 0.6f * f), R = ac.raggio * (0.8f + 0.4f * H(seme));
                Vector3 caos = V3(H(seme) - 0.5f, H(seme) - 0.5f, H(seme) - 0.5f);
                Vector3 d1 = Vector3Normalize(Vector3Add(Vector3Add(n, Vector3Scale(ac.verso, ac.piega)), Vector3Scale(caos, 0.45f)));
                Vector3 d2 = Vector3Normalize(Vector3Add(Vector3Add(d1, Vector3Scale(ac.verso, ac.piega * 0.8f)), V3(0, -0.12f * ac.piega, 0)));
                Vector3 s1 = Vector3Normalize(Vector3CrossProduct(d1, std::fabs(d1.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), s2 = Vector3CrossProduct(d1, s1);
                int os[3]; float w[3]; Pesi(p, os, w);
                if (d.v.size() / 3 > 65000) Carica(d);
                Vector3 b0 = Vector3Subtract(p, Vector3Scale(n, R)), m = Vector3Add(p, Vector3Scale(d1, L * 0.55f)), e = Vector3Add(m, Vector3Scale(d2, L * 0.45f));
                Color rad = ac.radice, pun = ac.punta;
                if (!rad.a) { Color q0 = dipingi ? dipingi(p, n, Colore(p)) : Colore(p); auto T = [&](float z) { return Color{ (unsigned char)LimF(q0.r * z, 0, 255), (unsigned char)LimF(q0.g * z, 0, 255), (unsigned char)LimF(q0.b * z, 0, 255), 255 }; }; rad = T(0.62f); pun = T(1.16f); }   // il pelo ha il colore della pelle sotto
                auto Cm = [&](float k, unsigned char ao) { float j = 0.85f + 0.3f * (q * 37 % 100) / 100.0f; auto M = [&](int a, int b) { return (unsigned char)LimF((a + (b - a) * k) * j, 0, 255); };
                    return Color{ M(rad.r, pun.r), M(rad.g, pun.g), M(rad.b, pun.b), ao }; };
                int id[7];
                for (int k = 0; k < 6; k++) {
                    float an = (k % 3) * 2.0944f; Vector3 r = Vector3Add(Vector3Scale(s1, std::cos(an)), Vector3Scale(s2, std::sin(an)));
                    Vector3 c = k < 3 ? b0 : m; float rr = k < 3 ? R : R * 0.62f;
                    id[k] = Vertice(d, Vector3Add(c, Vector3Scale(r, rr)), Vector3Normalize(Vector3Add(Vector3Scale(r, 0.7f), Vector3Scale(n, 0.5f))), Cm(k < 3 ? 0.0f : 0.5f, k < 3 ? 90 : 210), os, w);
                }
                id[6] = Vertice(d, e, Vector3Normalize(Vector3Add(d2, n)), Cm(1, 255), os, w);
                for (int k = 0; k < 3; k++) {
                    int a = id[k], b = id[(k + 1) % 3], c2 = id[3 + k], d3 = id[3 + (k + 1) % 3];
                    for (int j : { a, b, d3, a, d3, c2, c2, d3, id[6] }) d.i.push_back((unsigned short)j);
                }
            }
        }
    }
    // ---- membrane ----
    for (auto& v : vele) {
        const int NS = 8, NT = 5;
        for (size_t f = 0; f + 1 < v.dita.size(); f++) {
            auto& A = v.dita[f]; auto& B = v.dita[f + 1]; auto& OA = v.ossa[f]; auto& OB = v.ossa[f + 1];
            int seg = (int)std::min(A.size(), B.size()) - 1, righe = seg * NT;
            std::vector<Vector3> gp((size_t)(righe + 1) * (NS + 1));
            auto Pt = [&](std::vector<Vector3>& Q, float t) { int k = std::min(seg - 1, (int)t); return Vector3Lerp(Q[k], Q[k + 1], t - k); };
            for (int r = 0; r <= righe; r++) for (int s = 0; s <= NS; s++) {
                float t = (float)r / NT, u = (float)s / NS, arco = std::sin(u * PI);
                t *= 1 - v.incavo * arco * (t / seg);
                Vector3 p = Vector3Lerp(Pt(A, t), Pt(B, t), u);
                p.z += 0.03f * arco * (t / seg);
                gp[(size_t)r * (NS + 1) + s] = p;
            }
            std::vector<int> id;
            for (int r = 0; r <= righe; r++) for (int s = 0; s <= NS; s++) {
                auto G = [&](int a, int b) { a = std::max(0, std::min(righe, a)); b = std::max(0, std::min(NS, b)); return gp[(size_t)a * (NS + 1) + b]; };
                Vector3 n = Vector3CrossProduct(Vector3Subtract(G(r + 1, s), G(r - 1, s)), Vector3Subtract(G(r, s + 1), G(r, s - 1)));
                n = Lung(n) > 1e-9f ? Vector3Normalize(n) : V3(0, 0, 1);
                float u = (float)s / NS, t = (float)r / NT; int k = std::min(seg, (int)(t + 0.5f));
                int os[3] = { OA[k], OB[k], OA[k] }; float w[3] = { 1 - u, u, 0 };
                float vena = std::pow(std::fabs(u * 2 - 1), 3.0f); float gr = 0.5f + 0.5f * std::fabs(std::sin(r * 1.7f + s * 0.9f));
                Color c{ (unsigned char)(v.col.r + (v.vena.r - v.col.r) * vena * gr), (unsigned char)(v.col.g + (v.vena.g - v.col.g) * vena * gr), (unsigned char)(v.col.b + (v.vena.b - v.col.b) * vena * gr), 235 };
                id.push_back(Vertice(d, G(r, s), n, c, os, w));
            }
            for (int r = 0; r < righe; r++) for (int s = 0; s < NS; s++) {
                int a = id[(size_t)r * (NS + 1) + s], b = a + 1, c = a + NS + 1, e = c + 1;
                for (int j : { a, b, e, a, e, c }) d.i.push_back((unsigned short)j);
            }
        }
    }
    Carica(d);
}

void Modello::Occhi(int osso, Vector3 c, float r, Color iride, bool fessura) {
    Pelle& p = Nuova(OCCHIO, r * 0.28f, 0.06f);
    p.occhioC = c; p.occhioR = r; p.iride = iride; p.fessura = fessura;
    p.Palla(osso, c, r, WHITE, 0.001f); p.Palla(osso, V3(c.x, c.y, -c.z), r, WHITE, 0.001f);
}

// ===================== scheletro =====================
void Modello::Matrici(const Posa& p, std::vector<Matrix>& W) const {
    W.resize(ossa.size());
    for (size_t i = 0; i < ossa.size(); i++) {
        const Osso& o = ossa[i];
        Vector3 rel = o.padre >= 0 ? Vector3Subtract(o.pos, ossa[o.padre].pos) : o.pos;
        Vector3 r = i < p.rot.size() ? p.rot[i] : V3(0, 0, 0), s = i < p.sposta.size() ? p.sposta[i] : V3(0, 0, 0), k = i < p.scala.size() ? p.scala[i] : V3(1, 1, 1);
        Matrix m = MatrixScale(k.x, k.y, k.z);
        if (r.x != 0) m = MatrixMultiply(m, MatrixRotateX(r.x * DEG2RAD));
        if (r.y != 0) m = MatrixMultiply(m, MatrixRotateY(r.y * DEG2RAD));
        if (r.z != 0) m = MatrixMultiply(m, MatrixRotateZ(r.z * DEG2RAD));
        m = MatrixMultiply(m, MatrixTranslate(rel.x + s.x, rel.y + s.y, rel.z + s.z));
        W[i] = o.padre >= 0 ? MatrixMultiply(m, W[o.padre]) : m;
    }
}
Vector3 Modello::PuntoOsso(const std::vector<Matrix>& m, int o) const { return V3(m[o].m12, m[o].m13, m[o].m14); }

void Gamba(Vector2 A, Vector2 G, Vector2 C, Vector2 M, float verso, float& rc, float& rs) {
    float l1 = std::hypot(G.x - A.x, G.y - A.y), l2 = std::hypot(C.x - G.x, C.y - G.y);
    float dx = M.x - A.x, dy = M.y - A.y, d = LimF(std::hypot(dx, dy), std::fabs(l1 - l2) + 0.001f, (l1 + l2) * 0.999f);
    float base = std::atan2(dy, dx), a = std::acos(LimF((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1));
    float t1 = base + verso * a;
    float gx = A.x + std::cos(t1) * l1, gy = A.y + std::sin(t1) * l1;
    float mx = A.x + std::cos(base) * d, my = A.y + std::sin(base) * d;
    float t2 = std::atan2(my - gy, mx - gx);
    float r1 = std::atan2(G.y - A.y, G.x - A.x), r2 = std::atan2(C.y - G.y, C.x - G.x);
    auto Norma = [](float v) { while (v > PI) v -= 2 * PI; while (v < -PI) v += 2 * PI; return v; };
    float q1 = Norma(t1 - r1);
    rc = q1 * RAD2DEG; rs = Norma(t2 - r2 - q1) * RAD2DEG;
}

// ===================== lo shader =====================
static const char* VS = R"(#version 330
in vec3 vertexPosition; in vec3 vertexNormal; in vec4 vertexColor; in vec4 vertexTangent; in vec2 vertexTexCoord;
uniform mat4 mvp; uniform mat4 matModel; uniform vec4 uOssa[120];
out vec3 vRip; out vec3 vNRip; out vec4 vCol; out vec3 vN; out mat3 vSk; out vec3 vPos;
mat4 Osso(int i){ return transpose(mat4(uOssa[i*3], uOssa[i*3+1], uOssa[i*3+2], vec4(0.0,0.0,0.0,1.0))); }
void main(){
  mat4 s = Osso(int(vertexTangent.x+0.5))*vertexTexCoord.x + Osso(int(vertexTangent.y+0.5))*vertexTexCoord.y + Osso(int(vertexTangent.z+0.5))*vertexTangent.w;
  vec4 p = s*vec4(vertexPosition,1.0);
  mat3 m = mat3(matModel)*mat3(s);
  vRip = vertexPosition; vNRip = vertexNormal; vCol = vertexColor; vSk = m; vN = m*vertexNormal; vPos = p.xyz;
  gl_Position = mvp*vec4(p.xyz,1.0);
}
)";
static const char* FS = R"(#version 330
in vec3 vRip; in vec3 vNRip; in vec4 vCol; in vec3 vN; in mat3 vSk; in vec3 vPos;
out vec4 finalColor;
uniform int uMateria; uniform float uRuvido; uniform float uDett; uniform float uTempo;
uniform vec3 uLuce; uniform vec3 uChiave; uniform vec3 uCielo; uniform vec3 uTerra; uniform vec3 uContro;
uniform vec4 uTinta; uniform float uBagliore;
uniform vec3 uOcC; uniform float uOcR; uniform vec3 uIride; uniform vec4 uSguardo;   // xy sguardo, z pupilla, w fessura
float h2(vec2 p){ p=fract(p*vec2(123.34,456.21)); p+=dot(p,p+45.32); return fract(p.x*p.y); }
float h3(vec3 p){ p=fract(p*vec3(0.1031,0.1137,0.0973)); p+=dot(p,p.yxz+19.19); return fract((p.x+p.y)*p.z); }
float n3(vec3 p){ vec3 i=floor(p), f=fract(p); f=f*f*(3.0-2.0*f);
  return mix(mix(mix(h3(i),h3(i+vec3(1,0,0)),f.x),mix(h3(i+vec3(0,1,0)),h3(i+vec3(1,1,0)),f.x),f.y),
             mix(mix(h3(i+vec3(0,0,1)),h3(i+vec3(1,0,1)),f.x),mix(h3(i+vec3(0,1,1)),h3(i+vec3(1,1,1)),f.x),f.y),f.z); }
float fb(vec3 p){ return n3(p)*0.55+n3(p*2.1+3.1)*0.28+n3(p*4.3+7.7)*0.17; }
// squame: celle a losanga sfalsate, ogni squama e' una piccola cupola appuntita all'indietro; .x altezza .y numero casuale
vec2 squama(vec2 p){
  float best=9.0, id=0.0; vec2 i=floor(p);
  for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ vec2 g=i+vec2(x,y); vec2 c=g+0.5+vec2(mod(g.y,2.0)*0.5-0.25,0.0)+(vec2(h2(g),h2(g+7.0))-0.5)*0.22;
    vec2 d=p-c; float q=length(d*vec2(0.95,1.15))+0.18*abs(d.x); if(q<best){best=q;id=h2(g+3.0);} }
  return vec2(1.0-smoothstep(0.30,0.66,best), id);
}
vec2 pianta(vec3 p, vec3 n, out vec3 U, out vec3 V){
  vec3 a=abs(n);
  if(a.z>=a.x && a.z>=a.y*0.8){ U=vec3(1,0,0); V=vec3(0,1,0); return p.xy; }
  if(a.y>a.x){ U=vec3(1,0,0); V=vec3(0,0,1); return p.xz; }
  U=vec3(0,0,1); V=vec3(0,1,0); return p.zy;
}
void main(){
  vec3 alb = pow(vCol.rgb, vec3(2.2)); float ao=vCol.a; float ruv=uRuvido; float metal=0.0; float sss=0.25; float alfa=1.0; vec3 emis=vec3(0.0);
  vec3 nr = normalize(vNRip); vec3 g = vec3(0.0);
  if(uMateria==0){
    vec3 U,V; float f=46.0/uDett*(vRip.y>0.93&&uMateria==0?1.35:1.0); vec2 q=pianta(vRip,nr,U,V)*f; vec2 s=squama(q);
    float e=0.12; float hx=squama(q+vec2(e,0)).x-s.x, hy=squama(q+vec2(0,e)).x-s.x;
    float forza=0.34;
    g = -(U*hx+V*hy)/e*forza;
    { float gr=fb(vRip*6.0); alb*=mix(0.60,1.08,s.x)*(0.74+0.50*s.y)*(0.62+0.72*gr); ao*=mix(0.72,1.0,s.x); ruv=mix(0.75,uRuvido,s.x); }
  } else if(uMateria==8){
    vec3 q=vRip*26.0/uDett; float e=0.35; float c0=smoothstep(0.52,0.82,n3(q)); g=-(vec3(smoothstep(0.52,0.82,n3(q+vec3(e,0,0))),smoothstep(0.52,0.82,n3(q+vec3(0,e,0))),smoothstep(0.52,0.82,n3(q+vec3(0,0,e))))-c0)/e*0.30;
    g+=(vec3(n3(vRip*75.0),n3(vRip*75.0+5.0),n3(vRip*75.0+9.0))-0.5)*0.30; float m=fb(vRip*7.0/uDett); alb*=(0.45+0.85*m)*mix(0.92,1.28,c0); ruv=uRuvido+0.22*n3(vRip*30.0); sss=0.4;
  } else if(uMateria==9){
    float d=n3(vRip*95.0/uDett); g=(vec3(d,n3(vRip*95.0/uDett+5.0),n3(vRip*95.0/uDett+9.0))-0.5)*0.10; float m=fb(vRip*8.0/uDett); alb*=0.62+0.6*m; metal=0.42; ruv=uRuvido+0.10*m; sss=0.0;
  } else if(uMateria==1){ float p=n3(vRip*70.0/uDett); g=(vec3(n3(vRip*60.0/uDett+1.0),n3(vRip*60.0/uDett+5.0),n3(vRip*60.0/uDett+9.0))-0.5)*0.35; float gr=uDett<0.75?0.10:1.0; g*=gr; alb*=mix(1.0,0.86+0.28*fb(vRip*8.0),gr); alb*=mix(1.0,0.94+0.1*p,gr); sss=0.55; }
  else if(uMateria==2){ vec3 q=vRip*vec3(26.0,60.0,60.0)/uDett; g=(vec3(n3(q+1.0),n3(q+5.0),n3(q+9.0))-0.5)*1.1; alb*=0.6+0.7*n3(q*1.4); ruv=0.9; sss=0.35; }
  else if(uMateria==3){ float r=sin(vRip.x*60.0/uDett+vRip.y*70.0/uDett+n3(vRip*14.0)*5.0); alb*=0.42+0.10*r+0.55*fb(vRip*24.0); g=nr.yzx*r*0.12; sss=0.45; }
  else if(uMateria==4){ float r=fb(vRip*18.0/uDett); alb*=0.75+0.4*r; metal=0.9; ruv=clamp(uRuvido+0.35*(r-0.5),0.08,1.0); g=(vec3(n3(vRip*40.0),n3(vRip*40.0+5.0),n3(vRip*40.0+9.0))-0.5)*0.16;
    float rug=smoothstep(0.62,0.8,fb(vRip*7.0+3.0)); alb=mix(alb,vec3(0.16,0.055,0.02),rug*0.55); metal*=1.0-rug*0.7; }
  else if(uMateria==5){ vec2 t=vec2(sin(vRip.x*260.0/uDett),sin(vRip.y*260.0/uDett)); alb*=0.84+0.08*(t.x+t.y)+0.25*(fb(vRip*7.0)-0.5); g=vec3(t.x,t.y,t.x)*0.1+(vec3(fb(vRip*8.0),fb(vRip*8.0+4.0),fb(vRip*8.0+8.0))-0.5)*0.7; ruv=0.95; }
  else if(uMateria==12){ float r=fb(vRip*16.0/uDett); alb*=0.65+0.6*r; g=(vec3(n3(vRip*45.0),n3(vRip*45.0+5.0),n3(vRip*45.0+9.0))-0.5)*0.5; ruv=uRuvido+0.2*r; }
  else if(uMateria==7){ float v=fb(vRip*vec3(9.0,16.0,9.0)); float w=abs(n3(vRip*vec3(13.0,13.0,3.0))*2.0-1.0); float ven=1.0-smoothstep(0.0,0.10,w); float w2=abs(n3(vRip*vec3(27.0,27.0,3.0)+9.0)*2.0-1.0); ven=max(ven,0.6*(1.0-smoothstep(0.0,0.12,w2))); alb*=(0.34+0.55*v)*mix(1.0,0.45,ven); sss=0.8; g=(vec3(n3(vRip*22.0),n3(vRip*22.0+5.0),n3(vRip*22.0+9.0))-0.5)*0.35; }
  if(uMateria==6){
    float l=vRip.z<0.0?-1.0:1.0; vec3 d=normalize(vRip-vec3(uOcC.xy,uOcC.z*l));
    vec3 gz=normalize(vec3(0.62+uSguardo.x*0.4,0.08+uSguardo.y*0.55,0.72*l)); vec3 ux=normalize(cross(vec3(0,1,0),gz)); vec3 uy=cross(gz,ux);
    vec2 e=vec2(dot(d,ux),dot(d,uy)); float r=length(e); float av=step(0.0,dot(d,gz));
    vec3 bianco = uSguardo.w>0.5 ? uIride*0.22 : vec3(0.78,0.72,0.66);
    float ri = uSguardo.w>0.5 ? 0.86 : 0.58;
    float an=atan(e.y,e.x); float fil=n3(vec3(an*7.0,r*5.0,1.0));
    vec3 ir=uIride*(0.55+1.1*fil)*mix(1.5,0.55,smoothstep(0.1,ri,r)); ir=mix(ir,ir*0.12,smoothstep(ri*0.8,ri,r));
    float pu = uSguardo.w>0.5 ? length(e/vec2(0.10+0.42*uSguardo.z,0.66)) : r/(0.20+0.18*uSguardo.z);
    ir=mix(vec3(0.004),ir,smoothstep(0.85,1.05,pu));
    alb=mix(bianco,ir,av*(1.0-smoothstep(ri*0.97,ri*1.03,r))); alb*=0.75+0.25*smoothstep(-0.6,0.4,d.y*-1.0+0.4);
    ruv=0.05; ao=1.0; sss=0.0; emis=alb*0.18;
  }
  vec3 n = normalize(vSk*normalize(nr+g)); vec3 ng=normalize(vN);
  if(uMateria==7||uMateria==11){ if(n.z<0.0) n=-n; if(ng.z<0.0) ng=-ng; }
  if(uMateria==2||uMateria==3){ if(n.z<0.0) n.z*=-0.4; n=normalize(n); }
  vec3 v=vec3(0,0,1); vec3 L=normalize(uLuce); vec3 hh=normalize(L+v);
  float nl=dot(n,L), wr=max((nl+sss*0.5)/(1.0+sss*0.5),0.0);
  float ombra = smoothstep(-0.15,0.35,dot(ng,L)+0.18)*mix(0.55,1.0,ao);
  vec3 dif = uChiave*wr*ombra;
  dif += uChiave*vec3(1.0,0.35,0.22)*sss*0.22*smoothstep(-0.35,0.15,nl)*(1.0-smoothstep(0.1,0.55,nl));     // la luce che filtra nella pelle
  vec3 amb = mix(uTerra,uCielo,n.y*0.5+0.5)*ao;
  float a=max(ruv*ruv,0.004), nh=max(dot(n,hh),0.0), dd=nh*nh*(a*a-1.0)+1.0;
  float D=a*a/(3.14159*dd*dd+1e-5), nv=max(n.z,0.02);
  float F=mix(0.045,0.6,metal)+0.5*pow(1.0-nv,5.0);
  float sp=min(D*F*0.25/(0.25+0.75*ruv),14.0)*max(nl,0.0)*ombra;
  vec3 col = alb*(dif+amb)*(1.0-0.72*metal);
  col += mix(vec3(1.0),alb*2.2,metal)*uChiave*sp;
  vec3 rf=reflect(-v,n); float env=smoothstep(-0.2,0.9,rf.y); 
  col += mix(vec3(1.0),alb*1.9,metal)*mix(uTerra,uCielo*1.6,env)*mix(0.10,1.0,metal)*(1.0-ruv)*(0.25+0.75*pow(1.0-nv,2.0)+metal*0.6)*ao;
  float rim=pow(1.0-nv,3.0)*smoothstep(-0.3,0.6,dot(n,normalize(vec3(0.75,0.55,-0.35))));
  col += uContro*rim*(0.35+0.65*ao)*(alb*0.6+0.25);
  if(uMateria==6){ vec2 w=n.xy-vec2(-0.32,0.38); col+=vec3(1.6)*(1.0-smoothstep(0.10,0.17,length(w))); col+=vec3(0.35)*(1.0-smoothstep(0.05,0.12,length(n.xy-vec2(0.35,-0.3)))); }
  if(uMateria==7){ col+=alb*uChiave*0.45*max(-L.z*0.0+0.6,0.0); }
  if(uMateria==10){ col=alb*2.6; }
  if(uMateria==11){ float fr=pow(1.0-abs(n.z),1.6); float fum=fb(vRip*5.0+vec3(0.0,-uTempo*0.9,uTempo*0.2)); alfa=clamp((0.22+0.85*fr)*(0.45+0.9*fum)*smoothstep(0.0,0.45,vCol.a),0.0,0.95); col=alb*(0.7+2.6*fr)*(0.6+0.8*fum); }
  col += emis + alb*uBagliore;
  col = mix(col, uTinta.rgb*uTinta.rgb*(0.35+0.9*dot(col,vec3(0.35,0.5,0.15))), uTinta.a);
  col = (col*(2.51*col+0.03))/(col*(2.43*col+0.59)+0.14);                      // pellicola
  col = pow(clamp(col,0.0,1.0), vec3(1.0/2.2));
  finalColor = vec4(col*alfa, alfa);
}
)";
struct Sh { Shader s{}; Material m{}; int ossa, materia, ruvido, dett, tempo, luce, chiave, cielo, terra, contro, tinta, bagliore, occ, ocr, iride, sguardo; bool ok = false; };
static Sh gS;
static Sh& Prendi() {
    if (gS.ok) return gS;
    gS.s = LoadShaderFromMemory(VS, FS);
    auto L = [&](const char* n) { return GetShaderLocation(gS.s, n); };
    gS.ossa = L("uOssa"); gS.materia = L("uMateria"); gS.ruvido = L("uRuvido"); gS.dett = L("uDett"); gS.tempo = L("uTempo"); gS.luce = L("uLuce"); gS.chiave = L("uChiave");
    gS.cielo = L("uCielo"); gS.terra = L("uTerra"); gS.contro = L("uContro"); gS.tinta = L("uTinta"); gS.bagliore = L("uBagliore"); gS.occ = L("uOcC"); gS.ocr = L("uOcR");
    gS.iride = L("uIride"); gS.sguardo = L("uSguardo");
    gS.m = LoadMaterialDefault(); gS.m.shader = gS.s;
    gS.ok = true;
    return gS;
}
void ChiudiScultura() { if (gS.ok) { UnloadShader(gS.s); gS = Sh{}; } }

// ===================== il palco =====================
Palco::~Palco() { if (tela.id && IsWindowReady()) { unsigned f = rlGetActiveFramebuffer(); UnloadRenderTexture(tela); if (f && f != tela.id) rlEnableFramebuffer(f); } }
void Palco::Inizia() { attori.clear(); celle.clear(); }
int Palco::Aggiungi(const Attore& a) { attori.push_back(a); return (int)attori.size() - 1; }

static Vector3 Lin(Color c, float f) { return V3(std::pow(c.r / 255.0f, 2.2f) * f, std::pow(c.g / 255.0f, 2.2f) * f, std::pow(c.b / 255.0f, 2.2f) * f); }

void Palco::Recita(float tempo) {
    celle.assign(attori.size(), Rectangle{ 0, 0, 0, 0 });
    if (attori.empty()) return;
    Sh& S = Prendi();
    rlDrawRenderBatchActive();
    if (!tela.id) {
        lato = 2048;
        unsigned fb = rlGetActiveFramebuffer();
        tela = LoadRenderTexture(lato, lato);
        SetTextureFilter(tela.texture, TEXTURE_FILTER_BILINEAR);
        rlEnableFramebuffer(fb);
    }
    // si sistemano i riquadri a scaffali, dal piu' alto; se non ci stanno si riduce la risoluzione
    std::vector<int> ord(attori.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i;
    std::sort(ord.begin(), ord.end(), [&](int a, int b) { return attori[a].unita * attori[a].mezzo > attori[b].unita * attori[b].mezzo; });
    for (float ss = 2.0f; ss > 0.3f; ss *= 0.8f) {
        float x = 0, y = 0, riga = 0; bool ok = true;
        for (int i : ord) {
            float d = std::ceil(std::min(1000.0f, attori[i].unita * attori[i].mezzo * 2 * ss));
            if (x + d + 2 > lato) { x = 0; y += riga + 2; riga = 0; }
            if (y + d + 2 > lato) { ok = false; break; }
            celle[i] = { x, y, d, d }; x += d + 2; riga = std::max(riga, d);
        }
        if (ok) break;
    }
    // ---- stato della scheda grafica: si salva e si rimette com'era ----
    unsigned fbo = rlGetActiveFramebuffer(); int fw = rlGetFramebufferWidth(), fh = rlGetFramebufferHeight();
    Matrix mp = rlGetMatrixProjection(), mv = rlGetMatrixModelview();
    rlPushMatrix(); rlLoadIdentity();
    rlEnableFramebuffer(tela.id);
    rlViewport(0, 0, lato, lato);
    rlClearColor(0, 0, 0, 0); rlClearScreenBuffers();
    rlEnableDepthTest(); rlDisableBackfaceCulling();
    rlSetBlendMode(RL_BLEND_ALPHA_PREMULTIPLY);
    rlSetMatrixModelview(MatrixIdentity());
    auto U3 = [&](int l, Vector3 v) { if (l >= 0) SetShaderValue(S.s, l, &v, SHADER_UNIFORM_VEC3); };
    auto U1 = [&](int l, float v) { if (l >= 0) SetShaderValue(S.s, l, &v, SHADER_UNIFORM_FLOAT); };
    U3(S.luce, luci.dir); U3(S.chiave, Lin(luci.chiave, luci.forza * 1.75f)); U3(S.cielo, Lin(luci.cielo, 0.75f)); U3(S.terra, Lin(luci.terra, 0.75f)); U3(S.contro, Lin(luci.contro, luci.forzaContro * 2.4f));
    U1(S.tempo, tempo);
    std::vector<Matrix> W; std::vector<float> dati;
    for (size_t i = 0; i < attori.size(); i++) {
        const Attore& a = attori[i]; const Rectangle& c = celle[i];
        if (!a.modello || !a.modello->pronto || c.width < 2) continue;
        a.modello->Matrici(a.posa, W);
        dati.resize(W.size() * 12);
        for (size_t k = 0; k < W.size(); k++) {
            Vector3 r = a.modello->ossa[k].pos;
            Matrix m = MatrixMultiply(MatrixTranslate(-r.x, -r.y, -r.z), W[k]);
            float q[12] = { m.m0, m.m4, m.m8, m.m12, m.m1, m.m5, m.m9, m.m13, m.m2, m.m6, m.m10, m.m14 };
            std::memcpy(&dati[k * 12], q, sizeof q);
        }
        SetShaderValueV(S.s, S.ossa, dati.data(), SHADER_UNIFORM_VEC4, (int)std::min<size_t>(120, W.size() * 3));
        rlViewport((int)c.x, (int)c.y, (int)c.width, (int)c.height);
        float cy = a.centro.y;
        Matrix M = MatrixTranslate(-a.centro.x, -cy, 0);
        M = MatrixMultiply(M, MatrixRotateY(-a.giro * DEG2RAD));
        M = MatrixMultiply(M, MatrixRotateX(a.inclina * DEG2RAD));
        M = MatrixMultiply(M, MatrixRotateZ(a.rolla * DEG2RAD));
        M = MatrixMultiply(M, MatrixScale(a.schiaccia.x, a.schiaccia.y, 1));
        rlSetMatrixProjection(MatrixOrtho(-a.mezzo, a.mezzo, -a.mezzo, a.mezzo, -12, 12));
        Vector4 t{ a.tinta.r / 255.0f, a.tinta.g / 255.0f, a.tinta.b / 255.0f, a.mischia }; SetShaderValue(S.s, S.tinta, &t, SHADER_UNIFORM_VEC4);
        U1(S.bagliore, a.bagliore);
        for (auto& p : a.modello->pelli) {
            int mt = p.materia == OCCHIO ? 6 : p.materia == METALLO ? 4 : p.materia == STOFFA ? 5 : p.materia == MEMBRANA ? 7 : p.materia == UMIDO ? 8 : p.materia == GUSCIO ? 9
                   : p.materia == LUCE ? 10 : p.materia == SPETTRO ? 11 : p.materia == CUOIO ? 12 : p.materia == CORNO ? 3 : (int)p.materia;
            SetShaderValue(S.s, S.materia, &mt, SHADER_UNIFORM_INT);
            U1(S.ruvido, p.ruvido); U1(S.dett, p.dettaglio);
            if (p.materia == OCCHIO) {
                U3(S.occ, p.occhioC); U1(S.ocr, p.occhioR); U3(S.iride, Lin(p.iride, 1));
                Vector4 g{ a.sguardo.x, a.sguardo.y, a.pupilla, p.fessura ? 1.0f : 0.0f }; SetShaderValue(S.s, S.sguardo, &g, SHADER_UNIFORM_VEC4);
            }
            for (auto& me : p.mesh) DrawMesh(me, S.m, M);
        }
    }
    rlDrawRenderBatchActive();
    rlDisableDepthTest(); rlEnableBackfaceCulling();
    rlSetBlendMode(RL_BLEND_ALPHA);
    rlPopMatrix();
    rlSetMatrixProjection(mp); rlSetMatrixModelview(mv);
    if (fbo) rlEnableFramebuffer(fbo); else rlDisableFramebuffer();
    rlViewport(0, 0, fw, fh);
}
void Palco::Posa_(int i, Vector2 p, float alfa, float scala, float rot) const {
    if (i < 0 || i >= (int)celle.size() || celle[i].width < 2) return;
    const Rectangle& c = celle[i]; float d = attori[i].unita * attori[i].mezzo * 2 * scala;
    unsigned char k = (unsigned char)(LimF(alfa, 0, 1) * 255);
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    DrawTexturePro(tela.texture, { c.x, c.y, c.width, -c.height }, { p.x, p.y, d, d }, { d / 2, d / 2 }, rot, Color{ k, k, k, k });
    EndBlendMode();
}
static Image Ritaglia(const Image& t, Rectangle c) {
    Image o = ImageFromImage(t, c); ImageFlipVertical(&o);
    unsigned char* q = (unsigned char*)o.data; for (int k = 0; k < o.width * o.height; k++, q += 4) if (q[3] > 0 && q[3] < 255) for (int j = 0; j < 3; j++) q[j] = (unsigned char)std::min(255, q[j] * 255 / q[3]);
    return o;
}
Image Palco::Foto(int i) const { Image t = LoadImageFromTexture(tela.texture); ImageFormat(&t, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); Image o = Ritaglia(t, celle[i]); UnloadImage(t); return o; }
std::vector<Image> Palco::FotoTutte() const {
    std::vector<Image> v; if (celle.empty()) return v;
    Image t = LoadImageFromTexture(tela.texture); ImageFormat(&t, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); for (auto& c : celle) v.push_back(Ritaglia(t, c)); UnloadImage(t); return v;
}
void Palco::Ombra(int i, Vector2 p, float alfa) const {
    if (i < 0 || i >= (int)celle.size() || celle[i].width < 2) return;
    const Rectangle& c = celle[i]; float d = attori[i].unita * attori[i].mezzo * 2;
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    DrawTexturePro(tela.texture, { c.x, c.y, c.width, -c.height }, { p.x, p.y, d, d }, { d / 2, d / 2 }, 0, Color{ 0, 0, 0, (unsigned char)(alfa * 255) });
    EndBlendMode();
}

}  // namespace scu
