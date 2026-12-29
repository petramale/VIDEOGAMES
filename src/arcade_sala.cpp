// La Sala giochi: kit di disegno a fumetto, labirinto a caselle e ossatura comune dei 50 giochi arcade.
#include "arcade_sala.h"
#include "materia.h"
#include "bestiario.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <map>

namespace arcade {
namespace sala {

using namespace arte;

std::string OL = "#2a1408";
float LW = 6;

// ===================== Kit a fumetto =====================
static Vernice Sfuma(const std::string& col, float x, float y, float r) {
    if (col.empty() || col[0] != '#') return V(col);
    return rg(x - r * 0.35f, y - r * 0.4f, r * 0.05f, r * 1.2f, { sh(col, 0.42f), col, sh(col, -0.32f) });
}
static void Contorno(K& c, bool si) { if (!si) return; c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke(); }

void Ovale(K& c, float x, float y, float rx, float ry, const std::string& col, float rot, bool contorno) {
    c.beginPath(); c.ellipse(x, y, rx, ry, rot, 0, TAU);
    c.fillStyle(Sfuma(col, x, y, std::max(rx, ry))); c.fill(); Contorno(c, contorno);
}
void Tondo(K& c, float x, float y, float r, const std::string& col, bool contorno) { Ovale(c, x, y, r, r, col, 0, contorno); }
static void PercorsoRett(K& c, float x, float y, float w, float h, float r) {
    r = std::min(r, std::min(w, h) / 2);
    c.beginPath(); c.moveTo(x + r, y); c.lineTo(x + w - r, y); c.quadraticCurveTo(x + w, y, x + w, y + r); c.lineTo(x + w, y + h - r);
    c.quadraticCurveTo(x + w, y + h, x + w - r, y + h); c.lineTo(x + r, y + h); c.quadraticCurveTo(x, y + h, x, y + h - r); c.lineTo(x, y + r);
    c.quadraticCurveTo(x, y, x + r, y); c.closePath();
}
void Rett(K& c, float x, float y, float w, float h, float r, const std::string& col, bool contorno) {
    PercorsoRett(c, x, y, w, h, r);
    c.fillStyle(Sfuma(col, x + w / 2, y + h / 2, std::max(w, h) / 2)); c.fill(); Contorno(c, contorno);
}
void Poli(K& c, std::initializer_list<float> p, const std::string& col, bool contorno) {
    std::vector<float> v(p);
    if (v.size() < 4) return;
    float sx = 0, sy = 0, mx = 1;
    for (size_t i = 0; i + 1 < v.size(); i += 2) { sx += v[i]; sy += v[i + 1]; }
    sx /= v.size() / 2; sy /= v.size() / 2;
    for (size_t i = 0; i + 1 < v.size(); i += 2) mx = std::max(mx, std::hypot(v[i] - sx, v[i + 1] - sy));
    c.beginPath(); c.moveTo(v[0], v[1]);
    for (size_t i = 2; i + 1 < v.size(); i += 2) c.lineTo(v[i], v[i + 1]);
    c.closePath(); c.fillStyle(Sfuma(col, sx, sy, mx)); c.fill(); Contorno(c, contorno);
}
void Linea(K& c, float x1, float y1, float x2, float y2, float w, const std::string& col) {
    c.beginPath(); c.moveTo(x1, y1); c.lineTo(x2, y2); c.strokeStyle(V(col)); c.lineWidth(w); c.stroke();
}
void Curva(K& c, float x1, float y1, float cx, float cy, float x2, float y2, float w, const std::string& col) {
    c.beginPath(); c.moveTo(x1, y1); c.quadraticCurveTo(cx, cy, x2, y2); c.strokeStyle(V(col)); c.lineWidth(w); c.stroke();
}
void Arto(K& c, float x1, float y1, float x2, float y2, float w, const std::string& col) {
    Linea(c, x1, y1, x2, y2, w + LW * 1.6f, OL);
    Linea(c, x1, y1, x2, y2, w, col);
    Linea(c, x1 - w * 0.12f, y1 - w * 0.12f, x2 - w * 0.12f, y2 - w * 0.12f, w * 0.3f, rgba(sh(col, 0.5f), 0.5f));
}
void Arto3(K& c, float x1, float y1, float x2, float y2, float x3, float y3, float w, const std::string& col) {
    for (int k = 0; k < 2; k++) {
        c.beginPath(); c.moveTo(x1, y1); c.lineTo(x2, y2); c.lineTo(x3, y3);
        c.strokeStyle(V(k == 0 ? OL : col)); c.lineWidth(k == 0 ? w + LW * 1.6f : w); c.stroke();
    }
}
void Occhi(K& c, float x, float y, float dist, float r, float lx, float ly, const std::string& iride, float chiusi) {
    for (int s = -1; s <= 1; s += 2) {
        float ex = x + s * dist / 2;
        if (chiusi > 0.85f) { Curva(c, ex - r * 0.8f, y, ex, y + r * 0.5f, ex + r * 0.8f, y, LW * 0.9f, OL); continue; }
        float ry = r * (1 - chiusi * 0.8f);
        c.beginPath(); c.ellipse(ex, y, r * 0.8f, ry, 0, 0, TAU);
        c.fillStyle(rg(ex - r * 0.2f, y - r * 0.3f, 1, r * 1.2f, { "#ffffff", "#dfe6f5" })); c.fill();
        c.strokeStyle(V(OL)); c.lineWidth(LW * 0.8f); c.stroke();
        c.save(); c.beginPath(); c.ellipse(ex, y, r * 0.8f, ry, 0, 0, TAU); c.clip();
        float ix = ex + lx * r * 0.3f, iy = y + ly * r * 0.3f + r * 0.08f;
        c.beginPath(); c.arc(ix, iy, r * 0.52f, 0, TAU); c.fillStyle(rg(ix - r * 0.15f, iy - r * 0.2f, 1, r * 0.6f, { sh(iride, 0.4f), iride, sh(iride, -0.5f) })); c.fill();
        c.beginPath(); c.arc(ix, iy, r * 0.27f, 0, TAU); c.fillStyle(V("#070a18")); c.fill();
        c.beginPath(); c.arc(ix - r * 0.18f, iy - r * 0.2f, r * 0.17f, 0, TAU); c.fillStyle(V("#ffffff")); c.fill();
        c.beginPath(); c.arc(ix + r * 0.16f, iy + r * 0.2f, r * 0.08f, 0, TAU); c.fill();
        c.restore();
    }
}
void Sopracciglia(K& c, float x, float y, float dist, float w, float incl, const std::string& col) {
    for (int s = -1; s <= 1; s += 2) {
        float ex = x + s * dist / 2;
        Curva(c, ex - w / 2, y + s * incl * -1 * w * 0.25f, ex, y - w * 0.18f, ex + w / 2, y + s * incl * w * 0.25f, LW * 1.4f, col);
    }
}
void Bocca(K& c, float x, float y, float w, int tipo) {
    if (tipo == 1 || tipo == 3) {
        c.beginPath();
        if (tipo == 1) { c.moveTo(x - w / 2, y - w * 0.05f); c.quadraticCurveTo(x, y + w * 0.08f, x + w / 2, y - w * 0.08f); c.quadraticCurveTo(x + w * 0.45f, y + w * 0.62f, x, y + w * 0.66f); c.quadraticCurveTo(x - w * 0.45f, y + w * 0.6f, x - w / 2, y - w * 0.05f); }
        else c.ellipse(x, y + w * 0.2f, w * 0.22f, w * 0.28f, 0, 0, TAU);
        c.closePath(); c.fillStyle(V("#5a0a1a")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW * 0.8f); c.stroke();
        if (tipo == 1) {
            c.save(); c.clip();
            c.beginPath(); c.ellipse(x, y + w * 0.6f, w * 0.3f, w * 0.18f, 0, 0, TAU); c.fillStyle(V("#ff6b7a")); c.fill();
            c.fillStyle(V("#ffffff")); c.fillRect(x - w / 2, y - w * 0.2f, w, w * 0.2f);
            c.restore();
        }
        return;
    }
    if (tipo == 2) { Curva(c, x - w / 2, y + w * 0.12f, x, y - w * 0.12f, x + w / 2, y + w * 0.12f, LW * 1.1f, OL); return; }
    if (tipo == 4) { Rett(c, x - w / 2, y - w * 0.12f, w, w * 0.3f, w * 0.1f, "#ffffff"); Linea(c, x, y - w * 0.12f, x, y + w * 0.18f, LW * 0.5f, OL); return; }
    Curva(c, x - w / 2, y - w * 0.1f, x, y + w * 0.4f, x + w / 2, y - w * 0.1f, LW * 1.1f, OL);
}
void Guance(K& c, float x, float y, float dist, float r) {
    for (int s = -1; s <= 1; s += 2) { c.beginPath(); c.ellipse(x + s * dist / 2, y, r, r * 0.55f, 0, 0, TAU); c.fillStyle(V("rgba(255,96,96,0.42)")); c.fill(); }
}
void Lucido(K& c, float x, float y, float rx, float ry, float rot, float a) {
    c.beginPath(); c.ellipse(x, y, rx, ry, rot, 0, TAU); c.fillStyle(V(rgba("#ffffff", a))); c.fill();
}
void Alone(K& c, float x, float y, float r, const std::string& col, float a) {
    c.beginPath(); c.arc(x, y, r, 0, TAU); c.fillStyle(rg(x, y, 0, r, { rgba(col, a), rgba(col, 0) })); c.fill();
}
void Blocco(K& c, float x, float y, float w, float h, const std::string& col, float r) {
    PercorsoRett(c, x, y, w, h, r);
    c.fillStyle(lg(x, y, x, y + h, { sh(col, 0.28f), col, sh(col, -0.35f) })); c.fill();
    c.strokeStyle(V(sh(col, -0.55f))); c.lineWidth(3); c.stroke();
    PercorsoRett(c, x + 4, y + 3, w - 8, std::max(2.0f, h * 0.22f), r * 0.6f);
    c.fillStyle(V(rgba("#ffffff", 0.22f))); c.fill();
}
Texture2D Dipinto(int l, int a, const std::function<void(K&)>& f) { return Dipingi(l, a, f, true); }
void Fiammata(Vector2 p, float larga, float alta, float tempo, float forza, float fuso, bool fumo) {
    float t = tempo + fuso; const int n = 16;
    BeginBlendMode(BLEND_ADDITIVE);
    amb::Macchia(0, { p.x, p.y - alta * 0.3f }, larga * 2.0f, Hex(0xff5a10, (unsigned char)((95 + 20 * std::sin(t * 11)) * forza)));
    for (int i = 0; i < n; i++) {
        float q = std::fmod(t * (1.1f + 0.5f * std::sin(i * 7.1f)) + i * 0.618f, 1.0f); if (q < 0) q += 1;
        float a = i * 2.4f, x = std::cos(a) * larga * std::sqrt((i % 7) / 7.0f + 0.1f) * (1 - 0.65f * q) + larga * 0.12f * std::sin(t * 9 + i), y = std::sin(a) * larga * 0.22f * (1 - q) - alta * q;
        float k = q < 0.15f ? q / 0.15f : 1 - (q - 0.15f) / 0.85f; Color c = q < 0.35f ? Hex(0xffd060) : q < 0.7f ? Hex(0xff7a1a) : Hex(0xc02a08);
        c.a = (unsigned char)(165 * k * forza); amb::Macchia(1, { p.x + x, p.y + y }, larga * (0.62f - 0.34f * q), c, t * 120 + i * 50, 1);
    }
    EndBlendMode();
    if (fumo) for (int i = 0; i < 3; i++) { float q = std::fmod(t * 0.5f + i * 0.33f, 1.0f); if (q < 0) q += 1; amb::Macchia(1, { p.x + larga * 0.3f * std::sin(t * 2 + i * 2), p.y - alta * (0.9f + 0.9f * q) }, larga * (0.4f + 0.5f * q), Color{ 40, 34, 34, (unsigned char)(80 * (1 - q) * forza) }, i * 60 + t * 30); }
}
void Libera(Texture2D& t) { if (t.id) UnloadTexture(t); t = Texture2D{}; }

// ===================== Musica e suoni =====================
Brano Componi(const std::string& nome, float bpm, int battute, const char* mel, const char* acc, const char* bas, const char* bat, int sm, int sa) {
    std::vector<TracciaTesto> t;
    if (mel && *mel) t.push_back({ "Melodia", sm, 0.30f, mel });
    if (acc && *acc) t.push_back({ "Accordi", sa, 0.17f, acc });
    if (bas && *bas) t.push_back({ "Basso", 2, 0.36f, bas });
    if (bat && *bat) t.push_back({ "Batteria", 4, 0.42f, bat, true });
    return CreaBrano(nome, bpm, battute, t);
}
void CreaSuoniComuni() {
    CreaSuono("sa_pronti", 0.7f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 6)); return 0.24f * (Onda(0, m[n] * t) * 0.5f + Onda(3, m[n] * t)) * Inviluppo(t, 0, 0.7f, 1.2f); });
    CreaSuono("sa_vita", 0.8f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093 }; int n = std::min(3, (int)(t * 8)); return 0.24f * Onda(0, m[n] * t) * 0.5f * Inviluppo(t, 0, 0.8f, 1); });
    CreaSuono("sa_morte", 1.3f, [](float t) { float f = 600 * std::exp(-t * 1.6f) + 70; return 0.3f * Onda(1, f * t) * Inviluppo(t, 0, 1.3f, 1) + 0.1f * Onda(0, f * 0.5f * t) * Inviluppo(t, 0, 1.0f, 1.5f); });
    CreaSuono("sa_livello", 1.6f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 784, 1047, 1319, 1568 }; int n = std::min(7, (int)(t * 6)); return 0.22f * (Onda(0, m[n] * t) * 0.4f + Onda(3, m[n] * t)) * Inviluppo(t, 0, 1.6f, 0.8f); });
    CreaSuono("sa_punti", 0.25f, [](float t) { float f = t < 0.08f ? 988 : 1319; return 0.22f * Onda(3, f * t) * Inviluppo(t, 0, 0.25f, 1.5f); });
    CreaSuono("sa_fine", 2.2f, [](float t) { static const float m[] = { 392, 370, 349, 330, 262 }; int n = std::min(4, (int)(t * 2.6f)); return 0.26f * Onda(1, m[n] * t) * Inviluppo(t, 0, 2.2f, 0.7f); });
    CreaSuono("sa_clic", 0.06f, [](float t) { return 0.2f * Onda(3, 1800 * t) * Inviluppo(t, 0, 0.06f, 2); });
}

