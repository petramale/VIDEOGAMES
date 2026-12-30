// NOCCIOLA E IL FRUTTETO SOTTERRANEO - scava gallerie, raccogli i frutti, fai cadere i pesi sui bruchi.
// Gioco originale di Mario Petramale - Elvantis.
//
// Nocciola, il scoiattolo minatore (elmetto con la lampada e sciarpa a foglia), scende dalla sua tana nel
// terreno sotto il frutteto: dove cammina scava una galleria. Deve raccogliere tutti i frutti sepolti
// (o fermare tutti i bruchi). Dal vecchio ceppo in mezzo al campo escono i Bruchi Brontoloni, che
// camminano solo nelle gallerie e la inseguono; i Ruspini (scarabei con la pala) scavano gallerie nuove
// dritti verso di lei, e un bruco che non la raggiunge si arrabbia e si mette a scavare anche lui.
// Le angurie, le zucche, le pigne giganti e le palle di neve sepolte traballano e cadono quando sotto si
// apre una galleria: schiacciano i nemici (piu' ne prendono, piu' punti) ma anche Nocciola; spinte di lato
// si spostano di una casella. Il seme rimbalzino corre nelle gallerie, cerca il nemico piu' vicino, lo
// mette fuori gioco e poi ricresce; se non trova nessuno torna da Nocciola. A meta' dei frutti sul ceppo
// compare il barattolo di miele: chi lo prende fa uscire l'Ape Regina con due fuchi (tanti punti). Alcuni
// bruchi portano un fiore in testa: fermarli da' un petalo, con 7 petali si guadagna una vita.
//
// Tutto e' modificabile nello Studio (sezione Gioco arcade): livelli (paesaggio, frutto, peso, colori della
// terra e del cielo, buio, quanti bruchi e ruspini, quanti gruppi di frutti e pesi, velocita', miele,
// musica, effetti, sfondo), i quattro nemici, Nocciola e le regole, gli effetti sonori. Ogni partita e'
// diversa (gallerie, frutti e pesi cambiano col seme) e il "regista" regola la sfida su come gioca la persona.
#include "arcade.h"
#include "flusso.h"
#include "json.hpp"
#include "raymath.h"
#include "frutteto_forme.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>

using nlohmann::json;

namespace arcade {
namespace {
using namespace arte;

constexpr float TAU = 6.2831853f;
constexpr float PI_F = 3.14159265f;
constexpr float HUD = 100;
constexpr int COLS = 16, RIGHE = 8;
constexpr float CELLA = 96, GX = 192, GY = 206;

const char* NOMI_MONDI[4] = { "Frutteto di primavera", "Vigna d'autunno", "Bosco dei funghi di notte", "Serra di cristallo" };
const char* NOMI_TEMI[4] = { "Primavera", "Autunno", "Notte nel bosco", "Inverno" };
const char* NOMI_FRUTTI[6] = { "Fragole", "Uva", "Mirtilli", "Lamponi", "Prugne", "Pere" };
const char* NOMI_PESI[4] = { "Anguria", "Zucca", "Pigna gigante", "Palla di neve" };
const char* NOMI_NEMICI[4] = { "Bruco Brontolone", "Ruspino", "Ape Regina", "Fuco" };

// direzioni: 0 destra, 1 giu', 2 sinistra, 3 su
const int DX[4] = { 1, 0, -1, 0 };
const int DY[4] = { 0, 1, 0, -1 };

uint64_t MescolaSeme(uint64_t a, uint64_t b) { uint64_t h = a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull + (a << 6) + (a >> 2)); h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29; return h ? h : 1; }
float Px(float i) { return GX + i * CELLA + CELLA / 2; }
float Py(float j) { return GY + j * CELLA + CELLA / 2; }
bool Dentro(int i, int j) { return i >= 0 && j >= 0 && i < COLS && j < RIGHE; }
int Id(int i, int j) { return j * COLS + i; }

// Chi si muove sulla griglia: dalla casella (i, j) verso la direzione d, a 'p' (0..1) del tragitto.
struct Mob {
    int i = 0, j = 0, d = -1;
    float p = 0;
    float X() const { return d >= 0 ? i + DX[d] * p : (float)i; }
    float Y() const { return d >= 0 ? j + DY[d] * p : (float)j; }
    void Inverti() { if (d < 0) return; i += DX[d]; j += DY[d]; d = (d + 2) % 4; p = 1 - p; }
    int CellaI() const { return d >= 0 && p >= 0.5f ? i + DX[d] : i; }
    int CellaJ() const { return d >= 0 && p >= 0.5f ? j + DY[d] : j; }
};
struct Nemico {
    int tipo = 0;              // 0 bruco, 1 ruspino
    Mob m;
    int stato = 0;             // 0 esce dal ceppo, 1 in giro, 2 fuori gioco
    float t = 0, tStato = 0, rabbia = 0, pazienza = 0;
    bool fiore = false, schiacciato = false, via = false;
    int dirX = 1;
};
struct Ape { Vector2 p{ 0, 0 }; bool regina = false; float t = 0; bool via = false; int dirX = 1; int stato = 0; float tStato = 0; };
struct Peso { int i = 0, j = 0, stato = 0; float yf = 0, vy = 0, t = 0, spx = 0; int caduti = 0, colpiti = 0; };   // stato: 0 fermo, 1 traballa, 2 cade, 3 rotto (bonus), 4 via
struct Pezzo { Vector2 p, v; float a, w, t, durata, lato; int tipo; };      // schegge che rimbalzano sul fondo delle gallerie
struct Testo { Vector2 p; std::string t; float vita; Color c; };

// risorse condivise (gioco e vetrina del menu)
Texture2D gSfondo{}, gCorre[8]{}, gScava[8]{}, gFermo[4]{}, gLancia{}, gFesta[4]{}, gColpito{}, gBruco[2][8]{}, gRuspino[8]{}, gApe[4]{}, gFuco[4]{}, gFrutto[6]{}, gPeso[4]{}, gRotto[4]{}, gScheggia[4]{}, gCeppo{}, gMiele{}, gSeme{}, gFiore{}, gPetalo{}, gFungo[3]{}, gAlberi[4][2]{}, gCristallo{};
std::string gFirmaF;
enum { E_FERMO = 0, E_PASSO, E_SCAVA_A, E_SCAVA_B, E_LANCIA, E_FESTA, E_COLPITO };

// ======================= IL GIOCO =======================
class Frutteto : public GiocoArcade {
public:
    const char* Nome() const override { return "frutteto"; }
    std::string Titolo() const override { return "Nocciola e il Frutteto Sotterraneo"; }
    const char* ChiaveEffetti() const override { return "livelli"; }
    int IndiceEffetti() const override { return livello; }
    float TerraEffetti() const override { return GY; }
    std::string Tappa() const override { return "Livello " + std::to_string(livello + 1) + " - " + NomeLivello(livello); }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce o levetta: muoviti e scava le gallerie (nella terra vai piu' piano)",
                 "Spazio / A / clic: lancia il seme rimbalzino (cerca il bruco piu' vicino nelle gallerie, poi ricresce)",
                 "Raccogli tutti i frutti. Scava sotto angurie e zucche: cadono e schiacciano i bruchi (attenta a te!)",
                 "Spingi di lato i pesi. Il miele sul ceppo fa uscire l'Ape Regina. 7 petali = una vita in piu'" };
    }
    Brano MusicaMenu() const override { return BranoDi(TestoDi(Gen(), "musicaMenu", "Nocciola - Tema")); }

    // --- dati del progetto ---
    const json& Gen() const { static const json vuoto = json::object(); return cfg.contains("generale") ? cfg["generale"] : vuoto; }
    int NLivelli() const { return cfg.contains("livelli") && cfg["livelli"].is_array() && !cfg["livelli"].empty() ? (int)cfg["livelli"].size() : 1; }
    const json& LivJ(int k) const { static const json vuoto = json::object(); return cfg.contains("livelli") && cfg["livelli"].is_array() && k >= 0 && k < (int)cfg["livelli"].size() ? cfg["livelli"][k] : vuoto; }
    const json& NemJ(int k) const { static const json vuoto = json::object(); return cfg.contains("nemici") && cfg["nemici"].is_array() && k >= 0 && k < (int)cfg["nemici"].size() ? cfg["nemici"][k] : vuoto; }
    const json& Liv() const { return LivJ(livello); }
    std::string NomeLivello(int k) const { return TestoDi(LivJ(k), "nome", std::string(NOMI_MONDI[(std::max(0, k) / 6) % 4]) + " " + std::to_string(k % 6 + 1)); }
    int Tema() const { return std::max(0, std::min(3, IntDi(Liv(), "tema", 0))); }
    int TipoFrutto() const { return std::max(0, std::min(5, IntDi(Liv(), "frutto", 0))); }
    int TipoPeso() const { return std::max(0, std::min(3, IntDi(Liv(), "peso", 0))); }

