// ALI DI BRACE - ondate di uccelli di fuoco e la grande nave madre (genere degli uccelli spaziali, 1980).
// Gioco originale di Mario Petramale - Elvantis.
//
// Lo Scudo Celeste difende l'osservatorio della Luna Bianca. Arrivano a ondate le Scintille (piccoli uccelli di
// fuoco in formazione che scendono in picchiata), poi le Fenici, grandi e con le ali che si rompono a pezzi e
// ricrescono: solo un colpo al corpo le abbatte. Alla fine scende la Nave Madre del Re Brace: bisogna scavare
// un buco nel nastro che gira e nello scafo per colpire il Re dentro la cupola. Lo scudo protegge per un attimo,
// ma mentre e' acceso la nave sta ferma.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { SCINTILLA, FENICE, RE, NTIPI };
const char* NOMI_N[NTIPI] = { "Scintilla", "Fenice", "Re Brace" };
const char* COL_N[NTIPI] = { "#ff6a1a", "#ff3a6a", "#8a3ad8" };
const int PUNTI_N[NTIPI] = { 60, 300, 5000 };
constexpr int COL_M = 26;           // colonne della nave madre
constexpr float CELLA = 40;
constexpr float X0M = 960 - COL_M * CELLA / 2;

struct Ucc { int tipo = 0; float hx = 0, hy = 0, x = 0, y = 0, vx = 0, vy = 0, t = 0, fase = 0, tRicresce = 0; int stato = 0, alaS = 3, alaD = 3; bool via = false; int tiri = 0; };
struct Colpo { float x, y, vx, vy; };

