// IL PENNELLO DI TINTA - dipingi i bordi dei riquadri di un grande graticcio (genere dei labirinti "da colorare", 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// Tinto l'imbianchino, cappello di carta e rullo in mano, deve ridipingere il graticcio di un vecchio palazzo.
// Ogni casella su cui passa diventa colorata; quando tutti i bordi di un riquadro sono dipinti il riquadro
// si riempie di colore e di un disegno. I Barattoli dispettosi girano sul graticcio: chi va a zig-zag,
// chi gira lungo il bordo, chi insegue. Tinto ha pochi SALTI per livello (passa sopra ai barattoli) e,
// dipinti i quattro riquadri d'angolo, per qualche secondo puo' lavare via i barattoli.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

constexpr int SX = 4, SY = 3;   // caselle fra due linee verticali / fra due righe

struct Scatola { int x0, y0, x1, y1; bool piena = false; bool angolo = false; float pop = 0; int motivo = 0; };
struct Barattolo { Mobile m; int tipo = 0, el = 0; int vdir = 1, hdir = 0; float tRitardo = 0, lavato = 0; int vista = 0; };

const char* NOMI_BAR[5] = { "Barattolo Rosso", "Barattolo Blu", "Barattolo Verde", "Barattolo Viola", "Barattolo Nero" };
const char* COL_BAR[5] = { "#e0402a", "#3a6ad8", "#3aa84a", "#9a4ad8", "#3a3a48" };

