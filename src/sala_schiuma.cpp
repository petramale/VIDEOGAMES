// GEMELLI SCHIUMA - Bolla e Spuma, le lontre delle bolle di sapone (genere "bolle e stanze", 1986).
// Gioco originale di Mario Petramale - Elvantis.
//
// Nel Ruscello delle Bolle i giocattoli dispettosi hanno rubato la frutta delle lontre. Bolla (e la gemella
// Spuma, giocatore 2) soffia bolle di sapone: una bolla appena soffiata chiude dentro il nemico che tocca, e la
// bolla sale verso l'alto. Toccando la bolla piena la si fa scoppiare: il nemico diventa frutta. Scoppiando
// tante bolle vicine insieme la frutta vale il doppio, il quadruplo... Si puo' saltare sulle bolle tenendo
// premuto il salto. Se si perde troppo tempo arriva lo Spugnone, che non si ferma con le bolle!
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Bolla { Vector2 p{}, v{}; float t = 0; int stato = 0; int tipo = -1; bool arrabbiato = false; bool via = false; };   // stato 0 soffiata, 1 vola, 2 piena
struct Nemico { int tipo = 0; float x = 0, y = 0, vx = 0, vy = 0; bool aTerra = false, arrabbiato = false; float tSalto = 1, tGira = 2, tSparo = 2, tFermo = 1.5f; int dir = 1; bool via = false; };
struct Frutto { float x, y, vx, vy; int tipo; int punti; float t = 0; bool aTerra = false; bool via = false; };
struct Sasso { float x, y, vx; bool via = false; };

const char* NOMI_N[4] = { "Molletta", "Svolazzo", "Cannoncino", "Spugnone" };
const char* COL_N[4] = { "#e8a020", "#9a5ad8", "#4a8a4a", "#a8a898" };

