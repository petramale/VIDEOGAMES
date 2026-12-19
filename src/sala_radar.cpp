// RADAR VERDE: DUELLO DI CARRI - duello fra carri armati in prima persona a linee luminose (genere del carro vettoriale, 1980).
// Gioco originale di Mario Petramale - Elvantis.
//
// Dalla feritoia del carro Smeraldo si vede una pianura notturna con vulcani e luna: cubi e piramidi fanno da riparo.
// Il radar in alto mostra i nemici: carri Rospi, carri veloci Calabroni, i missili Saetta che arrivano a zig-zag e
// il Disco del mercante che vale tanti punti. Si gira il carro, si mira e si spara un colpo alla volta.
// Ogni livello finisce quando si sono abbattuti abbastanza carri.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { ROSPO, CALABRONE, SAETTA, DISCO, NTIPI };
const char* NOMI_N[NTIPI] = { "Rospo", "Calabrone", "Saetta", "Disco del mercante" };
const char* COL_N[NTIPI] = { "#5aff8a", "#ffd23a", "#ff5a5a", "#5af0ff" };
const int PUNTI_N[NTIPI] = { 1000, 3000, 2000, 5000 };
constexpr float WM = 9000;            // il mondo si avvolge ogni WM in x e in z
constexpr float FOC = 900, ORIZ = 600, OCCHIO = 46;

struct Mesh { std::vector<Vector3> v; std::vector<std::pair<int, int>> e; std::vector<std::vector<int>> f; };
struct Nem { int tipo; float x, z, h, t = 0, tiro = 3, giro = 0; bool via = false; };
struct Ost { int forma; float x, z, s, rot; };
struct Proiettile { float x, z, h, t = 0; bool nemico; bool via = false; };

Mesh Scatola(float w, float hgt, float l, float y0 = 0, float rast = 1) {   // rast < 1: la cima piu' stretta
    Mesh m;
    float a = w / 2, b = l / 2, a2 = a * rast, b2 = b * rast;
    m.v = { { -a, y0, -b }, { a, y0, -b }, { a, y0, b }, { -a, y0, b }, { -a2, y0 + hgt, -b2 }, { a2, y0 + hgt, -b2 }, { a2, y0 + hgt, b2 }, { -a2, y0 + hgt, b2 } };
    m.e = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
    m.f = { { 0, 1, 5, 4 }, { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 }, { 4, 5, 6, 7 } };
    return m;
}
void Unisci(Mesh& a, const Mesh& b) {
    int o = (int)a.v.size();
    for (auto& v : b.v) a.v.push_back(v);
    for (auto& e : b.e) a.e.push_back({ e.first + o, e.second + o });
    for (auto& f : b.f) { std::vector<int> g; for (int i : f) g.push_back(i + o); a.f.push_back(g); }
}

