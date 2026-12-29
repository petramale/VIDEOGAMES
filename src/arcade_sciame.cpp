// SCIAME DI ORIONE - sparatutto a formazioni (genere "sciami in picchiata").
// Gioco originale di Mario Petramale - Elvantis. 15 livelli in 5 settori dello spazio, un boss ogni
// 3 livelli, insetti spaziali che entrano in formazione con traiettorie curve e si tuffano sul
// caccia, armi bonus lasciate solo dagli insetti con l'aura dorata, stemmi di livello e un regista
// che impara dove ti metti e quanto sei preciso.
#include "arcade.h"
#include "flusso.h"
#include "json.hpp"
#include "raymath.h"
#include "ambiente.h"
#include "sciame_forme.h"
#include <algorithm>
#include <cmath>
#include <fstream>

using nlohmann::json;

namespace arcade {
namespace {
using namespace arte;

constexpr float TAU = 6.2831853f;
constexpr float Y_CACCIA = 960;
constexpr float PASSO_C = 96, PASSO_R = 70;

std::string HexS(unsigned c) { char b[8]; std::snprintf(b, sizeof b, "#%06x", c); return b; }

const char* SETTORI[5] = { "Cintura di Orione", "Nebulosa del Cigno", "Abisso di Cristallo", "Campi di Vega", "Cuore dello Sciame" };
const char* NOMI_BOSS[5] = { "REGINA VESPA DI CRISTALLO", "IDRA MECCANICA", "OCCHIO DELLA NEBULOSA", "CORAZZATA SCARABEO", "IMPERATRICE DELLO SCIAME" };
// colori delle specie: [specie][variante] = { chiaro, scuro }
const unsigned COL_SP[4][4][2] = {
    { { 0xc06aff, 0x300a5a }, { 0xff5a3c, 0x6a0a1a }, { 0x4affc0, 0x0a4a3a }, { 0xffd23c, 0x6a3a0a } },
    { { 0xffd23c, 0xa0400a }, { 0x3cc8ff, 0x1a3a9a }, { 0xff7ad0, 0x7a0a5a }, { 0x9aff5a, 0x2a6a0a } },
    { { 0xffe94a, 0xc96a00 }, { 0x5fffe0, 0x0a6a7a }, { 0xff8a5a, 0x8a1a0a }, { 0xb08aff, 0x3a1a8a } },
    { { 0x7aff6a, 0x103040 }, { 0xff7ad0, 0x401030 }, { 0x6ad8ff, 0x102a50 }, { 0xffb04a, 0x402010 } } };
const int PUNTI[4][2] = { { 150, 400 }, { 80, 160 }, { 50, 100 }, { 100, 200 } };   // in formazione / in picchiata

// --- percorsi curvi (ingressi e picchiate) -----------------------------------------------------
struct Percorso {
    std::vector<Vector2> p;
    std::vector<float> d;
    void Punto(Vector2 q) {
        d.push_back(p.empty() ? 0 : d.back() + Vector2Distance(p.back(), q));
        p.push_back(q);
    }
    Vector2 Ultimo() const { return p.empty() ? Vector2{ 0, 0 } : p.back(); }
    void Bezier(Vector2 b, Vector2 c, Vector2 e) {
        Vector2 a = Ultimo();
        for (int i = 1; i <= 24; i++) {
            float t = i / 24.0f, u = 1 - t;
            Punto({ u * u * u * a.x + 3 * u * u * t * b.x + 3 * u * t * t * c.x + t * t * t * e.x,
                    u * u * u * a.y + 3 * u * u * t * b.y + 3 * u * t * t * c.y + t * t * t * e.y });
        }
    }
    void Arco(Vector2 centro, float r, float a0, float a1) {
        int n = std::max(8, (int)(std::fabs(a1 - a0) * r / 18));
        for (int i = 0; i <= n; i++) { float a = a0 + (a1 - a0) * i / n; Punto({ centro.x + std::cos(a) * r, centro.y + std::sin(a) * r }); }
    }
    float Lunghezza() const { return d.empty() ? 0 : d.back(); }
    Vector2 A(float s, float* ang = nullptr) const {
        if (p.size() < 2) return Ultimo();
        size_t i = std::upper_bound(d.begin(), d.end(), s) - d.begin();
        if (i == 0) i = 1;
        if (i >= p.size()) i = p.size() - 1;
        float seg = std::max(0.001f, d[i] - d[i - 1]);
        float k = std::max(0.0f, std::min(1.0f, (s - d[i - 1]) / seg));
        if (ang) *ang = std::atan2(p[i].y - p[i - 1].y, p[i].x - p[i - 1].x);
        return { p[i - 1].x + (p[i].x - p[i - 1].x) * k, p[i - 1].y + (p[i].y - p[i - 1].y) * k };
    }
};

struct Insetto {
    int specie = 2, var = 0, riga = 0, col = 0;
    Vector2 p{ 0, 0 };
    float ang = -TAU / 4;              // direzione del muso
    int vita = 1;
    int stato = 0;                     // 0 ingresso, 1 verso il posto, 2 in formazione, 3 picchiata, 4 rientro
    bool vivo = true, aura = false;
    float s = 0, vel = 520, ritardo = 0, tFuoco = 0, lampo = 0;
    int colpiDaSparare = 0;
    float scarto = 0, scatto = 0, tScarta = 0, lato = 0;      // in picchiata: quanto si e' spostato dalla rotta per inseguire o schivare, e da che parte attacca
    Percorso per;
};
struct Proiettile { Vector2 p, v; int tipo; float r; };   // 0 goccia, 1 cristallo, 2 sfera grande, 3 polvere
struct Colpo { Vector2 p; bool laser = false, missile = false; float vx = 0; int bersaglio = -1; float t = 0; };
struct Capsula { Vector2 p; int tipo; };   // 0 laser, 1 missili, 2 scudo, 3 doppio
struct Resto { Vector2 p, v; float a, w, t, durata; int tipo, sp, var; };      // quel che resta di un insetto: 0 il corpo che cade girando, 1 un'ala, 2 una scheggia di corazza
struct Anello { Vector2 p; float t, durata, r; Color c; };

struct Parte { Vector2 off{ 0, 0 }; float r = 50, hp = 10, hpMax = 10; bool vulnerabile = true; float lampo = 0; };
struct Boss {
    int tipo = -1, indice = 0;
    bool vivo = false;
    Vector2 p{ 960, -300 };
    float t = 0, tAtt = 2, ingresso = 1, aperto = 1, tCiclo = 0, tSpirale = 0, angSpirale = 0, tMorte = 0, tEvoca = 6;
    int att = 0, fase = 0;
    int carica = 0; float tCarica = 0, caricaX = 0;   // la carica della Regina
    int raggio = 0; float tRaggio = 0, raggioX = 0;   // il raggio dell'Occhio
    std::vector<Parte> parti;
    float Hp() const { float h = 0; for (auto& q : parti) h += std::max(0.0f, q.hp); return h; }
    float HpMax() const { float h = 0; for (auto& q : parti) h += q.hpMax; return h; }
};

// risorse condivise (gioco e vetrina del menu)
Texture2D cacciaTex{}, capsTex[4]{}, sferaTex{}, alaTex{}, scheggiaTex{}, iride{}, vertebra{}, meteoTex[2]{}, cristalloTex{}, alaImp{};
sala::Girevole gIns[4][2], gRegina, gIdra, gTesta, gOcchio, gScarabeo, gCannone, gImperatrice;
std::string gFirma;

class Sciame : public GiocoArcade {
public:
    const char* Nome() const override { return "sciame"; }
    std::string Titolo() const override { return "Sciame di Orione"; }
    const char* ChiaveEffetti() const override { return "livelli"; }
    int IndiceEffetti() const override { return (livello - 1) % std::max(1, NLiv()); }
    std::string Tappa() const override { return "Livello " + std::to_string(livello) + " - " + NomeSettore(Settore()); }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, A/D, levetta o mouse: muovi il caccia", "Spazio, J, clic sinistro o pulsante A: spara",
                 "Gli insetti con l'aura dorata lasciano armi: Laser, Missili, Scudo, Doppio",
                 "Ogni 3 livelli arriva un boss: colpisci i suoi punti deboli" };
    }
    Brano MusicaMenu() const override { return BranoDi(TestoDi(Gen(), "musicaMenu", "Sciame - Tema")); }

    // --- dati del progetto ---
    static const json& Elem(const json& lista, int k) { static const json vuoto = json::object(); return lista.is_array() && k >= 0 && k < (int)lista.size() ? lista[k] : vuoto; }
    int NLiv() const { return cfg["livelli"].is_array() && !cfg["livelli"].empty() ? (int)cfg["livelli"].size() : 1; }
    const json& Liv() const { return Elem(cfg["livelli"], livello - 1); }
    const json& Gen() const { return cfg["generale"]; }
    const json& SettoreJ(int k) const { return Elem(cfg["settori"], k); }
    const json& SpecieJ(int k) const { return Elem(cfg["specie"], k); }
    const json& BossJ(int k) const { return Elem(cfg["boss"], k); }
    std::string NomeSettore(int k) const { return TestoDi(SettoreJ(k), "nome", SETTORI[std::max(0, std::min(4, k))]); }
    int IndiceBoss() const { int b = IntDi(Liv(), "boss", -1); return b >= 0 && b < (int)cfg["boss"].size() ? b : -1; }
    std::string NomeBoss() const { return TestoDi(BossJ(boss.indice), "nome", NOMI_BOSS[std::max(0, boss.tipo)]); }
    Color ColSp(int sp, int var) const { return ColoreDi(SpecieJ(sp), var ? "chiaro2" : "chiaro", Hex(COL_SP[sp][var][0])); }
    Color ColSpScuro(int sp, int var) const { return ColoreDi(SpecieJ(sp), var ? "scuro2" : "scuro", Hex(COL_SP[sp][var][1])); }
    int PuntiSp(int sp, bool volo) const { return IntDi(SpecieJ(sp), volo ? "puntiVolo" : "punti", PUNTI[sp][volo ? 1 : 0]); }

