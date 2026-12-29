// CIOTTOLO DELL'ISOLA - il ragazzo dell'eta' della pietra (genere "corsa sull'isola", 1986).
// Gioco originale di Mario Petramale - Elvantis.
//
// Il Re Testone ha portato via Perla, l'amica di Ciottolo, sull'Isola dei Totem. Ciottolo corre verso destra:
// l'energia cala sempre, e per tenerla su bisogna mangiare la frutta. Le uova nascondono l'ascia di pietra
// (da lanciare), lo skateboard (corre veloce e para un colpo), la fatina (per un po' niente fa male) e
// qualche volta il fungo amaro, che fa scendere l'energia piu' in fretta. Lumache, rane, api, serpenti; sassi
// che fanno inciampare e falo' da saltare. In fondo a ogni livello c'e' il totem d'arrivo, e ogni tanto il Re
// Testone in persona.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Terra { float x0, x1, y; };
struct Piano { float x0, x1, y; };
struct Bestia { int tipo = 0; float x = 0, y = 0, vx = 0, vy = 0, t = 0, base = 0, tSparo = 2, lampo = 0; int vita = 1, dir = -1, stato = 0; bool via = false, attivo = false, aTerra = true; };
struct Ostacolo { int tipo; float x, y; bool via = false; bool pestato = false; };     // 0 sasso, 1 falo'
struct Frutto { float x, y; int tipo; bool via = false; };
struct Uovo { float x, y; int dentro; bool via = false; };        // 0 ascia, 1 skateboard, 2 fatina, 3 fungo amaro, 4 frutta
struct Ascia { float x, y, vx, vy, giro = 0; bool via = false; };
struct Palla { float x, y, vx, vy; bool via = false; };
struct Sorpresa { float x, y, vy, t; int tipo; bool via = false; };   // un oggetto uscito dall'uovo

const char* NOMI_N[5] = { "Lumaca", "Rana", "Ape", "Serpente", "Re Testone" };
const char* COL_N[5] = { "#e8a040", "#4ab84a", "#ffd23a", "#c84a8a", "#8a6a4a" };
const int PUNTI_N[5] = { 100, 150, 200, 200, 5000 };
const char* FRUTTI[6] = { "Mela", "Banana", "Ananas", "Uva", "Anguria", "Cocco" };

