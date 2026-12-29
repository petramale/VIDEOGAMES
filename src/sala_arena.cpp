// ARENA DEI MILLE ROBOT - sparatutto a due comandi in un'arena chiusa (genere "muovi di qua, spara di la'", 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Nova entra nell'Arena di Ferrovecchio: a ogni ondata decine di robot Bulloni le marciano contro, i Colossi
// indistruttibili vagano schiacciando chi trovano, i Piloni elettrici bloccano il passo e le Uova d'officina
// sfornano Ronzini che sparano scintille. In mezzo, la famiglia Sereni (nonno Ugo, mamma Lia e il piccolo Pino)
// aspetta di essere portata in salvo: ogni persona salvata nella stessa ondata vale di piu'.
// Ci si muove con le frecce e si spara col mouse (dove punta) oppure nella direzione in cui si cammina:
// tenendo premuto Z la mira resta ferma e Nova si sposta di lato sparando.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { BULLONE, COLOSSO, PILONE, UOVO, RONZINO, UMANO, NTIPI };
const char* NOMI_N[NTIPI] = { "Bullone", "Colosso", "Pilone elettrico", "Uovo d'officina", "Ronzino", "Famiglia Sereni" };
const char* COL_N[NTIPI] = { "#e84a3a", "#4aa85a", "#ffd23a", "#c85ad8", "#5ac8f0", "#ffb0c0" };
const int PUNTI_N[NTIPI] = { 100, 0, 25, 1000, 150, 1000 };
constexpr float X0 = 70, X1 = 1850, Y0 = 92 + 60, Y1 = 1040;

struct Rob { int tipo; float x, y, vx = 0, vy = 0, t = 0, tiro = 2, passo = 0; int chi = 0, nati = 0; bool via = false; };
struct Colpo { float x, y, vx, vy; bool nemico; bool via = false; };

