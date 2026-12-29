// MAMMA MARMOTTA SULLA RUPE - piani di roccia, scale, pugni e pigne (genere della mamma che sale a riprendere il piccolo, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Le gazze dispettose hanno portato il piccolo Pallino in cima alla rupe. Mamma Marmotta, coi guantoni rossi,
// sale le scale di piano in piano: le gazze scendono lungo i lati e tirano le pigne (alte: abbassati; basse:
// salta), e qualche volta atterrano e le vengono incontro. Un pugno spacca le pigne e manda via le gazze.
// Dall'alto il Gazzone lascia cadere le pigne. Le bacche danno punti, la campanella le fa ricrescere.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Scala { float x; int f; };
struct Pigna { float x, y, vx, vy; bool cade = false; bool via = false; float giro = 0; };
struct Gazza { int tipo = 0; int lato = 0; float y = 0, x = 0; int f = 0; int stato = 0; float t = 0; int dir = 1; bool via = false; int tiri = 0; };   // stato 0 scende, 1 tira, 2 cammina, 3 vola via
struct Bacca { float x; int f; int tipo; bool presa = false; };

const char* NOMI_N[3] = { "Gazza", "Gazza ladra", "Gazzone" };
const char* COL_N[3] = { "#2a2a3a", "#3a3a6a", "#1a1a2a" };

