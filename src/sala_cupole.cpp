// CUPOLE DI VETRO - difendi le citta' sotto le cupole con tre batterie (genere della difesa dai missili, 1980).
// Gioco originale di Mario Petramale - Elvantis.
//
// Sei citta' di vetro sul pianeta Ortensia. Dal cielo piovono meteore che si dividono, passano i Bombardieri e
// arrivano gli Sciami furbi che schivano le esplosioni. Si sposta il mirino (col mouse o con le frecce) e si spara
// da una delle tre batterie: il razzo esplode dove era il mirino e la nuvola di luce distrugge tutto quello che
// tocca, e cio' che esplode fa esplodere a sua volta: le catene valgono oro. Se cadono tutte le citta' si perde una vita.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { METEORA, BOMBARDIERE, FURBO, NTIPI };
const char* NOMI_N[NTIPI] = { "Meteora", "Bombardiere", "Sciame furbo" };
const char* COL_N[NTIPI] = { "#ff5a3a", "#5a6ad8", "#d83ad8" };
const int PUNTI_N[NTIPI] = { 25, 100, 125 };
constexpr float SUOLO = 985;
const float XB[3] = { 150, 960, 1770 };
const float XC[6] = { 400, 580, 760, 1160, 1340, 1520 };

struct Inc { int tipo = 0; float x0 = 0, y0 = 0, x = 0, y = 0, tx = 0, ty = 0, v = 0, tDiv = 0; bool via = false; };
struct Contro { int b; float x, y, tx, ty, v; };
struct Espl { float x, y, t, rmax; bool nostra; int catena; };
struct Bomb { float x, y, vx, tiro; bool via = false; };

