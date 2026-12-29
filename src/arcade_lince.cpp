// AGENTE LINCE: la Torre di Cobalto - platform d'infiltrazione a stanze.
// Gioco originale di Mario Petramale - Elvantis.
//
// L'agente acrobatica Lince entra nella Torre di Cobalto, dove l'intelligenza artificiale OBERON-9 sta per
// spegnere la citta'. Ogni settore della torre e' una griglia di stanze collegate da porte e ascensori:
// Lince salta con una capriola sopra robot e pozzi, perquisisce i mobili e ritrova i frammenti del codice
// di spegnimento; quando li ha tutti, nella Sala del Nucleo ricompone il codice ruotando gli anelli
// (ogni anello trascina anche i vicini) prima che scada il tempo.
//
// Tutto e' modificabile nello Studio (sezione Gioco arcade): settori (quante stanze, frammenti, tempo,
// robot, colori, musica, effetti, pianta fissa o nuova ogni partita), i cinque robot, i dieci mobili,
// l'agente e le regole, gli effetti sonori. Ogni partita e' diversa (pianta e frammenti cambiano col seme)
// e i robot si adattano a come gioca la persona (regista).
#include "arcade.h"
#include "flusso.h"
#include "json.hpp"
#include "ambiente.h"
#include "lince_forme.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <map>
#include <cstdio>
#include <cstdlib>

using nlohmann::json;