class Marmotta : public Sala {
public:
    const char* Nome() const override { return "marmotta"; }
    std::string Titolo() const override { return "Mamma Marmotta sulla Rupe"; }
    std::string NomeEroe() const override { return "Mamma Marmotta"; }
    const char* Missione() const override { return "Sali fino in cima e riporta a casa il piccolo Pallino!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: cammina. Su / giu' vicino a una scala: sali e scendi",
                 "Su lontano dalle scale (o Z / X / B): salta le pigne basse. Giu': abbassati sotto quelle alte",
                 "Spazio / A / clic: pugno! Spacca le pigne e manda via le gazze",
                 "Le bacche danno punti; la campanella in cima le fa ricrescere" };
    }
    json GeneralePredefinito() const override {
        return { { "pelo", "#a8784a" }, { "guantoni", "#e8342a" }, { "velocitaEroe", 260 }, { "puntiPigna", 100 }, { "puntiGazza", 200 }, { "puntiBacca", 200 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("pelo", "Colore del pelo"), Cn("guantoni", "Colore dei guantoni"), N("velocitaEroe", "Velocita' (pixel al secondo)", 100, 500, 5),
                             N("puntiPigna", "Punti per una pigna spaccata", 0, 2000, 10), N("puntiGazza", "Punti per una gazza mandata via", 0, 5000, 10),
                             N("puntiBacca", "Punti di una bacca", 0, 5000, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Il Prato della Rupe", "Le Rocce Rosse", "Il Bosco di Pini", "La Cascata", "Il Vento del Passo",
                                 "La Neve d'Aprile", "Il Tramonto sulla Rupe", "La Grotta Alta", "La Tempesta", "La Vetta" };
        const char* cieli[10] = { "#9ad0f0", "#f0c8a0", "#a8d8c0", "#88c0e8", "#c8d8e8", "#e0e8f8", "#f0a080", "#8a8aa8", "#6a7a8a", "#b0c8f0" };
        const char* rocce[10] = { "#9a8a7a", "#b06a4a", "#7a8a6a", "#8a8a9a", "#9a9aaa", "#c8c8d8", "#a8705a", "#6a6a7a", "#5a5a6a", "#8a8a9a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "piani", 4 + (k >= 5 ? 1 : 0) }, { "gazze", std::min(5, 2 + k / 2) }, { "gazzone", k < 2 ? 0 : 1 }, { "tiri", std::max(0.8, 2.4 - 0.15 * k) },
                          { "velPigne", 330 + 20 * k }, { "atterra", 25 + 4 * k }, { "bacche", 6 }, { "cielo", cieli[k] }, { "roccia", rocce[k] },
                          { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("piani", "Piani di roccia", 3, 6, 1), N("gazze", "Gazze in gioco insieme", 0, 8, 1), N("gazzone", "Gazzone in cima (0 = no, 1 = si')", 0, 1, 1),
                             N("tiri", "Secondi fra un tiro e l'altro", 0.3, 8, 0.1, "%.1f"), N("velPigne", "Velocita' delle pigne", 100, 900, 10),
                             N("atterra", "Gazze che atterrano e camminano (%)", 0, 100, 1), N("bacche", "Bacche", 0, 16, 1), Cn("cielo", "Colore del cielo"), Cn("roccia", "Colore della roccia") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Gazze", true,
                                   "Le gazze che scendono ai lati (la prima e la seconda) e il Gazzone in cima (la terza).",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5) }), 3, 3, "Gazza"));
        json s = json::array();
        for (int k = 0; k < 3; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ma_pugno", "Pugno" }, { "ma_spacca", "Pigna spaccata" }, { "ma_gazza", "Gazza mandata via" }, { "ma_tiro", "Tiro della pigna" },
                 { "ma_salto", "Salto" }, { "ma_bacca", "Bacca" }, { "ma_campana", "Campanella" }, { "ma_piccolo", "Il piccolo ritrovato" } };
    }
    void CreaSuoni() override {
        CreaSuono("ma_pugno", 0.12f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.12f, 3) + 0.2f * Onda(0, (200 - 100 * t) * t) * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("ma_spacca", 0.3f, [](float t) { return 0.28f * Rumore() * Inviluppo(t, 0, 0.3f, 2) + 0.15f * Onda(1, (600 - 400 * t) * t) * Inviluppo(t, 0, 0.2f, 1.5f); });
        CreaSuono("ma_gazza", 0.4f, [](float t) { return 0.24f * Onda(1, (1200 - 900 * t + 100 * std::sin(t * 80)) * t) * Inviluppo(t, 0, 0.4f, 1.3f); });
        CreaSuono("ma_tiro", 0.2f, [](float t) { return 0.16f * Onda(3, (500 - 200 * t) * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("ma_salto", 0.25f, [](float t) { return 0.2f * Onda(0, (300 + 800 * t) * t) * Inviluppo(t, 0, 0.25f, 1.4f); });
        CreaSuono("ma_bacca", 0.25f, [](float t) { return 0.2f * Onda(3, (t < 0.06f ? 1047 : 1568) * t) * Inviluppo(t, 0, 0.25f, 1.3f); });
        CreaSuono("ma_campana", 0.9f, [](float t) { return 0.2f * (Onda(0, 1760 * t) + 0.5f * Onda(0, 2637 * t)) * Inviluppo(t, 0, 0.9f, 2); });
        CreaSuono("ma_piccolo", 0.8f, [](float t) { static const float m[] = { 784, 988, 1175, 1568, 1976 }; int n = std::min(4, (int)(t * 7)); return 0.22f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.8f, 1.1f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Marmotta - Tema", 136, 8, "G4:1 C5:1 E5:1 D5:1 C5:1 E5:1 G5:2 A5:1 G5:1 E5:1 C5:1 D5:2 G4:2 A4:1 C5:1 F5:1 E5:1 D5:1 B4:1 G4:1 B4:1 C5:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 G4:1 B4:1", "C2:1 G2:1 C3:1 G2:1 F2:1 C3:1 G2:1 D3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Marmotta - Su per la rupe", 152, 8, "D5:1 F#5:1 A5:1 F#5:1 G5:1 B5:1 D6:2 C6:1 A5:1 F#5:1 A5:1 G5:2 D5:2 E5:1 G5:1 B5:1 G5:1 A5:1 F#5:1 D5:1 F#5:1 G5:4",
                    "G3:1 B3:1 D4:1 B3:1 D4:1 F#4:1 A4:1 F#4:1", "G1:1 G2:1 D2:1 D3:1 D2:1 A2:1 G1:1 G2:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Marmotta - Il bosco", 118, 8, "E5:2 G5:1 E5:1 D5:2 B4:2 C5:1 D5:1 E5:1 G5:1 A5:2 G5:2 E5:1 D5:1 C5:1 A4:1 B4:1 G4:1 A4:1 B4:1 E4:4",
                    "E4:2 B3:2 C4:2 G3:2 A3:2 E4:2 B3:2 B3:2", "E2:1 B2:1 C2:1 G2:1 A1:1 E2:1 B1:1 B1:1", "K.h.S.h.K.h.S.hh"),
            Componi("Marmotta - La vetta", 170, 8, "A5:1 B5:1 C#6:1 E6:1 C#6:1 B5:1 A5:2 F#5:1 A5:1 B5:1 A5:1 F#5:2 E5:2 A5:1 C#6:1 E6:1 A6:1 G#6:1 E6:1 B5:1 G#5:1 A5:4",
                    "A4:1 C#5:1 E5:1 C#5:1 D4:1 F#4:1 E4:1 G#4:1", "A2:1 A3:1 A2:1 A3:1 D2:1 D3:1 E2:1 E3:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    int F = 4;
    std::vector<float> yF;
    std::vector<Scala> scale;
    std::vector<Pigna> pigne;
    std::vector<Gazza> gazze;
    std::vector<Bacca> bacche;
    float xPiccolo = 1700, xCampana = 200;
    bool campanaSuonata = false;
    float tGazza = 2, tGazzone = 6, xGazzone = 960, tGazzoneAnim = 0;
    // la mamma
    int fE = 0, scalaE = -1; float ex = 200, st = 0, hSalto = 0, vSalto = 0; bool abbassata = false; float tPugno = 0; int vista = 1; float padX = 0;
    static constexpr float AE = 118;
    Texture2D tMamma[6]{}, tPiccolo{}, tGaz[3][2]{}, tPigna{}, tBacca[3]{}, tCampana{};
    std::string firma;

    // ---------------- grafica ----------------
    // 0 fermo, 1-2 cammina, 3 pugno, 4 abbassata, 5 sale
    static void DipingiMarmotta(K& c, const std::string& pelo, const std::string& gu, int an, bool piccolo) {
        Ovale(c, 128, 246, 56, 8, "rgba(0,0,0,0.25)", 0, false);
        std::string chiaro = sh(pelo, 0.35f), scuro = sh(pelo, -0.3f);
        if (an == 5) {   // di schiena sulla scala
            Arto(c, 96, 110, 90, 50, 22, pelo); Arto(c, 160, 110, 166, 60, 22, pelo);
            Tondo(c, 90, 46, 18, gu); Tondo(c, 166, 56, 18, gu);
            Ovale(c, 128, 160, 52, 66, pelo);
            Ovale(c, 128, 236, 18, 12, scuro);
            Ovale(c, 128, 86, 42, 36, pelo);
            Tondo(c, 96, 64, 12, pelo); Tondo(c, 160, 64, 12, pelo);
            return;
        }
        float squash = an == 4 ? 0.62f : 1.0f;
        c.save(); c.translate(128, 246); c.scale(1, squash); c.translate(-128, -246);
        float z = an == 1 ? 10.0f : an == 2 ? -10.0f : 0.0f;
        // coda
        Ovale(c, 64, 214, 24, 14, scuro, 0.6f);
        Ovale(c, 108 + z, 236, 24, 12, scuro); Ovale(c, 152 - z, 236, 24, 12, scuro);
        Ovale(c, 128, 170, 56, 66, pelo);
        Ovale(c, 136, 180, 34, 46, chiaro);
        if (!piccolo) { Rett(c, 100, 176, 60, 40, 18, sh(pelo, -0.1f)); Ovale(c, 130, 184, 22, 12, chiaro, 0, false); }   // il marsupio... la tasca per il piccolo
        // braccia coi guantoni
        if (an == 3) { Arto(c, 150, 140, 226, 130, 20, pelo); Tondo(c, 230, 130, 26, gu); Lucido(c, 222, 120, 8, 5); }
        else if (!piccolo) { Arto(c, 152, 140, 176, 120 + z, 20, pelo); Tondo(c, 182, 114 + z, 22, gu); Lucido(c, 176, 106 + z, 7, 4); }
        if (!piccolo) { Arto(c, 108, 140, 90, 120, 20, pelo); Tondo(c, 86, 112, 22, gu); }
        // testa
        Tondo(c, 98, 54, 14, pelo); Tondo(c, 98, 54, 7, chiaro, false);
        Ovale(c, 134, 88, 50, 44, pelo);
        Ovale(c, 160, 100, 28, 22, chiaro);
        Tondo(c, 186, 92, 9, "#2a1a1a");
        Rett(c, 162, 112, 14, 12, 3, "#ffffff", false);
        Occhi(c, 146, 76, 0, 11, 0.6f, 0, "#3a2a1a");
        if (!piccolo) Sopracciglia(c, 146, 62, 0, 14, -0.2f, scuro);
        Lucido(c, 108, 70, 14, 8, -0.5f, 0.3f);
        c.restore();
    }
    static void DipingiGazza(K& c, const std::string& col, int fo, bool grande) {
        float a = fo ? -26.0f : 14.0f;
        // coda lunga
        Poli(c, { 40, 70, 4, 96, 10, 104, 46, 80 }, col);
        Ovale(c, 64, 70, 30, 22, col);
        Ovale(c, 66, 80, 22, 12, "#ffffff", 0, false);
        Poli(c, { 54, 64, 30, 62 + a, 84, 60 }, sh(col, 0.25f));
        Ovale(c, 50, 64 + a * 0.4f, 16, 8, "#ffffff", -0.4f, false);
        Tondo(c, 92, 54, 17, col);
        Poli(c, { 106, 52, 126, 58, 106, 62 }, "#3a3a3a");
        Occhi(c, 96, 50, 0, 6, 0.5f, 0, "#1a1a1a");
        Sopracciglia(c, 96, 42, 0, 10, 0.5f, "#ffffff");
        if (grande) { Rett(c, 80, 26, 26, 12, 4, "#e8b020"); Poli(c, { 80, 28, 84, 16, 90, 26, 96, 14, 102, 26, 106, 16, 106, 28 }, "#ffd23a"); }
        Arto(c, 58, 90, 56, 110, 4, "#3a3a3a"); Arto(c, 72, 90, 74, 110, 4, "#3a3a3a");
    }
    void PreparaGrafica() override {
        std::string pelo = Esa(ColoreDi(Gen(), "pelo", Hex(0xa8784a))), gu = Esa(ColoreDi(Gen(), "guantoni", Hex(0xe8342a)));
        std::string f = pelo + gu;
        for (int k = 0; k < 3; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x2a2a3a)));
        if (f == firma && tCampana.id) return;
        firma = f;
        for (int a = 0; a < 6; a++) { Libera(tMamma[a]); tMamma[a] = Dipinto(256, 256, [&](K& c) { DipingiMarmotta(c, pelo, gu, a, false); }); }
        Libera(tPiccolo); tPiccolo = Dipinto(256, 256, [&](K& c) { DipingiMarmotta(c, sh(pelo, 0.15f), gu, 0, true); });
        for (int k = 0; k < 3; k++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x2a2a3a)));
            for (int i = 0; i < 2; i++) { Libera(tGaz[k][i]); tGaz[k][i] = Dipinto(128, 128, [&](K& c) { DipingiGazza(c, col, i, k == 2); }); }
        }
        Libera(tPigna); tPigna = Dipinto(64, 64, [&](K& c) {
            Ovale(c, 32, 34, 18, 26, "#8a5a2a");
            for (int i = 0; i < 4; i++) for (int k = 0; k < 3; k++) Poli(c, { 18.0f + k * 12, 16.0f + i * 10, 24.0f + k * 12, 22.0f + i * 10, 30.0f + k * 12, 16.0f + i * 10 }, "#b07a3a", false);
            Lucido(c, 24, 24, 4, 6);
        });
        const char* cb[3] = { "#3a5ad8", "#e8342a", "#8a3ad8" };
        for (int k = 0; k < 3; k++) { Libera(tBacca[k]); tBacca[k] = Dipinto(96, 96, [&](K& c) { for (int i = 0; i < 3; i++) Tondo(c, 34.0f + i * 14, 54.0f + (i % 2) * 10, 16, cb[k]); Arto(c, 48, 36, 56, 16, 4, "#4a8a2a"); Ovale(c, 64, 20, 10, 5, "#5ac84a", 0.5f); Lucido(c, 30, 48, 5, 3); }); }
        Libera(tCampana); tCampana = Dipinto(128, 128, [&](K& c) {
            c.beginPath(); c.moveTo(30, 96); c.quadraticCurveTo(34, 20, 64, 18); c.quadraticCurveTo(94, 20, 98, 96); c.closePath();
            c.fillStyle(lg(30, 0, 98, 0, { "#ffe48a", "#ffd23a", "#c8901a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            Rett(c, 24, 92, 80, 12, 5, "#c8901a"); Tondo(c, 64, 112, 9, "#8a5a1a"); Rett(c, 58, 6, 12, 14, 4, "#8a5a1a");
            Lucido(c, 48, 44, 6, 16, 0, 0.5f);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        F = std::max(3, std::min(6, IntDi(Liv(), "piani", 4)));
        yF.clear();
        float yA = HUD + 190, yB = 1030;
        for (int f = 0; f < F; f++) yF.push_back(yB - (yB - yA) * f / (F - 1));   // 0 in basso
        scale.clear();
        for (int f = 0; f + 1 < F; f++) scale.push_back({ f % 2 == 0 ? 1640.0f : 280.0f, f });
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 59);
        bacche.clear();
        int nb = std::max(0, std::min(16, IntDi(Liv(), "bacche", 6)));
        for (int k = 0; k < nb; k++) bacche.push_back({ 340 + r.F() * 1240, r.I(0, F - 2), r.I(0, 2) });
        xPiccolo = F % 2 == 0 ? 280.0f : 1640.0f;   // in cima, dalla parte opposta all'ultima scala
        xPiccolo = scale.back().x > 960 ? 300.0f : 1620.0f;
        xCampana = scale.back().x > 960 ? 700.0f : 1220.0f;
        campanaSuonata = false;
        Rinasci();
    }
    void Rinasci() override {
        fE = 0; scalaE = -1; ex = 200; st = 0; hSalto = 0; vSalto = 0; abbassata = false; tPugno = 0; vista = 1;
        pigne.clear(); gazze.clear(); tGazza = 1.5f; tGazzone = 6;
    }

    // ---------------- gioco ----------------
    float YEroe() const {
        if (scalaE >= 0) return yF[scale[scalaE].f] + (yF[scale[scalaE].f + 1] - yF[scale[scalaE].f]) * st;
        return yF[fE] - hSalto;
    }
    float Alt() const { return abbassata ? AE * 0.6f : AE; }
    int ScalaQui(int f, float x, bool su) const {
        for (size_t i = 0; i < scale.size(); i++) {
            if ((su ? scale[i].f : scale[i].f + 1) != f) continue;
            if (std::fabs(scale[i].x - x) < 26) return (int)i;
        }
        return -1;
    }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 260);
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        bool su = p.y < -0.5f, giu = p.y > 0.5f;
        tPugno = std::max(0.0f, tPugno - dt);
        // ---- la mamma ----
        if (scalaE >= 0) {
            float lun = yF[scale[scalaE].f] - yF[scale[scalaE].f + 1];
            if (su) st += ve * 0.65f * dt / lun;
            if (giu) st -= ve * 0.65f * dt / lun;
            if (st >= 1) { fE = scale[scalaE].f + 1; ex = scale[scalaE].x; scalaE = -1; }
            else if (st <= 0) { fE = scale[scalaE].f; ex = scale[scalaE].x; scalaE = -1; }
        } else {
            bool inAria = hSalto > 0 || vSalto > 0;
            abbassata = giu && !inAria && ScalaQui(fE, ex, false) < 0;
            if (!inAria && su) { int s = ScalaQui(fE, ex, true); if (s >= 0) { scalaE = s; st = 0; ex = scale[s].x; } }
            if (scalaE < 0 && !inAria && giu) { int s = ScalaQui(fE, ex, false); if (s >= 0) { scalaE = s; st = 1; ex = scale[s].x; } }
            if (scalaE < 0) {
                if (!inAria && ((su && ScalaQui(fE, ex, true) < 0) || p.bombaP)) { vSalto = 620; Suona("ma_salto"); }
                if (vSalto != 0 || hSalto > 0) { hSalto += vSalto * dt; vSalto -= 1900 * dt; if (hSalto <= 0) { hSalto = 0; vSalto = 0; } }
                if (dir && !abbassata) { vista = dir; ex = std::max(70.0f, std::min(1850.0f, ex + dir * ve * dt)); }
                else if (dir) vista = dir;
                if (p.fuocoP && tPugno <= 0) { tPugno = 0.28f; Suona("ma_pugno"); Pugno(); }
            }
        }
        float ey = YEroe();
        // bacche e campanella
        if (scalaE < 0)
            for (auto& b : bacche) if (!b.presa && b.f == fE && std::fabs(b.x - ex) < 44 && hSalto < 90) { b.presa = true; Suona("ma_bacca"); Punti(IntDi(Gen(), "puntiBacca", 200) * (1 + livello / 3), { b.x, yF[b.f] - 70 }, Hex(0xffe066), 34); }
        if (scalaE < 0 && fE == F - 1 && std::fabs(ex - xCampana) < 50 && !campanaSuonata) {
            campanaSuonata = true; Suona("ma_campana"); for (auto& b : bacche) b.presa = false; Punti(500, { xCampana, yF[F - 1] - 140 }, Hex(0x9ad8ff), 36);
        }
        // arrivata dal piccolo
        if (scalaE < 0 && fE == F - 1 && std::fabs(ex - xPiccolo) < 70) { Suona("ma_piccolo"); Completa(); return; }
        // ---- gazze ----
        tGazza -= dt;
        int maxG = std::max(0, std::min(8, IntDi(Liv(), "gazze", 2)));
        if (tGazza <= 0 && (int)gazze.size() < maxG) {
            tGazza = 2.2f / (0.85f + 0.3f * regista.sfida);
            Gazza g; g.tipo = caso.P(0.3f) ? 1 : 0; g.lato = caso.P(0.5f) ? 1 : 0; g.x = g.lato ? 1860.0f : 60.0f; g.y = HUD + 40;
            // il piano della mamma (o uno a caso)
            g.f = caso.P(0.7f) ? std::min(F - 1, scalaE >= 0 ? scale[scalaE].f : fE) : caso.I(0, F - 1);
            gazze.push_back(g);
        }
        float vp = NumDi(Liv(), "velPigne", 380) * vel;
        for (auto& g : gazze) {
            float v = 200 * vel * NumDi(Elem("nemici", g.tipo), "velocita", 100) / 100.0f;
            g.t += dt;
            float yMeta = yF[g.f] - 150;
            if (g.stato == 0) { g.y += v * dt; if (g.y >= yMeta) { g.y = yMeta; g.stato = 1; g.t = 0; } }
            else if (g.stato == 1) {
                if (g.t > NumDi(Liv(), "tiri", 2) * (0.7f + 0.3f * caso.F()) / (0.85f + 0.3f * regista.sfida)) {
                    g.t = 0; g.tiri++;
                    Pigna pg; pg.x = g.x; bool alta = caso.P(0.5f); pg.y = yF[g.f] - (alta ? 100.0f : 26.0f); pg.vx = (g.lato ? -1.0f : 1.0f) * vp; pg.vy = 0;
                    pigne.push_back(pg); Suona("ma_tiro");
                    if (g.tiri >= 2) {
                        if (caso.F() * 100 < NumDi(Liv(), "atterra", 30)) { g.stato = 2; g.y = yF[g.f]; g.x = g.lato ? 1800.0f : 120.0f; g.dir = g.lato ? -1 : 1; }
                        else if (caso.P(0.5f)) { g.f = caso.I(0, F - 1); g.stato = yF[g.f] - 150 > g.y ? 0 : 3; g.tiri = 0; if (g.stato == 3) g.stato = 4; }
                        else g.stato = 3;
                    }
                }
            } else if (g.stato == 2) {   // cammina sul piano verso la mamma
                g.x += g.dir * v * 0.6f * dt;
                if (g.x < 60 || g.x > 1860) g.via = true;
            } else if (g.stato == 4) {   // sale a un piano piu' in alto
                g.y -= v * dt; if (g.y <= yF[g.f] - 150) { g.y = yF[g.f] - 150; g.stato = 1; g.t = 0; }
            } else { g.y -= v * 1.3f * dt; if (g.y < HUD) g.via = true; }
            if (g.stato == 2 && scalaE < 0 && g.f == fE && std::fabs(g.x - ex) < 50 && hSalto < 60) { part.Esplosione({ ex, ey - 60 }, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        gazze.erase(std::remove_if(gazze.begin(), gazze.end(), [](const Gazza& g) { return g.via; }), gazze.end());
        // ---- il Gazzone lascia cadere le pigne ----
        if (IntDi(Liv(), "gazzone", 1)) {
            tGazzone -= dt; tGazzoneAnim = std::max(0.0f, tGazzoneAnim - dt);
            xGazzone += (ex - xGazzone) * std::min(1.0f, dt * 0.6f);
            if (tGazzone <= 0) { tGazzone = 4.5f / (0.85f + 0.3f * regista.sfida); tGazzoneAnim = 0.4f; Pigna pg; pg.x = xGazzone; pg.y = HUD + 80; pg.vx = 0; pg.vy = 100; pg.cade = true; pigne.push_back(pg); }
        }
        // ---- pigne ----
        float hE = Alt();
        for (auto& pg : pigne) {
            if (pg.cade) { pg.vy += 900 * dt; pg.y += pg.vy * dt; if (pg.y > 1100) pg.via = true; }
            else { pg.x += pg.vx * dt; if (pg.x < -40 || pg.x > 1960) pg.via = true; }
            pg.giro += dt * 600;
            bool tocca = std::fabs(pg.x - ex) < 34 && pg.y > ey - hE - 14 && pg.y < ey + 6;
            if (tocca) { part.Esplosione({ ex, ey - 60 }, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        pigne.erase(std::remove_if(pigne.begin(), pigne.end(), [](const Pigna& g) { return g.via; }), pigne.end());
        regista.Osserva(dt, ex / 1920, ey / 1080, p.fuoco);
    }
    void Pugno() {
        float ey = YEroe(), hE = Alt();
        for (auto& pg : pigne) {
            float rel = (pg.x - ex) * vista;
            if (rel > -10 && rel < 150 && pg.y > ey - hE - 50 && pg.y < ey + 10) { pg.via = true; Suona("ma_spacca"); Punti(IntDi(Gen(), "puntiPigna", 100), { pg.x, pg.y - 30 }, Hex(0xffffff), 30); part.Esplosione({ pg.x, pg.y }, Hex(0x8a5a2a), 14, 200, 5, 0.5f); regista.Bersaglio(); }
        }
        for (auto& g : gazze) {
            if (g.stato != 2 || g.f != fE) continue;
            float rel = (g.x - ex) * vista;
            if (rel > -10 && rel < 160) { g.stato = 3; g.y = yF[g.f] - 60; Suona("ma_gazza"); Punti(IntDi(Gen(), "puntiGazza", 200), { g.x, yF[g.f] - 120 }, Hex(0xffe066), 36); regista.Bersaglio(); }
        }
    }
    void StatoExtra(json& j) const override { json a = json::array(); for (auto& b : bacche) a.push_back(b.presa ? 1 : 0); j["bacche"] = a; j["campana"] = campanaSuonata; }
    void RipristinaExtra(const json& j) override {
        if (j.contains("bacche") && j["bacche"].is_array()) for (size_t i = 0; i < bacche.size() && i < j["bacche"].size(); i++) bacche[i].presa = j["bacche"][i].get<int>() != 0;
        campanaSuonata = j.value("campana", campanaSuonata);
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float ey = YEroe();
        if (scalaE >= 0) {
            // sulla scala: aspetta se arriva una pigna al piano dove si arriva
            p.y = -1;
            for (auto& pg : pigne) if (pg.cade && std::fabs(pg.x - ex) < 60 && pg.y < ey && pg.y > ey - 400) p.y = st < 0.5f ? 1.0f : -1.0f;
            return p;
        }
        bool inAria = hSalto > 0 || vSalto > 0;
        // pigne in arrivo
        for (auto& pg : pigne) {
            if (pg.cade) {
                if (std::fabs(pg.x - ex) < 70 && pg.y < ey && pg.y > ey - 500) { p.x = pg.x > ex ? -1.0f : 1.0f; return p; }
                continue;
            }
            if (std::fabs(pg.y - (yF[fE] - 60)) > 70) continue;
            float d = (ex - pg.x) * (pg.vx > 0 ? 1 : -1);
            if (d < -20 || d > 260) continue;
            bool alta = pg.y < yF[fE] - 60;
            if (d < 150 && !inAria) { if ((pg.x - ex) * vista < 0) { p.x = pg.x > ex ? 1.0f : -1.0f; } p.fuoco = p.fuocoP = tPugno <= 0 && (pg.x - ex) * vista > 0; if (p.fuoco) return p; }
            if (d < 120) { if (alta) p.y = 1; else if (!inAria) p.bomba = p.bombaP = true; return p; }
        }
        // gazze che camminano: pugno
        for (auto& g : gazze) if (g.stato == 2 && g.f == fE && std::fabs(g.x - ex) < 200) {
            if ((g.x - ex) * vista < 0) { p.x = g.x > ex ? 1.0f : -1.0f; return p; }
            if (std::fabs(g.x - ex) < 140) { p.fuoco = p.fuocoP = tPugno <= 0; return p; }
        }
        // la meta: la scala per salire, o il piccolo
        float meta = fE == F - 1 ? xPiccolo : scale[fE].x;
        // bacche lungo la strada
        for (auto& b : bacche) if (!b.presa && b.f == fE && std::fabs(b.x - ex) < 200 && (b.x - ex) * (meta - ex) > 0) { meta = b.x; break; }
        if (std::fabs(meta - ex) > 8) p.x = meta > ex ? 1.0f : -1.0f;
        else if (fE < F - 1) p.y = -1;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x9ad0f0)), roc = ColoreDi(Liv(), "roccia", Hex(0x9a8a7a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, cielo, Color{ (unsigned char)std::min(255, cielo.r + 40), (unsigned char)std::min(255, cielo.g + 30), (unsigned char)std::min(255, cielo.b + 10), 255 });
            // montagne lontane
            for (int i = 0; i < 7; i++) { float x = i * 320.0f - 100, h = 380 + (i % 3) * 90; DrawTriangle({ x, 1080 }, { x + 420, 1080 }, { x + 210, 1080 - h }, Color{ (unsigned char)(roc.r * 0.7f), (unsigned char)(roc.g * 0.75f), (unsigned char)(roc.b * 0.85f), 160 }); DrawTriangle({ x + 160, 1080 - h + 70 }, { x + 260, 1080 - h + 70 }, { x + 210, 1080 - h }, Hex(0xffffff, 180)); }
            // pini
            for (int i = 0; i < 14; i++) { float x = i * 140.0f + 40, y = 1050; DrawTriangle({ x - 40, y }, { x + 40, y }, { x, y - 160 }, Hex(0x2a5a3a, 200)); }
        }
        // colonne laterali dove scendono le gazze
        DrawRectangleRec({ 20, HUD, 80, 1080 - HUD }, Color{ (unsigned char)(roc.r * 0.6f), (unsigned char)(roc.g * 0.6f), (unsigned char)(roc.b * 0.6f), 220 });
        DrawRectangleRec({ 1820, HUD, 80, 1080 - HUD }, Color{ (unsigned char)(roc.r * 0.6f), (unsigned char)(roc.g * 0.6f), (unsigned char)(roc.b * 0.6f), 220 });
        // scale (di legno e corda)
        for (auto& s : scale) {
            float a = yF[s.f], b = yF[s.f + 1];
            DrawRectangleRec({ s.x - 26, b, 8, a - b }, Hex(0x8a5a2a)); DrawRectangleRec({ s.x + 18, b, 8, a - b }, Hex(0x8a5a2a));
            for (float y = b + 16; y < a - 2; y += 24) DrawRectangleRec({ s.x - 20, y, 40, 7 }, Hex(0xb07a3a));
        }
        // piani di roccia
        for (int f = 0; f < F; f++) {
            float y = yF[f];
            DrawRectangleRounded({ 90, y, 1740, 30 }, 0.4f, 6, roc);
            DrawRectangleRounded({ 90, y, 1740, 9 }, 0.5f, 6, Color{ (unsigned char)std::min(255, roc.r + 50), (unsigned char)std::min(255, roc.g + 50), (unsigned char)std::min(255, roc.b + 40), 255 });
            for (int k = 0; k < 30; k++) DrawCircleV({ 120.0f + k * 58, y + 18 + (k % 3) * 3 }, 3, Color{ (unsigned char)(roc.r * 0.6f), (unsigned char)(roc.g * 0.6f), (unsigned char)(roc.b * 0.6f), 255 });
            for (int k = 0; k < 22; k++) if ((k * 7 + f) % 5 == 0) DrawEllipse(130 + k * 80, (int)y - 2, 14, 6, Hex(0x5ab83a));
        }
        // bacche, campana, piccolo
        for (auto& b : bacche) if (!b.presa) arcade::Sprite(tBacca[b.tipo], b.x, yF[b.f] - 30, 0.6f);
        if (!campanaSuonata) arcade::Sprite(tCampana, xCampana, yF[F - 1] - 70 + std::sin(tempo * 3) * 4, 0.6f, std::sin(tempo * 4) * 8);
        arcade::Sprite(tPiccolo, xPiccolo, yF[F - 1] - 48 - std::fabs(std::sin(tempo * 4)) * 10, 0.42f, 0, WHITE, xPiccolo > 960);
        if (InGioco() && ((int)(tempo * 2)) % 2) Scritta("MAMMA!", xPiccolo, yF[F - 1] - 130, 26, Hex(0xffffff), 0);
        // il Gazzone
        if (IntDi(Liv(), "gazzone", 1)) arcade::Sprite(tGaz[2][tGazzoneAnim > 0 || ((int)(tempo * 4)) % 2 ? 1 : 0], xGazzone, HUD + 60, 0.9f);
        // gazze
        for (size_t i = 0; i < gazze.size(); i++) {
            const Gazza& g = gazze[i];
            bool flip = g.stato == 2 ? g.dir < 0 : g.lato == 1;
            float y = g.stato == 2 ? g.y - 40 : g.y;
            if (DisegnaGrafica(Elem("nemici", g.tipo), { g.x, y }, 80, "corsa|fermo", tempo, flip)) continue;
            arcade::Sprite(tGaz[g.tipo][((int)(tempo * 10) + (int)i) % 2], g.x, y, 0.75f, 0, WHITE, flip);
        }
        // pigne
        for (auto& pg : pigne) arcade::Sprite(tPigna, pg.x, pg.y, 0.75f, pg.giro);
        // la mamma
        float ey = YEroe();
        float sc = AE / 236.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : scalaE >= 0 ? "sale" : tPugno > 0 ? "attacco" : hSalto > 0 ? "salto" : "corsa|fermo";
        if (!EroeProprio({ ex, ey - AE * 0.5f }, AE, an, vista < 0)) {
            int a = scalaE >= 0 ? 5 : tPugno > 0 ? 3 : abbassata ? 4 : std::fabs(padX) > 0.4f ? 1 + ((int)(tempo * 8)) % 2 : 0;
            float rot = InMorte() ? std::sin(tempo * 20) * 25 : 0;
            arcade::Sprite(tMamma[a], ex, ey - 118 * sc, sc, rot, WHITE, vista < 0 && scalaE < 0);
        }
    }
    void Aggiorna(float dt, const Pad& p) override { padX = p.x; Sala::Aggiorna(dt, p); }
    void HudExtra() override { Scritta("PIANO " + std::to_string((scalaE >= 0 ? scale[scalaE].f : fE) + 1) + " / " + std::to_string(F), 520, 46, 30, Hex(0x9ae86a), -1); }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tMamma[0], x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaMarmotta() { return std::unique_ptr<GiocoArcade>(new Marmotta()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaMarmotta() { return sala::CreaMarmotta(); }
}  // namespace arcade
