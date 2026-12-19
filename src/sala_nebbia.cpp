// STAZIONI DI NEBBIA - si vola in otto direzioni per distruggere le stazioni a sei cannoni (genere delle basi nello spazio, 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// La Stella Bianca vola sempre avanti e spara davanti e dietro insieme, in uno spazio che si avvolge su se stesso.
// Le stazioni del Consorzio Grigio hanno sei cannoni e un nucleo che si apre e si chiude: un colpo nel nucleo
// aperto le fa esplodere tutte, oppure si abbattono i sei cannoni uno per uno. Il radar mostra le stazioni.
// Attenti agli asteroidi, alle mine, ai Caccia, ai Siluri e alla Spia: se scappa, l'allarme diventa ROSSO.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { STAZIONE, CACCIA, SILURO, SPIA, ASTEROIDE, MINA, NTIPI };
const char* NOMI_N[NTIPI] = { "Stazione", "Caccia", "Siluro", "Spia", "Asteroide", "Mina" };
const char* COL_N[NTIPI] = { "#4ab87a", "#e8342a", "#ff8a2a", "#ffd23a", "#8a7a6a", "#c84ad8" };
const int PUNTI_N[NTIPI] = { 1500, 50, 70, 500, 10, 20 };
constexpr float WW = 5760, WH = 3600;
constexpr float CYV = HUD + (1080 - HUD) / 2;

struct Staz { float x, y, tBocca = 0, tSiluro = 4; bool cannone[6]; float tTiro[6]; bool via = false; };
struct Nem { int tipo; float x, y, vx, vy, t = 0, tiro = 2; bool via = false; };
struct Colpo { float x, y, vx, vy, vita; bool nemico; };