// ===================== Griglia =====================
const int DX[4] = { 1, 0, -1, 0 };
const int DY[4] = { 0, 1, 0, -1 };
int Opposta(int d) { return d < 0 ? -1 : (d + 2) % 4; }
unsigned char Griglia::Get(int x, int y, unsigned char fuori) const {
    if (avvolgi) { x = ((x % L) + L) % L; }
    if (!Dentro(x, y)) return fuori;
    return c[(size_t)y * L + x];
}
std::vector<int> Griglia::Distanze(int tx, int ty, const std::function<bool(int, int)>& passa) const {
    std::vector<int> d((size_t)L * A, -1);
    if (!Dentro(tx, ty)) return d;
    std::deque<int> q;
    d[(size_t)ty * L + tx] = 0; q.push_back(ty * L + tx);
    while (!q.empty()) {
        int v = q.front(); q.pop_front();
        int x = v % L, y = v / L;
        for (int k = 0; k < 4; k++) {
            int nx = x + DX[k], ny = y + DY[k];
            if (avvolgi) nx = ((nx % L) + L) % L;
            if (!Dentro(nx, ny)) continue;
            int i = ny * L + nx;
            if (d[i] >= 0 || !passa(nx, ny)) continue;
            d[i] = d[v] + 1; q.push_back(i);
        }
    }
    return d;
}
int VersoCasella(const Griglia& g, int x, int y, int tx, int ty, const std::function<bool(int, int)>& passa, int vietata) {
    auto d = g.Distanze(tx, ty, passa);
    int best = -1, bv = 1 << 30;
    for (int k = 0; k < 4; k++) {
        if (k == vietata) continue;
        int nx = x + DX[k], ny = y + DY[k];
        if (g.avvolgi) nx = ((nx % g.L) + g.L) % g.L;
        if (!g.Dentro(nx, ny)) continue;
        int v = d[(size_t)ny * g.L + nx];
        if (v >= 0 && v < bv) { bv = v; best = k; }
    }
    return best;
}
int DirDaPad(const Pad& p, int attuale) {
    float ax = std::fabs(p.x), ay = std::fabs(p.y);
    if (ax < 0.35f && ay < 0.35f) return -1;
    if (ax > ay * 1.15f) return p.x > 0 ? 0 : 2;
    if (ay > ax * 1.15f) return p.y > 0 ? 1 : 3;
    // diagonale: preferisce cambiare direzione
    int h = p.x > 0 ? 0 : 2, v = p.y > 0 ? 1 : 3;
    return (attuale == h) ? v : h;
}
Vector2 Mobile::Pos(float cella, Vector2 o) const {
    float fx = (float)x, fy = (float)y;
    if (d >= 0) { fx += DX[d] * t; fy += DY[d] * t; }
    return { o.x + (fx + 0.5f) * cella, o.y + (fy + 0.5f) * cella };
}