class Schiuma : public Sala {
public:
    const char* Nome() const override { return "schiuma"; }
    std::string Titolo() const override { return "Gemelli Schiuma"; }
    std::string NomeEroe() const override { return giocatore == 1 ? "Spuma" : "Bolla"; }
    const char* Missione() const override { return "Chiudi i giocattoli dispettosi nelle bolle e falli diventare frutta!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: corri. Su, Z / X / B: salta (le piattaforme si attraversano da sotto)",
                 "Spazio / A / clic: soffia una bolla. Una bolla appena soffiata chiude dentro il nemico",
                 "Tocca la bolla piena: scoppia e il nemico diventa frutta. Tante bolle insieme = frutta che vale di piu'",
                 "Tieni premuto il salto per rimbalzare sulle bolle. Sbrigati, o arriva lo Spugnone!" };
    }
    json GeneralePredefinito() const override {
        return { { "pelo", "#8a5a30" }, { "sciarpa", "#3ac85a" }, { "sciarpa2", "#3a8ae8" }, { "velocitaEroe", 380 }, { "salto", 1150 }, { "puntiFrutto", 500 }, { "puntiBolla", 10 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("pelo", "Colore del pelo delle lontre"), Cn("sciarpa", "Sciarpa di Bolla (giocatore 1)"), Cn("sciarpa2", "Sciarpa di Spuma (giocatore 2)"),
                             N("velocitaEroe", "Velocita' (pixel al secondo)", 150, 700, 5), N("salto", "Forza del salto", 700, 1600, 10),
                             N("puntiFrutto", "Punti del primo frutto (poi doppi a catena)", 0, 5000, 10), N("puntiBolla", "Punti di una bolla vuota scoppiata", 0, 500, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Vasca Azzurra", "Le Piastrelle Verdi", "Il Lavatoio", "La Cascatella", "Lo Stagno delle Ninfee",
                                 "La Fontana", "Le Grotte di Sapone", "Il Mulino ad Acqua", "La Diga dei Castori", "La Sorgente" };
        const char* fondi[10] = { "#1a2a5a", "#1a3a2a", "#3a2a4a", "#1a3a4a", "#2a3a1a", "#3a1a3a", "#2a2a3a", "#3a2a1a", "#1a1a3a", "#2a1a2a" };
        const char* pias[10] = { "#3a9ae8", "#4ac86a", "#d87a3a", "#3ac8c8", "#8ac83a", "#e85aa8", "#a87ae8", "#e8b43a", "#c8603a", "#e8e8f0" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "molle", 2 + k / 3 }, { "svolazzi", k < 1 ? 0 : 1 + k / 4 }, { "cannoncini", k < 3 ? 0 : 1 + (k - 3) / 3 },
                          { "fretta", std::max(20, 40 - 2 * k) }, { "tenuta", std::max(4.0, 8.0 - 0.4 * k) }, { "corrente", (k % 3) - 1 },
                          { "fondo", fondi[k] }, { "piastrella", pias[k] }, { "pianta", 0 }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 400 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("molle", "Mollette", 0, 8, 1), N("svolazzi", "Svolazzi", 0, 6, 1), N("cannoncini", "Cannoncini", 0, 6, 1),
                             N("fretta", "Secondi prima della fretta (poi lo Spugnone)", 10, 120, 1), N("tenuta", "Secondi che una bolla tiene il nemico", 2, 15, 0.5, "%.1f"),
                             N("corrente", "Dove salgono le bolle (-1 sinistra, 0 centro, 1 destra)", -1, 1, 1), Cn("fondo", "Colore dello sfondo"),
                             Cn("piastrella", "Colore delle piastrelle"), N("pianta", "Pianta fissa (0 = nuova a ogni partita)", 0, 9999, 1) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Molletta salta da un piano all'altro, Svolazzo vola in diagonale, Cannoncino spara sassolini, lo Spugnone arriva quando c'e' fretta.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5) }), 4, 4, "Nemico"));
        json s = json::array();
        for (int k = 0; k < 4; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gs_bolla", "Bolla soffiata" }, { "gs_cattura", "Nemico nella bolla" }, { "gs_scoppio", "Bolla scoppiata" }, { "gs_frutto", "Frutto preso" },
                 { "gs_salto", "Salto" }, { "gs_rimbalzo", "Rimbalzo su una bolla" }, { "gs_fretta", "Sbrigati!" }, { "gs_spugnone", "Arriva lo Spugnone" }, { "gs_sasso", "Sassolino" } };
    }
    void CreaSuoni() override {
        CreaSuono("gs_bolla", 0.18f, [](float t) { return 0.2f * Onda(0, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.18f, 1.6f); });
        CreaSuono("gs_cattura", 0.35f, [](float t) { return 0.22f * Onda(3, (800 + 500 * std::sin(t * 50)) * t) * Inviluppo(t, 0, 0.35f, 1.3f); });
        CreaSuono("gs_scoppio", 0.15f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.15f, 3) + 0.15f * Onda(0, 1400 * t) * Inviluppo(t, 0, 0.08f, 2); });
        CreaSuono("gs_frutto", 0.3f, [](float t) { return 0.2f * Onda(3, (t < 0.08f ? 1175 : 1760) * t) * Inviluppo(t, 0, 0.3f, 1.3f); });
        CreaSuono("gs_salto", 0.22f, [](float t) { return 0.18f * Onda(0, (350 + 700 * t) * t) * Inviluppo(t, 0, 0.22f, 1.4f); });
        CreaSuono("gs_rimbalzo", 0.25f, [](float t) { return 0.2f * Onda(0, (500 + 1200 * t) * t) * Inviluppo(t, 0, 0.25f, 1.2f); });
        CreaSuono("gs_fretta", 0.9f, [](float t) { return 0.2f * Onda(1, ((int)(t * 8) % 2 ? 880 : 1175) * t) * Inviluppo(t, 0, 0.9f, 1.1f); });
        CreaSuono("gs_spugnone", 1.0f, [](float t) { return 0.24f * Onda(2, (110 + 40 * std::sin(t * 12)) * t) * Inviluppo(t, 0, 1.0f, 1.2f); });
        CreaSuono("gs_sasso", 0.12f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.12f, 3); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Schiuma - Tema", 150, 8, "C5:1 E5:1 G5:1 C6:1 B5:1 G5:1 A5:2 F5:1 A5:1 C6:1 A5:1 G5:2 E5:2 D5:1 F5:1 A5:1 F5:1 E5:1 G5:1 C6:1 G5:1 C5:4",
                    "C4:1 E4:1 F4:1 E4:1 D4:1 G4:1 E4:1 C4:1", "C2:1 C3:1 F2:1 C3:1 D2:1 G2:1 C2:1 C3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Schiuma - Il ruscello", 164, 8, "G5:1 A5:1 B5:1 D6:1 B5:1 A5:1 G5:2 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 E5:2 G5:1 B5:1 D6:1 E6:1 D6:1 B5:1 A5:1 B5:1 G5:4",
                    "G4:1 B4:1 C4:1 E4:1 A3:1 C4:1 D4:1 F#4:1", "G2:1 G3:1 C2:1 C3:1 A1:1 A2:1 D2:1 D3:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Schiuma - Bolle di notte", 126, 8, "A4:2 C5:1 E5:1 D5:2 C5:1 B4:1 C5:1 E5:1 A5:2 G5:2 E5:1 F5:1 E5:1 C5:1 D5:1 B4:1 G4:1 B4:1 A4:4",
                    "A3:2 F3:2 C4:2 G3:2 A3:2 D4:2 E4:2 E4:2", "A1:1 E2:1 F1:1 C2:1 C2:1 G2:1 G1:1 D2:1", "K.h.S.h.K.h.S.hh"),
            Componi("Schiuma - Sbrigati", 188, 8, "E5:1 G5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:1 D5:1 E5:1 G5:1 A5:2 C6:2 B5:1 A5:1 G5:1 E5:1 D5:1 E5:1 G5:1 B5:1 C6:4",
                    "C4:1 E4:1 A3:1 C4:1 F3:1 A3:1 G3:1 B3:1", "C2:1 C3:1 A1:1 A2:1 F1:1 F2:1 G1:1 G2:1", "KhhSKhhSKhhSKhSS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    static constexpr int L = 32, A = 16;
    static constexpr float C = 60, OY = HUD + 8;
    static constexpr float RB = 46;       // raggio delle bolle
    Griglia g;                             // 1 muro, 2 piattaforma, 3 soffitto
    std::vector<Bolla> bolle;
    std::vector<Nemico> nemici, nemici0;
    std::vector<Frutto> frutti;
    std::vector<Sasso> sassi;
    float ex = 200, ey = 1000, evx = 0, evy = 0; bool aTerra = true; int vista = 1; float tSoffia = 0, tPasso = 0;
    float tLiv = 0, tFine = 0; bool fretta = false, spugnone = false; Vector2 pSpugna{ 960, 0 };
    int g0 = 14, g1 = 17;                  // colonne del buco nel pavimento e nel soffitto
    Texture2D tLontra[7]{}, tNem[3][2]{}, tSpugna{}, tFrutti[6]{}, tSasso{};
    std::string firma;

    // ---------------- grafica ----------------
    // an: 0 fermo, 1-2 corsa, 3 salto, 4 soffia, 5 colpito, 6 festa
    static void DipingiLontra(K& c, const std::string& col, const std::string& sciarpa, int an) {
        std::string pancia = "#f0dcc0", scuro = sh(col, -0.3f);
        float z = an == 1 ? 12.0f : an == 2 ? -12.0f : 0.0f;
        bool su = an == 3 || an == 6;
        Ovale(c, 128, 248, 50, 7, "rgba(0,0,0,0.25)", 0, false);
        Poli(c, { 92, 210, 36, 236, 30, 226, 84, 190 }, scuro);   // coda
        Ovale(c, 110 + z, 236, 20, 11, scuro); Ovale(c, 150 - z, 236, 20, 11, scuro);
        Ovale(c, 128, 190, 46, 52, col);
        Ovale(c, 140, 198, 28, 38, pancia, 0, false);
        // braccia
        if (su) { Arto(c, 112, 160, 92, 112, 13, col); Arto(c, 152, 158, 176, 110, 13, col); Tondo(c, 92, 108, 10, scuro); Tondo(c, 176, 106, 10, scuro); }
        else if (an == 4) { Arto(c, 150, 162, 190, 160, 13, col); Tondo(c, 194, 158, 10, scuro); }
        else { Arto(c, 150, 162, 172, 186 + z * 0.5f, 13, col); Tondo(c, 174, 190 + z * 0.5f, 10, scuro); }
        // sciarpa
        Ovale(c, 136, 146, 38, 13, sciarpa);
        Poli(c, { 104, 150, 80, 178 + z, 94, 182 + z, 114, 156 }, sh(sciarpa, -0.15f));
        // testa
        Tondo(c, 98, 76, 13, col); Tondo(c, 98, 76, 6, pancia, false);
        Tondo(c, 168, 72, 12, col); Tondo(c, 168, 72, 5, pancia, false);
        Tondo(c, 136, 106, 46, col);
        Ovale(c, 160, 124, 28, 20, pancia);
        if (an == 4) { Ovale(c, 150, 126, 14, 12, "#f8b0a0", 0, false); }
        Ovale(c, 184, 114, 9, 7, "#2a1a1a"); Lucido(c, 182, 111, 3, 2, 0, 0.7f);
        Occhi(c, 146, 98, 26, 10, 0.6f, 0, "#3a2a1a", an == 5 ? 1.0f : 0.0f);
        Linea(c, 172, 128, 204, 122, 2, "#5a3a1a"); Linea(c, 172, 132, 206, 134, 2, "#5a3a1a");
        Bocca(c, 170, 138, 12, an == 4 ? 3 : an == 5 ? 3 : an == 6 ? 1 : 0);
        Lucido(c, 116, 82, 14, 8, -0.5f, 0.35f);
        if (an == 4) { Tondo(c, 214, 122, 13, "rgba(200,240,255,0.7)"); Lucido(c, 210, 116, 4, 3); }
    }
    static void DipingiNemico(K& c, int tipo, const std::string& col, int fo) {
        if (tipo == 0) {   // Molletta: giocattolo a carica sulla molla
            for (int k = 0; k < 4; k++) Ovale(c, 64, 108 - k * 7 + (fo ? 3 : 0), 18, 5, "#9aa0a8");
            Ovale(c, 64, 64, 38, 34, col);
            Rett(c, 26, 66, 76, 10, 4, sh(col, -0.25f));
            Rett(c, 14, 46, 14, 10, 4, "#c8a040"); Tondo(c, 10, 42, 7, "#e8c060"); Tondo(c, 10, 58, 7, "#e8c060");   // la chiavetta
            Occhi(c, 72, 54, 20, 9, 0.5f, 0, "#1a1a1a");
            Sopracciglia(c, 72, 40, 20, 10, 0.4f, "#3a2a1a");
            Bocca(c, 76, 78, 10, 4);
            Lucido(c, 48, 44, 10, 6);
        } else if (tipo == 1) {   // Svolazzo: falena tonda
            float a = fo ? -20.0f : 10.0f;
            Poli(c, { 54, 60, 8, 30 + a, 14, 84, 52, 72 }, sh(col, 0.2f));
            Poli(c, { 74, 60, 120, 30 + a, 114, 84, 76, 72 }, sh(col, 0.2f));
            Tondo(c, 64, 66, 28, col);
            Arto(c, 56, 40, 46, 20, 3, "#3a2a1a"); Arto(c, 72, 40, 82, 20, 3, "#3a2a1a"); Tondo(c, 46, 18, 5, "#ffd23a"); Tondo(c, 82, 18, 5, "#ffd23a");
            Occhi(c, 64, 62, 22, 9, 0, 0.3f, "#d83a3a");
            Bocca(c, 64, 82, 10, 2);
        } else {   // Cannoncino: un piccolo cannone a zampe
            Arto(c, 50, 96, 44, 118 + (fo ? -4 : 0), 8, "#3a3a3a"); Arto(c, 78, 96, 84, 118 + (fo ? 0 : -4), 8, "#3a3a3a");
            Ovale(c, 60, 76, 36, 30, col);
            Rett(c, 82, 58, 40, 26, 8, "#5a5a6a"); Ovale(c, 120, 71, 6, 12, "#1a1a1a");
            Occhi(c, 56, 68, 20, 8, 0.7f, 0, "#1a1a1a");
            Sopracciglia(c, 56, 56, 20, 9, 0.5f, "#1a1a1a");
            Lucido(c, 44, 58, 10, 6);
        }
    }
    void PreparaGrafica() override {
        std::string pelo = Esa(ColoreDi(Gen(), "pelo", Hex(0x8a5a30)));
        std::string sc = Esa(ColoreDi(Gen(), giocatore == 1 ? "sciarpa2" : "sciarpa", giocatore == 1 ? Hex(0x3a8ae8) : Hex(0x3ac85a)));
        std::string f = pelo + sc;
        for (int k = 0; k < 4; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xe8a020)));
        if (f == firma && tSasso.id) return;
        firma = f;
        for (int a = 0; a < 7; a++) { Libera(tLontra[a]); tLontra[a] = Dipinto(256, 256, [&](K& c) { DipingiLontra(c, pelo, sc, a); }); }
        for (int k = 0; k < 3; k++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xe8a020)));
            for (int i = 0; i < 2; i++) { Libera(tNem[k][i]); tNem[k][i] = Dipinto(128, 128, [&](K& c) { DipingiNemico(c, k, col, i); }); }
        }
        std::string cs = Esa(ColoreDi(Elem("nemici", 3), "colore", Hex(0xa8a898)));
        Libera(tSpugna); tSpugna = Dipinto(192, 192, [&](K& c) {
            Rett(c, 26, 40, 140, 120, 30, cs);
            for (int i = 0; i < 14; i++) Tondo(c, 40.0f + (i * 37) % 120, 50.0f + (i * 53) % 100, 5 + i % 3, sh(cs, -0.25f), false);
            Occhi(c, 96, 86, 44, 16, 0, 0.2f, "#d83a3a");
            Sopracciglia(c, 96, 62, 44, 22, 0.5f, "#2a2a2a");
            Bocca(c, 96, 128, 40, 4);
            Lucido(c, 56, 56, 18, 10);
        });
        Libera(tSasso); tSasso = Dipinto(48, 48, [&](K& c) { Ovale(c, 24, 24, 14, 12, "#8a8a8a"); Lucido(c, 20, 19, 4, 3); });
        for (int k = 0; k < 6; k++) {
            Libera(tFrutti[k]);
            tFrutti[k] = Dipinto(96, 96, [&](K& c) {
                if (k == 0) { Curva(c, 40, 60, 50, 20, 62, 16, 4, "#4a8a2a"); Curva(c, 62, 60, 60, 30, 62, 16, 4, "#4a8a2a"); Tondo(c, 36, 66, 16, "#e8242a"); Tondo(c, 62, 66, 16, "#d8142a"); Lucido(c, 30, 60, 5, 3); Lucido(c, 56, 60, 5, 3); }
                else if (k == 1) { c.beginPath(); c.moveTo(18, 40); c.quadraticCurveTo(40, 86, 82, 50); c.quadraticCurveTo(44, 66, 26, 34); c.closePath(); c.fillStyle(lg(18, 30, 82, 80, { "#fff07a", "#f0d02a", "#c8a01a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke(); }
                else if (k == 2) { Poli(c, { 14, 40, 82, 40, 48, 84 }, "#e8343a"); Poli(c, { 10, 34, 86, 34, 82, 44, 14, 44 }, "#4ab84a"); for (int i = 0; i < 4; i++) Ovale(c, 30.0f + i * 12, 52.0f + (i % 2) * 8, 3, 5, "#2a1a1a", 0, false); }
                else if (k == 3) { Tondo(c, 48, 54, 26, "#e83a3a"); Arto(c, 48, 30, 52, 16, 4, "#6a4a2a"); Ovale(c, 62, 22, 10, 5, "#5ac84a", 0.4f); Lucido(c, 38, 44, 7, 5); }
                else if (k == 4) { for (int i = 0; i < 6; i++) Tondo(c, 36.0f + (i % 3) * 13 + (i / 3) * 6, 40.0f + (i / 3) * 14, 10, "#8a3ad8"); Tondo(c, 50, 72, 10, "#8a3ad8"); Arto(c, 50, 30, 56, 16, 4, "#4a8a2a"); }
                else { Poli(c, { 30, 50, 66, 50, 48, 90 }, "#d8a060"); for (int i = 0; i < 3; i++) Tondo(c, 36.0f + i * 12, 44, 12, i == 1 ? "#f8a8c8" : "#fff4e0"); Tondo(c, 48, 30, 12, "#a86a3a"); Tondo(c, 48, 18, 5, "#e8242a"); }
            });
        }
    }

    // ---------------- stanza ----------------
    int Tile(int x, int y) const { return g.Get(x, y, 1); }
    float TopRiga(int r) const { return OY + r * C; }
    bool PiattaformaA(float x, int r) const { int c = (int)std::floor(x / C); int t = Tile(c, r); return t == 2; }
    // atterraggio: dai piedi y0 a y1 (scendendo) incontra il piano di una piattaforma?
    bool Atterra(float x, float y0, float y1, float mezzo, float& yAt) const {
        for (int r = 1; r < A; r++) {
            float yt = TopRiga(r);
            if (y0 <= yt + 1 && y1 >= yt && (PiattaformaA(x - mezzo, r) || PiattaformaA(x + mezzo, r))) { yAt = yt; return true; }
        }
        return false;
    }
    bool SuPiano(float x, float y, float mezzo) const {
        float r = (y - OY) / C; int ri = (int)std::lround(r);
        if (std::fabs(r - ri) > 0.02f) return false;
        return PiattaformaA(x - mezzo, ri) || PiattaformaA(x + mezzo, ri);
    }
    void IniziaLivello() override {
        int pianta = IntDi(Liv(), "pianta", 0);
        Caso r; r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 5 : seme * 7919 + (uint64_t)livello * 131 + 23);
        g.Crea(L, A, 0);
        for (int y = 0; y < A; y++) { g.At(0, y) = g.At(1, y) = g.At(L - 2, y) = g.At(L - 1, y) = 1; }
        g0 = 14; g1 = 17;
        for (int x = 2; x < L - 2; x++) { g.At(x, A - 1) = (x >= g0 && x <= g1) ? 0 : 2; g.At(x, 0) = (x >= g0 && x <= g1) ? 0 : 3; }
        // piattaforme simmetriche su 4 piani (a volte 3 con piani piu' larghi)
        int stile = r.I(0, 3);
        for (int ri : { 3, 6, 9, 12 }) {
            if (stile == 3 && ri == 9) continue;
            int segmenti = r.I(1, 2);
            bool qualcosa = false;
            for (int s = 0; s < segmenti; s++) {
                int a, w;
                if (stile == 0) { a = r.I(2, 8); w = r.I(4, 8); }           // isole
                else if (stile == 1) { a = 2; w = r.I(5, 10); }            // mensole dai muri
                else { a = r.I(4, 10); w = r.I(3, 6); }                    // ponticelli in mezzo
                for (int x = a; x < a + w && x < L / 2; x++) { g.At(x, ri) = 2; g.At(L - 1 - x, ri) = 2; qualcosa = true; }
            }
            if (stile == 1 && r.P(0.6f)) for (int x = 13; x < 19; x++) g.At(x, ri) = 2;   // e uno in mezzo
            if (!qualcosa) { for (int x = 6; x < 12; x++) { g.At(x, ri) = 2; g.At(L - 1 - x, ri) = 2; } }
        }
        // i nemici scendono dall'alto sulle piattaforme
        nemici0.clear();
        int quanti[3] = { IntDi(Liv(), "molle", 2), IntDi(Liv(), "svolazzi", 0), IntDi(Liv(), "cannoncini", 0) };
        int n = 0;
        for (int t = 0; t < 3; t++)
            for (int k = 0; k < std::max(0, std::min(8, quanti[t])); k++) {
                Nemico m; m.tipo = t;
                int ri = 3 + 3 * (n % 3);
                std::vector<int> col;
                for (int x = 2; x < L - 2; x++) if (g.At(x, ri) == 2) col.push_back(x);
                float xx = col.empty() ? 400.0f + n * 180 : (col[r.I(0, (int)col.size() - 1)] + 0.5f) * C;
                m.x = xx; m.y = t == 1 ? TopRiga(ri) - 80 : TopRiga(ri); m.dir = r.P(0.5f) ? 1 : -1;
                m.vx = m.dir * 1.0f; m.vy = t == 1 ? 1.0f : 0.0f; m.aTerra = t != 1; m.tFermo = 1.2f + 0.15f * n;
                nemici0.push_back(m); n++;
            }
        nemici = nemici0;
        bolle.clear(); frutti.clear(); sassi.clear();
        Rinasci();
    }
    void Rinasci() override {
        ex = 3 * C; ey = TopRiga(A - 1); evx = evy = 0; aTerra = true; vista = 1; tSoffia = 0;
        // le bolle piene liberano i nemici, le altre spariscono
        for (auto& b : bolle) if (b.stato == 2 && b.tipo >= 0) { Nemico m; m.tipo = b.tipo; m.x = b.p.x; m.y = b.p.y + 35; m.vy = 0; m.aTerra = false; m.tFermo = 1.5f; nemici.push_back(m); }
        bolle.clear(); sassi.clear();
        for (auto& m : nemici) { m.arrabbiato = false; m.tFermo = 1.5f; if (std::fabs(m.x - ex) < 300 && m.y > TopRiga(A - 4)) { m.x = 960; m.y = TopRiga(3); m.vy = 0; } }
        tLiv = 0; tFine = 0; fretta = false; spugnone = false;
    }

    // ---------------- gioco ----------------
    float VelN(const Nemico& m) const {
        return Velocita() * NumDi(Elem("nemici", m.tipo), "velocita", 100) / 100.0f * (m.arrabbiato ? 1.6f : 1.0f) * (0.85f + 0.25f * regista.sfida);
    }
    void Avvolgi(float& y) const { if (y > 1080 + 60) y = OY - 30; }
    void Scoppia(Bolla& b0) {
        // la bolla scoppia e con lei tutte quelle che la toccano (a catena)
        std::vector<int> coda{ (int)(&b0 - &bolle[0]) };
        b0.via = true;
        int pieni = 0;
        int base = IntDi(Gen(), "puntiFrutto", 500);
        for (size_t q = 0; q < coda.size(); q++) {
            Bolla& b = bolle[coda[q]];
            part.Esplosione(b.p, Hex(0xc8f0ff), 12, 240, 5, 0.4f);
            if (b.stato == 2 && b.tipo >= 0) {
                Frutto f; f.x = b.p.x; f.y = b.p.y; f.vx = caso.F(-260, 260); f.vy = -700; f.tipo = caso.I(0, 5);
                f.punti = base << std::min(5, pieni); pieni++;
                frutti.push_back(f);
                regista.Bersaglio();
            } else Punti(IntDi(Gen(), "puntiBolla", 10), b.p, Hex(0xffffff), 24);
            if (b.stato != 2 && q > 0) continue;   // la catena passa solo attraverso le bolle piene
            for (size_t k = 0; k < bolle.size(); k++) {
                Bolla& o = bolle[k];
                if (o.via || o.stato == 0) continue;
                if (Vector2Distance(o.p, b.p) < RB * 2 + 14) { o.via = true; coda.push_back((int)k); }
            }
        }
        Suona(pieni ? "gs_cattura" : "gs_scoppio");
        if (pieni > 1) Scritta2(std::to_string(pieni) + " IN FILA!", { b0.p.x, b0.p.y - 60 }, Hex(0xffe066), 40, 1.4f);
    }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 380), fs = NumDi(Gen(), "salto", 1150);
        tLiv += dt;
        tSoffia = std::max(0.0f, tSoffia - dt);
        // ---- la lontra ----
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        if (dir) vista = dir;
        evx = dir * ve;
        bool saltoP = p.bombaP || p.suP || p.saltoP, saltoT = p.bomba || p.su || p.salto || p.y < -0.5f;
        if (aTerra && saltoP) { evy = -fs; aTerra = false; Suona("gs_salto"); }
        ex = std::max(2 * C + 30, std::min((L - 2) * C - 30, ex + evx * dt));
        if (dir) tPasso += dt;
        if (aTerra) {
            if (!SuPiano(ex, ey, 22)) { aTerra = false; evy = 0; }
        } else {
            evy = std::min(760.0f, evy + 2600 * dt);
            float ny = ey + evy * dt, yAt;
            if (evy > 0 && Atterra(ex, ey, ny, 22, yAt)) { ey = yAt; evy = 0; aTerra = true; }
            else ey = ny;
            if (ey - 80 < TopRiga(1) && evy < 0 && !(ex > g0 * C && ex < (g1 + 1) * C)) { ey = TopRiga(1) + 80; evy = 0; }
            Avvolgi(ey);
        }
        if (p.fuocoP && tSoffia <= 0 && (int)bolle.size() < 14) {
            tSoffia = 0.28f; Suona("gs_bolla");
            Bolla b; b.p = { ex + vista * 46.0f, ey - 46 }; b.v = { vista * 1300.0f, 0 }; bolle.push_back(b);
        }
        Vector2 eC{ ex, ey - 42 };
        // ---- bolle ----
        float cx = 960 + 560 * NumDi(Liv(), "corrente", 0), cy = TopRiga(1) + RB + 10;
        float tenuta = NumDi(Liv(), "tenuta", 7);
        for (auto& b : bolle) {
            if (b.via) continue;
            b.t += dt;
            if (b.stato == 0) {
                b.p.x += b.v.x * dt; b.v.x *= std::exp(-dt * 4.2f);
                if (b.p.x < 2 * C + RB) { b.p.x = 2 * C + RB; b.stato = 1; }
                if (b.p.x > (L - 2) * C - RB) { b.p.x = (L - 2) * C - RB; b.stato = 1; }
                if (std::fabs(b.v.x) < 160) b.stato = 1;
                for (auto& m : nemici) {
                    if (m.via || m.tFermo > 1.4f) continue;
                    if (Vector2Distance(b.p, { m.x, m.y - 34 }) < RB + 24) { m.via = true; b.stato = 2; b.tipo = m.tipo; b.t = 0; b.arrabbiato = m.arrabbiato; Suona("gs_cattura"); Punti(0, b.p); break; }
                }
                continue;
            }
            // vola verso l'alto e verso la corrente, ondeggiando
            Vector2 d{ cx - b.p.x, cy - b.p.y };
            float l = std::max(1.0f, Vector2Length(d));
            Vector2 voluto{ d.x / l * 110, d.y / l * 110 + std::sin(b.t * 3 + b.p.x * 0.01f) * 20 };
            if (b.p.y > cy + 200) voluto.y = std::min(voluto.y, -90.0f);
            b.v.x += (voluto.x - b.v.x) * std::min(1.0f, dt * 2); b.v.y += (voluto.y - b.v.y) * std::min(1.0f, dt * 2);
            b.p.x += b.v.x * dt; b.p.y += b.v.y * dt;
            b.p.x = std::max(2 * C + RB, std::min((L - 2) * C - RB, b.p.x)); b.p.y = std::max(TopRiga(1) + RB, b.p.y);
            if (b.stato == 1 && b.t > 9) { b.via = true; part.Esplosione(b.p, Hex(0xc8f0ff), 8, 160, 4, 0.3f); }
            if (b.stato == 2 && b.t > tenuta) {   // il nemico esce, arrabbiato
                b.via = true; Nemico m; m.tipo = b.tipo; m.x = b.p.x; m.y = b.p.y + 34; m.aTerra = false; m.arrabbiato = true; m.tFermo = 0;
                m.dir = caso.P(0.5f) ? 1 : -1; m.vx = (float)m.dir; m.vy = m.tipo == 1 ? 1.0f : 0.0f; nemici.push_back(m);
            }
        }
        // le bolle si spingono un poco tra loro
        for (size_t i = 0; i < bolle.size(); i++)
            for (size_t k = i + 1; k < bolle.size(); k++) {
                Bolla &a = bolle[i], &b = bolle[k];
                if (a.via || b.via || a.stato == 0 || b.stato == 0) continue;
                Vector2 d = Vector2Subtract(b.p, a.p); float l = Vector2Length(d);
                if (l > 1 && l < RB * 2) { Vector2 s = Vector2Scale(d, (RB * 2 - l) / l * 0.25f); a.p = Vector2Subtract(a.p, s); b.p = Vector2Add(b.p, s); }
            }
        // la lontra tocca le bolle: rimbalzo (salto tenuto) o scoppio
        for (auto& b : bolle) {
            if (b.via || b.stato == 0) continue;
            if (Vector2Distance(eC, b.p) > RB + 34) continue;
            if (evy > 0 && ey < b.p.y + 6 && saltoT && !aTerra) { evy = -fs * 0.85f; Suona("gs_rimbalzo"); continue; }
            Scoppia(b);
        }
        bolle.erase(std::remove_if(bolle.begin(), bolle.end(), [](const Bolla& b) { return b.via; }), bolle.end());
        // ---- frutti ----
        for (auto& f : frutti) {
            f.t += dt;
            if (!f.aTerra) {
                f.vy = std::min(760.0f, f.vy + 2000 * dt);
                float ny = f.y + f.vy * dt, yAt;
                f.x += f.vx * dt;
                if (f.x < 2 * C + 30 || f.x > (L - 2) * C - 30) { f.vx = -f.vx; f.x = std::max(2 * C + 30, std::min((L - 2) * C - 30, f.x)); }
                if (f.vy > 0 && Atterra(f.x, f.y, ny, 10, yAt)) { f.y = yAt; f.aTerra = true; }
                else f.y = ny;
                Avvolgi(f.y);
            }
            if (f.t > 10) f.via = true;
            if (!f.via && std::fabs(f.x - ex) < 56 && std::fabs(f.y - 26 - eC.y) < 64) {
                f.via = true; Suona("gs_frutto"); Punti(f.punti, { f.x, f.y - 60 }, Hex(0xffe066), f.punti >= 2000 ? 46.0f : 36.0f);
            }
        }
        frutti.erase(std::remove_if(frutti.begin(), frutti.end(), [](const Frutto& f) { return f.via; }), frutti.end());
        // ---- fretta e Spugnone ----
        float fr = NumDi(Liv(), "fretta", 30);
        if (!fretta && tLiv > fr && !nemici.empty()) { fretta = true; Suona("gs_fretta"); Scritta2("SBRIGATI!", { 960, 400 }, Hex(0xff6a4a), 64, 2.0f); for (auto& m : nemici) m.arrabbiato = true; }
        if (fretta && !spugnone && tLiv > fr + 8 && !nemici.empty()) { spugnone = true; Suona("gs_spugnone"); pSpugna = { ex < 960 ? 1700.0f : 220.0f, TopRiga(1) }; }
        if (spugnone) {
            Vector2 d{ ex - pSpugna.x, eC.y - pSpugna.y }; float l = std::max(1.0f, Vector2Length(d));
            float v = (130 + 6 * (tLiv - fr - 8)) * NumDi(Elem("nemici", 3), "velocita", 100) / 100.0f;
            pSpugna.x += d.x / l * v * dt; pSpugna.y += d.y / l * v * dt;
            if (l < 70) { part.Esplosione(eC, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        // ---- nemici ----
        for (auto& m : nemici) {
            if (m.via) continue;
            if (m.tFermo > 0) { m.tFermo -= dt; if (m.tipo != 1 && !m.aTerra) { float ny = m.y + 400 * dt, yAt; if (Atterra(m.x, m.y, ny, 20, yAt)) { m.y = yAt; m.aTerra = true; } else m.y = ny; } continue; }
            float v = VelN(m);
            if (m.tipo == 1) {   // Svolazzo: in diagonale, rimbalza sui bordi
                float vv = 200 * v;
                m.x += (m.vx > 0 ? 1 : -1) * vv * dt; m.y += (m.vy > 0 ? 1 : -1) * vv * 0.75f * dt;
                if (m.x < 2 * C + 34) { m.x = 2 * C + 34; m.vx = 1; } if (m.x > (L - 2) * C - 34) { m.x = (L - 2) * C - 34; m.vx = -1; }
                if (m.y < TopRiga(1) + 70) { m.y = TopRiga(1) + 70; m.vy = 1; } if (m.y > TopRiga(A - 1)) { m.y = TopRiga(A - 1); m.vy = -1; }
            } else {
                m.tGira -= dt; m.tSalto -= dt; m.tSparo -= dt;
                if (m.tGira <= 0) { m.tGira = caso.F(1.5f, 3.5f); m.dir = caso.P(0.45f + 0.35f * regista.sfida) ? (ex > m.x ? 1 : -1) : (caso.P(0.5f) ? 1 : -1); }
                float vv = (m.tipo == 2 ? 130.0f : 170.0f) * v;
                if (m.aTerra) {
                    m.x += m.dir * vv * dt;
                    if (m.x < 2 * C + 30) { m.x = 2 * C + 30; m.dir = 1; } if (m.x > (L - 2) * C - 30) { m.x = (L - 2) * C - 30; m.dir = -1; }
                    if (!SuPiano(m.x, m.y, 18)) { if (caso.P(0.5f) && m.y < TopRiga(A - 1) - 1) { m.aTerra = false; m.vy = 0; } else { m.x -= m.dir * vv * dt * 2; m.dir = -m.dir; } }
                    // salta verso la lontra se e' piu' in alto
                    if (m.tipo == 0 && m.aTerra && m.tSalto <= 0) {
                        m.tSalto = caso.F(1.2f, 2.6f);
                        if ((ey < m.y - 100 && std::fabs(ex - m.x) < 320) || caso.P(0.25f)) { m.vy = -1150; m.aTerra = false; }
                    }
                    // il Cannoncino spara un sassolino
                    if (m.tipo == 2 && m.tSparo <= 0 && std::fabs(ey - m.y) < 50 && (ex - m.x) * m.dir > 0) {
                        m.tSparo = 2.6f / (0.85f + 0.3f * regista.sfida); sassi.push_back({ m.x + m.dir * 40, m.y - 40, m.dir * 520.0f * v }); Suona("gs_sasso");
                    }
                } else {
                    m.x += m.dir * vv * 0.6f * dt;
                    m.x = std::max(2 * C + 30, std::min((L - 2) * C - 30, m.x));
                    m.vy = std::min(700.0f, m.vy + 2600 * dt);
                    float ny = m.y + m.vy * dt, yAt;
                    if (m.vy > 0 && Atterra(m.x, m.y, ny, 18, yAt)) { m.y = yAt; m.vy = 0; m.aTerra = true; }
                    else m.y = ny;
                    Avvolgi(m.y);
                }
            }
            if (Vector2Distance({ m.x, m.y - 34 }, eC) < 60) { part.Esplosione(eC, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& m) { return m.via; }), nemici.end());
        for (auto& s : sassi) {
            s.x += s.vx * dt;
            if (s.x < 2 * C || s.x > (L - 2) * C) s.via = true;
            if (std::fabs(s.x - ex) < 34 && std::fabs(s.y - eC.y) < 44) { part.Esplosione(eC, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        sassi.erase(std::remove_if(sassi.begin(), sassi.end(), [](const Sasso& s) { return s.via; }), sassi.end());
        // ---- stanza ripulita ----
        bool piene = false; for (auto& b : bolle) if (b.stato == 2) piene = true;
        if (nemici.empty() && !piene) { spugnone = false; tFine += dt; if (tFine > 3.0f || (frutti.empty() && tFine > 1.0f)) { Completa(); return; } }
        regista.Osserva(dt, ex / 1920, ey / 1080, p.fuoco);
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        Vector2 eC{ ex, ey - 42 };
        auto salta = [&]() { if (aTerra) p.bomba = p.bombaP = true; };
        auto verso = [&](float x) { if (std::fabs(x - ex) > 16) p.x = x > ex ? 1.0f : -1.0f; };
        // pericolo vicino: soffia una bolla
        for (auto& m : nemici) {
            if (m.tFermo > 1.4f) continue;
            float dx = m.x - ex, dy = m.y - ey;
            if (std::fabs(dx) < 260 && std::fabs(dy) < 70) {
                if (dx * vista > 0) { if (tSoffia <= 0) p.fuoco = p.fuocoP = true; }
                else p.x = dx > 0 ? 1.0f : -1.0f;
                if (std::fabs(dx) < 110) salta();
                return p;
            }
        }
        // un nemico vicino ma non alla stessa altezza: allontanati
        for (auto& m : nemici) {
            if (m.tFermo > 0.5f) continue;
            float dx = m.x - ex, dy = (m.y - 34) - eC.y;
            if (std::fabs(dx) < 150 && std::fabs(dy) < 170) { p.x = dx > 0 ? -1.0f : 1.0f; if (std::fabs(dx) < 50 && dy > 0) p.x = ex < 960 ? 1.0f : -1.0f; return p; }
        }
        for (auto& s : sassi) if ((ex - s.x) * s.vx > 0 && std::fabs(ex - s.x) < 220 && std::fabs(s.y - eC.y) < 50) { salta(); break; }
        if (spugnone && Vector2Distance(pSpugna, eC) < 300) { p.x = pSpugna.x > ex ? -1.0f : 1.0f; }
        // bersaglio: bolla piena, frutto, nemico
        int tb = -1; float best = 1e9f;
        for (size_t i = 0; i < bolle.size(); i++) if (bolle[i].stato == 2) { float d = Vector2Distance(bolle[i].p, eC); if (d < best) { best = d; tb = (int)i; } }
        if (tb >= 0) {
            Vector2 b = bolle[tb].p;
            verso(b.x);
            if (std::fabs(b.x - ex) < 130 && b.y < ey && ey - b.y < 330) salta();
            else if (b.y < ey - 330 && std::fabs(b.x - ex) < 260) Sali(p, b.x);
            return p;
        }
        int tf = -1; best = 1e9f;
        for (size_t i = 0; i < frutti.size(); i++) { float d = std::fabs(frutti[i].x - ex) + 2 * std::fabs(frutti[i].y - ey); if (d < best) { best = d; tf = (int)i; } }
        if (tf >= 0) {
            const Frutto& f = frutti[tf];
            verso(f.x);
            if (f.y < ey - 100 && std::fabs(f.x - ex) < 260) Sali(p, f.x);
            return p;
        }
        int tn = -1; best = 1e9f;
        for (size_t i = 0; i < nemici.size(); i++) { float d = std::fabs(nemici[i].x - ex) + 2 * std::fabs(nemici[i].y - ey); if (d < best) { best = d; tn = (int)i; } }
        if (tn >= 0) {
            const Nemico& m = nemici[tn];
            if (std::fabs(m.y - ey) < 70) {
                if ((m.x - ex) * vista > 0 && std::fabs(m.x - ex) < 560) { if (tSoffia <= 0) p.fuoco = p.fuocoP = true; if (std::fabs(m.x - ex) > 320) verso(m.x); }
                else verso(m.x);
            } else if (m.y < ey) Sali(p, m.x);
            else {   // piu' in basso: scende dal bordo della piattaforma
                verso(m.x);
                if (std::fabs(m.x - ex) < 40) { int ri = (int)std::lround((ey - OY) / C); float bordo = ex; for (int k = 1; k < 16; k++) { if (!PiattaformaA(ex + k * C, ri)) { bordo = ex + k * C; break; } if (!PiattaformaA(ex - k * C, ri)) { bordo = ex - k * C; break; } } verso(bordo); }
            }
        }
        return p;
    }
    void Sali(Pad& p, float xMeta) {
        // salta se sopra c'e' una piattaforma raggiungibile, altrimenti va verso una colonna che ce l'ha
        int ri = (int)std::lround((ey - OY) / C);
        for (int su = 1; su <= 4; su++) {
            int r = ri - su; if (r < 1) break;
            if (PiattaformaA(ex, r)) { if (aTerra) p.bomba = p.bombaP = true; else p.bomba = true; if (std::fabs(xMeta - ex) > 16) p.x = xMeta > ex ? 0.5f : -0.5f; return; }
        }
        float migliore = 1e9f, xm = xMeta;
        for (int su = 2; su <= 4; su++) {
            int r = ri - su; if (r < 1) break;
            for (int c = 2; c < L - 2; c++) if (Tile(c, r) == 2) { float x = (c + 0.5f) * C; float d = std::fabs(x - ex) + std::fabs(x - xMeta) * 0.3f; if (d < migliore) { migliore = d; xm = x; } }
        }
        if (std::fabs(xm - ex) > 16) p.x = xm > ex ? 1.0f : -1.0f;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color fondo = ColoreDi(Liv(), "fondo", Hex(0x1a2a5a)), pc = ColoreDi(Liv(), "piastrella", Hex(0x3a9ae8));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, fondo, Color{ (unsigned char)(fondo.r * 0.5f), (unsigned char)(fondo.g * 0.5f), (unsigned char)(fondo.b * 0.5f), 255 });
            for (int i = 0; i < 26; i++) {   // bollicine sullo sfondo
                float x = std::fmod(i * 173.0f, 1700) + 130, y = 1080 - std::fmod(tempo * (20 + i % 5 * 8) + i * 97, 980);
                DrawCircleLines((int)x, (int)y, 6 + i % 4 * 3, Fade(WHITE, 0.15f));
            }
        }
        Color chiaro{ (unsigned char)std::min(255, pc.r + 70), (unsigned char)std::min(255, pc.g + 70), (unsigned char)std::min(255, pc.b + 70), 255 };
        Color scuro{ (unsigned char)(pc.r * 0.55f), (unsigned char)(pc.g * 0.55f), (unsigned char)(pc.b * 0.55f), 255 };
        for (int y = 0; y < A; y++)
            for (int x = 0; x < L; x++) {
                int t = g.At(x, y);
                if (!t) continue;
                float px = x * C, py = OY + y * C;
                Color base = t == 1 ? scuro : pc;
                DrawRectangleRounded({ px + 2, py + 2, C - 4, C - 4 }, 0.25f, 4, base);
                DrawRectangleRounded({ px + 6, py + 5, C - 12, 10 }, 0.6f, 4, Fade(chiaro, 0.75f));
                DrawRectangleRoundedLinesEx({ px + 2, py + 2, C - 4, C - 4 }, 0.25f, 4, 2, Fade(BLACK, 0.35f));
            }
        // frutti
        for (auto& f : frutti) if (f.t < 7 || ((int)(f.t * 8)) % 2) arcade::Sprite(tFrutti[f.tipo], f.x, f.y - 34, 0.85f);
        // nemici
        for (size_t i = 0; i < nemici.size(); i++) {
            const Nemico& m = nemici[i];
            bool flip = m.tipo == 1 ? m.vx < 0 : m.dir < 0;
            Color col = m.arrabbiato ? Color{ 255, 140, 140, 255 } : WHITE;
            if (m.tFermo > 0 && ((int)(m.tFermo * 10)) % 2) col = Fade(col, 0.5f);
            if (DisegnaGrafica(Elem("nemici", m.tipo), { m.x, m.y - 40 }, 80, "corsa|fermo", tempo, flip)) continue;
            arcade::Sprite(tNem[m.tipo][((int)(tempo * (m.arrabbiato ? 14 : 8)) + (int)i) % 2], m.x, m.y - 44, 0.72f, 0, col, flip);
        }
        for (auto& s : sassi) arcade::Sprite(tSasso, s.x, s.y, 0.8f, s.x * 2);
        // la lontra
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : tSoffia > 0.12f ? "attacco" : !aTerra ? "salto" : std::fabs(evx) > 1 ? "corsa" : "fermo";
        if (!EroeProprio({ ex, ey - 46 }, 96, an, vista < 0)) {
            int a = InMorte() ? 5 : InFesta() ? 6 : tSoffia > 0.12f ? 4 : !aTerra ? 3 : std::fabs(evx) > 1 ? 1 + ((int)(tPasso * 9)) % 2 : 0;
            float sc = 112 / 236.0f;
            float rot = InMorte() ? std::sin(tempo * 20) * 25 : 0;
            arcade::Sprite(tLontra[a], ex, ey - 118 * sc, sc, rot, WHITE, vista < 0);
        }
        // bolle (davanti)
        float tenuta = NumDi(Liv(), "tenuta", 7);
        for (auto& b : bolle) {
            float r = RB * (b.stato == 0 ? std::min(1.0f, 0.4f + b.t * 4) : 1.0f) * (1 + 0.04f * std::sin(b.t * 7));
            Color bordo = Hex(0xbfe8ff);
            if (b.stato == 2) {
                float k = b.t / tenuta;
                bordo = k < 0.5f ? Hex(0x9ae86a) : k < 0.8f ? Hex(0xffd23a) : Hex(0xff5a4a);
                if (DisegnaGrafica(Elem("nemici", b.tipo), b.p, 60, "colpito|fermo", tempo, false)) {}
                else arcade::Sprite(tNem[b.tipo][0], b.p.x, b.p.y + 4, 0.55f, std::sin(b.t * 5) * 12, b.arrabbiato ? Color{ 255, 150, 150, 255 } : WHITE);
            }
            DrawCircleV(b.p, r, Fade(bordo, 0.22f));
            DrawRing(b.p, r - 4, r, 0, 360, 36, Fade(bordo, 0.85f));
            DrawEllipse((int)(b.p.x - r * 0.38f), (int)(b.p.y - r * 0.42f), r * 0.26f, r * 0.15f, Fade(WHITE, 0.8f));
            DrawCircleV({ b.p.x + r * 0.4f, b.p.y + r * 0.35f }, r * 0.08f, Fade(WHITE, 0.6f));
        }
        if (spugnone) arcade::Sprite(tSpugna, pSpugna.x, pSpugna.y, 0.7f + 0.04f * std::sin(tempo * 8), std::sin(tempo * 3) * 8);
    }
    void Aggiorna(float dt, const Pad& p) override { if (!InGioco()) tPasso += dt; Sala::Aggiorna(dt, p); }
    void HudExtra() override {
        int n = (int)nemici.size(); for (auto& b : bolle) if (b.stato == 2) n++;
        Scritta("NEMICI " + std::to_string(n), 520, 46, 30, fretta ? Hex(0xff6a4a) : Hex(0x9ae86a), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tLontra[0], x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaSchiuma() { return std::unique_ptr<GiocoArcade>(new Schiuma()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaSchiuma() { return sala::CreaSchiuma(); }
}  // namespace arcade
