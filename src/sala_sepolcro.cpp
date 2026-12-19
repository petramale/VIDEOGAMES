// IL SEPOLCRO DI SABBIADORO - una tomba a scorrimento, la chiave, l'uscita e una lampada che spara solo di lato
// (genere delle tombe a scorrimento, 1982). Gioco originale di Mario Petramale - Elvantis.
//
// Sabina, l'esploratrice, attraversa le lunghe gallerie del Sepolcro di Sabbiadoro. Deve trovare la chiave
// d'oro e arrivare alla porta in fondo a destra. Dai nidi nelle pareti escono cobra, pipistrelli,
// scorpioni e mummiette. La sua lanterna spara raggi di luce solo a destra o a sinistra; il LAMPO
// (uno per vita) fa sparire tutte le creature che si vedono. L'olio della lanterna finisce col tempo.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Creatura { Mobile m; int el = 0, forma = 0; int vista = 0; float nascita = 0.6f; };
struct Raggio { float x; int y; int dir; };
struct Oggetto { int x, y, tipo; };   // tipo: 0 chiave, 1.. tesori

const char* NOMI_C[4] = { "Cobra di Sabbia", "Pipistrello Dorato", "Scorpione Rosso", "Mummietta" };
const char* COL_C[4] = { "#5ab83a", "#8a5ad8", "#d8402a", "#e8dcc0" };
static Color HexS(const std::string& s) { unsigned v = 0; if (s.size() > 1) sscanf(s.c_str() + 1, "%x", &v); return Hex(v); }