// ===================== Schemi =====================
json N(const char* k, const char* n, double mi, double ma, double passo, const char* f) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "numero" }, { "min", mi }, { "max", ma }, { "passo", passo }, { "formato", f } }; }
json Cn(const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "colore" } }; }
json Tx(const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "testo" } }; }
json Sc(const char* k, const char* n, std::initializer_list<const char*> voci) { json v = json::array(); for (auto s : voci) v.push_back(s); return json{ { "chiave", k }, { "nome", n }, { "tipo", "scelta" }, { "voci", v } }; }
json Br(const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "brano" } }; }
json Gr() { return json{ { "chiave", "grafica" }, { "nome", "Grafica" }, { "tipo", "grafica" } }; }
json Sf() { return json{ { "chiave", "sfondo" }, { "nome", "Sfondo" }, { "tipo", "sfondo" } }; }
json Categoria(const char* chiave, const char* nome, bool lista, const char* aiuto, json campi, int min, int max, const char* elemento) {
    json c = { { "chiave", chiave }, { "nome", nome }, { "lista", lista }, { "aiuto", aiuto }, { "campi", campi } };
    if (lista) { c["min"] = min; c["max"] = max; c["elemento"] = elemento; }
    return c;
}

// ===================== Sala =====================
const json& Sala::LivJ(int k) const {
    static const json vuoto = json::object();
    return cfg.contains("livelli") && cfg["livelli"].is_array() && k >= 0 && k < (int)cfg["livelli"].size() ? cfg["livelli"][k] : vuoto;
}
const json& Sala::Elem(const char* cat, int k) const {
    static const json vuoto = json::object();
    return cfg.contains(cat) && cfg[cat].is_array() && k >= 0 && k < (int)cfg[cat].size() ? cfg[cat][k] : vuoto;
}

json Sala::Predefiniti() const {
    json j;
    json g = { { "nome", NomeEroe() }, { "vite", 3 }, { "vitaExtra", 20000 }, { "vitaOgni", 40000 }, { "missione", Missione() },
               { "fine", "HAI FINITO TUTTI I LIVELLI! COMPLIMENTI!" } };
    auto b = Brani();
    g["musicaMenu"] = b.empty() ? "" : b[0].nome;
    json gp = GeneralePredefinito();
    for (auto it = gp.begin(); it != gp.end(); ++it) g[it.key()] = it.value();
    j["livelli"] = LivelliPredefiniti();
    json schemaExtra = json::array();
    AltreCategorie(schemaExtra, j);
    j["generale"] = g;
    json su = json::object();
    for (auto& n : NomiSuoni()) su[n.first] = "";
    for (const char* n : { "sa_pronti", "sa_vita", "sa_morte", "sa_livello", "sa_fine" }) su[n] = "";
    j["suoni"] = su;
    return j;
}
json Sala::Schema() const {
    json voci = json::array();
    json campiL = json::array({ Tx("nome", "Nome"), Sf() });
    for (auto& c : CampiLivello()) campiL.push_back(c);
    campiL.push_back(N("velocita", "Velocita' generale", 0.4, 2.5, 0.05, "%.2f"));
    campiL.push_back(N("bonus", "Bonus a fine livello", 0, 50000, 50));
    campiL.push_back(Br("musica", "Musica"));
    campiL.push_back(json{ { "chiave", "effetti" }, { "nome", "Effetti speciali" }, { "tipo", "scelta" }, { "voci", VociEffettiArcade() } });
    voci.push_back(Categoria("livelli", "Livelli", true,
                             "Ogni livello del gioco: nome, sfondo, i suoi numeri (nemici, velocita', tempo...), il bonus, la musica e gli effetti speciali. "
                             "Con + Nuovo ne aggiungi altri: il gioco finisce dopo l'ultimo.", campiL, 1, 120, "Livello"));
    json pred = json::object();
    AltreCategorie(voci, pred);
    json campiG = json::array({ Gr(), Tx("nome", "Nome dell'eroe") });
    for (auto& c : CampiGenerale()) campiG.push_back(c);
    for (auto& c : json::array({ N("vite", "Vite all'inizio", 1, 9, 1), N("vitaExtra", "Prima vita extra a", 0, 500000, 500),
                                 N("vitaOgni", "Poi una vita ogni", 1000, 900000, 500), Br("musicaMenu", "Musica del menu"),
                                 Tx("missione", "Scritta della missione"), Tx("fine", "Scritta della vittoria") }))
        campiG.push_back(c);
    voci.push_back(Categoria("generale", "Eroe e regole", false, "L'eroe (nome, grafica, colori, velocita'), le regole del gioco, le vite, le scritte e la musica del menu.", campiG));
    json su = json::array();
    for (auto& n : NomiSuoni()) su.push_back({ { "chiave", n.first }, { "nome", n.second }, { "tipo", "effetto" } });
    const char* comuni[5][2] = { { "sa_pronti", "Pronti, si parte" }, { "sa_vita", "Vita in piu'" }, { "sa_morte", "Vita persa" }, { "sa_livello", "Livello finito" }, { "sa_fine", "Fine della partita" } };
    for (auto& n : comuni) su.push_back({ { "chiave", n[0] }, { "nome", n[1] }, { "tipo", "effetto" } });
    voci.push_back(Categoria("suoni", "Effetti sonori", false, "Ogni suono del gioco: lascia 'predefinito' o scegli un effetto creato nella sezione Audio.", su));
    return voci;
}
Brano Sala::MusicaMenu() const {
    auto b = Brani();
    return BranoDi(TestoDi(Gen(), "musicaMenu", b.empty() ? std::string() : b[0].nome));
}
void Sala::Musica() {
    auto b = Brani();
    std::string pred = b.size() > 1 ? b[1 + (size_t)livello % (b.size() - 1)].nome : (b.empty() ? "" : b[0].nome);
    SuonaMusica(BranoDi(TestoDi(Liv(), "musica", pred)));
}
void Sala::Prepara() {
    CreaSuoniComuni();
    CreaSuoni();
    PreparaGrafica();
}
void Sala::LeggiRecord() { std::ifstream f(FileAccanto(".record")); record = 0; if (f) f >> record; }
void Sala::ScriviRecord() { if (punteggio <= record) return; record = punteggio; std::ofstream f(FileAccanto(".record")); if (f) f << record; }

