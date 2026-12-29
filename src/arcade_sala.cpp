// La Sala giochi: kit di disegno a fumetto, labirinto a caselle e ossatura comune dei 50 giochi arcade.
#include "arcade_sala.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>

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

Texture2D DipingiMuri(const Griglia& g, int cella, int stile, const std::string& muro, const std::string& pav, unsigned seme) {
    int W = g.L * cella, H = g.A * cella;
    return Dipingi(W, H, [&](K& c) {
        float q = (float)cella;
        arte::Caso rr(seme ? seme : 7);
        // pavimento dei corridoi
        if (!pav.empty()) {
            for (int y = 0; y < g.A; y++) for (int x = 0; x < g.L; x++) {
                unsigned char v = g.c[(size_t)y * g.L + x];
                if (v == 1) continue;
                c.fillStyle(V(v == 3 ? sh(pav, -0.25f) : pav)); c.fillRect(x * q, y * q, q, q);
                if (stile == 0 && rr() < 0.25f) { c.fillStyle(V(rgba(sh(pav, 0.25f), 0.5f))); c.fillRect(x * q + rr() * q * 0.7f, y * q + rr() * q * 0.7f, 4, 4); }
            }
        }
        auto M = [&](int x, int y) { return g.Get(x, y, 0) == 1; };
        float in = q * 0.14f;
        // ombra sotto i muri
        for (int y = 0; y < g.A; y++) for (int x = 0; x < g.L; x++) if (M(x, y)) { c.fillStyle(V("rgba(0,0,0,0.35)")); c.fillRect(x * q + in + 5, y * q + in + 7, q - 2 * in, q - 2 * in); }
        for (int pass = 0; pass < 2; pass++)
            for (int y = 0; y < g.A; y++)
                for (int x = 0; x < g.L; x++) {
                    if (!M(x, y)) continue;
                    float x0 = x * q + in, y0 = y * q + in, x1 = (x + 1) * q - in, y1 = (y + 1) * q - in;
                    if (M(x - 1, y)) x0 = x * q; if (M(x + 1, y)) x1 = (x + 1) * q;
                    if (M(x, y - 1)) y0 = y * q; if (M(x, y + 1)) y1 = (y + 1) * q;
                    std::string base = muro;
                    if (pass == 0) {   // bordo scuro
                        c.fillStyle(V(sh(base, -0.55f)));
                        c.fillRect(x0 - 3, y0 - 3, x1 - x0 + 6, y1 - y0 + 6);
                    } else {
                        c.fillStyle(lg(0, y0, 0, y1, { sh(base, 0.25f), base, sh(base, -0.2f) }));
                        c.fillRect(x0, y0, x1 - x0, y1 - y0);
                        if (stile == 0) {   // foglie
                            for (int k = 0; k < 3; k++) {
                                float lx = x0 + rr() * (x1 - x0), ly = y0 + rr() * (y1 - y0);
                                c.beginPath(); c.ellipse(lx, ly, q * 0.12f, q * 0.06f, rr() * 3, 0, 6.3f); c.fillStyle(V(rgba(sh(base, rr() < 0.5f ? 0.35f : -0.25f), 0.8f))); c.fill();
                            }
                        } else if (stile == 1) {   // mattoni
                            c.strokeStyle(V(rgba(sh(base, -0.5f), 0.6f))); c.lineWidth(2);
                            for (float yy = y * q; yy < (y + 1) * q; yy += q / 3) { c.beginPath(); c.moveTo(x0, yy); c.lineTo(x1, yy); c.stroke(); }
                        } else if (stile == 2) {   // neon: solo il bordo luminoso
                            c.fillStyle(V(sh(base, -0.7f))); c.fillRect(x0 + 4, y0 + 4, x1 - x0 - 8, y1 - y0 - 8);
                        } else if (stile == 3) {
                            if (rr() < 0.5f) { c.beginPath(); c.arc(x0 + rr() * (x1 - x0), y0 + rr() * (y1 - y0), q * 0.1f, 0, 6.3f); c.fillStyle(V(rgba(sh(base, -0.3f), 0.6f))); c.fill(); }
                        } else if (stile == 4) {
                            c.fillStyle(V("rgba(255,255,255,0.35)")); c.fillRect(x0 + 3, y0 + 3, (x1 - x0) * 0.3f, 4);
                        } else if (stile == 5) {
                            c.strokeStyle(V(rgba(sh(base, -0.45f), 0.5f))); c.lineWidth(2);
                            for (float yy = y0 + 6; yy < y1; yy += 9) { c.beginPath(); c.moveTo(x0, yy); c.lineTo(x1, yy + 2); c.stroke(); }
                        }
                        // luce sul bordo in alto
                        if (!M(x, y - 1)) { c.fillStyle(V(rgba("#ffffff", stile == 2 ? 0.6f : 0.28f))); c.fillRect(x0, y0, x1 - x0, 3); }
                    }
                }
        // porta della casetta
        for (int y = 0; y < g.A; y++) for (int x = 0; x < g.L; x++)
            if (g.c[(size_t)y * g.L + x] == 4) { c.fillStyle(V("#ffd8f0")); c.fillRect(x * q, y * q + q * 0.42f, q, q * 0.16f); }
    });
}

}  // namespace sala
}  // namespace arcade

