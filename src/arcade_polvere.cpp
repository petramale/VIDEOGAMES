// POLVERE DA SPARO: COMMANDO DEL WEST - corri e spara nel Far West a vapore, in alta risoluzione e in 3D.
// Gioco originale di Mario Petramale - Elvantis. Dinamite, armi raccolte dagli ostaggi liberati e dalle casse, il carro armato
// a vapore "Bisonte" da guidare, banditi che si riparano dietro i sacchi, schivano e accerchiano, robot, cavalieri meccanici,
// girocotteri e 10 missioni con un boss ciascuna. Le regole contano in unita' di gioco (384 x 216); il disegno e' 5 volte piu' grande.
// Tutto il contenuto (missioni, ambienti, nemici, boss, armi, musica, suoni) sta nei dati del progetto.
#include "arcade.h"
#include "ambiente.h"
#include "bestiario.h"
#include "cose.h"
#include "flusso.h"
#include "json.hpp"
#include "materia.h"
#include "polvere_forme.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>

using nlohmann::json;

namespace arcade {
namespace {

constexpr int LW = 384, LH = 216;     // lo schermo in unita' di gioco
constexpr float TERRA = 184;          // y dei piedi sul terreno
constexpr float PIg = 3.14159265f;
constexpr float SG = 5;               // pixel per unita'
constexpr float ALTA = 218;           // pixel per unita' dei modelli delle persone (alte 1)

Color C(unsigned v, int a = 255) { return Hex(v, (unsigned char)a); }
Color Sc(Color c, float k) {
    auto f = [&](unsigned char v) { return (unsigned char)std::max(0.0f, std::min(255.0f, v * k)); };
    return Color{ f(c.r), f(c.g), f(c.b), c.a };
}
struct Rnd { uint32_t s; float F() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; } float F(float a, float b) { return a + (b - a) * F(); } int I(int a, int b) { return a + (int)(F() * (b - a + 1) * 0.9999f); } };

// Da dove esce il colpo (rispetto ai piedi, guardando a destra), con le braccia puntate a 'gradi'.
Vector2 Canna(float gradi, int arma) {
    const float L[5] = { 22, 29, 31, 30, 31 }; float a = gradi * DEG2RAD;
    return { 1 + L[arma] * std::cos(a), -34.5f - L[arma] * std::sin(a) };
}
struct Misura { int w, h; };
const Misura MISURE_BOSS[10] = { { 120, 80 }, { 70, 100 }, { 110, 64 }, { 130, 90 }, { 130, 70 }, { 120, 80 }, { 120, 64 }, { 110, 90 }, { 130, 80 }, { 90, 120 } };
const char* NOMI_SCENE[10] = { "Canyon", "Citta'", "Miniera", "Fiume", "Ponte", "Forte", "Deserto", "Neve", "Ferrovia nel cielo", "Fortezza di ferro" };

// ============================== IL GIOCO ==============================
const char* NOMI_ASPETTI[10] = { "Treno Corazzato", "Sceriffo d'Acciaio", "Talpa Trivella", "Battello a Ruota", "Dirigibile", "Cannone Gigante",
                                 "Scorpione Meccanico", "Mammut a Vapore", "Locomotiva Drago", "Robot Gigante" };
const char* NOMI_ARMI[5] = { "PISTOLA", "MITRAGLIATRICE", "PALLETTONI", "FIAMME", "RAZZI" };
const char* SIGLE_ARMI[5] = { "", "H", "S", "F", "R" };

std::string Hx(unsigned c) { char b[8]; std::snprintf(b, sizeof b, "#%06x", c); return b; }

struct Ogg { int tipo; float x, y; float hp; bool vivo = true; int premio = 0; };   // 0 cassa, 1 barile, 2 barile di polvere, 3 impalcatura, 4 sacchi, 5 roccia
struct Piatt { float x0, x1, y; bool solida; int ogg; };
struct Prig { float x, y; int stato = 0; float t = 0; int dono = 0; bool sopra = false; int id = 0; };   // 0 legato, 1 corre, 2 dona, 3 se ne va
struct Nemico {
    int tipo, comp; float x, y, vx = 0, vy = 0, hp; int dir = -1; bool aTerra = true;
    int stato = 0; float t = 0, tFuoco = 1, tAnim = 0, yPiatt = TERRA, lampo = 0; float baseY = 0;
    int id = 0; float giu = 0, mira = 0, xMira = 0, yMira = 0, tMostra = 0, tSchiva = 0; bool aggira = false, riparo = false; float xRiparo = 0;      // riparo, mira e astuzie
};
struct Proiettile { float x, y, vx, vy; int tipo; float vita, danno; bool nemico; float r = 2; float t = 0; };
struct Premio { float x, y, vy = -90; int tipo; float t = 0; };   // 1-4 armi, 5 bombe, 6 oro, 7 vita
struct Boom { float x, y, t = 0, durata, r; unsigned seme; };
struct Fumo { float x, y, vx, vy, vita, durata; int r; Color c; };
struct Arrivo { float x; int nemico, quanti; bool alto = false, fatto = false; };
struct TestoVolante { float x, y; std::string t; float vita; Color c; };
struct BossP {
    bool vivo = false; int indice = 0, aspetto = 0, comp = 0; float x = 0, y = TERRA, hp = 1, hpMax = 1, t = 0, tA = 2, tB = 3, tC = 6, vx = 0, vy = 0;
    float lampo = 0, tMorte = 0, ingresso = 0, yOff = 0, tF = 0; int fase = 0, f = 0; bool sotto = false; float bersX = 0, tFiamma = 0;
};

class Polvere : public GiocoArcade {
public:
    const char* Nome() const override { return "polvere"; }
    std::string Titolo() const override { return "Polvere da Sparo: Commando del West"; }
    int L() const override { return 1920; }
    int A() const override { return 1080; }
    const char* ChiaveEffetti() const override { return "missioni"; }
    int IndiceEffetti() const override { return missione; }
    float TerraEffetti() const override { return TERRA * SG; }
    std::string Tappa() const override { return "Missione " + std::to_string(missione + 1) + " - " + TestoDi(Mis(), "nome", "Missione"); }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, A/D o levetta: corri; Su: mira in alto; Giu' in volo: spara in basso",
                 "Spazio, J, clic o A: spara   C, L, Maiuscolo, X o Y: salta",
                 "Z, X, K, clic destro o B: lancia la dinamite (dal carro: cannonata)",
                 "Libera gli ostaggi per avere armi; sali sul carro Bisonte toccandolo (Giu'+salto per scendere)" };
    }
    Brano MusicaMenu() const override { return BranoDi(TestoDi(Gen(), "musicaMenu", "Polvere - Tema")); }

    // --- dati del progetto ---
    static const json& Elem(const json& lista, int k) { static const json vuoto = json::object(); return lista.is_array() && k >= 0 && k < (int)lista.size() ? lista[k] : vuoto; }
    int NMis() const { return cfg["missioni"].is_array() && !cfg["missioni"].empty() ? (int)cfg["missioni"].size() : 1; }
    const json& Mis() const { return Elem(cfg["missioni"], missione); }
    const json& Gen() const { return cfg["generale"]; }
    const json& Armi() const { return cfg["armi"]; }
    const json& Amb(int k) const { return Elem(cfg["ambienti"], k); }
    const json& NemJ(int k) const { return Elem(cfg["nemici"], k); }
    const json& BossJ(int k) const { return Elem(cfg["boss"], k); }
    int IndAmb() const { int a = IntDi(Mis(), "ambiente", missione % 10); return std::max(0, std::min(a, (int)cfg["ambienti"].size() - 1)); }
    int NNem() const { return cfg["nemici"].is_array() ? (int)cfg["nemici"].size() : 0; }

    static std::vector<std::pair<std::string, std::string>> NomiSuoni() {
        return { { "ps_pistola", "Pistola" }, { "ps_mitra", "Mitragliatrice" }, { "ps_pallettoni", "Pallettoni" }, { "ps_fiamme", "Lanciafiamme" },
                 { "ps_razzo", "Razzo" }, { "ps_lancio", "Lancio della dinamite" }, { "ps_esplosione", "Esplosione" }, { "ps_boom", "Grande esplosione" },
                 { "ps_metallo", "Colpo su metallo" }, { "ps_bandito", "Bandito colpito" }, { "ps_morte", "Eroe colpito" }, { "ps_ostaggio", "Ostaggio liberato" },
                 { "ps_arma", "Arma presa" }, { "ps_salto", "Salto" }, { "ps_carro", "Sale sul carro" }, { "ps_cannone", "Cannone del carro" },
                 { "ps_allarme", "Arriva il boss" }, { "ps_missione", "Missione compiuta" }, { "ps_vita", "Vita extra" }, { "ps_nemico", "Sparo dei banditi" } };
    }
    json Predefiniti() const override {
        json j;
        j["generale"] = { { "vite", 3 }, { "bombe", 10 }, { "vitaExtra", 20000 }, { "vitaOgni", 60000 }, { "velocita", 72 }, { "salto", 1.0 }, { "astuzia", 0.6 },
                          { "giacca1", "#9a7040" }, { "cappello1", "#6e4a28" }, { "calzoni1", "#55668c" },
                          { "giacca2", "#3e6e4e" }, { "cappello2", "#5a3a20" }, { "calzoni2", "#5a5a7a" },
                          { "musicaMenu", "Polvere - Tema" }, { "fine", "IL BARONE RUGGINE E' SCONFITTO!" } };
        j["armi"] = { { "mitragliatrice", 200 }, { "pallettoni", 30 }, { "fiamme", 120 }, { "razzi", 30 }, { "carro", 6 }, { "bombeOstaggio", 10 } };
        struct A { const char* n; int scena; unsigned c1, c2, roc, ter; int meteo; };
        const A amb[10] = { { "Canyon del Serpente", 0, 0x96a8aa, 0xe2c496, 0xb8967c, 0xba8c60, 1 }, { "Citta' Fantasma", 1, 0x8a9aa8, 0xe2c496, 0xae8c74, 0xb08a5c, 1 },
                            { "Miniera d'Oro", 2, 0x2a1e1a, 0x5a4030, 0x6a5040, 0x6a4a32, 4 }, { "Fiume dei Battelli", 3, 0x7ab0d8, 0xe8d8b0, 0xa08870, 0x8a7a4a, 0 },
                            { "Ponte Sospeso", 4, 0x9ab8d0, 0xf0d8a8, 0x9a7a64, 0x6a4a30, 0 }, { "Forte Abbandonato", 5, 0xb0a090, 0xf0c890, 0xa8846a, 0xa07a50, 1 },
                            { "Deserto Rosso", 6, 0xe0a070, 0xffd8a0, 0xc0603a, 0xd0884a, 1 }, { "Montagne di Neve", 7, 0x8aa8c8, 0xe8f0f8, 0x8a8aa0, 0xc8d0dc, 2 },
                            { "Ferrovia Celeste", 8, 0x5a7ad0, 0xf8d0e0, 0x8a7a8a, 0x7a6a6a, 0 }, { "Fortezza del Barone", 9, 0x3a2a2a, 0xa05a3a, 0x5a4a4a, 0x4a4044, 4 } };
        for (auto& a : amb)
            j["ambienti"].push_back({ { "nome", a.n }, { "scena", a.scena }, { "cielo", Hx(a.c1) }, { "orizzonte", Hx(a.c2) }, { "rocce", Hx(a.roc) }, { "terreno", Hx(a.ter) }, { "meteo", a.meteo } });
        struct N { const char* n; int comp; unsigned g, c; int vita; float vel, fuoco; int punti; };
        const N nem[6] = { { "Pistolero", 0, 0x9a3c2c, 0x2c2228, 1, 1, 1, 100 }, { "Dinamitardo", 1, 0x6e5e3e, 0x3a2a20, 1, 1, 1, 150 },
                           { "Cecchino", 2, 0x4e4e70, 0x2c2228, 1, 1, 1, 200 }, { "Bandito-robot", 3, 0x8a8a94, 0x2a2a30, 8, 0.6f, 1, 500 },
                           { "Cavaliere meccanico", 4, 0x7e3c3c, 0x2c2228, 3, 1, 1, 400 }, { "Girocottero", 5, 0x707060, 0x3a3a2a, 10, 1, 1, 1000 } };
        for (auto& n : nem)
            j["nemici"].push_back({ { "nome", n.n }, { "comportamento", n.comp }, { "giacca", Hx(n.g) }, { "cappello", Hx(n.c) }, { "vita", n.vita },
                                    { "velocita", n.vel }, { "fuoco", n.fuoco }, { "punti", n.punti } });
        const int compB[10] = { 0, 2, 3, 4, 1, 4, 2, 2, 0, 2 };
        const unsigned colB[10] = { 0x5e5e54, 0x8a8a94, 0x8a6a3a, 0x7a2a2a, 0xa06a50, 0x4a4a52, 0x9a5a2a, 0x6a6a74, 0x3a6a4a, 0x8a4a2a };
        const char* nomiB[10] = { "Treno Corazzato", "Sceriffo d'Acciaio", "Talpa Trivella", "Battello a Ruota da Guerra", "Dirigibile Bandito", "Cannone Gigante",
                                  "Scorpione Meccanico", "Mammut a Vapore", "Locomotiva Drago", "Robot Gigante del Barone Ruggine" };
        for (int k = 0; k < 10; k++)
            j["boss"].push_back({ { "nome", nomiB[k] }, { "aspetto", k }, { "comportamento", compB[k] }, { "colore", Hx(colB[k]) }, { "vita", 110 + k * 22 },
                                  { "aggressivita", 1.0 }, { "punti", 10000 + k * 5000 }, { "musica", "Polvere - Boss" } });
        struct M { const char* n; int amb, schermi; float dens; int n1, n2, n3, ost; bool carro; const char* mus; };
        const M mis[10] = { { "Canyon del Serpente", 0, 9, 0.8f, 0, 1, -1, 4, false, "Polvere - Canyon" },
                            { "Citta' Fantasma", 1, 10, 0.9f, 0, 2, 1, 5, true, "Polvere - Citta' Fantasma" },
                            { "Miniera d'Oro", 2, 10, 1.0f, 0, 3, 1, 5, false, "Polvere - Miniera" },
                            { "Fiume dei Battelli", 3, 11, 1.0f, 0, 4, 2, 5, true, "Polvere - Frontiera" },
                            { "Ponte Sospeso", 4, 11, 1.1f, 0, 5, 1, 5, false, "Polvere - Frontiera" },
                            { "Forte Abbandonato", 5, 12, 1.1f, 0, 2, 3, 6, true, "Polvere - Canyon" },
                            { "Deserto Rosso", 6, 12, 1.2f, 4, 1, 3, 6, true, "Polvere - Deserto" },
                            { "Montagne di Neve", 7, 13, 1.25f, 0, 3, 5, 6, false, "Polvere - Miniera" },
                            { "Ferrovia Celeste", 8, 13, 1.3f, 4, 5, 3, 6, true, "Polvere - Frontiera" },
                            { "Fortezza del Barone", 9, 14, 1.4f, 3, 2, 4, 7, true, "Polvere - Fortezza" } };
        for (int k = 0; k < 10; k++) {
            auto& m = mis[k];
            j["missioni"].push_back({ { "nome", m.n }, { "ambiente", m.amb }, { "schermi", m.schermi }, { "densita", m.dens }, { "nemico1", m.n1 }, { "nemico2", m.n2 },
                                      { "nemico3", m.n3 }, { "ostaggi", m.ost }, { "carro", m.carro }, { "boss", k }, { "tempo", 60 }, { "musica", m.mus } });
        }
        json su = json::object();
        for (auto& n : NomiSuoni()) su[n.first] = "";
        j["suoni"] = su;
        for (auto kv : { std::pair<int, int>{ 1, 8 }, { 3, 3 }, { 5, 18 }, { 7, 13 } }) if (kv.first < (int)j["missioni"].size()) j["missioni"][kv.first]["effetti"] = kv.second;
        return j;
    }
    json Schema() const override {
        json voci = json::array();
        auto Cat = [&](const char* chiave, const char* nome, bool lista, const char* aiuto, json campi, int min = 0, int max = 0, const char* elemento = "") {
            json c = { { "chiave", chiave }, { "nome", nome }, { "lista", lista }, { "aiuto", aiuto }, { "campi", campi } };
            if (lista) { c["min"] = min; c["max"] = max; c["elemento"] = elemento; }
            voci.push_back(c);
        };
        auto N = [](const char* k, const char* n, double mi, double ma, double passo, const char* f = "%.0f") { return json{ { "chiave", k }, { "nome", n }, { "tipo", "numero" }, { "min", mi }, { "max", ma }, { "passo", passo }, { "formato", f } }; };
        auto Co = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "colore" } }; };
        auto T = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "testo" } }; };
        auto S = [](const char* k, const char* n, json v) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "scelta" }, { "voci", v } }; };
        auto Rf = [](const char* k, const char* n, const char* da, const char* vuoto = "") { json f = { { "chiave", k }, { "nome", n }, { "tipo", "rif" }, { "da", da } }; if (*vuoto) f["vuoto"] = vuoto; return f; };
        auto B = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "brano" } }; };
        auto V = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "vero" } }; };
        json G = { { "chiave", "grafica" }, { "nome", "Grafica" }, { "tipo", "grafica" } };
        json Sf = { { "chiave", "sfondo" }, { "nome", "Sfondo" }, { "tipo", "sfondo" } };
        json scene = json::array(); for (auto s : NOMI_SCENE) scene.push_back(s);
        json aspetti = json::array(); for (auto s : NOMI_ASPETTI) aspetti.push_back(s);
        Cat("missioni", "Missioni", true, "Ogni missione: l'ambiente, quanto e' lunga (in schermate), quanti banditi, quali tre tipi di nemici, quanti ostaggi da liberare, "
            "se c'e' il carro Bisonte da guidare, il boss finale, il tempo e la musica. Il gioco finisce dopo l'ultima missione.",
            { T("nome", "Nome"), Rf("ambiente", "Ambiente", "ambienti"), N("schermi", "Lunghezza (schermate)", 3, 40, 1), N("densita", "Quanti nemici", 0.2, 3, 0.05, "%.2f"),
              Rf("nemico1", "Nemico 1", "nemici", "(nessuno)"), Rf("nemico2", "Nemico 2", "nemici", "(nessuno)"), Rf("nemico3", "Nemico 3", "nemici", "(nessuno)"),
              N("ostaggi", "Ostaggi", 0, 20, 1), V("carro", "Carro Bisonte"), Rf("boss", "Boss finale", "boss", "(nessuno)"), N("tempo", "Tempo (secondi)", 20, 99, 1),
              B("musica", "Musica"), S("effetti", "Effetti speciali", VociEffettiArcade()) }, 1, 40, "Missione");
        Cat("ambienti", "Ambienti", true, "I luoghi delle missioni: la scena disegnata (canyon, citta', miniera...), i colori del cielo, delle rocce e del terreno e il tempo che fa.",
            { T("nome", "Nome"), Sf, S("scena", "Scena", scene), Co("cielo", "Cielo in alto"), Co("orizzonte", "Cielo all'orizzonte"), Co("rocce", "Rocce e montagne"),
              Co("terreno", "Terreno"), S("meteo", "Meteo", { "Sereno", "Polvere nel vento", "Neve", "Pioggia", "Braci" }) }, 1, 20, "Ambiente");
        Cat("nemici", "Nemici", true, "I tipi di nemici: nome, comportamento (pistolero, dinamitardo, cecchino sulle torri, robot a vapore, cavaliere meccanico, girocottero), "
            "colori, resistenza, velocita', quanto sparano e punti.",
            { T("nome", "Nome"), G, S("comportamento", "Comportamento", { "Pistolero", "Dinamitardo", "Cecchino sulla torre", "Robot a vapore", "Cavaliere meccanico", "Girocottero" }),
              Co("giacca", "Giacca (o corpo)"), Co("cappello", "Cappello"), N("vita", "Colpi per abbatterlo", 1, 40, 1), N("velocita", "Velocita'", 0.3, 2.5, 0.05, "%.2f"),
              N("fuoco", "Quanto spara", 0.2, 3, 0.05, "%.2f"), N("punti", "Punti", 10, 5000, 10) }, 1, 12, "Nemico");
        Cat("boss", "Boss", true, "I boss di fine missione: nome, disegno, comportamento (veicolo sui binari, volante, gigante che cammina, sotterraneo, fortezza fissa), colore, "
            "resistenza, aggressivita', punti e musica.",
            { T("nome", "Nome"), G, S("aspetto", "Disegno", aspetti),
              S("comportamento", "Comportamento", { "Veicolo sui binari (granate, raffiche, rinforzi)", "Volante (bombe e colpi mirati)", "Gigante (pestoni, ventagli, cariche)",
                                                      "Sotterraneo (sbuca sotto di te, pioggia di sassi)", "Fortezza fissa (cannonate, palle che rotolano)" }),
              Co("colore", "Colore"), N("vita", "Resistenza", 20, 1000, 5), N("aggressivita", "Aggressivita'", 0.3, 3, 0.05, "%.2f"), N("punti", "Punti", 0, 100000, 500),
              B("musica", "Musica") }, 1, 20, "Boss");
        Cat("generale", "Eroi e regole", false, "Le regole della partita e i colori dei due eroi (il giocatore 2 gioca a turni).",
            { G, N("vite", "Vite all'inizio", 1, 9, 1), N("bombe", "Dinamite all'inizio", 0, 99, 1), N("vitaExtra", "Prima vita extra a", 0, 300000, 1000),
              N("vitaOgni", "Poi una vita ogni", 1000, 500000, 1000), N("velocita", "Velocita' dell'eroe", 40, 140, 2), N("salto", "Altezza del salto", 0.6, 1.8, 0.05, "%.2f"), N("astuzia", "Astuzia dei banditi (0 = ingenui)", 0, 1, 0.05, "%.2f"),
              Co("giacca1", "Giocatore 1: giacca"), Co("cappello1", "Giocatore 1: cappello"), Co("calzoni1", "Giocatore 1: calzoni"),
              Co("giacca2", "Giocatore 2: giacca"), Co("cappello2", "Giocatore 2: cappello"), Co("calzoni2", "Giocatore 2: calzoni"),
              B("musicaMenu", "Musica del menu"), T("fine", "Scritta della vittoria") });
        Cat("armi", "Armi e carro", false, "Quanti colpi danno le armi raccolte (H mitragliatrice, S pallettoni, F fiamme, R razzi), i colpi che regge il carro Bisonte "
            "e quanta dinamite regala un ostaggio.",
            { N("mitragliatrice", "Mitragliatrice (colpi)", 20, 999, 10), N("pallettoni", "Pallettoni (colpi)", 5, 200, 1), N("fiamme", "Fiamme (colpi)", 10, 999, 10),
              N("razzi", "Razzi (colpi)", 5, 200, 1), N("carro", "Colpi che regge il carro", 1, 30, 1), N("bombeOstaggio", "Dinamite regalata", 1, 50, 1) });
        json su = json::array();
        for (auto& n : NomiSuoni()) su.push_back({ { "chiave", n.first }, { "nome", n.second }, { "tipo", "effetto" } });
        Cat("suoni", "Effetti sonori", false, "Ogni suono del gioco: lascia 'predefinito' o scegli un effetto creato nella sezione Audio.", su);
        return voci;
    }
    int Tappe() const override { return NMis(); }
    void IniziaDa(int tappa) override { missione = std::max(0, std::min(NMis() - 1, tappa)); IniziaMissione(false); }

    std::vector<Brano> BraniPredefiniti() const override {
        std::vector<Brano> b;
        b.push_back(CreaBrano("Polvere - Tema", 132, 8, {
            { "Tromba", 2, 0.27f, "E4:1 A4:1 B4:1 C5:2 B4:1 A4:1 E5:4 D5:1 C5:1 B4:2 A4:1 G4:1 A4:4 R:2 E4:1 A4:1 B4:1 C5:2 D5:1 E5:1 G5:3 F5:1 E5:2 D5:1 B4:1 A4:4 R:4" },
            { "Chitarra", 1, 0.2f, "A2:1 E3:1 A3:1 E3:1 A2:1 E3:1 A3:1 E3:1 F2:1 C3:1 F3:1 C3:1 G2:1 D3:1 G3:1 D3:1" },
            { "Basso", 0, 0.3f, "A1:2 E2:2 A1:2 E2:2 F1:2 C2:2 G1:2 D2:2" },
            { "Batteria", 4, 0.42f, "K.hhS.hhK.hhS.hS", true } }));
        b.push_back(CreaBrano("Polvere - Canyon", 150, 8, {
            { "Guida", 2, 0.26f, "E5:1 E5:1 G5:1 E5:1 A5:2 G5:1 E5:1 D5:1 E5:1 B4:2 R:2 E5:1 E5:1 G5:1 A5:1 B5:2 A5:1 G5:1 E5:2 D5:1 B4:1 E5:4" },
            { "Galoppo", 0, 0.3f, "E2:1 E2:0.5 E2:0.5 B2:1 E2:1 E2:1 E2:0.5 E2:0.5 B2:1 E2:1 D2:1 D2:0.5 D2:0.5 A2:1 D2:1 C2:1 C2:0.5 C2:0.5 G2:1 B1:1" },
            { "Armonica", 1, 0.14f, "E4:4 G4:4 D4:4 B3:4" },
            { "Batteria", 4, 0.45f, "K.h.S.hhK.h.S.hS", true } }));
        b.push_back(CreaBrano("Polvere - Citta' Fantasma", 112, 8, {
            { "Fischio", 3, 0.3f, "A5:3 E5:1 A5:2 C6:1 B5:1 A5:4 R:2 G5:1 E5:1 G5:3 D5:1 E5:4 R:4 A5:3 E5:1 A5:2 C6:1 D6:1 E6:4 D6:1 C6:1 B5:1 G5:1 A5:6 R:2" },
            { "Chitarra", 1, 0.2f, "A2:1 E3:1 A3:1 C4:1 E3:1 A3:1 G2:1 D3:1 G3:1 B3:1 D3:1 G3:1 F2:1 C3:1 F3:1 A3:1" },
            { "Campana", 3, 0.1f, "A3:8 R:8 E3:8 R:8" },
            { "Batteria", 4, 0.32f, "K...h.S.K.K.h.S.", true } }));
        b.push_back(CreaBrano("Polvere - Miniera", 128, 8, {
            { "Guida", 0, 0.24f, "D5:1 F5:1 A5:1 D5:1 C5:1 E5:1 G5:1 C5:1 Bb4:1 D5:1 F5:1 Bb4:1 A4:2 C#5:2 D5:1 F5:1 A5:1 D6:1 C6:1 A5:1 G5:1 E5:1 F5:2 E5:1 C#5:1 D5:4" },
            { "Basso", 2, 0.34f, "D2:1 D2:1 A2:1 D2:1 C2:1 C2:1 G2:1 C2:1 Bb1:1 Bb1:1 F2:1 Bb1:1 A1:1 A1:1 E2:1 A1:1" },
            { "Picconi", 4, 0.4f, "K..hS.h.K.hhS..o", true } }));
        b.push_back(CreaBrano("Polvere - Frontiera", 140, 8, {
            { "Tromba", 2, 0.26f, "G4:1 C5:1 E5:1 G5:2 E5:1 C5:1 D5:2 G4:2 R:2 A4:1 B4:1 C5:1 D5:1 E5:1 F5:1 G5:2 E5:2 C5:4 R:2 G5:1 A5:1 G5:1 E5:1 C5:2 D5:4 C5:4" },
            { "Basso", 0, 0.32f, "C2:1 G2:1 C2:1 G2:1 F1:1 C2:1 G1:1 D2:1" },
            { "Chitarra", 1, 0.18f, "C3:1 E3:1 G3:1 E3:1 F3:1 A3:1 G3:1 B3:1" },
            { "Batteria", 4, 0.44f, "K.hKS.h.K.hKS.hh", true } }));
        b.push_back(CreaBrano("Polvere - Deserto", 118, 8, {
            { "Flauto", 3, 0.3f, "E5:2 F5:1 G#5:1 A5:2 G#5:1 F5:1 E5:4 D5:1 E5:1 F5:2 E5:1 D5:1 C5:1 B4:1 C5:4 B4:2 R:2 E5:2 F5:1 G#5:1 B5:2 A5:1 G#5:1 A5:4 G#5:1 F5:1 E5:6 R:2" },
            { "Basso", 2, 0.3f, "E2:2 E2:1 F2:1 E2:2 D2:2 C2:2 C2:1 D2:1 E2:4" },
            { "Tamburi", 4, 0.4f, "K..K..S.K.K...S.", true } }));
        b.push_back(CreaBrano("Polvere - Fortezza", 152, 8, {
            { "Guida", 2, 0.26f, "C5:1 C5:1 Eb5:1 C5:1 G5:1 F5:1 Eb5:1 D5:1 C5:1 C5:1 Eb5:1 G5:1 Ab5:2 G5:2 C5:1 C5:1 Eb5:1 C5:1 G5:1 Ab5:1 Bb5:1 B5:1 C6:4 G5:4" },
            { "Basso", 0, 0.38f, "C2:1 C3:1 C2:1 C3:1 Ab1:1 Ab2:1 Bb1:1 Bb2:1" },
            { "Batteria", 4, 0.52f, "KoK.SoK.KoKKSoKS", true } }));
        b.push_back(CreaBrano("Polvere - Boss", 160, 8, {
            { "Allarme", 2, 0.26f, "E5:1 F5:1 E5:1 B4:1 E5:1 F5:1 G5:2 F5:1 E5:1 D5:1 C5:1 B4:4 E5:1 F5:1 E5:1 B4:1 G5:1 A5:1 Bb5:2 A5:1 G5:1 F5:1 D5:1 E5:4" },
            { "Basso", 0, 0.42f, "E1:1 E2:1 E1:1 E2:1 F1:1 F2:1 E1:1 E2:1" },
            { "Batteria", 4, 0.56f, "KoKoSoKoKoKoSoKS", true } }));
        return b;
    }

    void PreparaSuoni() {
        CreaSuono("ps_pistola", 0.18f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.5f; return (0.5f * y + 0.3f * Onda(0, (900 - 3000 * t) * t)) * Inviluppo(t, 0, 0.18f, 3); });
        CreaSuono("ps_mitra", 0.1f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.6f; return (0.45f * y + 0.25f * Onda(0, 140 * t)) * Inviluppo(t, 0, 0.1f, 2.5f); });
        CreaSuono("ps_pallettoni", 0.45f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.3f; return (0.8f * y + 0.3f * Onda(3, 70 * t)) * Inviluppo(t, 0, 0.45f, 2.5f); });
        CreaSuono("ps_fiamme", 0.12f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.15f; return 0.4f * y * Inviluppo(t, 0.01f, 0.12f, 1); });
        CreaSuono("ps_razzo", 0.5f, [](float t) { static float y = 0; y += (Rumore() - y) * (0.05f + t * 0.5f); return (0.5f * y + 0.15f * Onda(2, (300 + 900 * t) * t)) * Inviluppo(t, 0.01f, 0.5f, 1.4f); });
        CreaSuono("ps_lancio", 0.3f, [](float t) { return 0.2f * Onda(1, (500 + 900 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("ps_esplosione", 0.8f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.12f; return (1.1f * y + 0.3f * Onda(3, 55 * t)) * Inviluppo(t, 0.002f, 0.8f, 2); });
        CreaSuono("ps_boom", 2.2f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.06f; return (1.5f * y + 0.4f * Onda(3, 40 * std::exp(-t) * t)) * Inviluppo(t, 0.01f, 2.2f, 1.6f); });
        CreaSuono("ps_metallo", 0.14f, [](float t) { return 0.22f * (Onda(0, 1900 * t) * 0.5f + Onda(0, 2830 * t) * 0.4f + Rumore() * 0.3f) * Inviluppo(t, 0, 0.14f, 3); });
        CreaSuono("ps_bandito", 0.45f, [](float t) { return 0.25f * Onda(2, (520 - 500 * t) * t + 6 * std::sin(t * 60) * 0.01f) * Inviluppo(t, 0.01f, 0.45f, 1.2f); });
        CreaSuono("ps_morte", 1.2f, [](float t) {
            static const float m[] = { 659, 622, 587, 554, 523, 494, 466, 440 };
            int n = std::min(7, (int)(t * 7)); static float y = 0; y += (Rumore() - y) * 0.2f;
            return 0.24f * Onda(0, m[n] * t) * Inviluppo(t, 0, 1.2f, 1) + 0.3f * y * Inviluppo(t, 0, 0.3f, 2); });
        CreaSuono("ps_ostaggio", 0.9f, [](float t) { static const float m[] = { 784, 988, 1175, 1568 }; int n = std::min(3, (int)(t * 6)); return 0.22f * Onda(1, m[n] * t) * Inviluppo(t, 0, 0.9f, 0.8f); });
        CreaSuono("ps_arma", 0.8f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 1319 }; int n = std::min(4, (int)(t * 9)); return 0.24f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.8f, 0.8f); });
        CreaSuono("ps_salto", 0.18f, [](float t) { return 0.16f * Onda(0, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.18f, 2); });
        CreaSuono("ps_carro", 1.0f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.1f; return 0.2f * Onda(3, 1200 * t) * Inviluppo(t, 0.05f, 0.6f, 1) + 0.3f * y * Inviluppo(t, 0, 1.0f, 1); });
        CreaSuono("ps_cannone", 0.6f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.15f; return (1.0f * y + 0.4f * Onda(3, 80 * std::exp(-t * 3) * t)) * Inviluppo(t, 0, 0.6f, 2.2f); });
        CreaSuono("ps_allarme", 2.0f, [](float t) { float f = std::fmod(t, 0.5f) < 0.25f ? 587 : 784; return 0.2f * Onda(2, f * t) * Inviluppo(t, 0.02f, 2.0f, 0.4f); });
        CreaSuono("ps_missione", 2.4f, [](float t) {
            static const float m[] = { 523, 523, 659, 784, 659, 784, 1047, 1047 };
            int n = std::min(7, (int)(t * 4)); float tt = t - n * 0.25f;
            return 0.22f * (Onda(2, m[n] * t) * 0.6f + Onda(1, m[n] * 0.5f * t)) * Inviluppo(tt, 0.005f, n == 7 ? 1.2f : 0.25f, 1.2f); });
        CreaSuono("ps_vita", 1.0f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093, 1568, 2093 }; int n = std::min(5, (int)(t * 7)); return 0.2f * Onda(0, m[n] * t) * Inviluppo(t, 0, 1.0f, 0.6f); });
        CreaSuono("ps_nemico", 0.16f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.4f; return (0.35f * y + 0.2f * Onda(0, (600 - 2000 * t) * t)) * Inviluppo(t, 0, 0.16f, 3); });
    }

    // ======================= GRAFICA =======================
    // I pezzi condivisi fra le partite: macchine in posa, arredi, il paesaggio.
    enum Arredo { A_CACTUS, A_CACTUS2, A_MASSO, A_MASSO2, A_TESCHIO, A_ABETE, A_ABETE2, A_INGRANAGGIO, A_PALLA, A_CASSA, A_BARILE, A_BARILEP, A_SACCHI, ARREDI };
    static polvere::Serie gNem[12], gCarro, gBossS;
    static Texture2D gArredi[ARREDI];
    static amb::Fondale gFondale;
    static const float* MisuraArredo(int k) { static const float M[ARREDI][2] = { { 0.62f, 0.52f }, { 0.62f, 0.52f }, { 0.75f, 0.32f }, { 0.75f, 0.32f }, { 0.60f, 0.36f }, { 1.06f, 0.98f }, { 1.06f, 0.98f }, { 0.58f, 0 }, { 0.60f, 0 }, { 0.62f, 0.45f }, { 0.62f, 0.5f }, { 0.62f, 0.5f }, { 0.90f, 0.30f } }; return M[k]; }
    static const Texture2D& Arr(int k) {
        if (gArredi[k].id) return gArredi[k];
        auto f = [k](scu::Modello& M) { switch (k) { case A_CACTUS: polvere::Cactus(M, 0.6f); break; case A_CACTUS2: polvere::Cactus(M, -0.4f); break; case A_MASSO: polvere::Masso(M, 1); break; case A_MASSO2: polvere::Masso(M, 4); break; case A_TESCHIO: polvere::Teschio(M); break;
            case A_ABETE: polvere::Abete(M, 1); break; case A_ABETE2: polvere::Abete(M, 3); break; case A_INGRANAGGIO: polvere::Ingranaggio(M); break; case A_PALLA: polvere::PallaFerro(M); break; case A_CASSA: polvere::Cassa(M); break; case A_BARILE: polvere::Barile(M, false); break; case A_BARILEP: polvere::Barile(M, true); break; default: polvere::Sacchi(M); } };
        const float giri[ARREDI] = { 24, -18, 20, 70, 14, 0, 30, 0, 0, 0, 0, 0, 0 };
        gArredi[k] = polvere::Foto(f, MisuraArredo(k)[0], MisuraArredo(k)[1], giri[k], 9, k == A_ABETE || k == A_ABETE2 ? 512 : k >= A_CASSA ? 224 : 384); return gArredi[k];
    }
    // arredo coi piedi in p, 'u' pixel per unita' del modello
    static void Metti(int k, Vector2 p, float u, Color c = WHITE, bool gira = false, float rot = 0) { const Texture2D& q = Arr(k); const float* m = MisuraArredo(k); float L = 2 * m[0] * u; DrawTexturePro(q, { 0, 0, (gira ? -1.0f : 1.0f) * q.width, (float)q.height }, { p.x, p.y - m[1] * u, L, L }, { L / 2, L / 2 }, rot, c); }

    struct Figura { std::unique_ptr<bestie::Vivo> v; std::string firma; bool usata = false, nuova = true; Vector2 prima{ 0, 0 }; };
    std::map<int, Figura> figure; scu::Palco palco; float tVisto = 0, faseBoss = 0, xBoss = 0; int prossimoId = 100;
    std::vector<std::unique_ptr<bestie::Vivo>> riserva;      // tiene pronti i modelli delle armi

    bestie::Aspetto AspettoEroe(int g, int arma_) const {
        bestie::Aspetto a; std::string n = std::to_string(g + 1); static const char* og[5] = { "pistola", "mitra", "fucile", "lanciafiamme", "razzi" };
        a.giacca = ColoreDi(Gen(), ("giacca" + n).c_str(), g ? C(0x3e6e4e) : C(0x9a7040)); a.coloreCappello = ColoreDi(Gen(), ("cappello" + n).c_str(), g ? C(0x5a3a20) : C(0x6e4a28)); a.pantaloni = ColoreDi(Gen(), ("calzoni" + n).c_str(), C(0x55668c));
        a.donna = g == 1; a.taglio = g ? 1 : 0; a.capelli = g ? C(0x7a3418) : C(0x3a2618); a.camicia = C(0xe6dcc4); a.sciarpa = g ? C(0x2a7a9a) : C(0xb8322a); a.stivali = C(0x5a3820); a.cappello = "cowboy"; a.oggetto = og[arma_]; a.conBorsa = false; a.conCintura = true; a.conGuanti = true; return a;
    }
    bestie::Aspetto AspettoBandito(int tipo, int comp, int id) const {
        const json& e = NemJ(tipo); bestie::Aspetto a; a.donna = false; a.giacca = ColoreDi(e, "giacca", C(0x9a3c2c)); a.coloreCappello = ColoreDi(e, "cappello", C(0x2c2228)); a.pantaloni = Mescola(a.giacca, C(0x3a3230), 0.72f); a.stivali = C(0x2e1e14); a.conBorsa = false; a.conCintura = true; a.sporco = true;
        a.cappello = comp == 1 ? "sombrero" : comp == 2 ? "bombetta" : "cowboy"; a.oggetto = comp == 1 ? "dinamite" : comp == 2 ? "fucile" : comp == 4 ? "pistola" : "pistola"; a.baffi = comp == 1 || comp == 2; a.taglio = 0; a.sciarpa = comp == 0 ? C(0x34507c) : comp == 1 ? C(0xc86a20) : comp == 4 ? C(0xb0282a) : C(0x5a2a5a); a.camicia = comp == 1 ? C(0xe8dcb8) : C(0x9a8e7a); a.capelli = C(0x2a1c14); a.pelle = comp == 1 ? C(0xb87a50) : C(0xd29a72); (void)id; return a;
    }
    static bestie::Aspetto AspettoOstaggio(int id) {
        bestie::Aspetto a; a.donna = id % 2 != 0; a.conGiacca = false; a.conSciarpa = false; a.conBorsa = false; a.sporco = true; a.camicia = id % 2 ? C(0xd8a8a0) : C(0xe4dcc8); a.pantaloni = id % 2 ? C(0x6a4a5a) : C(0x5c5646); a.conSalopette = id % 2 == 0; a.baffi = id % 2 == 0; a.capelli = id % 2 ? C(0xa8642c) : C(0x8a8078); a.taglio = id % 2 ? 2 : 0; a.stivali = C(0x5a4030); return a;
    }
    // una persona sul palco: 'w' = piedi in pixel del mondo
    int Persona(int id, const bestie::Aspetto& a, bestie::Moto q, Vector2 w, float dt, float misura = 1, float rolla = 0, Color tinta = WHITE, float mischia = 0) {
        Figura& f = figure[id]; std::string fi = a.Firma(); if (!f.v || f.firma != fi) { float gia = f.v ? 1.0f : 0.0f; (void)gia; f.v = bestie::CreaUmano(a, ALTA * misura); f.firma = fi; f.nuova = true; } f.usata = true;
        if (f.nuova) { f.prima = w; f.nuova = false; } if (dt > 1e-5f) { Vector2 v{ (w.x - f.prima.x) / dt, (w.y - f.prima.y) / dt }; if (std::fabs(v.x) > 1500 || std::fabs(v.y) > 3000) v = { 0, 0 }; q.vel = v; }
        f.prima = w; q.pos = { w.x - camX * SG, w.y }; if (q.haBersaglio) q.bersaglio.x -= camX * SG; f.v->scala = ALTA * misura; f.v->Aggiorna(dt, q); if (f.v->PassoOra() && q.aTerra && std::fabs(q.vel.x) > 120) Polverone({ w.x, w.y - 4 }, 2, 60, 14);
        auto at = f.v->Attore(); at.rolla += rolla; at.tinta = tinta; at.mischia = mischia; return palco.Aggiungi(at);
    }
    void Posa(int id, int k, Vector2 schermo, float alfa = 1, float disteso = 0) { auto a = figure[id].v->Attore(); float alto = a.centro.y * a.unita * (1 - disteso) + 0.10f * a.unita * disteso; palco.Posa_(k, { schermo.x + a.centro.x * a.unita, schermo.y - alto }, alfa); }

    void PreparaMacchine() {      // le macchine che servono in questa missione (i conti si fanno mentre si gioca)
        auto Una = [&](int k) {
            if (k < 0 || k >= NNem() || k >= 12) return; const json& e = NemJ(k); int comp = IntDi(e, "comportamento", 0); if (comp < 3) return; Color g = ColoreDi(e, "giacca", C(0x8a8a94)), c = ColoreDi(e, "cappello", C(0x2a2a30)); std::string f = std::to_string(comp) + Esa(g) + Esa(c);
            if (comp == 3) gNem[k].Avvia(f, 14, [=](scu::Modello& M, float q) { polvere::Robot(M, g, c, q, q < 0.0001f); }, 0.34f, 0.29f, -22, 8, 380);
            else if (comp == 4) gNem[k].Avvia(f, 12, [=](scu::Modello& M, float q) { polvere::Cavallo(M, g, q); }, 0.44f, 0.30f, -14, 7, 480);
            else gNem[k].Avvia(f, 6, [=](scu::Modello& M, float q) { polvere::Girocottero(M, g, q); }, 0.37f, 0.03f, -20, 5, 420); };
        for (const char* k : { "nemico1", "nemico2", "nemico3" }) Una(IntDi(Mis(), k, -1));
        if (Mis().value("carro", false) || inCarro) gCarro.Avvia("bisonte", 4, [](scu::Modello& M, float q) { polvere::Bisonte(M, C(0x7a5230), q); }, 0.34f, 0.17f, 18, 8, 380);
        int b = IndBoss(); if (b >= 0) { const json& j = BossJ(b); int asp = std::max(0, std::min(9, IntDi(j, "aspetto", b % 10))); Color col = ColoreDi(j, "colore", C(0x5e5e54)); float mz = std::max(MISURE_BOSS[asp].w, MISURE_BOSS[asp].h) / 200.0f * 1.24f; gBossS.Avvia(std::to_string(asp) + Esa(col), 14, [=](scu::Modello& M, float q) { polvere::Boss(M, asp, col, q); }, mz, MISURE_BOSS[asp].h / 200.0f * 1.04f, -20, 8, std::min(900, (int)(mz * 1000))); }
        riserva.clear(); for (int a = 0; a < 5; a++) riserva.push_back(bestie::CreaUmano(AspettoEroe(giocatore, a), ALTA)); for (int i = 0; i < 2; i++) riserva.push_back(bestie::CreaUmano(AspettoOstaggio(i), ALTA));
        for (int k = 0; k < NNem() && k < 12; k++) { int comp = IntDi(NemJ(k), "comportamento", 0); if (comp == 3 || comp == 5) continue; bool serve = comp <= 1; for (const char* m : { "nemico1", "nemico2", "nemico3" }) serve = serve || IntDi(Mis(), m, -1) == k; if (serve) riserva.push_back(bestie::CreaUmano(AspettoBandito(k, comp, 0), ALTA)); }
    }
    void Prepara() override { PreparaSuoni(); }
    // --- effetti in 3D e fisica dei detriti (pixel del mondo) ---
    struct Rottame { Vector2 p, v; float ang, gira, vita, a, b; int tipo; Color c; };      // tipo 0 legno, 1 bossolo, 2 lamiera
    std::vector<Rottame> rottami; Particelle part;
    void Spargi(Vector2 p, int n, int tipo, Color c, float forza) { for (int i = 0; i < n && rottami.size() < 220; i++) { float s = tipo == 1 ? 1 : Vis(0.6f, 1.5f); rottami.push_back({ { p.x + Vis(-10, 10), p.y + Vis(-10, 10) }, { Vis(-1, 1) * forza, Vis(-1.4f, -0.3f) * forza }, Vis(0, 360), Vis(-900, 900), Vis(1.6f, 3.4f), tipo == 1 ? 13.0f : tipo == 0 ? 34 * s : 22 * s, tipo == 1 ? 5.0f : tipo == 0 ? 8 * s : 13 * s, tipo, Mescola(c, Vis() < 0.5f ? BLACK : WHITE, Vis(0, 0.25f)) }); } }
    void AggiornaRottami(float dt) {
        for (auto& r : rottami) {
            r.vita -= dt; r.v.y += 1500 * dt; float y0 = r.p.y / SG; r.p.x += r.v.x * dt; r.p.y += r.v.y * dt; r.ang += r.gira * dt; float t = Atterra(r.p.x / SG, y0, (r.p.y + 3) / SG, false);
            if (t >= 0 && r.v.y > 0) { r.p.y = t * SG - 3; if (r.v.y > 160) { r.v.y *= -0.42f; r.gira *= 0.7f; } else { r.v.y = 0; r.gira = 0; r.ang = std::round(r.ang / 180) * 180 + 4; } r.v.x *= 0.62f; }
        }
        rottami.erase(std::remove_if(rottami.begin(), rottami.end(), [](const Rottame& r) { return r.vita <= 0; }), rottami.end());
    }
    void Polverone(Vector2 p, int n, float forza, float r, Color c = Color{ 206, 178, 138, 120 }) { for (int i = 0; i < n; i++) part.Aggiungi({ { p.x + Vis(-r, r), p.y + Vis(-4, 4) }, { Vis(-forza, forza), Vis(-forza * 0.7f, 0) }, Vis(0.4f, 0.9f), 0.9f, r * Vis(0.8f, 1.5f), c, 0.94f, -30, false, 6 }); }
    void Scintille(Vector2 p, int n, Color c, float forza) { for (int i = 0; i < n; i++) part.Aggiungi({ p, { Vis(-forza, forza), Vis(-forza, forza * 0.4f) }, Vis(0.15f, 0.4f), 0.4f, Vis(3, 7), c, 0.96f, 900, true, 3 }); }
    void Scoppio(Vector2 p, float r) {      // palla di fuoco, onda d'urto, fumo nero, scintille
        for (int i = 0; i < 16; i++) { float a = Vis(0, 6.28f), v = Vis(0.2f, 1) * r * 5; part.Aggiungi({ { p.x + std::cos(a) * r * 0.2f, p.y + std::sin(a) * r * 0.2f }, { std::cos(a) * v, std::sin(a) * v - 60 }, Vis(0.7f, 1.5f), 1.5f, r * Vis(0.32f, 0.6f), Color{ 44, 36, 34, 190 }, 0.92f, -120, false, 6 }); }
        for (int i = 0; i < 26; i++) { float a = Vis(0, 6.28f), v = Vis(0.1f, 1) * r * 6; Color c = i % 3 == 0 ? Color{ 255, 226, 130, 230 } : i % 3 == 1 ? Color{ 255, 140, 40, 220 } : Color{ 220, 60, 20, 210 }; part.Aggiungi({ p, { std::cos(a) * v, std::sin(a) * v - 40 }, Vis(0.25f, 0.6f), 0.6f, r * Vis(0.22f, 0.5f), c, 0.90f, -80, true, 6 }); }
        part.Aggiungi({ p, { 0, 0 }, 0.35f, 0.35f, r * 1.7f, Color{ 255, 220, 170, 200 }, 1, 0, true, 4 }); Scintille(p, 22, Color{ 255, 200, 90, 255 }, r * 9);
    }

    // ======================= STATO =======================
    Caso caso;
    uint64_t seme = 1, casoInizio = 0;
    Regista regista;
    int missione = 0, vite = 3, bombe = 10, prossimaVita = 20000, record = 0;
    int arma = 0, munizioni = 0;
    bool inCarro = false; float vitaCarro = 0;
    float ex = 60, ey = TERRA, evx = 0, evy = 0; bool aTerra = true; int dir = 1, mira = 0; float gradiMira = 0, miraVista = 0, tMostra = 0;
    float tSparo = 0, tInv = 0, tMorto = 0, tAnim = 0, tLancio = 0, tCannone = 0, tDiscesa = 0;
    float camX = 0, lunghezza = 2000; bool alBoss = false, arena = false;
    float timer = 60, tSecondo = 0, tFine = -1, tScritta = 0, tScosse = 0, tMissione = 0, tLampo = 0;
    std::string scritta, sotto;
    int ostaggiLiberati = 0, ostaggiTotali = 0;
    std::vector<Ogg> oggetti;
    std::vector<Piatt> piatt;
    std::vector<Prig> prigionieri;
    std::vector<Nemico> nemici;
    std::vector<Proiettile> colpi;
    std::vector<Premio> premi;
    std::vector<Boom> boom;
    std::vector<Fumo> fumo;
    std::vector<Arrivo> arrivi;
    std::vector<TestoVolante> testi;
    bool carroLibero = false; float carroX = 0, carroY = TERRA;
    BossP boss;
    float autoT = 0; bool autoFuoco = false;

    // ======================= PARTITA =======================
    void Nuova(uint64_t s, int g) override {
        seme = s; giocatore = g;
        caso.Semina(s ^ 0x9071E5ull);
        regista = Regista{};
        missione = 0; vite = IntDi(Gen(), "vite", 3); bombe = IntDi(Gen(), "bombe", 10); prossimaVita = IntDi(Gen(), "vitaExtra", 20000);
        punteggio = 0; tempo = 0; finito = vinto = false; puntiDiControllo = 0;
        arma = 0; munizioni = 0; inCarro = false; vitaCarro = 0; ostaggiLiberati = 0;
        LeggiRecord();
        IniziaMissione(false);
    }
    void LeggiRecord() { std::ifstream f(FileAccanto(".record")); record = 0; if (f) f >> record; }
    void ScriviRecord() { if (punteggio <= record) return; record = punteggio; std::ofstream f(FileAccanto(".record")); if (f) f << record; }
    void Checkpoint() { casoInizio = caso.s; puntiDiControllo++; }
    // le prime missioni sono piu' tranquille, le ultime piu' cattive
    float Crescita() const { return 0.72f + 0.035f * std::min(missione, 12); }
    int IndBoss() const { int b = IntDi(Mis(), "boss", -1); return b >= 0 && b < (int)cfg["boss"].size() ? b : -1; }
    float VitaCarroMax() const { return NumDi(Armi(), "carro", 6); }

    void AggiungiCasse(float x, int n) {
        auto Una = [&](float cx, float cy) {
            oggetti.push_back({ 0, cx, cy, 2 });
            piatt.push_back({ cx - 1, cx + 16, cy - 13, true, (int)oggetti.size() - 1 });
        };
        Una(x, TERRA);
        if (n >= 2) Una(x + 15, TERRA);
        if (n >= 3) Una(x + 7, TERRA - 13);
    }
    void AggiungiImpalcatura(float x) {
        for (auto& o : oggetti) if (o.tipo == 3 && std::fabs(o.x - x) < 70) return;
        oggetti.push_back({ 3, x, TERRA, 999 });
        piatt.push_back({ x - 28, x + 28, TERRA - 80, false, -1 });
    }
    void IniziaMissione(bool alBossOra) {
        Checkpoint();
        alBoss = alBossOra; arena = false;
        tMissione = 0; tFine = -1; timer = (float)IntDi(Mis(), "tempo", 60); tSecondo = 0;
        oggetti.clear(); piatt.clear(); prigionieri.clear(); nemici.clear(); colpi.clear(); premi.clear(); boom.clear(); fumo.clear(); arrivi.clear(); testi.clear();
        boss = BossP{}; part.v.clear(); rottami.clear(); PreparaMacchine();
        if (!alBossOra) { inCarro = false; vitaCarro = 0; ostaggiLiberati = 0; }
        int sch = std::max(3, std::min(40, IntDi(Mis(), "schermi", 10)));
        lunghezza = (float)sch * LW;
        float dens = std::max(0.2f, NumDi(Mis(), "densita", 1));
        std::vector<int> tipi;
        for (const char* k : { "nemico1", "nemico2", "nemico3" }) { int t = IntDi(Mis(), k, -1); if (t >= 0 && t < NNem() && t < 12) tipi.push_back(t); }
        float x = 300;
        while (x < lunghezza - 520) {
            int r = caso.I(0, 9);
            if (r < 3) AggiungiCasse(x + caso.F(20, 60), caso.I(1, 3));
            else if (r < 5) AggiungiImpalcatura(x + 30);
            else if (r < 6) oggetti.push_back({ caso.P(0.4f) ? 2 : 1, x + caso.F(0, 50), TERRA, 3 });
            else if (r < 7) oggetti.push_back({ 4, x + caso.F(0, 50), TERRA, 999 });
            else oggetti.push_back({ 5, x + caso.F(0, 60), TERRA + caso.F(4, 24), 999 });
            if (!tipi.empty()) {
                int t = tipi[caso.I(0, (int)tipi.size() - 1)];
                int comp = IntDi(NemJ(t), "comportamento", 0);
                int q = comp >= 3 ? 1 : std::max(1, std::min(5, (int)std::round(caso.F(1, 2.6f) * dens)));
                Arrivo a{ x + caso.F(0, 60), t, q };
                if (comp == 2) { AggiungiImpalcatura(a.x); a.alto = true; a.quanti = 1; }
                arrivi.push_back(a);
            }
            x += caso.F(130, 220) / std::max(0.5f, dens);
        }
        int no = std::max(0, std::min(20, IntDi(Mis(), "ostaggi", 4)));
        ostaggiTotali = no;
        for (int i = 0; i < no; i++) prigionieri.push_back({ 220 + (lunghezza - 720) * (i + 0.5f) / no + caso.F(-40, 40), TERRA }), prigionieri.back().id = prossimoId++;
        carroLibero = Mis().value("carro", false) && !inCarro;
        carroX = 520 + caso.F(0, 120); carroY = TERRA;
        if (!alBossOra) {
            camX = 0; ex = 50; ey = -20; evx = evy = 0; aTerra = false; dir = 1; tInv = 2; tMorto = 0;
            scritta = "MISSIONE " + std::to_string(missione + 1); sotto = TestoDi(Mis(), "nome", ""); tScritta = 3.2f;
            SuonaMusica(BranoDi(TestoDi(Mis(), "musica", "Polvere - Canyon")));
        } else InizioArena();
    }
    void InizioArena() {
        arena = true; for (auto& a : arrivi) a.fatto = true;      // chi non e' ancora arrivato non entra nell'arena
        camX = lunghezza - LW;
        if (ex < camX + 20 || !alBoss) { ex = camX + 60; ey = TERRA; evx = evy = 0; aTerra = true; }
        tMorto = 0; tInv = 1.5f;
        timer = (float)IntDi(Mis(), "tempo", 60);
        int bi = IndBoss();
        if (bi < 0) return;
        const json& bj = BossJ(bi);
        boss = BossP{};
        boss.vivo = true; boss.indice = bi;
        boss.aspetto = std::max(0, std::min(9, IntDi(bj, "aspetto", bi % 10)));
        boss.comp = std::max(0, std::min(4, IntDi(bj, "comportamento", 0)));
        boss.hpMax = boss.hp = NumDi(bj, "vita", 150) * (0.85f + 0.15f * regista.sfida);
        float W = (float)MISURE_BOSS[boss.aspetto].w;
        boss.x = lunghezza + W / 2 + 10;
        boss.y = boss.comp == 1 ? 104 : TERRA;
        boss.bersX = boss.comp == 4 ? lunghezza - W * 0.42f : boss.comp == 1 ? lunghezza - LW / 2.0f : lunghezza - W / 2 - 30;
        boss.ingresso = 2.6f;
        if (boss.comp == 3) { boss.x = boss.bersX; boss.sotto = true; boss.yOff = (float)MISURE_BOSS[boss.aspetto].h; boss.ingresso = 0.5f; }
        Suona("ps_allarme");
        scritta = "ATTENZIONE!"; sotto = TestoDi(bj, "nome", NOMI_ASPETTI[boss.aspetto]); tScritta = 3;
        SuonaMusica(BranoDi(TestoDi(bj, "musica", "Polvere - Boss")));
    }
    void InizioBoss() { Checkpoint(); alBoss = true; InizioArena(); }
    void MissioneCompiuta() {
        int bonus = ostaggiLiberati * 1000;
        punteggio += bonus;
        bool ultima = missione + 1 >= NMis();
        scritta = ultima ? TestoDi(Gen(), "fine", "VITTORIA!") : "MISSIONE COMPIUTA!";
        sotto = "OSTAGGI LIBERATI " + std::to_string(ostaggiLiberati) + "/" + std::to_string(ostaggiTotali) + "   BONUS " + std::to_string(bonus);
        tScritta = 4.5f; tFine = 4.8f;
        Suona("ps_missione");
        regista.TappaFinita(tMissione, lunghezza / LW * 9);
        for (auto& c : colpi) if (c.nemico) c.vita = 0;
        for (auto& n : nemici) if (n.stato == 0) { n.stato = 1; n.t = 0; n.vy = -80; }
        ScriviRecord();
    }

    // --- terreno e piattaforme ---
    bool PiattViva(const Piatt& p) const { return p.ogg < 0 || (p.ogg < (int)oggetti.size() && oggetti[p.ogg].vivo); }
    float Atterra(float x, float yPrima, float yOra, bool attraversa) const {
        float best = yOra >= TERRA ? TERRA : -1;
        for (auto& p : piatt) {
            if (!PiattViva(p) || x < p.x0 || x > p.x1 || (attraversa && !p.solida)) continue;
            if (yPrima <= p.y + 0.5f && yOra >= p.y && (best < 0 || p.y < best)) best = p.y;
        }
        return best;
    }
    bool SuPiattaformaSottile(float x, float y) const {
        for (auto& p : piatt) if (PiattViva(p) && !p.solida && x >= p.x0 && x <= p.x1 && std::fabs(y - p.y) < 0.6f) return true;
        return false;
    }

    // --- effetti ---
    void Esplosione(float x, float y, float r, bool grande = false) {
        Scoppio({ x * SG, y * SG }, r * SG * 0.55f); Spargi({ x * SG, y * SG }, grande ? 16 : 7, grande ? 2 : 0, grande ? C(0x7a7a84) : C(0x7a5434), grande ? 620.0f : 420.0f);
        boom.push_back({ x, y, 0, grande ? 1.1f : 0.6f + r / 80, r, (unsigned)(x * 13 + y * 7 + tempo * 1000) });
        tScosse = std::max(tScosse, grande ? 0.5f : 0.22f);
        Suona(grande ? "ps_boom" : "ps_esplosione");
    }
    void Testo(float x, float y, const std::string& t, Color c = Color{ 255, 230, 140, 255 }) { testi.push_back({ x, y, t, 1.0f, c }); }
    void Punti(int p, float x, float y) { punteggio += p; Testo(x, y, std::to_string(p)); }

    // --- l'eroe ---
    Rectangle ScatolaEroe() const { return inCarro ? Rectangle{ ex - 22, ey - 30, 44, 30 } : Rectangle{ ex - 6, ey - 36, 12, 36 }; }
    void ColpitoEroe() {
        if (tMorto > 0 || tInv > 0 || tFine >= 0) return;
        if (inCarro) {
            vitaCarro -= 1; tInv = 0.5f; Suona("ps_metallo");
            if (vitaCarro <= 0) { Esplosione(ex, ey - 16, 30, true); inCarro = false; evy = -220; aTerra = false; tInv = 2; }
            return;
        }
        tMorto = 1.6f; evy = -120; Suona("ps_morte");
        regista.VitaPersa();
        vite--;
        for (int i = 0; i < 14; i++) fumo.push_back({ ex, ey - 20, Vis(-60, 60), Vis(-90, 10), 0.6f, 0.6f, 1, Color{ 255, 220, 120, 255 } });
    }
    void Rinasci() {
        if (vite <= 0) { finito = true; vinto = false; ScriviRecord(); return; }
        ex = std::max(camX + 50, std::min(ex, camX + LW - 60)); ey = TERRA - 70; evy = 0; evx = 0; aTerra = false;
        tInv = 2.5f; arma = 0; munizioni = 0; bombe = std::max(bombe, IntDi(Gen(), "bombe", 10));
        timer = (float)IntDi(Mis(), "tempo", 60);
    }
    void Colpo(float x, float y, float vx, float vy, int tipo, float vita, float danno, bool nemico, float r = 2) {
        colpi.push_back({ x, y, vx, vy, tipo, vita, danno, nemico, r });
    }
    void Spara(const Pad& pad, float dt) {
        tSparo -= dt; tCannone -= dt; tLancio -= dt;
        float sx = (float)dir;
        if (inCarro) {
            if (pad.fuoco && tSparo <= 0) {
                tSparo = 0.09f;
                Vector2 cn = Canna(gradiMira, 1); float a = gradiMira * DEG2RAD, j = Vis(-2, 2); Colpo(ex + cn.x * sx + (mira == 1 ? j : 0), ey - 8 + cn.y + (mira == 1 ? 0 : j), std::cos(a) * sx * 330, -std::sin(a) * 330, 1, 1.2f, 1, false); Bossolo(ex + 8 * sx, ey - 42); tMostra = 0.3f;
                Suona("ps_mitra", 0.7f); regista.Sparo();
            }
            if (pad.bombaP && tCannone <= 0) {
                tCannone = 0.7f; Colpo(ex + sx * 32, ey - 30, sx * 230, -70, 5, 3, 10, false, 3);
                Suona("ps_cannone"); tScosse = std::max(tScosse, 0.15f);
                fumo.push_back({ ex + sx * 34, ey - 30, sx * 20, -10, 0.4f, 0.4f, 4, Color{ 230, 230, 230, 200 } });
            }
            return;
        }
        if (arma == 0 && pad.fuocoP) tSparo = std::min(tSparo, 0.0f);
        if (pad.fuoco && tSparo <= 0 && mira == 0) {   // a bruciapelo: colpo col calcio dell'arma
            for (auto& n : nemici)
                if (n.stato == 0 && n.comp <= 3 && (n.x - ex) * sx > -4 && (n.x - ex) * sx < 24 && std::fabs(n.y - ey) < 20) {
                    DanneggiaNemico(n, 3); tSparo = 0.3f; Suona("ps_metallo", 0.5f, 0.6f);
                    fumo.push_back({ n.x, n.y - 30, sx * 30, -30, 0.3f, 0.3f, 1, Color{ 255, 240, 200, 255 } });
                    break;
                }
        }
        if (pad.fuoco && tSparo <= 0) {
            const float cad[5] = { 0.22f, 0.075f, 0.5f, 0.05f, 0.35f };
            tSparo = cad[arma];
            Vector2 cn = Canna(gradiMira, arma); tMostra = 0.6f;
            float x0 = ex + cn.x * sx, y0 = ey + cn.y;
            const float ang = gradiMira * DEG2RAD, dx = std::cos(ang) * sx, dy = -std::sin(ang); if (arma <= 2) Bossolo(ex + cn.x * 0.5f * sx, ey - 34); if (arma == 2 || arma == 4) Polverone({ x0 * SG, y0 * SG }, 3, 70, 16, C(0xe8e4dc, 120));
            switch (arma) {
                case 0: Colpo(x0, y0, dx * 300, dy * 300, 0, 1.2f, 1, false); Suona("ps_pistola", 0.8f); break;
                case 1: { float j = Vis(-2.5f, 2.5f); Colpo(x0 + dy * j, y0 + dx * j, dx * 330, dy * 330, 1, 1.2f, 1, false); Suona("ps_mitra", 0.8f); break; }
                case 2: for (int k = -2; k <= 2; k++) { float a = std::atan2(dy, dx) + k * 0.12f; Colpo(x0, y0, std::cos(a) * 280, std::sin(a) * 280, 2, 0.22f, 2.5f, false); } Suona("ps_pallettoni"); break;
                case 3: { float a = std::atan2(dy, dx) + Vis(-0.12f, 0.12f); Colpo(x0, y0, std::cos(a) * 170, std::sin(a) * 170, 3, 0.4f, 0.6f, false, 3); if ((int)(tempo * 20) % 3 == 0) Suona("ps_fiamme", 0.7f); break; }
                case 4: Colpo(x0, y0, dx * 120, dy * 120, 4, 2.5f, 6, false, 2); Suona("ps_razzo"); break;
            }
            regista.Sparo();
            if (arma > 0 && --munizioni <= 0) { arma = 0; munizioni = 0; Testo(ex, ey - 60, "PISTOLA", Color{ 200, 220, 255, 255 }); }
        }
        if (pad.bombaP && bombe > 0 && tLancio <= 0) {
            bombe--; tLancio = 0.3f;
            Colpo(ex + sx * 4, ey - 36, sx * 110 + evx * 0.5f, -170, 6, 4, 8, false, 2);
            Suona("ps_lancio");
        }
    }
    void Bossolo(float x, float y) { if (rottami.size() < 200) rottami.push_back({ { x * SG, y * SG }, { -dir * Vis(60, 220), Vis(-420, -260) }, Vis(0, 360), Vis(-1400, 1400), 2.2f, 13, 5, 1, C(0xe0b050) }); }
    // dove puntano le braccia: davanti, in alto, sotto; se davanti c'e' solo una cassa bassa, la canna si abbassa da sola
    float GradiMira() const {
        if (mira == 1) return 90; if (mira == 2) return -80; if (inCarro) return 0;
        float vicino = 95; for (auto& n : nemici) if (n.stato == 0 && n.giu < 0.5f && (n.x - ex) * dir > 0 && std::fabs(n.y - ey) < 30) vicino = std::min(vicino, std::fabs(n.x - ex));
        float g = 0; for (auto& o : oggetti) { if (!o.vivo || o.tipo > 2 || o.y > ey + 2 || o.y < ey - 20) continue; float d = (o.x + 6 - ex) * dir; if (d > 30 && d < vicino) { vicino = d; g = -std::atan2(28.0f - (ey - o.y), d) * RAD2DEG; } } return g;
    }
    void AggiornaEroe(float dt, const Pad& pad) {
        if (tMorto > 0) {
            tMorto -= dt;
            evy += 400 * dt; ey = std::min(TERRA, ey + evy * dt);
            if (tMorto <= 0) Rinasci();
            return;
        }
        tInv = std::max(0.0f, tInv - dt);
        float vel = inCarro ? 58 : NumDi(Gen(), "velocita", 72);
        evx = pad.x * vel;
        if (std::fabs(pad.x) > 0.2f) dir = pad.x > 0 ? 1 : -1;
        mira = (pad.su || pad.y < -0.5f) ? 1 : ((pad.giu || pad.y > 0.5f) && !aTerra && !inCarro ? 2 : 0); gradiMira = GradiMira();
        if (pad.saltoP) {
            if (inCarro && (pad.giu || pad.y > 0.5f)) {
                inCarro = false; carroLibero = true; carroX = ex; carroY = ey; evy = -200; aTerra = false; tInv = std::max(tInv, 0.5f);
            } else if (aTerra) {
                if ((pad.giu || pad.y > 0.5f) && !inCarro && SuPiattaformaSottile(ex, ey)) { tDiscesa = 0.25f; ey += 1; }
                else { evy = -std::sqrt(2 * 520 * (inCarro ? 30 : 46) * NumDi(Gen(), "salto", 1)); aTerra = false; Suona("ps_salto", 0.6f); }
            }
        }
        tDiscesa -= dt;
        float xp = ex;
        ex += evx * dt;
        float mezzo = inCarro ? 20 : 6;
        for (auto& p : piatt)
            if (p.solida && PiattViva(p) && ey > p.y + 2 && ex + mezzo > p.x0 && ex - mezzo < p.x1 && !(xp + mezzo > p.x0 && xp - mezzo < p.x1)) ex = xp;
        float minX = camX + 8, maxX = std::min(camX + LW - 8, lunghezza - 8);
        ex = std::max(minX, std::min(maxX, ex));
        evy += 520 * dt;
        float yp = ey;
        ey += evy * dt;
        aTerra = false;
        float t = Atterra(ex, yp, ey, tDiscesa > 0);
        if (t >= 0 && evy >= 0) { if (evy > 120) Polverone({ ex * SG, t * SG - 4 }, 7, 170, 18); ey = t; evy = 0; aTerra = true; }
        if (std::fabs(evx) > 1) tAnim += dt;
        if (!inCarro && carroLibero && std::fabs(ex - carroX) < 18 && std::fabs(ey - carroY) < 24 && tInv < 0.4f) {
            inCarro = true; vitaCarro = VitaCarroMax(); carroLibero = false; Suona("ps_carro");
            Testo(ex, ey - 50, "BISONTE!", Color{ 255, 200, 90, 255 });
        }
        if (inCarro && aTerra && std::fabs(evx) > 1 && (int)(tempo * 10) % 3 == 0)
            fumo.push_back({ ex - dir * 20, ey - 42, Vis(-6, 6), -24, 0.8f, 0.8f, 2, Color{ 200, 200, 200, 150 } });
        Spara(pad, dt);
    }

    static float Mischia(float a, float b, float k) { return a + (b - a) * k; }
    void Lampo(Vector2 q) { q = { q.x * SG, q.y * SG }; part.Aggiungi({ q, { 0, 0 }, 0.08f, 0.08f, 34, C(0xffc860), 1, 0, true, 5 }); Polverone(q, 2, 40, 9, C(0xe8e4dc, 110)); }
    // velocita' per arrivare in (tx, ty) in T secondi con gravita' g
    static Vector2 Lancio(float x0, float y0, float tx, float ty, float T, float g) { return { (tx - x0) / T, (ty - y0) / T - 0.5f * g * T }; }

    // --- nemici ---
    Rectangle ScatolaNemico(const Nemico& n) const {
        switch (n.comp) {
            case 3: return { n.x - 11, n.y - 50, 22, 50 };
            case 4: return { n.x - 22, n.y - 48, 44, 48 };
            case 5: return { n.x - 20, n.y - 9, 40, 18 };
            default: return n.giu > 0.5f ? Rectangle{ n.x - 9, n.y - 27, 18, 27 } : Rectangle{ n.x - 8, n.y - 46, 16, 46 };
        }
    }
    int Vivi() const { int k = 0; for (auto& n : nemici) if (n.stato == 0) k++; return k; }
    float Astuzia() const { return Limita(NumDi(Gen(), "astuzia", 0.6f) * (0.7f + 0.05f * missione), 0, 1); }
    static float AngoloVerso(const Nemico& n, float x, float y) { return Limita(std::atan2(n.y - 34.5f - y, std::fabs(x - n.x)) * RAD2DEG, -80, 85); }
    Vector2 CannaNemico(const Nemico& n) const { Vector2 c = Canna(n.mira, n.comp == 2 ? 2 : 0); return { n.x + c.x * n.dir, n.y + c.y }; }
    // un riparo (sacchi o casse) fra il bandito e l'eroe
    bool TrovaRiparo(Nemico& n) const {
        float best = 95; bool trovato = false; for (auto& o : oggetti) { if (!o.vivo || (o.tipo != 4 && o.tipo != 0) || o.y < TERRA - 1) continue; float cx = o.tipo == 4 ? o.x : o.x + 7, lato = cx > ex ? 1.0f : -1.0f, p = cx + lato * (o.tipo == 4 ? 20 : 16), d = std::fabs(p - n.x); if (std::fabs(cx - ex) < 60 || d > best) continue; bool preso = false; for (auto& m : nemici) preso = preso || (&m != &n && m.stato == 0 && m.riparo && std::fabs(m.xRiparo - p) < 8); if (preso) continue; best = d; n.xRiparo = p; trovato = true; } return trovato;
    }
    void NuovoNemico(int tipo, float x, bool alto, int i) {
        const json& e = NemJ(tipo);
        Nemico n; n.id = prossimoId++; n.aggira = caso.P(0.35f * Astuzia());
        n.tipo = tipo; n.comp = std::max(0, std::min(5, IntDi(e, "comportamento", 0)));
        n.hp = NumDi(e, "vita", 1);
        n.tFuoco = caso.F(0.8f, 1.8f);
        n.x = x + i * 18; n.y = TERRA;
        if (n.comp == 5) { n.x = camX + LW + 30 + i * 40; n.y = n.baseY = caso.F(34, 56); }
        else if (n.comp == 4) { n.x = camX + LW + 30 + i * 60; n.vx = -150 * NumDi(e, "velocita", 1); }
        else if (alto) { n.y = TERRA - 80; n.x = x; }
        else if (n.x < camX + LW + 10) { if (caso.P(0.18f)) { n.x = camX - 14 - i * 18; n.dir = 1; } else n.x = camX + LW + 12 + i * 18; }
        nemici.push_back(n);
    }
    void DanneggiaNemico(Nemico& n, float d) {
        if (n.stato != 0) return;
        n.hp -= d; n.lampo = 0.08f;
        regista.Bersaglio();
        if (n.comp == 3 || n.comp == 5) Suona("ps_metallo", 0.6f);
        if (n.hp > 0) return;
        n.stato = 1; n.t = 0; n.vy = -90; n.vx = -n.dir * 40; n.giu = 0; if (n.comp <= 2 || n.comp == 4) Polverone({ n.x * SG, (n.y - 26) * SG }, 4, 120, 14); else Spargi({ n.x * SG, (n.y - 25) * SG }, 12, 2, C(0x8a8a94), 520);
        Punti(IntDi(NemJ(n.tipo), "punti", 100), n.x, n.y - 50);
        Suona("ps_bandito", 0.8f, Vis(0.85f, 1.2f));
        if (n.comp == 5 || n.comp == 3 || n.comp == 4) {
            Esplosione(n.x, n.y - (n.comp == 5 ? 0 : 20), 20, n.comp == 5);
            if (n.comp == 5) { n.vy = 20; n.vx = -30; }
        }
        // a volte lascia qualcosa
        if (caso.P(n.comp >= 3 ? 0.5f : 0.06f)) premi.push_back({ n.x, n.y - 20, -90, caso.P(0.5f) ? 5 : 6 });
    }
    void AggiornaNemici(float dt) {
        float sfida = regista.sfida;
        for (auto& n : nemici) {
            const json& e = NemJ(n.tipo);
            float vel = NumDi(e, "velocita", 1), fuoco = NumDi(e, "fuoco", 1);
            n.lampo -= dt; n.t += dt; n.tMostra -= dt; n.tSchiva -= dt;
            if (n.stato == 1) {   // colpito: vola indietro e cade
                n.vy += 400 * dt; n.x += n.vx * dt; n.y += n.vy * dt;
                if (n.comp == 5 && n.y > TERRA - 8) { n.y = TERRA - 8; if (n.t < 5) { Esplosione(n.x, n.y, 26, true); n.t = 5; } }
                else if (n.y >= n.yPiatt && n.comp != 5) { n.y = n.yPiatt; n.vx *= 0.8f; }
                continue;
            }
            float dx = ex - n.x;
            if (n.comp != 4) n.dir = dx < 0 ? -1 : 1;
            bool visibile = n.x > camX - 10 && n.x < camX + LW + 10;
            if (visibile) n.tFuoco -= dt * fuoco * (0.6f + 0.4f * sfida) * Crescita();
            float sx = (float)n.dir;
            switch (n.comp) {
                case 0: {   // pistolero: si ripara, sbuca, spara; schiva i colpi; qualcuno passa alle spalle
                    if (n.stato == 2) { n.x -= sx * 58 * vel * dt; n.giu = 0; if (n.t > 0.6f) n.stato = 0; break; }
                    const float furbo = Astuzia(); bool cammina = false; float meta = ex - sx * 78;
                    if (n.aggira && !arena) { float altro = ex + sx * 90; if (n.riparo || std::fabs(dx) > 200) altro = meta; if (n.x > camX + 20 && n.x < camX + LW - 20) meta = altro; if (std::fabs(n.x - meta) < 14) n.aggira = false; }
                    else if (!n.riparo && furbo > 0.05f && std::fabs(dx) > 70 && TrovaRiparo(n)) n.riparo = true;
                    if (n.riparo) { if (std::fabs(dx) < 46 || (n.xRiparo - ex) * (n.x - ex) < 0) { n.riparo = false; n.giu = 0; } else meta = n.xRiparo; }
                    if (std::fabs(n.x - meta) > 5 && (n.riparo || n.aggira || std::fabs(dx) > 78) && n.t > 0.3f) { float v = (meta > n.x ? 1 : -1) * (n.aggira ? 60 : 36) * vel; n.x += v * dt; n.tAnim += dt; cammina = true; if (n.aggira || n.riparo) n.dir = v > 0 ? 1 : -1; }
                    n.giu = n.riparo && !cammina && n.tFuoco > 0.65f && n.tMostra <= 0 ? 1.0f : 0.0f; n.mira = AngoloVerso(n, ex, ey - 20);
                    if (!cammina && !n.giu && n.tSchiva <= 0 && furbo > 0) for (auto& c : colpi) if (!c.nemico && c.tipo <= 2 && (n.x - c.x) * c.vx > 0 && std::fabs(n.x - c.x) < 46 && c.y > n.y - 46 && c.y < n.y) { n.tSchiva = 1.6f; if (caso.P(furbo * 0.45f)) { n.vy = -190; } break; }
                    if (n.tFuoco <= 0 && std::fabs(dx) < 230 && visibile && tMorto <= 0 && !cammina) {
                        n.tFuoco = caso.F(1.4f, 2.6f) * (n.riparo ? 0.85f : 1); n.t = 0; n.tMostra = 0.35f; n.dir = dx < 0 ? -1 : 1; Vector2 cn = CannaNemico(n); const float vp = 110 * (0.85f + 0.15f * sfida); float vy = std::fabs(ey - n.y) > 20 ? (ey - 18 - cn.y) / std::max(0.4f, std::fabs(ex - cn.x) / vp) : 0;
                        Colpo(cn.x, vy == 0 ? n.y - 32 : cn.y, (float)n.dir * vp, vy, 10, 3, 1, true, 1); Lampo(cn);
                        Suona("ps_nemico", 0.5f);
                    }
                    break;
                }
                case 1: {   // dinamitardo
                    float d = std::fabs(dx);
                    if (d < 90) { n.x -= sx * 30 * vel * dt; n.tAnim += dt; }
                    else if (d > 150) { n.x += sx * 30 * vel * dt; n.tAnim += dt; }
                    if (n.tFuoco <= 0 && d < 230 && visibile && tMorto <= 0) {
                        n.tFuoco = caso.F(2.0f, 3.2f); n.t = 0;
                        Vector2 v = Lancio(n.x - sx * 6, n.y - 50, ex + caso.F(-28, 28) * (1.3f - Astuzia()) + evx * (0.3f + 0.6f * Astuzia()), ey - 8, 1.1f, 360);
                        Colpo(n.x - sx * 6, n.y - 50, Limita(v.x, -170, 170), v.y, 11, 6, 1, true, 2);
                        Suona("ps_lancio", 0.6f);
                    }
                    break;
                }
                case 2: {   // cecchino: segue col mirino, si ferma un istante e spara dove l'eroe sta per arrivare
                    if (n.tFuoco > 0.25f || !visibile) { float T = std::fabs(dx) / 125, mx = ex + evx * T * Astuzia() * 0.9f, my = ey - 18, k = std::min(1.0f, dt * 7); if (n.xMira == 0) { n.xMira = mx; n.yMira = my; } n.xMira += (mx - n.xMira) * k; n.yMira += (my - n.yMira) * k; } n.mira = AngoloVerso(n, n.xMira, n.yMira);
                    if (n.tFuoco <= 0 && visibile && tMorto <= 0) {
                        n.tFuoco = caso.F(2.2f, 3.4f); n.t = 0; n.tMostra = 0.35f; Vector2 cn = CannaNemico(n); float ax = n.xMira - cn.x, ay = n.yMira - cn.y, l = std::max(1.0f, std::sqrt(ax * ax + ay * ay)), vp = 125 * (0.85f + 0.15f * sfida);
                        Colpo(cn.x, cn.y, ax / l * vp, ay / l * vp, 10, 3.4f, 1, true, 1); Lampo(cn);
                        Suona("ps_nemico", 0.5f);
                    }
                    break;
                }
                case 3:   // robot a vapore
                    { float ira = n.hp < NumDi(e, "vita", 8) * 0.5f ? 1 + 1.1f * Astuzia() : 1; if (std::fabs(dx) > 40) { n.x += sx * 20 * vel * ira * dt; n.tAnim += dt * ira; } }
                    if (n.tFuoco <= 0 && std::fabs(dx) < 60 && tMorto <= 0) {
                        n.tFuoco = 2.2f; n.t = 0;
                        for (int k = 0; k < 4; k++) Colpo(n.x + sx * 24, n.y - 25 + Vis(-3, 3), sx * (60 + k * 22), Vis(-10, 10), 14, 0.55f, 1, true, 3);
                    }
                    break;
                case 4:   // cavaliere meccanico
                    n.x += n.vx * dt; n.dir = n.vx < 0 ? -1 : 1; n.tAnim += dt;
                    if (n.tFuoco <= 0 && std::fabs(dx) < 140 && visibile) {
                        n.tFuoco = 99;
                        n.tMostra = 0.35f; float ax = ex - n.x, ay = ey - 18 - (n.y - 54), l = std::max(1.0f, std::sqrt(ax * ax + ay * ay)), f = Astuzia(); Colpo(n.x + n.dir * 20, n.y - 54, Mischia(n.dir * 150.0f, ax / l * 150, f), Mischia(0, ay / l * 150, f), 10, 3, 1, true, 1);
                        Suona("ps_nemico", 0.5f);
                    }
                    if (CheckCollisionRecs(ScatolaNemico(n), ScatolaEroe())) ColpitoEroe();
                    break;
                case 5: {   // girocottero
                    float bx = ex + evx * 0.7f * Astuzia() + 30 * std::sin(n.t * 0.8f);
                    n.x += Limita(bx - n.x, -1, 1) * 50 * vel * dt;
                    n.y = n.baseY + 4 * std::sin(n.t * 2);
                    n.tAnim += dt;
                    if (n.tFuoco <= 0 && std::fabs(dx) < 50 && visibile) { n.tFuoco = caso.F(1.6f, 2.6f); Colpo(n.x, n.y + 10, 0, 20, 12, 6, 1, true, 3); }
                    break;
                }
            }
            if (n.comp <= 3) {   // gravita' (e piattaforme)
                n.vy += 520 * dt;
                float yp = n.y; n.y += n.vy * dt;
                float t = Atterra(n.x, yp, n.y, false);
                if (t >= 0 && n.vy >= 0) { n.y = t; n.vy = 0; n.yPiatt = t; } else if (n.vy < 0) n.yPiatt = TERRA;
                if (n.y > TERRA) n.y = TERRA;
                n.x = std::min(n.x, lunghezza - 6);
            }
            if (n.comp <= 1 && !n.riparo) for (auto& m : nemici) if (&m != &n && m.stato == 0 && m.comp <= 1 && std::fabs(m.x - n.x) < 15 && std::fabs(m.y - n.y) < 20) n.x += (n.x > m.x || (n.x == m.x && n.id > m.id) ? 1 : -1) * 22 * dt;      // non si ammucchiano
            // fugge davanti alla dinamite che sta per scoppiare
            if (n.comp <= 1 && n.stato == 0)
                for (auto& c : colpi) if (!c.nemico && c.tipo == 6 && std::fabs(c.x - n.x) < 36 && c.vy > 0) { n.stato = 2; n.t = 0; break; }
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [&](const Nemico& n) {
            return (n.stato == 1 && n.t > 1.1f && n.t < 5) || n.t > 5.6f || n.x < camX - 70 || n.x > camX + LW + 260; }), nemici.end());
    }

    // --- colpi ---
    void Scoppia(Proiettile& c) {
        c.vita = 0;
        float r = c.tipo == 5 ? 28 : c.tipo == 6 ? 24 : c.tipo == 4 ? 16 : 20;
        Esplosione(c.x, c.y, r, c.tipo == 5);
        if (c.nemico) {
            Rectangle h = ScatolaEroe();
            float cx = h.x + h.width / 2, cy = h.y + h.height / 2;
            if ((cx - c.x) * (cx - c.x) + (cy - c.y) * (cy - c.y) < (r + 6) * (r + 6)) ColpitoEroe();
            return;
        }
        for (auto& n : nemici) {
            Rectangle b = ScatolaNemico(n);
            float cx = b.x + b.width / 2, cy = b.y + b.height / 2;
            if ((cx - c.x) * (cx - c.x) + (cy - c.y) * (cy - c.y) < (r + b.width / 2) * (r + b.width / 2)) DanneggiaNemico(n, c.danno);
        }
        if (boss.vivo) { Rectangle b = ScatolaBoss(); if (CheckCollisionCircleRec({ c.x, c.y }, r, b)) ColpisciBoss(c.danno, c.x, c.y); }
        for (int i = 0; i < (int)oggetti.size(); i++)
            if (oggetti[i].vivo && oggetti[i].tipo <= 2 && std::fabs(oggetti[i].x + 7 - c.x) < r + 8 && std::fabs(oggetti[i].y - 7 - c.y) < r + 8) RompiOggetto(i);
        for (auto& p : prigionieri) if (p.stato == 0 && std::fabs(p.x - c.x) < r + 6 && std::fabs(p.y - 20 - c.y) < r + 20) LiberaOstaggio(p);
    }
    void RompiOggetto(int i) {
        Ogg& o = oggetti[i];
        if (!o.vivo) return;
        o.vivo = false;
        if (o.tipo == 0) {
            for (int k = 0; k < 8; k++) fumo.push_back({ o.x + 7, o.y - 7, Vis(-70, 70), Vis(-120, -20), 0.6f, 0.6f, 1, Color{ 160, 112, 60, 255 } });
            Spargi({ (o.x + 7) * SG, (o.y - 7) * SG }, 12, 0, C(0xb48450), 460); Polverone({ (o.x + 7) * SG, (o.y - 7) * SG }, 5, 90, 22); Suona("ps_metallo", 0.4f, 0.5f);
            if (caso.P(0.45f)) { float r = caso.F(); premi.push_back({ o.x + 7, o.y - 10, -90, r < 0.2f ? caso.I(1, 4) : r < 0.6f ? 5 : 6 }); }
            for (int j = 0; j < (int)oggetti.size(); j++)   // la cassa sopra cade con lei
                if (j != i && oggetti[j].vivo && oggetti[j].tipo == 0 && std::fabs(oggetti[j].x - o.x - 7) < 9 && oggetti[j].y < o.y - 5) RompiOggetto(j);
        } else if (o.tipo == 2) {
            Proiettile p{ o.x + 5, o.y - 8, 0, 0, 5, 0, 10, false, 2 };
            Scoppia(p);
        } else {
            for (int k = 0; k < 6; k++) fumo.push_back({ o.x + 5, o.y - 7, Vis(-60, 60), Vis(-100, -20), 0.5f, 0.5f, 1, Color{ 138, 90, 42, 255 } });
            Spargi({ (o.x + 5) * SG, (o.y - 7) * SG }, 10, 0, C(0x9a6434), 420); Spargi({ (o.x + 5) * SG, (o.y - 7) * SG }, 3, 2, C(0x8a8a90), 360); Suona("ps_metallo", 0.4f, 0.6f);
        }
    }
    void AggiornaColpi(float dt) {
        Rectangle he = ScatolaEroe();
        size_t nIniziale = colpi.size();
        for (size_t i = 0; i < nIniziale; i++) {
            Proiettile c = colpi[i];
            if (c.vita <= 0) continue;
            c.t += dt; c.vita -= dt;
            float yp = c.y;
            switch (c.tipo) {
                case 3: case 18: c.vx *= 0.97f; c.vy -= 30 * dt; c.r = std::min(7.0f, c.r + 10 * dt); break;
                case 4: {
                    float best = 1e9f, tx = 0, ty = 0;
                    for (auto& n : nemici) if (n.stato == 0) { float d = std::fabs(n.x - c.x) + std::fabs(n.y - 20 - c.y); if (d < best && (n.x - c.x) * c.vx >= -20) { best = d; tx = n.x; ty = n.y - 20; } }
                    if (boss.vivo && !boss.sotto) { Rectangle b = ScatolaBoss(); float d = std::fabs(b.x + b.width / 2 - c.x); if (d < best) { best = d; tx = b.x + b.width / 2; ty = b.y + b.height / 2; } }
                    float sp = std::min(270.0f, std::sqrt(c.vx * c.vx + c.vy * c.vy) + 300 * dt);
                    float a = std::atan2(c.vy, c.vx);
                    if (best < 1e8f) { float ta = std::atan2(ty - c.y, tx - c.x), da = std::remainder(ta - a, 2 * PIg); a += Limita(da, -4 * dt, 4 * dt); }
                    c.vx = std::cos(a) * sp; c.vy = std::sin(a) * sp;
                    if ((int)(c.t * 30) % 2 == 0) fumo.push_back({ c.x, c.y, Vis(-5, 5), Vis(-5, 5), 0.35f, 0.35f, 1, Color{ 210, 210, 210, 160 } });
                    break;
                }
                case 5: case 6: case 11: case 13: case 15: c.vy += 360 * dt; break;
                case 12: c.vy += 300 * dt; break;
                case 14: c.vx *= 0.93f; c.r += 8 * dt; break;
                case 16: break;
                case 17: break;
            }
            c.x += c.vx * dt; c.y += c.vy * dt;
            bool esplosivo = c.tipo == 4 || c.tipo == 5 || c.tipo == 6 || c.tipo == 11 || c.tipo == 12 || c.tipo == 13;
            // contro terreno e piattaforme
            if (c.tipo == 5 || c.tipo == 6 || c.tipo == 11 || c.tipo == 12 || c.tipo == 13 || c.tipo == 15) {
                float t = Atterra(c.x, yp, c.y, false);
                if (t >= 0 && c.vy > 0) {
                    c.y = t;
                    if (c.tipo == 15) { c.vita = 0; for (int k = 0; k < 5; k++) fumo.push_back({ c.x, c.y - 2, Vis(-50, 50), Vis(-90, -20), 0.5f, 0.5f, 1, Color{ 138, 120, 102, 255 } }); Suona("ps_metallo", 0.3f, 0.4f); }
                    else Scoppia(c);
                }
            } else if (c.tipo <= 4 && c.y >= TERRA + 1) { c.vita = 0; fumo.push_back({ c.x, TERRA - 1, 0, -20, 0.25f, 0.25f, 1, Color{ 220, 200, 160, 200 } }); }
            if (c.tipo == 16 || c.tipo == 17) c.y = TERRA - (c.tipo == 16 ? 5 : 6);
            if (c.vita <= 0) { colpi[i] = c; continue; }
            if (c.x < camX - 60 || c.x > camX + LW + 60 || c.y > LH + 20 || c.y < -120) { c.vita = 0; colpi[i] = c; continue; }
            if (c.nemico) {
                Rectangle cc = { c.x - c.r, c.y - (c.tipo == 16 ? 8 : c.r), c.r * 2, c.tipo == 16 ? 12 : c.r * 2 };
                if (CheckCollisionRecs(cc, he) && tMorto <= 0) {
                    if (esplosivo) Scoppia(c); else { c.vita = 0; ColpitoEroe(); }
                }
            } else {
                bool preso = false;
                for (auto& n : nemici) {
                    if (n.stato != 0 || !CheckCollisionPointRec({ c.x, c.y }, ScatolaNemico(n))) continue;
                    if (esplosivo) { Scoppia(c); preso = true; break; }
                    DanneggiaNemico(n, c.danno);
                    fumo.push_back({ c.x, c.y, -c.vx * 0.1f, Vis(-30, 0), 0.2f, 0.2f, 1, n.comp == 3 || n.comp == 5 ? Color{ 255, 240, 160, 255 } : Color{ 200, 40, 30, 255 } });
                    c.vita = 0; preso = true; break;
                }
                if (!preso && boss.vivo && CheckCollisionPointRec({ c.x, c.y }, ScatolaBoss())) {
                    if (esplosivo) Scoppia(c);
                    else { ColpisciBoss(c.danno, c.x, c.y); c.vita = 0; }
                    preso = true;
                }
                if (!preso)
                    for (int k = 0; k < (int)oggetti.size(); k++) {
                        Ogg& o = oggetti[k];
                        if (!o.vivo || o.tipo > 2) continue;
                        float w = o.tipo == 0 ? 15 : 10, h = o.tipo == 0 ? 13 : 14;
                        if (c.x >= o.x && c.x <= o.x + w && c.y >= o.y - h && c.y <= o.y) {
                            if (esplosivo) Scoppia(c); else { c.vita = 0; o.hp -= c.danno; if (o.hp <= 0) RompiOggetto(k); }
                            preso = true; break;
                        }
                    }
                if (!preso)
                    for (auto& p : prigionieri)
                        if (p.stato == 0 && std::fabs(c.x - p.x) < 7 && c.y > p.y - 48 && c.y < p.y) { LiberaOstaggio(p); if (!esplosivo) c.vita = 0; break; }
            }
            colpi[i] = c;
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Proiettile& c) { return c.vita <= 0; }), colpi.end());
    }

    // --- ostaggi e premi ---
    void LiberaOstaggio(Prig& p) {
        if (p.stato != 0) return;
        p.stato = 1; p.t = 0;
        float r = caso.F();
        p.dono = r < 0.32f ? 1 : r < 0.5f ? 2 : r < 0.62f ? 3 : r < 0.74f ? 4 : r < 0.92f ? 5 : 6;
        ostaggiLiberati++;
        Punti(100, p.x, p.y - 50);
        Suona("ps_ostaggio");
    }
    void AggiornaOstaggi(float dt) {
        for (auto& p : prigionieri) {
            p.t += dt;
            if (p.stato == 0) {
                if (!inCarro && tMorto <= 0 && std::fabs(ex - p.x) < 14 && std::fabs(ey - p.y) < 24) LiberaOstaggio(p);
            } else if (p.stato == 1) {
                float d = ex - p.x;
                if (std::fabs(d) < 14 || p.t > 3) { p.stato = 2; p.t = 0; premi.push_back({ p.x, p.y - 30, -100, p.dono }); }
                else p.x += (d > 0 ? 1 : -1) * 70 * dt;
            } else if (p.stato == 2) { if (p.t > 0.8f) { p.stato = 3; p.t = 0; } }
            else p.x -= 64 * dt;
        }
        prigionieri.erase(std::remove_if(prigionieri.begin(), prigionieri.end(), [&](const Prig& p) { return p.stato == 3 && p.x < camX - 30; }), prigionieri.end());
    }
    void AggiornaPremi(float dt) {
        for (auto& q : premi) {
            q.t += dt;
            q.vy += 300 * dt;
            float yp = q.y; q.y += q.vy * dt;
            float t = Atterra(q.x, yp, q.y, false);
            if (t >= 0 && q.vy > 0) { q.y = t; q.vy = 0; }
            if (tMorto <= 0 && std::fabs(ex - q.x) < 16 && q.y > ey - 40 && q.y < ey + 4 && q.t > 0.25f) {
                q.t = 99;
                if (q.tipo >= 1 && q.tipo <= 4) {
                    const char* chiavi[5] = { "", "mitragliatrice", "pallettoni", "fiamme", "razzi" };
                    const int pred[5] = { 0, 200, 30, 120, 30 };
                    int quanti = IntDi(Armi(), chiavi[q.tipo], pred[q.tipo]);
                    if (arma == q.tipo) munizioni += quanti; else { arma = q.tipo; munizioni = quanti; }
                    Testo(ex, ey - 56, NOMI_ARMI[q.tipo], Color{ 140, 230, 255, 255 });
                    Suona("ps_arma");
                } else if (q.tipo == 5) { bombe += IntDi(Armi(), "bombeOstaggio", 10); Testo(ex, ey - 56, "DINAMITE", Color{ 255, 150, 120, 255 }); Suona("ps_arma"); }
                else if (q.tipo == 6) { Punti(1000, ex, ey - 56); Suona("ps_ostaggio", 0.7f, 1.3f); }
                else if (q.tipo == 7) { vite++; Suona("ps_vita"); }
            }
        }
        premi.erase(std::remove_if(premi.begin(), premi.end(), [](const Premio& q) { return q.t > 12; }), premi.end());
    }

    // --- il boss ---
    Rectangle ScatolaBoss() const {
        float W = (float)MISURE_BOSS[boss.aspetto].w, H = (float)MISURE_BOSS[boss.aspetto].h;
        return { boss.x - W * 0.42f, boss.y - H * 0.88f + boss.yOff, W * 0.84f, H * 0.85f };
    }
    void ColpisciBoss(float d, float x, float y) {
        BossP& b = boss;
        if (!b.vivo || b.tMorte > 0) return;
        if (b.ingresso > 0 || b.sotto) { Suona("ps_metallo", 0.4f); return; }
        b.hp -= d; b.lampo = 0.06f; Scintille({ x * SG, y * SG }, 5, C(0xffd890), 420);
        regista.Bersaglio();
        if ((int)(tempo * 20) % 4 == 0) Suona("ps_metallo", 0.5f);
        fumo.push_back({ x, y, Vis(-40, 40), Vis(-60, 0), 0.25f, 0.25f, 1, Color{ 255, 230, 150, 255 } });
        if (b.hp <= 0) {
            b.hp = 0; b.tMorte = 3.2f;
            Punti(IntDi(BossJ(b.indice), "punti", 10000), b.x, b.y - 60);
            Suona("ps_boom");
            for (auto& c : colpi) if (c.nemico) c.vita = 0;
            for (auto& n : nemici) if (n.stato == 0) { n.stato = 1; n.t = 0; n.vy = -80; }
        }
    }
    void Rinforzo() {
        if (Vivi() >= 3) return;
        for (int k = 0; k < NNem() && k < 12; k++)
            if (IntDi(NemJ(k), "comportamento", 0) <= 1) { NuovoNemico(k, camX + LW + 12, false, 0); return; }
    }
    void AggiornaBoss(float dt) {
        BossP& b = boss;
        if (!b.vivo) return;
        float W = (float)MISURE_BOSS[b.aspetto].w, H = (float)MISURE_BOSS[b.aspetto].h;
        b.t += dt; b.lampo -= dt;
        bool muove = false;
        if (b.tMorte > 0) {
            b.tMorte -= dt;
            if ((int)(b.tMorte * 12) != (int)((b.tMorte + dt) * 12)) {
                Rectangle r = ScatolaBoss();
                Esplosione(r.x + Vis(0, r.width), r.y + Vis(0, r.height), Vis(10, 22));
                if ((int)(b.tMorte * 12) % 3 == 0) Suona("ps_esplosione", 0.7f);
                tScosse = 0.3f;
            }
            if (b.tMorte <= 0) { Esplosione(b.x, b.y - H / 2, 40, true); b.vivo = false; MissioneCompiuta(); }
            return;
        }
        float aggr = NumDi(BossJ(b.indice), "aggressivita", 1) * (0.8f + 0.2f * regista.sfida) * Crescita();
        if (b.ingresso > 0) {
            b.ingresso -= dt;
            b.x += (b.bersX - b.x) * std::min(1.0f, dt * 2.2f);
            muove = true;
            if (b.comp != 3) { b.tF += dt; if (b.tF > 0.2f) { b.tF = 0; b.f ^= 1; } }
            return;
        }
        float lato0 = camX + W / 2 + 4, lato1 = camX + LW - W / 2 - 4;
        float bocca = b.x - W * 0.48f;
        b.tA -= dt; b.tB -= dt; b.tC -= dt;
        bool meta = b.hp < b.hpMax * 0.5f;
        switch (b.comp) {
            case 0: {   // veicolo sui binari
                if (b.t > b.tF + 4) { b.tF = b.t; b.bersX = caso.F(camX + LW - W / 2 - 110, camX + LW - W / 2 - 10); }
                float d = b.bersX - b.x;
                if (std::fabs(d) > 2) { b.x += (d > 0 ? 1 : -1) * 30 * dt; muove = true; }
                if (b.tA <= 0) {
                    b.tA = 2.6f / aggr;
                    float x0 = b.x - W * 0.3f, y0 = b.y - H * 0.8f;
                    Vector2 v = Lancio(x0, y0, ex + Vis(-10, 10), ey - 6, 1.2f, 360);
                    Colpo(x0, y0, v.x, v.y, 13, 6, 1, true, 3); Suona("ps_cannone", 0.6f);
                }
                if (b.tB <= 0) {
                    b.tB = 3.0f / aggr;
                    if (b.aspetto == 8) b.tFiamma = 1.2f;
                    else { for (int k = 0; k < 3; k++) Colpo(bocca - k * 10, b.y - H * 0.35f + k * 3, -150 * (0.85f + 0.15f * regista.sfida), 0, 10, 3, 1, true, 1); Suona("ps_nemico", 0.6f); }
                }
                if (meta && b.tC <= 0) { b.tC = 6; Rinforzo(); }
                break;
            }
            case 1: {   // volante
                float tx = camX + LW / 2.0f + std::sin(b.t * 0.45f) * 110;
                b.x += (tx - b.x) * std::min(1.0f, dt * 1.5f);
                b.y = (b.hp < b.hpMax * 0.4f ? 126 : 104) + std::sin(b.t * 1.3f) * 4;
                muove = true;
                if (b.tA <= 0) { b.tA = 1.8f / aggr; Colpo(b.x + Vis(-W * 0.2f, W * 0.2f), b.y - 6, 0, 30, 12, 6, 1, true, 3); }
                if (b.tB <= 0) {
                    b.tB = 2.8f / aggr;
                    for (int k = -1; k <= 1; k += 2 + (meta ? 0 : 1)) {
                        float ax = ex - b.x + k * 14, ay = ey - 18 - (b.y - 12), l = std::max(1.0f, std::sqrt(ax * ax + ay * ay));
                        Colpo(b.x, b.y - 12, ax / l * 110, ay / l * 110, 10, 3, 1, true, 1);
                    }
                    Suona("ps_nemico", 0.6f);
                }
                if (meta && b.tC <= 0) { b.tC = 7; Rinforzo(); }
                break;
            }
            case 2: {   // gigante che cammina
                if (b.fase == 0) {
                    float tx = Limita(ex + 70 + W * 0.3f, lato0, lato1);
                    float d = tx - b.x;
                    if (std::fabs(d) > 3) { b.x += (d > 0 ? 1 : -1) * 26 * dt; muove = true; }
                    if (b.tA <= 0) { b.tA = 5.0f / aggr; b.fase = 1; b.vy = -170; }
                    else if (b.tC <= 0) { b.tC = 9; b.fase = 2; b.vx = ex < b.x ? -150.0f : 150.0f; }
                    if (b.tB <= 0) {
                        b.tB = 2.6f / aggr;
                        if (b.aspetto == 6) {
                            float x0 = b.x + W * 0.3f, y0 = b.y - H;
                            Vector2 v = Lancio(x0, y0, ex, ey - 6, 1.1f, 360);
                            Colpo(x0, y0, v.x, v.y, 13, 6, 1, true, 3); Suona("ps_cannone", 0.5f);
                        } else {
                            float x0 = bocca, y0 = b.y - H * 0.55f;
                            float a0 = std::atan2(ey - 18 - y0, ex - x0);
                            for (int k = -1; k <= 1; k++) Colpo(x0, y0, std::cos(a0 + k * 0.2f) * 120, std::sin(a0 + k * 0.2f) * 120, 10, 3, 1, true, 1);
                            Suona("ps_nemico", 0.6f);
                        }
                    }
                } else if (b.fase == 1) {   // pestone
                    b.vy += 420 * dt; b.y += b.vy * dt;
                    if (b.y >= TERRA) {
                        b.y = TERRA; b.fase = 0;
                        Colpo(b.x - W * 0.35f, TERRA - 5, -115, 0, 16, 2.6f, 1, true, 6);
                        Colpo(b.x + W * 0.35f, TERRA - 5, 115, 0, 16, 2.6f, 1, true, 6);
                        tScosse = 0.5f; Suona("ps_esplosione", 0.8f, 0.6f);
                        for (int k = 0; k < 12; k++) fumo.push_back({ b.x + Vis(-W / 2, W / 2), TERRA - 2, Vis(-40, 40), Vis(-50, -10), 0.7f, 0.7f, 3, Color{ 200, 180, 150, 170 } });
                    }
                } else {   // carica
                    b.x += b.vx * dt; muove = true;
                    if (b.x < lato0 || b.x > lato1) { b.x = Limita(b.x, lato0, lato1); b.fase = 0; tScosse = 0.3f; }
                }
                if (meta && b.tC > 0 && b.tC < 0.02f) Rinforzo();
                break;
            }
            case 3: {   // sotterraneo
                if (b.fase == 0) {
                    b.sotto = true; b.yOff = H;
                    if (b.tA <= 0) { b.fase = 1; b.tA = 0.9f; b.x = Limita(ex, lato0, lato1); }
                    if (meta && b.tB <= 0) { b.tB = 0.6f; Colpo(camX + Vis(20, LW - 20), -10, 0, 40, 15, 4, 1, true, 3); }
                } else if (b.fase == 1) {
                    if ((int)(b.t * 30) % 2 == 0) fumo.push_back({ b.x + Vis(-W / 3, W / 3), TERRA - 1, Vis(-30, 30), Vis(-60, -20), 0.5f, 0.5f, 2, Color{ 190, 160, 120, 200 } });
                    tScosse = 0.1f;
                    if (b.tA <= 0) { b.fase = 2; b.tA = 0.35f; Suona("ps_esplosione", 0.7f, 0.7f); }
                } else if (b.fase == 2) {
                    b.sotto = false; b.yOff = H * std::max(0.0f, b.tA / 0.35f);
                    if (b.tA <= 0) { b.fase = 3; b.tA = 3.0f; b.yOff = 0; b.tB = 0.4f; }
                } else if (b.fase == 3) {
                    if (b.tB <= 0) {
                        b.tB = 0.9f / aggr;
                        float x0 = b.x - W * 0.4f, y0 = b.y - H * 0.6f;
                        Vector2 v = Lancio(x0, y0, ex + Vis(-20, 20), ey - 4, 1.0f, 360);
                        Colpo(x0, y0, v.x, v.y, 15, 4, 1, true, 3);
                    }
                    if (b.tA <= 0) { b.fase = 4; b.tA = 0.5f; }
                } else {
                    b.yOff = H * (1 - std::max(0.0f, b.tA / 0.5f));
                    if (b.tA <= 0) { b.fase = 0; b.tA = 1.4f / aggr + 0.3f; b.sotto = true; }
                }
                muove = b.fase == 2 || b.fase == 4;
                break;
            }
            default: {  // fortezza fissa
                b.x += (camX + LW - W * 0.42f - b.x) * std::min(1.0f, dt * 2);
                if (b.aspetto == 3) b.y = TERRA + 2 + std::sin(b.t * 1.6f) * 2;
                muove = b.aspetto == 3;
                if (b.tA <= 0) {
                    b.tA = 2.2f / aggr;
                    float x0 = b.x - W * 0.45f, y0 = b.y - H * 0.7f;
                    Vector2 v = Lancio(x0, y0, ex + Vis(-12, 12), ey - 6, 1.3f, 360);
                    Colpo(x0, y0, v.x, v.y, 13, 6, 1, true, 3); Suona("ps_cannone", 0.6f);
                    fumo.push_back({ x0, y0, -20, -10, 0.5f, 0.5f, 4, Color{ 220, 220, 220, 180 } });
                }
                if (b.tB <= 0) { b.tB = 3.6f / aggr; Colpo(b.x - W * 0.4f, TERRA - 6, -95, 0, 17, 6, 1, true, 6); }
                if (b.tC <= 0) { b.tC = 7; Rinforzo(); }
                break;
            }
        }
        if (b.tFiamma > 0) {
            b.tFiamma -= dt;
            Colpo(bocca - 4, b.y - H * 0.42f, -170 + Vis(-20, 20), Vis(-20, 20), 18, 0.5f, 1, true, 3);
        }
        if (muove) { b.tF += dt; if (b.tF > 0.2f && b.comp != 0) { b.tF = 0; b.f ^= 1; } if (b.comp == 0) b.f = (int)(b.t * 6) % 2; }
        if (!b.sotto && b.tMorte <= 0 && CheckCollisionRecs(ScatolaBoss(), ScatolaEroe())) ColpitoEroe();
    }

    // ======================= AGGIORNAMENTO =======================
    void Aggiorna(float dt, const Pad& pad) override {
        if (finito) return;
        dt = std::min(dt, 1 / 30.0f);
        tempo += dt; tMissione += dt; part.Aggiorna(dt); AggiornaRottami(dt);
        tScritta -= dt; tScosse = std::max(0.0f, tScosse - dt);
        for (auto& b : boom) b.t += dt;
        boom.erase(std::remove_if(boom.begin(), boom.end(), [](const Boom& b) { return b.t > b.durata; }), boom.end());
        for (auto& f : fumo) { f.vita -= dt; f.x += f.vx * dt; f.y += f.vy * dt; f.vy += (f.r <= 1 ? 200 : -10) * dt; }
        fumo.erase(std::remove_if(fumo.begin(), fumo.end(), [](const Fumo& f) { return f.vita <= 0; }), fumo.end());
        for (auto& t : testi) { t.vita -= dt; t.y -= 16 * dt; }
        testi.erase(std::remove_if(testi.begin(), testi.end(), [](const TestoVolante& t) { return t.vita <= 0; }), testi.end());

        if (tFine >= 0) {
            tFine -= dt;
            Pad fermo; fermo.x = pad.x;
            AggiornaEroe(dt, fermo);
            AggiornaPremi(dt);
            if (tFine < 0) {
                missione++;
                if (missione >= NMis()) { missione = NMis() - 1; vinto = finito = true; ScriviRecord(); return; }
                IniziaMissione(false);
            }
            return;
        }
        AggiornaEroe(dt, pad);
        // il tempo della missione
        if (tMorto <= 0 && tScritta < 2.5f) {
            tSecondo += dt;
            if (tSecondo >= 1) { tSecondo -= 1; timer -= 1; if (timer <= 0) { timer = 0; tInv = 0; if (inCarro) { vitaCarro = 0.5f; } ColpitoEroe(); timer = (float)IntDi(Mis(), "tempo", 60); } }
        }
        // arrivano i nemici
        for (auto& a : arrivi)
            if (!a.fatto && camX + LW + 30 > a.x && Vivi() < 9) { a.fatto = true; for (int i = 0; i < a.quanti; i++) NuovoNemico(a.nemico, a.x, a.alto, i); }
        // la telecamera va solo avanti
        if (!arena) {
            camX = std::max(camX, std::min(ex - 150, lunghezza - LW));
            if (camX >= lunghezza - LW - 0.5f) {
                if (IndBoss() >= 0) InizioBoss();
                else if (ex > lunghezza - 30) { arena = true; MissioneCompiuta(); }
            }
        }
        AggiornaNemici(dt);
        AggiornaColpi(dt);
        AggiornaOstaggi(dt);
        AggiornaPremi(dt);
        AggiornaBoss(dt);
        if (punteggio >= prossimaVita) { vite++; prossimaVita += IntDi(Gen(), "vitaOgni", 60000); Suona("ps_vita"); Testo(ex, ey - 60, "1UP!", Color{ 120, 255, 140, 255 }); }
        regista.Osserva(dt, (ex - camX) / LW, ey / LH, pad.fuoco);
    }

    // il pilota automatico della vetrina (e delle prove)
    Pad Automatico() override {
        Pad p;
        autoT += 1 / 60.0f;
        p.x = 1;
        const Nemico* vicino = nullptr; float dv = 1e9f;
        bool sopra = false; float alto = 1e9f;
        for (auto& n : nemici) {
            if (n.stato != 0) continue;
            float d = n.x - ex;
            if (n.comp == 5) { if (std::fabs(d) < 40) sopra = true; continue; }
            if (n.y < ey - 40) { if (std::fabs(d) < 6) sopra = true; else if (d > -60 && d < 120) alto = d; continue; }
            if (d > -30 && d < 240 && std::fabs(d) < dv) { dv = std::fabs(d); vicino = &n; }
        }
        bool bersaglio = vicino != nullptr;
        if (alto < 1e8f && !vicino) p.x = Limita(alto / 8, -1, 1);
        if (vicino && dv < 70 && vicino->comp != 4) p.x = 0;
        if (vicino && vicino->x < ex) p.x = -0.3f;
        for (auto& q : prigionieri) if (q.stato == 0 && q.x > ex && q.x - ex < 140) bersaglio = true;
        for (auto& o : oggetti) if (o.vivo && o.tipo <= 2 && o.x > ex && o.x - ex < 70) bersaglio = true;
        if (arena && boss.vivo) {
            float W = (float)MISURE_BOSS[boss.aspetto].w;
            float want = boss.comp == 1 ? boss.x - W * 0.36f : boss.x - W * 0.5f - 80;
            if (boss.comp == 3) want = boss.sotto ? (ex < camX + LW / 2 ? camX + LW - 60 : camX + 60) : boss.x - W * 0.5f - 60;
            want = Limita(want, camX + 20, camX + LW - 20);
            p.x = Limita((want - ex) / 16, -1, 1);
            bersaglio = boss.ingresso <= 0 && !boss.sotto;
            if (boss.comp == 1 && std::fabs(boss.x - ex) < W * 0.45f) sopra = true;
        }
        for (auto& q : premi) if (std::fabs(q.x - ex) < 80 && q.t < 11) p.x = Limita((q.x - ex) / 10, -1, 1);
        if (sopra) { p.su = true; p.y = -1; bersaglio = true; }
        p.fuoco = bersaglio && (arma > 0 || std::fmod(autoT, 0.16f) < 0.08f);
        p.fuocoP = p.fuoco && !autoFuoco;
        autoFuoco = p.fuoco;
        // salta per schivare
        bool salta = false;
        for (auto& c : colpi) {
            if (!c.nemico) continue;
            float d = c.x - ex;
            bool basso = c.tipo == 16 || c.tipo == 17;
            if ((c.tipo == 10 || c.tipo == 14 || c.tipo == 18 || basso) && ((d > 0 && d < 50 && c.vx < 0) || (d < 0 && d > -50 && c.vx > 0)) && c.y > ey - 40 && c.y <= ey + 2) salta = true;
            // previsione: dove sara' il colpo nei prossimi istanti
            if (c.tipo == 10) {
                Rectangle h = ScatolaEroe(); h.x -= 3; h.width += 6; h.y -= 3; h.height += 6;
                for (float t = 0; t < 0.45f; t += 0.03f)
                    if (CheckCollisionPointRec({ c.x + c.vx * t, c.y + c.vy * t }, h)) {
                        if (std::fabs(c.vy) < std::fabs(c.vx) * 0.6f) salta = true;
                        else p.x = c.vx > 0 ? 1.0f : c.vx < 0 ? -1.0f : (c.x > ex ? -1.0f : 1.0f);
                        break;
                    }
            }
            if ((c.tipo == 11 || c.tipo == 13 || c.tipo == 12) && std::fabs(d) < 30 && c.vy > 0 && c.y > ey - 80) p.x = d > 0 ? -1.0f : 1.0f;
        }
        for (auto& n : nemici) if (n.stato == 0 && n.comp == 4 && n.x - ex > 0 && n.x - ex < 60) salta = true;
        for (auto& q : piatt) if (q.solida && PiattViva(q) && q.x0 - ex > 0 && q.x0 - ex < 14 && ey > q.y) salta = true;
        if (arena && boss.vivo && boss.comp == 2 && boss.fase == 2 && std::fabs(boss.x - ex) < 90) salta = true;
        p.salto = salta; p.saltoP = salta && aTerra;
        p.bombaP = p.bomba = (arena && boss.vivo && boss.ingresso <= 0 && !boss.sotto && std::fmod(autoT, 2.5f) < 1 / 60.0f) ||
                             (Vivi() >= 3 && std::fmod(autoT, 1.5f) < 1 / 60.0f && dv < 120);
        return p;
    }

    // ======================= DISEGNO =======================
    float sx = 0, sy = 0;      // scossa, in pixel
    static void Testo_(const std::string& t, float x, float alto, int dim, Color c, int allinea = 0, bool ombra = true) { Scritta(t, x, alto + dim * 0.55f, dim, c, allinea, ombra); }      // 'alto' = bordo di sopra
    float X(float wx) const { return (wx - camX) * SG + sx; }
    float Y(float wy) const { return wy * SG + sy; }
    int Scena() const { return std::max(0, std::min(9, IntDi(Amb(IndAmb()), "scena", IndAmb() % 10))); }
    static int LuogoDi(int scena) { const int l[10] = { amb::CANYON, amb::FRONTIERA, amb::GROTTA, amb::STAGNO, amb::CANYON, amb::CANYON, amb::CANYON, amb::MONTAGNE, amb::ISOLE, amb::FONDERIA }; return l[scena]; }
    // quanto il colore scelto si scosta da quello di fabbrica: cosi' chi crea il gioco puo' tingere il paesaggio
    static Color Rapporto(Color c, Color base) { float r = c.r / std::max(8.0f, (float)base.r), g = c.g / std::max(8.0f, (float)base.g), b = c.b / std::max(8.0f, (float)base.b), m = std::max(r, std::max(g, b)); if (m > 1) { r /= m; g /= m; b /= m; } return Color{ (unsigned char)(255 * r), (unsigned char)(255 * g), (unsigned char)(255 * b), 255 }; }
    static Color Fabbrica(int scena, int quale) { static const unsigned t[10][3] = { { 0xe2c496, 0xb8967c, 0xba8c60 }, { 0xe2c496, 0xae8c74, 0xb08a5c }, { 0x5a4030, 0x6a5040, 0x6a4a32 }, { 0xe8d8b0, 0xa08870, 0x8a7a4a }, { 0xf0d8a8, 0x9a7a64, 0x6a4a30 }, { 0xf0c890, 0xa8846a, 0xa07a50 }, { 0xffd8a0, 0xc0603a, 0xd0884a }, { 0xe8f0f8, 0x8a8aa0, 0xc8d0dc }, { 0xf8d0e0, 0x8a7a8a, 0x7a6a6a }, { 0xa05a3a, 0x5a4a4a, 0x4a4044 } }; return C(t[scena][quale]); }
    static void Palo(float x, float y0, float y1, float s, Color c) { materia::Asta({ x, y0 }, { x, y1 }, s, c); }
    static void Finestra(float x, float y, float w, float h, bool accesa, Color telaio) { DrawRectangleRec({ x - 5, y - 5, w + 10, h + 10 }, telaio); DrawRectangleGradientV((int)x, (int)y, (int)w, (int)h, accesa ? C(0xffd27a) : C(0x3a4656), accesa ? C(0xc87a30) : C(0x161a22)); DrawRectangleRec({ x + w / 2 - 2, y, 4, h }, telaio); DrawRectangleRec({ x, y + h / 2 - 2, w, 4 }, telaio); if (accesa) Bagliore(x + w / 2, y + h / 2, w * 1.3f, C(0xff9a3a, 50)); }
    void Casa(int num, float x, float w, float h, Rnd r, Color tinta) const {      // la facciata finta di un villaggio del West
        const float base = 906; const Color tinte[6] = { C(0xb0805a), C(0x8a9a8c), C(0xb89a6a), C(0x9a6458), C(0x7a8a9e), C(0xc0b090) }; Color c = ColorTint(tinte[((num * 5 + num / 6) % 6 + 6) % 6], tinta), sc = Sc(c, 0.55f), telaio = Sc(c, 0.42f); float yt = base - h;
        materia::Ombra({ x - 6, yt, w + 12, h }, 0.35f, 40); materia::Lastra(materia::ASSI, { x, yt, w, h }, c, { x * 0, 0 }, 0.7f, 5, 0.35f); materia::Lastra(materia::ASSI, { x - 14, yt - 18, w + 28, 26 }, sc, { 0, 0 }, 0.6f, 5); if (r.I(0, 1)) { materia::Lastra(materia::ASSI, { x + w * 0.2f, yt - 74, w * 0.6f, 60 }, c, { 90, 0 }, 0.6f, 5); materia::Lastra(materia::ASSI, { x + w * 0.2f - 10, yt - 84, w * 0.6f + 20, 16 }, sc, { 0, 0 }, 0.6f, 4); }
        static const char* INSEGNE[8] = { "SALOON", "BANCA", "SCERIFFO", "EMPORIO", "HOTEL", "BARBIERE", "ARMERIA", "TELEGRAFO" }; float yi = yt + 26; materia::Lastra(materia::ASSI, { x + w * 0.14f, yi, w * 0.72f, 62 }, Sc(c, 0.36f), { 40, 0 }, 0.5f, 6); Testo_(INSEGNE[((num * 5) % 8 + 8) % 8], x + w / 2, yi + 9, 40, ColorTint(C(0xf0d890), tinta), 0, true);
        int nf = std::max(2, (int)(w / 150)); for (int i = 0; i < nf; i++) if (h > 420) Finestra(x + w * (i + 0.5f) / nf - 32, yt + 116, 64, 82, r.I(0, 2) == 0, telaio);
        float yp = base - 190; for (int i = 0; i < nf; i++) if (i != nf / 2) Finestra(x + w * (i + 0.5f) / nf - 36, yp + 46, 72, 80, r.I(0, 1) == 0, telaio); float px = x + w * (nf / 2 + 0.5f) / nf; DrawRectangleGradientV((int)px - 42, (int)yp + 34, 84, 156, C(0x1a120c), C(0x3a2616)); for (float s : { -1.0f, 1.0f }) { materia::Lastra(materia::ASSI, { px + (s < 0 ? -42 : 2), yp + 74, 40, 74 }, Sc(c, 0.7f), { 0, 0 }, 0.4f, 4); }
        materia::Striscia(materia::ASSI, { x - 20, yp + 6 }, { x + w + 20, yp + 6 }, 20, sc, 0.5f); DrawRectangleGradientV((int)x, (int)yp + 24, (int)w, 60, Color{ 0, 0, 0, 120 }, Color{ 0, 0, 0, 0 }); for (int i = 0; i <= nf; i++) Palo(x - 8 + (w + 16) * i / nf, yp + 20, base, 13, sc); materia::Lastra(materia::ASSI, { x - 24, base - 14, w + 48, 18 }, sc, { 0, 0 }, 0.5f, 4);
    }
    static void Torre(float x, float a, float b, float l, Color c) { for (float y = a; y < b - 4; y += l) { materia::Asta({ x - l / 2, y }, { x + l / 2, y + l }, 7, Sc(c, 0.75f)); materia::Asta({ x + l / 2, y }, { x - l / 2, y + l }, 7, Sc(c, 0.85f)); } for (float s : { -0.5f, 0.5f }) Palo(x + s * l, a, b, 12, c); }
    static void Fili(Vector2 a, Vector2 b, float cala, Color c) { Vector2 p = a; for (int i = 1; i <= 14; i++) { float t = i / 14.0f; Vector2 q{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t + cala * 4 * t * (1 - t) }; DrawLineEx(p, q, 3, c); p = q; } }
    // Lo strato di mezzo: scorre a meta' velocita' davanti al paesaggio.
    void StratoMedio(int scena, Color rocce) const {
        const float par = 0.52f, off = camX * SG * par - sx * 0.6f; auto Giri = [&](float passo, float margine, const std::function<void(int, float, Rnd)>& f) { int i0 = (int)std::floor((off - margine) / passo), i1 = (int)std::ceil((off + 1920 + margine) / passo); for (int i = i0; i <= i1; i++) { Rnd r{ (uint32_t)(i * 7919 + scena * 104729 + 77) }; r.F(); r.F(); f(i, i * passo - off, r); } };
        const Color velo = ColorTint(scena == 7 ? C(0xd4deee) : C(0xe6d2bc), rocce), legno = ColorTint(C(0x8a6240), rocce);
        switch (scena) {
            case 0: case 6: Giri(430, 300, [&](int i, float x, Rnd r) { x += r.F(-90, 90); int q = r.I(0, 5); if (q < 2) { float h = r.F(170, 290); sala::OmbraATerra(x + 20, 904, h * 0.35f, 14); Metti(i % 2 ? A_CACTUS : A_CACTUS2, { x, 906 }, h, velo, r.I(0, 1)); } else if (q < 4) { float h = r.F(150, 330); sala::OmbraATerra(x, 905, h * 0.7f, 20); Metti(i % 2 ? A_MASSO : A_MASSO2, { x, 914 }, h, ColorTint(scena == 6 ? C(0xf0a078) : velo, rocce), r.I(0, 1)); } else if (q == 4 && scena == 6) Metti(A_TESCHIO, { x, 908 }, 130, velo, r.I(0, 1)); });
                if (scena == 0) Giri(760, 800, [&](int, float x, Rnd) { Palo(x, 470, 906, 17, legno); materia::Asta({ x - 60, 508 }, { x + 60, 508 }, 11, legno); for (int k : { -52, 52 }) { DrawCircleV({ x + k, 500 }, 6, C(0x9ad0c0)); Fili({ x + k, 498 }, { x + k + 760, 498 }, 46, C(0x2a2018, 200)); } }); break;
            case 1: Giri(660, 700, [&](int i, float x, Rnd r) { float w = r.F(400, 560), h = r.F(360, 560); if (r.I(0, 6) == 0) { Metti(A_CACTUS, { x + 200, 906 }, 300, velo); return; } Casa(i, x, w, h, r, rocce); }); break;
            case 2: Giri(520, 560, [&](int i, float x, Rnd r) { materia::Lastra(materia::ASSI, { x - 26, 300, 46, 606 }, legno, { 0, 0 }, 0.6f, 6, 0.3f); materia::Lastra(materia::ASSI, { x - 60, 262, 580, 46 }, legno, { x * 0, 0 }, 0.6f, 6); materia::Asta({ x + 18, 420 }, { x + 130, 304 }, 24, Sc(legno, 0.8f)); materia::Asta({ x - 22, 420 }, { x - 134, 304 }, 24, Sc(legno, 0.8f)); float osc = 6 * std::sin(tempo * 1.4f + i); Fili({ x + 250, 308 }, { x + 250 + osc, 408 }, 0, C(0x1a1410)); DrawRectangleRounded({ x + 236 + osc, 406, 28, 40 }, 0.4f, 6, C(0x4a3a24)); DrawRectangleRounded({ x + 241 + osc, 412, 18, 28 }, 0.5f, 6, C(0xffd880)); Bagliore(x + 250 + osc, 426, 200 + 14 * std::sin(tempo * 7 + i * 2), C(0xff9a3a, 96)); if (r.I(0, 2) == 0) Metti(A_MASSO, { x + 380, 912 }, 190, C(0xa88a70)); else if (r.I(0, 1)) for (int k = 0; k < 4; k++) cose::Disegna(cose::GEMMA_ROSSA + (i + k) % 3, { x + 330 + k * 34.0f, 884 - (k % 2) * 20.0f }, 46, k * 40.0f); }); break;
            case 3: materia::Acqua(0, 1920, 820, 912, tempo, camX * SG * par, C(0x3a7088)); Giri(560, 400, [&](int i, float x, Rnd r) { for (int k = 0; k < 3; k++) Palo(x + k * 70.0f, 760 - (k % 2) * 16, 908, 24, legno); if (i % 2) materia::Lastra(materia::ASSI, { x - 30, 772, 210, 22 }, legno, { 0, 0 }, 0.5f, 5); if (r.I(0, 1)) Metti(A_MASSO2, { x + 330, 918 }, r.F(130, 210), velo, r.I(0, 1)); Metti(A_CACTUS2, { x + 450, 910 }, r.F(0, 1) < 0.4f ? 260 : 0.1f, velo); }); break;
            case 4: Giri(980, 1000, [&](int, float x, Rnd) { for (float d : { -40.0f, 40.0f }) materia::Lastra(materia::ASSI, { x + d - 20, 250, 40, 1000 }, legno, { 0, 0 }, 0.6f, 6, 0.2f); for (int k = 0; k < 4; k++) materia::Lastra(materia::ASSI, { x - 74, 262 + k * 170.0f, 148, 26 }, Sc(legno, 0.85f), { 0, 0 }, 0.6f, 5); for (int s = 0; s < 2; s++) { Fili({ x, 270 + s * 40.0f }, { x + 980, 270 + s * 40.0f }, 380, C(0x3a2a1c)); for (int k = 1; k < 14 && !s; k++) { float t = k / 14.0f; DrawLineEx({ x + 980 * t, 270 + 380 * 4 * t * (1 - t) }, { x + 980 * t, 906 }, 3, C(0x3a2a1c, 190)); } } }); break;
            case 5: Giri(44, 60, [&](int i, float x, Rnd r) { float h = 330 + r.F(-14, 14); Palo(x, 906 - h, 906, 42, Sc(legno, 0.9f + 0.1f * (i % 3))); DrawTriangle({ x, 906 - h - 34 }, { x - 20, 906 - h + 3 }, { x + 20, 906 - h + 3 }, Sc(legno, 1.15f)); }); materia::Lastra(materia::ASSI, { 0, 660, 1920, 22 }, Sc(legno, 0.7f), { off, 0 }, 0.6f, 4); materia::Lastra(materia::ASSI, { 0, 810, 1920, 22 }, Sc(legno, 0.7f), { off, 0 }, 0.6f, 4);
                Giri(1500, 1200, [&](int i, float x, Rnd) { materia::Ombra({ x, 420, 300, 480 }, 0.4f, 40); materia::Lastra(materia::ASSI, { x, 430, 300, 476 }, legno, { 0, 0 }, 0.6f, 7, 0.3f); materia::Lastra(materia::ASSI, { x - 30, 404, 360, 34 }, Sc(legno, 0.7f), { 0, 0 }, 0.6f, 5); DrawTriangle({ x + 150, 250 }, { x - 40, 404 }, { x + 340, 404 }, Sc(legno, 0.55f)); DrawTriangle({ x + 150, 272 }, { x, 404 }, { x + 300, 404 }, Sc(legno, 0.75f)); for (int k = 0; k < 2; k++) Finestra(x + 60 + k * 120, 500, 60, 74, (i + k) % 2, Sc(legno, 0.5f)); materia::Bandiera(x + 150, 256, 150, C(0xb0302a), tempo + i); }); break;
            case 7: Giri(230, 300, [&](int i, float x, Rnd r) { x += r.F(-70, 70); float h = r.F(170, 290); Metti(i % 2 ? A_ABETE : A_ABETE2, { x, 914 }, h, ColorTint(C(0xdce6f4), rocce), r.I(0, 1)); if (r.I(0, 3) == 0) Metti(A_MASSO, { x + 110, 916 }, 150, C(0xc8d4ea)); }); break;
            case 8: Giri(620, 640, [&](int, float x, Rnd r) { if (r.I(0, 1)) sala::Nuvola(x + r.F(0, 200), r.F(560, 860), r.F(320, 560), (unsigned)r.I(1, 9999), 0.85f, C(0xfff0f8)); }); Giri(900, 600, [&](int i, float x, Rnd) { Torre(x, 470, 906, 46, C(0x7a6a74)); materia::Asta({ x - 4, 520 }, { x + 130, 520 }, 14, C(0x4a3c44)); DrawCircleV({ x + 120, 548 }, 24, C(0x241c22)); Color l = (int)(tempo * 1.2f + i) % 2 ? C(0xff4030) : C(0x40ff80); DrawCircleV({ x + 120, 548 }, 14, l); Bagliore(x + 120, 548, 80, ConAlfa(l, 0.5f)); }); break;
            default: Giri(760, 780, [&](int i, float x, Rnd r) { Color fe = ColorTint(C(0x8a8a94), rocce); materia::Ombra({ x, 420, 600, 486 }, 0.4f, 40); materia::Lastra(materia::METALLO, { x, 420, 600, 486 }, fe, { 0, 0 }, 0.8f, 8, 0.45f); materia::Lastra(materia::METALLO, { x - 12, 396, 624, 32 }, Sc(fe, 0.6f), { 0, 0 }, 0.6f, 6); for (int k = 0; k < 3; k++) { float fx = x + 90 + k * 190.0f; DrawRectangleRounded({ fx - 8, 470, 96, 126 }, 0.5f, 8, Sc(fe, 0.35f)); DrawRectangleGradientV((int)fx, 480, 80, 106, C(0xffb040), C(0xb03810)); for (int b = 1; b < 4; b++) DrawRectangleRec({ fx + b * 20.0f - 3, 478, 6, 110 }, C(0x1a1618)); Bagliore(fx + 40, 536, 130, C(0xff6a1a, (unsigned char)(70 + 20 * std::sin(tempo * 5 + k + i)))); }
                for (int k = 0; k < 2; k++) materia::Asta({ x, 660 + k * 40.0f }, { x + 760, 660 + k * 40.0f }, 24, k ? C(0xa86a3a) : C(0x6a6a74)); Metti(A_INGRANAGGIO, { x + 470, 790 }, 190, ColorTint(C(0xd0c0b0), rocce), false, tempo * 24 * (i % 2 ? 1 : -1)); Metti(A_INGRANAGGIO, { x + 340, 850 }, 118, ColorTint(C(0xd0c0b0), rocce), false, -tempo * 39 * (i % 2 ? 1 : -1) + 9); if (r.I(0, 1)) materia::Asta({ x + 680, 300 }, { x + 680, 906 }, 60, C(0x4a4a54)); }); break;
        }
    }
    void Suolo(int scena, Color ter) const {
        const float y0 = 900 + sy, m = camX * SG - sx; const float alto = 1090 - y0; using namespace materia;
        auto Ferrovia = [&](float y) { float p = 78, o = std::fmod(m, p); for (float x = -o - p; x < 2000; x += p) Lastra(ASSI, { x, y - 5, 46, 42 }, C(0xa87a50), { 0, 0 }, 0.4f, 4); for (float dy : { 0.0f, 16.0f }) { DrawRectangleRec({ 0, y + dy, 1920, 9 }, C(0x34343c)); DrawRectangleRec({ 0, y + dy, 1920, 3 }, C(0x9a9eaa)); } };
        switch (scena) {
            case 2: Lastra(TERRA_, { 0, y0, 1920, alto }, Mescola(ter, WHITE, 0.25f), { m, 0 }, 0.9f, 0, 0.6f); Ferrovia(y0 + 40); break;
            case 4: { Lastra(ASSI, { 0, y0, 1920, 44 }, Mescola(ter, WHITE, 0.35f), { m, 0 }, 0.8f, 5, 0.2f); for (float x = -std::fmod(m, 64.0f); x < 1930; x += 64) DrawRectangleRec({ x, y0, 4, 44 }, C(0x1a0e06, 150)); Lastra(ASSI, { 0, y0 + 44, 1920, 20 }, Sc(ter, 0.8f), { m, 0 }, 0.6f, 4); for (float x = -std::fmod(m, 460.0f) - 460; x < 2300; x += 460) { Asta({ x, y0 + 60 }, { x + 230, 1100 }, 26, Sc(ter, 1.1f)); Asta({ x + 460, y0 + 60 }, { x + 230, 1100 }, 26, Sc(ter, 0.95f)); Asta({ x, y0 + 60 }, { x, 1100 }, 34, Sc(ter, 1.2f)); } break; }
            case 7: Lastra(SABBIA, { 0, y0, 1920, alto }, C(0xf2f7ff), { m, 0 }, 1.1f, 0, 0.35f); Ciglio(NEVE, 0, 1920, y0 + 4, m, WHITE, 30); break;
            case 8: { Lastra(ASSI, { 0, y0, 1920, 26 }, C(0x8a6a5a), { m, 0 }, 0.6f, 4); Ferrovia(y0 + 2); float p = 520, o = std::fmod(m, p); Traliccio({ -o - p, y0 + 74 }, { 2400 - o, y0 + 74 }, 78, C(0x8a5a4a), 65); for (float x = -o; x < 2400; x += p) Torre(x, y0 + 110, 1130, 70, C(0x7a4a40)); break; }
            case 9: Lastra(METALLO, { 0, y0, 1920, alto }, Mescola(ter, WHITE, 0.35f), { m, 0 }, 0.9f, 0, 0.6f); DrawRectangleRec({ 0, y0, 1920, 5 }, C(0xb0a8a8)); for (float x = -std::fmod(m, 320.0f); x < 1930; x += 320) { DrawRectangleRec({ x, y0, 4, alto }, C(0x100c0e, 200)); for (int k = 0; k < 6; k++) DrawTriangle({ x + 30 + k * 44.0f, y0 + 12 }, { x + 14 + k * 44.0f, y0 + 34 }, { x + 36 + k * 44.0f, y0 + 34 }, C(0xe0a030, 150)); } break;
            default: Lastra(scena == 3 ? TERRA_ : SABBIA, { 0, y0, 1920, alto }, Mescola(ter, WHITE, 0.30f), { m, 0 }, 1.0f, 0, 0.5f); Ciglio(scena == 3 ? ERBA : FRANGIA_SABBIA, 0, 1920, y0 + 4, m, scena == 3 ? C(0x8a9a4a) : Mescola(ter, WHITE, 0.35f), scena == 3 ? 34 : 20); if (scena == 1) { float yy = y0 + 118; Lastra(ASSI, { 0, yy, 1920, 70 }, C(0x9a7450), { m, 0 }, 0.8f, 5, 0.3f); } break;
        }
        if (scena != 4 && scena != 8 && scena != 9) { int i0 = (int)(m / 150) - 1; for (int i = i0; i < i0 + 16; i++) { Rnd r{ (uint32_t)(i * 6011 + 13 + scena) }; r.F(); float x = i * 150 - m + r.F(0, 120), y = r.F(955, 1070); if (r.I(0, 2) == 0) Metti(r.I(0, 1) ? A_MASSO : A_MASSO2, { x, y }, r.F(20, 52), scena == 7 ? C(0xc8d4ea) : scena == 2 ? C(0xa08468) : C(0xe0c8a8), r.I(0, 1)); } }
    }
    static constexpr int TERRA_ = materia::TERRA;
    void Impalcatura(float x, float y) const {      // torre di guardia: il piano e' 80 unita' sopra i piedi
        const Color l = C(0x9a6e46); float t = y - 80 * SG; materia::Ombra({ x - 130, y - 14, 260, 20 }, 0.4f, 26); for (float d : { -105.0f, 0.0f, 105.0f }) materia::Lastra(materia::ASSI, { x + d - 11, t + 30, 22, y - t - 30 }, d == 0 ? Sc(l, 0.7f) : l, { d, 0 }, 0.5f, 5, 0.2f);
        for (int k = 0; k < 3; k++) { float a = t + 60 + k * 112, b = a + 100; materia::Asta({ x - 100, a }, { x + 100, b }, 13, Sc(l, 0.72f)); materia::Asta({ x + 100, a }, { x - 100, b }, 13, Sc(l, 0.85f)); } materia::Lastra(materia::ASSI, { x - 28 * SG, t, 56 * SG, 34 }, C(0xb48858), { 0, 0 }, 0.6f, 6, 0.3f);
    }
    void DisegnaColpo(const Proiettile& c) const {
        Vector2 p{ X(c.x), Y(c.y) }, v{ c.vx * SG, c.vy * SG };
        switch (c.tipo) {
            case 0: case 1: sala::Pallottola(p, v, C(0xffd060)); break;
            case 2: sala::Pallottola(p, { v.x * 0.5f, v.y * 0.5f }, C(0xfff0c0)); break;
            case 10: sala::Pallottola(p, { v.x * 2, v.y * 2 }, C(0xff6030)); Bagliore(p.x, p.y, 26, C(0xff4020, 150)); break;
            case 3: case 18: { float k = std::min(1.0f, c.vita / 0.4f), r = c.r * SG * 1.7f; amb::Macchia(1, p, r * 1.1f, C(0x2a1a14, (int)(70 * (1 - k))), c.t * 300); BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(1, p, r, ConAlfa(Mescola(C(0xc02808), C(0xffa030), k), 0.85f * k), c.t * 420 + c.y); amb::Macchia(0, p, r * 0.7f, ConAlfa(C(0xffe890), 0.6f * k)); EndBlendMode(); break; }
            case 4: { float a = std::atan2(c.vy, c.vx) * RAD2DEG, q = a * DEG2RAD; Vector2 e{ std::cos(q), std::sin(q) }; materia::Asta({ p.x - e.x * 26, p.y - e.y * 26 }, { p.x + e.x * 14, p.y + e.y * 14 }, 13, C(0xb8bcc8)); materia::Asta({ p.x + e.x * 12, p.y + e.y * 12 }, { p.x + e.x * 24, p.y + e.y * 24 }, 9, C(0xd04030)); Bagliore(p.x - e.x * 34, p.y - e.y * 34, 42 + Vis(0, 12), C(0xffa040, 210)); break; }
            case 5: case 13: { float r = c.r * SG * 1.25f; DrawCircleGradient((int)(p.x - r * 0.3f), (int)(p.y - r * 0.3f), r * 1.3f, C(0x9a9aa4), C(0x1c1c22)); DrawCircleV(p, r, C(0x26262c)); DrawCircleGradient((int)(p.x - r * 0.3f), (int)(p.y - r * 0.35f), r * 0.6f, C(0xc0c4d0, 200), C(0x26262c, 0)); if (c.tipo == 13) Bagliore(p.x, p.y, r * 2.4f, C(0xff5020, 90)); break; }
            case 6: case 11: { float a = c.t * 620 * DEG2RAD; Vector2 e{ std::cos(a), std::sin(a) }, n{ -e.y, e.x }; for (int k = -1; k <= 1; k++) materia::Asta({ p.x - e.x * 20 + n.x * k * 9, p.y - e.y * 20 + n.y * k * 9 }, { p.x + e.x * 20 + n.x * k * 9, p.y + e.y * 20 + n.y * k * 9 }, 10, C(0xc83a2c)); DrawLineEx({ p.x - n.x * 15, p.y - n.y * 15 }, { p.x + n.x * 15, p.y + n.y * 15 }, 6, C(0x2a1c12)); Vector2 m{ p.x + e.x * 32, p.y + e.y * 32 }; DrawLineEx({ p.x + e.x * 20, p.y + e.y * 20 }, m, 3, C(0xe0d0a0)); BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(4, m, 18 + Vis(0, 8), C(0xffd060), c.t * 900); EndBlendMode(); Bagliore(m.x, m.y, 40, C(0xffa030, 160)); break; }
            case 12: DrawEllipse((int)p.x, (int)p.y, 14, 24, C(0x2c2c2a)); DrawEllipse((int)p.x - 5, (int)p.y - 4, 4, 14, C(0x7a7a74)); DrawTriangle({ p.x - 15, p.y - 34 }, { p.x, p.y - 14 }, { p.x + 15, p.y - 34 }, C(0x8a3a2a)); DrawRectangleRec({ p.x - 13, p.y + 2, 26, 4 }, C(0xc89a4a)); break;
            case 14: amb::Macchia(1, p, c.r * SG * 1.5f, C(0xf4f6fa, (int)(210 * std::min(1.0f, c.vita * 2))), c.t * 200); break;
            case 15: Metti(A_MASSO, { p.x, p.y + 14 }, 46, WHITE, false, c.t * 260); break;
            case 16: for (int k = 0; k < 6; k++) amb::Macchia(1, { p.x - 34 + k * 14.0f, p.y + 6 - (k % 3) * 22 - 12 * std::fabs(std::sin(c.t * 18 + k)) }, 34, C(k % 2 ? 0xd8b888 : 0xb09068, 170), c.t * 200 + k * 60); for (int k = 0; k < 3; k++) Metti(A_MASSO2, { p.x - 22 + k * 22.0f, p.y + 26 - 24 * std::fabs(std::sin(c.t * 14 + k)) }, 20); break;
            case 17: sala::OmbraATerra(p.x, TERRA * SG + 4, 34, 8); Metti(A_PALLA, p, 62, WHITE, false, c.t * -330); break;
        }
    }
    void AggiornaFigure() { for (auto i = figure.begin(); i != figure.end();) { if (!i->second.usata) i = figure.erase(i); else { i->second.usata = false; ++i; } } }
    void Disegna() override {
        const int ak = IndAmb(), scena = Scena(), bi = IndBoss(); const json& am = Amb(ak); const float dtv = std::max(0.0f, std::min(0.05f, tempo - tVisto)); tVisto = tempo;
        for (auto& g : gNem) g.Passo(); gCarro.Passo(); gBossS.Passo();
        sx = tScosse > 0 ? Vis(-11, 11) * std::min(1.0f, tScosse * 3) : 0; sy = tScosse > 0 ? Vis(-9, 9) * std::min(1.0f, tScosse * 3) : 0;
        auto Gr = [&](const json& j, float x, float piedi, float h, const char* anim, float t, bool specchia, Color tinta = WHITE, float rot = 0) { return DisegnaGrafica(j, { x, piedi - h * SG / 2 }, h * SG, anim, t, specchia, tinta, rot); };
        const Color rocce = Rapporto(ColoreDi(am, "rocce", Fabbrica(scena, 1)), Fabbrica(scena, 1)), aria = Rapporto(ColoreDi(am, "orizzonte", Fabbrica(scena, 0)), Fabbrica(scena, 0));
        if (!DisegnaSfondo(am, camX * SG)) {
            const int lu = LuogoDi(scena); const float sm = 3.0f + scena * 1.7f; if (gFondale.luogo != lu || gFondale.seme != sm || !gFondale.Pronto()) gFondale.Prepara(lu, sm); else gFondale.Affina();
            const Color caldo = scena == 3 ? C(0xffe6c4) : scena == 6 ? C(0xffd8c0) : scena == 5 ? C(0xfff0dc) : WHITE; gFondale.Disegna(tempo, { Limita(camX / std::max(1.0f, lunghezza - LW) * 2 - 1, -1, 1), (ey - 150) / 400 }, 0.10f, ColorTint(aria, caldo)); StratoMedio(scena, rocce);
        }
        // --- chi sta in scena ---
        using namespace bestie; palco.luci = amb::LuciDi(LuogoDi(scena)); palco.Inizia(); struct Messo { int id, k; Vector2 p; float alfa, disteso; }; std::vector<Messo> pri, nem; Messo eroe{ 0, -1, { 0, 0 }, 1, 0 };
        for (auto& p : prigionieri) {
            if (p.x < camX - 40 || p.x > camX + LW + 40) continue; Moto q; q.aTerra = true; q.verso = p.stato == 3 ? -1 : ex < p.x ? -1 : 1; q.tAzione = p.t; q.azione = p.stato == 0 ? SPAVENTO : p.stato == 2 ? FESTA : FERMO; q.haBersaglio = true; q.bersaglio = { ex * SG, (ey - 34) * SG };
            pri.push_back({ p.id, Persona(p.id, AspettoOstaggio(p.id), q, { p.x * SG, p.y * SG }, dtv), { X(p.x), Y(p.y) }, 1, 0 });
        }
        for (auto& n : nemici) {
            if (n.x < camX - 60 || n.x > camX + LW + 60 || n.tipo >= 12 || n.comp == 3 || n.comp == 5 || GraficaDi(NemJ(n.tipo))) continue; Moto q; q.verso = n.dir; q.haBersaglio = true; q.bersaglio = { ex * SG, (ey - 34) * SG }; q.aTerra = std::fabs(n.y - n.yPiatt) < 1 && n.vy <= 1; q.tAzione = n.t; float k = 0; Vector2 w{ n.x * SG, n.y * SG };
            if (n.stato == 1) { q.azione = COLPITO; k = std::min(1.0f, n.t * 2.6f); q.aTerra = k >= 1; if (n.comp == 4) k = std::min(1.0f, n.t * 2); }
            else if (n.comp == 4) { q.azione = SEDUTO; q.aTerra = true; w.y = (TERRA - 15.5f) * SG + 6 * std::sin(n.tAnim * 14); if (n.tFuoco < 0.35f || n.tMostra > 0) { q.mira = AngoloVerso(n, ex, ey - 18); q.rinculo = std::max(0.0f, n.tMostra * 3); } }
            else if (n.stato == 2) q.azione = SPAVENTO;
            else if (n.comp == 1) { if (n.t < 0.45f && n.tFuoco > 0.5f) q.azione = ATTACCO; else if (n.tFuoco < 0.4f) { q.azione = CARICA; q.tAzione = 0.4f - n.tFuoco; } }
            else if (n.giu > 0.5f) { q.azione = SEDUTO; }
            else if (n.comp == 2 || n.tFuoco < 0.6f || n.tMostra > 0) { q.mira = n.mira; q.dueMani = n.comp == 2; q.rinculo = std::max(0.0f, n.tMostra * 4); }
            Color tinta = n.lampo > 0 ? C(0xff6a50) : WHITE; int id = n.id; nem.push_back({ id, Persona(id, AspettoBandito(n.tipo, n.comp, id), q, w, dtv, 1, n.stato == 1 ? 84 * k * (n.dir > 0 ? 1 : -1) : 0, tinta, n.lampo > 0 ? 0.5f : 0), { X(n.x), w.y + sy }, n.stato == 1 ? Limita((1.1f - n.t) * 4, 0, 1) : 1, n.stato == 1 ? k : 0 });
        }
        const float cad[5] = { 0.22f, 0.075f, 0.5f, 0.05f, 0.35f }; const bool sparando = !inCarro && tSparo > cad[arma] - 0.06f && tMorto <= 0; const bool grEroe = GraficaDi(Gen()) != nullptr;
        if (!grEroe) {
            Moto q; q.verso = dir; q.aTerra = aTerra; Vector2 w{ ex * SG, ey * SG }; float k = 0; tMostra = std::max(0.0f, tMostra - dtv);
            if (tMorto > 0) { k = std::min(1.0f, (1.6f - tMorto) * 2.4f); q.azione = COLPITO; q.tAzione = 1.6f - tMorto; q.aTerra = k >= 1; }
            else if (tFine >= 0 && aTerra && std::fabs(evx) < 1) { q.azione = FESTA; q.tAzione = 4.8f - tFine; }
            else if (tLancio > 0) { q.azione = ATTACCO; q.tAzione = 0.3f - tLancio; }
            else { miraVista += (gradiMira - miraVista) * std::min(1.0f, dtv * 22); if (inCarro || tMostra > 0 || arma > 0 || mira != 0) { q.mira = miraVista; q.dueMani = arma > 0; q.rinculo = sparando ? 1.0f : 0.0f; } }
            if (inCarro) { w.y -= 8 * SG; q.aTerra = true; q.mira = miraVista; }
            const bool scudo = tInv > 0 && tMorto <= 0 && !inCarro; eroe = { 1, Persona(1, AspettoEroe(giocatore, inCarro ? 1 : arma), q, w, dtv, 1, tMorto > 0 ? -84 * k * dir : 0, C(0xfff0c0), scudo ? 0.13f + 0.13f * std::sin(tempo * 26) : 0), { X(ex), w.y + sy }, 1, k };
        }
        palco.Recita(tempo);
        // --- il boss e il terreno ---
        const bool bossSotto = boss.vivo && boss.comp == 3; const Color tintaBoss = boss.lampo > 0 ? C(0xff9a90) : (boss.tMorte > 0 && (int)(tempo * 16) % 2 ? C(0xffc8a0) : WHITE);
        auto Boss_ = [&]() {
            if (bi < 0 || !boss.vivo) return; const Misura& mb = MISURE_BOSS[boss.aspetto]; const float bx = X(boss.x), by = Y(boss.y + boss.yOff); faseBoss += std::fabs(boss.x - xBoss) * 0.016f + dtv * (boss.aspetto == 4 || boss.aspetto == 2 ? 1.0f : 0.28f); xBoss = boss.x; if (boss.comp != 1 && !bossSotto) sala::OmbraATerra(bx, TERRA * SG + 6, mb.w * 2.6f, 26, 0.55f);
            if (Gr(BossJ(bi), bx, by, (float)mb.h, "attacco|fermo", tempo, false, tintaBoss)) return; gBossS.Disegna(faseBoss, { bx, by }, 100 * SG, false, tintaBoss);
            if (dtv > 0 && Vis() < dtv * 14 && boss.aspetto != 4 && boss.tMorte <= 0) { static const float CA[10][2] = { { -0.40f, 0.76f }, { 0.05f, 0.7f }, { 0.30f, 0.66f }, { 0.20f, 0.90f }, { 0, 0 }, { 0.44f, 0.60f }, { 0.02f, 0.46f }, { 0.12f, 0.92f }, { -0.20f, 0.78f }, { 0.20f, 1.24f } }; const float* c = CA[boss.aspetto]; part.Aggiungi({ { boss.x * SG + c[0] * 500, (boss.y + boss.yOff) * SG - c[1] * 500 }, { Vis(-10, 60), Vis(-170, -90) }, 1.5f, 1.5f, Vis(24, 44), Color{ 60, 56, 58, 130 }, 0.97f, -20, false, 6 }); }
            const float sofferto = 1 - boss.hp / std::max(1.0f, boss.hpMax); if (dtv > 0 && sofferto > 0.45f && Vis() < dtv * 26 * sofferto) { Vector2 q{ boss.x * SG + Vis(-1, 1) * mb.w * 1.7f, (boss.y - mb.h * Vis(0.3f, 0.8f)) * SG }; part.Aggiungi({ q, { Vis(-20, 20), Vis(-120, -60) }, 0.6f, 0.6f, Vis(16, 34), Color{ 255, 120, 30, 170 }, 0.96f, -60, true, 6 }); if (Vis() < 0.3f) Scintille(q, 5, C(0xffd070), 260); } };
        if (bossSotto && !(boss.sotto && boss.fase == 0)) Boss_();
        Suolo(scena, ColoreDi(am, "terreno", Fabbrica(scena, 2)));
        for (auto& o : oggetti) {
            if (!o.vivo || o.x < camX - 70 || o.x > camX + LW + 70 || o.tipo == 4) continue; float x = X(o.x), y = Y(o.y);
            switch (o.tipo) {
                case 0: if (o.y >= TERRA - 1) sala::OmbraATerra(x + 37, y + 2, 50, 10); Metti(A_CASSA, { x + 37, y + 3 }, 80); break;
                case 1: case 2: sala::OmbraATerra(x + 25, y + 2, 40, 9); Metti(o.tipo == 1 ? A_BARILE : A_BARILEP, { x + 25, y + 3 }, 74); if (o.tipo == 2) Bagliore(x + 25, y - 40, 70, C(0xff3a1a, (unsigned char)(30 + 20 * std::sin(tempo * 4 + o.x)))); break;
                case 3: Impalcatura(x, y); break;
                case 5: if (scena == 4 || scena == 8) break; sala::OmbraATerra(x, y + 1, 44, 8); Metti((int)o.x % 2 ? A_MASSO : A_MASSO2, { x, y + 6 }, 74, scena == 7 ? C(0xc8d4ea) : scena == 2 ? C(0xa08468) : C(0xe8d0b0)); break;
            }
        }
        if (carroLibero && carroX > camX - 40 && carroX < camX + LW + 40) { sala::OmbraATerra(X(carroX), Y(carroY) + 3, 130, 18, 0.55f); gCarro.Disegna(0, { X(carroX), Y(carroY) }, 100 * SG); if ((int)(tempo * 3) % 2) Testo_("SALI!", X(carroX), Y(carroY) - 250, 44, C(0xffe080)); }
        for (auto& p : prigionieri) {
            if (p.x < camX - 40 || p.x > camX + LW + 40) continue; float x = X(p.x), y = Y(p.y); sala::OmbraATerra(x, y + 2, 46, 9);
            if (p.stato == 0) { materia::Asta({ x + 4, y - 246 }, { x + 4, y + 2 }, 20, C(0x7a5436)); DrawCircleV({ x + 4, y - 247 }, 11, C(0xa07a54)); }
        }
        for (auto& m : pri) Posa(m.id, m.k, m.p);
        for (auto& p : prigionieri) {
            if (p.x < camX - 40 || p.x > camX + LW + 40) continue; float x = X(p.x), y = Y(p.y);
            if (p.stato == 0) {
                for (int k = 0; k < 3; k++) materia::Asta({ x - 28, y - 142 + k * 11.0f }, { x + 32, y - 146 + k * 11.0f }, 7, C(0xd0b078));
                if ((int)(tempo * 1.5f + p.x) % 3 == 0) { DrawRectangleRounded({ x - 78, y - 330, 156, 56 }, 0.5f, 10, C(0xfff8e4)); DrawTriangle({ x - 14, y - 276 }, { x, y - 252 }, { x + 14, y - 276 }, C(0xfff8e4)); Testo_("AIUTO!", x, y - 322, 34, C(0xb02818), 0, false); }
            } else if (p.stato == 2) Testo_("GRAZIE!", x, y - 310, 38, WHITE);
        }
        // --- nemici ---
        for (auto& n : nemici) {
            if (n.x < camX - 60 || n.x > camX + LW + 60 || n.tipo >= 12) continue; const float hNem[6] = { 46, 46, 46, 56, 64, 30 }; const float hn = hNem[std::max(0, std::min(5, n.comp))], x = X(n.x), y = Y(n.y); const Color tinta = n.lampo > 0 ? C(0xff8a80) : WHITE; const bool gira = n.dir > 0; sala::OmbraATerra(x, n.comp == 5 ? TERRA * SG + 4 : Y(n.yPiatt) + 2, n.comp == 4 ? 110 : n.comp == 5 ? 80 : 50, n.comp == 4 ? 15 : 10, n.comp == 5 ? 0.22f : 0.42f);
            if (GraficaDi(NemJ(n.tipo))) { float piedi = n.comp == 5 ? y + hn * SG / 2 : y; bool attacca = n.t < 0.4f; if (n.stato == 1) { if (!((int)(n.t * 14) % 2 && n.t > 0.6f)) Gr(NemJ(n.tipo), x, piedi, hn, "colpito|fermo", n.t, n.dir < 0, tinta, std::min(1.0f, n.t * 3) * 90 * (gira ? -1 : 1)); } else Gr(NemJ(n.tipo), x, piedi, hn, attacca ? "sparo|attacco|fermo" : "corsa|fermo", n.tAnim, n.dir < 0, tinta); continue; }
            const float alfa = n.stato == 1 ? Limita((1.1f - n.t) * 4, 0, 1) : 1;
            if (n.comp == 3) { float cade = n.stato == 1 ? std::min(1.0f, n.t * 2.4f) * 80 * (gira ? -1 : 1) : 0; gNem[n.tipo].Disegna(n.t < 0.4f && n.stato == 0 ? 0 : 0.08f + 0.9f * (n.tAnim * 0.9f - std::floor(n.tAnim * 0.9f)), { x, y }, 100 * SG, gira, ConAlfa(tinta, alfa), cade); if (dtv > 0 && Vis() < dtv * 9) part.Aggiungi({ { n.x * SG - n.dir * 45, n.y * SG - 245 }, { Vis(-10, 10), Vis(-120, -70) }, 0.9f, 0.9f, Vis(10, 20), Color{ 220, 220, 226, 120 }, 0.97f, -20, false, 6 }); }
            else if (n.comp == 4) { float cade = n.stato == 1 ? std::min(1.0f, n.t * 2) * 40 * (gira ? 1 : -1) : 0; gNem[n.tipo].Disegna(n.tAnim * 2.1f, { x, y }, 100 * SG, gira, ConAlfa(tinta, alfa), cade); if (dtv > 0 && n.stato == 0 && Vis() < dtv * 22) Polverone({ n.x * SG - n.dir * 60, TERRA * SG - 4 }, 1, 70, 20); }
            else if (n.comp == 5) gNem[n.tipo].Disegna(tempo * 4.7f, { x, y }, 100 * SG, gira, n.stato == 1 ? C(0x8a8080) : tinta, n.stato == 1 ? n.t * 90 : 5 * std::sin(n.t * 1.7f));
        }
        for (auto& m : nem) if (m.alfa > 0) Posa(m.id, m.k, m.p, m.alfa, m.disteso);
        for (auto& n : nemici) if (n.stato == 0 && n.comp == 2 && n.tFuoco < 0.7f && n.tFuoco > 0) { Vector2 q = CannaNemico(n); q = { X(q.x), Y(q.y) }; float k = 1 - n.tFuoco / 0.7f; Vector2 b{ X(n.xMira), Y(n.yMira) }; DrawLineEx(q, b, 2.5f, C(0xff3020, (int)(40 + 110 * k))); BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(4, q, 16 + 26 * k, C(0xffffff, (int)(220 * k)), tempo * 90); EndBlendMode(); }
        for (auto& o : oggetti) if (o.vivo && o.tipo == 4 && o.x > camX - 70 && o.x < camX + LW + 70) { sala::OmbraATerra(X(o.x), Y(o.y) + 14, 108, 14); Metti(A_SACCHI, { X(o.x), Y(o.y) + 14 }, 122, scena == 7 ? C(0xdce6f4) : WHITE); }
        if (!bossSotto) Boss_();
        // --- l'eroe ---
        sala::OmbraATerra(X(ex), Y(SottoI(ex, ey)) + 2, inCarro ? 130 : 50, inCarro ? 18 : 10, inCarro ? 0.55f : 0.45f);
        if (grEroe && !(tInv > 0 && tMorto <= 0 && std::fmod(tempo, 0.16f) < 0.06f) && !inCarro) { const char* an = tMorto > 0 ? "colpito|fermo" : !aTerra ? "salto|fermo" : sparando ? "sparo|attacco|fermo" : std::fabs(evx) > 1 ? "corsa|fermo" : "fermo"; Gr(Gen(), X(ex), Y(ey), 46, an, tMorto > 0 ? tMorto : tAnim, dir < 0, WHITE, tMorto > 0 && ey >= TERRA - 1 ? -90.0f * dir : 0); }
        if (eroe.k >= 0) Posa(eroe.id, eroe.k, eroe.p, tMorto > 0 && tMorto < 0.5f ? tMorto * 2 : 1, eroe.disteso);
        if (inCarro) { bool lampo = tInv > 0 && std::fmod(tempo, 0.16f) < 0.06f; gCarro.Disegna(ex * dir * 0.13f, { X(ex), Y(ey) }, 100 * SG, dir < 0, lampo ? C(0xff9080) : WHITE, aTerra ? 0.8f * std::sin(tempo * 21) : -6.0f * dir); }
        for (auto& c : colpi) DisegnaColpo(c);
        if (sparando && arma != 3) { Vector2 cn = Canna(gradiMira, arma), q{ X(ex + cn.x * dir), Y(ey + cn.y) }; BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(4, q, 42 + Vis(0, 26), C(0xffd870), Vis(0, 90)); amb::Macchia(0, q, 34, C(0xffa040)); EndBlendMode(); Bagliore(q.x, q.y, 130, C(0xffb050, 90)); }
        for (auto& q : premi) {
            if (q.t > 9 && (int)(q.t * 8) % 2) continue; float x = X(q.x), y = Y(q.y), b = 5 * std::sin(tempo * 4 + q.x); if (q.vy == 0) sala::OmbraATerra(x, y + 2, 34, 7);
            if (q.tipo >= 1 && q.tipo <= 4) { Bagliore(x, y - 36, 84, C(0xffc050, 80)); Metti(A_CASSA, { x, y + b * 0 }, 66, C(0xd8f0e0)); DrawCircleV({ x, y - 29 }, 21, C(0x1c140e)); DrawRing({ x, y - 29 }, 19, 23, 0, 360, 28, C(0xe0b050)); Testo_(SIGLE_ARMI[q.tipo], x, y - 50, 38, C(0xffe070), 0, false); }
            else if (q.tipo == 5) { Bagliore(x, y - 30, 76, C(0xff6040, 80)); for (int k = -1; k <= 1; k++) materia::Asta({ x + k * 14.0f, y - 52 }, { x + k * 14.0f, y - 2 }, 14, C(0xd03a2c)); DrawRectangleRec({ x - 22, y - 34, 44, 9 }, C(0x2a1c12)); DrawLineEx({ x, y - 52 }, { x + 8, y - 68 }, 3, C(0xe0d0a0)); BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(4, { x + 8, y - 70 }, 18, C(0xffd060), tempo * 300); EndBlendMode(); }
            else if (q.tipo == 6) { cose::Disegna(cose::SACCO, { x, y - 32 + b * 0 }, 76); cose::Disegna(cose::MONETA, { x + 26, y - 16 }, 36); }
            else Testo_("1UP", x, y - 56, 44, C(0x80ff90));
        }
        // --- effetti ---
        rlPushMatrix(); rlTranslatef(-camX * SG + sx, sy, 0); for (auto& r : rottami) { Color c = ConAlfa(r.c, std::min(1.0f, r.vita * 2)); DrawRectanglePro({ r.p.x, r.p.y, r.a, r.b }, { r.a / 2, r.b / 2 }, r.ang, c); DrawRectanglePro({ r.p.x, r.p.y, r.a * 0.9f, r.b * 0.3f }, { r.a * 0.45f, r.b * 0.42f }, r.ang, ConAlfa(Mescola(r.c, WHITE, 0.5f), std::min(0.7f, r.vita))); } part.Disegna(); rlPopMatrix();
        for (auto& b : boom) { float k = b.t / b.durata, r = b.r * SG; if (k < 0.5f) { Bagliore(X(b.x), Y(b.y), r * (2.6f - 2 * k), C(0xffc070, (unsigned char)(230 * (1 - 2 * k)))); if (k < 0.12f) { BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, { X(b.x), Y(b.y) }, r * 1.4f, WHITE); EndBlendMode(); } } }
        for (auto& f : fumo) { float k = f.vita / f.durata; Color c = f.c; c.a = (unsigned char)(c.a * std::min(1.0f, k * 1.5f)); Vector2 q{ X(f.x), Y(f.y) }; if (f.r <= 1 && f.c.r == f.c.b) amb::Macchia(1, q, 12 + 26 * (1 - k), c, k * 90); else if (f.r <= 1) amb::Macchia(2, q, 6 + 3 * k, c, std::atan2(f.vy, f.vx) * RAD2DEG, 1.5f); else amb::Macchia(1, q, f.r * SG * (2.6f - k * 1.4f), c, f.r * 40 + k * 70); }
        Meteo(IntDi(am, "meteo", 0));
        for (auto& t : testi) Testo_(t.t, X(t.x), Y(t.y), 38, ConAlfa(t.c, std::min(1.0f, t.vita * 2)));
        AggiornaFigure(); DisegnaHud(bi);
    }
    float SottoI(float x, float y) const { float b = TERRA; for (auto& p : piatt) if (PiattViva(p) && x >= p.x0 && x <= p.x1 && p.y >= y - 1 && p.y < b) b = p.y; return b; }
    void Meteo(int meteo) const {
        for (int i = 0; meteo > 0 && i < 110; i++) {
            unsigned h = (unsigned)(i + 1) * 2654435761u; float fx = (float)(h % 997) / 997 * 2120, fy = (float)((h >> 10) % 991) / 991 * 1080, vic = 0.5f + (float)((h >> 5) % 100) / 100; const float cx = camX * SG; auto Giro = [](float v, float m) { v = std::fmod(v, m); return v < 0 ? v + m : v; };
            if (meteo == 1) { if (i < 12) { float x = Giro(fx - tempo * 190 - cx * 0.7f, 2700) - 400; amb::Macchia(1, { x, 760 + fy * 0.22f + 16 * std::sin(tempo + i) }, 210, C(0xe8c898, 26), i * 40.0f, 1.8f); } else if (i < 60) { float x = Giro(fx - tempo * 420 * vic - cx * 0.6f, 2120) - 100, y = fy + 30 * std::sin(tempo * 2 + i); amb::Macchia(2, { x, y }, 3.5f * vic, C(0xf0dcb4, 120), 0, 2.4f); } }
            else if (meteo == 2) { float x = Giro(fx + std::sin(tempo + i) * 50 - cx * 0.8f, 2120) - 100, y = Giro(fy + tempo * (90 + i % 5 * 26) * vic, 1100) - 10; amb::Macchia(0, { x, y }, 9 * vic, C(0xffffff, 235)); DrawCircleV({ x, y }, 3 * vic, C(0xffffff, 200)); }
            else if (meteo == 3) { float x = Giro(fx - cx - tempo * 200, 2120) - 100, y = Giro(fy + tempo * 1400 * vic, 1120) - 40; DrawLineEx({ x, y }, { x - 9, y + 38 * vic }, 2, C(0xb8ccec, 120)); if (i < 40) { float g = Giro(tempo * 2.4f + i * 0.37f, 1); amb::Macchia(3, { Giro(fx * 1.3f - cx, 1920), 910 + (i % 6) * 26.0f }, 16 * g, C(0xc8dcf4, (int)(130 * (1 - g))), 0, 2.4f); } }
            else { if (i > 44) break; float x = Giro(fx - cx * 0.9f + std::sin(tempo + i) * 40, 2120) - 100, y = 1090 - Giro(fy + tempo * (70 + i % 4 * 26), 1100); Bagliore(x, y, 15 * vic, Color{ 255, (unsigned char)(120 + i % 3 * 40), 40, 200 }); }
        }
    }
    static void Quadro(float x, float y, float w, float h) { DrawRectangleRounded({ x, y, w, h }, 0.28f, 10, C(0x1c120a, 205)); DrawRectangleRoundedLinesEx({ x, y, w, h }, 0.28f, 10, 3, C(0xb8823e)); for (float px : { x + 12, x + w - 12 }) for (float py : { y + 12, y + h - 12 }) DrawCircleV({ px, py }, 3.5f, C(0xe8c070)); }
    void DisegnaHud(int bi) {
        char b[48]; Quadro(20, 16, 330, 104); Testo_(giocatore ? "GIOCATORE 2" : "GIOCATORE 1", 42, 24, 24, C(0xf0c878), -1); std::snprintf(b, sizeof b, "%06d", punteggio); Testo_(b, 42, 48, 48, WHITE, -1); for (int i = 0; i < std::min(5, vite - 1); i++) cose::Disegna(cose::CORONA, { 232.0f + i * 24, 40 }, 28); std::snprintf(b, sizeof b, "x%d", std::max(0, vite - 1)); Testo_(b, 330, 58, 34, C(0xffe0a0), 1);
        Quadro(368, 16, 420, 104);
        if (inCarro) { Testo_("BISONTE", 392, 26, 28, C(0xf0c878), -1); float k = Limita(vitaCarro / VitaCarroMax(), 0, 1); DrawRectangleRounded({ 392, 68, 372, 26 }, 0.6f, 8, C(0x2a0c08)); DrawRectangleRounded({ 394, 70, std::max(10.0f, 368 * k), 22 }, 0.6f, 8, k > 0.34f ? C(0x62c85a) : C(0xe04030)); }
        else { Testo_(NOMI_ARMI[arma], 392, 26, 26, C(0xf0c878), -1); if (arma) { std::snprintf(b, sizeof b, "%d", munizioni); Testo_(b, 392, 56, 44, WHITE, -1); } else Testo_("senza limite", 392, 62, 32, C(0xe0d8c8), -1); for (int k = -1; k <= 1; k++) materia::Asta({ 684 + k * 10.0f, 50 }, { 684 + k * 10.0f, 92 }, 10, C(0xd03a2c)); DrawRectangleRec({ 668, 66, 32, 7 }, C(0x2a1c12)); Testo_(std::to_string(bombe), 766, 48, 44, WHITE, 1); }
        std::snprintf(b, sizeof b, "%02d", (int)std::ceil(timer)); const bool poco = timer < 10; DrawCircleV({ 960, 68 }, 54, C(0x1c120a, 215)); DrawRing({ 960, 68 }, 46, 53, -90, -90 + 360 * Limita(timer / std::max(1.0f, (float)IntDi(Mis(), "tempo", 60)), 0, 1), 48, poco ? C(0xff5030) : C(0xe0a848)); Testo_(b, 960, 42, 48, poco && (int)(tempo * 4) % 2 ? C(0xff6040) : C(0xffe8b0));
        Quadro(1570, 16, 330, altroPunteggio >= 0 ? 136.0f : 104.0f); Testo_("RECORD", 1878, 24, 24, C(0xf0c878), 1); std::snprintf(b, sizeof b, "%06d", std::max(record, punteggio)); Testo_(b, 1878, 48, 48, WHITE, 1); if (altroPunteggio >= 0) { std::snprintf(b, sizeof b, "%s %06d", giocatore ? "G1" : "G2", altroPunteggio); Testo_(b, 1878, 106, 28, C(0xc0c8e8), 1); }
        if (ostaggiTotali > 0) { std::snprintf(b, sizeof b, "Ostaggi liberati %d / %d", ostaggiLiberati, ostaggiTotali); Testo_(b, 30, 1030, 30, C(0xffe8c0), -1); }
        Testo_(Tappa(), 1890, 1030, 30, C(0xffe8c0), 1);
        if (boss.vivo && boss.ingresso <= 0 && boss.tMorte <= 0 && bi >= 0) { float k = boss.hp / boss.hpMax; Quadro(560, 136, 800, 62); Testo_(TestoDi(BossJ(bi), "nome", NOMI_ASPETTI[boss.aspetto]), 960, 138, 26, C(0xffd890)); DrawRectangleRounded({ 584, 170, 752, 18 }, 0.8f, 8, C(0x2a0808)); DrawRectangleRounded({ 584, 170, std::max(14.0f, 752 * k), 18 }, 0.8f, 8, C(0xe0402c)); DrawRectangleRec({ 592, 173, std::max(0.0f, 736 * k), 4 }, C(0xffa080, 180)); }
        if (tScritta > 0) { float a = std::min(1.0f, tScritta * 2); DrawRectangleGradientH(260, 340, 700, 200, C(0x000000, 0), C(0x000000, (int)(130 * a))); DrawRectangleGradientH(960, 340, 700, 200, C(0x000000, (int)(130 * a)), C(0x000000, 0)); Testo_(scritta, 960, 360, scritta.size() > 26 ? 66 : 96, ConAlfa(C(0xffc850), a)); Testo_(sotto, 960, 470, 44, ConAlfa(WHITE, a)); }
        else if (tMissione > 3.2f && tMissione < 4.2f && !alBoss) Testo_("VIA!", 960, 380, 110, C(0xffc850));
    }

    // ======================= SALVATAGGI =======================
    std::string Stato() const override {
        json j;
        j["seme"] = std::to_string(seme); j["casoInizio"] = std::to_string(casoInizio);
        j["missione"] = missione; j["alBoss"] = alBoss; j["vite"] = vite; j["bombe"] = bombe; j["prossimaVita"] = prossimaVita;
        j["punteggio"] = punteggio; j["tempo"] = tempo; j["arma"] = arma; j["munizioni"] = munizioni; j["inCarro"] = inCarro; j["vitaCarro"] = vitaCarro;
        j["ostaggi"] = ostaggiLiberati; j["giocatore"] = giocatore;
        j["regista"] = json::parse(regista.Json());
        return j.dump();
    }
    bool Ripristina(const std::string& t, std::string& errore) override {
        json j = json::parse(t, nullptr, false);
        if (!j.is_object() || !j.contains("missione")) { errore = "dati di Polvere da Sparo non validi"; return false; }
        uint64_t s, c;
        try { s = std::stoull(j.value("seme", std::string("1"))); c = std::stoull(j.value("casoInizio", std::string("1"))); }
        catch (...) { errore = "stato del caso non valido"; return false; }
        bool vecchio = gSilenzio;
        gSilenzio = true;
        Nuova(s, j.value("giocatore", 0));
        gSilenzio = vecchio;
        missione = std::max(0, std::min(NMis() - 1, j.value("missione", 0)));
        vite = std::max(1, j.value("vite", 3)); bombe = j.value("bombe", 10); prossimaVita = j.value("prossimaVita", 20000);
        punteggio = j.value("punteggio", 0); tempo = j.value("tempo", 0.0f);
        arma = std::max(0, std::min(4, j.value("arma", 0))); munizioni = j.value("munizioni", 0);
        inCarro = j.value("inCarro", false); vitaCarro = j.value("vitaCarro", 0.0f); ostaggiLiberati = j.value("ostaggi", 0);
        if (j.contains("regista")) regista.DaJson(j["regista"].dump());
        caso.s = c;
        int p = puntiDiControllo;
        IniziaMissione(j.value("alBoss", false));
        puntiDiControllo = p;
        return true;
    }
};

polvere::Serie Polvere::gNem[12], Polvere::gCarro, Polvere::gBossS;
Texture2D Polvere::gArredi[Polvere::ARREDI];
amb::Fondale Polvere::gFondale;

}  // namespace

std::unique_ptr<GiocoArcade> CreaPolvere() { return std::unique_ptr<GiocoArcade>(new Polvere()); }

}  // namespace arcade