    json Predefiniti() const override {
        json j;
        j["generale"] = { { "nome", "Nocciola" }, { "astuzia", 1.0 }, { "colorePelo", "#b5622e" }, { "coloreElmetto", "#f5c22c" }, { "coloreSciarpa", "#3fa34d" },
                          { "velocita", 3.3 }, { "vite", 3 }, { "vitaExtra", 20000 }, { "vitaOgni", 30000 },
                          { "puntiFrutto", 50 }, { "puntiFila", 500 }, { "puntiSchiaccia", 1000 }, { "puntiRotto", 500 }, { "puntiMiele", 1000 },
                          { "ricrescita", 2.5 }, { "durataSeme", 3.2 }, { "velocitaSeme", 9 }, { "petaliVita", 7 },
                          { "musicaMenu", "Nocciola - Tema" }, { "musicaFesta", "Nocciola - Festa" },
                          { "missione", "Salva i frutti del frutteto dai Bruchi Brontoloni!" }, { "fine", "IL FRUTTETO E' SALVO! GRAZIE, NOCCIOLA!" } };
        const char* terra[4][2] = { { "#8a5a32", "#5a3622" }, { "#9a5634", "#5e2c1c" }, { "#4e4258", "#262036" }, { "#7a6a7a", "#3a3a56" } };
        const char* cieli[4][2] = { { "#7cc8ff", "#d6f0ff" }, { "#f6a86a", "#ffe2b0" }, { "#0c1236", "#2a2f66" }, { "#a8c8f0", "#eef6ff" } };
        const int frutti[4] = { 0, 1, 2, 3 };
        for (int w = 0; w < 4; w++)
            for (int k = 0; k < 6; k++) {
                int n = w * 6 + k;
                json l = { { "nome", std::string(NOMI_MONDI[w]) + " " + std::to_string(k + 1) }, { "tema", w },
                           { "frutto", k == 5 ? (w + 4) % 6 : frutti[w] }, { "peso", w },
                           { "terra", terra[w][0] }, { "terra2", terra[w][1] }, { "cielo", cieli[w][0] }, { "cielo2", cieli[w][1] },
                           { "buio", w == 2 ? 0.62 : 0.0 }, { "gruppi", 3 + (k >= 3 ? 1 : 0) + (w >= 2 ? 1 : 0) }, { "pesi", 3 + (k % 3) },
                           { "bruchi", 4 + w + k / 2 }, { "ruspini", n == 0 ? 0 : (k >= 2 ? 1 + w / 2 : (w > 0 ? 1 : 0)) }, { "inCampo", 3 + (w >= 2 ? 1 : 0) + (k >= 4 ? 1 : 0) },
                           { "ogni", std::max(1.6, 4.6 - 0.35 * w - 0.12 * k) }, { "velocita", 0.82 + 0.06 * w + 0.025 * k },
                           { "fiori", 25 }, { "miele", 1 }, { "bonus", 1000 + 250 * n }, { "sorpresa", 1 },
                           { "musica", std::string("Nocciola - ") + NOMI_MONDI[w] } };
                j["livelli"].push_back(l);
            }
        const char* nc[4][2] = { { "#7ccf48", "#ffd84a" }, { "#2f6fd0", "#e8e8f0" }, { "#ffd23a", "#3a2414" }, { "#ffd23a", "#3a2414" } };
        const int vel[4] = { 100, 85, 70, 90 }, pt[4] = { 500, 800, 4000, 1000 };
        for (int k = 0; k < 4; k++)
            j["nemici"].push_back({ { "nome", NOMI_NEMICI[k] }, { "colore", nc[k][0] }, { "colore2", nc[k][1] }, { "velocita", vel[k] }, { "punti", pt[k] } });
        j["nemici"][0]["pazienza"] = 7;
        json su = json::object();
        for (auto& n : NomiSuoni()) su[n.first] = "";
        j["suoni"] = su;
        return j;
    }
    static std::vector<std::pair<std::string, std::string>> NomiSuoni() {
        return { { "fr_scava", "Nocciola scava" }, { "fr_frutto", "Frutto raccolto" }, { "fr_fila", "Otto frutti di fila" }, { "fr_seme", "Lancio del seme" },
                 { "fr_rimbalzo", "Il seme rimbalza" }, { "fr_preso", "Nemico fermato dal seme" }, { "fr_ricresce", "Il seme e' ricresciuto" },
                 { "fr_traballa", "Un peso traballa" }, { "fr_cade", "Un peso cade" }, { "fr_schiaccia", "Nemici schiacciati" }, { "fr_rotto", "Bonus del peso rotto" },
                 { "fr_spinge", "Peso spinto" }, { "fr_esce", "Un bruco esce dal ceppo" }, { "fr_rabbia", "Un bruco si arrabbia" }, { "fr_miele", "Barattolo di miele" },
                 { "fr_ape", "Arriva l'Ape Regina" }, { "fr_petalo", "Petalo raccolto" }, { "fr_vita", "Vita in piu'" }, { "fr_colpita", "Nocciola colpita" }, { "fr_festa", "Livello completato" } };
    }
    json Schema() const override {
        json voci = json::array();
        auto Cat = [&](const char* chiave, const char* nome, bool lista, const char* aiuto, json campi, int min = 0, int max = 0, const char* elemento = "") {
            json c = { { "chiave", chiave }, { "nome", nome }, { "lista", lista }, { "aiuto", aiuto }, { "campi", campi } };
            if (lista) { c["min"] = min; c["max"] = max; c["elemento"] = elemento; }
            voci.push_back(c);
        };
        auto N = [](const char* k, const char* n, double mi, double ma, double passo, const char* f = "%.0f") { return json{ { "chiave", k }, { "nome", n }, { "tipo", "numero" }, { "min", mi }, { "max", ma }, { "passo", passo }, { "formato", f } }; };
        auto C = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "colore" } }; };
        auto T = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "testo" } }; };
        auto S = [](const char* k, const char* n, json v) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "scelta" }, { "voci", v } }; };
        auto B = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "brano" } }; };
        json G = { { "chiave", "grafica" }, { "nome", "Grafica" }, { "tipo", "grafica" } };
        json Sf = { { "chiave", "sfondo" }, { "nome", "Sfondo" }, { "tipo", "sfondo" } };
        json temi = json::array(), frutti = json::array(), pesi = json::array(), sino = json::array({ "No", "Si'" });
        for (auto t : NOMI_TEMI) temi.push_back(t);
        for (auto t : NOMI_FRUTTI) frutti.push_back(t);
        for (auto t : NOMI_PESI) pesi.push_back(t);
        Cat("livelli", "Livelli", true, "Ogni livello e' un pezzo di terreno di 16x8 caselle sotto il prato: il paesaggio, il frutto da raccogliere, "
            "il peso che cade (anguria, zucca, pigna, palla di neve), i colori della terra e del cielo, quanto e' buio, quanti gruppi di frutti e quanti pesi, "
            "quanti bruchi e ruspini escono dal ceppo e quanti insieme, ogni quanti secondi, la velocita', i bruchi col fiore e il miele dell'Ape Regina. "
            "Con 'Gallerie nuove ogni partita' su Si' le gallerie e i frutti cambiano a ogni partita. Il gioco finisce dopo l'ultimo livello.",
            { T("nome", "Nome"), Sf, S("tema", "Paesaggio", temi), S("frutto", "Frutto", frutti), S("peso", "Peso che cade", pesi),
              C("terra", "Terra in alto"), C("terra2", "Terra in basso"), C("cielo", "Cielo in alto"), C("cielo2", "Cielo in basso"),
              N("buio", "Buio (0 = giorno)", 0, 0.9, 0.05, "%.2f"), N("gruppi", "Gruppi di frutti", 1, 8, 1), N("pesi", "Pesi nella terra", 0, 10, 1),
              N("bruchi", "Bruchi da fermare", 0, 30, 1), N("ruspini", "Ruspini da fermare", 0, 12, 1), N("inCampo", "Nemici in campo insieme", 1, 10, 1),
              N("ogni", "Secondi fra un nemico e l'altro", 0.5, 15, 0.1, "%.1f"), N("velocita", "Velocita' dei nemici", 0.4, 2.5, 0.05, "%.2f"),
              N("fiori", "Bruchi col fiore (%)", 0, 100, 5), S("miele", "Miele e Ape Regina", sino), N("bonus", "Bonus a fine livello", 0, 20000, 50),
              S("sorpresa", "Gallerie nuove ogni partita", sino), B("musica", "Musica"), S("effetti", "Effetti speciali", VociEffettiArcade()) }, 1, 40, "Livello");
        Cat("nemici", "Nemici", true, "I quattro nemici: il Bruco Brontolone (cammina nelle gallerie e insegue; se non arriva da Nocciola per 'Pazienza' secondi "
            "si arrabbia e scava), il Ruspino (scava dritto verso di lei), l'Ape Regina e il Fuco (escono dal miele e volano attraverso la terra). "
            "Nome, grafica, colori, velocita' e punti.",
            { T("nome", "Nome"), G, C("colore", "Colore"), C("colore2", "Secondo colore"), N("velocita", "Velocita' (%)", 20, 300, 5), N("punti", "Punti", 0, 20000, 50),
              N("pazienza", "Pazienza prima di arrabbiarsi (s, solo bruco)", 1, 60, 0.5, "%.1f") }, 4, 4, "Nemico");
        Cat("generale", "Nocciola e regole", false, "L'eroina (nome, grafica, colori del pelo, dell'elmetto e della sciarpa, velocita'), le vite, i punti, "
            "il seme rimbalzino (velocita', quanto dura il lancio, dopo quanto ricresce), i petali per una vita, le scritte e la musica del menu.",
            { G, T("nome", "Nome dell'eroina"), C("colorePelo", "Colore del pelo"), C("coloreElmetto", "Colore dell'elmetto"), C("coloreSciarpa", "Colore della sciarpa"),
              N("velocita", "Velocita' (caselle al secondo)", 1.5, 7, 0.1, "%.1f"), N("vite", "Vite all'inizio", 1, 9, 1),
              N("vitaExtra", "Prima vita extra a", 0, 500000, 500), N("vitaOgni", "Poi una vita ogni", 1000, 500000, 500),
              N("puntiFrutto", "Punti per frutto", 0, 1000, 5), N("puntiFila", "Bonus 8 frutti di fila", 0, 10000, 50), N("puntiSchiaccia", "Punti per nemico schiacciato", 0, 10000, 50),
              N("puntiRotto", "Punti del peso rotto", 0, 10000, 50), N("puntiMiele", "Punti del miele", 0, 10000, 50),
              N("velocitaSeme", "Velocita' del seme", 3, 20, 0.5, "%.1f"), N("durataSeme", "Durata del lancio (s)", 0.5, 10, 0.1, "%.1f"), N("ricrescita", "Il seme ricresce dopo (s)", 0, 15, 0.1, "%.1f"),
              N("astuzia", "Astuzia dei nemici (tagliano la strada, evitano pesi e seme)", 0, 2, 0.05, "%.2f"), N("petaliVita", "Petali per una vita", 1, 20, 1),
              B("musicaMenu", "Musica del menu"), B("musicaFesta", "Musica del livello completato"), T("missione", "Scritta della missione"), T("fine", "Scritta della vittoria") });
        json su = json::array();
        for (auto& n : NomiSuoni()) su.push_back({ { "chiave", n.first }, { "nome", n.second }, { "tipo", "effetto" } });
        Cat("suoni", "Effetti sonori", false, "Ogni suono del gioco: lascia 'predefinito' o scegli un effetto creato nella sezione Audio.", su);
        return voci;
    }
    int Tappe() const override { return NLivelli(); }
    void IniziaDa(int tappa) override { livello = std::max(0, std::min(NLivelli() - 1, tappa)); IniziaLivello(); }

    // ======================= STATO =======================
    Caso caso;
    uint64_t seme = 1;
    Regista regista;
    int livello = 0, vite = 3, prossimaVita = 20000, record = 0, petali = 0;
    std::vector<uint8_t> scavo, eh, ev, frutto;      // celle scavate, gallerie orizzontali (i->i+1) e verticali (j->j+1), frutti
    std::vector<Peso> pesi;
    std::vector<Nemico> nemici;
    std::vector<Ape> api;
    std::vector<std::pair<int, int>> funghi;
    int tana = 7, ceppoI = 7, ceppoJ = 4;
    int fruttiTotali = 0, daBruchi = 0, daRuspini = 0, sconfitti = 0, totNemici = 0;
    bool miele = false, mieleUsato = false;
    // Nocciola
    Mob eroe;
    int dirX = 1, faccia = 0;
    float tPasso = 0, tUltimoFrutto = -10;
    int fila = 0;
    // il seme
    int semeStato = 0;   // 0 in mano, 1 corre nelle gallerie, 2 ricresce, 3 torna
    Mob semeM; Vector2 semeLibero{ 0, 0 }; float semeT = 0;
    std::vector<Vector2> scia;
    enum Fase { GIOCA, COLPITA, FESTA, ENTRA };
    Fase fase = ENTRA;
    float tFase = 0, tSpawn = 2, tLivello = 0, tInvuln = 0;
    int bonusMostrato = 0;
    // grafica
    Particelle part;
    std::vector<Testo> testi;
    std::string scritta, sottoScritta; float tScritta = 0, tScosse = 0;

    void Prepara() override { PreparaGrafica(); PreparaSuoni(); }

    // ======================= GRIGLIA =======================
    bool Scavata(int i, int j) const { return Dentro(i, j) && scavo[Id(i, j)]; }
    bool Aperta(int i, int j, int d) const {
        int ni = i + DX[d], nj = j + DY[d];
        if (!Dentro(i, j) || !Dentro(ni, nj)) return false;
        if (d == 0) return eh[Id(i, j)] != 0;
        if (d == 2) return eh[Id(ni, nj)] != 0;
        if (d == 1) return ev[Id(i, j)] != 0;
        return ev[Id(ni, nj)] != 0;
    }
    void Apri(int i, int j, int d) {
        int ni = i + DX[d], nj = j + DY[d];
        if (!Dentro(i, j) || !Dentro(ni, nj)) return;
        scavo[Id(i, j)] = scavo[Id(ni, nj)] = 1;
        if (d == 0) eh[Id(i, j)] = 1; else if (d == 2) eh[Id(ni, nj)] = 1; else if (d == 1) ev[Id(i, j)] = 1; else ev[Id(ni, nj)] = 1;
    }
    int PesoIn(int i, int j) const {
        for (size_t k = 0; k < pesi.size(); k++) if (pesi[k].i == i && pesi[k].j == j && (pesi[k].stato == 0 || pesi[k].stato == 1)) return (int)k;
        return -1;
    }
    // distanze (in passi) da una casella a tutte le altre, solo nelle gallerie
    void Distanze(int si, int sj, std::vector<int>& d) const {
        d.assign(COLS * RIGHE, 9999);
        if (!Dentro(si, sj)) return;
        std::vector<int> fila{ Id(si, sj) }; d[Id(si, sj)] = 0;
        for (size_t q = 0; q < fila.size(); q++) {
            int c = fila[q], i = c % COLS, j = c / COLS;
            for (int k = 0; k < 4; k++) {
                if (!Aperta(i, j, k)) continue;
                int ni = i + DX[k], nj = j + DY[k], n = Id(ni, nj);
                if (d[n] <= d[c] + 1 || PesoIn(ni, nj) >= 0) continue;
                d[n] = d[c] + 1; fila.push_back(n);
            }
        }
    }

    // ======================= GRAFICA =======================
    std::string FirmaGrafica() const {
        return Gen().value("colorePelo", std::string()) + Gen().value("coloreElmetto", std::string()) + Gen().value("coloreSciarpa", std::string()) +
               (cfg.contains("nemici") ? cfg["nemici"].dump() : std::string());
    }
    void PreparaGrafica() {
        std::string firma = FirmaGrafica();
        if (gSeme.id && firma == gFirmaF) return;
        auto Via = [](Texture2D& x) { if (x.id) UnloadTexture(x); x = Texture2D{}; };
        auto Foto = [](const std::function<void(scu::Modello&)>& f, float mezzo, float giro, float incl, int lato) { return cose::Fotografa(f, mezzo, giro, incl, lato); };
        for (auto& x : gCorre) Via(x);
        for (auto& x : gScava) Via(x);
        for (auto& x : gFermo) Via(x);
        for (auto& x : gFesta) Via(x);
        Via(gLancia); Via(gColpito);
        for (auto& r : gBruco) for (auto& x : r) Via(x);
        for (auto& x : gRuspino) Via(x);
        for (auto& x : gApe) Via(x);
        for (auto& x : gFuco) Via(x);
        if (!gSeme.id) {
            const unsigned sch[4] = { 0x3a8a30, 0xe0762a, 0x9a6238, 0xf0f6ff };
            for (int k = 0; k < 6; k++) gFrutto[k] = Foto([&](scu::Modello& M) { frutteto::Frutto(M, k); }, 0.56f, 12, 12, 160);
            for (int k = 0; k < 4; k++) {
                gPeso[k] = Foto([&](scu::Modello& M) { frutteto::Peso(M, k, false); }, 0.60f, 12, 14, 208); gRotto[k] = Foto([&](scu::Modello& M) { frutteto::Peso(M, k, true); }, 0.60f, 0, 14, 208);
                gScheggia[k] = Foto([&](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::UMIDO, 0.03f, 0.2f, 0.4f); p.Uovo(0, { 0, 0, 0 }, { 0.42f, 0.16f, 0.30f }, Hex(sch[k]), 0.02f); if (k < 2) p.Uovo(0, { 0, 0.10f, 0.02f }, { 0.36f, 0.12f, 0.27f }, k ? Hex(0xffc060) : Hex(0xe83a40), 0.01f); }, 0.5f, 25, 20, 80);
            }
            gCeppo = Foto([](scu::Modello& M) { frutteto::Ceppo(M); }, 0.70f, 0, 16, 256); gMiele = Foto([](scu::Modello& M) { frutteto::Miele(M); }, 0.50f, 0, 10, 160);
            gFiore = Foto([](scu::Modello& M) { mezzi::Tinte t; t.corpo = Hex(0xff86be); mezzi::Scolpisci(M, mezzi::FIORE, t); }, 0.80f, 0, 70, 96); gPetalo = Foto([](scu::Modello& M) { frutteto::Petalo(M); }, 0.46f, 0, 0, 72);
            const unsigned fu[3] = { 0xff6ab8, 0x6ad0ff, 0x9aff7a }; for (int k = 0; k < 3; k++) gFungo[k] = Foto([&](scu::Modello& M) { frutteto::Fungo(M, Hex(fu[k])); }, 0.52f, 10, 8, 160);
            const unsigned ch[3][2] = { { 0x58b23c, 0x3f9a34 }, { 0xe0852a, 0xb84a20 }, { 0x4a7a5a, 0x3a6a70 } }; for (int tm = 0; tm < 3; tm++) for (int k = 0; k < 2; k++) { mezzi::Tinte t; t.corpo = Hex(ch[tm][k]); gAlberi[tm][k] = mezzi::Quadro(256, 256, mezzi::QUERCIA, t, 40.0f * k, 6, 0.98f); }
            for (int k = 0; k < 2; k++) { mezzi::Tinte t; t.corpo = Hex(k ? 0xd8e8f6 : 0xb4d0e0); gAlberi[3][k] = mezzi::Quadro(256, 256, mezzi::PINO, t, 40.0f * k, 6, 0.98f); }
            gCristallo = mezzi::Quadro(192, 192, mezzi::CRISTALLO, { Hex(0x9ad8ff) }, 20, 12, 0.96f);
            gSeme = Foto([](scu::Modello& M) { frutteto::Seme(M); }, 0.54f, 20, 10, 128);
        }
        gFirmaF = firma;
        Color pelo = ColoreDi(Gen(), "colorePelo", Hex(0xb5622e)), elm = ColoreDi(Gen(), "coloreElmetto", Hex(0xf5c22c)), sci = ColoreDi(Gen(), "coloreSciarpa", Hex(0x3fa34d));
        auto Eroe = [&](int fare, float f) { return Foto([&](scu::Modello& M) { frutteto::Scoiattolo(M, fare, f, pelo, elm, sci); }, 0.80f, 22, 8, 288); };
        for (int k = 0; k < 8; k++) { gCorre[k] = Eroe(frutteto::CORRE, k / 8.0f); gScava[k] = Eroe(frutteto::SCAVA, k / 8.0f); }
        for (int k = 0; k < 4; k++) { gFermo[k] = Eroe(frutteto::FERMO, k / 4.0f); gFesta[k] = Eroe(frutteto::FESTA, k / 4.0f); }
        gLancia = Eroe(frutteto::LANCIA, 0); gColpito = Eroe(frutteto::COLPITO, 0);
        Color b1 = ColoreDi(NemJ(0), "colore", Hex(0x7ccf48)), b2 = ColoreDi(NemJ(0), "colore2", Hex(0xffd84a)), r1 = ColoreDi(NemJ(1), "colore", Hex(0x2f6fd0)), r2 = ColoreDi(NemJ(1), "colore2", Hex(0xe8e8f0)), a1 = ColoreDi(NemJ(2), "colore", Hex(0xffd23a)), f1 = ColoreDi(NemJ(3), "colore", Hex(0xffd23a));
        for (int k = 0; k < 8; k++) { for (int i = 0; i < 2; i++) gBruco[i][k] = Foto([&](scu::Modello& M) { frutteto::Bruco(M, k / 8.0f, i == 1, b1, b2); }, 0.80f, 24, 8, 256); gRuspino[k] = Foto([&](scu::Modello& M) { frutteto::Ruspino(M, k / 8.0f, r1, r2); }, 0.74f, 24, 10, 256); }
        for (int k = 0; k < 4; k++) { gApe[k] = Foto([&](scu::Modello& M) { frutteto::Ape(M, k / 4.0f, true, a1); }, 0.85f, 24, 10, 256); gFuco[k] = Foto([&](scu::Modello& M) { frutteto::Ape(M, k / 4.0f, false, f1); }, 0.85f, 24, 10, 192); }
    }
    std::string firmaLivello;
    Color cBordo{}, cBuio{}, cPavimento{}, cBuio2{};
    // La terra in sezione: strati di terriccio, sabbia e roccia (ghiaccio d'inverno), sassi in rilievo e radici.
    void PreparaTerra(Color t1, Color t2, int tema) {
        const int LT = 1920, y0 = (int)GY - 6, HT = 1080 - y0; const Color *pt = materia::Punti(materia::TERRA), *pr = materia::Punti(tema == 3 ? materia::GHIACCIO : materia::ROCCIA), *ps = materia::Punti(materia::SABBIA), *pp = materia::Punti(materia::ROCCIA);
        Image img = GenImageColor(LT, HT, BLACK); Color* o = (Color*)img.data; Caso r; r.Semina(MescolaSeme(seme, livello + 77)); float fz = r.F(0, 6);
        auto Conf = [&](int k, float x) { return 215.0f * k + std::sin(x * 0.006f + k * 2.1f + fz) * 16 + std::sin(x * 0.021f + k * 5.0f) * 6; };
        for (int y = 0; y < HT; y++) for (int x = 0; x < LT; x++) {
            int s = 0; float vic = 99; for (int k = 1; k < 4; k++) { float d = y - Conf(k, (float)x); if (d > 0) s = k; vic = std::min(vic, std::fabs(d)); }
            const Color* q = s == 1 ? ps : s == 3 ? pr : pt; Color c = q[(y & 511) * 512 + ((x + s * 131) & 511)], b = ::Mescola(t1, t2, std::min(1.0f, y / 760.0f));
            float l = (1.18f - 0.04f * s) * (vic < 7 ? 0.74f + 0.037f * vic : 1.0f) * (0.96f + 0.06f * std::sin(x * 0.004f + y * 0.009f)), k = l / 150;
            o[y * LT + x] = { (unsigned char)std::min(255.0f, c.r * b.r * k), (unsigned char)std::min(255.0f, c.g * b.g * k), (unsigned char)std::min(255.0f, c.b * b.b * k), 255 };
        }
        auto Scuri = [&](int x, int y, float m) { if (x < 0 || y < 0 || x >= LT || y >= HT) return; Color& c = o[y * LT + x]; c.r = (unsigned char)(c.r * m); c.g = (unsigned char)(c.g * m); c.b = (unsigned char)(c.b * m); };
        for (int i = 0; i < 150; i++) {
            float cx = r.F(0, (float)LT), cy = r.F(16, (float)HT), g = r.F(), R = 4 + g * g * 19, sch = r.F(0.6f, 0.9f), an = r.F(0, 6.28f), gr = r.F(0.55f, 0.85f), ca = std::cos(an), sa = std::sin(an);
            for (int y = (int)(cy - R - 4); y <= cy + R + 6; y++) for (int x = (int)(cx - R - 4); x <= cx + R + 6; x++) {
                float dx = x - cx, dy = y - cy, u = (dx * ca + dy * sa) / R, v = (-dx * sa + dy * ca) / (R * sch), d = u * u + v * v, ox = dx - 3, oy = dy - 4, ou = (ox * ca + oy * sa) / R, ov = (-ox * sa + oy * ca) / (R * sch), od = ou * ou + ov * ov;
                if (d < 1 && x >= 0 && y >= 0 && x < LT && y < HT) { float z = std::sqrt(1 - d), l = gr * (0.42f + 0.5f * std::max(0.0f, z * 0.7f - dx / R * 0.4f - dy / R * 0.6f)), a = std::min(1.0f, (1 - d) * R * 0.5f); Color c = pp[((y * 2) & 511) * 512 + ((x * 2 + i * 37) & 511)], k = ::Mescola(WHITE, t1, 0.35f); Color& t = o[y * LT + x]; t = ::Mescola(t, { (unsigned char)std::min(255.0f, c.r * l * k.r / 200.0f), (unsigned char)std::min(255.0f, c.g * l * k.g / 200.0f), (unsigned char)std::min(255.0f, c.b * l * k.b / 200.0f), 255 }, a); }
                else if (od < 1.2f) Scuri(x, y, 0.62f + 0.3f * std::max(0.0f, od - 0.2f));
            }
        }
        for (int i = 0; i < 40; i++) {
            float x = r.F(0, (float)LT), y = 0, v = r.F(-0.3f, 0.3f), sp = r.F(2.5f, 6); int n = 50 + (int)r.F(0, 150);
            for (int k = 0; k < n && y < HT; k++) { v += r.F(-0.11f, 0.11f); v *= 0.96f; x += v; y += 1; float w = sp * (1 - k / (float)n) + 0.6f; for (int d = (int)-w - 2; d <= w + 2; d++) { int px = (int)x + d; if (px < 0 || px >= LT) continue; if (std::fabs((float)d) <= w) { float l = 0.75f - 0.5f * d / w; o[(int)y * LT + px] = { (unsigned char)(150 * l), (unsigned char)(108 * l), (unsigned char)(66 * l), 255 }; } else if (d > 0) Scuri(px, (int)y, 0.7f); } }
        }
        gSfondo = LoadTextureFromImage(img); UnloadImage(img); SetTextureFilter(gSfondo, TEXTURE_FILTER_BILINEAR);
    }
    void DisegnaPrato() {      // il cielo, gli alberi e l'erba sopra al frutteto
        int tema = Tema(); const json& l = Liv(); DrawRectangleGradientV(0, 0, 1920, (int)GY + 4, ColoreDi(l, "cielo", Hex(0x7cc8ff)), ColoreDi(l, "cielo2", Hex(0xd6f0ff)));
        if (tema == 2) { for (int i = 0; i < 60; i++) DrawCircleV({ sala::Hash01(i * 3) * 1920, HUD + sala::Hash01(i * 7 + 1) * 90 }, 1 + sala::Hash01(i * 11), ConAlfa(WHITE, 0.5f + 0.4f * std::sin(tempo * 2 + i))); sala::Pianeta(1650, 146, 26, Hex(0xf4ecd0), 2, 3); }
        else { Bagliore(tema == 1 ? 300.0f : 1580.0f, 150, 130, ConAlfa(tema == 1 ? Hex(0xffc060) : Hex(0xfff4c0), 0.8f)); for (int i = 0; i < 5; i++) sala::Nuvola(std::fmod(i * 431 + tempo * (6 + i), 2300.0f) - 180, 128 + 9.0f * (i % 3), 190 + 30.0f * (i % 2), 5 + i, 0.85f, Hex(0xffffff)); }
        for (int k = 0; k < 13; k++) { float x = 40 + k * 156 + 60 * (sala::Hash01(k * 17 + livello * 31) - 0.5f), h = 92 + 26 * sala::Hash01(k * 5 + livello); if (std::fabs(x - Px((float)tana)) < 90) continue; const Texture2D& a = tema == 2 && k % 2 ? gFungo[k / 2 % 3] : gAlberi[tema][k % 2]; if (tema == 2 && k % 2) h *= 0.75f; DrawTexturePro(a, { 0, 0, (float)a.width, (float)a.height }, { x + std::sin(tempo * 0.9f + k) * 1.2f, GY - 4, h, h }, { h / 2, h * 0.98f }, std::sin(tempo * 1.1f + k) * 1.2f, WHITE); }
    }
    std::vector<Pezzo> pezzi;
    float Astuzia() const { return NumDi(Gen(), "astuzia", 1); }
    void PreparaLivello() {
        const json& l = Liv();
        std::string f = l.dump() + std::to_string(livello) + "/" + std::to_string(tana) + "/" + std::to_string(funghi.size()) + "/" + std::to_string(seme);
        if (f == firmaLivello && gSfondo.id) return;
        firmaLivello = f;
        if (gSfondo.id) UnloadTexture(gSfondo);
        PreparaTerra(ColoreDi(l, "terra", Hex(0x8a5a32)), ColoreDi(l, "terra2", Hex(0x5a3622)), Tema());
        Color t = ColoreDi(l, "terra", Hex(0x8a5a32));
        auto Scuro = [&](float k) { return Color{ (unsigned char)(t.r * k), (unsigned char)(t.g * k), (unsigned char)(t.b * k), 255 }; };
        cBordo = Scuro(0.5f); cBuio = Scuro(0.22f); cBuio2 = Scuro(0.15f); cPavimento = Scuro(0.62f); cPavimento.a = 140;
    }

    // ======================= SUONI E MUSICA =======================
    void PreparaSuoni() {
        CreaSuono("fr_scava", 0.12f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.25f; return 0.3f * y * Inviluppo(t, 0.01f, 0.12f, 2); });
        CreaSuono("fr_frutto", 0.16f, [](float t) { float f = t < 0.05f ? 988 : 1319; return 0.24f * (Onda(3, f * t) + 0.3f * Onda(1, f * 2 * t)) * Inviluppo(t, 0, 0.16f, 1.6f); });
        CreaSuono("fr_fila", 0.7f, [](float t) { static const float m[] = { 784, 988, 1175, 1568, 1976 }; int n = std::min(4, (int)(t * 8)); return 0.26f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.7f, 1); });
        CreaSuono("fr_seme", 0.22f, [](float t) { return 0.26f * Onda(1, (500 + 1400 * t) * t) * Inviluppo(t, 0, 0.22f, 1.5f); });
        CreaSuono("fr_rimbalzo", 0.1f, [](float t) { return 0.2f * Onda(3, (1200 - 3000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("fr_preso", 0.4f, [](float t) { static const float m[] = { 659, 880, 1319 }; int n = std::min(2, (int)(t * 9)); return 0.26f * Onda(0, m[n] * t) * 0.6f * Inviluppo(t, 0, 0.4f, 1.3f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.05f, 3); });
        CreaSuono("fr_ricresce", 0.35f, [](float t) { return 0.2f * Onda(3, (300 + 900 * t) * t) * Inviluppo(t, 0.02f, 0.35f, 1.5f); });
        CreaSuono("fr_traballa", 0.5f, [](float t) { return 0.22f * Onda(3, 110 * t) * (0.5f + 0.5f * std::sin(t * 60)) * Inviluppo(t, 0, 0.5f, 1); });
        CreaSuono("fr_cade", 0.5f, [](float t) { return 0.26f * Onda(2, (600 * std::exp(-t * 3) + 70) * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("fr_schiaccia", 0.45f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 0.18f, 2) + 0.3f * Onda(3, (160 - 200 * t) * t) * Inviluppo(t, 0, 0.45f, 1.5f); });
        CreaSuono("fr_rotto", 0.5f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093 }; int n = std::min(3, (int)(t * 10)); return 0.24f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("fr_spinge", 0.2f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.08f; return 0.4f * y * Inviluppo(t, 0, 0.2f, 1.5f); });
        CreaSuono("fr_esce", 0.3f, [](float t) { return 0.2f * Onda(2, (180 + 200 * std::sin(t * 30)) * t) * Inviluppo(t, 0.02f, 0.3f, 1.5f); });
        CreaSuono("fr_rabbia", 0.4f, [](float t) { return 0.24f * Onda(0, (220 + 80 * std::sin(t * 50)) * t) * 0.5f * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("fr_miele", 0.6f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 7)); return 0.26f * (Onda(3, m[n] * t) + 0.4f * Onda(3, m[n] * 2 * t)) * Inviluppo(t, 0, 0.6f, 1); });
        CreaSuono("fr_ape", 1.0f, [](float t) { return 0.18f * Onda(2, (220 + 30 * std::sin(t * 40)) * t) * Inviluppo(t, 0.05f, 1.0f, 1) + 0.1f * Onda(2, (330 + 20 * std::sin(t * 37)) * t) * Inviluppo(t, 0.05f, 1.0f, 1); });
        CreaSuono("fr_petalo", 0.45f, [](float t) { static const float m[] = { 1568, 1976, 2349 }; int n = std::min(2, (int)(t * 8)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.45f, 1.2f); });
        CreaSuono("fr_vita", 0.8f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093 }; int n = std::min(3, (int)(t * 8)); return 0.24f * Onda(0, m[n] * t) * 0.5f * Inviluppo(t, 0, 0.8f, 1); });
        CreaSuono("fr_colpita", 1.0f, [](float t) { float f = 600 * std::exp(-t * 1.8f) + 40 * std::sin(t * 50); return 0.3f * Onda(1, f * t) * Inviluppo(t, 0, 1.0f, 1.2f) + 0.15f * Rumore() * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("fr_festa", 1.8f, [](float t) {
            static const float m[] = { 784, 988, 1175, 1568, 1175, 1568, 1976, 2349 }; int n = std::min(7, (int)(t * 6));
            return 0.24f * (Onda(3, m[n] * t) * 0.6f + Onda(1, m[n] * 0.5f * t) * 0.4f) * Inviluppo(t, 0, 1.8f, 0.6f); });
    }
    std::vector<Brano> BraniPredefiniti() const override {
        std::vector<Brano> b;
        b.push_back(CreaBrano("Nocciola - Tema", 140, 8, {
            { "Melodia", 3, 0.32f, "E5:1 G5:1 C6:1 G5:1 A5:1 F5:1 D5:2 E5:1 G5:1 B5:1 G5:1 C6:2 R:2 A5:1 C6:1 F6:1 C6:1 B5:1 G5:1 E5:2 F5:1 E5:1 D5:1 B4:1 C5:4" },
            { "Controcanto", 1, 0.16f, "C4:2 E4:2 B3:2 D4:2 A3:2 C4:2 G3:2 B3:2" },
            { "Basso", 2, 0.36f, "C3:1 G2:1 C3:1 G2:1 G2:1 D3:1 G2:1 D3:1 F2:1 C3:1 F2:1 C3:1 G2:1 D3:1 C3:2" },
            { "Batteria", 4, 0.4f, "K.hSK.h.K.hSKhS.", true } }));
        b.push_back(CreaBrano("Nocciola - Frutteto di primavera", 126, 8, {
            { "Flauto", 3, 0.32f, "D5:1 G5:1 B5:1 A5:1 G5:2 D5:2 E5:1 G5:1 C6:1 B5:1 A5:4 B5:1 D6:1 G6:1 F#6:1 E6:2 D6:2 C6:1 B5:1 A5:1 F#5:1 G5:4" },
            { "Arpa", 1, 0.18f, "G3:1 B3:1 D4:1 B3:1 C4:1 E4:1 G4:1 E4:1 D4:1 F#4:1 A4:1 F#4:1 G3:1 B3:1 D4:1 G4:1" },
            { "Basso", 2, 0.34f, "G2:2 D2:2 C2:2 G2:2 D2:2 A2:2 G2:4" },
            { "Legnetti", 4, 0.3f, "K.h.S.hhK.h.S.h.", true } }));
        b.push_back(CreaBrano("Nocciola - Vigna d'autunno", 112, 8, {
            { "Oboe", 1, 0.32f, "A4:2 C5:1 E5:1 D5:2 C5:1 B4:1 A4:1 B4:1 C5:1 D5:1 E5:4 F5:2 E5:1 D5:1 C5:2 B4:1 A4:1 G#4:1 A4:1 B4:1 G#4:1 A4:4" },
            { "Chitarra", 2, 0.16f, "A3:1 E4:1 A4:1 E4:1 F3:1 C4:1 F4:1 C4:1 D3:1 A3:1 D4:1 A3:1 E3:1 B3:1 E4:1 G#4:1" },
            { "Basso", 3, 0.4f, "A1:2 A2:2 F1:2 F2:2 D2:2 D2:2 E1:2 E2:2" },
            { "Tamburello", 4, 0.32f, "K.hhS.h.K.hhS.hS", true } }));
        b.push_back(CreaBrano("Nocciola - Bosco dei funghi di notte", 92, 8, {
            { "Celesta", 3, 0.3f, "B5:1 E6:1 G6:1 F#6:1 E6:2 B5:2 C6:1 B5:1 A5:1 G5:1 F#5:4 G5:1 B5:1 E6:1 D6:1 C6:2 A5:2 B5:1 A5:1 G5:1 F#5:1 E5:4" },
            { "Archi", 1, 0.2f, "E3:8 C3:8 A2:8 B2:8" },
            { "Basso", 3, 0.36f, "E2:4 C2:4 A1:4 B1:4" },
            { "Campanelle", 4, 0.22f, "h...h...h...h.K.", true } }));
        b.push_back(CreaBrano("Nocciola - Serra di cristallo", 104, 8, {
            { "Carillon", 3, 0.3f, "F#5:1 A5:1 D6:1 A5:1 G5:1 B5:1 E6:2 D6:1 C#6:1 B5:1 A5:1 F#5:4 G5:1 B5:1 D6:1 G6:1 F#6:1 E6:1 D6:2 C#6:1 E6:1 A5:1 C#6:1 D6:4" },
            { "Archi", 1, 0.2f, "D3:8 G2:8 B2:8 A2:8" },
            { "Basso", 3, 0.36f, "D2:4 G1:4 B1:4 A1:4" },
            { "Sonagli", 4, 0.24f, "h.h.K.h.h.h.K.hh", true } }));
        b.push_back(CreaBrano("Nocciola - Festa", 150, 4, {
            { "Trombe", 0, 0.26f, "G5:1 C6:1 E6:1 G6:2 E6:1 G6:2 F6:1 D6:1 B5:1 G5:1 C6:4" },
            { "Basso", 2, 0.36f, "C3:1 G2:1 E3:1 G2:1 F2:1 C3:1 G2:1 B2:1 C3:4 G2:2 C3:2" },
            { "Batteria", 4, 0.45f, "K.S.K.S.KKS.K.SS", true } }));
        return b;
    }

    // ======================= PARTITA =======================
    void Nuova(uint64_t s, int g) override {
        seme = s; giocatore = g;
        caso.Semina(s ^ 0x5ca70ull);
        regista = Regista{};
        livello = 0; punteggio = 0; tempo = 0; petali = 0;
        finito = vinto = false; puntiDiControllo = 0;
        vite = std::max(1, IntDi(Gen(), "vite", 3));
        prossimaVita = IntDi(Gen(), "vitaExtra", 20000);
        if (prossimaVita <= 0) prossimaVita = 1 << 30;
        part.v.clear(); testi.clear();
        LeggiRecord();
        IniziaLivello();
        sottoScritta = TestoDi(Gen(), "missione", "Salva i frutti del frutteto dai Bruchi Brontoloni!");
    }
    void LeggiRecord() { std::ifstream f(FileAccanto(".record")); record = 0; if (f) f >> record; }
    void ScriviRecord() { if (punteggio <= record) return; record = punteggio; std::ofstream f(FileAccanto(".record")); if (f) f << record; }

    // Il terreno del livello: la galleria dalla tana, quella verso il ceppo, qualche galleria in piu', i gruppi di frutti e i pesi.
    void Genera() {
        scavo.assign(COLS * RIGHE, 0); eh.assign(COLS * RIGHE, 0); ev.assign(COLS * RIGHE, 0); frutto.assign(COLS * RIGHE, 0);
        pesi.clear(); funghi.clear();
        uint64_t base = IntDi(Liv(), "sorpresa", 1) ? MescolaSeme(seme, (uint64_t)livello * 131 + 7) : MescolaSeme(4242, (uint64_t)livello * 131 + 7);
        Caso q; q.Semina(base);
        ceppoI = 7 + q.I(0, 1); ceppoJ = 4;
        do { tana = q.I(2, 13); } while (std::abs(tana - ceppoI) < 2);
        int rA = q.I(1, 2);
        for (int j = 0; j < rA; j++) Apri(tana, j, 1);
        for (int i = std::min(tana, ceppoI); i < std::max(tana, ceppoI); i++) Apri(i, rA, 0);
        for (int j = rA; j < ceppoJ; j++) Apri(ceppoI, j, 1);
        scavo[Id(tana, 0)] = 1;
        // una o due gallerie in piu'
        int extra = q.I(1, 2);
        for (int e = 0; e < extra; e++) {
            int r = q.I(5, 7), a = q.I(0, 8), len = q.I(4, 7);
            int b = std::min(COLS - 1, a + len);
            for (int i = a; i < b; i++) Apri(i, r, 0);
            int col = q.P(0.5f) ? a : b;
            // la collega alla galleria del ceppo o la lascia chiusa (si scopre scavando)
            if (q.P(0.6f)) { for (int j = ceppoJ; j < r; j++) Apri(ceppoI, j, 1); for (int i = std::min(col, ceppoI); i < std::max(col, ceppoI); i++) Apri(i, r, 0); }
        }
        // gruppi di frutti
        int gruppi = std::max(1, std::min(8, IntDi(Liv(), "gruppi", 3)));
        fruttiTotali = 0;
        for (int g = 0, prove = 0; g < gruppi && prove < 400; prove++) {
            int w = q.P(0.5f) ? 3 : 2, h = w == 3 ? 2 : (q.P(0.5f) ? 3 : 4);
            int i0 = q.I(0, COLS - w), j0 = q.I(0, RIGHE - h);
            bool ok = true;
            for (int j = j0 - 1; j <= j0 + h && ok; j++) for (int i = i0 - 1; i <= i0 + w && ok; i++) {
                if (!Dentro(i, j)) continue;
                bool dentro = i >= i0 && i < i0 + w && j >= j0 && j < j0 + h;
                if (dentro && (scavo[Id(i, j)] || (i == ceppoI && j == ceppoJ) || (i == tana && j <= 1))) ok = false;
                if (frutto[Id(i, j)]) ok = false;
            }
            if (!ok) continue;
            for (int j = j0; j < j0 + h; j++) for (int i = i0; i < i0 + w; i++) { frutto[Id(i, j)] = 1; fruttiTotali++; }
            g++;
        }
        // pesi: nella terra, con terra sotto, lontani dalla tana
        int np = std::max(0, std::min(10, IntDi(Liv(), "pesi", 3)));
        for (int k = 0, prove = 0; k < np && prove < 400; prove++) {
            int i = q.I(0, COLS - 1), j = q.I(0, RIGHE - 3);
            if (scavo[Id(i, j)] || frutto[Id(i, j)] || scavo[Id(i, j + 1)] || std::abs(i - tana) < 1 || PesoIn(i, j) >= 0 || PesoIn(i, j + 1) >= 0 || PesoIn(i, j - 1) >= 0) continue;
            if (std::abs(i - ceppoI) <= 1 && std::abs(j - ceppoJ) <= 1) continue;
            Peso p; p.i = i; p.j = j; pesi.push_back(p); k++;
        }
        // funghi luminosi (solo decorazione, di notte)
        if (NumDi(Liv(), "buio", 0) > 0.05f)
            for (int k = 0, prove = 0; k < 6 && prove < 200; prove++) {
                int i = q.I(0, COLS - 1), j = q.I(0, RIGHE - 1);
                if (scavo[Id(i, j)] || frutto[Id(i, j)] || PesoIn(i, j) >= 0 || (i == ceppoI && j == ceppoJ)) continue;
                funghi.push_back({ i, j }); k++;
            }
    }
    void IniziaLivello() {
        Genera();
        nemici.clear(); api.clear(); scia.clear(); pezzi.clear();
        daBruchi = std::max(0, IntDi(Liv(), "bruchi", 5)); daRuspini = std::max(0, IntDi(Liv(), "ruspini", 0));
        totNemici = daBruchi + daRuspini; sconfitti = 0;
        miele = false; mieleUsato = false;
        Ripartenza();
        fase = ENTRA; tFase = 0; tLivello = 0; bonusMostrato = 0; fila = 0;
        scritta = "LIVELLO " + std::to_string(livello + 1);
        sottoScritta = NomeLivello(livello) + "  -  raccogli " + std::to_string(fruttiTotali) + " " + Minuscolo(NOMI_FRUTTI[TipoFrutto()]);
        tScritta = 2.6f;
        SuonaMusica(BranoDi(TestoDi(Liv(), "musica", std::string("Nocciola - ") + NOMI_MONDI[(livello / 6) % 4])));
        puntiDiControllo++;
    }
    static std::string Minuscolo(std::string s) { for (auto& ch : s) ch = (char)std::tolower((unsigned char)ch); return s; }
    void Ripartenza() {
        eroe = Mob{}; eroe.i = tana; eroe.j = 0; eroe.d = -1; eroe.p = 0;
        dirX = 1; faccia = 1;
        semeStato = 0; semeT = 0; scia.clear();
        tSpawn = 2.4f; tInvuln = 1.2f;
    }

    void Punti(int p, Vector2 dove, Color c) {
        if (p <= 0) return;
        punteggio += p;
        testi.push_back({ dove, "+" + std::to_string(p), 1.0f, c });
        while (punteggio >= prossimaVita) {
            vite++; Suona("fr_vita");
            testi.push_back({ { dove.x, dove.y - 50 }, "VITA IN PIU'!", 1.6f, Hex(0x7aff9a) });
            prossimaVita += std::max(1000, IntDi(Gen(), "vitaOgni", 30000));
        }
    }
    int Alive() const { int n = 0; for (auto& e : nemici) if (e.stato < 2) n++; return n; }
    int FruttiRimasti() const { int n = 0; for (auto f : frutto) n += f; return n; }

    // ---- Nocciola ----
    float VelEroe() const { return std::max(1.0f, NumDi(Gen(), "velocita", 3.3f)); }
    void Arriva(int i, int j) {
        scavo[Id(i, j)] = 1;
        Vector2 p = { Px((float)i), Py((float)j) };
        if (frutto[Id(i, j)]) {
            frutto[Id(i, j)] = 0;
            Suona("fr_frutto", 0.8f);
            fila = (tempo - tUltimoFrutto < 0.9f) ? fila + 1 : 1;
            tUltimoFrutto = tempo;
            Punti(IntDi(Gen(), "puntiFrutto", 50), { p.x, p.y - 40 }, Hex(0xffe066));
            part.Esplosione(p, Hex(0xff8aa0), 8, 220, 4, 0.4f);
            if (fila >= 8) { fila = 0; Suona("fr_fila"); Punti(IntDi(Gen(), "puntiFila", 500), { p.x, p.y - 90 }, Hex(0x7affe0)); testi.push_back({ { p.x, p.y - 130 }, "8 DI FILA!", 1.4f, Hex(0x7affe0) }); }
            if (!mieleUsato && !miele && IntDi(Liv(), "miele", 1) && FruttiRimasti() * 2 <= fruttiTotali) {
                miele = true; Suona("fr_miele", 0.7f);
                testi.push_back({ { Px((float)ceppoI), Py((float)ceppoJ) - 90 }, "IL MIELE!", 1.6f, Hex(0xffd23a) });
            }
            if (FruttiRimasti() == 0) { IniziaFesta(); return; }
        }
        for (auto& w : pesi) if (w.stato == 3 && w.i == i && w.j == j) {
            w.stato = 4; Suona("fr_rotto"); Rompi(p, 7, 260);
            Punti(IntDi(Gen(), "puntiRotto", 500), { p.x, p.y - 50 }, Hex(0xffb0d0));
        }
        if (miele && i == ceppoI && j == ceppoJ) {
            miele = false; mieleUsato = true;
            Suona("fr_ape");
            Punti(IntDi(Gen(), "puntiMiele", 1000), { p.x, p.y - 50 }, Hex(0xffd23a));
            testi.push_back({ { p.x, p.y - 110 }, "ARRIVA L'APE REGINA!", 1.8f, Hex(0xffd23a) });
            Ape a; a.regina = true; a.p = { (float)ceppoI, (float)ceppoJ - 0.6f }; api.push_back(a);
            for (int s = -1; s <= 1; s += 2) { Ape b; b.p = { (float)ceppoI + s * 0.8f, (float)ceppoJ - 0.4f }; b.t = s * 1.5f; api.push_back(b); }
        }
    }
    void MuoviEroe(float dt, int want) {
        Mob& m = eroe;
        if (m.d >= 0) {
            if (want >= 0 && want == (m.d + 2) % 4) m.Inverti();
            bool terra = !Aperta(m.i, m.j, m.d);
            float v = VelEroe() * (terra ? 0.7f : 1.0f);
            m.p += v * dt;
            tPasso += dt * (terra ? 8 : 6);
            if (terra && Vis() < 0.25f) {
                Vector2 q = { Px(m.X()) + DX[m.d] * 40.0f, Py(m.Y()) + DY[m.d] * 40.0f };
                part.Aggiungi({ q, { Vis(-120, 120), Vis(-200, -40) }, 0.5f, 0.5f, Vis(3, 7), ColoreDi(Liv(), "terra", Hex(0x8a5a32)), 0.96f, 600, false });
                if (Vis() < 0.3f) Suona("fr_scava", 0.35f);
            }
            if (m.p >= 1) {
                int ni = m.i + DX[m.d], nj = m.j + DY[m.d];
                Apri(m.i, m.j, m.d);
                m.i = ni; m.j = nj; m.p = 0; m.d = -1;
                Arriva(ni, nj);
            }
            return;
        }
        if (want < 0) return;
        faccia = want;
        if (DX[want]) dirX = DX[want];
        int ni = m.i + DX[want], nj = m.j + DY[want];
        if (!Dentro(ni, nj)) return;
        int pk = PesoIn(ni, nj);
        if (pk >= 0) {
            if (DY[want] != 0 || pesi[pk].stato != 0) return;
            int bi = ni + DX[want];
            if (!Dentro(bi, nj) || PesoIn(bi, nj) >= 0) return;
            for (auto& e : nemici) if (e.stato < 2 && e.m.CellaI() == bi && e.m.CellaJ() == nj) return;
            pesi[pk].i = bi; pesi[pk].spx = (float)-DX[want];
            Suona("fr_spinge", 0.6f);
        }
        m.d = want; m.p = 0;
    }

    // ---- il seme rimbalzino ----
    float VelSeme() const { return std::max(2.0f, NumDi(Gen(), "velocitaSeme", 9)); }
    bool NemicoRaggiungibile(int i, int j, int& primo) const {
        // il primo passo verso il nemico (o l'ape) piu' vicino, nelle gallerie
        std::vector<int> d;
        Distanze(i, j, d);
        int best = 9999, bi = -1, bj = -1;
        for (auto& e : nemici) if (e.stato == 1) { int c = Id(e.m.CellaI(), e.m.CellaJ()); if (d[c] < best) { best = d[c]; bi = e.m.CellaI(); bj = e.m.CellaJ(); } }
        for (auto& a : api) if (!a.via && a.stato == 0) { int ai = (int)std::lround(a.p.x), aj = (int)std::lround(a.p.y); if (Dentro(ai, aj) && d[Id(ai, aj)] < best) { best = d[Id(ai, aj)]; bi = ai; bj = aj; } }
        if (bi < 0 || best == 0 || best > 10) return false;
        // risale dal nemico verso (i, j)
        std::vector<int> dn; Distanze(bi, bj, dn);
        primo = -1; int bd = 9999;
        for (int k = 0; k < 4; k++) if (Aperta(i, j, k)) { int ni = i + DX[k], nj = j + DY[k]; if (dn[Id(ni, nj)] < bd) { bd = dn[Id(ni, nj)]; primo = k; } }
        return primo >= 0;
    }
    void LanciaSeme() {
        if (semeStato != 0) return;
        int ci = eroe.CellaI(), cj = eroe.CellaJ();
        int d = -1;
        if (Aperta(ci, cj, faccia)) d = faccia;
        else { int pr; if (NemicoRaggiungibile(ci, cj, pr)) d = pr; else for (int k = 0; k < 4; k++) if (Aperta(ci, cj, k)) { d = k; break; } }
        semeM = Mob{}; semeM.i = ci; semeM.j = cj; semeM.d = d; semeM.p = 0;
        semeT = 0; scia.clear();
        Suona("fr_seme");
        regista.Sparo();
        if (d < 0) { semeStato = 3; semeLibero = { (float)ci, (float)cj }; return; }
        semeStato = 1;
    }
    void AggiornaSeme(float dt) {
        if (semeStato == 2) {
            semeT -= dt;
            if (semeT <= 0) { semeStato = 0; Suona("fr_ricresce", 0.6f); testi.push_back({ { Px(eroe.X()), Py(eroe.Y()) - 80 }, "SEME PRONTO", 0.9f, Hex(0x9be07a) }); }
            return;
        }
        if (semeStato == 3) {
            Vector2 meta = { eroe.X(), eroe.Y() };
            Vector2 dd = Vector2Subtract(meta, semeLibero);
            float l = Vector2Length(dd), v = VelSeme() * 1.3f * dt;
            if (l <= v) { semeStato = 0; scia.clear(); return; }
            semeLibero = Vector2Add(semeLibero, Vector2Scale(dd, v / l));
            scia.push_back({ Px(semeLibero.x), Py(semeLibero.y) });
            if (scia.size() > 12) scia.erase(scia.begin());
            return;
        }
        if (semeStato != 1) return;
        semeT += dt;
        float resta = VelSeme() * dt;
        for (int giro = 0; giro < 4 && resta > 0; giro++) {
            if (semeM.d < 0) break;
            float passo = std::min(resta, 1 - semeM.p);
            semeM.p += passo; resta -= passo;
            if (semeM.p >= 1) {
                semeM.i += DX[semeM.d]; semeM.j += DY[semeM.d]; semeM.p = 0;
                int vecchia = semeM.d, pr;
                if (NemicoRaggiungibile(semeM.i, semeM.j, pr)) semeM.d = pr;
                else if (Aperta(semeM.i, semeM.j, vecchia)) semeM.d = vecchia;
                else {
                    std::vector<int> op;
                    for (int k = 0; k < 4; k++) if (k != (vecchia + 2) % 4 && Aperta(semeM.i, semeM.j, k)) op.push_back(k);
                    if (!op.empty()) semeM.d = op[caso.I(0, (int)op.size() - 1)];
                    else semeM.d = (vecchia + 2) % 4;
                    Suona("fr_rimbalzo", 0.4f);
                    part.Esplosione({ Px((float)semeM.i), Py((float)semeM.j) }, Hex(0xffe066), 5, 160, 3, 0.3f);
                }
            }
        }
        scia.push_back({ Px(semeM.X()), Py(semeM.Y()) });
        if (scia.size() > 12) scia.erase(scia.begin());
        // colpisce?
        Vector2 sp = { semeM.X(), semeM.Y() };
        for (auto& e : nemici) {
            if (e.stato != 1) continue;
            if (Vector2Distance(sp, { e.m.X(), e.m.Y() }) < 0.55f) { Sconfitto(e, false); SemePerso(sp); return; }
        }
        for (auto& a : api) {
            if (a.via || a.stato != 0) continue;
            if (Vector2Distance(sp, a.p) < 0.6f) { ApeSconfitta(a); SemePerso(sp); return; }
        }
        if (semeT > NumDi(Gen(), "durataSeme", 3.2f)) { semeStato = 3; semeLibero = sp; }
    }
    // il seme ricresce piu' lentamente andando avanti nei livelli (e se il regista vede che si gioca bene)
    float TempoRicrescita() const { return std::max(0.0f, NumDi(Gen(), "ricrescita", 2.5f)) * (1 + 0.06f * livello) * (0.85f + 0.15f * regista.sfida); }
    void SemePerso(Vector2 sp) {
        regista.Bersaglio();
        semeStato = 2; semeT = TempoRicrescita();
        part.Esplosione({ Px(sp.x), Py(sp.y) }, Hex(0xfff0a0), 18, 360, 5, 0.5f);
        scia.clear();
    }

    // ---- nemici ----
    float VelNemico(int k) const { return 2.3f * std::max(0.2f, NumDi(NemJ(k), "velocita", 100) / 100.0f) * std::max(0.3f, NumDi(Liv(), "velocita", 1.0f)) * (0.85f + 0.15f * regista.sfida); }
    void Esce() {
        int max = std::max(1, IntDi(Liv(), "inCampo", 3));
        if (Alive() >= max || daBruchi + daRuspini <= 0) return;
        // il ceppo e' occupato?
        for (auto& e : nemici) if (e.stato < 2 && e.m.CellaI() == ceppoI && e.m.CellaJ() == ceppoJ) return;
        Nemico n;
        int tot = daBruchi + daRuspini;
        n.tipo = (daRuspini > 0 && caso.F() * tot < daRuspini) ? 1 : 0;
        if (n.tipo) daRuspini--; else daBruchi--;
        n.m.i = ceppoI; n.m.j = ceppoJ; n.m.d = -1;
        n.stato = 0; n.tStato = 0.7f;
        n.fiore = n.tipo == 0 && caso.F() * 100 < NumDi(Liv(), "fiori", 25);
        n.pazienza = 0; n.t = caso.F(0, 5);
        nemici.push_back(n);
        Suona("fr_esce", 0.5f);
    }
    bool Scava(const Nemico& n) const { return n.tipo == 1 || n.rabbia > 0; }
    bool Libera(int i, int j) const { return Dentro(i, j) && PesoIn(i, j) < 0; }
    // quanto e' rischiosa una casella: sotto a un peso che traballa o cade, o sulla strada del seme
    int Pericolo(int i, int j) const {
        if (Astuzia() <= 0) return 0;
        int r = 0; for (auto& w : pesi) if ((w.stato == 1 || w.stato == 2) && w.i == i && j > w.j) { bool sotto = true; for (int y = w.j + 1; y <= j; y++) if (!scavo[Id(i, y)]) sotto = false; if (sotto) r += (int)(14 * Astuzia()); }
        if (semeStato == 1 && semeM.d >= 0) for (int q = 0; q < 4; q++) if (semeM.i + DX[semeM.d] * q == i && semeM.j + DY[semeM.d] * q == j) r += (int)(5 * Astuzia());
        return r;
    }
    void Decidi(Nemico& n, const std::vector<int>& distEroe) {
        int i = n.m.i, j = n.m.j, indietro = n.m.d >= 0 ? (n.m.d + 2) % 4 : -1;
        int ultima = n.dirX;   // non usato per la scelta
        (void)ultima;
        std::vector<int> op;
        bool scava = Scava(n);
        for (int k = 0; k < 4; k++) {
            int ni = i + DX[k], nj = j + DY[k];
            if (!Libera(ni, nj)) continue;
            if (!scava && !Aperta(i, j, k)) continue;
            op.push_back(k);
        }
        n.m.d = -1;
        if (op.empty()) return;
        int scelta = -1;
        float casuale = 0.18f / std::max(0.6f, regista.sfida);
        if (scava) {
            float ex = eroe.X(), ey = eroe.Y();
            float best = 1e9f;
            for (int k : op) {
                if (k == indietro && op.size() > 1) continue;
                float dd = std::fabs(i + DX[k] - ex) + std::fabs(j + DY[k] - ey) + (Aperta(i, j, k) ? -0.3f : 0) + Pericolo(i + DX[k], j + DY[k]) + caso.F(0, 0.5f);
                if (dd < best) { best = dd; scelta = k; }
            }
        } else {
            // ognuno caccia a modo suo: chi segue la pista, chi taglia la strada davanti a Nocciola
            std::vector<int> avanti; bool taglia = Astuzia() > 0 && ((int)(&n - nemici.data()) % 2 == 1) && eroe.d >= 0 && distEroe[Id(i, j)] > 3 && distEroe[Id(i, j)] < 9999;
            if (taglia) { int ai = eroe.CellaI(), aj = eroe.CellaJ(); for (int q = 0; q < 4; q++) if (Dentro(ai + DX[eroe.d], aj + DY[eroe.d]) && Aperta(ai, aj, eroe.d)) { ai += DX[eroe.d]; aj += DY[eroe.d]; } Distanze(ai, aj, avanti); }
            int best = 9999;
            for (int k : op) { int dd = (taglia ? avanti : distEroe)[Id(i + DX[k], j + DY[k])]; if (dd < 9999) dd += Pericolo(i + DX[k], j + DY[k]); if (dd < best || (dd == best && caso.P(0.5f))) { best = dd; scelta = k; } }
            if (best >= 9999) {
                // non sa dove sia Nocciola: gira a caso (evita di tornare indietro)
                std::vector<int> av; for (int k : op) if (k != indietro) av.push_back(k);
                if (av.empty()) av = op;
                scelta = av[caso.I(0, (int)av.size() - 1)];
            } else if (caso.P(casuale)) {
                std::vector<int> av; for (int k : op) if (k != indietro) av.push_back(k);
                if (!av.empty()) scelta = av[caso.I(0, (int)av.size() - 1)];
            }
        }
        if (scelta < 0) scelta = op[0];
        n.m.d = scelta; n.m.p = 0;
        if (DX[scelta]) n.dirX = DX[scelta];
    }
    void Sconfitto(Nemico& e, bool schiacciato) {
        if (e.stato >= 2) return;
        e.stato = 2; e.tStato = schiacciato ? 1.0f : 0.6f; e.schiacciato = schiacciato;
        sconfitti++;
        Vector2 p = { Px(e.m.X()), Py(e.m.Y()) };
        if (!schiacciato) {
            Suona("fr_preso");
            Punti(IntDi(NemJ(e.tipo), "punti", e.tipo ? 800 : 500), { p.x, p.y - 50 }, Hex(0xffe066));
            part.Esplosione(p, e.tipo ? Hex(0x8fd0ff) : Hex(0xc6f27a), 20, 360, 5, 0.6f);
        }
        if (e.fiore) {
            e.fiore = false; petali++;
            Suona("fr_petalo");
            testi.push_back({ { p.x, p.y - 100 }, "PETALO " + std::to_string(petali) + "/" + std::to_string(PetaliVita()), 1.4f, Hex(0xffb6d8) });
            if (petali >= PetaliVita()) {
                petali = 0; vite++; Suona("fr_vita");
                testi.push_back({ { p.x, p.y - 150 }, "UNA VITA IN PIU'!", 1.8f, Hex(0xff8cc6) });
            }
        }
        if (sconfitti >= totNemici && daBruchi + daRuspini == 0 && FruttiRimasti() > 0 && fase == GIOCA) {
            testi.push_back({ { 960, 500 }, "TUTTI I BRUCHI FERMATI!", 2.0f, Hex(0x7affe0) });
            IniziaFesta();
        }
    }
    int PetaliVita() const { return std::max(1, IntDi(Gen(), "petaliVita", 7)); }
    void ApeSconfitta(Ape& a) {
        if (a.stato) return;
        a.stato = 1; a.tStato = 0.8f;
        Vector2 p = { Px(a.p.x), Py(a.p.y) };
        Suona("fr_preso");
        Punti(IntDi(NemJ(a.regina ? 2 : 3), "punti", a.regina ? 4000 : 1000), { p.x, p.y - 50 }, Hex(0xffd23a));
        part.Esplosione(p, Hex(0xffd23a), 26, 400, 5, 0.7f);
    }
    void AggiornaNemici(float dt) {
        std::vector<int> distEroe;
        Distanze(eroe.CellaI(), eroe.CellaJ(), distEroe);
        float pazienza = NumDi(NemJ(0), "pazienza", 7) / std::max(0.6f, regista.sfida);
        for (auto& n : nemici) {
            n.t += dt;
            if (n.stato == 2) { n.tStato -= dt; if (n.tStato <= 0) n.via = true; continue; }
            if (n.stato == 0) { n.tStato -= dt; if (n.tStato <= 0) n.stato = 1; continue; }
            if (n.rabbia > 0) n.rabbia -= dt;
            if (n.tipo == 0 && n.rabbia <= 0) {
                if (distEroe[Id(n.m.CellaI(), n.m.CellaJ())] >= 9999) n.pazienza += dt; else n.pazienza = std::max(0.0f, n.pazienza - dt * 2);
                if (n.pazienza > pazienza) {
                    n.pazienza = 0; n.rabbia = 5; Suona("fr_rabbia", 0.6f);
                    testi.push_back({ { Px(n.m.X()), Py(n.m.Y()) - 70 }, "GRRR!", 1.0f, Hex(0xff8a5a) });
                }
            }
            if (n.m.d < 0) { Decidi(n, distEroe); if (n.m.d < 0) continue; }
            // la casella davanti si e' riempita con un peso? torna indietro
            int ni = n.m.i + DX[n.m.d], nj = n.m.j + DY[n.m.d];
            if (PesoIn(ni, nj) >= 0) { n.m.Inverti(); continue; }
            bool terra = !Aperta(n.m.i, n.m.j, n.m.d);
            if (terra && !Scava(n)) { n.m.Inverti(); continue; }
            float v = VelNemico(n.tipo) * (terra ? 0.55f : 1.0f);
            n.m.p += v * dt;
            if (terra && Vis() < 0.15f) part.Aggiungi({ { Px(n.m.X()) + DX[n.m.d] * 40.0f, Py(n.m.Y()) + DY[n.m.d] * 40.0f }, { Vis(-100, 100), Vis(-160, -40) }, 0.5f, 0.5f, Vis(3, 6), ColoreDi(Liv(), "terra", Hex(0x8a5a32)), 0.96f, 600, false });
            if (n.m.p >= 1) {
                if (terra) Apri(n.m.i, n.m.j, n.m.d);
                n.m.i = ni; n.m.j = nj; n.m.p = 0;
                Decidi(n, distEroe);
            }
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
        // le api volano attraverso la terra verso Nocciola
        for (auto& a : api) {
            a.t += dt;
            if (a.stato) { a.tStato -= dt; if (a.tStato <= 0) a.via = true; continue; }
            Vector2 meta = { eroe.X(), eroe.Y() };
            Vector2 d = Vector2Subtract(meta, a.p);
            float l = std::max(0.001f, Vector2Length(d));
            float v = (a.regina ? 1.25f : 1.6f) * std::max(0.2f, NumDi(NemJ(a.regina ? 2 : 3), "velocita", a.regina ? 70 : 90) / 80.0f) * (0.85f + 0.15f * regista.sfida);
            Vector2 n = { -d.y / l, d.x / l };
            float ondula = a.regina ? 0.3f : 0.9f;
            a.p.x += (d.x / l * v + n.x * std::sin(a.t * 3) * ondula) * dt;
            a.p.y += (d.y / l * v + n.y * std::sin(a.t * 3) * ondula) * dt;
            a.p.x = std::max(-0.3f, std::min(COLS - 0.7f, a.p.x)); a.p.y = std::max(-0.3f, std::min(RIGHE - 0.7f, a.p.y));
            a.dirX = d.x >= 0 ? 1 : -1;
        }
        api.erase(std::remove_if(api.begin(), api.end(), [](const Ape& a) { return a.via; }), api.end());
    }

    // ---- i pesi ----
    void Rompi(Vector2 p, int quanti, float forza) { for (int k = 0; k < quanti; k++) pezzi.push_back({ { p.x + Vis(-24, 24), p.y + Vis(-10, 20) }, { Vis(-forza, forza), Vis(-forza * 1.2f, -40) }, Vis(0, 360), Vis(-700, 700), 0, Vis(1.4f, 2.6f), Vis(16, 32), TipoPeso() }); }
    void AggiornaPezzi(float dt) {
        for (auto& q : pezzi) {
            q.t += dt; q.v.y += 1100 * dt; q.p.x += q.v.x * dt; q.p.y += q.v.y * dt; q.a += q.w * dt; int i = (int)std::floor((q.p.x - GX) / CELLA), j = (int)std::floor((q.p.y - GY) / CELLA);
            if (!Dentro(i, j)) continue;
            bool sotto = j + 1 < RIGHE && scavo[Id(i, j)] && ev[Id(i, j)]; float fondo = Py((float)j) + 38 - q.lato * 0.2f;
            if (!sotto && q.p.y > fondo && q.v.y > 0) { q.p.y = fondo; q.v.y *= -0.42f; q.v.x *= 0.72f; q.w *= 0.6f; if (std::fabs(q.v.y) < 40) q.v.y = 0; }
            float dx = q.p.x - Px((float)i); bool muro = dx > 34 ? !(i + 1 < COLS && eh[Id(i, j)]) : dx < -34 ? !(i > 0 && eh[Id(i - 1, j)]) : false; if (muro && dx * q.v.x > 0) q.v.x *= -0.5f;
        }
        pezzi.erase(std::remove_if(pezzi.begin(), pezzi.end(), [](const Pezzo& q) { return q.t >= q.durata; }), pezzi.end());
    }
    void AggiornaPesi(float dt) {
        AggiornaPezzi(dt);
        for (auto& w : pesi) {
            if (w.spx != 0) { float v = VelEroe() * dt; if (std::fabs(w.spx) <= v) w.spx = 0; else w.spx -= (w.spx > 0 ? v : -v); }
            if (w.stato == 0) {
                if (w.j + 1 < RIGHE && scavo[Id(w.i, w.j + 1)] && PesoIn(w.i, w.j + 1) < 0 && w.spx == 0) { w.stato = 1; w.t = 0.85f; Suona("fr_traballa", 0.6f); }
            } else if (w.stato == 1) {
                w.t -= dt;
                if (w.t <= 0) { w.stato = 2; w.vy = 0; w.yf = 0; w.caduti = 0; w.colpiti = 0; Suona("fr_cade", 0.7f); }
            } else if (w.stato == 2) {
                w.vy = std::min(9.0f, w.vy + 26 * dt);
                w.yf += w.vy * dt;
                bool fermo = false;
                while (w.yf >= 1) {
                    w.yf -= 1; w.j++; w.caduti++;
                    scavo[Id(w.i, w.j)] = 1; ev[Id(w.i, w.j - 1)] = 1;
                    if (w.j + 1 >= RIGHE || !scavo[Id(w.i, w.j + 1)] || PesoIn(w.i, w.j + 1) >= 0) { fermo = true; break; }
                }
                // schiaccia chi sta sotto
                float wy = w.j + w.yf;
                for (auto& e : nemici) {
                    if (e.stato != 1) continue;
                    float ex = e.m.X(), ey = e.m.Y();
                    if (std::fabs(ex - w.i) < 0.6f && ey - wy > -0.2f && ey - wy < 0.9f) { Sconfitto(e, true); w.colpiti++; }
                }
                for (auto& a : api) if (!a.stato && std::fabs(a.p.x - w.i) < 0.6f && a.p.y - wy > -0.2f && a.p.y - wy < 0.9f) ApeSconfitta(a);
                if (fase == GIOCA && tInvuln <= 0) {
                    float ex = eroe.X(), ey = eroe.Y();
                    if (std::fabs(ex - w.i) < 0.55f && ey - wy > 0.1f && ey - wy < 0.8f) { Morte(true); }
                }
                if (fermo) {
                    w.yf = 0;
                    Vector2 p = { Px((float)w.i), Py((float)w.j) };
                    tScosse = std::max(tScosse, 0.2f);
                    part.Esplosione({ p.x, p.y + 30 }, ColoreDi(Liv(), "terra", Hex(0x8a5a32)), 14, 260, 6, 0.5f);
                    if (w.colpiti > 0) {
                        Suona("fr_schiaccia");
                        int pt = IntDi(Gen(), "puntiSchiaccia", 1000) * (1 << std::min(4, w.colpiti - 1));
                        Punti(pt, { p.x, p.y - 60 }, Hex(0xffe066));
                        if (w.colpiti >= 2) testi.push_back({ { p.x, p.y - 120 }, w.colpiti == 2 ? "DUE IN UN COLPO!" : "TANTI IN UN COLPO!", 1.6f, Hex(0xfff1d6) });
                    }
                    if (w.caduti >= 2) { w.stato = 3; w.t = 9; Rompi(p, 12, 330); }
                    else w.stato = 0;
                }
            } else if (w.stato == 3) {
                w.t -= dt;
                if (w.t <= 0) w.stato = 4;
            }
        }
        pesi.erase(std::remove_if(pesi.begin(), pesi.end(), [](const Peso& w) { return w.stato == 4; }), pesi.end());
    }

    // ---- fine livello, colpi ----
    void IniziaFesta() {
        if (fase == FESTA) return;
        fase = FESTA; tFase = 0;
        for (auto& n : nemici) if (n.stato < 2) part.Esplosione({ Px(n.m.X()), Py(n.m.Y()) }, Hex(0xffffff), 10, 260, 4, 0.5f);
        nemici.clear(); api.clear();
        Suona("fr_festa");
        SuonaMusica(BranoDi(TestoDi(Gen(), "musicaFesta", "Nocciola - Festa")));
        scritta = FruttiRimasti() == 0 ? "FRUTTETO SALVATO!" : "BRUCHI FERMATI!"; sottoScritta = ""; tScritta = 2.6f;
        regista.TappaFinita(tLivello, 40 + fruttiTotali * 1.5f);
        int bonus = IntDi(Liv(), "bonus", 1000);
        bonusMostrato = bonus;
        Punti(bonus, { 960, 420 }, Hex(0xffe066));
    }
    void Morte(bool schiacciata) {
        if (fase != GIOCA) return;
        regista.VitaPersa();
        fase = COLPITA; tFase = 0;
        Suona("fr_colpita"); tScosse = 0.4f;
        Vector2 p = { Px(eroe.X()), Py(eroe.Y()) };
        part.Esplosione(p, Hex(0xf3dfb9), 26, 380, 6, 0.7f);
        testi.push_back({ { p.x, p.y - 80 }, schiacciata ? "SPLAT!" : "AHIA!", 1.4f, Hex(0xff9a7a) });
    }
    void DopoMorte() {
        vite--;
        // i nemici in giro tornano nel ceppo
        for (auto& n : nemici) if (n.stato < 2) { if (n.tipo) daRuspini++; else daBruchi++; }
        nemici.clear(); api.clear();
        for (auto& w : pesi) if (w.stato == 1) { w.stato = 0; }
        if (vite <= 0) {
            finito = true; ScriviRecord();
            scritta = "PARTITA FINITA"; sottoScritta = "Punteggio " + std::to_string(punteggio); tScritta = 99;
            return;
        }
        Ripartenza();
        fase = ENTRA; tFase = 0;
    }

    // ---- comandi ----
    int DirezioneDaPad(const Pad& pad) const {
        if (pad.clic) {
            float dx = pad.mouse.x - Px(eroe.X()), dy = pad.mouse.y - Py(eroe.Y());
            if (std::fabs(dx) + std::fabs(dy) > 30) return std::fabs(dx) > std::fabs(dy) ? (dx > 0 ? 0 : 2) : (dy > 0 ? 1 : 3);
        }
        float ax = pad.x, ay = pad.y;
        if (std::fabs(ax) < 0.35f && std::fabs(ay) < 0.35f) return -1;
        // con due direzioni insieme: prima quella nuova (per girare agli incroci)
        bool hx = std::fabs(ax) >= 0.35f, hy = std::fabs(ay) >= 0.35f;
        if (hx && hy) {
            int dh = ax > 0 ? 0 : 2, dv = ay > 0 ? 1 : 3;
            if (eroe.d == 0 || eroe.d == 2) return eroe.p < 0.02f ? dv : eroe.d == dh ? dh : dh;
            return eroe.p < 0.02f ? dh : dv;
        }
        if (hx) return ax > 0 ? 0 : 2;
        return ay > 0 ? 1 : 3;
    }

    void Aggiorna(float dt, const Pad& pad) override {
        tempo += dt;
        part.Aggiorna(dt);
        for (auto& t : testi) { t.vita -= dt; t.p.y -= 60 * dt; }
        testi.erase(std::remove_if(testi.begin(), testi.end(), [](const Testo& t) { return t.vita <= 0; }), testi.end());
        tScritta -= dt; tScosse -= dt;
        if (finito) return;
        tFase += dt;
        regista.Osserva(dt, Px(eroe.X()) / 1920.0f, Py(eroe.Y()) / 1080.0f, pad.fuoco);
        if (fase == ENTRA) { if (tFase > 1.0f) { fase = GIOCA; tInvuln = 1.0f; Arriva(eroe.i, eroe.j); } return; }
        if (fase == FESTA) {
            if (tFase > 3.0f) {
                if (livello + 1 >= NLivelli()) {
                    finito = vinto = true; ScriviRecord();
                    scritta = TestoDi(Gen(), "fine", "IL FRUTTETO E' SALVO! GRAZIE, NOCCIOLA!"); sottoScritta = "Punteggio " + std::to_string(punteggio); tScritta = 99;
                    return;
                }
                livello++;
                IniziaLivello();
            }
            return;
        }
        if (fase == COLPITA) { if (tFase > 1.8f) DopoMorte(); return; }

        // ---- in gioco ----
        tLivello += dt;
        tInvuln -= dt;
        tSpawn -= dt * (0.75f + 0.25f * regista.sfida);
        if (tSpawn <= 0) { Esce(); tSpawn = std::max(0.5f, NumDi(Liv(), "ogni", 4)) * caso.F(0.8f, 1.2f); }
        int want = DirezioneDaPad(pad);
        MuoviEroe(dt, want);
        if (fase != GIOCA) return;
        if ((pad.fuocoP && !pad.clicP) || pad.clicDxP || pad.bombaP) LanciaSeme();  // il clic sinistro serve a muoversi
        AggiornaSeme(dt);
        AggiornaPesi(dt);
        if (fase != GIOCA) return;
        AggiornaNemici(dt);
        if (fase != GIOCA) return;
        // contatti
        if (tInvuln <= 0) {
            Vector2 e = { eroe.X(), eroe.Y() };
            for (auto& n : nemici) if (n.stato == 1 && Vector2Distance(e, { n.m.X(), n.m.Y() }) < 0.55f) { Morte(false); return; }
            for (auto& a : api) if (!a.stato && Vector2Distance(e, a.p) < 0.55f) { Morte(false); return; }
        }
    }

    // ======================= PILOTA AUTOMATICO =======================
    Pad Automatico() override {
        Pad p;
        if (fase != GIOCA) return p;
        const int NC = COLS * RIGHE;
        std::vector<float> rischio(NC, 0.0f);
        auto Rischia = [&](int i, int j, float v) { if (Dentro(i, j)) rischio[Id(i, j)] += v; };
        int ei = eroe.CellaI(), ej = eroe.CellaJ();
        int nemiciVicini = 0;
        for (auto& n : nemici) {
            if (n.stato == 2) continue;
            int a = n.m.CellaI(), b = n.m.CellaJ();
            if (Scava(n)) {
                for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) { int md = std::abs(di) + std::abs(dj); if (md <= 2) Rischia(a + di, b + dj, md == 0 ? 30.0f : md == 1 ? 14.0f : 4.0f); }
            } else {
                std::vector<int> d; Distanze(a, b, d);
                for (int c = 0; c < NC; c++) if (d[c] <= 3) rischio[c] += d[c] == 0 ? 30.0f : d[c] == 1 ? 14.0f : d[c] == 2 ? 6.0f : 2.0f;
                if (n.m.d >= 0) Rischia(n.m.i + DX[n.m.d], n.m.j + DY[n.m.d], 20);
            }
            if (std::abs(a - ei) + std::abs(b - ej) <= 3) nemiciVicini++;
        }
        for (auto& a : api) { if (a.stato) continue; int ai = (int)std::lround(a.p.x), aj = (int)std::lround(a.p.y); for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) { int md = std::abs(di) + std::abs(dj); if (md <= 2) Rischia(ai + di, aj + dj, md == 0 ? 30.0f : md == 1 ? 14.0f : 4.0f); } }
        for (auto& w : pesi) {
            if (w.stato == 1 || w.stato == 2) { for (int j = w.j + 1; j < RIGHE; j++) { Rischia(w.i, j, 40); if (!scavo[Id(w.i, j)]) break; } }
            if (w.stato == 0 && w.j + 1 < RIGHE && !scavo[Id(w.i, w.j + 1)]) Rischia(w.i, w.j + 1, 8);
        }
        // seme: se c'e' un nemico raggiungibile nelle gallerie, lancia
        int pr;
        if (semeStato == 0 && (NemicoRaggiungibile(ei, ej, pr) || nemiciVicini > 0)) p.fuocoP = p.fuoco = true;
        // distanza da ogni casella al frutto piu' vicino (Dijkstra semplice, la terra costa di piu')
        std::vector<float> dist(NC, 1e9f);
        std::vector<int> fila;
        for (int c = 0; c < NC; c++) if (frutto[c]) { dist[c] = 0; fila.push_back(c); }
        for (auto& w : pesi) if (w.stato == 3) { dist[Id(w.i, w.j)] = -2; fila.push_back(Id(w.i, w.j)); }
        if (miele) { dist[Id(ceppoI, ceppoJ)] = 1; fila.push_back(Id(ceppoI, ceppoJ)); }
        for (int giro = 0; giro < 60 && !fila.empty(); giro++) {
            std::vector<int> nuova;
            for (int c : fila) {
                int i = c % COLS, j = c / COLS;
                for (int k = 0; k < 4; k++) {
                    int ni = i + DX[k], nj = j + DY[k];
                    if (!Dentro(ni, nj) || PesoIn(ni, nj) >= 0) continue;
                    int n = Id(ni, nj);
                    float costo = (Aperta(i, j, k) ? 1.0f : 1.45f) + rischio[n] * 0.35f;
                    if (dist[c] + costo < dist[n]) { dist[n] = dist[c] + costo; nuova.push_back(n); }
                }
            }
            fila = nuova;
        }
        auto Valore = [&](int k) -> float {
            int ni = eroe.i + DX[k], nj = eroe.j + DY[k];
            if (eroe.d >= 0) { ni = eroe.i + DX[k]; nj = eroe.j + DY[k]; }
            if (!Dentro(ni, nj) || PesoIn(ni, nj) >= 0) return -1e9f;
            return -dist[Id(ni, nj)] * 2 - rischio[Id(ni, nj)] * 1.2f;
        };
        int scelta = -1; float best = -1e9f;
        if (eroe.d < 0) {
            float qui = -dist[Id(eroe.i, eroe.j)] * 2 - rischio[Id(eroe.i, eroe.j)] * 1.2f;
            for (int k = 0; k < 4; k++) { float v = Valore(k) + caso.F(0, 0.2f); if (v > best) { best = v; scelta = k; } }
            if (scelta >= 0 && best < qui - 6 && rischio[Id(eroe.i, eroe.j)] < 10) scelta = -1;   // meglio aspettare
        } else {
            // a meta' strada: va avanti o torna indietro
            int avanti = eroe.d, dietro = (eroe.d + 2) % 4;
            int ai = eroe.i + DX[avanti], aj = eroe.j + DY[avanti];
            float va = -dist[Id(ai, aj)] * 2 - rischio[Id(ai, aj)] * 1.2f;
            float vd = -dist[Id(eroe.i, eroe.j)] * 2 - rischio[Id(eroe.i, eroe.j)] * 1.2f;
            scelta = (vd > va + 8) ? dietro : avanti;
        }
        if (scelta >= 0) { p.x = (float)DX[scelta]; p.y = (float)DY[scelta]; }
        return p;
    }

    // ======================= DISEGNO =======================
    void Segmento(Vector2 a, Vector2 b, float w, Color c) { DrawLineEx(a, b, w, c); DrawCircleV(a, w / 2, c); DrawCircleV(b, w / 2, c); }
    void DisegnaGallerie() {
        struct Tratto { Vector2 a, b; };
        std::vector<Tratto> tr;
        std::vector<Vector2> nodi;
        for (int j = 0; j < RIGHE; j++) for (int i = 0; i < COLS; i++) {
            if (!scavo[Id(i, j)]) continue;
            nodi.push_back({ Px((float)i), Py((float)j) });
            if (i + 1 < COLS && eh[Id(i, j)]) tr.push_back({ { Px((float)i), Py((float)j) }, { Px((float)i + 1), Py((float)j) } });
            if (j + 1 < RIGHE && ev[Id(i, j)]) tr.push_back({ { Px((float)i), Py((float)j) }, { Px((float)i), Py((float)j + 1) } });
        }
        // la galleria della tana fino al prato
        tr.push_back({ { Px((float)tana), GY - 10 }, { Px((float)tana), Py(0) } });
        // chi sta scavando adesso
        auto Scavo = [&](const Mob& m) { if (m.d >= 0 && !Aperta(m.i, m.j, m.d)) tr.push_back({ { Px((float)m.i), Py((float)m.j) }, { Px(m.X()), Py(m.Y()) } }); };
        Scavo(eroe);
        for (auto& n : nemici) if (n.stato == 1) Scavo(n.m);
        for (auto& w : pesi) if (w.stato == 2) tr.push_back({ { Px((float)w.i), Py((float)w.j) }, { Px((float)w.i), Py(w.j + w.yf) } });
        const float w = 80; Color orlo = ConAlfa(::Mescola(cPavimento, WHITE, 0.45f), 0.30f), fondo = ::Mescola(ColoreDi(Liv(), "terra", Hex(0x8a5a32)), BLACK, 0.50f);
        for (int k = 0; k < 3; k++) { float ww = k == 0 ? w + 10 : k == 1 ? w + 10 : w, dy = k == 0 ? 4.0f : 0; Color c = k == 0 ? orlo : k == 1 ? cBordo : cBuio2; for (auto& t : tr) Segmento({ t.a.x, t.a.y + dy }, { t.b.x, t.b.y + dy }, ww, c); for (auto& n : nodi) DrawRectangleRounded({ n.x - ww / 2, n.y - ww / 2 + dy, ww, ww }, 0.62f, 8, c); }
        const float m = w * 0.10f, in = w - 2 * m; auto Terra = [&](float x, float y, float l, float a) { if (l > 0 && a > 0) materia::Lastra(materia::TERRA, { x, y, l, a }, fondo, { x, y }, 0.8f, 0); };
        for (auto& t : tr) { float xa = std::min(t.a.x, t.b.x), xb = std::max(t.a.x, t.b.x), ya = std::min(t.a.y, t.b.y), yb = std::max(t.a.y, t.b.y); if (yb - ya < 1) Terra(xa - (xb - xa < CELLA - 1 ? in / 2 : 0), ya - in / 2, xb - xa + (xb - xa < CELLA - 1 ? in : 0), in); else Terra(xa - in / 2, ya, in, yb - ya + (yb - ya < CELLA - 1 ? in / 2 : 0)); }
        for (int j = 0; j < RIGHE; j++) for (int i = 0; i < COLS; i++) {
            if (!scavo[Id(i, j)]) continue;
            float x = Px((float)i), y = Py((float)j); bool de = i + 1 < COLS && eh[Id(i, j)], si = i > 0 && eh[Id(i - 1, j)], gi = j + 1 < RIGHE && ev[Id(i, j)], su = (j > 0 && ev[Id(i, j - 1)]) || (j == 0 && i == tana);
            Terra(x - in / 2, y - in / 2, in, in); float xa = x - (si ? CELLA / 2 : w / 2 - m), xb = x + (de ? CELLA / 2 : w / 2 - m);
            if (!su) DrawRectangleGradientV((int)xa, (int)(y - w / 2), (int)(xb - xa), (int)(w * 0.5f), Hex(0x000000, 185), Hex(0x000000, 0));
            if (!gi) DrawRectangleGradientV((int)xa, (int)(y + w * 0.24f), (int)(xb - xa), (int)(w * 0.26f), ConAlfa(cPavimento, 0), ConAlfa(::Mescola(cPavimento, WHITE, 0.18f), 0.8f));
            if (!si) DrawRectangleGradientH((int)(x - w / 2), (int)(y - w / 2 + m), (int)(w * 0.3f), (int)(w - 2 * m), Hex(0x000000, 165), Hex(0x000000, 0));
            if (!de) DrawRectangleGradientH((int)(x + w * 0.2f), (int)(y - w / 2 + m), (int)(w * 0.3f), (int)(w - 2 * m), Hex(0x000000, 0), Hex(0x000000, 165));
        }
    }
    static void Quadro(const Texture2D& t, float x, float y, float l, float rot, Color c, bool sx, float alto = 1) { DrawTexturePro(t, { 0, 0, sx ? -(float)t.width : (float)t.width, (float)t.height }, { x, y, l, l * alto }, { l / 2, l * alto / 2 }, rot, c); }
    void DisegnaEroe(Vector2 pos, int f, Color tinta = WHITE) {
        float h = CELLA * 1.08f;
        const char* anim = f == E_SCAVA_A || f == E_SCAVA_B ? "corsa|fermo" : f == E_COLPITO ? "colpito|fermo" : f == E_FESTA ? "vittoria|fermo" : f == E_LANCIA ? "attacco|fermo" : f == E_PASSO ? "corsa|fermo" : "fermo";
        if (DisegnaGrafica(Gen(), { pos.x, pos.y - 4 }, h, anim, tempo, dirX < 0, tinta)) return;
        const Texture2D* q = &gFermo[(int)(tempo * 3) % 4]; bool va = f == E_PASSO || f == E_SCAVA_A || f == E_SCAVA_B;
        if (f == E_PASSO) q = &gCorre[(int)(tPasso * 2.7f) % 8]; else if (f == E_SCAVA_A || f == E_SCAVA_B) q = &gScava[(int)(tPasso * 2.4f) % 8]; else if (f == E_LANCIA) q = &gLancia; else if (f == E_FESTA) q = &gFesta[(int)(tempo * 8) % 4]; else if (f == E_COLPITO) q = &gColpito;
        float rot = va && DY[faccia] ? 74.0f * DY[faccia] * dirX : 0, salto = f == E_FESTA ? std::fabs(std::sin(tempo * 6)) * 16 : 0; if (!va || !DY[faccia]) sala::OmbraATerra(pos.x, pos.y + 38, 34, 7, 0.6f);
        Quadro(*q, pos.x, pos.y - 8 - salto, 134, rot, tinta, dirX < 0, f == E_COLPITO ? 0.9f : 1);
    }
    void Disegna() override {
        PreparaLivello();
        Vector2 scossa = { 0, 0 };
        if (tScosse > 0) scossa = { Vis(-6, 6), Vis(-6, 6) };
        if (!DisegnaSfondo(Liv(), 0)) {
            DisegnaPrato(); DrawTexture(gSfondo, 0, (int)GY - 6, WHITE);
            if (Tema() == 3) for (int i = 0; i < 22; i++) { float x = sala::Hash01(i * 3 + livello) * 1920, y = GY + 60 + sala::Hash01(i * 7 + livello) * 780, l = 34 + 40 * sala::Hash01(i * 5); Quadro(gCristallo, x, y, l, 50 * (sala::Hash01(i * 13) - 0.5f), ConAlfa(WHITE, 0.85f), false); }
            DrawRectangleGradientH(0, (int)GY - 6, (int)GX - 6, 1080, Hex(0x000000, 150), Hex(0x000000, 50)); DrawRectangleGradientH((int)(GX + COLS * CELLA) + 6, (int)GY - 6, 200, 1080, Hex(0x000000, 50), Hex(0x000000, 150));
            const unsigned er[4] = { 0x5cb83c, 0xb09a3e, 0x2f6a4c, 0xe6f0fa }; materia::Ciglio(materia::ERBA, 0, 1920, GY - 6, 0, Hex(er[Tema()]), 30);
        }
        rlPushMatrix();
        rlTranslatef(scossa.x, scossa.y, 0);
        DisegnaGallerie();
        float buio = std::max(0.0f, std::min(0.9f, NumDi(Liv(), "buio", 0)));
        // il ceppo e il miele
        for (auto& f : funghi) if (!scavo[Id(f.first, f.second)]) Quadro(gFungo[(f.first + f.second) % 3], Px((float)f.first), Py((float)f.second), 84, 0, WHITE, false);
        sala::OmbraATerra(Px((float)ceppoI), Py((float)ceppoJ) + 38, 46, 9, 0.7f); Quadro(gCeppo, Px((float)ceppoI), Py((float)ceppoJ) - 4, 122, 0, WHITE, false);
        if (miele) {
            float b = std::sin(tempo * 4) * 4;
            BeginBlendMode(BLEND_ADDITIVE); Bagliore(Px((float)ceppoI), Py((float)ceppoJ) - 30, 70, Hex(0xffc040, 110)); EndBlendMode();
            Quadro(gMiele, Px((float)ceppoI), Py((float)ceppoJ) - 40 + b, 74, 0, WHITE, false);
        }
        // funghi luminosi
        if (buio > 0) {
            BeginBlendMode(BLEND_ADDITIVE);
            for (auto& f : funghi) if (!scavo[Id(f.first, f.second)]) {
                Color c = (f.first + f.second) % 3 == 0 ? Hex(0xff6ab8, 70) : (f.first + f.second) % 3 == 1 ? Hex(0x6ad0ff, 70) : Hex(0x9aff7a, 70);
                Bagliore(Px((float)f.first), Py((float)f.second) + 4, 80 + 8 * std::sin(tempo * 2 + f.first), c);
            }
            EndBlendMode();
        }
        // frutti
        int tf = TipoFrutto();
        for (int j = 0; j < RIGHE; j++) for (int i = 0; i < COLS; i++)
            if (frutto[Id(i, j)]) {
                DrawCircleGradient((int)Px((float)i), (int)Py((float)j) + 4, 44, Hex(0x000000, 120), Hex(0x000000, 0)); Quadro(gFrutto[tf], Px((float)i), Py((float)j) + 2, 78, std::sin(tempo * 1.6f + i * 0.7f + j) * 5, WHITE, false);
            }
        // pesi
        int tp = TipoPeso();
        for (auto& w : pesi) {
            float x = Px(w.i + w.spx), y = Py(w.j + w.yf) + 4;
            if (w.stato == 3) { float a = std::min(1.0f, w.t); Quadro(gRotto[tp], x, y + 4, 94, 0, ConAlfa(WHITE, a), false); continue; }
            float rot = w.stato == 1 ? std::sin(tempo * 40) * 8 : 0;
            if (w.stato == 0) DrawCircleGradient((int)x, (int)y + 2, 54, Hex(0x000000, 130), Hex(0x000000, 0));
            float all = w.stato == 2 ? 1 + std::min(0.10f, w.vy * 0.012f) : 1; Quadro(gPeso[tp], x, y, 100 / std::sqrt(all), rot + w.spx * 96 / 44 * RAD2DEG * 0.55f, WHITE, false, all);
        }
        // nemici
        for (auto& n : nemici) {
            Vector2 p = { Px(n.m.X()), Py(n.m.Y()) };
            float sc = 0.42f;
            Color tinta = WHITE;
            if (n.stato == 0) { float k = 1 - n.tStato / 0.7f; sc *= 0.4f + 0.6f * k; tinta = ConAlfa(WHITE, 0.4f + 0.6f * k); }
            if (n.stato == 2) {
                float k = n.tStato;
                if (n.schiacciato) { Quadro(n.tipo ? gRuspino[0] : gBruco[0][0], p.x, p.y + 30, 128, 0, ConAlfa(WHITE, std::min(1.0f, k)), n.dirX < 0, 0.28f); continue; }
                tinta = ConAlfa(WHITE, std::min(1.0f, k * 2)); sc *= 1 + (0.6f - k) * 0.8f;
            }
            float bob = n.stato == 1 ? std::sin(n.t * 10) * 2 : 0;
            int nt = n.tipo;
            float h = CELLA * 0.95f;
            if (DisegnaGrafica(NemJ(nt), { p.x, p.y + bob }, h, n.stato == 2 ? "colpito|fermo" : "corsa|fermo", n.t, n.dirX < 0, tinta)) {}
            else {
                bool vert = n.m.d >= 0 && DY[n.m.d]; float rot = n.stato == 2 ? (0.6f - n.tStato) * 520 : vert ? 82.0f * DY[n.m.d] * n.dirX : 0; if (!vert && n.stato == 1) sala::OmbraATerra(p.x, p.y + 38, 38, 7, 0.6f);
                const Texture2D& q = nt == 0 ? gBruco[n.rabbia > 0][(int)(n.t * (n.rabbia > 0 ? 17 : 11)) % 8] : gRuspino[(int)(n.t * 14) % 8]; Quadro(q, p.x, p.y + (nt ? 3 : 2), 128 * sc / 0.42f, rot, tinta, n.dirX < 0);
            }
            if (n.fiore && n.stato < 2) Quadro(gFiore, p.x + (n.dirX < 0 ? -28.0f : 28.0f), p.y - 34 + bob, 40, std::sin(n.t * 3) * 15, WHITE, false);
            if (n.rabbia > 0 && n.stato == 1 && ((int)(n.t * 6) % 2)) Scritta("!", p.x, p.y - 56, 34, Hex(0xff6a3a), 0);
        }
        // seme
        if (semeStato == 1 || semeStato == 3) {
            BeginBlendMode(BLEND_ADDITIVE);
            for (size_t k = 0; k < scia.size(); k++) { float a = (k + 1) / (float)scia.size(); DrawCircleV(scia[k], 6 * a + 2, ConAlfa(Hex(0xffe680), 0.6f * a)); }
            EndBlendMode();
            Vector2 sp = semeStato == 1 ? Vector2{ Px(semeM.X()), Py(semeM.Y()) } : Vector2{ Px(semeLibero.x), Py(semeLibero.y) };
            BeginBlendMode(BLEND_ADDITIVE); Bagliore(sp.x, sp.y, 46, Hex(0xfff0a0, 150)); EndBlendMode();
            Quadro(gSeme, sp.x, sp.y, 50, tempo * 600, WHITE, false);
        }
        // Nocciola
        if (fase == ENTRA) {
            float k = std::min(1.0f, tFase / 1.0f);
            Vector2 pos = { Px((float)tana), GY - 40 + (Py(0) - (GY - 40)) * k };
            DisegnaEroe(pos, E_PASSO);
        } else {
            Vector2 pos = { Px(eroe.X()), Py(eroe.Y()) };
            int f;
            if (fase == COLPITA) f = E_COLPITO;
            else if (fase == FESTA) f = E_FESTA;
            else if (semeStato == 1 && semeT < 0.25f) f = E_LANCIA;
            else if (eroe.d >= 0) { bool terra = !Aperta(eroe.i, eroe.j, eroe.d); f = terra ? E_SCAVA_A : E_PASSO; }
            else f = E_FERMO;
            Color tinta = tInvuln > 0 && fase == GIOCA && ((int)(tempo * 12) % 2) ? ConAlfa(WHITE, 0.5f) : WHITE;
            DisegnaEroe(pos, f, tinta);
        }
        // api
        for (auto& a : api) {
            Vector2 p = { Px(a.p.x), Py(a.p.y) };
            Color tinta = a.stato ? ConAlfa(WHITE, a.tStato) : WHITE;
            int nt = a.regina ? 2 : 3;
            if (!DisegnaGrafica(NemJ(nt), p, CELLA * (a.regina ? 1.0f : 0.7f), "volo|fermo", a.t, a.dirX < 0, tinta))
                Quadro(a.regina ? gApe[(int)(a.t * 26) % 4] : gFuco[(int)(a.t * 30) % 4], p.x, p.y, a.regina ? 150 : 104, std::sin(a.t * 3) * 9 + (a.stato ? (0.8f - a.tStato) * 500 : 0), tinta, a.dirX < 0);
        }
        for (auto& q : pezzi) Quadro(gScheggia[q.tipo], q.p.x, q.p.y, q.lato, q.a, ConAlfa(WHITE, std::min(1.0f, (q.durata - q.t) * 2)), false);
        part.Disegna();
        if (buio > 0) DisegnaBuio(buio);
        rlPopMatrix();
        for (auto& t : testi) Scritta(t.t, t.p.x, t.p.y, 40, ConAlfa(t.c, std::min(1.0f, t.vita * 2)), 0);
        DisegnaHud();
        if (tScritta > 0) {
            float a = std::min(1.0f, tScritta * 2);
            Scritta(scritta, 960, 470, 78, ConAlfa(Hex(0xffe066), a), 0);
            if (!sottoScritta.empty()) Scritta(sottoScritta, 960, 560, 36, ConAlfa(WHITE, a), 0);
        }
        if (fase == FESTA && bonusMostrato > 0 && tFase > 0.6f) Scritta("BONUS " + std::to_string(bonusMostrato), 960, 640, 48, Hex(0x7affe0), 0);
    }
    // Il buio della notte: una griglia di quadratini piu' o meno scuri, chiari vicino alle luci.
    void DisegnaBuio(float buio) {
        struct Luce { Vector2 p; float r; };
        std::vector<Luce> luci;
        Vector2 e = { Px(eroe.X()), Py(eroe.Y()) };
        if (fase == ENTRA) e = { Px((float)tana), Py(0) };
        luci.push_back({ e, 300 });
        for (auto& f : funghi) if (!scavo[Id(f.first, f.second)]) luci.push_back({ { Px((float)f.first), Py((float)f.second) }, 170 });
        luci.push_back({ { Px((float)ceppoI), Py((float)ceppoJ) }, miele ? 190.0f : 120.0f });
        if (semeStato == 1) luci.push_back({ { Px(semeM.X()), Py(semeM.Y()) }, 130 });
        int fd = faccia;
        Vector2 dirL = { (float)DX[fd], (float)DY[fd] };
        if (fd == 1 || fd == 3) dirL = { 0, (float)DY[fd] };
        auto Alfa = [&](float x, float y) {
            float l = 0;
            for (auto& s : luci) { float d = std::sqrt((x - s.p.x) * (x - s.p.x) + (y - s.p.y) * (y - s.p.y)); float k = 1 - std::min(1.0f, std::max(0.0f, (d - s.r * 0.35f) / (s.r * 0.65f))); l = std::max(l, k); }
            // il fascio della lampada
            float vx = x - e.x, vy = y - e.y, lungo = vx * dirL.x + vy * dirL.y, largo = std::fabs(vx * dirL.y - vy * dirL.x);
            if (lungo > 0 && lungo < 520 && largo < 40 + lungo * 0.42f) l = std::max(l, 0.85f * (1 - lungo / 520));
            return (unsigned char)(255 * buio * (1 - l));
        };
        const float passo = 40;
        int nx = (int)(1920 / passo) + 1, ny = (int)((1080 - GY) / passo) + 1;
        std::vector<unsigned char> a((nx + 1) * (ny + 1));
        for (int y = 0; y <= ny; y++) for (int x = 0; x <= nx; x++) a[y * (nx + 1) + x] = Alfa(x * passo, GY + y * passo);
        rlBegin(RL_TRIANGLES);
        for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) {
            float x0 = x * passo, y0 = GY + y * passo, x1 = x0 + passo, y1 = y0 + passo;
            unsigned char a00 = a[y * (nx + 1) + x], a10 = a[y * (nx + 1) + x + 1], a01 = a[(y + 1) * (nx + 1) + x], a11 = a[(y + 1) * (nx + 1) + x + 1];
            rlColor4ub(4, 4, 16, a00); rlVertex2f(x0, y0);
            rlColor4ub(4, 4, 16, a01); rlVertex2f(x0, y1);
            rlColor4ub(4, 4, 16, a10); rlVertex2f(x1, y0);
            rlColor4ub(4, 4, 16, a10); rlVertex2f(x1, y0);
            rlColor4ub(4, 4, 16, a01); rlVertex2f(x0, y1);
            rlColor4ub(4, 4, 16, a11); rlVertex2f(x1, y1);
        }
        rlEnd();
    }
    void DisegnaHud() {
        DrawRectangleGradientV(0, 0, 1920, (int)HUD, Hex(0x140a04, 240), Hex(0x321c0e, 230));
        DrawRectangle(0, (int)HUD - 3, 1920, 3, Hex(0xffd34d));
        std::string chi = altroPunteggio >= 0 ? (giocatore == 0 ? "GIOCATORE 1" : "GIOCATORE 2") : TestoDi(Gen(), "nome", "Nocciola");
        Scritta(chi, 40, 24, 28, Hex(0x9be07a), -1);
        Scritta(std::to_string(punteggio), 40, 64, 44, WHITE, -1);
        if (altroPunteggio >= 0) Scritta("altro: " + std::to_string(altroPunteggio), 300, 66, 24, ConAlfa(WHITE, 0.6f), -1);
        Scritta("LIVELLO " + std::to_string(livello + 1) + " / " + std::to_string(NLivelli()), 960, 26, 32, Hex(0xffe066), 0);
        Scritta(NomeLivello(livello), 960, 66, 32, Hex(0xfff1d6), 0);
        // petali
        Scritta("PETALI", 470, 30, 24, Hex(0xffb6d8), -1);
        int pv = PetaliVita();
        for (int k = 0; k < pv && k < 12; k++) {
            float a = k / (float)pv * TAU - PI_F / 2, x = 640 + std::cos(a) * 24, y = 52 + std::sin(a) * 24;
            Quadro(gPetalo, x, y, 34, a * 57.3f + 90, k < petali ? WHITE : Hex(0xffffff, 40), false);
        }
        DrawCircleV({ 640, 52 }, 9, Hex(0xffd23a));
        // frutti rimasti
        Quadro(gFrutto[TipoFrutto()], 1250, 50, 58, 0, WHITE, false);
        Scritta("x " + std::to_string(FruttiRimasti()), 1290, 50, 36, WHITE, -1);
        // nemici ancora da fermare
        Quadro(gBruco[0][2], 1415, 52, 84, 0, WHITE, false);
        Scritta("x " + std::to_string(std::max(0, totNemici - sconfitti)), 1460, 50, 36, WHITE, -1);
        // il seme
        float sx = 1590;
        Scritta("SEME", sx - 40, 30, 22, Hex(0x9be07a), -1);
        Color ts = semeStato == 0 ? WHITE : Hex(0xffffff, 70);
        Quadro(gSeme, sx + 58, 48, 46, 0, ts, false);
        if (semeStato == 2) {
            float tot = std::max(0.1f, TempoRicrescita());
            DrawRectangle((int)sx - 40, 72, 70, 8, Hex(0x000000, 120));
            DrawRectangle((int)sx - 40, 72, (int)(70 * (1 - semeT / tot)), 8, Hex(0x9be07a));
        }
        Scritta("RECORD " + std::to_string(std::max(record, punteggio)), 1880, 24, 26, Hex(0xffb6d8), 1);
        for (int i = 0; i < std::min(vite - 1, 6); i++) Quadro(gFermo[0], 1850 - i * 52.0f, 68, 56, 0, WHITE, false);
    }

    // ======================= SALVATAGGI =======================
    static std::string Bit(const std::vector<uint8_t>& v) { std::string s; for (auto b : v) s += b ? '1' : '0'; return s; }
    static void DaBit(const std::string& s, std::vector<uint8_t>& v) { for (size_t i = 0; i < v.size() && i < s.size(); i++) v[i] = s[i] == '1'; }
    std::string Stato() const override {
        json j;
        j["seme"] = std::to_string(seme);
        j["caso"] = std::to_string(caso.s);
        j["livello"] = livello; j["vite"] = vite; j["prossimaVita"] = prossimaVita; j["petali"] = petali;
        j["punteggio"] = punteggio; j["tempo"] = tempo; j["giocatore"] = giocatore;
        j["scavo"] = Bit(scavo); j["eh"] = Bit(eh); j["ev"] = Bit(ev); j["frutti"] = Bit(frutto);
        json p = json::array();
        for (auto& w : pesi) if (w.stato == 0 || w.stato == 1 || w.stato == 3) p.push_back({ w.i, w.j, w.stato == 3 ? 3 : 0 });
        j["pesi"] = p;
        j["daBruchi"] = daBruchi; j["daRuspini"] = daRuspini; j["sconfitti"] = sconfitti;
        j["miele"] = miele; j["mieleUsato"] = mieleUsato;
        j["eroe"] = { eroe.i, eroe.j };
        j["regista"] = json::parse(regista.Json());
        return j.dump();
    }
    bool Ripristina(const std::string& t, std::string& errore) override {
        json j = json::parse(t, nullptr, false);
        if (!j.is_object() || !j.contains("livello")) { errore = "dati di Nocciola non validi"; return false; }
        uint64_t s = 1, c = 1;
        try { s = std::stoull(j.value("seme", std::string("1"))); c = std::stoull(j.value("caso", std::string("1"))); }
        catch (...) { errore = "stato del caso non valido"; return false; }
        int pc = puntiDiControllo;
        Nuova(s, j.value("giocatore", 0));
        livello = std::max(0, std::min(NLivelli() - 1, j.value("livello", 0)));
        if (livello > 0) IniziaLivello();
        tScritta = 0;
        punteggio = j.value("punteggio", 0); tempo = j.value("tempo", 0.0f);
        vite = std::max(1, j.value("vite", 3)); prossimaVita = j.value("prossimaVita", 20000); petali = j.value("petali", 0);
        DaBit(j.value("scavo", std::string()), scavo); DaBit(j.value("eh", std::string()), eh); DaBit(j.value("ev", std::string()), ev); DaBit(j.value("frutti", std::string()), frutto);
        if (j.contains("pesi") && j["pesi"].is_array()) {
            pesi.clear();
            for (auto& w : j["pesi"]) if (w.is_array() && w.size() == 3) { Peso p; p.i = w[0].get<int>(); p.j = w[1].get<int>(); p.stato = w[2].get<int>() == 3 ? 3 : 0; if (p.stato == 3) p.t = 9; if (Dentro(p.i, p.j)) pesi.push_back(p); }
        }
        daBruchi = j.value("daBruchi", daBruchi); daRuspini = j.value("daRuspini", daRuspini); sconfitti = j.value("sconfitti", 0);
        miele = j.value("miele", false); mieleUsato = j.value("mieleUsato", false);
        if (j.contains("eroe") && j["eroe"].is_array() && j["eroe"].size() == 2) {
            int i = j["eroe"][0].get<int>(), jj = j["eroe"][1].get<int>();
            if (Dentro(i, jj)) { eroe.i = i; eroe.j = jj; eroe.d = -1; eroe.p = 0; }
        }
        if (j.contains("regista")) regista.DaJson(j["regista"].dump());
        caso.s = c;
        puntiDiControllo = pc;
        return true;
    }
};

}  // namespace

std::unique_ptr<GiocoArcade> CreaFrutteto() { return std::unique_ptr<GiocoArcade>(new Frutteto()); }

}  // namespace arcade
