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
#include "raymath.h"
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
uint64_t Mescola(uint64_t a, uint64_t b) { uint64_t h = a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull + (a << 6) + (a >> 2)); h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29; return h ? h : 1; }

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
};
struct Scarica { Vector2 p; float vx; float vita; };
struct Lift { float y, dest; bool fuori = false; };   // fuori: sta uscendo dalla stanza (sopra o sotto)

// risorse condivise (gioco e vetrina del menu)
Texture2D gSfondi[6]{}, gAgente[16]{}, gRobot[5][7]{}, gMobili[10]{}, gNucleo{}, gFrammento{};
std::string gFirmaL;
// fotogrammi dell'agente
enum { AG_FERMO0 = 0, AG_FERMO1, AG_CORSA0, AG_SALTO = 10, AG_CADUTA, AG_CERCA0, AG_CERCA1, AG_COLPITO, AG_VITTORIA };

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
                          { "velocita", 430 }, { "salto", 560 }, { "altezzaSalto", 135 }, { "penalita", 15 }, { "impulsi", 1 }, { "durataImpulso", 8 },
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
              N("bonusTempo", "Secondi del cronometro", 5, 300, 5), N("probCronometro", "Probabilita' di cronometro", 0, 1, 0.01, "%.2f"),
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
        if (gNucleo.id) {
            for (auto& t : gSfondi) UnloadTexture(t);
            for (auto& t : gAgente) UnloadTexture(t);
            for (auto& r : gRobot) for (auto& t : r) UnloadTexture(t);
            for (auto& t : gMobili) UnloadTexture(t);
            UnloadTexture(gNucleo); UnloadTexture(gFrammento);
        }
        gFirmaL = firma;
        for (int k = 0; k < 6; k++) gSfondi[k] = Dipingi(1280, 720, [&](K& c) { DipingiSfondo(c, k); });
        // l'agente: un'umanoide acrobatica con tuta, occhialoni e coda di cavallo
        Umanoide u;
        u.skin = "#e8b890"; u.hair = Esa(ColoreDi(Gen(), "coloreCapelli", Hex(0xe8b04a))); u.hairStyle = "pony"; u.eye = "#2a6a9a"; u.lash = true; u.brows = true;
        std::string tuta = Esa(ColoreDi(Gen(), "coloreTuta", Hex(0x22314a))), acc = Esa(ColoreDi(Gen(), "coloreAccento", Hex(0x4ff0ff)));
        u.top = tuta; u.bottom = sh(tuta, -0.25f); u.shoes = "#1a1a22"; u.belt = "#3a3a48"; u.collar = acc; u.goggles = true; u.scarf = ""; u.emblem = acc; u.accent = acc;
        auto Fot = [&](Anim a, float t, float ph) {
            return Dipingi(360, 360, [&](K& c) { Posa p; p.a = a; p.t = t; p.ph = ph; DisegnaUmanoide(c, 180, 338, 1.72f, u, p); });
        };
        gAgente[AG_FERMO0] = Fot(Anim::Fermo, 0, 0);
        gAgente[AG_FERMO1] = Fot(Anim::Fermo, 1.4f, 0);
        for (int i = 0; i < 8; i++) gAgente[AG_CORSA0 + i] = Fot(Anim::Corsa, i / 8.0f * 0.6f, TAU * i / 8);
        gAgente[AG_SALTO] = Fot(Anim::Salto, 0.3f, 0);
        gAgente[AG_CADUTA] = Fot(Anim::Caduta, 0.3f, 0);
        gAgente[AG_CERCA0] = Fot(Anim::Attacco, 0.25f, 0);
        gAgente[AG_CERCA1] = Fot(Anim::Attacco, 0.75f, 0);
        gAgente[AG_COLPITO] = Fot(Anim::Colpito, 0.2f, 0);
        gAgente[AG_VITTORIA] = Fot(Anim::Vittoria, 0.3f, 0);
        // robot: 6 fotogrammi di cammino + 1 di allarme
        for (int k = 0; k < 5; k++) {
            std::string col = Esa(ColoreDi(RobJ(k), "colore", Hex(0x9aa4bc))), occ = Esa(ColoreDi(RobJ(k), "occhio", Hex(0x5af0ff)));
            int forma = ComportamentoRobot(k);
            for (int f = 0; f < 7; f++)
                gRobot[k][f] = Dipingi(300, 260, [&](K& c) { DipingiRobot(c, forma, f, col, occ); });
        }
        for (int k = 0; k < 10; k++) {
            int forma = FormaMobile(k);
            std::string col = Esa(ColoreDi(MobJ(k), "colore", Hex(MOB_C[forma])));
            gMobili[k] = Dipingi((int)(MOB_W[forma] * 2 + 40), (int)(MOB_H[forma] * 2 + 40), [&](K& c) { c.translate(20, 20); c.scale(2, 2); DipingiMobile(c, forma, col); });
        }
        gNucleo = Dipingi(640, 480, [&](K& c) { c.scale(2, 2); DipingiNucleo(c); });
        gFrammento = Dipingi(96, 96, [&](K& c) {
            c.glow(12, "#7af6ff");
            c.fillStyle(lg(0, 10, 0, 86, { "#ffffff", "#7af6ff", "#1a6a9a" }));
            c.beginPath(); c.moveTo(48, 8); c.lineTo(84, 40); c.lineTo(62, 88); c.lineTo(34, 88); c.lineTo(12, 40); c.closePath(); c.fill(); c.noGlow();
            c.strokeStyle(V("#ffffff")); c.lineWidth(3); c.stroke();
            c.fillStyle(V("rgba(255,255,255,0.55)")); c.beginPath(); c.moveTo(48, 14); c.lineTo(30, 40); c.lineTo(48, 52); c.closePath(); c.fill();
        });
    }

    void DipingiSfondo(K& c, int k) {
        const json& s = SetJ(k);
        std::string m1 = Esa(ColoreDi(s, "muro", Hex(0x1c2b3f))), m2 = Esa(ColoreDi(s, "muro2", Hex(0x2d4560))), luce = Esa(ColoreDi(s, "luce", Hex(0x4ff0ff)));
        std::string cielo = Esa(ColoreDi(s, "cielo", Hex(0x0b1a3a)));
        Caso r; r.Semina(400 + k);
        int tema = k % 6;
        c.fillStyle(lg(0, 0, 0, 720, { sh(m2, 0.1f), m1, sh(m1, -0.35f) }));
        c.fillRect(0, 0, 1280, 720);
        // le finestre sulla citta' di notte (una fascia per piano)
        const float fy[4] = { 213, 370, 527, 683 };
        for (int p = 0; p < 4; p++) {
            float top = (p == 0 ? 70 : fy[p - 1] + 18), bot = fy[p] - 6;
            // pannelli del muro
            for (float x = 0; x < 1280; x += 160) {
                c.fillStyle(V(rgba("#000000", 0.12f))); c.fillRect(x + 4, top + 4, 152, bot - top - 8);
                c.strokeStyle(V(rgba(sh(m2, 0.4f), 0.35f))); c.lineWidth(1.5f); c.strokeRect(x + 4, top + 4, 152, bot - top - 8);
                c.fillStyle(V(rgba("#ffffff", 0.18f))); for (float yy : { top + 10, bot - 12 }) { c.beginPath(); c.arc(x + 12, yy, 2, 0, TAU); c.fill(); c.beginPath(); c.arc(x + 148, yy, 2, 0, TAU); c.fill(); }
            }
            // finestre a nastro
            int nf = 2;
            std::vector<std::pair<float, float>> finestre;
            for (int w = 0; w < nf; w++) {
                float wx = 120 + w * 560 + r.F(0, 220), ww = r.F(200, 280), wy = top + 18, wh = bot - top - 46;
                if (wh < 40) continue;
                finestre.push_back({ wx - 30, wx + ww + 30 });
                c.save();
                c.beginPath(); c.rect(wx, wy, ww, wh); c.clip();
                c.fillStyle(lg(0, wy, 0, wy + wh, { sh(cielo, 0.25f), cielo }));
                c.fillRect(wx, wy, ww, wh);
                for (int i = 0; i < 30; i++) { c.fillStyle(V(rgba("#ffffff", r.F(0.3f, 0.9f)))); c.beginPath(); c.arc(wx + r.F(0, ww), wy + r.F(0, wh * 0.6f), r.F(0.5f, 1.4f), 0, TAU); c.fill(); }
                ColoriEdificio ce; ce.wall = sh(cielo, 0.12f); ce.dark = sh(cielo, -0.2f); ce.win = "#ffd878"; ce.win2 = luce; ce.roof = sh(cielo, 0.05f); ce.roofc = sh(cielo, 0.2f);
                ce.neon = luce; ce.frame = sh(cielo, 0.3f); ce.lit = 0.35f; ce.ww = 4; ce.wh = 6; ce.gx = 9; ce.gy = 12;
                for (float bx = wx - 20; bx < wx + ww; bx += r.F(36, 70)) Edificio(c, bx, wy + wh, r.F(30, 60), r.F(wh * 0.3f, wh * 0.95f), ce, (unsigned)r.I(1, 99999));
                c.restore();
                c.strokeStyle(V(sh(m2, 0.35f))); c.lineWidth(5); c.strokeRect(wx, wy, ww, wh);
                c.strokeStyle(V(sh(m2, 0.15f))); c.lineWidth(3);
                c.beginPath(); c.moveTo(wx + ww / 2, wy); c.lineTo(wx + ww / 2, wy + wh); c.stroke();
                c.fillStyle(V(rgba("#ffffff", 0.07f))); c.beginPath(); c.moveTo(wx + 10, wy); c.lineTo(wx + 50, wy); c.lineTo(wx + 10, wy + wh * 0.7f); c.closePath(); c.fill();
            }
            // fascia luminosa sotto il soffitto
            c.lighter();
            c.fillStyle(lg(0, top, 0, top + 30, { rgba(luce, 0.25f), rgba(luce, 0) })); c.fillRect(0, top, 1280, 30);
            c.normal();
            // arredi del tema, appesi al muro
            for (int i = 0; i < 2; i++) {
                float x = 0, y = r.F(top + 24, std::max(top + 25, bot - 80));
                bool trovato = false;
                for (int prova = 0; prova < 12 && !trovato; prova++) {
                    x = r.F(60, 1160);
                    trovato = true;
                    for (auto& fz : finestre) if (x + 110 > fz.first && x - 20 < fz.second) trovato = false;
                }
                if (!trovato) continue;
                switch (tema) {
                    case 0:   // atrio: quadri astratti
                        c.fillStyle(V(sh(m2, 0.5f))); c.fillRect(x - 2, y - 2, 64, 44);
                        c.fillStyle(lg(x, y, x + 60, y + 40, { luce, "#ff7ad0", "#ffe07a" })); c.fillRect(x, y, 60, 40);
                        break;
                    case 1:   // laboratori: monitor con onde
                        c.fillStyle(V("#0a1210")); c.fillRect(x, y, 80, 50);
                        c.strokeStyle(V(luce)); c.lineWidth(2); c.beginPath();
                        for (int q = 0; q <= 20; q++) c.lineTo(x + 4 + q * 3.6f, y + 25 + std::sin(q * 0.9f + i) * 14);
                        c.stroke(); break;
                    case 2:   // archivio: scaffali di scatole
                        for (int q = 0; q < 4; q++) { c.fillStyle(V(sh("#b08a5a", r.F(-0.3f, 0.2f)))); c.fillRect(x + q * 22, y, 20, 26); }
                        c.fillStyle(V(sh(m2, 0.3f))); c.fillRect(x - 4, y + 26, 96, 5); break;
                    case 3:   // serre: rampicanti
                        c.strokeStyle(V("#3a8a3a")); c.lineWidth(3); c.beginPath(); c.moveTo(x, top);
                        for (int q = 0; q < 8; q++) c.lineTo(x + std::sin(q * 1.3f) * 12, top + q * 14);
                        c.stroke();
                        for (int q = 0; q < 8; q++) { c.fillStyle(V(q % 2 ? "#5ac85a" : "#3aa04a")); c.beginPath(); c.ellipse(x + std::sin(q * 1.3f) * 12 + 6, top + q * 14, 7, 4, 0.5f, 0, TAU); c.fill(); }
                        break;
                    case 4:   // fonderia: tubi e ingranaggi
                        Ingranaggio(c, x, y + 20, 22, sh(m2, 0.25f), m1, r.F(0, 3));
                        c.fillStyle(V(sh(m2, 0.15f))); c.fillRect(x - 60, y - 4, 120, 10);
                        break;
                    default:   // nucleo: circuiti luminosi
                        c.lighter(); c.strokeStyle(V(rgba(luce, 0.5f))); c.lineWidth(2); c.beginPath(); c.moveTo(x, y);
                        for (int q = 0; q < 5; q++) { x += r.F(-40, 40); c.lineTo(x, y); y += r.F(8, 20); c.lineTo(x, y); }
                        c.stroke(); c.fillStyle(V(rgba(luce, 0.8f))); c.beginPath(); c.arc(x, y, 3, 0, TAU); c.fill(); c.normal();
                        break;
                }
            }
        }
        // un velo scuro: i personaggi e i mobili risaltano sullo sfondo
        c.fillStyle(V(rgba("#04060c", 0.28f))); c.fillRect(0, 0, 1280, 720);
        // l'occhio di OBERON-9 sui manifesti
        float ox = r.F(200, 1080), oy = 120;
        c.fillStyle(V(rgba("#000000", 0.35f))); c.fillRect(ox - 34, oy - 30, 68, 60);
        c.fillStyle(V(rgba(luce, 0.6f))); c.beginPath(); c.ellipse(ox, oy - 2, 24, 13, 0, 0, TAU); c.fill();
        c.fillStyle(V("#ff3a3a")); c.beginPath(); c.arc(ox, oy - 2, 7, 0, TAU); c.fill();
    }

    static void DipingiRobot(K& c, int forma, int f, const std::string& col, const std::string& occ) {
        bool allarme = f == 6;
        Posa p; p.a = f == 6 ? Anim::Attacco : Anim::Corsa; p.ph = TAU * (f % 6) / 6; p.t = (f % 6) / 6.0f;
        float ph = p.ph;
        switch (forma) {
            case 0: { Robot r; r.metal = col; r.core = occ; r.eye = allarme ? "#ff3a3a" : occ; r.ant = "#ff6a3a"; DisegnaRobot(c, 150, 248, 1.2f, r, p); break; }
            case 4: DisegnaDrone(c, 150, 200, 1.6f, col, allarme ? "#ff3a3a" : occ, p); break;
            case 1: {   // Vedetta: treppiede con cupola e sensore
                c.save(); c.translate(150, 248); c.scale(1.9f, 1.9f);
                for (int g = -1; g <= 1; g++) {
                    c.strokeStyle(V("#1a1a22")); c.lineWidth(7); c.beginPath(); c.moveTo(0, -46); c.lineTo(g * 30.f, 0); c.stroke();
                    c.strokeStyle(V(sh(col, -0.3f))); c.lineWidth(4); c.stroke();
                    c.fillStyle(V("#1a1a22")); c.beginPath(); c.ellipse(g * 30.f, 0, 8, 3, 0, 0, TAU); c.fill();
                }
                c.fillStyle(lg(-30, 0, 30, 0, { sh(col, 0.5f), col, sh(col, -0.5f) }));
                c.beginPath(); c.moveTo(-30, -44); c.lineTo(30, -44); c.lineTo(24, -62); c.lineTo(-24, -62); c.closePath(); c.fill();
                c.strokeStyle(V("#1a1a22")); c.lineWidth(2); c.stroke();
                c.fillStyle(rg(-6, -80, 2, 30, { sh(col, 0.6f), col, sh(col, -0.4f) }));
                c.beginPath(); c.arc(0, -62, 26, 3.14159f, 0); c.closePath(); c.fill(); c.stroke();
                // l'obiettivo sporgente
                float sp = allarme ? 1.3f : 1.0f;
                c.fillStyle(V("#14141c")); c.fillRect(8, -76, 26 * sp, 14);
                c.glow(allarme ? 18 : 10, allarme ? "#ff3a3a" : occ);
                c.fillStyle(V(allarme ? "#ff5050" : occ)); c.beginPath(); c.arc(34 * sp, -69, 6, 0, TAU); c.fill(); c.noGlow();
                c.fillStyle(V("rgba(255,255,255,0.5)")); c.beginPath(); c.arc(-10, -76, 6, 0, TAU); c.fill();
                c.strokeStyle(V(sh(col, -0.4f))); c.lineWidth(2); c.beginPath(); c.moveTo(-10, -88); c.lineTo(-16, -104); c.stroke();
                c.fillStyle(V(allarme ? "#ff3a3a" : "#ffd040")); c.beginPath(); c.arc(-16, -105, 4, 0, TAU); c.fill();
                c.restore(); break;
            }
            case 2: {   // Segugio: robot a quattro zampe
                c.save(); c.translate(150, 248); c.scale(1.9f, 1.9f);
                float corri = allarme ? 1.4f : 1.0f;
                for (int g = 0; g < 4; g++) {
                    float lx = -44 + g * 26 + (g > 1 ? 8 : 0), a = std::sin(ph + g * 1.6f) * 0.5f * corri;
                    float kx = lx + std::sin(a) * 18, ky = -22 + std::cos(a) * 12;
                    c.strokeStyle(V("#1a1a22")); c.lineWidth(8); c.beginPath(); c.moveTo(lx, -34); c.lineTo(kx, ky); c.lineTo(kx - 4, 0); c.stroke();
                    c.strokeStyle(V(sh(col, g % 2 ? -0.35f : 0))); c.lineWidth(5); c.stroke();
                }
                c.fillStyle(lg(0, -56, 0, -24, { sh(col, 0.5f), col, sh(col, -0.5f) }));
                c.beginPath(); c.moveTo(-54, -40); c.quadraticCurveTo(-50, -58, -20, -56); c.lineTo(34, -54); c.quadraticCurveTo(46, -46, 40, -30); c.lineTo(-48, -28); c.closePath(); c.fill();
                c.strokeStyle(V("#1a1a22")); c.lineWidth(2.5f); c.stroke();
                for (int q = 0; q < 4; q++) { c.fillStyle(V(rgba("#000000", 0.25f))); c.fillRect(-36 + q * 16, -50, 10, 16); }
                // testa
                c.fillStyle(lg(0, -70, 0, -40, { sh(col, 0.4f), col, sh(col, -0.4f) }));
                c.beginPath(); c.moveTo(30, -58); c.lineTo(58, -66); c.lineTo(70, -50); c.lineTo(60, -38); c.lineTo(34, -40); c.closePath(); c.fill(); c.stroke();
                c.glow(12, allarme ? "#ff3a3a" : occ); c.fillStyle(V(allarme ? "#ff4040" : occ)); c.fillRect(52, -58, 12, 5); c.noGlow();
                c.strokeStyle(V(sh(col, -0.3f))); c.lineWidth(3); c.beginPath(); c.moveTo(-52, -42); c.quadraticCurveTo(-66, -56 + std::sin(ph) * 6, -72, -66); c.stroke();
                c.restore(); break;
            }
            default: {   // Grillo: corpo tondo su zampe a molla
                c.save(); c.translate(150, 248); c.scale(1.9f, 1.9f);
                float molla = allarme ? 0.6f : 0.8f + 0.2f * std::sin(ph);
                for (int g = -1; g <= 1; g += 2) {
                    c.strokeStyle(V("#1a1a22")); c.lineWidth(3); c.beginPath(); c.moveTo(g * 14.f, -26 * molla);
                    for (int q = 1; q <= 6; q++) c.lineTo(g * 14.f + (q % 2 ? 6 : -6), -26 * molla + q * 26 * molla / 6);
                    c.stroke();
                    c.fillStyle(V(sh(col, -0.4f))); c.beginPath(); c.ellipse(g * 14.f, 0, 10, 4, 0, 0, TAU); c.fill();
                }
                float by = -26 * molla - 22;
                c.fillStyle(rg(-8, by - 10, 2, 30, { sh(col, 0.6f), col, sh(col, -0.5f) }));
                c.beginPath(); c.ellipse(0, by, 30, 24, 0, 0, TAU); c.fill(); c.strokeStyle(V("#1a1a22")); c.lineWidth(2.5f); c.stroke();
                c.fillStyle(V("#14141c")); c.beginPath(); c.ellipse(8, by - 4, 16, 9, 0, 0, TAU); c.fill();
                c.glow(12, allarme ? "#ff3a3a" : occ); c.fillStyle(V(allarme ? "#ff4040" : occ));
                c.beginPath(); c.arc(4, by - 4, 4, 0, TAU); c.fill(); c.beginPath(); c.arc(16, by - 4, 4, 0, TAU); c.fill(); c.noGlow();
                c.strokeStyle(V(sh(col, -0.3f))); c.lineWidth(2.5f);
                for (int g = -1; g <= 1; g += 2) { c.beginPath(); c.moveTo(g * 8.f, by - 22); c.quadraticCurveTo(g * 18.f, by - 44, g * 30.f, by - 40 + std::sin(ph) * 3); c.stroke(); }
                c.restore(); break;
            }
        }
    }

    static void DipingiMobile(K& c, int forma, const std::string& col) {
        float w = MOB_W[forma], h = MOB_H[forma];
        std::string scuro = sh(col, -0.45f), chiaro = sh(col, 0.4f);
        auto Box = [&](float x, float y, float bw, float bh, const std::string& cc) {
            c.fillStyle(lg(x, 0, x + bw, 0, { sh(cc, 0.25f), cc, sh(cc, -0.3f) })); c.fillRect(x, y, bw, bh);
            c.strokeStyle(V("#14141c")); c.lineWidth(2); c.strokeRect(x, y, bw, bh);
        };
        // ombra a terra
        c.fillStyle(V("rgba(0,0,0,0.35)")); c.beginPath(); c.ellipse(w / 2, h - 2, w * 0.55f, 6, 0, 0, TAU); c.fill();
        switch (forma) {
            case 0:   // armadietto a due ante
                Box(0, 0, w, h, col);
                for (int a = 0; a < 2; a++) {
                    float ax = 6 + a * (w / 2 - 3);
                    c.strokeStyle(V(scuro)); c.lineWidth(2); c.strokeRect(ax, 6, w / 2 - 9, h - 14);
                    for (int q = 0; q < 4; q++) { c.fillStyle(V(scuro)); c.fillRect(ax + 10, 16 + q * 7.f, w / 2 - 30, 3); }
                    c.fillStyle(V("#d8d8e0")); c.fillRect(ax + w / 2 - 20, h / 2 - 10, 4, 20);
                }
                break;
            case 1:   // scrivania con terminale
                Box(0, h - 70, w, 12, col);
                Box(8, h - 58, 50, 58, sh(col, -0.15f)); Box(w - 58, h - 58, 50, 58, sh(col, -0.15f));
                for (int q = 0; q < 3; q++) { c.fillStyle(V("#d8d8e0")); c.fillRect(26, h - 50 + q * 18.f, 14, 3); c.fillRect(w - 40, h - 50 + q * 18.f, 14, 3); }
                Box(w / 2 - 40, h - 150, 80, 60, "#2a2e38");
                c.fillStyle(lg(0, h - 146, 0, h - 94, { "#1a4a6a", "#0a1a2a" })); c.fillRect(w / 2 - 34, h - 144, 68, 48);
                c.strokeStyle(V("#7af6ff")); c.lineWidth(1.5f); for (int q = 0; q < 4; q++) { c.beginPath(); c.moveTo(w / 2 - 28, h - 134 + q * 10.f); c.lineTo(w / 2 - 28 + 20 + q * 9.f, h - 134 + q * 10.f); c.stroke(); }
                c.fillStyle(V("#2a2e38")); c.fillRect(w / 2 - 6, h - 90, 12, 20);
                break;
            case 2:   // schedario a cassetti
                Box(0, 0, w, h, col);
                for (int q = 0; q < 4; q++) {
                    float yy = 6 + q * (h - 10) / 4;
                    c.strokeStyle(V(scuro)); c.lineWidth(2); c.strokeRect(6, yy, w - 12, (h - 10) / 4 - 6);
                    c.fillStyle(V("#e0e0e8")); c.fillRect(w / 2 - 14, yy + 10, 28, 6);
                    c.fillStyle(V("#f0ead8")); c.fillRect(w / 2 - 10, yy + 20, 20, 8);
                }
                break;
            case 3:   // distributore di bevande
                Box(0, 0, w, h, col);
                c.fillStyle(lg(0, 14, 0, h - 60, { "#c8f0ff", "#4a8ab0" })); c.fillRect(10, 14, w - 46, h - 80);
                for (int q = 0; q < 4; q++) for (int z = 0; z < 3; z++) { c.fillStyle(V(z % 2 ? "#ffd040" : "#ff6a5a")); c.fillRect(16 + z * 20.f, 24 + q * 26.f, 12, 18); }
                c.fillStyle(V("#14141c")); c.fillRect(w - 30, 30, 20, 40); c.fillRect(14, h - 50, w - 50, 22);
                c.fillStyle(V("#7aff9a")); c.fillRect(w - 26, 36, 12, 6);
                break;
            case 4:   // divano
                c.fillStyle(lg(0, 0, 0, h, { chiaro, col, scuro }));
                c.beginPath(); c.moveTo(10, 10); c.quadraticCurveTo(w / 2, -4, w - 10, 10); c.lineTo(w - 10, h - 30); c.lineTo(10, h - 30); c.closePath(); c.fill();
                c.strokeStyle(V("#14141c")); c.lineWidth(2); c.stroke();
                Box(0, h - 55, w, 35, col);
                Box(-4, 26, 26, h - 40, sh(col, -0.1f)); Box(w - 22, 26, 26, h - 40, sh(col, -0.1f));
                c.fillStyle(V("#2a2a30")); c.fillRect(14, h - 20, 8, 20); c.fillRect(w - 22, h - 20, 8, 20);
                break;
            case 5:   // armadio dei server con lucine
                Box(0, 0, w, h, col);
                for (int q = 0; q < 8; q++) {
                    float yy = 8 + q * 23.5f;
                    c.fillStyle(V("#14161c")); c.fillRect(8, yy, w - 16, 18);
                    for (int z = 0; z < 6; z++) { c.fillStyle(V((q + z) % 3 == 0 ? "#5aff7a" : (q * z) % 5 == 1 ? "#ffb03a" : "#2a6a3a")); c.fillRect(14 + z * 9.f, yy + 7, 4, 4); }
                    c.fillStyle(V("#3a3e48")); c.fillRect(w - 40, yy + 4, 26, 10);
                }
                break;
            case 6: {   // pianta in un vaso grande
                c.fillStyle(lg(0, h - 50, 0, h, { chiaro, col, scuro }));
                c.beginPath(); c.moveTo(w / 2 - 34, h - 52); c.lineTo(w / 2 + 34, h - 52); c.lineTo(w / 2 + 26, h); c.lineTo(w / 2 - 26, h); c.closePath(); c.fill();
                c.strokeStyle(V("#14141c")); c.lineWidth(2); c.stroke();
                for (int q = 0; q < 11; q++) {
                    float a = -2.6f + q * 0.52f / 1.1f, l = 60 + (q * 37 % 30);
                    c.strokeStyle(V("#2a6a2a")); c.lineWidth(2.5f); c.beginPath(); c.moveTo(w / 2, h - 52);
                    float ex = w / 2 + std::cos(a) * l, ey = h - 52 + std::sin(a) * l;
                    c.quadraticCurveTo(w / 2 + std::cos(a) * l * 0.3f, h - 70 - l * 0.4f, ex, ey); c.stroke();
                    c.fillStyle(V(q % 2 ? "#4ab85a" : "#2a8a3a")); c.beginPath(); c.ellipse(ex, ey, 16, 7, a, 0, TAU); c.fill();
                }
                break;
            }
            case 7:   // banco da laboratorio con provette
                Box(0, h - 70, w, 14, col);
                Box(8, h - 56, w - 16, 56, sh(col, -0.25f));
                for (int q = 0; q < 3; q++) { c.strokeStyle(V(scuro)); c.lineWidth(2); c.strokeRect(14 + q * (w - 28) / 3, h - 50, (w - 28) / 3 - 6, 44); }
                for (int q = 0; q < 6; q++) {
                    float xx = 20 + q * 14.f;
                    c.fillStyle(V(q % 3 == 0 ? "#7aff9a" : q % 3 == 1 ? "#ff7ad0" : "#7ad0ff")); c.fillRect(xx, h - 100, 8, 26);
                    c.strokeStyle(V("rgba(255,255,255,0.8)")); c.lineWidth(1.5f); c.strokeRect(xx, h - 112, 8, 38);
                }
                c.fillStyle(V("#2a2e38")); c.fillRect(w - 80, h - 120, 10, 50); c.fillRect(w - 100, h - 74, 50, 6);
                c.fillStyle(rg(w - 50, h - 104, 2, 22, { "#ffffff", "#7ad0ff", "#2a6a9a" })); c.beginPath(); c.arc(w - 50, h - 96, 20, 0, TAU); c.fill();
                break;
            case 8:   // quadro elettrico
                Box(0, 0, w, h, col);
                c.strokeStyle(V(scuro)); c.lineWidth(2); c.strokeRect(8, 8, w - 16, h - 16);
                c.fillStyle(V("#ffd040")); c.beginPath(); c.moveTo(w / 2, 24); c.lineTo(w / 2 + 22, 64); c.lineTo(w / 2 - 22, 64); c.closePath(); c.fill();
                c.fillStyle(V("#14141c")); c.fillRect(w / 2 - 2, 36, 4, 16); c.fillRect(w / 2 - 2, 55, 4, 4);
                for (int q = 0; q < 3; q++) { c.fillStyle(V("#2a2e38")); c.fillRect(18, 84 + q * 24.f, w - 36, 14); c.fillStyle(V(q == 1 ? "#ff4040" : "#5aff7a")); c.fillRect(24, 88 + q * 24.f, 6, 6); }
                break;
            default:   // cassaforte
                Box(0, 0, w, h, col);
                c.strokeStyle(V(scuro)); c.lineWidth(3); c.strokeRect(8, 8, w - 16, h - 16);
                c.fillStyle(rg(w / 2 - 4, h / 2 - 4, 2, 24, { "#ffffff", "#b8bcc8", "#4a4e58" })); c.beginPath(); c.arc(w / 2, h / 2, 22, 0, TAU); c.fill();
                c.strokeStyle(V("#14141c")); c.lineWidth(2); c.stroke();
                for (int q = 0; q < 12; q++) { float a = q * TAU / 12; c.beginPath(); c.moveTo(w / 2 + std::cos(a) * 16, h / 2 + std::sin(a) * 16); c.lineTo(w / 2 + std::cos(a) * 21, h / 2 + std::sin(a) * 21); c.stroke(); }
                c.fillStyle(V("#d8d8e0")); c.fillRect(w - 26, h / 2 - 14, 6, 28);
                break;
        }
    }
    static void DipingiNucleo(K& c) {
        // la console del Nucleo: colonna con sfera di energia e anelli del codice
        c.fillStyle(V("rgba(0,0,0,0.4)")); c.beginPath(); c.ellipse(160, 232, 140, 8, 0, 0, TAU); c.fill();
        c.fillStyle(lg(0, 150, 0, 236, { "#5a6070", "#2a2e38", "#14161c" }));
        c.beginPath(); c.moveTo(40, 236); c.lineTo(70, 160); c.lineTo(250, 160); c.lineTo(280, 236); c.closePath(); c.fill();
        c.strokeStyle(V("#0a0a10")); c.lineWidth(2.5f); c.stroke();
        for (int q = 0; q < 7; q++) { c.fillStyle(V(q % 2 ? "#4ff0ff" : "#c870ff")); c.fillRect(90 + q * 22.f, 186, 12, 8); }
        c.fillStyle(lg(120, 0, 200, 0, { "#3a3e48", "#8a90a0", "#2a2e38" })); c.fillRect(130, 60, 60, 102);
        c.lighter();
        c.fillStyle(rgs(160, 56, 0, 70, { { 0, "rgba(255,255,255,0.95)" }, { 0.3f, "rgba(120,240,255,0.7)" }, { 1, "rgba(120,80,255,0)" } }));
        c.beginPath(); c.arc(160, 56, 70, 0, TAU); c.fill();
        c.normal();
        c.strokeStyle(V("#c870ff")); c.lineWidth(4); c.beginPath(); c.ellipse(160, 56, 54, 14, 0.3f, 0, TAU); c.stroke();
        c.strokeStyle(V("#4ff0ff")); c.lineWidth(3); c.beginPath(); c.ellipse(160, 56, 46, 12, -0.5f, 0, TAU); c.stroke();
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
        Caso r; r.Semina(Mescola(fisso > 0 ? (uint64_t)fisso * 7919ull : seme, (uint64_t)settore + 101));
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
        Caso q; q.Semina(Mescola(seme, (uint64_t)settore * 31 + 7));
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
        robot.clear(); scariche.clear();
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
        if (getenv("LINCE_TRACCIA")) printf("colpita t=%.1f stanza %d x=%.0f y=%.0f da %.0f capriola %d\n", tempo, stanza, px, py, daX, (int)capriola);
        tempoRim -= pen;
        regista.VitaPersa();
        tInvuln = 2.2f; tColpito = 0.6f; tLampo = 0.35f; tScosse = 0.4f;
        cercando = -1;
        if (suLift < 0) { vx = (px < daX ? -1 : 1) * 380.0f; vy = -420; aTerra = false; capriola = false; }
        testi.push_back({ { px, py - 190 }, "-" + std::to_string((int)pen) + " s", 1.4f, Hex(0xff5a5a) });
        part.Esplosione({ px, py - 80 }, Hex(0x7af6ff), 26, 420, 5, 0.6f);
        Suona("li_colpito");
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
        part.Aggiorna(dt);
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
            for (auto& r : robot) { r.tStun = dur; r.tCarica = 0; }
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
                if (!aTerra) { Suona("li_atterra", 0.45f); part.Esplosione({ px, s }, ConAlfa(WHITE, 0.6f), 8, 120, 3, 0.3f); }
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
        if (tCercaSuono <= 0) { Suona("li_cerca", 0.4f, Vis(0.85f, 1.2f)); tCercaSuono = 0.22f; }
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
    void AggiornaRobot(float dt) {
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
            switch (comp) {
                case 0:   // pattuglia
                    r.allarme = false;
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
                    r.allarme = vede;
                    if (vede) r.dir = px > r.x ? 1 : -1;
                    r.x += r.dir * v * (vede ? 2.2f : 1.0f) * dt;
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
                    r.allarme = false;
                    r.x += r.dir * v * dt;
                    if (r.x < r.min) { r.x = r.min; r.dir = 1; }
                    if (r.x > r.max) { r.x = r.max; r.dir = -1; }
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
        if (getenv("LINCE_TRACCIA") && autoTic % 300 == 0) printf("  t=%.0f set %d stanza %d (%.0f,%.0f) suLift %d obiettivo stanza %d piano %d x %.0f fr %d/%d tempo %.0f\n", tempo, settore, stanza, px, py, suLift, gS, gP, gX, frammenti, frammentiTot, tempoRim);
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
            DrawTexturePro(gSfondi[settore % 6], { 0, 0, (stanza % 2 ? -1.0f : 1.0f) * 1280, 720 }, { sx - 10, sy - 10, 1940, 1100 }, { 0, 0 }, 0, WHITE);
        // il numero della stanza sul muro
        Scritta(TextFormat("%c-%d", 'A' + st.r, st.c + 1), 1920 - MURO - 70, HUD + 40, 34, ConAlfa(luce, 0.35f), 0, false);

        // pozzi degli ascensori (dietro)
        for (size_t k = 0; k < st.pozzi.size(); k++) {
            const Pozzo& pz = st.pozzi[k];
            float top = pz.su ? HUD : FY[pz.alto] - 210, bot = FY[3] + (pz.giu ? 60 : 0);
            DrawRectangleGradientH((int)(pz.x - LIFT_W / 2 - 6), (int)top, (int)(LIFT_W + 12), (int)(bot - top), Hex(0x000000, 150), Hex(0x000000, 110));
            for (int lato = -1; lato <= 1; lato += 2) {
                float rx = pz.x + lato * (LIFT_W / 2 + 2);
                DrawRectangle((int)rx - 4, (int)top, 8, (int)(bot - top), Hex(0x3a3e48));
                DrawRectangle((int)rx - 1, (int)top, 2, (int)(bot - top), ConAlfa(luce, 0.5f));
            }
            for (float y = top + 20; y < bot; y += 60) DrawLineEx({ pz.x - LIFT_W / 2, y }, { pz.x + LIFT_W / 2, y + 40 }, 2, Hex(0x2a2e38, 120));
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
                DrawTexturePro(gMobili[m.tipo], { 0, 0, (float)gMobili[m.tipo].width, (float)gMobili[m.tipo].height }, { m.x - w / 2 - 10, base - h - 10, w + 20, h + 20 }, { 0, 0 }, 0, tinta);
        }
        // console del Nucleo
        if (st.nucleo) {
            float x = st.nucleoX, b = FY[3];
            Bagliore(x, b - 200, 260, ConAlfa(Hex(0xc870ff), 0.25f + 0.1f * std::sin(tempo * 3)));
            DrawTexturePro(gNucleo, { 0, 0, 640, 480 }, { x - 160, b - 236, 320, 240 }, { 0, 0 }, 0, WHITE);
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
                DrawRectangleGradientV(x0, (int)y, w, (int)h, pav, ConAlfa(Color{ (unsigned char)(pav.r / 3), (unsigned char)(pav.g / 3), (unsigned char)(pav.b / 3), 255 }, 1));
                DrawRectangle(x0, (int)y, w, 3, ConAlfa(WHITE, 0.45f));
                DrawRectangle(x0, (int)y + 3, w, 2, ConAlfa(luce, 0.35f));
                if (f < 3) {
                    DrawRectangle(x0, (int)(y + h - 3), w, 3, Hex(0x000000, 140));
                    for (int q = x0 + 30; q < x0 + w - 10; q += 90) DrawRectangle(q, (int)(y + 9), 40, 3, Hex(0x000000, 60));
                }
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
            DrawLineEx({ pz.x - 30, top }, { pz.x - 30, y }, 3, Hex(0x14161c));
            DrawLineEx({ pz.x + 30, top }, { pz.x + 30, y }, 3, Hex(0x14161c));
            DrawRectangleGradientV((int)(pz.x - LIFT_W / 2), (int)y, (int)LIFT_W, 22, Hex(0xc8ccd8), Hex(0x4a4e58));
            for (int q = 0; q < 8; q++) DrawTriangle({ pz.x - LIFT_W / 2 + q * 19.0f, y + 22 }, { pz.x - LIFT_W / 2 + q * 19.0f + 9, y + 22 }, { pz.x - LIFT_W / 2 + q * 19.0f + 9, y + 12 }, Hex(0xffc020));
            DrawRectangle((int)(pz.x - LIFT_W / 2), (int)y, (int)LIFT_W, 3, WHITE);
            bool muove = std::fabs(lifts[stanza][k].y - lifts[stanza][k].dest) > 0.01f;
            Color lc = muove ? Hex(0xffb03a) : Hex(0x5aff7a);
            for (int lato = -1; lato <= 1; lato += 2) { DrawCircleV({ pz.x + lato * (LIFT_W / 2 - 10), y + 11 }, 4, lc); Bagliore(pz.x + lato * (LIFT_W / 2 - 10), y + 11, 22, ConAlfa(lc, 0.6f)); }
        }
        // robot
        for (auto& r : robot) {
            int comp = ComportamentoRobot(r.tipo);
            float h = ROB_H[comp];
            int fot = r.allarme ? 6 : (int)(r.t * 8) % 6;
            if (comp == 1 && !r.allarme) fot = (int)(r.t * 2) % 6;
            if (r.tStun > 0) fot = 0;
            Color tinta = r.tStun > 0 ? Color{ 140, 200, 255, 255 } : WHITE;
            Vector2 c = comp == 4 ? Vector2{ r.x, r.y } : Vector2{ r.x, r.y - h / 2 };
            if (comp != 4) DrawEllipse((int)r.x, (int)r.baseY, (int)(ROB_W[comp] * 0.45f), 6, Hex(0x000000, 90));
            if (!DisegnaGrafica(RobJ(r.tipo), c, h * 1.25f, r.allarme ? "attacco|corsa" : "corsa|fermo", r.t, r.dir < 0, tinta)) {
                float sc = comp == 4 ? 0.72f : h * 1.55f / 260;
                float oy = comp == 4 ? 30 * 0.72f : 0;
                Sprite(gRobot[r.tipo][fot], r.x, comp == 4 ? r.y + oy : r.baseY - 118 * sc + (r.y - r.baseY), sc, 0, tinta, r.dir < 0);
            }
            if (comp == 1 && r.tCarica > 0) Bagliore(r.x + r.dir * 40, FY[r.piano] - 70, 40 + r.tCarica * 60, ConAlfa(Hex(0xff3a3a), 0.7f));
            if (r.allarme && comp != 1) Scritta("!", r.x, r.y - h - 30, 40, Hex(0xff5050), 0);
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
        DisegnaAgente(sx, sy);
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
                DrawRectangleGradientH((int)x, (int)y0, (int)MURO, (int)(y1 - y0), lato ? muro : ConAlfa(muro, 1), Color{ (unsigned char)(muro.r / 2), (unsigned char)(muro.g / 2), (unsigned char)(muro.b / 2), 255 });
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
        int fot = AG_FERMO0 + ((int)(tAnim * 1.5f) % 2);
        std::string anim = "fermo";
        if (tColpito > 0) { fot = AG_COLPITO; anim = "colpito|fermo"; }
        else if (!aTerra) { fot = vy < 0 ? AG_SALTO : AG_CADUTA; anim = vy < 0 ? "salto|fermo" : "caduta|salto|fermo"; }
        else if (cercando >= 0) { fot = AG_CERCA0 + ((int)(tAnim * 6) % 2); anim = "attacco|fermo"; }
        else if (std::fabs(vx) > 1) { fot = AG_CORSA0 + ((int)(tAnim * 14) % 8); anim = "corsa|fermo"; }
        else if (tFineSettore >= 0) { fot = AG_VITTORIA; anim = "vittoria|fermo"; }
        Bagliore(px, py - 80, 90, ConAlfa(ColoreDi(Gen(), "coloreAccento", Hex(0x4ff0ff)), 0.10f));
        if (capriola) {
            // la capriola: il corpo raccolto ruota attorno al centro
            Vector2 c = { px + sx, py - PL_HT / 2 + sy };
            if (!DisegnaGrafica(Gen(), c, PL_H * 0.8f, "salto|fermo", tempo, dir < 0, WHITE, angolo))
                Sprite(gAgente[AG_SALTO], c.x, c.y, 0.40f, angolo, WHITE, dir < 0);
            return;
        }
        Vector2 c = { px + sx, py - PL_H / 2 + sy };
        if (!DisegnaGrafica(Gen(), c, PL_H, anim, tAnim, dir < 0))
            Sprite(gAgente[fot], px + sx, py - 79 + sy, 0.5f, 0, WHITE, dir < 0);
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