class Radar : public Sala {
public:
    const char* Nome() const override { return "radar"; }
    std::string Titolo() const override { return "Radar Verde: Duello di Carri"; }
    std::string NomeEroe() const override { return "Smeraldo"; }
    const char* Missione() const override { return "Abbatti i carri del Generale Ruggine nella pianura dei vulcani!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Su / giu': avanti e indietro.  Destra / sinistra: gira il carro",
                 "Spazio / A / clic: spara (un colpo alla volta, i ripari lo fermano)",
                 "Il radar in alto mostra dove sono i nemici: la scritta dice da che parte arrivano",
                 "Le Saette corrono a zig-zag: colpiscile presto. Il Disco del mercante non spara e vale tanto" };
    }
    json GeneralePredefinito() const override {
        return { { "linee", "#5aff8a" }, { "cielo", "#0a1a2a" }, { "suolo", "#0a2a1a" }, { "velocitaEroe", 520 }, { "giro", 1.5 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("linee", "Colore delle linee del carro e del mirino"), Cn("cielo", "Colore del cielo"), Cn("suolo", "Colore del suolo"),
                             N("velocitaEroe", "Velocita' del carro", 200, 1200, 10), N("giro", "Velocita' di giro (giri al secondo x 6)", 0.5, 4, 0.1, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "La Pianura dei Vulcani", "Il Campo delle Piramidi", "La Notte dei Calabroni", "Le Saette di Mezzanotte",
                                "La Valle Rossa", "Il Deserto di Vetro", "La Tempesta di Saette", "La Fortezza di Ruggine" };
        const char* lune[8] = { "#e8f0d0", "#f0d8a0", "#d0e8ff", "#ffd0d0", "#ffb07a", "#d8fff0", "#e0d0ff", "#ff9a7a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "carri", 5 + k }, { "insieme", 1 + k / 3 }, { "calabroni", std::min(0.6, 0.08 * k) }, { "saette", k < 2 ? 0.0 : std::min(0.5, 0.1 + 0.06 * k) },
                          { "ripari", 30 + 3 * k }, { "luna", lune[k] }, { "velocita", 1.0 + 0.04 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("carri", "Carri da abbattere", 1, 50, 1), N("insieme", "Nemici insieme", 1, 6, 1),
                             N("calabroni", "Probabilita' di un Calabrone (0..1)", 0, 1, 0.05, "%.2f"), N("saette", "Probabilita' di una Saetta (0..1)", 0, 1, 0.05, "%.2f"),
                             N("ripari", "Cubi e piramidi nella pianura", 0, 120, 1), Cn("luna", "Colore della luna") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Rospi, Calabroni, Saette e il Disco del mercante.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 20000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ra_sparo", "Sparo del carro" }, { "ra_tiro", "Sparo nemico" }, { "ra_scoppio", "Carro abbattuto" }, { "ra_riparo", "Colpo sul riparo" },
                 { "ra_radar", "Bip del radar" }, { "ra_saetta", "Arriva la Saetta" }, { "ra_motore", "Motore" }, { "ra_vetro", "Feritoia rotta" } };
    }
    void CreaSuoni() override {
        CreaSuono("ra_sparo", 0.35f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.35f, 2.2f) + 0.15f * Onda(0, (220 - 300 * t) * t) * Inviluppo(t, 0, 0.3f, 1.6f); });
        CreaSuono("ra_tiro", 0.3f, [](float t) { return 0.16f * Rumore() * Inviluppo(t, 0, 0.3f, 2.2f) + 0.08f * Onda(1, (500 - 600 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("ra_scoppio", 0.9f, [](float t) { return 0.36f * Rumore() * Inviluppo(t, 0, 0.9f, 1.6f) + 0.15f * Onda(0, (90 - 50 * t) * t) * Inviluppo(t, 0, 0.8f, 1.3f); });
        CreaSuono("ra_riparo", 0.2f, [](float t) { return 0.14f * Onda(2, 300 * t) * Inviluppo(t, 0, 0.2f, 2) + 0.1f * Rumore() * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("ra_radar", 0.12f, [](float t) { return 0.1f * Onda(0, 1320 * t) * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("ra_saetta", 0.8f, [](float t) { return 0.12f * Onda(3, (600 + 900 * std::fabs(std::sin(t * 20))) * t) * Inviluppo(t, 0, 0.8f, 1.2f); });
        CreaSuono("ra_motore", 0.3f, [](float t) { return 0.05f * Onda(1, 70 * t) * Inviluppo(t, 0.05f, 0.3f, 1); });
        CreaSuono("ra_vetro", 1.2f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 1.2f, 2.5f) + 0.12f * Onda(0, 2400 * t * (1 - t)) * Inviluppo(t, 0, 0.5f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Radar - Pianura notturna", 120, 8, "A4:2 C5:1 E5:1 D5:2 C5:1 B4:1 A4:2 E4:2 F4:1 A4:1 C5:1 B4:1 A4:1 G#4:1 E4:1 G#4:1 A4:4",
                    "A3:2 F3:2 D3:2 E3:2 A3:2 F3:2 D3:2 E3:2", "A1:1 A1:1 F1:1 F1:1 D1:1 D1:1 E1:1 E1:1", "K...S...K.K.S..."),
            Componi("Radar - Allarme", 150, 8, "E5:1 E5:1 D5:1 E5:1 G5:2 E5:2 D5:1 C5:1 B4:1 C5:1 D5:2 B4:2 C5:1 D5:1 E5:1 G5:1 F#5:1 D5:1 B4:1 F#4:1 E4:4",
                    "E3:1 G3:1 C3:1 E3:1 D3:1 F#3:1 B2:1 D#3:1", "E1:1 E2:1 C1:1 C2:1 D1:1 D2:1 B0:1 B1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Radar - Vulcani", 132, 8, "D5:2 F5:1 A5:1 G5:2 F5:1 E5:1 D5:2 A4:2 Bb4:1 D5:1 F5:1 E5:1 D5:1 C#5:1 A4:1 C#5:1 D5:4",
                    "D3:2 Bb2:2 G2:2 A2:2 D3:2 Bb2:2 G2:2 A2:2", "D1:1 D2:1 Bb0:1 Bb1:1 G0:1 G1:1 A0:1 A1:1", "K.h.S.h.K.hKS.hh"),
            Componi("Radar - Fortezza", 168, 8, "C5:1 Eb5:1 G5:1 C6:1 Bb5:1 G5:1 Ab5:2 F5:1 Ab5:1 C6:1 Eb6:1 D6:2 B5:2 C6:1 G5:1 Eb5:1 C5:1 D5:1 F5:1 B4:1 D5:1 C5:4",
                    "C3:1 Eb3:1 Ab2:1 C3:1 F2:1 Ab2:1 G2:1 B2:1", "C1:1 C2:1 Ab0:1 Ab1:1 F0:1 F1:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Nem> nem;
    std::vector<Ost> ost;
    std::vector<Proiettile> pro;
    Mesh mCarro, mCalab, mSaetta, mDisco, mCubo, mPiramide;
    float px = 0, pz = 0, ph = 0, tNasci = 2, tBip = 0, tMotore = 0, crepe = 0, rinculo = 0;
    int abbattuti = 0;
    float aggira = 0, latoAggira = 1;   // solo per il pilota
    Texture2D tVita{};
    std::string firma;

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        if (mCarro.v.empty()) {
            mCarro = Scatola(110, 34, 170, 0, 0.82f);
            Unisci(mCarro, Scatola(64, 28, 70, 34, 0.75f));
            { Mesh c = Scatola(10, 10, 90, 46); for (auto& v : c.v) v.z += 70; Unisci(mCarro, c); }
            mCalab = Scatola(80, 26, 200, 0, 0.6f);
            Unisci(mCalab, Scatola(40, 24, 60, 26, 0.6f));
            { Mesh c = Scatola(8, 8, 110, 34); for (auto& v : c.v) v.z += 80; Unisci(mCalab, c); }
            mSaetta = Scatola(40, 30, 160, 10, 0.3f);
            { Mesh c = Scatola(70, 4, 40, 22); for (auto& v : c.v) v.z -= 50; Unisci(mSaetta, c); }
            // disco: due coni
            mDisco.v.clear();
            for (int i = 0; i < 8; i++) { float a = i * PI_F / 4; mDisco.v.push_back({ std::cos(a) * 90, 60, std::sin(a) * 90 }); }
            mDisco.v.push_back({ 0, 100, 0 }); mDisco.v.push_back({ 0, 40, 0 });
            for (int i = 0; i < 8; i++) { mDisco.e.push_back({ i, (i + 1) % 8 }); mDisco.e.push_back({ i, 8 }); mDisco.e.push_back({ i, 9 }); mDisco.f.push_back({ i, (i + 1) % 8, 8 }); mDisco.f.push_back({ i, (i + 1) % 8, 9 }); }
            mCubo = Scatola(160, 160, 160);
            mPiramide.v = { { -110, 0, -110 }, { 110, 0, -110 }, { 110, 0, 110 }, { -110, 0, 110 }, { 0, 190, 0 } };
            mPiramide.e = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 0, 4 }, { 1, 4 }, { 2, 4 }, { 3, 4 } };
            mPiramide.f = { { 0, 1, 4 }, { 1, 2, 4 }, { 2, 3, 4 }, { 3, 0, 4 } };
        }
        std::string li = Esa(ColoreDi(Gen(), "linee", Hex(0x5aff8a)));
        if (li == firma && tVita.id) return;
        firma = li;
        Libera(tVita); tVita = Dipinto(128, 96, [&](K& c) {
            Rett(c, 10, 44, 108, 36, 10, sh(li, -0.35f));
            Rett(c, 36, 20, 50, 28, 8, li);
            Rett(c, 80, 28, 44, 8, 3, li);
            for (int i = 0; i < 5; i++) Tondo(c, 22 + i * 21.0f, 80, 8, "#1a2a1a");
            Lucido(c, 46, 28, 8, 4);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 31);
        ost.clear();
        int n = IntDi(Liv(), "ripari", 30);
        for (int i = 0; i < n; i++) {
            Ost o; o.forma = r.P(0.5f) ? 0 : 1; o.x = r.F(0, WM); o.z = r.F(0, WM); o.s = r.F(0.8f, 1.6f); o.rot = r.F(0, PI_F);
            if (std::hypot(DiffAvvolta(o.x, 0, WM), DiffAvvolta(o.z, 0, WM)) < 700) continue;
            ost.push_back(o);
        }
        px = 0; pz = 0; ph = 0;
        abbattuti = 0;
        Rinasci();
    }
    void Rinasci() override {
        nem.clear(); pro.clear();
        tNasci = 1.5f; crepe = 0; rinculo = 0;
        // via dai ripari
        for (int k = 0; k < 20 && Urta(px, pz, 120) >= 0; k++) { px += 260; }
    }
    void StatoExtra(json& j) const override { j["abbattuti"] = abbattuti; }
    void RipristinaExtra(const json& j) override { abbattuti = j.value("abbattuti", 0); }

    int Urta(float x, float z, float r) const {
        for (size_t i = 0; i < ost.size(); i++) {
            float dx = DiffAvvolta(x, ost[i].x, WM), dz = DiffAvvolta(z, ost[i].z, WM);
            if (dx * dx + dz * dz < (r + 100 * ost[i].s) * (r + 100 * ost[i].s)) return (int)i;
        }
        return -1;
    }
    float Rel(float a, float b) const { return DiffAvvolta(a, b, WM); }
    float AngoloVerso(float x, float z) const { return std::atan2(Rel(x, px), Rel(z, pz)); }
    void Nasci() {
        Nem n;
        float pc = NumDi(Liv(), "calabroni", 0.1f), ps = NumDi(Liv(), "saette", 0.0f);
        float u = caso.F();
        n.tipo = u < ps ? SAETTA : u < ps + pc ? CALABRONE : ROSPO;
        if (caso.P(0.08f)) n.tipo = DISCO;
        float a = ph + caso.F(-2.6f, 2.6f), d = n.tipo == SAETTA ? 2600.0f : caso.F(1800, 2600);
        n.x = Avvolgi(px + std::sin(a) * d, WM); n.z = Avvolgi(pz + std::cos(a) * d, WM);
        n.h = AngoloVerso(n.x, n.z) + PI_F;
        n.tiro = caso.F(2.5f, 4.0f);
        n.giro = caso.F(-1, 1);
        if (Urta(n.x, n.z, 120) >= 0 && n.tipo != SAETTA && n.tipo != DISCO) return;
        nem.push_back(n);
        if (n.tipo == SAETTA) { Suona("ra_saetta"); Scritta2("SAETTA IN ARRIVO!", { 960, 330 }, Hex(0xff7a7a), 40, 1.4f); }
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 520), vg = NumDi(Gen(), "giro", 1.5f);
        crepe = std::max(0.0f, crepe - dt);
        rinculo = std::max(0.0f, rinculo - dt * 3);
        // ---- il carro ----
        ph += p.x * vg * dt;
        ph = std::remainder(ph, 2 * PI_F);
        float av = -p.y * ve * dt * (p.y > 0 ? 0.7f : 1.0f);
        float nx = Avvolgi(px + std::sin(ph) * av, WM), nz = Avvolgi(pz + std::cos(ph) * av, WM);
        if (Urta(nx, nz, 70) < 0) { px = nx; pz = nz; } else if (av != 0) { rinculo = 0.4f; }
        if (std::fabs(av) > 0 || std::fabs(p.x) > 0.2f) { tMotore -= dt; if (tMotore <= 0) { tMotore = 0.28f; Suona("ra_motore"); } }
        // ---- sparo ----
        bool mio = false; for (auto& q : pro) if (!q.nemico) mio = true;
        if (p.fuocoP && !mio) {
            pro.push_back({ Avvolgi(px + std::sin(ph) * 90, WM), Avvolgi(pz + std::cos(ph) * 90, WM), ph, 0, false });
            Suona("ra_sparo"); rinculo = 0.5f;
        }
        // ---- nemici ----
        int insieme = std::max(1, IntDi(Liv(), "insieme", 1));
        int carri = 0; for (auto& n : nem) if (n.tipo != DISCO) carri++;
        if (carri < insieme) { tNasci -= dt; if (tNasci <= 0) { tNasci = caso.F(1.5f, 3.5f); Nasci(); } }
        tBip -= dt; if (tBip <= 0) { tBip = 1.2f; if (!nem.empty()) Suona("ra_radar"); }
        float tiri = 1.0f / (0.85f + 0.3f * regista.sfida);
        for (auto& n : nem) {
            if (n.via) continue;
            float v = vel * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f;
            n.t += dt;
            float verso = AngoloVerso(n.x, n.z);           // dal giocatore al nemico
            float mira = std::remainder(verso + PI_F, 2 * PI_F);   // dal nemico al giocatore
            float d = std::hypot(Rel(n.x, px), Rel(n.z, pz));
            float vv = 0, gir = 0;
            switch (n.tipo) {
            case ROSPO: case CALABRONE: {
                bool gira = d < 1500 && std::sin(n.t * 0.45f + n.giro * 3) > 0.2f;   // a tratti gira attorno al giocatore
                float voluto = mira + (d > 1400 ? std::sin(n.t * 0.5f + n.giro * 3) * 0.6f : 0) + (gira ? (n.giro > 0 ? 1.3f : -1.3f) : 0);
                float df = std::remainder(voluto - n.h, 2 * PI_F);
                gir = Clamp(df, -1.0f, 1.0f) * (n.tipo == CALABRONE ? 1.4f : 0.8f);
                vv = (d < 900 ? -150.0f : gira ? 200.0f : d > 1200 ? 240.0f : d < 900 ? -150.0f : 0) * (n.tipo == CALABRONE ? 1.8f : 1.0f);
                df = std::remainder(mira - n.h, 2 * PI_F);
                n.tiro -= dt;
                if (n.tiro <= 0 && std::fabs(df) < 0.12f && d < 2400 && d > 850) {
                    n.tiro = (n.tipo == CALABRONE ? 2.2f : 3.2f) * tiri * caso.F(0.8f, 1.3f);
                    pro.push_back({ Avvolgi(n.x + std::sin(n.h) * 100, WM), Avvolgi(n.z + std::cos(n.h) * 100, WM), n.h, 0, true });
                    Suona("ra_tiro");
                }
                break;
            }
            case SAETTA: {
                float voluto = mira + std::sin(n.t * 3) * (d > 500 ? 0.7f : 0.1f);
                gir = Clamp(std::remainder(voluto - n.h, 2 * PI_F), -1.0f, 1.0f) * 3.0f;
                vv = 700;
                if (d < 110) { Colpito(); return; }
                break;
            }
            default:   // disco: gira lontano e poi se ne va
                gir = 0.3f; vv = 300;
                if (n.t > 14) n.via = true;
                break;
            }
            n.h = std::remainder(n.h + gir * v * dt, 2 * PI_F);
            float ox = n.x, oz = n.z;
            n.x = Avvolgi(n.x + std::sin(n.h) * vv * v * dt, WM); n.z = Avvolgi(n.z + std::cos(n.h) * vv * v * dt, WM);
            if (n.tipo != SAETTA && n.tipo != DISCO && Urta(n.x, n.z, 90) >= 0) { n.x = ox; n.z = oz; n.h += 0.8f * dt * 3; }
            if (n.tipo != DISCO && d < 150) { n.x = ox; n.z = oz; }
        }
        // ---- proiettili ----
        for (auto& q : pro) {
            if (q.via) continue;
            q.t += dt;
            float sp = q.nemico ? 720 * vel : 1700;
            q.x = Avvolgi(q.x + std::sin(q.h) * sp * dt, WM); q.z = Avvolgi(q.z + std::cos(q.h) * sp * dt, WM);
            if (q.t > (q.nemico ? 3.0f : 1.8f)) { q.via = true; continue; }
            int o = Urta(q.x, q.z, 4);
            if (o >= 0) { q.via = true; Suona("ra_riparo"); Scintille(q.x, q.z); continue; }
            if (q.nemico) {
                if (std::hypot(Rel(q.x, px), Rel(q.z, pz)) < 80) { q.via = true; Colpito(); return; }
            } else {
                for (auto& n : nem) {
                    if (n.via) continue;
                    if (std::hypot(Rel(q.x, n.x), Rel(q.z, n.z)) < (n.tipo == DISCO ? 140.0f : 125.0f)) { q.via = true; Abbatti(n); break; }
                }
            }
        }
        pro.erase(std::remove_if(pro.begin(), pro.end(), [](const Proiettile& q) { return q.via; }), pro.end());
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Nem& n) { return n.via; }), nem.end());
        if (abbattuti >= std::max(1, IntDi(Liv(), "carri", 5))) { Completa(); return; }
        regista.Osserva(dt, 0.5f + 0.5f * std::sin(ph), 0.5f, p.fuoco);
    }
    struct Scheggia { float x, z, y, vx, vy, vz, t; Color c; };
    std::vector<Scheggia> schegge;
    void Scintille(float x, float z, Color c = WHITE, int n = 10) {
        for (int i = 0; i < n; i++) schegge.push_back({ x, z, 20, caso.F(-300, 300), caso.F(200, 600), caso.F(-300, 300), caso.F(0.6f, 1.2f), c });
    }
    void Abbatti(Nem& n) {
        n.via = true;
        Color col = ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0x5aff8a));
        Scintille(n.x, n.z, col, 40);
        Suona("ra_scoppio");
        int pt = IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]);
        Punti(pt, { 960, 420 }, Hex(0xffe066), 44);
        if (n.tipo != DISCO) abbattuti++;
        regista.Bersaglio();
    }
    void Colpito() {
        crepe = 2.0f;
        Suona("ra_vetro"); Scuoti(1.0f);
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        const Nem* b = nullptr; float best = 1e9f;
        for (auto& n : nem) {
            float d = std::hypot(Rel(n.x, px), Rel(n.z, pz)) * (n.tipo == SAETTA ? 0.3f : 1.0f);
            if (d < best) { best = d; b = &n; }
        }
        if (b) {
            float df = std::remainder(AngoloVerso(b->x, b->z) - ph, 2 * PI_F);
            p.x = Clamp(df * 4, -1.0f, 1.0f);
            float d = std::hypot(Rel(b->x, px), Rel(b->z, pz));
            bool libero = true;
            for (float s = 150; s < d - 100; s += 80) if (Urta(Avvolgi(px + std::sin(ph) * s, WM), Avvolgi(pz + std::cos(ph) * s, WM), 10) >= 0) { libero = false; break; }
            if (std::fabs(df) < 0.05f && libero) p.fuoco = p.fuocoP = true;
            if (!libero && aggira <= 0) { aggira = 2.2f; latoAggira = Hash01((unsigned)(tGioco * 10)) < 0.5f ? 1.0f : -1.0f; }
            if (aggira > 0) {   // aggira il riparo: di lato e avanti
                aggira -= 1.0f / 60;
                float voluto = AngoloVerso(b->x, b->z) + latoAggira * 1.3f;
                p.x = Clamp(std::remainder(voluto - ph, 2 * PI_F) * 4, -1.0f, 1.0f);
                p.y = -1;
                p.fuoco = p.fuocoP = false;
            } else if (d > 1600) p.y = -0.6f;
            else if (d < 800) p.y = 0.6f;
        }
        // schiva i colpi nemici che vengono verso di me: avanza o arretra
        for (auto& q : pro) if (q.nemico) {
            float dx = Rel(px, q.x), dz = Rel(pz, q.z), d = std::hypot(dx, dz);
            float dir = std::atan2(dx, dz);
            float scarto = std::remainder(dir - q.h, 2 * PI_F);
            if (d < 1500 && std::fabs(scarto) < 1.2f && std::fabs(std::sin(scarto)) * d < 170) {
                float lato = std::remainder(q.h - ph, 2 * PI_F);
                p.y = -1;   // avanti: se il colpo arriva di lato si esce dalla sua strada
                if (std::fabs(std::sin(lato)) <= 0.5f) { p.x = (std::remainder(dir - q.h, 2 * PI_F) > 0 ? 1.0f : -1.0f) * (std::cos(lato) > 0 ? 1.0f : -1.0f); p.fuoco = p.fuocoP = false; }   // di fronte o di dietro: curva
            }
        }
        // davanti un riparo: gira
        if (p.y < 0 && Urta(Avvolgi(px + std::sin(ph) * 160, WM), Avvolgi(pz + std::cos(ph) * 160, WM), 60) >= 0) { p.y = 0; if (std::fabs(p.x) < 0.3f) p.x = 1; }
        return p;
    }

    // ---------------- disegno ----------------
    // dal mondo alla vista del carro (x a destra, z in avanti)
    Vector3 Vista(float wx, float wy, float wz) const { return VistaRel(Rel(wx, px), wy, Rel(wz, pz)); }
    Vector3 VistaRel(float dx, float wy, float dz) const {
        float c = std::cos(ph), s = std::sin(ph);
        return { dx * c - dz * s, wy, dx * s + dz * c };
    }
    Vector2 Schermo(Vector3 v) const { float yy = ORIZ + std::sin(rinculo * 20) * rinculo * 6; return { 960 + v.x / v.z * FOC, yy - (v.y - OCCHIO) / v.z * FOC }; }
    void Linea3(Vector3 a, Vector3 b, float w, Color c) const {
        const float N = 30;
        if (a.z < N && b.z < N) return;
        if (a.z < N) { float t = (N - a.z) / (b.z - a.z); a = Vector3Lerp(a, b, t); }
        if (b.z < N) { float t = (N - b.z) / (a.z - b.z); b = Vector3Lerp(b, a, t); }
        LineaNeon(Schermo(a), Schermo(b), w, c);
    }
    static void Tri(Vector2 a, Vector2 b, Vector2 c, Color col) { DrawTriangle(a, b, c, col); DrawTriangle(a, c, b, col); }
    void DisegnaMesh(const Mesh& m, float wx, float wz, float h, float scala, float yAlza, Color linee, Color pieno) const {
        std::vector<Vector3> v;
        float c = std::cos(h), s = std::sin(h);
        float rx = Rel(wx, px), rz = Rel(wz, pz);
        for (auto& q : m.v) { float lx = q.x * scala, lz = q.z * scala; v.push_back(VistaRel(rx + lx * c + lz * s, q.y * scala + yAlza, rz - lx * s + lz * c)); }
        for (auto& f : m.f) {
            bool ok = true; for (int i : f) if (v[i].z < 40) ok = false;
            if (!ok) continue;
            Vector2 a = Schermo(v[f[0]]);
            for (size_t i = 1; i + 1 < f.size(); i++) Tri(a, Schermo(v[f[i]]), Schermo(v[f[i + 1]]), pieno);
        }
        float dist = 0; for (auto& q : v) dist += q.z; dist /= v.size();
        float w = Clamp(3600.0f / std::max(200.0f, dist), 1.5f, 6.0f);
        for (auto& e : m.e) Linea3(v[e.first], v[e.second], w, linee);
    }
    void Scena() override {
        PreparaGrafica();
        Color li = ColoreDi(Gen(), "linee", Hex(0x5aff8a)), cielo = ColoreDi(Gen(), "cielo", Hex(0x0a1a2a)), suolo = ColoreDi(Gen(), "suolo", Hex(0x0a2a1a));
        Color luna = ColoreDi(Liv(), "luna", Hex(0xe8f0d0));
        float oy = ORIZ + std::sin(rinculo * 20) * rinculo * 6;
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, HUD, 1920, (int)(oy - HUD), Mescola(cielo, BLACK, 0.4f), Mescola(cielo, li, 0.12f));
            DrawRectangleGradientV(0, (int)oy, 1920, (int)(1080 - oy), Mescola(suolo, BLACK, 0.3f), suolo);
            // stelle e luna, legate alla direzione
            float giro = ph / (2 * PI_F) * 5760;
            for (int i = 0; i < 120; i++) {
                float x = Avvolgi(Hash01(i * 5) * 5760 - giro, 5760);
                if (x > 1920) continue;
                float y = HUD + 10 + Hash01(i * 5 + 1) * (oy - HUD - 120);
                DrawCircleV({ x, y }, 1 + 1.5f * Hash01(i * 5 + 2), ConAlfa(WHITE, 0.4f + 0.5f * Hash01(i * 5 + 3)));
            }
            { float x = Avvolgi(1500 - giro, 5760); if (x < 2100) { Bagliore(x, 230, 160, ConAlfa(luna, 0.35f)); DrawCircleV({ x, 230 }, 56, luna); DrawCircleV({ x + 22, 214 }, 50, Mescola(cielo, BLACK, 0.3f)); } }
            // montagne e vulcani all'orizzonte (a linee)
            std::vector<Vector2> mm;
            for (int i = 0; i <= 96; i++) {
                float u = i * 60 + giro * 0.999f;
                float h = 60 + 70 * (0.5f + 0.5f * std::sin(u * 0.0031f)) + 40 * std::sin(u * 0.011f + 2);
                mm.push_back({ i * 60 - Avvolgi(giro, 60), oy - h });
            }
            Terreno(mm, oy, Mescola(cielo, BLACK, 0.2f), Mescola(cielo, BLACK, 0.2f));
            for (size_t k = 0; k + 1 < mm.size(); k++) LineaNeon(mm[k], mm[k + 1], 2.5f, ConAlfa(li, 0.75f));
            for (int vv = 0; vv < 3; vv++) {   // vulcani
                float x = Avvolgi(vv * 1920 + 600 - giro, 5760);
                if (x > 2100) continue;
                Vector2 a{ x - 180, oy }, b{ x - 40, oy - 230 }, c{ x + 40, oy - 230 }, d{ x + 180, oy };
                Tri(a, b, d, Mescola(cielo, BLACK, 0.3f)); Tri(b, c, d, Mescola(cielo, BLACK, 0.3f));
                LineaNeon(a, b, 3, li); LineaNeon(b, c, 3, li); LineaNeon(c, d, 3, li);
                for (int k = 0; k < 6; k++) {
                    float t = std::fmod(tempo * 0.6f + k * 0.37f + vv, 1.0f);
                    Vector2 q{ x + (Hash01(k + vv * 9) - 0.5f) * 160 * t, oy - 230 - 260 * t + 180 * t * t };
                    DrawCircleV(q, 4 * (1 - t) + 1, ConAlfa(Hex(0xff8a3a), 1 - t));
                }
            }
            // puntini sul suolo per sentire il movimento
            for (int i = -10; i <= 10; i++) for (int j = 1; j <= 14; j++) {
                float gx = std::floor(px / 300) * 300 + i * 300, gz = std::floor(pz / 300) * 300 + j * 300 - 1500;
                Vector3 v = Vista(gx, 0, gz);
                if (v.z < 80 || v.z > 4200) continue;
                Vector2 s = Schermo(v);
                if (s.y > oy + 2) DrawCircleV(s, 2 + 160 / v.z * 3, ConAlfa(li, 0.25f));
            }
        }
        // oggetti in ordine di distanza
        struct Cosa { float z; int k; int i; };
        std::vector<Cosa> cose;
        for (size_t i = 0; i < ost.size(); i++) { Vector3 v = Vista(ost[i].x, 0, ost[i].z); if (v.z > -300 && v.z < 7000) cose.push_back({ v.z, 0, (int)i }); }
        for (size_t i = 0; i < nem.size(); i++) { Vector3 v = Vista(nem[i].x, 0, nem[i].z); if (v.z > -300) cose.push_back({ v.z, 1, (int)i }); }
        std::sort(cose.begin(), cose.end(), [](const Cosa& a, const Cosa& b) { return a.z > b.z; });
        Color pieno = Mescola(cielo, BLACK, 0.55f);
        for (auto& c : cose) {
            if (c.k == 0) { auto& o = ost[c.i]; DisegnaMesh(o.forma ? mPiramide : mCubo, o.x, o.z, o.rot, o.s * 0.8f, 0, ConAlfa(li, 0.85f), pieno); }
            else {
                auto& n = nem[c.i];
                Color col = ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0x5aff8a));
                const Mesh& m = n.tipo == ROSPO ? mCarro : n.tipo == CALABRONE ? mCalab : n.tipo == SAETTA ? mSaetta : mDisco;
                DisegnaMesh(m, n.x, n.z, n.h, 1.5f, n.tipo == DISCO ? 30 + std::sin(n.t * 2) * 20 : n.tipo == SAETTA ? std::fabs(std::sin(n.t * 4)) * 20 : 0, col, pieno);
            }
        }
        for (auto& q : pro) {
            Vector3 a = Vista(q.x, 26, q.z), b = Vista(Avvolgi(q.x - std::sin(q.h) * 60, WM), 26, Avvolgi(q.z - std::cos(q.h) * 60, WM));
            Linea3(b, a, 5, q.nemico ? Hex(0xff7a5a) : Hex(0xffe14a));
            if (a.z > 40) { Vector2 s = Schermo(a); Bagliore(s.x, s.y, 2400 / a.z + 6, q.nemico ? Hex(0xff5a3a, 160) : Hex(0xffe14a, 160)); }
        }
        for (auto& s : schegge) {
            float dt = GetFrameTime();
            s.x = Avvolgi(s.x + s.vx * dt, WM); s.z = Avvolgi(s.z + s.vz * dt, WM); s.y = std::max(0.0f, s.y + s.vy * dt); s.vy -= 900 * dt; s.t -= dt;
            Vector3 a = Vista(s.x, s.y, s.z), b = Vista(Avvolgi(s.x - s.vx * 0.04f, WM), s.y - s.vy * 0.04f, Avvolgi(s.z - s.vz * 0.04f, WM));
            Linea3(b, a, 3, ConAlfa(s.c, Clamp(s.t, 0.0f, 1.0f)));
        }
        schegge.erase(std::remove_if(schegge.begin(), schegge.end(), [](const Scheggia& s) { return s.t <= 0; }), schegge.end());
        // feritoia: mirino e bordo
        LineaNeon({ 960, oy - 120 }, { 960, oy - 40 }, 3, li); LineaNeon({ 960, oy + 40 }, { 960, oy + 120 }, 3, li);
        LineaNeon({ 880, oy - 120 }, { 1040, oy - 120 }, 3, li); LineaNeon({ 880, oy + 120 }, { 1040, oy + 120 }, 3, li);
        LineaNeon({ 880, oy - 120 }, { 880, oy - 96 }, 3, li); LineaNeon({ 1040, oy - 120 }, { 1040, oy - 96 }, 3, li);
        LineaNeon({ 880, oy + 120 }, { 880, oy + 96 }, 3, li); LineaNeon({ 1040, oy + 120 }, { 1040, oy + 96 }, 3, li);
        DrawRectangleGradientV(0, 940, 1920, 140, ConAlfa(BLACK, 0), ConAlfa(BLACK, 0.7f));
        // radar
        Vector2 rc{ 960, HUD + 110 };
        DrawCircleV(rc, 96, ConAlfa(BLACK, 0.6f));
        DrawCircleLinesV(rc, 96, li); DrawCircleLinesV(rc, 48, ConAlfa(li, 0.4f));
        float sweep = tempo * 3;
        for (int k = 0; k < 14; k++) DrawLineEx(rc, { rc.x + std::sin(sweep - k * 0.04f) * 94, rc.y - std::cos(sweep - k * 0.04f) * 94 }, 3, ConAlfa(li, 0.5f * (1 - k / 14.0f)));
        DrawTriangle({ rc.x, rc.y - 8 }, { rc.x - 6, rc.y + 6 }, { rc.x + 6, rc.y + 6 }, li);
        for (auto& n : nem) {
            Vector3 v = Vista(n.x, 0, n.z);
            float d = std::hypot(v.x, v.z);
            if (d > 4000) continue;
            Vector2 q{ rc.x + v.x / 4000 * 92, rc.y - v.z / 4000 * 92 };
            DrawCircleV(q, 6, ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0x5aff8a)));
        }
        // avvisi
        if (!nem.empty() && !InMorte()) {
            const Nem* b = nullptr; float best = 1e9f;
            for (auto& n : nem) { float d = std::hypot(Rel(n.x, px), Rel(n.z, pz)); if (d < best) { best = d; b = &n; } }
            float df = std::remainder(AngoloVerso(b->x, b->z) - ph, 2 * PI_F);
            const char* s = std::fabs(df) < 0.5f ? "NEMICO DAVANTI" : std::fabs(df) > 2.4f ? "NEMICO ALLE SPALLE" : df > 0 ? "NEMICO A DESTRA" : "NEMICO A SINISTRA";
            Scritta(s, 960, HUD + 236, 28, ((int)(tempo * 3)) % 2 ? Hex(0xff7a5a) : li, 0);
        }
        // crepe della feritoia
        if (crepe > 0) {
            Color c = ConAlfa(WHITE, std::min(1.0f, crepe));
            Vector2 o{ 960, 560 };
            for (int i = 0; i < 14; i++) {
                float a = i * 0.45f + 0.2f, l = 0;
                Vector2 q = o;
                for (int k = 0; k < 5; k++) { a += (Hash01(i * 7 + k) - 0.5f) * 0.8f; l = 60 + 120 * Hash01(i * 11 + k); Vector2 n{ q.x + std::cos(a) * l, q.y + std::sin(a) * l }; DrawLineEx(q, n, 3, c); q = n; }
            }
        }
    }
    void HudExtra() override {
        int tot = std::max(1, IntDi(Liv(), "carri", 5));
        Scritta("CARRI", 430, 26, 22, Hex(0x8affa0), -1);
        Scritta(std::to_string(abbattuti) + " / " + std::to_string(tot), 430, 62, 28, WHITE, -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tVita, x, y, 0.28f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaRadar() { return std::unique_ptr<GiocoArcade>(new Radar()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaRadar() { return sala::CreaRadar(); }
}  // namespace arcade
