// RICCIOLO IL RICCIO GUARDIANO - un museo a piani, i trampolini e le porte (genere dei palazzi coi trampolini, 1983).
// Gioco originale di Mario Petramale - Elvantis.
//
// Ricciolo, il riccio guardiano del museo, deve recuperare gli oggetti rubati dalle Volpi Ladre e nascosti
// sui piani. Fra un piano e l'altro si sale e si scende rimbalzando sui trampolini (che si consumano: al
// quarto rimbalzo di fila si rompono!). Le porte si aprono con un colpo: spalancandole addosso alle volpi
// le stordiscono; le porte magiche liberano un'onda di luce che spazza via tutte le volpi del piano.
// Prendere due oggetti uguali di fila vale doppio.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Corpo {   // chi si muove nel museo (Ricciolo o una volpe)
    int piano = 0; float x = 0;          // sul pavimento (x in unita')
    int pozzo = -1; float y = 0; int vy = 1;   // nel pozzo (y in piani, 0 = in alto; vy -1 sale, +1 scende)
    int vista = 1;                        // +1 destra, -1 sinistra
    int rimbalzi = 0;
};
struct Volpe { Corpo c; int el = 0; bool grande = false; float stordita = 0, attesa = 0; int meta = -1; };
struct Porta { int piano; float x; bool aperta = false, magica = false; int verso = 1; float anim = 0; };
struct Cosa { int piano; float x; int tipo; bool presa = false; };
struct OndaLuce { int piano; float x; int dir; int prese = 0; };

const char* NOMI_V[3] = { "Volpe Ladra", "Volpe Furbetta", "Volpone il Capobanda" };
const char* COL_V[3] = { "#f08a2a", "#e85a2a", "#8a4ad8" };
static Color HexS(const std::string& s) { unsigned v = 0; if (s.size() > 1) sscanf(s.c_str() + 1, "%x", &v); return Hex(v); }

