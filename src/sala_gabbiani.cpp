// ROTTA DEI GABBIANI - sparatutto verticale con aerei a elica sopra l'oceano (genere del "giro della morte", 1984).
// Gioco originale di Mario Petramale - Elvantis.
//
// Il Gabbiano, idrovolante rosso della pilota Marina, decolla dalla portaerei Libeccio e vola verso nord
// sopra isole, scogli e flotte nemiche. Le squadriglie dei Passeri scendono e risalgono, le Rondini tagliano
// il cielo di traverso, i Falchi arrivano da dietro, i Bombardieri incassano molti colpi e le navi sparano dal mare.
// Abbattuta un'intera squadriglia rossa cade un premio: colpo doppio, due gregari ai fianchi, un giro in piu'
// o la Tempesta che spazza il cielo. Con Z si fa il giro della morte: per un attimo nessun colpo ti tocca.
// In fondo a ogni rotta aspetta l'Albatro, il grande aereo a sei motori.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { PASSERO, RONDINE, FALCO, BOMBARDIERE, NAVE, ALBATRO, PREMIO, NTIPI };
const char* NOMI_N[NTIPI] = { "Passero", "Rondine", "Falco", "Bombardiere", "Nave cannoniera", "Albatro", "Premio" };
const char* COL_N[NTIPI] = { "#6a8a5a", "#5a7ab8", "#b8a05a", "#7a7a8a", "#6a6a7a", "#4a5a6a", "#ffd23a" };
const int PUNTI_N[NTIPI] = { 100, 150, 200, 1000, 500, 20000, 1000 };
const int VITA_N[NTIPI] = { 1, 1, 2, 10, 6, 70, 1 };

struct Aereo { int tipo; float x, y, vx = 0, vy = 0, t = 0, tiro = 2, ang = 90; int vita = 1, stato = 0, squadra = -1; bool via = false; };
struct Colpo { float x, y, vx, vy; bool nemico; bool via = false; };

// aereo a elica visto dall'alto, muso in su, in una tela 192x192
void DipingiAereo(K& c, const std::string& corpo, const std::string& ali, const std::string& segno, float elica, bool bimotore = false) {
    Rett(c, 12, 72, 168, 34, 16, ali);                         // ala
    Rett(c, 12, 72, 168, 10, 5, sh(ali, 0.25f), false);
    Rett(c, 60, 156, 72, 18, 8, ali);                          // piano di coda
    Ovale(c, 96, 96, 18, 80, corpo);                           // fusoliera
    Ovale(c, 96, 74, 9, 16, "#bfe8ff");                        // abitacolo
    Tondo(c, 50, 89, 9, segno, false); Tondo(c, 142, 89, 9, segno, false);
    if (bimotore) { Ovale(c, 52, 70, 10, 26, sh(corpo, -0.15f)); Ovale(c, 140, 70, 10, 26, sh(corpo, -0.15f)); }
    float ex[3] = { 96, 52, 140 }, ey[3] = { 14, 44, 44 };
    for (int i = 0; i < (bimotore ? 3 : 1); i++) {
        c.save(); c.translate(ex[i], ey[i]); c.rotate(elica);
        Ovale(c, 0, 0, 26, 5, "rgba(40,40,40,0.55)", 0, false);
        c.restore();
        Tondo(c, ex[i], ey[i] + 2, 6, "#3a3a3a");
    }
    Lucido(c, 88, 54, 5, 18, 0);
}

