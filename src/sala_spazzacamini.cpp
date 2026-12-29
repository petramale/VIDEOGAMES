// DUE SPAZZACAMINI - i piani della vecchia fabbrica, colpi da sotto e calci (genere dei piani da rovesciare, 1983).
// Gioco originale di Mario Petramale - Elvantis.
//
// Tizzo e Cenere, due spazzacamini, puliscono i comignoli di una vecchia fabbrica. Dai tubi in alto escono i
// topi di fuliggine, i granchi di carbone e i mosconi: si colpisce il piano da sotto con un salto per
// rovesciarli, poi si spingono giu' con un calcio prima che si rialzino (piu' arrabbiati e piu' veloci).
// Il soffietto in mezzo, colpito da sotto, rovescia tutti quelli che toccano un pavimento. Le fiammelle non si
// rovesciano: si evitano. Si esce dal bordo dello schermo e si rientra dall'altro.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Seg { float x1, x2, y; };
struct Nemico {
    int tipo = 0; float x = 0, y = 0, vy = 0; int dir = 1;
    bool aTerra = false; float rov = 0;          // rov > 0: rovesciato
    int rabbia = 0, colpi = 0; float salto = 0;  // il moscone saltella
    bool via = false, calciato = false; float vx = 0, giro = 0;
    float nasce = 0;
};
struct Botta { int seg; float x, t; };
struct Moneta { float x, y, vy = 0; int dir; bool via = false; };
struct Fiamma { float x, y0, dir, t = 0; bool via = false; };

const char* NOMI_N[3] = { "Topo di fuliggine", "Granchio di carbone", "Moscone" };
const char* COL_N[3] = { "#6a6a7a", "#d8603a", "#5ab05a" };