class Brace : public Sala {
public:
    const char* Nome() const override { return "brace"; }
    std::string Titolo() const override { return "Ali di Brace"; }
    std::string NomeEroe() const override { return "Scudo Celeste"; }
    const char* Missione() const override { return "Ferma gli uccelli di fuoco e abbatti la Nave Madre del Re Brace!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra (o il mouse): muovi lo Scudo Celeste",
                 "Spazio / A / clic: spara (due colpi alla volta)",
                 "Z / X / B / clic destro: lo scudo! Protegge per un attimo, ma la nave sta ferma",
                 "Le Fenici si abbattono solo colpendo il corpo; la Nave Madre: buca il nastro e lo scafo e colpisci il Re" };
    }
    json GeneralePredefinito() const override {
        return { { "scafo", "#e8eef5" }, { "ali", "#3a6ad5" }, { "vetro", "#2ad8ff" }, { "velocitaEroe", 620 }, { "scudo", 1.6 }, { "ricarica", 5 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scafo", "Colore dello scafo"), Cn("ali", "Colore delle ali"), Cn("vetro", "Colore del vetro"),
                             N("velocitaEroe", "Velocita' (pixel al secondo)", 200, 1200, 10), N("scudo", "Durata dello scudo (secondi)", 0.3, 5, 0.1, "%.1f"),
                             N("ricarica", "Secondi prima di riusare lo scudo", 1, 20, 0.5, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Il Cielo della Luna Bianca", "Le Nubi di Cenere", "Il Vento Rovente", "La Notte delle Faville",
                                "Il Mare di Brace", "La Cometa Rossa", "Il Nido del Re", "Il Trono di Fuoco" };
        const char* cieli[8] = { "#1a1a4a", "#2a1a3a", "#3a1a2a", "#101030", "#2a0a1a", "#1a0a2a", "#2a1010", "#100510" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "scintille", 2 }, { "fenici", k == 0 ? 1 : 2 }, { "madre", 1 }, { "attacchi", std::max(0.5, 1.6 - 0.12 * k) },
                          { "tiri", std::max(0.4, 1.3 - 0.1 * k) }, { "discesa", 5 + 1.2 * k }, { "nastro", 60 + 10 * k }, { "cielo", cieli[k] },
                          { "velocita", 0.9 + 0.05 * k }, { "bonus", 2000 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("scintille", "Ondate di Scintille", 0, 5, 1), N("fenici", "Ondate di Fenici", 0, 5, 1), N("madre", "Nave Madre alla fine (0 = no, 1 = si')", 0, 1, 1),
                             N("attacchi", "Secondi fra una picchiata e l'altra", 0.2, 6, 0.1, "%.1f"), N("tiri", "Secondi fra un tiro e l'altro", 0.2, 6, 0.1, "%.1f"),
                             N("discesa", "Discesa della Nave Madre (pixel al secondo)", 0, 40, 0.5, "%.1f"), N("nastro", "Velocita' del nastro della Nave Madre", 0, 300, 5),
                             Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Le Scintille, le Fenici e il Re Brace nella Nave Madre.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 20000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "br_sparo", "Sparo" }, { "br_colpito", "Uccello abbattuto" }, { "br_ala", "Ala rotta" }, { "br_scudo", "Scudo" }, { "br_picchiata", "Picchiata" },
                 { "br_cella", "Pezzo della nave madre" }, { "br_re", "Re Brace colpito" }, { "br_tiro", "Tiro nemico" } };
    }
    void CreaSuoni() override {
        CreaSuono("br_sparo", 0.14f, [](float t) { return 0.18f * Onda(1, (1600 - 6000 * t) * t) * Inviluppo(t, 0, 0.14f, 2); });
        CreaSuono("br_colpito", 0.4f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.4f, 2) + 0.14f * Onda(3, (900 - 1500 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("br_ala", 0.18f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.18f, 3); });
        CreaSuono("br_scudo", 0.8f, [](float t) { return 0.2f * Onda(0, (300 + 40 * std::sin(t * 60)) * t) * Inviluppo(t, 0, 0.8f, 1.2f) + 0.1f * Onda(0, 600 * t) * Inviluppo(t, 0, 0.8f, 1.2f); });
        CreaSuono("br_picchiata", 0.6f, [](float t) { return 0.14f * Onda(1, (1400 - 1100 * t) * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("br_cella", 0.12f, [](float t) { return 0.2f * Onda(3, (500 - 800 * t) * t) * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("br_re", 2.0f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 2.0f, 1.4f) + 0.2f * Onda(0, (120 - 60 * t) * t) * Inviluppo(t, 0, 1.6f, 1.2f); });
        CreaSuono("br_tiro", 0.15f, [](float t) { return 0.1f * Onda(3, (700 - 1500 * t) * t) * Inviluppo(t, 0, 0.15f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Brace - Tema", 132, 8, "A4:1 C5:1 E5:1 A5:2 G5:1 E5:1 F5:2 E5:1 D5:1 C5:2 E5:2 D5:1 C5:1 B4:1 G4:1 A4:1 B4:1 C5:1 D5:1 E5:4",
                    "A3:1 C4:1 E4:1 C4:1 F3:1 A3:1 E3:1 G#3:1", "A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 E1:1 E2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Brace - Scintille", 160, 8, "E5:1 E5:1 G5:1 E5:1 A5:1 G5:1 E5:1 D5:1 C5:1 D5:1 E5:2 G4:2 A4:1 C5:1 E5:1 G5:1 F5:1 E5:1 D5:1 B4:1 C5:4",
                    "C4:1 E4:1 A3:1 C4:1 F3:1 A3:1 G3:1 B3:1", "C2:1 C3:1 A1:1 A2:1 F1:1 F2:1 G1:1 G2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Brace - Fenici", 120, 8, "D5:2 A5:2 G5:1 F5:1 E5:2 F5:1 G5:1 A5:2 D5:2 C5:2 Bb4:1 A4:1 G4:2 A4:1 Bb4:1 C5:1 E5:1 D5:4",
                    "D4:2 Bb3:2 C4:2 A3:2 D4:2 G3:2 A3:2 D4:2", "D2:1 A2:1 Bb1:1 F2:1 C2:1 G2:1 A1:1 E2:1", "K.h.S.h.K.hKS.hh"),
            Componi("Brace - Nave Madre", 148, 8, "E5:1 F5:1 E5:1 D#5:1 E5:1 B5:1 G5:1 E5:1 C6:2 B5:1 A5:1 G5:1 F#5:1 E5:2 B4:1 C5:1 D#5:1 F#5:1 A5:1 G5:1 F#5:1 D#5:1 E5:4",
                    "E4:1 G4:1 B4:1 G4:1 A3:1 C4:1 B3:1 D#4:1", "E2:1 E3:1 E2:1 E3:1 A1:1 A2:1 B1:1 B2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    float ex = 960, tScudo = 0, tRicarica = 0, tPicchiata = 2, tMadreTiro = 2;
    std::vector<Ucc> uccelli;
    std::vector<Colpo> miei, loro;
    std::vector<int> ondate;      // 0 scintille, 1 fenici, 2 nave madre
    int ondata = 0;
    float tAttesa = 0;
    // nave madre
    bool madre = false;
    float yM = 0, nastroX = 0, tRe = 0;
    unsigned char scafo[3][COL_M]{}, nastro[COL_M]{};
    Texture2D tNave{}, tScint[2]{}, tFen[2]{}, tAla[2]{}, tRe0{}, tCupola{};
    std::string firma;
    static constexpr float YE = 990;

    // ---------------- grafica ----------------
    static void DipingiScintilla(K& c, const std::string& col, int f) {
        float a = f ? -30.0f : 16.0f;
        for (int s = -1; s <= 1; s += 2) {
            Poli(c, { 64.0f + s * 10, 60, 64.0f + s * 56, 40 + a, 64.0f + s * 46, 66 + a * 0.4f, 64.0f + s * 58, 74 + a * 0.3f, 64.0f + s * 14, 76 }, col);
            Poli(c, { 64.0f + s * 14, 62, 64.0f + s * 40, 50 + a * 0.8f, 64.0f + s * 30, 68 }, "#ffd23a", false);
        }
        Alone(c, 64, 64, 40, "#ffb04a", 0.4f);
        Ovale(c, 64, 72, 14, 22, sh(col, -0.1f));
        Poli(c, { 56, 92, 64, 118, 72, 92 }, "#ffd23a");
        Tondo(c, 64, 48, 15, sh(col, 0.3f));
        Poli(c, { 60, 54, 64, 64, 68, 54 }, "#ffd23a");
        Occhi(c, 64, 44, 14, 6, 0, 0.6f, "#2a1a0a");
        Sopracciglia(c, 64, 36, 14, 8, 0.5f, "#5a1a0a");
    }
    static void DipingiFenice(K& c, const std::string& col) {   // corpo (le ali a parte)
        Alone(c, 64, 70, 50, "#ff8a4a", 0.45f);
        Poli(c, { 52, 100, 40, 150, 64, 124, 88, 150, 76, 100 }, "#ffd23a");
        Ovale(c, 64, 84, 22, 36, col);
        Ovale(c, 64, 92, 12, 20, "#ffd23a", 0, false);
        Tondo(c, 64, 42, 22, sh(col, 0.25f));
        Poli(c, { 56, 20, 50, 2, 64, 16, 78, 2, 72, 20 }, "#ffd23a");
        Poli(c, { 58, 50, 64, 66, 70, 50 }, "#ffb020");
        Occhi(c, 64, 38, 18, 8, 0, 0.6f, "#2a1a0a");
        Sopracciglia(c, 64, 26, 18, 12, 0.6f, "#5a0a0a");
        Lucido(c, 54, 30, 8, 5);
    }
    static void DipingiAla(K& c, const std::string& col, int f) {   // ala destra (si specchia per la sinistra), 3 pezzi
        float a = f ? -20.0f : 12.0f;
        Poli(c, { 4, 60, 60, 30 + a, 120, 18 + a * 1.4f, 108, 52 + a, 124, 60 + a * 0.6f, 96, 76, 4, 80 }, col);
        Poli(c, { 10, 64, 60, 42 + a, 100, 34 + a * 1.2f, 80, 64 }, "#ffd23a", false);
        for (int i = 1; i < 3; i++) Linea(c, i * 40.0f, 40 + a * 0.6f, i * 40.0f + 4, 78, 3, sh(col, -0.4f));
    }
    void PreparaGrafica() override {
        std::string sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xe8eef5))), al = Esa(ColoreDi(Gen(), "ali", Hex(0x3a6ad5))), ve = Esa(ColoreDi(Gen(), "vetro", Hex(0x2ad8ff)));
        std::string f = sc + al + ve;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xff6a1a)));
        if (f == firma && tCupola.id) return;
        firma = f;
        std::string c0 = Esa(ColoreDi(Elem("nemici", 0), "colore", Hex(0xff6a1a))), c1 = Esa(ColoreDi(Elem("nemici", 1), "colore", Hex(0xff3a6a))), c2 = Esa(ColoreDi(Elem("nemici", 2), "colore", Hex(0x8a3ad8)));
        Libera(tNave); tNave = mezzi::Quadro(192, 192, mezzi::CACCIA_STELLARE, { HexS(sc), HexS(al), HexS(ve) }, 90, 90, 0.94f, 180);      // vista dall'alto: punta verso l'alto
        auto T = [&](const std::string& a, const std::string& b, float f) { mezzi::Tinte t; t.corpo = HexS(a); t.ali = HexS(b); t.vetro = Color{ 255, 250, 200, 255 }; t.fase = f; return t; };
        for (int i = 0; i < 2; i++) { Libera(tScint[i]); tScint[i] = mezzi::Quadro(128, 128, mezzi::FENICE, T(c0, "#ffd860", (float)i * 0.8f), 62, 34, 0.98f); }
        for (int i = 0; i < 2; i++) {
            Libera(tFen[i]); tFen[i] = mezzi::Quadro(128, 160, mezzi::FENICE_CORPO, T(c1, "#ffc040", 0), 74, 44, 0.86f);
            Libera(tAla[i]); tAla[i] = mezzi::Quadro(128, 128, mezzi::ALA_FUOCO, T(c1, "#ffc040", 0.25f + 0.4f * i), 0, 90, 1.0f, 90);
        }
        Libera(tRe0); tRe0 = mezzi::Quadro(160, 160, mezzi::FENICE, T(c2, "#ffd23a", 0.1f), 66, 16, 0.98f);
        Libera(tCupola); tCupola = Dipinto(256, 160, [&](K& c) {
            c.beginPath(); c.arc(128, 150, 120, PI_F, 0); c.closePath();
            c.fillStyle(lg(0, 30, 0, 150, { "rgba(190,240,255,0.35)", "rgba(80,160,255,0.18)" })); c.fill();
            c.strokeStyle(V("#bff4ff")); c.lineWidth(6); c.stroke();
            Lucido(c, 80, 70, 26, 12, -0.6f, 0.5f);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        ondate.clear();
        int ns = std::max(0, IntDi(Liv(), "scintille", 2)), nf = std::max(0, IntDi(Liv(), "fenici", 2));
        for (int i = 0; i < ns; i++) ondate.push_back(0);
        for (int i = 0; i < nf; i++) ondate.push_back(1);
        if (IntDi(Liv(), "madre", 1)) ondate.push_back(2);
        if (ondate.empty()) ondate.push_back(0);
        ondata = 0;
        Rinasci();
        PreparaOndata();
    }
    void Rinasci() override {
        ex = 960; tScudo = 0; tRicarica = 0; miei.clear(); loro.clear(); tPicchiata = 2.5f;
        for (auto& u : uccelli) if (u.stato == 2) { u.stato = 0; u.y = -80; u.x = u.hx; }
    }
    void PreparaOndata() {
        uccelli.clear(); madre = false; tAttesa = 0;
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + ondata * 17 + 22);
        int tipo = ondate[ondata];
        if (tipo == 0) {
            for (int j = 0; j < 4; j++) for (int i = 0; i < 8; i++) {
                if (j == 0 && (i == 0 || i == 7)) continue;
                Ucc u; u.tipo = SCINTILLA; u.hx = 960 + (i - 3.5f) * 140; u.hy = HUD + 110 + j * 90; u.x = u.hx + (r.F() - 0.5f) * 600; u.y = -60 - r.F() * 400; u.fase = r.F() * TAU;
                uccelli.push_back(u);
            }
        } else if (tipo == 1) {
            for (int i = 0; i < 8; i++) { Ucc u; u.tipo = FENICE; u.hx = 960 + (i - 3.5f) * 200; u.hy = HUD + 140 + (i % 2) * 120; u.x = u.hx; u.y = -100 - i * 60; u.fase = r.F() * TAU; uccelli.push_back(u); }
        } else {
            madre = true; yM = HUD + 20; nastroX = 0; tRe = 0;
            for (int j = 0; j < 3; j++) for (int i = 0; i < COL_M; i++) scafo[j][i] = 1;
            for (int i = 0; i < COL_M; i++) nastro[i] = 1;
            for (int i = 0; i < 6; i++) { Ucc u; u.tipo = SCINTILLA; u.hx = 960 + (i - 2.5f) * 260; u.hy = HUD + 380; u.x = u.hx; u.y = -60 - i * 50; u.fase = r.F() * TAU; uccelli.push_back(u); }
        }
    }

    // ---------------- gioco ----------------
    bool Protetto() const { return tScudo > 0; }
    float YCupola() const { return yM + 120; }
    float YScafo(int j) const { return yM + 140 + j * 34.0f; }
    float YNastro() const { return yM + 250; }
    int CellaNastro(float x) const {
        float rel = Avvolgi(x - X0M - nastroX, COL_M * CELLA);
        return (int)(rel / CELLA) % COL_M;
    }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 620);
        tScudo = std::max(0.0f, tScudo - dt); tRicarica = std::max(0.0f, tRicarica - dt);
        // ---- lo Scudo Celeste ----
        if (!Protetto()) {
            float vx = p.x * ve;
            if (p.mouseMosso || p.clic) { float d = p.mouse.x - ex; if (std::fabs(d) > 8) vx = Clamp(d * 8, -ve, ve); }
            ex = Clamp(ex + vx * dt, 70.0f, 1850.0f);
        }
        if (p.fuocoP && miei.size() < 2 && !Protetto()) { miei.push_back({ ex, YE - 70, 0, -1500 }); Suona("br_sparo"); }
        if (p.bombaP && tRicarica <= 0 && tScudo <= 0) { tScudo = NumDi(Gen(), "scudo", 1.6f); tRicarica = tScudo + NumDi(Gen(), "ricarica", 5); Suona("br_scudo"); }
        // ---- i miei colpi ----
        for (auto& c : miei) {
            c.y += c.vy * dt;
            for (auto& u : uccelli) {
                if (u.via || (u.stato == 0 && u.y < HUD)) continue;
                float dx = c.x - u.x, dy = c.y - u.y;
                if (u.tipo == SCINTILLA) {
                    if (std::fabs(dx) < 40 && std::fabs(dy) < 34) { Abbatti(u); c.y = -100; break; }
                } else {
                    if (std::fabs(dy) > 50) continue;
                    if (std::fabs(dx) < 24) { Abbatti(u); c.y = -100; break; }
                    if (dx < -24 && dx > -24 - 40 * u.alaS && u.alaS > 0) { u.alaS--; u.tRicresce = 3; Suona("br_ala"); part.Esplosione({ c.x, c.y }, Hex(0xffb04a), 8, 200, 5, 0.4f); Punti(20, { c.x, c.y - 20 }, Hex(0xffffff), 24); c.y = -100; break; }
                    if (dx > 24 && dx < 24 + 40 * u.alaD && u.alaD > 0) { u.alaD--; u.tRicresce = 3; Suona("br_ala"); part.Esplosione({ c.x, c.y }, Hex(0xffb04a), 8, 200, 5, 0.4f); Punti(20, { c.x, c.y - 20 }, Hex(0xffffff), 24); c.y = -100; break; }
                }
            }
            if (madre && c.y > 0) ColpoMadre(c);
        }
        miei.erase(std::remove_if(miei.begin(), miei.end(), [](const Colpo& c) { return c.y < HUD; }), miei.end());
        // ---- gli uccelli ----
        float att = NumDi(Liv(), "attacchi", 1.4f) / (0.85f + 0.3f * regista.sfida);
        float tiri = NumDi(Liv(), "tiri", 1.0f) / (0.85f + 0.3f * regista.sfida);
        float ox = std::sin(tempo * 0.8f) * 110;
        tPicchiata -= dt;
        if (tPicchiata <= 0) {
            tPicchiata = att * (0.6f + 0.8f * caso.F());
            std::vector<int> pronti;
            for (size_t i = 0; i < uccelli.size(); i++) if (!uccelli[i].via && uccelli[i].stato == 1) pronti.push_back((int)i);
            if (!pronti.empty()) {
                Ucc& u = uccelli[pronti[caso.I(0, (int)pronti.size() - 1)]];
                u.stato = 2; u.t = 0; u.vx = (ex > u.x ? 1 : -1) * caso.F(60, 200); u.vy = u.tipo == FENICE ? 220.0f : 300.0f; u.tiri = 0; Suona("br_picchiata");
            }
        }
        for (auto& u : uccelli) {
            if (u.via) continue;
            float v = vel * NumDi(Elem("nemici", u.tipo), "velocita", 100) / 100.0f;
            u.t += dt;
            if (u.tipo == FENICE && (u.alaS < 3 || u.alaD < 3)) { u.tRicresce -= dt; if (u.tRicresce <= 0) { u.tRicresce = 3; if (u.alaS < 3) u.alaS++; else u.alaD++; } }
            float hx = u.hx + ox + (u.tipo == FENICE ? std::sin(tempo * 1.3f + u.fase) * 60 : 0), hy = u.hy + (u.tipo == FENICE ? std::cos(tempo * 1.7f + u.fase) * 40 : std::sin(tempo * 3 + u.fase) * 6);
            if (u.stato == 0) {   // entra e va al suo posto
                Vector2 d{ hx - u.x, hy - u.y }; float l = Vector2Length(d);
                float s = 700 * v * dt;
                if (l <= s) { u.x = hx; u.y = hy; u.stato = 1; } else { u.x += d.x / l * s; u.y += d.y / l * s + std::sin(u.t * 5) * 2; }
            } else if (u.stato == 1) { u.x = hx; u.y = hy; }
            else {   // picchiata a onde verso lo Scudo
                u.vx += Clamp(ex - u.x, -1.0f, 1.0f) * 420 * dt;
                u.vx = Clamp(u.vx, -360.0f, 360.0f);
                u.x += (u.vx + std::sin(u.t * 4 + u.fase) * 180) * v * dt;
                u.y += u.vy * v * dt;
                if (u.y > HUD + 200 && u.tiri < (u.tipo == FENICE ? 1 : 2) && u.t > 0.4f + u.tiri * tiri) { u.tiri++; Spara(u.x, u.y + 30); }
                if (u.y > 1140) { u.stato = 0; u.y = -80; u.x = u.hx + ox; }
            }
            // contatto con lo Scudo
            float rr = u.tipo == FENICE ? 40.0f : 34.0f;
            if (std::fabs(u.x - ex) < rr + 36 && std::fabs(u.y - (YE - 20)) < rr + 20) {
                if (Protetto()) Abbatti(u);
                else { Schianto(); return; }
            }
        }
        // tiri anche dalla formazione (pochi)
        if (caso.P(dt / (tiri * 3.5f))) {
            std::vector<int> f; for (size_t i = 0; i < uccelli.size(); i++) if (!uccelli[i].via && uccelli[i].stato == 1) f.push_back((int)i);
            if (!f.empty()) { Ucc& u = uccelli[f[caso.I(0, (int)f.size() - 1)]]; Spara(u.x, u.y + 30); }
        }
        uccelli.erase(std::remove_if(uccelli.begin(), uccelli.end(), [](const Ucc& u) { return u.via; }), uccelli.end());
        // ---- nave madre ----
        if (madre) {
            yM += NumDi(Liv(), "discesa", 6) * vel * dt;
            nastroX = Avvolgi(nastroX + NumDi(Liv(), "nastro", 60) * vel * dt, COL_M * CELLA);
            tMadreTiro -= dt;
            if (tMadreTiro <= 0) { tMadreTiro = tiri * 1.2f; Spara(X0M + caso.F() * COL_M * CELLA, YNastro() + 30); }
            if (YNastro() + 40 > YE - 70) { Schianto(); return; }
            tRe += dt;
        }
        // ---- i loro colpi ----
        for (auto& c : loro) {
            c.x += c.vx * dt; c.y += c.vy * dt;
            if (std::fabs(c.x - ex) < 34 && std::fabs(c.y - (YE - 20)) < 44) {
                if (Protetto()) c.y = 2000;
                else { Schianto(); return; }
            }
        }
        loro.erase(std::remove_if(loro.begin(), loro.end(), [](const Colpo& c) { return c.y > 1100; }), loro.end());
        // ---- ondata finita? ----
        if (!madre && uccelli.empty()) {
            tAttesa += dt;
            if (tAttesa > 1.0f) {
                if (ondata + 1 >= (int)ondate.size()) { Completa(); return; }
                ondata++; PreparaOndata(); Scritta2(ondate[ondata] == 2 ? "ARRIVA LA NAVE MADRE!" : ondate[ondata] == 1 ? "LE FENICI!" : "LE SCINTILLE!", { 960, 520 }, Hex(0xffd23a), 56, 1.8f);
            }
        }
        regista.Osserva(dt, ex / 1920, 0.9f, p.fuoco);
    }
    void Spara(float x, float y) {
        float v = 520 * Velocita();
        float dx = ex - x, dy = YE - y;
        float l = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
        loro.push_back({ x, y, dx / l * v * 0.35f, v });
        Suona("br_tiro");
    }
    void ColpoMadre(Colpo& c) {
        float yN = YNastro();
        if (c.x < X0M || c.x > X0M + COL_M * CELLA) {
            if (c.y < yN + 30 && c.y > yM && (c.x > X0M - 120 && c.x < X0M + COL_M * CELLA + 120)) c.y = -100;   // le ali della nave
            return;
        }
        if (c.y < yN + 30 && c.y > yN - 4) {
            int k = CellaNastro(c.x);
            if (nastro[k]) { nastro[k] = 0; c.y = -100; Suona("br_cella"); Punti(10, { c.x, yN + 10 }, Hex(0xffffff), 22); part.Esplosione({ c.x, yN + 15 }, Hex(0x9a5ad8), 8, 160, 5, 0.4f); return; }
        }
        int col = (int)((c.x - X0M) / CELLA);
        for (int j = 2; j >= 0; j--) {
            float y = YScafo(j);
            if (c.y < y + 34 && c.y > y && scafo[j][col]) { scafo[j][col] = 0; c.y = -100; Suona("br_cella"); part.Esplosione({ c.x, y + 17 }, Hex(0xff8a4a), 8, 160, 5, 0.4f); return; }
        }
        if (c.y < YCupola() + 30 && c.y > YCupola() - 30) {
            if (std::fabs(c.x - 960) < 46) {
                // il Re e' colpito!
                c.y = -100; madre = false;
                Suona("br_re"); Scuoti(1.0f);
                for (int i = 0; i < 6; i++) part.Esplosione({ 960 + Vis(-400, 400), YScafo(1) + Vis(-60, 60) }, i % 2 ? Hex(0xffd23a) : Hex(0x9a5ad8), 30, 500, 8, 1.2f);
                int pt = IntDi(Elem("nemici", RE), "punti", 5000) + (int)std::max(0.0f, 900 - YNastro()) * 5;
                Punti(pt, { 960, YCupola() - 60 }, Hex(0xffe066), 60);
                regista.Bersaglio();
                for (auto& u : uccelli) Abbatti(u);
                tAttesa = -1.0f;
            } else if (std::fabs(c.x - 960) < 130) c.y = -100;   // vetro della cupola
        }
    }
    void Abbatti(Ucc& u) {
        if (u.via) return;
        u.via = true;
        int pt = IntDi(Elem("nemici", u.tipo), "punti", PUNTI_N[u.tipo]);
        if (u.stato == 2) pt *= u.tipo == FENICE ? 1 + (int)std::max(0.0f, (900 - u.y) / 160) : 2;
        Punti(pt, { u.x, u.y - 40 }, Hex(0xffe066), u.tipo == FENICE ? 40.0f : 30.0f);
        part.Esplosione({ u.x, u.y }, ColoreDi(Elem("nemici", u.tipo), "colore", Hex(0xff6a1a)), u.tipo == FENICE ? 40 : 22, 420, 7, 0.7f);
        part.Esplosione({ u.x, u.y }, Hex(0xffd23a), 14, 300, 5, 0.6f);
        Suona("br_colpito");
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione({ ex, YE - 30 }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ ex, YE - 30 }, ColoreDi(Gen(), "ali", Hex(0x3a6ad5)), 30, 400, 7, 1.0f);
        Perdi();
    }
    void Anima(float dt) override { if (madre) nastroX = Avvolgi(nastroX + 40 * dt, COL_M * CELLA); }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        // pericoli vicini
        float minimo = 1e9f; float fuga = 0;
        for (auto& c : loro) {
            float t = (YE - 40 - c.y) / std::max(1.0f, c.vy);
            if (t < 0 || t > 0.9f) continue;
            float xa = c.x + c.vx * t;
            if (std::fabs(xa - ex) < 70 && t < minimo) { minimo = t; fuga = xa > ex ? -1.0f : 1.0f; }
        }
        for (auto& u : uccelli) if (u.stato == 2 && u.y > 640 && std::fabs(u.x - ex) < 140) { float t = (YE - u.y) / 300.0f; if (t < minimo) { minimo = t; fuga = u.x > ex ? -1.0f : 1.0f; } }
        if (minimo < 0.25f && tRicarica <= 0) { p.bomba = p.bombaP = true; return p; }
        if (minimo < 0.9f) {
            if ((ex < 140 && fuga < 0) || (ex > 1780 && fuga > 0)) fuga = -fuga;
            p.x = fuga; return p;
        }
        // il bersaglio
        float tx = ex; bool trovato = false;
        if (madre) {
            // scava sotto il Re: colonne 12-13 dello scafo, poi il nastro
            int col = -1;
            for (int j = 2; j >= 0 && col < 0; j--) for (int i = 12; i <= 13; i++) if (scafo[j][i]) { col = i; break; }
            if (col >= 0) {
                tx = X0M + col * CELLA + CELLA / 2;
                // il nastro sopra quella colonna deve avere il buco: altrimenti si spara al nastro
            } else tx = 960;
            trovato = true;
        } else {
            float best = 1e9f;
            for (auto& u : uccelli) {
                if (u.stato == 0 && u.y < HUD) continue;
                float d = std::fabs(u.x - ex) + (u.stato == 2 ? -300 : 0) + (1080 - u.y) * 0.2f;
                if (d < best) { best = d; tx = u.x; trovato = true; }
            }
        }
        if (trovato && std::fabs(tx - ex) > 10) p.x = Clamp((tx - ex) / 60, -1.0f, 1.0f);
        if (trovato && std::fabs(tx - ex) < 40) p.fuoco = p.fuocoP = miei.size() < 2 && ((int)(tempo * 10)) % 2 == 0;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x1a1a4a));
        if (!SfondoProprio()) {
            Nebulosa(Hex(0x05030f), cielo, Hex(0xff6a3a), 0, tempo);
            Stelle(0, -tempo * 40, tempo);
            // la Luna Bianca e l'osservatorio
            Pianeta(300, 1220, 420, Hex(0xd8dce4), 2, 4); Pianeta(1610, 330, 90, Hex(0xd87a4a), 4, 2 + livello);
        }
        // nave madre
        if (madre) {
            float yN = YNastro();
            // ali e corpo
            auto Ala3 = [&](float x0, float x1) { rlSetTexture(materia::Di(materia::METALLO).id); rlBegin(RL_QUADS); Color a = Hex(0x9a6ad0), b = Hex(0x4a2a78); float ya = YScafo(0) + 20, yb = YScafo(0) - 30, yc = YScafo(2) + 34; auto V = [&](float x, float y, Color c) { rlColor4ub(c.r, c.g, c.b, 255); rlTexCoord2f(x / 300, y / 300); rlVertex2f(x, y); }; if (x0 < x1) { V(x0, ya, a); V(x0, ya + 6, b); V(x1, yc, b); V(x1, yb, a); } else { V(x1, yb, a); V(x1, yc, b); V(x0, ya + 6, b); V(x0, ya, a); } rlEnd(); rlSetTexture(0); };
            Ala3(X0M - 160, X0M); Ala3(X0M + COL_M * CELLA + 160, X0M + COL_M * CELLA);
            materia::Lastra(materia::METALLO, { X0M - 20, yM + 60, COL_M * CELLA + 40, 90 }, Hex(0x8a5ac0), { 0, 0 }, 0.6f, 10, 0.5f);
            for (int i = 0; i < 12; i++) { Color l = ((int)(tempo * 4) + i) % 3 ? Hex(0xffd23a) : Hex(0xff5a3a); float x = X0M + 30 + i * 90; Bagliore(x, yM + 100, 34, ConAlfa(l, 0.7f)); DrawCircle((int)x, (int)(yM + 100), 7, Mescola(l, WHITE, 0.4f)); }
            // il Re nella cupola
            arcade::Sprite(tRe0, 960, YCupola() - 30 + std::sin(tempo * 3) * 4, 0.75f, std::sin(tempo * 2) * 5);
            arcade::Sprite(tCupola, 960, YCupola() - 40, 0.8f);
            // scafo a celle
            for (int j = 0; j < 3; j++) for (int i = 0; i < COL_M; i++) if (scafo[j][i]) {
                Rectangle r{ X0M + i * CELLA + 1, YScafo(j) + 1, CELLA - 2, 32 };
                Color c = j == 0 ? Hex(0x8a3ad8) : j == 1 ? Hex(0x7a2ac8) : Hex(0x6a2ab8);
                materia::Lastra(materia::METALLO, r, Mescola(c, WHITE, 0.25f), { i * 40.0f, j * 60.0f }, 0.35f, 4);
            }
            // il nastro che gira
            for (int i = 0; i < COL_M; i++) {
                if (!nastro[i]) continue;
                float x = X0M + Avvolgi(i * CELLA + nastroX, COL_M * CELLA);
                float w = std::min(CELLA - 2, X0M + COL_M * CELLA - x);
                DrawRectangleRounded({ x + 1, yN, w, 28 }, 0.3f, 4, Hex(0xff8a2a));
                if (x + CELLA > X0M + COL_M * CELLA) DrawRectangleRounded({ X0M, yN, CELLA - 2 - w, 28 }, 0.3f, 4, Hex(0xff8a2a));
                DrawRectangle((int)x + 6, (int)yN + 4, 8, 20, Hex(0xffd23a, 200));
            }
            DrawRectangle((int)X0M, (int)yN + 28, (int)(COL_M * CELLA), 6, Hex(0x2a0a3a));
        }
        // uccelli
        for (size_t i = 0; i < uccelli.size(); i++) {
            const Ucc& u = uccelli[i];
            if (DisegnaGrafica(Elem("nemici", u.tipo), { u.x, u.y }, u.tipo == FENICE ? 120.0f : 70.0f, u.stato == 2 ? "attacco|corsa" : "corsa|fermo", tempo, false)) continue;
            int f = ((int)(tempo * (u.stato == 2 ? 12 : 6)) + (int)i) % 2;
            if (u.tipo == SCINTILLA) arcade::Sprite(tScint[f], u.x, u.y, 0.66f, u.stato == 2 ? Clamp(u.vx * 0.06f, -30.0f, 30.0f) : 0);
            else {
                if (u.alaS > 0) { float w = u.alaS / 3.0f; DrawTexturePro(tAla[f], { 0, 0, -128.0f * w, 128 }, { u.x - 20 - 128 * w * 0.9f, u.y - 60, 128 * w * 0.9f, 115 }, { 0, 0 }, 0, WHITE); }
                if (u.alaD > 0) { float w = u.alaD / 3.0f; DrawTexturePro(tAla[f], { 0, 0, 128.0f * w, 128 }, { u.x + 20, u.y - 60, 128 * w * 0.9f, 115 }, { 0, 0 }, 0, WHITE); }
                arcade::Sprite(tFen[0], u.x, u.y + 10, 0.8f);
            }
        }
        // colpi
        for (auto& c : miei) LineaNeon({ c.x, c.y }, { c.x, c.y + 34 }, 5, Hex(0x9ff0ff));
        for (auto& c : loro) { Bagliore(c.x, c.y, 24, Hex(0xff8a3a, 220)); DrawCircleV({ c.x, c.y }, 7, Hex(0xffe0a0)); }
        // lo Scudo Celeste
        if (!InMorte()) {
            if (!EroeProprio({ ex, YE - 30 }, 100, InFesta() ? "festa" : "fermo")) {
                Scarico(ex - 13, YE + 14, 90, 54, 9, tempo); Scarico(ex + 13, YE + 14, 90, 54, 9, tempo + 3);
                arcade::Sprite(tNave, ex, YE - 30, 0.62f);
            }
            if (Protetto()) {
                float a = 0.5f + 0.3f * std::sin(tempo * 30);
                DrawCircleLinesV({ ex, YE - 30 }, 84, ConAlfa(Hex(0x9ff0ff), a)); DrawCircleLinesV({ ex, YE - 30 }, 80, ConAlfa(Hex(0x9ff0ff), a));
                Bagliore(ex, YE - 30, 110, ConAlfa(Hex(0x5ac8ff), 0.35f));
            }
        }
    }
    void HudExtra() override {
        Scritta("SCUDO", 430, 30, 22, Hex(0x9ff0ff), -1);
        float tot = NumDi(Gen(), "scudo", 1.6f) + NumDi(Gen(), "ricarica", 5);
        float pieno = tRicarica <= 0 ? 1.0f : 1 - tRicarica / std::max(0.1f, tot);
        DrawRectangleRounded({ 430, 56, 220, 18 }, 0.5f, 6, Hex(0x1a2a4a));
        DrawRectangleRounded({ 430, 56, 220 * pieno, 18 }, 0.5f, 6, tRicarica <= 0 ? Hex(0x5ad8ff) : Hex(0x3a6a9a));
        std::string o = "ONDATA " + std::to_string(ondata + 1) + " / " + std::to_string(ondate.size());
        Scritta(o, 1420, 46, 26, Hex(0xffd23a), 0);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tNave, x, y, 0.22f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaBrace() { return std::unique_ptr<GiocoArcade>(new Brace()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaBrace() { return sala::CreaBrace(); }
}  // namespace arcade
