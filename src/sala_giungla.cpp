// DUE CUORI DI GIUNGLA - due soldati risalgono la giungla col mitra, le granate e i carri da guidare
// (genere dei "guerrieri della giungla", 1986). Gioco originale di Mario Petramale - Elvantis.
//
// Ruggine (fascia rossa, il giocatore) e Corallo (fascia blu, la compagna che lo segue e spara da sola)
// risalgono la Giungla dei Pappagalli fino al Tempio del Generale Cobra. I fiumi si guadano piano piano,
// i soldati arrivano da ogni parte, i lanciatori tirano granate, le casematte e i carri Cobra sparano forte.
// I carri Tigre vuoti si possono guidare (C / Y): schiacciano i soldati e il cannone fa esplodere tutto,
// ma la benzina finisce: allora si scende e il carro salta in aria. I fusti danno benzina e granate.
// Al Tempio escono le ultime guardie: battute quelle, il portone si apre.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { SOLDATO, LANCIATORE, CASAMATTA, COBRA, TIGRE, FUSTO, TEMPIO, NTIPI };
const char* NOMI_N[NTIPI] = { "Soldato", "Lanciatore", "Casamatta", "Carro Cobra", "Carro Tigre (vuoto)", "Fusto di benzina", "Tempio di Cobra" };
const char* COL_N[NTIPI] = { "#8a7a3a", "#7a4a6a", "#7a7a6a", "#8a4a3a", "#4a7a5a", "#d8a02a", "#6a7a5a" };
const int PUNTI_N[NTIPI] = { 100, 200, 800, 1500, 0, 200, 8000 };

struct Ent { int tipo; float x, y, h = PI_F / 2, th = PI_F / 2, t = 0, tiro = 2, benzina = 0, brucia = 0; int vita = 1, stato = 0; bool via = false; };
struct Ost { int forma; float x, y, r; unsigned seme; };   // 0 albero, 1 sassi
struct Colpo { float x, y, vx, vy; bool nemico, cannone; bool via = false; float t = 0, dur = 2.5f; };
struct Bomba { float x0, y0, x1, y1, t = 0, dur = 0.8f; bool nemico; bool via = false; };