class Gabbiani : public Sala {
public:
    const char* Nome() const override { return "gabbiani"; }
    std::string Titolo() const override { return "Rotta dei Gabbiani"; }
    std::string NomeEroe() const override { return "Marina"; }
    const char* Missione() const override { return "Vola verso nord sopra l'oceano e abbatti l'Albatro in fondo a ogni rotta!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta / mouse: guida il Gabbiano",
                 "Spazio / A / clic: spara (tieni premuto)",
                 "Z / X / B / clic destro: giro della morte (per un attimo nessun colpo ti tocca)",
                 "Abbatti tutta una squadriglia rossa: cade un premio (colpo doppio, gregari, giri, Tempesta)" };
    }
    json GeneralePredefinito() const override {
        return { { "corpo", "#d83a2a" }, { "ali", "#e8e0d0" }, { "segno", "#2a5ab8" }, { "velocitaEroe", 520 }, { "giri", 3 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("corpo", "Colore del Gabbiano"), Cn("ali", "Colore delle ali"), Cn("segno", "Colore delle coccarde"),
                             N("velocitaEroe", "Velocita' del Gabbiano", 200, 1000, 10), N("giri", "Giri della morte per rotta", 0, 10, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Rotta 1 - Le Isole Verdi", "Rotta 2 - Lo Stretto dei Venti", "Rotta 3 - L'Arcipelago", "Rotta 4 - La Flotta Grigia",
                                "Rotta 5 - Il Mare in Tempesta", "Rotta 6 - Gli Scogli di Corallo", "Rotta 7 - Il Mare del Nord", "Rotta 8 - Il Nido dell'Albatro" };
        const char* mari[8] = { "#2a7ab8", "#2a6aa8", "#2a8ab0", "#3a6a8a", "#2a4a6a", "#2aa0b8", "#3a5a78", "#2a3a5a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "durata", 70 + 6 * k }, { "squadriglie", std::max(1.2, 2.6 - 0.15 * k) }, { "tiri", std::max(1.0, 2.8 - 0.2 * k) },
                          { "bombardieri", 2 + k / 2 }, { "navi", k == 0 ? 2 : 3 + k / 2 }, { "vitaAlbatro", 70 + 15 * k }, { "mare", mari[k] },
                          { "velocita", 1.0 + 0.04 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("durata", "Secondi prima dell'Albatro", 10, 400, 5), N("squadriglie", "Secondi fra le squadriglie", 0.3, 8, 0.1, "%.1f"),
                             N("tiri", "Secondi fra i tiri nemici", 0.4, 8, 0.1, "%.1f"), N("bombardieri", "Bombardieri", 0, 20, 1), N("navi", "Navi cannoniere", 0, 20, 1),
                             N("vitaAlbatro", "Colpi per abbattere l'Albatro", 5, 500, 5), Cn("mare", "Colore del mare") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Passeri, Rondini, Falchi, Bombardieri, Navi cannoniere, l'Albatro e il colore dei premi.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 50000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gb_sparo", "Mitragliatrice" }, { "gb_scoppio", "Aereo abbattuto" }, { "gb_tiro", "Tiro nemico" }, { "gb_giro", "Giro della morte" },
                 { "gb_premio", "Premio preso" }, { "gb_albatro", "Arriva l'Albatro" }, { "gb_tempesta", "Tempesta" }, { "gb_colpito", "Colpo a segno su un grosso" } };
    }
    void CreaSuoni() override {
        CreaSuono("gb_sparo", 0.06f, [](float t) { return 0.1f * Rumore() * Inviluppo(t, 0, 0.06f, 2.5f) + 0.05f * Onda(1, 900 * t) * Inviluppo(t, 0, 0.05f, 2); });
        CreaSuono("gb_scoppio", 0.35f, [](float t) { return 0.24f * Rumore() * Inviluppo(t, 0, 0.35f, 2) + 0.1f * Onda(0, (160 - 200 * t) * t) * Inviluppo(t, 0, 0.3f, 1.6f); });
        CreaSuono("gb_tiro", 0.1f, [](float t) { return 0.06f * Onda(2, (1200 - 3000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("gb_giro", 0.8f, [](float t) { return 0.12f * Onda(1, (180 + 300 * std::sin(t * 4)) * t) * Inviluppo(t, 0, 0.8f, 1.2f); });
        CreaSuono("gb_premio", 0.5f, [](float t) { static const float m[] = { 659, 784, 1047, 1319 }; int n = std::min(3, (int)(t * 8)); return 0.15f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.4f); });
        CreaSuono("gb_albatro", 1.6f, [](float t) { return 0.14f * Onda(1, (90 + 12 * std::sin(t * 30)) * t) * Inviluppo(t, 0, 1.6f, 1.1f); });
        CreaSuono("gb_tempesta", 1.2f, [](float t) { return 0.34f * Rumore() * Inviluppo(t, 0, 1.2f, 1.3f); });
        CreaSuono("gb_colpito", 0.05f, [](float t) { return 0.08f * Onda(2, 2400 * t) * Inviluppo(t, 0, 0.05f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Gabbiani - Decollo dal Libeccio", 128, 8, "G4:1 C5:1 E5:1 G5:2 E5:1 G5:1 A5:2 G5:1 E5:1 F5:2 D5:2 E5:1 F5:1 G5:1 A5:1 B5:1 C6:1 B5:1 D6:1 C6:4",
                    "C3:2 A2:2 F2:2 G2:2 C3:2 A2:2 D3:2 G2:2", "C1:1 C2:1 A0:1 A1:1 F0:1 F1:1 G0:1 G1:1", "K.hSK.hSK.hSK.hS", 3, 1),
            Componi("Gabbiani - Sopra le onde", 140, 8, "E5:1 D5:1 C5:1 D5:1 E5:2 G5:2 A5:1 G5:1 E5:1 D5:1 C5:2 A4:2 C5:1 D5:1 E5:1 G5:1 A5:1 C6:1 B5:1 G5:1 A5:4",
                    "A2:2 F2:2 C3:2 G2:2 A2:2 F2:2 G2:2 E2:2", "A0:1 A1:1 F0:1 F1:1 C1:1 C2:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Gabbiani - Squadriglia", 156, 8, "D5:1 D5:1 A5:1 D5:1 F5:1 G5:1 A5:1 C6:1 Bb5:1 A5:1 G5:1 F5:1 E5:2 A4:2 D5:1 E5:1 F5:1 G5:1 A5:1 Bb5:1 C#6:1 E6:1 D6:4",
                    "D3:2 Bb2:2 G2:2 A2:2 D3:2 Bb2:2 G2:2 A2:2", "D1:1 D2:1 Bb0:1 Bb1:1 G0:1 G1:1 A0:1 A1:1", "KhKhShKhKhKhShKh", 3, 1),
            Componi("Gabbiani - L'Albatro", 168, 8, "C5:1 G4:1 C5:1 Eb5:1 G5:2 F5:1 Eb5:1 D5:1 Eb5:1 F5:1 G5:1 Ab5:2 G5:2 F5:1 Eb5:1 D5:1 C5:1 B4:1 D5:1 G5:1 F5:1 Eb5:4",
                    "C3:1 Eb3:1 Ab2:1 C3:1 F2:1 Ab2:1 G2:1 B2:1", "C1:1 C2:1 Ab0:1 Ab1:1 F0:1 F1:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Aereo> aerei;
    std::vector<Colpo> colpi;
    std::vector<int> squadre;   // quanti aerei restano di ogni squadriglia rossa
    float px = 960, py = 900, camY = 0, tSparo = 0, tSquadra = 2, tGrosso = 8, tNave = 5, giro = 0, durata = 70;
    int potenza = 0, gregari = 0, giri = 3, premi = 0;
    bool albatroFuori = false;
    Texture2D tEroe[2]{}, tNem[NTIPI][2]{}, tGreg[2]{}, tIsola[3]{};
    std::string firma;

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string co = Esa(ColoreDi(Gen(), "corpo", Hex(0xd83a2a))), al = Esa(ColoreDi(Gen(), "ali", Hex(0xe8e0d0))), se = Esa(ColoreDi(Gen(), "segno", Hex(0x2a5ab8)));
        std::string f = co + al + se;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xc8c8d8)));
        if (f == firma && tEroe[0].id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xc8c8d8))); };
        for (int fr = 0; fr < 2; fr++) {
            float el = fr * 0.8f;
            Libera(tEroe[fr]); tEroe[fr] = Dipinto(192, 192, [&](K& c) {
                DipingiAereo(c, co, al, se, el);
                Ovale(c, 30, 120, 14, 24, sh(co, -0.1f)); Ovale(c, 162, 120, 14, 24, sh(co, -0.1f));   // galleggianti dell'idrovolante
                Rett(c, 92, 40, 8, 100, 4, "#ffffff", false);
            });
            Libera(tGreg[fr]); tGreg[fr] = Dipinto(192, 192, [&](K& c) { DipingiAereo(c, sh(co, 0.2f), al, se, el); });
            for (int k : { PASSERO, RONDINE, FALCO }) {
                Libera(tNem[k][fr]); tNem[k][fr] = Dipinto(192, 192, [&](K& c) { DipingiAereo(c, C(k), sh(C(k), k == RONDINE ? 0.2f : -0.15f), "#f0f0f0", el); });
            }
            Libera(tNem[BOMBARDIERE][fr]); tNem[BOMBARDIERE][fr] = Dipinto(192, 192, [&](K& c) { DipingiAereo(c, C(BOMBARDIERE), sh(C(BOMBARDIERE), -0.2f), "#e84a3a", el, true); });
            Libera(tNem[NAVE][fr]); tNem[NAVE][fr] = Dipinto(128, 320, [&](K& c) {   // cannoniera vista dall'alto, prua in giu'
                Poli(c, { 64, 312, 110, 250, 110, 30, 18, 30, 18, 250 }, C(NAVE));
                Poli(c, { 64, 296, 98, 248, 98, 42, 30, 42, 30, 248 }, sh(C(NAVE), 0.2f), false);
                Rett(c, 38, 110, 52, 80, 8, sh(C(NAVE), -0.2f));
                Tondo(c, 64, 230, 22, sh(C(NAVE), -0.3f)); Rett(c, 58, 230, 12, 50, 4, "#2a2a2a");
                Tondo(c, 64, 70, 18, sh(C(NAVE), -0.3f)); Rett(c, 58, 70, 12, 40, 4, "#2a2a2a");
                Tondo(c, 64, 150, 12, fr ? "#ff5a3a" : "#ffd23a", false);
            });
            Libera(tNem[ALBATRO][fr]); tNem[ALBATRO][fr] = Dipinto(560, 400, [&](K& c) {   // grande aereo a sei motori, muso in giu'
                std::string b = C(ALBATRO);
                Rett(c, 10, 150, 540, 70, 30, sh(b, 0.1f));
                Rett(c, 180, 20, 200, 40, 16, sh(b, 0.1f));
                Ovale(c, 280, 200, 50, 190, b);
                Ovale(c, 280, 350, 26, 32, "#bfe8ff");
                for (int i = 0; i < 6; i++) {
                    float x = 60 + i * 88 + (i >= 3 ? 6 : 0);
                    Ovale(c, x, 220, 18, 44, sh(b, -0.2f));
                    c.save(); c.translate(x, 268); c.rotate(el + i); Ovale(c, 0, 0, 34, 6, "rgba(40,40,40,0.55)", 0, false); c.restore();
                    Tondo(c, x, 268, 7, "#3a3a3a");
                }
                Tondo(c, 120, 180, 16, "#e84a3a", false); Tondo(c, 440, 180, 16, "#e84a3a", false);
                Lucido(c, 250, 120, 14, 60, 0);
            });
        }
        for (int i = 0; i < 3; i++) {
            Libera(tIsola[i]); tIsola[i] = Dipinto(384, 320, [&](K& c) {
                Caso r; r.Semina(70 + i * 13);
                c.beginPath();
                for (int k = 0; k <= 16; k++) { float a = k * 2 * PI_F / 16, rr = 130 + r.F(-30, 30); float x = 192 + std::cos(a) * rr * 1.2f, y = 160 + std::sin(a) * rr * 0.9f; if (k == 0) c.moveTo(x, y); else c.lineTo(x, y); }
                c.closePath(); c.fillStyle(V("#e8d8a0")); c.fill();
                Ovale(c, 192, 160, 140, 100, "#4a9a4a", 0, false);
                for (int k = 0; k < 7; k++) Tondo(c, 192 + r.F(-110, 110), 160 + r.F(-70, 70), r.F(18, 34), k % 2 ? "#3a8a3a" : "#5aaa4a", false);
                if (i == 2) { Tondo(c, 192, 150, 40, "#8a7a6a"); Tondo(c, 192, 150, 18, "#5a4a3a", false); }
            });
        }
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        aerei.clear(); colpi.clear(); squadre.clear();
        durata = NumDi(Liv(), "durata", 70);
        giri = IntDi(Gen(), "giri", 3); premi = 0; albatroFuori = false; camY = 0;
        tSquadra = 2; tGrosso = 10; tNave = 4;
        Rinasci();
    }
    void Rinasci() override {
        px = 960; py = 900; colpi.clear(); giro = 0;
        for (auto& a : aerei) if (a.tipo != ALBATRO && a.tipo != NAVE) a.via = true;
        aerei.erase(std::remove_if(aerei.begin(), aerei.end(), [](const Aereo& a) { return a.via; }), aerei.end());
        potenza = 0; gregari = 0;
        tSquadra = 2;
    }
    void StatoExtra(json& j) const override { j["giri"] = giri; }
    void RipristinaExtra(const json& j) override { giri = j.value("giri", giri); }

    bool Grosso(int t) const { return t == BOMBARDIERE || t == NAVE || t == ALBATRO; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vv = Velocita() * (0.85f + 0.3f * regista.sfida);
        float tiri = NumDi(Liv(), "tiri", 2.8f);
        camY -= 90 * dt;
        // ---- Gabbiano ----
        float ve = NumDi(Gen(), "velocitaEroe", 520);
        Vector2 m{ p.x, p.y };
        if (p.mouseMosso || p.clic) { Vector2 d{ p.mouse.x - px, p.mouse.y - py }; float l = Vector2Length(d); m = l > 12 ? Vector2Scale(d, 1 / std::max(l, 60.0f)) : Vector2{ 0, 0 }; }
        float lm = Vector2Length(m); if (lm > 1) m = Vector2Scale(m, 1 / lm);
        px = Clamp(px + m.x * ve * dt, 80.0f, 1840.0f); py = Clamp(py + m.y * ve * dt, (float)HUD + 120, 1020.0f);
        if (giro > 0) giro -= dt;
        if ((p.bombaP || p.clicDxP) && giro <= 0 && giri > 0) { giri--; giro = 1.3f; Suona("gb_giro"); }
        // ---- spari ----
        tSparo -= dt;
        if ((p.fuoco || p.clic) && tSparo <= 0 && giro <= 0) {
            tSparo = 0.11f;
            int n = potenza >= 1 ? 2 : 1;
            for (int i = 0; i < n; i++) colpi.push_back({ px + (n == 2 ? (i ? 14.0f : -14.0f) : 0.0f), py - 60, 0, -1500, false });
            if (potenza >= 2) { colpi.push_back({ px - 30, py - 40, -260, -1450, false }); colpi.push_back({ px + 30, py - 40, 260, -1450, false }); }
            for (int g = 0; g < gregari; g++) colpi.push_back({ px + (g ? 120.0f : -120.0f), py - 20, 0, -1500, false });
            Suona("gb_sparo");
        }
        // ---- arrivi ----
        bool finale = tGioco > durata;
        if (finale && !albatroFuori) {
            albatroFuori = true;
            Aereo a; a.tipo = ALBATRO; a.x = 960; a.y = HUD - 260; a.vita = IntDi(Liv(), "vitaAlbatro", 70); a.tiro = 2;
            aerei.push_back(a); Suona("gb_albatro"); Scritta2("L'ALBATRO!", { 960, 420 }, Hex(0xffd23a), 60, 1.6f);
        }
        tSquadra -= dt;
        if (tSquadra <= 0 && !finale) {
            tSquadra = NumDi(Liv(), "squadriglie", 2.6f) * caso.F(0.7f, 1.3f) / (0.85f + 0.3f * regista.sfida);
            int tipo = caso.P(0.5f) ? PASSERO : caso.P(0.6f) ? RONDINE : FALCO;
            int n = tipo == PASSERO ? caso.I(4, 6) : tipo == RONDINE ? caso.I(3, 5) : caso.I(1, 3);
            bool rossa = caso.P(0.3f);
            int sq = -1; if (rossa) { sq = (int)squadre.size(); squadre.push_back(n); }
            float x0 = caso.F(300, 1620), lato = caso.P(0.5f) ? -1.0f : 1.0f;
            for (int i = 0; i < n; i++) {
                Aereo a; a.tipo = tipo; a.squadra = sq; a.vita = VITA_N[tipo]; a.tiro = caso.F(0.6f, 2.0f) * tiri;
                if (tipo == PASSERO) { a.x = x0 + (i - n / 2) * 90; a.y = HUD - 80 - i * 60; a.vy = 360; a.vx = 0; }
                else if (tipo == RONDINE) { a.x = lato < 0 ? -80.0f - i * 110 : 2000.0f + i * 110; a.y = caso.F(260, 520) + i * 20; a.vx = -lato * 420; a.vy = 60; a.t = -i * 0.25f; }
                else { a.x = x0 + (i - n / 2) * 140; a.y = 1160 + i * 70; a.vy = -420; }
                aerei.push_back(a);
            }
        }
        tGrosso -= dt;
        if (tGrosso <= 0 && !finale) {
            tGrosso = durata / std::max(1, IntDi(Liv(), "bombardieri", 2)) * caso.F(0.8f, 1.2f);
            Aereo a; a.tipo = BOMBARDIERE; a.x = caso.F(400, 1520); a.y = HUD - 100; a.vy = 90; a.vita = VITA_N[BOMBARDIERE]; a.tiro = 1.5f; aerei.push_back(a);
        }
        tNave -= dt;
        if (tNave <= 0 && !finale) {
            tNave = durata / std::max(1, IntDi(Liv(), "navi", 2)) * caso.F(0.8f, 1.2f);
            Aereo a; a.tipo = NAVE; a.x = caso.F(300, 1620); a.y = HUD - 180; a.vy = 70; a.vita = VITA_N[NAVE]; a.tiro = 1.5f; aerei.push_back(a);
        }
        // ---- nemici ----
        for (auto& a : aerei) {
            if (a.via) continue;
            float v = vv * NumDi(Elem("nemici", a.tipo), "velocita", 100) / 100.0f;
            a.t += dt;
            switch (a.tipo) {
            case PASSERO:   // scende, curva e risale
                if (a.stato == 0) { a.y += a.vy * v * dt; if (a.y > 560 + (a.x < 960 ? 40 : 0)) a.stato = 1; }
                else { a.stato++; float k = Clamp(a.t * 0.2f, 0.0f, 1.0f); a.vx += (a.x < px ? -1 : 1) * 80 * dt; a.vy -= 900 * dt * (1 + k); a.x += a.vx * v * dt; a.y += a.vy * v * dt; }
                break;
            case RONDINE: if (a.t > 0) { a.x += a.vx * v * dt; a.y += (a.vy + std::sin(a.t * 2.2f) * 140) * v * dt; } break;
            case FALCO:     // da dietro: sale veloce, poi rallenta e spara, poi esce in alto
                a.y += a.vy * v * dt; if (a.y < 500 && a.stato == 0) { a.stato = 1; a.vy = -120; } if (a.stato == 1 && a.t > 4) a.vy = -500;
                a.x += (px - a.x) * 0.3f * dt;
                break;
            case BOMBARDIERE: a.y += (a.y < 360 ? a.vy * 2 : a.vy * 0.25f) * v * dt; a.x += std::sin(a.t * 0.6f) * 60 * dt; if (a.t > 22) a.y += 200 * dt; break;
            case NAVE: a.y += a.vy * dt; break;
            case ALBATRO:
                if (a.y < 300) a.y += 110 * dt;
                a.x = 960 + std::sin(a.t * 0.35f) * 560;
                break;
            case PREMIO: a.y += 110 * dt; a.x += std::sin(a.t * 3) * 120 * dt; break;
            }
            // tiri
            if (a.tipo != PREMIO) {
                a.tiro -= dt;
                bool puo = a.y > HUD + 20 && a.y < py - 140 && (a.tipo != PASSERO || a.stato == 0) && (a.tipo != RONDINE || a.t > 0.3f);
                if (a.tiro <= 0 && puo) {
                    a.tiro = tiri * (a.tipo == ALBATRO ? 0.35f : a.tipo == BOMBARDIERE ? 0.6f : a.tipo == NAVE ? 0.8f : 1.6f) * caso.F(0.8f, 1.3f);
                    float dx = px - a.x, dy = py - a.y, d = std::max(1.0f, std::hypot(dx, dy)), sp = 340 * v;
                    if (a.tipo == ALBATRO || a.tipo == BOMBARDIERE) {
                        int n = a.tipo == ALBATRO ? 5 : 3;
                        for (int i = 0; i < n; i++) { float an = std::atan2(dy, dx) + (i - n / 2) * 0.22f; colpi.push_back({ a.x, a.y + 60, std::cos(an) * sp, std::sin(an) * sp, true }); }
                    } else colpi.push_back({ a.x, a.y + 30, dx / d * sp, dy / d * sp, true });
                    Suona("gb_tiro");
                }
            }
            if (a.y > 1300 || a.y < HUD - 600 || a.x < -400 || a.x > 2320) { a.via = true; if (a.squadra >= 0) squadre[a.squadra] = -99; continue; }
            // urti
            float r = a.tipo == ALBATRO ? 180.0f : a.tipo == BOMBARDIERE ? 70.0f : a.tipo == NAVE ? 0.0f : 44.0f;
            if (a.tipo == PREMIO) { if (std::hypot(a.x - px, a.y - py) < 70) { a.via = true; Premio(); } continue; }
            if (r > 0 && giro <= 0 && std::hypot(a.x - px, a.y - py) < r) { Schianto(); return; }
            if (r > 0 && gregari) for (int g = 0; g < 2 && gregari; g++) if (std::hypot(a.x - (px + (g ? 120 : -120)), a.y - py) < r * 0.7f) { PerdiGregari(); }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.x += c.vx * dt; c.y += c.vy * dt;
            if (c.y < HUD - 40 || c.y > 1120 || c.x < -40 || c.x > 1960) { c.via = true; continue; }
            if (c.nemico) {
                if (giro <= 0 && std::hypot(c.x - px, c.y - py) < 24) { c.via = true; Schianto(); return; }
                if (gregari && (std::hypot(c.x - px + 120, c.y - py) < 30 || std::hypot(c.x - px - 120, c.y - py) < 30)) { c.via = true; PerdiGregari(); }
                continue;
            }
            for (auto& a : aerei) {
                if (a.via || a.tipo == PREMIO) continue;
                float r = a.tipo == ALBATRO ? 160.0f : a.tipo == BOMBARDIERE ? 70.0f : a.tipo == NAVE ? 50.0f : 46.0f;
                bool dentro = a.tipo == NAVE ? std::fabs(c.x - a.x) < 50 && std::fabs(c.y - a.y) < 140 : a.tipo == ALBATRO ? std::fabs(c.x - a.x) < 260 && std::fabs(c.y - a.y) < 90 : std::hypot(a.x - c.x, a.y - c.y) < r;
                if (dentro) {
                    c.via = true;
                    if (--a.vita > 0) { part.Esplosione({ c.x, c.y }, Hex(0xffffff), 3, 140, 3, 0.2f); if (Grosso(a.tipo)) Suona("gb_colpito"); break; }
                    Abbatti(a); break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        aerei.erase(std::remove_if(aerei.begin(), aerei.end(), [](const Aereo& a) { return a.via; }), aerei.end());
        regista.Osserva(dt, px / 1920, py / 1080, p.fuoco);
    }
    void Abbatti(Aereo& a) {
        a.via = true;
        Color col = ColoreDi(Elem("nemici", a.tipo), "colore", Hex(0x6a8a5a));
        bool g = Grosso(a.tipo);
        part.Esplosione({ a.x, a.y }, Hex(0xffb04a), a.tipo == ALBATRO ? 90 : g ? 34 : 16, a.tipo == ALBATRO ? 800.0f : g ? 420.0f : 260.0f, 7, 0.7f);
        part.Esplosione({ a.x, a.y }, col, g ? 20 : 8, 300, 6, 0.6f);
        Suona("gb_scoppio");
        if (a.tipo == ALBATRO) Scuoti(1.2f);
        Punti(IntDi(Elem("nemici", a.tipo), "punti", PUNTI_N[a.tipo]), { a.x, a.y - 40 }, Hex(0xffe066), a.tipo == ALBATRO ? 60.0f : g ? 32.0f : 24.0f);
        regista.Bersaglio();
        if (a.squadra >= 0 && --squadre[a.squadra] == 0) {   // squadriglia rossa intera: premio
            Aereo p; p.tipo = PREMIO; p.x = a.x; p.y = a.y; p.stato = premi++ % 4; aerei.push_back(p);
            Scritta2("SQUADRIGLIA ABBATTUTA!", { 960, 380 }, Hex(0xff8a5a), 40, 1.0f);
        }
        if (a.tipo == ALBATRO) Completa();
    }
    void Premio() {
        Suona("gb_premio");
        int k = premi > 0 ? (premi - 1) % 4 : 0;
        const char* nomi[4] = { "COLPO DOPPIO!", "GREGARI!", "UN GIRO IN PIU'!", "TEMPESTA!" };
        if (k == 0) potenza = std::min(2, potenza + 1);
        else if (k == 1) gregari = 2;
        else if (k == 2) giri++;
        else { Suona("gb_tempesta"); Scuoti(0.6f); for (auto& a : aerei) if (!a.via && a.tipo != PREMIO && a.tipo != ALBATRO && a.y > HUD) Abbatti(a); for (auto& c : colpi) if (c.nemico) c.via = true; }
        Punti(IntDi(Elem("nemici", PREMIO), "punti", 1000), { px, py - 120 }, Hex(0xffe066), 28);
        Scritta2(nomi[k], { 960, 460 }, Hex(0xffe066), 46, 1.2f);
    }
    void PerdiGregari() {
        part.Esplosione({ px - 120, py }, Hex(0xffb04a), 14, 260, 5, 0.5f); part.Esplosione({ px + 120, py }, Hex(0xffb04a), 14, 260, 5, 0.5f);
        gregari = 0; Suona("gb_scoppio");
    }
    void Schianto() {
        part.Esplosione({ px, py }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ px, py }, ColoreDi(Gen(), "corpo", Hex(0xd83a2a)), 30, 400, 7, 1.0f);
        Suona("gb_scoppio");
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float vx = 960, vy = 880;
        const Aereo* t = nullptr; float best = 1e9f;
        for (auto& a : aerei) {
            if (a.via || a.y < HUD || a.y > py - 100) continue;
            float d = std::fabs(a.x - px) + (a.tipo == PREMIO ? -2000 : 0) + (a.tipo == NAVE ? 300 : 0);
            if (d < best) { best = d; t = &a; }
        }
        if (t) { vx = t->x; if (t->tipo == PREMIO) vy = t->y + 40; }
        Vector2 dir{ vx - px, vy - py };
        float l = Vector2Length(dir); dir = l > 1 ? Vector2Scale(dir, 1 / std::max(l, 120.0f)) : Vector2{ 0, 0 };
        bool pericolo = false;
        for (auto& c : colpi) if (c.nemico) {
            Vector2 rel{ px - c.x, py - c.y }; float d = Vector2Length(rel);
            if (d < 380 && Vector2DotProduct(rel, { c.vx, c.vy }) > 0) { Vector2 lat = Vector2Normalize({ -c.vy, c.vx }); if (Vector2DotProduct(lat, rel) < 0) lat = Vector2Negate(lat); float miss = std::fabs(Vector2DotProduct(lat, rel)); if (miss < 110) dir = Vector2Add(dir, Vector2Scale(lat, 4.0f * (1.2f - miss / 110) * (1.4f - d / 380))); if (miss < 26 && d < 110) pericolo = true; }
        }
        for (auto& a : aerei) {
            if (a.via || a.tipo == PREMIO || a.tipo == NAVE) continue;
            float r = a.tipo == ALBATRO ? 380.0f : a.tipo == BOMBARDIERE ? 230.0f : 190.0f;
            Vector2 rel{ px - a.x, py - a.y }; float d = Vector2Length(rel);
            if (d < r) { dir = Vector2Add(dir, Vector2Scale(Vector2Normalize(rel), 3.0f * (1.2f - d / r))); if (d < r * 0.4f) pericolo = true; }
        }
        if (px < 220) dir.x += (220 - px) / 80; if (px > 1700) dir.x -= (px - 1700) / 80;
        if (py > 980) dir.y -= (py - 980) / 40; if (py < 640) dir.y += (640 - py) / 60;
        float L = Vector2Length(dir); if (L > 1) dir = Vector2Scale(dir, 1 / L);
        p.x = dir.x; p.y = dir.y;
        p.fuoco = p.fuocoP = true;
        if (pericolo && giro <= 0 && giri > 0) p.bomba = p.bombaP = true;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color mare = ColoreDi(Liv(), "mare", Hex(0x2a7ab8));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, HUD, 1920, 1080 - HUD, Mescola(mare, BLACK, 0.15f), Mescola(mare, WHITE, 0.08f));
            const float T = 120;
            int r0 = (int)std::floor((camY + HUD) / T) - 1, r1 = (int)std::floor((camY + 1080) / T) + 1;
            for (int r = r0; r <= r1; r++) {
                float sy = r * T - camY;
                for (int k = 0; k < 5; k++) { unsigned h = (unsigned)(r * 5 + k + 4242); float x = Hash01(h * 7) * 1920, y = sy + Hash01(h * 7 + 1) * T; if (y > HUD) DrawLineEx({ x, y }, { x + 40 + 50 * Hash01(h * 9), y }, 3, ConAlfa(WHITE, 0.18f + 0.1f * std::sin(tempo * 2 + x))); }
            }
            // isole
            const float TI = 900;
            int i0 = (int)std::floor((camY + HUD - 400) / TI), i1 = (int)std::floor((camY + 1080 + 400) / TI);
            for (int i = i0; i <= i1; i++) {
                unsigned h = (unsigned)(i * 31 + livello * 101 + 9);
                if (Hash01(h) < 0.3f) continue;
                float x = 200 + Hash01(h * 3) * 1520, y = i * TI + Hash01(h * 5) * 300 - camY;
                Bagliore(x, y, 260, ConAlfa(Hex(0x8af0ff), 0.25f));
                arcade::Sprite(tIsola[h % 3], x, y, 0.8f + 0.5f * Hash01(h * 7));
            }
            // la portaerei al via
            float py0 = 700 - camY * 0 + (-camY) * 1.0f;
            if (py0 < 1400) { Rett2(860, py0, 200, 700, Hex(0x5a5a6a)); DrawRectangle(940, (int)py0 + 20, 40, 660, Hex(0x8a8a9a)); for (int k = 0; k < 10; k++) DrawRectangle(956, (int)py0 + 40 + k * 64, 8, 30, Hex(0xffffff, 180)); }
        }
        // navi (sul mare)
        for (auto& a : aerei) if (a.tipo == NAVE) {
            DrawEllipse((int)a.x, (int)a.y - 170, 30, 50, ConAlfa(WHITE, 0.25f));   // scia
            if (!DisegnaGrafica(Elem("nemici", a.tipo), { a.x, a.y }, 120, "fermo", tempo, false)) arcade::Sprite(tNem[NAVE][((int)(tempo * 4)) % 2], a.x, a.y, 0.8f);
        }
        // ombre degli aerei
        for (auto& a : aerei) if (a.tipo != NAVE && a.tipo != PREMIO) { float s = a.tipo == ALBATRO ? 2.6f : a.tipo == BOMBARDIERE ? 1.1f : 0.6f; DrawEllipse((int)a.x + 60, (int)a.y + 90, 50 * s, 18 * s, ConAlfa(BLACK, 0.18f)); }
        if (!InMorte()) DrawEllipse((int)px + 60, (int)py + 90 - (giro > 0 ? 40 : 0), 36, 14, ConAlfa(BLACK, 0.2f));
        for (auto& a : aerei) {
            if (a.tipo == NAVE) continue;
            int fr = ((int)(tempo * 20)) % 2;
            if (a.tipo == PREMIO) {
                const char* lett[4] = { "2x", "G", "+1", "T" };
                float pul = 1 + 0.1f * std::sin(tempo * 8);
                Bagliore(a.x, a.y, 50 * pul, ConAlfa(ColoreDi(Elem("nemici", PREMIO), "colore", Hex(0xffd23a)), 0.6f));
                DrawCircleV({ a.x, a.y }, 30 * pul, ColoreDi(Elem("nemici", PREMIO), "colore", Hex(0xffd23a)));
                DrawRing({ a.x, a.y }, 26 * pul, 30 * pul, 0, 360, 32, WHITE);
                Scritta(lett[a.stato % 4], a.x, a.y - 16, 30, Hex(0x3a2a1a), 0, false);
                continue;
            }
            if (DisegnaGrafica(Elem("nemici", a.tipo), { a.x, a.y }, a.tipo == ALBATRO ? 400 : 90, "corsa", tempo, false)) continue;
            float rot = 180;
            if (a.tipo == PASSERO && a.stato > 0) rot = std::atan2(a.vy, a.vx) * RAD2DEG + 90;
            if (a.tipo == RONDINE) rot = std::atan2(a.vy + std::sin(a.t * 2.2f) * 140, a.vx) * RAD2DEG + 90;
            if (a.tipo == FALCO) rot = a.vy < 0 ? 0 : 180;
            float sc = a.tipo == ALBATRO ? 0.9f : a.tipo == BOMBARDIERE ? 0.85f : 0.5f;
            Color tinta = a.squadra >= 0 ? Hex(0xff8a7a) : WHITE;
            if (a.tipo == ALBATRO) arcade::Sprite(tNem[ALBATRO][fr], a.x, a.y, sc);
            else arcade::Sprite(tNem[a.tipo][fr], a.x, a.y, sc, rot, tinta);
        }
        for (auto& c : colpi) {
            if (c.nemico) { Bagliore(c.x, c.y, 16, Hex(0xff8a3a, 200)); DrawCircleV({ c.x, c.y }, 6, Hex(0xffe0c0)); }
            else { DrawRectangleRounded({ c.x - 3, c.y - 14, 6, 28 }, 1, 4, Hex(0xffe86a)); }
        }
        // il Gabbiano (col giro della morte si alza e si capovolge)
        if (!InMorte()) {
            float g = giro > 0 ? 1 - giro / 1.3f : 0;
            float alza = std::sin(g * PI_F), sc = 0.62f * (1 + 0.45f * alza);
            float rot = giro > 0 ? g * 360 : 0;
            int fr = ((int)(tempo * 24)) % 2;
            if (!EroeProprio({ px, py }, 100, InFesta() ? "festa" : "fermo")) {
                arcade::Sprite(tEroe[fr], px, py - alza * 40, sc, rot);
                for (int k = 0; k < gregari; k++) arcade::Sprite(tGreg[fr], px + (k ? 120 : -120), py + 20, 0.4f);
            }
        }
        // nuvole sopra a tutto
        const float TN = 700;
        int n0 = (int)std::floor((camY * 1.6f + HUD - 300) / TN), n1 = (int)std::floor((camY * 1.6f + 1380) / TN);
        for (int i = n0; i <= n1; i++) {
            unsigned h = (unsigned)(i * 17 + 3);
            if (Hash01(h) < 0.5f) continue;
            float x = Hash01(h * 3) * 1920, y = i * TN - camY * 1.6f;
            for (int k = 0; k < 5; k++) DrawCircleV({ x + (k - 2) * 70.0f, y + std::sin((float)k * 2) * 24 }, 80 + 20 * Hash01(h + k), ConAlfa(WHITE, 0.22f));
        }
    }
    void Rett2(float x, float y, float w, float h, Color c) { DrawRectangleRounded({ x, y, w, h }, 0.3f, 6, c); }
    void HudExtra() override {
        Scritta("GIRI", 430, 24, 22, Hex(0xffd23a), -1);
        for (int i = 0; i < std::min(giri, 8); i++) DrawRing({ 450.0f + i * 30, 60 }, 8, 12, 0, 360, 20, Hex(0xffe066));
        float f = Clamp(tGioco / std::max(1.0f, durata), 0.0f, 1.0f);
        Scritta("ALBATRO", 1260, 24, 22, Hex(0x8af8ff), -1);
        DrawRectangleRounded({ 1260, 50, 240, 20 }, 0.5f, 6, Hex(0x1a2a3a));
        DrawRectangleRounded({ 1260, 50, 240 * f, 20 }, 0.5f, 6, Hex(0x8af8ff));
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tEroe[0], x, y, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaGabbiani() { return std::unique_ptr<GiocoArcade>(new Gabbiani()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaGabbiani() { return sala::CreaGabbiani(); }
}  // namespace arcade
