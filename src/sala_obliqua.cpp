// FORTEZZA OBLIQUA - volo in vista obliqua con l'altimetro fra muri e barriere elettriche (genere della fortezza isometrica, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Il caccia Cuneo vola dentro la Fortezza Obliqua vista di sbieco: muri con un varco, muretti da scavalcare, barriere
// elettriche da passare sopra o sotto. L'altimetro a sinistra e l'ombra sul pavimento dicono a che quota si vola.
// Cannoni, razzi che salgono, serbatoi di benzina (da colpire per fare il pieno) e antenne radar. Fra le due fortezze
// si combatte nello spazio contro i caccia nemici; in fondo aspetta il Colosso, il robot del Generale Ferrobaffo.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { CANNONE, RAZZO, SERBATOIO, RADAR, AEREO, COLOSSO, NTIPI };
const char* NOMI_N[NTIPI] = { "Cannone", "Razzo", "Serbatoio", "Radar", "Caccia nemico", "Colosso" };
const char* COL_N[NTIPI] = { "#5a6a8a", "#e8342a", "#3ab84a", "#d8d8e8", "#8a5ad8", "#c8902a" };
const int PUNTI_N[NTIPI] = { 200, 150, 300, 1000, 300, 5000 };
enum { VARCO, BASSO, BARRIERA };
constexpr float LW2 = 500;            // mezza larghezza del pavimento
constexpr float ZMAX = 380;
constexpr float F1 = 5200, SP = 8400, F2 = 13600, BOSS = 14400;   // inizio spazio, fine spazio, fine fortezza 2, colosso
const float FX = 0.866f, FY = -0.5f, LX = 0.6f, LY = 0.62f;       // direzioni a schermo: avanti, lato
constexpr float OXS = 520, OYS = 700;

struct Muro { int tipo; float x, a, b; };            // VARCO: a = centro del varco; BARRIERA: a = quota bassa della scarica
struct Ogg { int tipo; float x, y, z, vz = 0; int stato = 0; bool via = false; float t = 0; };
struct Colpo { float x, y, z, vx, vy, vz, vita; bool nemico; };