void Sala::Avvia() {
    part.v.clear(); testi.clear();
    bonusLivello = 0; tGioco = 0;
    IniziaLivello();
    Musica();
    fase = ENTRA; tFase = 1.6f;
    Suona("sa_pronti", 0.8f);
}
void Sala::Nuova(uint64_t s, int g) {
    seme = s; giocatore = g;
    caso.Semina(s ^ 0x5a1a5a1aull);
    regista = Regista{};
    livello = 0; punteggio = 0; tempo = 0;
    finito = vinto = false; puntiDiControllo = 0;
    vite = std::max(1, IntDi(Gen(), "vite", 3));
    prossimaVita = IntDi(Gen(), "vitaExtra", 20000);
    if (prossimaVita <= 0) prossimaVita = 1 << 30;
    scossa = 0;
    LeggiRecord();
    Avvia();
}
void Sala::IniziaDa(int tappa) {
    livello = std::max(0, std::min(NLivelli() - 1, tappa));
    Avvia();
}
void Sala::Punti(int n, Vector2 p, Color col, float dim) {
    punteggio += n;
    if (n > 0) testi.push_back({ p, std::to_string(n), 1.0f, col, dim });
}
void Sala::Scritta2(const std::string& t, Vector2 p, Color col, float dim, float vita) { testi.push_back({ p, t, vita, col, dim }); }
void Sala::Perdi() {
    if (fase != GIOCA) return;
    fase = MORTE; tFase = DurataMorte();
    regista.VitaPersa();
    Suona("sa_morte");
    Scuoti(0.5f);
}
void Sala::Completa() {
    if (fase != GIOCA) return;
    fase = FESTA; tFase = DurataFesta();
    bonusLivello = IntDi(Liv(), "bonus", 1000);
    punteggio += bonusLivello;
    regista.TappaFinita(tGioco, 90);
    Suona("sa_livello");
}
void Sala::Aggiorna(float dt, const Pad& p) {
    tempo += dt;
    part.Aggiorna(dt);
    for (auto& t : testi) { t.vita -= dt; t.p.y -= 50 * dt; }
    testi.erase(std::remove_if(testi.begin(), testi.end(), [](const TestoVolante& t) { return t.vita <= 0; }), testi.end());
    scossa = std::max(0.0f, scossa - dt);
    if (finito) { Anima(dt); return; }
    switch (fase) {
    case ENTRA:
        tFase -= dt; Anima(dt);
        if (tFase <= 0) fase = GIOCA;
        break;
    case GIOCA:
        tGioco += dt;
        Gioca(dt, p);
        if (punteggio >= prossimaVita) {
            vite++; prossimaVita += std::max(1000, IntDi(Gen(), "vitaOgni", 40000));
            Suona("sa_vita");
            Scritta2("VITA IN PIU'!", { 960, 300 }, Hex(0x8affa0), 54, 1.6f);
        }
        break;
    case MORTE:
        tFase -= dt; Anima(dt);
        if (tFase <= 0) {
            vite--;
            if (vite <= 0) { fase = FINE; tFase = 0; finito = true; ScriviRecord(); Suona("sa_fine"); }
            else { Rinasci(); fase = ENTRA; tFase = 1.2f; }
        }
        break;
    case FESTA:
        tFase -= dt; Anima(dt);
        if (tFase <= 0) {
            if (livello + 1 >= NLivelli()) { fase = FINE; finito = vinto = true; ScriviRecord(); }
            else { livello++; Avvia(); puntiDiControllo++; }
        }
        break;
    case FINE: Anima(dt); break;
    }
}
Pad Sala::Automatico() {
    if (fase == GIOCA) return Pilota();
    return Pad{};
}
bool Sala::EroeProprio(Vector2 centro, float altezza, const std::string& anim, bool specchia) {
    if (!Gen().contains("grafica") || !Gen()["grafica"].is_string() || Gen()["grafica"].get<std::string>().empty()) return false;
    return DisegnaGrafica(Gen(), centro, altezza, anim, tempo, specchia);
}
void Sala::Disegna() {
    rlPushMatrix();
    if (scossa > 0) rlTranslatef(Vis(-10, 10) * scossa * 2, Vis(-10, 10) * scossa * 2, 0);
    Scena();
    part.Disegna();
    rlPopMatrix();
    for (auto& t : testi) {
        float a = std::min(1.0f, t.vita * 2.5f);
        Scritta(t.t, t.p.x, t.p.y, (int)t.dim, ConAlfa(t.c, a), 0);
    }
    // barra in alto
    DrawRectangleGradientV(0, 0, 1920, (int)HUD, Hex(0x0a0a1e, 225), Hex(0x0a0a1e, 150));
    DrawRectangle(0, (int)HUD - 3, 1920, 3, Hex(0xffd23a, 120));
    std::string chi = altroPunteggio >= 0 ? (giocatore == 0 ? "GIOCATORE 1" : "GIOCATORE 2") : TestoDi(Gen(), "nome", NomeEroe());
    Scritta(chi, 36, 24, 24, Hex(0x9ad8ff), -1);
    Scritta(std::to_string(punteggio), 36, 62, 42, WHITE, -1);
    if (altroPunteggio >= 0) Scritta("altro: " + std::to_string(altroPunteggio), 300, 64, 22, ConAlfa(WHITE, 0.6f), -1);
    Scritta("LIVELLO " + std::to_string(livello + 1) + " / " + std::to_string(NLivelli()), 960, 24, 26, Hex(0xffe066), 0);
    Scritta(NomeLivello(livello), 960, 62, 30, WHITE, 0);
    Scritta("RECORD " + std::to_string(std::max(record, punteggio)), 1884, 24, 24, Hex(0xffb0d0), 1);
    for (int i = 0; i < std::min(vite - 1, 7); i++) DisegnaVita(1860 - i * 58.0f, 64, 1);
    HudExtra();
    // scritte grandi
    auto Fascia = [&](const std::string& a, const std::string& b, Color ca) {
        DrawRectangleGradientH(0, 430, 1920, 200, Hex(0x000000, 0), Hex(0x000000, 0));
        DrawRectangle(0, 440, 1920, 190, Hex(0x05051a, 170));
        Scritta(a, 960, 505, 74, ca, 0);
        if (!b.empty()) Scritta(b, 960, 585, 36, WHITE, 0);
    };
    if (fase == ENTRA) Fascia("LIVELLO " + std::to_string(livello + 1), NomeLivello(livello) + (tGioco == 0 && livello == 0 && punteggio == 0 ? "  -  " + TestoDi(Gen(), "missione", Missione()) : std::string("  -  PRONTI!")), Hex(0xffd23a));
    else if (fase == FESTA) Fascia("LIVELLO COMPLETATO!", bonusLivello > 0 ? "BONUS +" + std::to_string(bonusLivello) : "", Hex(0x8affa0));
    else if (fase == FINE) {
        if (vinto) Fascia("VITTORIA!", TestoDi(Gen(), "fine", "HAI FINITO TUTTI I LIVELLI!"), Hex(0x8affa0));
        else Fascia("FINE PARTITA", "Punti: " + std::to_string(punteggio), Hex(0xff7a7a));
    }
}
std::string Sala::Stato() const {
    json j;
    j["seme"] = std::to_string(seme);
    j["caso"] = std::to_string(caso.s);
    j["livello"] = livello; j["vite"] = vite; j["prossimaVita"] = prossimaVita;
    j["punteggio"] = punteggio; j["tempo"] = tempo; j["giocatore"] = giocatore;
    j["regista"] = json::parse(regista.Json());
    json e = json::object();
    StatoExtra(e);
    j["extra"] = e;
    return j.dump();
}
bool Sala::Ripristina(const std::string& t, std::string& errore) {
    json j = json::parse(t, nullptr, false);
    if (!j.is_object() || !j.contains("livello")) { errore = "dati del gioco non validi"; return false; }
    uint64_t s = 1, c = 1;
    try { s = std::stoull(j.value("seme", std::string("1"))); c = std::stoull(j.value("caso", std::string("1"))); }
    catch (...) { errore = "stato del caso non valido"; return false; }
    int pc = puntiDiControllo;
    Nuova(s, j.value("giocatore", 0));
    int lv = std::max(0, std::min(NLivelli() - 1, j.value("livello", 0)));
    if (lv > 0) { livello = lv; Avvia(); }
    punteggio = j.value("punteggio", 0); tempo = j.value("tempo", 0.0f);
    vite = std::max(1, j.value("vite", 3)); prossimaVita = j.value("prossimaVita", 20000);
    if (j.contains("regista")) regista.DaJson(j["regista"].dump());
    if (j.contains("extra") && j["extra"].is_object()) RipristinaExtra(j["extra"]);
    caso.s = c;
    puntiDiControllo = pc;
    return true;
}