namespace arcade {
namespace sala {
using namespace arte;

static void Oggetto(K& c, const Persona& p, float hx, float hy, int anim) {
    const std::string& o = p.oggetto;
    float a = anim == 6 ? -0.9f : 0;
    c.save(); c.translate(hx, hy); c.rotate(a);
    if (o == "rullo") { Linea(c, 0, 0, 22, -52, 6, OL); Linea(c, 0, 0, 22, -52, 3, "#9aa0aa"); Rett(c, 2, -70, 46, 18, 8, "#3aa0ff"); }
    else if (o == "zappa") { Arto(c, -10, 30, 16, -70, 5, "#a8743a"); Poli(c, { 10, -78, 40, -72, 36, -60, 14, -66 }, "#aab4c0"); }
    else if (o == "lanterna") { Alone(c, 14, 6, 70, "#ffd890", 0.55f); Linea(c, 0, 0, 14, -8, 3, OL); Rett(c, 4, -8, 22, 28, 6, "#f0c040"); Rett(c, 8, -3, 14, 18, 4, "#fff8c0", false); }
    else if (o == "spada") { Poli(c, { 2, -6, 9, -2, 44, -82, 38, -86 }, "#e6eef8"); Arto(c, -9, 4, 13, -12, 5, "#a87d2a"); }
    else if (o == "arco") { c.beginPath(); c.arc(-10, 0, 44, -1.1f, 1.1f); c.strokeStyle(V(OL)); c.lineWidth(9); c.stroke(); c.strokeStyle(V("#a8743a")); c.lineWidth(5); c.stroke(); Linea(c, -10 + 44 * std::cos(-1.1f), 44 * std::sin(-1.1f), -10 + 44 * std::cos(1.1f), 44 * std::sin(1.1f), 2, "#f0f0f0"); }
    else if (o == "ampolla") { Alone(c, 6, -10, 36, "#7aff8a", 0.6f); Rett(c, 1, -34, 10, 14, 2, "#cde"); Tondo(c, 6, -12, 13, "#5ee07a"); }
    else if (o == "chiave") { Arto(c, 0, 0, 22, -46, 7, "#9aa4b0"); Tondo(c, 26, -54, 11, "#9aa4b0"); Tondo(c, 29, -60, 5, "#e8eef5", false); }
    else if (o == "scopino") { Linea(c, -4, 26, 8, -96, 5, "#6b4423"); for (float an = 0; an < TAU; an += 0.45f) Linea(c, 8, -104, 8 + std::cos(an) * 18, -104 + std::sin(an) * 18, 3, "#222"); Tondo(c, 8, -104, 6, "#444"); }
    else if (o == "spargifarina") { Rett(c, -2, -34, 22, 32, 6, "#eaeaea"); Tondo(c, 9, -38, 8, "#c0c0c0"); for (int i = 0; i < 3; i++) Tondo(c, 26.0f + i * 10, -50.0f - i * 8, 7, "#ffffff", false); }
    else if (o == "pala") { Arto(c, -8, 34, 10, -78, 6, "#a8743a"); Poli(c, { 16, -74, 36, -52, 26, -32, 2, -54 }, "#aab4c0"); }
    else if (o == "lancia") { Poli(c, { -26, 24, -18, 28, 80, -96, 74, -100 }, "#c8a060"); Poli(c, { 74, -100, 80, -96, 92, -122 }, "#e6eef8"); }
    else if (o == "ascia") { Arto(c, -6, 20, 16, -62, 6, "#a8743a"); Ovale(c, 22, -64, 18, 13, "#8a8f99", -0.5f); }
    else if (o == "fucile") { Rett(c, -8, -12, 62, 13, 4, "#3a3a40"); Rett(c, 2, -2, 10, 18, 3, "#6a4a2a"); Rett(c, 46, -14, 14, 6, 2, "#1a1a1a", false); }
    else if (o == "blaster") { Rett(c, -8, -12, 50, 16, 6, "#e8eef5"); Rett(c, 36, -10, 12, 12, 4, "#2ad8ff"); Alone(c, 54, -4, 18, "#5ad8ff", 0.8f); }
    else if (o == "coltello") { Poli(c, { 4, -6, 40, -20, 8, 4 }, "#e6eef8"); Arto(c, -6, 0, 6, -4, 5, "#333"); }
    else if (o == "granita") { Poli(c, { -6, -38, 28, -38, 22, 2, 0, 2 }, "rgba(220,240,255,0.85)"); Ovale(c, 11, -42, 17, 11, "#ff4a7a"); Ovale(c, 11, -50, 11, 7, "#ffd23a"); Linea(c, 15, -48, 26, -82, 4, "#3aa0ff"); }
    else if (o == "spruzzino") { Rett(c, -4, -28, 20, 30, 5, "#3fb34f"); Rett(c, 2, -40, 10, 12, 2, "#aaa"); }
    else if (o == "martello") { Arto(c, 0, 10, 0, -64, 7, "#c08a4a"); Rett(c, -26, -86, 52, 24, 6, "#b0bccc"); }
    else if (o == "lettera") { c.rotate(0.3f); Rett(c, -2, -14, 34, 24, 3, "#ffffff"); Linea(c, -2, -14, 15, 0, 2, OL); Linea(c, 32, -14, 15, 0, 2, OL); }
    else if (o == "bastone") { Arto(c, -6, 30, 10, -80, 6, "#8a5a2a"); Tondo(c, 10, -84, 10, "#6ad0ff"); }
    c.restore();
}

static void Cappello(K& c, const Persona& p, float hx, float hy, float R) {
    const std::string& h = p.cappello;
    const std::string& cc = p.coloreCappello;
    if (h.empty()) return;
    if (h == "carta") { Poli(c, { hx - R * 1.05f, hy - R * 0.45f, hx, hy - R * 1.75f, hx + R * 1.05f, hy - R * 0.45f }, "#f4f1e6"); Linea(c, hx - R * 0.4f, hy - R * 0.8f, hx + R * 0.2f, hy - R * 1.3f, 2, "#999"); }
    else if (h == "minatore" || h == "lavoro") {
        c.beginPath(); c.arc(hx, hy - R * 0.25f, R * 1.02f, PI_F, 0); c.closePath(); c.fillStyle(rg(hx - R * 0.3f, hy - R * 0.8f, 2, R * 1.2f, { sh(cc, 0.45f), cc, sh(cc, -0.3f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
        Rett(c, hx - R * 1.2f, hy - R * 0.32f, R * 2.4f, R * 0.22f, R * 0.1f, sh(cc, -0.08f));
        if (h == "minatore") { Tondo(c, hx + R * 0.1f, hy - R * 0.75f, R * 0.25f, "#fffbe0"); Alone(c, hx + R * 0.1f, hy - R * 0.75f, R * 0.7f, "#fff6a0", 0.6f); }
        else Rett(c, hx - R * 0.1f, hy - R * 1.2f, R * 0.2f, R * 0.9f, 4, sh(cc, -0.1f), false);
    } else if (h == "coloniale") { Ovale(c, hx, hy - R * 0.3f, R * 1.4f, R * 0.25f, "#d8c08a"); c.beginPath(); c.arc(hx, hy - R * 0.35f, R * 0.95f, PI_F, 0); c.closePath(); c.fillStyle(rg(hx, hy - R, 2, R, { "#f2e4b8", "#e3cf98", "#b8a070" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke(); Rett(c, hx - R * 0.95f, hy - R * 0.5f, R * 1.9f, R * 0.16f, 2, "#8a5a2b"); }
    else if (h == "cavaliere") {
        Rett(c, hx - R * 1.05f, hy - R * 1.25f, R * 2.1f, R * 2.2f, R * 0.85f, "#b8c4d4");
        Rett(c, hx - R * 0.8f, hy - R * 0.25f, R * 1.6f, R * 0.22f, 4, "#1a1e28");
        Linea(c, hx, hy - R * 1.2f, hx, hy + R * 0.9f, 3, "#7d8594");
        Poli(c, { hx, hy - R * 1.22f, hx + R * 0.3f, hy - R * 1.9f, hx + R * 0.8f, hy - R * 2.1f, hx + R * 0.55f, hy - R * 1.5f, hx + R * 0.15f, hy - R * 1.15f }, p.pennacchio);
    } else if (h == "cappuccio") {
        c.beginPath(); c.moveTo(hx - R * 1.25f, hy + R * 0.6f); c.quadraticCurveTo(hx - R * 1.3f, hy - R * 1.5f, hx, hy - R * 1.45f); c.quadraticCurveTo(hx + R * 1.3f, hy - R * 1.5f, hx + R * 1.25f, hy + R * 0.6f);
        c.quadraticCurveTo(hx + R * 0.9f, hy - R * 0.9f, hx, hy - R * 0.95f); c.quadraticCurveTo(hx - R * 0.9f, hy - R * 0.9f, hx - R * 1.25f, hy + R * 0.6f); c.closePath();
        c.fillStyle(rg(hx, hy - R, 2, R * 1.4f, { sh(cc, 0.3f), cc, sh(cc, -0.35f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
    } else if (h == "mago") { Poli(c, { hx - R * 0.85f, hy - R * 0.6f, hx + R * 0.15f, hy - R * 2.6f, hx + R * 0.85f, hy - R * 0.6f }, cc); Ovale(c, hx, hy - R * 0.58f, R * 1.35f, R * 0.25f, sh(cc, -0.15f)); Tondo(c, hx, hy - R * 1.5f, 5, "#ffe14a", false); Tondo(c, hx + R * 0.3f, hy - R * 1.0f, 4, "#ffe14a", false); }
    else if (h == "giullare") {
        Poli(c, { hx - R, hy - R * 0.5f, hx - R * 1.7f, hy - R * 1.6f, hx - R * 0.3f, hy - R * 0.9f, hx, hy - R * 1.6f, hx + R * 0.3f, hy - R * 0.9f, hx + R * 1.7f, hy - R * 1.6f, hx + R, hy - R * 0.5f }, cc);
        for (float x : { -1.7f, 0.0f, 1.7f }) Tondo(c, hx + R * x, hy - R * 1.6f, R * 0.17f, "#f0c040");
    } else if (h == "cilindro") { Ovale(c, hx, hy - R * 0.6f, R * 1.25f, R * 0.22f, "#222228"); Rett(c, hx - R * 0.72f, hy - R * 2.0f, R * 1.44f, R * 1.4f, 5, "#2b2b33"); Rett(c, hx - R * 0.72f, hy - R * 0.95f, R * 1.44f, R * 0.22f, 0, cc, false); }
    else if (h == "cuoco") { Rett(c, hx - R * 0.75f, hy - R * 1.2f, R * 1.5f, R * 0.7f, 6, "#ffffff"); for (float x : { -0.55f, 0.0f, 0.55f }) Tondo(c, hx + R * x, hy - R * (x == 0 ? 1.55f : 1.4f), R * 0.48f, "#ffffff"); }
    else if (h == "fascia" || h == "bandana") {
        Rett(c, hx - R * 1.03f, hy - R * 0.62f, R * 2.06f, R * 0.32f, R * 0.15f, cc);
        Poli(c, { hx - R * 0.95f, hy - R * 0.5f, hx - R * 1.6f, hy - R * 0.1f, hx - R * 1.5f, hy + R * 0.12f, hx - R * 0.9f, hy - R * 0.3f }, cc);
    } else if (h == "elmetto") { c.beginPath(); c.arc(hx, hy - R * 0.3f, R * 1.08f, PI_F, 0); c.closePath(); c.fillStyle(rg(hx - R * 0.3f, hy - R, 2, R * 1.2f, { sh(cc, 0.3f), cc, sh(cc, -0.35f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke(); Rett(c, hx - R * 1.2f, hy - R * 0.38f, R * 2.4f, R * 0.2f, 5, sh(cc, -0.2f)); }
    else if (h == "visiera") { c.beginPath(); c.arc(hx, hy - R * 0.15f, R * 1.1f, PI_F, 0); c.closePath(); c.fillStyle(rg(hx - R * 0.3f, hy - R, 2, R * 1.2f, { "#ffffff", "#e8eef5", "#9aa4b4" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke(); Rett(c, hx - R * 0.85f, hy - R * 0.28f, R * 1.7f, R * 0.45f, R * 0.2f, "#2ad8ff"); Lucido(c, hx - R * 0.4f, hy - R * 0.15f, R * 0.3f, R * 0.08f, 0, 0.8f); }
    else if (h == "basco") { Ovale(c, hx - R * 0.15f, hy - R * 0.95f, R * 1.05f, R * 0.38f, cc, -0.15f); Tondo(c, hx - R * 0.8f, hy - R * 0.8f, R * 0.12f, "#f0c040"); }
    else if (h == "berretto" || h == "pilota") { Poli(c, { hx - R * 0.8f, hy - R * 0.95f, hx + R * 0.8f, hy - R * 0.95f, hx + R * 0.65f, hy - R * 1.45f, hx - R * 0.65f, hy - R * 1.45f }, cc); Rett(c, hx - R * 0.82f, hy - R * 1.0f, R * 1.64f, R * 0.16f, 2, "#d8342a"); }
    else if (h == "postino") { c.beginPath(); c.arc(hx, hy - R * 0.5f, R * 0.98f, PI_F, 0); c.closePath(); c.fillStyle(rg(hx, hy - R, 2, R, { sh(cc, 0.3f), cc, sh(cc, -0.3f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke(); Poli(c, { hx + R * 0.2f, hy - R * 0.55f, hx + R * 1.55f, hy - R * 0.45f, hx + R * 1.45f, hy - R * 0.28f, hx + R * 0.2f, hy - R * 0.36f }, sh(cc, -0.25f)); Tondo(c, hx, hy - R * 1.1f, R * 0.14f, "#f0c040"); }
    else if (h == "gnomo") Poli(c, { hx - R, hy - R * 0.5f, hx + R * 0.2f, hy - R * 2.7f, hx + R, hy - R * 0.5f }, cc);
    else if (h == "corona") Poli(c, { hx - R * 0.8f, hy - R * 0.7f, hx - R * 0.8f, hy - R * 1.4f, hx - R * 0.4f, hy - R * 1.05f, hx, hy - R * 1.55f, hx + R * 0.4f, hy - R * 1.05f, hx + R * 0.8f, hy - R * 1.4f, hx + R * 0.8f, hy - R * 0.7f }, "#ffd23a");
    if (h == "pilota") { Rett(c, hx - R * 0.95f, hy - R * 0.55f, R * 1.9f, R * 0.3f, 6, "#6b4423"); Tondo(c, hx - R * 0.35f, hy - R * 0.4f, R * 0.26f, "#9fe0ff"); Tondo(c, hx + R * 0.35f, hy - R * 0.4f, R * 0.26f, "#9fe0ff"); }
}

void DipingiPersona(K& c, const Persona& p, int anim, float f) {
    float cx = 128, piedi = 246;
    float sw = std::sin(f * TAU);
    float H = 52;                         // raggio della testa
    float hx = cx + 4, hy = 84;           // centro della testa
    float spY = 140, anY = 196;           // spalle e anche
    float bob = anim == 1 ? std::fabs(sw) * -6 : anim == 4 ? -std::fabs(std::sin(f * TAU * 2)) * 10 : 0;
    if (anim == 7) { spY += 26; anY += 26; hy += 26; }
    c.save(); c.translate(0, bob);
    // gambe
    float lx1 = cx - 14, lx2 = cx + 14;
    float f1x = lx1, f1y = piedi - 8, f2x = lx2, f2y = piedi - 8, k1x = lx1, k1y = 222, k2x = lx2, k2y = 222;
    if (anim == 1) { f1x = cx - 10 + sw * 30; f2x = cx + 10 - sw * 30; f1y = piedi - 8 - std::max(0.0f, -sw) * 16; f2y = piedi - 8 - std::max(0.0f, sw) * 16; k1x = (lx1 + f1x) / 2 + 6; k2x = (lx2 + f2x) / 2 + 6; }
    else if (anim == 2) { f1x = cx - 34; f1y = 226; k1x = cx - 40; k1y = 206; f2x = cx + 30; f2y = 236; k2x = cx + 34; k2y = 214; }
    else if (anim == 3) { f1x = cx - 30; f2x = cx + 34; f1y = f2y = piedi - 14; }
    else if (anim == 5) { f1y = piedi - 8 - (sw > 0 ? 22 : 0); f2y = piedi - 8 - (sw > 0 ? 0 : 22); }
    else if (anim == 6) { f2x = cx + 52; f2y = 200; k2x = cx + 36; k2y = 196; }
    else if (anim == 7) { f1x = cx + 30; f2x = cx + 44; f1y = f2y = 240; k1x = cx + 28; k2x = cx + 40; k1y = k2y = 224; }
    std::string gamba = p.gambeNude ? p.pelle : (p.salopette.empty() ? p.pantaloni : p.salopette);
    Arto3(c, lx1, anY, k1x, k1y, f1x, f1y, 20 * p.grosso, sh(gamba, -0.1f));
    Ovale(c, f1x + 6, f1y + 4, 19, 10, sh(p.scarpe, -0.1f));
    // braccio dietro
    float ax = cx - 26, ay = spY + 8;
    float m1x = cx - 34 - sw * 18, m1y = 196, e1x = cx - 34, e1y = 172;
    if (anim == 2 || anim == 4) { m1x = cx - 48; m1y = 96; e1x = cx - 44; e1y = 128; }
    if (anim == 3) { m1x = cx - 56; m1y = 110; e1x = cx - 44; e1y = 130; }
    if (anim == 5) { m1x = cx - 22; m1y = sw > 0 ? 96 : 120; e1x = cx - 34; e1y = 130; }
    std::string br = p.braccia_nude ? p.pelle : p.maglia;
    Arto3(c, ax, ay, e1x, e1y, m1x, m1y, 15, sh(br, -0.15f));
    Tondo(c, m1x, m1y, 9, p.guanti.empty() ? sh(p.pelle, -0.1f) : sh(p.guanti, -0.1f));
    if (!p.scudo.empty()) { Ovale(c, m1x - 4, m1y, 26, 32, p.scudo); Tondo(c, m1x - 4, m1y, 8, "#f0c040"); }
    // gamba davanti
    Arto3(c, lx2, anY, k2x, k2y, f2x, f2y, 20 * p.grosso, gamba);
    Ovale(c, f2x + 6, f2y + 4, 19, 10, p.scarpe);
    // busto
    float bw = 30 * p.grosso;
    c.beginPath(); c.moveTo(cx - bw, spY); c.quadraticCurveTo(cx, spY - 10, cx + bw, spY); c.lineTo(cx + bw * 0.9f, anY + 6); c.quadraticCurveTo(cx, anY + 14, cx - bw * 0.9f, anY + 6); c.closePath();
    c.fillStyle(lg(cx - bw, spY, cx + bw, anY, { sh(p.maglia, 0.3f), p.maglia, sh(p.maglia, -0.3f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
    if (!p.gilet.empty()) { Poli(c, { cx - bw, spY + 2, cx - 6, spY + 6, cx - 8, anY + 4, cx - bw * 0.9f, anY + 4 }, p.gilet); Poli(c, { cx + bw, spY + 2, cx + 6, spY + 6, cx + 8, anY + 4, cx + bw * 0.9f, anY + 4 }, p.gilet);
        for (float yy : { spY + 26, spY + 44 }) Linea(c, cx - bw + 3, yy, cx + bw - 3, yy, 5, "rgba(230,240,240,0.9)"); }
    if (!p.salopette.empty()) {
        Rett(c, cx - bw * 0.7f, spY + 28, bw * 1.4f, anY - spY - 20, 6, p.salopette);
        Linea(c, cx - bw * 0.6f, spY + 30, cx - bw * 0.7f, spY + 2, 7, sh(p.salopette, -0.2f)); Linea(c, cx + bw * 0.6f, spY + 30, cx + bw * 0.7f, spY + 2, 7, sh(p.salopette, -0.2f));
        Tondo(c, cx - bw * 0.55f, spY + 34, 4, "#ffd21a"); Tondo(c, cx + bw * 0.55f, spY + 34, 4, "#ffd21a");
    }
    if (!p.cintura.empty()) Rett(c, cx - bw * 0.95f, anY - 6, bw * 1.9f, 10, 3, p.cintura);
    if (p.macchie) { Tondo(c, cx - 10, spY + 30, 6, "#3aa0ff", false); Tondo(c, cx + 12, spY + 46, 5, "#ff5a8a", false); Tondo(c, cx + 14, spY + 16, 4, "#ffd23a", false); }
    // testa
    float tx = hx, ty = hy;
    if (anim == 3) tx -= 6;
    if (p.stileCapelli == 1) Ovale(c, tx - H * 0.95f, ty + 6, 14, 34, p.capelli, 0.5f);
    if (p.stileCapelli == 2) Ovale(c, tx - H * 0.2f, ty + 16, H * 0.95f, H * 0.95f, p.capelli);
    Rett(c, cx - 8, spY - 14, 16, 16, 4, sh(p.pelle, -0.15f), false);
    Tondo(c, tx, ty, H, p.pelle);
    if (p.stileCapelli != 4) {
        c.beginPath(); c.arc(tx, ty - 4, H + 2, PI_F * 1.02f, PI_F * 1.98f);
        c.quadraticCurveTo(tx + H * 0.5f, ty - H * 0.25f, tx + H * 0.2f, ty - H * 0.5f); c.quadraticCurveTo(tx - H * 0.2f, ty - H * 0.2f, tx - H * 0.6f, ty - H * 0.35f); c.closePath();
        c.fillStyle(lg(tx, ty - H, tx, ty, { sh(p.capelli, 0.3f), p.capelli, sh(p.capelli, -0.3f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
        if (p.stileCapelli == 3) for (int i = -2; i <= 2; i++) Poli(c, { tx + i * 18.0f - 9, ty - H * 0.85f, tx + i * 18.0f, ty - H * 1.35f + std::abs(i) * 6, tx + i * 18.0f + 9, ty - H * 0.85f }, p.capelli);
    }
    if (p.cappello != "cavaliere") {
        float chiusi = anim == 3 ? 1.0f : 0.0f;
        Occhi(c, tx + 8, ty + 4, 40, 16, 0.5f, anim == 5 ? -0.8f : 0.0f, p.occhi, chiusi);
        if (p.ciglia) for (int s = -1; s <= 1; s += 2) Linea(c, tx + 8 + s * 20.0f + s * 9, ty - 9, tx + 8 + s * 20.0f + s * 16, ty - 15, 3, OL);
        Guance(c, tx + 8, ty + 26, 58, 9);
        Bocca(c, tx + 12, ty + 30, 20, anim == 3 ? 3 : anim == 4 || anim == 2 ? 1 : anim == 6 ? 4 : 0);
        if (p.baffi) Poli(c, { tx - 4, ty + 26, tx + 12, ty + 20, tx + 28, ty + 26, tx + 20, ty + 31, tx + 12, ty + 27, tx + 4, ty + 31 }, p.capelli);
        if (p.fuliggine) { Tondo(c, tx - 18, ty + 18, 6, "rgba(30,30,30,0.5)", false); Tondo(c, tx + 22, ty - 18, 5, "rgba(30,30,30,0.5)", false); }
    }
    Cappello(c, p, tx, ty, H);
    if (!p.sciarpa.empty()) { Rett(c, cx - 24, spY - 10, 48, 13, 6, p.sciarpa); Poli(c, { cx - 20, spY - 4, cx - 38, spY + 22, cx - 26, spY + 26, cx - 12, spY + 2 }, p.sciarpa); }
    // braccio davanti con l'oggetto
    float m2x = cx + 38 + sw * 18, m2y = 192, e2x = cx + 38, e2y = 170;
    if (anim == 2 || anim == 4) { m2x = cx + 50; m2y = 98; e2x = cx + 46; e2y = 128; }
    if (anim == 3) { m2x = cx + 58; m2y = 112; e2x = cx + 46; e2y = 132; }
    if (anim == 5) { m2x = cx + 22; m2y = sw > 0 ? 120 : 96; e2x = cx + 36; e2y = 130; }
    if (anim == 6) { m2x = cx + 66; m2y = 150; e2x = cx + 44; e2y = 160; }
    if (!p.oggetto.empty() && anim != 5 && anim != 3) { if (anim != 6 && anim != 2 && anim != 4) { m2x = cx + 44; m2y = 178; e2x = cx + 36; e2y = 166; } }
    if (!p.oggetto.empty() && anim != 5) Oggetto(c, p, m2x, m2y, anim);
    Arto3(c, cx + 24, spY + 8, e2x, e2y, m2x, m2y, 15, br);
    Tondo(c, m2x, m2y, 9, p.guanti.empty() ? p.pelle : p.guanti);
    c.restore();
}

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