class Ricciolo : public Sala {
public:
    const char* Nome() const override { return "ricciolo"; }
    std::string Titolo() const override { return "Ricciolo il Riccio Guardiano"; }
    std::string NomeEroe() const override { return "Ricciolo"; }
    const char* Missione() const override { return "Recupera tutti gli oggetti rubati dalle Volpi Ladre!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: cammina. Sopra un pozzo cadi sul trampolino e rimbalzi",
                 "Mentre rimbalzi, destra o sinistra all'altezza di un piano per scendere li'",
                 "Spazio / A / clic: apri o chiudi la porta vicina (spalancata sulle volpi le stordisce)",
                 "Le porte magiche lanciano un'onda di luce. Il trampolino si rompe al 4o rimbalzo di fila!" };
    }
    json GeneralePredefinito() const override {
        return { { "colore", "#8a5a3a" }, { "berretto", "#2a4ab0" }, { "velocitaEroe", 6.5 }, { "puntiOggetto", 100 }, { "puntiStordita", 200 },
                 { "puntiOnda", 500 }, { "rimbalziMax", 4 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("colore", "Colore degli aculei"), Cn("berretto", "Colore del berretto"), N("velocitaEroe", "Velocita' (unita' al secondo)", 2, 14, 0.1, "%.1f"),
                             N("puntiOggetto", "Punti di un oggetto (le coppie valgono doppio)", 0, 5000, 10), N("puntiStordita", "Punti per una volpe stordita", 0, 5000, 10),
                             N("puntiOnda", "Punti per volpe spazzata dall'onda (poi raddoppiano)", 0, 10000, 50), N("rimbalziMax", "Rimbalzi prima che il trampolino si rompa", 2, 20, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "La Sala dei Quadri", "La Galleria delle Statue", "Il Salone dei Vasi", "La Torre degli Orologi",
                                "L'Ala dei Tesori", "Il Museo di Notte", "La Sala delle Corone", "Il Grande Caveau" };
        const char* muri[8] = { "#e8d8b8", "#d8e0e8", "#f0d0c0", "#d8d0e8", "#e8e0c0", "#3a3a5a", "#f0e0d0", "#c8c0b0" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "piani", std::min(6, 4 + k / 3) }, { "pozzi", 4 + (k > 3 ? 1 : 0) }, { "coppie", 4 + k / 2 },
                          { "volpi", std::min(6, 2 + (k + 1) / 2) }, { "porte", 5 + k / 2 }, { "magiche", 2 }, { "muro", muri[k] },
                          { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 400 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del museo (0 = nuova ogni partita)", 0, 99999, 1), N("piani", "Piani", 3, 7, 1), N("pozzi", "Pozzi con trampolino", 2, 7, 1),
                             N("coppie", "Coppie di oggetti rubati", 1, 10, 1), N("volpi", "Volpi", 0, 8, 1), N("porte", "Porte", 0, 16, 1), N("magiche", "Porte magiche", 0, 8, 1),
                             Cn("muro", "Colore delle pareti") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("volpi", "Volpi", true,
                                   "Le Volpi Ladre: nome, colore della giacca e velocita'. L'ultima della lista e' il capobanda (piu' grande, arriva dopo un po').",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore della giacca"), N("velocita", "Velocita' (% di Ricciolo)", 30, 200, 5) }),
                                   1, 6, "Volpe"));
        json s = json::array();
        for (int k = 0; k < 3; k++) s.push_back({ { "nome", NOMI_V[k] }, { "colore", COL_V[k] }, { "velocita", k == 2 ? 70 : 80 + k * 6 } });
        pred["volpi"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ri_boing", "Rimbalzo" }, { "ri_porta", "Porta" }, { "ri_onda", "Onda di luce" }, { "ri_oggetto", "Oggetto recuperato" },
                 { "ri_coppia", "Coppia" }, { "ri_stordita", "Volpe stordita" }, { "ri_rotto", "Trampolino rotto" } };
    }
    void CreaSuoni() override {
        CreaSuono("ri_boing", 0.3f, [](float t) { return 0.24f * Onda(0, (200 + 500 * t + 80 * std::sin(t * 80)) * t) * 0.7f * Inviluppo(t, 0, 0.3f, 1.4f); });
        CreaSuono("ri_porta", 0.25f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.08f, 3) + 0.2f * Onda(3, (140 - 60 * t) * t) * Inviluppo(t, 0, 0.25f, 1.5f); });
        CreaSuono("ri_onda", 0.9f, [](float t) { return 0.22f * Onda(3, (300 + 1400 * t) * t) * Inviluppo(t, 0, 0.9f, 1) + 0.12f * Onda(0, (600 + 2000 * t) * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("ri_oggetto", 0.3f, [](float t) { static const float m[] = { 988, 1319 }; int n = std::min(1, (int)(t * 8)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.3f, 1.2f); });
        CreaSuono("ri_coppia", 0.6f, [](float t) { static const float m[] = { 784, 988, 1175, 1568, 1976 }; int n = std::min(4, (int)(t * 10)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.6f, 1.1f); });
        CreaSuono("ri_stordita", 0.4f, [](float t) { return 0.22f * Onda(1, (900 - 600 * t) * t) * Inviluppo(t, 0, 0.4f, 1.3f); });
        CreaSuono("ri_rotto", 0.8f, [](float t) { return 0.3f * Onda(1, (500 - 420 * t) * t) * Inviluppo(t, 0, 0.8f, 1) + 0.2f * Rumore() * Inviluppo(t, 0, 0.2f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Ricciolo - Tema", 150, 8, "C5:1 C5:1 E5:1 G5:1 A5:1 G5:1 E5:2 F5:1 F5:1 A5:1 C6:1 B5:1 A5:1 G5:2 E5:1 G5:1 C6:1 G5:1 F5:1 D5:1 B4:1 D5:1 C5:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 C5:1 A4:1", "C2:1 G2:1 E2:1 G2:1 F2:1 C3:1 A2:1 C3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Ricciolo - Boing boing", 160, 8, "G5:1 R:1 G5:1 A5:1 B5:1 R:1 D6:2 C6:1 B5:1 A5:1 G5:1 A5:2 E5:2 F#5:1 G5:1 A5:1 B5:1 C6:1 A5:1 F#5:1 A5:1 G5:4",
                    "G3:1 B3:1 D4:1 B3:1 C4:1 E4:1 G4:1 E4:1", "G2:1 D2:1 G2:1 D2:1 C2:1 G1:1 C2:1 G1:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Ricciolo - Il museo di notte", 118, 8, "A4:1 C5:1 E5:1 A5:1 G#5:2 E5:2 F5:1 E5:1 D5:1 C5:1 B4:2 E4:2 A4:1 B4:1 C5:1 D5:1 E5:1 F5:1 D5:1 B4:1 A4:4",
                    "A3:2 E4:2 E3:2 B3:2 F3:2 C4:2 E3:2 G#3:2", "A1:1 E2:1 A2:1 E2:1 E1:1 B1:1 E2:1 B1:1", "K.h.S.h.K.h.S.hh"),
            Componi("Ricciolo - Il grande caveau", 166, 8, "E5:1 G5:1 B5:1 G5:1 C6:1 B5:1 A5:1 G5:1 F#5:1 A5:1 C6:1 A5:1 B5:2 G5:2 E5:1 F#5:1 G5:1 A5:1 B5:1 D6:1 C6:1 A5:1 B5:4",
                    "E4:1 G4:1 B4:1 G4:1 A3:1 C4:1 E4:1 C4:1", "E2:1 E3:1 E2:1 E3:1 A1:1 A2:1 B1:1 B2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    static constexpr int W = 32;         // larghezza del museo in unita'
    int P = 5;                           // piani
    std::vector<int> pozzi;              // x (unita') del centro di ogni pozzo
    std::vector<Porta> porte;
    std::vector<Cosa> cose;
    std::vector<Volpe> volpi;
    std::vector<OndaLuce> onde;
    std::vector<int> usura;              // rimbalzi del trampolino di ogni pozzo (si consuma con Ricciolo)
    Corpo eroe;
    int ultimoTipo = -1, prese = 0;
    float tPorta = 0, tLiv = 0, tVolpone = 0, tCaduta = 0;
    bool volponeFuori = false;
    float u = 56, x0 = 0, yTop = 0, hPiano = 170;
    Texture2D tRiccio[2]{}, tPalla{}, tVolpe[3][2]{}, tCose[6]{}, tPortaT{}, tPortaM{};
    std::string firma;

    // ---------------- grafica ----------------
    static void DipingiRiccio(K& c, const std::string& col, const std::string& cap, int fo, bool palla) {
        float z = fo ? 7.0f : -7.0f;
        Ovale(c, 128, 238, 70, 12, "rgba(0,0,0,0.3)", 0, false);
        if (palla) {
            for (int i = 0; i < 18; i++) { float a = i * TAU / 18; Poli(c, { 128 + std::cos(a - 0.2f) * 70, 140 + std::sin(a - 0.2f) * 70, 128 + std::cos(a) * 104, 140 + std::sin(a) * 104, 128 + std::cos(a + 0.2f) * 70, 140 + std::sin(a + 0.2f) * 70 }, sh(col, -0.2f)); }
            Tondo(c, 128, 140, 76, col);
            Ovale(c, 160, 150, 34, 30, "#f4dcb8");
            Occhi(c, 162, 140, 0, 12, 0.6f, 0, "#1a1a1a", 0.6f);
            Tondo(c, 190, 152, 8, "#2a1a1a");
            return;
        }
        // zampette
        Ovale(c, 104 - z, 226, 20, 10, "#5a3a2a"); Ovale(c, 156 + z, 226, 20, 10, "#5a3a2a");
        // aculei sulla schiena
        for (int i = 0; i < 9; i++) { float a = PI_F * 0.55f + i * 0.17f; float bx = 118 + std::cos(a) * 62, by = 156 + std::sin(a) * 62; Poli(c, { bx - 14, by + 6, 118 + std::cos(a) * 112, 156 + std::sin(a) * 104, bx + 10, by - 10 }, sh(col, -0.25f)); }
        Ovale(c, 118, 160, 72, 66, col);
        for (int i = 0; i < 8; i++) Linea(c, 70.0f + i * 10, 120.0f + (i % 3) * 18, 60.0f + i * 10, 108.0f + (i % 3) * 18, 3, sh(col, -0.35f));
        // muso chiaro
        c.beginPath(); c.moveTo(130, 110); c.quadraticCurveTo(222, 120, 224, 170); c.quadraticCurveTo(200, 210, 130, 212); c.closePath();
        c.fillStyle(lg(130, 110, 224, 212, { "#fff0d8", "#f4dcb8", "#d8b890" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
        Tondo(c, 226, 168, 10, "#2a1a1a");
        Occhi(c, 176, 140, 0, 15, 0.7f, 0, "#3a2a1a");
        Bocca(c, 200, 190, 22, 0);
        Arto(c, 160, 196, 176, 212 - z, 12, "#f4dcb8");
        // berretto da guardiano col distintivo
        Ovale(c, 150, 92, 50, 22, cap); Rett(c, 150, 92, 62, 12, 6, sh(cap, -0.3f));
        Poli(c, { 150, 76, 158, 84, 150, 92, 142, 84 }, "#ffd23a");
        Lucido(c, 90, 130, 18, 8, -0.5f, 0.35f);
    }
    static void DipingiVolpe(K& c, const std::string& giacca, int fo, bool grande) {
        float z = fo ? 10.0f : -10.0f;
        std::string pelo = "#f08a3a";
        Ovale(c, 128, 240, 64, 10, "rgba(0,0,0,0.3)", 0, false);
        // coda
        c.beginPath(); c.moveTo(86, 170); c.quadraticCurveTo(10, 150 + z, 24, 90 + z); c.quadraticCurveTo(70, 120, 96, 150); c.closePath();
        c.fillStyle(V(pelo)); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
        Ovale(c, 30, 98 + z, 14, 12, "#ffffff");
        // gambe
        Arto(c, 110, 190, 100 + z, 236, 16, "#3a2a3a"); Arto(c, 146, 190, 156 - z, 236, 16, "#3a2a3a");
        Ovale(c, 104 + z, 238, 16, 8, "#1a1a1a"); Ovale(c, 160 - z, 238, 16, 8, "#1a1a1a");
        // giacca a righe
        Rett(c, 92, 120, 76, 80, 24, giacca);
        for (int i = 0; i < 3; i++) Rett(c, 94, 132.0f + i * 22, 72, 8, 3, sh(giacca, -0.35f), false);
        Arto(c, 160, 136, 196, 160 - z * 0.5f, 14, giacca);
        // sacco del ladro
        Ovale(c, 204, 168, 24, 22, "#d8c8a0"); Linea(c, 196, 150, 212, 150, 4, OL);
        // testa
        Ovale(c, 140, 86, 44, 38, pelo);
        Poli(c, { 112, 62, 108, 18, 134, 52 }, pelo); Poli(c, { 152, 54, 164, 14, 172, 60 }, pelo);
        c.beginPath(); c.moveTo(160, 84); c.quadraticCurveTo(214, 92, 218, 106); c.quadraticCurveTo(190, 120, 150, 116); c.closePath(); c.fillStyle(V("#ffffff")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
        Tondo(c, 218, 104, 7, "#1a1a1a");
        Rett(c, 116, 70, 70, 20, 9, "#1a1a2a");   // mascherina
        Occhi(c, 150, 80, 22, 8, 0.6f, 0, "#ffd000");
        if (grande) { Rett(c, 110, 18, 60, 40, 6, "#1a1a2a"); Rett(c, 98, 52, 84, 10, 5, "#1a1a2a"); Rett(c, 110, 44, 60, 8, 2, "#d8342a", false); }
    }
    static void DipingiCosa(K& c, int k) {
        Ovale(c, 64, 118, 40, 8, "rgba(0,0,0,0.3)", 0, false);
        switch (k) {
        case 0: Rett(c, 16, 20, 96, 80, 6, "#c8a040"); Rett(c, 28, 32, 72, 56, 3, "#6ab0e8"); Poli(c, { 28, 88, 54, 56, 70, 72, 86, 52, 100, 88 }, "#3a9a4a", false); Tondo(c, 82, 46, 8, "#ffe04a", false); break;   // quadro
        case 1: Rett(c, 40, 92, 48, 22, 4, "#8a8a9a"); Ovale(c, 64, 70, 18, 24, "#e8e0d0"); Tondo(c, 64, 38, 14, "#e8e0d0"); break;   // statua
        case 2: c.beginPath(); c.moveTo(48, 20); c.lineTo(80, 20); c.quadraticCurveTo(70, 40, 96, 70); c.quadraticCurveTo(104, 110, 64, 114); c.quadraticCurveTo(24, 110, 32, 70); c.quadraticCurveTo(58, 40, 48, 20); c.closePath();
            c.fillStyle(lg(30, 0, 100, 0, { "#3a5ad8", "#8ab0ff", "#2a3a9a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke(); Linea(c, 36, 78, 92, 78, 4, "#ffffff"); break;   // vaso
        case 3: Tondo(c, 64, 64, 44, "#ffd23a"); Tondo(c, 64, 64, 34, "#fff8e0"); Linea(c, 64, 64, 64, 38, 4, OL); Linea(c, 64, 64, 82, 70, 4, OL); break;   // orologio
        case 4: Rett(c, 18, 50, 92, 60, 10, "#8a4a1a"); c.beginPath(); c.moveTo(18, 56); c.quadraticCurveTo(64, 10, 110, 56); c.closePath(); c.fillStyle(V("#a85a2a")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke(); Rett(c, 56, 52, 16, 20, 3, "#ffd23a"); break;   // scrigno
        default: Poli(c, { 20, 100, 20, 46, 42, 70, 64, 30, 86, 70, 108, 46, 108, 100 }, "#ffd23a"); Tondo(c, 64, 84, 9, "#e83a5a"); break;   // corona
        }
        Lucido(c, 44, 40, 10, 6);
    }
    void PreparaGrafica() override {
        std::string col = Esa(ColoreDi(Gen(), "colore", Hex(0x8a5a3a))), cap = Esa(ColoreDi(Gen(), "berretto", Hex(0x2a4ab0)));
        std::string f = col + cap;
        for (int k = 0; k < 3; k++) f += Esa(ColoreDi(Elem("volpi", k), "colore", HexS(COL_V[k])));
        if (f == firma && tPortaM.id) return;
        firma = f;
        for (int fo = 0; fo < 2; fo++) { Libera(tRiccio[fo]); tRiccio[fo] = Dipinto(256, 256, [&](K& c) { DipingiRiccio(c, col, cap, fo, false); }); }
        Libera(tPalla); tPalla = Dipinto(256, 256, [&](K& c) { DipingiRiccio(c, col, cap, 0, true); });
        for (int k = 0; k < 3; k++) {
            std::string gc = Esa(ColoreDi(Elem("volpi", k), "colore", HexS(COL_V[k])));
            for (int fo = 0; fo < 2; fo++) { Libera(tVolpe[k][fo]); tVolpe[k][fo] = Dipinto(256, 256, [&](K& c) { DipingiVolpe(c, gc, fo, k == 2); }); }
        }
        for (int k = 0; k < 6; k++) { Libera(tCose[k]); tCose[k] = Dipinto(128, 128, [&](K& c) { DipingiCosa(c, k); }); }
        auto Porta_ = [](K& c, bool magica) {
            Rett(c, 10, 6, 44, 180, 6, magica ? "#5a8aff" : "#a8682a");
            Rett(c, 18, 20, 28, 60, 4, magica ? "#9ad8ff" : "#8a5020"); Rett(c, 18, 100, 28, 70, 4, magica ? "#9ad8ff" : "#8a5020");
            Tondo(c, 44, 96, 5, "#ffd23a");
            if (magica) Alone(c, 32, 96, 40, "#bfe8ff", 0.5f);
        };
        Libera(tPortaT); tPortaT = Dipinto(64, 192, [&](K& c) { Porta_(c, false); });
        Libera(tPortaM); tPortaM = Dipinto(64, 192, [&](K& c) { Porta_(c, true); });
    }

    // ---------------- livello ----------------
    float YPiano(float piano) const { return yTop + piano * hPiano; }
    float YTrampolino() const { return YPiano((float)P - 1) + hPiano * 0.55f; }
    float XS(float x) const { return x0 + x * u; }
    int PozzoA(float x) const { for (size_t i = 0; i < pozzi.size(); i++) if (std::fabs(x - pozzi[i]) < 0.35f) return (int)i; return -1; }
    bool SopraPozzo(float x) const { for (int p : pozzi) if (std::fabs(x - p) < 0.95f) return true; return false; }
    void IniziaLivello() override {
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 37 : seme * 7919 + (uint64_t)livello * 131 + 23);
        P = std::max(3, std::min(7, IntDi(Liv(), "piani", 5)));
        hPiano = (1080.0f - HUD - 175) / P;
        yTop = HUD + 34 + hPiano;
        u = 1800.0f / W; x0 = (1920 - W * u) / 2;
        // pozzi distribuiti
        int np = std::max(2, std::min(7, IntDi(Liv(), "pozzi", 4)));
        pozzi.clear();
        for (int i = 0; i < np; i++) pozzi.push_back((int)std::round(2.5f + i * (W - 5.0f) / (np - 1)));
        usura.assign(pozzi.size(), 0);
        // porte fra i pozzi
        porte.clear();
        int nporte = std::max(0, std::min(16, IntDi(Liv(), "porte", 5))), nmag = std::max(0, std::min(8, IntDi(Liv(), "magiche", 2)));
        for (int t = 0; (int)porte.size() < nporte && t < 300; t++) {
            Porta d; d.piano = r.I(0, P - 1);
            int seg = r.I(0, (int)pozzi.size() - 2);
            float a = pozzi[seg] + 2.0f, b = pozzi[seg + 1] - 2.0f;
            if (b - a < 1) continue;
            d.x = std::round(a + r.F() * (b - a)) + 0.5f;
            bool vicina = false; for (auto& q : porte) if (q.piano == d.piano && std::fabs(q.x - d.x) < 4) vicina = true;
            if (vicina) continue;
            d.magica = (int)porte.size() < nmag;
            porte.push_back(d);
        }
        // oggetti a coppie
        cose.clear();
        int nc = std::max(1, std::min(10, IntDi(Liv(), "coppie", 4)));
        for (int k = 0; k < nc * 2; k++) {
            for (int t = 0; t < 300; t++) {
                Cosa c; c.piano = r.I(0, P - 1); c.x = (float)r.I(1, W - 2) + 0.5f; c.tipo = (k / 2) % 6;
                if (SopraPozzo(c.x)) continue;
                bool ok = true;
                for (auto& q : cose) if (q.piano == c.piano && std::fabs(q.x - c.x) < 2) ok = false;
                for (auto& q : porte) if (q.piano == c.piano && std::fabs(q.x - c.x) < 1.5f) ok = false;
                if (c.piano == P - 1 && std::fabs(c.x - W / 2.0f) < 3) ok = false;
                if (!ok) continue;
                cose.push_back(c); break;
            }
        }
        prese = 0; ultimoTipo = -1; tLiv = 0; volponeFuori = false; tVolpone = 40;
        volpi.clear(); onde.clear();
        int nv = std::max(0, std::min(8, IntDi(Liv(), "volpi", 3)));
        int tipi = cfg.contains("volpi") && cfg["volpi"].is_array() && !cfg["volpi"].empty() ? (int)cfg["volpi"].size() : 1;
        for (int k = 0; k < nv; k++) {
            Volpe v; v.el = tipi > 1 ? k % (tipi - 1) : 0;
            v.c.piano = 0; v.c.x = k % 2 ? W - 1.5f : 1.5f; v.attesa = 1.5f + k * 2.0f; v.c.vista = k % 2 ? -1 : 1;
            volpi.push_back(v);
        }
        Rinasci();
    }
    void Rinasci() override {
        eroe = Corpo{}; eroe.piano = P - 1; eroe.x = W / 2.0f; eroe.vista = 1;
        for (auto& v : volpi) { v.c.pozzo = -1; v.c.piano = 0; v.c.x = v.c.x < W / 2.0f ? 1.5f : W - 1.5f; v.attesa = std::max(v.attesa, 1.5f); v.stordita = 0; }
        for (auto& d : porte) d.aperta = false;
        onde.clear();
        for (auto& w : usura) w = 0;
        tCaduta = 0;
    }

    // ---------------- movimento comune ----------------
    // una porta chiusa fra a e b sullo stesso piano?
    const Porta* PortaFra(int piano, float a, float b) const {
        float lo = std::min(a, b), hi = std::max(a, b);
        for (auto& d : porte) if (d.piano == piano && !d.aperta && d.x > lo && d.x < hi) return &d;
        return nullptr;
    }
    // cammina sul piano: ritorna true se e' entrato in un pozzo
    bool Cammina(Corpo& c, float dx) {
        float nx = std::max(0.5f, std::min(W - 0.5f, c.x + dx));
        if (PortaFra(c.piano, c.x, nx)) return false;
        c.x = nx;
        int pz = PozzoA(c.x);
        if (pz >= 0) { c.pozzo = pz; c.x = (float)pozzi[pz]; c.y = (float)c.piano; c.vy = 1; return true; }
        return false;
    }
    // nel pozzo: ritorna 1 se ha rimbalzato sul trampolino
    int Rimbalza(Corpo& c, float dt, float vel) {
        c.y += c.vy * vel * dt;
        float fondo = (YTrampolino() - yTop) / hPiano;
        if (c.y >= fondo) { c.y = fondo; c.vy = -1; return 1; }
        if (c.y <= 0) { c.y = 0; c.vy = 1; }
        return 0;
    }
    bool Esci(Corpo& c, int dir) {   // all'altezza di un piano, esce di lato
        int piano = (int)std::round(c.y);
        if (piano < 0 || piano >= P || std::fabs(c.y - piano) > 0.14f) return false;
        c.piano = piano; c.pozzo = -1; c.x = c.x + dir * 1.0f; c.vista = dir; c.rimbalzi = 0;
        return true;
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        tLiv += dt; tPorta -= dt;
        float ve = NumDi(Gen(), "velocitaEroe", 6.5f) * vel;
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        if (tCaduta > 0) {   // trampolino rotto: cade giu'
            tCaduta -= dt; eroe.y += 6 * dt;
            if (tCaduta <= 0) { Suona("sa_morte"); Perdi(); }
            return;
        }
        if (eroe.pozzo < 0) {
            if (dir) { eroe.vista = dir; Cammina(eroe, dir * ve * dt); }
        } else {
            int prima = (int)std::floor(eroe.y);
            if (Rimbalza(eroe, dt, 4.2f * vel)) {
                int pz = eroe.pozzo;
                usura[pz]++; eroe.rimbalzi++;
                Suona("ri_boing");
                if (usura[pz] >= IntDi(Gen(), "rimbalziMax", 4)) { Suona("ri_rotto"); Scritta2("IL TRAMPOLINO SI E' ROTTO!", { 960, 500 }, Hex(0xff7a5a), 44, 1.6f); tCaduta = 0.8f; return; }
            }
            (void)prima;
            int pz = eroe.pozzo;
            if (dir && Esci(eroe, dir)) usura[pz] = 0;   // scendendo dal trampolino, si rimette a posto
        }
        // porte
        if (p.fuocoP && tPorta <= 0 && eroe.pozzo < 0) {
            Porta* best = nullptr; float bd = 1.6f;
            for (auto& d : porte) if (d.piano == eroe.piano && std::fabs(d.x - eroe.x) < bd) { bd = std::fabs(d.x - eroe.x); best = &d; }
            if (best) {
                tPorta = 0.3f; Suona("ri_porta");
                if (best->aperta) best->aperta = false;
                else {
                    best->aperta = true; best->verso = best->x > eroe.x ? 1 : -1; best->anim = 1;
                    // la porta che si spalanca stordisce le volpi dall'altra parte
                    for (auto& v : volpi) {
                        if (v.c.pozzo >= 0 || v.c.piano != best->piano || v.attesa > 0) continue;
                        float rel = (v.c.x - best->x) * best->verso;
                        if (rel > -0.2f && rel < 2.4f && v.stordita <= 0) {
                            v.stordita = 3.5f; Suona("ri_stordita");
                            Punti(IntDi(Gen(), "puntiStordita", 200), { XS(v.c.x), YPiano((float)v.c.piano) - hPiano * 0.6f }, Hex(0x9ad8ff), 36);
                        }
                    }
                    if (best->magica) { onde.push_back({ best->piano, best->x, best->verso, 0 }); best->magica = false; Suona("ri_onda"); }
                }
            }
        }
        for (auto& d : porte) d.anim = std::max(0.0f, d.anim - dt * 4);
        // onde di luce
        for (auto& o : onde) {
            o.x += o.dir * 16 * dt;
            for (auto& v : volpi) {
                if (v.c.pozzo >= 0 || v.c.piano != o.piano || v.attesa > 0) continue;
                if (std::fabs(v.c.x - o.x) < 0.8f) {
                    int pt = IntDi(Gen(), "puntiOnda", 500) << std::min(4, o.prese++);
                    Punti(pt, { XS(v.c.x), YPiano((float)v.c.piano) - hPiano * 0.6f }, Hex(0xffe066), 42);
                    part.Esplosione({ XS(v.c.x), YPiano((float)v.c.piano) - hPiano * 0.4f }, Hex(0xbfe8ff), 26, 300, 7, 0.7f);
                    regista.Bersaglio();
                    v.attesa = 5; v.c.pozzo = -1; v.c.piano = 0; v.c.x = v.c.x < W / 2.0f ? 1.5f : W - 1.5f; v.stordita = 0;
                }
            }
        }
        onde.erase(std::remove_if(onde.begin(), onde.end(), [](const OndaLuce& o) { return o.x < -1 || o.x > W + 1; }), onde.end());
        // oggetti
        if (eroe.pozzo < 0)
            for (auto& c : cose) {
                if (c.presa || c.piano != eroe.piano || std::fabs(c.x - eroe.x) > 0.5f) continue;
                c.presa = true; prese++;
                int pt = IntDi(Gen(), "puntiOggetto", 100) * (1 + livello / 2);
                Vector2 q = { XS(c.x), YPiano((float)c.piano) - hPiano * 0.45f };
                if (c.tipo == ultimoTipo) { pt *= 2 * 5; Suona("ri_coppia"); Scritta2("COPPIA!", { q.x, q.y - 50 }, Hex(0xff9ad8), 40, 1.2f); }
                else Suona("ri_oggetto");
                ultimoTipo = c.tipo;
                Punti(pt, q, Hex(0xffe066), 38);
                part.Esplosione(q, Hex(0xffd23a), 18, 240, 6, 0.5f);
                regista.Bersaglio();
            }
        // il capobanda arriva dopo un po'
        tVolpone -= dt;
        int tipi = cfg.contains("volpi") && cfg["volpi"].is_array() && !cfg["volpi"].empty() ? (int)cfg["volpi"].size() : 1;
        if (!volponeFuori && tVolpone <= 0 && tipi >= 2) {
            volponeFuori = true;
            Volpe v; v.el = tipi - 1; v.grande = true; v.c.piano = 0; v.c.x = W - 1.5f; v.attesa = 0.5f; v.c.vista = -1;
            volpi.push_back(v);
            Scritta2("ARRIVA " + TestoDi(Elem("volpi", v.el), "nome", "IL CAPOBANDA"), { 960, 480 }, Hex(0xff9ad8), 40, 1.8f);
        }
        // volpi
        Vector2 pe = PosCorpo(eroe);
        for (auto& v : volpi) {
            if (v.attesa > 0) { v.attesa -= dt; continue; }
            if (v.stordita > 0) { v.stordita -= dt; continue; }
            float vv = ve * NumDi(Elem("volpi", v.el), "velocita", 80) / 100.0f * (0.85f + 0.15f * regista.sfida);
            Corpo& c = v.c;
            if (c.pozzo < 0) {
                int metaPiano = eroe.pozzo >= 0 ? (v.meta >= 0 ? v.meta : eroe.piano) : eroe.piano;
                if (c.piano == metaPiano && !PortaFra(c.piano, c.x, eroe.x) && eroe.pozzo < 0) {
                    float d = eroe.x - c.x; int s = d > 0 ? 1 : -1;
                    c.vista = s;
                    if (std::fabs(d) > 0.05f) { float nx = c.x + s * std::min(std::fabs(d), vv * dt); if (!PortaFra(c.piano, c.x, nx) && !SopraPozzo(nx)) c.x = nx; else Gira(v, vv * dt); }
                } else {
                    // va al pozzo piu' vicino raggiungibile
                    int best = -1; float bd = 1e9f;
                    for (size_t i = 0; i < pozzi.size(); i++) { float d = std::fabs(pozzi[i] - c.x); if (!PortaFra(c.piano, c.x, (float)pozzi[i]) && d < bd) { bd = d; best = (int)i; } }
                    if (best < 0) Gira(v, vv * dt);
                    else { int s = pozzi[best] > c.x ? 1 : -1; c.vista = s; if (Cammina(c, s * std::min(bd, vv * dt))) v.meta = eroe.pozzo >= 0 ? caso.I(0, P - 1) : eroe.piano; }
                }
            } else {
                Rimbalza(c, dt, 4.0f * vel);
                int meta = eroe.pozzo >= 0 ? v.meta : eroe.piano;
                if (meta < 0) meta = 0;
                if (std::fabs(c.y - meta) < 0.12f && (c.vy < 0 || meta == P - 1 || caso.P(0.5f))) {
                    int s = eroe.x > c.x ? 1 : -1;
                    if (!Esci(c, s)) Esci(c, -s);
                }
            }
            Vector2 pv = PosCorpo(c);
            bool vicino = Vector2Distance(pv, pe) < u * (v.grande ? 1.1f : 0.85f);
            if (vicino && !(eroe.pozzo >= 0 && c.pozzo >= 0 && eroe.pozzo == c.pozzo && eroe.vy != c.vy && false) && eroe.pozzo < 0 && c.pozzo < 0) {
                Suona("sa_morte"); part.Esplosione(pe, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return;
            }
        }
        regista.Osserva(dt, pe.x / 1920, pe.y / 1080, p.fuoco);
        if (prese >= (int)cose.size()) Completa();
    }
    void Gira(Volpe& v, float passo) {
        float nx = v.c.x + v.c.vista * passo;
        if (PortaFra(v.c.piano, v.c.x, nx) || nx < 0.6f || nx > W - 0.6f) v.c.vista = -v.c.vista;
        else Cammina(v.c, v.c.vista * passo);
    }
    Vector2 PosCorpo(const Corpo& c) const {
        if (c.pozzo >= 0) return { XS(c.x), yTop + c.y * hPiano };
        return { XS(c.x), YPiano((float)c.piano) };
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        if (tCaduta > 0) return p;
        // obiettivo: l'oggetto piu' vicino (preferisce lo stesso piano)
        const Cosa* meta = nullptr; float bv = 1e9f;
        for (auto& c : cose) {
            if (c.presa) continue;
            float v = std::fabs(c.x - eroe.x) + (eroe.pozzo >= 0 ? std::fabs(c.piano - eroe.y) : std::abs(c.piano - eroe.piano)) * 6;
            if (ultimoTipo >= 0 && c.tipo == ultimoTipo) v -= 4;
            if (v < bv) { bv = v; meta = &c; }
        }
        if (!meta) return p;
        auto Pericolo = [&](int piano, float x, float raggio) {
            for (auto& v : volpi) if (v.attesa <= 0 && v.stordita <= 0.3f && v.c.pozzo < 0 && v.c.piano == piano && std::fabs(v.c.x - x) < raggio && !PortaFra(piano, x, v.c.x)) return true;
            return false;
        };
        if (eroe.pozzo >= 0) {
            // esce al piano dell'oggetto (se e' sicuro), da quel lato
            int piano = (int)std::round(eroe.y);
            if (piano == meta->piano && std::fabs(eroe.y - piano) < 0.12f) {
                int s = meta->x > eroe.x ? 1 : -1;
                if (!Pericolo(piano, eroe.x + s, 3.0f)) p.x = (float)s;
                else if (!Pericolo(piano, eroe.x - s, 3.0f)) { /* aspetta */ }
            }
            // il trampolino sta per rompersi: esci al primo piano sicuro
            if (eroe.pozzo >= 0 && usura[eroe.pozzo] >= IntDi(Gen(), "rimbalziMax", 4) - 1 && std::fabs(eroe.y - std::round(eroe.y)) < 0.12f) {
                int pr = (int)std::round(eroe.y);
                if (pr >= 0 && pr < P) for (int s : { 1, -1 }) if (!Pericolo(pr, eroe.x + s, 2.5f)) { p.x = (float)s; break; }
            }
            return p;
        }
        // una volpe vicina dall'altra parte di una porta chiusa: spalancala
        for (auto& d : porte) {
            if (d.piano != eroe.piano || d.aperta || std::fabs(d.x - eroe.x) > 1.3f) continue;
            int verso = d.x > eroe.x ? 1 : -1;
            for (auto& v : volpi) if (v.attesa <= 0 && v.stordita <= 0 && v.c.pozzo < 0 && v.c.piano == d.piano && (v.c.x - d.x) * verso > 0 && (v.c.x - d.x) * verso < 2.2f) {
                p.fuoco = p.fuocoP = true; return p;
            }
        }
        // pericolo vicino: scappa verso un pozzo
        if (Pericolo(eroe.piano, eroe.x, 2.2f)) {
            int best = -1; float bd = 1e9f;
            for (size_t i = 0; i < pozzi.size(); i++) {
                float d = std::fabs(pozzi[i] - eroe.x);
                bool versoVolpe = false;
                for (auto& v : volpi) if (v.attesa <= 0 && v.stordita <= 0 && v.c.pozzo < 0 && v.c.piano == eroe.piano && (v.c.x - eroe.x) * (pozzi[i] - eroe.x) > 0 && std::fabs(v.c.x - eroe.x) < d + 1) versoVolpe = true;
                if (!versoVolpe && !PortaFra(eroe.piano, eroe.x, (float)pozzi[i]) && d < bd) { bd = d; best = (int)i; }
            }
            if (best >= 0) { p.x = pozzi[best] > eroe.x ? 1.0f : -1.0f; return p; }
        }
        if (meta->piano == eroe.piano) {
            int s = meta->x > eroe.x ? 1 : -1;
            const Porta* d = PortaFra(eroe.piano, eroe.x, meta->x);
            if (d && std::fabs(d->x - eroe.x) < 1.2f) { p.fuoco = p.fuocoP = true; return p; }
            // non passare sopra i pozzi: se c'e' un pozzo in mezzo ci si cade (va bene, si rimbalza)
            p.x = (float)s; return p;
        }
        // va al pozzo piu' vicino (senza porte chiuse in mezzo; se c'e' una porta, la apre)
        int best = -1; float bd = 1e9f;
        for (size_t i = 0; i < pozzi.size(); i++) { float d = std::fabs(pozzi[i] - eroe.x) + std::fabs(pozzi[i] - meta->x) * 0.3f; if (d < bd) { bd = d; best = (int)i; } }
        if (best >= 0) {
            int s = pozzi[best] > eroe.x ? 1 : -1;
            const Porta* d = PortaFra(eroe.piano, eroe.x, (float)pozzi[best]);
            if (d && std::fabs(d->x - eroe.x) < 1.2f) { p.fuoco = p.fuocoP = true; return p; }
            p.x = (float)s;
        }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color muro = ColoreDi(Liv(), "muro", Hex(0xe8d8b8));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Hex(0x2a3a5a), Hex(0x14182a));
            // tetto del museo
            DrawRectangleRec({ x0 - 24, HUD + 6, W * u + 48, 26 }, Hex(0xb03a2a));
            DrawRectangleRec({ x0 - 24, HUD + 6, W * u + 48, 6 }, Hex(0xe86a4a));
        }
        // pareti con quadri decorativi e colonne
        for (int j = 0; j < P; j++) {
            float y1 = YPiano((float)j - 1) + 14, y2 = YPiano((float)j);
            Color m2 = { (unsigned char)(muro.r * (0.92f - j * 0.02f)), (unsigned char)(muro.g * (0.92f - j * 0.02f)), (unsigned char)(muro.b * (0.92f - j * 0.02f)), 255 };
            DrawRectangleGradientV((int)x0, (int)y1, (int)(W * u), (int)(y2 - y1), m2, muro);
            for (int k = 0; k < W; k += 4) {
                float cx = XS(k + 2.0f);
                if (SopraPozzo(k + 2.0f)) continue;
                Rectangle q = { cx - u * 0.6f, y1 + 22, u * 1.2f, (y2 - y1) * 0.35f };
                static const unsigned tinte[5] = { 0x6a9ad8, 0xd88a5a, 0x7ac86a, 0xc87ab8, 0xe8c85a };
                DrawRectangleGradientV((int)q.x, (int)q.y, (int)q.width, (int)q.height, Hex(tinte[(k / 4 + j) % 5], 150), Hex(0x3a3a4a, 150));
                DrawRectangleLinesEx(q, 5, Hex(0xc8a040));
            }
            for (int k = 0; k <= W; k += 8) DrawRectangleRec({ XS((float)k) - 8, y1, 16, y2 - y1 }, Hex(0xffffff, 60));
        }
        // pavimenti (con i buchi dei pozzi)
        for (int j = 0; j < P; j++) {
            float y = YPiano((float)j);
            float a = 0;
            for (size_t i = 0; i <= pozzi.size(); i++) {
                float b = i < pozzi.size() ? pozzi[i] - 0.95f : (float)W;
                DrawRectangleRec({ XS(a), y, (b - a) * u, 14 }, Hex(0x6a4a3a));
                DrawRectangleRec({ XS(a), y, (b - a) * u, 5 }, Hex(0xb89a7a));
                if (i < pozzi.size()) a = pozzi[i] + 0.95f;
            }
        }
        // pozzi e trampolini
        int maxR = std::max(2, IntDi(Gen(), "rimbalziMax", 4));
        for (size_t i = 0; i < pozzi.size(); i++) {
            float cx = XS((float)pozzi[i]), yt = YTrampolino();
            DrawRectangleRec({ cx - u * 0.95f, YPiano(0) - hPiano + 20, u * 1.9f, yt - YPiano(0) + hPiano - 20 }, Hex(0x000000, 50));
            float k = (float)usura[i] / maxR;
            Color rete = k < 0.25f ? Hex(0x5ad86a) : k < 0.5f ? Hex(0x3a8aff) : k < 0.75f ? Hex(0xffd23a) : Hex(0xff4a3a);
            float pieg = 0;
            if (eroe.pozzo == (int)i && eroe.y > (yt - yTop) / hPiano - 0.2f) pieg = 14;
            DrawRectangleRec({ cx - u * 0.9f, yt + 10, 10, 34 }, Hex(0x5a5a6a)); DrawRectangleRec({ cx + u * 0.9f - 10, yt + 10, 10, 34 }, Hex(0x5a5a6a));
            DrawLineEx({ cx - u * 0.9f, yt + 10 }, { cx, yt + 10 + pieg }, 9, rete); DrawLineEx({ cx, yt + 10 + pieg }, { cx + u * 0.9f, yt + 10 }, 9, rete);
        }
        // porte
        for (auto& d : porte) {
            float y = YPiano((float)d.piano);
            float sc = (hPiano * 0.8f) / 192.0f;
            if (!d.aperta) arcade::Sprite(d.magica ? tPortaM : tPortaT, XS(d.x), y - 96 * sc, sc);
            else { float w = 64 * sc * 0.25f; DrawRectangleRec({ XS(d.x) + (d.verso > 0 ? 0 : -w), y - 192 * sc, w, 192 * sc }, d.magica ? Hex(0x5a8aff) : Hex(0x7a4a1a)); }
            if (d.anim > 0) Bagliore(XS(d.x) + d.verso * u, y - hPiano * 0.4f, u * 1.4f, Hex(0xffffff, (unsigned char)(120 * d.anim)));
        }
        // oggetti
        for (auto& c : cose) if (!c.presa) arcade::Sprite(tCose[c.tipo], XS(c.x), YPiano((float)c.piano) - u * 0.55f + std::sin(tempo * 3 + c.x) * 3, u / 128.0f * 1.0f);
        // onde
        for (auto& o : onde) { float y = YPiano((float)o.piano) - hPiano * 0.4f; Bagliore(XS(o.x), y, u * 1.6f, Hex(0x9ad8ff, 200)); DrawEllipse((int)XS(o.x), (int)y, u * 0.4f, hPiano * 0.4f, Hex(0xffffff, 180)); }
        // volpi
        for (size_t i = 0; i < volpi.size(); i++) {
            const Volpe& v = volpi[i];
            if (v.attesa > 0) continue;
            Vector2 q = PosCorpo(v.c);
            float sc = u * (v.grande ? 2.5f : 2.0f) / 256.0f;
            int fo = ((int)(tempo * 8) + (int)i) % 2;
            Color t = v.stordita > 0 ? Hex(0xb0c8ff) : WHITE;
            if (!DisegnaGrafica(Elem("volpi", v.el), { q.x, q.y - u * 0.9f }, u * 1.8f, v.stordita > 0 ? "colpito" : "corsa|fermo", tempo, v.c.vista < 0))
                arcade::Sprite(tVolpe[v.grande ? 2 : v.el % 2][v.stordita > 0 ? 0 : fo], q.x, q.y - 118 * sc, sc, 0, t, v.c.vista < 0);
            if (v.stordita > 0) for (int k = 0; k < 3; k++) { float a = tempo * 5 + k * 2.1f; DrawCircleV({ q.x + std::cos(a) * u * 0.5f, q.y - u * 1.9f + std::sin(a) * 6 }, 6, Hex(0xffe14a)); }
        }
        // Ricciolo
        Vector2 pe = PosCorpo(eroe);
        float sc = u * 2.1f / 256.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : eroe.pozzo >= 0 ? "salto" : "corsa";
        if (!EroeProprio({ pe.x, pe.y - u * 0.8f }, u * 1.6f, an, eroe.vista < 0)) {
            if (eroe.pozzo >= 0 || tCaduta > 0) arcade::Sprite(tPalla, pe.x, pe.y - 118 * sc, sc, tempo * 400 * (eroe.vy), WHITE, eroe.vista < 0);
            else arcade::Sprite(tRiccio[((int)(tempo * 10)) % 2], pe.x, pe.y - 118 * sc, sc, 0, WHITE, eroe.vista < 0);
        }
    }
    void HudExtra() override {
        int tot = (int)cose.size();
        Scritta("OGGETTI " + std::to_string(prese) + " / " + std::to_string(tot), 1300, 46, 28, Hex(0xffe066), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tRiccio[0], x, y - 2, 0.22f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaRicciolo() { return std::unique_ptr<GiocoArcade>(new Ricciolo()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaRicciolo() { return sala::CreaRicciolo(); }
}  // namespace arcade