class Arena : public Sala {
public:
    const char* Nome() const override { return "arena"; }
    std::string Titolo() const override { return "Arena dei Mille Robot"; }
    std::string NomeEroe() const override { return "Nova"; }
    const char* Missione() const override { return "Ferma l'ondata di robot e porta in salvo la famiglia Sereni!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta: muovi Nova nell'arena",
                 "Mouse: punta dove sparare (clic o Spazio per sparare)",
                 "Senza mouse: Spazio / A spara dove cammini; tieni Z / B per tenere ferma la mira",
                 "Tocca le persone della famiglia per salvarle. I Colossi non si abbattono: i colpi li spingono via" };
    }
    json GeneralePredefinito() const override {
        return { { "tuta", "#e8f0f8" }, { "visiera", "#3ad0e0" }, { "capelli", "#f0a030" }, { "velocitaEroe", 430 }, { "cadenza", 9 }, { "premioMax", 5000 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("tuta", "Colore della tuta di Nova"), Cn("visiera", "Colore della visiera"), Cn("capelli", "Colore dei capelli"),
                             N("velocitaEroe", "Velocita' di Nova", 200, 900, 10), N("cadenza", "Colpi al secondo", 2, 20, 1),
                             N("premioMax", "Premio massimo per una persona salvata", 1000, 20000, 500) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[12] = { "Ondata 1 - Il cancello", "Ondata 2 - I primi Colossi", "Ondata 3 - Il campo dei Piloni", "Ondata 4 - Le Uova",
                                 "Ondata 5 - Marcia veloce", "Ondata 6 - Schiacciasassi", "Ondata 7 - Scintille", "Ondata 8 - Il recinto",
                                 "Ondata 9 - Mille Bulloni", "Ondata 10 - L'officina", "Ondata 11 - Il gran caos", "Ondata 12 - Il cuore dell'Arena" };
        const char* neon[12] = { "#3ad0e0", "#5af07a", "#ffd23a", "#d85af0", "#ff7a3a", "#5a8aff", "#ff5a8a", "#8af0d0", "#f0f05a", "#ff9a3a", "#c0a0ff", "#ff3a3a" };
        const int bul[12] = { 20, 24, 30, 28, 42, 34, 34, 48, 70, 36, 56, 64 };
        const int col[12] = { 0, 4, 2, 3, 3, 8, 4, 6, 4, 5, 8, 7 };
        const int pil[12] = { 5, 6, 18, 8, 10, 8, 12, 25, 10, 12, 15, 16 };
        const int uov[12] = { 0, 0, 0, 3, 1, 1, 4, 2, 1, 6, 4, 5 };
        for (int k = 0; k < 12; k++)
            a.push_back({ { "nome", nomi[k] }, { "bulloni", bul[k] }, { "colossi", col[k] }, { "piloni", pil[k] }, { "uova", uov[k] }, { "umani", 3 + k / 3 },
                          { "passo", 80 + 8 * k }, { "tiri", std::max(0.9, 2.4 - 0.12 * k) }, { "neon", neon[k] }, { "pavimento", "#141428" },
                          { "velocita", 1.0 + 0.04 * k }, { "bonus", 1000 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("bulloni", "Bulloni", 0, 200, 1), N("colossi", "Colossi", 0, 40, 1), N("piloni", "Piloni elettrici", 0, 80, 1),
                             N("uova", "Uova d'officina", 0, 20, 1), N("umani", "Persone da salvare", 0, 20, 1),
                             N("passo", "Velocita' dei Bulloni", 20, 300, 5), N("tiri", "Secondi fra le scintille dei Ronzini", 0.3, 8, 0.1, "%.1f"),
                             Cn("neon", "Colore del bordo"), Cn("pavimento", "Colore del pavimento") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Robot e famiglia", true, "Bulloni, Colossi, Piloni, Uova, Ronzini e la famiglia da salvare (i punti sono il primo premio).",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 50000, 10) }), NTIPI, NTIPI, "Robot"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ar_sparo", "Sparo di Nova" }, { "ar_robot", "Robot abbattuto" }, { "ar_salvo", "Persona salvata" }, { "ar_perso", "Persona schiacciata" },
                 { "ar_spinta", "Colosso spinto" }, { "ar_uovo", "Ronzino sfornato" }, { "ar_scintilla", "Scintilla nemica" }, { "ar_entra", "Arrivo dei robot" } };
    }
    void CreaSuoni() override {
        CreaSuono("ar_sparo", 0.07f, [](float t) { return 0.08f * Onda(2, (1800 - 12000 * t) * t) * Inviluppo(t, 0, 0.07f, 2); });
        CreaSuono("ar_robot", 0.25f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.25f, 2.4f) + 0.08f * Onda(1, (300 - 500 * t) * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("ar_salvo", 0.5f, [](float t) { static const float m[] = { 784, 988, 1175, 1568 }; int n = std::min(3, (int)(t * 8)); return 0.15f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.4f); });
        CreaSuono("ar_perso", 0.6f, [](float t) { return 0.14f * Onda(1, (440 - 500 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("ar_spinta", 0.12f, [](float t) { return 0.14f * Onda(0, (140 - 200 * t) * t) * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("ar_uovo", 0.3f, [](float t) { return 0.1f * Onda(3, (300 + 2400 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("ar_scintilla", 0.1f, [](float t) { return 0.06f * Rumore() * Inviluppo(t, 0, 0.1f, 2) + 0.05f * Onda(2, 2200 * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("ar_entra", 0.9f, [](float t) { return 0.12f * Onda(1, (120 + 600 * t) * t) * Inviluppo(t, 0, 0.9f, 1.1f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Arena - Cancelli d'acciaio", 132, 8, "A4:1 C5:1 E5:1 A5:1 G5:1 E5:1 D5:1 E5:1 C5:2 A4:2 B4:1 C5:1 D5:1 E5:1 F5:1 E5:1 D5:1 B4:1 A4:4",
                    "A2:2 F2:2 C3:2 G2:2 A2:2 F2:2 D3:2 E3:2", "A0:1 A1:1 F0:1 F1:1 C1:1 C2:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Arena - Mille passi di ferro", 150, 8, "E5:1 E5:1 G5:1 E5:1 A5:1 G5:1 E5:1 D5:1 C5:1 D5:1 E5:2 B4:2 E5:1 G5:1 B5:1 A5:1 G5:1 F#5:1 E5:1 D#5:1 E5:4",
                    "E3:2 C3:2 A2:2 B2:2 E3:2 C3:2 A2:2 B2:2", "E1:1 E2:1 C1:1 C2:1 A0:1 A1:1 B0:1 B1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Arena - Corri, Nova", 164, 8, "D5:1 F5:1 A5:1 F5:1 D5:1 A4:1 Bb4:1 C5:1 D5:2 C5:1 Bb4:1 A4:2 G4:2 F4:1 A4:1 C5:1 F5:1 E5:1 C5:1 A4:1 C#5:1 D5:4",
                    "D3:2 Bb2:2 F2:2 A2:2 D3:2 Bb2:2 C3:2 A2:2", "D1:1 D2:1 Bb0:1 Bb1:1 F0:1 F1:1 A0:1 A1:1", "KhKhShKhKhKhShKh", 3, 1),
            Componi("Arena - Il cuore dell'officina", 176, 8, "C5:1 Eb5:1 G5:1 C6:1 B5:1 G5:1 Ab5:1 G5:1 F5:1 Eb5:1 D5:1 F5:1 Eb5:2 C5:2 G4:1 C5:1 Eb5:1 G5:1 Ab5:1 G5:1 F5:1 D5:1 C5:4",
                    "C3:1 Eb3:1 Ab2:1 C3:1 F2:1 Ab2:1 G2:1 B2:1", "C1:1 C2:1 Ab0:1 Ab1:1 F0:1 F1:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Rob> rob;
    std::vector<Colpo> colpi;
    float px = 960, py = 600, mira = 0, tSparo = 0, ultimoX = 1, ultimoY = 0, entrata = 0;
    int salvatiOnda = 0;
    bool aSinistra = false, cammina = false;
    Texture2D tCorsa[8]{}, tFermo{}, tFam[3][4]{}, tBul[2]{}, tCol[2]{}, tUovo{}, tRonz[2]{};
    std::string firma;

    Persona Nova() const {
        Persona p;
        p.maglia = Esa(ColoreDi(Gen(), "tuta", Hex(0xe8f0f8))); p.pantaloni = sh(p.maglia, -0.25f);
        p.cappello = "visiera"; p.coloreCappello = Esa(ColoreDi(Gen(), "visiera", Hex(0x3ad0e0)));
        p.capelli = Esa(ColoreDi(Gen(), "capelli", Hex(0xf0a030))); p.stileCapelli = 1; p.ciglia = true; p.occhi = "#3a8a5a";
        p.cintura = "#3a3a4a"; p.scarpe = "#3a3a4a"; p.guanti = "#3ad0e0"; p.oggetto = "blaster";
        return p;
    }
    Persona Famiglia(int k) const {
        Persona p;
        if (k == 0) { p.capelli = "#d8d8d8"; p.stileCapelli = 3; p.baffi = true; p.maglia = "#8a6a4a"; p.gilet = "#5a4a3a"; p.pantaloni = "#4a4a5a"; p.oggetto = "bastone"; p.cappello = "basco"; p.coloreCappello = "#5a5a7a"; }
        else if (k == 1) { p.capelli = "#7a3a1a"; p.stileCapelli = 2; p.ciglia = true; p.maglia = "#e85a8a"; p.pantaloni = "#3a5a9a"; p.occhi = "#5a3a1a"; }
        else { p.capelli = "#f0c040"; p.stileCapelli = 3; p.maglia = "#5ad05a"; p.pantaloni = "#3a6aa8"; p.grosso = 0.85f; p.cappello = "berretto"; p.coloreCappello = "#e84a3a"; }
        return p;
    }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string f = Esa(ColoreDi(Gen(), "tuta", Hex(0xe8f0f8))) + Esa(ColoreDi(Gen(), "visiera", Hex(0x3ad0e0))) + Esa(ColoreDi(Gen(), "capelli", Hex(0xf0a030)));
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xc8c8d8)));
        if (f == firma && tFermo.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xc8c8d8))); };
        Persona n = Nova();
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, n, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, n, 0, 0); });
        for (int k = 0; k < 3; k++) {
            Persona p = Famiglia(k);
            for (int i = 0; i < 4; i++) { Libera(tFam[k][i]); tFam[k][i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 4.0f); }); }
        }
        for (int fr = 0; fr < 2; fr++) {
            Libera(tBul[fr]); tBul[fr] = Dipinto(160, 160, [&](K& c) {   // robot squadrato con una visiera gialla
                std::string b = C(BULLONE);
                float g = fr ? 10.0f : -10.0f;
                Rett(c, 48 + g, 118, 22, 36, 6, sh(b, -0.35f)); Rett(c, 90 - g, 118, 22, 36, 6, sh(b, -0.35f));
                Rett(c, 26, 56, 18, 54, 8, sh(b, -0.2f)); Rett(c, 116, 56, 18, 54, 8, sh(b, -0.2f));
                Rett(c, 38, 44, 84, 80, 16, b);
                Rett(c, 50, 16, 60, 38, 12, sh(b, 0.1f));
                Rett(c, 56, 26, 48, 14, 7, "#2a1a1a"); Rett(c, 60 + (fr ? 18 : 0), 29, 22, 8, 4, "#ffe04a", false);
                Tondo(c, 80, 84, 12, sh(b, -0.3f)); Tondo(c, 80, 84, 5, "#ffe04a", false);
                Linea(c, 80, 16, 80, 4, 4, "#3a3a4a"); Tondo(c, 80, 4, 4, "#ffe04a", false);
                Lucido(c, 56, 56, 14, 6);
            });
            Libera(tCol[fr]); tCol[fr] = Dipinto(224, 224, [&](K& c) {   // gigante verde a spalle larghe
                std::string b = C(COLOSSO);
                float g = fr ? 12.0f : -12.0f;
                Rett(c, 62 + g, 160, 36, 56, 10, sh(b, -0.4f)); Rett(c, 126 - g, 160, 36, 56, 10, sh(b, -0.4f));
                Ovale(c, 112, 116, 78, 60, b);
                Tondo(c, 34, 96, 30, sh(b, -0.15f)); Tondo(c, 190, 96, 30, sh(b, -0.15f));
                Rett(c, 10, 110, 34, 80, 14, sh(b, -0.25f)); Rett(c, 180, 110, 34, 80, 14, sh(b, -0.25f));
                Rett(c, 82, 34, 60, 48, 14, sh(b, 0.1f));
                Rett(c, 88, 50, 48, 14, 6, "#1a1a1a"); Tondo(c, 100 + (fr ? 24 : 0), 57, 6, "#ff3a2a", false);
                for (int i = 0; i < 3; i++) Rett(c, 80, 112 + i * 18, 64, 8, 4, sh(b, -0.3f), false);
                Lucido(c, 72, 88, 22, 10);
            });
            Libera(tRonz[fr]); tRonz[fr] = Dipinto(128, 128, [&](K& c) {   // piccolo disco volante con antenna
                std::string b = C(RONZINO);
                Ovale(c, 64, 74, 52, 18, sh(b, -0.2f));
                Ovale(c, 64, 64, 30, 24, b);
                Ovale(c, 64, 60, 18, 12, "#e0f8ff");
                Linea(c, 64, 40, 64 + (fr ? 10 : -10), 14, 3, "#3a3a4a"); Tondo(c, 64 + (fr ? 10 : -10), 14, 6, fr ? "#ff5a3a" : "#ffe04a", false);
                for (int i = 0; i < 5; i++) Tondo(c, 24 + i * 20, 76, 5, (i + fr) % 2 ? "#ffe04a" : "#ffffff", false);
                Lucido(c, 52, 54, 8, 4);
            });
        }
        Libera(tUovo); tUovo = Dipinto(192, 192, [&](K& c) {   // uovo d'officina a spicchi
            std::string b = C(UOVO);
            Ovale(c, 96, 100, 70, 82, b);
            for (int i = -2; i <= 2; i++) { c.beginPath(); c.ellipse(96, 100, std::fabs((float)i) * 22 + 6, 82, 0, 0, 2 * PI_F); c.strokeStyle(V(sh(b, -0.3f))); c.lineWidth(4); c.stroke(); }
            Rett(c, 26, 92, 140, 16, 6, "#3a3a4a"); for (int i = 0; i < 6; i++) Tondo(c, 40 + i * 22, 100, 5, "#ffe04a", false);
            Lucido(c, 70, 50, 20, 12);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 36);
        rob.clear(); colpi.clear(); salvatiOnda = 0;
        auto Fuori = [&](float raggio) { for (int i = 0; i < 40; i++) { Vector2 q{ r.F(X0 + 40, X1 - 40), r.F(Y0 + 40, Y1 - 40) }; if (std::hypot(q.x - 960, q.y - 600) > raggio) return q; } return Vector2{ X0 + 60, Y0 + 60 }; };
        auto Metti = [&](int tipo, int n, float raggio) { for (int i = 0; i < n; i++) { Rob b; b.tipo = tipo; Vector2 q = Fuori(raggio); b.x = q.x; b.y = q.y; b.t = r.F(0, 3); b.tiro = r.F(1, 3); b.chi = i % 3; b.passo = r.F(0, 1); b.vx = r.F(-1, 1); b.vy = r.F(-1, 1); rob.push_back(b); } };
        Metti(PILONE, IntDi(Liv(), "piloni", 5), 280);
        Metti(UMANO, IntDi(Liv(), "umani", 3), 200);
        Metti(COLOSSO, IntDi(Liv(), "colossi", 0), 420);
        Metti(UOVO, IntDi(Liv(), "uova", 0), 500);
        Metti(BULLONE, IntDi(Liv(), "bulloni", 15), 380);
        Rinasci();
    }
    void Rinasci() override {
        px = 960; py = 600; colpi.clear(); entrata = 0.6f; mira = 0; ultimoX = 1; ultimoY = 0;
        for (auto& b : rob) {   // chi e' troppo vicino al centro viene spinto via
            if (b.tipo == UMANO || b.via) continue;
            float dx = b.x - px, dy = b.y - py, d = std::hypot(dx, dy);
            if (d < 360) { if (d < 1) { dx = 1; d = 1; } b.x = Clamp(px + dx / d * 380, X0 + 30, X1 - 30); b.y = Clamp(py + dy / d * 380, Y0 + 30, Y1 - 30); }
        }
        rob.erase(std::remove_if(rob.begin(), rob.end(), [](const Rob& b) { return b.tipo == RONZINO; }), rob.end());
        Suona("ar_entra");
    }
    void StatoExtra(json& j) const override { (void)j; }

    int Cattivi() const { int n = 0; for (auto& b : rob) if (!b.via && (b.tipo == BULLONE || b.tipo == UOVO || b.tipo == RONZINO)) n++; return n; }
    int Umani() const { int n = 0; for (auto& b : rob) if (!b.via && b.tipo == UMANO) n++; return n; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vv = Velocita() * (0.85f + 0.3f * regista.sfida);
        if (entrata > 0) { entrata -= dt; }
        // ---- Nova ----
        float ve = NumDi(Gen(), "velocitaEroe", 430);
        Vector2 m{ p.x, p.y }; float lm = Vector2Length(m); if (lm > 1) m = Vector2Scale(m, 1 / lm);
        px = Clamp(px + m.x * ve * dt, X0 + 24, X1 - 24); py = Clamp(py + m.y * ve * dt, Y0 + 30, Y1 - 10);
        cammina = lm > 0.2f;
        if (cammina && !p.bomba) { ultimoX = m.x; ultimoY = m.y; }
        if (std::fabs(m.x) > 0.2f && !p.bomba) aSinistra = m.x < 0;
        if (p.mouseMosso || p.clic) mira = std::atan2(p.mouse.y - (py - 50), p.mouse.x - px);
        else if (!p.bomba) mira = std::atan2(ultimoY, ultimoX);
        if (p.mouseMosso || p.clic) aSinistra = std::cos(mira) < 0;
        // ---- spari ----
        tSparo -= dt;
        int miei = 0; for (auto& c : colpi) if (!c.nemico) miei++;
        if ((p.fuoco || p.clic) && tSparo <= 0 && miei < 8) {
            tSparo = 1.0f / std::max(1.0f, NumDi(Gen(), "cadenza", 9));
            float sp = 1500;
            colpi.push_back({ px + std::cos(mira) * 40, py - 50 + std::sin(mira) * 40, std::cos(mira) * sp, std::sin(mira) * sp, false });
            Suona("ar_sparo");
        }
        // ---- robot ----
        float passo = NumDi(Liv(), "passo", 70), tiri = NumDi(Liv(), "tiri", 2.4f);
        bool fermi = entrata > 0;
        std::vector<Rob> nuovi;
        for (size_t i = 0; i < rob.size(); i++) {
            Rob& b = rob[i];
            if (b.via) continue;
            b.t += dt;
            float v = vv * NumDi(Elem("nemici", b.tipo), "velocita", 100) / 100.0f;
            float dx = px - b.x, dy = (py - 40) - b.y, d = std::max(1.0f, std::hypot(dx, dy));
            switch (b.tipo) {
            case BULLONE: {   // a scatti, sempre piu' veloci
                if (fermi) break;
                b.passo += dt * (2.2f + 0.04f * b.t);
                if (b.passo >= 1) { b.passo -= 1; float s = passo * v * (1 + std::min(1.5f, b.t * 0.025f)) * 0.42f; b.x += Clamp(dx, -s, s); b.y += Clamp(dy, -s, s); }
                break;
            }
            case COLOSSO: {   // vaga a linee dritte e cerca le persone
                if (fermi) break;
                b.tiro -= dt;
                if (b.tiro <= 0) {
                    b.tiro = caso.F(1.2f, 2.6f);
                    const Rob* u = nullptr; float bd = 700;
                    for (auto& h : rob) if (!h.via && h.tipo == UMANO) { float e = std::hypot(h.x - b.x, h.y - b.y); if (e < bd) { bd = e; u = &h; } }
                    float tx = u ? u->x - b.x : (caso.P(0.4f) ? dx : caso.F(-1, 1)), ty = u ? u->y - b.y : (caso.P(0.4f) ? dy : caso.F(-1, 1));
                    if (std::fabs(tx) > std::fabs(ty)) { b.vx = tx > 0 ? 1.0f : -1.0f; b.vy = 0; } else { b.vx = 0; b.vy = ty > 0 ? 1.0f : -1.0f; }
                }
                b.x += b.vx * 70 * v * dt; b.y += b.vy * 70 * v * dt;
                if (b.x < X0 + 50 || b.x > X1 - 50) b.vx = -b.vx;
                if (b.y < Y0 + 60 || b.y > Y1 - 20) b.vy = -b.vy;
                b.x = Clamp(b.x, X0 + 50, X1 - 50); b.y = Clamp(b.y, Y0 + 60, Y1 - 20);
                for (auto& h : rob) if (!h.via && h.tipo == UMANO && std::hypot(h.x - b.x, h.y - b.y) < 70) {
                    h.via = true; Suona("ar_perso");
                    part.Esplosione({ h.x, h.y - 40 }, Hex(0xff5a8a), 16, 220, 6, 0.6f);
                    Scritta2("OH NO!", { h.x, h.y - 120 }, Hex(0xff8aa0), 30, 0.8f);
                }
                break;
            }
            case UMANO: {   // passeggia spaventata
                b.tiro -= dt;
                if (b.tiro <= 0) { b.tiro = caso.F(0.8f, 2.2f); float a = caso.F(0, 2 * PI_F); b.vx = std::cos(a); b.vy = std::sin(a); }
                b.x += b.vx * 60 * dt; b.y += b.vy * 60 * dt;
                if (b.x < X0 + 30 || b.x > X1 - 30) b.vx = -b.vx;
                if (b.y < Y0 + 40 || b.y > Y1 - 10) b.vy = -b.vy;
                b.x = Clamp(b.x, X0 + 30, X1 - 30); b.y = Clamp(b.y, Y0 + 40, Y1 - 10);
                b.passo += dt * 6;
                if (std::hypot(b.x - px, b.y - py) < 70) {
                    b.via = true; salvatiOnda++;
                    int pr = std::min(IntDi(Gen(), "premioMax", 5000), IntDi(Elem("nemici", UMANO), "punti", 1000) * salvatiOnda);
                    Punti(pr, { b.x, b.y - 120 }, Hex(0xffe066), 34);
                    part.Esplosione({ b.x, b.y - 40 }, Hex(0xffe0f0), 18, 260, 5, 0.6f);
                    Suona("ar_salvo");
                }
                break;
            }
            case UOVO: {   // gira largo e sforna Ronzini
                if (fermi) break;
                b.x += std::cos(b.t * 0.6f + b.chi) * 120 * v * dt; b.y += std::sin(b.t * 0.45f + b.chi * 2) * 90 * v * dt;
                b.x = Clamp(b.x, X0 + 60, X1 - 60); b.y = Clamp(b.y, Y0 + 60, Y1 - 30);
                b.tiro -= dt;
                if (b.tiro <= 0 && b.nati < 4) {
                    b.tiro = caso.F(3, 5); b.nati++;
                    Rob r; r.tipo = RONZINO; r.x = b.x; r.y = b.y; r.tiro = caso.F(1, 2); r.vx = caso.F(-200, 200); r.vy = caso.F(-200, 200);
                    nuovi.push_back(r); Suona("ar_uovo");
                    part.Esplosione({ b.x, b.y }, ColoreDi(Elem("nemici", UOVO), "colore", Hex(0xc85ad8)), 10, 200, 5, 0.4f);
                }
                break;
            }
            case RONZINO: {   // si avvicina con inerzia e spara scintille
                Rob& r = b;
                float voluto = d > 380 ? 1.0f : -0.4f;
                r.vx += (dx / d * 260 * voluto * v - r.vx) * std::min(1.0f, dt * 1.5f) + std::sin(r.t * 3 + i) * 40 * dt;
                r.vy += (dy / d * 260 * voluto * v - r.vy) * std::min(1.0f, dt * 1.5f) + std::cos(r.t * 2.4f + i) * 40 * dt;
                r.x = Clamp(r.x + r.vx * dt, X0 + 30, X1 - 30); r.y = Clamp(r.y + r.vy * dt, Y0 + 30, Y1 - 30);
                r.tiro -= dt;
                if (r.tiro <= 0 && !fermi) {
                    r.tiro = tiri * caso.F(0.8f, 1.3f);
                    float tt = d / 520; float ax = px + m.x * ve * tt * 0.5f - r.x, ay = (py - 40) + m.y * ve * tt * 0.5f - r.y, l = std::max(1.0f, std::hypot(ax, ay));
                    colpi.push_back({ r.x, r.y, ax / l * 520 * v, ay / l * 520 * v, true }); Suona("ar_scintilla");
                }
                break;
            }
            default: break;
            }
            if (b.tipo != UMANO && !b.via && !fermi) {
                float r = b.tipo == COLOSSO ? 62.0f : b.tipo == PILONE ? 34.0f : b.tipo == UOVO ? 56.0f : 40.0f;
                if (std::hypot(b.x - px, (b.y - (b.tipo == PILONE || b.tipo == UOVO || b.tipo == RONZINO ? 0 : 40)) - (py - 40)) < r + 20) { Schianto(); return; }
            }
        }
        rob.insert(rob.end(), nuovi.begin(), nuovi.end());
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.x += c.vx * dt; c.y += c.vy * dt;
            if (c.x < X0 || c.x > X1 || c.y < Y0 - 40 || c.y > Y1 + 20) { c.via = true; continue; }
            if (c.nemico) { if (!fermi && std::hypot(c.x - px, c.y - (py - 50)) < 30) { c.via = true; Schianto(); return; } continue; }
            for (auto& e : colpi) if (!e.via && e.nemico && std::hypot(e.x - c.x, e.y - c.y) < 26) { e.via = true; c.via = true; Punti(25, { e.x, e.y }, Hex(0xa8f0ff), 20); break; }
            if (c.via) continue;
            for (auto& b : rob) {
                if (b.via || b.tipo == UMANO) continue;
                float cy = b.tipo == BULLONE ? b.y - 40 : b.tipo == COLOSSO ? b.y - 60 : b.y;
                float r = b.tipo == COLOSSO ? 66.0f : b.tipo == UOVO ? 58.0f : b.tipo == PILONE ? 34.0f : 44.0f;
                if (std::hypot(b.x - c.x, cy - c.y) < r) {
                    c.via = true;
                    if (b.tipo == COLOSSO) {   // indistruttibile: lo si spinge
                        float l = std::max(1.0f, std::hypot(c.vx, c.vy));
                        b.x = Clamp(b.x + c.vx / l * 14, X0 + 50, X1 - 50); b.y = Clamp(b.y + c.vy / l * 14, Y0 + 60, Y1 - 20);
                        part.Esplosione({ c.x, c.y }, Hex(0xffffff), 4, 140, 3, 0.25f); Suona("ar_spinta");
                    } else Colpisci(b);
                    break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        rob.erase(std::remove_if(rob.begin(), rob.end(), [](const Rob& b) { return b.via; }), rob.end());
        regista.Osserva(dt, px / 1920, py / 1080, p.fuoco);
        if (Cattivi() == 0) { Completa(); return; }
    }
    void Colpisci(Rob& b) {
        b.via = true;
        Color col = ColoreDi(Elem("nemici", b.tipo), "colore", Hex(0xe84a3a));
        Vector2 q{ b.x, b.tipo == BULLONE ? b.y - 40 : b.y };
        part.Esplosione(q, col, b.tipo == UOVO ? 34 : 16, b.tipo == UOVO ? 420.0f : 280.0f, 6, 0.6f);
        part.Esplosione(q, Hex(0xffe04a), 6, 200, 4, 0.4f);
        Suona("ar_robot");
        int pt = IntDi(Elem("nemici", b.tipo), "punti", PUNTI_N[b.tipo]);
        if (pt > 0) Punti(pt, { q.x, q.y - 50 }, Hex(0xffe066), b.tipo == UOVO ? 34.0f : 22.0f);
        if (b.tipo == UOVO) Scuoti(0.3f);
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione({ px, py - 50 }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ px, py - 50 }, ColoreDi(Gen(), "visiera", Hex(0x3ad0e0)), 30, 400, 7, 1.0f);
        Suona("ar_robot");
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        Vector2 io{ px, py - 40 };
        // mira: il cattivo piu' vicino (o la scintilla piu' vicina)
        const Rob* t = nullptr; float bt = 1e9f;
        for (auto& b : rob) {
            if (b.via || b.tipo == UMANO || b.tipo == COLOSSO) continue;
            float cy = b.tipo == BULLONE ? b.y - 40 : b.y;
            float d = std::hypot(b.x - io.x, cy - io.y) * (b.tipo == PILONE ? 2.5f : b.tipo == RONZINO ? 0.6f : 1.0f);
            if (d < bt) { bt = d; t = &b; }
        }
        Vector2 bers{ px + 100, py - 50 };
        if (t) bers = { t->x + t->vx * 0.1f, (t->tipo == BULLONE ? t->y - 40 : t->y) + t->vy * 0.1f };
        for (auto& c : colpi) if (c.nemico && std::hypot(c.x - io.x, c.y - io.y) < 200) { bers = { c.x + c.vx * 0.08f, c.y + c.vy * 0.08f }; break; }
        p.mouse = bers; p.mouseMosso = true; p.fuoco = true; p.fuocoP = true;
        // movimento: campo di forze
        Vector2 dir{ 0, 0 };
        const Rob* u = nullptr; float bu = 1e9f;
        for (auto& b : rob) if (!b.via && b.tipo == UMANO) { float d = std::hypot(b.x - io.x, b.y - io.y); if (d < bu) { bu = d; u = &b; } }
        if (u) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ u->x - io.x, u->y - 40 - io.y }), 1.2f));
        else if (t && bt > 420) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ t->x - io.x, t->y - io.y }), 0.6f));
        else dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ 960 - io.x, 600 - io.y }), std::hypot(960 - io.x, 600 - io.y) > 200 ? 0.5f : 0.0f));
        for (auto& b : rob) {
            if (b.via || b.tipo == UMANO) continue;
            float cy = b.tipo == BULLONE ? b.y - 40 : b.tipo == COLOSSO ? b.y - 50 : b.y;
            Vector2 rel{ io.x - b.x, io.y - cy }; float d = Vector2Length(rel);
            float raggio = b.tipo == COLOSSO ? 300.0f : b.tipo == PILONE ? 150.0f : b.tipo == RONZINO ? 260.0f : 230.0f;
            if (d < raggio && d > 1) dir = Vector2Add(dir, Vector2Scale(rel, (b.tipo == COLOSSO ? 3.0f : 2.2f) * (raggio - d) / raggio / d));
        }
        for (auto& c : colpi) if (c.nemico) {
            Vector2 rel{ io.x - c.x, io.y - c.y }; float d = Vector2Length(rel);
            if (d < 360 && Vector2DotProduct(rel, { c.vx, c.vy }) > 0) { Vector2 lat = Vector2Normalize({ -c.vy, c.vx }); if (Vector2DotProduct(lat, rel) < 0) lat = Vector2Negate(lat); float miss = std::fabs(Vector2DotProduct(lat, rel)); if (miss < 90) dir = Vector2Add(dir, Vector2Scale(lat, 3.0f * (1.2f - miss / 90))); }
        }
        if (px < X0 + 160) dir.x += (X0 + 160 - px) / 80; if (px > X1 - 160) dir.x -= (px - (X1 - 160)) / 80;
        if (py < Y0 + 160) dir.y += (Y0 + 160 - py) / 80; if (py > Y1 - 120) dir.y -= (py - (Y1 - 120)) / 80;
        float L = Vector2Length(dir); if (L > 1) dir = Vector2Scale(dir, 1 / L);
        if (L < 0.15f) dir = { 0, 0 };
        p.x = dir.x; p.y = dir.y;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color neon = ColoreDi(Liv(), "neon", Hex(0x3ad0e0)), pav = ColoreDi(Liv(), "pavimento", Hex(0x141428));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, HUD, 1920, 1080 - HUD, Mescola(pav, BLACK, 0.3f), Mescola(pav, neon, 0.12f));
            for (float x = X0; x <= X1; x += 89) DrawLineEx({ x, Y0 - 40 }, { x, Y1 + 20 }, 2, ConAlfa(neon, 0.12f));
            for (float y = Y0 - 40; y <= Y1 + 20; y += 89) DrawLineEx({ X0, y }, { X1, y }, 2, ConAlfa(neon, 0.12f));
            for (int i = 0; i < 6; i++) { float x = X0 + 150 + i * 320; DrawCircleV({ x, (Y0 + Y1) / 2 }, 6, ConAlfa(neon, 0.25f)); }
            // le tribune in fondo (sopra)
            for (int i = 0; i < 40; i++) { float x = 30 + i * 48; DrawCircleV({ x, (float)HUD + 26 }, 14, ConAlfa(Mescola(neon, BLACK, 0.6f), 0.6f)); }
        }
        float lamp = 0.6f + 0.4f * std::sin(tempo * 4);
        DrawRectangleLinesEx({ X0 - 14, Y0 - 54, X1 - X0 + 28, Y1 - Y0 + 76 }, 6, ConAlfa(neon, 0.9f));
        for (int i = 0; i < 4; i++) Bagliore(i % 2 ? X1 : X0, i / 2 ? Y1 + 20 : Y0 - 54, 40, ConAlfa(neon, 0.5f * lamp));
        // ombre
        for (auto& b : rob) { float r = b.tipo == COLOSSO ? 64.0f : b.tipo == UOVO ? 48.0f : 30.0f; DrawEllipse((int)b.x, (int)(b.tipo == RONZINO || b.tipo == UOVO || b.tipo == PILONE ? b.y + 50 : b.y + 4), r, r * 0.3f, ConAlfa(BLACK, 0.3f)); }
        if (!InMorte()) DrawEllipse((int)px, (int)py + 4, 34, 10, ConAlfa(BLACK, 0.35f));
        // dall'alto in basso, per non coprire male
        std::vector<const Rob*> ord; for (auto& b : rob) ord.push_back(&b);
        std::sort(ord.begin(), ord.end(), [](const Rob* a, const Rob* b) { return a->y < b->y; });
        bool eroeFatto = false;
        for (const Rob* pb : ord) {
            const Rob& b = *pb;
            if (!eroeFatto && b.y > py) { DisegnaNova(); eroeFatto = true; }
            float cy = b.tipo == BULLONE ? b.y - 40 : b.tipo == COLOSSO ? b.y - 60 : b.tipo == UMANO ? b.y - 42 : b.y;
            float apparso = entrata > 0 ? 1 - entrata : 1;
            if (DisegnaGrafica(Elem("nemici", b.tipo), { b.x, cy }, b.tipo == COLOSSO ? 130 : 80, "corsa", tempo, false)) continue;
            Color col = ColoreDi(Elem("nemici", b.tipo), "colore", Hex(0xffd23a));
            switch (b.tipo) {
            case BULLONE: arcade::Sprite(tBul[((int)(b.t * 6 + b.chi)) % 2], b.x, cy, 0.55f * (b.tipo == UMANO ? 1 : apparso)); break;
            case COLOSSO: arcade::Sprite(tCol[((int)(b.t * 3)) % 2], b.x, cy, 0.62f); break;
            case PILONE: {
                float pul = 0.8f + 0.2f * std::sin(tempo * 6 + b.x);
                Bagliore(b.x, b.y, 50 * pul, ConAlfa(col, 0.45f));
                int lati = 3 + (livello + b.chi) % 4;
                DrawPoly({ b.x, b.y }, lati, 30 * pul, tempo * 60 + b.x, Mescola(col, BLACK, 0.2f));
                DrawPolyLinesEx({ b.x, b.y }, lati, 30 * pul, tempo * 60 + b.x, 4, Mescola(col, WHITE, 0.5f));
                DrawPoly({ b.x, b.y }, lati, 12 * pul, -tempo * 90, Mescola(col, WHITE, 0.6f));
                break;
            }
            case UOVO: { float s = 0.6f + 0.04f * std::sin(tempo * 8 + b.chi); Bagliore(b.x, b.y, 80, ConAlfa(col, 0.25f)); arcade::Sprite(tUovo, b.x, b.y, s, std::sin(b.t * 2) * 10); break; }
            case RONZINO: arcade::Sprite(tRonz[((int)(b.t * 8)) % 2], b.x, b.y, 0.6f, b.vx * 0.04f); break;
            case UMANO: {
                arcade::Sprite(tFam[b.chi][((int)b.passo) % 4], b.x, cy, 0.36f, 0, WHITE, b.vx < 0);
                float a = 0.5f + 0.5f * std::sin(tempo * 5 + b.x);
                Scritta("AIUTO!", b.x, cy - 66, 18, ConAlfa(Hex(0xffe0f0), a), 0);
                break;
            }
            }
        }
        if (!eroeFatto) DisegnaNova();
        for (auto& c : colpi) {
            if (c.nemico) { Bagliore(c.x, c.y, 18, Hex(0xff5a3a, 200)); DrawPoly({ c.x, c.y }, 4, 9, tempo * 720, Hex(0xffe0a0)); }
            else { float l = std::max(1.0f, std::hypot(c.vx, c.vy)); LineaNeon({ c.x - c.vx / l * 30, c.y - c.vy / l * 30 }, { c.x, c.y }, 4, Hex(0x8af8ff)); }
        }
    }
    void DisegnaNova() {
        if (InMorte()) return;
        if (EroeProprio({ px, py - 50 }, 100, InFesta() ? "festa" : cammina ? "corsa" : "fermo")) return;
        const Texture2D& tx = cammina ? tCorsa[((int)(tempo * 12)) % 8] : tFermo;
        arcade::Sprite(tx, px, py - 46, 0.4f, 0, WHITE, aSinistra);
        // il mirino
        Vector2 m{ px + std::cos(mira) * 90, py - 50 + std::sin(mira) * 90 };
        DrawRing(m, 10, 13, 0, 360, 24, Hex(0x8af8ff, 200));
    }
    void HudExtra() override {
        Scritta("SALVATI", 430, 24, 22, Hex(0xffb0c0), -1);
        Scritta(std::to_string(salvatiOnda) + "   (restano " + std::to_string(Umani()) + ")", 430, 52, 26, WHITE, -1);
        Scritta("ROBOT", 1260, 24, 22, Hex(0xff8a5a), -1);
        Scritta(std::to_string(Cattivi()), 1260, 52, 26, WHITE, -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y, 0.16f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaArena() { return std::unique_ptr<GiocoArcade>(new Arena()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaArena() { return sala::CreaArena(); }
}  // namespace arcade