class Ciottolo : public Sala {
public:
    const char* Nome() const override { return "ciottolo"; }
    std::string Titolo() const override { return "Ciottolo dell'Isola"; }
    std::string NomeEroe() const override { return "Ciottolo"; }
    const char* Missione() const override { return "Corri sull'isola, mangia la frutta e riporta a casa Perla!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: corri. Su, Z / X / B: salta",
                 "Spazio / A / clic: lancia l'ascia di pietra (se l'hai trovata in un uovo)",
                 "L'energia cala sempre: mangia la frutta! I sassi fanno inciampare, i falo' bruciano",
                 "Nelle uova: ascia, skateboard (para un colpo), fatina (nessun danno)... o il fungo amaro" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#5cb04a" }, { "capelli", "#2a1a10" }, { "velocitaEroe", 330 }, { "salto", 1050 }, { "consumo", 2.4 }, { "puntiFrutto", 100 }, { "energiaFrutto", 16 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore del gonnellino"), Cn("capelli", "Colore dei capelli"), N("velocitaEroe", "Velocita' (pixel al secondo)", 150, 600, 5),
                             N("salto", "Forza del salto", 700, 1500, 10), N("consumo", "Energia persa al secondo", 0, 10, 0.1, "%.1f"),
                             N("puntiFrutto", "Punti di un frutto", 0, 5000, 10), N("energiaFrutto", "Energia data da un frutto", 1, 60, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "La Spiaggia delle Conchiglie", "La Foresta delle Liane", "La Grotta dei Cristalli", "Gli Scogli del Mare",
                                "La Collina dei Totem", "Le Cascate", "Il Vulcano Brontolone", "Il Villaggio del Re Testone" };
        const char* cieli[8] = { "#7ac8f0", "#8ad0a8", "#3a3050", "#6ab0e8", "#f0b878", "#88c8e0", "#e87a4a", "#c890d8" };
        const char* terre[8] = { "#e8d090", "#7a5a3a", "#5a4a6a", "#a89878", "#b07a4a", "#6a7a5a", "#5a3a2a", "#8a6a4a" };
        const char* erbe[8] = { "#f0e0a8", "#4ab84a", "#8a7ab0", "#c8c0a0", "#6ab84a", "#4ac87a", "#3a2a2a", "#7ac84a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "lunghezza", 7000 + 600 * k }, { "fossi", 20 + 5 * k }, { "piani", 3 + k / 2 }, { "nemici", 6 + 2 * k }, { "sassi", 4 + k },
                          { "falo", k < 1 ? 0 : 2 + k / 2 }, { "uova", 4 }, { "frutta", 22 + 2 * k }, { "re", (k == 3 || k == 7) ? 1 : 0 }, { "vitaRe", 8 + 2 * k },
                          { "cielo", cieli[k] }, { "terra", terre[k] }, { "erba", erbe[k] }, { "pianta", 0 }, { "velocita", 0.9 + 0.04 * k }, { "bonus", 1500 + 400 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lunghezza", "Lunghezza del percorso (pixel)", 3000, 30000, 100), N("fossi", "Fossi nel terreno (%)", 0, 80, 1), N("piani", "Piattaforme sospese", 0, 30, 1),
                             N("nemici", "Animali lungo il percorso", 0, 60, 1), N("sassi", "Sassi", 0, 40, 1), N("falo", "Falo'", 0, 30, 1), N("uova", "Uova", 0, 20, 1),
                             N("frutta", "Frutti", 0, 80, 1), N("re", "Re Testone alla fine (0 = no, 1 = si')", 0, 1, 1), N("vitaRe", "Colpi per battere il Re Testone", 1, 80, 1),
                             Cn("cielo", "Colore del cielo"), Cn("terra", "Colore della terra"), Cn("erba", "Colore dell'erba"), N("pianta", "Pianta fissa (0 = nuova a ogni partita)", 0, 9999, 1) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Animali", true, "Lumaca, rana, ape, serpente (sputa) e il Re Testone.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 20000, 10) }), 5, 5, "Animale"));
        json s = json::array();
        for (int k = 0; k < 5; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ci_salto", "Salto" }, { "ci_ascia", "Lancio dell'ascia" }, { "ci_colpo", "Animale colpito" }, { "ci_frutto", "Frutto" }, { "ci_uovo", "Uovo rotto" },
                 { "ci_inciampa", "Inciampa nel sasso" }, { "ci_skate", "Skateboard" }, { "ci_fata", "Fatina" }, { "ci_fungo", "Fungo amaro" }, { "ci_fame", "Energia bassa" }, { "ci_totem", "Arrivo al totem" } };
    }
    void CreaSuoni() override {
        CreaSuono("ci_salto", 0.22f, [](float t) { return 0.18f * Onda(0, (300 + 700 * t) * t) * Inviluppo(t, 0, 0.22f, 1.4f); });
        CreaSuono("ci_ascia", 0.16f, [](float t) { return 0.18f * Rumore() * Inviluppo(t, 0, 0.16f, 2) * (0.5f + 0.5f * Onda(0, 220 * t)); });
        CreaSuono("ci_colpo", 0.3f, [](float t) { return 0.24f * Onda(1, (500 - 350 * t) * t) * Inviluppo(t, 0, 0.3f, 1.8f); });
        CreaSuono("ci_frutto", 0.25f, [](float t) { return 0.2f * Onda(3, (t < 0.07f ? 988 : 1480) * t) * Inviluppo(t, 0, 0.25f, 1.3f); });
        CreaSuono("ci_uovo", 0.25f, [](float t) { return 0.24f * Rumore() * Inviluppo(t, 0, 0.25f, 2.5f); });
        CreaSuono("ci_inciampa", 0.35f, [](float t) { return 0.22f * Onda(1, (220 - 120 * t) * t) * Inviluppo(t, 0, 0.35f, 1.5f); });
        CreaSuono("ci_skate", 0.5f, [](float t) { return 0.2f * Onda(0, (400 + 800 * t) * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("ci_fata", 1.0f, [](float t) { return 0.16f * (Onda(0, 1568 * t) + Onda(0, (1976 + 30 * std::sin(t * 40)) * t)) * Inviluppo(t, 0, 1.0f, 1.3f); });
        CreaSuono("ci_fungo", 0.6f, [](float t) { return 0.22f * Onda(2, (300 - 200 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("ci_fame", 0.3f, [](float t) { return 0.16f * Onda(1, 440 * t) * Inviluppo(t, 0, 0.3f, 1.4f); });
        CreaSuono("ci_totem", 1.0f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 784, 1047 }; int n = std::min(5, (int)(t * 7)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 1.0f, 1.1f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Ciottolo - Tema", 146, 8, "C5:1 E5:1 G5:1 E5:1 A5:1 G5:1 E5:2 F5:1 A5:1 C6:1 A5:1 G5:2 E5:2 D5:1 E5:1 F5:1 G5:1 A5:1 B5:1 C6:1 G5:1 C6:4",
                    "C4:1 E4:1 F4:1 A4:1 F4:1 C4:1 G4:1 B3:1", "C2:1 G2:1 F2:1 C3:1 F2:1 C3:1 G2:1 D3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Ciottolo - Corri sull'isola", 168, 8, "G5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:1 D5:1 E5:1 G5:1 E5:1 D5:2 G4:2 A4:1 C5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:4",
                    "C4:1 E4:1 A3:1 C4:1 F3:1 A3:1 G3:1 B3:1", "C2:1 C3:1 A1:1 A2:1 F1:1 F2:1 G1:1 G2:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Ciottolo - La grotta", 120, 8, "E5:2 D5:1 B4:1 C5:2 A4:2 B4:1 C5:1 D5:1 E5:1 G5:2 F#5:2 E5:1 D5:1 B4:1 G4:1 A4:1 B4:1 C5:1 D5:1 E5:4",
                    "E4:2 C4:2 A3:2 B3:2 E4:2 D4:2 C4:2 B3:2", "E2:1 B2:1 A1:1 E2:1 G1:1 D2:1 B1:1 F#2:1", "K.h.S.h.K.h.S.hh"),
            Componi("Ciottolo - Il Re Testone", 176, 8, "A4:1 A4:1 C5:1 A4:1 E5:1 D#5:1 E5:1 A5:1 G5:1 E5:1 C5:1 E5:1 D5:2 B4:2 A4:1 B4:1 C5:1 D5:1 E5:1 G#5:1 B5:1 G#5:1 A5:4",
                    "A3:1 C4:1 E4:1 C4:1 F3:1 A3:1 E3:1 G#3:1", "A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 E1:1 E2:1", "KhhSKhhSKhhSKhSS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    static constexpr float SUOLO = 1080;
    float lung = 8000, xTotem = 7800;
    std::vector<Terra> terra;
    std::vector<Piano> piani;
    std::vector<Bestia> bestie, bestie0;
    std::vector<Ostacolo> ostacoli, ostacoli0;
    std::vector<Frutto> frutti, frutti0;
    std::vector<Uovo> uova, uova0;
    std::vector<Ascia> asce;
    std::vector<Palla> palle;
    std::vector<Sorpresa> sorprese;
    float ex = 200, ey = 900, evx = 0, evy = 0; bool aTerra = true; int vista = 1;
    float energia = 100, tInciampa = 0, tFata = 0, tFungo = 0, tLancio = 0, tPasso = 0, camX = 0, tFame = 0;
    bool haAscia = false, skate = false, reVisto = false, reBattuto = false, arrivato = false;
    int vitaRe = 1, vitaReMax = 1;
    float xCartello[3]{};
    int cartelli = 0;
    Texture2D tCi[8]{};   // 0 fermo, 1-4 corsa, 5 salto, 6 lancio, 7 colpito
    Texture2D tFesta{}, tLum[2]{}, tRana[2]{}, tApe[2]{}, tSerp[2]{}, tRe[2]{}, tSasso{}, tFalo[2]{}, tFrutti[6]{}, tUovo{}, tAsciaT{}, tSkate{}, tFata_{}, tFungo_{}, tTotem{}, tFuoco{}, tPerla{};
    std::string firma;

    // ---------------- grafica ----------------
    Persona Lui() const {
        Persona p;
        p.pelle = "#e0a070"; p.capelli = Esa(ColoreDi(Gen(), "capelli", Hex(0x2a1a10))); p.stileCapelli = 3; p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0x5cb04a)));
        p.gambeNude = true; p.braccia_nude = true; p.scarpe = "#8a5a30";
        return p;
    }
    static void DipingiBestia(K& c, int tipo, const std::string& col, int fo) {
        if (tipo == 0) {   // lumaca
            Ovale(c, 60, 104, 46, 12, sh(col, 0.2f));
            Arto(c, 98, 100, 108, 70, 10, sh(col, 0.2f)); Arto(c, 104, 72, 100, 52, 3, "#3a2a1a"); Arto(c, 110, 72, 118, 54, 3, "#3a2a1a");
            Tondo(c, 100, 50, 5, "#ffffff"); Tondo(c, 118, 52, 5, "#ffffff");
            Tondo(c, 56, 72, 32 + (fo ? 2 : 0), col);
            Curva(c, 56, 72, 70, 56, 62, 88, 5, sh(col, -0.35f)); Tondo(c, 56, 72, 10, sh(col, -0.2f), false);
            Lucido(c, 42, 56, 10, 6);
        } else if (tipo == 1) {   // rana
            float s = fo ? 14.0f : 0.0f;
            Ovale(c, 40, 104 - s, 22, 10, sh(col, -0.2f), 0.3f); Ovale(c, 90, 104 - s, 22, 10, sh(col, -0.2f), -0.3f);
            Ovale(c, 64, 84 - s, 40, 28, col);
            Ovale(c, 64, 94 - s, 26, 14, "#f0f0b0", 0, false);
            Tondo(c, 46, 58 - s, 14, col); Tondo(c, 82, 58 - s, 14, col);
            Occhi(c, 64, 56 - s, 36, 8, 0.2f, 0, "#1a1a1a");
            Bocca(c, 64, 84 - s, 26, 0);
        } else if (tipo == 2) {   // ape
            float a = fo ? -24.0f : 10.0f;
            Ovale(c, 50, 42 + a * 0.3f, 22, 14, "rgba(220,240,255,0.85)", -0.5f + a * 0.01f); Ovale(c, 76, 40 + a * 0.3f, 22, 14, "rgba(220,240,255,0.85)", 0.5f);
            Ovale(c, 64, 70, 34, 26, col);
            for (int i = 0; i < 3; i++) Rett(c, 46.0f + i * 14, 48, 7, 44, 3, "#2a2a2a", false);
            Poli(c, { 28, 70, 12, 74, 28, 78 }, "#2a2a2a");
            Tondo(c, 98, 62, 15, col); Occhi(c, 102, 60, 0, 6, 0.6f, 0, "#1a1a1a");
            Sopracciglia(c, 102, 52, 0, 9, 0.5f, "#2a2a2a");
        } else if (tipo == 3) {   // serpente
            Curva(c, 20, 110, 50, 120, 70, 100, 20, col);
            Curva(c, 70, 100, 90, 80, 80, 54, 18, col);
            Tondo(c, 84, 46, 18, col);
            Occhi(c, 90, 40, 0, 6, 0.6f, 0, "#ffd23a");
            Sopracciglia(c, 90, 32, 0, 10, 0.6f, "#2a1a1a");
            if (fo) Poli(c, { 100, 52, 116, 50, 110, 58 }, "#e8242a");
            for (int i = 0; i < 4; i++) Tondo(c, 30.0f + i * 16, 108.0f - i * 4, 4, sh(col, 0.3f), false);
        }
    }
    static void DipingiRe(K& c, const std::string& col, int fo) {
        // una grande maschera di pietra con le piume
        for (int i = 0; i < 5; i++) { float a = -0.8f + i * 0.4f; Ovale(c, 128 + std::sin(a) * 90, 60 - std::cos(a) * 30, 14, 40, i % 2 ? "#e8342a" : "#3a8ae8", a); }
        Rett(c, 50, 50, 156, 170, 40, col);
        Rett(c, 66, 70, 124, 24, 8, sh(col, -0.25f));
        Tondo(c, 96, 120, 20, "#ffffff"); Tondo(c, 160, 120, 20, "#ffffff");
        Tondo(c, 100, 122, 9, "#1a1a1a"); Tondo(c, 156, 122, 9, "#1a1a1a");
        Sopracciglia(c, 128, 96, 64, 30, 0.5f, "#2a1a10");
        Rett(c, 90, 166, 76, 22 + (fo ? 14 : 0), 8, "#2a1a10");
        for (int i = 0; i < 4; i++) Rett(c, 96.0f + i * 18, 166, 12, 10, 2, "#ffffff", false);
        Lucido(c, 76, 76, 20, 10);
    }
    void PreparaGrafica() override {
        Persona p = Lui();
        std::string f = p.maglia + p.capelli;
        for (int k = 0; k < 5; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", WHITE));
        if (f == firma && tPerla.id) return;
        firma = f;
        Libera(tCi[0]); tCi[0] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
        for (int i = 0; i < 4; i++) { Libera(tCi[1 + i]); tCi[1 + i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 4.0f); }); }
        Libera(tCi[5]); tCi[5] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 2, 0.5f); });
        Libera(tCi[6]); tCi[6] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 6, 0.6f); });
        Libera(tCi[7]); tCi[7] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 4, 0.5f); });
        Persona pe; pe.pelle = "#e8b080"; pe.capelli = "#e8a030"; pe.stileCapelli = 2; pe.maglia = "#f0609a"; pe.gambeNude = true; pe.braccia_nude = true; pe.ciglia = true; pe.scarpe = "#8a5a30";
        Libera(tPerla); tPerla = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, pe, 4, 0.3f); });
        Texture2D* T[4] = { tLum, tRana, tApe, tSerp };
        for (int k = 0; k < 4; k++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", WHITE));
            for (int i = 0; i < 2; i++) { Libera(T[k][i]); T[k][i] = Dipinto(128, 128, [&](K& c) { DipingiBestia(c, k, col, i); }); }
        }
        std::string cr = Esa(ColoreDi(Elem("nemici", 4), "colore", Hex(0x8a6a4a)));
        for (int i = 0; i < 2; i++) { Libera(tRe[i]); tRe[i] = Dipinto(256, 256, [&](K& c) { DipingiRe(c, cr, i); }); }
        Libera(tSasso); tSasso = Dipinto(96, 64, [&](K& c) { Ovale(c, 48, 40, 38, 22, "#9a9488"); Tondo(c, 36, 36, 4, "#7a7468", false); Lucido(c, 32, 28, 10, 5); });
        for (int i = 0; i < 2; i++) {
            Libera(tFalo[i]);
            tFalo[i] = Dipinto(96, 128, [&](K& c) {
                Arto(c, 20, 116, 76, 100, 9, "#6a4a2a"); Arto(c, 20, 100, 76, 116, 9, "#8a5a2a");
                float h = i ? 10.0f : 0.0f;
                c.beginPath(); c.moveTo(18, 104); c.quadraticCurveTo(22, 50 - h, 48, 16 - h); c.quadraticCurveTo(74, 50 - h, 78, 104); c.closePath();
                c.fillStyle(lg(48, 10, 48, 104, { "#ffe060", "#ff9a2a", "#e8342a" })); c.fill(); c.strokeStyle(V("#a8241a")); c.lineWidth(3); c.stroke();
                Ovale(c, 48, 86, 14, 18 + h * 0.5f, "#fff4a0", 0, false);
            });
        }
        for (int k = 0; k < 6; k++) {
            Libera(tFrutti[k]);
            tFrutti[k] = Dipinto(96, 96, [&](K& c) {
                if (k == 0) { Tondo(c, 48, 54, 26, "#e83a3a"); Arto(c, 48, 30, 52, 16, 4, "#6a4a2a"); Ovale(c, 62, 22, 10, 5, "#5ac84a", 0.4f); Lucido(c, 38, 44, 7, 5); }
                else if (k == 1) { c.beginPath(); c.moveTo(18, 40); c.quadraticCurveTo(40, 86, 82, 50); c.quadraticCurveTo(44, 66, 26, 34); c.closePath(); c.fillStyle(lg(18, 30, 82, 80, { "#fff07a", "#f0d02a", "#c8a01a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke(); }
                else if (k == 2) { Ovale(c, 48, 60, 22, 28, "#e8b030"); for (int i = 0; i < 3; i++) Linea(c, 30, 46.0f + i * 14, 66, 52.0f + i * 14, 2, "#a87a20"); for (int i = 0; i < 4; i++) Poli(c, { 48, 34, 34.0f + i * 9, 8, 44.0f + i * 4, 30 }, "#4ab84a"); }
                else if (k == 3) { for (int i = 0; i < 6; i++) Tondo(c, 36.0f + (i % 3) * 13 + (i / 3) * 6, 40.0f + (i / 3) * 14, 10, "#8a3ad8"); Tondo(c, 50, 72, 10, "#8a3ad8"); Arto(c, 50, 30, 56, 16, 4, "#4a8a2a"); }
                else if (k == 4) { Poli(c, { 14, 40, 82, 40, 48, 84 }, "#e8343a"); Poli(c, { 10, 34, 86, 34, 82, 44, 14, 44 }, "#4ab84a"); for (int i = 0; i < 4; i++) Ovale(c, 30.0f + i * 12, 52.0f + (i % 2) * 8, 3, 5, "#2a1a1a", 0, false); }
                else { Tondo(c, 48, 52, 26, "#8a5a30"); Tondo(c, 40, 44, 4, "#3a2a1a", false); Tondo(c, 54, 44, 4, "#3a2a1a", false); Tondo(c, 47, 56, 4, "#3a2a1a", false); Lucido(c, 38, 40, 7, 5); }
            });
        }
        Libera(tUovo); tUovo = Dipinto(96, 112, [&](K& c) { Ovale(c, 48, 60, 34, 44, "#fff8e8"); for (int i = 0; i < 5; i++) Tondo(c, 30.0f + (i * 17) % 40, 40.0f + (i * 23) % 50, 6, "#e86aa8", false); Lucido(c, 36, 36, 8, 12); });
        Libera(tAsciaT); tAsciaT = Dipinto(64, 64, [&](K& c) { Arto(c, 12, 54, 44, 16, 6, "#8a5a2a"); Ovale(c, 44, 18, 16, 11, "#9a9488", 0.6f); Lucido(c, 40, 14, 4, 3); });
        Libera(tSkate); tSkate = Dipinto(128, 48, [&](K& c) { Rett(c, 10, 12, 108, 14, 7, "#e8642a"); Linea(c, 18, 16, 110, 16, 3, "#ffb04a"); Tondo(c, 30, 34, 9, "#3a3a3a"); Tondo(c, 98, 34, 9, "#3a3a3a"); });
        Libera(tFata_); tFata_ = Dipinto(96, 96, [&](K& c) { Ovale(c, 30, 40, 18, 10, "rgba(255,230,255,0.8)", -0.5f); Ovale(c, 66, 40, 18, 10, "rgba(255,230,255,0.8)", 0.5f); Tondo(c, 48, 50, 14, "#ffd0e8"); Occhi(c, 48, 48, 10, 4, 0, 0, "#3a7ad8"); Arto(c, 48, 62, 48, 80, 8, "#f8a0d0"); Alone(c, 48, 50, 40, "#fff0a0", 0.4f); });
        Libera(tFungo_); tFungo_ = Dipinto(96, 96, [&](K& c) { Rett(c, 38, 50, 20, 34, 6, "#f0e8d0"); Ovale(c, 48, 46, 34, 22, "#5a3a7a"); Tondo(c, 36, 40, 5, "#c8a8e8", false); Tondo(c, 60, 38, 6, "#c8a8e8", false); Occhi(c, 48, 66, 10, 4, 0, 0.5f, "#3a3a3a", 0.5f); });
        Libera(tTotem); tTotem = Dipinto(128, 384, [&](K& c) {
            for (int i = 0; i < 3; i++) {
                float y = 20 + i * 120.0f; std::string col = i == 0 ? "#c8603a" : i == 1 ? "#3a8ae8" : "#e8b030";
                Rett(c, 20, y, 88, 112, 16, col); Tondo(c, 46, y + 44, 12, "#ffffff"); Tondo(c, 82, y + 44, 12, "#ffffff"); Tondo(c, 46, y + 46, 5, "#1a1a1a"); Tondo(c, 82, y + 46, 5, "#1a1a1a"); Rett(c, 42, y + 74, 44, 14, 5, "#2a1a10");
            }
            Poli(c, { 0, 28, 20, 40, 20, 70 }, "#4ab84a"); Poli(c, { 128, 28, 108, 40, 108, 70 }, "#4ab84a");
        });
        Libera(tFuoco); tFuoco = Dipinto(64, 64, [&](K& c) { Tondo(c, 32, 32, 18, "#ff6a2a"); Tondo(c, 34, 30, 10, "#ffe060", false); });
    }

    // ---------------- livello ----------------
    float SuoloA(float x) const { for (auto& t : terra) if (x >= t.x0 && x < t.x1) return t.y; return 1e9f; }
    bool Atterra(float x, float y0, float y1, float& yAt) const {
        float best = 1e9f, gy = SuoloA(x);
        if (y0 <= gy + 1 && y1 >= gy) best = gy;
        for (auto& p : piani) if (x >= p.x0 && x <= p.x1 && y0 <= p.y + 1 && y1 >= p.y) best = std::min(best, p.y);
        if (best < 1e8f) { yAt = best; return true; }
        return false;
    }
    bool Sostenuto(float x, float y) const {
        if (std::fabs(SuoloA(x) - y) < 1.5f) return true;
        for (auto& p : piani) if (x >= p.x0 && x <= p.x1 && std::fabs(p.y - y) < 1.5f) return true;
        return false;
    }
    bool Piatto(float x, float w) const { float g = SuoloA(x); return g < 2000 && SuoloA(x - w) == g && SuoloA(x + w) == g; }
    void IniziaLivello() override {
        int pianta = IntDi(Liv(), "pianta", 0);
        Caso r; r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 13 : seme * 7919 + (uint64_t)livello * 131 + 41);
        lung = std::max(3000.0f, NumDi(Liv(), "lunghezza", 8000));
        bool re = IntDi(Liv(), "re", 0) != 0;
        xTotem = re ? lung - 260 : lung - 400;
        terra.clear(); piani.clear(); bestie0.clear(); ostacoli0.clear(); frutti0.clear(); uova0.clear();
        float fossi = NumDi(Liv(), "fossi", 20) / 100.0f;
        float arena = re ? lung - 1800 : lung - 700;
        for (int k = 0; k < 3; k++) xCartello[k] = lung * (k + 1) / 4.0f;
        float x = 0, y = 900;
        while (x < lung) {
            float w = r.F(450, 950);
            if (x < 800) w = 900;
            if (x + w > arena - 150 || x >= arena - 150) w = lung - x;
            terra.push_back({ x, x + w, y });
            x += w;
            if (x >= lung) break;
            bool vicinoCartello = false; for (float c : xCartello) if (std::fabs(x - c) < 300) vicinoCartello = true;
            if (r.P(fossi) && x < arena - 500 && !vicinoCartello) {
                float gap = r.F(110, 200);
                if (gap > 160 || r.P(0.3f)) piani.push_back({ x + gap * 0.5f - 70, x + gap * 0.5f + 70, y - 150 });   // una roccia a mezz'aria
                x += gap;
            }
            float ny = y + (r.P(0.5f) ? -60.0f : 60.0f);
            if (ny < 780) ny = 840; if (ny > 960) ny = 900;
            if (x >= arena - 150) ny = 900;
            y = ny;
        }
        int np = std::max(0, std::min(30, IntDi(Liv(), "piani", 3)));
        for (int k = 0; k < np; k++) { float px = r.F(900, arena - 600), gy = SuoloA(px); if (gy > 2000) continue; piani.push_back({ px, px + r.F(200, 340), gy - r.F(170, 200) }); }
        auto posto = [&](float da, float a, float w) { for (int prova = 0; prova < 40; prova++) { float px = r.F(da, a); if (Piatto(px, w)) return px; } return -1.0f; };
        int ns = std::max(0, std::min(40, IntDi(Liv(), "sassi", 4)));
        for (int k = 0; k < ns; k++) { float px = posto(900, arena - 300, 150); if (px > 0) ostacoli0.push_back({ 0, px, SuoloA(px), false, false }); }
        int nf = std::max(0, std::min(30, IntDi(Liv(), "falo", 0)));
        for (int k = 0; k < nf; k++) { float px = posto(1200, arena - 300, 170); if (px > 0) ostacoli0.push_back({ 1, px, SuoloA(px), false, false }); }
        int nb = std::max(0, std::min(60, IntDi(Liv(), "nemici", 8)));
        for (int k = 0; k < nb; k++) {
            int tipo = livello < 1 ? (r.P(0.7f) ? 0 : 2) : livello < 2 ? r.I(0, 2) : r.I(0, 3);
            Bestia b; b.tipo = tipo;
            float px = posto(1000, arena - 200, 40); if (px < 0) continue;
            bool vicino = false; for (auto& o : bestie0) if (std::fabs(o.x - px) < 300) vicino = true;
            if (vicino) continue;
            b.x = px; b.y = tipo == 2 ? SuoloA(px) - r.F(200, 280) : SuoloA(px); b.base = tipo == 2 ? SuoloA(px) - b.y : b.y; b.vy = SuoloA(px); b.tSparo = r.F(1, 3);
            bestie0.push_back(b);
        }
        int nu = std::max(0, std::min(20, IntDi(Liv(), "uova", 4)));
        for (int k = 0; k < nu; k++) {
            float px = -1;
            for (int prova = 0; prova < 12; prova++) {
                px = posto(600 + k * (arena - 900) / std::max(1, nu), 600 + (k + 1) * (arena - 900) / std::max(1, nu), 30);
                bool vicino = false; for (auto& o : ostacoli0) if (std::fabs(o.x - px) < 140) vicino = true;
                if (px > 0 && !vicino) break;
                px = -1;
            }
            if (k == 0 && Piatto(650, 30)) px = 650;   // la prima uova (con l'ascia) subito all'inizio
            if (px < 0) continue;
            int d = k == 0 ? 0 : (r.P(0.18f) ? 3 : r.I(0, 2));
            if (k == 1 && r.P(0.6f)) d = 1;
            uova0.push_back({ px, SuoloA(px), d });
        }
        int nfr = std::max(0, std::min(80, IntDi(Liv(), "frutta", 22)));
        for (int k = 0; k < nfr; k++) {
            float px = 500 + (k + r.F()) * (arena - 700) / std::max(1, nfr);
            float gy = SuoloA(px); if (gy > 2000) gy = 900;
            for (auto& p : piani) if (px >= p.x0 && px <= p.x1) gy = std::min(gy, p.y);
            frutti0.push_back({ px, gy - r.F(70, 230), r.I(0, 5) });
        }
        if (livello == 0) haAscia = false;
        skate = false; cartelli = 0;
        Rinasci();
    }
    void Rinasci() override {
        float x0 = cartelli > 0 ? xCartello[cartelli - 1] + 40 : 200;
        ex = x0; ey = SuoloA(ex); if (ey > 2000) ey = 900; evx = evy = 0; aTerra = true; vista = 1;
        energia = 100; tInciampa = 0; tFata = 0; tFungo = 0; tLancio = 0; skate = false; tFame = 0;
        bestie.clear(); for (auto& b : bestie0) if (b.x > x0 + 500) bestie.push_back(b);
        ostacoli = ostacoli0; frutti.clear(); for (auto& f : frutti0) if (f.x > x0) frutti.push_back(f);
        uova.clear(); for (auto& u : uova0) if (u.x > x0 + 100) uova.push_back(u);
        asce.clear(); palle.clear(); sorprese.clear();
        reVisto = false; reBattuto = false; arrivato = false;
        camX = std::max(0.0f, ex - 700);
    }

    // ---------------- gioco ----------------
    float VelN(int tipo) const { return Velocita() * NumDi(Elem("nemici", tipo), "velocita", 100) / 100.0f * (0.85f + 0.25f * regista.sfida); }
    void Colpito() {
        if (tFata > 0 || InMorte()) return;
        if (skate) { skate = false; tInciampa = 0.6f; evy = -500; aTerra = false; Suona("ci_inciampa"); part.Esplosione({ ex - camX, ey - 10 }, Hex(0xe8642a), 16, 300, 6, 0.6f); tFata = 1.2f; return; }
        part.Esplosione({ ex - camX, ey - 60 }, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi();
    }
    void Gioca(float dt, const Pad& p) override {
        float ve = NumDi(Gen(), "velocitaEroe", 330) * (skate ? 1.45f : 1.0f), fs = NumDi(Gen(), "salto", 1050);
        tInciampa = std::max(0.0f, tInciampa - dt); tFata = std::max(0.0f, tFata - dt); tFungo = std::max(0.0f, tFungo - dt); tLancio = std::max(0.0f, tLancio - dt);
        // ---- energia ----
        if (!arrivato) energia -= NumDi(Gen(), "consumo", 2.4f) * Velocita() * (tFungo > 0 ? 3.0f : 1.0f) * dt;
        if (energia < 25) { tFame -= dt; if (tFame <= 0) { tFame = 1.0f; Suona("ci_fame"); } }
        if (energia <= 0) { energia = 0; Scritta2("SENZA ENERGIA!", { 960, 400 }, Hex(0xff6a4a), 52, 1.6f); Perdi(); return; }
        // ---- Ciottolo ----
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        if (arrivato) dir = 1;
        if (tInciampa <= 0) {
            if (dir) vista = dir;
            float voluta = dir * ve;
            if (skate && dir == 0) voluta = vista * ve * 0.45f;   // sullo skateboard non ci si ferma
            if (aTerra) evx += (voluta - evx) * std::min(1.0f, dt * (skate ? 4.0f : 12.0f));
            else evx += (voluta - evx) * std::min(1.0f, dt * 3.0f);
            if (aTerra && (p.bombaP || p.suP || p.saltoP)) { evy = -fs; aTerra = false; Suona("ci_salto"); }
        } else if (aTerra) evx *= std::exp(-dt * 6);
        float nx = std::max(camX + 30, std::min(lung - 40, ex + evx * dt));
        float gyN = SuoloA(nx + (evx > 0 ? 18 : -18));
        if (gyN < ey - 26 && gyN < 2000) {
            if (!aTerra && ey - gyN < 70) { ey = gyN; evy = 0; aTerra = true; }   // si aggrappa al bordo e sale
            else { nx = ex; evx = 0; }
        }
        ex = nx;
        if (std::fabs(evx) > 5 && aTerra) tPasso += dt * std::fabs(evx) / 330;
        if (aTerra) {
            if (!Sostenuto(ex, ey)) { float gy = SuoloA(ex); if (gy > ey && gy - ey < 70 && gy < 2000) ey = gy; else { aTerra = false; evy = 0; } }
        } else {
            evy = std::min(900.0f, evy + 2500 * dt);
            float ny = ey + evy * dt, yAt;
            if (evy > 0 && Atterra(ex, ey, ny, yAt)) { ey = yAt; evy = 0; aTerra = true; }
            else ey = ny;
            if (ey > SUOLO + 60) { part.Esplosione({ ex - camX, SUOLO - 40 }, Hex(0x6ab0e8), 24, 300, 6, 0.6f); Perdi(); return; }
        }
        Vector2 eC{ ex, ey - 60 };
        // cartelli (si riparte da li')
        while (cartelli < 3 && ex > xCartello[cartelli]) { cartelli++; Suona("ci_frutto"); Scritta2(std::to_string(cartelli), { xCartello[cartelli - 1] - camX, 600 }, Hex(0xffe066), 60, 1.0f); }
        // ascia
        if (haAscia && p.fuocoP && tLancio <= 0 && asce.size() < 2 && tInciampa <= 0) {
            tLancio = 0.3f; Suona("ci_ascia");
            asce.push_back({ ex + vista * 30, ey - 62, vista * 780.0f + evx * 0.5f, -220 });
        }
        float cam = std::max(0.0f, std::min(lung - 1920, ex - 640));
        camX = std::max(camX, cam);
        for (auto& a : asce) {
            a.vy += 1200 * dt; a.x += a.vx * dt; a.y += a.vy * dt; a.giro += dt * 1100;
            if (a.y > SUOLO + 40 || a.x > camX + 1980 || a.x < camX - 60) a.via = true;
            for (auto& b : bestie) {
                if (b.via || !b.attivo) continue;
                float h = b.tipo == 4 ? 260.0f : 70.0f, w = b.tipo == 4 ? 110.0f : 44.0f, by = b.tipo == 2 ? b.y + 35 : b.tipo == 4 ? b.y + 130 : b.y;
                if (std::fabs(a.x - b.x) < w && a.y > by - h && a.y < by + 10) {
                    a.via = true; Suona("ci_colpo"); b.lampo = 0.15f;
                    if (--b.vita <= 0) {
                        b.via = true; regista.Bersaglio();
                        Punti(IntDi(Elem("nemici", b.tipo), "punti", PUNTI_N[b.tipo]), { b.x - camX, by - 90 }, Hex(0xffe066), b.tipo == 4 ? 46.0f : 32.0f);
                        part.Esplosione({ b.x - camX, by - 40 }, ColoreDi(Elem("nemici", b.tipo), "colore", WHITE), 20, 280, 6, 0.6f);
                        if (b.tipo == 4) { reBattuto = true; Scuoti(0.8f); }
                    }
                    break;
                }
            }
            if (!a.via) for (auto& o : ostacoli) if (!o.via && o.tipo == 0 && std::fabs(a.x - o.x) < 46 && a.y > o.y - 50 && a.y < o.y + 10) { o.via = true; a.via = true; Suona("ci_colpo"); Punti(50, { o.x - camX, o.y - 70 }, Hex(0xffffff), 26); part.Esplosione({ o.x - camX, o.y - 20 }, Hex(0x9a9488), 14, 220, 5, 0.5f); }
        }
        asce.erase(std::remove_if(asce.begin(), asce.end(), [](const Ascia& a) { return a.via; }), asce.end());
        // ---- frutta, uova, sorprese ----
        for (auto& f : frutti) if (!f.via && std::fabs(f.x - ex) < 56 && std::fabs(f.y - eC.y) < 80) {
            f.via = true; Suona("ci_frutto");
            energia = std::min(100.0f, energia + NumDi(Gen(), "energiaFrutto", 16));
            Punti(IntDi(Gen(), "puntiFrutto", 100) * (1 + f.tipo / 2), { f.x - camX, f.y - 50 }, Hex(0xffe066), 30);
        }
        frutti.erase(std::remove_if(frutti.begin(), frutti.end(), [](const Frutto& f) { return f.via; }), frutti.end());
        for (auto& u : uova) if (!u.via && std::fabs(u.x - ex) < 50 && eC.y > u.y - 110) {
            u.via = true; Suona("ci_uovo"); part.Esplosione({ u.x - camX, u.y - 40 }, Hex(0xfff8e8), 16, 240, 6, 0.5f);
            sorprese.push_back({ u.x, u.y - 60, -420, 0, u.dentro });
        }
        uova.erase(std::remove_if(uova.begin(), uova.end(), [](const Uovo& u) { return u.via; }), uova.end());
        for (auto& s : sorprese) {
            s.t += dt;
            if (s.tipo == 2 || s.tipo == 3) { s.y += s.vy * dt; s.vy += 900 * dt; if (s.vy > 0) s.vy = 0; }   // salgono e restano
            else {
                s.vy = std::min(600.0f, s.vy + 1600 * dt); float ny = s.y + s.vy * dt, yAt;
                if (s.t < 1.0f && SuoloA(s.x + 200 * dt) < 2000) s.x += 200 * dt;   // salta in avanti, verso dove corre Ciottolo
                if (s.vy > 0 && Atterra(s.x, s.y, ny, yAt)) { s.y = yAt; s.vy = 0; } else s.y = ny;
            }
            float sy = s.tipo == 2 || s.tipo == 3 ? s.y : s.y - 26;
            bool prendi = s.t > 0.25f && std::fabs(s.x - ex) < 70 && std::fabs(sy - eC.y) < 100;
            if (s.tipo == 2 || s.tipo == 3) prendi = prendi || s.t > 1.2f;   // la fatina e il fungo arrivano da soli
            if (prendi) {
                s.via = true;
                if (s.tipo == 0) { haAscia = true; Suona("ci_frutto"); Scritta2("ASCIA DI PIETRA!", { ex - camX, ey - 180 }, Hex(0x9ad8ff), 36, 1.2f); }
                else if (s.tipo == 1) { skate = true; Suona("ci_skate"); Scritta2("SKATEBOARD!", { ex - camX, ey - 180 }, Hex(0x9ad8ff), 36, 1.2f); }
                else if (s.tipo == 2) { tFata = 10; Suona("ci_fata"); Scritta2("LA FATINA!", { ex - camX, ey - 180 }, Hex(0xffd0f0), 36, 1.2f); }
                else if (s.tipo == 3) { tFungo = 8; Suona("ci_fungo"); Scritta2("FUNGO AMARO...", { ex - camX, ey - 180 }, Hex(0xc8a8e8), 36, 1.2f); }
                else { energia = std::min(100.0f, energia + 40); Punti(500, { ex - camX, ey - 160 }, Hex(0xffe066), 36); }
            }
            if (s.t > 10) s.via = true;
        }
        sorprese.erase(std::remove_if(sorprese.begin(), sorprese.end(), [](const Sorpresa& s) { return s.via; }), sorprese.end());
        // ---- sassi e falo' ----
        for (auto& o : ostacoli) {
            if (o.via || std::fabs(o.x - ex) > (o.tipo ? 36 : 40) || ey < o.y - (o.tipo ? 70 : 34)) continue;
            if (o.tipo == 1) { if (tFata <= 0) { Colpito(); if (InMorte()) return; } }
            else if (tInciampa <= 0 && aTerra && !o.pestato) {
                o.pestato = true; tInciampa = 0.7f; Suona("ci_inciampa");
                if (tFata <= 0) energia -= 15;
                if (skate) { skate = false; part.Esplosione({ ex - camX, ey - 10 }, Hex(0xe8642a), 16, 300, 6, 0.6f); }
                evx = 0;
            }
        }
        // ---- il Re Testone ----
        bool re = IntDi(Liv(), "re", 0) != 0;
        if (re && !reVisto && ex > lung - 1500) {
            reVisto = true; Suona("ci_fata");
            Bestia b; b.tipo = 4; b.x = lung - 700; b.y = 700; b.base = 700; b.attivo = true; b.tSparo = 2;
            vitaReMax = std::max(1, IntDi(Liv(), "vitaRe", 10)); b.vita = vitaReMax;
            bestie.push_back(b);
            Scritta2(TestoDi(Elem("nemici", 4), "nome", "Re Testone"), { 960, 380 }, Hex(0xff6a4a), 56, 2.0f);
        }
        if (re && reVisto && !reBattuto) camX = std::max(camX, lung - 1920);
        // ---- animali ----
        for (auto& b : bestie) {
            if (b.via) continue;
            b.lampo = std::max(0.0f, b.lampo - dt);
            if (!b.attivo) { if (b.x < camX + 1920 + 60) { b.attivo = true; b.dir = -1; } else continue; }
            if (b.x < camX - 200) { b.via = true; continue; }
            b.t += dt;
            float v = VelN(b.tipo);
            if (b.tipo == 0) { float nx2 = b.x + b.dir * 50 * v * dt; if (Piatto(nx2, 20)) b.x = nx2; else b.dir = -b.dir; }
            else if (b.tipo == 1) {
                if (b.aTerra) { b.tSparo -= dt; if (b.tSparo <= 0 && std::fabs(b.x - ex) < 900 && std::fabs(b.x - ex) > 160) { b.tSparo = caso.F(1.8f, 2.8f); b.vy = -700; b.vx = (ex < b.x ? -1 : 1) * 140 * v; b.dir = ex < b.x ? -1 : 1; b.aTerra = false; } }
                else { b.vy += 2200 * dt; float nx2 = b.x + b.vx * dt; if (SuoloA(nx2) < 2000) b.x = nx2; float ny = b.y + b.vy * dt, yAt; if (b.vy > 0 && Atterra(b.x, b.y, ny, yAt)) { b.y = yAt; b.aTerra = true; } else b.y = ny; if (b.y > SUOLO + 60) b.via = true; }
            } else if (b.tipo == 2) { b.x -= 170 * v * dt; float gy = SuoloA(b.x); if (gy < 2000) b.vy += (gy - b.vy) * std::min(1.0f, dt * 3); b.y = b.vy - b.base + std::sin(b.t * 3) * 40; }   // l'ape vola sempre alta sul terreno
            else if (b.tipo == 3) {
                b.tSparo -= dt;
                if (b.tSparo <= 0 && std::fabs(b.x - ex) < 800 && ex < b.x) { b.tSparo = 2.4f / (0.85f + 0.3f * regista.sfida); palle.push_back({ b.x - 50, b.y - 60, -340 * v, 0 }); }
            } else {   // il Re Testone: ondeggia in aria e sputa fuoco a ventaglio
                b.y = b.base + std::sin(b.t * 1.6f) * 140;
                b.x = lung - 700 + std::sin(b.t * 0.7f) * 180;
                b.tSparo -= dt;
                if (b.tSparo <= 0) { b.tSparo = 3.4f / (0.85f + 0.3f * regista.sfida); for (int k = -1; k <= 1; k++) { Vector2 d{ ex - b.x, eC.y - b.y + k * 180.0f }; float l = std::max(1.0f, Vector2Length(d)); palle.push_back({ b.x - 60, b.y, d.x / l * 260, d.y / l * 260 }); } Suona("ci_fungo"); }
            }
            float h = b.tipo == 4 ? 180.0f : 60.0f, w = b.tipo == 4 ? 80.0f : 34.0f, by = b.tipo == 2 ? b.y + 35 : b.tipo == 4 ? b.y + 100 : b.y;
            if (std::fabs(b.x - ex) < w + 18 && ey > by - h + 6 && ey - 104 < by) {
                if (tFata > 0) { b.via = true; Punti(IntDi(Elem("nemici", b.tipo), "punti", PUNTI_N[b.tipo]), { b.x - camX, by - 90 }, Hex(0xffe066), 32); if (b.tipo == 4) reBattuto = true; }
                else { Colpito(); if (InMorte()) return; b.via = b.tipo != 4; }
            }
        }
        bestie.erase(std::remove_if(bestie.begin(), bestie.end(), [](const Bestia& b) { return b.via; }), bestie.end());
        for (auto& pl : palle) {
            pl.x += pl.vx * dt; pl.y += pl.vy * dt;
            if (pl.x < camX - 100 || pl.x > camX + 2020 || pl.y > SUOLO || pl.y < 0) pl.via = true;
            if (!pl.via && std::fabs(pl.x - eC.x) < 30 && std::fabs(pl.y - eC.y) < 56) { pl.via = true; Colpito(); if (InMorte()) return; }
        }
        palle.erase(std::remove_if(palle.begin(), palle.end(), [](const Palla& p) { return p.via; }), palle.end());
        // ---- arrivo al totem ----
        if (!arrivato && ex > xTotem - 60 && (!re || reBattuto)) {
            arrivato = true; Suona("ci_totem");
            Punti((int)energia * 20, { ex - camX, ey - 180 }, Hex(0xffe066), 40);
        }
        if (arrivato && ex > xTotem + 80) { Completa(); return; }
        if (re && !reBattuto && ex > xTotem - 300) ex = xTotem - 300;
        regista.Osserva(dt, (ex - camX) / 1920, ey / 1080, p.fuoco);
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        Vector2 eC{ ex, ey - 60 };
        auto salta = [&]() { if (aTerra) p.bomba = p.bombaP = true; };
        p.x = 1;
        // gli animali davanti: ascia o salto
        for (auto& b : bestie) {
            if (b.via || !b.attivo) continue;
            float dx = b.x - ex, by = b.tipo == 2 ? b.y + 35 : b.tipo == 4 ? b.y + 100 : b.y;
            if (b.tipo == 4) {
                if (haAscia && tLancio <= 0) p.fuoco = p.fuocoP = true;
                if (b.y < 640 && tLancio <= 0) salta();
                if (dx < 420) p.x = -1; else if (dx > 600) p.x = 1; else p.x = 0;
                for (auto& pl : palle) if (pl.x - ex < 260 && pl.x > ex && std::fabs(pl.y - eC.y) < 90) { p.x = -1; if (pl.x - ex < 120) salta(); }
                continue;
            }
            if (dx < -40 || dx > 520) continue;
            if (haAscia && tLancio <= 0 && std::fabs(by - 40 - eC.y) < 120 && dx < 480) p.fuoco = p.fuocoP = true;
            if (dx < (skate ? 220.0f : 170.0f) && dx > 0) {
                if (b.tipo == 2 && by < eC.y - 40) { if (!haAscia) p.x = 0; }   // l'ape in alto: aspetta
                else if (b.tipo == 1 && !b.aTerra && dx < 260) { if (!skate) p.x = -1; }   // la rana in volo: si aspetta che atterri
                else if (dx > 70 || skate) salta();
                else if (aTerra && !skate) p.x = -1;   // troppo vicino: un passo indietro
            }
        }
        for (auto& pl : palle) { float dx = pl.x - ex; if (dx > 30 && dx < 170 && std::fabs(pl.y - eC.y) < 80) salta(); }
        // sassi e falo'
        for (auto& o : ostacoli) { float dx = o.x - ex; if (!o.via && dx > 20 && dx < (skate ? 170.0f : 120.0f)) { if (o.tipo == 0 && haAscia && tLancio <= 0) p.fuoco = p.fuocoP = true; else salta(); } }
        // niente salti sotto le api (se non c'e' un fosso)
        bool apeSopra = false; for (auto& b : bestie) if (b.attivo && b.tipo == 2 && std::fabs(b.x - ex - 140) < 200) apeSopra = true;
        if (apeSopra && p.bombaP && SuoloA(ex + 80) < 2000 && std::fabs(SuoloA(ex + 80) - ey) < 30) {
            bool fuocoVicino = false; for (auto& o : ostacoli) if (!o.via && o.tipo == 1 && o.x - ex > 0 && o.x - ex < 130) fuocoVicino = true;
            if (!fuocoVicino) { p.bomba = p.bombaP = false; }
        }
        // fossi e gradini
        if (aTerra) {
            float dav = ex + (skate ? 110 : 70);
            float gy = SuoloA(dav);
            bool piano = false; for (auto& pl : piani) if (dav >= pl.x0 && dav <= pl.x1 && std::fabs(pl.y - ey) < 2) piano = true;
            if (!piano && (gy > ey + 80 || gy < ey - 20)) salta();
        }
        // in aria: se si atterra su un animale, si accorcia il salto
        if (!aTerra && evy > -200) {
            float h = std::max(0.0f, SuoloA(ex) - ey), tc = (-evy + std::sqrt(std::max(0.0f, evy * evy + 2 * 2500 * h))) / 2500;
            float xa = ex + evx * tc;
            for (auto& b : bestie) if (b.attivo && !b.via && b.tipo != 2 && b.tipo != 4 && std::fabs(b.x - xa) < 80 && b.x > ex) {
                float xc = ex + evx * tc * 0.3f;
                bool fuoco = false; for (auto& o : ostacoli) if (!o.via && o.tipo == 1 && std::fabs(o.x - xc) < 90) fuoco = true;
                if (SuoloA(xc) < 2000 && std::fabs(b.x - xc) > 90 && !fuoco) p.x = -1;
            }
        }
        // frutta in alto: salta sotto
        bool apeVicina = false; for (auto& b : bestie) if (b.attivo && !b.via && b.tipo == 2 && b.x - ex > -100 && b.x - ex < 420) apeVicina = true;
        if (!apeVicina) for (auto& f : frutti) { float dx = f.x - ex; if (dx > 10 && dx < 90 && f.y < eC.y - 60 && f.y > eC.y - 260 && energia < 85) salta(); }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x7ac8f0)), ter = ColoreDi(Liv(), "terra", Hex(0xe8d090)), erba = ColoreDi(Liv(), "erba", Hex(0xf0e0a8));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, cielo, Color{ (unsigned char)std::min(255, cielo.r + 60), (unsigned char)std::min(255, cielo.g + 50), (unsigned char)std::min(255, cielo.b + 30), 255 });
            DrawCircleGradient(300, 220, 130, Fade(Hex(0xfff0a0), 0.5f), Fade(Hex(0xfff0a0), 0)); DrawCircleV({ 300, 220 }, 64, Hex(0xfff4b0));
            for (int i = 0; i < 6; i++) { float x = std::fmod(i * 380 - camX * 0.1f, 2300.0f); if (x < -200) x += 2300; DrawEllipse((int)x, 180 + (i % 3) * 60, 110, 34, Fade(WHITE, 0.8f)); DrawEllipse((int)x + 60, 166 + (i % 3) * 60, 70, 30, Fade(WHITE, 0.8f)); }
            for (int i = -1; i < 8; i++) { float x = i * 330 - std::fmod(camX * 0.25f, 330.0f); DrawCircleV({ x + 160, 1000 }, 280, Color{ (unsigned char)(cielo.r * 0.55f), (unsigned char)(cielo.g * 0.7f), (unsigned char)(cielo.b * 0.6f), 255 }); }
            // palme
            for (int i = -1; i < 6; i++) {
                float x = i * 460 - std::fmod(camX * 0.55f, 460.0f) + 160;
                Color tr{ (unsigned char)(cielo.r * 0.4f), (unsigned char)(cielo.g * 0.45f), (unsigned char)(cielo.b * 0.4f), 255 };
                DrawLineEx({ x, 900 }, { x + 30, 560 }, 18, tr);
                for (int k = 0; k < 5; k++) { float a = -2.6f + k * 0.55f; DrawLineEx({ x + 30, 560 }, { x + 30 + std::cos(a) * 130, 560 + std::sin(a) * 50 + 40 }, 14, tr); }
            }
        }
        for (auto& t : terra) {
            float x0 = t.x0 - camX, x1 = t.x1 - camX; if (x1 < -10 || x0 > 1930) continue;
            DrawRectangleGradientV((int)x0, (int)t.y, (int)(x1 - x0), (int)(1080 - t.y), ter, Color{ (unsigned char)(ter.r * 0.55f), (unsigned char)(ter.g * 0.55f), (unsigned char)(ter.b * 0.55f), 255 });
            DrawRectangleRec({ x0, t.y - 6, x1 - x0, 18 }, erba);
            DrawRectangleRec({ x0, t.y - 6, x1 - x0, 5 }, Color{ (unsigned char)std::min(255, erba.r + 50), (unsigned char)std::min(255, erba.g + 50), (unsigned char)std::min(255, erba.b + 50), 255 });
            for (float x = std::max(x0, -20.0f); x < std::min(x1, 1940.0f); x += 52) { float w = std::fmod(x + camX, 151.0f) / 151.0f; DrawCircleV({ x + 14, t.y + 46 + w * 90 }, 7 + w * 6, Color{ (unsigned char)(ter.r * 0.8f), (unsigned char)(ter.g * 0.8f), (unsigned char)(ter.b * 0.8f), 255 }); }
        }
        // il mare nei fossi
        DrawRectangleGradientV(0, 1040, 1920, 40, Fade(Hex(0x3a8ae8), 0.9f), Hex(0x1a4a9a));
        for (auto& pl : piani) {
            float x0 = pl.x0 - camX; if (x0 > 1930 || pl.x1 - camX < -10) continue;
            DrawRectangleRounded({ x0, pl.y, pl.x1 - pl.x0, 30 }, 0.5f, 6, Hex(0x9a8a6a));
            DrawRectangleRounded({ x0, pl.y, pl.x1 - pl.x0, 10 }, 0.6f, 6, erba);
        }
        for (int k = 0; k < 3; k++) {
            float x = xCartello[k] - camX, gy = SuoloA(xCartello[k]); if (gy > 2000) gy = 900;
            if (x < -100 || x > 2020) continue;
            DrawRectangleRec({ x - 5, gy - 130, 10, 130 }, Hex(0x8a5a2a));
            DrawRectangleRounded({ x - 40, gy - 160, 80, 56 }, 0.3f, 4, k < cartelli ? Hex(0x9ae86a) : Hex(0xd8a860));
            Scritta(std::to_string(k + 1), x, gy - 132, 36, Hex(0x3a2a1a), 0);
        }
        { float x = xTotem - camX, gy = SuoloA(xTotem); if (gy > 2000) gy = 900; if (x > -100 && x < 2020) { arcade::Sprite(tTotem, x, gy - 190, 1.0f); if (InFesta()) arcade::Sprite(tPerla, x + 110, gy - 60, 0.5f); } }
        for (auto& o : ostacoli) { if (o.via) continue; float x = o.x - camX; if (x < -100 || x > 2020) continue; if (o.tipo == 0) arcade::Sprite(tSasso, x, o.y - 22, 0.9f); else arcade::Sprite(tFalo[((int)(tempo * 8)) % 2], x, o.y - 60, 0.9f); }
        for (auto& u : uova) { float x = u.x - camX; if (x > -100 && x < 2020) arcade::Sprite(tUovo, x, u.y - 50 + std::sin(tempo * 3 + u.x) * 2, 0.85f); }
        for (auto& f : frutti) { float x = f.x - camX; if (x > -100 && x < 2020) arcade::Sprite(tFrutti[f.tipo], x, f.y + std::sin(tempo * 3 + f.x) * 5, 0.7f); }
        for (auto& s : sorprese) {
            float x = s.x - camX;
            const Texture2D& tx = s.tipo == 0 ? tAsciaT : s.tipo == 1 ? tSkate : s.tipo == 2 ? tFata_ : s.tipo == 3 ? tFungo_ : tFrutti[4];
            arcade::Sprite(tx, x, s.tipo >= 2 && s.tipo <= 3 ? s.y : s.y - 26, s.tipo == 1 ? 0.8f : 1.0f);
        }
        for (auto& b : bestie) {
            if (b.via || !b.attivo) continue;
            float x = b.x - camX;
            Color col = b.lampo > 0 ? Color{ 255, 120, 120, 255 } : WHITE;
            int fo = b.tipo == 1 ? (b.aTerra ? 0 : 1) : b.tipo == 3 ? (b.tSparo < 0.4f ? 1 : 0) : ((int)(b.t * (b.tipo == 2 ? 14 : 4))) % 2;
            float alt = b.tipo == 4 ? 260.0f : 80.0f;
            bool flip = b.tipo == 1 ? b.dir > 0 : b.tipo == 4 ? false : b.dir > 0;
            if (DisegnaGrafica(Elem("nemici", b.tipo), { x, b.tipo == 2 || b.tipo == 4 ? b.y : b.y - alt * 0.5f }, alt, "corsa|fermo", tempo, flip)) continue;
            if (b.tipo == 4) arcade::Sprite(tRe[fo], x, b.y, 1.0f, std::sin(b.t * 2) * 6, col);
            else {
                const Texture2D* T = b.tipo == 0 ? tLum : b.tipo == 1 ? tRana : b.tipo == 2 ? tApe : tSerp;
                arcade::Sprite(T[fo], x, b.tipo == 2 ? b.y : b.y - 54, 0.85f, 0, col, !flip);
            }
        }
        for (auto& pl : palle) arcade::Sprite(tFuoco, pl.x - camX, pl.y, 0.8f, tempo * 400);
        for (auto& a : asce) arcade::Sprite(tAsciaT, a.x - camX, a.y, 0.9f, a.giro);
        // Ciottolo
        if (!(tFata > 0 && tFata < 1.5f && ((int)(tFata * 12)) % 2 && InGioco())) {
            if (tFata > 0) DrawCircleGradient((int)(ex - camX), (int)(ey - 60), 90, Fade(Hex(0xfff0a0), 0.45f), Fade(Hex(0xffd0f0), 0));
            const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : tLancio > 0.15f ? "attacco" : !aTerra ? "salto" : std::fabs(evx) > 5 ? "corsa" : "fermo";
            float sx = ex - camX, sy = ey - (skate ? 22 : 0);
            if (skate) arcade::Sprite(tSkate, sx, ey - 14, 0.7f, 0, WHITE, vista < 0);
            if (!EroeProprio({ sx, sy - 58 }, 116, an, vista < 0)) {
                int a = InMorte() || tInciampa > 0 ? 7 : tLancio > 0.15f ? 6 : !aTerra ? 5 : (std::fabs(evx) > 5 && !skate) ? 1 + ((int)(tPasso * 8)) % 4 : 0;
                float sc = 118 / 236.0f;
                arcade::Sprite(InFesta() ? tFesta : tCi[a], sx, sy - 118 * sc, sc, InMorte() ? std::sin(tempo * 20) * 25 : tInciampa > 0 ? -20 : 0, WHITE, vista < 0);
            }
        }
        if (reVisto && !reBattuto) {
            float k = 0; for (auto& b : bestie) if (b.tipo == 4) k = (float)b.vita / vitaReMax;
            DrawRectangleRounded({ 660, 130, 600, 26 }, 0.5f, 6, Fade(BLACK, 0.6f));
            DrawRectangleRounded({ 664, 134, 592 * k, 18 }, 0.5f, 6, Hex(0xe8342a));
        }
    }
    void HudExtra() override {
        // la barra dell'energia
        Scritta("ENERGIA", 420, 26, 22, Hex(0xffffff), -1);
        DrawRectangleRounded({ 416, 44, 300, 30 }, 0.5f, 6, Fade(BLACK, 0.5f));
        Color c = energia > 50 ? Hex(0x6ae84a) : energia > 25 ? Hex(0xffd23a) : (((int)(tempo * 6)) % 2 ? Hex(0xff4a3a) : Hex(0xa82a1a));
        DrawRectangleRounded({ 420, 48, 292 * energia / 100.0f, 22 }, 0.5f, 6, c);
        float x = 1260;
        if (haAscia) { arcade::Sprite(tAsciaT, x, 46, 0.6f); x += 60; }
        if (skate) { arcade::Sprite(tSkate, x + 20, 50, 0.45f); x += 80; }
        if (tFata > 0) { arcade::Sprite(tFata_, x, 46, 0.5f); x += 60; }
        if (tFungo > 0) arcade::Sprite(tFungo_, x, 46, 0.5f);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tCi[0], x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaCiottolo() { return std::unique_ptr<GiocoArcade>(new Ciottolo()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaCiottolo() { return sala::CreaCiottolo(); }
}  // namespace arcade