class Cupole : public Sala {
public:
    const char* Nome() const override { return "cupole"; }
    std::string Titolo() const override { return "Cupole di Vetro"; }
    std::string NomeEroe() const override { return "Le Cupole"; }
    const char* Missione() const override { return "Difendi le sei citta' sotto le cupole di vetro!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Mouse (o frecce / levetta): muovi il mirino",
                 "Clic / Spazio / A: spara dalla batteria piu' vicina al mirino",
                 "Z / X / B: batteria di sinistra.  C / Maiuscolo / Y: batteria di destra",
                 "Le esplosioni fanno esplodere tutto quello che toccano: cerca le catene!" };
    }
    json GeneralePredefinito() const override {
        return { { "cupole", "#aad8ff" }, { "luci", "#ffe14a" }, { "razzi", 10 }, { "velocitaRazzi", 1300 }, { "raggio", 95 }, { "velocitaMirino", 1100 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("cupole", "Colore delle cupole"), Cn("luci", "Colore delle finestre"), N("razzi", "Razzi per batteria", 1, 30, 1),
                             N("velocitaRazzi", "Velocita' dei razzi", 400, 3000, 50), N("raggio", "Grandezza delle esplosioni", 40, 200, 5),
                             N("velocitaMirino", "Velocita' del mirino (frecce)", 300, 2500, 50) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Prima Pioggia", "Stelle Cadenti", "I Bombardieri", "La Notte Lunga", "Lo Sciame Furbo",
                                 "La Grandinata", "Il Cielo in Fiamme", "L'Assedio", "La Tempesta di Ferro", "L'Alba di Ortensia" };
        const char* cieli[10] = { "#1a2a5a", "#2a1a4a", "#1a1a3a", "#0a0a2a", "#2a0a3a", "#1a2a3a", "#3a1a1a", "#1a0a2a", "#101018", "#3a2a5a" };
        const char* terre[10] = { "#c8903a", "#b87a3a", "#a06a4a", "#8a6a5a", "#9a5a6a", "#7a8a9a", "#a8503a", "#6a5a7a", "#5a5a6a", "#c8a05a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "meteore", 14 + 3 * k }, { "velMeteore", 70 + 10 * k }, { "divise", std::min(60, 10 + 6 * k) },
                          { "bombardieri", k < 2 ? 0 : std::min(5, (k - 1) / 2 + 1) }, { "furbi", k < 4 ? 0 : (k - 3) }, { "cadenza", std::max(0.7, 2.2 - 0.15 * k) },
                          { "cielo", cieli[k] }, { "terra", terre[k] }, { "velocita", 1.0 }, { "bonus", 0 } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("meteore", "Meteore", 1, 120, 1), N("velMeteore", "Velocita' delle meteore", 20, 400, 5), N("divise", "Meteore che si dividono (%)", 0, 100, 1),
                             N("bombardieri", "Bombardieri", 0, 20, 1), N("furbi", "Sciami furbi", 0, 20, 1), N("cadenza", "Secondi fra un lancio e l'altro", 0.2, 8, 0.1, "%.1f"),
                             Cn("cielo", "Colore del cielo"), Cn("terra", "Colore della terra") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Minacce", true, "Meteore, Bombardieri e Sciami furbi (schivano le esplosioni).",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 5000, 5) }), NTIPI, NTIPI, "Minaccia"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "cu_lancio", "Lancio del razzo" }, { "cu_scoppio", "Esplosione" }, { "cu_citta", "Citta' colpita" }, { "cu_vuota", "Batteria vuota" },
                 { "cu_allarme", "Allarme" }, { "cu_conta", "Conto dei bonus" } };
    }
    void CreaSuoni() override {
        CreaSuono("cu_lancio", 0.3f, [](float t) { return 0.16f * Rumore() * Inviluppo(t, 0, 0.3f, 2) + 0.1f * Onda(1, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("cu_scoppio", 0.7f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.7f, 2) + 0.15f * Onda(0, (140 - 90 * t) * t) * Inviluppo(t, 0, 0.6f, 1.4f); });
        CreaSuono("cu_citta", 1.2f, [](float t) { return 0.38f * Rumore() * Inviluppo(t, 0, 1.2f, 1.5f) + 0.2f * Onda(0, (90 - 50 * t) * t) * Inviluppo(t, 0, 1.0f, 1.2f); });
        CreaSuono("cu_vuota", 0.2f, [](float t) { return 0.15f * Onda(3, 160 * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("cu_allarme", 0.8f, [](float t) { return 0.16f * Onda(3, (std::fmod(t, 0.4f) < 0.2f ? 880 : 660) * t) * Inviluppo(t, 0, 0.8f, 1.2f); });
        CreaSuono("cu_conta", 0.08f, [](float t) { return 0.15f * Onda(3, 1320 * t) * Inviluppo(t, 0, 0.08f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Cupole - Tema", 116, 8, "C5:2 E5:1 G5:1 C6:2 B5:1 G5:1 A5:2 F5:1 A5:1 G5:2 E5:2 F5:1 A5:1 C6:1 A5:1 G5:1 E5:1 D5:1 E5:1 C5:4",
                    "C4:2 E4:2 F4:2 C4:2 F4:2 A4:2 G4:2 C4:2", "C2:1 G2:1 A1:1 E2:1 F1:1 C2:1 G1:1 C2:1", "K.h.S.h.K.hKS.hh", 3, 1),
            Componi("Cupole - Allarme", 150, 8, "E5:1 E5:1 E5:1 D5:1 E5:1 G5:1 E5:2 D5:1 D5:1 D5:1 C5:1 D5:1 F5:1 D5:2 C5:1 E5:1 G5:1 C6:1 B5:1 G5:1 E5:1 D5:1 C5:4",
                    "A3:1 C4:1 E4:1 C4:1 G3:1 B3:1 D4:1 B3:1", "A1:1 A2:1 A1:1 A2:1 G1:1 G2:1 G1:1 G2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Cupole - Notte lunga", 104, 8, "A4:2 E5:2 D5:1 C5:1 B4:2 C5:1 D5:1 E5:2 A4:2 F5:2 E5:1 D5:1 C5:2 B4:1 G#4:1 A4:4",
                    "A3:2 E4:2 D4:2 E4:2 F4:2 D4:2 E4:2 A3:2", "A1:1 E2:1 D2:1 E2:1 F1:1 D2:1 E2:1 A1:1", "K...S...K.h.S..h"),
            Componi("Cupole - Assedio", 168, 8, "B4:1 D5:1 F#5:1 B5:1 A5:1 F#5:1 D5:1 F#5:1 G5:1 B5:1 D6:2 C#6:1 A5:1 F#5:2 B4:1 C#5:1 D5:1 F#5:1 E5:1 C#5:1 A4:1 C#5:1 B4:4",
                    "B3:1 D4:1 F#4:1 D4:1 G3:1 B3:1 A3:1 C#4:1", "B1:1 B2:1 B1:1 B2:1 G1:1 G2:1 A1:1 A2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    float mx = 960, my = 500;
    int razzi[3] = { 10, 10, 10 };
    bool citta[6] = { true, true, true, true, true, true };
    bool batt[3] = { true, true, true };
    std::vector<Inc> inc;
    std::vector<Contro> contro;
    std::vector<Espl> espl;
    std::vector<Bomb> bomb;
    int restanoMet = 0, restanoBomb = 0, restanoFurbi = 0;
    float tLancio = 1, tBomb = 6, tFine = 0;
    bool conteggio = false;
    Texture2D tCitta[2]{}, tBatt{}, tRazzo{}, tBomb0{}, tFurbo{}, tMirino{};
    std::string firma;

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string cu = Esa(ColoreDi(Gen(), "cupole", Hex(0xaad8ff))), lu = Esa(ColoreDi(Gen(), "luci", Hex(0xffe14a)));
        std::string cb = Esa(ColoreDi(Elem("nemici", BOMBARDIERE), "colore", Hex(0x5a6ad8))), cf = Esa(ColoreDi(Elem("nemici", FURBO), "colore", Hex(0xd83ad8)));
        std::string f = cu + lu + cb + cf;
        if (f == firma && tMirino.id) return;
        firma = f;
        for (int k = 0; k < 2; k++) {
            Libera(tCitta[k]); tCitta[k] = Dipinto(256, 192, [&](K& c) {
                if (k == 0) {
                    const float xs[6] = { 52, 84, 112, 140, 168, 196 }, hs[6] = { 60, 96, 130, 80, 110, 64 };
                    for (int i = 0; i < 6; i++) {
                        std::string col = i % 2 ? "#7a8aa8" : "#9aa8c0";
                        Rett(c, xs[i] - 14, 176 - hs[i], 28, hs[i], 3, col);
                        for (int y = 0; y < (int)(hs[i] / 18); y++) for (int x = 0; x < 2; x++)
                            if (((i * 7 + y * 3 + x) % 4) != 0) Rett(c, xs[i] - 9 + x * 11, 176 - hs[i] + 8 + y * 18, 7, 9, 1, lu, false);
                    }
                    Rett(c, 20, 172, 216, 14, 4, "#5a4a3a");
                    c.beginPath(); c.ellipse(128, 176, 116, 150, 0, PI_F, 0); c.closePath();
                    c.fillStyle(lg(0, 30, 0, 176, { "rgba(220,240,255,0.42)", "rgba(120,190,255,0.12)" })); c.fill();
                    c.strokeStyle(V(cu)); c.lineWidth(5); c.stroke();
                    Lucido(c, 70, 70, 20, 40, -0.4f, 0.45f);
                } else {   // rovine
                    for (int i = 0; i < 5; i++) Poli(c, { 40.0f + i * 38, 180, 52.0f + i * 38, 150.0f - (i % 3) * 14, 66.0f + i * 38, 162, 74.0f + i * 38, 180 }, "#4a4040");
                    Rett(c, 20, 172, 216, 14, 4, "#3a2a2a");
                    for (int i = 0; i < 4; i++) Poli(c, { 30.0f + i * 50, 172, 40.0f + i * 50, 120.0f + (i % 2) * 20, 50.0f + i * 50, 172 }, "rgba(170,220,255,0.35)", false);
                }
            });
        }
        Libera(tBatt); tBatt = Dipinto(256, 160, [&](K& c) {
            Poli(c, { 0, 160, 60, 70, 196, 70, 256, 160 }, "#8a6a4a");
            Rett(c, 96, 40, 64, 40, 10, "#6a7a8a");
            Arto(c, 128, 56, 150, 10, 14, "#9aa8b8");
            Tondo(c, 128, 58, 16, "#d8342a");
            Lucido(c, 110, 48, 10, 5);
        });
        Libera(tRazzo); tRazzo = Dipinto(32, 64, [&](K& c) { Poli(c, { 16, 4, 24, 20, 24, 50, 8, 50, 8, 20 }, "#e8eef5"); Poli(c, { 8, 40, 2, 58, 8, 50 }, "#d8342a"); Poli(c, { 24, 40, 30, 58, 24, 50 }, "#d8342a"); });
        Libera(tBomb0); tBomb0 = Dipinto(192, 96, [&](K& c) { DipingiNave(c, 96, 48, 0.7f, cb, "#2a2a4a", "#ff5a5a", 2, false); });
        Libera(tFurbo); tFurbo = Dipinto(96, 96, [&](K& c) {
            Alone(c, 48, 48, 44, cf, 0.5f);
            Poli(c, { 48, 6, 64, 48, 48, 90, 32, 48 }, cf);
            Poli(c, { 6, 48, 48, 34, 90, 48, 48, 62 }, sh(cf, 0.25f));
            Occhi(c, 48, 46, 16, 7, 0, 0.6f, "#2a2a2a");
            Sopracciglia(c, 48, 36, 16, 9, 0.6f, "#2a0a2a");
        });
        Libera(tMirino); tMirino = Dipinto(96, 96, [&](K& c) {
            c.beginPath(); c.arc(48, 48, 30, 0, TAU); c.strokeStyle(V("#ffd23a")); c.lineWidth(5); c.stroke();
            Linea(c, 48, 4, 48, 30, 4, "#ffd23a"); Linea(c, 48, 66, 48, 92, 4, "#ffd23a"); Linea(c, 4, 48, 30, 48, 4, "#ffd23a"); Linea(c, 66, 48, 92, 48, 4, "#ffd23a");
            Tondo(c, 48, 48, 4, "#ffffff", false);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        int n = std::max(1, std::min(30, IntDi(Gen(), "razzi", 10)));
        for (int i = 0; i < 3; i++) { razzi[i] = n; batt[i] = true; }
        restanoMet = std::max(1, IntDi(Liv(), "meteore", 14));
        restanoBomb = std::max(0, IntDi(Liv(), "bombardieri", 0));
        restanoFurbi = std::max(0, IntDi(Liv(), "furbi", 0));
        inc.clear(); contro.clear(); espl.clear(); bomb.clear();
        tLancio = 1.2f; tBomb = 7; tFine = 0; conteggio = false;
        mx = 960; my = 520;
    }
    void Rinasci() override {
        // tutte le citta' sono cadute: le si ricostruisce e il livello ricomincia
        for (auto& c : citta) c = true;
        IniziaLivello();
    }
    void StatoExtra(json& j) const override { json a = json::array(); for (bool c : citta) a.push_back(c ? 1 : 0); j["citta"] = a; }
    void RipristinaExtra(const json& j) override {
        if (j.contains("citta") && j["citta"].is_array()) for (size_t i = 0; i < 6 && i < j["citta"].size(); i++) citta[i] = j["citta"][i].get<int>() != 0;
    }
    int Mult() const { return std::min(6, 1 + livello / 2); }
    int Bersagli(std::vector<float>& xs) const {
        xs.clear();
        for (int i = 0; i < 6; i++) if (citta[i]) xs.push_back(XC[i]);
        for (int i = 0; i < 3; i++) if (batt[i]) xs.push_back(XB[i]);
        return (int)xs.size();
    }
    void NuovaMeteora(int tipo, float x0, float y0) {
        std::vector<float> xs; if (!Bersagli(xs)) return;
        Inc m; m.tipo = tipo; m.x0 = m.x = x0; m.y0 = m.y = y0; m.tx = xs[caso.I(0, (int)xs.size() - 1)] + caso.F(-20, 20); m.ty = SUOLO;
        float vb = NumDi(Liv(), "velMeteore", 80) * Velocita() * NumDi(Elem("nemici", tipo), "velocita", 100) / 100.0f;
        m.v = vb * (tipo == FURBO ? 1.1f : 1.0f) * (0.85f + 0.3f * caso.F());
        m.tDiv = caso.F() * 100 < NumDi(Liv(), "divise", 20) && tipo == METEORA ? caso.F(HUD + 200, 600) : 99999;
        inc.push_back(m);
    }

    // ---------------- gioco ----------------
    float Raggio(const Espl& e) const {
        if (e.t < 0.35f) return e.rmax * e.t / 0.35f;
        if (e.t < 1.0f) return e.rmax;
        return std::max(0.0f, e.rmax * (1 - (e.t - 1.0f) / 0.6f));
    }
    void Gioca(float dt, const Pad& p) override {
        // ---- mirino ----
        if (p.mouseMosso || p.clic) { mx = p.mouse.x; my = p.mouse.y; }
        else { float vm = NumDi(Gen(), "velocitaMirino", 1100); mx += p.x * vm * dt; my += p.y * vm * dt; }
        mx = Clamp(mx, 20.0f, 1900.0f); my = Clamp(my, HUD + 20, SUOLO - 90);
        int b = -1;
        if (p.bombaP) b = 0;
        else if (p.saltoP) b = 2;
        else if (p.fuocoP) {
            float best = 1e9f;
            for (int i = 0; i < 3; i++) if (batt[i] && razzi[i] > 0) { float d = std::fabs(XB[i] - mx) * (i == 1 ? 0.8f : 1.0f); if (d < best) { best = d; b = i; } }
            if (b < 0) Suona("cu_vuota");
        }
        if (b >= 0) {
            if (batt[b] && razzi[b] > 0) {
                razzi[b]--;
                float v = NumDi(Gen(), "velocitaRazzi", 1300) * (b == 1 ? 1.35f : 1.0f);
                contro.push_back({ b, XB[b], SUOLO - 60, mx, my, v });
                Suona("cu_lancio");
            } else Suona("cu_vuota");
        }
        // ---- razzi nostri ----
        float rmax = NumDi(Gen(), "raggio", 95);
        for (auto& c : contro) {
            Vector2 d{ c.tx - c.x, c.ty - c.y }; float l = Vector2Length(d), s = c.v * dt;
            if (l <= s) { espl.push_back({ c.tx, c.ty, 0, rmax, true, 0 }); Suona("cu_scoppio"); c.v = -1; }
            else { c.x += d.x / l * s; c.y += d.y / l * s; }
        }
        contro.erase(std::remove_if(contro.begin(), contro.end(), [](const Contro& c) { return c.v < 0; }), contro.end());
        // ---- lanci ----
        if (!conteggio) {
            tLancio -= dt;
            float cad = NumDi(Liv(), "cadenza", 2) / (0.85f + 0.3f * regista.sfida);
            if (tLancio <= 0 && (restanoMet > 0 || restanoFurbi > 0)) {
                tLancio = cad * (0.6f + 0.8f * caso.F());
                int quante = 1 + (caso.P(0.35f) ? 1 : 0) + (caso.P(0.15f) ? 1 : 0);
                for (int i = 0; i < quante && restanoMet > 0; i++) { restanoMet--; NuovaMeteora(METEORA, caso.F(40, 1880), HUD); }
                if (restanoFurbi > 0 && caso.P(0.3f)) { restanoFurbi--; NuovaMeteora(FURBO, caso.F(200, 1720), HUD); }
            }
            tBomb -= dt;
            if (tBomb <= 0 && restanoBomb > 0) {
                tBomb = 6 + caso.F() * 4; restanoBomb--;
                Bomb bb; bool sx = caso.P(0.5f); bb.x = sx ? -100.0f : 2020.0f; bb.vx = (sx ? 1 : -1) * 170 * Velocita(); bb.y = caso.F(HUD + 260, 560); bb.tiro = 1.5f;
                bomb.push_back(bb);
            }
        }
        // ---- esplosioni: crescono, distruggono, fanno catena ----
        for (auto& e : espl) e.t += dt;
        size_t ne = espl.size();
        for (size_t k = 0; k < ne; k++) {
            Espl e = espl[k];
            float r = Raggio(e);
            if (!e.nostra || r <= 0) continue;
            for (auto& m : inc) if (!m.via && Vector2Distance({ m.x, m.y }, { e.x, e.y }) < r + 8) {
                m.via = true;
                int cat = e.catena + 1;
                espl.push_back({ m.x, m.y, 0, rmax * 0.75f, true, cat });
                Punti(IntDi(Elem("nemici", m.tipo), "punti", PUNTI_N[m.tipo]) * Mult() * (cat >= 3 ? 2 : 1), { m.x, m.y - 40 }, cat >= 3 ? Hex(0xffb0ff) : Hex(0xffe066), cat >= 3 ? 34.0f : 26.0f);
                if (cat == 4) Scritta2("CATENA!", { m.x, m.y - 90 }, Hex(0xffb0ff), 40, 1.2f);
                regista.Bersaglio();
            }
            for (auto& bb : bomb) if (!bb.via && Vector2Distance({ bb.x, bb.y }, { e.x, e.y }) < r + 40) {
                bb.via = true; espl.push_back({ bb.x, bb.y, 0, rmax, true, e.catena + 1 });
                Punti(IntDi(Elem("nemici", BOMBARDIERE), "punti", 100) * Mult(), { bb.x, bb.y - 50 }, Hex(0xffe066), 34);
                part.Esplosione({ bb.x, bb.y }, ColoreDi(Elem("nemici", BOMBARDIERE), "colore", Hex(0x5a6ad8)), 20, 300, 6, 0.8f);
            }
        }
        espl.erase(std::remove_if(espl.begin(), espl.end(), [](const Espl& e) { return e.t > 1.6f; }), espl.end());
        // ---- meteore e sciami ----
        for (auto& m : inc) {
            if (m.via) continue;
            Vector2 d{ m.tx - m.x, m.ty - m.y }; float l = std::max(1.0f, Vector2Length(d));
            float vx = d.x / l * m.v, vy = d.y / l * m.v;
            if (m.tipo == FURBO) {   // schiva le esplosioni vicine
                for (auto& e : espl) if (e.nostra) {
                    float dx = m.x - e.x, dy = m.y - e.y, dd = std::sqrt(dx * dx + dy * dy);
                    if (dd < Raggio(e) + 140 && dy < 40) { vx += (dx >= 0 ? 1 : -1) * 260; vy *= 0.3f; }
                }
            }
            m.x += vx * dt; m.y += vy * dt;
            if (m.tipo == FURBO) m.x = Clamp(m.x, 20.0f, 1900.0f);
            if (m.y >= m.tDiv) {   // si divide
                m.tDiv = 99999;
                int n = caso.I(1, 3);
                for (int i = 0; i < n; i++) { Inc f = m; f.x0 = m.x; f.y0 = m.y; std::vector<float> xs; if (Bersagli(xs)) f.tx = xs[caso.I(0, (int)xs.size() - 1)]; inc.push_back(f); }
                break;   // il vettore e' cambiato
            }
            if (m.y >= SUOLO - 10) { m.via = true; Impatto(m.x); }
        }
        inc.erase(std::remove_if(inc.begin(), inc.end(), [](const Inc& m) { return m.via; }), inc.end());
        for (auto& bb : bomb) {
            if (bb.via) continue;
            bb.x += bb.vx * dt; bb.tiro -= dt;
            if (bb.tiro <= 0 && bb.x > 100 && bb.x < 1820) { bb.tiro = 2.2f; NuovaMeteora(METEORA, bb.x, bb.y + 20); }
            if (bb.x < -160 || bb.x > 2080) bb.via = true;
        }
        bomb.erase(std::remove_if(bomb.begin(), bomb.end(), [](const Bomb& b) { return b.via; }), bomb.end());
        // ---- tutte le citta' cadute? ----
        bool qualcuna = false; for (bool c : citta) qualcuna |= c;
        if (!qualcuna) { Scritta2("LE CITTA' SONO CADUTE!", { 960, 420 }, Hex(0xff7a7a), 56, 2.0f); Perdi(); return; }
        // ---- fine del livello: conteggio dei bonus ----
        if (restanoMet == 0 && restanoFurbi == 0 && restanoBomb == 0 && inc.empty() && bomb.empty() && contro.empty() && espl.empty()) {
            if (!conteggio) { conteggio = true; tFine = 0; }
            tFine += dt;
            if (tFine > 0.6f) {
                int r = razzi[0] + razzi[1] + razzi[2], c = 0; for (bool x : citta) c += x;
                Punti(r * 5 * Mult(), { 960, 400 }, Hex(0x9ad8ff), 40);
                Punti(c * 100 * Mult(), { 960, 470 }, Hex(0x8affa0), 46);
                Suona("cu_conta");
                Completa();
                return;
            }
        }
        regista.Osserva(dt, mx / 1920, my / 1080, p.fuoco);
    }
    void Impatto(float x) {
        espl.push_back({ x, SUOLO - 20, 0, 80, false, 0 });
        for (int i = 0; i < 6; i++) if (citta[i] && std::fabs(XC[i] - x) < 80) { citta[i] = false; Suona("cu_citta"); Scuoti(0.6f); part.Esplosione({ XC[i], SUOLO - 40 }, Hex(0xaad8ff), 40, 400, 7, 1.0f); }
        for (int i = 0; i < 3; i++) if (batt[i] && std::fabs(XB[i] - x) < 90) { batt[i] = false; razzi[i] = 0; Suona("cu_citta"); Scuoti(0.5f); part.Esplosione({ XB[i], SUOLO - 40 }, Hex(0xff8a3a), 30, 400, 7, 1.0f); }
        Suona("cu_scoppio");
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        p.mouseMosso = true; p.mouse = { mx, my };
        // la minaccia che arriva prima e che nessuna esplosione o razzo coprira'
        const Inc* best = nullptr; float tBest = 1e9f;
        float rmax = NumDi(Gen(), "raggio", 95);
        for (auto& m : inc) {
            float t = (SUOLO - m.y) / std::max(1.0f, m.v);
            bool coperta = false;
            for (auto& e : espl) if (e.nostra && e.t < 0.9f && Vector2Distance({ m.x, m.y }, { e.x, e.y }) < e.rmax + 60) coperta = true;
            for (auto& c : contro) {
                float tc = Vector2Distance({ c.x, c.y }, { c.tx, c.ty }) / c.v;
                Vector2 dm{ m.tx - m.x, m.ty - m.y }; float l = std::max(1.0f, Vector2Length(dm));
                Vector2 fut{ m.x + dm.x / l * m.v * (tc + 0.3f), m.y + dm.y / l * m.v * (tc + 0.3f) };
                if (Vector2Distance(fut, { c.tx, c.ty }) < rmax * 0.8f) coperta = true;
            }
            if (coperta) continue;
            if (m.y < HUD + 30) continue;
            if (t < tBest) { tBest = t; best = &m; }
        }
        Vector2 mira{ 960, 400 };
        if (best) {
            // dove sara' quando arriva il razzo (si stima dalla batteria piu' vicina)
            int bb = -1; float bd = 1e9f;
            for (int i = 0; i < 3; i++) if (batt[i] && razzi[i] > 0) { float d = std::fabs(XB[i] - best->x); if (d < bd) { bd = d; bb = i; } }
            if (bb < 0) return p;
            float v = NumDi(Gen(), "velocitaRazzi", 1300) * (bb == 1 ? 1.35f : 1.0f);
            Vector2 dm{ best->tx - best->x, best->ty - best->y }; float l = std::max(1.0f, Vector2Length(dm));
            Vector2 fut{ best->x, best->y };
            for (int it = 0; it < 4; it++) {
                float tc = Vector2Distance({ XB[bb], SUOLO - 60 }, fut) / v + 0.2f;
                fut = { best->x + dm.x / l * best->v * tc, best->y + dm.y / l * best->v * tc };
            }
            mira = { Clamp(fut.x, 30.0f, 1890.0f), Clamp(fut.y, HUD + 40, SUOLO - 100) };
            // il mirino va verso la mira (come una persona col mouse)
            Vector2 d{ mira.x - mx, mira.y - my }; float dl = Vector2Length(d);
            float passo = 2600 * (1.0f / 60);
            p.mouse = dl < passo ? mira : Vector2{ mx + d.x / dl * passo, my + d.y / dl * passo };
            if (dl < 30) p.fuoco = p.fuocoP = true;
        } else {
            for (auto& b : bomb) if (b.x > 200 && b.x < 1720) { mira = { b.x + b.vx * 0.5f, b.y }; Vector2 d{ mira.x - mx, mira.y - my }; float dl = Vector2Length(d); float passo = 2600 / 60.0f; p.mouse = dl < passo ? mira : Vector2{ mx + d.x / dl * passo, my + d.y / dl * passo }; if (dl < 30) p.fuoco = p.fuocoP = true; break; }
        }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x1a2a5a)), terra = ColoreDi(Liv(), "terra", Hex(0xc8903a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Hex(0x05031a), cielo);
            Stelle(0, 0, tempo, 200);
            // le due lune
            DrawCircleGradient(1600, 260, 70, Hex(0xf0e8d8), Hex(0xa89a8a)); DrawCircle(1580, 245, 12, Hex(0xb8a898, 200));
            DrawCircleGradient(1720, 330, 28, Hex(0xd8c8f0), Hex(0x8a7aa8));
            // montagne
            std::vector<Vector2> m;
            for (int i = 0; i <= 1920; i += 30) m.push_back({ (float)i, SUOLO - 120 - 80 * (0.5f + 0.5f * std::sin(i * 0.006f + livello)) - 40 * std::sin(i * 0.017f) });
            Terreno(m, SUOLO + 20, Mescola(cielo, terra, 0.35f), Mescola(cielo, Hex(0x05031a), 0.3f));
        }
        // la terra
        std::vector<Vector2> t;
        for (int i = 0; i <= 1920; i += 20) {
            float y = SUOLO;
            for (int k = 0; k < 3; k++) if (std::fabs(i - XB[k]) < 130) y -= (130 - std::fabs(i - XB[k])) * 0.5f;
            t.push_back({ (float)i, y });
        }
        Terreno(t, 1080, terra, Mescola(terra, Hex(0x05031a), 0.6f));
        for (size_t i = 0; i + 1 < t.size(); i++) DrawLineEx(t[i], t[i + 1], 4, Mescola(terra, WHITE, 0.35f));
        // citta' e batterie
        for (int i = 0; i < 6; i++) arcade::Sprite(tCitta[citta[i] ? 0 : 1], XC[i], SUOLO - 64, 0.7f);
        for (int i = 0; i < 3; i++) {
            arcade::Sprite(tBatt, XB[i], SUOLO - 110, 0.8f, 0, batt[i] ? WHITE : Hex(0x5a4a4a));
            for (int k = 0; k < razzi[i]; k++) { int r = k / 5, c = k % 5; arcade::Sprite(tRazzo, XB[i] - 52 + c * 26 + (r % 2) * 13, SUOLO + 30 + r * 22, 0.45f); }
            if (batt[i] && razzi[i] == 0) Scritta("VUOTA", XB[i], SUOLO - 160, 24, Hex(0xff7a7a), 0);
        }
        // scie e meteore
        for (auto& m : inc) {
            Color col = ColoreDi(Elem("nemici", m.tipo), "colore", Hex(0xff5a3a));
            if (m.tipo == FURBO) { if (!DisegnaGrafica(Elem("nemici", m.tipo), { m.x, m.y }, 60, "corsa|fermo", tempo, false)) arcade::Sprite(tFurbo, m.x, m.y, 0.7f, tempo * 120); continue; }
            DrawLineEx({ m.x0, m.y0 }, { m.x, m.y }, 4, ConAlfa(col, 0.35f));
            DrawLineEx({ m.x0 + (m.x - m.x0) * 0.6f, m.y0 + (m.y - m.y0) * 0.6f }, { m.x, m.y }, 3, ConAlfa(col, 0.8f));
            if (!DisegnaGrafica(Elem("nemici", m.tipo), { m.x, m.y }, 40, "corsa|fermo", tempo, false)) {
                Bagliore(m.x, m.y, 34, ConAlfa(col, 0.9f));
                DrawCircleV({ m.x, m.y }, 8, Mescola(col, WHITE, 0.5f));
                DrawCircleV({ m.x, m.y }, 4, WHITE);
            }
        }
        for (auto& bb : bomb) if (!DisegnaGrafica(Elem("nemici", BOMBARDIERE), { bb.x, bb.y }, 80, "corsa|fermo", tempo, bb.vx < 0)) arcade::Sprite(tBomb0, bb.x, bb.y, 0.8f, 0, WHITE, bb.vx < 0);
        // i nostri razzi
        for (auto& c : contro) {
            DrawLineEx({ XB[c.b], SUOLO - 60 }, { c.x, c.y }, 3, Hex(0x9ff0ff, 120));
            Bagliore(c.x, c.y, 26, Hex(0x9ff0ff, 220)); DrawCircleV({ c.x, c.y }, 5, WHITE);
            DrawLineEx({ c.tx - 10, c.ty - 10 }, { c.tx + 10, c.ty + 10 }, 3, Hex(0xffffff, 160)); DrawLineEx({ c.tx - 10, c.ty + 10 }, { c.tx + 10, c.ty - 10 }, 3, Hex(0xffffff, 160));
        }
        // esplosioni
        for (auto& e : espl) {
            float r = Raggio(e);
            if (r <= 0) continue;
            Color c = e.nostra ? ColorFromHSV(std::fmod(tempo * 500 + e.x, 360), 0.55f, 1) : Hex(0xff8a3a);
            Bagliore(e.x, e.y, r * 1.6f, ConAlfa(c, 0.5f));
            DrawCircleV({ e.x, e.y }, r, ConAlfa(c, 0.75f));
            DrawCircleV({ e.x, e.y }, r * 0.6f, ConAlfa(WHITE, 0.6f));
        }
        if (InGioco() || InPronti()) arcade::Sprite(tMirino, mx, my, 0.7f);
    }
    void HudExtra() override {
        int r = razzi[0] + razzi[1] + razzi[2];
        Scritta("RAZZI " + std::to_string(r), 430, 30, 24, Hex(0x9ff0ff), -1);
        int c = 0; for (bool x : citta) c += x;
        Scritta("CITTA' " + std::to_string(c) + " / 6", 430, 62, 24, Hex(0x8affa0), -1);
        Scritta("x" + std::to_string(Mult()), 1420, 46, 36, Hex(0xffd23a), 0);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tCitta[0], x, y, 0.18f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaCupole() { return std::unique_ptr<GiocoArcade>(new Cupole()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaCupole() { return sala::CreaCupole(); }
}  // namespace arcade
