// IL BRUCO DI ROVO - nell'orto un bruco a segmenti scende fra i funghi (genere del millepiedi nel giardino, 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// Lo gnomo Spruzzino difende l'orto col suo spruzzino. Il Bruco di Rovo, tutto spine, scende riga dopo riga e gira
// quando trova un fungo o il bordo: ogni pezzo colpito diventa un fungo e il bruco si spezza in due, con una testa
// nuova. Il Ragnetto saltella vicino allo gnomo e mangia i funghi, la Pulce cade a piombo seminando funghi, lo
// Scorpione avvelena i funghi e chi li tocca si tuffa giu' dritto. Si gioca col mouse o con le frecce.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { BRUCO, RAGNO, PULCE, SCORPIONE, NTIPI };
const char* NOMI_N[NTIPI] = { "Bruco di Rovo", "Ragnetto", "Pulce", "Scorpione" };
const char* COL_N[NTIPI] = { "#5cc04a", "#8a3ad8", "#b8703a", "#ff8a2a" };
const int PUNTI_N[NTIPI] = { 10, 300, 200, 1000 };
constexpr int GC = 30, GR = 15;
constexpr float CE = 64, OX = 0, OY = HUD + 4;
constexpr int ZONA = 11;   // prima riga della zona dello gnomo

struct Seg { int c = 0, r = 0, tc = 0, tr = 0, dir = 1, vdir = 1; float t = 1; bool testa = false, tuffo = false, via = false; };
struct Bestia { int tipo; float x, y, vx, vy, t; int vita; bool via = false; };