class Obliqua : public Sala {
public:
    const char* Nome() const override { return "obliqua"; }
    std::string Titolo() const override { return "Fortezza Obliqua"; }
    std::string NomeEroe() const override { return "Cuneo"; }
    const char* Missione() const override { return "Attraversa le fortezze e abbatti il Colosso del Generale Ferrobaffo!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Su / giu': sali e scendi (guarda l'altimetro a sinistra e l'ombra)",
                 "Destra / sinistra: spostati di lato.  Spazio / A / clic: spara",
                 "Passa nei varchi dei muri, sopra i muretti e sopra o sotto le barriere elettriche",
                 "Colpisci i serbatoi verdi per la benzina. Il Colosso va colpito al petto" };
    }
    json GeneralePredefinito() const override {
        return { { "scafo", "#e8eef5" }, { "ali", "#7a3fd5" }, { "vetro", "#2ad8ff" }, { "velocitaEroe", 520 }, { "consumo", 1.8 }, { "colpiColosso", 8 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scafo", "Colore dello scafo"), Cn("ali", "Colore delle ali"), Cn("vetro", "Colore del vetro"),
                             N("velocitaEroe", "Velocita' di lato e in quota", 200, 1000, 10), N("consumo", "Benzina consumata al secondo (%)", 0, 10, 0.1, "%.1f"),
                             N("colpiColosso", "Colpi per abbattere il Colosso", 1, 40, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "La Prima Fortezza", "Le Mura di Ferro", "Il Bastione Viola", "Le Barriere Ronzanti", "La Cittadella", "Il Forte delle Antenne", "Le Torri del Generale", "Il Cuore della Fortezza" };
        const char* pav[8] = { "#6a7a9a", "#7a6a5a", "#6a5a8a", "#5a7a7a", "#8a7a6a", "#5a6a5a", "#7a5a5a", "#4a4a6a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "avanzata", 330 + 15 * k }, { "muri", 7 + k }, { "cannoni", 8 + 2 * k }, { "razzi", 3 + k }, { "aerei", 10 + 2 * k },
                          { "tiri", std::max(0.8, 2.2 - 0.15 * k) }, { "pavimento", pav[k] }, { "velocita", 1.0 }, { "bonus", 2500 + 800 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("avanzata", "Velocita' di volo", 150, 700, 5), N("muri", "Muri e barriere per fortezza", 0, 30, 1), N("cannoni", "Cannoni per fortezza", 0, 40, 1),
                             N("razzi", "Razzi per fortezza", 0, 30, 1), N("aerei", "Caccia nemici nello spazio", 0, 60, 1), N("tiri", "Secondi fra un tiro e l'altro", 0.3, 6, 0.1, "%.1f"),
                             Cn("pavimento", "Colore della fortezza") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Bersagli", true, "Cannone, Razzo, Serbatoio, Radar, Caccia nemico e il Colosso.",
                                   json::array({ Tx("nome", "Nome"), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 20000, 5) }), NTIPI, NTIPI, "Bersaglio"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ob_sparo", "Sparo" }, { "ob_scoppio", "Esplosione" }, { "ob_pieno", "Pieno di benzina" }, { "ob_muro", "Colpo sul muro" },
                 { "ob_razzo", "Razzo che parte" }, { "ob_colosso", "Il Colosso" }, { "ob_scarica", "Barriera elettrica" } };
    }
    void CreaSuoni() override {
        CreaSuono("ob_sparo", 0.1f, [](float t) { return 0.13f * Onda(1, (1600 - 7000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("ob_scoppio", 0.5f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.5f, 2) + 0.12f * Onda(0, (140 - 90 * t) * t) * Inviluppo(t, 0, 0.4f, 1.4f); });
        CreaSuono("ob_pieno", 0.5f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 8)); return 0.18f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("ob_muro", 0.08f, [](float t) { return 0.1f * Rumore() * Inviluppo(t, 0, 0.08f, 2); });
        CreaSuono("ob_razzo", 0.6f, [](float t) { return 0.16f * Rumore() * Inviluppo(t, 0, 0.6f, 1.4f) + 0.06f * Onda(1, (200 + 700 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("ob_colosso", 1.0f, [](float t) { return 0.26f * Onda(3, (110 + 20 * std::sin(t * 18)) * t) * Inviluppo(t, 0, 1.0f, 1.2f); });
        CreaSuono("ob_scarica", 0.3f, [](float t) { return 0.08f * Rumore() * Onda(3, 120 * t) * Inviluppo(t, 0, 0.3f, 1.2f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Obliqua - Tema", 142, 8, "C5:1 G4:1 C5:1 Eb5:1 D5:2 C5:1 Bb4:1 G4:2 Bb4:1 C5:1 Eb5:1 G5:1 F5:2 Eb5:1 D5:1 C5:1 Bb4:1 G4:1 Bb4:1 C5:4",
                    "C4:1 Eb4:1 G3:1 Bb3:1 Ab3:1 C4:1 G3:1 B3:1", "C2:1 C3:1 G1:1 G2:1 Ab1:1 Ab2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Obliqua - Dentro le mura", 156, 8, "G5:1 F5:1 Eb5:1 D5:1 Eb5:1 G5:1 C6:2 Bb5:1 Ab5:1 G5:1 F5:1 G5:2 D5:2 Eb5:1 F5:1 G5:1 Bb5:1 Ab5:1 G5:1 F5:1 D5:1 C5:4",
                    "C4:1 Eb4:1 Bb3:1 D4:1 Ab3:1 C4:1 G3:1 B3:1", "C2:1 C3:1 Bb1:1 Bb2:1 Ab1:1 Ab2:1 G1:1 G2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Obliqua - Spazio aperto", 118, 8, "E5:2 B5:2 A5:1 G5:1 F#5:2 G5:1 A5:1 B5:2 E5:2 D5:2 C5:1 B4:1 A4:2 B4:1 C5:1 D5:1 F#5:1 E5:4",
                    "E4:2 C4:2 D4:2 B3:2 E4:2 A3:2 B3:2 E4:2", "E2:1 C2:1 D2:1 B1:1 E2:1 A1:1 B1:1 E2:1", "K.h.S.h.K.hKS.hh"),
            Componi("Obliqua - Il Colosso", 172, 8, "A4:1 A4:1 C5:1 A4:1 D5:1 C5:1 A4:1 E5:1 F5:1 E5:1 D5:1 C5:1 D5:2 A4:2 Bb4:1 C5:1 D5:1 F5:1 E5:1 C5:1 G#4:1 B4:1 A4:4",
                    "A3:1 C4:1 D3:1 F3:1 Bb3:1 D4:1 E3:1 G#3:1", "A1:1 A2:1 D1:1 D2:1 Bb1:1 Bb2:1 E1:1 E2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Muro> muri;
    std::vector<Ogg> ogg;
    std::vector<Colpo> colpi;
    float camX = 0, ey = 0, ez = 150, benzina = 100, tTiro = 0, tAereo = 0, tRiserva = 0;
    float colY = 0, colVita = 8, tColosso = 3; bool colossoVivo = true;
    Texture2D tNave{}, tAereo0{};
    std::string firma;
    float EX() const { return camX + 420; }

    Vector2 S(float x, float y, float z) const { return { OXS + (x - camX) * FX + y * LX, OYS + (x - camX) * FY + y * LY - z }; }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xe8eef5))), al = Esa(ColoreDi(Gen(), "ali", Hex(0x7a3fd5))), ve = Esa(ColoreDi(Gen(), "vetro", Hex(0x2ad8ff)));
        std::string ca = Esa(ColoreDi(Elem("nemici", AEREO), "colore", Hex(0x8a5ad8)));
        std::string f = sc + al + ve + ca;
        if (f == firma && tAereo0.id) return;
        firma = f;
        Libera(tNave); tNave = Dipinto(256, 160, [&](K& c) { PosaMezzo(c, mezzi::CUNEO, sc, al, ve, 128, 80, 200, 330, 38); });
        Libera(tAereo0); tAereo0 = Dipinto(256, 160, [&](K& c) { PosaMezzo(c, mezzi::CACCIA_STELLARE, ca, "#5a5a70", "#ff5a5a", 128, 80, 200, 150, 38); });
    }
    // la stessa faccia, coperta di materia: u e v dicono quanta ne prende
    static void Faccia(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col, float u0, float u1, float v0, float v1, int mat = materia::METALLO) {
        rlSetTexture(materia::Di(mat).id); rlBegin(RL_QUADS); col = Mescola(col, WHITE, 0.25f); rlColor4ub(col.r, col.g, col.b, 255); const float K = 420; Vector2 p[4] = { a, b, c, d }; float u[4] = { u0, u1, u1, u0 }, v[4] = { v0, v0, v1, v1 }; bool gira = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0;
        for (int k = 0; k < 4; k++) { int i = gira ? 3 - k : k; rlTexCoord2f(u[i] / K, v[i] / K); rlVertex2f(p[i].x, p[i].y); } rlEnd(); rlSetTexture(0);
    }
    void Quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) {
        DrawTriangle(a, b, c, col); DrawTriangle(a, c, b, col); DrawTriangle(a, c, d, col); DrawTriangle(a, d, c, col);
    }
    // scatola: si vedono il tetto, la faccia verso chi guarda (x0) e il fianco (y1)
    void Scatola(float x0, float x1, float y0, float y1, float z0, float z1, Color col) {
        Color top = Mescola(col, WHITE, 0.25f), fr = col, si = Mescola(col, BLACK, 0.3f), bordo = Mescola(col, BLACK, 0.6f);
        Faccia(S(x0, y0, z0), S(x0, y1, z0), S(x0, y1, z1), S(x0, y0, z1), fr, y0, y1, -z0, -z1);
        Faccia(S(x0, y1, z0), S(x1, y1, z0), S(x1, y1, z1), S(x0, y1, z1), si, x0, x1, -z0, -z1);
        Faccia(S(x0, y0, z1), S(x0, y1, z1), S(x1, y1, z1), S(x1, y0, z1), top, y0, y1, x0, x1);
        DrawLineEx(S(x0, y0, z1), S(x0, y1, z1), 2, bordo); DrawLineEx(S(x0, y1, z1), S(x1, y1, z1), 2, bordo); DrawLineEx(S(x0, y1, z0), S(x0, y1, z1), 2, bordo);
        DrawLineEx(S(x0, y0, z1), S(x1, y0, z1), 2, bordo); DrawLineEx(S(x1, y0, z1), S(x1, y1, z1), 2, bordo);
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 28);
        muri.clear(); ogg.clear();
        int nm = std::max(0, IntDi(Liv(), "muri", 7)), nc = std::max(0, IntDi(Liv(), "cannoni", 8)), nr = std::max(0, IntDi(Liv(), "razzi", 3));
        for (int f = 0; f < 2; f++) {
            float x0 = f == 0 ? 900.0f : SP + 700, x1 = f == 0 ? F1 - 300 : F2 - 300;
            muri.push_back({ VARCO, x0, 0, 0 });   // l'ingresso
            for (int i = 0; i < nm; i++) {
                Muro m; m.x = x0 + (x1 - x0) * (i + 1) / (nm + 1); m.tipo = r.I(0, 2);
                if (m.tipo == VARCO) m.a = r.F(-LW2 + 160, LW2 - 160);
                if (m.tipo == BARRIERA) m.a = r.P(0.5f) ? r.F(60, 110) : r.F(190, 240);
                muri.push_back(m);
            }
            auto Libero = [&](float x) { for (auto& m : muri) if (std::fabs(m.x - x) < 160) return false; return true; };
            for (int i = 0; i < nc + nr + 6; i++) {
                Ogg o; o.x = r.F(x0 + 300, x1); if (!Libero(o.x)) continue;
                o.y = r.F(-LW2 + 70, LW2 - 70); o.z = 0;
                o.tipo = i < nc ? CANNONE : i < nc + nr ? RAZZO : (i % 3 ? SERBATOIO : RADAR);
                o.t = r.F() * 3;
                ogg.push_back(o);
            }
        }
        colossoVivo = true; colVita = (float)std::max(1, IntDi(Gen(), "colpiColosso", 8)); colY = 0; tColosso = 3;
        camX = 0;
        Rinasci();
    }
    void Rinasci() override {
        // si riparte dall'inizio della zona (fortezza 1, spazio, fortezza 2 o colosso)
        float inizi[4] = { 0, F1 - 200, SP, F2 - 400 };
        float best = 0; for (float v : inizi) if (v <= camX + 1) best = v;
        camX = best;
        ey = 0; ez = 150; benzina = 100; colpi.clear(); tAereo = 1;
        ogg.erase(std::remove_if(ogg.begin(), ogg.end(), [](const Ogg& o) { return o.tipo == AEREO || (o.tipo == RAZZO && o.stato == 1); }), ogg.end());
    }
    void StatoExtra(json& j) const override { (void)j; }

    // ---------------- gioco ----------------
    bool Fortezza(float x) const { return x < F1 || (x > SP && x < F2 + 2000); }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 520);
        float av = NumDi(Liv(), "avanzata", 330);
        bool arena = camX >= BOSS - 1100 && colossoVivo;
        float xPrima = EX();
        if (!arena) camX += av * dt;
        ey = Clamp(ey + p.x * ve * dt, -LW2 + 50, LW2 - 50);
        ez = Clamp(ez - p.y * ve * 0.7f * dt, 20.0f, ZMAX);
        float ex = EX();
        // ---- benzina ----
        benzina -= NumDi(Gen(), "consumo", 1.8f) * dt;
        if (benzina < 20) { tRiserva -= dt; if (tRiserva <= 0) { tRiserva = 1.2f; Suona("ob_scarica"); } }
        if (benzina <= 0) { benzina = 0; ez -= 160 * dt; if (ez <= 22) { Schianto(); return; } }
        // ---- muri ----
        for (auto& m : muri) {
            if (!(m.x >= xPrima - 40 && m.x <= ex + 40)) continue;
            bool ok = true;
            if (m.tipo == VARCO) ok = std::fabs(ey - m.a) < 120 && ez < 170;
            else if (m.tipo == BASSO) ok = ez > 160;
            else ok = ez + 16 < m.a || ez - 16 > m.a + 90;
            if (!ok) { if (m.tipo == BARRIERA) Suona("ob_scarica"); Schianto(); return; }
        }
        // ---- spari ----
        tTiro -= dt;
        int miei = 0; for (auto& c : colpi) if (!c.nemico) miei++;
        if (p.fuoco && tTiro <= 0 && miei < 4) { tTiro = 0.15f; colpi.push_back({ ex + 50, ey, ez, av + 1400, 0, 0, 0.7f, false }); Suona("ob_sparo"); }
        // ---- aerei nello spazio ----
        if (!Fortezza(ex + 1500) && ex < SP) {
            tAereo -= dt;
            if (tAereo <= 0) { tAereo = 18.0f / std::max(1, IntDi(Liv(), "aerei", 10)) * 1.6f; Ogg o; o.tipo = AEREO; o.x = ex + 2200; o.y = caso.F(-LW2 + 80, LW2 - 80); o.z = caso.F(60, ZMAX - 30); o.t = caso.F() * 3; ogg.push_back(o); }
        }
        // ---- oggetti ----
        float tiri = NumDi(Liv(), "tiri", 2.0f) / (0.85f + 0.3f * regista.sfida);
        for (auto& o : ogg) {
            if (o.via) continue;
            float v = vel * NumDi(Elem("nemici", o.tipo), "velocita", 100) / 100.0f;
            float dx = o.x - ex;
            if (dx < -500) { o.via = true; continue; }
            if (dx > 2400) continue;
            o.t += dt;
            if (o.tipo == CANNONE && dx > 200 && dx < 1500) {
                if (std::fmod(o.t, tiri * 2) < dt) { float d = std::max(1.0f, std::sqrt(dx * dx + (ey - o.y) * (ey - o.y))); float vt = 420 * v; colpi.push_back({ o.x - 30, o.y, 50, -dx / d * vt - av * 0.2f, (ey - o.y) / d * vt, (ez - 50) / d * vt, 3, true }); }
            }
            if (o.tipo == RAZZO) {
                if (o.stato == 0 && dx < 900 && dx > 150 && caso.P(dt * 1.5f)) { o.stato = 1; o.vz = 260 * v; Suona("ob_razzo"); }
                if (o.stato == 1) { o.z += o.vz * dt; if (o.z > 600) o.via = true; }
            }
            if (o.tipo == AEREO) {
                o.x -= 260 * v * dt;
                o.y += std::sin(o.t * 1.7f) * 140 * dt; o.z = Clamp(o.z + std::cos(o.t * 1.3f) * 60 * dt, 40.0f, ZMAX);
                if (std::fmod(o.t, tiri * 1.5f) < dt && dx > 300) { float d = std::max(1.0f, dx); colpi.push_back({ o.x - 50, o.y, o.z, -500 * v - av, (ey - o.y) / d * 400, (ez - o.z) / d * 400, 3, true }); }
            }
            // urto
            float hx, hy, hz0, hz1; Dim(o, hx, hy, hz0, hz1);
            if (std::fabs(dx) < hx + 40 && std::fabs(o.y - ey) < hy + 30 && ez + 16 > hz0 && ez - 16 < hz1) { Schianto(); return; }
        }
        ogg.erase(std::remove_if(ogg.begin(), ogg.end(), [](const Ogg& o) { return o.via; }), ogg.end());
        // ---- il Colosso ----
        if (arena) {
            float cx = BOSS;
            tColosso -= dt;
            colY += std::sin(tempo * 0.8f) * 180 * dt;
            if (tColosso <= 0) { tColosso = 2.2f / (0.85f + 0.3f * regista.sfida); float dx = cx - ex; colpi.push_back({ cx - 60, colY, 230, -dx / 2.6f, (ey - colY) / 2.6f, (ez - 230) / 2.6f, 4, true }); Suona("ob_colosso"); }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.vita <= 0) continue;
            c.x += c.vx * dt; c.y += c.vy * dt; c.z += c.vz * dt; c.vita -= dt;
            if (c.nemico) {
                if (std::fabs(c.x - ex) < 40 && std::fabs(c.y - ey) < 36 && std::fabs(c.z - ez) < 26) { Schianto(); return; }
                if (c.z < 0) c.vita = 0;
                continue;
            }
            for (auto& m : muri) {
                if (std::fabs(c.x - m.x) > 30) continue;
                bool passa = m.tipo == VARCO ? (std::fabs(c.y - m.a) < 120 && c.z < 170) : m.tipo == BASSO ? c.z > 150 : (c.z < m.a || c.z > m.a + 90);
                if (!passa) { c.vita = 0; Suona("ob_muro"); part.Esplosione(S(c.x, c.y, c.z), Hex(0xffe14a), 6, 160, 4, 0.3f); break; }
            }
            if (c.vita <= 0) continue;
            for (auto& o : ogg) {
                if (o.via) continue;
                float hx, hy, hz0, hz1; Dim(o, hx, hy, hz0, hz1);
                if (std::fabs(c.x - o.x) < hx + 30 && std::fabs(c.y - o.y) < hy + 20 && c.z > hz0 - 20 && c.z < hz1 + 20) { c.vita = 0; Colpisci(o); break; }
            }
            if (c.vita > 0 && colossoVivo && c.x > BOSS - 60 && std::fabs(c.y - colY) < 90 && c.z > 170 && c.z < 300) {
                c.vita = 0; colVita -= 1; Suona("ob_muro"); part.Esplosione(S(BOSS - 60, colY, 230), Hex(0xffd23a), 14, 260, 6, 0.5f);
                if (colVita <= 0) {
                    colossoVivo = false; Suona("ob_scoppio"); Scuoti(1.0f);
                    for (int i = 0; i < 6; i++) part.Esplosione(S(BOSS + Vis(-80, 80), colY + Vis(-80, 80), Vis(50, 350)), i % 2 ? Hex(0xffd23a) : Hex(0xff6a2a), 30, 500, 8, 1.1f);
                    Punti(IntDi(Elem("nemici", COLOSSO), "punti", 5000), S(BOSS, colY, 400), Hex(0xffe066), 56);
                }
            }
            if (c.vita > 0 && c.x > BOSS + 200) c.vita = 0;
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.vita <= 0; }), colpi.end());
        if (!colossoVivo) { Completa(); return; }
        regista.Osserva(dt, (ey + LW2) / (2 * LW2), ez / ZMAX, p.fuoco);
    }
    void Dim(const Ogg& o, float& hx, float& hy, float& z0, float& z1) const {
        switch (o.tipo) {
        case CANNONE: hx = 40; hy = 40; z0 = 0; z1 = 60; break;
        case RAZZO: hx = 20; hy = 20; z0 = o.z; z1 = o.z + 110; break;
        case SERBATOIO: hx = 34; hy = 34; z0 = 0; z1 = 80; break;
        case RADAR: hx = 40; hy = 40; z0 = 0; z1 = 110; break;
        default: hx = 50; hy = 50; z0 = o.z - 24; z1 = o.z + 24; break;
        }
    }
    void Colpisci(Ogg& o) {
        o.via = true;
        float hx, hy, z0, z1; Dim(o, hx, hy, z0, z1);
        Vector2 q = S(o.x, o.y, (z0 + z1) / 2);
        part.Esplosione(q, ColoreDi(Elem("nemici", o.tipo), "colore", Hex(0x5a6a8a)), 22, 340, 6, 0.7f);
        part.Esplosione(q, Hex(0xffd23a), 12, 240, 5, 0.5f);
        Punti(IntDi(Elem("nemici", o.tipo), "punti", PUNTI_N[o.tipo]), { q.x, q.y - 40 }, Hex(0xffe066), 30);
        if (o.tipo == SERBATOIO) { benzina = std::min(100.0f, benzina + 30); Suona("ob_pieno"); Scritta2("BENZINA!", { q.x, q.y - 80 }, Hex(0x8affa0), 30, 0.9f); }
        else Suona("ob_scoppio");
        regista.Bersaglio();
    }
    void Schianto() {
        Vector2 q = S(EX(), ey, ez);
        part.Esplosione(q, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione(q, ColoreDi(Gen(), "ali", Hex(0x7a3fd5)), 30, 400, 7, 1.0f);
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float ex = EX();
        float ty = ey, tz = 150;
        // il prossimo ostacolo
        const Muro* m = nullptr;
        for (auto& w : muri) if (w.x > ex - 30 && w.x < ex + 900 && (!m || w.x < m->x)) m = &w;
        bool vincolo = false;
        if (m) {
            vincolo = true;
            if (m->tipo == VARCO) { ty = m->a; tz = 90; }
            else if (m->tipo == BASSO) tz = 260;
            else tz = m->a > 150 ? std::max(40.0f, m->a - 70) : std::min(ZMAX - 10, m->a + 160);
        }
        // bersagli
        const Ogg* b = nullptr;
        for (auto& o : ogg) {
            if (o.via || o.x < ex + 250 || o.x > ex + 1300) continue;
            if (o.tipo == SERBATOIO && benzina > 85) continue;
            if (!b || (o.tipo == SERBATOIO && b->tipo != SERBATOIO) || o.x < b->x) b = &o;
        }
        if (b && !(m && m->x < b->x && m->tipo == VARCO)) {
            if (!vincolo || m->x > b->x) { ty = b->y; float h0, h1, hx, hy; Dim(*b, hx, hy, h0, h1); tz = Clamp((h0 + h1) / 2, 30.0f, ZMAX); }
        }
        if (camX >= BOSS - 1100 && colossoVivo) { ty = colY; tz = 235; }
        // schiva i colpi e i razzi
        for (auto& c : colpi) if (c.nemico && c.x > ex - 40 && c.x < ex + 500 && std::fabs(c.y - ey) < 80 && std::fabs(c.z - ez) < 60) { tz = ez > 180 ? ez - 120 : ez + 120; }
        for (auto& o : ogg) if (o.tipo == RAZZO && o.stato == 1 && o.x > ex - 60 && o.x < ex + 300 && std::fabs(o.y - ey) < 90) ty = ey + (o.y > ey ? -180 : 180);
        if (std::fabs(ty - ey) > 10) p.x = Clamp((ty - ey) / 60, -1.0f, 1.0f);
        if (std::fabs(tz - ez) > 8) p.y = Clamp(-(tz - ez) / 50, -1.0f, 1.0f);
        p.fuoco = p.fuocoP = true;
        return p;
    }

    // ---------------- disegno ----------------
    struct Pezzo { float chiave; int tipo; int i; };
    void Scena() override {
        PreparaGrafica();
        Color pav = ColoreDi(Liv(), "pavimento", Hex(0x6a7a9a));
        float ex = EX();
        if (!SfondoProprio()) {
            Nebulosa(Hex(0x05031a), Hex(0x1a1040), ConAlfa(Mescola(pav, Hex(0x7a4ad8), 0.5f), 0.8f), camX * 0.6f, tempo);
            Stelle(camX * 0.5f, -camX * 0.25f, tempo, 240);
            Pianeta(1620, 300, 150, Hex(0xc890e8), 1, 5 + livello, 2.0f);
        }
        // pavimento della fortezza
        auto Pav = [&](float a, float b) {
            a = std::max(a, camX - 800); b = std::min(b, camX + 3200);
            if (b <= a) return;
            for (float x = std::floor(a / 400) * 400; x < b; x += 400) { float xa = std::max(a, x), xb = std::min(b, x + 400); Faccia(S(xa, -LW2, 0), S(xb, -LW2, 0), S(xb, LW2, 0), S(xa, LW2, 0), pav, xa - x, xb - x, -LW2, LW2, materia::PIASTRELLE); Faccia(S(xa, LW2, 0), S(xb, LW2, 0), S(xb, LW2, -60), S(xa, LW2, -60), Mescola(pav, BLACK, 0.45f), xa - x, xb - x, 0, 60); }
            for (float x = std::ceil(a / 200) * 200; x < b; x += 200) DrawLineEx(S(x, -LW2, 0), S(x, LW2, 0), 2, Mescola(pav, BLACK, 0.2f));
            for (int k = -2; k <= 2; k++) DrawLineEx(S(a, k * 200.0f, 0), S(b, k * 200.0f, 0), 2, Mescola(pav, BLACK, 0.2f));
            for (float x = std::ceil(a / 400) * 400; x < b; x += 400) { DrawCircleV(S(x + 100, -LW2 + 30, 0), 6, Hex(0xffe14a, 200)); }
        };
        Pav(0, F1); Pav(SP, BOSS + 600);
        // ordina muri, oggetti, nave, colpi per profondita'
        std::vector<Pezzo> v;
        for (size_t i = 0; i < muri.size(); i++) if (muri[i].x > camX - 600 && muri[i].x < camX + 3000) v.push_back({ -(muri[i].x - camX), 0, (int)i });
        for (size_t i = 0; i < ogg.size(); i++) if (ogg[i].x > camX - 600 && ogg[i].x < camX + 3000) v.push_back({ -(ogg[i].x - camX) + ogg[i].y * 0.01f, 1, (int)i });
        v.push_back({ -(ex - camX) + 30, 2, 0 });
        if (colossoVivo && BOSS < camX + 3000) v.push_back({ -(BOSS - camX), 3, 0 });
        std::sort(v.begin(), v.end(), [](const Pezzo& a, const Pezzo& b) { return a.chiave < b.chiave; });
        // ombra della nave (sempre sotto tutto)
        if (Fortezza(ex) && !InMorte()) { Vector2 o = S(ex, ey, 0); DrawEllipse((int)o.x, (int)o.y, 46, 18, Hex(0x000000, 110)); }
        for (auto& pz : v) {
            if (pz.tipo == 0) DisegnaMuro(muri[pz.i]);
            else if (pz.tipo == 1) DisegnaOgg(ogg[pz.i]);
            else if (pz.tipo == 3) DisegnaColosso();
            else if (!InMorte()) {
                Vector2 q = S(ex, ey, ez);
                if (!EroeProprio(q, 70, InFesta() ? "festa" : "fermo")) {
                    Scarico(q.x - 44, q.y + 20, 153, 50, 12, tempo);
                    arcade::Sprite(tNave, q.x, q.y, 0.72f);
                }
            }
        }
        for (auto& c : colpi) {
            Vector2 q = S(c.x, c.y, c.z);
            if (c.nemico) { Bagliore(q.x, q.y, 24, Hex(0xff6a3a, 220)); DrawCircleV(q, 7, Hex(0xffe0a0)); }
            else { Vector2 q2 = S(c.x - 50, c.y, c.z); LineaNeon(q2, q, 4, Hex(0xffe14a)); }
        }
        // altimetro
        DrawRectangleRounded({ 40, 300, 34, 520 }, 0.4f, 6, Hex(0x05051a, 200));
        for (int k = 0; k <= 8; k++) DrawRectangle(44, (int)(808 - k * 63), 12, 3, Hex(0x9ad8ff, 160));
        float ya = 808 - ez / ZMAX * 500;
        DrawTriangle({ 80, ya }, { 100, ya - 12 }, { 100, ya + 12 }, Hex(0xffe14a));
        DrawRectangle(44, (int)ya - 4, 26, 8, Hex(0xffe14a));
        for (auto& o : ogg) if (o.tipo == AEREO && o.x > ex && o.x < ex + 1500) { float y = 808 - o.z / ZMAX * 500; DrawRectangle(30, (int)y - 3, 10, 6, Hex(0xff5a5a)); }
        Scritta("QUOTA", 57, 282, 20, Hex(0x9ad8ff), 0);
    }
    void DisegnaMuro(const Muro& m) {
        Color c = Mescola(ColoreDi(Liv(), "pavimento", Hex(0x6a7a9a)), WHITE, 0.15f);
        float x0 = m.x - 25, x1 = m.x + 25;
        if (m.tipo == VARCO) {
            float a = m.a - 120, b = m.a + 120;
            if (a > -LW2) Scatola(x0, x1, -LW2, a, 0, 430, c);
            Scatola(x0, x1, a, b, 170, 430, c);
            if (b < LW2) Scatola(x0, x1, b, LW2, 0, 430, c);
        } else if (m.tipo == BASSO) Scatola(x0, x1, -LW2, LW2, 0, 150, Mescola(c, Hex(0xd8a03a), 0.3f));
        else {
            Scatola(x0, x1, -LW2 - 40, -LW2, 0, 420, Mescola(c, BLACK, 0.2f));
            Scatola(x0, x1, LW2, LW2 + 40, 0, 420, Mescola(c, BLACK, 0.2f));
            for (int k = 0; k < 5; k++) {
                float z = m.a + k * 22.0f;
                Vector2 a = S(m.x, -LW2, z), b = S(m.x, LW2, z);
                Vector2 prev = a;
                for (int s = 1; s <= 12; s++) { Vector2 q = Vector2Lerp(a, b, s / 12.0f); q.y += Vis(-6, 6); LineaNeon(prev, q, 2, Hex(0x7af0ff)); prev = q; }
            }
        }
    }
    Texture2D tCosa[4][8]{}; Color colCosa[4]{};
    void Figure(int k, Color col) {
        if (tCosa[k][0].id && colCosa[k].r == col.r && colCosa[k].g == col.g && colCosa[k].b == col.b) return;
        colCosa[k] = col; static const int M[4] = { mezzi::CANNONE, mezzi::RAZZO, mezzi::CISTERNA, mezzi::ANTENNA }; mezzi::Tinte q; q.corpo = k == RAZZO ? Hex(0xe8ecf2) : col; q.ali = k == RAZZO ? col : Hex(0xffd23a); q.vetro = Hex(0xff5a3a);
        for (int i = 0; i < (k == RADAR ? 8 : 1); i++) { Libera(tCosa[k][i]); tCosa[k][i] = mezzi::Quadro(256, 256, M[k], q, k == RADAR ? i * 45.0f : 205, k == RAZZO ? 0 : 38, 0.98f, k == RAZZO ? 90 : 0); }
    }
    void DisegnaOgg(const Ogg& o) {
        Color col = ColoreDi(Elem("nemici", o.tipo), "colore", Hex(0x5a6a8a));
        switch (o.tipo) {
        case CANNONE: case SERBATOIO: case RADAR: case RAZZO: {
            Figure(o.tipo, col); const Texture2D& f = tCosa[o.tipo][o.tipo == RADAR ? ((int)((tempo * 2 + o.t) * 1.3f) % 8 + 8) % 8 : 0]; static const float LA[4] = { 150, 200, 120, 150 }, SU[4] = { 34, 62, 44, 60 };
            Vector2 b = S(o.x, o.y, o.tipo == RAZZO ? o.z : 0), g = S(o.x, o.y, 0); DrawEllipse((int)g.x + 8, (int)g.y + 4, 52, 20, Hex(0x000000, 90));
            if (o.tipo == RAZZO && o.stato) Scarico(b.x, b.y - 4, 90, 60, 14, tempo, Hex(0xffa040));
            arcade::Sprite(f, b.x, b.y - SU[o.tipo], LA[o.tipo] / f.width); break;
        }
        default: {
            Vector2 q = S(o.x, o.y, o.z);
            Vector2 g = S(o.x, o.y, 0);
            if (Fortezza(o.x)) DrawEllipse((int)g.x, (int)g.y, 40, 14, Hex(0x000000, 90));
            arcade::Sprite(tAereo0, q.x, q.y, 0.62f);
            break;
        }
        }
    }
    void DisegnaColosso() {
        Color col = ColoreDi(Elem("nemici", COLOSSO), "colore", Hex(0xc8902a));
        float x = BOSS, y = colY;
        Scatola(x - 40, x + 40, y - 90, y - 40, 0, 160, Mescola(col, BLACK, 0.3f));
        Scatola(x - 40, x + 40, y + 40, y + 90, 0, 160, Mescola(col, BLACK, 0.3f));
        Scatola(x - 60, x + 60, y - 110, y + 110, 160, 320, col);
        Scatola(x - 40, x + 40, y - 60, y + 60, 320, 400, Mescola(col, WHITE, 0.2f));
        Vector2 o = S(x - 60, y, 360);
        DrawCircleV({ o.x - 20, o.y }, 12, Hex(0xff3a3a)); DrawCircleV({ o.x + 20, o.y + 10 }, 12, Hex(0xff3a3a));
        Vector2 p = S(x - 61, y, 240);
        Bagliore(p.x, p.y, 50, Hex(0xff5a3a, 200));
        DrawCircleV(p, 22, Hex(0xffd23a));
        // braccia
        DrawLineEx(S(x, y - 110, 300), S(x - 80, y - 160, 180), 26, Mescola(col, BLACK, 0.2f));
        DrawLineEx(S(x, y + 110, 300), S(x - 80, y + 160, 180), 26, Mescola(col, BLACK, 0.2f));
        // barra della vita
        Vector2 t = S(x, y, 470);
        float tot = (float)std::max(1, IntDi(Gen(), "colpiColosso", 8));
        DrawRectangle((int)t.x - 80, (int)t.y, 160, 14, Hex(0x2a0a0a));
        DrawRectangle((int)t.x - 80, (int)t.y, (int)(160 * colVita / tot), 14, Hex(0xff5a3a));
    }
    void HudExtra() override {
        Scritta("BENZINA", 430, 26, 22, benzina < 20 && ((int)(tempo * 4)) % 2 ? Hex(0xff5a5a) : Hex(0x8affa0), -1);
        DrawRectangleRounded({ 430, 50, 240, 22 }, 0.5f, 6, Hex(0x1a2a1a));
        DrawRectangleRounded({ 430, 50, 240 * benzina / 100, 22 }, 0.5f, 6, benzina < 20 ? Hex(0xff5a3a) : Hex(0x5ad84a));
        float ex = EX();
        const char* z = ex < F1 ? "PRIMA FORTEZZA" : ex < SP ? "SPAZIO APERTO" : camX < BOSS - 1100 ? "SECONDA FORTEZZA" : "IL COLOSSO";
        Scritta(z, 1420, 46, 24, Hex(0xffd23a), 0);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tNave, x, y, 0.18f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaObliqua() { return std::unique_ptr<GiocoArcade>(new Obliqua()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaObliqua() { return sala::CreaObliqua(); }
}  // namespace arcade