class Spazzacamini : public Sala {
public:
    const char* Nome() const override { return "spazzacamini"; }
    std::string Titolo() const override { return "Due Spazzacamini"; }
    std::string NomeEroe() const override { return "Tizzo e Cenere"; }
    const char* Missione() const override { return "Rovescia i nemici da sotto e spingili giu' dai piani!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: corri. Spazio / A / clic: salta",
                 "Salta sotto un piano: il colpo rovescia chi ci cammina sopra. Poi toccalo per spingerlo giu'",
                 "Se un nemico rovesciato si rialza, torna piu' arrabbiato. Il granchio va colpito due volte",
                 "Il soffietto in mezzo (colpito da sotto) rovescia tutti. Le fiammelle si evitano" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#3a3a4a" }, { "sciarpa", "#3a7ad8" }, { "sciarpa2", "#e8443a" }, { "velocitaEroe", 330 }, { "salto", 1000 },
                 { "puntiCalcio", 800 }, { "puntiMoneta", 800 }, { "rovescio", 6 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore della giacca"), Cn("sciarpa", "Sciarpa di Tizzo (1o giocatore)"), Cn("sciarpa2", "Sciarpa di Cenere (2o giocatore)"),
                             N("velocitaEroe", "Velocita' (pixel al secondo)", 150, 600, 5), N("salto", "Forza del salto", 700, 1400, 10),
                             N("puntiCalcio", "Punti per un nemico spinto giu' (poi raddoppiano)", 0, 5000, 10), N("puntiMoneta", "Punti di una moneta", 0, 5000, 10),
                             N("rovescio", "Secondi prima che un nemico si rialzi", 1, 20, 0.5, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Il Primo Comignolo", "La Caldaia", "I Topi in Fila", "Il Forno Grande", "La Notte dei Mosconi",
                                 "Il Camino Rovente", "La Ciminiera Alta", "Il Carbone Arrabbiato", "Il Fumo Nero", "Il Grande Spazzacamino" };
        const char* mattoni[10] = { "#a8584a", "#9a4a3a", "#8a5a4a", "#b0603a", "#6a5a6a", "#b04a3a", "#7a6a5a", "#5a4a4a", "#4a4a5a", "#c8683a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "topi", 3 + k / 3 }, { "granchi", k < 1 ? 0 : 1 + k / 3 }, { "mosconi", k < 3 ? 0 : 1 + (k - 3) / 3 },
                          { "fiammelle", k < 2 ? 0 : 1 + k / 4 }, { "soffietti", 3 }, { "arrivi", std::max(1.5, 3.2 - 0.15 * k) }, { "velNemici", 110 + 8 * k },
                          { "mattoni", mattoni[k] }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("topi", "Quanti del 1o nemico", 0, 20, 1), N("granchi", "Quanti del 2o nemico", 0, 20, 1), N("mosconi", "Quanti del 3o nemico", 0, 20, 1),
                             N("fiammelle", "Fiammelle", 0, 10, 1), N("soffietti", "Colpi del soffietto", 0, 9, 1), N("arrivi", "Secondi fra un nemico e l'altro", 0.3, 10, 0.1, "%.1f"),
                             N("velNemici", "Velocita' dei nemici", 40, 400, 5), Cn("mattoni", "Colore dei mattoni") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true,
                                   "I nemici che escono dai comignoli (i primi tre sono quelli contati nei livelli). Forma: topo, granchio, moscone. "
                                   "Colpi = quante volte va colpito da sotto prima di rovesciarsi; il moscone saltella e si rovescia solo se e' giu'.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), Sc("forma", "Forma", { "Topo", "Granchio", "Moscone" }),
                                                 N("colpi", "Colpi per rovesciarlo", 1, 3, 1), N("velocita", "Velocita' (%)", 30, 250, 5) }),
                                   1, 6, "Nemico"));
        json s = json::array();
        for (int k = 0; k < 3; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "forma", k }, { "colpi", k == 1 ? 2 : 1 }, { "velocita", k == 2 ? 90 : 100 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "sp_salto", "Salto" }, { "sp_botta", "Colpo da sotto" }, { "sp_rovescio", "Nemico rovesciato" }, { "sp_calcio", "Calcio" },
                 { "sp_moneta", "Moneta" }, { "sp_soffietto", "Soffietto" }, { "sp_rialza", "Il nemico si rialza" }, { "sp_esce", "Esce dal comignolo" } };
    }
    void CreaSuoni() override {
        CreaSuono("sp_salto", 0.22f, [](float t) { return 0.2f * Onda(0, (260 + 1000 * t) * t) * Inviluppo(t, 0, 0.22f, 1.4f); });
        CreaSuono("sp_botta", 0.18f, [](float t) { return 0.3f * Onda(1, (180 - 80 * t) * t) * Inviluppo(t, 0, 0.18f, 2) + 0.15f * Rumore() * Inviluppo(t, 0, 0.06f, 3); });
        CreaSuono("sp_rovescio", 0.3f, [](float t) { return 0.24f * Onda(3, (900 - 600 * t) * t) * Inviluppo(t, 0, 0.3f, 1.3f); });
        CreaSuono("sp_calcio", 0.45f, [](float t) { static const float m[] = { 523, 784, 1047, 1568 }; int n = std::min(3, (int)(t * 10)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.45f, 1.2f); });
        CreaSuono("sp_moneta", 0.35f, [](float t) { return 0.2f * Onda(0, (t < 0.08f ? 988 : 1319) * t) * Inviluppo(t, 0, 0.35f, 1.3f); });
        CreaSuono("sp_soffietto", 0.7f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.15f; return 0.4f * y * Inviluppo(t, 0, 0.7f, 1.6f) + 0.25f * Onda(0, (70 - 30 * t) * t) * Inviluppo(t, 0, 0.5f, 1.5f); });
        CreaSuono("sp_rialza", 0.3f, [](float t) { return 0.2f * Onda(1, (300 + 500 * t) * t) * Inviluppo(t, 0, 0.3f, 1.3f); });
        CreaSuono("sp_esce", 0.3f, [](float t) { return 0.2f * Onda(3, (200 + 200 * std::sin(t * 30)) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Spazzacamini - Tema", 144, 8, "C5:1 D5:1 E5:1 G5:1 E5:1 D5:1 C5:2 F5:1 E5:1 D5:1 F5:1 E5:2 C5:2 A4:1 C5:1 E5:1 A5:1 G5:1 F5:1 D5:1 B4:1 C5:4",
                    "C4:1 E4:1 G4:1 E4:1 D4:1 F4:1 G4:1 B3:1", "C2:1 C3:1 G1:1 G2:1 D2:1 D3:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Spazzacamini - I comignoli", 158, 8, "G5:1 G5:1 E5:1 C5:1 D5:1 E5:1 F5:2 A5:1 A5:1 F5:1 D5:1 E5:1 F5:1 G5:2 E5:1 G5:1 C6:1 G5:1 F5:1 D5:1 B4:1 D5:1 C5:4",
                    "C4:1 G4:1 E4:1 G4:1 F4:1 A4:1 G4:1 B4:1", "C2:1 G2:1 C2:1 G2:1 F2:1 C3:1 G2:1 D3:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Spazzacamini - Il fumo", 124, 8, "E5:2 D5:1 C5:1 B4:2 A4:2 C5:1 E5:1 A5:2 G#5:2 E5:2 F5:1 E5:1 D5:1 C5:1 B4:1 G#4:1 A4:4",
                    "A3:2 E4:2 F3:2 C4:2 A3:2 E4:2 E3:2 B3:2", "A1:1 E2:1 F1:1 C2:1 A1:1 E2:1 E1:1 B1:1", "K.h.S.h.K.h.S.hh"),
            Componi("Spazzacamini - Fuoco!", 172, 8, "A5:1 C6:1 E6:1 C6:1 B5:1 G5:1 E5:1 G5:1 A5:1 C6:1 E6:1 A6:1 G#6:2 E6:2 F6:1 E6:1 D6:1 C6:1 B5:1 G#5:1 A5:4",
                    "A4:1 C5:1 E5:1 C5:1 E4:1 G#4:1 B4:1 G#4:1", "A2:1 A3:1 A2:1 A3:1 E2:1 E3:1 E2:1 E3:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Seg> seg;
    std::vector<Nemico> nemici;
    std::vector<Botta> botte;
    std::vector<Moneta> monete;
    std::vector<Fiamma> fiamme;
    std::vector<int> coda;                       // nemici ancora da far uscire (tipo)
    int fiammeDaFare = 0, soffietti = 3, catena = 0;
    float tArrivo = 1, tFiamma = 8, tSoff = 0, tCatena = 0;
    float ex = 960, ey = 1030, vx = 0, vy = 0; bool aTerra = true; int vista = 1; float padX = 0;
    int segE = 0;
    static constexpr float W_ = 1920, YT = 1030, AE = 118;
    const float XSOF = 960, YSOF = 840;          // soffietto (centro)
    Texture2D tCorsa[8]{}, tFermo{}, tSaltoT{}, tColpito{}, tFesta{}, tNem[3][3][2]{}, tNemRov[3]{}, tMoneta{}, tFiammaT{}, tSoffT{}, tTuboT{};
    std::string firma;

    // ---------------- grafica ----------------
    Persona Spazza() const {
        Persona p;
        p.cappello = "cilindro"; p.coloreCappello = "#2a2a32"; p.oggetto = "scopino"; p.fuliggine = true;
        p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0x3a3a4a))); p.pantaloni = "#2a2a36"; p.scarpe = "#1a1a1a";
        p.sciarpa = giocatore % 2 ? Esa(ColoreDi(Gen(), "sciarpa2", Hex(0xe8443a))) : Esa(ColoreDi(Gen(), "sciarpa", Hex(0x3a7ad8)));
        if (giocatore % 2) { p.stileCapelli = 2; p.capelli = "#2a1a10"; p.ciglia = true; p.occhi = "#5a3a1a"; }
        else { p.stileCapelli = 3; p.capelli = "#c08030"; p.occhi = "#3a7ad8"; }
        return p;
    }
    static void DipingiNemico(K& c, int forma, const std::string& col, int rabbia, int fo, bool rov) {
        std::string cc = rabbia == 0 ? col : rabbia == 1 ? sh(col, 0.25f) : "#e83a3a";
        if (rov) { c.translate(64, 64); c.rotate(PI_F); c.translate(-64, -64); }
        Ovale(c, 64, 120, 36, 6, "rgba(0,0,0,0.25)", 0, false);
        float z = fo ? 6.0f : -6.0f;
        if (forma == 0) {   // topo di fuliggine
            Curva(c, 24, 92, 0, 70, 10, 50, 5, sh(cc, -0.3f));
            Ovale(c, 60, 90, 36, 26, cc);
            Ovale(c, 96, 80, 22, 18, cc);
            Tondo(c, 86, 58, 12, cc); Tondo(c, 86, 58, 6, "#e8a0b0", false);
            Tondo(c, 116, 84, 5, "#1a1a1a");
            Occhi(c, 100, 74, 0, 6, 0.5f, 0, rabbia ? "#e8342a" : "#1a1a1a");
            Ovale(c, 44 + z, 114, 10, 6, sh(cc, -0.3f)); Ovale(c, 76 - z, 114, 10, 6, sh(cc, -0.3f));
            for (int i = 0; i < 3; i++) Tondo(c, 46.0f + i * 14, 82.0f + (i % 2) * 8, 4, "#2a2a2a", false);   // fuliggine
        } else if (forma == 1) {   // granchio di carbone
            for (int s : { -1, 1 }) {
                for (int i = 0; i < 3; i++) Arto(c, 64 + s * 26, 94 + i * 6, 64 + s * (48 + i * 4), 118 + (fo ? 3 : -3) * s, 5, sh(cc, -0.3f));
                Arto(c, 64 + s * 30, 80, 64 + s * 50, 56, 8, cc); Tondo(c, 64 + s * 52, 50, 12, cc);
                Poli(c, { 64 + s * 52.0f, 48, 64 + s * 66.0f, 36, 64 + s * 60.0f, 52 }, "#1a1a1a", false);
            }
            Ovale(c, 64, 90, 38, 24, "#2a2a30");
            Ovale(c, 64, 84, 30, 14, cc, 0, false);
            Tondo(c, 52, 70, 7, "#ffffff"); Tondo(c, 76, 70, 7, "#ffffff");
            Tondo(c, 52, 71, 3.5f, rabbia ? "#e8342a" : "#1a1a1a", false); Tondo(c, 76, 71, 3.5f, rabbia ? "#e8342a" : "#1a1a1a", false);
        } else {   // moscone
            float a = fo ? -20.0f : 10.0f;
            Ovale(c, 44, 50 + a * 0.3f, 22, 12, "rgba(220,240,255,0.8)", -0.6f); Ovale(c, 84, 50 + a * 0.3f, 22, 12, "rgba(220,240,255,0.8)", 0.6f);
            Ovale(c, 64, 84, 32, 28, cc);
            for (int i = 0; i < 3; i++) Rett(c, 38, 72.0f + i * 10, 52, 4, 2, sh(cc, -0.35f), false);
            Tondo(c, 64, 60, 18, "#2a2a30");
            Tondo(c, 54, 56, 9, "#c83a3a"); Tondo(c, 74, 56, 9, "#c83a3a");
            Lucido(c, 52, 52, 4, 3);
            Arto(c, 50, 104, 42 + z, 118, 4, OL); Arto(c, 78, 104, 86 - z, 118, 4, OL);
        }
        Lucido(c, 50, 74, 8, 5, -0.5f, 0.35f);
    }
    void PreparaGrafica() override {
        std::string f = Esa(ColoreDi(Gen(), "maglia", Hex(0x3a3a4a))) + Esa(ColoreDi(Gen(), "sciarpa", Hex(0x3a7ad8))) + Esa(ColoreDi(Gen(), "sciarpa2", Hex(0xe8443a))) + std::to_string(giocatore % 2);
        for (int k = 0; k < 3; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x6a6a7a))) + std::to_string(IntDi(Elem("nemici", k), "forma", k));
        if (f == firma && tTuboT.id) return;
        firma = f;
        Persona p = Spazza();
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
        Libera(tSaltoT); tSaltoT = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 2, 0.5f); });
        Libera(tColpito); tColpito = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 4, 0.5f); });
        for (int k = 0; k < 3; k++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x6a6a7a)));
            int fo = std::max(0, std::min(2, IntDi(Elem("nemici", k), "forma", k)));
            for (int r = 0; r < 3; r++) for (int i = 0; i < 2; i++) { Libera(tNem[k][r][i]); tNem[k][r][i] = Dipinto(128, 128, [&](K& c) { DipingiNemico(c, fo, col, r, i, false); }); }
            Libera(tNemRov[k]); tNemRov[k] = Dipinto(128, 128, [&](K& c) { DipingiNemico(c, fo, col, 0, 0, true); });
        }
        Libera(tMoneta); tMoneta = Dipinto(96, 96, [&](K& c) {
            c.beginPath(); c.arc(48, 48, 36, 0, TAU); c.closePath(); c.fillStyle(rg(36, 34, 4, 44, { "#fff6b0", "#ffd23a", "#c8901a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            Rett(c, 42, 28, 12, 40, 4, "#c8901a", false); Lucido(c, 36, 32, 8, 5);
        });
        Libera(tFiammaT); tFiammaT = Dipinto(128, 128, [&](K& c) {
            Alone(c, 64, 64, 62, "#ff7a1a", 0.6f);
            c.beginPath(); c.moveTo(64, 8); c.quadraticCurveTo(110, 60, 96, 92); c.quadraticCurveTo(84, 118, 64, 118); c.quadraticCurveTo(42, 118, 32, 92); c.quadraticCurveTo(22, 60, 64, 8); c.closePath();
            c.fillStyle(rg(64, 90, 4, 56, { "#ffffff", "#ffe060", "#ff6a1a", "#c8201a" })); c.fill();
            Occhi(c, 64, 84, 14, 6, 0, 0, "#3a0a0a"); Sopracciglia(c, 64, 74, 14, 10, -0.5f, "#3a0a0a");
        });
        Libera(tSoffT); tSoffT = Dipinto(192, 128, [&](K& c) {
            Rett(c, 20, 30, 152, 70, 14, "#8a5a32");
            for (int i = 0; i < 5; i++) Linea(c, 40.0f + i * 28, 34, 40.0f + i * 28, 96, 6, "#5a3a1a");
            Rett(c, 6, 50, 24, 30, 6, "#b0b0c0"); Rett(c, 162, 50, 24, 30, 6, "#b0b0c0");
            Lucido(c, 60, 46, 30, 6, 0, 0.35f);
        });
        Libera(tTuboT); tTuboT = Dipinto(192, 192, [&](K& c) {
            Rett(c, 40, 30, 112, 160, 8, "#4a5a4a");
            Rett(c, 24, 14, 144, 40, 10, "#5a6a5a");
            Rett(c, 40, 22, 112, 22, 8, "#1a1a1a", false);
            Lucido(c, 60, 80, 10, 40, 0, 0.3f);
        });
    }

    // ---------------- livello ----------------
    int NumTipi() const { return cfg.contains("nemici") && cfg["nemici"].is_array() && !cfg["nemici"].empty() ? (int)cfg["nemici"].size() : 1; }
    void IniziaLivello() override {
        seg = { { 0, W_, YT },                                   // 0 pavimento
                { 0, 700, 805 }, { 1220, W_, 805 },              // 1, 2
                { 450, 1470, 580 },                              // 3
                { 0, 200, 580 }, { 1720, W_, 580 },              // 4, 5
                { 0, 760, 355 }, { 1160, W_, 355 } };            // 6, 7
        coda.clear();
        const char* chiavi[3] = { "topi", "granchi", "mosconi" };
        int nt = NumTipi();
        for (int k = 0; k < 3; k++) for (int i = 0; i < std::max(0, std::min(20, IntDi(Liv(), chiavi[k], k == 0 ? 3 : 0))); i++) coda.push_back(std::min(k, nt - 1));
        // l'ordine si mescola, sempre uguale per questo livello
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 47);
        for (int i = (int)coda.size() - 1; i > 0; i--) std::swap(coda[i], coda[r.I(0, i)]);
        fiammeDaFare = std::max(0, std::min(10, IntDi(Liv(), "fiammelle", 0)));
        soffietti = std::max(0, std::min(9, IntDi(Liv(), "soffietti", 3)));
        nemici.clear();
        Rinasci();
    }
    void Rinasci() override {
        ex = 960; ey = YT; vx = vy = 0; aTerra = true; vista = 1; segE = 0;
        botte.clear(); monete.clear(); fiamme.clear();
        // i nemici in campo tornano nei comignoli
        for (auto& n : nemici) if (!n.via) coda.insert(coda.begin(), n.tipo);
        nemici.clear();
        tArrivo = 1.2f; tFiamma = 10; catena = 0;
    }

    // ---------------- fisica ----------------
    // il pavimento sotto (o al livello di) un punto: indice del segmento (-1 = niente)
    int SegSotto(float x, float yPrima, float yDopo) const {
        int best = -1; float by = 1e9f;
        for (int i = 0; i < (int)seg.size(); i++) {
            const Seg& s = seg[i];
            if (x < s.x1 || x > s.x2) continue;
            if (yPrima <= s.y + 1 && yDopo >= s.y && s.y < by) { by = s.y; best = i; }
        }
        return best;
    }
    float Avvolgi(float x) const { return x < 0 ? x + W_ : x >= W_ ? x - W_ : x; }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 330);
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        tSoff = std::max(0.0f, tSoff - dt);
        // ---- eroe ----
        if (dir) vista = dir;
        float acc = aTerra ? 2400.0f : 1200.0f;
        float voluta = dir * ve;
        if (vx < voluta) vx = std::min(voluta, vx + acc * dt); else if (vx > voluta) vx = std::max(voluta, vx - acc * dt);
        ex = Avvolgi(ex + vx * dt);
        if (aTerra) {
            const Seg& s = seg[segE];
            if (ex < s.x1 || ex > s.x2) {
                if (!(s.x1 <= 0 && ex < 30) && !(s.x2 >= W_ && ex > W_ - 30)) aTerra = false;
            }
            if (aTerra && p.fuocoP) { vy = -NumDi(Gen(), "salto", 1000); aTerra = false; Suona("sp_salto"); }
        }
        if (!aTerra) {
            float prima = ey;
            vy += 2000 * dt; ey += vy * dt;
            if (vy < 0) {   // la testa contro un piano: botta!
                float testa = ey - AE * 0.92f, testaPrima = prima - AE * 0.92f;
                for (int i = 1; i < (int)seg.size(); i++) {
                    const Seg& s = seg[i];
                    float fondo = s.y + 26;
                    if (ex >= s.x1 && ex <= s.x2 && testaPrima >= fondo && testa < fondo) { ey = fondo + AE * 0.92f; vy = 60; Botta_(i, ex); break; }
                }
                if (vy < 0 && std::fabs(ex - XSOF) < 90 && testaPrima >= YSOF + 40 && testa < YSOF + 40) { ey = YSOF + 40 + AE * 0.92f; vy = 60; Soffietto(); }
            } else {
                int k = SegSotto(ex, prima, ey);
                if (k >= 0) { ey = seg[k].y; vy = 0; aTerra = true; segE = k; }
            }
        }
        Vector2 pe = { ex, ey - AE * 0.5f };
        // ---- botte ----
        for (auto& b : botte) b.t -= dt;
        botte.erase(std::remove_if(botte.begin(), botte.end(), [](const Botta& b) { return b.t <= 0; }), botte.end());
        // ---- nemici escono ----
        tArrivo -= dt;
        if (tArrivo <= 0 && !coda.empty() && nemici.size() < 6) {
            tArrivo = NumDi(Liv(), "arrivi", 3) * (0.8f + caso.F() * 0.4f) / (0.85f + 0.3f * regista.sfida);
            Nemico n; n.tipo = coda.front(); coda.erase(coda.begin());
            bool sx = caso.P(0.5f); n.x = sx ? 150 : W_ - 150; n.y = seg[6].y - 80; n.dir = sx ? 1 : -1; n.nasce = 0.6f;
            nemici.push_back(n); Suona("sp_esce");
        }
        int restanti = (int)coda.size();
        for (auto& n : nemici) if (!n.via && !n.calciato) restanti++;
        float vn = NumDi(Liv(), "velNemici", 120) * vel;
        int vivi = 0;
        for (auto& n : nemici) {
            if (n.via) continue;
            if (n.calciato) { n.vy += 1600 * dt; n.y += n.vy * dt; n.x += n.vx * dt; n.giro += dt * 720; if (n.y > 1200) n.via = true; continue; }
            vivi++;
            if (n.nasce > 0) { n.nasce -= dt; continue; }
            int forma = std::max(0, std::min(2, IntDi(Elem("nemici", n.tipo), "forma", n.tipo)));
            float v = vn * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f * (1 + 0.35f * n.rabbia) * (restanti <= 1 ? 1.4f : 1.0f);
            if (n.rov > 0) {
                n.rov -= dt;
                if (n.rov <= 0) { n.rabbia = std::min(2, n.rabbia + 1); n.colpi = 0; Suona("sp_rialza"); }
            } else n.x = Avvolgi(n.x + n.dir * v * dt);
            // gravita' (e saltelli del moscone)
            float prima = n.y;
            if (forma == 2 && n.aTerra && n.rov <= 0) { n.salto -= dt; if (n.salto <= 0) { n.vy = -520; n.aTerra = false; n.salto = 0.25f; } }
            if (n.aTerra) {
                int k = SegSotto(n.x, n.y - 2, n.y + 2);
                if (k < 0) n.aTerra = false;
            }
            if (!n.aTerra) {
                n.vy += 1800 * dt; n.y += n.vy * dt;
                if (n.vy > 0) { int k = SegSotto(n.x, prima, n.y); if (k >= 0) { n.y = seg[k].y; n.vy = 0; n.aTerra = true; } }
            }
            // in fondo: rientra nel comignolo in basso e riesce in alto
            if (n.aTerra && std::fabs(n.y - YT) < 2 && ((n.dir < 0 && n.x < 80) || (n.dir > 0 && n.x > W_ - 80)) && n.rov <= 0) {
                n.x = n.dir < 0 ? 150 : W_ - 150; n.y = seg[6].y - 80; n.dir = -n.dir; n.aTerra = false; n.vy = 0; n.nasce = 0.4f;
            }
            // contro l'eroe
            Vector2 q = { n.x, n.y - 34 };
            if (std::fabs(q.x - pe.x) < 52 && std::fabs(q.y - pe.y) < 60) {
                if (n.rov > 0) {
                    n.calciato = true; n.vx = (n.x > ex ? 1 : -1) * 420.0f; n.vy = -500;
                    int pt = IntDi(Gen(), "puntiCalcio", 800) << std::min(3, catena++); tCatena = 3;
                    Punti(pt, q, Hex(0xffe066), 42); Suona("sp_calcio"); regista.Bersaglio();
                    part.Esplosione(q, Hex(0xffffff), 16, 260, 6, 0.5f);
                    Moneta m; m.dir = caso.P(0.5f) ? 1 : -1; m.x = m.dir > 0 ? 150 : W_ - 150; m.y = seg[6].y - 60; monete.push_back(m);
                } else { part.Esplosione(pe, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
            }
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
        tCatena -= dt; if (tCatena <= 0) catena = 0;
        // ---- monete ----
        for (auto& m : monete) {
            float prima = m.y;
            m.x = Avvolgi(m.x + m.dir * 200 * dt);
            int k = SegSotto(m.x, m.y - 2, m.y + 2);
            if (k < 0) { m.vy += 1600 * dt; m.y += m.vy * dt; int k2 = SegSotto(m.x, prima, m.y); if (k2 >= 0 && m.vy > 0) { m.y = seg[k2].y; m.vy = 0; } }
            if (std::fabs(m.y - YT) < 2 && ((m.dir < 0 && m.x < 80) || (m.dir > 0 && m.x > W_ - 80))) m.via = true;
            if (std::fabs(m.x - pe.x) < 50 && std::fabs(m.y - 30 - pe.y) < 60) { m.via = true; Punti(IntDi(Gen(), "puntiMoneta", 800), { m.x, m.y - 60 }, Hex(0xffe066), 36); Suona("sp_moneta"); }
        }
        monete.erase(std::remove_if(monete.begin(), monete.end(), [](const Moneta& m) { return m.via; }), monete.end());
        // ---- fiammelle ----
        tFiamma -= dt;
        if (tFiamma <= 0 && fiammeDaFare > 0) {
            tFiamma = 9 + caso.F() * 6;
            fiammeDaFare--;
            Fiamma f; f.dir = caso.P(0.5f) ? 1 : -1; f.x = f.dir > 0 ? -40 : W_ + 40;
            static const float alt[4] = { 980, 755, 530, 305 };
            f.y0 = alt[caso.I(0, 3)];
            if (caso.P(0.5f)) { float bd = 1e9f; for (float a : alt) if (std::fabs(a - pe.y) < bd) { bd = std::fabs(a - pe.y); f.y0 = a; } }
            fiamme.push_back(f);
        }
        for (auto& f : fiamme) {
            f.t += dt; f.x += f.dir * 170 * vel * dt;
            if (f.x < -80 || f.x > W_ + 80) f.via = true;
            float fy = f.y0 + std::sin(f.t * 4) * 34;
            if (std::fabs(f.x - pe.x) < 40 && std::fabs(fy - pe.y) < 52) { part.Esplosione(pe, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        fiamme.erase(std::remove_if(fiamme.begin(), fiamme.end(), [](const Fiamma& f) { return f.via; }), fiamme.end());
        regista.Osserva(dt, pe.x / 1920, pe.y / 1080, p.fuoco);
        if (coda.empty() && vivi == 0) Completa();
    }
    void Botta_(int i, float x) {
        botte.push_back({ i, x, 0.25f });
        Suona("sp_botta");
        const Seg& s = seg[i];
        for (auto& n : nemici) {
            if (n.via || n.calciato || n.nasce > 0) continue;
            if (std::fabs(n.y - s.y) > 4 || std::fabs(n.x - x) > 80) continue;
            Colpisci(n, x);
        }
        for (auto& m : monete) if (std::fabs(m.y - s.y) < 4 && std::fabs(m.x - x) < 70) { m.via = true; Punti(IntDi(Gen(), "puntiMoneta", 800), { m.x, m.y - 60 }, Hex(0xffe066), 36); Suona("sp_moneta"); }
        for (auto& f : fiamme) { float fy = f.y0 + std::sin(f.t * 4) * 34; if (std::fabs(fy - s.y) < 60 && std::fabs(f.x - x) < 80) { f.via = true; Punti(200, { f.x, fy }, Hex(0xffb04a), 32); } }
    }
    void Colpisci(Nemico& n, float x) {
        if (n.rov > 0) { n.rov = 0; Suona("sp_rialza"); return; }   // colpito di nuovo: si rimette in piedi
        int colpi = std::max(1, std::min(3, IntDi(Elem("nemici", n.tipo), "colpi", 1)));
        n.colpi++;
        if (n.colpi < colpi) { n.rabbia = std::min(2, n.rabbia + 1); n.vy = -300; n.aTerra = false; Suona("sp_rialza"); return; }
        n.rov = NumDi(Gen(), "rovescio", 6) * (1.0f - 0.2f * n.rabbia); n.vy = -360; n.aTerra = false; n.dir = n.x > x ? 1 : -1;
        Suona("sp_rovescio"); Punti(10, { n.x, n.y - 80 }, Hex(0xffffff), 26);
    }
    void Soffietto() {
        if (soffietti <= 0) return;
        soffietti--; tSoff = 0.5f; Scuoti(0.6f); Suona("sp_soffietto");
        for (auto& n : nemici) if (!n.via && !n.calciato && n.nasce <= 0 && n.aTerra) Colpisci(n, n.x - n.dir);
        for (auto& f : fiamme) f.via = true;
    }
    void StatoExtra(json& j) const override {
        std::vector<int> c;
        for (auto& n : nemici) if (!n.via && !n.calciato) c.push_back(n.tipo);   // quelli in campo ripartono dai comignoli
        c.insert(c.end(), coda.begin(), coda.end());
        j["soffietti"] = soffietti; j["coda"] = c; j["fiammeDaFare"] = fiammeDaFare;
    }
    void RipristinaExtra(const json& j) override {
        soffietti = j.value("soffietti", soffietti); fiammeDaFare = j.value("fiammeDaFare", fiammeDaFare);
        if (j.contains("coda") && j["coda"].is_array()) { coda.clear(); for (auto& v : j["coda"]) coda.push_back(v.get<int>()); }
    }

    // ---------------- pilota ----------------
    int SegDi(float x, float y) const { for (int i = 0; i < (int)seg.size(); i++) if (std::fabs(seg[i].y - y) < 6 && x >= seg[i].x1 - 2 && x <= seg[i].x2 + 2) return i; return -1; }
    // il segmento subito sotto il segmento s alla x (dove si sta per colpirlo da sotto)
    int SegSottoA(int s, float x) const {
        int best = -1; float by = -1;
        for (int i = 0; i < (int)seg.size(); i++) if (seg[i].y > seg[s].y + 10 && x >= seg[i].x1 && x <= seg[i].x2 && (best < 0 || seg[i].y < by)) { by = seg[i].y; best = i; }
        return best;
    }
    // un passo verso il segmento b: dove andare e se saltare
    Pad Verso(int b, float xMeta) {
        Pad p;
        if (segE == b) { if (std::fabs(xMeta - ex) > 12) p.x = xMeta > ex ? 1.0f : -1.0f; return p; }
        const Seg& a = seg[segE]; const Seg& t = seg[b];
        if (t.y > a.y) {   // scendere: cammina fuori dal bordo verso la meta
            float xs = xMeta < a.x1 ? a.x1 - 40 : xMeta > a.x2 ? a.x2 + 40 : (std::fabs(a.x1 - ex) < std::fabs(a.x2 - ex) ? a.x1 - 40 : a.x2 + 40);
            if (a.x1 <= 0 && xs < 0) xs = a.x2 + 40;
            if (a.x2 >= W_ && xs > W_) xs = a.x1 - 40;
            p.x = xs > ex ? 1.0f : -1.0f; return p;
        }
        // salire: trova un segmento un piano sopra, salta dal suo bordo
        int meglio = -1; float mx = 0, md = 1e9f; int verso = 0;
        for (int i = 0; i < (int)seg.size(); i++) {
            const Seg& s = seg[i];
            if (s.y >= a.y - 10 || s.y < a.y - 260) continue;
            for (int lato = 0; lato < 2; lato++) {
                float x = lato ? s.x2 + 55 : s.x1 - 55;
                if ((lato && s.x2 >= W_) || (!lato && s.x1 <= 0)) continue;
                if (x < a.x1 + 10 || x > a.x2 - 10) continue;
                float d = std::fabs(x - ex) + std::fabs(s.y - t.y) * 2 + std::fabs((lato ? s.x2 : s.x1) - xMeta) * 0.3f;
                if (d < md) { md = d; meglio = i; mx = x; verso = lato ? -1 : 1; }
            }
        }
        if (meglio < 0) { p.x = xMeta > ex ? 1.0f : -1.0f; return p; }
        if (std::fabs(mx - ex) > 10) { p.x = mx > ex ? 1.0f : -1.0f; return p; }
        // non saltare addosso a chi cammina lassu'
        const Seg& su = seg[meglio];
        float xl = verso < 0 ? su.x2 : su.x1;
        for (auto& n : nemici) if (!n.via && !n.calciato && n.rov <= 0 && std::fabs(n.y - su.y) < 60 && std::fabs(n.x - xl) < 260) return p;
        for (auto& n : nemici) if (!n.via && !n.calciato && n.rov <= 0 && !n.aTerra && std::fabs(n.x - ex) < 140 && n.y < ey) return p;
        p.x = (float)verso; p.fuoco = p.fuocoP = true; return p;
    }
    Pad Pilota() override {
        Pad p;
        if (!aTerra) { p.x = padX; return p; }
        // pericoli sulla stessa altezza
        for (auto& n : nemici) {
            if (n.via || n.calciato || n.rov > 0 || n.nasce > 0) continue;
            if (std::fabs(n.y - ey) < 8 && (ex - n.x) * n.dir > 0 && std::fabs(ex - n.x) < 140) { p.fuoco = p.fuocoP = true; p.x = (float)n.dir; return p; }
        }
        for (auto& f : fiamme) {
            float fy = f.y0 + std::sin(f.t * 4) * 34;
            if (std::fabs(fy - (ey - 60)) < 90 && (ex - f.x) * f.dir > 0 && std::fabs(ex - f.x) < 170) { p.fuoco = p.fuocoP = true; p.x = (float)f.dir; return p; }
        }
        // chi cade dall'alto proprio qui: spostati
        for (auto& n : nemici) {
            if (n.via || n.calciato || n.rov > 0 || n.aTerra || n.nasce > 0) continue;
            if (n.y < ey && n.y > ey - 300 && std::fabs(n.x - ex) < 90) { p.x = n.x > ex ? -1.0f : 1.0f; return p; }
        }
        // un nemico rovesciato: vai a calciarlo
        const Nemico* rov = nullptr; float bd = 1e9f;
        for (auto& n : nemici) if (!n.via && !n.calciato && n.rov > 0.4f && n.aTerra) { float d = std::fabs(n.x - ex) + std::fabs(n.y - ey) * 2; if (d < bd) { bd = d; rov = &n; } }
        if (rov) { int s = SegDi(rov->x, rov->y); if (s >= 0) { Pad q = Verso(s, rov->x); if (segE == s) q.x = rov->x > ex ? 1.0f : -1.0f; return q; } }
        // un nemico in piedi: vai sotto il suo piano e colpiscilo
        const Nemico* t = nullptr; bd = 1e9f;
        for (auto& n : nemici) {
            if (n.via || n.calciato || n.rov > 0 || n.nasce > 0 || !n.aTerra || n.y > YT - 10) continue;
            float d = std::fabs(n.x - ex) + std::fabs(n.y - ey);
            if (d < bd) { bd = d; t = &n; }
        }
        if (!t) {
            // tutti a terra in fondo o nessuno: il soffietto se ci sono nemici sul pavimento
            int giu = 0; for (auto& n : nemici) if (!n.via && !n.calciato && n.rov <= 0 && n.aTerra && n.nasce <= 0) giu++;
            if (giu > 0 && soffietti > 0) { if (segE == 0 && std::fabs(ex - XSOF) < 30) { p.fuoco = p.fuocoP = true; return p; } return Verso(0, XSOF); }
            return Verso(0, 960);
        }
        int s = SegDi(t->x, t->y);
        if (s < 0) return p;
        float xp = t->x + t->dir * 60;
        int sotto = SegSottoA(s, std::max(seg[s].x1 + 10, std::min(seg[s].x2 - 10, xp)));
        if (sotto < 0) return Verso(0, 960);
        if (segE != sotto) return Verso(sotto, xp);
        if (std::fabs(t->x - ex) < 60 && tBottaP <= 0) {
            for (auto& n : nemici) if (!n.via && n.rov > 0 && std::fabs(n.x - ex) < 120 && std::fabs(n.y - t->y) < 80) return p;   // non rimettere in piedi chi e' gia' rovesciato
            tBottaP = 0.7f; p.fuoco = p.fuocoP = true; return p;
        }
        if (std::fabs(xp - ex) > 12) p.x = xp > ex ? 1.0f : -1.0f;
        return p;
    }

    // ---------------- disegno ----------------
    int LuogoSala() const override { return amb::FONDERIA; }
    float VeloSala() const override { return 0.42f; }
    void Scena() override {
        PreparaGrafica();
        Color mat = ColoreDi(Liv(), "mattoni", Hex(0xa8584a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Hex(0x1a1a2a), Hex(0x2a2030));
            // muro di mattoni scuri
            for (int y = (int)HUD; y < 1080; y += 40)
                for (int x = (((y / 40) % 2) ? -40 : 0); x < 1920; x += 80)
                    DrawRectangleRec({ (float)x + 2, (float)y + 2, 76, 36 }, Color{ (unsigned char)(mat.r * 0.35f), (unsigned char)(mat.g * 0.35f), (unsigned char)(mat.b * 0.38f), 255 });
            // finestre della fabbrica col fuoco lontano
            for (int i = 0; i < 4; i++) {
                Rectangle w = { 260.0f + i * 420, 140, 140, 150 };
                DrawRectangleGradientV((int)w.x, (int)w.y, (int)w.width, (int)w.height, Hex(0xff8a3a, 120), Hex(0x5a1a1a, 120));
                DrawRectangleLinesEx(w, 6, Hex(0x2a2a2a));
                DrawLineEx({ w.x + 70, w.y }, { w.x + 70, w.y + 150 }, 5, Hex(0x2a2a2a));
            }
        }
        // comignoli
        arcade::Sprite(tTuboT, 120, seg[6].y - 96, 0.9f);
        arcade::Sprite(tTuboT, W_ - 120, seg[6].y - 96, 0.9f, 0, WHITE, true);
        arcade::Sprite(tTuboT, 40, YT - 70, 0.7f, 90);
        arcade::Sprite(tTuboT, W_ - 40, YT - 70, 0.7f, -90);
        // piani (con la botta che li solleva)
        for (int i = 0; i < (int)seg.size(); i++) {
            const Seg& s = seg[i];
            for (float x = s.x1; x < s.x2; x += 40) {
                float alza = 0;
                for (auto& b : botte) if (b.seg == i && std::fabs(x + 20 - b.x) < 80) alza = std::max(alza, std::sin(b.t / 0.25f * PI_F) * 22 * (1 - std::fabs(x + 20 - b.x) / 80));
                Rectangle r = { x + 1, s.y - alza, std::min(40.0f, s.x2 - x) - 2, i == 0 ? 50 : 26 };
                r.x -= 1; r.width += 2; materia::Lastra(materia::MATTONI, r, mat, { 0, 0 }, 0.5f, 0, 0.25f);
                materia::Lastra(materia::PIETRA, { r.x, r.y, r.width, 8 }, Mescola(mat, Hex(0xe0d0c0), 0.6f), { 0, 0 }, 0.5f, 0);
                DrawRectangleRec({ r.x, r.y, r.width, 2 }, Hex(0xffffff, 90)); DrawRectangleRec({ r.x, r.y + r.height - 3, r.width, 3 }, Hex(0x000000, 120));
            }
        }
        // soffietto
        if (soffietti > 0) {
            float sq = tSoff > 0 ? 0.75f : 1.0f;
            arcade::Sprite(tSoffT, XSOF, YSOF, 0.9f * sq);
            Scritta(std::to_string(soffietti), XSOF, YSOF, 28, Hex(0xffe066), 0);
        }
        // monete
        for (auto& m : monete) arcade::Sprite(tMoneta, m.x, m.y - 36, 0.7f, 0, WHITE, ((int)(tempo * 8)) % 2 == 0);
        // nemici
        for (size_t i = 0; i < nemici.size(); i++) {
            const Nemico& n = nemici[i];
            int k = std::min(2, n.tipo);
            float a = n.nasce > 0 ? 0.4f : 1.0f;
            Color t = { 255, 255, 255, (unsigned char)(255 * a) };
            const char* an = n.rov > 0 || n.calciato ? "colpito" : "corsa|fermo";
            if (DisegnaGrafica(Elem("nemici", n.tipo), { n.x, n.y - 40 }, 80, an, tempo, n.dir < 0)) continue;
            if (n.rov > 0 || n.calciato) {
                float trema = n.rov > 0 && n.rov < 1.5f ? std::sin(tempo * 40) * 4 : 0;
                arcade::Sprite(tNemRov[k], n.x + trema, n.y - 44, 0.75f, n.calciato ? n.giro : 0);
            } else arcade::Sprite(tNem[k][n.rabbia][((int)(tempo * 8) + (int)i) % 2], n.x, n.y - 44, 0.75f, 0, t, n.dir < 0);
        }
        // fiammelle
        for (auto& f : fiamme) arcade::Sprite(tFiammaT, f.x, f.y0 + std::sin(f.t * 4) * 34, 0.55f, std::sin(f.t * 10) * 10);
        // eroe
        float sc = AE / 236.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : !aTerra ? "salto" : "corsa|fermo";
        for (int copia = 0; copia < 2; copia++) {
            float x = ex + (copia ? (ex < 60 ? W_ : ex > W_ - 60 ? -W_ : 0) : 0);
            if (copia && x == ex) break;
            if (!EroeProprio({ x, ey - AE * 0.5f }, AE, an, vista < 0)) {
                Texture2D tx = InMorte() ? tColpito : InFesta() ? tFesta : !aTerra ? tSaltoT : std::fabs(vx) > 30 ? tCorsa[((int)(tempo * 12)) % 8] : tFermo;
                arcade::Sprite(tx, x, ey - 118 * sc, sc, 0, WHITE, vista < 0);
            }
        }
    }
    void Aggiorna(float dt, const Pad& p) override { padX = p.x; tBottaP -= dt; Sala::Aggiorna(dt, p); }
    float tBottaP = 0;
    void HudExtra() override {
        int n = (int)coda.size(); for (auto& q : nemici) if (!q.calciato) n++;
        Scritta("NEMICI " + std::to_string(n), 520, 46, 30, Hex(0xff9a6a), -1);
        Scritta("SOFFIETTO " + std::to_string(soffietti), 1300, 46, 28, Hex(0xffe066), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaSpazzacamini() { return std::unique_ptr<GiocoArcade>(new Spazzacamini()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaSpazzacamini() { return sala::CreaSpazzacamini(); }
}  // namespace arcade