class Giungla : public Sala {
public:
    const char* Nome() const override { return "giungla"; }
    std::string Titolo() const override { return "Due Cuori di Giungla"; }
    std::string NomeEroe() const override { return "Ruggine"; }
    const char* Missione() const override { return "Risali la giungla con Corallo ed entra nel Tempio del Generale Cobra!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta: cammina (e punta). Il mouse, se lo muovi, sceglie dove mirare",
                 "Spazio / A / clic: mitra.  Z / X / B / clic destro: granata (contate: i fusti ne danno altre)",
                 "C / Maiuscolo / Y: sali sul carro Tigre vuoto, o scendi. Attento alla benzina!",
                 "Corallo ti segue e spara da sola: se la colpiscono torna dopo un po'" };
    }
    json GeneralePredefinito() const override {
        return { { "divisa", "#5a6a3a" }, { "fascia", "#d8342a" }, { "fascia2", "#2a7ae8" }, { "velocitaEroe", 260 }, { "granate", 8 }, { "benzina", 30 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("divisa", "Colore delle divise"), Cn("fascia", "Fascia di Ruggine"), Cn("fascia2", "Fascia di Corallo"),
                             N("velocitaEroe", "Velocita' a piedi", 120, 500, 5), N("granate", "Granate all'inizio", 0, 50, 1), N("benzina", "Secondi di benzina dei carri", 5, 200, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "La Giungla dei Pappagalli", "Il Fiume Lento", "Le Rovine Verdi", "La Palude delle Rane",
                                "Il Ponte di Liane", "La Foresta Nera", "La Valle delle Cascate", "Il Tempio di Cobra" };
        const char* erbe[8] = { "#4a8a3a", "#5a9a4a", "#6a8a4a", "#4a7a4a", "#5a8a3a", "#3a6a3a", "#5a9a5a", "#6a7a3a" };
        const char* alberi[8] = { "#2a7a2a", "#3a8a3a", "#4a7a2a", "#2a6a3a", "#3a7a2a", "#1a5a2a", "#3a8a4a", "#4a6a2a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "lunghezza", 6500 + 700 * k }, { "soldati", std::max(0.5, 1.5 - 0.12 * k) }, { "lanciatori", std::min(0.5, 0.1 + 0.05 * k) },
                          { "casematte", 2 + k / 2 }, { "cobra", k / 2 + (k > 0 ? 1 : 0) }, { "tigri", std::max(1, 3 - k / 3) }, { "fusti", 3 }, { "fiumi", 1 + k % 3 },
                          { "guardie", 10 + 2 * k }, { "tiri", std::max(1.0, 2.6 - 0.2 * k) }, { "erba", erbe[k] }, { "alberi", alberi[k] },
                          { "velocita", 1.0 + 0.04 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lunghezza", "Strada fino al Tempio (pixel)", 2000, 30000, 100), N("soldati", "Secondi fra un soldato e l'altro", 0.2, 10, 0.1, "%.1f"),
                             N("lanciatori", "Parte di lanciatori (0..1)", 0, 1, 0.05, "%.2f"), N("casematte", "Casematte", 0, 20, 1), N("cobra", "Carri Cobra", 0, 20, 1),
                             N("tigri", "Carri Tigre vuoti", 0, 10, 1), N("fusti", "Fusti di benzina", 0, 20, 1), N("fiumi", "Fiumi da guadare", 0, 10, 1),
                             N("guardie", "Guardie che escono dal Tempio", 0, 60, 1), N("tiri", "Secondi fra i tiri nemici", 0.4, 8, 0.1, "%.1f"),
                             Cn("erba", "Colore della giungla"), Cn("alberi", "Colore degli alberi") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici e carri", true, "Soldati, lanciatori, casematte, carri Cobra, carri Tigre vuoti, fusti di benzina e il Tempio.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 50000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gi_mitra", "Mitra" }, { "gi_cannone", "Cannone del carro" }, { "gi_lancio", "Lancio della granata" }, { "gi_scoppio", "Esplosione" },
                 { "gi_colpito", "Soldato colpito" }, { "gi_sali", "Sale sul carro" }, { "gi_benzina", "Benzina finita" }, { "gi_tiro", "Tiro nemico" } };
    }
    void CreaSuoni() override {
        CreaSuono("gi_mitra", 0.08f, [](float t) { return 0.16f * Rumore() * Inviluppo(t, 0, 0.08f, 3) + 0.06f * Onda(1, 1000 * t) * Inviluppo(t, 0, 0.05f, 2); });
        CreaSuono("gi_cannone", 0.5f, [](float t) { return 0.36f * Rumore() * Inviluppo(t, 0, 0.5f, 2.2f) + 0.18f * Onda(0, (110 - 90 * t) * t) * Inviluppo(t, 0, 0.4f, 1.5f); });
        CreaSuono("gi_lancio", 0.25f, [](float t) { return 0.08f * Rumore() * Inviluppo(t, 0, 0.25f, 1.5f) + 0.05f * Onda(0, (500 + 600 * t) * t) * Inviluppo(t, 0, 0.25f, 1.3f); });
        CreaSuono("gi_scoppio", 0.8f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 0.8f, 1.8f) + 0.15f * Onda(0, (80 - 40 * t) * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("gi_colpito", 0.3f, [](float t) { return 0.14f * Onda(2, (600 - 900 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("gi_sali", 0.4f, [](float t) { static const float m[] = { 392, 523, 659 }; int n = std::min(2, (int)(t * 8)); return 0.14f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("gi_benzina", 0.8f, [](float t) { return 0.14f * Onda(3, (std::fmod(t, 0.2f) < 0.1f ? 900 : 600) * t) * Inviluppo(t, 0, 0.8f, 1.1f); });
        CreaSuono("gi_tiro", 0.12f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.12f, 3) + 0.05f * Onda(1, 600 * t) * Inviluppo(t, 0, 0.06f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Giungla - Due cuori", 134, 8, "G4:1 B4:1 D5:1 G5:2 F#5:1 E5:1 D5:1 E5:1 C5:2 A4:2 B4:1 D5:1 G5:1 B5:1 A5:1 F#5:1 D5:1 F#5:1 G5:4",
                    "G2:2 E2:2 C3:2 D3:2 G2:2 E2:2 A2:2 D3:2", "G0:1 G1:1 E0:1 E1:1 C1:1 C2:1 D1:1 D2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Giungla - Pappagalli", 148, 8, "E5:1 G5:1 A5:1 B5:1 A5:1 G5:1 E5:1 D5:1 E5:2 B4:2 C5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 B4:1 E5:4",
                    "E3:2 C3:2 G2:2 D3:2 E3:2 C3:2 A2:2 B2:2", "E1:1 E2:1 C1:1 C2:1 G0:1 G1:1 D1:1 D2:1", "KhKhShKhKhKhShKh", 3, 1),
            Componi("Giungla - Il guado", 118, 8, "D5:2 A4:1 D5:1 F5:2 E5:1 D5:1 C5:2 G4:2 A4:1 C5:1 E5:1 G5:1 F5:1 E5:1 C#5:1 E5:1 D5:4",
                    "D3:2 Bb2:2 C3:2 A2:2 D3:2 Bb2:2 G2:2 A2:2", "D1:1 D2:1 Bb0:1 Bb1:1 C1:1 C2:1 A0:1 A1:1", "K..hS..hK.KhS..h"),
            Componi("Giungla - Il Tempio di Cobra", 170, 8, "C5:1 Eb5:1 G5:1 C6:1 Bb5:1 G5:1 Ab5:1 F5:1 G5:1 Eb5:1 D5:1 B4:1 C5:2 G4:2 Ab4:1 C5:1 Eb5:1 F5:1 G5:1 Ab5:1 B5:1 D6:1 C6:4",
                    "C3:1 Eb3:1 Ab2:1 C3:1 F2:1 Ab2:1 G2:1 B2:1", "C1:1 C2:1 Ab0:1 Ab1:1 F0:1 F1:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Ent> ent;
    std::vector<Ost> ost;
    std::vector<float> fiumi;
    std::vector<Colpo> colpi;
    std::vector<Bomba> bombe;
    float camY = -900, px = 960, py = 0, mira = -PI_F / 2, passo = 0, tSparo = 0, tBomba = 0, tSold = 2, lung = 6500, carroH = -PI_F / 2, benzina = 0;
    float cx = 1060, cy = 60, cMira = -PI_F / 2, cSparo = 0, cAssente = 0, cPasso = 0;   // Corallo
    int granate = 8, guardie = 0;
    bool inCarro = false, assalto = false, aperto = false;
    float viaPilota = 0, fermo = 0; Vector2 ultimo{ 0, 0 }, scelta{ 0, -1 };
    Texture2D tRug[2]{}, tCor[2]{}, tSol[2][2]{}, tScafo[2]{}, tTorre[2]{}, tChioma[3]{}, tSassi{}, tCasa{}, tFusto{}, tTempio[2]{};
    std::string firma;
    Vector2 S(float x, float y) const { return { x, y - camY }; }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string di = Esa(ColoreDi(Gen(), "divisa", Hex(0x5a6a3a))), f1 = Esa(ColoreDi(Gen(), "fascia", Hex(0xd8342a))), f2 = Esa(ColoreDi(Gen(), "fascia2", Hex(0x2a7ae8)));
        std::string al = Esa(ColoreDi(Liv(), "alberi", Hex(0x2a7a2a)));
        std::string f = di + f1 + f2 + al;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x8a7a3a)));
        if (f == firma && tFusto.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x8a7a3a))); };
        for (int fr = 0; fr < 2; fr++) {
            float ps = fr ? 1.0f : -1.0f;
            auto Eroe = [&](const std::string& fascia, const std::string& capelli) {
                return Dipinto(128, 128, [&, fascia, capelli](K& c) {
                    DipingiSoldatoAlto(c, di, capelli, "#e8b48c", ps, 1, fascia);
                    Linea(c, 46, 52, 28, 42 + ps * 6, 5, fascia); Linea(c, 46, 56, 26, 60 + ps * 6, 5, fascia);
                });
            };
            Libera(tRug[fr]); tRug[fr] = Eroe(f1, "#3a2010");
            Libera(tCor[fr]); tCor[fr] = Eroe(f2, "#c86a2a");
            Libera(tSol[0][fr]); tSol[0][fr] = Dipinto(128, 128, [&](K& c) { DipingiSoldatoAlto(c, C(SOLDATO), sh(C(SOLDATO), -0.25f), "#e8b48c", ps, 0); });
            Libera(tSol[1][fr]); tSol[1][fr] = Dipinto(128, 128, [&](K& c) { DipingiSoldatoAlto(c, C(LANCIATORE), sh(C(LANCIATORE), -0.25f), "#e8b48c", ps, 2, "#ffd23a"); });
            Libera(tScafo[fr]); tScafo[fr] = Dipinto(256, 192, [&](K& c) { DipingiScafoAlto(c, fr ? C(COBRA) : C(TIGRE), 0); if (!fr) for (int i = 0; i < 4; i++) Rett(c, 70 + i * 34.0f, 60, 14, 72, 5, "#2a3a2a", false); });
            Libera(tTorre[fr]); tTorre[fr] = Dipinto(192, 128, [&](K& c) { DipingiTorretta(c, fr ? C(COBRA) : C(TIGRE)); if (fr) Poli(c, { 40, 52, 58, 64, 40, 76 }, "#ffd23a", false); else Tondo(c, 50, 64, 8, "#ffffff", false); });
            Libera(tTempio[fr]); tTempio[fr] = Dipinto(720, 320, [&](K& c) {
                std::string m = C(TEMPIO);
                Rett(c, 0, 80, 720, 200, 14, sh(m, -0.25f));
                for (int i = 0; i < 4; i++) Rett(c, 30.0f + i * 40, 50.0f - i * 12, 660.0f - i * 80, 40, 10, sh(m, 0.05f * i));
                for (int i = 0; i < 8; i++) Tondo(c, 40 + i * 92.0f, 110, 16, sh(m, -0.4f), false);
                if (fr) Rett(c, 290, 150, 140, 170, 12, "#0a0a0a"); else { Rett(c, 290, 150, 140, 170, 12, "#4a3a1a"); Rett(c, 356, 150, 8, 170, 2, "#2a1a0a", false); }
                // il serpente sopra la porta
                Curva(c, 290, 140, 360, 100, 430, 140, 14, "#3aa84a"); Tondo(c, 432, 138, 14, "#3aa84a"); Tondo(c, 436, 134, 4, "#ffd23a", false);
                for (int i = 0; i < 6; i++) Ovale(c, 60 + i * 120.0f, 250, 26, 10, sh(m, -0.1f));
                Lucido(c, 120, 60, 80, 10, 0);
            });
        }
        for (int i = 0; i < 3; i++) { Libera(tChioma[i]); tChioma[i] = Dipinto(192, 192, [&](K& c) { DipingiChioma(c, al, 29 + i * 37); }); }
        Libera(tSassi); tSassi = Dipinto(128, 128, [&](K& c) { DipingiSassi(c, "#8a9a8a"); });
        Libera(tCasa); tCasa = Dipinto(192, 192, [&](K& c) {
            Tondo(c, 96, 100, 80, sh(C(CASAMATTA), -0.15f)); Tondo(c, 96, 96, 66, C(CASAMATTA));
            Rett(c, 60, 150, 72, 22, 6, "#1a1a1a");
            for (int i = 0; i < 9; i++) Ovale(c, 96 + std::cos(i * 0.7f) * 64, 96 + std::sin(i * 0.7f) * 64, 18, 10, "#4a7a3a", i * 0.7f);
            Lucido(c, 70, 66, 22, 10);
        });
        Libera(tFusto); tFusto = Dipinto(96, 96, [&](K& c) {
            Tondo(c, 48, 48, 38, C(FUSTO)); Tondo(c, 48, 48, 28, sh(C(FUSTO), -0.2f), false); Tondo(c, 48, 48, 18, sh(C(FUSTO), 0.1f), false);
            Tondo(c, 34, 36, 6, "#3a3a3a"); Lucido(c, 36, 30, 10, 6);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 42);
        lung = NumDi(Liv(), "lunghezza", 6500);
        ost.clear(); ent.clear(); fiumi.clear();
        int nf = IntDi(Liv(), "fiumi", 1);
        for (int i = 0; i < nf; i++) fiumi.push_back(-1200 - (lung - 2600) * (i + r.F(0.3f, 0.7f)) / std::max(1, nf));
        auto Bagnato = [&](float y, float m) { for (float f : fiumi) if (std::fabs(y - f) < 90 + m) return true; return false; };
        for (float y = -500; y > -lung + 600; y -= r.F(55, 130)) {
            float x = r.F(80, 1840);
            if (Bagnato(y, 60) || std::fabs(x - Sentiero(y)) < 160) continue;
            Ost o; o.forma = r.P(0.8f) ? 0 : 1; o.x = x; o.y = y; o.r = o.forma ? 46 : 62; o.seme = (unsigned)r.I(0, 2); ost.push_back(o);
        }
        auto Posto = [&](float y, float raggio) { for (int k = 0; k < 30; k++) { float x = r.F(200, 1720); bool ok = !Bagnato(y, raggio); for (auto& o : ost) if (std::hypot(x - o.x, y - o.y) < o.r + raggio) ok = false; if (ok) return x; } return -1.0f; };
        int nc = IntDi(Liv(), "casematte", 2), nk = IntDi(Liv(), "cobra", 0), nt = IntDi(Liv(), "tigri", 2), nu = IntDi(Liv(), "fusti", 3);
        for (int i = 0; i < nc; i++) { Ent e; e.tipo = CASAMATTA; e.y = -1000 - (lung - 2200) * (i + r.F(0.2f, 0.8f)) / std::max(1, nc); e.x = Posto(e.y, 100); e.vita = 2; e.tiro = r.F(1, 3); if (e.x > 0) ent.push_back(e); }
        for (int i = 0; i < nk; i++) { Ent e; e.tipo = COBRA; e.y = -1600 - (lung - 2800) * (i + 0.5f) / std::max(1, nk); e.x = r.F(300, 1620); e.vita = 3; ent.push_back(e); }
        for (int i = 0; i < nt; i++) { Ent e; e.tipo = TIGRE; e.y = -380 - (lung - 1800) * i / std::max(1, nt); e.x = Sentiero(e.y) + (i % 2 ? 200 : -200); e.h = e.th = -PI_F / 2; e.benzina = NumDi(Gen(), "benzina", 30); if (!Bagnato(e.y, 120)) ent.push_back(e); }
        for (int i = 0; i < nu; i++) { Ent e; e.tipo = FUSTO; e.y = -700 - (lung - 1800) * (i + r.F(0.2f, 0.8f)) / std::max(1, nu); e.x = Posto(e.y, 50); if (e.x > 0) ent.push_back(e); }
        { Ent e; e.tipo = TEMPIO; e.x = 960; e.y = -lung; ent.push_back(e); }
        ost.erase(std::remove_if(ost.begin(), ost.end(), [&](const Ost& o) { return o.y < -lung + 500 || (std::fabs(o.y) < 260 && std::fabs(o.x - 960) < 360); }), ost.end());
        for (auto& e : ent) if (e.tipo == CASAMATTA || e.tipo == TIGRE) ost.erase(std::remove_if(ost.begin(), ost.end(), [&](const Ost& o) { return std::hypot(o.x - e.x, o.y - e.y) < 200; }), ost.end());
        granate = IntDi(Gen(), "granate", 8); assalto = aperto = false; guardie = 0;
        camY = -900; px = 960; py = 0;
        Rinasci();
    }
    float Sentiero(float y) const { return 960 + 420 * std::sin(y * 0.0009f + livello) + 140 * std::sin(y * 0.0027f); }
    void Rinasci() override {
        if (py > 0) py = 0;
        px = Sentiero(py);
        for (int k = 0; k < 40 && Urta(px, py, 30); k++) { px += 40; if (px > 1800) { px = 200; py += 60; } }
        mira = -PI_F / 2; inCarro = false;
        cx = px + 100; cy = py + 60; cAssente = 0;
        colpi.clear(); bombe.clear();
        for (auto& e : ent) if ((e.tipo == SOLDATO || e.tipo == LANCIATORE) && e.stato != 3 && e.y > camY - 300) e.via = true;
        if (assalto && !aperto) { assalto = false; guardie = 0; for (auto& e : ent) if (e.stato == 3) e.via = true; }
        granate = std::max(granate, 4);
        tSold = 2;
    }
    void StatoExtra(json& j) const override { j["granate"] = granate; }
    void RipristinaExtra(const json& j) override { granate = j.value("granate", granate); }

    bool NelFiume(float y) const { for (float f : fiumi) if (std::fabs(y - f) < 90) return true; return false; }
    bool Urta(float x, float y, float r) const {
        for (auto& o : ost) if (std::hypot(x - o.x, y - o.y) < o.r + r) return true;
        for (auto& e : ent) {
            if (e.via) continue;
            if (e.tipo == CASAMATTA && std::hypot(x - e.x, y - e.y) < 70 + r) return true;
            if (e.tipo == TEMPIO && y - r < e.y + 120 && y + r > e.y - 160 && !(aperto && std::fabs(x - e.x) < 70)) return true;
        }
        return x < 40 || x > 1880;
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float tiri = NumDi(Liv(), "tiri", 2.6f) / (0.85f + 0.3f * regista.sfida);
        // ---- muoversi ----
        float v = inCarro ? 210.0f : NumDi(Gen(), "velocitaEroe", 260);
        if (NelFiume(py) && !inCarro) v *= 0.45f;
        Vector2 m{ p.x, p.y };
        float lm = Vector2Length(m);
        if (lm > 1) m = Vector2Scale(m, 1 / lm);
        if (lm > 0.2f) {
            if (inCarro) { float d = std::remainder(std::atan2(m.y, m.x) - carroH, 2 * PI_F); carroH += Clamp(d, -2.6f * dt, 2.6f * dt); }
            Vector2 dirm = inCarro ? Vector2{ std::cos(carroH) * lm, std::sin(carroH) * lm } : m;
            float r = inCarro ? 64.0f : 24.0f;
            float nx = px + dirm.x * v * dt, ny = py + dirm.y * v * dt;
            if (!Urta(nx, py, r)) px = nx;
            if (!Urta(px, ny, r)) py = ny;
            passo += dt * 8;
        }
        py = std::min(py, camY + 1080 - 60);
        if (p.mouseMosso || p.clic) mira = std::atan2(p.mouse.y - (py - camY), p.mouse.x - px);
        else if (lm > 0.2f) mira = inCarro ? carroH : std::atan2(m.y, m.x);
        float camPrima = camY;
        camY = std::max(-lung - 260, std::min(camY, py - 560));
        for (auto& q : part.v) q.p.y += camPrima - camY;
        if (aperto && py < -lung + 50) { Punti(IntDi(Elem("nemici", TEMPIO), "punti", PUNTI_N[TEMPIO]), S(960, -lung - 60), Hex(0xffe066), 56); Completa(); return; }
        // ---- carro Tigre ----
        if (p.saltoP) {
            if (inCarro) EsciDalCarro(false);
            else for (auto& e : ent) if (!e.via && e.tipo == TIGRE && e.brucia <= 0 && e.benzina > 0 && std::hypot(e.x - px, e.y - py) < 130) {
                e.via = true; inCarro = true; px = e.x; py = e.y; carroH = e.h; benzina = e.benzina; Suona("gi_sali");
                Scritta2("SUL CARRO TIGRE!", { px, py - camY - 90 }, Hex(0xffe14a), 34, 0.8f); break;
            }
        }
        if (inCarro) {
            benzina -= dt;
            if (benzina <= 0) { Suona("gi_benzina"); Scritta2("BENZINA FINITA! VIA!", { px, py - camY - 110 }, Hex(0xff7a5a), 38, 1.2f); EsciDalCarro(true); }
        }
        // ---- sparare ----
        tSparo -= dt; tBomba -= dt;
        if (p.fuoco && tSparo <= 0) {
            if (inCarro) {
                bool c = false; for (auto& q : colpi) if (!q.nemico && q.cannone) c = true;
                if (!c) { tSparo = 0.5f; colpi.push_back({ px + std::cos(mira) * 110, py + std::sin(mira) * 110, std::cos(mira) * 900, std::sin(mira) * 900, false, true, false, 0, 0.45f }); Suona("gi_cannone"); }
            } else {
                int n = 0; for (auto& q : colpi) if (!q.nemico && !q.cannone) n++;
                if (n < 6) { tSparo = 0.13f; colpi.push_back({ px + std::cos(mira) * 50, py + std::sin(mira) * 50, std::cos(mira) * 980, std::sin(mira) * 980, false, false }); Suona("gi_mitra"); }
            }
        }
        if (p.bombaP && !inCarro && tBomba <= 0 && granate > 0) {
            tBomba = 0.6f; granate--;
            float d = 340;
            if (p.mouseMosso || p.clic) d = Clamp(Vector2Distance(p.mouse, S(px, py)), 120.0f, 460.0f);
            bombe.push_back({ px, py, px + std::cos(mira) * d, py + std::sin(mira) * d, 0, 0.8f, false });
            Suona("gi_lancio");
        }
        // ---- Corallo ----
        if (cAssente > 0) { cAssente -= dt; if (cAssente <= 0) { cx = px + 120; cy = py + 80; Scritta2("CORALLO E' TORNATA!", { cx, cy - camY - 80 }, Hex(0x8ac8ff), 28, 0.8f); } }
        else {
            Vector2 meta{ px + 110, py + 70 };
            Vector2 d{ meta.x - cx, meta.y - cy }; float l = Vector2Length(d);
            if (l > 30) { float s = std::min(l * 2.0f, 300.0f) * (NelFiume(cy) ? 0.5f : 1.0f); float nx = cx + d.x / l * s * dt, ny = cy + d.y / l * s * dt; if (!Urta(nx, cy, 22)) cx = nx; if (!Urta(cx, ny, 22)) cy = ny; cPasso += dt * 8; }
            if (l > 600) { cx = px + 110; cy = py + 70; }
            const Ent* b = nullptr; float bd = 650;
            for (auto& e : ent) if (!e.via && (e.tipo == SOLDATO || e.tipo == LANCIATORE || e.tipo == CASAMATTA || e.tipo == COBRA)) { float dd = std::hypot(e.x - cx, e.y - cy); if (dd < bd && e.y - camY > 20) { bd = dd; b = &e; } }
            if (b) cMira = std::atan2(b->y - cy, b->x - cx); else cMira = -PI_F / 2;
            cSparo -= dt;
            if (b && cSparo <= 0) { cSparo = 0.32f; colpi.push_back({ cx + std::cos(cMira) * 50, cy + std::sin(cMira) * 50, std::cos(cMira) * 900, std::sin(cMira) * 900, false, false }); }
        }
        // ---- arrivano i soldati ----
        tSold -= dt;
        if (tSold <= 0 && camY > -lung + 500) {
            tSold = NumDi(Liv(), "soldati", 1.5f) * caso.F(0.6f, 1.4f);
            Ent e; e.tipo = caso.P(NumDi(Liv(), "lanciatori", 0.1f)) ? LANCIATORE : SOLDATO;
            int lato = caso.I(0, 3);
            e.x = lato == 0 ? -40.0f : lato == 1 ? 1960.0f : caso.F(100, 1820); e.y = lato < 2 ? camY + caso.F(150, 600) : camY - 60;
            e.tiro = caso.F(1.5f, 3);
            if (!Urta(e.x, e.y, 26) || lato < 2) ent.push_back(e);
        }
        // ---- l'assalto al Tempio ----
        Ent* tem = nullptr; for (auto& e : ent) if (e.tipo == TEMPIO) tem = &e;
        if (tem && !assalto && py < tem->y + 900) { assalto = true; guardie = IntDi(Liv(), "guardie", 10); tem->tiro = 0.5f; Scritta2("LE GUARDIE DEL TEMPIO!", { 960, 420 }, Hex(0xff8a5a), 46, 1.4f); Scuoti(0.4f); }
        if (tem && assalto && !aperto) {
            float tx = tem->x, ty = tem->y;
            tem->tiro -= dt;
            if (tem->tiro <= 0 && guardie > 0) { tem->tiro = 0.65f; guardie--; Ent e; e.tipo = caso.P(0.25f) ? LANCIATORE : SOLDATO; e.x = tx + caso.F(-50, 50); e.y = ty + 170; e.stato = 3; e.tiro = caso.F(1, 2); ent.push_back(e); tem = nullptr; }
            int vivi = 0; for (auto& e : ent) if (!e.via && e.stato == 3) vivi++;
            if (guardie == 0 && vivi == 0) { aperto = true; Scritta2("IL PORTONE E' APERTO! ENTRATE!", { 960, 420 }, Hex(0xffe14a), 46, 1.6f); Suona("gi_sali"); }
        }
        // ---- nemici ----
        for (size_t i = 0; i < ent.size(); i++) {
            Ent& e = ent[i];
            if (e.via) continue;
            e.t += dt;
            float sy = e.y - camY;
            if (sy < -300 || sy > 1250) { if ((e.tipo == SOLDATO || e.tipo == LANCIATORE) && sy > 1250) e.via = true; continue; }
            float ve = vel * NumDi(Elem("nemici", e.tipo), "velocita", 100) / 100.0f;
            // bersaglio: il piu' vicino fra Ruggine e Corallo
            float tx = px, ty = py;
            if (cAssente <= 0 && std::hypot(cx - e.x, cy - e.y) < std::hypot(px - e.x, py - e.y) * 0.8f) { tx = cx; ty = cy; }
            float dx = tx - e.x, dy = ty - e.y, d = std::max(1.0f, std::hypot(dx, dy));
            switch (e.tipo) {
            case SOLDATO: case LANCIATORE: {
                float stare = e.tipo == LANCIATORE ? 420.0f : 300.0f;
                Vector2 dir{ dx / d, dy / d };
                if (d < stare) dir = { -dir.x, -dir.y };
                if (std::fabs(d - stare) < 60) dir = { -dir.y * std::sin(e.t), dir.x * std::sin(e.t) };
                e.h = std::atan2(dy, dx);
                float sp = 150 * ve * (NelFiume(e.y) ? 0.5f : 1.0f);
                float nx = e.x + dir.x * sp * dt, ny = e.y + dir.y * sp * dt;
                if (!Urta(nx, e.y, 22) || e.x < 40 || e.x > 1880) e.x = nx;
                if (!Urta(e.x, ny, 22) || e.stato == 3) e.y = ny;
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 40 && sy < 1060 && e.x > 0 && e.x < 1920) {
                    e.tiro = tiri * caso.F(0.8f, 1.4f);
                    if (e.tipo == LANCIATORE && d < 650) { bombe.push_back({ e.x, e.y, tx + caso.F(-40, 40), ty + caso.F(-40, 40), 0, 1.0f, true }); Suona("gi_lancio"); }
                    else if (e.tipo == SOLDATO) { float s = 380 * vel; colpi.push_back({ e.x + dx / d * 40, e.y + dy / d * 40, dx / d * s, dy / d * s, true, false }); Suona("gi_tiro"); }
                }
                float dp = std::hypot(px - e.x, py - e.y);
                if (inCarro && dp < 80) { Colpisci(e, 1, true); break; }
                if (!inCarro && dp < 44) { Schianto(); return; }
                if (cAssente <= 0 && std::hypot(cx - e.x, cy - e.y) < 44) FeriscilaCorallo();
                break;
            }
            case CASAMATTA:
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 60 && sy < 1040 && d < 900) {
                    e.tiro = tiri * 0.8f;
                    for (int k = -1; k <= 1; k++) { float a = std::atan2(dy, dx) + k * 0.18f, s = 360 * vel; colpi.push_back({ e.x + std::cos(a) * 70, e.y + std::sin(a) * 70, std::cos(a) * s, std::sin(a) * s, true, false }); }
                    Suona("gi_tiro");
                }
                break;
            case COBRA: {
                float voluto = d > 520 ? std::atan2(dy, dx) : e.h;
                e.h += Clamp(std::remainder(voluto - e.h, 2 * PI_F), -1.0f * dt, 1.0f * dt);
                if (d > 520) { float nx = e.x + std::cos(e.h) * 90 * ve * dt, ny = e.y + std::sin(e.h) * 90 * ve * dt; if (!Urta(nx, ny, 70)) { e.x = nx; e.y = ny; } else e.h += 0.8f * dt; }
                e.th += Clamp(std::remainder(std::atan2(dy, dx) - e.th, 2 * PI_F), -1.2f * dt, 1.2f * dt);
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 60 && sy < 1040 && std::fabs(std::remainder(std::atan2(dy, dx) - e.th, 2 * PI_F)) < 0.15f) {
                    e.tiro = tiri * 1.5f;
                    colpi.push_back({ e.x + std::cos(e.th) * 110, e.y + std::sin(e.th) * 110, std::cos(e.th) * 560 * vel, std::sin(e.th) * 560 * vel, true, true, false, 0, 1.4f });
                    Suona("gi_cannone");
                }
                if (std::hypot(px - e.x, py - e.y) < (inCarro ? 140.0f : 90.0f)) { if (inCarro) { benzina -= 10; Colpisci(e, 3, true); } else { Schianto(); return; } }
                break;
            }
            case TIGRE:
                if (e.brucia > 0) { e.brucia -= dt; if (e.brucia <= 0) { e.via = true; Esplodi(e.x, e.y, 150, false); if (InMorte()) return; } }
                break;
            case FUSTO:
                if (std::hypot(px - e.x, py - e.y) < (inCarro ? 110.0f : 60.0f)) {
                    e.via = true; Suona("gi_sali");
                    if (inCarro) benzina += 15; else granate += 4;
                    Punti(IntDi(Elem("nemici", FUSTO), "punti", PUNTI_N[FUSTO]), S(e.x, e.y - 50), Hex(0xffe066), 26);
                    Scritta2(inCarro ? "BENZINA!" : "GRANATE!", { px, py - camY - 100 }, Hex(0xffd23a), 30, 0.7f);
                }
                break;
            case TEMPIO:
                if (!assalto || aperto) break;
                e.benzina -= dt;
                if (e.benzina <= 0 && sy > 0) {
                    e.benzina = tiri * 0.8f;
                    for (int s = -1; s <= 1; s += 2) { float ox = e.x + s * 250, oy = e.y + 20; float a = std::atan2(py - oy, px - ox), sp = 380 * vel; colpi.push_back({ ox + std::cos(a) * 40, oy + std::sin(a) * 40, std::cos(a) * sp, std::sin(a) * sp, true, false }); }
                    Suona("gi_tiro");
                }
                break;
            }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.t += dt;
            c.x += c.vx * dt; c.y += c.vy * dt;
            float sy = c.y - camY;
            if (c.t > c.dur || sy < -100 || sy > 1180 || c.x < -50 || c.x > 1970) { c.via = true; if (c.cannone && c.t > c.dur) Esplodi(c.x, c.y, 90, c.nemico); if (InMorte()) return; continue; }
            bool muro = false;
            for (auto& o : ost) if (o.forma == 1 && std::hypot(c.x - o.x, c.y - o.y) < o.r) muro = true;
            for (auto& e : ent) if (!e.via && e.tipo == TEMPIO && c.y < e.y + 110 && c.y > e.y - 160) muro = true;
            if (muro) { c.via = true; if (c.cannone) { Esplodi(c.x, c.y, 90, c.nemico); if (InMorte()) return; } else part.Esplosione(S(c.x, c.y), Hex(0xe8d8a0), 5, 120, 3, 0.25f); continue; }
            if (c.nemico) {
                if (std::hypot(c.x - px, c.y - py) < (inCarro ? 70.0f : 26.0f)) {
                    c.via = true;
                    if (inCarro) { if (c.cannone) { benzina -= 8; part.Esplosione(S(c.x, c.y), Hex(0xffb04a), 12, 200, 5, 0.4f); } else part.Esplosione(S(c.x, c.y), Hex(0xffffff), 4, 120, 3, 0.2f); }
                    else { Schianto(); return; }
                } else if (cAssente <= 0 && std::hypot(c.x - cx, c.y - cy) < 26) { c.via = true; FeriscilaCorallo(); }
                continue;
            }
            for (auto& e : ent) {
                if (e.via || e.tipo == TIGRE || e.tipo == FUSTO || e.tipo == TEMPIO) continue;
                float r = e.tipo == CASAMATTA ? 70.0f : e.tipo == COBRA ? 80.0f : 30.0f;
                if (std::hypot(c.x - e.x, c.y - e.y) < r) {
                    c.via = true;
                    if (c.cannone) { Esplodi(c.x, c.y, 90, false); if (InMorte()) return; }
                    else if (e.tipo == SOLDATO || e.tipo == LANCIATORE) Colpisci(e, 1, false);
                    else { part.Esplosione(S(c.x, c.y), Hex(0xffffff), 4, 120, 3, 0.2f); }
                    break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        for (auto& b : bombe) { b.t += dt; if (b.t >= b.dur) { b.via = true; Esplodi(b.x1, b.y1, 100, b.nemico); if (InMorte()) break; } }
        bombe.erase(std::remove_if(bombe.begin(), bombe.end(), [](const Bomba& b) { return b.via; }), bombe.end());
        if (InMorte()) return;
        ent.erase(std::remove_if(ent.begin(), ent.end(), [&](const Ent& e) { return e.via && e.tipo != TEMPIO; }), ent.end());
        regista.Osserva(dt, px / 1920, (py - camY) / 1080, p.fuoco);
    }
    void EsciDalCarro(bool senzaBenzina) {
        inCarro = false;
        Ent e; e.tipo = TIGRE; e.x = px; e.y = py; e.h = carroH; e.th = mira; e.benzina = std::max(0.0f, benzina);
        if (senzaBenzina || benzina <= 0) e.brucia = 2.2f;
        ent.push_back(e);
        float a = carroH + PI_F / 2;
        px += std::cos(a) * 110; py += std::sin(a) * 110;
        if (Urta(px, py, 24)) { px -= std::cos(a) * 220; py -= std::sin(a) * 220; }
        Suona("gi_sali");
    }
    void FeriscilaCorallo() {
        part.Esplosione(S(cx, cy), Hex(0x2a7ae8), 12, 200, 5, 0.6f);
        Suona("gi_colpito");
        Scritta2("CORALLO E' FERITA!", { cx, cy - camY - 70 }, Hex(0x8ac8ff), 26, 0.8f);
        cAssente = 6;
    }
    void Esplodi(float x, float y, float r, bool nemico) {
        part.Esplosione(S(x, y), Hex(0xffb04a), 28, 360, 8, 0.7f);
        part.Esplosione(S(x, y), Hex(0x4a5a3a), 14, 200, 10, 1.0f);
        Suona("gi_scoppio"); Scuoti(0.25f);
        if (std::hypot(x - px, y - py) < r + (inCarro ? 50 : 10) && !InMorte()) { if (inCarro) benzina -= 8; else { Schianto(); return; } }
        if (cAssente <= 0 && std::hypot(x - cx, y - cy) < r) FeriscilaCorallo();
        if (nemico) return;
        for (auto& e : ent) {
            if (e.via || e.tipo == TEMPIO || e.tipo == FUSTO) continue;
            float rr = e.tipo == CASAMATTA || e.tipo == COBRA ? 80.0f : 26.0f;
            if (std::hypot(x - e.x, y - e.y) < r + rr) {
                if (e.tipo == TIGRE) { if (e.brucia <= 0) e.brucia = 1.5f; continue; }
                Colpisci(e, e.tipo == CASAMATTA || e.tipo == COBRA ? 1 : 1, false);
            }
        }
    }
    void Colpisci(Ent& e, int danno, bool schiacciato) {
        e.vita -= danno;
        if (e.vita > 0) { Suona("gi_colpito"); return; }
        e.via = true;
        Color col = ColoreDi(Elem("nemici", e.tipo), "colore", Hex(0x8a7a3a));
        bool grosso = e.tipo == CASAMATTA || e.tipo == COBRA;
        part.Esplosione(S(e.x, e.y), col, grosso ? 30 : 12, 300, 6, 0.6f);
        Suona(grosso ? "gi_scoppio" : "gi_colpito");
        Punti(IntDi(Elem("nemici", e.tipo), "punti", PUNTI_N[e.tipo]) * (schiacciato ? 2 : 1), S(e.x, e.y - 50), Hex(0xffe066), grosso ? 34.0f : 26.0f);
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione(S(px, py), Hex(0xd8342a), 16, 260, 6, 0.8f);
        Suona("gi_colpito");
        inCarro = false;
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        const Ent* tem = nullptr; for (auto& e : ent) if (e.tipo == TEMPIO) tem = &e;
        Vector2 meta{ Sentiero(py - 300), py - 300 };
        bool finale = tem && py < tem->y + 950;
        if (finale) meta = aperto ? Vector2{ tem->x, tem->y - 80 } : Vector2{ tem->x + std::sin(tGioco * 0.8f) * 300, tem->y + 560 };
        if (!inCarro && !finale) for (auto& e : ent) if (!e.via && e.tipo == TIGRE && e.brucia <= 0 && e.benzina > 3 && std::fabs(e.y - py) < 500) { meta = { e.x, e.y }; if (std::hypot(e.x - px, e.y - py) < 120) p.salto = p.saltoP = true; break; }
        if (!finale) for (auto& e : ent) if (!e.via && e.tipo == FUSTO && std::fabs(e.y - py) < 380) { meta = { e.x, e.y }; break; }
        if (inCarro && (benzina < 2 || finale)) p.salto = p.saltoP = true;
        Vector2 dir = Vector2Normalize({ meta.x - px, meta.y - py });
        for (auto& c : colpi) if (c.nemico && !inCarro) {
            Vector2 rel{ px - c.x, py - c.y }; float d = Vector2Length(rel);
            if (d < 320 && Vector2DotProduct(rel, { c.vx, c.vy }) > 0) { Vector2 lat = Vector2Normalize({ -c.vy, c.vx }); if (Vector2DotProduct(lat, rel) < 0) lat = Vector2Negate(lat); float miss = std::fabs(Vector2DotProduct(lat, rel)); if (miss < 90) dir = Vector2Add(dir, Vector2Scale(lat, 3.0f * (1.2f - miss / 90))); }
        }
        for (auto& b : bombe) if (b.nemico && std::hypot(b.x1 - px, b.y1 - py) < 180) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ px - b.x1, py - b.y1 }), 3));
        for (auto& e : ent) if (!e.via && (e.tipo == SOLDATO || e.tipo == LANCIATORE) && !inCarro && std::hypot(e.x - px, e.y - py) < 150) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ px - e.x, py - e.y }), 1.5f));
        for (auto& e : ent) if (!e.via && e.tipo == TIGRE && e.brucia > 0 && std::hypot(e.x - px, e.y - py) < 300) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ px - e.x, py - e.y }), 3));
        float rr = inCarro ? 64.0f : 24.0f;
        fermo = Vector2Distance({ px, py }, ultimo) < 0.5f ? fermo + 1.0f / 60 : 0; ultimo = { px, py };
        if (viaPilota <= 0 && (Urta(px + dir.x * 40, py + dir.y * 40, rr) || fermo > 0.6f)) {
            static const Vector2 prove[6] = { { -1, -0.3f }, { 1, -0.3f }, { -1, 0.4f }, { 1, 0.4f }, { 0, 1 }, { 0, -1 } };
            int primo = ((int)(tGioco * 7)) % 2;
            scelta = { 0, 1 };
            for (int k = 0; k < 6; k++) { Vector2 w = Vector2Normalize(prove[k < 4 ? (k ^ primo) : k]); if (!Urta(px + w.x * 90, py + w.y * 90, rr)) { scelta = w; break; } }
            viaPilota = 0.8f; fermo = 0;
        }
        if (viaPilota > 0) { viaPilota -= 1.0f / 60; dir = scelta; }
        dir = Vector2Normalize(dir);
        p.x = dir.x; p.y = dir.y;
        const Ent* b = nullptr; float best = 1e9f;
        for (auto& e : ent) {
            if (e.via || e.tipo == TIGRE || e.tipo == FUSTO || e.tipo == TEMPIO) continue;
            float sy = e.y - camY; if (sy < 30 || sy > 1060) continue;
            float d = std::hypot(e.x - px, e.y - py);
            if (d < best) { best = d; b = &e; }
        }
        if (b) {
            p.mouse = S(b->x, b->y); p.mouseMosso = true;
            bool duro = b->tipo == CASAMATTA || b->tipo == COBRA;
            p.fuoco = p.fuocoP = !duro || inCarro;
            if (!inCarro && (duro || b->tipo == LANCIATORE) && best > 130 && best < 460 && granate > 0) p.bomba = p.bombaP = true;
        } else { p.mouse = S(px, py - 300); p.mouseMosso = true; }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color erba = ColoreDi(Liv(), "erba", Hex(0x4a8a3a));
        if (!SfondoProprio()) {
            DrawRectangle(0, HUD, 1920, 1080 - HUD, erba);
            for (int i = 0; i < 170; i++) {
                float y = Avvolgi(Hash01(i * 3 + 1) * 1800 - camY, 1800) - 360, x = Hash01(i * 3 + 2) * 1920;
                if (y < HUD + 30) continue;
                DrawEllipse((int)x, (int)y, 40 + 60 * Hash01(i * 5), 16 + 18 * Hash01(i * 7), ConAlfa(Mescola(erba, BLACK, 0.18f), 0.45f));
                if (i % 4 == 0) DrawCircleV({ x + 16, y - 6 }, 5, ConAlfa(i % 8 ? Hex(0xff5a8a) : Hex(0xffe04a), 0.85f));
            }
            Color fango = Mescola(erba, Hex(0x8a6a3a), 0.6f);
            for (float sy = HUD; sy < 1100; sy += 10) {
                float x0 = Sentiero(sy + camY), x1 = Sentiero(sy + 10 + camY);
                Vector2 a{ x0 - 100, sy }, b{ x0 + 100, sy }, c{ x1 + 100, sy + 10 }, d{ x1 - 100, sy + 10 };
                DrawTriangle(a, d, c, fango); DrawTriangle(a, c, b, fango); DrawTriangle(a, c, d, fango); DrawTriangle(a, b, c, fango);
            }
            for (float f : fiumi) {
                float sy = f - camY; if (sy < -120 || sy > 1200) continue;
                DrawRectangle(0, (int)(sy - 90), 1920, 180, Hex(0x3a8aa8, 230));
                for (int k = 0; k < 30; k++) { float x = std::fmod(k * 83.0f + tempo * 40, 1920.0f); DrawLineEx({ x, sy - 60 + (k % 6) * 22 }, { x + 36, sy - 60 + (k % 6) * 22 }, 3, ConAlfa(WHITE, 0.3f)); }
                DrawRectangle(0, (int)(sy - 94), 1920, 8, Mescola(erba, BLACK, 0.3f)); DrawRectangle(0, (int)(sy + 86), 1920, 8, Mescola(erba, WHITE, 0.15f));
                for (int k = 0; k < 9; k++) DrawCircleV({ Sentiero(f) - 120 + k * 30.0f, sy + std::sin(k * 1.7f) * 40 }, 12, Hex(0x8a8a7a));   // sassi del guado
            }
        }
        for (auto& o : ost) { float sy = o.y - camY; if (sy < -120 || sy > 1200) continue; if (o.forma == 1) arcade::Sprite(tSassi, o.x, sy, o.r / 50); }
        for (auto& e : ent) {
            float sy = e.y - camY; if (e.via || sy < -320 || sy > 1300) continue;
            if (DisegnaGrafica(Elem("nemici", e.tipo), { e.x, sy }, e.tipo == TEMPIO ? 300 : e.tipo == CASAMATTA || e.tipo == COBRA || e.tipo == TIGRE ? 160 : 70, "corsa|fermo", tempo, false)) continue;
            int fr = ((int)(e.t * 6)) % 2;
            switch (e.tipo) {
            case SOLDATO: case LANCIATORE: arcade::Sprite(tSol[e.tipo == SOLDATO ? 0 : 1][fr], e.x, sy, 0.8f, e.h * RAD2DEG); break;
            case CASAMATTA: arcade::Sprite(tCasa, e.x, sy, 0.8f, std::atan2(py - e.y, px - e.x) * RAD2DEG - 90); break;
            case COBRA: case TIGRE: {
                int k = e.tipo == COBRA ? 1 : 0;
                arcade::Sprite(tScafo[k], e.x, sy, 0.7f, e.h * RAD2DEG);
                arcade::Sprite(tTorre[k], e.x + std::cos(e.th) * 28, sy + std::sin(e.th) * 28, 0.7f, e.th * RAD2DEG);
                if (e.brucia > 0) Fiamme(e.x, sy);
                if (e.tipo == TIGRE && e.brucia <= 0 && !inCarro && std::hypot(e.x - px, e.y - py) < 300) Scritta("SALI (C)", e.x, sy - 90, 24, Hex(0xffe14a), 0);
                break;
            }
            case FUSTO: arcade::Sprite(tFusto, e.x, sy, 0.7f); Bagliore(e.x, sy, 30 + 8 * std::sin(tempo * 6), Hex(0xffd23a, 80)); break;
            case TEMPIO: arcade::Sprite(tTempio[aperto ? 1 : 0], e.x, sy, 1.0f); break;
            }
        }
        if (cAssente <= 0) arcade::Sprite(tCor[((int)cPasso) % 2], cx, cy - camY, 0.84f, cMira * RAD2DEG);
        if (!InMorte()) {
            float sy = py - camY;
            if (inCarro) {
                arcade::Sprite(tScafo[0], px, sy, 0.7f, carroH * RAD2DEG);
                arcade::Sprite(tTorre[0], px + std::cos(mira) * 28, sy + std::sin(mira) * 28, 0.7f, mira * RAD2DEG);
            } else if (!EroeProprio({ px, sy }, 70, InFesta() ? "festa" : "corsa")) arcade::Sprite(tRug[((int)passo) % 2], px, sy, 0.86f, mira * RAD2DEG);
        }
        for (auto& c : colpi) {
            Vector2 q = S(c.x, c.y);
            if (c.cannone) { Bagliore(q.x, q.y, 24, Hex(0xffb04a, 200)); DrawCircleV(q, 9, Hex(0x3a3a3a)); }
            else { Vector2 d = Vector2Normalize({ c.vx, c.vy }); DrawLineEx({ q.x - d.x * 16, q.y - d.y * 16 }, q, 4, c.nemico ? Hex(0xff8a5a) : Hex(0xffe14a)); }
        }
        for (auto& b : bombe) {
            float u = b.t / b.dur;
            Vector2 q = S(b.x0 + (b.x1 - b.x0) * u, b.y0 + (b.y1 - b.y0) * u);
            float alto = std::sin(u * PI_F) * 90;
            DrawEllipse((int)q.x, (int)q.y, 10, 5, ConAlfa(BLACK, 0.3f));
            DrawCircleV({ q.x, q.y - alto }, 10, Hex(0x3a4a2a)); DrawCircleV({ q.x - 3, q.y - alto - 3 }, 3, Hex(0xffffff, 120));
        }
        for (auto& o : ost) { if (o.forma != 0) continue; float sy = o.y - camY; if (sy < -140 || sy > 1220) continue; arcade::Sprite(tChioma[o.seme % 3], o.x, sy, o.r / 64); }
    }
    void Fiamme(float x, float y) {
        for (int i = 0; i < 8; i++) {
            float t = std::fmod(tempo * 1.6f + i * 0.13f, 1.0f);
            Vector2 q{ x - 50 + 100 * Hash01(i * 7), y + 20 - 120 * t };
            Bagliore(q.x, q.y, 30 * (1 - t) + 6, ConAlfa(i % 2 ? Hex(0xffb04a) : Hex(0xff5a1a), 1 - t));
        }
    }
    void HudExtra() override {
        Scritta(inCarro ? "BENZINA" : "GRANATE", 430, 24, 22, Hex(0xffd23a), -1);
        if (inCarro) { float f = Clamp(benzina / std::max(1.0f, NumDi(Gen(), "benzina", 30)), 0.0f, 1.0f); DrawRectangleRounded({ 430, 50, 240, 20 }, 0.5f, 6, Hex(0x2a2a1a)); DrawRectangleRounded({ 430, 50, 240 * f, 20 }, 0.5f, 6, f < 0.25f ? Hex(0xff5a3a) : Hex(0xffd23a)); }
        else { for (int i = 0; i < std::min(granate, 12); i++) { DrawCircleV({ 440.0f + i * 20, 60 }, 8, Hex(0x5a7a3a)); DrawCircleV({ 437.0f + i * 20, 57 }, 2, WHITE); } if (granate > 12) Scritta("+" + std::to_string(granate - 12), 690, 48, 22, WHITE, -1); }
        Scritta(cAssente > 0 ? "CORALLO TORNA..." : "CORALLO", 1260, 24, 22, Hex(0x8ac8ff), -1);
        float fatto = Clamp(-py / std::max(1.0f, lung), 0.0f, 1.0f);
        DrawRectangleRounded({ 1260, 50, 240, 20 }, 0.5f, 6, Hex(0x1a2a1a));
        DrawRectangleRounded({ 1260, 50, 240 * fatto, 20 }, 0.5f, 6, Hex(0x8ad84a));
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tRug[0], x, y, 0.28f * s, -90); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaGiungla() { return std::unique_ptr<GiocoArcade>(new Giungla()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaGiungla() { return sala::CreaGiungla(); }
}  // namespace arcade