class Pennello : public Sala {
public:
    const char* Nome() const override { return "pennello"; }
    std::string Titolo() const override { return "Il Pennello di Tinta"; }
    std::string NomeEroe() const override { return "Tinto"; }
    const char* Missione() const override { return "Dipingi tutti i bordi: ogni riquadro chiuso si riempie di colore!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD o levetta: Tinto cammina sul graticcio e dipinge dove passa",
                 "Spazio / A / clic: SALTO (pochi per livello): i barattoli ti passano sotto",
                 "Chiudi un riquadro dipingendo tutti i suoi bordi: si riempie di colore",
                 "Dipingi i quattro riquadri d'angolo: per qualche secondo lavi via i barattoli" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#f4f4f4" }, { "pantaloni", "#5a8ad5" }, { "cappello", "#f8f4e8" }, { "velocitaEroe", 6.2 }, { "puntiCasella", 10 },
                 { "puntiRiquadro", 150 }, { "puntiAngoli", 500 }, { "puntiLavato", 400 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore della maglia di Tinto"), Cn("pantaloni", "Colore dei pantaloni"), Cn("cappello", "Colore del cappello di carta"),
                             N("velocitaEroe", "Velocita' (caselle al secondo)", 3, 12, 0.1, "%.1f"), N("puntiCasella", "Punti per ogni casella dipinta", 0, 200, 1),
                             N("puntiRiquadro", "Punti per un riquadro chiuso", 0, 5000, 10), N("puntiAngoli", "Punti per i quattro angoli", 0, 10000, 50),
                             N("puntiLavato", "Punti per il primo barattolo lavato (poi raddoppiano)", 0, 5000, 50) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Cantina", "Il Corridoio", "La Cucina della Nonna", "Lo Scalone", "La Sala da Ballo",
                                 "La Biblioteca", "La Serra", "La Soffitta", "La Torre dell'Orologio", "Il Tetto sotto le Stelle" };
        const char* muri[10] = { "#b8a890", "#c8b48a", "#d8c0a0", "#a8a0b0", "#c0a8b8", "#a89078", "#a8c0a0", "#b0a898", "#9aa0b8", "#4a5070" };
        const char* vernici[10] = { "#ffcf3a", "#ff7a3a", "#3ac8e8", "#ff5a9a", "#8ad83a", "#ff9a2a", "#3ae8a8", "#c87aff", "#ffd84a", "#7ab0ff" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "colonne", std::min(9, 6 + k / 3) }, { "righe", std::min(9, 6 + (k + 1) / 3) },
                          { "nemici", std::min(7, 2 + (k + 1) / 2) }, { "salti", 4 }, { "paura", std::max(4.0, 8.0 - k * 0.4) },
                          { "muro", muri[k] }, { "vernice", vernici[k] }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 400 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del graticcio (0 = nuova ogni partita)", 0, 99999, 1), N("colonne", "Linee verticali", 3, 11, 1),
                             N("righe", "Righe", 3, 11, 1), N("nemici", "Barattoli in gioco", 0, 9, 1), N("salti", "Salti a disposizione", 0, 20, 1),
                             N("paura", "Secondi per lavare i barattoli (dopo i 4 angoli)", 0, 20, 0.5, "%.1f"),
                             Cn("muro", "Colore del muro"), Cn("vernice", "Colore della vernice") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("barattoli", "Barattoli", true,
                                   "I barattoli dispettosi: nome, colore, come si muovono sul graticcio e quanto sono veloci. Nel livello entrano uno dopo l'altro, in ordine.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"),
                                                 Sc("comportamento", "Comportamento", { "Zig-zag", "Gira sul bordo", "Insegue", "A caso" }),
                                                 N("velocita", "Velocita' (% di Tinto)", 30, 200, 5) }),
                                   1, 9, "Barattolo"));
        json s = json::array();
        int comp[5] = { 0, 0, 2, 3, 1 };
        for (int k = 0; k < 5; k++) s.push_back({ { "nome", NOMI_BAR[k] }, { "colore", COL_BAR[k] }, { "comportamento", comp[k] }, { "velocita", k == 4 ? 105 : 82 + k * 3 } });
        pred["barattoli"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "pe_pennellata", "Casella dipinta" }, { "pe_riquadro", "Riquadro riempito" }, { "pe_angoli", "I quattro angoli" },
                 { "pe_salto", "Salto" }, { "pe_lavato", "Barattolo lavato" } };
    }
    void CreaSuoni() override {
        CreaSuono("pe_pennellata", 0.06f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.35f; return 0.16f * y * Inviluppo(t, 0, 0.06f, 2); });
        CreaSuono("pe_riquadro", 0.4f, [](float t) { static const float m[] = { 660, 880, 1320 }; int n = std::min(2, (int)(t * 9)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.3f); });
        CreaSuono("pe_angoli", 1.0f, [](float t) { return 0.2f * Onda(3, (400 + 800 * t) * t) * Inviluppo(t, 0, 1.0f, 1) + 0.12f * Onda(0, (800 + 1600 * t) * t) * Inviluppo(t, 0, 0.6f, 1.5f); });
        CreaSuono("pe_salto", 0.35f, [](float t) { return 0.24f * Onda(1, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.35f, 1.4f); });
        CreaSuono("pe_lavato", 0.6f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.1f; return 0.3f * y * Inviluppo(t, 0, 0.6f, 1.2f) + 0.15f * Onda(0, (1400 - 900 * t) * t) * Inviluppo(t, 0, 0.4f, 1.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Tinto - Tema", 132, 8, "C5:1 D5:1 E5:1 G5:1 A5:2 G5:2 E5:1 F5:1 G5:1 E5:1 D5:2 C5:2 E5:1 G5:1 C6:1 B5:1 A5:1 G5:1 F5:1 D5:1 C5:4 R:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 C5:1 A4:1", "C2:1 G2:1 C3:1 G2:1 F2:1 C3:1 F3:1 C3:1", "K.hKS.h.K.hKS.hh", 3, 1),
            Componi("Tinto - Rullo e pennello", 148, 8, "G5:1 E5:1 G5:1 A5:1 G5:2 E5:2 F5:1 D5:1 F5:1 G5:1 F5:2 D5:2 E5:1 C5:1 E5:1 F5:1 G5:1 A5:1 B5:1 D6:1 C6:4",
                    "C4:1 E4:1 G4:1 C5:1 G3:1 B3:1 D4:1 G4:1", "C2:1 C3:1 G2:1 C3:1 G1:1 G2:1 D2:1 G2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Tinto - Il palazzo di notte", 120, 8, "A4:1 C5:1 E5:1 D5:1 C5:2 A4:2 G4:1 B4:1 D5:1 C5:1 B4:2 G4:2 F4:1 A4:1 C5:1 E5:1 D5:1 C5:1 B4:1 G#4:1 A4:4",
                    "A3:2 E4:2 G3:2 D4:2 F3:2 C4:2 E3:2 B3:2", "A1:1 E2:1 A2:1 E2:1 G1:1 D2:1 G2:1 D2:1", "K.h.S.h.K.hKS.h."),
            Componi("Tinto - Gran finale a colori", 160, 8, "E5:1 G5:1 C6:1 G5:1 E5:1 G5:1 C6:2 D6:1 B5:1 G5:1 B5:1 D6:2 B5:2 C6:1 A5:1 F5:1 A5:1 G5:1 E5:1 D5:1 F5:1 E5:2 C5:2",
                    "C4:1 E4:1 G4:1 E4:1 G3:1 B3:1 D4:1 B3:1", "C2:1 C3:1 C2:1 C3:1 G1:1 G2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    Griglia g;               // 0 graticcio, 1 muro
    int NV = 7, R = 7;
    std::vector<unsigned char> dipinta;
    std::vector<Scatola> scatole;
    int piene = 0;
    Mobile eroe;
    bool versoSinistra = false;
    std::vector<Barattolo> bar;
    int salti = 4, catene = 0;
    float tSalto = 0, tPaura = 0, tPasso = 0;
    bool angoliPresi = false;
    float cella = 48, ox = 0, oy = 0;
    int startX = 0, startY = 0;
    Texture2D tCorsa[8]{}, tFermo{}, tSaltoT{}, tColpito{}, tFesta{};
    Texture2D tBar[5][2]{}, tBarPaura[2]{}, tMotivi[6]{}, tMuro{};
    std::string firma, firmaMuro;

    // ---------------- grafica ----------------
    Persona Tinto() const {
        Persona p;
        p.cappello = "carta"; p.coloreCappello = Esa(ColoreDi(Gen(), "cappello", Hex(0xf8f4e8)));
        p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0xf4f4f4))); p.pantaloni = Esa(ColoreDi(Gen(), "pantaloni", Hex(0x5a8ad5)));
        p.macchie = true; p.oggetto = "rullo"; p.baffi = true; p.capelli = "#8a4a20";
        return p;
    }
    static void DipingiBarattolo(K& c, const std::string& col, int fot, bool paura) {
        // un barattolo di vernice con gli occhi, le zampette e la vernice che cola dal coperchio
        float g1 = fot ? -10.0f : 10.0f;
        Ovale(c, 128, 236, 64, 14, "rgba(0,0,0,0.3)", 0, false);
        Arto(c, 100, 200, 92 + g1, 236, 16, "#5a5a66"); Arto(c, 156, 200, 164 - g1, 236, 16, "#5a5a66");
        Ovale(c, 92 + g1, 238, 18, 10, "#2a2a33"); Ovale(c, 164 - g1, 238, 18, 10, "#2a2a33");
        // corpo di latta
        c.beginPath(); c.moveTo(62, 70); c.lineTo(194, 70); c.lineTo(188, 206); c.quadraticCurveTo(128, 224, 68, 206); c.closePath();
        c.fillStyle(lg(62, 0, 194, 0, { "#7a808c", "#e8ecf2", "#b8bec8", "#6a707c" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
        // etichetta colorata
        std::string e = paura ? "#a8c8ff" : col;
        c.beginPath(); c.moveTo(66, 112); c.lineTo(190, 112); c.lineTo(188, 176); c.quadraticCurveTo(128, 190, 68, 176); c.closePath();
        c.fillStyle(lg(0, 112, 0, 190, { sh(e, 0.25f), e, sh(e, -0.25f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
        // coperchio e vernice che cola
        Ovale(c, 128, 70, 68, 18, "#c8ced8");
        Ovale(c, 128, 68, 52, 11, e, 0, false);
        for (int i = 0; i < 3; i++) { float x = 84.0f + i * 40, h = 26.0f + (i == 1 ? 18 : 0) + (fot ? 6 : 0); Rett(c, x - 7, 72, 14, h, 7, e, false); Tondo(c, x, 72 + h, 8, e, false); }
        Arto(c, 66, 66, 128, 22, 5, "#5a5a66"); Arto(c, 128, 22, 190, 66, 5, "#5a5a66");   // manico
        // faccia
        if (paura) { Occhi(c, 128, 140, 26, 15, 0, 0.3f, "#3a6ad8"); Bocca(c, 128, 172, 30, 3); Tondo(c, 176, 112, 7, "#bfe8ff"); }
        else { Occhi(c, 128, 140, 26, 15, fot ? 0.6f : -0.6f, 0, "#2a2a2a"); Sopracciglia(c, 128, 118, 26, 20, 0.5f, OL); Bocca(c, 128, 172, 32, 4); }
        Lucido(c, 88, 100, 10, 34, 0, 0.45f);
    }
    static void DipingiMotivo(K& c, int k, const std::string& col) {
        std::string w = "rgba(255,255,255,0.85)";
        switch (k) {
        case 0:   // fiore
            for (int i = 0; i < 6; i++) { float a = i * TAU / 6; Ovale(c, 64 + std::cos(a) * 26, 64 + std::sin(a) * 26, 18, 13, w, a, false); }
            Tondo(c, 64, 64, 14, sh(col, -0.3f), false); break;
        case 1: {  // stella
            c.beginPath(); for (int i = 0; i < 10; i++) { float a = -PI_F / 2 + i * PI_F / 5, r = i % 2 ? 20.0f : 46.0f; if (i == 0) c.moveTo(64 + r * std::cos(a), 64 + r * std::sin(a)); else c.lineTo(64 + r * std::cos(a), 64 + r * std::sin(a)); }
            c.closePath(); c.fillStyle(V(w)); c.fill(); break; }
        case 2:   // cuore
            c.beginPath(); c.moveTo(64, 104); c.bezierCurveTo(10, 66, 22, 22, 64, 46); c.bezierCurveTo(106, 22, 118, 66, 64, 104); c.closePath(); c.fillStyle(V(w)); c.fill(); break;
        case 3:   // sole
            for (int i = 0; i < 12; i++) { float a = i * TAU / 12; Linea(c, 64 + std::cos(a) * 30, 64 + std::sin(a) * 30, 64 + std::cos(a) * 50, 64 + std::sin(a) * 50, 7, w); }
            Tondo(c, 64, 64, 24, w, false); break;
        case 4:   // foglia
            c.beginPath(); c.moveTo(24, 104); c.quadraticCurveTo(20, 30, 104, 24); c.quadraticCurveTo(100, 100, 24, 104); c.closePath(); c.fillStyle(V(w)); c.fill();
            Linea(c, 30, 98, 90, 36, 4, sh(col, -0.25f)); break;
        default:  // goccia
            c.beginPath(); c.moveTo(64, 16); c.quadraticCurveTo(104, 70, 92, 88); c.arc(64, 84, 28, 0.15f, PI_F - 0.15f); c.quadraticCurveTo(24, 70, 64, 16); c.closePath(); c.fillStyle(V(w)); c.fill(); break;
        }
    }
    void PreparaGrafica() override {
        Persona p = Tinto();
        std::string f = p.maglia + p.pantaloni + p.coloreCappello;
        for (int k = 0; k < 5; k++) f += Esa(ColoreDi(Elem("barattoli", k), "colore", HexS(COL_BAR[k])));
        if (f == firma && tMotivi[5].id) return;
        firma = f;
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
        Libera(tSaltoT); tSaltoT = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 2, 0.5f); });
        Libera(tColpito); tColpito = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 4, 0.5f); });
        for (int k = 0; k < 5; k++) {
            std::string col = Esa(ColoreDi(Elem("barattoli", k), "colore", HexS(COL_BAR[k])));
            for (int fo = 0; fo < 2; fo++) { Libera(tBar[k][fo]); tBar[k][fo] = Dipinto(256, 256, [&](K& c) { DipingiBarattolo(c, col, fo, false); }); }
        }
        for (int fo = 0; fo < 2; fo++) { Libera(tBarPaura[fo]); tBarPaura[fo] = Dipinto(256, 256, [&](K& c) { DipingiBarattolo(c, "#a8c8ff", fo, true); }); }
        for (int k = 0; k < 6; k++) { Libera(tMotivi[k]); tMotivi[k] = Dipinto(128, 128, [&](K& c) { DipingiMotivo(c, k, "#808080"); }); }
    }
    static Color HexS(const char* s) { unsigned v = 0; sscanf(s + 1, "%x", &v); return Hex(v); }
    void PreparaMuro() {
        std::string col = Esa(ColoreDi(Liv(), "muro", Hex(0xc8b48a)));
        if (col == firmaMuro && tMuro.id) return;
        firmaMuro = col;
        Libera(tMuro);
        // intonaco con mattoncini che si vedono sotto
        tMuro = Dipinto(256, 256, [&](K& c) {
            c.fillStyle(lg(0, 0, 256, 256, { sh(col, 0.08f), col, sh(col, -0.06f) })); c.fillRect(0, 0, 256, 256);
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 5; x++) {
                    float bx = x * 64.0f - (y % 2) * 32, by = y * 32.0f;
                    if (((x * 7 + y * 3) % 5) > 1) continue;
                    c.fillStyle(V("rgba(120,60,40,0.12)")); c.fillRect(bx + 3, by + 3, 58, 26);
                }
            for (int i = 0; i < 18; i++) { float x = (i * 97) % 256, y = (i * 61) % 256; Tondo(c, x, y, 2 + i % 3, "rgba(0,0,0,0.07)", false); }
        });
    }

    // ---------------- livello ----------------
    bool Graticcio(int x, int y) const { return g.Get(x, y) == 0; }
    int Idx(int x, int y) const { return y * g.L + x; }
    void IniziaLivello() override {
        NV = std::max(3, std::min(11, IntDi(Liv(), "colonne", 7)));
        R = std::max(3, std::min(11, IntDi(Liv(), "righe", 7)));
        g.Crea((NV - 1) * SX + 1, (R - 1) * SY + 1, 1);
        g.avvolgi = false;
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 104729 + 11 : seme * 7919 + (uint64_t)livello * 131 + 5);
        for (int i = 0; i < NV; i++) for (int y = 0; y < g.A; y++) g.At(i * SX, y) = 0;
        scatole.clear();
        for (int i = 0; i + 1 < NV; i++) {
            std::vector<int> righe = { 0 };
            for (int j = 1; j + 1 < R; j++) if (r.P(0.5f)) righe.push_back(j);
            if (righe.size() == 1) righe.push_back(r.I(1, std::max(1, R - 2)));
            righe.push_back(R - 1);
            std::sort(righe.begin(), righe.end());
            righe.erase(std::unique(righe.begin(), righe.end()), righe.end());
            for (int j : righe) for (int x = i * SX; x <= (i + 1) * SX; x++) g.At(x, j * SY) = 0;
            for (size_t k = 0; k + 1 < righe.size(); k++) {
                Scatola s; s.x0 = i * SX; s.x1 = (i + 1) * SX; s.y0 = righe[k] * SY; s.y1 = righe[k + 1] * SY;
                s.motivo = r.I(0, 5);
                scatole.push_back(s);
            }
        }
        // i quattro riquadri d'angolo
        for (auto& s : scatole) s.angolo = (s.x0 == 0 || s.x1 == g.L - 1) && (s.y0 == 0 || s.y1 == g.A - 1);
        dipinta.assign(g.c.size(), 0);
        piene = 0; angoliPresi = false; catene = 0;
        salti = std::max(0, IntDi(Liv(), "salti", 4));
        startX = (NV / 2) * SX; startY = g.A - 1;
        // dimensioni sullo schermo
        cella = std::min((1920.0f - 160) / (g.L - 1), (1080.0f - HUD - 120) / (g.A - 1));
        ox = (1920 - cella * (g.L - 1)) / 2; oy = HUD + 70 + (1080 - HUD - 120 - cella * (g.A - 1)) / 2;
        Rinasci();
        Dipingi(startX, startY, false);
    }
    void Rinasci() override {
        eroe = Mobile{}; eroe.x = startX; eroe.y = startY; eroe.d = -1; eroe.voluta = -1;
        bar.clear();
        tSalto = 0; tPaura = 0;
        int n = std::max(0, std::min(9, IntDi(Liv(), "nemici", 3)));
        int tipi = cfg.contains("barattoli") && cfg["barattoli"].is_array() && !cfg["barattoli"].empty() ? (int)cfg["barattoli"].size() : 1;
        for (int k = 0; k < n; k++) {
            Barattolo b;
            b.el = k % tipi;
            b.tipo = std::max(0, std::min(3, IntDi(Elem("barattoli", b.el), "comportamento", 0)));
            int col = (k * 3 + 1) % NV;
            if (b.tipo == 1) col = (k % 2) ? NV - 1 : 0;
            b.m.x = col * SX; b.m.y = 0; b.m.d = -1;
            b.vdir = 1; b.hdir = (k % 2) ? 2 : 0;
            b.tRitardo = 0.8f + k * 1.6f;
            bar.push_back(b);
        }
    }
    void Dipingi(int x, int y, bool suono) {
        if (!g.Dentro(x, y) || !Graticcio(x, y) || dipinta[Idx(x, y)]) return;
        dipinta[Idx(x, y)] = 1;
        punteggio += IntDi(Gen(), "puntiCasella", 10);
        if (suono && (tPasso <= 0)) { Suona("pe_pennellata"); tPasso = 0.07f; }
        // riquadri chiusi?
        for (auto& s : scatole) {
            if (s.piena || x < s.x0 || x > s.x1 || y < s.y0 || y > s.y1) continue;
            if (x != s.x0 && x != s.x1 && y != s.y0 && y != s.y1) continue;
            bool ok = true;
            for (int i = s.x0; i <= s.x1 && ok; i++) ok = dipinta[Idx(i, s.y0)] && dipinta[Idx(i, s.y1)];
            for (int j = s.y0; j <= s.y1 && ok; j++) ok = dipinta[Idx(s.x0, j)] && dipinta[Idx(s.x1, j)];
            if (!ok) continue;
            s.piena = true; s.pop = 1; piene++;
            Vector2 c = Schermo((s.x0 + s.x1) * 0.5f, (s.y0 + s.y1) * 0.5f);
            if (suono) Suona("pe_riquadro");
            Punti(IntDi(Gen(), "puntiRiquadro", 150), c, Hex(0xffe066), 40);
            part.Esplosione(c, ColoreDi(Liv(), "vernice", Hex(0xffcf3a)), 26, 300, 7, 0.7f);
            regista.Bersaglio();
        }
        if (!angoliPresi) {
            int a = 0; for (auto& s : scatole) a += s.angolo && s.piena;
            if (a >= 4) {
                angoliPresi = true;
                tPaura = NumDi(Liv(), "paura", 7); catene = 0;
                if (suono) Suona("pe_angoli");
                Scritta2("LAVA I BARATTOLI!", { 960, 520 }, Hex(0x9ad8ff), 56, 1.8f);
                Punti(IntDi(Gen(), "puntiAngoli", 500), { 960, 600 }, Hex(0xffe066), 44);
            }
        }
    }

    // ---------------- gioco ----------------
    Vector2 Schermo(float cx, float cy) const { return { ox + cx * cella, oy + cy * cella }; }
    Vector2 PosMob(const Mobile& m) const { Vector2 p = m.Pos(1, { 0, 0 }); return Schermo(p.x - 0.5f, p.y - 0.5f); }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        tPasso -= dt;
        int chiesta = DirDaPad(p, eroe.d);
        if (chiesta >= 0) eroe.voluta = chiesta;
        auto Lib = [&](int x, int y) { return Graticcio(x, y); };
        if (eroe.d >= 0 && eroe.voluta == Opposta(eroe.d)) { eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; eroe.d = eroe.voluta; eroe.t = 1 - eroe.t; }
        eroe.vel = NumDi(Gen(), "velocitaEroe", 6.2f) * vel;
        bool fermo = chiesta < 0 && eroe.d < 0;
        if (!fermo) {
            AvanzaMobile(g, eroe, dt, Lib, [&](Mobile& m) {
                if (m.voluta >= 0 && Lib(m.x + DX[m.voluta], m.y + DY[m.voluta])) return m.voluta;
                if (m.d >= 0 && Lib(m.x + DX[m.d], m.y + DY[m.d])) return m.d;
                return -1;
            });
        }
        if (eroe.d == 0) versoSinistra = false; else if (eroe.d == 2) versoSinistra = true;
        Dipingi(eroe.x, eroe.y, true);
        Dipingi(eroe.Cx(), eroe.Cy(), true);
        if (InFesta()) return;
        // salto
        if (tSalto > 0) tSalto -= dt;
        else if (p.fuocoP && salti > 0) { salti--; tSalto = 1.1f; Suona("pe_salto"); }
        if (tPaura > 0) tPaura -= dt;
        Vector2 pe = PosMob(eroe);
        // barattoli
        int ex = eroe.Cx(), ey = eroe.Cy();
        for (auto& b : bar) {
            if (b.tRitardo > 0) { b.tRitardo -= dt; continue; }
            if (b.lavato > 0) { b.lavato -= dt; if (b.lavato <= 0) { b.m = Mobile{}; b.m.x = ((int)(b.el * 3 + 2) % NV) * SX; b.m.y = 0; b.m.d = -1; } continue; }
            const json& ej = Elem("barattoli", b.el);
            b.m.vel = NumDi(Gen(), "velocitaEroe", 6.2f) * vel * NumDi(ej, "velocita", 85) / 100.0f * (0.85f + 0.15f * regista.sfida) * (tPaura > 0 ? 0.6f : 1.0f);
            auto Bordo = [&](int x, int y) { return Lib(x, y) && (x == 0 || y == 0 || x == g.L - 1 || y == g.A - 1); };
            AvanzaMobile(g, b.m, dt, b.tipo == 1 ? std::function<bool(int, int)>(Bordo) : std::function<bool(int, int)>(Lib), [&](Mobile& m) { return Scegli(b, m, ex, ey); });
            if (b.m.d >= 0) b.vista = b.m.d;
            Vector2 pb = PosMob(b.m);
            if (Vector2Distance(pb, pe) < cella * 0.62f) {
                if (tPaura > 0) {
                    b.lavato = 4.0f; Suona("pe_lavato");
                    int pt = IntDi(Gen(), "puntiLavato", 400) << std::min(4, catene++);
                    Punti(pt, pb, Hex(0x9ad8ff), 42);
                    part.Esplosione(pb, Hex(0xbfe8ff), 30, 340, 8, 0.8f);
                } else if (tSalto <= 0) { Suona("sa_morte"); part.Esplosione(pe, ColoreDi(ej, "colore", HexS(COL_BAR[b.el % 5])), 36, 380, 9, 0.9f); Perdi(); return; }
            }
        }
        regista.Osserva(dt, (pe.x - ox) / (cella * g.L), (pe.y - oy) / (cella * g.A), p.fuoco);
        for (auto& s : scatole) if (s.pop > 0) s.pop = std::max(0.0f, s.pop - dt * 2);
        if (piene >= (int)scatole.size()) Completa();
    }
    int Scegli(Barattolo& b, Mobile& m, int ex, int ey) {
        auto Lib = [&](int x, int y) { return Graticcio(x, y); };
        auto Ok = [&](int d) { return Lib(m.x + DX[d], m.y + DY[d]); };
        int vietata = m.d >= 0 ? Opposta(m.d) : -1;
        switch (b.tipo) {
        case 0: {   // zig-zag: scende (o sale) e a ogni incrocio prende la strada di lato, poi riprende a scendere
            bool verticale = m.d < 0 || m.d == 1 || m.d == 3;
            if (verticale) {
                if (!Ok(b.hdir) && (m.x == 0 || m.x == g.L - 1)) b.hdir = Opposta(b.hdir);
                if (Ok(b.hdir) && caso.P(0.85f)) return b.hdir;
                if (Ok(b.vdir)) return b.vdir;
                b.vdir = Opposta(b.vdir);
                if (Ok(b.hdir)) return b.hdir;
                b.hdir = Opposta(b.hdir);
                return Ok(b.hdir) ? b.hdir : b.vdir;
            }
            if (m.x % SX == 0) { if (!Ok(b.vdir)) b.vdir = Opposta(b.vdir); return b.vdir; }
            return m.d;
        }
        case 1: {   // gira sul bordo
            auto Bordo = [&](int d) { int x = m.x + DX[d], y = m.y + DY[d]; return Lib(x, y) && (x == 0 || y == 0 || x == g.L - 1 || y == g.A - 1); };
            if (m.d >= 0 && Bordo(m.d)) return m.d;
            for (int d : { (std::max(0, m.d) + 1) % 4, (std::max(0, m.d) + 3) % 4, 0, 1, 2, 3 }) if (d != vietata && Bordo(d)) return d;
            return vietata;
        }
        case 2: {   // insegue
            if (caso.P(0.7f)) { int d = VersoCasella(g, m.x, m.y, ex, ey, Lib, vietata); if (d >= 0) return d; }
        }  // fallthrough: a caso
        default: {
            if (m.d >= 0 && Ok(m.d) && caso.P(0.6f)) return m.d;
            int ord[4] = { 0, 1, 2, 3 };
            for (int i = 3; i > 0; i--) std::swap(ord[i], ord[caso.I(0, i)]);
            for (int d : ord) if (d != vietata && Ok(d)) return d;
            return vietata;
        }
        }
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        int ex = eroe.Cx(), ey = eroe.Cy();
        auto Lib = [&](int x, int y) { return Graticcio(x, y); };
        std::vector<int> peri(g.c.size(), 99);
        if (tPaura <= 0)
            for (auto& b : bar) {
                if (b.tRitardo > 0 || b.lavato > 0) continue;
                auto d = g.Distanze(b.m.Cx(), b.m.Cy(), Lib);
                for (size_t i = 0; i < d.size(); i++) if (d[i] >= 0) peri[i] = std::min(peri[i], d[i]);
            }
        int vicino = peri[Idx(ex, ey)];
        auto Passa = [&](int x, int y) { return Lib(x, y) && peri[Idx(x, y)] > 2; };
        auto Cerca = [&](const std::function<bool(int, int)>& passa) {
            auto dist = g.Distanze(ex, ey, passa);
            int best = -1, bv = 1 << 30;
            for (int i = 0; i < (int)dist.size(); i++) if (dist[i] >= 0 && Graticcio(i % g.L, i / g.L) && !dipinta[i] && dist[i] < bv) { bv = dist[i]; best = i; }
            if (tPaura > 1)
                for (auto& b : bar) { if (b.lavato > 0 || b.tRitardo > 0) continue; int i = Idx(b.m.Cx(), b.m.Cy()); if (dist[i] >= 0 && dist[i] < bv + 4) { bv = dist[i]; best = i; } }
            return best >= 0 ? VersoCasella(g, ex, ey, best % g.L, best / g.L, passa) : -1;
        };
        int dir = Cerca(Passa);
        if (dir < 0 && vicino > 3) dir = Cerca(Lib);
        if (dir < 0) { int m = -1; for (int k = 0; k < 4; k++) { int nx = ex + DX[k], ny = ey + DY[k]; if (!Lib(nx, ny)) continue; int v = peri[Idx(nx, ny)]; if (v > m) { m = v; dir = k; } } }
        if (dir >= 0) { p.x = (float)DX[dir]; p.y = (float)DY[dir]; }
        p.fuoco = p.fuocoP = vicino <= 1 && tSalto <= 0 && salti > 0;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica(); PreparaMuro();
        if (!SfondoProprio()) {
            for (int y = 0; y < 1080; y += 256) for (int x = 0; x < 1920; x += 256) DrawTexture(tMuro, x, y, WHITE);
            DrawRectangleGradientV(0, 0, 1920, 1080, Hex(0x000000, 0), Hex(0x000000, 70));
        }
        Color vern = ColoreDi(Liv(), "vernice", Hex(0xffcf3a));
        float w = cella * 0.42f;
        // riquadri pieni
        for (auto& s : scatole) {
            if (!s.piena) continue;
            Vector2 a = Schermo((float)s.x0, (float)s.y0), b = Schermo((float)s.x1, (float)s.y1);
            float k = s.pop;
            float in = w * 0.5f - k * 6;
            Rectangle rr = { a.x + in, a.y + in, b.x - a.x - 2 * in, b.y - a.y - 2 * in };
            DrawRectangleGradientEx(rr, Lerp3(vern, WHITE, 0.25f), Lerp3(vern, BLACK, 0.15f), Lerp3(vern, BLACK, 0.25f), Lerp3(vern, WHITE, 0.1f));
            if (k > 0) DrawRectangleRec(rr, ConAlfa(WHITE, k * 0.7f));
            float m = std::min(rr.width, rr.height) * 0.7f / 128.0f * (1 + k * 0.4f);
            arcade::Sprite(tMotivi[s.motivo % 6], rr.x + rr.width / 2, rr.y + rr.height / 2, m, 0, ConAlfa(WHITE, 0.55f));
        }
        // il graticcio: grigio scuro con i puntini se da fare, colorato se dipinto
        Color grezzo = Hex(0x3a3040), lucido = Lerp3(vern, WHITE, 0.45f);
        for (int pass = 0; pass < 2; pass++)
            for (int y = 0; y < g.A; y++)
                for (int x = 0; x < g.L; x++) {
                    if (!Graticcio(x, y)) continue;
                    bool d = dipinta[Idx(x, y)];
                    Vector2 c = Schermo((float)x, (float)y);
                    float ww = pass == 0 ? w + 8 : w;
                    Color col = pass == 0 ? Hex(0x2a1408) : (d ? vern : grezzo);
                    DrawRectangleV({ c.x - ww / 2, c.y - ww / 2 }, { ww, ww }, col);
                    if (Graticcio(x + 1, y)) DrawRectangleV({ c.x, c.y - ww / 2 }, { cella / 2, ww }, col);
                    if (Graticcio(x - 1, y)) DrawRectangleV({ c.x - cella / 2, c.y - ww / 2 }, { cella / 2, ww }, col);
                    if (Graticcio(x, y + 1)) DrawRectangleV({ c.x - ww / 2, c.y }, { ww, cella / 2 }, col);
                    if (Graticcio(x, y - 1)) DrawRectangleV({ c.x - ww / 2, c.y - cella / 2 }, { ww, cella / 2 }, col);
                    if (pass == 1) {
                        if (d) DrawRectangleV({ c.x - w / 2, c.y - w / 2 }, { w, w * 0.25f }, ConAlfa(lucido, 0.5f));
                        else DrawCircleV(c, w * 0.16f, Hex(0xe8e0d0, 200));
                    }
                }
        // angoli: un piccolo segno
        if (!angoliPresi)
            for (auto& s : scatole) if (s.angolo && !s.piena) {
                Vector2 c = Schermo((s.x0 + s.x1) * 0.5f, (s.y0 + s.y1) * 0.5f);
                Bagliore(c.x, c.y, cella * 0.9f, ConAlfa(vern, 0.25f + 0.15f * std::sin(tempo * 4)));
            }
        // barattoli
        for (auto& b : bar) {
            if (b.tRitardo > 0 || b.lavato > 0) continue;
            Vector2 q = PosMob(b.m);
            float hop = tSalto > 0 ? std::fabs(std::sin(tSalto * 9)) * cella * 0.35f : 0;
            float sc = cella * 1.95f / 256.0f;
            int fo = ((int)(tempo * 8 + b.el)) % 2;
            bool paura = tPaura > 0 && (tPaura > 2 || ((int)(tempo * 8)) % 2);
            if (!DisegnaGrafica(Elem("barattoli", b.el), { q.x, q.y - cella * 0.3f }, cella * 1.4f, paura ? "colpito" : "corsa|fermo", tempo, b.vista == 2))
                arcade::Sprite(paura ? tBarPaura[fo] : tBar[b.el % 5][fo], q.x, q.y - cella * 0.62f - hop, sc, 0, WHITE, b.vista == 2);
        }
        // Tinto
        Vector2 pe = PosMob(eroe);
        float sc = cella * 2.2f / 256.0f;
        float alto = tSalto > 0 ? std::sin((1.1f - tSalto) / 1.1f * PI_F) * cella * 0.9f : 0;
        Vector2 piedi = { pe.x, pe.y + cella * 0.3f - alto };
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : tSalto > 0 ? "salto" : eroe.d >= 0 ? "corsa" : "fermo";
        if (tSalto > 0) DrawEllipse((int)pe.x, (int)(pe.y + cella * 0.3f), cella * 0.5f, cella * 0.15f, Hex(0x000000, 70));
        if (!EroeProprio({ piedi.x, piedi.y - cella * 1.0f }, cella * 2.0f, an, versoSinistra)) {
            Texture2D t = InMorte() ? tColpito : InFesta() ? tFesta : tSalto > 0 ? tSaltoT : eroe.d >= 0 ? tCorsa[((int)(tempo * 12)) % 8] : tFermo;
            arcade::Sprite(t, piedi.x, piedi.y - (246 - 128) * sc, sc, 0, WHITE, versoSinistra);
        }
    }
    static Color Lerp3(Color a, Color b, float k) {
        return { (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k), (unsigned char)(a.b + (b.b - a.b) * k), a.a };
    }
    void HudExtra() override {
        Scritta("SALTI " + std::to_string(salti), 1300, 24, 24, Hex(0xffe066), -1);
        int tot = (int)scatole.size();
        Scritta("RIQUADRI " + std::to_string(piene) + " / " + std::to_string(tot), 1300, 62, 24, WHITE, -1);
        if (tPaura > 0) Scritta("LAVA! " + std::to_string((int)std::ceil(tPaura)), 520, 62, 28, Hex(0x9ad8ff), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 4, 0.24f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaPennello() { return std::unique_ptr<GiocoArcade>(new Pennello()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaPennello() { return sala::CreaPennello(); }
}  // namespace arcade
