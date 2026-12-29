// GUARDIANO DELLE COLONIE - navetta a scorrimento orizzontale che protegge i coloni (genere dei difensori del pianeta, 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// La navetta Sentinella vola sopra il pianeta Verdemare, un mondo che gira su se stesso (uscendo da un lato si
// rientra dall'altro). I Rapitori scendono a prendere i coloni e li portano in alto: se ci arrivano diventano
// Mutanti. Colpisci il rapitore e riprendi al volo il colono che cade, poi posalo a terra. Il radar in alto mostra
// tutto il pianeta. Bombe a tutto schermo (poche!) e il salto nell'iperspazio per le situazioni disperate.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

constexpr float WX = 7680;   // larghezza del pianeta (4 schermi)
enum { RAPITORE, MUTANTE, BOMBARDIERE, BACCELLO, SCIAMINO, CACCIATORE, NTIPI };
const char* NOMI_N[NTIPI] = { "Rapitore", "Mutante", "Bombardiere", "Baccello", "Sciamino", "Cacciatore" };
const char* COL_N[NTIPI] = { "#7a3ad0", "#d83a6a", "#3a5ad8", "#a03ab8", "#ff8a2a", "#3ab86a" };
const int PUNTI_N[NTIPI] = { 150, 150, 250, 1000, 150, 200 };

struct Nem { int tipo = 0; float x = 0, y = 0, vx = 0, vy = 0, t = 0, tiro = 2; int stato = 0, preda = -1; bool via = false; };
struct Colono { float x = 0, y = 0, vy = 0, h0 = 0; int stato = 0; int dir = 1; int aspetto = 0; };   // 0 a terra, 1 rapito, 2 cade, 3 sulla navetta, 4 perso
struct Colpo { float x, y, vx, vy, vita; };
struct Raggio { float x, y; int dir; float len, vita; };