bool Sala::SfondoProprio() {
    if (DisegnaSfondo(Liv(), 0)) return true;
    int l = LuogoSala(); if (l < 0 || l >= amb::LUOGHI) return false;
    fondaleSala.Prepara(l, 2.0f + (livello % 9) * 1.3f); fondaleSala.Affina(); fondaleSala.Disegna(tempo, { OcchioSala(), 0 }, VeloSala());
    return true;
}

}  // namespace sala
}  // namespace arcade

namespace arcade {
namespace sala {
using namespace arte;

void GeneraLabirinto(Griglia& g, Caso& r, const OpzioniLabirinto& o) {
    int L = o.L | 1, A = o.A | 1;
    g.Crea(L, A, 1);
    g.avvolgi = o.tunnel;
    int mid = L / 2;                     // colonna dello specchio (dispari se L = 4k+3)
    if (mid % 2 == 0) mid--;             // la colonna centrale deve essere un corridoio possibile
    int cy = (A / 2) | 1;                // riga della casetta
    auto Casa = [&](int x, int y) { return o.casa && y >= cy - 1 && y <= cy + 1 && x >= mid - 3 && x <= mid + 3; };
    // labirinto perfetto sulla meta' sinistra (celle a coordinate dispari)
    std::vector<int> pila;
    std::vector<char> vis((size_t)L * A, 0);
    auto Cella = [&](int x, int y) { return x >= 1 && y >= 1 && x <= mid && y <= A - 2 && (x & 1) && (y & 1) && !Casa(x, y); };
    pila.push_back(1 * L + 1); vis[1 * L + 1] = 1; g.At(1, 1) = 0;
    while (!pila.empty()) {
        int v = pila.back(), x = v % L, y = v / L;
        int ord[4] = { 0, 1, 2, 3 };
        for (int i = 3; i > 0; i--) std::swap(ord[i], ord[r.I(0, i)]);
        bool mosso = false;
        for (int k : ord) {
            int nx = x + DX[k] * 2, ny = y + DY[k] * 2;
            if (!Cella(nx, ny) || vis[(size_t)ny * L + nx]) continue;
            g.At(x + DX[k], y + DY[k]) = 0; g.At(nx, ny) = 0; vis[(size_t)ny * L + nx] = 1;
            pila.push_back(ny * L + nx); mosso = true; break;
        }
        if (!mosso) pila.pop_back();
    }
    // anello attorno alla casetta
    if (o.casa) {
        for (int x = mid - 4; x <= mid + 4; x++) { if (x >= 1 && x <= mid) { g.At(x, cy - 2) = 0; g.At(x, cy + 2) = 0; } }
        for (int y = cy - 2; y <= cy + 2; y++) if (mid - 4 >= 1) g.At(mid - 4, y) = 0;
    }
    // niente vicoli ciechi e qualche anello in piu' (solo a sinistra, poi si specchia)
    for (int y = 1; y < A - 1; y += 2)
        for (int x = 1; x <= mid; x += 2) {
            if (Casa(x, y) || g.At(x, y) != 0) continue;
            int muri = 0;
            for (int k = 0; k < 4; k++) muri += g.Get(x + DX[k], y + DY[k]) == 1;
            if (muri >= 3 || r.P(o.anelli)) {
                int ord[4] = { 0, 1, 2, 3 };
                for (int i = 3; i > 0; i--) std::swap(ord[i], ord[r.I(0, i)]);
                for (int k : ord) {
                    int wx = x + DX[k], wy = y + DY[k], nx = x + DX[k] * 2, ny = y + DY[k] * 2;
                    if (nx < 1 || ny < 1 || ny > A - 2 || nx > mid + 1 || g.At(wx, wy) != 1 || Casa(wx, wy) || Casa(nx, ny)) continue;
                    if (nx > mid && wx != mid) continue;
                    g.At(wx, wy) = 0; break;
                }
            }
        }
    // specchio
    for (int y = 0; y < A; y++) for (int x = mid + 1; x < L; x++) { int sx = 2 * mid - x; if (sx >= 0) g.At(x, y) = g.At(sx, y); else g.At(x, y) = 1; }
    for (int y = 0; y < A; y++) { g.At(0, y) = 1; g.At(L - 1, y) = 1; }
    for (int x = 0; x < L; x++) { g.At(x, 0) = 1; g.At(x, A - 1) = 1; }
    // la casetta: muri, interno (3) e porta (4)
    if (o.casa) {
        for (int y = cy - 1; y <= cy + 1; y++) for (int x = mid - 3; x <= mid + 3; x++) g.At(x, y) = 1;
        for (int x = mid - 2; x <= mid + 2; x++) g.At(x, cy) = 3;
        g.At(mid, cy - 1) = 4;
        for (int x = mid - 4; x <= mid + 4; x++) { g.At(x, cy - 2) = 0; g.At(x, cy + 2) = 0; }
        for (int y = cy - 2; y <= cy + 2; y++) { g.At(mid - 4, y) = 0; g.At(mid + 4, y) = 0; }
    }
    // tunnel: una riga dispari vicino al centro, aperta ai due lati
    if (o.tunnel) {
        int ty = cy;
        for (int x = 0; x < L; x++) { if (g.At(x, ty) == 1 && (x < mid - 4 || x > mid + 4)) { /* apre solo i bordi */ } }
        g.At(0, ty) = 0; g.At(L - 1, ty) = 0;
        for (int x = 1; x < mid - 4 && g.At(x, ty) == 1; x++) g.At(x, ty) = 0;
        for (int x = L - 2; x > mid + 4 && g.At(x, ty) == 1; x--) g.At(x, ty) = 0;
        // corridoio dritto fino all'anello della casetta
        for (int x = 1; x <= mid - 4; x++) g.At(x, ty) = 0;
        for (int x = mid + 4; x < L - 1; x++) g.At(x, ty) = 0;
    }
}

void Buio(Vector2 p, float r0, float r1, float forza, Color calore) {
    const int G = 96, A = 24; Color z = calore; z.a = 0; if (calore.a) DrawCircleGradient((int)p.x, (int)p.y, r0 * 0.95f, calore, z);
    auto F = [&](int k) { float t = k / (float)A; t = t * t * (3 - 2 * t); return (unsigned char)(255 * forza * t); };
    rlSetTexture(0); rlBegin(RL_TRIANGLES);
    auto Anello = [&](float a, float b, unsigned char ca, unsigned char cb) {
        for (int i = 0; i < G; i++) { float u = i * 2 * PI / G, v = (i + 1) * 2 * PI / G; Vector2 p0{ p.x + std::cos(u) * a, p.y + std::sin(u) * a }, p1{ p.x + std::cos(v) * a, p.y + std::sin(v) * a }, p2{ p.x + std::cos(v) * b, p.y + std::sin(v) * b }, p3{ p.x + std::cos(u) * b, p.y + std::sin(u) * b };
            auto V2 = [&](Vector2 q, unsigned char c) { rlColor4ub(0, 0, 0, c); rlVertex2f(q.x, q.y); }; V2(p0, ca); V2(p1, ca); V2(p2, cb); V2(p0, ca); V2(p2, cb); V2(p3, cb); }
    };
    for (int k = 0; k < A; k++) Anello(r0 + (r1 - r0) * k / A, r0 + (r1 - r0) * (k + 1) / A, F(k), F(k + 1));
    Anello(r1, r1 + 2600, F(A), F(A)); rlEnd();
}
// I muri hanno spessore: il piano di sopra con lo smusso, la faccia davanti, l'ombra a terra; siepe, mattoni, neon, pietra, ghiaccio o legno.
Texture2D DipingiMuri(const Griglia& g, int cella, int stile, const std::string& muro, const std::string& pav, unsigned seme) {
    stile = std::max(0, std::min(5, stile));
    int C = cella; while (C < 72 && (long long)g.L * g.A * (C + 8) * (C + 8) < 7000000LL && g.L * (C + 8) <= 8000) C += 8;
    const int W = g.L * C, H = g.A * C; const float q = (float)C;
    const int MA[6] = { materia::FOGLIE, materia::MATTONI, materia::METALLO, materia::LASTRICO, materia::GHIACCIO, materia::ASSI };
    const int FA[6] = { materia::FOGLIE, materia::MATTONI, materia::METALLO, materia::PIETRA, materia::GHIACCIO, materia::TRONCHI };
    const int PA[6] = { materia::TERRA, materia::LASTRICO, materia::CEMENTO, materia::TERRA, materia::GHIACCIO, materia::ASSI };
    const Color *mSu = materia::Punti(MA[stile]), *mDav = materia::Punti(FA[stile]), *mTer = materia::Punti(PA[stile]);
    auto Colore3 = [](const std::string& s, float minimo, float* o) { pennello::Colore c = arte::Col(s); float l = 0.30f * c.r + 0.59f * c.g + 0.11f * c.b, k = l < minimo ? (minimo + 0.01f) / (l + 0.01f) : 1; o[0] = std::min(1.0f, c.r * k); o[1] = std::min(1.0f, c.g * k); o[2] = std::min(1.0f, c.b * k); };
    float cm[3], cp[3]; Colore3(muro, stile == 2 ? 0.30f : 0.40f, cm); Colore3(pav.empty() ? "#000000" : pav, 0.24f, cp);
    if (stile == 0) { float l = 0.30f * cm[0] + 0.59f * cm[1] + 0.11f * cm[2]; for (float& v : cm) v = l + (v - l) * 0.72f; }      // verde di foglie, non di plastica
    // dove c'e' muro (con gli angoli tondi) e quanto si e' lontani dal bordo
    std::vector<unsigned char> m((size_t)W * H);
    auto M = [&](int x, int y) { return g.Get(x, y, 0) == 1; };
    float in = q * 0.14f, ra = q * 0.16f;
    for (int cy = 0; cy < g.A; cy++) for (int cx = 0; cx < g.L; cx++) if (M(cx, cy)) {
        bool sx = M(cx - 1, cy), dx = M(cx + 1, cy), su = M(cx, cy - 1), giu = M(cx, cy + 1);
        float a = sx ? 0 : in, b = dx ? q : q - in, c = su ? 0 : in, d = giu ? q : q - in;
        for (int y = 0; y < C; y++) for (int x = 0; x < C; x++) {
            float fx = x + 0.5f, fy = y + 0.5f; if (fx < a || fx > b || fy < c || fy > d) continue;
            float ex = !sx && fx < a + ra ? a + ra - fx : !dx && fx > b - ra ? fx - b + ra : 0, ey = !su && fy < c + ra ? c + ra - fy : !giu && fy > d - ra ? fy - d + ra : 0;
            if (ex > 0 && ey > 0 && ex * ex + ey * ey > ra * ra) continue;
            m[(size_t)(cy * C + y) * W + cx * C + x] = 1;
        }
    }
    auto Lontano = [&](unsigned char chi) {      // distanza (in punti) dalla cosa piu' vicina che vale 'chi'
        std::vector<float> d((size_t)W * H); const float G = 1.4142f; for (size_t i = 0; i < d.size(); i++) d[i] = m[i] == chi ? 0.0f : 999.0f;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float& v = d[(size_t)y * W + x]; if (x) v = std::min(v, d[(size_t)y * W + x - 1] + 1); if (y) { v = std::min(v, d[(size_t)(y - 1) * W + x] + 1); if (x) v = std::min(v, d[(size_t)(y - 1) * W + x - 1] + G); if (x < W - 1) v = std::min(v, d[(size_t)(y - 1) * W + x + 1] + G); } }
        for (int y = H - 1; y >= 0; y--) for (int x = W - 1; x >= 0; x--) { float& v = d[(size_t)y * W + x]; if (x < W - 1) v = std::min(v, d[(size_t)y * W + x + 1] + 1); if (y < H - 1) { v = std::min(v, d[(size_t)(y + 1) * W + x] + 1); if (x) v = std::min(v, d[(size_t)(y + 1) * W + x - 1] + G); if (x < W - 1) v = std::min(v, d[(size_t)(y + 1) * W + x + 1] + G); } }
        return d;
    };
    std::vector<float> dentro = Lontano(0), fuori = Lontano(1);
    std::vector<Color> o((size_t)W * H, Color{ 0, 0, 0, 0 });
    const int alto = (int)(q * 0.24f), sper = (int)(seme % 97) * 5; const float sm = q * (stile == 0 ? 0.20f : 0.10f), om = q * 0.30f, sc = 512.0f / (q * (stile == 0 ? 2.6f : stile == 3 ? 4.4f : 3.6f));
    auto Leggi = [&](const Color* t, float x, float y) { int a = (int)(x * sc + sper) & 511, b = (int)(y * sc + sper) & 511; return t[b * 512 + a]; };
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        size_t k = (size_t)y * W + x; float r = 0, gg = 0, b = 0, al = 1; auto Tinta = [&](Color t, const float* c, float l) { r = t.r / 255.0f * c[0] * l; gg = t.g / 255.0f * c[1] * l; b = t.b / 255.0f * c[2] * l; };
        if (m[k]) {
            float d = dentro[k], l = 1.42f; auto D = [&](int a, int e) { a = std::max(0, std::min(W - 1, a)); e = std::max(0, std::min(H - 1, e)); return std::min(sm, dentro[(size_t)e * W + a]); };
            if (d < sm + 2) { float nx = D(x - 2, y) - D(x + 2, y), ny = D(x, y - 2) - D(x, y + 2); l *= 1 + (-nx * 0.07f - ny * 0.10f) * (stile == 0 ? 1.2f : 1); }
            l *= 0.80f + 0.20f * std::min(1.0f, d / (sm * 0.6f)); Tinta(Leggi(mSu, (float)x, (float)y), cm, l);
            if (stile == 2) { float f = std::max(0.0f, 1 - std::fabs(d - 4) / 3.0f), al2 = std::max(0.0f, 1 - d / (q * 0.4f)); r = r * 0.35f + cm[0] * (f * 1.3f + al2 * 0.35f) + f * 0.35f; gg = gg * 0.35f + cm[1] * (f * 1.3f + al2 * 0.35f) + f * 0.35f; b = b * 0.35f + cm[2] * (f * 1.3f + al2 * 0.35f) + f * 0.35f; }
            if (stile == 4 && d < sm) { float f = 1 - d / sm; r += 0.22f * f; gg += 0.26f * f; b += 0.28f * f; }
        } else {
            int su = 0; for (int e = 1; e <= alto; e++) if (y - e >= 0 && m[k - (size_t)e * W]) { su = e; break; }
            if (su) {      // la faccia davanti del muro
                float t = su / (float)alto; Tinta(Leggi(mDav, (float)x, y * 1.0f + q * 1.7f), cm, (stile == 0 ? 0.80f : 0.92f) - 0.42f * t);
                if (stile == 2) { r = r * 0.4f + cm[0] * 0.25f * (1 - t); gg = gg * 0.4f + cm[1] * 0.25f * (1 - t); b = b * 0.4f + cm[2] * 0.25f * (1 - t); }
                if (stile == 4) { b += 0.06f; }
            } else {
                // ombra: vicino ai muri, e lunga verso il basso a destra
                float vic = std::min(1.0f, fuori[k] / om), l = 0.62f + 0.38f * vic; int tot = 0, n = 0; for (int e = alto; e <= alto + (int)(q * 0.34f); e += 4) { n++; int a = x - (e - alto) / 2 - 2, c = y - e; if (a >= 0 && c >= 0 && m[(size_t)c * W + a]) tot++; } l *= 1 - 0.55f * tot / std::max(1, n);
                if (pav.empty()) { al = 1 - l; r = gg = b = 0; if (g.Get(x / C, y / C, 0) == 3) al = std::min(1.0f, al + 0.2f); }
                else { if (g.Get(x / C, y / C, 0) == 3) l *= 0.75f; Tinta(Leggi(mTer, (float)x, (float)y), cp, l * (stile == 3 ? 1.12f : 1.45f)); }
            }
        }
        auto Z = [](float v) { return (unsigned char)(255 * std::max(0.0f, std::min(1.0f, v))); }; o[k] = { Z(r), Z(gg), Z(b), Z(al) };
    }
    // porta della casetta
    for (int cy = 0; cy < g.A; cy++) for (int cx = 0; cx < g.L; cx++) if (g.Get(cx, cy, 0) == 4)
        for (int y = (int)(q * 0.40f); y < (int)(q * 0.60f); y++) for (int x = 0; x < C; x++) { float t = (y - q * 0.40f) / (q * 0.20f), l = 0.55f + 0.45f * std::sin(t * PI); o[(size_t)(cy * C + y) * W + cx * C + x] = { (unsigned char)(255 * l), (unsigned char)(200 * l), (unsigned char)(226 * l), 255 }; }
    Image im{ o.data(), W, H, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 }; Texture2D t = LoadTextureFromImage(im); GenTextureMipmaps(&t); SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR); SetTextureWrap(t, TEXTURE_WRAP_CLAMP); return t;
}

}  // namespace sala
}  // namespace arcade