namespace arcade {
namespace {
using namespace arte;

constexpr float TAU = 6.2831853f;
constexpr float FY[4] = { 320, 555, 790, 1025 };     // superficie dei quattro piani di una stanza
constexpr float HUD = 86;                            // altezza della barra in alto
constexpr float MURO = 64;                           // spessore dei muri laterali
constexpr float LIFT_W = 150;                        // larghezza della piattaforma dell'ascensore
constexpr float SOLETTA = 26;                        // spessore dei pavimenti sospesi
constexpr float PL_W = 44, PL_H = 150, PL_HT = 96;  // l'agente: larghezza, altezza, altezza raccolta (capriola)
constexpr float VEL_LIFT = 520;
const float SLOT_X[3] = { 560, 960, 1360 };          // dove possono stare i pozzi degli ascensori

const char* NOMI_SETTORI[6] = { "Atrio di Vetro", "Laboratori Ottici", "Archivio Sospeso", "Serre Pensili", "Fonderia dei Circuiti", "Nucleo di Oberon" };
const char* NOMI_ROBOT[5] = { "Ronzino", "Vedetta", "Segugio", "Grillo", "Lucciola" };
const char* NOMI_MOBILI[10] = { "Armadietto", "Scrivania", "Schedario", "Distributore", "Divano", "Armadio dei server", "Pianta", "Banco da laboratorio", "Quadro elettrico", "Cassaforte" };
const float MOB_W[10] = { 120, 210, 150, 120, 230, 130, 110, 230, 110, 120 };
const float MOB_H[10] = { 190, 150, 160, 200, 95, 200, 150, 120, 170, 110 };
const float MOB_T[10] = { 1.6f, 2.0f, 2.6f, 1.4f, 1.2f, 2.4f, 1.0f, 2.2f, 1.8f, 3.2f };
const unsigned MOB_C[10] = { 0x6a86a8, 0x8a6a4a, 0x8a8a7a, 0xd04a4a, 0x4a7ac8, 0x3a4250, 0x4aa85a, 0xc8ccd4, 0x9aa070, 0x5a5a66 };
const float ROB_W[5] = { 70, 80, 120, 70, 70 };
const float ROB_H[5] = { 90, 95, 80, 75, 60 };
const float ROB_HB[5] = { 64, 66, 60, 56, 44 };       // altezza che fa male (si salta sopra con la capriola)

std::string HexS(unsigned c) { char b[8]; std::snprintf(b, sizeof b, "#%06x", c); return b; }
uint64_t MescolaSeme(uint64_t a, uint64_t b) { uint64_t h = a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull + (a << 6) + (a >> 2)); h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29; return h ? h : 1; }

// --- la pianta di un settore ------------------------------------------------------------------
struct Pozzo { float x; int alto; bool su = false, giu = false; };
struct Mobile { float x; int piano; int tipo; int id; };
struct RobotIn { float x; int piano; int tipo; int dir; float min, max; };
struct Uscita { int verso; int dest; int piano; };   // verso: 0 porta sinistra, 1 porta destra, 2 su in ascensore, 3 giu'
struct Stanza {
    int c = 0, r = 0;
    int porta[2] = { -1, -1 };
    std::vector<Pozzo> pozzi;
    std::vector<Mobile> mobili;
    std::vector<RobotIn> robot;
    std::vector<Uscita> uscite;
    bool nucleo = false;
    float nucleoX = 960;
    std::vector<float> liftIniziale;   // piano iniziale di ogni ascensore (y)
};
// contenuto dei mobili
enum Contenuto { VUOTO = 0, FRAMMENTO = 1, CRONOMETRO = 2, IMPULSO = 3, DOCUMENTI = 4 };

struct RobotVivo {
    float x, y, baseY; int piano, tipo, dir; float min, max;
    float t = 0, tStun = 0, tCarica = 0, tGira = 2, tPausa = 0, vy = 0, vx = 0, tRicarica = 0;
    bool aTerra = true, allarme = false;
    float tCaccia = 0, xCaccia = 0;      // sta andando a controllare un punto (rumore, ultimo avvistamento, allarme di una vedetta)
};
struct Scheggia { Vector2 p, v; float ang, gira, vita, r; int tipo; Color c; };      // bulloni, vetri e fogli: cadono e rimbalzano sui pavimenti
struct Scarica { Vector2 p; float vx; float vita; };
struct Lift { float y, dest; bool fuori = false; };   // fuori: sta uscendo dalla stanza (sopra o sotto)

// risorse condivise (gioco e vetrina del menu)
sala::Moviola gAgente[7];      // fermo, corsa, salto, colpito, festa, cerca (di spalle), impulso
Texture2D gRobot[5][2][6]{}, gMobili[10]{}, gNucleo{}, gFrammento{}, gVaso[2]{}, gRuota{}, gLampada{}; amb::Fondale gFuori;
std::string gFirmaL;
class Lince : public GiocoArcade {
public:
    const char* Nome() const override { return "lince"; }
    std::string Titolo() const override { return "Agente Lince: la Torre di Cobalto"; }
    const char* ChiaveEffetti() const override { return "settori"; }
    int IndiceEffetti() const override { return settore; }
    std::string Tappa() const override { return "Settore " + std::to_string(settore + 1) + " - " + NomeSettore(settore); }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, A/D o levetta: corri.  Spazio, A o clic: salto con capriola (supera robot e pozzi)",
                 "Su (tieni premuto) davanti a un mobile: perquisisci.  Su/Giu' sull'ascensore: sali e scendi",
                 "Z, X, B o clic destro: impulso che blocca i robot della stanza",
                 "Trova tutti i frammenti, poi ricomponi il codice nella Sala del Nucleo prima che scada il tempo" };
    }
    Brano MusicaMenu() const override { return BranoDi(TestoDi(Gen(), "musicaMenu", "Lince - Tema")); }
    bool SalvaQuandoVuoi() const override { return false; }

    // --- dati del progetto ---
    const json& Gen() const { return cfg["generale"]; }
    int NSettori() const { return cfg.contains("settori") && cfg["settori"].is_array() && !cfg["settori"].empty() ? (int)cfg["settori"].size() : 1; }
    const json& SetJ(int k) const { static const json vuoto = json::object(); return cfg.contains("settori") && cfg["settori"].is_array() && k >= 0 && k < (int)cfg["settori"].size() ? cfg["settori"][k] : vuoto; }
    const json& RobJ(int k) const { static const json vuoto = json::object(); return cfg["robot"].is_array() && k >= 0 && k < (int)cfg["robot"].size() ? cfg["robot"][k] : vuoto; }
    const json& MobJ(int k) const { static const json vuoto = json::object(); return cfg["mobili"].is_array() && k >= 0 && k < (int)cfg["mobili"].size() ? cfg["mobili"][k] : vuoto; }
    std::string NomeSettore(int k) const { return TestoDi(SetJ(k), "nome", NOMI_SETTORI[std::max(0, k) % 6]); }
    const json& Sett() const { return SetJ(settore); }
    Color ColS(const char* k, unsigned pred) const { return ColoreDi(Sett(), k, Hex(pred)); }
    Color Luce() const { return ColS("luce", 0x4ff0ff); }
    int ComportamentoRobot(int tipo) const { return std::max(0, std::min(4, IntDi(RobJ(tipo), "comportamento", tipo))); }
    int FormaMobile(int tipo) const { return std::max(0, std::min(9, IntDi(MobJ(tipo), "forma", tipo))); }

    json Predefiniti() const override {
        json j;
        j["generale"] = { { "nome", "Lince" }, { "coloreTuta", "#22314a" }, { "coloreCapelli", "#e8b04a" }, { "coloreAccento", "#4ff0ff" },
                          { "velocita", 430 }, { "salto", 560 }, { "altezzaSalto", 135 }, { "penalita", 15 }, { "impulsi", 1 }, { "durataImpulso", 8 }, { "astuzia", 0.6 },
                          { "bonusTempo", 45 }, { "probCronometro", 0.16 }, { "probImpulso", 0.14 }, { "probDocumenti", 0.25 },
                          { "musicaMenu", "Lince - Tema" }, { "musicaCodice", "Lince - Decrittazione" },
                          { "missione", "OBERON-9 sta per spegnere la citta': ritrova il codice!" }, { "fine", "OBERON-9 E' SPENTO!" } };
        const char* colori[6][5] = { { "#1c2b3f", "#2d4560", "#8a98ad", "#4ff0ff", "#0b1a3a" }, { "#1d2f2a", "#2f4a40", "#9fb4a8", "#7dff9a", "#0d2420" },
                                     { "#2e2318", "#4a3826", "#b09a7a", "#ffc35a", "#1a1020" }, { "#14301e", "#22492e", "#8aa070", "#b4ff5a", "#0e2a30" },
                                     { "#321414", "#4e2020", "#a08070", "#ff7a3a", "#200808" }, { "#1a1030", "#2c1c50", "#8a80b0", "#c870ff", "#06020e" } };
        const int col[6] = { 3, 3, 4, 4, 4, 5 }, pia[6] = { 1, 2, 2, 2, 3, 3 }, fr[6] = { 3, 4, 5, 5, 6, 7 }, tm[6] = { 300, 420, 480, 540, 600, 720 };
        const int rob[6] = { 1, 2, 2, 2, 3, 3 }, r1[6] = { 0, 0, 0, 2, 2, 1 }, r2[6] = { -1, 1, 1, 3, 3, 2 }, r3[6] = { -1, -1, 2, 4, 4, 4 };
        const float vel[6] = { 0.85f, 0.95f, 1.0f, 1.05f, 1.15f, 1.25f };
        const int eff[6] = { 0, 0, 0, 0, 0, 0 };
        for (int k = 0; k < 6; k++) {
            json s = { { "nome", NOMI_SETTORI[k] }, { "colonne", col[k] }, { "piani", pia[k] }, { "frammenti", fr[k] }, { "tempo", tm[k] }, { "robot", rob[k] },
                       { "velocitaRobot", vel[k] }, { "robot1", r1[k] }, { "robot2", r2[k] }, { "robot3", r3[k] }, { "mobili", k < 2 ? 3 : 4 },
                       { "muro", colori[k][0] }, { "muro2", colori[k][1] }, { "pavimento", colori[k][2] }, { "luce", colori[k][3] }, { "cielo", colori[k][4] },
                       { "pianta", 0 }, { "musica", std::string("Lince - ") + NOMI_SETTORI[k] } };
            if (eff[k]) s["effetti"] = eff[k];
            j["settori"].push_back(s);
        }
        const char* rc[5][2] = { { "#9aa4bc", "#5af0ff" }, { "#c8a040", "#ff3a3a" }, { "#d87a3a", "#ffe04a" }, { "#5ac85a", "#ffffff" }, { "#3a4a6a", "#b4ff5a" } };
        const int rv[5] = { 150, 0, 170, 120, 130 }, vista[5] = { 600, 900, 700, 400, 0 };
        for (int k = 0; k < 5; k++)
            j["robot"].push_back({ { "nome", NOMI_ROBOT[k] }, { "colore", rc[k][0] }, { "occhio", rc[k][1] }, { "comportamento", k }, { "velocita", rv[k] }, { "vista", vista[k] } });
        for (int k = 0; k < 10; k++)
            j["mobili"].push_back({ { "nome", NOMI_MOBILI[k] }, { "forma", k }, { "colore", HexS(MOB_C[k]) }, { "tempo", MOB_T[k] } });
        json su = json::object();
        for (auto& n : NomiSuoni()) su[n.first] = "";
        j["suoni"] = su;
        return j;
    }
    static std::vector<std::pair<std::string, std::string>> NomiSuoni() {
        return { { "li_passo", "Passo" }, { "li_salto", "Capriola" }, { "li_atterra", "Atterraggio" }, { "li_cerca", "Perquisizione" },
                 { "li_vuoto", "Mobile vuoto" }, { "li_trovato", "Oggetto trovato" }, { "li_frammento", "Frammento del codice" }, { "li_ascensore", "Ascensore" },
                 { "li_porta", "Porta" }, { "li_allarme", "Robot in allarme" }, { "li_scarica", "Scarica del robot" }, { "li_colpito", "Agente colpita" },
                 { "li_impulso", "Impulso" }, { "li_tic", "Tempo che scade" }, { "li_anello", "Anello ruotato" }, { "li_codice", "Codice ricomposto" },
                 { "li_settore", "Inizio settore" }, { "li_salto_robot", "Salto del Grillo" } };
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
        Cat("settori", "Settori", true, "Ogni settore della torre: quante stanze (colonne x piani), quanti frammenti del codice, il tempo, quali robot e quanti, "
            "i colori, la musica. Pianta 0 = le stanze cambiano a ogni partita; un numero = sempre la stessa pianta. Il gioco finisce dopo l'ultimo settore.",
            { T("nome", "Nome"), Sf, N("colonne", "Stanze in larghezza", 1, 6, 1), N("piani", "Stanze in altezza", 1, 4, 1), N("frammenti", "Frammenti del codice", 1, 8, 1),
              N("tempo", "Tempo (secondi)", 60, 1800, 10), N("robot", "Robot per stanza", 0, 6, 1), N("velocitaRobot", "Velocita' dei robot", 0.4, 2.5, 0.05, "%.2f"),
              Rf("robot1", "Robot di tipo 1", "robot", "(nessuno)"), Rf("robot2", "Robot di tipo 2", "robot", "(nessuno)"), Rf("robot3", "Robot di tipo 3", "robot", "(nessuno)"),
              N("mobili", "Mobili per stanza", 1, 5, 1), C("muro", "Muri"), C("muro2", "Muri (chiaro)"), C("pavimento", "Pavimenti"), C("luce", "Luci"), C("cielo", "Cielo dalle finestre"),
              N("pianta", "Pianta fissa (0 = nuova ogni partita)", 0, 9999, 1), B("musica", "Musica"), S("effetti", "Effetti speciali", VociEffettiArcade()) }, 1, 20, "Settore");
        Cat("robot", "Robot", true, "I cinque robot di guardia: nome, colori, comportamento (pattuglia, sentinella che spara, segugio che insegue, "
            "saltatore, drone fluttuante), velocita' e quanto lontano vedono.",
            { T("nome", "Nome"), G, C("colore", "Colore"), C("occhio", "Occhio"),
              S("comportamento", "Comportamento", { "Pattuglia", "Sentinella che spara", "Segugio che insegue", "Saltatore", "Drone fluttuante" }),
              N("velocita", "Velocita'", 0, 600, 10), N("vista", "Vista (pixel)", 0, 1900, 50) }, 5, 5, "Robot");
        Cat("mobili", "Mobili", true, "I dieci mobili da perquisire: nome, forma, colore e quanti secondi servono per frugarci dentro.",
            { T("nome", "Nome"), G, S("forma", "Forma", { "Armadietto", "Scrivania", "Schedario", "Distributore", "Divano", "Armadio dei server", "Pianta", "Banco da laboratorio", "Quadro elettrico", "Cassaforte" }),
              C("colore", "Colore"), N("tempo", "Tempo per perquisire (s)", 0.2, 8, 0.1, "%.1f") }, 10, 10, "Mobile");
        Cat("generale", "Agente e regole", false, "L'agente (nome, colori, corsa e salto) e le regole: secondi persi se un robot ti tocca, impulsi, "
            "cosa si trova nei mobili, le scritte e la musica del menu.",
            { G, T("nome", "Nome dell'agente"), C("coloreTuta", "Colore della tuta"), C("coloreCapelli", "Colore dei capelli"), C("coloreAccento", "Colore delle luci della tuta"),
              N("velocita", "Velocita' di corsa", 200, 800, 10), N("salto", "Lunghezza della capriola", 250, 800, 10), N("altezzaSalto", "Altezza del salto", 60, 150, 5),
              N("penalita", "Secondi persi se colpita", 0, 120, 1), N("impulsi", "Impulsi all'inizio", 0, 9, 1), N("durataImpulso", "Durata dell'impulso (s)", 1, 30, 1),
              N("astuzia", "Astuzia dei robot (0-1)", 0, 1, 0.05, "%.2f"), N("bonusTempo", "Secondi del cronometro", 5, 300, 5), N("probCronometro", "Probabilita' di cronometro", 0, 1, 0.01, "%.2f"),
              N("probImpulso", "Probabilita' di impulso", 0, 1, 0.01, "%.2f"), N("probDocumenti", "Probabilita' di documenti", 0, 1, 0.01, "%.2f"),
              B("musicaMenu", "Musica del menu"), B("musicaCodice", "Musica del codice"), T("missione", "Scritta della missione"), T("fine", "Scritta della vittoria") });
        json su = json::array();
        for (auto& n : NomiSuoni()) su.push_back({ { "chiave", n.first }, { "nome", n.second }, { "tipo", "effetto" } });
        Cat("suoni", "Effetti sonori", false, "Ogni suono del gioco: lascia 'predefinito' o scegli un effetto creato nella sezione Audio.", su);
        return voci;
    }
    int Tappe() const override { return NSettori(); }
    void IniziaDa(int tappa) override {
        settore = std::max(0, std::min(NSettori() - 1, tappa));
        IniziaSettore();
    }

    // ======================= STATO =======================
    Caso caso;
    uint64_t seme = 1;
    Regista regista;
    int settore = 0, record = 0;
    // pianta del settore
    int colonne = 1, righe = 1;
    std::vector<Stanza> stanze;
    std::vector<int> contenuto;        // per ogni mobile del settore
    std::vector<int> tipoMobile;
    std::vector<float> progresso;
    std::vector<char> perquisito, visitata;
    std::vector<std::vector<Lift>> lifts;   // per stanza, per pozzo
    int frammentiTot = 0, frammenti = 0, stanzaNucleo = 0;
    // l'agente
    int stanza = 0;
    float px = 180, py = FY[3], vx = 0, vy = 0; int dir = 1;
    bool aTerra = true, capriola = false; float angolo = 0;
    int suLift = -1;
    float tempoRim = 300, tInvuln = 0, tColpito = 0, tPasso = 0, tAnim = 0, tTic = 0;
    int impulsi = 1; float tImpulso = 0;
    int cercando = -1; float tCercaSuono = 0;
    // la stanza in corso
    std::vector<RobotVivo> robot;
    std::vector<Scarica> scariche;
    // il codice da ricomporre
    bool codice = false; int sel = 0; std::vector<int> anelli, resto; float tCodice = 0, tFineSettore = -1;
    // grafica
    Particelle part;
    struct Testo { Vector2 p; std::string t; float vita; Color c; };
    std::vector<Testo> testi;
    std::string scritta, sottoScritta; float tScritta = 0, tLampo = 0, tScosse = 0;
    int autoTic = 0; float autoFermo = 0, autoUltX = 0; int autoUltStanza = -1, autoEvita = -1; float tAutoEvita = 0;
    int autoSalti = 0, autoObiettivo = -2;
    std::map<int, float> autoEvitati;   // mobili da lasciare stare per un po' (robot di guardia)

    void Prepara() override { PreparaGrafica(); PreparaSuoni(); }

    // ======================= GRAFICA =======================
    std::string FirmaGrafica() const {
        std::string f = Gen().value("coloreTuta", std::string()) + Gen().value("coloreCapelli", std::string()) + Gen().value("coloreAccento", std::string());
        for (int k = 0; k < 6; k++) { const json& s = SetJ(k); for (auto c : { "muro", "muro2", "luce", "cielo" }) f += TestoDi(s, c); }
        f += cfg["robot"].dump() + cfg["mobili"].dump();
        return f;
    }
    void PreparaGrafica() {
        std::string firma = FirmaGrafica();
        if (gNucleo.id && firma == gFirmaL) return;
        if (gNucleo.id) { for (auto& m : gAgente) for (auto& t : m.v) UnloadTexture(t); for (auto& r : gRobot) for (auto& q : r) for (auto& t : q) UnloadTexture(t); for (auto& t : gMobili) UnloadTexture(t); }
        gFirmaL = firma;
        sala::Persona p; Color tu = ColoreDi(Gen(), "coloreTuta", Hex(0x22314a)), ac = ColoreDi(Gen(), "coloreAccento", Hex(0x4ff0ff));      // l'agente: tuta scura, visore, coda di cavallo
        p.ciglia = true; p.pelle = "#e2b08a"; p.capelli = Esa(ColoreDi(Gen(), "coloreCapelli", Hex(0xe8b04a))); p.stileCapelli = 1; p.maglia = Esa(::Mescola(tu, WHITE, 0.06f)); p.pantaloni = Esa(::Mescola(tu, BLACK, 0.15f)); p.scarpe = "#20222a"; p.guanti = "#262a34"; p.cintura = "#8a8f9c"; p.gilet = Esa(::Mescola(tu, ac, 0.16f)); p.cappello = "visiera"; p.coloreCappello = Esa(ac);
        const int an[7] = { 0, 1, 2, 3, 4, 5, 6 }, nn[7] = { 6, 12, 6, 3, 6, 8, 5 }; for (int k = 0; k < 7; k++) { gAgente[k].v.clear(); gAgente[k].Gente(p, an[k], nn[k]); }
        for (int k = 0; k < 5; k++) { Color c = ColoreDi(RobJ(k), "colore", Hex(0x9aa4bc)), o = ColoreDi(RobJ(k), "occhio", Hex(0x5af0ff)); int forma = ComportamentoRobot(k);
            for (int al = 0; al < 2; al++) for (int f = 0; f < 6; f++) gRobot[k][al][f] = lince::Foto([&](scu::Modello& M) { lince::Robot(M, forma, f / 6.0f, al == 1, c, o); }, 0.70f, forma == 4 ? 0.0f : 0.62f, 22, 8, 256); }
        for (int k = 0; k < 10; k++) { int forma = FormaMobile(k); Color c = ColoreDi(MobJ(k), "colore", Hex(MOB_C[forma])); gMobili[k] = lince::Foto([&](scu::Modello& M) { lince::Mobile(M, forma, MOB_W[forma] / 100, MOB_H[forma] / 100, c); }, MezzoMobile(forma), MOB_H[forma] / 200, 0, 6, 288); }
        if (gNucleo.id) return;
        gNucleo = lince::Foto([](scu::Modello& M) { lince::Nucleo(M); }, 1.35f, 1.0f, 0, 8, 448);
        gFrammento = cose::Fotografa([](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::UMIDO, 0.02f, 0.03f, 0.1f); p.Arto(0, { 0, -0.36f, 0 }, { 0, 0.08f, 0 }, 0.10f, 0.26f, { 70, 210, 240, 255 }, 0.01f); p.Arto(0, { 0, 0.08f, 0 }, { 0, 0.44f, 0 }, 0.26f, 0.03f, { 150, 246, 255, 255 }, 0.01f); p.dipingi = [](Vector3 q, Vector3 n, Color k) { float u = std::floor(std::atan2(n.z, n.x) * 1.4f); return ::Mescola(k, WHITE, 0.25f + 0.25f * std::sin(u * 2.7f + (q.y > 0.08f ? 1.0f : 0))); }; }, 0.52f, 20, 10, 128);
        for (int k = 0; k < 2; k++) { mezzi::Tinte q; q.corpo = Hex(k ? 0x3f9a48 : 0x5ab04a); gVaso[k] = mezzi::Quadro(192, 192, k ? mezzi::CESPUGLIO : mezzi::PALMA, q, 30, 6, 0.96f); }
        gRuota = cose::Fotografa([](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::METALLO, 0.022f, 0.3f, 0.4f); for (int i = 0; i < 16; i++) { float u = i * PI / 8, w = u + PI / 8; p.Arto(0, { 0.60f * std::cos(u), 0.60f * std::sin(u), 0 }, { 0.60f * std::cos(w), 0.60f * std::sin(w), 0 }, 0.095f, 0.095f, { 176, 150, 120, 255 }, 0.01f); p.Arto(0, { 0.62f * std::cos(u), 0.62f * std::sin(u), 0 }, { 0.84f * std::cos(u), 0.84f * std::sin(u), 0 }, 0.075f, 0.055f, { 176, 150, 120, 255 }, 0.02f); } for (int i = 0; i < 6; i++) p.Arto(0, { 0, 0, 0 }, { 0.6f * std::cos(i * PI / 3), 0.6f * std::sin(i * PI / 3), 0 }, 0.075f, 0.055f, { 150, 128, 104, 255 }, 0.02f); p.Palla(0, { 0, 0, 0.02f }, 0.17f, { 200, 180, 150, 255 }, 0.02f); }, 0.96f, 0, 0, 256);
        gLampada = cose::Fotografa([](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::METALLO, 0.018f, 0.25f, 0.3f); p.Cilindro(0, { 0, 0.10f, 0 }, 0.44f, 0.10f, 0.14f, 0.02f, { 120, 126, 140, 255 }); p.Arto(0, { 0, 0.2f, 0 }, { 0, 0.5f, 0 }, 0.03f, 0.03f, { 60, 62, 70, 255 }, 0.01f); lince::Luce(M, { 0, -0.05f, 0 }, { 0.34f, 0.05f, 0.34f }, { 255, 244, 214, 255 }); }, 0.52f, 0, 4, 128);
    }
    static float MezzoMobile(int forma) { return std::max(MOB_W[forma], MOB_H[forma]) / 200 + 0.14f; }

    // La stanza dietro ai mobili: i vetri sulla citta', i muri di materia vera, i soffitti con le lampade e l'arredo del settore.
    void DisegnaStanza(float sx, float sy) {
        const int tema = settore % 6; const float seme = 3 + (float)settore; const Stanza& st = stanze[stanza]; const Color luce = Luce(), m1 = ColS("muro", 0x1c2b3f), m2 = ColS("muro2", 0x2d4560), cielo = ColS("cielo", 0x0b1a3a);
        if (gFuori.luogo != amb::CITTA || gFuori.seme != seme) gFuori.Prepara(amb::CITTA, seme);
        gFuori.Affina(); gFuori.Disegna(tempo, { (st.c - 1.5f) * 0.35f, (st.r - 1) * -0.3f }, 0, ::Mescola(::Mescola(cielo, WHITE, 0.62f), luce, 0.12f));
        DrawRectangleGradientV(0, (int)HUD, 1920, 640, ConAlfa(::Mescola(cielo, BLACK, 0.2f), 0.92f), ConAlfa(cielo, 0)); for (int i = 0; i < 150; i++) { float y = HUD + std::pow(sala::Hash01(i * 13 + 5), 1.4f) * 430; DrawCircleV({ sala::Hash01(i * 11 + settore) * 1920, y }, 0.9f + sala::Hash01(i) * 1.4f, ConAlfa(WHITE, (0.55f + 0.4f * std::sin(tempo * 1.7f + i)) * (1 - (y - HUD) / 460))); }      // la notte sopra i tetti
        for (int i = 0; i < 26; i++) { float x = sala::Hash01(i * 7 + stanza * 31) * 1920, y = 160 + sala::Hash01(i * 3 + stanza * 17) * 900; if (std::sin(tempo * (0.3f + sala::Hash01(i)) + i) > -0.6f) Bagliore(x, y, 16, ConAlfa(i % 3 ? Hex(0xffd884) : luce, 0.35f)); }
        const int mat[6] = { materia::PIASTRELLE, materia::PIASTRELLE, materia::ASSI, materia::CEMENTO, materia::MATTONI, materia::METALLO }; const float sm = tema == 1 ? 1.3f : tema == 2 ? 0.8f : 0.6f; const Color c1 = ::Mescola(m2, WHITE, 0.24f), scuro = ::Mescola(m1, BLACK, 0.45f);
        Caso r; r.Semina(400 + settore * 97 + stanza * 13);
        for (int p = 0; p < 4; p++) {
            const float a = p ? FY[p - 1] + SOLETTA : HUD, b = FY[p], h = b - a, v0 = a + 40, v1 = b - 74; float x = 0; int n = 0;
            auto Muro = [&](float x0, float x1) { if (x1 > x0) materia::Lastra(mat[tema], { x0, a, x1 - x0, h }, c1, { x0 + stanza * 311.0f, a }, sm, 0, 0.28f); };
            float fin[3][2]; int nf = 2 + (r.F() < 0.4f); for (int i = 0; i < nf; i++) { float s = 1700.0f / nf; fin[i][1] = r.F(240, 370); fin[i][0] = 110 + i * s + r.F(20, std::max(21.0f, s - fin[i][1] - 40)); }
            for (int i = 0; i < nf; i++) {
                float w0 = fin[i][0], w1 = w0 + fin[i][1]; Muro(x, w0); materia::Lastra(mat[tema], { w0, a, w1 - w0, v0 - a }, c1, { w0 + stanza * 311.0f, a }, sm, 0); materia::Lastra(mat[tema], { w0, v1, w1 - w0, b - v1 }, c1, { w0 + stanza * 311.0f, v1 }, sm, 0, 0.2f); x = w1;
                DrawRectangleGradientV((int)w0, (int)v0, (int)(w1 - w0), 26, Hex(0x000000, 150), Hex(0x000000, 0)); DrawTriangle({ w0 + 30, v0 }, { w0 + 14, v1 }, { w0 + 80, v0 }, ConAlfa(WHITE, 0.07f)); DrawTriangle({ w0 + 80, v0 }, { w0 + 14, v1 }, { w0 + 62, v1 }, ConAlfa(WHITE, 0.07f));
                Color te = ::Mescola(m2, WHITE, 0.42f); materia::Asta({ w0, v0 }, { w0, v1 }, 11, te); materia::Asta({ w1, v0 }, { w1, v1 }, 11, te); materia::Asta({ w0 - 5, v0 }, { w1 + 5, v0 }, 11, te); materia::Asta({ (w0 + w1) / 2, v0 }, { (w0 + w1) / 2, v1 }, 7, te); materia::Lastra(materia::METALLO, { w0 - 12, v1 - 3, w1 - w0 + 24, 12 }, te, { w0, 0 }, 0.5f, 4); DrawRectangleGradientV((int)w0 - 6, (int)v1 + 9, (int)(w1 - w0) + 12, 18, Hex(0x000000, 100), Hex(0x000000, 0));
            }
            Muro(x, 1920);
            for (float q = 200 + 60 * (p % 2); q < 1920; q += 420) { bool su = false; for (int i = 0; i < nf; i++) if (q > fin[i][0] - 26 && q < fin[i][0] + fin[i][1] + 26) su = true; if (!su) { materia::Lastra(materia::METALLO, { q - 13, a, 26, h }, ::Mescola(c1, scuro, 0.35f), { q, a }, 0.5f, 6); DrawRectangleGradientH((int)q + 13, (int)a, 16, (int)h, Hex(0x000000, 100), Hex(0x000000, 0)); } }
            materia::Lastra(materia::METALLO, { 0, b - 20, 1920, 20 }, ::Mescola(c1, scuro, 0.5f), { 0, b }, 0.5f, 4);
            // l'arredo appeso negli spazi liberi fra una finestra e l'altra
            for (int k = 0; k < 7; k++) {
                float w = tema == 2 ? 150.0f : 104.0f, q = r.F(90, 1830 - w), y = v0 + 2; bool ok = n < 3; for (int i = 0; i < nf; i++) if (q + w > fin[i][0] - 24 && q < fin[i][0] + fin[i][1] + 24) ok = false; if (!ok) continue; n++;
                float cx = q + w / 2, t = tempo + k;
                if (tema == 0) { int co = k % 3 == 0 ? cose::OROLOGIO : cose::QUADRO; DrawRectangleGradientV((int)cx - 40, (int)y + 60, 90, 40, Hex(0x000000, 90), Hex(0x000000, 0)); cose::Disegna(co, { cx, y + 40 }, 104); }
                else if (tema == 1 || tema == 5) { materia::Lastra(materia::METALLO, { q, y, w, 72 }, ::Mescola(scuro, WHITE, 0.12f), { q, y }, 0.5f, 6); DrawRectangleRec({ q + 8, y + 8, w - 16, 56 }, Hex(0x04100e)); for (int i = 1; i < 6; i++) DrawLineEx({ q + 8 + i * (w - 16) / 6, y + 8 }, { q + 8 + i * (w - 16) / 6, y + 64 }, 1, ConAlfa(luce, 0.15f)); for (int i = 0; i < 40; i++) { auto Y = [&](float u) { return y + 36 + (k % 2 ? 16 * std::sin(u * 0.5f + t * 4) * std::sin(u * 0.13f + t) : -20 * std::exp(-std::pow(std::fmod(u + t * 14, 20.0f) - 10, 2.0f) * 0.4f) + 8 * std::exp(-std::pow(std::fmod(u + t * 14, 20.0f) - 12, 2.0f) * 0.6f)); }; DrawLineEx({ q + 10 + i * (w - 20) / 40, Y((float)i) }, { q + 10 + (i + 1) * (w - 20) / 40, Y(i + 1.0f) }, 2.4f, luce); } Bagliore(cx, y + 36, 90, ConAlfa(luce, 0.18f)); }
                else if (tema == 2) { for (int i = 0; i < 2; i++) { float yy = y + 38 + i * 48; if (yy > v1 + 10) break; for (int j = 0; j < 6; j++) { float al = 24 + 12 * sala::Hash01(j * 5 + k + i * 11 + p), la = w / 6 - 3; const unsigned lc[5] = { 0x8a3a2a, 0x2a5a6a, 0xb08a4a, 0x4a6a3a, 0x6a4a7a }; materia::Lastra(materia::ASSI, { q + j * w / 6 + 2, yy - al, la, al }, Hex(lc[(j * 3 + k + i) % 5]), { j * 40.0f, 0 }, 0.4f, 4); DrawRectangleRec({ q + j * w / 6 + 4, yy - al * 0.75f, la - 4, 4 }, Hex(0xf0d890, 200)); } materia::Lastra(materia::ASSI, { q - 6, yy, w + 12, 9 }, Hex(0xa8784a), { q, yy }, 0.5f, 3); DrawRectangleGradientV((int)q, (int)yy + 9, (int)w, 14, Hex(0x000000, 110), Hex(0x000000, 0)); } }
                else if (tema == 3) { for (int i = 0; i < 4; i++) { float fx = q + 12 + i * 26, l = 50 + 60 * sala::Hash01(i * 3 + k * 7 + p); Vector2 pr{ fx, a }; for (int j = 1; j <= 9; j++) { Vector2 qq{ fx + 7 * std::sin(j * 0.9f + i + tempo * 0.8f) * j / 9, a + l * j / 9 }; materia::Asta(pr, qq, 4, Hex(0x4a7a34)); float an = (j % 2 ? 1 : -1) * 38 + 6 * std::sin(tempo + j); DrawEllipse((int)(qq.x + (j % 2 ? 8 : -8)), (int)qq.y + 3, 9, 5, j % 3 ? Hex(0x4c9a3c) : Hex(0x74bc4c)); (void)an; pr = qq; } } }
                else { float g = tempo * 40 * (k % 2 ? 1 : -1); for (int i = 0; i < 2; i++) { float l = i ? 66.0f : 96.0f, gx = cx + (i ? 62 : 0), gy = y + 44 + (i ? 26 : 0); DrawTexturePro(gRuota, { 0, 0, (float)gRuota.width, (float)gRuota.height }, { gx + 5, gy + 7, l, l }, { l / 2, l / 2 }, i ? -g * 1.45f : g, Hex(0x000000, 90)); DrawTexturePro(gRuota, { 0, 0, (float)gRuota.width, (float)gRuota.height }, { gx, gy, l, l }, { l / 2, l / 2 }, i ? -g * 1.45f + 11 : g, WHITE); } }
            }
            if (tema == 4 || tema == 1) { float y = a + 16; materia::Asta({ 0, y }, { 1920, y }, 16, tema == 4 ? Hex(0xa86848) : Hex(0x8a98a0)); for (float q = 130; q < 1920; q += 260) materia::Lastra(materia::METALLO, { q, y - 12, 14, 24 }, Hex(0x8a8078), { q, 0 }, 0.5f, 4); if (tema == 4) for (int i = 0; i < 2; i++) { float vx = 300 + 900 * i + p * 130.0f; for (int j = 0; j < 5; j++) { float u = std::fmod(tempo * 0.5f + j / 5.0f, 1.0f); DrawCircleGradient((int)(vx + 14 * std::sin(j * 2 + tempo)), (int)(y + 10 + u * 70), 8 + u * 22, ConAlfa(Hex(0xe8dcd0), 0.16f * (1 - u)), ConAlfa(WHITE, 0)); } } }
            for (float q = 330 + 120 * (p % 2); q < 1900; q += 640) { DrawTriangle({ q - 16, a + 40 }, { q - 170, b - 4 }, { q + 170, b - 4 }, ConAlfa(::Mescola(luce, WHITE, 0.6f), 0.045f)); DrawTriangle({ q - 16, a + 40 }, { q + 170, b - 4 }, { q + 16, a + 40 }, ConAlfa(::Mescola(luce, WHITE, 0.6f), 0.045f)); DrawTexturePro(gLampada, { 0, 0, (float)gLampada.width, (float)gLampada.height }, { q - 34, a - 8, 68, 68 }, { 0, 0 }, 0, WHITE); Bagliore(q, a + 32, 80, ConAlfa(::Mescola(luce, WHITE, 0.5f), 0.5f)); }
        }
        DrawRectangleGradientH(0, (int)HUD, 240, 1000, Hex(0x000000, 110), Hex(0x000000, 0)); DrawRectangleGradientH(1680, (int)HUD, 240, 1000, Hex(0x000000, 0), Hex(0x000000, 110)); (void)sx; (void)sy;
    }

    // ======================= SUONI =======================
    void PreparaSuoni() {
        CreaSuono("li_passo", 0.07f, [](float t) { return 0.25f * Rumore() * Inviluppo(t, 0.002f, 0.07f, 3) + 0.2f * Onda(3, 90 * t) * Inviluppo(t, 0, 0.05f, 2); });
        CreaSuono("li_salto", 0.4f, [](float t) { static float y = 0; y += (Rumore() - y) * (0.05f + t * 0.5f); return 0.4f * y * Inviluppo(t, 0.05f, 0.4f, 1.5f) + 0.12f * Onda(3, (300 + 500 * t) * t) * Inviluppo(t, 0, 0.3f, 1); });
        CreaSuono("li_atterra", 0.15f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 0.15f, 3) + 0.3f * Onda(3, 70 * t) * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("li_cerca", 0.18f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.3f; return 0.3f * y * Inviluppo(t, 0.02f, 0.18f, 1.5f); });
        CreaSuono("li_vuoto", 0.35f, [](float t) { return 0.3f * Onda(1, (220 - 120 * t) * t) * Inviluppo(t, 0, 0.35f, 2); });
        CreaSuono("li_trovato", 0.5f, [](float t) { static const float m[] = { 660, 880, 1320 }; int n = std::min(2, (int)(t * 8)); return 0.3f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("li_frammento", 1.1f, [](float t) {
            static const float m[] = { 523, 659, 784, 988, 1175, 1568 }; int n = std::min(5, (int)(t * 9));
            return 0.28f * (Onda(3, m[n] * t) + 0.4f * Onda(1, m[n] * 2 * t)) * Inviluppo(t, 0, 1.1f, 0.8f); });
        CreaSuono("li_ascensore", 0.6f, [](float t) { return 0.22f * (Onda(2, 55 * t) * 0.6f + Onda(0, 110 * t) * 0.2f) * Inviluppo(t, 0.08f, 0.6f, 0.6f); });
        CreaSuono("li_porta", 0.35f, [](float t) { static float y = 0; y += (Rumore() - y) * (0.4f - t); return 0.35f * y * Inviluppo(t, 0.03f, 0.35f, 1.4f); });
        CreaSuono("li_allarme", 0.45f, [](float t) { float f = t < 0.22f ? 1180 : 880; return 0.25f * Onda(0, f * t) * Inviluppo(t, 0, 0.45f, 0.4f); });
        CreaSuono("li_scarica", 0.4f, [](float t) { return 0.3f * Onda(2, (1600 * std::exp(-t * 8) + 200) * t) * Inviluppo(t, 0, 0.4f, 1.5f) + 0.15f * Rumore() * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("li_colpito", 0.7f, [](float t) { return 0.4f * Onda(0, (420 * std::exp(-t * 3)) * t) * Inviluppo(t, 0, 0.7f, 1.5f) + 0.25f * Rumore() * Inviluppo(t, 0, 0.25f, 2); });
        CreaSuono("li_impulso", 1.0f, [](float t) { return 0.35f * Onda(3, (80 + 1400 * std::exp(-t * 4)) * t) * Inviluppo(t, 0, 1.0f, 1.2f) + 0.2f * Onda(2, 60 * t) * Inviluppo(t, 0, 0.6f, 1.5f); });
        CreaSuono("li_tic", 0.08f, [](float t) { return 0.3f * Onda(3, 2400 * t) * Inviluppo(t, 0, 0.08f, 3); });
        CreaSuono("li_anello", 0.18f, [](float t) { return 0.3f * (Onda(0, 880 * t) * 0.5f + Rumore() * 0.3f) * Inviluppo(t, 0, 0.18f, 3); });
        CreaSuono("li_codice", 1.8f, [](float t) {
            static const float m[] = { 392, 523, 659, 784, 1047, 784, 1047, 1319 }; int n = std::min(7, (int)(t * 6));
            return 0.3f * (Onda(0, m[n] * t) * 0.5f + Onda(3, m[n] * 0.5f * t) * 0.5f) * Inviluppo(t, 0, 1.8f, 0.6f); });
        CreaSuono("li_settore", 1.2f, [](float t) { static const float m[] = { 330, 440, 494, 659 }; int n = std::min(3, (int)(t * 5)); return 0.28f * Onda(2, m[n] * t) * 0.6f * Inviluppo(t, 0, 1.2f, 1); });
        CreaSuono("li_salto_robot", 0.25f, [](float t) { return 0.25f * Onda(1, (200 + 900 * t) * t) * Inviluppo(t, 0, 0.25f, 1.5f); });
    }
    std::vector<Brano> BraniPredefiniti() const override {
        std::vector<Brano> b;
        b.push_back(CreaBrano("Lince - Tema", 126, 8, {
            { "Melodia", 0, 0.30f, "A4:1 R:1 C5:1 E5:1 D#5:2 E5:2 R:1 A4:1 C5:1 E5:1 F5:2 E5:1 D5:1 C5:1 B4:1 A4:1 G#4:1 A4:4 R:2 E5:1 G5:1 A5:2 G5:1 E5:1 D5:2 C5:1 D5:1 E5:4 R:2 C5:1 B4:1 A4:2 G#4:2 A4:4" },
            { "Basso", 2, 0.40f, "A2:1 A2:1 C3:1 A2:1 D3:1 A2:1 D#3:1 E3:1 F2:1 F2:1 A2:1 F2:1 E2:1 E2:1 G#2:1 B2:1" },
            { "Batteria", 4, 0.45f, "K..hS.h.K.hhS..h", true } }));
        b.push_back(CreaBrano("Lince - Atrio di Vetro", 112, 8, {
            { "Vibrafono", 3, 0.34f, "E5:1 G5:1 B5:2 A5:1 G5:1 E5:2 F#5:1 G5:1 A5:2 B5:4 R:2 E5:1 G5:1 B5:2 D6:1 C6:1 B5:2 A5:1 G5:1 F#5:2 E5:4" },
            { "Basso", 2, 0.38f, "E2:2 R:1 E2:1 G2:2 B2:2 C3:2 R:1 C3:1 B2:2 F#2:2" },
            { "Spazzole", 4, 0.30f, "K..h..h.S..h..h.", true } }));
        b.push_back(CreaBrano("Lince - Laboratori Ottici", 120, 8, {
            { "Sintetizzatore", 0, 0.28f, "D5:1 F5:1 A5:1 D6:1 C6:2 A5:2 G5:1 A5:1 F5:2 E5:2 D5:2 F5:1 A5:1 C6:2 Bb5:1 A5:1 G5:2 E5:2 F5:2 D5:4" },
            { "Arpeggio", 1, 0.18f, "D4:1 F4:1 A4:1 F4:1 Bb3:1 D4:1 F4:1 D4:1 C4:1 E4:1 G4:1 E4:1 A3:1 C#4:1 E4:1 C#4:1" },
            { "Basso", 2, 0.38f, "D2:2 D2:1 D3:1 Bb1:2 Bb1:1 Bb2:1 C2:2 C2:1 C3:1 A1:2 A1:1 A2:1" },
            { "Batteria", 4, 0.42f, "K.h.S.h.K.hKS.h.", true } }));
        b.push_back(CreaBrano("Lince - Archivio Sospeso", 96, 8, {
            { "Clarinetto", 1, 0.34f, "G4:2 Bb4:1 C5:1 D5:2 F5:1 D5:1 C5:2 Bb4:2 A4:2 F4:2 G4:3 R:1 D5:1 C5:1 Bb4:1 A4:1 G4:4" },
            { "Contrabbasso", 2, 0.40f, "G2:1 R:1 D2:1 R:1 G2:1 F2:1 Eb2:1 D2:1 C2:1 R:1 G2:1 R:1 D2:1 F#2:1 A2:1 D2:1" },
            { "Batteria", 4, 0.30f, "K..h.hS.K.h..hS.", true } }));
        b.push_back(CreaBrano("Lince - Serre Pensili", 104, 8, {
            { "Flauto", 3, 0.36f, "C5:2 E5:1 G5:1 A5:2 G5:2 E5:1 D5:1 C5:2 D5:4 E5:2 G5:1 C6:1 B5:2 A5:2 G5:1 E5:1 D5:2 C5:4" },
            { "Chitarra", 1, 0.18f, "C4:1 G4:1 E4:1 G4:1 A3:1 E4:1 C4:1 E4:1 F3:1 C4:1 A3:1 C4:1 G3:1 D4:1 B3:1 D4:1" },
            { "Basso", 2, 0.36f, "C2:2 R:2 A1:2 R:2 F1:2 R:2 G1:2 R:2" },
            { "Bongo", 4, 0.28f, "K.h.Kh.hS.h.Kh.h", true } }));
        b.push_back(CreaBrano("Lince - Fonderia dei Circuiti", 138, 8, {
            { "Guida", 2, 0.26f, "E5:1 E5:1 G5:1 E5:1 A5:1 E5:1 B5:1 A5:1 G5:1 E5:1 D5:1 E5:1 B4:2 D5:2 E5:1 E5:1 G5:1 E5:1 B5:1 E5:1 D6:1 B5:1 A5:2 G5:2 F#5:4" },
            { "Basso", 0, 0.38f, "E2:1 E2:1 E3:1 E2:1 C2:1 C2:1 C3:1 C2:1 D2:1 D2:1 D3:1 D2:1 B1:1 B1:1 B2:1 B1:1" },
            { "Batteria", 4, 0.50f, "K.hhS.hhK.KhS.ho", true } }));
        b.push_back(CreaBrano("Lince - Nucleo di Oberon", 90, 8, {
            { "Organo", 2, 0.24f, "C5:2 Eb5:2 G5:2 Ab5:2 G5:4 Eb5:2 C5:2 D5:2 F5:2 Ab5:2 Bb5:2 G5:8" },
            { "Pad", 1, 0.22f, "C3:8 Ab2:8 F2:8 G2:8" },
            { "Basso", 3, 0.48f, "C2:4 Ab1:4 F1:4 G1:4" },
            { "Tamburo", 4, 0.38f, "K.......S..K..h.", true } }));
        b.push_back(CreaBrano("Lince - Decrittazione", 100, 4, {
            { "Campane", 3, 0.32f, "A5:1 E5:1 A5:1 B5:1 C6:2 B5:1 A5:1 G#5:2 E5:2 A5:4" },
            { "Battito", 1, 0.20f, "A3:1 A3:1 A3:1 A3:1 F3:1 F3:1 E3:1 E3:1" },
            { "Orologio", 4, 0.30f, "h.h.h.h.K.h.h.h.", true } }));
        return b;
    }

    // ======================= PIANTA DEL SETTORE =======================
    int Indice(int c, int r) const { return r * colonne + c; }
    static bool Libero(const Stanza& s, int piano, float x, float marg) {
        for (auto& p : s.pozzi) if (piano >= p.alto && std::fabs(x - p.x) < LIFT_W / 2 + marg) return false;
        return true;
    }
    void GeneraSettore() {
        const json& sj = Sett();
        colonne = std::max(1, std::min(6, IntDi(sj, "colonne", 3)));
        righe = std::max(1, std::min(4, IntDi(sj, "piani", 1)));
        int fisso = IntDi(sj, "pianta", 0);
        Caso r; r.Semina(MescolaSeme(fisso > 0 ? (uint64_t)fisso * 7919ull : seme, (uint64_t)settore + 101));
        int n = colonne * righe;
        stanze.assign(n, Stanza());
        for (int i = 0; i < n; i++) { stanze[i].c = i % colonne; stanze[i].r = i / colonne; }
        // il pozzo principale di ogni colonna (allineato fra le stanze una sopra l'altra)
        std::vector<int> slotCol(colonne);
        for (int c = 0; c < colonne; c++) slotCol[c] = r.I(0, 2);
        for (auto& s : stanze) {
            s.pozzi.push_back({ SLOT_X[slotCol[s.c]], 0 });
            if (r.P(0.55f)) { int sl = (slotCol[s.c] + r.I(1, 2)) % 3; s.pozzi.push_back({ SLOT_X[sl], r.I(1, 2) }); }
        }
        // collegamenti: albero casuale + qualche passaggio in piu'
        std::vector<char> vis(n, 0);
        std::vector<int> pila = { 0 };
        vis[0] = 1;
        auto Collega = [&](int a, int b) {
            Stanza &A = stanze[a], &B = stanze[b];
            if (A.r == B.r) {
                Stanza& sx = A.c < B.c ? A : B; Stanza& dx = A.c < B.c ? B : A;
                if (sx.porta[1] >= 0) return;
                int d = r.I(0, 3);
                sx.porta[1] = d; dx.porta[0] = d;
            } else {
                Stanza& su = A.r < B.r ? A : B; Stanza& giu = A.r < B.r ? B : A;
                su.pozzi[0].giu = true; giu.pozzi[0].su = true;
            }
        };
        while (!pila.empty()) {
            int a = pila.back();
            int c = a % colonne, rr = a / colonne;
            std::vector<int> vicini;
            if (c > 0 && !vis[a - 1]) vicini.push_back(a - 1);
            if (c < colonne - 1 && !vis[a + 1]) vicini.push_back(a + 1);
            if (rr > 0 && !vis[a - colonne]) vicini.push_back(a - colonne);
            if (rr < righe - 1 && !vis[a + colonne]) vicini.push_back(a + colonne);
            if (vicini.empty()) { pila.pop_back(); continue; }
            int b = vicini[r.I(0, (int)vicini.size() - 1)];
            Collega(a, b);
            vis[b] = 1; pila.push_back(b);
        }
        for (int a = 0; a < n; a++) {
            if (a % colonne < colonne - 1 && r.P(0.3f)) Collega(a, a + 1);
            if (a / colonne < righe - 1 && r.P(0.25f)) Collega(a, a + colonne);
        }
        for (int a = 0; a < n; a++) {
            Stanza& s = stanze[a];
            s.uscite.clear();
            if (s.porta[0] >= 0) s.uscite.push_back({ 0, a - 1, s.porta[0] });
            if (s.porta[1] >= 0) s.uscite.push_back({ 1, a + 1, s.porta[1] });
            if (s.pozzi[0].su) s.uscite.push_back({ 2, a - colonne, 0 });
            if (s.pozzi[0].giu) s.uscite.push_back({ 3, a + colonne, 3 });
        }
        // la Sala del Nucleo: la stanza piu' lontana dall'ingresso
        std::vector<int> dist = Distanze(0);
        stanzaNucleo = 0;
        for (int a = 0; a < n; a++) if (dist[a] > dist[stanzaNucleo]) stanzaNucleo = a;
        if (n == 1) stanzaNucleo = 0;
        stanze[stanzaNucleo].nucleo = true;
        // mobili, console e robot
        std::vector<int> tipiRobot;
        for (auto k : { "robot1", "robot2", "robot3" }) { int t = IntDi(sj, k, -1); if (t >= 0 && t < 5) tipiRobot.push_back(t); }
        int mobPer = std::max(1, std::min(5, IntDi(sj, "mobili", 3)));
        int robPer = std::max(0, std::min(6, IntDi(sj, "robot", 2)));
        int id = 0;
        tipoMobile.clear();
        for (int a = 0; a < n; a++) {
            Stanza& s = stanze[a];
            std::vector<std::pair<int, float>> occupati;
            auto Posto = [&](int piano, float x, float largo) {
                if (x - largo / 2 < 230 || x + largo / 2 > 1690) return false;
                if (!Libero(s, piano, x, largo / 2 + 70)) return false;
                for (auto& o : occupati) if (o.first == piano && std::fabs(o.second - x) < largo / 2 + 170) return false;
                return true;
            };
            if (s.nucleo) {
                for (int t = 0; t < 60; t++) {
                    float x = r.F(500, 1420);
                    if (Posto(3, x, 300)) { s.nucleoX = x; occupati.push_back({ 3, x }); break; }
                    if (t == 59) { s.pozzi.resize(1); s.nucleoX = s.pozzi[0].x < 900 ? 1420 : 500; occupati.push_back({ 3, s.nucleoX }); }
                }
            }
            int quanti = std::max(1, mobPer + r.I(-1, 1) - (s.nucleo ? 1 : 0));
            for (int m = 0; m < quanti; m++) {
                int tipo = r.I(0, 9);
                float w = MOB_W[FormaMobile(tipo)];
                for (int t = 0; t < 40; t++) {
                    int piano = r.I(0, 3);
                    float x = r.F(240 + w / 2, 1680 - w / 2);
                    if (a == 0 && piano == 3 && x < 420) continue;
                    if (Posto(piano, x, w)) { s.mobili.push_back({ x, piano, tipo, id++ }); tipoMobile.push_back(tipo); occupati.push_back({ piano, x }); break; }
                }
            }
            // ascensori: dove sono all'inizio
            s.liftIniziale.clear();
            for (auto& p : s.pozzi) s.liftIniziale.push_back(FY[r.I(p.alto, 3)]);
            // robot di guardia
            if (!tipiRobot.empty()) {
                int nr = std::max(0, robPer + (robPer > 0 ? r.I(-1, 1) : 0) - (a == 0 ? 1 : 0));
                for (int k = 0; k < nr; k++) {
                    int tipo = tipiRobot[r.I(0, (int)tipiRobot.size() - 1)];
                    int comp = ComportamentoRobot(tipo);
                    for (int t = 0; t < 30; t++) {
                        int piano = r.I(0, 3);
                        if (a == 0 && piano == 3) continue;
                        float x = r.F(420, 1500);
                        if (comp != 4 && !Libero(s, piano, x, 60)) continue;
                        bool vicinoMobile = false;
                        for (auto& m : s.mobili) if (m.piano == piano && std::fabs(m.x - x) < 170) vicinoMobile = true;
                        if (s.nucleo && piano == 3 && std::fabs(s.nucleoX - x) < 220) vicinoMobile = true;
                        if (vicinoMobile) continue;
                        // il tratto di pavimento dove si muove
                        float mn = MURO + 40, mx = 1920 - MURO - 40;
                        if (comp != 4)
                            for (auto& p : s.pozzi) if (piano >= p.alto) {
                                if (p.x < x) mn = std::max(mn, p.x + LIFT_W / 2 + 70); else mx = std::min(mx, p.x - LIFT_W / 2 - 70);
                            }
                        if (mx - mn < 160) continue;
                        s.robot.push_back({ x, piano, tipo, r.P(0.5f) ? 1 : -1, mn, mx });
                        break;
                    }
                }
            }
        }
        // cosa c'e' nei mobili: i frammenti prima, poi il resto
        int nm = id;
        contenuto.assign(nm, VUOTO);
        frammentiTot = std::max(1, std::min(8, IntDi(sj, "frammenti", 3)));
        frammentiTot = std::min(frammentiTot, std::max(1, nm));
        Caso q; q.Semina(MescolaSeme(seme, (uint64_t)settore * 31 + 7));
        std::vector<int> ordine(nm);
        for (int i = 0; i < nm; i++) ordine[i] = i;
        for (int i = nm - 1; i > 0; i--) std::swap(ordine[i], ordine[q.I(0, i)]);
        for (int i = 0; i < nm; i++) {
            if (i < frammentiTot) { contenuto[ordine[i]] = FRAMMENTO; continue; }
            float u = q.F();
            float pc = NumDi(Gen(), "probCronometro", 0.16f), pi = NumDi(Gen(), "probImpulso", 0.14f), pd = NumDi(Gen(), "probDocumenti", 0.25f);
            contenuto[ordine[i]] = u < pc ? CRONOMETRO : u < pc + pi ? IMPULSO : u < pc + pi + pd ? DOCUMENTI : VUOTO;
        }
        if (nm == 0) frammentiTot = 0;
        progresso.assign(nm, 0.0f);
        perquisito.assign(nm, 0);
        visitata.assign(n, 0);
        lifts.assign(n, {});
        for (int a = 0; a < n; a++)
            for (size_t k = 0; k < stanze[a].pozzi.size(); k++) lifts[a].push_back({ stanze[a].liftIniziale[k], stanze[a].liftIniziale[k], false });
        frammenti = 0;
    }
    std::vector<int> Distanze(int da) const {
        std::vector<int> d(stanze.size(), 1 << 20);
        std::deque<int> c = { da };
        d[da] = 0;
        while (!c.empty()) {
            int a = c.front(); c.pop_front();
            for (auto& u : stanze[a].uscite) if (u.dest >= 0 && u.dest < (int)stanze.size() && d[u.dest] > d[a] + 1) { d[u.dest] = d[a] + 1; c.push_back(u.dest); }
        }
        return d;
    }

    // ======================= PARTITA =======================
    void Nuova(uint64_t s, int g) override {
        seme = s; giocatore = g;
        caso.Semina(s ^ 0x11ce5ull);
        regista = Regista{};
        settore = 0; punteggio = 0; tempo = 0;
        finito = vinto = false; puntiDiControllo = 0;
        impulsi = IntDi(Gen(), "impulsi", 1);
        part.v.clear(); testi.clear();
        LeggiRecord();
        IniziaSettore();
        sottoScritta = TestoDi(Gen(), "missione", "OBERON-9 sta per spegnere la citta': ritrova il codice!");
    }
    void LeggiRecord() { std::ifstream f(FileAccanto(".record")); record = 0; if (f) f >> record; }
    void ScriviRecord() { if (punteggio <= record) return; record = punteggio; std::ofstream f(FileAccanto(".record")); if (f) f << record; }

    void IniziaSettore() {
        GeneraSettore();
        tempoRim = (float)std::max(30, IntDi(Sett(), "tempo", 300));
        codice = false; tFineSettore = -1; cercando = -1;
        EntraStanza(0, 180, FY[3], 1);
        scritta = "SETTORE " + std::to_string(settore + 1);
        sottoScritta = NomeSettore(settore) + "  -  trova " + std::to_string(frammentiTot) + (frammentiTot == 1 ? " frammento" : " frammenti") + " del codice";
        tScritta = 3.0f;
        Suona("li_settore", 0.8f);
        SuonaMusica(BranoDi(TestoDi(Sett(), "musica", std::string("Lince - ") + NOMI_SETTORI[settore % 6])));
        puntiDiControllo++;
    }
    void EntraStanza(int s, float x, float y, int d) {
        stanza = std::max(0, std::min((int)stanze.size() - 1, s));
        visitata[stanza] = 1;
        px = x; py = y; vx = 0; vy = 0; dir = d; aTerra = true; capriola = false; angolo = 0; suLift = -1; cercando = -1;
        tInvuln = std::max(tInvuln, 1.5f);
        robot.clear(); scariche.clear(); schegge.clear();
        for (auto& r : stanze[stanza].robot) {
            RobotVivo v;
            v.x = r.x; v.piano = r.piano; v.tipo = r.tipo; v.dir = r.dir; v.min = r.min; v.max = r.max;
            int comp = ComportamentoRobot(r.tipo);
            v.baseY = FY[r.piano];
            v.y = v.baseY;
            v.t = r.x * 0.013f;
            v.tGira = 1.5f + std::fmod(r.x, 1.7f);
            if (comp == 4) v.y = v.baseY - 120;
            robot.push_back(v);
        }
        // se l'agente arriva in piedi su un ascensore, l'ascensore e' li'
        const Stanza& st = stanze[stanza];
        for (size_t k = 0; k < st.pozzi.size(); k++)
            if (std::fabs(px - st.pozzi[k].x) < LIFT_W / 2 && st.pozzi[k].alto <= Piano(py)) { lifts[stanza][k].y = lifts[stanza][k].dest = py; lifts[stanza][k].fuori = false; suLift = (int)k; }
    }
    static int Piano(float y) { int b = 0; float d = 1e9f; for (int f = 0; f < 4; f++) if (std::fabs(y - FY[f]) < d) { d = std::fabs(y - FY[f]); b = f; } return b; }
    bool PianoEsatto(float y, int& f) const { for (int k = 0; k < 4; k++) if (std::fabs(y - FY[k]) < 0.5f) { f = k; return true; } return false; }

    // y della superficie su cui si appoggia chi e' in x e scende da y0 a y1 (o 1e9 se nessuna)
    float Appoggio(float x, float y0, float y1, int& lift) const {
        const Stanza& st = stanze[stanza];
        float best = 1e9f; lift = -1;
        for (int f = 0; f < 4; f++) {
            float s = FY[f];
            if (s < y0 - 0.5f || s > y1) continue;
            bool buco = false;
            if (f < 3) for (auto& p : st.pozzi) if (f >= p.alto && std::fabs(x - p.x) < LIFT_W / 2 - 8) buco = true;
            if (!buco && s < best) best = s;
        }
        for (size_t k = 0; k < st.pozzi.size(); k++) {
            const Lift& l = lifts[stanza][k];
            if (std::fabs(x - st.pozzi[k].x) < LIFT_W / 2 && l.y >= y0 - 0.5f && l.y <= y1 && l.y < best + 0.01f) { best = l.y; lift = (int)k; }
        }
        return best;
    }
    bool LiftFermo(int s, int k) const { return std::fabs(lifts[s][k].y - lifts[s][k].dest) < 0.01f && !lifts[s][k].fuori; }

    void Punti(int p, Vector2 dove, Color c) {
        punteggio += p;
        if (p > 0) testi.push_back({ dove, "+" + std::to_string(p), 1.0f, c });
    }
    void Colpita(float daX) {
        if (tInvuln > 0 || codice || tFineSettore >= 0) return;
        float pen = NumDi(Gen(), "penalita", 15);
        tempoRim -= pen;
        regista.VitaPersa();
        tInvuln = 2.2f; tColpito = 0.6f; tLampo = 0.35f; tScosse = 0.4f;
        cercando = -1;
        if (suLift < 0) { vx = (px < daX ? -1 : 1) * 380.0f; vy = -420; aTerra = false; capriola = false; }
        testi.push_back({ { px, py - 190 }, "-" + std::to_string((int)pen) + " s", 1.4f, Hex(0xff5a5a) });
        part.Esplosione({ px, py - 80 }, Hex(0x7af6ff), 26, 420, 5, 0.6f);
        Suona("li_colpito"); Spargi({ px, py - 80 }, 8, 1, Hex(0x8af4ff), 360);
    }

    bool levSu = false, levGiu = false, levSx = false, levDx = false;   // levetta del joypad: "appena spinta"
    void Aggiorna(float dt, const Pad& padOrig) override {
        Pad pad = padOrig;
        bool su = pad.y < -0.6f, giu = pad.y > 0.6f, sx = pad.x < -0.6f, dx = pad.x > 0.6f;
        pad.suP = pad.suP || (su && !levSu); pad.giuP = pad.giuP || (giu && !levGiu);
        pad.sxP = pad.sxP || (sx && !levSx); pad.dxP = pad.dxP || (dx && !levDx);
        levSu = su; levGiu = giu; levSx = sx; levDx = dx;
        tempo += dt;
        tAnim += dt;
        part.Aggiorna(dt); AggiornaSchegge(dt);
        for (auto& t : testi) { t.vita -= dt; t.p.y -= 50 * dt; }
        testi.erase(std::remove_if(testi.begin(), testi.end(), [](const Testo& t) { return t.vita <= 0; }), testi.end());
        tScritta -= dt; tLampo -= dt; tScosse -= dt;
        if (finito) return;
        Stanza& st = stanze[stanza];

        // --- fine del settore (dopo il codice) ---
        if (tFineSettore >= 0) {
            tFineSettore -= dt;
            if (tFineSettore < 0) {
                if (settore + 1 >= NSettori()) {
                    finito = vinto = true; ScriviRecord();
                    scritta = TestoDi(Gen(), "fine", "OBERON-9 E' SPENTO!"); sottoScritta = "Missione compiuta: punteggio " + std::to_string(punteggio); tScritta = 99;
                    return;
                }
                settore++;
                IniziaSettore();
            }
            return;
        }

        // --- il tempo ---
        tempoRim -= dt;
        if (tempoRim < 30 && tempoRim > 0) { tTic -= dt; if (tTic <= 0) { Suona("li_tic", 0.6f); tTic = 1.0f; } }
        if (tempoRim <= 0) {
            tempoRim = 0; finito = true; ScriviRecord();
            scritta = "TEMPO SCADUTO"; sottoScritta = "OBERON-9 ha vinto questa volta.  Punteggio " + std::to_string(punteggio); tScritta = 99;
            return;
        }

        // --- il codice da ricomporre ---
        if (codice) { AggiornaCodice(dt, pad); return; }

        tInvuln -= dt; tColpito -= dt;
        if (tImpulso > 0) tImpulso -= dt;
        if (pad.bombaP && impulsi > 0 && tImpulso <= 0) {
            impulsi--;
            tImpulso = 0.6f;
            float dur = NumDi(Gen(), "durataImpulso", 8);
            for (auto& r : robot) { r.tStun = dur; r.tCarica = 0; r.tCaccia = 0; Spargi({ r.x, ComportamentoRobot(r.tipo) == 4 ? r.y : r.y - 50 }, 7, 0, Hex(0xb8c0d0), 380); }
            scariche.clear();
            part.Esplosione({ px, py - 80 }, Hex(0x9af0ff), 60, 900, 6, 0.8f);
            Suona("li_impulso");
            testi.push_back({ { px, py - 200 }, "IMPULSO!", 1.2f, Hex(0x9af0ff) });
        }

        // --- ascensori ---
        for (size_t k = 0; k < st.pozzi.size(); k++) {
            Lift& l = lifts[stanza][k];
            if (std::fabs(l.y - l.dest) > 0.01f) {
                float d = l.dest - l.y, passo = VEL_LIFT * dt;
                l.y = std::fabs(d) <= passo ? l.dest : l.y + (d > 0 ? passo : -passo);
                if (suLift == (int)k) { py = l.y; vy = 0; }
            }
            if (l.fuori && std::fabs(l.y - l.dest) < 0.01f && suLift == (int)k) {
                // l'ascensore porta l'agente nella stanza sopra o sotto
                bool sopra = l.dest < FY[0];
                int dest = stanza + (sopra ? -colonne : colonne);
                l.fuori = false; l.y = l.dest = sopra ? FY[0] : FY[3];
                float x = st.pozzi[k].x;
                if (dest >= 0 && dest < (int)stanze.size()) {
                    lifts[dest][0].y = lifts[dest][0].dest = sopra ? FY[3] : FY[0];
                    EntraStanza(dest, x, sopra ? FY[3] : FY[0], dir);
                    Suona("li_porta", 0.5f);
                }
                return;
            }
        }

        // --- l'agente ---
        bool fermoSuLift = suLift >= 0 && LiftFermo(stanza, suLift);
        bool inMovimentoSuLift = suLift >= 0 && !fermoSuLift;
        float vel = NumDi(Gen(), "velocita", 430);
        if (aTerra && !inMovimentoSuLift && tColpito <= 0) {
            float ix = std::fabs(pad.x) > 0.25f ? (pad.x > 0 ? 1.0f : -1.0f) : 0.0f;
            bool cerca = (pad.su || pad.y < -0.6f) && ix == 0;
            if (ix != 0) dir = ix > 0 ? 1 : -1;
            vx = ix * vel;
            // salto: capriola se corre, saltello se e' ferma
            if (pad.fuocoP || pad.saltoP || pad.clicP) {
                autoSalti++;
                float h = NumDi(Gen(), "altezzaSalto", 135), T = 0.72f;
                float g = 8 * h / (T * T);
                vy = -g * T / 2;
                aTerra = false;
                capriola = ix != 0;
                vx = capriola ? dir * NumDi(Gen(), "salto", 560) : 0;
                angolo = 0;
                suLift = -1; cercando = -1;
                Suona("li_salto", 0.6f, Vis(0.95f, 1.05f));
            } else {
                // perquisire un mobile, chiamare o usare l'ascensore, la console del Nucleo
                int f = -1;
                bool suPiano = PianoEsatto(py, f);
                cercando = -1;
                if (cerca && suPiano && suLift < 0) {
                    for (auto& m : st.mobili) {
                        if (m.piano != f || perquisito[m.id]) continue;
                        if (std::fabs(px - m.x) < MOB_W[FormaMobile(m.tipo)] / 2 + 10) { cercando = m.id; break; }
                    }
                    if (cercando >= 0) Perquisisci(cercando, dt);
                }
                if (st.nucleo && suPiano && f == 3 && std::fabs(px - st.nucleoX) < 130 && pad.suP) {
                    if (frammenti >= frammentiTot) ApriCodice();
                    else if (pad.suP) testi.push_back({ { st.nucleoX, FY[3] - 215 }, "Servono ancora " + std::to_string(frammentiTot - frammenti) + " frammenti", 1.6f, Hex(0xffd070) });
                }
                bool vuoleSu = pad.suP || (pad.y < -0.6f && cercando < 0 && !st.nucleo), vuoleGiu = pad.giuP || pad.y > 0.6f;
                if (fermoSuLift && suPiano && cercando < 0) {
                    const Pozzo& pz = st.pozzi[suLift];
                    Lift& l = lifts[stanza][suLift];
                    if (vuoleSu) {
                        if (f > pz.alto) { l.dest = FY[f - 1]; Suona("li_ascensore", 0.5f); }
                        else if (f == 0 && pz.su) { l.dest = FY[0] - 400; l.fuori = true; Suona("li_ascensore", 0.5f); }
                    } else if (vuoleGiu) {
                        if (f < 3) { l.dest = FY[f + 1]; Suona("li_ascensore", 0.5f); }
                        else if (pz.giu) { l.dest = FY[3] + 400; l.fuori = true; Suona("li_ascensore", 0.5f); }
                    }
                    if (std::fabs(l.dest - l.y) > 0.01f) vx = 0, px += (pz.x - px) * std::min(1.0f, dt * 10);
                } else if (suLift < 0 && suPiano && cercando < 0 && (pad.suP || pad.giuP)) {
                    // chiama l'ascensore vicino
                    for (size_t k = 0; k < st.pozzi.size(); k++) {
                        const Pozzo& pz = st.pozzi[k];
                        if (f < pz.alto || std::fabs(px - pz.x) > LIFT_W / 2 + 170) continue;
                        Lift& l = lifts[stanza][k];
                        if (std::fabs(l.y - FY[f]) > 0.5f && LiftFermo(stanza, (int)k)) { l.dest = FY[f]; Suona("li_ascensore", 0.4f, 1.2f); }
                    }
                }
            }
            if (vx != 0 && cercando < 0) { tPasso -= dt; if (tPasso <= 0) { Suona("li_passo", 0.35f, Vis(0.9f, 1.1f)); tPasso = 0.27f; } }
        } else if (inMovimentoSuLift) {
            vx = 0;
            cercando = -1;
        }
        if (!aTerra) {
            float h = NumDi(Gen(), "altezzaSalto", 135), T = 0.72f;
            vy += 8 * h / (T * T) * dt;
            vy = std::min(vy, 1500.0f);
            if (capriola) angolo += dir * 360.0f / T * dt;
            // in aria si corregge un poco la direzione (solo nei saltelli)
            if (!capriola && tColpito <= 0 && std::fabs(pad.x) > 0.25f) vx += (pad.x * vel * 0.7f - vx) * std::min(1.0f, dt * 6);
        }
        // movimento orizzontale e muri (le porte sono aperture nei muri)
        float nx = px + vx * dt;
        float limS = MURO + PL_W / 2, limD = 1920 - MURO - PL_W / 2;
        auto PortaAperta = [&](int lato) { int d = st.porta[lato]; return d >= 0 && py <= FY[d] + 1 && py > FY[d] - 230; };
        if (nx < limS && !PortaAperta(0)) { nx = limS; if (!aTerra) vx = 0; }
        if (nx > limD && !PortaAperta(1)) { nx = limD; if (!aTerra) vx = 0; }
        px = nx;
        if (suLift >= 0 && std::fabs(px - st.pozzi[suLift].x) > LIFT_W / 2) suLift = -1;
        // verticale
        if (suLift >= 0 && aTerra) { py = lifts[stanza][suLift].y; }
        else {
            float y0 = py, y1 = py + vy * dt;
            if (aTerra) y1 = py + 2;   // controlla che sotto ci sia ancora il pavimento
            int lf;
            float s = (aTerra || vy >= 0) ? Appoggio(px, y0, y1, lf) : 1e9f;
            if (s < 1e8f) {
                if (!aTerra) { Suona("li_atterra", 0.45f); Avvisa(px, Piano(s), 460, 1.4f); part.Esplosione({ px, s }, ConAlfa(WHITE, 0.6f), 8, 120, 3, 0.3f); }
                py = s; vy = 0; aTerra = true; capriola = false; angolo = 0; suLift = lf;
            } else {
                if (aTerra) { aTerra = false; capriola = false; vy = 0; }
                py = y1;
            }
        }
        if (py > 1200) { py = FY[3]; aTerra = true; }   // sicurezza
        // porte: si passa nella stanza accanto
        if (px < 8 && st.porta[0] >= 0 && stanza % colonne > 0) { int d = st.porta[0]; EntraStanza(stanza - 1, 1920 - 40, FY[d], -1); Suona("li_porta", 0.5f); return; }
        if (px > 1912 && st.porta[1] >= 0 && stanza % colonne < colonne - 1) { int d = st.porta[1]; EntraStanza(stanza + 1, 40, FY[d], 1); Suona("li_porta", 0.5f); return; }
        px = std::max(4.0f, std::min(1916.0f, px));

        // --- robot ---
        AggiornaRobot(dt);
        regista.Osserva(dt, px / 1920, py / 1080, false);
        if (punteggio > record) record = punteggio;
    }

    void Perquisisci(int id, float dt) {
        float durata = NumDi(MobJ(tipoMobile[id]), "tempo", MOB_T[FormaMobile(tipoMobile[id])]);
        progresso[id] += dt;
        tCercaSuono -= dt;
        if (tCercaSuono <= 0) { Suona("li_cerca", 0.4f, Vis(0.85f, 1.2f)); tCercaSuono = 0.22f; Spargi({ px + dir * 20.0f, py - 90 }, 1, 2, Vis() < 0.7f ? Hex(0xf4f0e2) : Hex(0xd8e8f4), 230); }
        if (progresso[id] < durata) return;
        perquisito[id] = 1; cercando = -1;
        const Mobile* m = nullptr;
        for (auto& mm : stanze[stanza].mobili) if (mm.id == id) m = &mm;
        Vector2 dove = { m ? m->x : px, (m ? FY[m->piano] - MOB_H[FormaMobile(m->tipo)] : py - 200) - 30 };
        switch (contenuto[id]) {
            case FRAMMENTO:
                frammenti++;
                Punti(1000, { dove.x, dove.y - 40 }, Hex(0x7af6ff));
                testi.push_back({ dove, "FRAMMENTO " + std::to_string(frammenti) + "/" + std::to_string(frammentiTot), 2.0f, Hex(0x9af8ff) });
                part.Esplosione(dove, Hex(0x7af6ff), 40, 500, 5, 0.9f);
                Suona("li_frammento");
                if (frammenti >= frammentiTot) { scritta = "CODICE COMPLETO"; sottoScritta = "Vai nella Sala del Nucleo e ricomponilo"; tScritta = 2.6f; }
                regista.Bersaglio();
                puntiDiControllo++;   // salvataggio automatico
                break;
            case CRONOMETRO: {
                float b = NumDi(Gen(), "bonusTempo", 45);
                tempoRim += b;
                Punti(100, { dove.x, dove.y - 40 }, Hex(0xffe07a));
                testi.push_back({ dove, "+" + std::to_string((int)b) + " SECONDI", 1.6f, Hex(0xffe07a) });
                Suona("li_trovato");
                break;
            }
            case IMPULSO:
                impulsi++;
                Punti(100, { dove.x, dove.y - 40 }, Hex(0x9af0ff));
                testi.push_back({ dove, "IMPULSO", 1.6f, Hex(0x9af0ff) });
                Suona("li_trovato");
                break;
            case DOCUMENTI:
                Punti(250, dove, Hex(0xffffff));
                testi.push_back({ { dove.x, dove.y - 40 }, "DOCUMENTI SEGRETI", 1.4f, Hex(0xd8e0ff) });
                Suona("li_trovato", 0.7f, 0.8f);
                break;
            default:
                Punti(50, dove, Hex(0xa0a8c0));
                testi.push_back({ { dove.x, dove.y - 40 }, "VUOTO", 1.0f, Hex(0xa0a8c0) });
                Suona("li_vuoto", 0.6f);
                break;
        }
    }

    // --- i robot della stanza ---
    float Astuzia() const { return std::max(0.0f, std::min(1.0f, NumDi(Gen(), "astuzia", 0.6f) * (0.55f + 0.12f * settore))); }
    void Avvisa(float x, int piano, float raggio, float quanto) {      // un rumore o un allarme: i robot del piano vanno a vedere
        const float a = Astuzia(); if (a <= 0) return;
        for (auto& r : robot) if (r.tStun <= 0 && r.piano == piano && std::fabs(r.x - x) < raggio * (0.5f + a)) { r.xCaccia = x; r.tCaccia = std::max(r.tCaccia, quanto * (0.6f + a)); }
    }
    std::vector<Scheggia> schegge;
    void Spargi(Vector2 p, int n, int tipo, Color c, float forza) { for (int i = 0; i < n && schegge.size() < 160; i++) schegge.push_back({ { p.x + Vis(-12, 12), p.y + Vis(-12, 12) }, { Vis(-1, 1) * forza, Vis(-1.3f, -0.2f) * forza }, Vis(0, 360), Vis(-600, 600), Vis(1.2f, 2.6f), tipo == 2 ? Vis(9, 14) : Vis(4, 8), tipo, c }); }
    void AggiornaSchegge(float dt) {
        for (auto& s : schegge) { s.vita -= dt; s.v.y += (s.tipo == 2 ? 420 : 1700) * dt; if (s.tipo == 2) { s.v.x += (std::sin(s.vita * 6 + s.r) * 160 - s.v.x * 1.6f) * dt; s.v.y = std::min(s.v.y, 120.0f); } float y0 = s.p.y; s.p.x += s.v.x * dt; s.p.y += s.v.y * dt; s.ang += s.gira * dt; if (s.p.x < MURO + 4 || s.p.x > 1916 - MURO) { s.v.x *= -0.6f; s.p.x = std::max(MURO + 4.0f, std::min(1916.0f - MURO, s.p.x)); } int l; float y = s.v.y > 0 ? Appoggio(s.p.x, y0 + 4, s.p.y + 4, l) : 1e9f; if (y < 1e8f) { s.p.y = y - 4; s.v.y *= s.tipo == 2 ? 0 : -0.45f; s.v.x *= 0.65f; s.gira *= s.tipo == 2 ? 0 : 0.55f; if (std::fabs(s.v.y) < 60) { s.v.y = 0; s.gira = 0; } } }
        schegge.erase(std::remove_if(schegge.begin(), schegge.end(), [](const Scheggia& s) { return s.vita <= 0 || s.p.y > 1120; }), schegge.end());
    }
    void DisegnaSchegge() const {
        for (auto& s : schegge) { float a = std::min(1.0f, s.vita * 2.5f), c = std::cos(s.ang * DEG2RAD), q = std::sin(s.ang * DEG2RAD); if (s.tipo == 2) { DrawRectanglePro({ s.p.x, s.p.y, s.r, s.r * (0.35f + 0.65f * std::fabs(c)) }, { s.r / 2, s.r / 2 }, s.ang, ConAlfa(s.c, a)); continue; } if (s.tipo == 0) { DrawPoly(s.p, 6, s.r, s.ang, ConAlfa(::Mescola(s.c, BLACK, 0.4f), a)); DrawPoly({ s.p.x - 0.8f, s.p.y - 0.8f }, 6, s.r * 0.75f, s.ang, ConAlfa(s.c, a)); DrawCircleV(s.p, s.r * 0.3f, ConAlfa(BLACK, a * 0.7f)); continue; } Vector2 v[3] = { { s.p.x + c * s.r, s.p.y + q * s.r }, { s.p.x - q * s.r * 0.6f, s.p.y + c * s.r * 0.6f }, { s.p.x - c * s.r * 0.5f, s.p.y - q * s.r }  }; DrawTriangle(v[0], v[1], v[2], ConAlfa(s.c, a)); DrawTriangle(v[0], v[2], v[1], ConAlfa(s.c, a)); }
    }
    void AggiornaRobot(float dt) {
        const float furbo = Astuzia();
        float sfida = regista.sfida * NumDi(Sett(), "velocitaRobot", 1.0f);
        int fAg = -1;
        bool agSulPiano = aTerra && PianoEsatto(py, fAg);
        float tuckH = capriola ? PL_HT : PL_H;
        Rectangle ag = { px - PL_W / 2 + 6, py - tuckH + 10, PL_W - 12, tuckH - 10 };
        for (auto& r : robot) {
            r.t += dt;
            int comp = ComportamentoRobot(r.tipo);
            float v = NumDi(RobJ(r.tipo), "velocita", 150) * sfida;
            float vista = NumDi(RobJ(r.tipo), "vista", 600);
            if (r.tStun > 0) {
                r.tStun -= dt;
                if (comp == 4) r.y += (r.baseY - 40 - r.y) * std::min(1.0f, dt * 3);
                if (Vis() < dt * 6) part.Aggiungi({ { r.x + Vis(-30, 30), r.y - Vis(10, ROB_H[comp]) }, { Vis(-60, 60), Vis(-120, -20) }, 0.3f, 0.3f, 3, Hex(0x9af0ff) });
                continue;
            }
            bool vede = agSulPiano && fAg == r.piano && std::fabs(px - r.x) < vista && tInvuln <= 0;
            bool davanti = vede && (px - r.x) * r.dir > 0;
            bool eraAllarme = r.allarme;
            r.tCaccia -= dt;
            if (comp == 1 && davanti && r.tRicarica < 1.0f && r.tCarica < 0.05f) Avvisa(px, r.piano, 2000, 2.0f);      // la vedetta avverte gli altri
            switch (comp) {
                case 0:   // pattuglia
                    r.allarme = r.tCaccia > 0;
                    if (r.allarme) {      // va a controllare, poi si guarda intorno
                        float d = std::max(r.min, std::min(r.max, r.xCaccia)) - r.x;
                        if (std::fabs(d) > 12) { r.dir = d > 0 ? 1 : -1; r.x += r.dir * v * (1.1f + 0.5f * furbo) * dt; r.tPausa = 0; }
                        else { r.tPausa -= dt; if (r.tPausa <= -0.6f) { r.dir = -r.dir; r.tPausa = 0; } r.tCaccia -= dt; }
                        break;
                    }
                    if (r.tPausa > 0) { r.tPausa -= dt; break; }
                    r.x += r.dir * v * dt;
                    if (r.x < r.min) { r.x = r.min; r.dir = 1; }
                    if (r.x > r.max) { r.x = r.max; r.dir = -1; }
                    if (caso.P(dt * 0.25f)) r.tPausa = caso.F(0.4f, 1.4f);
                    break;
                case 1:   // sentinella: si gira, carica e spara
                    r.tGira -= dt;
                    if (r.tGira <= 0 && r.tCarica <= 0) { r.dir = -r.dir; r.tGira = caso.F(1.8f, 3.6f) / std::max(0.5f, sfida); }
                    r.tRicarica -= dt;
                    r.allarme = davanti;
                    if (r.tCaccia > 0 && !davanti && r.tCarica <= 0 && (r.xCaccia - r.x) * r.dir < 0) { r.dir = -r.dir; r.tGira = 1.6f; r.tCaccia = 0; }
                    if (davanti && r.tRicarica <= 0) {
                        r.tCarica += dt;
                        if (r.tCarica > 0.7f / std::max(0.6f, sfida)) {
                            scariche.push_back({ { r.x + r.dir * 40, FY[r.piano] - 62 }, r.dir * 900.0f * std::max(0.7f, sfida), 3 });
                            r.tCarica = 0; r.tRicarica = 1.7f / std::max(0.6f, sfida);
                            Suona("li_scarica", 0.6f);
                        }
                    } else r.tCarica = std::max(0.0f, r.tCarica - dt);
                    break;
                case 2:   // segugio: pattuglia, poi insegue chi vede
                    if (vede) { r.xCaccia = px; r.tCaccia = 2.6f * furbo; }      // se la perde di vista fiuta l'ultimo posto
                    r.allarme = vede || r.tCaccia > 0;
                    if (vede) r.dir = px > r.x ? 1 : -1; else if (r.tCaccia > 0) { if (std::fabs(r.xCaccia - r.x) > 10) r.dir = r.xCaccia > r.x ? 1 : -1; else r.tCaccia = 0; }
                    r.x += r.dir * v * (vede ? 2.2f : r.allarme ? 1.5f : 1.0f) * dt;
                    if (r.x < r.min) { r.x = r.min; r.dir = vede ? r.dir : 1; }
                    if (r.x > r.max) { r.x = r.max; r.dir = vede ? r.dir : -1; }
                    break;
                case 3:   // grillo: salta qua e la'
                    r.allarme = vede && std::fabs(px - r.x) < 500;
                    if (r.aTerra) {
                        r.tPausa -= dt;
                        if (r.tPausa <= 0) {
                            if (r.allarme) r.dir = px > r.x ? 1 : -1;
                            r.vy = -caso.F(560, 760); r.vx = r.dir * v * caso.F(1.2f, 1.8f); r.aTerra = false;
                            if (r.allarme && caso.F() < furbo) { float tv = -2 * r.vy / 1900, meta = px + vx * tv * 0.5f; r.vx = std::max(-v * 2.2f, std::min(v * 2.2f, (meta - r.x) / tv)); if (std::fabs(r.vx) > 20) r.dir = r.vx > 0 ? 1 : -1; }      // salta dove l'agente sta per arrivare
                            if (std::fabs(px - r.x) < 900) Suona("li_salto_robot", 0.35f);
                        }
                    } else {
                        r.vy += 1900 * dt;
                        r.x += r.vx * dt; r.y += r.vy * dt;
                        if (r.x < r.min) { r.x = r.min; r.vx = -r.vx; r.dir = 1; }
                        if (r.x > r.max) { r.x = r.max; r.vx = -r.vx; r.dir = -1; }
                        if (r.y >= r.baseY) { r.y = r.baseY; r.aTerra = true; r.tPausa = caso.F(0.3f, 0.9f) / std::max(0.6f, sfida); }
                    }
                    break;
                default:   // drone: vola avanti e indietro e sale e scende
                    r.allarme = vede && furbo > 0.3f && std::fabs(px - r.x) < 420;
                    if (r.tCaccia > 0 && std::fabs(r.xCaccia - r.x) > 60) r.dir = r.xCaccia > r.x ? 1 : -1;
                    r.x += r.dir * v * (r.tCaccia > 0 ? 1.25f : 1.0f) * dt;
                    if (r.x < r.min) { r.x = r.min; r.dir = 1; r.tCaccia = 0; }
                    if (r.x > r.max) { r.x = r.max; r.dir = -1; r.tCaccia = 0; }
                    r.y = r.baseY - 35 - (0.5f + 0.5f * std::sin(r.t * 2.4f)) * 170;
                    break;
            }
            if (r.allarme && !eraAllarme) Suona("li_allarme", 0.45f);
            // tocca l'agente?
            float w = ROB_W[comp], h = ROB_HB[comp];
            Rectangle rb = comp == 4 ? Rectangle{ r.x - w / 2 + 8, r.y - h / 2, w - 16, h } : Rectangle{ r.x - w / 2 + 10, r.y - h, w - 20, h };
            if (CheckCollisionRecs(ag, rb)) Colpita(r.x);
        }
        for (auto& s : scariche) {
            s.p.x += s.vx * dt; s.vita -= dt;
            if (CheckCollisionPointRec(s.p, ag)) { s.vita = 0; Colpita(s.p.x - s.vx); }
            if (s.p.x < MURO || s.p.x > 1920 - MURO) s.vita = 0;
        }
        scariche.erase(std::remove_if(scariche.begin(), scariche.end(), [](const Scarica& s) { return s.vita <= 0; }), scariche.end());
    }

    // --- il codice: anelli da riallineare (ogni anello trascina anche i vicini) ---
    void ApriCodice() {
        codice = true; sel = 0; tCodice = 0;
        int n = std::max(2, frammentiTot);
        anelli.assign(n, 0); resto.assign(n, 0);
        for (int i = 0; i < n; i++) {
            int k = caso.I(0, 3);
            for (int q = 0; q < k; q++) Ruota(i);
            resto[i] = (4 - k) % 4;
        }
        bool risolto = true;
        for (int a : anelli) if (a) risolto = false;
        if (risolto) { Ruota(0); resto[0] = 3; }
        SuonaMusica(BranoDi(TestoDi(Gen(), "musicaCodice", "Lince - Decrittazione")));
    }
    void Ruota(int i) {
        for (int d = -1; d <= 1; d++) { int j = i + d; if (j >= 0 && j < (int)anelli.size()) anelli[j] = (anelli[j] + 1) % 4; }
    }
    void AggiornaCodice(float dt, const Pad& pad) {
        tCodice += dt;
        int n = (int)anelli.size();
        if (pad.sxP) sel = (sel + n - 1) % n;
        if (pad.dxP) sel = (sel + 1) % n;
        bool ruota = pad.suP || pad.fuocoP;
        if (pad.clicP) {
            for (int i = 0; i < n; i++) {
                Vector2 c = CentroAnello(i);
                if (Vector2Distance(pad.mouse, c) < 90) { sel = i; ruota = true; }
            }
        }
        if (ruota) {
            Ruota(sel); resto[sel] = (resto[sel] + 3) % 4;
            Suona("li_anello", 0.6f, 1 + sel * 0.05f);
            bool ok = true;
            for (int a : anelli) if (a) ok = false;
            if (ok) {
                codice = false;
                int bonus = 2000 + (int)tempoRim * 5;
                Punti(bonus, { 960, 520 }, Hex(0xffe07a));
                regista.TappaFinita(tempo, 300);
                scritta = "CODICE RICOMPOSTO!"; sottoScritta = "Settore " + std::to_string(settore + 1) + " liberato  -  bonus " + std::to_string(bonus); tScritta = 3.2f;
                Suona("li_codice");
                part.Esplosione({ stanze[stanza].nucleoX, FY[3] - 180 }, Hex(0xc870ff), 90, 900, 7, 1.2f);
                tFineSettore = 3.4f;
            }
        }
        if (pad.giuP) { codice = false; SuonaMusica(BranoDi(TestoDi(Sett(), "musica", std::string("Lince - ") + NOMI_SETTORI[settore % 6]))); }
    }
    Vector2 CentroAnello(int i) const {
        int n = (int)anelli.size();
        float passo = std::min(200.0f, 1500.0f / n);
        return { 960 - (n - 1) * passo / 2 + i * passo, 560 };
    }

    // ======================= PILOTA AUTOMATICO =======================
    Pad Automatico() override {
        Pad p;
        autoTic++;
        bool impulso = autoTic % 2 == 0;
        if (tFineSettore >= 0 || finito) return p;
        if (codice) {
            int n = (int)resto.size();
            int bersaglio = -1;
            for (int i = 0; i < n; i++) if (resto[i] > 0) { bersaglio = i; break; }
            if (bersaglio < 0 || autoTic % 8 != 0) return p;
            if (bersaglio < sel) p.sxP = true; else if (bersaglio > sel) p.dxP = true; else p.suP = true;
            return p;
        }
        const Stanza& st = stanze[stanza];
        // obiettivo: il mobile non perquisito piu' vicino, oppure la console del Nucleo
        int gS = -1, gP = 3, gId = -1; float gX = 960; bool console = false;
        std::vector<int> dist = Distanze(stanza);
        if (frammenti >= frammentiTot) { gS = stanzaNucleo; gP = 3; gX = stanze[stanzaNucleo].nucleoX; console = true; }
        else {
            float best = 1e18f;
            int fAg = Piano(py);
            // l'obiettivo scelto resta quello finche' non e' perquisito (niente indecisioni)
            for (size_t a = 0; a < stanze.size() && autoObiettivo >= 0; a++)
                for (auto& m : stanze[a].mobili)
                    if (m.id == autoObiettivo && !perquisito[m.id] && !(autoEvitati.count(m.id) && autoEvitati[m.id] > tempo)) { gS = (int)a; gP = m.piano; gX = m.x; gId = m.id; best = -1; }
            for (size_t a = 0; a < stanze.size() && best >= 0; a++)
                for (auto& m : stanze[a].mobili) {
                    if (perquisito[m.id] || (m.id == autoEvita && tAutoEvita > 0) || (autoEvitati.count(m.id) && autoEvitati[m.id] > tempo)) continue;
                    float c = dist[a] * 5000.0f + ((int)a == stanza ? std::abs(m.piano - fAg) * 700.0f + std::fabs(m.x - px) : 0);
                    if (c < best) { best = c; gS = (int)a; gP = m.piano; gX = m.x; gId = m.id; }
                }
        }
        tAutoEvita -= 1 / 60.0f;
        if (gId != autoObiettivo) { autoObiettivo = gId; autoSalti = 0; }
        if (autoSalti > (impulsi > 0 ? 8 : 5) && gId >= 0) { autoEvitati[gId] = tempo + 30; autoSalti = 0; }
        if (gS < 0 && !autoEvitati.empty()) autoEvitati.clear();
        if (gS < 0) return p;
        // dove andare in questa stanza
        int tP = gP; float tX = gX; int azione = 0;   // azione: 0 arrivare, 1 porta, 2 su in ascensore, 3 giu' in ascensore
        if (gS != stanza) {
            int bestU = -1, bd = 1 << 20;
            std::vector<int> dg = Distanze(gS);
            for (size_t u = 0; u < st.uscite.size(); u++) {
                int d = st.uscite[u].dest;
                if (d >= 0 && d < (int)dg.size() && dg[d] < bd) { bd = dg[d]; bestU = (int)u; }
            }
            if (bestU < 0) return p;
            const Uscita& u = st.uscite[bestU];
            tP = u.piano;
            if (u.verso == 0) { tX = -60; azione = 1; }
            else if (u.verso == 1) { tX = 1980; azione = 1; }
            else { tX = st.pozzi[0].x; azione = u.verso; }
        }
        // bloccata da troppo tempo? cambia obiettivo per un po'
        if (std::fabs(px - autoUltX) > 30 || stanza != autoUltStanza || cercando >= 0 || suLift >= 0) { autoFermo = 0; autoUltX = px; autoUltStanza = stanza; }
        else autoFermo += 1 / 60.0f;
        if (autoFermo > 5) {
            autoFermo = 0;
            for (auto& m : st.mobili) if (m.x == gX) { autoEvita = m.id; tAutoEvita = 12; }
            p.fuocoP = true; p.x = Vis() < 0.5f ? -1.0f : 1.0f;
            return p;
        }
        if (!aTerra) { p.x = vx > 0 ? 1.0f : vx < 0 ? -1.0f : 0.0f; if (!capriola) p.x = 0; return p; }
        int f = -1;
        bool suPiano = PianoEsatto(py, f);
        if (suLift >= 0 && !LiftFermo(stanza, suLift)) return p;
        if (!suPiano) return p;
        // impulso se un robot e' troppo vicino
        if (impulsi > 0)
            for (auto& r : robot)
                if (r.tStun <= 0 && r.piano == f && std::fabs(r.x - px) < (tInvuln > 0 || autoSalti > 3 ? 320 : 200) && ComportamentoRobot(r.tipo) != 4 && Vis() < (tInvuln > 0 || autoSalti > 3 ? 0.2f : 0.02f)) { p.bombaP = true; return p; }
        auto Cammina = [&](float x) {
            float d = x - px;
            int s = d > 0 ? 1 : -1;
            if (std::fabs(d) < 12) return;
            p.x = s * std::min(1.0f, std::fabs(d) / 40);
            if (std::fabs(d) < 40 && std::fabs(d) >= 12) p.x = s * 0.4f;
            // pericoli davanti: pozzi senza ascensore, robot, scariche
            for (size_t k = 0; k < st.pozzi.size(); k++) {
                const Pozzo& pz = st.pozzi[k];
                if (f >= 3 || f < pz.alto || std::fabs(lifts[stanza][k].y - FY[f]) < 0.5f) continue;
                float bordo = pz.x - s * LIFT_W / 2;
                float distB = (bordo - px) * s;
                if (distB > 0 && distB < 70 && std::fabs(x - pz.x) > LIFT_W / 2) { p.fuocoP = true; p.x = (float)s; }
            }
            for (auto& r : robot) {
                if (r.tStun > 0) continue;
                int comp = ComportamentoRobot(r.tipo);
                float dr = (r.x - px) * s;
                if (comp == 4) {
                    float alto = r.baseY - r.y;
                    if (r.piano == f && dr > 0 && dr < 260 && alto < 110) { p.x = 0; if (dr < 200 && alto < 60) { p.x = (float)-s; } }
                    continue;
                }
                if (r.piano != f) continue;
                if (dr > 120 && dr < 250) { p.fuocoP = true; p.x = (float)s; }
                else if (dr > 0 && dr <= 120) { p.fuocoP = true; p.x = (float)s; }
            }
            for (auto& sc : scariche) if (std::fabs(sc.p.y - (py - 62)) < 40 && (sc.p.x - px) * (sc.vx > 0 ? -1 : 1) > 0 && std::fabs(sc.p.x - px) < 260) { p.fuocoP = true; p.x = (float)s; }
        };
        if (f == tP || (suLift < 0 && azione == 1 && f == tP)) {
            if (azione == 2 || azione == 3) {
                // sull'ascensore principale e poi su o giu'
                if (suLift == 0) { if (azione == 2) p.suP = impulso; else p.giuP = impulso; return p; }
                if (std::fabs(lifts[stanza][0].y - FY[f]) > 0.5f) {
                    if (std::fabs(px - st.pozzi[0].x) > LIFT_W / 2 + 100) Cammina(st.pozzi[0].x + (px < st.pozzi[0].x ? -1 : 1) * (LIFT_W / 2 + 60));
                    else { if (LiftFermo(stanza, 0)) p.suP = impulso; }
                    return p;
                }
                Cammina(st.pozzi[0].x);
                return p;
            }
            if (console && std::fabs(px - tX) < 60) { p.suP = impulso; p.su = true; return p; }
            if (azione == 0 && std::fabs(px - tX) < 30) { p.su = true; p.y = -1; return p; }
            Cammina(tX);
            return p;
        }
        // cambiare piano: un pozzo che arriva a tutti e due i piani
        int best = -1; float bd = 1e9f;
        for (size_t k = 0; k < st.pozzi.size(); k++) {
            const Pozzo& pz = st.pozzi[k];
            if (f < pz.alto || tP < pz.alto) continue;
            float d = std::fabs(pz.x - px);
            if (d < bd) { bd = d; best = (int)k; }
        }
        if (best < 0) best = 0;
        const Pozzo& pz = st.pozzi[best];
        if (suLift == best) { if (tP < f) p.suP = impulso; else p.giuP = impulso; return p; }
        bool liftQui = std::fabs(lifts[stanza][best].y - FY[f]) < 0.5f;
        if (!liftQui) {
            // scendere: si puo' anche saltare nel pozzo
            if (tP > f && f < 3) { Cammina(pz.x); if (std::fabs(pz.x - px) < LIFT_W) p.fuocoP = false; return p; }
            float bordo = pz.x + (px < pz.x ? -1 : 1) * (LIFT_W / 2 + 60);
            if (std::fabs(px - bordo) > 50 && std::fabs(px - pz.x) > LIFT_W / 2 + 100) { Cammina(bordo); return p; }
            if (LiftFermo(stanza, best)) p.suP = impulso;
            return p;
        }
        Cammina(pz.x);
        return p;
    }

    // ======================= DISEGNO =======================
    void Disegna() override {
        const Stanza& st = stanze[stanza];
        float sx = tScosse > 0 ? Vis(-6, 6) * tScosse : 0, sy = tScosse > 0 ? Vis(-6, 6) * tScosse : 0;
        Color luce = Luce(), pav = ColS("pavimento", 0x8a98ad), muro = ColS("muro", 0x1c2b3f);
        if (!DisegnaSfondo(Sett(), 0))
            DisegnaStanza(sx, sy);
        // il numero della stanza sul muro
        Scritta(TextFormat("%c-%d", 'A' + st.r, st.c + 1), 1920 - MURO - 70, HUD + 40, 34, ConAlfa(luce, 0.35f), 0, false);

        // pozzi degli ascensori (dietro)
        for (size_t k = 0; k < st.pozzi.size(); k++) {
            const Pozzo& pz = st.pozzi[k];
            float top = pz.su ? HUD : FY[pz.alto] - 210, bot = FY[3] + (pz.giu ? 60 : 0);
            const float px0 = pz.x - LIFT_W / 2 - 6, la = LIFT_W + 12; materia::Lastra(materia::CEMENTO, { px0, top, la, bot - top }, ::Mescola(muro, BLACK, 0.35f), { px0, top }, 0.7f, 0, 0.2f); DrawRectangleGradientH((int)px0, (int)top, (int)la / 2, (int)(bot - top), Hex(0x000000, 190), Hex(0x000000, 60)); DrawRectangleGradientH((int)(px0 + la / 2), (int)top, (int)la / 2, (int)(bot - top), Hex(0x000000, 60), Hex(0x000000, 170));
            for (int lato = -1; lato <= 1; lato += 2) { float rx = pz.x + lato * (LIFT_W / 2 + 2); materia::Lastra(materia::METALLO, { rx - 8, top, 16, bot - top }, Hex(0x8a90a0), { rx, top }, 0.5f, 5); DrawRectangle((int)rx - 1, (int)top, 2, (int)(bot - top), ConAlfa(luce, 0.55f)); materia::Asta({ pz.x + lato * 46.0f, top }, { pz.x + lato * 46.0f, bot }, 7, Hex(0x6a7080)); }
            for (float y = top + 20; y < bot - 30; y += 118) { materia::Lastra(materia::METALLO, { px0 + 14, y, la - 28, 10 }, Hex(0x5a6070), { px0, y }, 0.5f, 3); Bagliore(pz.x, y + 30, 26, ConAlfa(luce, 0.16f)); }
            if (pz.su) Scritta("^", pz.x, HUD + 24, 40, ConAlfa(luce, 0.7f), 0, false);
        }
        // mobili
        for (auto& m : st.mobili) {
            int forma = FormaMobile(m.tipo);
            float w = MOB_W[forma], h = MOB_H[forma];
            float base = FY[m.piano];
            bool fatto = perquisito[m.id];
            Color tinta = fatto ? Color{ 150, 150, 165, 255 } : WHITE;
            if (!DisegnaGrafica(MobJ(m.tipo), { m.x, base - h / 2 }, h, "fermo", tempo, false, tinta))
                { float me = MezzoMobile(forma) * 100, l = me * 2; const Texture2D& q = gMobili[m.tipo]; materia::Ombra({ m.x - w / 2 - 4, base - 8, w + 8, 10 }, 0.6f, 12); DrawTexturePro(q, { 0, 0, (float)q.width, (float)q.height }, { m.x - me, base - h / 2 - me * 1.0f, l, l }, { 0, 0 }, 0, tinta); }
        }
        // console del Nucleo
        if (st.nucleo) {
            float x = st.nucleoX, b = FY[3];
            Bagliore(x, b - 200, 260, ConAlfa(Hex(0xc870ff), 0.25f + 0.1f * std::sin(tempo * 3)));
            rlPushMatrix(); rlTranslatef(x, b, 0); rlScalef(0.75f, 0.75f, 1); rlTranslatef(-x, -b, 0);      // deve stare sotto la soletta
            { const float l = 372; DrawTexturePro(gNucleo, { 0, 0, (float)gNucleo.width, (float)gNucleo.height }, { x - l / 2, b - 137 - l / 2 + 2, l, l }, { 0, 0 }, 0, WHITE); float yy = b - 218 + 4 * std::sin(tempo * 2); Bagliore(x, yy, 130, ConAlfa(Hex(0xb070ff), 0.8f)); Bagliore(x, yy, 60, ConAlfa(WHITE, 0.9f)); for (int i = 0; i < 3; i++) for (int j = 0; j < 28; j++) { float u = j * TAU / 28, w = u + TAU / 28, in = i * 1.05f + tempo * (0.7f + 0.3f * i); auto Q = [&](float v) { float ex = 62 * std::cos(v), ey = 62 * std::sin(v) * std::cos(in); return Vector2{ x + ex * std::cos(i * 1.1f) - ey * std::sin(i * 1.1f), yy + ex * std::sin(i * 1.1f) + ey * std::cos(i * 1.1f) }; }; DrawLineEx(Q(u), Q(w), 3, ConAlfa(i % 2 ? Hex(0xd890ff) : Hex(0x7af0ff), 0.85f)); } if (Vis() < 0.3f) for (int i = 0; i < 1; i++) { float u = Vis(0, TAU), l2 = Vis(70, 120); Vector2 q{ x, yy }; for (int k = 1; k <= 4; k++) { Vector2 e{ x + std::cos(u) * l2 * k / 4 + Vis(-10, 10), yy + std::sin(u) * l2 * k / 4 + Vis(-10, 10) }; DrawLineEx(q, e, 2, ConAlfa(Hex(0xe0f8ff), 0.8f)); q = e; } } }
            rlPopMatrix();
            Scritta("SALA DEL NUCLEO", x, b - 16, 22, ConAlfa(Hex(0xe0b0ff), 0.95f), 0);
            if (std::fabs(px - x) < 130 && std::fabs(py - b) < 2 && tFineSettore < 0 && !codice) {
                DrawRectangle((int)x - 150, (int)(b - 206), 300, 32, Hex(0x000000, 160));
                Scritta(frammenti >= frammentiTot ? "SU: ricomponi il codice" : TextFormat("Frammenti %d/%d", frammenti, frammentiTot), x, b - 190, 26, WHITE, 0, false);
            }
        }
        // pavimenti con i buchi dei pozzi
        for (int f = 0; f < 4; f++) {
            float y = FY[f];
            float h = f == 3 ? 1080 - y : SOLETTA;
            std::vector<std::pair<float, float>> tratti = { { 0, 1920 } };
            if (f < 3)
                for (auto& pz : st.pozzi) if (f >= pz.alto) {
                    std::vector<std::pair<float, float>> nuovi;
                    for (auto& t : tratti) {
                        float a = pz.x - LIFT_W / 2, b = pz.x + LIFT_W / 2;
                        if (b <= t.first || a >= t.second) { nuovi.push_back(t); continue; }
                        if (a > t.first) nuovi.push_back({ t.first, a });
                        if (b < t.second) nuovi.push_back({ b, t.second });
                    }
                    tratti = nuovi;
                }
            for (auto& t : tratti) {
                int x0 = (int)t.first, w = (int)(t.second - t.first);
                const int pm[6] = { materia::LASTRICO, materia::PIASTRELLE, materia::ASSI, materia::CEMENTO, materia::METALLO, materia::METALLO };
                if (f < 3) DrawRectangleGradientV(x0, (int)(y + h), w, 26, Hex(0x000000, 130), Hex(0x000000, 0));
                materia::Lastra(pm[settore % 6], { t.first, y, t.second - t.first, h }, ::Mescola(pav, WHITE, 0.15f), { t.first, y }, 0.5f, 5, f == 3 ? 0.6f : 0.35f); DrawRectangle(x0, (int)y + 4, w, 2, ConAlfa(luce, 0.40f)); if (f < 3) for (int q = x0 + 40; q < x0 + w - 30; q += 160) Bagliore((float)q, y + h, 22, ConAlfa(luce, 0.35f));
                // strisce di pericolo sul bordo dei pozzi
                if (f < 3 && w < 1920)
                    for (float bx : { t.first, t.second }) {
                        if (bx <= 0 || bx >= 1920) continue;
                        float dx = bx == t.first ? 0 : -18;
                        for (int q = 0; q < 3; q++) DrawRectangle((int)(bx + dx), (int)(y + q * 9), 18, 5, q % 2 ? Hex(0x1a1a1a) : Hex(0xffc020));
                    }
            }
        }
        // scritte dei mobili (sopra i pavimenti)
        for (auto& m : st.mobili) {
            int forma = FormaMobile(m.tipo);
            float w = MOB_W[forma], h = MOB_H[forma];
            float base = FY[m.piano];
            bool fatto = perquisito[m.id];
            if (fatto) Scritta("OK", m.x, base - h + 26, 26, ConAlfa(Hex(0x8aff9a), 0.7f), 0);
            else {
                float pr = progresso[m.id] / std::max(0.1f, NumDi(MobJ(m.tipo), "tempo", MOB_T[forma]));
                bool vicino = std::fabs(px - m.x) < w / 2 + 10 && std::fabs(py - base) < 2;
                if (pr > 0 || vicino) {
                    float by = base - std::min(h + 30.0f, 200.0f);
                    DrawRectangle((int)(m.x - 60), (int)by, 120, 14, Hex(0x000000, 190));
                    DrawRectangle((int)(m.x - 58), (int)by + 2, (int)(116 * std::min(1.0f, pr)), 10, cercando == m.id ? Hex(0xffe07a) : ConAlfa(luce, 0.9f));
                    if (vicino && cercando != m.id) {
                        DrawRectangle((int)(m.x - 100), (int)by + 18, 200, 30, Hex(0x000000, 150));
                        Scritta("SU: perquisisci", m.x, by + 33, 24, ConAlfa(WHITE, 0.9f), 0, false);
                    }
                }
            }
        }
        // ascensori
        for (size_t k = 0; k < st.pozzi.size(); k++) {
            const Pozzo& pz = st.pozzi[k];
            float y = lifts[stanza][k].y;
            float top = pz.su ? HUD : FY[pz.alto] - 210;
            for (float d : { -46.0f, 46.0f }) materia::Asta({ pz.x + d, top }, { pz.x + d, y }, 5, Hex(0x9aa0ac));
            materia::Lastra(materia::METALLO, { pz.x - LIFT_W / 2, y, LIFT_W, 24 }, Hex(0xc8ccd8), { pz.x, 0 }, 0.5f, 6); for (int q = 0; q < 8; q++) DrawTriangle({ pz.x - LIFT_W / 2 + q * 19.0f, y + 23 }, { pz.x - LIFT_W / 2 + q * 19.0f + 9, y + 23 }, { pz.x - LIFT_W / 2 + q * 19.0f + 9, y + 13 }, Hex(0xffc020)); materia::Lastra(materia::METALLO, { pz.x - 34, y + 24, 68, 12 }, Hex(0x7a808e), { pz.x, 0 }, 0.5f, 4); if (std::fabs(lifts[stanza][k].y - lifts[stanza][k].dest) > 0.01f && Vis() < 0.35f) { Particella q; q.p = { pz.x + (Vis() < 0.5f ? -1 : 1) * (LIFT_W / 2), y + 10 }; q.v = { Vis(-90, 90), Vis(-40, 120) }; q.vita = q.durata = 0.4f; q.r = 2.5f; q.c = Hex(0xffc070); part.Aggiungi(q); }
            bool muove = std::fabs(lifts[stanza][k].y - lifts[stanza][k].dest) > 0.01f;
            Color lc = muove ? Hex(0xffb03a) : Hex(0x5aff7a);
            for (int lato = -1; lato <= 1; lato += 2) { DrawCircleV({ pz.x + lato * (LIFT_W / 2 - 10), y + 11 }, 4, lc); Bagliore(pz.x + lato * (LIFT_W / 2 - 10), y + 11, 22, ConAlfa(lc, 0.6f)); }
        }
        // robot
        for (auto& r : robot) {
            int comp = ComportamentoRobot(r.tipo);
            float h = ROB_H[comp];
            int fot = (int)(r.t * (comp == 2 && r.allarme ? 16 : comp == 1 ? 3 : comp == 4 ? 20 : 9)) % 6; if (r.tStun > 0 || (comp == 0 && r.tPausa > 0)) fot = 0; if (comp == 3) fot = r.aTerra ? 4 : 1;
            Color tinta = r.tStun > 0 ? Color{ 140, 200, 255, 255 } : WHITE;
            Vector2 c = comp == 4 ? Vector2{ r.x, r.y } : Vector2{ r.x, r.y - h / 2 };
            if (comp != 4) DrawEllipse((int)r.x, (int)r.baseY, (int)(ROB_W[comp] * 0.45f), 6, Hex(0x000000, 90));
            if (!DisegnaGrafica(RobJ(r.tipo), c, h * 1.25f, r.allarme ? "attacco|corsa" : "corsa|fermo", r.t, r.dir < 0, tinta)) {
                const Texture2D& q = gRobot[r.tipo][r.allarme || r.tCarica > 0][fot]; float u = comp == 4 ? 122.0f : h * 1.42f / (comp == 2 ? 0.85f : comp == 3 ? 0.98f : 1.15f), l = 1.4f * u; float rot = r.tStun > 0 ? 3 * std::sin(tempo * 30) : comp == 4 ? r.dir * 7.0f : comp == 3 && !r.aTerra ? r.vy * 0.012f * r.dir : 0;
                DrawTexturePro(q, { 0, 0, r.dir < 0 ? -(float)q.width : (float)q.width, (float)q.height }, { r.x, (comp == 4 ? r.y : r.y - 0.62f * u), l, l }, { l / 2, l / 2 }, rot, tinta); if (comp == 4) { DrawTriangle({ r.x + r.dir * 16.0f, r.y + 12 }, { r.x + r.dir * 10.0f - 46, r.y + 170 }, { r.x + r.dir * 10.0f + 46, r.y + 170 }, ConAlfa(ColoreDi(RobJ(r.tipo), "occhio", Hex(0xb4ff5a)), 0.09f)); }
                if (r.tStun > 0) for (int k = 0; k < 2; k++) { Vector2 e{ r.x + Vis(-30, 30), r.y - Vis(10, h) }; for (int j = 0; j < 4; j++) { Vector2 g{ e.x + Vis(-18, 18), e.y + Vis(-18, 18) }; DrawLineEx(e, g, 2, Hex(0xb0f4ff)); e = g; } }
            }
            if (comp == 1 && r.tCarica > 0) Bagliore(r.x + r.dir * 40, FY[r.piano] - 70, 40 + r.tCarica * 60, ConAlfa(Hex(0xff3a3a), 0.7f));
            if (r.allarme && comp != 1) Scritta(r.tCaccia > 0 && comp != 2 && comp != 3 ? "?" : "!", r.x, r.y - h - 30, 40, Hex(0xff5050), 0);
            if (r.tStun > 0) Scritta(TextFormat("%.0f", std::ceil(r.tStun)), r.x, (comp == 4 ? r.y : r.y - h) - 34, 26, Hex(0x9af0ff), 0);
            // cono di vista della sentinella
            if (comp == 1 && r.tStun <= 0) {
                float vista = NumDi(RobJ(r.tipo), "vista", 900);
                float y0 = FY[r.piano] - 70;
                Color cv = ConAlfa(r.allarme ? Hex(0xff3a3a) : Hex(0xffe07a), 0.10f);
                DrawTriangle({ r.x + r.dir * 34, y0 }, { r.x + r.dir * vista, r.dir > 0 ? y0 + 50 : y0 - 50 }, { r.x + r.dir * vista, r.dir > 0 ? y0 - 50 : y0 + 50 }, cv);
            }
        }
        // l'agente
        DisegnaAgente(sx, sy); DisegnaSchegge();
        // suggerimenti per gli ascensori
        int fq = -1;
        if (aTerra && !codice && tFineSettore < 0 && PianoEsatto(py, fq)) {
            std::string aiuto;
            if (suLift >= 0 && LiftFermo(stanza, suLift)) {
                const Pozzo& pz = st.pozzi[suLift];
                bool sopra = fq > pz.alto || (fq == 0 && pz.su), sotto = fq < 3 || pz.giu;
                aiuto = sopra && sotto ? "SU / GIU': ascensore" : sopra ? "SU: sali" : sotto ? "GIU': scendi" : "";
            } else if (suLift < 0)
                for (size_t k = 0; k < st.pozzi.size(); k++)
                    if (fq >= st.pozzi[k].alto && std::fabs(px - st.pozzi[k].x) < LIFT_W / 2 + 170 && std::fabs(px - st.pozzi[k].x) > LIFT_W / 2 - 8 &&
                        std::fabs(lifts[stanza][k].y - FY[fq]) > 0.5f && LiftFermo(stanza, (int)k))
                        aiuto = "SU o GIU': chiama l'ascensore";
            if (!aiuto.empty()) {
                float w = 16.0f * aiuto.size() + 20;
                DrawRectangle((int)(px - w / 2), (int)(py - 205), (int)w, 30, Hex(0x000000, 150));
                Scritta(aiuto, px, py - 190, 24, ConAlfa(WHITE, 0.9f), 0, false);
            }
        }
        // scariche
        for (auto& s : scariche) {
            DrawLineEx({ s.p.x - s.vx * 0.05f, s.p.y }, s.p, 6, Hex(0xff5050));
            DrawLineEx({ s.p.x - s.vx * 0.04f, s.p.y }, s.p, 2, WHITE);
            Bagliore(s.p.x, s.p.y, 40, ConAlfa(Hex(0xff4040), 0.8f));
        }
        part.Disegna();
        // muri laterali con le porte
        for (int lato = 0; lato < 2; lato++) {
            float x = lato ? 1920 - MURO : 0;
            int d = st.porta[lato];
            bool esterno = (lato == 0 && st.c == 0) || (lato == 1 && st.c == colonne - 1);
            auto Pezzo = [&](float y0, float y1) {
                if (y1 <= y0) return;
                materia::Lastra(settore % 6 == 4 ? materia::MATTONI : materia::PIETRA, { x, y0, MURO, y1 - y0 }, ::Mescola(muro, WHITE, 0.30f), { x, y0 }, 0.5f, 5); DrawRectangleGradientH((int)x, (int)y0, (int)MURO, (int)(y1 - y0), Hex(0x000000, lato ? 0 : 140), Hex(0x000000, lato ? 140 : 0));
                DrawRectangle((int)(lato ? x : x + MURO - 4), (int)y0, 4, (int)(y1 - y0), ConAlfa(luce, 0.4f));
            };
            if (d >= 0) {
                float a = FY[d] - 220, b = FY[d];
                Pezzo(HUD, a); Pezzo(b, 1080);
                Color pc = Hex(0x5aff7a);
                DrawRectangle((int)x, (int)a - 8, (int)MURO, 8, pc);
                Bagliore(x + MURO / 2, a, 60, ConAlfa(pc, 0.5f));
                DrawRectangleGradientH((int)x, (int)a, (int)MURO, 220, ConAlfa(pc, lato ? 0.0f : 0.12f), ConAlfa(pc, lato ? 0.12f : 0.0f));
            } else Pezzo(HUD, 1080);
            if (esterno && lato == 0 && stanza == 0)
                Scritta("INGRESSO", MURO + 70, FY[3] - 190, 22, ConAlfa(luce, 0.6f), 0, false);
        }
        for (auto& t : testi) Scritta(t.t, t.p.x, t.p.y, 34, ConAlfa(t.c, std::min(1.0f, t.vita * 2)));
        if (tLampo > 0) DrawRectangle(0, 0, 1920, 1080, ConAlfa(Hex(0xff2020), tLampo * 0.5f));
        if (tImpulso > 0) DrawRectangle(0, 0, 1920, 1080, ConAlfa(Hex(0x9af0ff), tImpulso * 0.4f));
        DisegnaHud();
        if (codice) DisegnaCodice();
        if (tScritta > 0) {
            float a = std::min(1.0f, tScritta * 2);
            DrawRectangle(0, 400, 1920, 170, ConAlfa(BLACK, a * 0.45f));
            Scritta(scritta, 960, 450, 86, ConAlfa(finito && !vinto ? Hex(0xff6a8a) : WHITE, a), 0);
            Scritta(sottoScritta, 960, 530, 38, ConAlfa(Hex(0x9ff6ff), a), 0);
        }
    }

    void DisegnaAgente(float sx, float sy) {
        bool vis = tInvuln <= 0 || std::fmod(tempo, 0.16f) < 0.10f || tColpito > 0;
        if (!vis) return;
        DrawEllipse((int)px, (int)(aTerra ? py : std::min(FY[3], py + 400)), 26, 5, Hex(0x000000, aTerra ? 100 : 40));
        int fa = 0; float tk = tAnim, ps = 5; std::string anim = "fermo";
        if (tColpito > 0) { fa = 3; ps = 6; anim = "colpito|fermo"; }
        else if (!aTerra) { fa = 2; tk = std::max(0.0f, std::min(0.99f, (vy + 500) / 1100)); ps = 6; anim = vy < 0 ? "salto|fermo" : "caduta|salto|fermo"; }
        else if (cercando >= 0) { fa = 5; ps = 7; anim = "attacco|fermo"; }
        else if (std::fabs(vx) > 1) { fa = 1; ps = 17; anim = "corsa|fermo"; }
        else if (tFineSettore >= 0) { fa = 4; ps = 8; anim = "vittoria|fermo"; }
        else if (tImpulso > 0) { fa = 6; ps = 10; anim = "attacco|fermo"; }
        Bagliore(px, py - 80, 90, ConAlfa(ColoreDi(Gen(), "coloreAccento", Hex(0x4ff0ff)), 0.10f));
        if (capriola) {
            // la capriola: il corpo raccolto ruota attorno al centro
            Vector2 c = { px + sx, py - PL_HT / 2 + sy };
            if (!DisegnaGrafica(Gen(), c, PL_H * 0.8f, "salto|fermo", tempo, dir < 0, WHITE, angolo))
                { for (int k = 2; k >= 0; k--) Sprite(gAgente[2].A(0.2f, 6), c.x - vx * 0.018f * k, c.y - vy * 0.018f * k, 0.52f, angolo - k * 26 * dir, k ? ConAlfa(::Mescola(WHITE, ColoreDi(Gen(), "coloreAccento", Hex(0x4ff0ff)), 0.7f), 0.28f / k) : WHITE, dir < 0); }
            return;
        }
        Vector2 c = { px + sx, py - PL_H / 2 + sy };
        if (!DisegnaGrafica(Gen(), c, PL_H, anim, tAnim, dir < 0))
            Sprite(gAgente[fa].A(tk, ps), px + sx, py - 118 * 0.76f + 2 + sy, 0.76f, 0, WHITE, dir < 0);
    }

    void DisegnaHud() {
        Color luce = Luce();
        DrawRectangleGradientV(0, 0, 1920, (int)HUD, Hex(0x05070f, 235), Hex(0x05070f, 190));
        DrawRectangle(0, (int)HUD - 2, 1920, 2, ConAlfa(luce, 0.8f));
        std::string nome = TestoDi(Gen(), "nome", "Lince");
        Scritta(std::string(giocatore == 0 ? "1UP  " : "2UP  ") + "AGENTE " + nome, 30, 24, 24, ConAlfa(luce, 0.9f), -1);
        Scritta(std::to_string(punteggio), 30, 58, 34, WHITE, -1);
        Scritta("RECORD " + std::to_string(std::max(record, punteggio)), 330, 58, 24, Hex(0xffe38a), -1);
        // tempo
        int t = (int)std::ceil(tempoRim);
        bool poco = tempoRim < 60;
        Color ct = poco ? (std::fmod(tempo, 0.5f) < 0.25f ? Hex(0xff4a4a) : Hex(0xffb0b0)) : WHITE;
        Scritta(TextFormat("%02d:%02d", t / 60, t % 60), 960, 40, 56, ct, 0);
        Scritta("Settore " + std::to_string(settore + 1) + "/" + std::to_string(NSettori()) + "  " + NomeSettore(settore), 960, 76, 18, ConAlfa(WHITE, 0.6f), 0);
        // frammenti
        float fx = 1190;
        Scritta("CODICE", fx, 24, 20, ConAlfa(Hex(0x9af8ff), 0.9f), -1);
        for (int i = 0; i < frammentiTot; i++) {
            bool preso = i < frammenti;
            Sprite(gFrammento, fx + 18 + i * 34.0f, 58, 0.34f, 0, preso ? WHITE : Color{ 60, 70, 90, 200 });
        }
        // impulsi
        Scritta("IMPULSI", 640, 24, 20, ConAlfa(Hex(0x9af0ff), 0.9f), -1);
        for (int i = 0; i < std::min(impulsi, 8); i++) {
            float x = 650 + i * 26.0f;
            DrawTriangle({ x + 10, 42 }, { x, 62 }, { x + 9, 62 }, Hex(0x9af0ff));
            DrawTriangle({ x + 9, 58 }, { x + 2, 78 }, { x + 16, 56 }, Hex(0x9af0ff));
        }
        // mappa delle stanze
        float cw = std::min(40.0f, 260.0f / colonne), ch = std::min(16.0f, 64.0f / righe);
        float mx = 1880 - colonne * cw, my = 10 + (66 - righe * ch) / 2;
        for (int r = 0; r < righe; r++)
            for (int c = 0; c < colonne; c++) {
                int i = Indice(c, r);
                Rectangle q = { mx + c * cw + 2, my + r * ch + 2, cw - 4, ch - 4 };
                bool v = visitata[i];
                DrawRectangleRec(q, v ? ConAlfa(luce, 0.35f) : Hex(0x1a2030, 200));
                if (i == stanza) DrawRectangleLinesEx(q, 2, WHITE);
                if (v && stanze[i].nucleo) DrawCircleV({ q.x + q.width / 2, q.y + q.height / 2 }, 4, Hex(0xc870ff));
                if (v) { int rimasti = 0; for (auto& m : stanze[i].mobili) rimasti += !perquisito[m.id]; if (rimasti) DrawRectangle((int)(q.x + 3), (int)(q.y + 3), 4, 4, Hex(0xffe07a)); }
            }
        if (altroPunteggio >= 0) Scritta((giocatore == 0 ? "2UP " : "1UP ") + std::to_string(altroPunteggio), 1880, 1050, 24, Hex(0xb0b8e0), 1);
    }

    void DisegnaCodice() {
        DrawRectangle(0, 0, 1920, 1080, Hex(0x04020c, 200));
        Rectangle f = { 210, 270, 1500, 560 };
        DrawRectangleRounded(f, 0.06f, 8, Hex(0x120a24, 240));
        DrawRectangleRoundedLinesEx(f, 0.06f, 8, 3, Hex(0xc870ff));
        Scritta("RICOMPONI IL CODICE DI SPEGNIMENTO", 960, 320, 46, Hex(0xe8c8ff), 0);
        Scritta("Porta tutte le tacche in alto.  Ogni anello che giri fa girare anche quelli vicini.", 960, 372, 26, ConAlfa(WHITE, 0.75f), 0);
        int n = (int)anelli.size();
        for (int i = 0; i < n; i++) {
            Vector2 c = CentroAnello(i);
            bool s = i == sel;
            float r = 70;
            Bagliore(c.x, c.y, 130, ConAlfa(anelli[i] == 0 ? Hex(0x5aff9a) : Hex(0xc870ff), s ? 0.45f : 0.2f));
            DrawRing(c, r - 14, r, 0, 360, 48, s ? Hex(0xffffff) : Hex(0x8a7ab0));
            DrawCircleV(c, r - 18, Hex(0x1a1030));
            float a = anelli[i] * 90.0f - 90 + (s ? std::sin(tCodice * 6) * 3 : 0);
            float rad = a * DEG2RAD;
            Vector2 tacca = { c.x + std::cos(rad) * (r - 7), c.y + std::sin(rad) * (r - 7) };
            DrawCircleV(tacca, 12, anelli[i] == 0 ? Hex(0x5aff9a) : Hex(0xffb03a));
            DrawLineEx(c, { c.x + std::cos(rad) * (r - 30), c.y + std::sin(rad) * (r - 30) }, 6, ConAlfa(WHITE, 0.7f));
            Sprite(gFrammento, c.x, c.y, 0.32f, anelli[i] * 90.0f);
            DrawTriangle({ c.x - 12, c.y - r - 30 }, { c.x + 12, c.y - r - 30 }, { c.x, c.y - r - 14 }, ConAlfa(Hex(0x5aff9a), 0.8f));
            if (s) Scritta("^", c.x, c.y + r + 34, 40, WHITE, 0);
        }
        Scritta("Frecce: scegli l'anello   -   Su, Spazio o clic: gira   -   Giu': torna al gioco", 960, 790, 26, ConAlfa(Hex(0x9ff6ff), 0.9f), 0);
    }

    // ======================= SALVATAGGI =======================
    std::string Stato() const override {
        json j;
        j["seme"] = std::to_string(seme);
        j["caso"] = std::to_string(caso.s);
        j["settore"] = settore; j["stanza"] = stanza; j["px"] = px; j["py"] = py; j["dir"] = dir;
        j["tempoRim"] = tempoRim; j["punteggio"] = punteggio; j["tempo"] = tempo; j["impulsi"] = impulsi; j["giocatore"] = giocatore;
        j["frammenti"] = frammenti;
        std::string q, v;
        for (char c : perquisito) q += c ? '1' : '0';
        for (char c : visitata) v += c ? '1' : '0';
        j["perquisiti"] = q; j["visitate"] = v;
        json pr = json::array();
        for (float f : progresso) pr.push_back(f);
        j["progresso"] = pr;
        j["regista"] = json::parse(regista.Json());
        return j.dump();
    }
    bool Ripristina(const std::string& t, std::string& errore) override {
        json j = json::parse(t, nullptr, false);
        if (!j.is_object() || !j.contains("settore")) { errore = "dati di Agente Lince non validi"; return false; }
        uint64_t s = 1, c = 1;
        try { s = std::stoull(j.value("seme", std::string("1"))); c = std::stoull(j.value("caso", std::string("1"))); }
        catch (...) { errore = "stato del caso non valido"; return false; }
        int p = puntiDiControllo;
        Nuova(s, j.value("giocatore", 0));
        settore = std::max(0, std::min(NSettori() - 1, j.value("settore", 0)));
        if (settore > 0) IniziaSettore();
        tScritta = 0;
        punteggio = j.value("punteggio", 0); tempo = j.value("tempo", 0.0f); tempoRim = j.value("tempoRim", 300.0f);
        impulsi = j.value("impulsi", 0);
        std::string q = j.value("perquisiti", std::string()), v = j.value("visitate", std::string());
        for (size_t i = 0; i < perquisito.size() && i < q.size(); i++) perquisito[i] = q[i] == '1';
        for (size_t i = 0; i < visitata.size() && i < v.size(); i++) visitata[i] = v[i] == '1';
        if (j.contains("progresso") && j["progresso"].is_array())
            for (size_t i = 0; i < progresso.size() && i < j["progresso"].size(); i++) progresso[i] = j["progresso"][i].get<float>();
        frammenti = 0;
        for (size_t i = 0; i < perquisito.size(); i++) if (perquisito[i] && contenuto[i] == FRAMMENTO) frammenti++;
        if (j.contains("regista")) regista.DaJson(j["regista"].dump());
        EntraStanza(std::max(0, std::min((int)stanze.size() - 1, j.value("stanza", 0))), j.value("px", 180.0f), j.value("py", FY[3]), j.value("dir", 1));
        tInvuln = 2.0f;
        caso.s = c;
        puntiDiControllo = p;
        return true;
    }
};

}  // namespace

std::unique_ptr<GiocoArcade> CreaLince() { return std::unique_ptr<GiocoArcade>(new Lince()); }

}  // namespace arcade