class Nebbia : public Sala {
public:
    const char* Nome() const override { return "nebbia"; }
    std::string Titolo() const override { return "Stazioni di Nebbia"; }
    std::string NomeEroe() const override { return "Stella Bianca"; }
    const char* Missione() const override { return "Distruggi tutte le stazioni del Consorzio Grigio!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta (anche in diagonale): cambia direzione. La Stella Bianca vola sempre",
                 "Spazio / A / clic: spara davanti e dietro insieme",
                 "Colpisci il nucleo rosso quando e' aperto, oppure abbatti i sei cannoni",
                 "Il radar in basso mostra le stazioni; se la Spia scappa l'allarme diventa ROSSO" };
    }
    json GeneralePredefinito() const override {
        return { { "scafo", "#f4f4f8" }, { "ali", "#d8342a" }, { "vetro", "#2ab8f0" }, { "velocitaEroe", 470 }, { "puntiCannone", 200 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scafo", "Colore dello scafo"), Cn("ali", "Colore delle ali"), Cn("vetro", "Colore del vetro"),
                             N("velocitaEroe", "Velocita' (pixel al secondo)", 200, 900, 10), N("puntiCannone", "Punti per un cannone", 0, 5000, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Nebbia Azzurra", "Il Campo di Sassi", "La Nebbia Rosa", "Le Mine Viola", "Il Settore Grigio",
                                 "La Nebbia d'Oro", "Il Vortice", "Le Sei Fortezze", "La Nebbia Nera", "Il Cuore del Consorzio" };
        const char* nebbie[10] = { "#3a6ad8", "#6a5a4a", "#d84a8a", "#8a3ad8", "#6a6a7a", "#d8a03a", "#3ad8c8", "#4a8a4a", "#2a2a4a", "#d83a3a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "stazioni", std::min(8, 3 + k / 2) }, { "asteroidi", 16 + 3 * k }, { "mine", 4 + 2 * k }, { "caccia", std::max(1.5, 5.0 - 0.35 * k) },
                          { "tiri", std::max(0.6, 2.0 - 0.13 * k) }, { "nebbia", nebbie[k] }, { "velocita", 0.9 + 0.04 * k }, { "bonus", 2000 + 600 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("stazioni", "Stazioni", 1, 12, 1), N("asteroidi", "Asteroidi", 0, 80, 1), N("mine", "Mine", 0, 60, 1),
                             N("caccia", "Secondi fra un Caccia e l'altro", 0.5, 20, 0.5, "%.1f"), N("tiri", "Secondi fra un tiro dei cannoni e l'altro", 0.3, 6, 0.1, "%.1f"),
                             Cn("nebbia", "Colore della nebbia") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Stazione, Caccia, Siluro, Spia, Asteroide e Mina.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 10000, 5) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ne_sparo", "Sparo" }, { "ne_cannone", "Cannone abbattuto" }, { "ne_stazione", "Stazione distrutta" }, { "ne_colpito", "Nemico colpito" },
                 { "ne_allarme", "Allarme rosso" }, { "ne_spia", "La Spia" }, { "ne_tiro", "Tiro nemico" } };
    }
    void CreaSuoni() override {
        CreaSuono("ne_sparo", 0.1f, [](float t) { return 0.13f * Onda(1, (1500 - 6000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("ne_cannone", 0.35f, [](float t) { return 0.28f * Rumore() * Inviluppo(t, 0, 0.35f, 2) + 0.12f * Onda(3, (500 - 700 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("ne_stazione", 1.8f, [](float t) { return 0.42f * Rumore() * Inviluppo(t, 0, 1.8f, 1.4f) + 0.22f * Onda(0, (90 - 50 * t) * t) * Inviluppo(t, 0, 1.6f, 1.2f); });
        CreaSuono("ne_colpito", 0.3f, [](float t) { return 0.24f * Rumore() * Inviluppo(t, 0, 0.3f, 2.2f); });
        CreaSuono("ne_allarme", 1.2f, [](float t) { return 0.16f * Onda(3, (std::fmod(t, 0.3f) < 0.15f ? 1000 : 750) * t) * Inviluppo(t, 0, 1.2f, 1.1f); });
        CreaSuono("ne_spia", 0.6f, [](float t) { return 0.12f * Onda(0, (900 + 400 * std::sin(t * 30)) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("ne_tiro", 0.14f, [](float t) { return 0.1f * Onda(3, (800 - 1800 * t) * t) * Inviluppo(t, 0, 0.14f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Nebbia - Tema", 134, 8, "D5:1 A4:1 D5:1 F5:1 E5:2 D5:1 C5:1 A4:2 C5:1 D5:1 F5:1 A5:1 G5:2 F5:1 E5:1 D5:1 C5:1 A4:1 C5:1 D5:4",
                    "D4:1 F4:1 A3:1 C4:1 F3:1 A3:1 G3:1 Bb3:1", "D2:1 D3:1 A1:1 A2:1 F1:1 F2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Nebbia - Pattuglia", 158, 8, "E5:1 G5:1 B5:1 G5:1 A5:1 F#5:1 D5:1 F#5:1 G5:1 E5:1 B4:1 E5:1 D#5:2 B4:2 C5:1 E5:1 G5:1 C6:1 B5:1 F#5:1 D#5:1 F#5:1 E5:4",
                    "E4:1 G4:1 D4:1 F#4:1 C4:1 E4:1 B3:1 D#4:1", "E2:1 E3:1 D2:1 D3:1 C2:1 C3:1 B1:1 B2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Nebbia - Nel grigio", 112, 8, "A4:2 C5:1 E5:1 D5:2 B4:2 C5:1 E5:1 A5:2 G5:2 F5:1 E5:1 D5:1 B4:1 G#4:1 B4:1 A4:4",
                    "A3:2 G3:2 F3:2 E3:2 A3:2 F3:2 D3:2 E3:2", "A1:1 G1:1 F1:1 E1:1 A1:1 F1:1 D1:1 E1:1", "K.h.S.h.K.hKS.hh"),
            Componi("Nebbia - Allarme rosso", 178, 8, "B4:1 B4:1 D5:1 B4:1 E5:1 D5:1 B4:1 F#5:1 G5:1 F#5:1 E5:1 D5:1 E5:2 B4:2 C5:1 D5:1 E5:1 G5:1 F#5:1 D5:1 A4:1 C#5:1 B4:4",
                    "B3:1 D4:1 E3:1 G3:1 C4:1 E4:1 F#3:1 A3:1", "B1:1 B2:1 E1:1 E2:1 C2:1 C3:1 F#1:1 F#2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    float sx = 0, sy = 0, ang = 0, tTiro = 0, tCaccia = 3, tSpia = 25, tInv = 0, tAllarme = 0;
    int allarme = 0;   // 0 verde, 1 giallo, 2 rosso
    std::vector<Staz> staz;
    std::vector<Nem> nem;
    std::vector<Colpo> colpi;
    Texture2D tNave{}, tCorpo{}, tCannone{}, tNucleo[2]{}, tNem[NTIPI]{}, tSasso[3]{};
    std::string firma;

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xf4f4f8))), al = Esa(ColoreDi(Gen(), "ali", Hex(0xd8342a))), ve = Esa(ColoreDi(Gen(), "vetro", Hex(0x2ab8f0)));
        std::string f = sc + al + ve;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x4ab87a)));
        if (f == firma && tSasso[2].id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x4ab87a))); };
        Libera(tNave); tNave = Dipinto(256, 128, [&](K& c) { DipingiNave(c, 136, 64, 0.9f, sc, al, ve, 0); });
        Libera(tCorpo); tCorpo = Dipinto(320, 320, [&](K& c) {
            Alone(c, 160, 160, 150, C(STAZIONE), 0.25f);
            Poli(c, { 160, 40, 264, 100, 264, 220, 160, 280, 56, 220, 56, 100 }, C(STAZIONE));
            Poli(c, { 160, 80, 228, 120, 228, 200, 160, 240, 92, 200, 92, 120 }, sh(C(STAZIONE), -0.25f));
            for (int i = 0; i < 6; i++) { float a = i * TAU / 6 - PI_F / 2; Arto(c, 160 + std::cos(a) * 50, 160 + std::sin(a) * 50, 160 + std::cos(a) * 110, 160 + std::sin(a) * 110, 14, sh(C(STAZIONE), 0.2f)); }
            Lucido(c, 120, 80, 30, 10, -0.5f, 0.35f);
        });
        Libera(tCannone); tCannone = Dipinto(96, 96, [&](K& c) {
            Rett(c, 44, 8, 8, 40, 3, "#3a3a4a");
            Tondo(c, 48, 52, 30, sh(C(STAZIONE), 0.3f));
            Tondo(c, 48, 52, 14, "#2a3a2a");
            Lucido(c, 36, 38, 9, 5);
        });
        for (int i = 0; i < 2; i++) {
            Libera(tNucleo[i]); tNucleo[i] = Dipinto(128, 128, [&](K& c) {
                Tondo(c, 64, 64, 46, "#5a5a6a");
                if (i) { Alone(c, 64, 64, 50, "#ff5a3a", 0.7f); Tondo(c, 64, 64, 34, "#ff3a2a"); Occhi(c, 64, 62, 0, 18, 0, 0, "#ffd23a"); }
                else { Poli(c, { 22, 64, 64, 22, 64, 106 }, "#8a8a9a"); Poli(c, { 106, 64, 64, 22, 64, 106 }, "#7a7a8a"); Linea(c, 64, 22, 64, 106, 4, OL); }
                Lucido(c, 46, 40, 12, 6);
            });
        }
        Libera(tNem[CACCIA]); tNem[CACCIA] = Dipinto(128, 96, [&](K& c) { DipingiNave(c, 66, 48, 0.5f, C(CACCIA), "#2a2a3a", "#ffd23a", 3, true); });
        Libera(tNem[SILURO]); tNem[SILURO] = Dipinto(128, 64, [&](K& c) { Alone(c, 20, 32, 20, "#ffb04a", 0.8f); Ovale(c, 64, 32, 46, 14, C(SILURO)); Poli(c, { 110, 32, 92, 20, 92, 44 }, "#ffd23a"); Occhi(c, 86, 30, 10, 5, 0.6f, 0, "#2a2a2a"); });
        Libera(tNem[SPIA]); tNem[SPIA] = Dipinto(128, 96, [&](K& c) { Ovale(c, 64, 54, 56, 18, C(SPIA)); Ovale(c, 64, 40, 26, 18, "rgba(180,230,255,0.8)"); Occhi(c, 64, 40, 14, 6, 0.4f, 0, "#2a2a2a"); Rett(c, 50, 22, 28, 6, 3, "#2a2a2a", false); for (int i = 0; i < 4; i++) Tondo(c, 24 + i * 27.0f, 58, 4, "#ff3a3a", false); });
        Libera(tNem[MINA]); tNem[MINA] = Dipinto(96, 96, [&](K& c) {
            for (int i = 0; i < 8; i++) { float a = i * TAU / 8; Arto(c, 48, 48, 48 + std::cos(a) * 42, 48 + std::sin(a) * 42, 6, sh(C(MINA), -0.3f)); Tondo(c, 48 + std::cos(a) * 42, 48 + std::sin(a) * 42, 6, "#ffd23a"); }
            Tondo(c, 48, 48, 26, C(MINA)); Tondo(c, 48, 48, 9, "#ff5a5a", false); Lucido(c, 38, 38, 8, 5);
        });
        for (int k = 0; k < 3; k++) {
            Libera(tSasso[k]); tSasso[k] = Dipinto(128, 128, [&](K& c) {
                std::string col = C(ASTEROIDE);
                Caso_ r((unsigned)(k * 77 + 5));
                c.beginPath();
                for (int i = 0; i < 10; i++) { float a = i * TAU / 10, rr = 44 + 14 * r(); if (i == 0) c.moveTo(64 + std::cos(a) * rr, 64 + std::sin(a) * rr); else c.lineTo(64 + std::cos(a) * rr, 64 + std::sin(a) * rr); }
                c.closePath(); c.fillStyle(lg(20, 20, 108, 108, { sh(col, 0.3f), col, sh(col, -0.35f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
                Tondo(c, 48, 52, 10, sh(col, -0.25f), false); Tondo(c, 78, 76, 13, sh(col, -0.25f), false); Tondo(c, 74, 40, 6, sh(col, -0.25f), false);
            });
        }
    }
    using Caso_ = arte::Caso;

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 27);
        staz.clear(); nem.clear();
        int ns = std::max(1, std::min(12, IntDi(Liv(), "stazioni", 3)));
        for (int i = 0; i < ns; i++) {
            Staz s; int g = 0;
            do { s.x = r.F() * WW; s.y = r.F() * WH; g++; } while (g < 50 && (Lontano(s.x, s.y, 0, 0) < 1200 || std::any_of(staz.begin(), staz.end(), [&](const Staz& o) { return Lontano(o.x, o.y, s.x, s.y) < 1300; })));
            for (int k = 0; k < 6; k++) { s.cannone[k] = true; s.tTiro[k] = r.F() * 3; }
            s.tBocca = r.F() * 4;
            staz.push_back(s);
        }
        auto Sparpaglia = [&](int tipo, int n) {
            for (int i = 0; i < n; i++) {
                Nem e; e.tipo = tipo; int g = 0;
                do { e.x = r.F() * WW; e.y = r.F() * WH; g++; } while (g < 30 && (Lontano(e.x, e.y, 0, 0) < 600 || std::any_of(staz.begin(), staz.end(), [&](const Staz& o) { return Lontano(o.x, o.y, e.x, e.y) < 300; })));
                e.vx = r.F(-30, 30); e.vy = r.F(-30, 30); e.t = (float)r.I(0, 2);
                nem.push_back(e);
            }
        };
        Sparpaglia(ASTEROIDE, std::max(0, IntDi(Liv(), "asteroidi", 16)));
        Sparpaglia(MINA, std::max(0, IntDi(Liv(), "mine", 4)));
        sx = 0; sy = 0; ang = 0; allarme = 0;
        Rinasci();
    }
    void Rinasci() override {
        colpi.clear(); tInv = 2.5f; tCaccia = 4; tSpia = 25;
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Nem& n) { return n.tipo == CACCIA || n.tipo == SILURO || n.tipo == SPIA; }), nem.end());
        for (auto& n : nem) if (Lontano(n.x, n.y, sx, sy) < 300) { n.x = Avvolgi(n.x + 500, WW); }
        if (allarme > 0) allarme = 1;
    }
    float Lontano(float ax, float ay, float bx, float by) const { float dx = DiffAvvolta(ax, bx, WW), dy = DiffAvvolta(ay, by, WH); return std::sqrt(dx * dx + dy * dy); }
    Vector2 Schermo(float x, float y) const { return { DiffAvvolta(x, sx, WW) + 960, DiffAvvolta(y, sy, WH) + CYV }; }
    bool InVista(float x, float y, float m = 200) const { Vector2 s = Schermo(x, y); return s.x > -m && s.x < 1920 + m && s.y > HUD - m && s.y < 1080 + m; }
    Vector2 Cannone(const Staz& s, int k) const { float a = k * TAU / 6 - PI_F / 2; return { s.x + std::cos(a) * 110, s.y + std::sin(a) * 110 }; }
    bool Aperta(const Staz& s) const { return std::fmod(s.tBocca, 4.0f) < 1.6f; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 470);
        tInv = std::max(0.0f, tInv - dt);
        // ---- la Stella Bianca ----
        if (std::fabs(p.x) > 0.3f || std::fabs(p.y) > 0.3f) {
            float voluto = std::atan2(p.y, p.x);
            voluto = std::round(voluto / (PI_F / 4)) * (PI_F / 4);   // otto direzioni
            float d = std::remainder(voluto - ang, TAU);
            float passo = 7.0f * dt;
            ang += std::fabs(d) < passo ? d : (d > 0 ? passo : -passo);
        }
        sx = Avvolgi(sx + std::cos(ang) * ve * dt, WW); sy = Avvolgi(sy + std::sin(ang) * ve * dt, WH);
        tTiro -= dt;
        if (p.fuoco && tTiro <= 0) {
            int miei = 0; for (auto& c : colpi) if (!c.nemico) miei++;
            if (miei < 8) {
                tTiro = 0.16f;
                float vc = 1500;
                colpi.push_back({ sx + std::cos(ang) * 60, sy + std::sin(ang) * 60, std::cos(ang) * vc + std::cos(ang) * ve, std::sin(ang) * vc + std::sin(ang) * ve, 0.75f, false });
                colpi.push_back({ sx - std::cos(ang) * 60, sy - std::sin(ang) * 60, -std::cos(ang) * vc + std::cos(ang) * ve, -std::sin(ang) * vc + std::sin(ang) * ve, 0.6f, false });
                Suona("ne_sparo");
            }
        }
        // ---- stazioni ----
        float tiri = NumDi(Liv(), "tiri", 1.8f) / (0.85f + 0.3f * regista.sfida);
        for (auto& s : staz) {
            if (s.via) continue;
            s.tBocca += dt;
            float d = Lontano(s.x, s.y, sx, sy);
            if (d < 1000) {
                for (int k = 0; k < 6; k++) if (s.cannone[k]) {
                    s.tTiro[k] -= dt;
                    if (s.tTiro[k] <= 0) {
                        s.tTiro[k] = tiri * (0.8f + 1.6f * caso.F()) * 3;
                        Vector2 c = Cannone(s, k);
                        float dx = DiffAvvolta(sx, c.x, WW), dy = DiffAvvolta(sy, c.y, WH), l = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
                        colpi.push_back({ c.x, c.y, dx / l * 420 * vel, dy / l * 420 * vel, 2.8f, true }); Suona("ne_tiro");
                    }
                }
                s.tSiluro -= dt;
                if (s.tSiluro <= 0 && Aperta(s)) { s.tSiluro = 6 / (0.85f + 0.3f * regista.sfida); Nem n; n.tipo = SILURO; n.x = s.x; n.y = s.y; n.vx = 0; n.vy = 0; nem.push_back(n); }
            }
            if (d < 85 + 30 && tInv <= 0) { Schianto(); return; }
            for (int k = 0; k < 6; k++) if (s.cannone[k]) { Vector2 c = Cannone(s, k); if (Lontano(c.x, c.y, sx, sy) < 34 + 30 && tInv <= 0) { Schianto(); return; } }
        }
        // ---- caccia e spia ----
        tCaccia -= dt; tSpia -= dt;
        float cad = NumDi(Liv(), "caccia", 4) / (allarme == 2 ? 2.2f : allarme == 1 ? 1.4f : 1.0f) / (0.85f + 0.3f * regista.sfida);
        if (tCaccia <= 0) {
            tCaccia = cad;
            int n = allarme == 2 ? 3 : 1 + (caso.P(0.4f) ? 1 : 0);
            float a = caso.F() * TAU;
            for (int i = 0; i < n; i++) { Nem e; e.tipo = CACCIA; e.x = Avvolgi(sx + std::cos(a) * 1300 + i * 70, WW); e.y = Avvolgi(sy + std::sin(a) * 900 + i * 40, WH); e.vx = 0; e.vy = 0; e.t = caso.F(); nem.push_back(e); }
            if (allarme == 0 && tGioco > 20) allarme = 1;
        }
        if (tSpia <= 0) { tSpia = 30 + caso.F() * 20; Nem e; float a = caso.F() * TAU; e.tipo = SPIA; e.x = Avvolgi(sx + std::cos(a) * 1100, WW); e.y = Avvolgi(sy + std::sin(a) * 700, WH); e.vx = 0; e.vy = 0; nem.push_back(e); Suona("ne_spia"); }
        for (auto& n : nem) {
            if (n.via) continue;
            float v = vel * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f;
            float dx = DiffAvvolta(sx, n.x, WW), dy = DiffAvvolta(sy, n.y, WH), l = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
            n.t += dt;
            switch (n.tipo) {
            case CACCIA: {
                float vm = 430 * v;
                n.vx += dx / l * 700 * dt; n.vy += dy / l * 700 * dt;
                float sp = std::sqrt(n.vx * n.vx + n.vy * n.vy); if (sp > vm) { n.vx *= vm / sp; n.vy *= vm / sp; }
                break;
            }
            case SILURO: { float vm = 520 * v; n.vx += dx / l * 900 * dt; n.vy += dy / l * 900 * dt; float sp = std::sqrt(n.vx * n.vx + n.vy * n.vy); if (sp > vm) { n.vx *= vm / sp; n.vy *= vm / sp; } if (n.t > 7) n.via = true; break; }
            case SPIA:
                // gira attorno alla Stella e poi scappa
                if (n.t < 9) { float a = std::atan2(-dy, -dx) + 0.8f * dt; float rr = 520; float tx = sx + std::cos(a) * rr, ty = sy + std::sin(a) * rr; n.vx = DiffAvvolta(tx, n.x, WW) * 2; n.vy = DiffAvvolta(ty, n.y, WH) * 2; }
                else { n.vx = -dx / l * 700; n.vy = -dy / l * 700; if (l > 1500) { n.via = true; allarme = 2; tAllarme = 2.5f; Suona("ne_allarme"); Scritta2("ALLARME ROSSO!", { 960, 300 }, Hex(0xff5a5a), 54, 2.0f); } }
                break;
            default: break;
            }
            n.x = Avvolgi(n.x + n.vx * dt, WW); n.y = Avvolgi(n.y + n.vy * dt, WH);
            float rr = n.tipo == ASTEROIDE ? 52.0f : n.tipo == MINA ? 38.0f : 34.0f;
            if (l < rr + 28 && tInv <= 0) { Schianto(); return; }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.vita <= 0) continue;
            c.x = Avvolgi(c.x + c.vx * dt, WW); c.y = Avvolgi(c.y + c.vy * dt, WH); c.vita -= dt;
            if (c.nemico) { if (Lontano(c.x, c.y, sx, sy) < 34 && tInv <= 0) { Schianto(); return; } continue; }
            for (auto& s : staz) {
                if (s.via || Lontano(c.x, c.y, s.x, s.y) > 180) continue;
                for (int k = 0; k < 6 && c.vita > 0; k++) if (s.cannone[k]) { Vector2 q = Cannone(s, k); if (Lontano(c.x, c.y, q.x, q.y) < 36) { s.cannone[k] = false; c.vita = 0; Suona("ne_cannone"); part.Esplosione(Schermo(q.x, q.y), ColoreDi(Elem("nemici", STAZIONE), "colore", Hex(0x4ab87a)), 18, 300, 6, 0.6f); Punti(IntDi(Gen(), "puntiCannone", 200), Schermo(q.x, q.y - 40), Hex(0xffe066), 30); regista.Bersaglio(); } }
                if (c.vita <= 0) { bool resta = false; for (bool b : s.cannone) resta |= b; if (!resta) Esplodi(s); break; }
                float dn = Lontano(c.x, c.y, s.x, s.y);
                if (dn < 40 && Aperta(s)) { c.vita = 0; Esplodi(s); break; }
                if (dn < 75) { c.vita = 0; break; }   // il corpo blindato
            }
            if (c.vita <= 0) continue;
            for (auto& n : nem) if (!n.via && Lontano(c.x, c.y, n.x, n.y) < (n.tipo == ASTEROIDE ? 52.0f : 36.0f)) { c.vita = 0; Abbatti(n); break; }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.vita <= 0; }), colpi.end());
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Nem& n) { return n.via; }), nem.end());
        // ---- fine ----
        bool restano = false; for (auto& s : staz) if (!s.via) restano = true;
        if (!restano) { Completa(); return; }
        tAllarme = std::max(0.0f, tAllarme - dt);
        regista.Osserva(dt, 0.5f, 0.5f, p.fuoco);
    }
    void Esplodi(Staz& s) {
        s.via = true;
        Vector2 q = Schermo(s.x, s.y);
        for (int i = 0; i < 4; i++) part.Esplosione({ q.x + Vis(-80, 80), q.y + Vis(-80, 80) }, i % 2 ? Hex(0xffd23a) : ColoreDi(Elem("nemici", STAZIONE), "colore", Hex(0x4ab87a)), 30, 500, 8, 1.1f);
        Punti(IntDi(Elem("nemici", STAZIONE), "punti", 1500), { q.x, q.y - 60 }, Hex(0xffe066), 50);
        Suona("ne_stazione"); Scuoti(0.7f); regista.Bersaglio();
        // le mine vicine esplodono
        for (auto& n : nem) if (n.tipo == MINA && Lontano(n.x, n.y, s.x, s.y) < 300) Abbatti(n);
    }
    void Abbatti(Nem& n) {
        if (n.via) return;
        n.via = true;
        Vector2 q = Schermo(n.x, n.y);
        part.Esplosione(q, ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0xe8342a)), n.tipo == MINA ? 36 : 20, n.tipo == MINA ? 480.0f : 320.0f, 6, 0.7f);
        Punti(IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]), { q.x, q.y - 40 }, Hex(0xffe066), 28);
        Suona("ne_colpito");
        if (n.tipo == MINA) for (auto& m : nem) if (!m.via && &m != &n && m.tipo != MINA && Lontano(m.x, m.y, n.x, n.y) < 220) Abbatti(m);
        if (n.tipo == MINA && Lontano(n.x, n.y, sx, sy) < 200 && tInv <= 0) Schianto();
    }
    void Schianto() {
        part.Esplosione({ 960, CYV }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ 960, CYV }, ColoreDi(Gen(), "ali", Hex(0xd8342a)), 30, 400, 7, 1.0f);
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        // bersaglio: la stazione piu' vicina
        const Staz* b = nullptr; float bd = 1e9f;
        for (auto& s : staz) if (!s.via) { float d = Lontano(s.x, s.y, sx, sy); if (d < bd) { bd = d; b = &s; } }
        Vector2 dir{ std::cos(ang), std::sin(ang) };
        Vector2 voluto = dir;
        if (b) {
            float dx = DiffAvvolta(b->x, sx, WW), dy = DiffAvvolta(b->y, sy, WH);
            voluto = Vector2Normalize({ dx, dy });
            if (bd < 300) voluto = Vector2Normalize({ -dy, dx });   // passa di lato
        }
        // pericoli: sassi e mine davanti, nemici vicini, colpi che arrivano
        Vector2 via{ 0, 0 };
        for (auto& n : nem) {
            float dx = DiffAvvolta(n.x, sx, WW), dy = DiffAvvolta(n.y, sy, WH), d = std::sqrt(dx * dx + dy * dy);
            float raggio = n.tipo == CACCIA || n.tipo == SILURO ? 230.0f : 330.0f;
            if (d < raggio && (n.tipo == CACCIA || n.tipo == SILURO || (dx * dir.x + dy * dir.y) > -40)) {
                Vector2 lat{ -dir.y, dir.x }; if (dx * lat.x + dy * lat.y > 0) lat = { -lat.x, -lat.y };
                float w = (raggio - d) / raggio;
                via = Vector2Add(via, Vector2Scale(Vector2Add(lat, Vector2Scale(Vector2Normalize({ -dx, -dy }), 0.5f)), w * 2));
            }
        }
        for (auto& c : colpi) if (c.nemico) {
            float dx = DiffAvvolta(c.x, sx, WW), dy = DiffAvvolta(c.y, sy, WH);
            float rvx = c.vx - dir.x * 470, rvy = c.vy - dir.y * 470, v2 = rvx * rvx + rvy * rvy;
            float t = v2 > 1 ? -(dx * rvx + dy * rvy) / v2 : 0;
            if (t < 0 || t > 0.8f) continue;
            float mx = dx + rvx * t, my = dy + rvy * t;
            if (mx * mx + my * my < 70 * 70) { Vector2 lat{ -c.vy, c.vx }; if (mx * lat.x + my * lat.y > 0) lat = { -lat.x, -lat.y }; via = Vector2Add(via, Vector2Scale(Vector2Normalize(lat), 3)); }
        }
        for (auto& st : staz) if (!st.via) {
            float dx = DiffAvvolta(st.x, sx, WW), dy = DiffAvvolta(st.y, sy, WH), d = std::sqrt(dx * dx + dy * dy);
            if (d < 230 && (dx * dir.x + dy * dir.y) > -60) via = Vector2Add(via, Vector2Scale(Vector2Normalize({ -dx, -dy }), 4 * (230 - d) / 230));
        }
        if (Vector2Length(via) > 0.01f) voluto = Vector2Normalize(Vector2Add(voluto, via));
        p.x = voluto.x; p.y = voluto.y;
        p.fuoco = p.fuocoP = true;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color neb = ColoreDi(Liv(), "nebbia", Hex(0x3a6ad8));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Hex(0x02020a), Mescola(neb, Hex(0x02020a), 0.75f));
            for (int i = 0; i < 10; i++) {
                float x = Avvolgi(Hash01(i * 7) * WW - sx * 0.5f, WW * 0.5f) - 400, y = Avvolgi(Hash01(i * 7 + 1) * WH - sy * 0.5f, WH * 0.5f) - 300;
                if (x > -600 && x < 2520 && y > -600 && y < 1680) Bagliore(x, y, 420 + 200 * Hash01(i), ConAlfa(neb, 0.22f));
            }
            Stelle(sx, sy, tempo, 280);
        }
        if (allarme == 2) DrawRectangleLinesEx({ 0, HUD, 1920, 1080 - HUD }, 6, ConAlfa(Hex(0xff3a3a), 0.4f + 0.3f * std::sin(tempo * 8)));
        // stazioni
        for (auto& s : staz) {
            if (s.via || !InVista(s.x, s.y, 300)) continue;
            Vector2 q = Schermo(s.x, s.y);
            arcade::Sprite(tCorpo, q.x, q.y, 0.85f);
            for (int k = 0; k < 6; k++) if (s.cannone[k]) { Vector2 c = Schermo(Cannone(s, k).x, Cannone(s, k).y); float a = std::atan2(CYV - c.y, 960 - c.x) * RAD2DEG + 90; arcade::Sprite(tCannone, c.x, c.y, 0.7f, a); }
            arcade::Sprite(tNucleo[Aperta(s) ? 1 : 0], q.x, q.y, 0.75f);
        }
        // nemici
        for (auto& n : nem) {
            if (!InVista(n.x, n.y)) continue;
            Vector2 q = Schermo(n.x, n.y);
            if (DisegnaGrafica(Elem("nemici", n.tipo), q, n.tipo == ASTEROIDE ? 110.0f : 60.0f, "corsa|fermo", tempo, n.vx < 0)) continue;
            if (n.tipo == ASTEROIDE) arcade::Sprite(tSasso[(int)n.t % 3], q.x, q.y, 0.9f, tempo * 10 * ((int)n.t % 2 ? 1 : -1));
            else if (n.tipo == MINA) arcade::Sprite(tNem[MINA], q.x, q.y, 0.75f, tempo * 40);
            else if (n.tipo == SPIA) arcade::Sprite(tNem[SPIA], q.x, q.y, 0.8f);
            else arcade::Sprite(tNem[n.tipo], q.x, q.y, 0.75f, std::atan2(n.vy, n.vx) * RAD2DEG);
        }
        for (auto& c : colpi) {
            Vector2 q = Schermo(c.x, c.y);
            if (c.nemico) { Bagliore(q.x, q.y, 22, Hex(0xff6a3a, 220)); DrawCircleV(q, 6, Hex(0xffe0a0)); }
            else { Vector2 d = Vector2Normalize({ c.vx, c.vy }); LineaNeon(q, { q.x - d.x * 26, q.y - d.y * 26 }, 4, Hex(0x9ff0ff)); }
        }
        if (!InMorte() && !(tInv > 0 && ((int)(tempo * 10)) % 2)) {
            if (!EroeProprio({ 960, CYV }, 70, InFesta() ? "festa" : "fermo")) {
                Bagliore(960 - std::cos(ang) * 90, CYV - std::sin(ang) * 90, 50, Hex(0x7ad8ff, 180));
                arcade::Sprite(tNave, 960, CYV, 0.6f, ang * RAD2DEG);
            }
        }
        // radar
        Rectangle r{ 1920 - 300, 1080 - 210, 280, 190 };
        DrawRectangleRounded(r, 0.12f, 6, Hex(0x05051a, 200));
        DrawRectangleRoundedLines(r, 0.12f, 6, Hex(0x5ad8ff, 140));
        auto R = [&](float x, float y) { return Vector2{ r.x + 8 + Avvolgi(x - sx + WW / 2, WW) / WW * (r.width - 16), r.y + 8 + Avvolgi(y - sy + WH / 2, WH) / WH * (r.height - 16) }; };
        for (auto& s : staz) if (!s.via) { Vector2 q = R(s.x, s.y); DrawRectangleV({ q.x - 5, q.y - 5 }, { 10, 10 }, ColoreDi(Elem("nemici", STAZIONE), "colore", Hex(0x4ab87a))); }
        for (auto& n : nem) if (n.tipo == CACCIA || n.tipo == SPIA) { Vector2 q = R(n.x, n.y); DrawCircleV(q, 2.5f, n.tipo == SPIA ? Hex(0xffd23a) : Hex(0xff5a5a)); }
        DrawCircleV(R(sx, sy), 4, WHITE);
    }
    void HudExtra() override {
        const char* t[3] = { "VERDE", "GIALLA", "ROSSA" };
        Color c[3] = { Hex(0x5ad84a), Hex(0xffd23a), Hex(0xff4a4a) };
        Scritta("CONDIZIONE", 430, 28, 22, Hex(0x9ad8ff), -1);
        Scritta(t[allarme], 430, 62, 30, c[allarme], -1);
        int n = 0; for (auto& s : staz) if (!s.via) n++;
        Scritta("STAZIONI " + std::to_string(n), 1420, 46, 28, Hex(0x8affa0), 0);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tNave, x, y, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaNebbia() { return std::unique_ptr<GiocoArcade>(new Nebbia()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaNebbia() { return sala::CreaNebbia(); }
}  // namespace arcade