class Rovo : public Sala {
public:
    const char* Nome() const override { return "rovo"; }
    std::string Titolo() const override { return "Il Bruco di Rovo"; }
    std::string NomeEroe() const override { return "Spruzzino"; }
    const char* Missione() const override { return "Ferma il Bruco di Rovo prima che arrivi in fondo all'orto!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Mouse (o frecce / levetta): muovi lo gnomo Spruzzino nella sua parte di orto",
                 "Clic / Spazio / A: spruzza (tieni premuto per spruzzare di continuo)",
                 "Ogni pezzo del bruco colpito diventa un fungo; le teste valgono di piu'",
                 "Il Ragnetto vale di piu' se lo colpisci da vicino; i funghi viola fanno tuffare il bruco" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#3a6ad5" }, { "cappello", "#d8342a" }, { "velocitaEroe", 760 }, { "puntiTesta", 100 }, { "puntiFungo", 1 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore della maglia"), Cn("cappello", "Colore del cappello"), N("velocitaEroe", "Velocita' (pixel al secondo)", 200, 1500, 10),
                             N("puntiTesta", "Punti per una testa", 0, 2000, 5), N("puntiFungo", "Punti per un fungo spazzato via", 0, 100, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "L'Orto di Primavera", "Le Fragole", "I Cavoli", "La Serra", "Il Frutteto",
                                 "L'Orto d'Autunno", "La Zucca Gigante", "Il Roveto", "La Notte nell'Orto", "Il Re dei Bruchi" };
        const char* terre[10] = { "#3a2a1a", "#3a2418", "#2a2a18", "#1a2a28", "#2a2010", "#3a2010", "#30200a", "#1a1a10", "#101020", "#2a1018" };
        const char* funghi[10] = { "#e84a8a", "#ff5a3a", "#ffb02a", "#3ab8e8", "#d84ad8", "#ff8a2a", "#e8d82a", "#5ad84a", "#8a8aff", "#ff3a5a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "segmenti", std::min(16, 10 + k / 2) }, { "velBruco", 6 + 0.45 * k }, { "funghi", 30 + 3 * k },
                          { "ragni", std::max(3.0, 8.0 - 0.5 * k) }, { "pulci", 5 + k / 2 }, { "scorpioni", k < 2 ? 0 : 1 }, { "teste", k < 3 ? 0 : std::min(4, (k - 1) / 2) },
                          { "terra", terre[k] }, { "fungo", funghi[k] }, { "velocita", 0.9 + 0.04 * k }, { "bonus", 1000 + 400 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("segmenti", "Pezzi del bruco", 2, 30, 1), N("velBruco", "Velocita' del bruco (caselle al secondo)", 2, 20, 0.5, "%.1f"),
                             N("funghi", "Funghi all'inizio", 0, 200, 1), N("ragni", "Secondi fra un Ragnetto e l'altro", 1, 60, 0.5, "%.1f"),
                             N("pulci", "La Pulce arriva se nella zona ci sono meno funghi di", 0, 40, 1), N("scorpioni", "Scorpioni (0 = no, 1 = si')", 0, 1, 1),
                             N("teste", "Teste in piu' che arrivano dai lati", 0, 10, 1), Cn("terra", "Colore della terra"), Cn("fungo", "Colore dei funghi") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Bestiole", true, "Il Bruco di Rovo, il Ragnetto, la Pulce e lo Scorpione.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 5000, 5) }), NTIPI, NTIPI, "Bestiola"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ro_spruzzo", "Spruzzo" }, { "ro_pezzo", "Pezzo del bruco" }, { "ro_fungo", "Fungo colpito" }, { "ro_ragno", "Ragnetto" },
                 { "ro_pulce", "Pulce che cade" }, { "ro_scorpione", "Scorpione" }, { "ro_passi", "Passi del bruco" } };
    }
    void CreaSuoni() override {
        CreaSuono("ro_spruzzo", 0.08f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.08f, 2); });
        CreaSuono("ro_pezzo", 0.25f, [](float t) { return 0.24f * Onda(3, (700 - 1600 * t) * t) * Inviluppo(t, 0, 0.25f, 1.6f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("ro_fungo", 0.07f, [](float t) { return 0.12f * Onda(1, 900 * t) * Inviluppo(t, 0, 0.07f, 2); });
        CreaSuono("ro_ragno", 0.5f, [](float t) { return 0.12f * Onda(1, (500 + 300 * std::sin(t * 50)) * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("ro_pulce", 0.9f, [](float t) { return 0.12f * Onda(0, (1600 - 1300 * t) * t) * Inviluppo(t, 0, 0.9f, 1.1f); });
        CreaSuono("ro_scorpione", 0.6f, [](float t) { return 0.14f * Onda(3, (220 + 60 * std::sin(t * 30)) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("ro_passi", 0.06f, [](float t) { return 0.08f * Onda(3, 180 * t) * Inviluppo(t, 0, 0.06f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Rovo - Tema", 128, 8, "G4:1 B4:1 D5:1 G5:1 F#5:1 D5:1 E5:2 C5:1 E5:1 G5:1 E5:1 D5:2 B4:2 A4:1 C5:1 E5:1 C5:1 B4:1 D5:1 F#5:1 A5:1 G5:4",
                    "G3:1 B3:1 C4:1 E4:1 G3:1 B3:1 D4:1 F#4:1", "G1:1 G2:1 C2:1 C3:1 G1:1 G2:1 D2:1 D3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Rovo - Nell'orto", 144, 8, "E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:2 D5:1 E5:1 G5:1 E5:1 D5:2 A4:2 C5:1 D5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:4",
                    "C4:1 E4:1 A3:1 C4:1 F3:1 A3:1 G3:1 B3:1", "C2:1 C3:1 A1:1 A2:1 F1:1 F2:1 G1:1 G2:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Rovo - Funghi", 112, 8, "A4:1 C5:1 E5:2 D5:1 C5:1 B4:2 C5:1 D5:1 E5:1 A5:1 G#5:2 E5:2 F5:1 E5:1 D5:1 C5:1 B4:1 C5:1 D5:1 B4:1 A4:4",
                    "A3:2 E4:2 A3:2 E4:2 D4:2 A3:2 E4:2 A3:2", "A1:1 E2:1 A1:1 E2:1 D2:1 A1:1 E2:1 A1:1", "K.h.S.h.K.hKS.hh"),
            Componi("Rovo - Re dei bruchi", 164, 8, "D5:1 F5:1 A5:1 D6:1 C6:1 A5:1 F5:1 A5:1 Bb5:1 A5:1 G5:1 F5:1 E5:2 A4:2 D5:1 E5:1 F5:1 A5:1 G5:1 E5:1 C#5:1 E5:1 D5:4",
                    "D4:1 F4:1 A4:1 F4:1 Bb3:1 D4:1 A3:1 C#4:1", "D2:1 D3:1 D2:1 D3:1 Bb1:1 Bb2:1 A1:1 A2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    unsigned char fungo[GR][GC]{};    // 0 niente, 1..4 salute
    bool veleno[GR][GC]{};
    std::vector<Seg> seg;
    std::vector<Bestia> bestie;
    float ex = 960, ey = 1020, tRagno = 5, tPulce = 3, tScorp = 12, tTeste = 0, tPassi = 0;
    bool goccia = false; float gx = 0, gy = 0;
    int rimastiSeg = 0, testeExtra = 0;
    Texture2D tGnomo[3]{}, tTesta[2]{}, tCorpo{}, tFungo[2]{}, tRagno0[2]{}, tPulce0{}, tScorp0[2]{}, tGoccia{};
    std::string firma;

    static float CX(float c) { return OX + c * CE + CE / 2; }
    static float CY(float r) { return OY + r * CE + CE / 2; }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string ma = Esa(ColoreDi(Gen(), "maglia", Hex(0x3a6ad5))), ca = Esa(ColoreDi(Gen(), "cappello", Hex(0xd8342a))), fu = Esa(ColoreDi(Liv(), "fungo", Hex(0xe84a8a)));
        std::string f = ma + ca + fu;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x5cc04a)));
        if (f == firma && tGoccia.id) return;
        firma = f;
        Persona p; p.maglia = ma; p.cappello = "gnomo"; p.coloreCappello = ca; p.pantaloni = "#6b4423"; p.capelli = "#eeeeee"; p.baffi = true; p.oggetto = "spruzzino"; p.grosso = 1.1f;
        for (int a = 0; a < 3; a++) { Libera(tGnomo[a]); tGnomo[a] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, a == 0 ? 0 : a == 1 ? 1 : 6, a == 1 ? 0.3f : 0); }); }
        std::string cb = Esa(ColoreDi(Elem("nemici", BRUCO), "colore", Hex(0x5cc04a)));
        for (int i = 0; i < 2; i++) {
            Libera(tTesta[i]); tTesta[i] = Dipinto(96, 96, [&](K& c) {
                Curva(c, 40, 22, 34, 6, 26, 4, 3, OL); Curva(c, 56, 22, 62, 6, 70, 4, 3, OL);
                Tondo(c, 26, 4, 4, "#ffd23a", false); Tondo(c, 70, 4, 4, "#ffd23a", false);
                Tondo(c, 48, 52, 32, sh(cb, -0.08f));
                Occhi(c, 48, 46, 24, 10, i ? 0.6f : -0.6f, 0.2f, "#d82a2a");
                Sopracciglia(c, 48, 32, 24, 14, 0.6f, "#1a3a10");
                Bocca(c, 48, 70, 20, 4);
                Lucido(c, 34, 32, 9, 5);
            });
        }
        Libera(tCorpo); tCorpo = Dipinto(96, 96, [&](K& c) {
            for (int i = 0; i < 4; i++) { float a = -PI_F / 2 + (i - 1.5f) * 0.55f; Poli(c, { 48 + std::cos(a) * 22, 48 + std::sin(a) * 22, 48 + std::cos(a + 0.1f) * 42, 48 + std::sin(a + 0.1f) * 42, 48 + std::cos(a + 0.25f) * 22, 48 + std::sin(a + 0.25f) * 22 }, "#a02050"); }
            Tondo(c, 48, 52, 30, cb);
            Ovale(c, 48, 60, 18, 10, sh(cb, 0.3f), 0, false);
            Lucido(c, 36, 38, 9, 5);
            Arto(c, 30, 78, 26, 92, 5, "#3a2a1a"); Arto(c, 66, 78, 70, 92, 5, "#3a2a1a");
        });
        for (int v = 0; v < 2; v++) {
            std::string cap = v ? "#8a3ad8" : fu;
            Libera(tFungo[v]); tFungo[v] = Dipinto(96, 96, [&](K& c) {
                Rett(c, 34, 50, 28, 38, 10, "#f4f0e0");
                c.beginPath(); c.ellipse(48, 54, 42, 38, 0, PI_F, 0); c.closePath();
                c.fillStyle(lg(0, 16, 0, 54, { sh(cap, 0.3f), cap, sh(cap, -0.25f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
                Tondo(c, 30, 36, 7, "#ffffff", false); Tondo(c, 56, 28, 6, "#ffffff", false); Tondo(c, 70, 44, 5, "#ffffff", false);
                if (v) { Tondo(c, 40, 72, 3, "#2a1a1a", false); Tondo(c, 56, 72, 3, "#2a1a1a", false); }
            });
        }
        std::string cr = Esa(ColoreDi(Elem("nemici", RAGNO), "colore", Hex(0x8a3ad8)));
        for (int i = 0; i < 2; i++) {
            Libera(tRagno0[i]); tRagno0[i] = Dipinto(160, 128, [&](K& c) {
                for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 4; k++) { float y = 50 + k * 12, b = (k + i) % 2 ? 10.0f : -10.0f; Arto3(c, 80 + s * 20, y, 80 + s * 56, y - 30 + b, 80 + s * 72, y + 24 + b, 6, sh(cr, -0.3f)); }
                Ovale(c, 80, 72, 34, 28, cr);
                Tondo(c, 80, 48, 22, sh(cr, 0.2f));
                Occhi(c, 80, 46, 18, 7, 0, 0.4f, "#ff3a3a");
                Sopracciglia(c, 80, 36, 18, 10, 0.6f, "#1a0a2a");
                Lucido(c, 68, 60, 10, 6);
            });
        }
        std::string cp = Esa(ColoreDi(Elem("nemici", PULCE), "colore", Hex(0xb8703a)));
        Libera(tPulce0); tPulce0 = Dipinto(96, 96, [&](K& c) {
            Arto3(c, 40, 60, 20, 40, 16, 84, 5, sh(cp, -0.3f)); Arto3(c, 56, 60, 76, 40, 80, 84, 5, sh(cp, -0.3f));
            Ovale(c, 48, 52, 26, 30, cp);
            Tondo(c, 48, 76, 14, sh(cp, 0.2f));
            Occhi(c, 48, 76, 12, 5, 0, 0.6f, "#2a1a0a");
            Lucido(c, 40, 36, 8, 10);
        });
        std::string cs = Esa(ColoreDi(Elem("nemici", SCORPIONE), "colore", Hex(0xff8a2a)));
        for (int i = 0; i < 2; i++) {
            Libera(tScorp0[i]); tScorp0[i] = Dipinto(192, 128, [&](K& c) {
                Curva(c, 60, 70, 20, 20, 60, 10, 14, cs); Poli(c, { 60, 2, 76, 12, 58, 22 }, "#2a1a1a");
                for (int k = 0; k < 3; k++) Arto(c, 80.0f + k * 22, 84, 76.0f + k * 22 + (i ? 8 : -8), 108, 5, sh(cs, -0.3f));
                Ovale(c, 100, 76, 50, 22, cs);
                Arto(c, 140, 70, 170, 50, 10, cs); Ovale(c, 176, 46, 14, 9, sh(cs, 0.2f));
                Arto(c, 140, 84, 172, 96, 10, cs); Ovale(c, 178, 98, 14, 9, sh(cs, 0.2f));
                Occhi(c, 134, 66, 14, 6, 0.5f, 0, "#2a1a0a");
                Lucido(c, 86, 64, 18, 5, 0);
            });
        }
        Libera(tGoccia); tGoccia = Dipinto(32, 48, [&](K& c) { c.beginPath(); c.moveTo(16, 2); c.quadraticCurveTo(30, 30, 16, 44); c.quadraticCurveTo(2, 30, 16, 2); c.fillStyle(V("#7ad8ff")); c.fill(); c.strokeStyle(V("#1a4a8a")); c.lineWidth(3); c.stroke(); Lucido(c, 12, 26, 3, 6, 0); });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 24);
        if (livello == 0 || !std::any_of(&fungo[0][0], &fungo[0][0] + GR * GC, [](unsigned char v) { return v > 0; })) {
            for (auto& row : fungo) for (auto& v : row) v = 0;
            int n = std::max(0, IntDi(Liv(), "funghi", 40));
            for (int i = 0; i < n; i++) { int c = r.I(0, GC - 1), rr = r.I(1, GR - 3); if (rr >= ZONA && r.P(0.6f)) continue; fungo[rr][c] = 4; }
        } else {   // i funghi restano, qualcuno in piu'
            for (int i = 0; i < 6; i++) { int c = r.I(0, GC - 1), rr = r.I(1, ZONA - 1); if (!fungo[rr][c]) fungo[rr][c] = 4; }
        }
        for (auto& row : veleno) for (auto& v : row) v = false;
        rimastiSeg = std::max(2, std::min(30, IntDi(Liv(), "segmenti", 10)));
        testeExtra = std::max(0, IntDi(Liv(), "teste", 0));
        Rinasci();
    }
    void Rinasci() override {
        // i funghi rovinati tornano sani (5 punti l'uno) e il bruco riparte dall'alto
        for (int r = 0; r < GR; r++) for (int c = 0; c < GC; c++) if (fungo[r][c] && (fungo[r][c] < 4 || veleno[r][c])) { fungo[r][c] = 4; veleno[r][c] = false; if (tGioco > 0) punteggio += 5; }
        int n = 0; for (auto& s : seg) if (!s.via) n++;
        if (n > 0) rimastiSeg = n;
        seg.clear();
        int start = GC / 2;
        for (int i = 0; i < rimastiSeg; i++) { Seg s; s.c = start - i; s.r = 0; s.tc = s.c; s.tr = 0; s.dir = 1; s.vdir = 1; s.t = 1; s.testa = i == 0; if (s.c < 0) { s.c = s.tc = 0; } seg.push_back(s); }
        // pezzi fuori dallo schermo: entrano uno dopo l'altro
        for (int i = 0; i < (int)seg.size(); i++) { seg[i].c = start - i; seg[i].tc = seg[i].c; }
        bestie.clear(); goccia = false;
        ex = 960; ey = CY(GR - 1);
        tRagno = 4; tPulce = 3; tScorp = 10; tTeste = 12;
    }
    void StatoExtra(json& j) const override {
        std::string s; for (int r = 0; r < GR; r++) for (int c = 0; c < GC; c++) s += (char)('0' + fungo[r][c]);
        j["funghi"] = s;
    }
    void RipristinaExtra(const json& j) override {
        std::string s = j.value("funghi", std::string());
        if ((int)s.size() == GR * GC) { for (int r = 0; r < GR; r++) for (int c = 0; c < GC; c++) fungo[r][c] = (unsigned char)std::max(0, std::min(4, s[r * GC + c] - '0')); seg.clear(); Rinasci(); }
    }

    // ---------------- gioco ----------------
    bool Fungo(int c, int r) const { return c >= 0 && c < GC && r >= 0 && r < GR && fungo[r][c] > 0; }
    void Prossimo(Seg& s) {
        s.c = s.tc; s.r = s.tr;
        if (s.c < 0 || s.c >= GC) { s.tc = s.c + s.dir; s.tr = s.r; return; }   // sta ancora entrando
        if (s.tuffo) {
            if (s.r + 1 < GR) { s.tr = s.r + 1; s.tc = s.c; return; }
            s.tuffo = false; s.vdir = -1;
        }
        if (s.r >= 0 && s.r < GR && veleno[s.r][s.c] && fungo[s.r][s.c]) { s.tuffo = true; s.tr = std::min(GR - 1, s.r + 1); s.tc = s.c; return; }
        int nc = s.c + s.dir;
        if (nc < 0 || nc >= GC || Fungo(nc, s.r)) {
            int nr = s.r + s.vdir;
            if (nr >= GR) { s.vdir = -1; nr = s.r - 1; }
            if (s.vdir < 0 && nr < ZONA) { s.vdir = 1; nr = s.r + 1; if (nr >= GR) nr = s.r - 1; }
            s.tr = nr; s.tc = s.c; s.dir = -s.dir;
        } else { s.tc = nc; s.tr = s.r; }
    }
    Vector2 PosSeg(const Seg& s) const { return { CX(s.c + (s.tc - s.c) * s.t), CY(s.r + (s.tr - s.r) * s.t) }; }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 760);
        // ---- lo gnomo ----
        float yMin = CY(ZONA) - 10, yMax = CY(GR - 1);
        Vector2 v{ p.x * ve, p.y * ve };
        if (p.mouseMosso || p.clic) { Vector2 d{ p.mouse.x - ex, p.mouse.y - ey }; float l = Vector2Length(d); if (l > 4) v = { d.x / l * std::min(l * 10, ve * 1.4f), d.y / l * std::min(l * 10, ve * 1.4f) }; else v = { 0, 0 }; }
        float nx = Clamp(ex + v.x * dt, 30.0f, 1890.0f), ny = Clamp(ey + v.y * dt, yMin, yMax);
        auto Blocca = [&](float x, float y) { int c = (int)((x - OX) / CE), r = (int)((y - OY) / CE); return Fungo(c, r); };
        if (!Blocca(nx, ey)) ex = nx;
        if (!Blocca(ex, ny)) ey = ny;
        if (p.fuoco && !goccia) { goccia = true; gx = ex + 18; gy = ey - 66; Suona("ro_spruzzo"); }
        // ---- la goccia ----
        if (goccia) {
            float passo = 2600 * dt; int n = 4;
            for (int k = 0; k < n && goccia; k++) {
                gy -= passo / n;
                if (gy < OY) { goccia = false; break; }
                int c = (int)((gx - OX) / CE), r = (int)((gy - OY) / CE);
                for (size_t i = 0; i < seg.size() && goccia; i++) {
                    Seg& s = seg[i];
                    if (s.via) continue;
                    Vector2 q = PosSeg(s);
                    if (std::fabs(q.x - gx) < CE * 0.5f && std::fabs(q.y - gy) < CE * 0.5f) { Colpisci((int)i); goccia = false; }
                }
                for (auto& b : bestie) if (goccia && !b.via) {
                    float w = b.tipo == SCORPIONE ? 90.0f : b.tipo == RAGNO ? 72.0f : 40.0f;
                    if (std::fabs(b.x - gx) < w && std::fabs(b.y - gy) < 40) { ColpisciBestia(b); goccia = false; }
                }
                if (goccia && Fungo(c, r)) {
                    fungo[r][c]--; goccia = false; Suona("ro_fungo");
                    if (!fungo[r][c]) { veleno[r][c] = false; Punti(IntDi(Gen(), "puntiFungo", 1), { CX(c), CY(r) - 20 }, Hex(0xffffff), 20); part.Esplosione({ CX(c), CY(r) }, ColoreDi(Liv(), "fungo", Hex(0xe84a8a)), 8, 160, 5, 0.4f); }
                }
            }
        }
        // ---- il bruco ----
        float vb = NumDi(Liv(), "velBruco", 8) * vel * NumDi(Elem("nemici", BRUCO), "velocita", 100) / 100.0f;
        tPassi -= dt; if (tPassi <= 0 && !seg.empty()) { tPassi = 0.22f; Suona("ro_passi"); }
        for (auto& s : seg) {
            if (s.via) continue;
            s.t += vb * (s.tuffo ? 1.6f : 1.0f) * dt;
            int g = 0;
            while (s.t >= 1 && g++ < 4) { s.t -= 1; Prossimo(s); }
            Vector2 q = PosSeg(s);
            if (q.x > -20 && std::fabs(q.x - ex) < 46 && std::fabs(q.y - (ey - 20)) < 50) { Schianto(); return; }
        }
        seg.erase(std::remove_if(seg.begin(), seg.end(), [](const Seg& s) { return s.via; }), seg.end());
        // teste in piu' dai lati quando il bruco e' nella zona dello gnomo
        if (testeExtra > 0) {
            bool inZona = false; for (auto& s : seg) if (s.r >= ZONA) inZona = true;
            if (inZona) { tTeste -= dt; if (tTeste <= 0) { tTeste = 6; testeExtra--; Seg s; bool sx = caso.P(0.5f); s.c = s.tc = sx ? -1 : GC; s.r = s.tr = ZONA; s.dir = sx ? 1 : -1; s.vdir = 1; s.t = 0; s.tc = s.c + s.dir; s.testa = true; seg.push_back(s); } }
        }
        // ---- le bestiole ----
        tRagno -= dt; tPulce -= dt; tScorp -= dt;
        float vr = NumDi(Liv(), "ragni", 6) / (0.85f + 0.3f * regista.sfida);
        if (tRagno <= 0) { tRagno = vr * (0.7f + 0.6f * caso.F()); bool sx = caso.P(0.5f); bestie.push_back({ RAGNO, sx ? -60.0f : 1980.0f, CY(ZONA + 1), (sx ? 1 : -1) * 260.0f, 260, 0, 1 }); Suona("ro_ragno"); }
        int nz = 0; for (int r = ZONA; r < GR; r++) for (int c = 0; c < GC; c++) if (fungo[r][c]) nz++;
        if (tPulce <= 0) { tPulce = 4 + caso.F() * 3; if (nz < IntDi(Liv(), "pulci", 5)) { bestie.push_back({ PULCE, CX(caso.I(0, GC - 1)), OY - 20, 0, 420, 0, 2 }); Suona("ro_pulce"); } }
        if (tScorp <= 0) { tScorp = 14 + caso.F() * 8; if (IntDi(Liv(), "scorpioni", 1)) { bool sx = caso.P(0.5f); bestie.push_back({ SCORPIONE, sx ? -80.0f : 2000.0f, CY(caso.I(2, ZONA - 3)), (sx ? 1 : -1) * 150.0f, 0, 0, 1 }); Suona("ro_scorpione"); } }
        for (auto& b : bestie) {
            if (b.via) continue;
            float vv = vel * NumDi(Elem("nemici", b.tipo), "velocita", 100) / 100.0f;
            b.t += dt;
            if (b.tipo == RAGNO) {
                b.x += b.vx * vv * dt; b.y += b.vy * vv * dt;
                if (b.y < CY(ZONA - 1) || b.y > CY(GR - 1)) { b.vy = -b.vy; b.y = Clamp(b.y, CY(ZONA - 1), CY(GR - 1)); }
                if (caso.P(dt * 1.2f)) b.vy = -b.vy;
                int c = (int)((b.x - OX) / CE), r = (int)((b.y - OY) / CE);
                if (Fungo(c, r) && caso.P(dt * 3)) fungo[r][c] = 0;
                if (b.x < -100 || b.x > 2020) b.via = true;
            } else if (b.tipo == PULCE) {
                b.y += b.vy * vv * dt;
                int c = (int)((b.x - OX) / CE), r = (int)((b.y - OY) / CE);
                if (r >= 0 && r < GR - 1 && !fungo[r][c] && caso.P(dt * 2.2f)) fungo[r][c] = 4;
                if (b.y > 1100) b.via = true;
            } else {
                b.x += b.vx * vv * dt;
                int c = (int)((b.x - OX) / CE), r = (int)((b.y - OY) / CE);
                if (Fungo(c, r)) veleno[r][c] = true;
                if (b.x < -120 || b.x > 2040) b.via = true;
            }
            if (b.tipo != SCORPIONE && std::fabs(b.x - ex) < (b.tipo == RAGNO ? 74.0f : 44.0f) && std::fabs(b.y - (ey - 20)) < 54) { Schianto(); return; }
        }
        bestie.erase(std::remove_if(bestie.begin(), bestie.end(), [](const Bestia& b) { return b.via; }), bestie.end());
        // ---- livello finito ----
        if (seg.empty() && testeExtra == 0) { rimastiSeg = 0; Completa(); return; }
        regista.Osserva(dt, ex / 1920, ey / 1080, p.fuoco);
    }
    void Colpisci(int i) {
        Seg& s = seg[i];
        Vector2 q = PosSeg(s);
        int c = (int)std::lround((q.x - OX - CE / 2) / CE), r = (int)std::lround((q.y - OY - CE / 2) / CE);
        s.via = true;
        if (c >= 0 && c < GC && r >= 0 && r < GR - 1) { fungo[r][c] = 4; veleno[r][c] = false; }
        int pt = s.testa ? IntDi(Gen(), "puntiTesta", 100) : IntDi(Elem("nemici", BRUCO), "punti", 10);
        Punti(pt, { q.x, q.y - 30 }, s.testa ? Hex(0xffe066) : Hex(0xffffff), s.testa ? 30.0f : 22.0f);
        part.Esplosione(q, ColoreDi(Elem("nemici", BRUCO), "colore", Hex(0x5cc04a)), 14, 260, 6, 0.5f);
        Suona("ro_pezzo");
        regista.Bersaglio();
        // il pezzo dietro diventa una testa
        if (i + 1 < (int)seg.size() && !seg[i + 1].via && !seg[i + 1].testa) seg[i + 1].testa = true;
    }
    void ColpisciBestia(Bestia& b) {
        if (--b.vita > 0) { Suona("ro_fungo"); return; }
        b.via = true;
        int pt = IntDi(Elem("nemici", b.tipo), "punti", PUNTI_N[b.tipo]);
        if (b.tipo == RAGNO) { float d = std::fabs(b.y - ey) + std::fabs(b.x - ex) * 0.3f; pt = d < 120 ? pt * 3 : d < 260 ? pt * 2 : pt; }
        Punti(pt, { b.x, b.y - 40 }, Hex(0xffe066), 34);
        part.Esplosione({ b.x, b.y }, ColoreDi(Elem("nemici", b.tipo), "colore", Hex(0x8a3ad8)), 22, 320, 6, 0.6f);
        Suona("ro_pezzo");
    }
    void Schianto() {
        part.Esplosione({ ex, ey - 30 }, Hex(0x7ad8ff), 30, 400, 7, 0.9f);
        part.Esplosione({ ex, ey - 30 }, ColoreDi(Gen(), "cappello", Hex(0xd8342a)), 20, 300, 6, 0.9f);
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float tx = ex, ty = CY(GR - 1);
        // pericoli
        for (auto& b : bestie) {
            if (b.tipo == SCORPIONE) continue;
            float dx = b.x - ex, dy = b.y - ey;
            if (b.tipo == RAGNO && std::fabs(dx) < 300 && std::fabs(dy) < 260) {
                if (std::fabs(dx) < 70) { tx = ex + (dx > 0 ? -260.0f : 260.0f); if (tx < 60 || tx > 1860) tx = ex - (dx > 0 ? -260.0f : 260.0f); }
                else tx = b.x;   // sotto il ragno per colpirlo
            }
            if (b.tipo == PULCE && std::fabs(dx) < 70 && dy < 0) tx = ex + (dx > 0 ? -140.0f : 140.0f);
        }
        if (tx == ex) {
            // il pezzo piu' basso (preferendo le teste) che sta entrando nella sua colonna
            float best = -1e9f;
            for (auto& s : seg) {
                Vector2 q = PosSeg(s);
                if (q.x < 0 || q.x > 1920) continue;
                float score = q.y + (s.testa ? 100 : 0) - std::fabs(q.x - ex) * 0.15f;
                if (score > best) { best = score; tx = q.x + s.dir * CE * 0.6f; }
            }
        }
        // non stare davanti a un pezzo nella stessa riga
        for (auto& s : seg) { Vector2 q = PosSeg(s); if (std::fabs(q.y - ey) < 60 && std::fabs(q.x - ex) < 220) ty = ey - 100 < CY(ZONA) ? CY(GR - 1) : ey - 100; }
        Vector2 d{ tx - ex, ty - ey };
        float l = Vector2Length(d);
        p.mouseMosso = true;
        float passo = 1400 / 60.0f;
        p.mouse = l < passo ? Vector2{ tx, ty } : Vector2{ ex + d.x / l * passo, ey + d.y / l * passo };
        p.fuoco = true;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color terra = ColoreDi(Liv(), "terra", Hex(0x3a2a1a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, (int)HUD, 1920, 1080 - (int)HUD, Mescola(terra, Hex(0x1a3a1a), 0.35f), terra);
            for (int r = 0; r < GR; r++) DrawRectangle(0, (int)(OY + r * CE + CE - 4), 1920, 3, ConAlfa(Mescola(terra, Hex(0x000000), 0.4f), 0.5f));
            for (int i = 0; i < 160; i++) { float x = Hash01(i * 3) * 1920, y = OY + Hash01(i * 3 + 1) * (1080 - OY); DrawEllipse((int)x, (int)y, 3 + 4 * Hash01(i), 2, ConAlfa(Mescola(terra, WHITE, 0.25f), 0.5f)); }
            for (int i = 0; i < 60; i++) { float x = Hash01(i * 5 + 9) * 1920, y = OY + Hash01(i * 5 + 8) * (1080 - OY); for (int k = -1; k <= 1; k++) DrawLineEx({ x, y }, { x + k * 6, y - 14 }, 2, Hex(0x4a8a3a, 160)); }
            DrawRectangle(0, (int)(OY + ZONA * CE), 1920, 4, Hex(0xffd23a, 60));
        }
        for (int r = 0; r < GR; r++) for (int c = 0; c < GC; c++) if (fungo[r][c]) {
            float s = 0.45f * (0.55f + 0.45f * fungo[r][c] / 4.0f);
            arcade::Sprite(tFungo[veleno[r][c] ? 1 : 0], CX(c), CY(r), s * 1.33f);
        }
        // bruco (dalla coda alla testa)
        for (int i = (int)seg.size() - 1; i >= 0; i--) {
            const Seg& s = seg[i];
            Vector2 q = PosSeg(s);
            if (q.x < -40 || q.x > 1960) continue;
            float bob = std::sin(tempo * 12 + i) * 3;
            if (DisegnaGrafica(Elem("nemici", BRUCO), { q.x, q.y }, 50, s.testa ? "attacco|corsa" : "corsa|fermo", tempo, s.tc < s.c)) continue;
            if (s.testa) arcade::Sprite(tTesta[s.dir > 0 ? 0 : 1], q.x, q.y + bob, 0.8f);
            else arcade::Sprite(tCorpo, q.x, q.y + bob, 0.75f);
        }
        for (auto& b : bestie) {
            if (DisegnaGrafica(Elem("nemici", b.tipo), { b.x, b.y }, b.tipo == SCORPIONE ? 70.0f : 60.0f, "corsa|fermo", tempo, b.vx < 0)) continue;
            int f = ((int)(tempo * 10)) % 2;
            if (b.tipo == RAGNO) arcade::Sprite(tRagno0[f], b.x, b.y, 0.8f);
            else if (b.tipo == PULCE) arcade::Sprite(tPulce0, b.x, b.y, 0.8f, std::sin(tempo * 20) * 10);
            else arcade::Sprite(tScorp0[f], b.x, b.y, 0.72f, 0, WHITE, b.vx < 0);
        }
        if (goccia) arcade::Sprite(tGoccia, gx, gy, 1.0f);
        if (!InMorte()) {
            if (!EroeProprio({ ex, ey - 40 }, 90, InFesta() ? "festa" : goccia ? "attacco" : "fermo")) {
                arcade::Sprite(tGnomo[goccia ? 2 : 0], ex, ey - 33, 0.5f);
            }
        }
    }
    void HudExtra() override {
        int n = (int)seg.size();
        Scritta("PEZZI " + std::to_string(n), 430, 46, 28, Hex(0x8affa0), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tGnomo[0], x, y - 4, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaRovo() { return std::unique_ptr<GiocoArcade>(new Rovo()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaRovo() { return sala::CreaRovo(); }
}  // namespace arcade