class Guardiano : public Sala {
public:
    const char* Nome() const override { return "guardiano"; }
    std::string Titolo() const override { return "Guardiano delle Colonie"; }
    std::string NomeEroe() const override { return "Sentinella"; }
    const char* Missione() const override { return "Proteggi i coloni di Verdemare dai Rapitori!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: spinta e giro della navetta. Su / giu': sali e scendi",
                 "Spazio / A / clic: raggio laser. Z / X / B / clic destro: bomba a tutto schermo",
                 "C / Maiuscolo / Y: salto nell'iperspazio (in un punto a caso del pianeta)",
                 "Riprendi i coloni che cadono e posali a terra: ognuno vale 500 punti" };
    }
    json GeneralePredefinito() const override {
        return { { "scafo", "#f4f4f8" }, { "strisce", "#d8342a" }, { "vetro", "#2ab8f0" }, { "velocitaEroe", 1500 }, { "bombe", 3 }, { "puntiColono", 500 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scafo", "Colore dello scafo"), Cn("strisce", "Colore delle strisce"), Cn("vetro", "Colore del vetro"),
                             N("velocitaEroe", "Velocita' massima (pixel al secondo)", 600, 2600, 20), N("bombe", "Bombe a ogni livello", 0, 9, 1),
                             N("puntiColono", "Punti per un colono salvato", 0, 5000, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "L'Alba su Verdemare", "Le Colline d'Ambra", "La Notte Viola", "Il Mare di Felci",
                                "Le Lune Gemelle", "La Tempesta Magnetica", "Il Cielo di Rame", "L'Ultima Difesa" };
        const char* cieli[8] = { "#2a2a6a", "#3a2a5a", "#1a1040", "#10304a", "#20204a", "#2a1030", "#3a2010", "#101028" };
        const char* suoli[8] = { "#3a9a5a", "#c8903a", "#7a4ab8", "#2a8a7a", "#8a9ab0", "#b83a6a", "#c86a2a", "#5a8a3a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "rapitori", 20 + 4 * k }, { "bombardieri", k < 1 ? 0 : std::min(5, 1 + k / 2) }, { "baccelli", k < 2 ? 0 : std::min(4, k / 2) },
                          { "coloni", 8 }, { "ondata", std::max(9.0, 16.0 - k) }, { "tiri", std::max(1.0, 2.6 - 0.2 * k) }, { "fretta", std::max(45, 90 - 6 * k) },
                          { "cielo", cieli[k] }, { "suolo", suoli[k] }, { "velocita", 0.85 + 0.05 * k }, { "bonus", 1500 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("rapitori", "Rapitori in tutto", 1, 60, 1), N("bombardieri", "Bombardieri", 0, 10, 1), N("baccelli", "Baccelli", 0, 10, 1),
                             N("coloni", "Coloni da proteggere", 1, 12, 1), N("ondata", "Secondi fra un'ondata e l'altra", 3, 40, 1),
                             N("tiri", "Secondi fra un tiro nemico e l'altro", 0.5, 8, 0.1, "%.1f"), N("fretta", "Secondi prima dei Cacciatori", 15, 300, 5),
                             Cn("cielo", "Colore del cielo"), Cn("suolo", "Colore del suolo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true,
                                   "Rapitore, Mutante, Bombardiere, Baccello, Sciamino e Cacciatore, in quest'ordine.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 5000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gu_laser", "Raggio laser" }, { "gu_esplodi", "Nemico colpito" }, { "gu_bomba", "Bomba" }, { "gu_iper", "Iperspazio" },
                 { "gu_rapito", "Colono rapito" }, { "gu_mutante", "Nasce un mutante" }, { "gu_salvo", "Colono salvato" }, { "gu_tiro", "Tiro nemico" } };
    }
    void CreaSuoni() override {
        CreaSuono("gu_laser", 0.18f, [](float t) { return 0.2f * Onda(1, (2400 - 9000 * t) * t) * Inviluppo(t, 0, 0.18f, 2); });
        CreaSuono("gu_esplodi", 0.45f, [](float t) { return 0.32f * Rumore() * Inviluppo(t, 0, 0.45f, 2.2f) + 0.12f * Onda(0, (180 - 140 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("gu_bomba", 1.2f, [](float t) { return 0.42f * Rumore() * Inviluppo(t, 0, 1.2f, 1.6f) + 0.25f * Onda(0, (90 - 50 * t) * t) * Inviluppo(t, 0, 1.0f, 1.2f); });
        CreaSuono("gu_iper", 0.7f, [](float t) { return 0.2f * Onda(0, (200 + 2400 * t * t) * t) * Inviluppo(t, 0, 0.7f, 1.2f); });
        CreaSuono("gu_rapito", 0.6f, [](float t) { return 0.2f * Onda(3, (700 + 200 * std::sin(t * 40)) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("gu_mutante", 0.7f, [](float t) { return 0.24f * Onda(1, (300 + 600 * std::fabs(std::sin(t * 30))) * t) * Inviluppo(t, 0, 0.7f, 1.4f); });
        CreaSuono("gu_salvo", 0.6f, [](float t) { static const float m[] = { 784, 988, 1175, 1568 }; int n = std::min(3, (int)(t * 7)); return 0.22f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.6f, 1.1f); });
        CreaSuono("gu_tiro", 0.15f, [](float t) { return 0.12f * Onda(3, (900 - 2000 * t) * t) * Inviluppo(t, 0, 0.15f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Guardiano - Tema", 140, 8, "E5:1 G5:1 B5:2 A5:1 G5:1 E5:2 D5:1 E5:1 G5:1 A5:1 B5:2 E6:2 D6:1 B5:1 A5:1 G5:1 A5:1 B5:1 G5:1 E5:1 E5:4",
                    "E4:1 G4:1 B4:1 G4:1 C4:1 E4:1 D4:1 F#4:1", "E2:1 E3:1 E2:1 E3:1 C2:1 C3:1 D2:1 D3:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Guardiano - Pattuglia", 156, 8, "A4:1 C5:1 E5:1 A5:1 G5:1 E5:1 C5:1 E5:1 F5:1 A5:1 C6:2 B5:1 G5:1 E5:2 A4:1 B4:1 C5:1 E5:1 D5:1 B4:1 G4:1 B4:1 A4:4",
                    "A3:1 C4:1 E4:1 C4:1 F3:1 A3:1 G3:1 B3:1", "A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 G1:1 G2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Guardiano - Notte viola", 124, 8, "D5:2 F5:1 A5:1 G5:2 F5:1 E5:1 D5:2 C5:1 D5:1 F5:2 A4:2 B4:1 D5:1 F5:1 E5:1 D5:1 C5:1 A4:1 C5:1 D5:4",
                    "D4:2 A3:2 Bb3:2 C4:2 D4:2 F4:2 A3:2 A3:2", "D2:1 A2:1 Bb1:1 F2:1 C2:1 G2:1 A1:1 A1:1", "K.h.S.h.K.hKS.hh"),
            Componi("Guardiano - Ultima difesa", 172, 8, "B5:1 A5:1 G5:1 F#5:1 E5:1 F#5:1 G5:2 A5:1 B5:1 D6:1 B5:1 A5:2 F#5:2 G5:1 A5:1 B5:1 E6:1 D6:1 B5:1 A5:1 F#5:1 E5:4",
                    "E4:1 G4:1 B4:1 G4:1 D4:1 F#4:1 A4:1 F#4:1", "E2:1 E3:1 E2:1 E3:1 D2:1 D3:1 D2:1 D3:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    float sx = 0, sy = 540, svx = 0, camX = 0, tTiro = 0, tLampo = 0, tIper = 0, fase0 = 0;
    int dir = 1, bombe = 3, daLanciare = 0, ondataN = 0;
    float tOndata = 0, tFretta = 0, tCacciatore = 0;
    bool pianetaPerso = false;
    std::vector<Nem> nem;
    std::vector<Colono> coloni;
    std::vector<Colpo> colpi;
    std::vector<Colpo> mine;
    std::vector<Raggio> raggi;
    Texture2D tNave{}, tNem[NTIPI][2]{}, tColono[2][2]{}, tMina{};
    std::string firma;

    // ---------------- grafica ----------------
    static void DipingiNemico(K& c, int tipo, const std::string& col, int f) {
        float b = f ? 4.0f : -4.0f;
        switch (tipo) {
        case RAPITORE: case MUTANTE: {
            bool mu = tipo == MUTANTE;
            Alone(c, 64, 70, 50, mu ? "#ff5a8a" : "#c8ff5a", 0.35f);
            for (int i = -1; i <= 1; i++) Arto(c, 64 + i * 24, 78, 64 + i * 34, 104 + b * i, 6, sh(col, -0.3f));
            Ovale(c, 64, 70, 56, 20, col);
            for (int i = 0; i < 5; i++) Tondo(c, 22 + i * 21, 74, 5, f == (i % 2) ? "#ffe14a" : "#ff8a2a", false);
            Ovale(c, 64, 52, 28, 22, mu ? "#a8ff5a" : "#c8ff5a");
            Occhi(c, 64, 50, 22, 8, 0, 0.3f, mu ? "#d82a2a" : "#2a2a2a");
            if (mu) { Sopracciglia(c, 64, 40, 22, 12, 0.6f, "#3a1a0a"); Bocca(c, 64, 62, 14, 4); }
            Lucido(c, 52, 40, 10, 6);
            break;
        }
        case BOMBARDIERE:
            Rett(c, 28, 34, 72, 60, 12, col);
            Poli(c, { 28, 50, 6, 40 + b, 6, 84 + b, 28, 76 }, sh(col, 0.2f));
            Poli(c, { 100, 50, 122, 40 - b, 122, 84 - b, 100, 76 }, sh(col, 0.2f));
            Rett(c, 40, 46, 48, 22, 8, "#1a1a3a");
            Occhi(c, 64, 57, 22, 7, 0, 0, "#ff3a3a");
            Tondo(c, 64, 100, 9, "#ff5a8a");
            Lucido(c, 40, 42, 12, 5);
            break;
        case BACCELLO:
            Alone(c, 64, 64, 54, "#e05aff", 0.35f);
            Ovale(c, 64, 64, 40, 50, col, 0.3f);
            for (int i = 0; i < 6; i++) Tondo(c, 64 + std::cos(i * 1.05f + b * 0.05f) * 24, 64 + std::sin(i * 1.05f) * 30, 7, "#ff8a2a");
            Occhi(c, 64, 60, 18, 7, 0, 0, "#2a2a2a");
            Lucido(c, 50, 40, 10, 14);
            break;
        case SCIAMINO:
            for (int i = 0; i < 8; i++) { float a = i * 0.785f + b * 0.05f; Poli(c, { 64 + std::cos(a) * 20, 64 + std::sin(a) * 20, 64 + std::cos(a + 0.2f) * 40, 64 + std::sin(a + 0.2f) * 40, 64 + std::cos(a + 0.4f) * 20, 64 + std::sin(a + 0.4f) * 20 }, sh(col, -0.2f)); }
            Tondo(c, 64, 64, 26, col);
            Occhi(c, 64, 62, 18, 7, 0, 0, "#2a2a2a");
            Sopracciglia(c, 64, 52, 18, 10, 0.6f, "#3a1a0a");
            Lucido(c, 54, 52, 8, 5);
            break;
        default:   // cacciatore: disco piatto coi denti
            Ovale(c, 64, 64, 60, 18, col);
            Ovale(c, 64, 56, 34, 12, sh(col, 0.35f));
            for (int i = 0; i < 6; i++) Poli(c, { 30.0f + i * 12, 74, 36.0f + i * 12, 86, 42.0f + i * 12, 74 }, "#ffffff");
            Occhi(c, 64, 56, 26, 6, 0, 0, "#d82a2a");
            Sopracciglia(c, 64, 48, 26, 10, 0.6f, "#1a3a1a");
            break;
        }
    }
    void PreparaGrafica() override {
        std::string sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xf4f4f8))), st = Esa(ColoreDi(Gen(), "strisce", Hex(0xd8342a))), ve = Esa(ColoreDi(Gen(), "vetro", Hex(0x2ab8f0)));
        std::string f = sc + st + ve;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a3ad0)));
        if (f == firma && tMina.id) return;
        firma = f;
        Libera(tNave); tNave = Dipinto(256, 128, [&](K& c) { DipingiNave(c, 140, 60, 0.95f, sc, st, ve, 1); });
        for (int k = 0; k < NTIPI; k++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a3ad0)));
            for (int i = 0; i < 2; i++) { Libera(tNem[k][i]); tNem[k][i] = Dipinto(128, 128, [&](K& c) { DipingiNemico(c, k, col, i); }); }
        }
        for (int a = 0; a < 2; a++) for (int i = 0; i < 2; i++) {
            Persona p;
            p.maglia = a ? "#5cc04a" : "#3aa0ff"; p.capelli = a ? "#222222" : "#6b3a1a"; p.stileCapelli = a ? 1 : 0; p.pelle = a ? "#c88a5a" : "#f5c49c";
            Libera(tColono[a][i]); tColono[a][i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, i ? 4 : 1, 0.3f); });
        }
        Libera(tMina); tMina = Dipinto(64, 64, [&](K& c) { Alone(c, 32, 32, 28, "#ff5ad8", 0.7f); for (int i = 0; i < 4; i++) Poli(c, { 32, 32, 32 + std::cos(i * 1.57f) * 26, 32 + std::sin(i * 1.57f) * 26, 32 + std::cos(i * 1.57f + 0.4f) * 8, 32 + std::sin(i * 1.57f + 0.4f) * 8 }, "#ffb0f0", false); Tondo(c, 32, 32, 8, "#ffffff", false); });
    }

    // ---------------- livello ----------------
    float Suolo(float x) const {
        float a = Avvolgi(x, WX) / WX * TAU;
        return 1000 - 70 * (0.5f + 0.5f * std::sin(a * 3 + fase0)) - 45 * (0.5f + 0.5f * std::sin(a * 7 + fase0 * 2)) - 20 * std::sin(a * 17);
    }
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 21);
        fase0 = r.F() * TAU;
        coloni.clear();
        int nc = std::max(1, std::min(12, IntDi(Liv(), "coloni", 8)));
        for (int i = 0; i < nc; i++) { Colono c; c.x = (i + 0.3f + 0.4f * r.F()) * WX / nc; c.y = Suolo(c.x); c.dir = r.P(0.5f) ? 1 : -1; c.aspetto = i % 2; coloni.push_back(c); }
        nem.clear();
        pianetaPerso = false;
        daLanciare = std::max(1, IntDi(Liv(), "rapitori", 12));
        int nb = std::max(0, IntDi(Liv(), "bombardieri", 1)), np = std::max(0, IntDi(Liv(), "baccelli", 0));
        for (int i = 0; i < nb; i++) { Nem n; n.tipo = BOMBARDIERE; n.x = WX * (0.3f + 0.4f * r.F()) + 2000; n.y = HUD + 200 + r.F() * 500; n.vx = r.P(0.5f) ? 110.0f : -110.0f; n.t = r.F() * 6; nem.push_back(n); }
        for (int i = 0; i < np; i++) { Nem n; n.tipo = BACCELLO; n.x = WX * (0.25f + 0.5f * r.F()) + 1500; n.y = HUD + 150 + r.F() * 600; n.vx = r.F(-60, 60); n.vy = r.F(-40, 40); nem.push_back(n); }
        bombe = std::max(0, std::min(9, IntDi(Gen(), "bombe", 3)));
        sx = 400; camX = sx - 600; tFretta = 0; tCacciatore = 0;
        Rinasci();
        tOndata = 1.0f; ondataN = 0;
    }
    void Rinasci() override {
        sy = 520; svx = 0; dir = 1; tTiro = 0; tIper = 0;
        colpi.clear(); mine.clear(); raggi.clear();
        camX = sx - 600;
        // i nemici troppo vicini si spostano lontano
        for (auto& n : nem) if (std::fabs(DiffAvvolta(n.x, sx, WX)) < 1100) n.x = Avvolgi(n.x + 2400, WX);
        for (auto& c : coloni) if (c.stato == 3) { c.stato = 0; c.y = Suolo(c.x); }
    }
    void Lancia(int quanti) {
        for (int i = 0; i < quanti && daLanciare > 0; i++, daLanciare--) {
            Nem n; n.tipo = pianetaPerso ? MUTANTE : RAPITORE;
            n.x = Avvolgi(sx + 1400 + caso.F() * (WX - 2800), WX); n.y = HUD + 40; n.vx = caso.P(0.5f) ? 70.0f : -70.0f; n.tiro = 1 + caso.F() * 3;
            nem.push_back(n);
        }
    }
    Vector2 Schermo(float x, float y) const { return { Avvolgi(x - camX + 960, WX) - 960, y }; }
    bool InVista(float x) const { float s = Avvolgi(x - camX + 960, WX) - 960; return s > -80 && s < 2000; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float vmax = NumDi(Gen(), "velocitaEroe", 1500);
        // ---- la navetta ----
        int vuole = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        if (vuole) { dir = vuole; svx += dir * vmax * 1.6f * dt; }
        else svx -= svx * std::min(1.0f, 1.6f * dt);
        svx = Clamp(svx, -vmax, vmax);
        sx = Avvolgi(sx + svx * dt, WX);
        sy = Clamp(sy + p.y * 620 * dt, HUD + 40, 1030);
        if (sy > Suolo(sx) - 26) sy = Suolo(sx) - 26;
        float camPrima = camX;
        float vuoleCam = sx - (dir > 0 ? 560.0f : 1360.0f) + svx * 0.12f;
        camX += DiffAvvolta(vuoleCam, camX, WX) * std::min(1.0f, 4.0f * dt);
        camX = Avvolgi(camX, WX);
        float dCam = DiffAvvolta(camX, camPrima, WX);
        for (auto& q : part.v) q.p.x -= dCam;
        tTiro -= dt; tLampo = std::max(0.0f, tLampo - dt); tIper = std::max(0.0f, tIper - dt);
        if ((p.fuocoP || (p.fuoco && tTiro <= -0.05f)) && tTiro <= 0) {
            tTiro = 0.14f; raggi.push_back({ Avvolgi(sx + dir * 70, WX), sy + 6, dir, 40, 0.22f }); Suona("gu_laser");
        }
        if (p.bombaP && bombe > 0) {
            bombe--; tLampo = 0.5f; Suona("gu_bomba"); Scuoti(0.5f);
            for (auto& n : nem) if (!n.via && InVista(n.x)) Abbatti(n);
            colpi.clear();
        }
        if (p.saltoP && tIper <= 0) {
            tIper = 1.2f; Suona("gu_iper");
            part.Esplosione(Schermo(sx, sy), Hex(0x9ff0ff), 30, 500, 6, 0.6f);
            sx = Avvolgi(sx + 1500 + caso.F() * (WX - 3000), WX); sy = HUD + 120 + caso.F() * 500; svx = 0;
            camX = sx - (dir > 0 ? 560.0f : 1360.0f);
            for (auto& n : nem) if (std::fabs(DiffAvvolta(n.x, sx, WX)) < 300 && std::fabs(n.y - sy) < 200) n.x = Avvolgi(n.x + 700, WX);
        }
        // ---- raggi ----
        for (auto& r : raggi) {
            r.len = std::min(1500.0f, r.len + 5200 * dt); r.vita -= dt;
            for (auto& n : nem) {
                if (n.via || std::fabs(n.y - r.y) > (n.tipo == SCIAMINO ? 26.0f : 34.0f)) continue;
                float d = DiffAvvolta(n.x, r.x, WX) * r.dir;
                if (d > -30 && d < r.len) { Abbatti(n); regista.Bersaglio(); r.vita = std::min(r.vita, 0.05f); r.len = d; break; }
            }
        }
        raggi.erase(std::remove_if(raggi.begin(), raggi.end(), [](const Raggio& r) { return r.vita <= 0; }), raggi.end());
        // ---- ondate ----
        tOndata -= dt; tFretta += dt;
        int vivi = 0; for (auto& n : nem) if (!n.via && n.tipo <= SCIAMINO) vivi++;
        if (daLanciare > 0 && (tOndata <= 0 || (vivi == 0 && tOndata < NumDi(Liv(), "ondata", 14) - 4))) { Lancia(5); ondataN++; tOndata = NumDi(Liv(), "ondata", 14); }
        if (tFretta > NumDi(Liv(), "fretta", 80)) {
            tCacciatore -= dt;
            if (tCacciatore <= 0) { tCacciatore = 7; Nem n; n.tipo = CACCIATORE; n.x = Avvolgi(sx - dir * 1100, WX); n.y = HUD + 100 + caso.F() * 400; nem.push_back(n); }
        }
        // ---- nemici ----
        float tiri = NumDi(Liv(), "tiri", 2.5f) / (0.85f + 0.3f * regista.sfida);
        size_t nPrima = nem.size();
        for (size_t i = 0; i < nPrima; i++) {
            Nem& n = nem[i];
            if (n.via) continue;
            float v = vel * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f;
            float dx = DiffAvvolta(sx, n.x, WX), dy = sy - n.y;
            n.t += dt;
            switch (n.tipo) {
            case RAPITORE:
                if (n.stato == 0) {   // cerca un colono
                    n.x = Avvolgi(n.x + n.vx * v * dt, WX);
                    float quota = 620 + 80 * std::sin(n.t * 0.7f + i);
                    n.y += Clamp(quota - n.y, -90.0f, 90.0f) * v * dt;
                    for (size_t k = 0; k < coloni.size(); k++) {
                        if (coloni[k].stato != 0 || Preso((int)k)) continue;
                        if (std::fabs(DiffAvvolta(coloni[k].x, n.x, WX)) < 14) { n.stato = 1; n.preda = (int)k; break; }
                    }
                } else if (n.stato == 1) {   // scende sul colono
                    Colono& c = coloni[n.preda];
                    if (c.stato != 0) { n.stato = 0; n.preda = -1; break; }
                    n.x = Avvolgi(n.x + Clamp(DiffAvvolta(c.x, n.x, WX), -60.0f, 60.0f) * 3 * dt, WX);
                    n.y += 150 * v * dt;
                    if (n.y >= c.y - 70) { c.stato = 1; n.stato = 2; Suona("gu_rapito"); }
                } else {   // sale col colono
                    n.y -= 60 * v * dt;
                    if (n.preda >= 0) { coloni[n.preda].x = n.x; coloni[n.preda].y = n.y + 70; }
                    if (n.y < HUD + 50) {
                        if (n.preda >= 0) { coloni[n.preda].stato = 4; part.Esplosione(Schermo(n.x, n.y + 60), Hex(0xffd2a8), 16, 200, 5, 0.6f); }
                        n.tipo = MUTANTE; n.stato = 0; n.preda = -1; Suona("gu_mutante");
                        ControllaPianeta();
                    }
                }
                break;
            case MUTANTE: case CACCIATORE: {
                float vm = n.tipo == MUTANTE ? 330.0f : std::max(500.0f, std::fabs(svx) * 0.95f);
                n.vx += Clamp(dx, -1.0f, 1.0f) * 900 * dt; n.vx = Clamp(n.vx, -vm * v, vm * v);
                n.vy = Clamp(dy * 2.0f, -260.0f, 260.0f) * v + std::sin(n.t * 9 + i) * 160;
                n.x = Avvolgi(n.x + n.vx * dt, WX); n.y = Clamp(n.y + n.vy * dt, HUD + 30, 1020);
                break;
            }
            case BOMBARDIERE:
                n.x = Avvolgi(n.x + n.vx * v * dt, WX); n.y += std::cos(n.t * 1.3f) * 80 * dt;
                n.tiro -= dt;
                if (n.tiro <= 0) { n.tiro = 1.6f; mine.push_back({ n.x, n.y + 30, 0, 0, 7 }); }
                break;
            case BACCELLO:
                n.x = Avvolgi(n.x + n.vx * v * dt, WX); n.y += n.vy * v * dt;
                if (n.y < HUD + 60 || n.y > 900) n.vy = -n.vy;
                break;
            case SCIAMINO:
                n.vx += Clamp(dx, -1.0f, 1.0f) * 1400 * dt; n.vx = Clamp(n.vx, -480 * v, 480 * v);
                n.vy += Clamp(dy, -1.0f, 1.0f) * 500 * dt; n.vy = Clamp(n.vy, -240 * v, 240 * v);
                n.x = Avvolgi(n.x + n.vx * dt, WX); n.y = Clamp(n.y + n.vy * dt, HUD + 30, 1020);
                break;
            }
            // tiri
            if (n.tipo != BACCELLO && n.tipo != BOMBARDIERE && InVista(n.x)) {
                n.tiro -= dt;
                if (n.tiro <= 0) {
                    n.tiro = tiri * (0.7f + 0.6f * caso.F()) * (n.tipo == SCIAMINO ? 2.5f : 1.0f);
                    float d = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
                    if (d > 160) { float vt = 380 * vel; colpi.push_back({ n.x, n.y, dx / d * vt + svx * 0.3f, dy / d * vt, 4 }); Suona("gu_tiro"); }
                }
            }
            // scontro con la navetta
            float rr = n.tipo == SCIAMINO ? 34.0f : 50.0f;
            if (std::fabs(dx) < rr + 30 && std::fabs(dy) < rr * 0.8f) { Schianto(); return; }
        }
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Nem& n) { return n.via; }), nem.end());
        // ---- colpi e mine ----
        for (auto& c : colpi) {
            c.x = Avvolgi(c.x + c.vx * dt, WX); c.y += c.vy * dt; c.vita -= dt;
            if (std::fabs(DiffAvvolta(c.x, sx, WX)) < 44 && std::fabs(c.y - sy) < 20) { Schianto(); return; }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.vita <= 0 || c.y < HUD || c.y > 1080; }), colpi.end());
        for (auto& m : mine) {
            m.vita -= dt;
            if (std::fabs(DiffAvvolta(m.x, sx, WX)) < 40 && std::fabs(m.y - sy) < 24) { Schianto(); return; }
        }
        mine.erase(std::remove_if(mine.begin(), mine.end(), [](const Colpo& c) { return c.vita <= 0; }), mine.end());
        // ---- coloni ----
        for (auto& c : coloni) {
            if (c.stato == 0) {
                c.x = Avvolgi(c.x + c.dir * 18 * dt, WX); c.y = Suolo(c.x);
                if (Hash01((unsigned)(tGioco * 0.5f) * 31 + (unsigned)(&c - &coloni[0])) < 0.002f) c.dir = -c.dir;
            } else if (c.stato == 2) {
                c.vy = std::min(c.vy + 160 * dt, 260.0f); c.y += c.vy * dt;
                if (std::fabs(DiffAvvolta(c.x, sx, WX)) < 60 && std::fabs(c.y - sy - 40) < 50) { c.stato = 3; Punti(IntDi(Gen(), "puntiColono", 500), Schermo(sx, sy - 60), Hex(0x8affa0), 36); Suona("gu_salvo"); }
                else if (c.y >= Suolo(c.x)) {
                    c.y = Suolo(c.x);
                    if (c.y - c.h0 > 330) { c.stato = 4; part.Esplosione(Schermo(c.x, c.y - 20), Hex(0xffd2a8), 14, 200, 5, 0.6f); ControllaPianeta(); }
                    else { c.stato = 0; Punti(250, Schermo(c.x, c.y - 70), Hex(0x8affa0), 30); }
                }
            } else if (c.stato == 3) {
                c.x = sx; c.y = sy + 50;
                if (sy > Suolo(sx) - 110) { c.stato = 0; c.y = Suolo(c.x); Punti(IntDi(Gen(), "puntiColono", 500), Schermo(c.x, c.y - 80), Hex(0x8affa0), 36); Suona("gu_salvo"); }
            }
        }
        // ---- fine del livello ----
        bool restano = daLanciare > 0;
        for (auto& n : nem) if (n.tipo != CACCIATORE) restano = true;
        if (!restano) {
            int salvi = 0; for (auto& c : coloni) if (c.stato != 4) salvi++;
            if (salvi) Punti(salvi * 100 * (livello + 1), { 960, 380 }, Hex(0x8affa0), 46);
            Completa();
            return;
        }
        regista.Osserva(dt, Clamp(DiffAvvolta(sx, camX, WX) / 1920, 0.0f, 1.0f), sy / 1080, p.fuoco);
    }
    bool Preso(int k) const { for (auto& n : nem) if (n.preda == k && !n.via) return true; return false; }
    void ControllaPianeta() {
        if (pianetaPerso) return;
        for (auto& c : coloni) if (c.stato != 4) return;
        pianetaPerso = true; Scuoti(0.8f); tLampo = 1.0f;
        Scritta2("IL PIANETA E' PERDUTO!", { 960, 420 }, Hex(0xff7a7a), 56, 2.5f);
        for (auto& n : nem) if (n.tipo == RAPITORE) { n.tipo = MUTANTE; n.preda = -1; }
    }
    void Abbatti(Nem& n) {
        if (n.via) return;
        n.via = true;
        Color col = ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0x7a3ad0));
        part.Esplosione(Schermo(n.x, n.y), col, 26, 420, 7, 0.7f);
        part.Esplosione(Schermo(n.x, n.y), Hex(0xffe14a), 12, 260, 5, 0.5f);
        Punti(IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]), Schermo(n.x, n.y - 40), Hex(0xffe066), 32);
        Suona("gu_esplodi");
        if (n.preda >= 0 && n.preda < (int)coloni.size() && coloni[n.preda].stato == 1) { coloni[n.preda].stato = 2; coloni[n.preda].vy = 0; coloni[n.preda].h0 = coloni[n.preda].y; }
        n.preda = -1;
        if (n.tipo == BACCELLO)
            for (int i = 0; i < 4; i++) { Nem s; s.tipo = SCIAMINO; s.x = n.x; s.y = n.y; s.vx = caso.F(-300, 300); s.vy = caso.F(-200, 200); s.tiro = 2 + caso.F() * 2; nem.push_back(s); }
    }
    void Schianto() {
        part.Esplosione(Schermo(sx, sy), Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione(Schermo(sx, sy), ColoreDi(Gen(), "strisce", Hex(0xd8342a)), 30, 400, 7, 1.0f);
        Perdi();
    }
    void StatoExtra(json& j) const override { (void)j; }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        // 1) colpi vicini: schivali in verticale
        for (auto& c : colpi) {
            float dx = DiffAvvolta(c.x, sx, WX), dy = c.y - sy;
            if (std::fabs(dx) < 260 && std::fabs(dy) < 70 && dx * c.vx < 0) { p.y = dy > 0 ? -1.0f : 1.0f; if (sy < HUD + 120) p.y = 1; if (sy > 900) p.y = -1; break; }
        }
        for (auto& m : mine) { float dx = DiffAvvolta(m.x, sx, WX); if (std::fabs(dx) < 300 && dx * dir > 0 && std::fabs(m.y - sy) < 60) p.y = m.y > sy ? -1.0f : 1.0f; }
        // 2) bomba se e' affollato
        int vicini = 0; for (auto& n : nem) if (InVista(n.x) && std::fabs(DiffAvvolta(n.x, sx, WX)) < 700) vicini++;
        if (vicini >= 5 && bombe > 0) { p.bomba = p.bombaP = true; }
        // 3) coloni che cadono o portati
        for (auto& c : coloni) if (c.stato == 2 || c.stato == 3) {
            float dx = DiffAvvolta(c.x, sx, WX);
            if (c.stato == 3) { if (p.y == 0) p.y = 1; return p; }
            if (std::fabs(dx) > 30) p.x = dx > 0 ? 1.0f : -1.0f;
            if (p.y == 0 && std::fabs(c.y - sy - 30) > 30) p.y = c.y > sy ? 1.0f : -1.0f;
            return p;
        }
        // 4) il bersaglio: rapitori che portano un colono, poi il piu' vicino
        const Nem* b = nullptr; float best = 1e9f;
        for (auto& n : nem) {
            float d = std::fabs(DiffAvvolta(n.x, sx, WX)) + std::fabs(n.y - sy) * 0.5f;
            if (n.tipo == RAPITORE && n.stato == 2) d *= 0.3f;
            if (d < best) { best = d; b = &n; }
        }
        if (!b) return p;
        float dx = DiffAvvolta(b->x, sx, WX), dy = b->y - sy;
        int verso = dx > 0 ? 1 : -1;
        float adx = std::fabs(dx);
        bool pericolo = (b->tipo == MUTANTE || b->tipo == SCIAMINO || b->tipo == CACCIATORE) && adx < 260;
        if (verso != dir) p.x = (float)verso;           // girati verso il bersaglio
        else if (pericolo) p.x = (float)-verso;         // troppo vicino: allontanati
        else if (adx > 650) p.x = (float)verso;
        if (p.y == 0) {
            if (pericolo && std::fabs(dy) < 90) p.y = dy > 0 ? -1.0f : 1.0f;
            else if (std::fabs(dy) > 14) p.y = dy > 0 ? 1.0f : -1.0f;
        }
        if (std::fabs(dy) < 34 && verso == dir && adx < 1500) p.fuoco = p.fuocoP = tTiro <= 0;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x2a2a6a)), suolo = ColoreDi(Liv(), "suolo", Hex(0x3a9a5a));
        if (!SfondoProprio()) {
            Nebulosa(Hex(0x05031a), cielo, ConAlfa(Hex(0x7a5ad8), 1), camX, tempo);
            Stelle(camX * 0.6f, 0, tempo);
            // un pianeta lontano con l'anello
            float px = Avvolgi(1400 - camX * 0.05f, 2600) - 340;
            DrawCircleGradient((int)px, 250, 70, ConAlfa(Mescola(suolo, WHITE, 0.3f), 0.9f), ConAlfa(Mescola(suolo, Hex(0x05031a), 0.6f), 0.95f));
            DrawEllipseLines((int)px, 250, 120, 22, ConAlfa(WHITE, 0.45f));
            // montagne lontane
            std::vector<Vector2> m;
            for (int i = 0; i <= 1920; i += 24) { float wx = camX * 0.4f + i; m.push_back({ (float)i, 1080 - (190 + 110 * std::sin(wx * 0.0037f + 1) + 60 * std::sin(wx * 0.011f) + 25 * std::sin(wx * 0.029f)) }); }
            Terreno(m, 1080, ConAlfa(Mescola(cielo, suolo, 0.45f), 0.85f), ConAlfa(Hex(0x05031a), 0.95f));
            for (size_t i = 0; i + 1 < m.size(); i++) DrawLineEx(m[i], m[i + 1], 2, ConAlfa(Mescola(cielo, WHITE, 0.4f), 0.5f));
        }
        // il suolo del pianeta
        if (!pianetaPerso) {
            std::vector<Vector2> t;
            for (int i = 0; i <= 1920; i += 12) t.push_back({ (float)i, Suolo(camX + i) });
            Terreno(t, 1080, suolo, Mescola(suolo, Hex(0x05031a), 0.75f));
            for (int i = 0; i < 26; i++) { float x = Avvolgi(Hash01(i * 5 + 7) * WX - camX, WX); if (x < 1940) { float y = Suolo(camX + x) + 30 + Hash01(i) * 40; DrawEllipse((int)x, (int)y, 18 + 10 * Hash01(i + 3), 7, ConAlfa(Mescola(suolo, Hex(0x05031a), 0.4f), 0.8f)); } }
            for (int i = 0; i < 1920; i += 12) {
                Vector2 a{ (float)i, Suolo(camX + i) }, b{ (float)i + 12, Suolo(camX + i + 12) };
                DrawLineEx(a, b, 5, Mescola(suolo, WHITE, 0.45f));
            }
        } else {
            for (int i = 0; i < 40; i++) { float x = Avvolgi(Hash01(i) * 1920 - camX * 0.9f, 1920), y = 900 + Hash01(i + 99) * 160; Bagliore(x, y, 40 + 30 * std::sin(tempo * 3 + i), ConAlfa(Hex(0xff6a2a), 0.4f)); }
        }
        // coloni
        for (auto& c : coloni) {
            if (c.stato == 4 || !InVista(c.x)) continue;
            Vector2 s = Schermo(c.x, c.y);
            bool br = c.stato != 0;
            arcade::Sprite(tColono[c.aspetto][br ? 1 : (((int)(tempo * 4)) % 2)], s.x, s.y - 30, 0.26f, 0, WHITE, c.dir < 0);
            if (c.stato == 2 && ((int)(tempo * 6)) % 2) Scritta("AIUTO!", s.x, s.y - 70, 22, Hex(0xffffff), 0);
        }
        // mine
        for (auto& m : mine) if (InVista(m.x)) { Vector2 s = Schermo(m.x, m.y); arcade::Sprite(tMina, s.x, s.y, 0.7f + 0.15f * std::sin(tempo * 10), tempo * 200); }
        // nemici
        for (size_t i = 0; i < nem.size(); i++) {
            const Nem& n = nem[i];
            if (!InVista(n.x)) continue;
            Vector2 s = Schermo(n.x, n.y);
            if (n.tipo == RAPITORE && n.stato == 2) DrawLineEx({ s.x, s.y + 20 }, { s.x, s.y + 50 }, 3, Hex(0xc8ff5a, 160));
            if (DisegnaGrafica(Elem("nemici", n.tipo), s, n.tipo == SCIAMINO ? 50.0f : 80.0f, "corsa|fermo", tempo, false)) continue;
            arcade::Sprite(tNem[n.tipo][((int)(tempo * 6) + (int)i) % 2], s.x, s.y, n.tipo == SCIAMINO ? 0.48f : 0.8f);
        }
        // colpi
        for (auto& c : colpi) { Vector2 s = Schermo(c.x, c.y); Bagliore(s.x, s.y, 22, Hex(0xff8a5a, 200)); DrawCircleV(s, 6, Hex(0xffffff)); }
        // raggi laser
        for (auto& r : raggi) {
            Vector2 a = Schermo(r.x, r.y);
            Color cr = ColorFromHSV(std::fmod(tempo * 600 + r.len, 360), 0.6f, 1);
            LineaNeon(a, { a.x + r.dir * r.len, a.y }, 5, cr);
        }
        // la navetta
        if (!InMorte()) {
            Vector2 s = Schermo(sx, sy);
            if (!EroeProprio(s, 70, InFesta() ? "festa" : "fermo", dir < 0)) {
                float fiamma = std::fabs(svx) / 1500.0f;
                Bagliore(s.x - dir * 110, s.y + 4, 50 + 60 * fiamma, Hex(0x7ad8ff, 180));
                arcade::Sprite(tNave, s.x, s.y, 0.75f, 0, tIper > 0.9f ? ConAlfa(WHITE, 0.5f) : WHITE, dir < 0);
            }
        }
        if (tLampo > 0) DrawRectangle(0, 0, 1920, 1080, ConAlfa(WHITE, std::min(0.8f, tLampo * 1.6f)));
    }
    void HudExtra() override {
        // bombe
        Scritta("BOMBE", 430, 30, 22, Hex(0xffb0d0), -1);
        for (int i = 0; i < bombe; i++) { DrawCircle(450 + i * 30, 66, 10, Hex(0xff5a8a)); DrawCircle(447 + i * 30, 63, 4, Hex(0xffffff, 180)); }
        // radar del pianeta
        Rectangle r{ 1240, 8, 360, 76 };
        DrawRectangleRounded(r, 0.2f, 6, Hex(0x05051a, 220));
        DrawRectangleRoundedLines(r, 0.2f, 6, Hex(0x5ad8ff, 160));
        auto RX = [&](float x) { return r.x + Avvolgi(x - camX - 960 + WX / 2, WX) / WX * r.width; };
        auto RY = [&](float y) { return r.y + 4 + (y - HUD) / (1080 - HUD) * (r.height - 8); };
        float v0 = RX(camX), v1 = RX(camX + 1920);
        DrawRectangleLinesEx({ std::min(v0, v1), r.y + 2, 1920 / WX * r.width, r.height - 4 }, 2, Hex(0xffffff, 120));
        if (!pianetaPerso) for (int i = 0; i < 60; i++) { float x = camX + 960 - WX / 2 + i * WX / 60; DrawCircleV({ RX(x), RY(Suolo(x)) }, 1.6f, ColoreDi(Liv(), "suolo", Hex(0x3a9a5a))); }
        for (auto& c : coloni) if (c.stato != 4) DrawRectangleV({ RX(c.x) - 2, RY(c.y) - 3 }, { 4, 6 }, c.stato == 0 ? Hex(0xffd2a8) : Hex(0xffffff));
        for (auto& n : nem) DrawCircleV({ RX(n.x), RY(n.y) }, 3, ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0x7a3ad0)));
        DrawCircleV({ RX(sx), RY(sy) }, 4, WHITE);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tNave, x, y, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaGuardiano() { return std::unique_ptr<GiocoArcade>(new Guardiano()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaGuardiano() { return sala::CreaGuardiano(); }
}  // namespace arcade