    static std::vector<std::pair<std::string, std::string>> NomiSuoni() {
        return { { "sc_sparo", "Sparo del caccia" }, { "sc_esplodi", "Insetto abbattuto" }, { "sc_tuffo", "Picchiata" }, { "sc_ingresso", "Inizio livello" },
                 { "sc_allarme", "Arriva il boss" }, { "sc_metallo", "Colpo su corazza" }, { "sc_boom", "Grande esplosione" }, { "sc_capsula", "Arma presa" },
                 { "sc_missile", "Missili" }, { "sc_laser", "Laser" }, { "sc_scudo", "Scudo consumato" }, { "sc_morte", "Caccia distrutto" },
                 { "sc_vita", "Vita extra" }, { "sc_stemma", "Livello superato" }, { "sc_colpito", "Boss colpito" } };
    }
    json Predefiniti() const override {
        json j;
        j["generale"] = { { "vite", 3 }, { "vitaExtra", 30000 }, { "vitaOgni", 100000 }, { "velocitaCaccia", 820 }, { "colpi", 2 },
                          { "aura", 0.11 }, { "astuzia", 1.0 }, { "coloreCaccia", "#dfe6f2" }, { "musicaMenu", "Sciame - Tema" }, { "fine", "LO SCIAME E' SCONFITTO!" } };
        const char* cieli[5][5] = { { "#000814", "#04213f", "#0a3b5c", "#00b4ff", "#7fe0ff" }, { "#0a0418", "#2a0a40", "#4a1060", "#ff5ad0", "#ffb0f0" },
                                    { "#000a10", "#022a30", "#063a40", "#3cffe0", "#b0fff0" }, { "#0c0800", "#2a1a08", "#4a2a10", "#ffb040", "#ffe0a0" },
                                    { "#0a0000", "#2a0410", "#40081a", "#ff3a3a", "#ffa0a0" } };
        const char* musiche[5] = { "Sciame - Cintura di Orione", "Sciame - Nebulosa del Cigno", "Sciame - Abisso di Cristallo", "Sciame - Campi di Vega", "Sciame - Cuore dello Sciame" };
        for (int k = 0; k < 5; k++)
            j["settori"].push_back({ { "nome", SETTORI[k] }, { "alto", cieli[k][0] }, { "medio", cieli[k][1] }, { "basso", cieli[k][2] }, { "luce", cieli[k][3] },
                                     { "chiaro", cieli[k][4] }, { "musica", musiche[k] } });
        const char* nomi[4] = { "Scarabeo", "Farfalla", "Vespa", "Libellula" };
        for (int k = 0; k < 4; k++)
            j["specie"].push_back({ { "nome", nomi[k] }, { "chiaro", HexS(COL_SP[k][0][0]) }, { "scuro", HexS(COL_SP[k][0][1]) },
                                    { "chiaro2", HexS(COL_SP[k][1][0]) }, { "scuro2", HexS(COL_SP[k][1][1]) }, { "punti", PUNTI[k][0] }, { "puntiVolo", PUNTI[k][1] },
                                    { "vita", k == 0 ? 2 : 1 }, { "velocita", k == 3 ? 1.25 : 1.0 } });
        const char* nb[5] = { "Regina Vespa di Cristallo", "Idra Meccanica", "Occhio della Nebulosa", "Corazzata Scarabeo", "Imperatrice dello Sciame" };
        for (int k = 0; k < 5; k++)
            j["boss"].push_back({ { "nome", nb[k] }, { "comportamento", k }, { "resistenza", 1.0 }, { "aggressivita", 1.0 }, { "punti", 10000 + k * 5000 },
                                  { "musica", "Sciame - Boss" } });
        for (int n = 1; n <= 15; n++) {
            bool b = n % 3 == 0;
            j["livelli"].push_back({ { "settore", std::min(4, (n - 1) / 3) }, { "boss", b ? n / 3 - 1 : -1 },
                                     { "riga1", b ? -1 : 0 }, { "riga2", b ? -1 : 1 }, { "riga3", b ? -1 : (n >= 10 ? 3 : 1) }, { "riga4", 2 },
                                     { "riga5", b ? (n >= 6 ? 3 : 1) : (n >= 4 ? 3 : 2) }, { "ingresso", 0 },
                                     { "picchiate", 1.0 }, { "velocita", 1.0 }, { "fuoco", 1.0 } });
        }
        j["armi"] = { { "laser", 15 }, { "missili", 15 } };
        json su = json::object();
        for (auto& n : NomiSuoni()) su[n.first] = "";
        j["suoni"] = su;
        for (auto kv : { std::pair<int, int>{ 2, 15 }, { 5, 7 }, { 8, 3 }, { 11, 16 } }) if (kv.first < (int)j["livelli"].size()) j["livelli"][kv.first]["effetti"] = kv.second;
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
        auto C = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "colore" } }; };
        auto T = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "testo" } }; };
        auto S = [](const char* k, const char* n, json v) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "scelta" }, { "voci", v } }; };
        auto Rf = [](const char* k, const char* n, const char* da, const char* vuoto = "") { json f = { { "chiave", k }, { "nome", n }, { "tipo", "rif" }, { "da", da } }; if (*vuoto) f["vuoto"] = vuoto; return f; };
        auto B = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "brano" } }; };
        json G = { { "chiave", "grafica" }, { "nome", "Grafica" }, { "tipo", "grafica" } };
        json Sf = { { "chiave", "sfondo" }, { "nome", "Sfondo" }, { "tipo", "sfondo" } };
        Cat("livelli", "Livelli", true, "Ogni livello: il settore dello spazio, il boss (se c'e'), quale insetto in ogni riga della formazione, le traiettorie d'ingresso, "
            "quanto spesso si tuffano, velocita' e fuoco. Il gioco finisce dopo l'ultimo livello.",
            { Rf("settore", "Settore", "settori"), Rf("boss", "Boss", "boss", "(nessuno)"),
              Rf("riga1", "Riga 1 (in alto)", "specie", "(vuota)"), Rf("riga2", "Riga 2", "specie", "(vuota)"), Rf("riga3", "Riga 3", "specie", "(vuota)"),
              Rf("riga4", "Riga 4", "specie", "(vuota)"), Rf("riga5", "Riga 5 (in basso)", "specie", "(vuota)"),
              S("ingresso", "Traiettorie d'ingresso", { "A sorpresa", "Giro della morte", "Curva dal basso", "Serpentina", "Spirale", "Picchiata e risalita", "Doppio otto" }),
              N("picchiate", "Quanto spesso si tuffano", 0.2, 3, 0.05, "%.2f"), N("velocita", "Velocita' degli insetti", 0.5, 2, 0.05, "%.2f"),
              N("fuoco", "Quanto sparano", 0.2, 3, 0.05, "%.2f"), S("effetti", "Effetti speciali", VociEffettiArcade()) }, 1, 60, "Livello");
        Cat("specie", "Insetti", true, "Le quattro specie: nome, due coppie di colori (la seconda si vede a righe alterne e quando lo scarabeo e' ferito), punti, colpi per abbatterli e velocita' in picchiata. "
            "Scarabeo: si tuffa con due farfalle di scorta. Farfalla: fa un anello. Libellula: scende a zig-zag.",
            { T("nome", "Nome"), G, C("chiaro", "Colore chiaro"), C("scuro", "Colore scuro"), C("chiaro2", "Secondo colore chiaro"), C("scuro2", "Secondo colore scuro"),
              N("punti", "Punti in formazione", 10, 5000, 10), N("puntiVolo", "Punti in picchiata", 10, 5000, 10), N("vita", "Colpi per abbatterlo", 1, 9, 1),
              N("velocita", "Velocita' in picchiata", 0.5, 2.5, 0.05, "%.2f") }, 4, 4, "Insetto");
        Cat("boss", "Boss", true, "I boss: nome, comportamento (ognuno ha i suoi attacchi e punti deboli), resistenza, aggressivita', punti e musica.",
            { T("nome", "Nome"), G, S("comportamento", "Comportamento", { "Regina Vespa (ventagli, evoca, carica)", "Idra (tre teste, poi il nucleo)",
                                                                         "Occhio (si apre, spirali, raggio)", "Corazzata (guscio che si apre, cannoni)", "Imperatrice (ali, spirali, evoca)" }),
              N("resistenza", "Resistenza", 0.3, 4, 0.05, "%.2f"), N("aggressivita", "Aggressivita'", 0.3, 3, 0.05, "%.2f"), N("punti", "Punti", 0, 100000, 500),
              B("musica", "Musica") }, 1, 20, "Boss");
        Cat("settori", "Settori", true, "Gli sfondi: i colori del cielo, della luce e del pianeta in basso, e la musica del settore.",
            { T("nome", "Nome"), Sf, C("alto", "Cielo in alto"), C("medio", "Cielo a meta'"), C("basso", "Cielo in basso"), C("luce", "Luce e nebulose"),
              C("chiaro", "Pianeta e luna"), B("musica", "Musica") }, 5, 5, "Settore");
        Cat("generale", "Caccia e regole", false, "Le regole della partita e il caccia del giocatore.",
            { G, N("vite", "Vite all'inizio", 1, 9, 1), N("vitaExtra", "Prima vita extra a", 0, 300000, 1000), N("vitaOgni", "Poi una vita ogni", 1000, 500000, 1000),
              N("velocitaCaccia", "Velocita' del caccia", 300, 1500, 20), N("colpi", "Colpi in volo insieme", 1, 6, 1),
              N("astuzia", "Astuzia degli insetti (inseguono, schivano, attaccano in coppia)", 0, 2, 0.05, "%.2f"), C("coloreCaccia", "Colore del caccia"),
              N("aura", "Insetti con l'aura dorata (armi)", 0, 0.6, 0.01, "%.2f"), B("musicaMenu", "Musica del menu"), T("fine", "Scritta della vittoria") });
        Cat("armi", "Armi bonus", false, "Quanti secondi durano Laser e Missili. Scudo e Doppio caccia durano fino al primo colpo preso.",
            { N("laser", "Laser (secondi)", 1, 90, 1), N("missili", "Missili (secondi)", 1, 90, 1) });
        json su = json::array();
        for (auto& n : NomiSuoni()) su.push_back({ { "chiave", n.first }, { "nome", n.second }, { "tipo", "effetto" } });
        Cat("suoni", "Effetti sonori", false, "Ogni suono del gioco: lascia 'predefinito' o scegli un effetto creato nella sezione Audio.", su);
        return voci;
    }
    int Tappe() const override { return NLiv(); }
    void IniziaDa(int tappa) override { livello = std::max(1, std::min(NLiv(), tappa + 1)); IniziaLivello(); }

    // --- stato ---
    Caso caso;
    uint64_t seme = 1, casoInizio = 0;
    Regista regista;
    int livello = 1, vite = 3, prossimaVita = 30000, record = 0;
    std::vector<Insetto> ins;
    std::vector<Proiettile> nemici;
    std::vector<Colpo> colpi;
    std::vector<Capsula> capsule;
    std::vector<Anello> anelli;
    Boss boss;
    float px = 960, tRicarica = 0, tInv = 0, tMorto = 0;
    int arma = 0; float tArma = 0;   // 0 base, 1 laser, 2 missili
    bool scudo = false, doppio = false;
    float tFormazione = 0, respiro = 0, tPicchiata = 3, tLivello = 0, tFine = -1, tMissile = 0;
    int gruppiEntrati = 0; float tGruppo = 0;
    std::vector<std::vector<int>> gruppi;   // indici degli insetti per gruppo d'ingresso
    std::vector<int> modelli;               // modello di traiettoria per gruppo
    std::string scritta, sotto; float tScritta = 0; Color colScritta = WHITE;
    float tScosse = 0;
    std::vector<Resto> resti;
    float pxPrima = 960, velC = 0;      // la velocita' del caccia, che gli insetti piu' svegli prevedono
    float Astuzia() const { return NumDi(Gen(), "astuzia", 1); }
    Particelle part;
    struct Testo { Vector2 p; std::string t; float vita; Color c; };
    std::vector<Testo> testi;
    float colpiLivello = 0, aSegnoLivello = 0;

    int Settore() const { return std::max(0, std::min(4, IntDi(Liv(), "settore", (livello - 1) / 3))); }
    bool LivelloBoss() const { return IndiceBoss() >= 0; }

    void Prepara() override { PreparaGrafica(); PreparaSuoni(); }

    // ======================= GRAFICA =======================
    void PreparaGrafica() {
        std::string firma = cfg["specie"].dump() + TestoDi(Gen(), "coloreCaccia");
        if (cacciaTex.id && firma == gFirma) return;
        gFirma = firma;
        const float TA = TAU / 6;
        for (int sp = 0; sp < 4; sp++) for (int v = 0; v < 2; v++) {
            Color a = ColSp(sp, v), b = ColSpScuro(sp, v); sala::Girevole& g = gIns[sp][v];
            if (g.Uguale(TextFormat("ins %d %d %d", sp, ColorToInt(a), ColorToInt(b)))) continue;
            g.Butta(); g.dir = 1; g.pose = 6; g.mezzo = 1.12f;
            for (int f = 0; f < 6; f++) g.v.push_back(cose::Fotografa([&](scu::Modello& M) { sciame::Insetto(M, sp, std::sin(f * TA), std::cos(f * TA), a, b); }, 1.12f, 0, 6, 192));
        }
        if (cacciaTex.id) UnloadTexture(cacciaTex);
        { mezzi::Tinte t; t.corpo = ColoreDi(Gen(), "coloreCaccia", Hex(0xdfe6f2)); t.ali = Hex(0xd8303a); t.vetro = Hex(0x2a6ad8); cacciaTex = mezzi::Quadro(320, 320, mezzi::CACCIA_STELLARE, t, 0, 78, 0.97f); }
        if (sferaTex.id) return;
        const unsigned capCol[4] = { 0xe83a3a, 0x2a96e8, 0x3ac850, 0xf0b81a };
        for (int i = 0; i < 4; i++) capsTex[i] = cose::Fotografa([&](scu::Modello& M) { sciame::Capsula(M, Hex(capCol[i])); }, 0.58f, 0, 14, 128);
        sferaTex = cose::Fotografa([](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::UMIDO, 0.03f, 0.05f, 0.3f); p.Palla(0, { 0, 0, 0 }, 0.42f, { 214, 60, 160, 255 }, 0.02f); for (int i = 0; i < 16; i++) { float y = 1 - 2 * (i + 0.5f) / 16, r = std::sqrt(1 - y * y), u = i * 2.4f; p.Arto(0, { 0, 0, 0 }, { 0.56f * r * std::cos(u), 0.56f * y, 0.56f * r * std::sin(u) }, 0.10f, 0.02f, { 255, 176, 226, 255 }, 0.04f); } }, 0.62f, 0, 10, 128);
        alaTex = cose::Fotografa([](scu::Modello& M) { sciame::Ala(M, { -0.5f, 0, 0 }, 0, 1.0f, 0.22f, { 220, 236, 255, 170 }, { 100, 100, 130, 230 }, 0); }, 0.6f, 0, 6, 96);
        scheggiaTex = cose::Fotografa([](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::GUSCIO, 0.03f, 0.1f, 0.4f); p.Uovo(0, { 0, 0, 0 }, { 0.42f, 0.30f, 0.16f }, { 236, 236, 236, 255 }, 0.02f); p.Togli({ 0.30f, 0.24f, 0.05f }, { 0.26f, 0.2f, 0.3f }, 0.02f); }, 0.5f, 0, 20, 96);
        for (int i = 0; i < 2; i++) meteoTex[i] = mezzi::Quadro(256, 256, mezzi::ASTEROIDE, { Hex(i ? 0x6e6470 : 0x7c7484) }, 80.0f * i, 20 + 40 * i, 0.97f);
        cristalloTex = cose::Fotografa([](scu::Modello& M) { for (int i = 0; i < 9; i++) { float u = i * 0.7f, l = 0.42f + 0.3f * sala::Hash01(i * 7 + 3); sciame::Cristallo(M, { 0, 0, 0 }, { l * std::cos(u), l * std::sin(u), 0.3f * std::sin(i * 2.0f) }, 0.09f, { 90, 170, 240, 255 }); } }, 0.8f, 0, 10, 256);
        PreparaBoss();
    }

    // I cinque boss, scolpiti a pezzi: quello che si muove da solo (teste, cannoni, iride, ali) e' un pezzo a parte.
    void PreparaBoss() {
        auto Fai = [](sala::Girevole& g, int pose, float mezzo, int lato, const std::function<void(scu::Modello&, int)>& f) {
            g.dir = 1; g.pose = pose; g.mezzo = mezzo; for (int i = 0; i < pose; i++) g.v.push_back(cose::Fotografa([&](scu::Modello& M) { f(M, i); }, mezzo, 0, 4, lato));
        };
        Fai(gRegina, 6, 1.62f, 576, [](scu::Modello& M, int i) { sciame::Regina(M, std::sin(i * TAU / 6), std::cos(i * TAU / 6)); });
        Fai(gIdra, 1, 1.25f, 576, [](scu::Modello& M, int) { sciame::CorpoIdra(M); });
        Fai(gTesta, 3, 1.05f, 320, [](scu::Modello& M, int i) { sciame::TestaIdra(M, i * 0.5f); });
        Fai(gOcchio, 16, 1.25f, 608, [](scu::Modello& M, int i) { sciame::OcchioNebulosa(M, (i / 4) / 3.0f, std::sin((i % 4) * TAU / 4 + 0.4f)); });
        Fai(gScarabeo, 5, 1.42f, 640, [](scu::Modello& M, int i) { sciame::Corazzata(M, i / 4.0f, std::sin(i * TAU / 2.5f)); });
        Fai(gCannone, 1, 1.0f, 192, [](scu::Modello& M, int) { sciame::Cannone(M); });
        Fai(gImperatrice, 6, 1.36f, 576, [](scu::Modello& M, int i) { sciame::Imperatrice(M, std::sin(i * TAU / 6), std::cos(i * TAU / 6)); });
        iride = cose::Fotografa([](scu::Modello& M) { sciame::IrideNebulosa(M); }, 0.52f, 0, 0, 192);
        vertebra = cose::Fotografa([](scu::Modello& M) { sciame::VertebraIdra(M); }, 0.72f, 0, 0, 128);
        alaImp = cose::Fotografa([](scu::Modello& M) { sciame::AlaImperatrice(M); }, 1.15f, 0, 0, 512);
    }

    // ======================= SUONI E MUSICA =======================
    void PreparaSuoni() {
        CreaSuono("sc_sparo", 0.2f, [](float t) { float f = 2200 * std::exp(-t * 18) + 500; return 0.32f * Onda(3, f * t) + 0.2f * Onda(0, f * 0.5f * t) * Inviluppo(t, 0.001f, 0.2f, 2); });
        CreaSuono("sc_esplodi", 0.5f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.35f; float f = 700 * std::exp(-t * 9); return (0.6f * y + 0.35f * Onda(1, f * t)) * Inviluppo(t, 0.002f, 0.5f, 2.4f); });
        CreaSuono("sc_tuffo", 1.1f, [](float t) { float f = 1500 - 1000 * t + 40 * std::sin(t * 50); return 0.18f * Onda(3, f * t) * Inviluppo(t, 0.05f, 1.1f, 1); });
        CreaSuono("sc_ingresso", 2.4f, [](float t) {
            static const float m[] = { 523, 659, 784, 1047, 784, 1047, 1319, 1568 };
            int n = std::min(7, (int)(t * 4)); float tt = t - n * 0.25f;
            return 0.22f * (Onda(0, m[n] * t) * 0.6f + Onda(1, m[n] * 0.5f * t)) * Inviluppo(tt, 0.005f, n == 7 ? 1.2f : 0.25f, 1.2f); });
        CreaSuono("sc_allarme", 2.0f, [](float t) { float f = std::fmod(t, 0.5f) < 0.25f ? 660 : 880; return 0.22f * Onda(2, f * t) * Inviluppo(t, 0.02f, 2.0f, 0.4f); });
        CreaSuono("sc_metallo", 0.15f, [](float t) { return 0.25f * (Onda(0, 1800 * t) * 0.5f + Onda(0, 2630 * t) * 0.4f + Rumore() * 0.3f) * Inviluppo(t, 0, 0.15f, 3); });
        CreaSuono("sc_boom", 2.6f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.08f; return (1.4f * y + 0.4f * Onda(3, 60 * std::exp(-t) * t)) * Inviluppo(t, 0.01f, 2.6f, 1.8f); });
        CreaSuono("sc_capsula", 0.6f, [](float t) { int n = (int)(t * 12); float f = 660 * std::pow(2.0f, (n % 6) * 4 / 12.0f); return 0.25f * Onda(1, f * t) * Inviluppo(t, 0, 0.6f, 1); });
        CreaSuono("sc_missile", 0.5f, [](float t) { static float y = 0; y += (Rumore() - y) * (0.1f + t); return 0.4f * y * Inviluppo(t, 0.02f, 0.5f, 1.5f); });
        CreaSuono("sc_laser", 0.3f, [](float t) { return 0.24f * Onda(2, (2400 - 3000 * t) * t) * Inviluppo(t, 0, 0.3f, 1.4f); });
        CreaSuono("sc_scudo", 0.5f, [](float t) { return 0.3f * Onda(3, (400 + 1200 * t) * t) * Inviluppo(t, 0, 0.5f, 1); });
        CreaSuono("sc_morte", 1.6f, [](float t) {
            static float y = 0; y += (Rumore() - y) * 0.2f;
            static const float m[] = { 880, 740, 622, 523, 440, 370, 311, 262 };
            int n = std::min(7, (int)(t * 6));
            return 0.5f * y * Inviluppo(t, 0, 1.0f, 2) + 0.2f * Onda(0, m[n] * t) * Inviluppo(t, 0, 1.6f, 1); });
        CreaSuono("sc_vita", 1.0f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093, 1568, 2093 }; int n = std::min(5, (int)(t * 7)); return 0.22f * Onda(0, m[n] * t) * Inviluppo(t, 0, 1.0f, 0.6f); });
        CreaSuono("sc_stemma", 1.4f, [](float t) { return 0.2f * (Onda(3, 1568 * t) + 0.6f * Onda(3, 2349 * t) + 0.4f * Onda(3, 3136 * t)) * Inviluppo(t, 0.005f, 1.4f, 2); });
        CreaSuono("sc_colpito", 0.12f, [](float t) { return 0.25f * Onda(0, 300 * t) * Inviluppo(t, 0, 0.12f, 2); });
    }
    std::vector<Brano> BraniPredefiniti() const override {
        std::vector<Brano> b;
        b.push_back(CreaBrano("Sciame - Cintura di Orione", 126, 8, {
            { "Guida", 0, 0.28f, "E5:1 B4:1 E5:1 G5:1 F#5:2 E5:1 D5:1 E5:2 B4:2 C5:1 D5:1 E5:2 G5:1 A5:1 B5:2 A5:1 G5:1 F#5:1 D5:1 E5:4" },
            { "Basso", 2, 0.4f, "E2:1 E2:1 E3:1 E2:1 C2:1 C2:1 C3:1 C2:1 D2:1 D2:1 D3:1 D2:1 B1:1 B1:1 B2:1 B1:1" },
            { "Arpa", 1, 0.16f, "E4:1 G4:1 B4:1 G4:1 C4:1 E4:1 G4:1 E4:1 D4:1 F#4:1 A4:1 F#4:1 B3:1 D#4:1 F#4:1 D#4:1" },
            { "Batteria", 4, 0.45f, "K.h.S.h.K.KhS.h.", true } }));
        b.push_back(CreaBrano("Sciame - Nebulosa del Cigno", 100, 8, {
            { "Campane", 3, 0.34f, "D5:2 F5:2 A5:3 G5:1 F5:2 E5:2 D5:4 C5:2 E5:2 G5:3 F5:1 E5:2 C5:2 D5:4" },
            { "Pad", 1, 0.22f, "D3:8 Bb2:8 C3:8 A2:8" },
            { "Battito", 4, 0.32f, "K...h.S.K.h.S.hh", true } }));
        b.push_back(CreaBrano("Sciame - Abisso di Cristallo", 138, 8, {
            { "Cristallo", 3, 0.3f, "A5:1 E5:1 A5:1 C6:1 B5:1 G5:1 E5:2 F5:1 C5:1 F5:1 A5:1 G5:2 E5:2 A5:1 E5:1 A5:1 C6:1 D6:1 C6:1 B5:2 C6:4 A5:4" },
            { "Basso", 0, 0.36f, "A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 F1:1 F2:1 G1:1 G2:1 G1:1 G2:1 E1:1 E2:1 E1:1 E2:1" },
            { "Batteria", 4, 0.5f, "K.hhS.hoK.KhS.hh", true } }));
        b.push_back(CreaBrano("Sciame - Campi di Vega", 112, 8, {
            { "Ottoni", 2, 0.28f, "G4:2 B4:1 D5:1 G5:2 F#5:1 E5:1 D5:2 B4:2 C5:2 E5:1 G5:1 A5:2 G5:1 F#5:1 G5:4 D5:4" },
            { "Basso", 2, 0.4f, "G1:2 G2:2 E1:2 E2:2 C2:2 C3:2 D2:2 D3:2" },
            { "Batteria", 4, 0.45f, "K..hS..hK.KhS.hh", true } }));
        b.push_back(CreaBrano("Sciame - Cuore dello Sciame", 144, 8, {
            { "Guida", 2, 0.27f, "C5:1 Eb5:1 G5:1 C6:1 Bb5:1 G5:1 Ab5:2 F5:1 Ab5:1 C6:1 F6:1 Eb6:1 C6:1 D6:2 C5:1 Eb5:1 G5:1 C6:1 D6:1 Eb6:1 D6:1 B5:1 C6:4" },
            { "Basso", 0, 0.38f, "C2:1 C3:1 C2:1 C3:1 Ab1:1 Ab2:1 Ab1:1 Ab2:1 F1:1 F2:1 F1:1 F2:1 G1:1 G2:1 G1:1 G2:1" },
            { "Batteria", 4, 0.5f, "KhhhShhhKhKhShho", true } }));
        b.push_back(CreaBrano("Sciame - Boss", 150, 8, {
            { "Allarme", 2, 0.26f, "E5:1 E5:1 F5:1 E5:1 G5:1 E5:1 Bb5:2 A5:1 A5:1 Bb5:1 A5:1 C6:1 A5:1 E5:2 E5:1 E5:1 F5:1 E5:1 G5:1 Bb5:1 C6:1 Db6:1 E6:4 E5:4" },
            { "Basso", 0, 0.42f, "E1:1 E2:1 E1:1 E2:1 E1:1 E2:1 F1:1 F2:1 E1:1 E2:1 E1:1 E2:1 G1:1 G2:1 F1:1 F2:1" },
            { "Batteria", 4, 0.55f, "KoKoSoKoKoKoSoKS", true } }));
        b.push_back(CreaBrano("Sciame - Tema", 118, 8, {
            { "Melodia", 0, 0.3f, "G4:1 C5:1 E5:1 G5:1 F5:2 E5:1 D5:1 C5:2 G4:2 A4:1 C5:1 F5:1 A5:1 G5:2 E5:2 F5:1 E5:1 D5:1 B4:1 C5:4" },
            { "Basso", 2, 0.4f, "C2:1 C3:1 C2:1 C3:1 A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 F1:1 F2:1 G1:1 G2:1 G1:1 G2:1" },
            { "Arpeggio", 1, 0.15f, "C4:1 E4:1 G4:1 E4:1 A3:1 C4:1 E4:1 C4:1 F3:1 A3:1 C4:1 A3:1 G3:1 B3:1 D4:1 B3:1" },
            { "Batteria", 4, 0.42f, "K...S...K.K.S..h", true } }));
        return b;
    }

    // ======================= PARTITA =======================
    void Nuova(uint64_t s, int g) override {
        seme = s; giocatore = g;
        caso.Semina(s ^ 0x5C1A3Eull);
        regista = Regista{};
        livello = 1; vite = IntDi(Gen(), "vite", 3); prossimaVita = IntDi(Gen(), "vitaExtra", 30000); punteggio = 0; tempo = 0;
        finito = vinto = false; puntiDiControllo = 0;
        arma = 0; tArma = 0; scudo = doppio = false; px = 960; tMorto = 0; tInv = 0;
        colpi.clear(); nemici.clear(); capsule.clear(); part.v.clear(); testi.clear(); anelli.clear();
        LeggiRecord();
        IniziaLivello();
    }
    void LeggiRecord() { std::ifstream f(FileAccanto(".record")); record = 0; if (f) f >> record; }
    void ScriviRecord() { if (punteggio <= record) return; record = punteggio; std::ofstream f(FileAccanto(".record")); if (f) f << record; }

    Vector2 Posto(const Insetto& a) const {
        float b = 1 + 0.07f * std::sin(respiro);   // la formazione "respira"
        float onda = tFormazione < 0 ? 0 : std::sin(tempo * 0.6f) * 40 * (1 - std::min(1.0f, respiro * 0.0f));
        float cx = 960 + (gruppiEntrati < (int)gruppi.size() ? onda : 0);
        return { cx + (a.col - 4.5f) * PASSO_C * b, 170 + a.riga * PASSO_R * b };
    }

    void IniziaLivello() {
        casoInizio = caso.s;
        ins.clear(); nemici.clear(); gruppi.clear(); modelli.clear();
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.missile; }), colpi.end());
        boss = Boss{};
        int sett = Settore();
        // la formazione: 4 scarabei, 16 farfalle, 20 vespe (o libellule dal livello 4)
        auto Aggiungi = [&](int riga, int col, int sp) {
            Insetto a; a.riga = riga; a.col = col; a.specie = sp;
            a.var = (sett + (sp == 0 ? 0 : riga)) % 2;
            a.vita = std::max(1, IntDi(SpecieJ(sp), "vita", sp == 0 ? 2 : 1));
            a.aura = caso.P(NumDi(Gen(), "aura", 0.11f));
            a.vivo = true; a.stato = 0; a.p = { -999, -999 };
            ins.push_back(a);
            return (int)ins.size() - 1;
        };
        // specie di ogni riga (dai dati del livello; -1 = riga vuota)
        int sr[5];
        const char* chiavi[5] = { "riga1", "riga2", "riga3", "riga4", "riga5" };
        for (int k = 0; k < 5; k++) { sr[k] = IntDi(Liv(), chiavi[k], -1); if (sr[k] >= (int)cfg["specie"].size() || sr[k] > 3) sr[k] = -1; }
        auto Metti = [&](std::vector<int>& gr, int riga, int col) { if (sr[riga] >= 0) gr.push_back(Aggiungi(riga, col, sr[riga])); };
        std::vector<int> g[5];
        if (LivelloBoss()) {
            for (int c = 1; c <= 8; c++) for (int rr = 0; rr < 5; rr++) if (rr >= 3 || c % 2 == 0) Metti(g[c <= 4 ? 0 : 1], rr, c);
            boss.indice = IndiceBoss();
            boss.tipo = std::max(0, std::min(4, IntDi(BossJ(boss.indice), "comportamento", 0)));
            boss.vivo = true; boss.p = { 960, -300 }; boss.ingresso = 1;
            CreaParti();
        } else {
            for (int c = 3; c <= 6; c++) Metti(g[0], 3, c);
            for (int c = 3; c <= 6; c++) Metti(g[0], 1, c);
            for (int c = 3; c <= 6; c++) Metti(g[1], 0, c);
            for (int c : { 1, 2, 7, 8 }) Metti(g[1], 1, c);
            for (int c = 1; c <= 8; c++) Metti(g[2], 2, c);
            for (int c : { 0, 1, 2, 7, 8, 9 }) Metti(g[3], 3, c);
            for (int c : { 0, 1 }) Metti(g[3], 4, c);
            for (int c = 2; c <= 9; c++) Metti(g[4], 4, c);
        }
        int ingresso = IntDi(Liv(), "ingresso", 0);
        for (auto& v : g) if (!v.empty()) { gruppi.push_back(v); int m = caso.I(0, 5); modelli.push_back(ingresso > 0 ? std::min(5, ingresso - 1 + (int)gruppi.size() % 2) : m); }
        gruppiEntrati = 0; tGruppo = 1.2f;
        tFormazione = 0; respiro = 0;
        tPicchiata = 4.0f;
        tLivello = 0; tFine = -1;
        colpiLivello = regista.colpiSparati; aSegnoLivello = regista.colpiAndatiASegno;
        if (LivelloBoss()) {
            scritta = "ATTENZIONE!"; sotto = "Arriva il boss: " + NomeBoss(); colScritta = Hex(0xff5a7a);
            Suona("sc_allarme", 0.8f);
            SuonaMusica(BranoDi(TestoDi(BossJ(boss.indice), "musica", "Sciame - Boss")));
        } else {
            scritta = "LIVELLO " + std::to_string(livello); sotto = NomeSettore(sett); colScritta = WHITE;
            Suona("sc_ingresso", 0.8f);
            SuonaMusica(BranoDi(TestoDi(SettoreJ(sett), "musica")));
        }
        tScritta = 2.8f;
        puntiDiControllo++;
    }

    void CreaParti() {
        float k = (0.85f + 0.3f * regista.sfida) * std::max(0.1f, NumDi(BossJ(boss.indice), "resistenza", 1));
        auto P = [&](float x, float y, float r, float hp, bool vul) { Parte q; q.off = { x, y }; q.r = r; q.hp = q.hpMax = std::round(hp * k); q.vulnerabile = vul; boss.parti.push_back(q); };
        switch (boss.tipo) {
            case 0: P(0, 20, 95, 90, true); break;
            case 1: P(0, 10, 90, 80, false); P(-260, 200, 55, 36, true); P(0, 230, 55, 36, true); P(260, 200, 55, 36, true); break;
            case 2: P(0, 0, 135, 170, true); break;
            case 3: P(0, 20, 90, 120, false); P(-250, 70, 50, 45, true); P(250, 70, 50, 45, true); break;
            default: P(0, 40, 90, 170, false); P(-240, -10, 120, 75, true); P(240, -10, 120, 75, true); break;
        }
    }

    // Traiettorie d'ingresso: sei modelli (anche specchiati) scelti dal seme.
    Percorso PercorsoIngresso(int modello, bool specchio, Vector2 posto) {
        Percorso p;
        auto M = [&](float x, float y) -> Vector2 { return { specchio ? 1920 - x : x, y }; };
        switch (modello) {
            case 0:   // dall'alto al centro, giro della morte in basso
                p.Punto(M(860, -60)); p.Bezier(M(860, 300), M(560, 520), M(560, 700));
                p.Arco(M(720, 700), 160, specchio ? 0 : TAU / 2, specchio ? -TAU / 2 * 1.5f : TAU / 2 + TAU * 0.75f);
                break;
            case 1:   // dal basso a sinistra, curva larga
                p.Punto(M(-60, 980)); p.Bezier(M(400, 900), M(700, 700), M(760, 480));
                p.Arco(M(620, 480), 140, specchio ? TAU / 2 : 0, specchio ? TAU / 2 + TAU * 0.6f : -TAU * 0.6f);
                break;
            case 2:   // dall'angolo in alto, serpentina
                p.Punto(M(200, -60)); p.Bezier(M(200, 400), M(700, 300), M(900, 600)); p.Bezier(M(1100, 900), M(1400, 500), M(1100, 380));
                break;
            case 3:   // dal lato, spirale
                p.Punto(M(-60, 420)); p.Bezier(M(300, 420), M(500, 560), M(700, 560));
                p.Arco(M(700, 440), 120, TAU / 4 * (specchio ? 1 : 1), specchio ? TAU / 4 + TAU * 1.0f : TAU / 4 - TAU * 1.0f);
                break;
            case 4:   // picchiata dall'alto e risalita
                p.Punto(M(1500, -60)); p.Bezier(M(1300, 500), M(900, 900), M(700, 760)); p.Bezier(M(500, 620), M(700, 420), M(900, 440));
                break;
            default:  // doppio otto
                p.Punto(M(-60, 200)); p.Bezier(M(500, 100), M(700, 700), M(960, 640)); p.Bezier(M(1220, 580), M(1100, 300), M(900, 360));
                break;
        }
        (void)posto;
        return p;
    }
    Percorso PercorsoPicchiata(const Insetto& a) {
        Percorso p;
        p.Punto(a.p);
        float lato = a.p.x < 960 ? -1.0f : 1.0f;
        float mira = caso.P(0.55f) ? px : regista.abitX * 1920;
        mira = std::max(120.0f, std::min(1800.0f, mira + caso.F(-120, 120)));
        // mezzo giro verso l'esterno, poi giu' verso il caccia
        p.Arco({ a.p.x + lato * 60, a.p.y }, 60, lato > 0 ? TAU / 2 : 0, lato > 0 ? TAU / 2 + TAU / 2 : -TAU / 2);
        Vector2 q = p.Ultimo();
        if (a.specie == 3) {   // la libellula scende a zig-zag
            float x = q.x, y = q.y;
            for (int i = 0; i < 5; i++) { float nx = mira + (i % 2 ? -1 : 1) * 220.0f, ny = y + 170; p.Bezier({ x, y + 60 }, { nx, ny - 60 }, { nx, ny }); x = nx; y = ny; }
            p.Bezier({ x, y + 80 }, { mira, 1100 }, { mira, 1180 });
        } else if (a.specie == 1 && caso.P(0.5f)) {   // la farfalla fa un anello a meta' strada
            p.Bezier({ q.x, q.y + 200 }, { mira - lato * 200, 520 }, { mira - lato * 100, 620 });
            Vector2 r = p.Ultimo();
            p.Arco({ r.x + lato * 90, r.y }, 90, lato > 0 ? TAU / 2 : 0, lato > 0 ? TAU / 2 - TAU : TAU);
            p.Bezier({ r.x, r.y + 200 }, { mira, 900 }, { mira + lato * 120, 1180 });
        } else {
            p.Bezier({ q.x, q.y + 260 }, { mira - lato * 260, 640 }, { mira, 860 });
            p.Bezier({ mira + lato * 100, 980 }, { mira + lato * 200, 1080 }, { mira + lato * 260, 1180 });
        }
        return p;
    }

    int Vivi() const { int n = 0; for (auto& a : ins) n += a.vivo; return n; }

    void Punti(int p, Vector2 dove, Color c) {
        punteggio += p;
        testi.push_back({ dove, std::to_string(p), 0.8f, c });
        if (punteggio >= prossimaVita) {
            vite++; prossimaVita += std::max(1000, IntDi(Gen(), "vitaOgni", 100000));
            Suona("sc_vita");
            testi.push_back({ { 960, 620 }, "VITA EXTRA!", 1.6f, Hex(0x8aff6a) });
        }
    }

    void Esplosione(Vector2 p, Color c, float forza) {
        part.Esplosione(p, c, (int)(22 * forza), 480 * std::sqrt(forza), 6, 0.6f);
        part.Esplosione(p, WHITE, (int)(8 * forza), 260, 4, 0.3f);
        anelli.push_back({ p, 0, 0.4f, 60 * forza, c });
    }

    void ColpisciInsetto(Insetto& a, int danno) {
        a.vita -= danno; a.lampo = 0.12f;
        if (a.vita > 0) { Suona("sc_metallo", 0.5f); a.var = (a.var + 1) % 2; return; }
        a.vivo = false;
        regista.Bersaglio();
        Color c = ColSp(a.specie, a.var);
        Esplosione(a.p, c, a.specie == 0 ? 1.4f : 1.0f); Resti(a);
        bool inVolo = a.stato == 3;
        int p = PuntiSp(a.specie, inVolo);
        if (a.specie == 0 && inVolo) p *= 2;
        Punti(p, { a.p.x, a.p.y - 30 }, c);
        Suona("sc_esplodi", 0.7f, Vis(0.85f, 1.2f));
        if (a.aura) capsule.push_back({ a.p, caso.I(0, 3) });
    }

    void Resti(const Insetto& a) {
        Vector2 v = a.stato == 2 ? Vector2{ Vis(-60, 60), -120 } : Vector2{ std::cos(a.ang) * a.vel * 0.55f, std::sin(a.ang) * a.vel * 0.45f - 60 };
        resti.push_back({ a.p, v, a.stato == 2 ? 0 : (a.ang + TAU / 4) * RAD2DEG, Vis(-520, 520), 0, 0.9f, 0, a.specie, a.var });
        for (int i = 0; i < 2; i++) resti.push_back({ a.p, { v.x * 0.5f + Vis(-260, 260), v.y * 0.4f + Vis(-260, 40) }, Vis(0, 360), Vis(-300, 300), 0, Vis(1.0f, 1.7f), 1, a.specie, a.var });
        for (int i = 0; i < 4; i++) resti.push_back({ a.p, { v.x * 0.6f + Vis(-380, 380), v.y * 0.5f + Vis(-420, 60) }, Vis(0, 360), Vis(-900, 900), 0, Vis(0.6f, 1.2f), 2, a.specie, a.var });
    }
    void SparaNemico(Vector2 da, float vel, int tipo, float r, float deviazione = 0) {
        float avanti = tMorto > 0 ? 0 : velC * Vector2Distance(da, { px, Y_CACCIA }) / std::max(100.0f, vel) * std::min(0.6f, livello * 0.05f) * std::min(1.0f, Astuzia());      // mira dove stai andando
        float a = std::atan2(Y_CACCIA - da.y, std::max(60.0f, std::min(1860.0f, px + avanti)) - da.x) + deviazione;
        nemici.push_back({ da, { std::cos(a) * vel, std::sin(a) * vel }, tipo, r });
    }
    void Ventaglio(Vector2 da, int n, float centro, float ampiezza, float vel, int tipo, float r) {
        for (int i = 0; i < n; i++) {
            float a = centro + (n == 1 ? 0 : (i / (float)(n - 1) - 0.5f) * ampiezza);
            nemici.push_back({ da, { std::cos(a) * vel, std::sin(a) * vel }, tipo, r });
        }
    }
    float VelProiettile() const { return (430 + livello * 10) * (0.8f + 0.2f * regista.sfida) * std::max(0.5f, std::sqrt(NumDi(Liv(), "fuoco", 1))); }

    void Spara() {
        if (tRicarica > 0) return;
        int miei = 0;
        for (auto& c : colpi) miei += !c.missile;
        int colpiMax = std::max(1, IntDi(Gen(), "colpi", 2));
        int massimo = colpiMax * (doppio ? 2 : 1) + (arma == 1 ? 1 : 0);
        if (miei >= massimo) return;
        tRicarica = 0.12f;
        auto Uno = [&](float x) { Colpo c; c.p = { x, Y_CACCIA - 70 }; c.laser = arma == 1; colpi.push_back(c); };
        if (doppio) { Uno(px - 34); Uno(px + 34); } else Uno(px);
        if (arma == 2 && tMissile <= 0) {
            int missili = 0;
            for (auto& c : colpi) missili += c.missile;
            if (missili < 4) {
                for (int s = -1; s <= 1; s += 2) { Colpo m; m.p = { px + s * 40.0f, Y_CACCIA - 30 }; m.missile = true; m.vx = s * 300.0f; colpi.push_back(m); }
                Suona("sc_missile", 0.5f);
                tMissile = 0.7f;
            }
        }
        regista.Sparo();
        Suona(arma == 1 ? "sc_laser" : "sc_sparo", 0.5f, Vis(0.97f, 1.04f));
    }

    void Colpito() {
        if (tMorto > 0 || tInv > 0) return;
        if (scudo) { scudo = false; tInv = 1.2f; Suona("sc_scudo"); Esplosione({ px, Y_CACCIA }, Hex(0x7aff7a), 1.2f); return; }
        if (doppio) { doppio = false; tInv = 1.5f; Suona("sc_esplodi"); Esplosione({ px + 34, Y_CACCIA }, Hex(0xffffff), 1.5f); testi.push_back({ { px, Y_CACCIA - 100 }, "DOPPIO PERSO", 1.2f, Hex(0xffd23c) }); return; }
        vite--;
        regista.VitaPersa();
        tMorto = 2.4f; tScosse = 0.7f;
        arma = 0; tArma = 0;
        Esplosione({ px, Y_CACCIA }, Hex(0xffffff), 2.5f);
        part.Esplosione({ px, Y_CACCIA }, Hex(0xff4a8a), 50, 700, 7, 1.1f);
        part.Esplosione({ px, Y_CACCIA }, Hex(0x4ad0ff), 40, 600, 6, 1.0f);
        Suona("sc_morte");
        nemici.clear();
        // chi era in picchiata torna al suo posto
        for (auto& a : ins) if (a.vivo && a.stato == 3) { a.stato = 4; a.p.y = std::min(a.p.y, 1100.0f); }
    }

    // ----------------------- insetti -----------------------
    void AggiornaInsetti(float dt) {
        // ingresso dei gruppi
        tGruppo -= dt;
        if (gruppiEntrati < (int)gruppi.size() && tGruppo <= 0 && (!LivelloBoss() || boss.ingresso <= 0.5f)) {
            const auto& g = gruppi[gruppiEntrati];
            int modello = modelli[gruppiEntrati];
            bool due = modello == 0 || modello == 4 || g.size() > 6;
            for (size_t i = 0; i < g.size(); i++) {
                Insetto& a = ins[g[i]];
                bool sp = due ? (i % 2 == 1) : (gruppiEntrati % 2 == 1);
                a.per = PercorsoIngresso(modello, sp, Posto(a));
                a.s = 0; a.stato = 0; a.ritardo = (due ? i / 2 : i) * 0.14f;
                a.vel = 620 + livello * 8;
                a.p = a.per.A(0);
                a.colpiDaSparare = livello >= 2 && caso.P(0.12f + livello * 0.01f) ? 1 : 0;
                a.tFuoco = caso.F(0.4f, 1.5f);
            }
            gruppiEntrati++;
            tGruppo = 2.6f;
        }
        bool tuttiEntrati = gruppiEntrati >= (int)gruppi.size();
        bool fermi = true;
        for (auto& a : ins) if (a.vivo && a.stato < 2) fermi = false;
        if (tuttiEntrati && fermi) { tFormazione += dt; respiro += dt * 1.6f; }

        for (auto& a : ins) {
            if (!a.vivo) continue;
            a.lampo -= dt;
            if (a.stato == 0 || a.stato == 3) {
                if (a.ritardo > 0) { a.ritardo -= dt; if (a.stato == 0) { a.p = { -999, -999 }; continue; } }
                a.s += a.vel * dt;
                float ang;
                a.p = a.per.A(a.s, &ang);
                a.ang = ang;
                if (a.stato == 3) {      // non segue la rotta a occhi chiusi: corregge la mira su dove sara' il caccia e scarta i colpi
                    float as = Astuzia(); a.tScarta -= dt; a.p.x += a.scarto;
                    if (as > 0 && tMorto <= 0 && a.s > 190 && a.p.y < 640) {
                        const float agile[4] = { 80, 130, 175, 150 }; float mira = px + velC * 0.35f + a.lato * 105, l = agile[a.specie] * as * dt;
                        a.scarto += std::max(-l, std::min(l, mira - a.p.x));
                    }
                    if (as > 0 && a.specie != 0 && a.tScarta <= 0 && a.p.y > 160 && a.p.y < 760) for (auto& c : colpi) if (!c.missile && std::fabs(c.p.x - a.p.x) < 46 && c.p.y > a.p.y + 40 && c.p.y < a.p.y + 360) {
                        a.tScarta = 1.2f; if (caso.P(std::min(0.8f, (0.22f + livello * 0.025f) * as))) a.scatto = (c.p.x > a.p.x ? -1 : 1) * (a.specie == 3 ? 560.0f : 430.0f); break;
                    }
                    a.scarto += a.scatto * dt; a.scatto *= std::pow(0.02f, dt); a.ang -= a.scatto * 0.0011f;
                    a.p.x = std::max(40.0f, std::min(1880.0f, a.p.x));
                }
                // spari durante il volo
                if (a.colpiDaSparare > 0 && a.p.y > 200 && a.p.y < 720 && a.p.x > 0 && a.p.x < 1920) {
                    a.tFuoco -= dt;
                    if (a.tFuoco <= 0 && tMorto <= 0) { SparaNemico({ a.p.x, a.p.y + 20 }, VelProiettile(), 0, 9, caso.F(-0.08f, 0.08f)); a.colpiDaSparare--; a.tFuoco = 0.35f; }
                }
                if (a.s >= a.per.Lunghezza()) {
                    if (a.stato == 0) a.stato = 1;
                    else { a.stato = 4; a.p = { Posto(a).x, -60 }; }
                }
            } else if (a.stato == 1 || a.stato == 4) {
                Vector2 t = Posto(a);
                Vector2 d = Vector2Subtract(t, a.p);
                float l = Vector2Length(d), v = (a.stato == 1 ? 700.0f : 520.0f) * dt;
                if (l <= v) { a.p = t; a.stato = 2; }
                else { a.p = Vector2Add(a.p, Vector2Scale(d, v / l)); float na = std::atan2(d.y, d.x); a.ang += (na - a.ang) * std::min(1.0f, dt * 10); }
            } else {
                a.p = Posto(a);
                float target = -TAU / 4;
                float da = std::remainder(target - a.ang, TAU);
                a.ang += da * std::min(1.0f, dt * 6);
                // dal livello 8 anche la formazione spara ogni tanto
                if (livello >= 8 && tMorto <= 0 && caso.P(0.004f * regista.sfida * dt * 60 / 10)) SparaNemico({ a.p.x, a.p.y + 20 }, VelProiettile() * 0.8f, 0, 8);
            }
            // contatto con il caccia
            if (tMorto <= 0 && tInv <= 0 && (a.stato == 3 || a.stato == 0) && a.p.y > Y_CACCIA - 60 && a.p.y < Y_CACCIA + 50) {
                bool tocca = std::fabs(a.p.x - px) < 58 || (doppio && std::fabs(a.p.x - (px + 34)) < 58);
                if (tocca) { ColpisciInsetto(a, 9); Colpito(); }
            }
        }

        // le picchiate
        if (tuttiEntrati && tMorto <= 0) {
            tPicchiata -= dt;
            int inVolo = 0;
            for (auto& a : ins) inVolo += a.vivo && (a.stato == 3 || a.stato == 4);
            int maxVolo = 2 + livello / 3 + (regista.sfida > 1.2f ? 1 : 0);
            if (tPicchiata <= 0 && inVolo < maxVolo) {
                std::vector<int> pronti;
                for (size_t i = 0; i < ins.size(); i++) if (ins[i].vivo && ins[i].stato == 2) pronti.push_back((int)i);
                if (!pronti.empty()) {
                    int scelto = pronti[caso.I(0, (int)pronti.size() - 1)];
                    LanciaPicchiata(scelto);
                    // la tenaglia: un compagno dall'altra parte parte insieme e i due prendono il caccia in mezzo
                    if (livello >= 3 && ins[scelto].specie != 0 && inVolo + 1 < maxVolo && caso.P(0.35f * Astuzia())) {
                        int altro = -1; float lontano = 260;
                        for (int i : pronti) if (i != scelto && ins[i].specie != 0) { float d = std::fabs(ins[i].p.x - ins[scelto].p.x); if (d > lontano) { lontano = d; altro = i; } }
                        if (altro >= 0) { LanciaPicchiata(altro); ins[scelto].lato = ins[scelto].p.x < ins[altro].p.x ? -1.0f : 1.0f; ins[altro].lato = -ins[scelto].lato; }
                    }
                    // lo scarabeo porta con se' due farfalle di scorta
                    if (ins[scelto].specie == 0) {
                        int scorte = 0;
                        for (int i : pronti) if (scorte < 2 && i != scelto && ins[i].specie == 1 && std::abs(ins[i].col - ins[scelto].col) <= 2) {
                            Insetto& e = ins[i]; e.per = ins[scelto].per; e.s = -(++scorte) * 50.0f;
                            for (auto& q : e.per.p) q.x += (scorte == 1 ? -60 : 60);
                            e.stato = 3; e.vel = ins[scelto].vel; e.colpiDaSparare = 1; e.tFuoco = caso.F(0.5f, 1.2f); e.ritardo = 0;
                        }
                    }
                }
                int vivi = Vivi();
                float base = std::max(0.5f, 2.8f - livello * 0.12f) / regista.sfida / std::max(0.2f, NumDi(Liv(), "picchiate", 1));
                if (vivi < 10) base *= 0.6f;   // gli ultimi rimasti diventano nervosi
                tPicchiata = base * caso.F(0.7f, 1.3f);
            }
        }
    }
    void LanciaPicchiata(int i) {
        Insetto& a = ins[i];
        a.per = PercorsoPicchiata(a);
        a.s = 0; a.stato = 3; a.ritardo = 0; a.scarto = a.scatto = a.lato = 0; a.tScarta = 0.4f;
        a.vel = (520 + livello * 14) * (0.85f + 0.15f * regista.sfida) * NumDi(SpecieJ(a.specie), "velocita", a.specie == 3 ? 1.25f : 1.0f) * NumDi(Liv(), "velocita", 1);
        a.colpiDaSparare = std::max(0, std::min(5, (int)std::lround((1 + livello / 5 + (regista.sfida > 1.1f ? 1 : 0)) * NumDi(Liv(), "fuoco", 1))));
        a.tFuoco = caso.F(0.3f, 0.9f);
        Suona("sc_tuffo", 0.35f, Vis(0.9f, 1.15f));
    }

    // ----------------------- boss -----------------------
    void AggiornaBoss(float dt) {
        Boss& b = boss;
        if (!b.vivo) return;
        b.t += dt;
        for (auto& q : b.parti) q.lampo -= dt;
        if (b.tMorte > 0) {
            b.tMorte -= dt;
            if (Vis() < dt * 14) { Vector2 q = { b.p.x + Vis(-220, 220), b.p.y + Vis(-160, 160) }; Esplosione(q, Vis() < 0.5f ? Hex(0xffd23c) : Hex(0xff5a8a), Vis(1, 2.2f)); Suona("sc_esplodi", 0.6f, Vis(0.6f, 1)); }
            if (b.tMorte <= 0) {
                b.vivo = false;
                for (int k = 0; k < 6; k++) Esplosione({ b.p.x + Vis(-150, 150), b.p.y + Vis(-120, 120) }, WHITE, 3);
                tScosse = 1.0f;
            }
            return;
        }
        if (b.ingresso > 0) {   // entra dall'alto
            b.ingresso = std::max(0.0f, b.ingresso - dt * 0.45f);
            b.p = { 960, 300 - b.ingresso * 620 };
            return;
        }
        float rabbia = 1 + (1 - b.Hp() / b.HpMax()) * 0.8f;   // piu' e' ferito, piu' e' veloce
        float s = regista.sfida * rabbia * std::max(0.2f, NumDi(BossJ(b.indice), "aggressivita", 1));
        b.tAtt -= dt * s;
        Vector2 bocca = { b.p.x, b.p.y + 120 };
        switch (b.tipo) {
            case 0: {   // Regina Vespa: ventagli di cristalli, vespe evocate, carica col pungiglione
                if (b.carica == 0) { b.p.x = 960 + std::sin(b.t * 0.5f) * 520; b.p.y = 300 + std::sin(b.t * 0.9f) * 40; }
                if (b.carica == 1) { b.tCarica -= dt; if (b.tCarica <= 0) { b.carica = 2; Suona("sc_tuffo", 0.7f, 0.7f); } }
                else if (b.carica == 2) { b.p.x += (b.caricaX - b.p.x) * std::min(1.0f, dt * 4); b.p.y += 900 * dt; if (b.p.y > 760) b.carica = 3; }
                else if (b.carica == 3) { b.p.y -= 500 * dt; if (b.p.y <= 300) { b.p.y = 300; b.carica = 0; b.t = std::asin(std::max(-1.0f, std::min(1.0f, (b.p.x - 960) / 520))) / 0.5f; } }
                if (b.carica >= 2 && tMorto <= 0 && tInv <= 0 && std::fabs(b.p.x - px) < 110 && b.p.y + 200 > Y_CACCIA - 40) Colpito();
                if (b.tAtt <= 0 && b.carica == 0) {
                    b.att = (b.att + 1) % 3;
                    if (b.att == 0) Ventaglio({ b.p.x, b.p.y + 150 }, rabbia > 1.4f ? 13 : 9, std::atan2(Y_CACCIA - b.p.y, px - b.p.x), 1.3f, VelProiettile(), 1, 11);
                    else if (b.att == 1) { EvocaInsetti(2, 3); Ventaglio({ b.p.x, b.p.y + 150 }, 5, TAU / 4, 0.8f, VelProiettile() * 0.8f, 1, 11); }
                    else { b.carica = 1; b.tCarica = 0.9f; b.caricaX = px; }
                    b.tAtt = 2.2f;
                }
                break;
            }
            case 1: {   // Idra Meccanica: tre teste, poi il nucleo
                b.p.x = 960 + std::sin(b.t * 0.35f) * 180; b.p.y = 200;
                int teste = 0;
                for (int i = 1; i <= 3; i++) {
                    Parte& q = b.parti[i];
                    q.off = { (i - 2) * 260 + std::sin(b.t * 0.9f + i * 2) * 70, 200 + std::sin(b.t * 1.3f + i) * 50 + (i == 2 ? 30 : 0) };
                    if (q.hp > 0) teste++;
                }
                b.parti[0].vulnerabile = teste == 0;
                if (b.tAtt <= 0) {
                    b.att++;
                    if (teste > 0) {
                        for (int i = 1; i <= 3; i++) {
                            Parte& q = b.parti[i];
                            if (q.hp <= 0 || (b.att + i) % (teste == 1 ? 1 : 2)) continue;
                            Vector2 t = Vector2Add(b.p, q.off);
                            for (int k = -1; k <= 1; k++) SparaNemico({ t.x, t.y + 50 }, VelProiettile() * 1.05f, 0, 9, k * 0.12f);
                        }
                        b.tAtt = 1.3f;
                    } else {
                        int n = 18;
                        for (int k = 0; k < n; k++) { float a = k * TAU / n + b.att * 0.17f; nemici.push_back({ bocca, { std::cos(a) * VelProiettile() * 0.75f, std::sin(a) * VelProiettile() * 0.75f }, 2, 14 }); }
                        SparaNemico(bocca, VelProiettile() * 1.2f, 0, 9);
                        b.tAtt = 1.6f;
                    }
                    Suona("sc_metallo", 0.4f, 0.6f);
                }
                break;
            }
            case 2: {   // Occhio della Nebulosa: si apre e si chiude, spirali e raggio
                b.p.x = 960 + std::sin(b.t * 0.4f) * 320; b.p.y = 320 + std::sin(b.t * 0.7f) * 30;
                b.tCiclo += dt;
                float aperto = std::fmod(b.tCiclo, 7.5f) < 5.0f ? 1.0f : 0.0f;
                b.aperto += (aperto - b.aperto) * std::min(1.0f, dt * 6);
                b.parti[0].vulnerabile = b.aperto > 0.6f;
                if (b.raggio == 1) { b.tRaggio -= dt; if (b.tRaggio <= 0) { b.raggio = 2; b.tRaggio = 0.9f; Suona("sc_laser", 1, 0.5f); tScosse = 0.4f; } }
                else if (b.raggio == 2) {
                    b.tRaggio -= dt;
                    if (tMorto <= 0 && std::fabs(px - b.raggioX) < 56) Colpito();
                    if (b.tRaggio <= 0) b.raggio = 0;
                }
                if (b.tSpirale > 0) {
                    b.tSpirale -= dt;
                    b.angSpirale += dt * 5.5f;
                    static float acc = 0; acc += dt;
                    if (acc > 0.06f / std::min(1.5f, s)) { acc = 0; for (int k = 0; k < 2; k++) { float a = b.angSpirale + k * TAU / 2; nemici.push_back({ b.p, { std::cos(a) * 330, std::sin(a) * 330 }, 3, 9 }); } }
                }
                if (b.tAtt <= 0 && b.aperto > 0.8f) {
                    b.att = (b.att + 1) % 3;
                    if (b.att == 0) b.tSpirale = 2.0f;
                    else if (b.att == 1) { b.raggio = 1; b.tRaggio = 1.1f; b.raggioX = px; }
                    else for (int k = 0; k < 22; k++) { float a = k * TAU / 22; nemici.push_back({ b.p, { std::cos(a) * VelProiettile() * 0.7f, std::sin(a) * VelProiettile() * 0.7f }, 2, 14 }); }
                    b.tAtt = 2.6f;
                }
                break;
            }
            case 3: {   // Corazzata Scarabeo: il guscio si apre e scopre il nucleo
                b.p.x = 960 + std::sin(b.t * 0.3f) * 380; b.p.y = 250;
                b.tCiclo += dt * (b.parti[1].hp <= 0 && b.parti[2].hp <= 0 ? 1.6f : 1.0f);
                float fase = std::fmod(b.tCiclo, 8.0f);
                float aperto = fase > 4.5f && fase < 7.6f ? 1.0f : 0.0f;
                b.aperto += (aperto - b.aperto) * std::min(1.0f, dt * 4);
                b.parti[0].vulnerabile = b.aperto > 0.7f;
                if (b.tAtt <= 0) {
                    b.att++;
                    for (int i = 1; i <= 2; i++) {
                        Parte& q = b.parti[i];
                        if (q.hp <= 0 || (b.att % 2) != i - 1) continue;
                        Vector2 t = Vector2Add(b.p, q.off);
                        SparaNemico({ t.x, t.y + 50 }, VelProiettile() * 0.85f, 2, 15);
                        SparaNemico({ t.x, t.y + 50 }, VelProiettile() * 0.85f, 2, 15, 0.25f);
                        SparaNemico({ t.x, t.y + 50 }, VelProiettile() * 0.85f, 2, 15, -0.25f);
                    }
                    if (b.aperto > 0.7f) Ventaglio(bocca, 11, TAU / 4, 1.6f, VelProiettile() * 0.9f, 0, 9);
                    b.tAtt = 0.9f;
                    Suona("sc_metallo", 0.5f, 0.5f);
                }
                break;
            }
            default: {   // Imperatrice: ali che spargono polvere, poi furia
                b.p.x = 960 + std::sin(b.t * 0.55f) * 420; b.p.y = 290 + std::sin(b.t * 1.1f) * 50;
                bool ali = b.parti[1].hp > 0 || b.parti[2].hp > 0;
                b.parti[0].vulnerabile = !ali;
                b.tEvoca -= dt;
                if (b.tEvoca <= 0) { EvocaInsetti(1, ali ? 3 : 4); b.tEvoca = ali ? 7 : 5; }
                if (!ali) {
                    b.angSpirale += dt * 3.2f;
                    static float acc = 0; acc += dt;
                    if (acc > 0.11f) { acc = 0; for (int k = 0; k < 3; k++) { float a = b.angSpirale + k * TAU / 3; nemici.push_back({ b.p, { std::cos(a) * 300, std::sin(a) * 300 }, 3, 9 }); } }
                }
                if (b.tAtt <= 0) {
                    b.att++;
                    if (ali) {
                        for (int i = 1; i <= 2; i++) {
                            if (b.parti[i].hp <= 0 || (b.att % 2) != i - 1) continue;
                            Vector2 t = Vector2Add(b.p, b.parti[i].off);
                            Ventaglio(t, 6, std::atan2(Y_CACCIA - t.y, px - t.x), 0.9f, VelProiettile() * 0.85f, 3, 10);
                        }
                        b.tAtt = 1.1f;
                    } else {
                        for (int k = -2; k <= 2; k++) SparaNemico(bocca, VelProiettile() * 1.15f, 1, 11, k * 0.1f);
                        b.tAtt = 1.4f;
                    }
                }
                break;
            }
        }
    }
    void EvocaInsetti(int specie, int quanti) {
        int vivi = Vivi();
        if (vivi > 14) return;
        for (int i = 0; i < quanti; i++) {
            Insetto a;
            a.specie = specie; a.var = (Settore() + i) % 2; a.vita = 1; a.riga = 4; a.col = caso.I(0, 9);
            a.aura = caso.P(0.2f);
            a.p = { boss.p.x + (i - 1) * 80.0f, boss.p.y + 60 };
            a.vivo = true;
            ins.push_back(a);
            LanciaPicchiata((int)ins.size() - 1);
            ins.back().s = -i * 60.0f;
        }
    }
    void ColpisciBoss(Parte& q, Vector2 dove, float danno) {
        if (!q.vulnerabile) { part.Esplosione(dove, Hex(0xa0c0ff), 5, 200, 3, 0.2f); Suona("sc_metallo", 0.3f, 1.4f); return; }
        q.hp -= danno; q.lampo = 0.08f;
        regista.Bersaglio();
        part.Esplosione(dove, Hex(0xffd23c), 6, 260, 4, 0.3f);
        Suona("sc_colpito", 0.4f, Vis(0.9f, 1.1f));
        if (q.hp <= 0) {
            Esplosione(Vector2Add(boss.p, q.off), Hex(0xff8a3a), 2.5f);
            Suona("sc_boom", 0.7f, 1.3f);
            Punti(1000, Vector2Add(boss.p, q.off), Hex(0xffd23c));
            tScosse = 0.4f;
        }
        if (boss.Hp() <= 0 && boss.tMorte <= 0) {
            boss.tMorte = 2.2f;
            Suona("sc_boom", 1);
            Punti(IntDi(BossJ(boss.indice), "punti", 10000 + boss.tipo * 5000), { boss.p.x, boss.p.y - 80 }, Hex(0xffe14a));
            nemici.clear();
            for (auto& a : ins) if (a.vivo) { a.vivo = false; Esplosione(a.p, ColSp(a.specie, a.var), 1); Punti(PuntiSp(a.specie, false), a.p, WHITE); }
        }
    }
    // Il punto della parte del boss colpito da p (o null).
    Parte* PartePresa(Vector2 p, float raggio) {
        if (!boss.vivo || boss.tMorte > 0 || boss.ingresso > 0) return nullptr;
        for (size_t i = boss.parti.size(); i-- > 0;) {
            Parte& q = boss.parti[i];
            if (q.hp <= 0) continue;
            if (Vector2Distance(p, Vector2Add(boss.p, q.off)) < q.r + raggio) return &q;
        }
        return nullptr;
    }

    // ----------------------- ciclo -----------------------
    void Aggiorna(float dt, const Pad& pad) override {
        tempo += dt; tLivello += dt;
        part.Aggiorna(dt);
        for (auto& t : testi) { t.vita -= dt; t.p.y -= 50 * dt; }
        testi.erase(std::remove_if(testi.begin(), testi.end(), [](const Testo& t) { return t.vita <= 0; }), testi.end());
        for (auto& a : anelli) a.t += dt;
        anelli.erase(std::remove_if(anelli.begin(), anelli.end(), [](const Anello& a) { return a.t >= a.durata; }), anelli.end());
        tScritta -= dt; tScosse -= dt; tMissile -= dt;
        if (finito) return;

        // --- caccia ---
        if (tMorto > 0) {
            tMorto -= dt;
            if (tMorto <= 0) {
                if (vite <= 0) { finito = true; ScriviRecord(); scritta = "FINE PARTITA"; sotto = "Punteggio " + std::to_string(punteggio); colScritta = Hex(0xff6a8a); tScritta = 99; return; }
                tInv = 2.2f; px = 960;
            }
        } else {
            float vmax = NumDi(Gen(), "velocitaCaccia", 820);
            float vx = pad.x * vmax;
            if (pad.clic && pad.mouse.y > 0) vx = std::max(-vmax, std::min(vmax, (pad.mouse.x - px) * 8));
            px = std::max(80.0f, std::min(1840.0f - (doppio ? 34 : 0), px + vx * dt));
            tRicarica -= dt; tInv -= dt;
            if (pad.fuoco) Spara();
            regista.Osserva(dt, px / 1920, 0.5f, pad.fuoco);
            if (tArma > 0) { tArma -= dt; if (tArma <= 0) arma = 0; }
        }

        velC += (std::max(-900.0f, std::min(900.0f, (px - pxPrima) / std::max(0.001f, dt))) - velC) * std::min(1.0f, dt * 7); pxPrima = px;
        AggiornaInsetti(dt);
        AggiornaBoss(dt);
        // corpi, ali e schegge: continuano con lo slancio che avevano, girano e cadono bruciando
        for (auto& r : resti) {
            r.t += dt; r.v.y += (r.tipo == 1 ? 60.0f : 420.0f) * dt; float fr = std::pow(r.tipo == 1 ? 0.16f : 0.6f, dt); r.v.x *= fr; if (r.tipo == 1) { r.v.y *= fr; r.p.x += std::sin(r.t * 6 + r.w) * 50 * dt; }
            r.p.x += r.v.x * dt; r.p.y += r.v.y * dt; r.a += r.w * dt;
            if (r.tipo == 0 && Vis() < dt * 34) { Particella q; q.p = r.p; q.v = { r.v.x * 0.2f + Vis(-30, 30), Vis(-60, 20) }; q.vita = q.durata = Vis(0.3f, 0.7f); q.r = Vis(4, 10); q.c = Vis() < 0.5f ? Hex(0xff9a3a) : Hex(0x8a5a4a); part.Aggiungi(q); }
        }
        resti.erase(std::remove_if(resti.begin(), resti.end(), [](const Resto& r) { return r.t >= r.durata || r.p.y > 1150; }), resti.end());

        // --- colpi del giocatore ---
        for (auto& c : colpi) {
            c.t += dt;
            if (c.missile) {
                // il missile cerca il bersaglio piu' vicino
                Vector2 bers = { c.p.x, -100 };
                float best = 1e9f;
                for (auto& a : ins) if (a.vivo && a.p.y > 0 && a.p.y < c.p.y) { float d = Vector2Distance(a.p, c.p); if (d < best) { best = d; bers = a.p; } }
                if (boss.vivo && boss.ingresso <= 0) for (auto& q : boss.parti) if (q.hp > 0 && q.vulnerabile) { Vector2 bp = Vector2Add(boss.p, q.off); float d = Vector2Distance(bp, c.p); if (d < best) { best = d; bers = bp; } }
                float vy = -900;
                c.vx += (bers.x - c.p.x) * dt * 9; c.vx *= std::pow(0.2f, dt);
                c.p.x += c.vx * dt; c.p.y += vy * dt;
                if (Vis() < 0.6f) { Particella q; q.p = { c.p.x, c.p.y + 14 }; q.v = { Vis(-30, 30), Vis(60, 140) }; q.vita = q.durata = 0.35f; q.r = 4; q.c = Hex(0xffb04a); part.Aggiungi(q); }
            } else c.p.y -= (c.laser ? 2100 : 1700) * dt;
        }
        for (auto& c : colpi) {
            bool via = c.p.y < 60;
            for (auto& a : ins) {
                if (via || !a.vivo || a.p.y < 0) continue;
                if (std::fabs(a.p.x - c.p.x) < 34 && std::fabs(a.p.y - c.p.y) < 34) {
                    ColpisciInsetto(a, c.missile ? 2 : 1);
                    if (!c.laser) via = true;
                }
            }
            if (!via) if (Parte* q = PartePresa(c.p, 6)) { ColpisciBoss(*q, c.p, c.missile ? 2.0f : c.laser ? 1.5f : 1.0f); via = true; }
            if (!via && boss.vivo && boss.tipo == 2 && boss.ingresso <= 0) {   // le sfere che girano intorno all'Occhio fermano i colpi
                for (int k = 0; k < 6 && !via; k++) {
                    float a = boss.t * 0.9f + k * TAU / 6;
                    Vector2 o = { boss.p.x + std::cos(a) * 240, boss.p.y + std::sin(a) * 170 };
                    if (Vector2Distance(o, c.p) < 30) { via = true; part.Esplosione(c.p, Hex(0xff9ae0), 5, 200, 3, 0.2f); }
                }
            }
            if (via) c.p.y = -9999;
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.p.y < 0 || c.t > 3; }), colpi.end());

        // --- proiettili nemici ---
        for (auto& n : nemici) {
            n.p.x += n.v.x * dt; n.p.y += n.v.y * dt;
            if (tMorto <= 0 && tInv <= 0) {
                bool tocca = (std::fabs(n.p.x - px) < 22 + n.r && std::fabs(n.p.y - Y_CACCIA) < 30 + n.r) ||
                             (doppio && std::fabs(n.p.x - px - 34) < 22 + n.r && std::fabs(n.p.y - Y_CACCIA) < 30 + n.r);
                if (tocca) { n.p.y = 9999; Colpito(); }
            }
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Proiettile& n) { return n.p.y > 1120 || n.p.y < -60 || n.p.x < -60 || n.p.x > 1980; }), nemici.end());

        // --- capsule ---
        for (auto& k : capsule) {
            k.p.y += 200 * dt;
            if (tMorto <= 0 && std::fabs(k.p.x - px) < 80 && std::fabs(k.p.y - Y_CACCIA) < 60) {
                k.p.y = 9999;
                Suona("sc_capsula");
                const char* nomi[4] = { "LASER", "MISSILI", "SCUDO", "DOPPIO CACCIA" };
                testi.push_back({ { px, Y_CACCIA - 120 }, nomi[k.tipo], 1.4f, WHITE });
                if (k.tipo == 0) { arma = 1; tArma = NumDi(cfg["armi"], "laser", 15); }
                else if (k.tipo == 1) { arma = 2; tArma = NumDi(cfg["armi"], "missili", 15); }
                else if (k.tipo == 2) scudo = true;
                else { doppio = true; px = std::min(px, 1806.0f); }
            }
        }
        capsule.erase(std::remove_if(capsule.begin(), capsule.end(), [](const Capsula& k) { return k.p.y > 1100; }), capsule.end());

        // --- fine del livello ---
        bool pulito = Vivi() == 0 && gruppiEntrati >= (int)gruppi.size() && (!LivelloBoss() || !boss.vivo);
        if (pulito && tFine < 0) {
            tFine = 3.0f;
            regista.TappaFinita(tLivello, LivelloBoss() ? 70.0f : 50.0f);
            float sparati = regista.colpiSparati - colpiLivello, presi = regista.colpiAndatiASegno - aSegnoLivello;
            int prec = sparati > 0 ? (int)std::round(100 * std::min(1.0f, presi / sparati)) : 100;
            int bonus = 2000 + livello * 200 + prec * 30;
            Punti(bonus, { 960, 560 }, Hex(0xffe14a));
            scritta = LivelloBoss() ? "BOSS SCONFITTO!" : "LIVELLO SUPERATO!"; colScritta = Hex(0xffe14a);
            sotto = "Precisione " + std::to_string(prec) + "%   -   Bonus " + std::to_string(bonus) + "   -   Stemma conquistato";
            tScritta = 3.0f;
            Suona("sc_stemma");
        }
        if (tFine > 0) {
            tFine -= dt;
            if (tFine <= 0) {
                if (livello >= NLiv()) { finito = vinto = true; ScriviRecord(); scritta = TestoDi(Gen(), "fine", "LO SCIAME E' SCONFITTO!"); sotto = "Hai superato tutti i " + std::to_string(NLiv()) + " livelli"; colScritta = Hex(0x8affd0); tScritta = 99; Suona("sc_vita"); return; }
                livello++;
                IniziaLivello();
            }
        }
        if (punteggio > record) record = punteggio;
    }

    Pad Automatico() override {
        Pad p;
        float bers = px, best = 1e9f;
        for (auto& a : ins) {
            if (!a.vivo || a.p.y < 0) continue;
            float tempoVolo = (Y_CACCIA - a.p.y) / 1700;
            float x = a.p.x + (a.stato == 3 ? std::cos(a.ang) * a.vel * tempoVolo : 0);
            float d = std::fabs(x - px) * (a.stato == 3 ? 0.6f : 1.0f) - a.p.y * 0.2f;
            if (d < best) { best = d; bers = x; }
        }
        if (boss.vivo && boss.ingresso <= 0 && Vivi() < 4)
            for (auto& q : boss.parti) if (q.hp > 0 && q.vulnerabile) { bers = boss.p.x + q.off.x; break; }
        for (auto& k : capsule) if (k.p.y > 650) bers = k.p.x;
        // schiva proiettili e insetti in picchiata vicini
        float pericolo = 0;
        for (auto& n : nemici) if (n.p.y > 700 && n.p.y < Y_CACCIA + 20 && std::fabs(n.p.x + n.v.x * 0.25f - px) < 70) pericolo += n.p.x < px ? 1 : -1;
        for (auto& a : ins) if (a.vivo && a.stato == 3 && a.p.y > 720 && std::fabs(a.p.x - px) < 110) pericolo += a.p.x < px ? 1 : -1;
        if (boss.raggio >= 1 && std::fabs(boss.raggioX - px) < 140) pericolo += boss.raggioX < px ? 1 : -1;
        if (pericolo != 0) bers = px + (pericolo > 0 ? 260 : -260);
        float d = bers - px;
        p.x = std::fabs(d) < 10 ? 0 : std::max(-1.0f, std::min(1.0f, d / 60));
        p.fuoco = std::fabs(d) < 50 || boss.vivo;
        return p;
    }

    // ======================= DISEGNO =======================
    void DisegnaCaccia(float x, float y, float alfa) {
        for (int s = -1; s <= 1; s += 2) sala::Scarico(x + s * 13.0f, y + 40, 90 - velC * 0.012f, 74 + 14 * std::sin(tempo * 37 + s), 13, tempo + s, ConAlfa(s > 0 ? Hex(0x6ac8ff) : Hex(0x8ad8ff), alfa));
        Bagliore(x, y, 110, ConAlfa(Hex(0x78b4ff), 0.22f * alfa));
        if (!DisegnaGrafica(cfg["generale"], { x, y + 4 }, 120, "fermo", tempo, false, ConAlfa(WHITE, alfa))) { float in = std::max(-16.0f, std::min(16.0f, velC * 0.018f)), l = 128; DrawTexturePro(cacciaTex, { 0, 0, (float)cacciaTex.width, (float)cacciaTex.height }, { x, y, l, l * (1 - std::fabs(in) * 0.012f) }, { l / 2, l / 2 }, -90 + in, ConAlfa(WHITE, alfa)); }
    }

    void DisegnaBoss(float ox, float oy) {
        Boss& b = boss;
        if (!b.vivo) return;
        Vector2 p = { b.p.x + ox, b.p.y + oy };
        bool lampo = false;
        for (auto& q : b.parti) if (q.lampo > 0) lampo = true;
        Color tinta = lampo ? Color{ 255, 220, 220, 255 } : WHITE;
        if (b.tMorte > 0) tinta = ConAlfa(Color{ 255, (unsigned char)(160 + 90 * std::sin(tempo * 40)), 160, 255 }, 1);
        // grafica propria scelta nello Studio
        if (DisegnaGrafica(BossJ(b.indice), p, 360, lampo ? "colpito|fermo" : "attacco|fermo", tempo, false, tinta)) return;
        switch (b.tipo) {
            case 0: {
                Bagliore(p.x, p.y, 420, ConAlfa(Hex(0xff3c78), 0.25f));
                gRegina.Disegna(p.x, p.y + 6, 178, 0, tempo * (b.carica ? 34 : 22), tinta, b.carica == 0 ? std::cos(b.t * 0.5f) * 7 : 0);
                if (b.carica == 1) { Bagliore(p.x, p.y + 262, 130, ConAlfa(Hex(0xffffff), 0.5f + 0.5f * std::sin(tempo * 40))); DrawRectangleGradientV((int)b.caricaX - 60, (int)p.y + 280, 120, 700, ConAlfa(Hex(0xff3c78), 0.22f), ConAlfa(Hex(0xff3c78), 0)); }
                break;
            }
            case 1: {
                Bagliore(p.x, p.y, 420, ConAlfa(Hex(0x50c8ff), 0.2f));
                auto Collo = [&](int i) {
                    Parte& q = b.parti[i]; Vector2 t = { p.x + q.off.x, p.y + q.off.y }, base = { p.x + (i - 2) * 150.0f, p.y + 70 }, prima = base;
                    for (int k = 0; k <= 11; k++) {
                        float f = k / 11.0f, l = 84 - f * 26; Vector2 m = { base.x + (t.x - base.x) * f + std::sin(f * 3.14f) * 34 * (i - 2) + std::sin(tempo * 2.2f + k * 0.6f + i) * 9 * std::sin(f * 3.14f), base.y + (t.y - base.y) * f - std::sin(f * 3.14f) * 44 };
                        float an = k ? std::atan2(m.y - prima.y, m.x - prima.x) * RAD2DEG - 90 : 0; prima = m;
                        DrawTexturePro(vertebra, { 0, 0, (float)vertebra.width, (float)vertebra.height }, { m.x, m.y, l, l }, { l / 2, l / 2 }, an, q.hp > 0 ? WHITE : Color{ 90, 84, 92, 255 });
                    }
                };
                for (int i = 1; i <= 3; i++) Collo(i);
                gIdra.Disegna(p.x, p.y + 10, 218, 0, 0, tinta, std::sin(b.t * 0.7f) * 2);
                for (int i = 1; i <= 3; i++) {
                    Parte& q = b.parti[i]; Vector2 t = { p.x + q.off.x, p.y + q.off.y };
                    if (q.hp > 0) { float bo = std::max(0.0f, std::sin(tempo * 2.1f + i * 2.1f)) * 2.99f; if (bo > 1.6f) Bagliore(t.x, t.y + 60, 90, ConAlfa(Hex(0xff8a3a), 0.45f)); gTesta.Disegna(t.x, t.y, 158, 0, bo, q.lampo > 0 ? Color{ 255, 190, 180, 255 } : WHITE, (px - t.x) * -0.012f + std::sin(tempo * 1.5f + i) * 5); }
                    else { gTesta.Disegna(t.x, t.y + 30, 140, 0, 2, Color{ 84, 78, 86, 255 }, 34.0f * (i == 2 ? 1 : i - 2)); if (Vis() < 0.25f) { Particella f; f.p = t; f.v = { Vis(-20, 20), Vis(-120, -60) }; f.vita = f.durata = 0.8f; f.r = 12; f.c = Color{ 80, 80, 80, 160 }; f.additiva = false; part.Aggiungi(f); } }
                }
                if (b.parti[0].vulnerabile) Bagliore(p.x, p.y + 6, 150 + 20 * std::sin(tempo * 8), ConAlfa(Hex(0x6af0ff), 0.55f));
                break;
            }
            case 2: {
                for (int k = 0; k < 6; k++) {
                    float a = b.t * 0.9f + k * TAU / 6;
                    Vector2 o = { p.x + std::cos(a) * 240, p.y + std::sin(a) * 170 };
                    Bagliore(o.x, o.y, 60, ConAlfa(Hex(0xff6ad8), 0.5f));
                    float gi = tempo * 90 + k * 60; DrawTexturePro(sferaTex, { 0, 0, (float)sferaTex.width, (float)sferaTex.height }, { o.x, o.y, 72, 72 }, { 36, 36 }, gi, WHITE);
                }
                int li = (int)std::lround(std::max(0.0f, std::min(1.0f, b.aperto)) * 3), te = (int)std::floor(tempo * 6) % 4;
                gOcchio.Disegna(p.x, p.y, 250, 0, (float)(li * 4 + te), tinta, std::sin(b.t * 0.6f) * 4);
                if (li > 0) {      // l'iride segue il caccia; con le palpebre a meta' resta nella fessura
                    Vector2 dir = Vector2Normalize({ px - p.x, Y_CACCIA - p.y }); float al = li == 3 ? 1 : li == 2 ? 0.62f : 0.26f, l = 128; float sy = iride.height * (1 - al) / 2;
                    Vector2 c = { p.x + dir.x * 46, p.y + dir.y * 34 * al }; DrawTexturePro(iride, { 0, sy, (float)iride.width, iride.height * al }, { c.x, c.y, l, l * al }, { l / 2, l * al / 2 }, 0, tinta); if (li == 3) DrawEllipse((int)(c.x - 20), (int)(c.y - 24), 11, 8, ConAlfa(WHITE, 0.85f));
                } else Bagliore(p.x, p.y, 220, ConAlfa(Hex(0x8a6aff), 0.3f));
                if (b.raggio == 1) {
                    float a = 0.3f + 0.3f * std::sin(tempo * 30);
                    DrawRectangle((int)b.raggioX - 3, (int)p.y, 6, 1080, ConAlfa(Hex(0xff5ad8), a));
                } else if (b.raggio == 2) {
                    DrawRectangleGradientH((int)b.raggioX - 60, (int)p.y, 60, 1080, ConAlfa(Hex(0xff3ab0), 0), ConAlfa(Hex(0xff6ad8), 0.8f));
                    DrawRectangleGradientH((int)b.raggioX, (int)p.y, 60, 1080, ConAlfa(Hex(0xff6ad8), 0.8f), ConAlfa(Hex(0xff3ab0), 0));
                    DrawRectangle((int)b.raggioX - 12, (int)p.y, 24, 1080, ConAlfa(WHITE, 0.9f));
                }
                break;
            }
            case 3: {
                Bagliore(p.x, p.y, 420, ConAlfa(Hex(0x8aff6a), 0.18f));
                gScarabeo.Disegna(p.x, p.y + 38, 232, 0, std::floor(std::max(0.0f, std::min(1.0f, b.aperto)) * 4 + 0.5f), tinta, std::sin(b.t * 0.8f) * 2.5f);
                if (b.parti[0].vulnerabile) Bagliore(p.x, p.y + 20, 150, ConAlfa(Hex(0xc0ff6a), 0.4f + 0.2f * std::sin(tempo * 10)));
                for (int i = 1; i <= 2; i++) {
                    Parte& q = b.parti[i];
                    Vector2 t = { p.x + q.off.x, p.y + q.off.y };
                    float rot = std::atan2(Y_CACCIA - t.y, px - t.x) * RAD2DEG - 90;
                    if (q.hp > 0) gCannone.Disegna(t.x, t.y, 86, 0, 0, q.lampo > 0 ? Color{ 255, 190, 180, 255 } : WHITE, rot);
                    else { gCannone.Disegna(t.x, t.y, 80, 0, 0, Color{ 70, 66, 62, 255 }, 40); if (Vis() < 0.3f) { Particella f; f.p = t; f.v = { Vis(-20, 20), Vis(-120, -60) }; f.vita = f.durata = 0.8f; f.r = 10; f.c = Color{ 80, 80, 80, 160 }; f.additiva = false; part.Aggiungi(f); } }
                }
                break;
            }
            default: {
                Bagliore(p.x, p.y, 420, ConAlfa(Hex(0xffb050), 0.22f));
                float batti = std::sin(tempo * 5) * 10;
                for (int i = 1; i <= 2; i++) {
                    Parte& q = b.parti[i];
                    bool sx = i == 1;
                    Rectangle src = { 0, 0, (float)alaImp.width * (sx ? 1 : -1), (float)alaImp.height };
                    Color c = q.hp > 0 ? (q.lampo > 0 ? Color{ 255, 210, 210, 255 } : WHITE) : Color{ 90, 60, 80, 120 };
                    float l = 1.15f * 2 * (q.hp > 0 ? 214 : 160), ap = 0.90f + 0.10f * std::sin(tempo * 5 + 1);      // la radice dell'ala sta vicino al bordo del quadro
                    DrawTexturePro(alaImp, { 0, 0, src.width > 0 ? (float)alaImp.width : -(float)alaImp.width, (float)alaImp.height }, { p.x + (sx ? -18.0f : 18.0f), p.y - 34, l * ap, l }, { sx ? l * ap * 0.935f : l * ap * 0.065f, l * 0.5f }, sx ? -batti : batti, c);
                }
                gImperatrice.Disegna(p.x, p.y + 12, 212, 0, tempo * 12, tinta);
                if (b.parti[0].vulnerabile) Bagliore(p.x, p.y, 160, ConAlfa(Hex(0xff6ad8), 0.35f + 0.15f * std::sin(tempo * 9)));
                break;
            }
        }
    }

    void Disegna() override {
        float ox = tScosse > 0 ? Vis(-9, 9) * tScosse : 0, oy = tScosse > 0 ? Vis(-9, 9) * tScosse : 0;
        int sett = Settore();
        if (!DisegnaSfondo(Elem(cfg["settori"], sett), tempo * 30))
        {
            const json& sj = SettoreJ(sett); Color al = ColoreDi(sj, "alto"), me = ColoreDi(sj, "medio"), ba = ColoreDi(sj, "basso"), lu = ColoreDi(sj, "luce"), ci = ColoreDi(sj, "chiaro");
            sala::Nebulosa(Mescola(al, BLACK, 0.40f), Mescola(ba, BLACK, 0.35f), Mescola(lu, me, 0.30f), 40 * std::sin(tempo * 0.05f), tempo, 0, -tempo * 16); sala::Stelle(0, -tempo * 26, tempo, 200, 0);
            // la luna del settore e il grande pianeta sotto al caccia
            const int tl[5] = { 2, 3, 3, 1, 4 }; float lx = sett % 2 ? 1560 : 330, ly = 250 + 10 * std::sin(tempo * 0.1f);
            sala::Pianeta(lx + ox * 0.4f, ly, 74 + sett * 14.0f, Mescola(ci, lu, 0.25f), tl[sett], 3 + sett, sett == 3 ? 2.0f : 0);
            sala::Pianeta(960 + ox * 0.6f, 2010 + oy, 1130, Mescola(Mescola(ci, lu, 0.55f), BLACK, 0.45f), sett == 4 ? 4 : 1, 11 + sett);
            // sassi (o cristalli) alla deriva su due piani
            for (int i = 0; i < 9; i++) {
                float lon = i < 5 ? 0.45f : 1, v = 26 + 46 * lon, h = sala::Hash01(i * 13 + sett * 101), y = std::fmod(h * 1500 + tempo * v, 1500.0f) - 200, x = std::fmod(sala::Hash01(i * 29 + sett * 57) * 2100 + tempo * (i % 2 ? 7 : -5) + 21000, 2100.0f) - 90, l = (40 + 90 * sala::Hash01(i * 7 + sett)) * (0.5f + 0.6f * lon);
                const Texture2D& tx = sett == 2 ? cristalloTex : meteoTex[i % 2]; Color c = Mescola(Mescola(WHITE, lu, 0.25f), ba, 0.62f - 0.22f * lon); DrawTexturePro(tx, { 0, 0, (float)tx.width, (float)tx.height }, { x + ox * lon, y, l, l }, { l / 2, l / 2 }, tempo * (6 + 10 * h) * (i % 2 ? 1 : -1), c);
            }
            DrawRectangleGradientV(0, 760, 1920, 320, ConAlfa(BLACK, 0), ConAlfa(BLACK, 0.35f));
        }

        DisegnaBoss(ox, oy);

        // insetti
        for (auto& a : ins) {
            if (!a.vivo || a.p.x < -200) continue;
            float rot = a.stato == 2 ? 0 : (a.ang + TAU / 4) * RAD2DEG;
            float x = a.p.x + ox, y = a.p.y + oy;
            if (a.aura) {
                float pul = 0.5f + 0.5f * std::sin(tempo * 6 + a.col);
                Bagliore(x, y, 70, ConAlfa(Hex(0xffdc50), 0.25f + 0.2f * pul));
                DrawRing({ x, y }, 38, 41, tempo * 120, tempo * 120 + 300, 24, ConAlfa(Hex(0xffe678), 0.7f));
            } else if (a.stato == 3) Bagliore(x, y, 70, ConAlfa(Hex(0xff5a3a), 0.16f));
            if (!DisegnaGrafica(SpecieJ(a.specie), { x, y }, 66, a.stato == 2 ? "fermo" : "corsa|fermo", tempo + a.col * 0.13f, false, WHITE, rot))
{
                const float bat[4] = { 20, 9, 26, 22 }; float fa = a.stato == 2 && a.specie == 1 ? 3 + tempo * 4 : tempo * bat[a.specie], gi = rot + (a.stato == 2 ? std::sin(tempo * 1.7f + a.col * 0.9f + a.riga) * 7 : 0);
                gIns[a.specie][a.var].Disegna(x, y + (a.stato == 2 ? std::sin(tempo * 2.3f + a.col) * 3 : 0), a.specie == 0 ? 44 : 41, 0, fa + a.col, WHITE, gi);
            }
            if (a.lampo > 0) Bagliore(x, y, 40, ConAlfa(WHITE, 0.7f));
        }

        for (auto& r : resti) {
            float al = std::min(1.0f, (r.durata - r.t) * 3), k = r.t / r.durata; Color c = r.tipo == 1 ? ConAlfa(WHITE, al) : ConAlfa(Mescola(ColSp(r.sp, r.var), BLACK, 0.15f + 0.4f * k), al);
            if (r.tipo == 0) gIns[r.sp][r.var].Disegna(r.p.x + ox, r.p.y + oy, 40 * (1 - 0.35f * k), 0, 2, ConAlfa(Mescola(WHITE, { 60, 36, 30, 255 }, 0.35f + 0.5f * k), al), r.a);
            else { const Texture2D& t = r.tipo == 1 ? alaTex : scheggiaTex; float l = r.tipo == 1 ? 44.0f : 20.0f; DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { r.p.x + ox, r.p.y + oy, l, l * (0.35f + 0.65f * std::fabs(std::cos(r.t * 9 + r.w))) }, { l / 2, l * 0.4f }, r.a, c); }
        }

        // capsule
        for (auto& k : capsule) {
            const char* let[4] = { "L", "M", "S", "D" };
            const unsigned col[4] = { 0xff5a5a, 0x5ac8ff, 0x7aff7a, 0xffd23c };
            Bagliore(k.p.x, k.p.y, 70, ConAlfa(Hex(col[k.tipo]), 0.4f));
            Sprite(capsTex[k.tipo], k.p.x, k.p.y, 0.55f + 0.03f * std::sin(tempo * 10));
            Scritta(let[k.tipo], k.p.x, k.p.y + 1, 26, WHITE, 0);
        }

        // colpi del giocatore
        for (auto& c : colpi) {
            if (c.missile) {
                float a = std::atan2(-900.0f, c.vx) * RAD2DEG + 90;
                DrawRectanglePro({ c.p.x, c.p.y, 8, 24 }, { 4, 12 }, a, Hex(0xe8eef8));
                DrawCircleV({ c.p.x, c.p.y - 10 }, 4, Hex(0xff5a3a));
                Bagliore(c.p.x, c.p.y + 14, 22, ConAlfa(Hex(0xffb04a), 0.8f));
            } else if (c.laser) {
                DrawRectangleGradientV((int)c.p.x - 5, (int)c.p.y - 30, 10, 70, ConAlfa(Hex(0xffffff), 1), ConAlfa(Hex(0xff5a5a), 0));
                Bagliore(c.p.x, c.p.y, 40, ConAlfa(Hex(0xff5a5a), 0.8f));
            } else {
                DrawRectangleGradientV((int)c.p.x - 4, (int)c.p.y - 26, 8, 34, Hex(0xfff6c0), ConAlfa(Hex(0xa8e4ff), 0.2f));
                Bagliore(c.p.x, c.p.y - 10, 26, ConAlfa(Hex(0xffdc64), 0.7f));
            }
        }

        // caccia
        if (tMorto <= 0) {
            bool vis = tInv <= 0 || std::fmod(tempo, 0.2f) < 0.13f;
            if (vis) {
                DisegnaCaccia(px + ox, Y_CACCIA + oy, 1);
                if (doppio) DisegnaCaccia(px + 34 * 2 + ox - 34, Y_CACCIA + oy, 1);
                if (scudo) {
                    float cx = px + (doppio ? 34 : 0);
                    DrawRing({ cx, Y_CACCIA }, 78, 82 + 3 * std::sin(tempo * 9), 0, 360, 48, ConAlfa(Hex(0x7aff7a), 0.7f));
                    Bagliore(cx, Y_CACCIA, 110, ConAlfa(Hex(0x7aff7a), 0.15f));
                }
            }
        }

        // proiettili nemici
        for (auto& n : nemici) {
            Color c = n.tipo == 0 ? Hex(0xff4a8a) : n.tipo == 1 ? Hex(0x9af6ff) : n.tipo == 2 ? Hex(0xff9a3a) : Hex(0xffd0ff);
            Bagliore(n.p.x, n.p.y, n.r * 3, ConAlfa(c, 0.7f));
            if (n.tipo == 1) {
                float a = std::atan2(n.v.y, n.v.x) * RAD2DEG;
                DrawPoly(n.p, 4, n.r, a, c);
                DrawPoly(n.p, 4, n.r * 0.5f, a, WHITE);
            } else {
                DrawCircleV(n.p, n.r, c);
                DrawCircleV({ n.p.x - n.r * 0.25f, n.p.y - n.r * 0.25f }, n.r * 0.45f, ConAlfa(WHITE, 0.9f));
            }
        }

        part.Disegna();
        for (auto& a : anelli) {
            float k = a.t / a.durata;
            DrawRing(a.p, a.r * k * 0.8f, a.r * k, 0, 360, 36, ConAlfa(a.c, 0.6f * (1 - k)));
        }
        for (auto& t : testi) Scritta(t.t, t.p.x, t.p.y, 30, ConAlfa(t.c, std::min(1.0f, t.vita * 2)));

        // --- HUD ---
        DrawRectangleGradientV(0, 0, 1920, 72, Hex(0x000814, 210), Hex(0x000814, 40));
        Scritta((giocatore == 0 ? "1UP  " : "2UP  ") + std::to_string(punteggio), 40, 36, 34, WHITE, -1);
        Scritta("RECORD  " + std::to_string(std::max(record, punteggio)), 960, 36, 32, Hex(0xffd27a), 0);
        Scritta("LIVELLO " + std::to_string(livello) + " / " + std::to_string(NLiv()), 1880, 36, 34, Hex(0x88ffff), 1);
        if (altroPunteggio >= 0) Scritta((giocatore == 0 ? "2UP " : "1UP ") + std::to_string(altroPunteggio), 1880, 76, 24, Hex(0xb0b8e0), 1);
        for (int i = 0; i < std::min(vite - (tMorto > 0 ? 0 : 1), 8); i++) Sprite(cacciaTex, 60 + i * 64.0f, 1040, 0.18f, -90);
        if (arma) {
            const char* nomi[3] = { "", "ARMA: LASER", "ARMA: MISSILI" };
            Scritta(nomi[arma], 960, 1036, 26, arma == 1 ? Hex(0xff8a8a) : Hex(0x8ad8ff), 0);
            DrawRectangle(860, 1058, (int)(200 * tArma / 15), 6, arma == 1 ? Hex(0xff8a8a) : Hex(0x8ad8ff));
        } else if (doppio) Scritta("DOPPIO CACCIA", 960, 1036, 26, Hex(0xffd23c), 0);
        // stemmi dei livelli superati
        for (int i = 1; i < livello || (tFine > 0 && i == livello); i++) {
            if (i > NLiv()) break;
            float x = 1880 - (std::min(NLiv(), 30) - i) * 30.0f, y = 1036;
            if (x < 1200) continue;
            bool boss = IntDi(Elem(cfg["livelli"], i - 1), "boss", -1) >= 0;
            Color c = boss ? Hex(0xffc83a) : (i % 2 ? Hex(0xe03050) : Hex(0x3060e0));
            Vector2 q[5] = { { x - 11, y - 14 }, { x + 11, y - 14 }, { x + 11, y + 3 }, { x, y + 15 }, { x - 11, y + 3 } };
            DrawTriangle(q[0], q[4], q[1], c); DrawTriangle(q[1], q[4], q[2], c); DrawTriangle(q[4], q[3], q[2], c);
            for (int k = 0; k < 5; k++) DrawLineEx(q[k], q[(k + 1) % 5], 2, WHITE);
            if (boss) DrawPoly({ x, y - 3 }, 5, 6, -90, WHITE);
        }
        // barra del boss
        if (boss.vivo && boss.ingresso < 0.9f && boss.tMorte <= 0) {
            float k = boss.Hp() / boss.HpMax();
            DrawRectangleRounded({ 40, 84, 460, 20 }, 1, 12, ConAlfa(BLACK, 0.6f));
            DrawRectangleRounded({ 43, 87, 454 * k, 14 }, 1, 12, Hex(0xff3a6a));
            DrawRectangleRounded({ 43, 87, 454 * k, 5 }, 1, 12, ConAlfa(Hex(0xffb02a), 0.8f));
            Scritta("BOSS  -  " + NomeBoss(), 40, 122, 22, Hex(0xffd0e8), -1);
        }
        if (tScritta > 0) {
            float a = std::min(1.0f, tScritta * 2);
            Scritta(scritta, 960 + ox, 470, 92, ConAlfa(colScritta, a), 0);
            Scritta(sotto, 960, 560, 38, ConAlfa(Hex(0x9ff6ff), a), 0);
        }
    }

    // ======================= SALVATAGGI =======================
    std::string Stato() const override {
        json j;
        j["seme"] = std::to_string(seme);
        j["casoInizio"] = std::to_string(casoInizio);
        j["livello"] = livello; j["vite"] = vite; j["prossimaVita"] = prossimaVita; j["punteggio"] = punteggio; j["tempo"] = tempo;
        j["arma"] = arma; j["tArma"] = tArma; j["scudo"] = scudo; j["doppio"] = doppio; j["giocatore"] = giocatore;
        j["regista"] = json::parse(regista.Json());
        return j.dump();
    }
    bool Ripristina(const std::string& t, std::string& errore) override {
        json j = json::parse(t, nullptr, false);
        if (!j.is_object() || !j.contains("livello")) { errore = "dati di Sciame di Orione non validi"; return false; }
        uint64_t s, c;
        try { s = std::stoull(j.value("seme", std::string("1"))); c = std::stoull(j.value("casoInizio", std::string("1"))); }
        catch (...) { errore = "stato del caso non valido"; return false; }
        bool vecchioSilenzio = gSilenzio;
        gSilenzio = true;
        Nuova(s, j.value("giocatore", 0));
        gSilenzio = vecchioSilenzio;
        livello = std::max(1, std::min(NLiv(), j.value("livello", 1)));
        vite = std::max(1, j.value("vite", 3));
        prossimaVita = j.value("prossimaVita", 30000);
        punteggio = j.value("punteggio", 0);
        tempo = j.value("tempo", 0.0f);
        arma = j.value("arma", 0); tArma = j.value("tArma", 0.0f); scudo = j.value("scudo", false); doppio = j.value("doppio", false);
        if (j.contains("regista")) regista.DaJson(j["regista"].dump());
        caso.s = c;
        int p = puntiDiControllo;
        IniziaLivello();
        puntiDiControllo = p;
        return true;
    }
};

}  // namespace

std::unique_ptr<GiocoArcade> CreaSciame() { return std::unique_ptr<GiocoArcade>(new Sciame()); }

}  // namespace arcade