namespace arcade {
namespace sala {
using namespace arte;

// Le persone sono scolpite in 3D (bestiario.h): qui si traduce la Persona del gioco in un Aspetto, la si mette in posa e la si
// fotografa nella tela. I colori accesi dei dati diventano stoffe credibili (meno saturi).
static Color Stoffa(const std::string& s, float sat = 0.72f) {
    pennello::Colore c = arte::Col(s); float g = 0.30f * c.r + 0.59f * c.g + 0.11f * c.b; auto F = [&](float v) { return (unsigned char)(255 * std::max(0.0f, std::min(1.0f, (g + (v - g) * sat) * 0.90f))); }; return { F(c.r), F(c.g), F(c.b), 255 };
}
static bestie::Aspetto AspettoDi(const Persona& p) {
    bestie::Aspetto a; a.donna = p.ciglia; a.pelle = Stoffa(p.pelle, 0.80f); a.capelli = Stoffa(p.capelli, 0.8f); a.iride = Stoffa(p.occhi, 0.6f);
    a.camicia = Stoffa(p.maglia); a.pantaloni = Stoffa(p.salopette.empty() ? p.pantaloni : p.salopette); a.stivali = Stoffa(p.scarpe);
    a.conGiacca = !p.gilet.empty(); if (a.conGiacca) a.giacca = Stoffa(p.gilet); a.conSciarpa = !p.sciarpa.empty(); if (a.conSciarpa) a.sciarpa = Stoffa(p.sciarpa); a.conBorsa = false;
    a.conSalopette = !p.salopette.empty(); a.conGuanti = !p.guanti.empty(); if (a.conGuanti) a.guanti = Stoffa(p.guanti); a.conCintura = !p.cintura.empty(); if (a.conCintura) a.cintura = Stoffa(p.cintura);
    a.cappello = p.cappello; a.coloreCappello = Stoffa(p.cappello == "cavaliere" && p.coloreCappello == "#f2c12e" ? p.maglia : p.coloreCappello); a.pennacchio = Stoffa(p.pennacchio); a.oggetto = p.oggetto; a.conScudo = !p.scudo.empty(); if (a.conScudo) a.scudo = Stoffa(p.scudo);
    a.gambeNude = p.gambeNude; a.bracciaNude = p.braccia_nude; a.baffi = p.baffi; a.sporco = p.fuliggine; a.macchie = p.macchie; a.taglio = p.stileCapelli; return a;
}
bestie::Aspetto VesteDi(const Persona& p) { return AspettoDi(p); }      // per chi fotografa le persone (strumenti/crea_personaggi.cpp)
std::unique_ptr<bestie::Vivo> PosaPersona(const Persona& p, int anim, float f) {
    const float S = 430; auto v = bestie::CreaUmano(AspettoDi(p), S); bestie::Moto m; m.pos = { 300, 700 }; m.haBersaglio = true; m.bersaglio = { 900, 700 - S * 0.9f };
    auto Vai = [&](float sec) { int n = std::max(1, (int)(sec * 120)); for (int i = 0; i < n; i++) { v->Aggiorna(1 / 120.0f, m); } };
    using namespace bestie; f -= std::floor(f);
    if (anim == 1) { m.vel.x = 3.0f * S; Vai(1.0f); float meta = std::floor(v->Fase()) + 1 + f; while (v->Fase() < meta - 0.002f) v->Aggiorna(std::min(1 / 240.0f, std::max(0.0002f, (meta - v->Fase()) * 1.05f / 3.0f)), m); }
    else if (anim == 2) { Vai(0.6f); m.aTerra = false; m.vel = { 1.5f * S, -2.2f * S }; Vai(0.18f); }
    else if (anim == 3) { Vai(0.6f); m.azione = COLPITO; m.tAzione = 0.10f + 0.3f * f; Vai(0.08f); }
    else if (anim == 4) { Vai(0.6f); m.azione = FESTA; m.tAzione = f * 0.70f; Vai(0.08f); }
    else if (anim == 5) { Vai(0.6f); m.azione = SALE; m.tAzione = f + 0.25f; Vai(0.05f); }
    else if (anim == 6) { Vai(0.6f); m.azione = ATTACCO; m.tAzione = 0.06f + 0.14f * std::min(1.0f, f * 2); Vai(0.03f); }
    else if (anim == 7) { Vai(0.6f); m.azione = SEDUTO; Vai(0.05f); }
    else { Vai(0.6f + f); }
    return v;
}
void DipingiPersona(K& c, const Persona& p, int anim, float f) {
    if (!IsWindowReady()) return;                                  // senza scheda grafica (prove a riga di comando) non serve
    auto v = PosaPersona(p, anim, f); const float giro = anim == 5 ? -78.0f : 0.0f;
    scu::Attore a = v->Attore(); if (giro != 0) a.giro = giro; a.schiaccia.x *= 1 + (p.grosso - 1) * 0.8f; a.centro.y = 0.56f; a.mezzo = 0.78f;
    static scu::Palco palco; palco.Inizia(); palco.Aggiungi(a); palco.Recita(0); Image im = palco.Foto(0);
    const float u = 214, lato = a.mezzo * 2 * u;                    // pixel della tela per unita' (la persona e' alta 1)
    c.t.Incolla(im, 128 - lato / 2 - a.centro.x * u, 246 - a.centro.y * u - lato / 2, lato, lato); UnloadImage(im);
}

static std::unique_ptr<bestie::Vivo> CreaSpecie(int sp, Color a, Color b, float S) {
    using namespace bestie; auto Mischia = [](Color x, Color y, float k) { return Color{ (unsigned char)(x.r + (y.r - x.r) * k), (unsigned char)(x.g + (y.g - x.g) * k), (unsigned char)(x.b + (y.b - x.b) * k), 255 }; };
    Color chiaro = Mischia(a, WHITE, 0.55f), scuro = Mischia(a, BLACK, 0.5f);
    switch (sp) {
    case B_CORVO: return CreaUccello(a, scuro, b, S);
    case B_RAGNO: return CreaRagno(a, b, S);
    case B_SERPENTE: return CreaSerpente(a, chiaro, b, S);
    case B_RANA: return CreaRaganella(a, b, Mischia(b, WHITE, 0.25f), S);
    case B_ROSPO: return CreaRospo(a, chiaro, S);
    case B_PIPISTRELLO: return CreaPipistrello(a, b, S);
    case B_SCARABEO: return CreaScarabeo(a, S);
    case B_RICCIO: return CreaRiccio(a, S);
    case B_GOBLIN: return CreaGoblin(a, b, S);
    case B_SPETTRO: return CreaSpettro(a, S);
    case B_FOCA: return CreaFoca(a, b, S);
    case B_VOLPE: return CreaVolpe(a, S);
    case B_DRAGO: { ColoriDrago d; d.dorso = a; d.fianco = Mischia(a, Color{ 240, 210, 120, 255 }, 0.3f); d.pancia = Mischia(b, WHITE, 0.4f); d.macchie = scuro; d.vela = b; return CreaDrago(d, S, 0); }
    default: return CreaAnimale(std::max(0, std::min((int)ANIMALI - 1, sp)), a, b, S);      // ORSO .. PANTERA nello stesso ordine
    }
}
// la bestia viva nella posa chiesta (vedi DipingiBestia per i numeri delle pose)
std::unique_ptr<bestie::Vivo> PosaBestia(int sp, Color ca, Color cb, int an, float ff) {
    using namespace bestie; const float S = 330; const bool vola = sp == B_PIPISTRELLO || sp == B_SPETTRO;
    auto v = CreaSpecie(sp, ca, cb, S); Moto m; m.pos = { 300, 700 }; m.haBersaglio = true; m.bersaglio = { 900, 700 - S * 0.5f }; m.aTerra = !vola;
    auto Vai = [&](float sec) { int n = std::max(1, (int)(sec * 120)); for (int i = 0; i < n; i++) v->Aggiorna(1 / 120.0f, m); };
    auto Fa = [&](Azione az, float t) { Vai(0.6f); m.azione = az; m.tAzione = t; Vai(0.09f); };
    if (an == 1 && vola) { m.vel.x = 1.2f * S; Vai(0.8f + ff * 0.45f); }
    else if (an == 1 && sp == B_CORVO) { m.aTerra = false; m.vel.x = 1.6f * S; Vai(0.8f + ff * 0.40f); }
    else if (an == 1) { m.vel.x = 1.9f * S; Vai(0.9f); float meta = std::floor(v->Fase()) + 1 + ff; for (int g = 0; g < 4000 && v->Fase() < meta - 0.002f; g++) v->Aggiorna(1 / 600.0f, m); }
    else if (an == 2) { Vai(0.6f); m.aTerra = false; m.vel = { 1.2f * S, -1.6f * S }; Vai(0.18f); }
    else if (an == 3) Fa(COLPITO, 0.10f + 0.3f * ff);
    else if (an == 4) Fa(FESTA, ff * 0.7f);
    else if (an == 6) Fa(ATTACCO, 0.05f + 0.30f * ff);
    else if (an == 8) Fa(STORDITO, ff * 0.8f);
    else if (an == 9) Fa(RUGGITO, 0.15f + 0.4f * ff);
    else if (an == 10) Fa(SPAVENTO, ff * 0.5f);
    else Vai(0.6f + ff * 1.4f);
    return v;
}
void DipingiBestia(K& c, int sp, Color ca, Color cb, int anim, float f, float lato) {
    if (!IsWindowReady()) return;
    using namespace bestie; const float S = 330; const bool vola = sp == B_PIPISTRELLO || sp == B_SPETTRO; f -= std::floor(f);
    static scu::Palco palco; static std::map<int, Rectangle> misure;      // quanto e' grande la bestia ferma, in unita'
    std::unique_ptr<bestie::Vivo> vivo; auto Posa = [&](int an, float ff) { vivo = PosaBestia(sp, ca, cb, an, ff); return vivo->Attore(); };
    auto Scatta = [&](const scu::Attore& a) { palco.Inizia(); palco.Aggiungi(a); palco.Recita(0); return palco.Foto(0); };
    if (!misure.count(sp)) {
        scu::Attore a = Posa(1, 0.2f); Image im = Scatta(a); Rectangle q = GetImageAlphaBorder(im, 0.1f); float k = a.mezzo * 2 / std::max(1, im.width); UnloadImage(im);
        misure[sp] = { a.centro.x - a.mezzo + (q.x + q.width / 2) * k, 0, std::max(0.2f, q.width * k), std::max(0.2f, q.height * k) };
    }
    Rectangle mi = misure[sp]; float u = std::min(0.90f * lato / mi.width, 0.84f * lato / mi.height); u = std::min(u, lato / 0.62f);
    scu::Attore a = Posa(anim, f); if (anim == 9) a.giro = 40; Image im = Scatta(a); float l = a.mezzo * 2 * u, base = vola ? lato * 0.5f + a.centro.y * u : lato * 0.96f;
    c.t.Incolla(im, lato / 2 + (a.centro.x - mi.x) * u - l / 2, base - a.centro.y * u - l / 2, l, l); UnloadImage(im);
}
void Moviola::Crea(int n, const std::function<void(K&, float)>& f) {
    for (auto& t : v) Libera(t);
    v.assign(std::max(1, n), Texture2D{});
    for (int i = 0; i < (int)v.size(); i++) v[i] = Dipinto(256, 256, [&](K& c) { f(c, i / (float)v.size()); });
}
void Moviola::Bestia(int specie, Color a, Color b, int anim, int n) { Crea(n, [&](K& c, float f) { DipingiBestia(c, specie, a, b, anim, f); }); }
void Moviola::Gente(const Persona& p, int anim, int n) { Crea(n, [&](K& c, float f) { DipingiPersona(c, p, anim, f); }); }
Texture2D Moviola::A(float t, float alSecondo) const { if (v.empty()) return Texture2D{}; int n = (int)v.size(), k = (int)std::floor(t * alSecondo) % n; return v[k < 0 ? k + n : k]; }

}  // namespace sala
}  // namespace arcade