class Sepolcro : public Sala {
public:
    const char* Nome() const override { return "sepolcro"; }
    std::string Titolo() const override { return "Il Sepolcro di Sabbiadoro"; }
    std::string NomeEroe() const override { return "Sabina"; }
    const char* Missione() const override { return "Trova la chiave d'oro e raggiungi la porta in fondo al sepolcro!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD o levetta: Sabina cammina nelle gallerie",
                 "Spazio / A / clic: raggio di luce a destra o a sinistra (tieni premuto e gira senza muoverti)",
                 "Z / B / clic destro: LAMPO, fa sparire tutte le creature che si vedono (uno per vita)",
                 "Prendi la chiave e vai alla porta in fondo a destra. I tesori danno punti, l'olio finisce!" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#c8b078" }, { "pantaloni", "#7a6040" }, { "capelli", "#6b3a1a" }, { "velocitaEroe", 5.4 }, { "lampi", 1 },
                 { "puntiTesoro", 500 }, { "puntiOlio", 20 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore della camicia"), Cn("pantaloni", "Colore dei pantaloni"), Cn("capelli", "Colore dei capelli"),
                             N("velocitaEroe", "Velocita' (caselle al secondo)", 2, 12, 0.1, "%.1f"), N("lampi", "Lampi per ogni vita", 0, 5, 1),
                             N("puntiTesoro", "Punti di un tesoro", 0, 10000, 50), N("puntiOlio", "Bonus per ogni secondo d'olio rimasto", 0, 500, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "L'Ingresso delle Sfingi", "La Galleria dei Vasi", "La Sala degli Scarabei", "Il Corridoio delle Mummie",
                                "La Cripta dei Pipistrelli", "Il Pozzo degli Scorpioni", "La Camera del Tesoro", "Il Cuore della Piramide" };
        const char* pietre[8] = { "#c8a060", "#b8905a", "#a8885a", "#9a7a5a", "#8a7a6a", "#b87a4a", "#d8b060", "#7a6a5a" };
        const char* pav[8] = { "#3a2a1a", "#3a2418", "#2a2014", "#30241a", "#1a1a22", "#3a1a14", "#3a3018", "#1a1410" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "lunghezza", 30 + k * 4 }, { "nidi", 6 + k }, { "creature", 4 + k / 2 }, { "tesori", 6 + k / 2 },
                          { "olio", 140 + k * 10 }, { "uscita", std::max(1.5, 3.5 - k * 0.25) }, { "pietra", pietre[k] }, { "pavimento", pav[k] },
                          { "velocita", 0.9 + 0.035 * k }, { "bonus", 1500 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del sepolcro (0 = nuova ogni partita)", 0, 99999, 1), N("lunghezza", "Lunghezza (stanze)", 12, 60, 1),
                             N("nidi", "Nidi nelle pareti", 0, 30, 1), N("creature", "Creature insieme", 0, 12, 1), N("tesori", "Tesori", 0, 30, 1),
                             N("olio", "Olio della lanterna (secondi)", 20, 600, 5), N("uscita", "Secondi fra una creatura e l'altra", 0.5, 20, 0.5, "%.1f"),
                             Cn("pietra", "Colore delle pareti"), Cn("pavimento", "Colore del pavimento") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("creature", "Creature", true,
                                   "Le creature che escono dai nidi: nome, aspetto, colore, velocita', furbizia e punti. Escono a turno.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Sc("forma", "Aspetto", { "Cobra", "Pipistrello", "Scorpione", "Mummietta" }), Cn("colore", "Colore"),
                                                 N("velocita", "Velocita' (% di Sabina)", 30, 200, 5), N("furbizia", "Furbizia (0..1)", 0, 1, 0.05, "%.2f"), N("punti", "Punti", 0, 5000, 10) }),
                                   1, 8, "Creatura"));
        json s = json::array();
        for (int k = 0; k < 4; k++) s.push_back({ { "nome", NOMI_C[k] }, { "forma", k }, { "colore", COL_C[k] }, { "velocita", 70 + k * 6 }, { "furbizia", 0.5 + k * 0.08 }, { "punti", 50 + 30 * k } });
        pred["creature"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "se_raggio", "Raggio di luce" }, { "se_colpo", "Creatura colpita" }, { "se_lampo", "Lampo" }, { "se_chiave", "Chiave presa" },
                 { "se_tesoro", "Tesoro" }, { "se_nido", "Creatura che esce" }, { "se_porta", "Porta aperta" }, { "se_olio", "Olio finito" } };
    }
    void CreaSuoni() override {
        CreaSuono("se_raggio", 0.18f, [](float t) { return 0.2f * Onda(1, (1800 - 1200 * t * 5) * t) * Inviluppo(t, 0, 0.18f, 2); });
        CreaSuono("se_colpo", 0.3f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.3f, 2) + 0.15f * Onda(3, (400 - 300 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("se_lampo", 1.0f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 1.0f, 1.6f) + 0.2f * Onda(0, (3000 - 2600 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("se_chiave", 0.6f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093 }; int n = std::min(3, (int)(t * 8)); return 0.2f * Onda(0, m[n] * t) * 0.7f * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("se_tesoro", 0.4f, [](float t) { static const float m[] = { 880, 1319, 1760 }; int n = std::min(2, (int)(t * 9)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("se_nido", 0.4f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.08f; return 0.3f * y * Inviluppo(t, 0.05f, 0.4f, 1.2f); });
        CreaSuono("se_porta", 1.0f, [](float t) { return 0.3f * Onda(3, (60 + 40 * t) * t) * Inviluppo(t, 0, 1.0f, 1) + 0.15f * Rumore() * Inviluppo(t, 0, 1.0f, 2); });
        CreaSuono("se_olio", 0.8f, [](float t) { return 0.2f * Onda(0, (600 - 400 * t) * t) * 0.7f * Inviluppo(t, 0, 0.8f, 1); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Sabina - Tema", 128, 8, "D5:1 E5:1 F5:1 G#5:1 A5:2 G#5:1 F5:1 E5:2 D5:2 R:2 A4:1 D5:1 F5:1 E5:1 D5:1 C#5:1 D5:4 R:4",
                    "D4:1 F4:1 A4:1 F4:1 C#4:1 E4:1 A4:1 E4:1", "D2:1 A2:1 D3:1 A2:1 A1:1 E2:1 A2:1 E2:1", "K.h.S.hKK.h.S.hh", 0, 1),
            Componi("Sabina - Le gallerie", 140, 8, "A4:1 A#4:1 C#5:1 D5:1 E5:1 F5:1 E5:2 D5:1 C#5:1 A#4:1 A4:1 G4:2 A4:2 D5:1 E5:1 F5:1 A5:1 G5:1 F5:1 E5:1 C#5:1 D5:4",
                    "D4:2 A4:2 A#3:2 F4:2 G3:2 D4:2 A3:2 E4:2", "D2:1 D3:1 A#1:1 A#2:1 G1:1 G2:1 A1:1 A2:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Sabina - Sabbia e ombre", 112, 8, "E5:2 F5:1 E5:1 D#5:2 E5:2 B4:1 C5:1 D#5:1 E5:1 F#5:2 E5:2 G5:1 F#5:1 E5:1 D#5:1 E5:1 B4:1 C5:1 B4:1 E4:4",
                    "E4:2 B4:2 C4:2 G4:2 A3:2 E4:2 B3:2 F#4:2", "E2:1 B2:1 E3:1 B2:1 C2:1 G2:1 C3:1 G2:1", "K.h.S.h.K.h.S.ho"),
            Componi("Sabina - La camera del tesoro", 152, 8, "D5:1 F5:1 A5:1 C#6:1 D6:2 C#6:1 A5:1 A#5:1 A5:1 G5:1 F5:1 E5:2 C#5:2 D5:1 E5:1 F5:1 G5:1 A5:1 A#5:1 G5:1 E5:1 D5:4",
                    "D4:1 F4:1 A4:1 F4:1 A3:1 C#4:1 E4:1 C#4:1", "D2:1 D3:1 D2:1 D3:1 A1:1 A2:1 A1:1 A2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    Griglia g;
    std::vector<Creatura> cre;
    std::vector<Raggio> raggi;
    std::vector<Oggetto> ogg;
    std::vector<std::pair<int, int>> nidi;
    std::vector<float> tNidi;
    Mobile eroe;
    int latoSparo = 0;   // 0 destra, 2 sinistra
    bool chiave = false;
    int lampi = 1, nati = 0, uscitaX = 0, uscitaY = 0, startX = 1, startY = 1;
    float olio = 120, tSparo = 0, tLampo = 0, tPausa = 0, tAvviso = 0;
    float cella = 72, camX = 0;
    float oy = 0;
    Texture2D tMuri{}, tCorsa[8]{}, tFermo{}, tSpara{}, tColpita{}, tFesta{}, tCre[4][2]{}, tChiave{}, tTesori[4]{}, tPorta[2]{}, tNido{};
    std::string firma, firmaMuri;

    // ---------------- grafica ----------------
    Persona Sab() const {
        Persona p;
        p.cappello = "coloniale"; p.coloreCappello = "#e8d8a8";
        p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0xc8b078))); p.pantaloni = Esa(ColoreDi(Gen(), "pantaloni", Hex(0x7a6040)));
        p.capelli = Esa(ColoreDi(Gen(), "capelli", Hex(0x6b3a1a))); p.stileCapelli = 1; p.ciglia = true; p.cintura = "#6b4423"; p.oggetto = "lanterna";
        return p;
    }
    static void DipingiCreatura(K& c, int forma, const std::string& col, int fo) {
        float z = fo ? 1.0f : -1.0f;
        Ovale(c, 128, 236, 70, 12, "rgba(0,0,0,0.3)", 0, false);
        if (forma == 0) {   // cobra: corpo a esse e cappuccio
            Curva(c, 40, 226, 90 + z * 20, 180, 130, 220, 34, OL); Curva(c, 40, 226, 90 + z * 20, 180, 130, 220, 26, col);
            Curva(c, 130, 220, 170, 230, 160, 150, 32, OL); Curva(c, 130, 220, 170, 230, 160, 150, 24, col);
            Ovale(c, 160, 120, 46, 54, col);
            Ovale(c, 160, 130, 26, 40, sh(col, 0.4f), 0, false);
            Ovale(c, 168, 82, 30, 24, sh(col, -0.1f));
            Occhi(c, 168, 76, 22, 9, 0.5f, 0, "#ffd000");
            Linea(c, 190, 92, 214, 96 + z * 6, 3, "#d8342a"); Linea(c, 214, 96 + z * 6, 222, 90 + z * 6, 3, "#d8342a"); Linea(c, 214, 96 + z * 6, 222, 102 + z * 6, 3, "#d8342a");
        } else if (forma == 1) {   // pipistrello
            for (int s = -1; s <= 1; s += 2) {
                c.beginPath(); c.moveTo(128, 130); c.quadraticCurveTo(128 + s * 60.0f, 70 + z * 40, 128 + s * 118.0f, 100 + z * 30);
                c.lineTo(128 + s * 96.0f, 130); c.lineTo(128 + s * 80.0f, 120); c.lineTo(128 + s * 64.0f, 140); c.closePath();
                c.fillStyle(V(sh(col, -0.15f))); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            }
            Ovale(c, 128, 140, 36, 44, col);
            Poli(c, { 104, 108, 100, 76, 120, 100 }, col); Poli(c, { 152, 108, 156, 76, 136, 100 }, col);
            Occhi(c, 128, 130, 18, 10, 0, 0.3f, "#ff3a2a");
            Poli(c, { 118, 160, 122, 172, 126, 160 }, "#ffffff", false); Poli(c, { 130, 160, 134, 172, 138, 160 }, "#ffffff", false);
        } else if (forma == 2) {   // scorpione
            for (int i = 0; i < 3; i++) for (int s = -1; s <= 1; s += 2) Arto3(c, 100.0f + i * 22, 200, 96.0f + i * 22 + z * 6, 220, 90.0f + i * 22, 236, 7, sh(col, -0.3f));
            Ovale(c, 120, 196, 54, 28, col);
            Curva(c, 70, 190, 20, 120, 80, 70, 22, OL); Curva(c, 70, 190, 20, 120, 80, 70, 15, col);
            Poli(c, { 80, 70, 100, 50, 96, 84 }, "#2a1a1a");
            Arto(c, 166, 196, 206, 170, 12, col); Ovale(c, 214, 160, 18, 12, col); Linea(c, 214, 152, 232, 146 + z * 6, 6, OL);
            Occhi(c, 156, 186, 14, 7, 0.6f, 0, "#1a1a1a");
        } else {   // mummietta
            Rett(c, 84, 90, 88, 140, 40, col);
            for (int i = 0; i < 7; i++) Linea(c, 86, 104.0f + i * 18, 170, 98.0f + i * 18 + (i % 2) * 8, 3, sh(col, -0.25f));
            Arto(c, 166, 130, 214, 128 + z * 6, 18, col); Arto(c, 90, 130, 136, 134 - z * 6, 18, sh(col, -0.1f));
            Rett(c, 100, 112, 60, 22, 10, "#2a1a1a");
            Tondo(c, 116, 123, 7, "#ffe04a", false); Tondo(c, 144, 123, 7, "#ffe04a", false);
            Poli(c, { 160, 226, 196, 220 + z * 6, 176, 236 }, col);
        }
    }
    void PreparaGrafica() override {
        Persona p = Sab();
        std::string f = p.maglia + p.pantaloni + p.capelli;
        for (int k = 0; k < 4; k++) f += Esa(ColoreDi(Elem("creature", k), "colore", HexS(COL_C[k]))) + std::to_string(IntDi(Elem("creature", k), "forma", k));
        if (f == firma && tNido.id) return;
        firma = f;
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
        Libera(tSpara); tSpara = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 6, 0.5f); });
        Libera(tColpita); tColpita = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 4, 0.5f); });
        for (int k = 0; k < 4; k++) {
            std::string col = Esa(ColoreDi(Elem("creature", k), "colore", HexS(COL_C[k])));
            int forma = std::max(0, std::min(3, IntDi(Elem("creature", k), "forma", k)));
            for (int fo = 0; fo < 2; fo++) { Libera(tCre[k][fo]); tCre[k][fo] = Dipinto(256, 256, [&](K& c) { DipingiCreatura(c, forma, col, fo); }); }
        }
        Libera(tChiave); tChiave = Dipinto(128, 128, [](K& c) { Alone(c, 64, 64, 56, "#fff0a0", 0.5f); Tondo(c, 40, 64, 22, "#ffd23a"); Tondo(c, 40, 64, 9, "#5a3a10", false);
            Rett(c, 58, 58, 56, 12, 5, "#ffd23a"); Rett(c, 96, 68, 8, 18, 3, "#ffd23a"); Rett(c, 82, 68, 8, 14, 3, "#ffd23a"); Lucido(c, 34, 52, 8, 5); });
        const char* tc[4] = { "#3ac8e8", "#e83a5a", "#3ae86a", "#ffd23a" };
        for (int k = 0; k < 4; k++) {
            Libera(tTesori[k]); tTesori[k] = Dipinto(128, 128, [&](K& c) {
                Alone(c, 64, 70, 50, tc[k], 0.35f);
                if (k == 0) { Ovale(c, 64, 70, 34, 26, tc[k]); Linea(c, 64, 46, 64, 94, 4, OL); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 3; i++) Linea(c, 64 + s * 30.0f, 56.0f + i * 14, 64 + s * 46.0f, 50.0f + i * 18, 4, OL); }   // scarabeo
                else if (k == 1) { Poli(c, { 64, 24, 100, 64, 64, 108, 28, 64 }, tc[k]); Poli(c, { 64, 24, 100, 64, 64, 64 }, "rgba(255,255,255,0.4)", false); }   // gemma
                else if (k == 2) { Rett(c, 40, 40, 48, 64, 18, tc[k]); Rett(c, 50, 28, 28, 16, 6, "#ffd23a"); }   // vasetto
                else { Poli(c, { 24, 96, 24, 48, 44, 70, 64, 36, 84, 70, 104, 48, 104, 96 }, tc[k]); Tondo(c, 64, 82, 8, "#e83a5a"); }   // corona
                Lucido(c, 50, 54, 10, 6); });
        }
        for (int a = 0; a < 2; a++) {
            Libera(tPorta[a]); tPorta[a] = Dipinto(128, 192, [&](K& c) {
                Rett(c, 8, 8, 112, 176, 50, "#8a6a3a");
                if (a == 0) { Rett(c, 22, 22, 84, 162, 40, "#5a3a1a"); for (int i = 0; i < 3; i++) Rett(c, 22, 50.0f + i * 40, 84, 10, 4, "#3a2a10"); Tondo(c, 64, 112, 12, "#ffd23a"); Rett(c, 60, 112, 8, 20, 3, "#2a1a0a"); }
                else { c.beginPath(); c.moveTo(22, 184); c.lineTo(22, 70); c.quadraticCurveTo(64, 10, 106, 70); c.lineTo(106, 184); c.closePath(); c.fillStyle(rg(64, 110, 10, 90, { "#fff8c0", "#ffd23a", "#c87a1a" })); c.fill(); }
            });
        }
        Libera(tNido); tNido = Dipinto(128, 128, [](K& c) { Ovale(c, 64, 64, 50, 40, "#1a0e08"); Ovale(c, 64, 70, 36, 26, "#000000", 0, false); for (int i = 0; i < 6; i++) Linea(c, 64 + std::cos(i * 1.05f) * 40, 64 + std::sin(i * 1.05f) * 32, 64 + std::cos(i * 1.05f) * 58, 64 + std::sin(i * 1.05f) * 46, 4, "#3a2414"); });
    }
    void PreparaMuri() {
        std::string f = Liv().dump() + std::to_string(g.L) + std::to_string(seme) + std::to_string(livello);
        if (f == firmaMuri && tMuri.id) return;
        firmaMuri = f;
        Libera(tMuri);
        tMuri = DipingiMuri(g, 48, 3, Esa(ColoreDi(Liv(), "pietra", Hex(0xc8a060))), Esa(ColoreDi(Liv(), "pavimento", Hex(0x3a2a1a))), (unsigned)(livello * 41 + 5));
    }

    // ---------------- livello ----------------
    int Idx(int x, int y) const { return y * g.L + x; }
    bool Libero(int x, int y) const { return g.Get(x, y) == 0; }
    void IniziaLivello() override {
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 31 : seme * 7919 + (uint64_t)livello * 131 + 19);
        int W = std::max(12, std::min(60, IntDi(Liv(), "lunghezza", 30))), H = 6;
        g.Crea(2 * W + 1, 2 * H + 1, 1); g.avvolgi = false;
        // labirinto perfetto che preferisce le gallerie orizzontali, poi anelli
        std::vector<int> pila = { Idx(1, 1) }; g.At(1, 1) = 0;
        while (!pila.empty()) {
            int v = pila.back(), x = v % g.L, y = v / g.L;
            int ord[4] = { 0, 2, 1, 3 };
            if (r.P(0.35f)) std::swap(ord[0], ord[2]);
            if (r.P(0.5f)) std::swap(ord[0], ord[1]);
            for (int i = 3; i > 1; i--) std::swap(ord[i], ord[r.I(2, i)]);
            bool mosso = false;
            for (int d : ord) {
                int nx = x + DX[d] * 2, ny = y + DY[d] * 2;
                if (!g.Dentro(nx, ny) || nx < 1 || ny < 1 || nx > g.L - 2 || ny > g.A - 2 || g.At(nx, ny) == 0) continue;
                g.At(x + DX[d], y + DY[d]) = 0; g.At(nx, ny) = 0; pila.push_back(Idx(nx, ny)); mosso = true; break;
            }
            if (!mosso) pila.pop_back();
        }
        for (int y = 1; y < g.A - 1; y++) for (int x = 1; x < g.L - 1; x++)
            if (g.At(x, y) == 1 && ((x % 2 == 0 && y % 2 == 1) || (x % 2 == 1 && y % 2 == 0)) && r.P(x % 2 == 0 ? 0.16f : 0.07f)) g.At(x, y) = 0;
        cella = (1080.0f - HUD - 24) / g.A;
        oy = HUD + 12;
        startX = 1; startY = g.A / 2 | 1; if (startY % 2 == 0) startY--;
        uscitaX = g.L - 2; uscitaY = (r.I(0, H - 1)) * 2 + 1;
        // vicoli ciechi per i tesori, chiave nell'ultimo terzo
        std::vector<int> ciechi, liberi;
        for (int y = 1; y < g.A - 1; y++) for (int x = 1; x < g.L - 1; x++) {
            if (g.At(x, y)) continue;
            int n = 0; for (int k = 0; k < 4; k++) n += Libero(x + DX[k], y + DY[k]);
            if (x < 6) continue;
            if (n == 1) ciechi.push_back(Idx(x, y)); else liberi.push_back(Idx(x, y));
        }
        for (size_t i = ciechi.size(); i > 1; i--) std::swap(ciechi[i - 1], ciechi[r.I(0, (int)i - 1)]);
        for (size_t i = liberi.size(); i > 1; i--) std::swap(liberi[i - 1], liberi[r.I(0, (int)i - 1)]);
        ogg.clear();
        int kx = -1;
        for (int v : ciechi) if (v % g.L > g.L * 2 / 3 && !(v % g.L == uscitaX && v / g.L == uscitaY)) { kx = v; break; }
        if (kx < 0) for (int v : liberi) if (v % g.L > g.L * 2 / 3) { kx = v; break; }
        if (kx >= 0) ogg.push_back({ kx % g.L, kx / g.L, 0 });
        int nt = std::max(0, std::min(30, IntDi(Liv(), "tesori", 6)));
        for (int v : ciechi) { if ((int)ogg.size() > nt) break; if (v == kx) continue; ogg.push_back({ v % g.L, v / g.L, 1 + r.I(0, 3) }); }
        // nidi: caselle accanto a una parete, lontani dalla partenza
        nidi.clear();
        int nn = std::max(0, std::min(30, IntDi(Liv(), "nidi", 8)));
        for (int v : liberi) {
            if ((int)nidi.size() >= nn) break;
            int x = v % g.L, y = v / g.L;
            if (x < 10) continue;
            bool vicino = false; for (auto& n : nidi) if (std::abs(n.first - x) < 6) vicino = true;
            if (vicino) continue;
            nidi.push_back({ x, y });
        }
        tNidi.assign(nidi.size(), 0);
        for (size_t i = 0; i < tNidi.size(); i++) tNidi[i] = 1.5f + (float)i;
        chiave = false; olio = NumDi(Liv(), "olio", 140); nati = 0;
        Rinasci();
        PreparaMuri();
    }
    void Rinasci() override {
        eroe = Mobile{}; eroe.x = startX; eroe.y = startY; eroe.d = -1; latoSparo = 0;
        // dopo una vita persa si riparte da dove si era arrivati (di stanza in stanza)
        cre.clear(); raggi.clear();
        lampi = std::max(0, IntDi(Gen(), "lampi", 1));
        tLampo = 0; tPausa = 1.5f;
        camX = std::max(0.0f, std::min(g.L * cella - 1920, PosM(eroe).x - 1920 * 0.42f));
    }
    void Riprendi(int x, int y) { startX = x; startY = y; }

    // ---------------- gioco ----------------
    Vector2 Mondo(float x, float y) const { return { (x + 0.5f) * cella, oy + (y + 0.5f) * cella }; }
    Vector2 PosM(const Mobile& m) const { Vector2 p = m.Pos(1, { 0, 0 }); return Mondo(p.x - 0.5f, p.y - 0.5f); }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        tSparo -= dt; tAvviso -= dt;
        if (tLampo > 0) tLampo -= dt;
        if (tPausa > 0) tPausa -= dt;
        float olio0 = olio;
        olio = std::max(0.0f, olio - dt);
        if (olio0 > 0 && olio <= 0) { Suona("se_olio"); Scritta2("L'OLIO E' FINITO!", { 960, 480 }, Hex(0xffb04a), 48, 2.0f); }
        int chiesta = DirDaPad(p, -1);
        bool spara = p.fuoco;
        if (chiesta == 0) latoSparo = 0; else if (chiesta == 2) latoSparo = 2;
        if (eroe.d < 0) {
            if (chiesta >= 0 && !(spara && (chiesta == 0 || chiesta == 2)) && Libero(eroe.x + DX[chiesta], eroe.y + DY[chiesta])) { eroe.d = chiesta; eroe.t = 0; }
        } else if (chiesta == Opposta(eroe.d)) { eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; eroe.d = chiesta; eroe.t = 1 - eroe.t; }
        if (eroe.d >= 0) {
            eroe.t += NumDi(Gen(), "velocitaEroe", 5.4f) * vel * dt;
            if (eroe.t >= 1) {
                eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; eroe.t = 0;
                if (chiesta >= 0 && !(spara && (chiesta == 0 || chiesta == 2)) && Libero(eroe.x + DX[chiesta], eroe.y + DY[chiesta])) eroe.d = chiesta; else eroe.d = -1;
                // punto di ripartenza: ogni 12 caselle verso destra
                if (eroe.x % 12 == 1 && eroe.x > startX && eroe.y % 2 == 1) Riprendi(eroe.x, eroe.y);
            }
        }
        Vector2 pe = PosM(eroe);
        // sparo
        if (spara && tSparo <= 0 && olio > 0 && raggi.size() < 2) {
            raggi.push_back({ pe.x + (latoSparo == 0 ? 1 : -1) * cella * 0.4f, eroe.Cy(), latoSparo == 0 ? 1 : -1 });
            tSparo = 0.3f; Suona("se_raggio");
        }
        for (auto& r : raggi) {
            r.x += r.dir * 30 * cella * dt;
            int cx = (int)std::floor(r.x / cella);
            if (!Libero(cx, r.y)) { r.dir = 0; continue; }
            for (auto& c : cre) {
                if (c.nascita > 0) continue;
                Vector2 q = PosM(c.m);
                if (std::fabs(q.x - r.x) < cella * 0.5f && std::fabs(q.y - Mondo(0, (float)r.y).y) < cella * 0.5f) {
                    Colpisci(c); r.dir = 0; break;
                }
            }
        }
        raggi.erase(std::remove_if(raggi.begin(), raggi.end(), [](const Raggio& r) { return r.dir == 0; }), raggi.end());
        // lampo
        if (p.bombaP && lampi > 0) {
            lampi--; tLampo = 0.8f; tPausa = 2.5f; Suona("se_lampo"); Scuoti(0.5f);
            for (auto& c : cre) { Vector2 q = PosM(c.m); if (std::fabs(q.x - pe.x) < 1000) Colpisci(c); }
        }
        cre.erase(std::remove_if(cre.begin(), cre.end(), [](const Creatura& c) { return c.m.x < -50; }), cre.end());
        // oggetti
        for (auto& o : ogg) {
            if (o.x < 0 || o.x != eroe.Cx() || o.y != eroe.Cy()) continue;
            Vector2 q = Schermo(Mondo((float)o.x, (float)o.y));
            if (o.tipo == 0) { chiave = true; Suona("se_chiave"); Scritta2("LA CHIAVE D'ORO!", { q.x, q.y - 60 }, Hex(0xffe066), 44, 1.6f); }
            else { Suona("se_tesoro"); Punti(IntDi(Gen(), "puntiTesoro", 500) * o.tipo, q, Hex(0xffe066), 40); regista.Bersaglio(); }
            part.Esplosione(q, Hex(0xffd23a), 22, 260, 6, 0.6f);
            o.x = -1;
        }
        // nidi
        int maxc = std::max(0, std::min(12, IntDi(Liv(), "creature", 4)));
        int tipi = cfg.contains("creature") && cfg["creature"].is_array() && !cfg["creature"].empty() ? (int)cfg["creature"].size() : 1;
        for (size_t i = 0; i < nidi.size(); i++) {
            float dx = std::fabs(nidi[i].first - (float)eroe.x);
            if (dx > 16 || dx < 4) continue;
            tNidi[i] -= dt;
            if (tNidi[i] <= 0 && (int)cre.size() < maxc && tPausa <= 0) {
                Creatura c; c.m.x = nidi[i].first; c.m.y = nidi[i].second; c.el = nati % tipi; nati++;
                c.forma = std::max(0, std::min(3, IntDi(Elem("creature", c.el), "forma", c.el)));
                cre.push_back(c); Suona("se_nido");
                tNidi[i] = NumDi(Liv(), "uscita", 3) * (1.5f + caso.F());
            }
        }
        // creature
        int ex = eroe.Cx(), ey = eroe.Cy();
        auto Lib = [&](int x, int y) { return Libero(x, y); };
        for (auto& c : cre) {
            if (c.nascita > 0) { c.nascita -= dt; continue; }
            const json& cj = Elem("creature", c.el);
            c.m.vel = NumDi(Gen(), "velocitaEroe", 5.4f) * vel * NumDi(cj, "velocita", 75) / 100.0f * (0.85f + 0.15f * regista.sfida);
            float furbo = NumDi(cj, "furbizia", 0.55f);
            AvanzaMobile(g, c.m, dt, Lib, [&](Mobile& m) {
                int vietata = m.d >= 0 ? Opposta(m.d) : -1;
                if (caso.P(furbo) && std::abs(m.x - ex) < 20) { int d = VersoCasella(g, m.x, m.y, ex, ey, Lib, vietata); if (d >= 0) return d; }
                std::vector<int> ok; for (int d = 0; d < 4; d++) if (d != vietata && Lib(m.x + DX[d], m.y + DY[d])) ok.push_back(d);
                if (ok.empty()) return vietata;
                return ok[caso.I(0, (int)ok.size() - 1)];
            });
            if (c.m.d >= 0) c.vista = c.m.d;
            if (Vector2Distance(PosM(c.m), pe) < cella * 0.6f) { Suona("sa_morte"); part.Esplosione(Schermo(pe), Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        // uscita
        if (ex == uscitaX && ey == uscitaY) {
            if (chiave) {
                Suona("se_porta");
                int b = (int)olio * IntDi(Gen(), "puntiOlio", 20);
                punteggio += b; bonusLivello += b;
                Completa();
            } else if (tAvviso <= 0) { tAvviso = 2; Scritta2("SERVE LA CHIAVE D'ORO!", { 960, 480 }, Hex(0xffb04a), 46, 1.6f); }
        }
        regista.Osserva(dt, (float)eroe.x / g.L, (float)eroe.y / g.A, p.fuoco);
        Anima(dt);
    }
    void Colpisci(Creatura& c) {
        Vector2 q = Schermo(PosM(c.m));
        Suona("se_colpo");
        Punti(IntDi(Elem("creature", c.el), "punti", 50 + 30 * c.forma), q, Hex(0xffe066), 36);
        part.Esplosione(q, ColoreDi(Elem("creature", c.el), "colore", HexS(COL_C[c.forma])), 22, 280, 7, 0.6f);
        c.m.x = -100;
    }
    Vector2 Schermo(Vector2 m) const { return { m.x - camX, m.y }; }
    void Anima(float dt) override {
        float vuole = PosM(eroe).x - 1920 * 0.42f;
        vuole = std::max(0.0f, std::min(g.L * cella - 1920, vuole));
        camX += (vuole - camX) * std::min(1.0f, dt * 6);
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        int ex = eroe.Cx(), ey = eroe.Cy();
        // creature sulla stessa riga, in vista: spara
        for (auto& c : cre) {
            if (c.nascita > 0) continue;
            int cx = c.m.Cx(), cy = c.m.Cy();
            if (cy != ey || std::abs(cx - ex) > 9 || olio <= 0) continue;
            bool vista = true; int s = cx > ex ? 1 : -1;
            for (int x = ex + s; x != cx; x += s) if (!Libero(x, ey)) vista = false;
            if (!vista) continue;
            if (eroe.d < 0 || eroe.t > 0.85f) { p.x = (float)s; p.fuoco = true; p.fuocoP = true; return p; }
        }
        std::vector<int> peri(g.c.size(), 99);
        for (auto& c : cre) {
            auto d = g.Distanze(c.m.Cx(), c.m.Cy(), [&](int x, int y) { return Libero(x, y); });
            for (size_t i = 0; i < d.size(); i++) if (d[i] >= 0 && d[i] < 6) peri[i] = std::min(peri[i], d[i]);
        }
        if (peri[Idx(ex, ey)] <= 1 && lampi > 0) { p.bomba = p.bombaP = true; return p; }
        if (eroe.d >= 0 && eroe.t < 0.8f) { p.x = (float)DX[eroe.d]; p.y = (float)DY[eroe.d]; return p; }
        auto Passa = [&](int x, int y) { return Libero(x, y) && peri[Idx(x, y)] > 1; };
        auto dist = g.Distanze(ex, ey, Passa);
        int tx = uscitaX, ty = uscitaY, bv = 1 << 30;
        if (!chiave) for (auto& o : ogg) if (o.tipo == 0 && o.x >= 0) { tx = o.x; ty = o.y; }
        // un tesoro vicino lungo la strada
        for (auto& o : ogg) if (o.tipo > 0 && o.x >= 0) { int v = dist[Idx(o.x, o.y)]; if (v >= 0 && v < 7 && v < bv) { bv = v; tx = o.x; ty = o.y; } }
        int dir = VersoCasella(g, ex, ey, tx, ty, Passa);
        if (dir < 0) dir = VersoCasella(g, ex, ey, tx, ty, [&](int x, int y) { return Libero(x, y); });
        if (dir >= 0) { p.x = (float)DX[dir]; p.y = (float)DY[dir]; }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica(); PreparaMuri();
        if (!SfondoProprio()) DrawRectangle(0, 0, 1920, 1080, Hex(0x140c06));
        float wx = g.L * cella;
        DrawTexturePro(tMuri, { camX / wx * tMuri.width, 0, 1920 / wx * tMuri.width, (float)tMuri.height }, { 0, oy, 1920, g.A * cella }, { 0, 0 }, 0, WHITE);
        auto Vis = [&](float mx) { return mx - camX > -cella * 2 && mx - camX < 1920 + cella * 2; };
        for (auto& n : nidi) { Vector2 q = Schermo(Mondo((float)n.first, (float)n.second)); if (Vis(q.x + camX)) arcade::Sprite(tNido, q.x, q.y - cella * 0.42f, cella / 128.0f * 0.7f); }
        // porta d'uscita
        { Vector2 q = Schermo(Mondo((float)uscitaX, (float)uscitaY)); arcade::Sprite(tPorta[chiave ? 1 : 0], q.x, q.y - cella * 0.1f, cella / 192.0f * 1.15f); if (chiave) Bagliore(q.x, q.y, cella, Hex(0xffe066, 120)); }
        for (auto& o : ogg) {
            if (o.x < 0) continue;
            Vector2 q = Schermo(Mondo((float)o.x, (float)o.y));
            if (!Vis(q.x + camX)) continue;
            arcade::Sprite(o.tipo == 0 ? tChiave : tTesori[(o.tipo - 1) % 4], q.x, q.y + std::sin(tempo * 4 + o.x) * 4, cella / 128.0f * 0.85f);
        }
        for (auto& r : raggi) {
            float y = Mondo(0, (float)r.y).y;
            float x = r.x - camX;
            DrawLineEx({ x - r.dir * cella * 0.9f, y }, { x, y }, cella * 0.16f, Hex(0xfff0a0, 200));
            DrawLineEx({ x - r.dir * cella * 0.9f, y }, { x, y }, cella * 0.06f, WHITE);
            Bagliore(x, y, cella * 0.4f, Hex(0xffe066, 140));
        }
        for (size_t i = 0; i < cre.size(); i++) {
            const Creatura& c = cre[i];
            Vector2 q = Schermo(PosM(c.m));
            float sc = cella / 256.0f * 1.25f * (c.nascita > 0 ? 1 - c.nascita : 1);
            int fo = ((int)(tempo * 8) + (int)i) % 2;
            bool sx = c.vista == 2;
            if (!DisegnaGrafica(Elem("creature", c.el), q, cella * 0.95f, "corsa|fermo", tempo, sx))
                arcade::Sprite(tCre[c.el % 4][fo], q.x, q.y - cella * 0.08f, sc, 0, WHITE, sx);
        }
        // Sabina e la luce della lanterna
        Vector2 pe = Schermo(PosM(eroe));
        float sc = cella * 1.75f / 256.0f;
        bool sx = latoSparo == 2;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : tSparo > 0.15f ? "attacco" : eroe.d >= 0 ? "corsa" : "fermo";
        if (!EroeProprio({ pe.x, pe.y - cella * 0.3f }, cella * 1.5f, an, sx)) {
            Texture2D t = InMorte() ? tColpita : InFesta() ? tFesta : tSparo > 0.15f ? tSpara : eroe.d >= 0 ? tCorsa[((int)(tempo * 12)) % 8] : tFermo;
            arcade::Sprite(t, pe.x, pe.y + cella * 0.45f - (246 - 128) * sc, sc, 0, WHITE, sx);
        }
        // buio: piu' scuro lontano da Sabina, quasi nero senza olio
        float r0 = olio > 0 ? 520.0f : 300.0f;
        for (int k = 0; k < 24; k++) {
            float rr = r0 + k * 30;
            unsigned char a = (unsigned char)std::min(205, 8 + k * 9);
            DrawRing(pe, rr, rr + 31, 0, 360, 64, Hex(0x000000, a));
        }
        DrawRing(pe, r0 + 24 * 30, 2600, 0, 360, 64, Hex(0x000000, 205));
        DrawRectangle(0, 0, 1920, (int)oy, Hex(0x000000));
        if (tLampo > 0) DrawRectangle(0, 0, 1920, 1080, Hex(0xffffff, (unsigned char)(255 * tLampo / 0.8f)));
    }
    void HudExtra() override {
        Scritta("OLIO", 1180, 24, 22, Hex(0xffe9a0), -1);
        float tot = std::max(1.0f, NumDi(Liv(), "olio", 140));
        Rectangle bb = { 1180, 48, 220, 26 };
        DrawRectangleRounded(bb, 0.4f, 8, Hex(0x20202a));
        float k = std::max(0.0f, std::min(1.0f, olio / tot));
        DrawRectangleRounded({ bb.x + 3, bb.y + 3, (bb.width - 6) * k, bb.height - 6 }, 0.4f, 8, k > 0.25f ? Hex(0xffc23a) : Hex(0xff5a3a));
        Scritta("LAMPI " + std::to_string(lampi), 1440, 24, 24, Hex(0xffffff), -1);
        if (chiave) arcade::Sprite(tChiave, 1600, 46, 0.45f);
        else Scritta("CHIAVE ?", 1440, 62, 22, Hex(0xb0a080), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 4, 0.24f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaSepolcro() { return std::unique_ptr<GiocoArcade>(new Sepolcro()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaSepolcro() { return sala::CreaSepolcro(); }
}  // namespace arcade