// Foto di controllo dei personaggi umani della Sala: --foto-persone file.png
int FotoPersoneDaRigaDiComando(int argc, char** argv) {
    using namespace arcade::sala;
    if (argc < 3) return 1;
    std::vector<Persona> v(8);
    v[0].cappello = "carta"; v[0].maglia = "#f4f4f4"; v[0].pantaloni = "#5a8ad5"; v[0].macchie = true; v[0].oggetto = "rullo"; v[0].baffi = true; v[0].capelli = "#8a4a20";
    v[1].cappello = "lavoro"; v[1].maglia = "#3ad0a0"; v[1].salopette = "#ffab45"; v[1].oggetto = "martello"; v[1].stileCapelli = 1; v[1].capelli = "#c0602a"; v[1].ciglia = true; v[1].occhi = "#2a8a3a";
    v[2].cappello = "cuoco"; v[2].maglia = "#f8f8f8"; v[2].sciarpa = "#d8342a"; v[2].oggetto = "spargifarina"; v[2].stileCapelli = 1; v[2].ciglia = true;
    v[3].cappello = "cavaliere"; v[3].maglia = "#b8c0cc"; v[3].pantaloni = "#8a92a0"; v[3].oggetto = "spada"; v[3].scudo = "#3a5ad5";
    v[4].cappello = "elmetto"; v[4].coloreCappello = "#5b6b3a"; v[4].maglia = "#6a7a3a"; v[4].pantaloni = "#4a5a2a"; v[4].oggetto = "fucile"; v[4].pelle = "#c88a5a"; v[4].cintura = "#3a3020";
    v[5].cappello = "cilindro"; v[5].maglia = "#40404a"; v[5].pantaloni = "#2b2b33"; v[5].oggetto = "scopino"; v[5].fuliggine = true; v[5].sciarpa = "#d8342a"; v[5].capelli = "#d87a2a";
    v[6].cappello = "postino"; v[6].coloreCappello = "#2a56b0"; v[6].maglia = "#3a6ad5"; v[6].pantaloni = "#2a3a6a"; v[6].oggetto = "lettera";
    v[7].stileCapelli = 3; v[7].capelli = "#2a1a10"; v[7].pelle = "#e0a070"; v[7].maglia = "#5cb04a"; v[7].gambeNude = true; v[7].braccia_nude = true; v[7].oggetto = "ascia";
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(64, 64, "foto");
    Image img = arcade::DipingiImmagine(256 * 8, 256 * 4, [&](arte::K& c) {
        c.fillStyle(arte::V("#3a4a6a")); c.fillRect(0, 0, 256 * 8, 256 * 4);
        for (int i = 0; i < 8; i++)
            for (int a = 0; a < 4; a++) {
                int anim[4] = { 0, 1, 2, 6 };
                c.save(); c.translate(i * 256.0f, a * 256.0f); DipingiPersona(c, v[i], anim[a], 0.25f); c.restore();
            }
    });
    ExportImage(img, argv[2]);
    UnloadImage(img);
    CloseWindow();
    return 0;
}
