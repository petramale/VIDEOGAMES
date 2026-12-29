// STELLARIA: l'Invasione dei Prismi - sparatutto a ondate (genere "invasori dallo spazio").
// Gioco originale di Mario Petramale - Elvantis. 30 ondate in 6 cieli, barriere a mattoncini che si
// consumano a ogni colpo, disco bonus, combo di colore, potenziamenti, eventi che cambiano ogni partita
// e alieni che imparano dove ti metti di solito.
#include "arcade.h"
#include "cose.h"
#include "sala_guerra.h"
#include "flusso.h"
#include "json.hpp"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <fstream>

using nlohmann::json;

namespace arcade {
namespace {
using namespace arte;

constexpr float TAU = 6.2831853f;
constexpr int RIGHE = 5, COLONNE = 11;
constexpr float PASSO_X = 112, PASSO_Y = 76;
constexpr float Y_GIOCATORE = 975;
constexpr int CB = 8;                       // lato di un mattoncino delle barriere
constexpr int BW = 24, BH = 17;             // barriera: 24 x 17 mattoncini
constexpr float Y_BARRIERE = 790;

const char* NOMI_CIELI[6] = { "Nebulosa Rosa", "Aurora Boreale", "Tempesta Ionica", "Anelli di Saturnia", "Corona del Sole", "Orizzonte Oscuro" };
// colori delle cinque specie di alieni (chiaro, scuro)
const unsigned COL_ALIENI[5][2] = { { 0xff4fd8, 0x8a0b72 }, { 0xff9a3c, 0x8a3a07 }, { 0x3cf0ff, 0x075a7a }, { 0x8dff4a, 0x2e6e08 }, { 0xffe34a, 0x7a5a05 } };
const unsigned COL_BARRIERE[6] = { 0x3cff9a, 0xffc84a, 0x6ae0ff, 0x7affc8, 0x7ad0ff, 0xff7ad8 };   // una tinta per cielo
const int PUNTI_SPECIE[5] = { 400, 300, 200, 200, 100 };

std::string HexS(unsigned c) { char b[8]; std::snprintf(b, sizeof b, "#%06x", c); return b; }

struct Alieno { float ox, oy; int specie; int vita; bool vivo; float lampo = 0; int tuffo = 0; float dx = 0, dy = 0, vx = 0, t = 0; };      // tuffo: 1 si lancia sul cannone, 2 torna al suo posto
struct Colpo { Vector2 p; float vy; int tipo; bool amico; bool laser = false; float t = 0; };
struct Capsula { Vector2 p; int tipo; };   // 0 triplo, 1 laser, 2 scudo, 3 rapido, 4 vita
struct Meteora { Vector2 p, v; float r, rot; int vita; };

// risorse condivise da tutte le partite (gioco e vetrina del menu): si dipingono una volta sola
Texture2D cannone{}, disco{}, capsTex[5]{}, meteoraTex[2]{};
sala::Girevole gAlieni[5];
std::string gFirma;   // i dati grafici con cui sono state dipinte le texture

class Stellaria : public GiocoArcade {
public:
    const char* Nome() const override { return "stellaria"; }
    std::string Titolo() const override { return "Stellaria: l'Invasione dei Prismi"; }
    const char* ChiaveEffetti() const override { return "ondate"; }
    int IndiceEffetti() const override { return (ondata - 1) % NOndate(); }
    std::string Tappa() const override { return "Ondata " + std::to_string(ondata) + " - " + NomeCielo(Cielo()); }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, A/D, levetta o mouse: muovi il cannone", "Spazio, J, clic sinistro o pulsante A: spara",
                 "Attento agli alieni che si lanciano su di te: scartano i colpi, ma valgono il doppio", "Colpisci alieni dello stesso colore di fila per la COMBO", "Le capsule danno colpo triplo, laser, scudo, fuoco rapido o una vita" };
    }
    Brano MusicaMenu() const override { return BranoDi(TestoDi(cfg["generale"], "musicaMenu", "Stellaria - Tema")); }

    // --- dati del progetto ---
    int NOndate() const { return cfg.contains("ondate") && cfg["ondate"].is_array() && !cfg["ondate"].empty() ? (int)cfg["ondate"].size() : 1; }
    const json& Ond() const { static const json vuoto = json::object(); return cfg.contains("ondate") && cfg["ondate"].is_array() && ondata - 1 < (int)cfg["ondate"].size() ? cfg["ondate"][ondata - 1] : vuoto; }
    const json& CieloJ(int k) const { static const json vuoto = json::object(); return cfg["cieli"].is_array() && k < (int)cfg["cieli"].size() ? cfg["cieli"][k] : vuoto; }
    const json& SpecieJ(int k) const { static const json vuoto = json::object(); return cfg["specie"].is_array() && k < (int)cfg["specie"].size() ? cfg["specie"][k] : vuoto; }
    std::string NomeCielo(int k) const { return TestoDi(CieloJ(k), "nome", NOMI_CIELI[k]); }
    Color ColSpecie(int sp, int i) const { return ColoreDi(SpecieJ(sp), i ? "scuro" : "chiaro", Hex(COL_ALIENI[sp][i])); }
    Color ColBarriere() const { return ColoreDi(CieloJ(Cielo()), "barriere", Hex(COL_BARRIERE[Cielo()])); }
    const json& Gen() const { return cfg["generale"]; }

    json Predefiniti() const override {
        json j;
        j["generale"] = { { "vite", 3 }, { "vitaExtra", 20000 }, { "vitaOgni", 50000 }, { "velocitaCannone", 760 }, { "colpi", 2 },
                          { "coloreCannone", "#5cff9a" }, { "musicaMenu", "Stellaria - Tema" }, { "fine", "STELLARIA E' SALVA!" } };
        const char* pc[6] = { "#ffb06b", "#b0fff0", "#c8b0ff", "#ffe0a0", "#fff6b0", "#2a1040" };
        const unsigned neb[6][4] = { { 0x07021a, 0x1a0b3d, 0x3b0d4f, 0xff3cb4 }, { 0x021018, 0x063040, 0x0b4a4a, 0x3cffb0 }, { 0x040414, 0x101040, 0x2a1050, 0x8a6aff },
                                     { 0x0a0610, 0x2a1820, 0x4a2a20, 0xffb06a }, { 0x120400, 0x401008, 0x6a2a08, 0xffd040 }, { 0x000000, 0x08040e, 0x140820, 0xb04aff } };
        const int pianeta[6] = { 1, 0, 0, 1, 0, 2 };
        for (int k = 0; k < 6; k++)
            j["cieli"].push_back({ { "nome", NOMI_CIELI[k] }, { "alto", HexS(neb[k][0]) }, { "medio", HexS(neb[k][1]) }, { "basso", HexS(neb[k][2]) },
                                   { "nebulosa", HexS(neb[k][3]) }, { "pianeta", pianeta[k] }, { "colorePianeta", pc[k] }, { "barriere", HexS(COL_BARRIERE[k]) },
                                   { "musica", std::string("Stellaria - ") + NOMI_CIELI[k] } });
        const char* nomi[5] = { "Prisma rosa", "Cuneo arancio", "Granchio azzurro", "Torre verde", "Stella d'oro" };
        for (int k = 0; k < 5; k++)
            j["specie"].push_back({ { "nome", nomi[k] }, { "chiaro", HexS(COL_ALIENI[k][0]) }, { "scuro", HexS(COL_ALIENI[k][1]) }, { "forma", k }, { "punti", PUNTI_SPECIE[k] } });
        for (int n = 1; n <= 30; n++)
            j["ondate"].push_back({ { "cielo", (n - 1) / 5 }, { "formazione", n <= 3 ? 1 : 0 }, { "riga1", 0 }, { "riga2", 1 }, { "riga3", 2 }, { "riga4", 3 }, { "riga5", 4 },
                                    { "evento", n % 5 == 0 ? 2 : n > 2 ? 5 : 0 }, { "velocita", 1.0 }, { "fuoco", 1.0 }, { "incursioni", n < 2 ? 0.0 : std::min(2.5, 0.6 + 0.07 * n) }, { "barriereNuove", n > 1 && (n - 1) % 5 == 0 },
                                    { "discesa", (n - 1) % 5 } });
        j["disco"] = { { "ogni", 22 }, { "velocita", 330 }, { "capsula", 0.5 } };
        j["capsule"] = { { "probabilita", 0.035 }, { "triplo", 12 }, { "laser", 7 }, { "rapido", 12 } };
        json su = json::object();
        for (auto& n : NomiSuoni()) su[n.first] = "";
        j["suoni"] = su;
        // effetti speciali realistici in alcune ondate (si cambiano nel campo "Effetti speciali")
        for (auto kv : { std::pair<int, int>{ 3, 4 }, { 6, 3 }, { 9, 7 }, { 12, 6 }, { 15, 12 } }) if (kv.first < (int)j["ondate"].size()) j["ondate"][kv.first]["effetti"] = kv.second;
        return j;
    }
    static std::vector<std::pair<std::string, std::string>> NomiSuoni() {
        return { { "st_sparo", "Sparo del cannone" }, { "st_laser", "Laser" }, { "st_alieno", "Alieno colpito" }, { "st_esplosione", "Cannone distrutto" },
                 { "st_passo0", "Passo della formazione 1" }, { "st_passo1", "Passo della formazione 2" }, { "st_passo2", "Passo della formazione 3" },
                 { "st_passo3", "Passo della formazione 4" }, { "st_sirena", "Sirena del disco" }, { "st_disco", "Disco colpito" }, { "st_capsula", "Capsula presa" },
                 { "st_mattone", "Mattoncino scheggiato" }, { "st_combo", "Combo" }, { "st_vita", "Vita extra" }, { "st_ondata", "Inizio ondata" },
                 { "st_scudo", "Scudo consumato" }, { "st_colpito", "Corazzato colpito" } };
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
        auto V = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "vero" } }; };
        json G = { { "chiave", "grafica" }, { "nome", "Grafica" }, { "tipo", "grafica" } };
        json Sf = { { "chiave", "sfondo" }, { "nome", "Sfondo" }, { "tipo", "sfondo" } };
        Cat("ondate", "Ondate", true, "Ogni ondata: in quale cielo, la forma della formazione, quale specie in ogni riga, l'evento speciale, velocita' e fuoco. "
            "Aggiungi o togli ondate: il gioco finisce dopo l'ultima.",
            { Rf("cielo", "Cielo", "cieli"), S("formazione", "Formazione", { "A sorpresa", "Rettangolo", "Rombo", "Scacchiera", "Due blocchi", "Freccia" }),
              Rf("riga1", "Riga 1 (in alto)", "specie", "(vuota)"), Rf("riga2", "Riga 2", "specie", "(vuota)"), Rf("riga3", "Riga 3", "specie", "(vuota)"),
              Rf("riga4", "Riga 4", "specie", "(vuota)"), Rf("riga5", "Riga 5 (in basso)", "specie", "(vuota)"),
              S("evento", "Evento", { "Nessuno", "Pioggia di meteore", "Corazzati in prima fila", "Doppio disco bonus", "Alieni frenetici", "A sorpresa (cambia ogni partita)" }),
              N("velocita", "Velocita' della formazione", 0.4, 2.5, 0.05, "%.2f"), N("fuoco", "Quanto sparano", 0.2, 3, 0.05, "%.2f"), N("incursioni", "Alieni che si lanciano sul cannone (0 = mai)", 0, 4, 0.1, "%.1f"),
              N("discesa", "Parte piu' in basso (righe)", 0, 6, 1), V("barriereNuove", "Barriere nuove all'inizio"),
              S("effetti", "Effetti speciali", VociEffettiArcade()) }, 1, 99, "Ondata");
        Cat("specie", "Alieni", true, "Le cinque specie di alieni: nome, colori del cristallo, forma e punti. I colori ridipingono gli alieni.",
            { T("nome", "Nome"), G, C("chiaro", "Colore chiaro"), C("scuro", "Colore scuro"), S("forma", "Forma", { "Prisma", "Cuneo", "Granchio", "Torre", "Stella" }),
              N("punti", "Punti", 10, 5000, 10) }, 5, 5, "Alieno");
        Cat("cieli", "Cieli", true, "Gli sfondi delle ondate: colori del cielo e della nebulosa, il pianeta, il colore delle barriere e la musica.",
            { T("nome", "Nome"), Sf, C("alto", "Cielo in alto"), C("medio", "Cielo a meta'"), C("basso", "Cielo in basso"), C("nebulosa", "Nebulosa"),
              S("pianeta", "Pianeta", { "Pianeta", "Pianeta con anelli", "Buco nero", "Nessuno" }), C("colorePianeta", "Colore del pianeta"),
              C("barriere", "Colore delle barriere"), B("musica", "Musica") }, 6, 6, "Cielo");
        Cat("generale", "Cannone e regole", false, "Le regole della partita e il cannone del giocatore.",
            { G, N("vite", "Vite all'inizio", 1, 9, 1), N("vitaExtra", "Prima vita extra a", 0, 200000, 1000), N("vitaOgni", "Poi una vita ogni", 1000, 500000, 1000),
              N("velocitaCannone", "Velocita' del cannone", 300, 1500, 20), N("colpi", "Colpi in volo insieme", 1, 6, 1), C("coloreCannone", "Colore del cannone"),
              B("musicaMenu", "Musica del menu"), T("fine", "Scritta della vittoria") });
        Cat("disco", "Disco bonus", false, "Il disco che passa in alto: ogni quanti secondi, quanto e' veloce, quante volte lascia una capsula.",
            { N("ogni", "Passa ogni (secondi)", 5, 120, 1), N("velocita", "Velocita'", 100, 900, 10), N("capsula", "Probabilita' di capsula", 0, 1, 0.05, "%.2f") });
        Cat("capsule", "Potenziamenti", false, "Le capsule lasciate dagli alieni: quanto spesso cadono e quanto durano le armi (secondi).",
            { N("probabilita", "Probabilita' per alieno", 0, 0.5, 0.005, "%.3f"), N("triplo", "Colpo triplo", 1, 60, 1), N("laser", "Laser", 1, 60, 1), N("rapido", "Fuoco rapido", 1, 60, 1) });
        json su = json::array();
        for (auto& n : NomiSuoni()) su.push_back({ { "chiave", n.first }, { "nome", n.second }, { "tipo", "effetto" } });
        Cat("suoni", "Effetti sonori", false, "Ogni suono del gioco: lascia 'predefinito' o scegli un effetto creato nella sezione Audio.", su);
        return voci;
    }
    int Tappe() const override { return NOndate(); }
    void IniziaDa(int tappa) override {
        ondata = std::max(1, std::min(NOndate(), tappa + 1));
        RicostruisciBarriere();
        IniziaOndata();
    }


    // --- stato della partita ---
    Caso caso;
    uint64_t seme = 1;
    Regista regista;
    int ondata = 1, vite = 3, prossimaVita = 20000, record = 0;
    std::vector<Alieno> alieni;
    float formX = 0, formY = 0, dir = 1, tPasso = 0, intervallo = 0.6f;
    int fotogramma = 0, nota = 0;
    float discesaIngresso = 0;            // gli alieni entrano dall'alto
    std::vector<Colpo> colpi;
    std::vector<Capsula> capsule;
    std::vector<Meteora> meteore;
    unsigned char barriere[4][BH][BW];
    float px = 960, tRicarica = 0, tInvulnerabile = 0, tMorto = 0;
    int arma = 0; float tArma = 0;        // 0 normale, 1 triplo, 2 laser, 3 rapido
    bool scudo = false;
    float tDisco = 12, discoX = -999, discoDir = 1; bool discoVivo = false; float tSirena = 0;
    int comboSpecie = -1, combo = 0; float tCombo = 0;
    float tOndata = 0, tScritta = 0, tFineOndata = -1;
    int evento = 0;                       // 0 niente, 1 meteore, 2 corazzati, 3 disco doppio, 4 alieni veloci
    float tMeteore = 0;
    std::string scritta, sottoScritta;
    float tScosse = 0, pxPrima = 960;
    static float Hash01S(unsigned h) { return sala::Hash01(h); }
    Particelle part;
    struct Testo { Vector2 p; std::string t; float vita; Color c; };
    std::vector<Testo> testi;


    int Cielo() const { return std::max(0, std::min(5, IntDi(Ond(), "cielo", (ondata - 1) / 5))); }

    void Prepara() override {
        PreparaGrafica();
        PreparaSuoni();
    }

    // ======================= GRAFICA (Pennello) =======================
    void PreparaGrafica() {
        std::string firma = cfg["cieli"].dump() + cfg["specie"].dump() + TestoDi(Gen(), "coloreCannone");
        if (cannone.id && firma == gFirma) return;
        if (cannone.id) {   // i colori sono cambiati nello Studio: si ridipinge
            UnloadTexture(cannone); UnloadTexture(disco); for (auto& t : meteoraTex) UnloadTexture(t);
            for (auto& t : capsTex) UnloadTexture(t);
        }
        gFirma = firma;
        for (int sp = 0; sp < 5; sp++) {
            int forma = std::max(0, std::min(4, IntDi(SpecieJ(sp), "forma", sp))); Color a = ColSpecie(sp, 0), b = ColSpecie(sp, 1);
            CreaAlieno(gAlieni[sp], forma, a, b);
        }
        { mezzi::Tinte t; t.corpo = ColoreDi(Gen(), "coloreCannone", Hex(0x5cff9a)); t.ali = Mescola(t.corpo, WHITE, 0.6f); t.vetro = Hex(0x3a7ad8); cannone = mezzi::Quadro(320, 320, mezzi::NAVETTA, t, 0, 78, 0.97f); }
        { mezzi::Tinte t; t.corpo = Hex(0xd83a34); t.ali = Hex(0xffd870); disco = mezzi::Quadro(384, 200, mezzi::DISCO, t, 0, 12, 0.98f); }
        for (int i = 0; i < 2; i++) meteoraTex[i] = mezzi::Quadro(192, 192, mezzi::ASTEROIDE, { Hex(i ? 0x8a6a58 : 0x7a7068) }, 80.0f * i, 20 + 40 * i, 0.97f);
        const unsigned capCol[5] = { 0xffc81a, 0xe8302a, 0x2a8ae8, 0x3ac83a, 0xe84a9a };
        for (int i = 0; i < 5; i++) capsTex[i] = cose::Fotografa([&](scu::Modello& M) {      // una sfera di vetro colorato in due anelli d'oro
            M.Nuova(scu::UMIDO, 0.022f, 0.05f, 0.1f).Palla(0, { 0, 0, 0 }, 0.50f, Hex(capCol[i]), 0.02f);
            scu::Pelle& m = M.Nuova(scu::METALLO, 0.018f, 0.2f, 0.3f); for (int q = 0; q < 24; q++) { float u = q * TAU / 24, w = (q + 1) * TAU / 24; for (float y : { 0.34f, -0.34f }) m.Arto(0, { 0.40f * std::cos(u), y, 0.40f * std::sin(u) }, { 0.40f * std::cos(w), y, 0.40f * std::sin(w) }, 0.05f, 0.05f, { 226, 184, 80, 255 }, 0.01f); }
        }, 0.58f, 0, 14, 128);
    }
    // Le cinque creature di Stellaria, scolpite di fronte (il muso guarda chi gioca), sei pose ciascuna.
    static void CreaAlieno(sala::Girevole& g, int forma, Color a, Color b) {
        if (g.Uguale(TextFormat("alieno %d %d %d", forma, ColorToInt(a), ColorToInt(b)))) return;
        g.Butta(); g.dir = 1; g.pose = 6; g.mezzo = 1.15f; g.alto = 0; Color ch = Mescola(a, WHITE, 0.45f), sc = Mescola(b, BLACK, 0.25f);
        for (int f = 0; f < 6; f++) { float s = std::sin(f * TAU / 6), c = std::cos(f * TAU / 6); g.v.push_back(cose::Fotografa([&](scu::Modello& M) { Scolpisci(M, forma, s, c, a, b, ch, sc); }, 1.15f, 0, 10, 192)); }
    }
    static void Bulbo(scu::Modello& M, float x, float y, float z, float r, Color iride, bool fessura) {      // un occhio vero, con la pupilla
        scu::Pelle& o = M.Nuova(scu::UMIDO, 0.014f, 0.02f, 0.05f); o.Palla(0, { x, y, z }, r, { 244, 240, 226, 255 }, 0.004f);
        o.dipingi = [=](Vector3 q, Vector3, Color k) { float dx = q.x - x, dy = q.y - y, d = std::hypot(dx, dy) / r, p = fessura ? std::hypot(dx * 3.2f, dy * 0.9f) / r : d; if (q.z < z) return k; if (p < 0.30f) return Color{ 12, 8, 14, 255 }; if (d < 0.62f) return Mescola(iride, BLACK, d > 0.54f ? 0.6f : 0.25f * (1 - d)); return k; };
    }
    static void Scolpisci(scu::Modello& M, int forma, float s, float c, Color a, Color b, Color ch, Color sc) {
        using namespace scu; Pelle& p = M.Nuova(forma == 0 ? UMIDO : forma == 4 ? PELLE : GUSCIO, 0.022f, forma == 0 ? 0.08f : 0.28f, 0.6f);
        switch (forma) {
        case 0: {      // medusa: la cupola pulsa, i tentacoli ondeggiano
            float k = 1 + 0.07f * s; p.Uovo(0, { 0, 0.22f, 0 }, { 0.62f * k, 0.50f / k, 0.52f * k }, a, 0.05f); for (int i = 0; i < 11; i++) { float u = i * TAU / 11; p.Palla(0, { 0.56f * k * std::cos(u), 0.02f, 0.46f * k * std::sin(u) }, 0.12f, ch, 0.06f); }
            for (int i = 0; i < 7; i++) { float x = -0.42f + i * 0.14f, z = 0.18f * std::cos(i * 2.0f), w = 0.12f * std::sin(i * 1.3f + s * 1.6f); p.Arto(0, { x, 0.0f, z }, { x + w, -0.42f, z }, 0.055f, 0.045f, b, 0.03f); p.Arto(0, { x + w, -0.42f, z }, { x - w * 0.8f, -0.82f + 0.05f * c, z }, 0.045f, 0.014f, ch, 0.02f); }
            p.dipingi = [=](Vector3 q, Vector3, Color k2) { float m = std::sin(q.x * 13) * std::sin(q.y * 12 + 1) * std::sin(q.z * 11); return q.y > 0.1f && m > 0.35f ? Mescola(k2, WHITE, 0.55f) : Mescola(k2, b, 0.4f * std::max(0.0f, 0.4f - q.y)); };
            for (float x : { -0.22f, 0.22f }) Bulbo(M, x, 0.20f, 0.44f, 0.145f, { 255, 214, 60, 255 }, true); break;
        }
        case 1: {      // cuneo: uno scarabeo corazzato con le corna, ali che si aprono
            p.Uovo(0, { 0, 0.02f, 0 }, { 0.46f, 0.40f, 0.40f }, a, 0.04f); p.Uovo(0, { 0, 0.10f, 0.26f }, { 0.32f, 0.26f, 0.26f }, b, 0.05f); float ap = 0.10f + 0.10f * s;
            for (float k : { 1.0f, -1.0f }) { p.Uovo(0, { k * (0.50f + ap), 0.10f + 0.3f * ap, -0.10f }, { 0.44f, 0.15f, 0.30f }, ch, 0.03f, { 0, 0, k * (18 + 60 * ap) }); p.Arto(0, { k * 0.18f, 0.30f, 0.30f }, { k * 0.40f, 0.66f, 0.34f }, 0.075f, 0.05f, sc, 0.03f); p.Arto(0, { k * 0.40f, 0.66f, 0.34f }, { k * 0.24f, 0.92f, 0.38f }, 0.05f, 0.012f, { 236, 220, 190, 255 }, 0.02f); for (int i = 0; i < 3; i++) { float x = k * (0.26f + 0.15f * i); p.Arto(0, { x * 0.7f, -0.24f, 0.10f }, { x * 1.35f, -0.46f - 0.03f * (i % 2 ? s : -s), 0.24f }, 0.05f, 0.04f, sc, 0.02f); p.Arto(0, { x * 1.35f, -0.46f - 0.03f * (i % 2 ? s : -s), 0.24f }, { x * 1.15f, -0.76f + 0.05f * (i % 2 ? s : -s), 0.26f }, 0.04f, 0.012f, sc, 0.01f); } p.Arto(0, { k * 0.12f, -0.08f, 0.48f }, { k * 0.05f, -0.26f, 0.56f }, 0.045f, 0.012f, { 236, 220, 190, 255 }, 0.01f); }
            for (float x : { -0.17f, 0.17f }) Bulbo(M, x, 0.14f, 0.45f, 0.11f, { 255, 60, 30, 255 }, true); break;
        }
        case 2: {      // granchio: chele che si aprono e chiudono, occhi su peduncoli
            p.Uovo(0, { 0, 0, 0 }, { 0.54f, 0.30f, 0.42f }, a, 0.04f); for (int i = -2; i <= 2; i++) p.Palla(0, { i * 0.20f, 0.25f - 0.03f * i * i, 0.10f }, 0.085f, ch, 0.05f); float ap = 0.10f + 0.07f * s;
            for (float k : { 1.0f, -1.0f }) { p.Arto(0, { k * 0.46f, 0, 0.16f }, { k * 0.80f, 0.14f + 0.05f * s * k, 0.24f }, 0.09f, 0.075f, b, 0.03f); p.Uovo(0, { k * 0.86f, 0.30f + 0.05f * s * k, 0.26f }, { 0.13f, 0.19f, 0.12f }, a, 0.03f); p.Arto(0, { k * 0.80f, 0.42f + 0.05f * s * k, 0.26f }, { k * (0.74f - ap), 0.70f, 0.28f }, 0.07f, 0.014f, ch, 0.02f); p.Arto(0, { k * 0.92f, 0.42f + 0.05f * s * k, 0.26f }, { k * (0.90f + ap * 0.6f), 0.68f, 0.28f }, 0.06f, 0.014f, ch, 0.02f);
                for (int i = 0; i < 3; i++) { float x = k * (0.24f + 0.17f * i), u = 0.05f * std::sin(i * 2.1f + (k > 0 ? 0 : 3.1f)) * c; p.Arto(0, { x, -0.16f, 0 }, { x * 1.5f, -0.30f + u, 0.10f }, 0.05f, 0.045f, b, 0.02f); p.Arto(0, { x * 1.5f, -0.30f + u, 0.10f }, { x * 1.42f, -0.66f + u, 0.12f }, 0.045f, 0.012f, sc, 0.01f); } p.Arto(0, { k * 0.18f, 0.20f, 0.24f }, { k * 0.22f, 0.46f, 0.30f }, 0.055f, 0.05f, b, 0.03f); }
            for (int i = -3; i <= 3; i++) p.Arto(0, { i * 0.065f, -0.08f, 0.40f }, { i * 0.065f, -0.18f, 0.42f }, 0.026f, 0.008f, { 240, 226, 200, 255 }, 0.004f); for (float x : { -0.22f, 0.22f }) Bulbo(M, x, 0.52f, 0.32f, 0.125f, { 40, 220, 160, 255 }, false); break;
        }
        case 3: {      // torre: un grande occhio in un guscio di carne, con quattro occhietti
            p.Uovo(0, { 0, -0.04f, 0 }, { 0.54f, 0.50f, 0.46f }, a, 0.04f); p.Arto(0, { 0, 0.36f, 0 }, { 0.05f * s, 0.74f, 0 }, 0.17f, 0.10f, b, 0.08f); p.Palla(0, { 0.05f * s, 0.80f, 0 }, 0.13f, ch, 0.04f); p.Togli({ 0, 0.02f, 0.50f }, { 0.27f, 0.20f + 0.02f * c, 0.20f }, 0.05f);
            for (float k : { 1.0f, -1.0f }) { p.Arto(0, { k * 0.42f, 0.22f, 0.05f }, { k * 0.78f, 0.42f + 0.06f * s * k, 0.10f }, 0.075f, 0.055f, b, 0.04f); for (int i = 0; i < 2; i++) { float x = k * (0.18f + 0.24f * i); p.Arto(0, { x, -0.42f, 0.05f }, { x * 1.25f + 0.05f * s, -0.80f, 0.12f }, 0.10f, 0.02f, b, 0.05f); } }
            p.dipingi = [=](Vector3 q, Vector3, Color k2) { float m = std::sin(q.x * 17 + std::sin(q.y * 9)) * std::sin(q.y * 15); return m > 0.45f ? Mescola(k2, b, 0.7f) : k2; };
            Bulbo(M, 0, 0.02f, 0.27f, 0.24f, { 255, 140, 20, 255 }, true); for (float k : { 1.0f, -1.0f }) Bulbo(M, k * 0.80f, 0.46f + 0.06f * s * k, 0.13f, 0.09f, { 255, 220, 40, 255 }, false); break;
        }
        default: {      // stella: cinque braccia con le ventose, bocca di denti al centro
            for (int i = 0; i < 5; i++) { float u = TAU / 4 + i * TAU / 5 + 0.05f * s, w = u + 0.16f * std::sin(s * 1.4f + i); Vector3 m{ 0.44f * std::cos(u), 0.44f * std::sin(u), 0.05f }, e{ 0.90f * std::cos(w), 0.90f * std::sin(w), 0.16f + 0.08f * c }; p.Arto(0, { 0, 0, 0 }, m, 0.27f, 0.17f, a, 0.10f); p.Arto(0, m, e, 0.17f, 0.05f, a, 0.06f); for (int q = 1; q < 5; q++) { float t = q / 5.0f; p.Palla(0, { m.x * (1 - t) + e.x * t, m.y * (1 - t) + e.y * t, 0.20f - 0.08f * t + (e.z - 0.05f) * t }, 0.055f - 0.007f * q, ch, 0.015f); } }
            p.Togli({ 0, -0.13f, 0.30f }, { 0.17f, 0.07f + 0.025f * s, 0.14f }, 0.03f); for (int i = -2; i <= 2; i++) p.Arto(0, { i * 0.06f, -0.06f, 0.25f }, { i * 0.06f, -0.12f, 0.27f }, 0.024f, 0.006f, { 246, 236, 214, 255 }, 0.004f);
            for (float x : { -0.14f, 0.14f }) Bulbo(M, x, 0.10f, 0.22f, 0.115f, { 220, 40, 60, 255 }, false); break;
        }
        }
    }

    // ======================= SUONI =======================
    void PreparaSuoni() {
        CreaSuono("st_sparo", 0.22f, [](float t) { float f = 1500 * std::exp(-t * 14) + 260; return 0.45f * Onda(0, f * t * 1.0f) * Inviluppo(t, 0.002f, 0.22f, 1.5f) + 0.15f * Rumore() * Inviluppo(t, 0, 0.03f); });
        CreaSuono("st_laser", 0.5f, [](float t) { return 0.35f * Onda(2, (900 + 300 * std::sin(t * 60)) * t) * Inviluppo(t, 0.01f, 0.5f, 1); });
        CreaSuono("st_alieno", 0.45f, [](float t) { static float y = 0; float n = Rumore(); y += (n - y) * (0.6f - t); float f = 420 * std::exp(-t * 6); return 0.55f * y * Inviluppo(t, 0, 0.45f, 2) + 0.3f * Onda(0, f * t) * Inviluppo(t, 0, 0.18f, 2); });
        CreaSuono("st_esplosione", 1.4f, [](float t) { static float y = 0; float n = Rumore(); y += (n - y) * 0.18f; return 0.9f * y * Inviluppo(t, 0.005f, 1.4f, 2.2f) + 0.4f * Onda(3, (90 * std::exp(-t * 2)) * t) * Inviluppo(t, 0, 0.8f, 2); });
        const float passi[4] = { 98, 87.3f, 77.8f, 73.4f };
        for (int i = 0; i < 4; i++) {
            float f = passi[i];
            CreaSuono("st_passo" + std::to_string(i), 0.16f, [f](float t) { return 0.75f * (0.7f * Onda(0, f * t) + 0.3f * Onda(1, f * 2 * t)) * Inviluppo(t, 0.003f, 0.16f, 1.6f); });
        }
        CreaSuono("st_sirena", 0.5f, [](float t) { float f = 760 + 240 * std::sin(t * TAU * 8); return 0.25f * Onda(1, f * t) * Inviluppo(t, 0.02f, 0.5f, 0.3f); });
        CreaSuono("st_disco", 0.9f, [](float t) { int n = (int)(t * 14); static const float sc[] = { 523, 659, 784, 1047, 1319, 1568, 2093 }; return 0.35f * Onda(0, sc[n % 7] * t) * Inviluppo(t, 0, 0.9f, 1); });
        CreaSuono("st_capsula", 0.5f, [](float t) { int n = (int)(t * 16); float f = 440 * std::pow(2.0f, n / 12.0f * 3); return 0.3f * Onda(0, f * t) * Inviluppo(t, 0, 0.5f, 1); });
        CreaSuono("st_mattone", 0.08f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 0.08f, 3); });
        CreaSuono("st_combo", 0.25f, [](float t) { return 0.3f * (Onda(3, 1760 * t) + 0.5f * Onda(3, 2637 * t)) * Inviluppo(t, 0, 0.25f, 2); });
        CreaSuono("st_vita", 0.9f, [](float t) { static const float m[] = { 784, 988, 1175, 1568, 1175, 1568 }; int n = std::min(5, (int)(t * 7)); return 0.3f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.9f, 0.6f); });
        CreaSuono("st_ondata", 1.2f, [](float t) { static const float m[] = { 392, 523, 659, 784 }; int n = std::min(3, (int)(t * 5)); return 0.3f * (Onda(2, m[n] * t) * 0.5f + Onda(0, m[n] * 0.5f * t) * 0.3f) * Inviluppo(t, 0, 1.2f, 0.7f); });
        CreaSuono("st_scudo", 0.4f, [](float t) { return 0.3f * Onda(3, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.4f, 1); });
        CreaSuono("st_colpito", 0.2f, [](float t) { return 0.3f * Onda(0, 200 * t) * Inviluppo(t, 0, 0.2f, 2); });
    }
    std::vector<Brano> BraniPredefiniti() const override {
        std::vector<Brano> b;
        b.push_back(CreaBrano("Stellaria - Nebulosa Rosa", 112, 8, {
            { "Sintetizzatore", 0, 0.32f, "E5:1 G5:1 B5:2 A5:1 G5:1 E5:2 D5:1 E5:1 G5:2 F#5:2 B4:2 E5:1 G5:1 B5:2 C6:2 B5:1 A5:1 G5:2 A5:1 G5:1 F#5:4" },
            { "Basso", 2, 0.4f, "E2:1 E3:1 E2:1 E3:1 C2:1 C3:1 C2:1 C3:1 D2:1 D3:1 D2:1 D3:1 B1:1 B2:1 B1:1 B2:1" },
            { "Batteria", 4, 0.45f, "K...S...K.K.S...", true } }));
        b.push_back(CreaBrano("Stellaria - Aurora Boreale", 96, 8, {
            { "Campane", 3, 0.38f, "A5:2 E5:2 C#6:2 B5:2 A5:3 E5:1 F#5:4 D6:2 C#6:2 B5:2 A5:2 G#5:4 E5:4" },
            { "Pad", 1, 0.25f, "A3:8 F#3:8 D3:8 E3:8" },
            { "Battito", 4, 0.3f, "K.......K..hS...", true } }));
        b.push_back(CreaBrano("Stellaria - Tempesta Ionica", 132, 8, {
            { "Guida", 2, 0.28f, "D5:1 D5:1 F5:1 D5:1 G5:1 D5:1 A5:1 G5:1 F5:1 D5:1 C5:1 D5:1 A4:2 C5:2 D5:1 D5:1 F5:1 D5:1 A5:1 D5:1 C6:1 A5:1 G5:2 F5:2 E5:4" },
            { "Basso", 0, 0.38f, "D2:1 D2:1 D3:1 D2:1 Bb1:1 Bb1:1 Bb2:1 Bb1:1 C2:1 C2:1 C3:1 C2:1 A1:1 A1:1 A2:1 A1:1" },
            { "Batteria", 4, 0.5f, "K.hhS.hhK.KhS.hh", true } }));
        b.push_back(CreaBrano("Stellaria - Anelli di Saturnia", 104, 8, {
            { "Flauto", 3, 0.36f, "G5:3 A5:1 B5:2 D6:2 C6:2 B5:2 A5:4 E5:2 G5:2 A5:2 B5:2 G5:4 D5:4" },
            { "Arpeggio", 1, 0.2f, "G3:1 B3:1 D4:1 G4:1 E3:1 G3:1 B3:1 E4:1 C3:1 E3:1 G3:1 C4:1 D3:1 F#3:1 A3:1 D4:1" },
            { "Basso", 3, 0.45f, "G1:4 E1:4 C2:4 D2:4" },
            { "Spazzole", 4, 0.3f, "K..h..h.K..hS.h.", true } }));
        b.push_back(CreaBrano("Stellaria - Corona del Sole", 140, 8, {
            { "Ottoni", 2, 0.3f, "C5:2 E5:1 G5:1 C6:2 B5:1 A5:1 G5:2 E5:2 F5:2 A5:1 C6:1 D6:2 C6:1 B5:1 C6:4 G5:4" },
            { "Basso", 0, 0.4f, "C2:1 C3:1 C2:1 C3:1 A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 F1:1 F2:1 G1:1 G2:1 G1:1 G2:1" },
            { "Batteria", 4, 0.5f, "K.h.S.hhK.h.S.ho", true } }));
        b.push_back(CreaBrano("Stellaria - Orizzonte Oscuro", 88, 8, {
            { "Organo", 2, 0.26f, "B4:2 D5:2 F#5:2 G5:2 F#5:4 D5:2 B4:2 C5:2 E5:2 G5:2 A5:2 G5:8" },
            { "Basso", 3, 0.5f, "B1:8 G1:8 C2:8 F#1:8" },
            { "Tamburo", 4, 0.4f, "K.......S..K....", true } }));
        b.push_back(CreaBrano("Stellaria - Tema", 120, 8, {
            { "Melodia", 0, 0.32f, "A4:1 C5:1 E5:1 A5:1 G5:2 E5:2 F5:1 E5:1 D5:1 C5:1 D5:2 E5:2 A4:1 C5:1 E5:1 A5:1 B5:2 C6:2 B5:1 A5:1 G5:1 E5:1 A5:4" },
            { "Basso", 2, 0.4f, "A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 F1:1 F2:1 G1:1 G2:1 G1:1 G2:1 E1:1 E2:1 E1:1 E2:1" },
            { "Arpeggio", 1, 0.16f, "A4:1 C5:1 E5:1 C5:1 F4:1 A4:1 C5:1 A4:1 G4:1 B4:1 D5:1 B4:1 E4:1 G#4:1 B4:1 G#4:1" },
            { "Batteria", 4, 0.45f, "K...S...K.K.S..h", true } }));
        return b;
    }

    // ======================= PARTITA =======================
    void Nuova(uint64_t s, int g) override {
        seme = s; giocatore = g;
        caso.Semina(s ^ 0x5157ull);
        regista = Regista{};
        ondata = 1; vite = IntDi(Gen(), "vite", 3); prossimaVita = IntDi(Gen(), "vitaExtra", 20000); punteggio = 0; tempo = 0;
        finito = vinto = false; puntiDiControllo = 0;
        arma = 0; tArma = 0; scudo = false; px = 960; tMorto = 0; tInvulnerabile = 0;
        colpi.clear(); capsule.clear(); meteore.clear(); part.v.clear(); testi.clear();
        LeggiRecord();
        RicostruisciBarriere();
        IniziaOndata();
    }
    void LeggiRecord() {
        std::ifstream f(FileAccanto(".record"));
        record = 0;
        if (f) f >> record;
    }
    void ScriviRecord() {
        if (punteggio <= record) return;
        record = punteggio;
        std::ofstream f(FileAccanto(".record"));
        if (f) f << record;
    }
    void RicostruisciBarriere() {
        for (int b = 0; b < 4; b++)
            for (int j = 0; j < BH; j++)
                for (int i = 0; i < BW; i++) {
                    bool pieno = true;
                    if (j < 5 && (i < 5 - j || i > BW - 6 + j)) pieno = false;          // angoli smussati in alto
                    if (j >= BH - 6 && i >= 7 && i < BW - 7) {                            // arco in basso
                        int d = std::min(i - 7, BW - 8 - i);
                        if (j - (BH - 6) >= 2 - d) pieno = false;
                    }
                    barriere[b][j][i] = pieno ? 3 : 0;   // 3 = intatto, 2 e 1 = incrinato
                }
    }
    float BarrieraX(int b) const { return 330 + b * 420 - BW * CB / 2.0f; }

    void IniziaOndata() {
        casoInizioOndata = caso.s;
        alieni.clear();
        const json& o = Ond();
        int forma = IntDi(o, "formazione", 0) - 1;               // -1 = a sorpresa
        if (forma < 0) forma = caso.I(0, 4);
        forma = std::min(4, forma);
        evento = IntDi(o, "evento", 0);
        if (evento == 5) evento = caso.P(0.35f) ? (caso.I(1, 4) == 2 ? 1 : caso.I(1, 4)) : 0;   // a sorpresa: cambia a ogni partita
        evento = std::max(0, std::min(4, evento));
        // specie per riga (dai dati); con "a sorpresa" l'ordine dei colori cambia con il seme (partite uniche)
        int specie[RIGHE];
        const char* chiavi[RIGHE] = { "riga1", "riga2", "riga3", "riga4", "riga5" };
        for (int k = 0; k < RIGHE; k++) specie[k] = std::max(-1, std::min(4, IntDi(o, chiavi[k], k)));
        if (IntDi(o, "formazione", 0) == 0 && ondata > 1 && caso.P(0.5f)) std::swap(specie[caso.I(0, 4)], specie[caso.I(0, 4)]);
        for (int r = 0; r < RIGHE; r++)
            for (int col = 0; col < COLONNE; col++) {
                bool c = true;
                float cx = col - 5, cy = r - 2;
                if (forma == 1) c = std::fabs(cx) <= 5 - std::fabs(cy) * 1.2f;               // rombo
                else if (forma == 2) c = (r + col) % 2 == 0 || r == 4;                      // scacchiera
                else if (forma == 3) c = std::fabs(cx) >= 1;                                 // due blocchi
                else if (forma == 4) c = std::fabs(cx) <= r + 1.5f;                          // freccia
                if (!c || specie[r] < 0) continue;
                Alieno a;
                a.ox = col * PASSO_X; a.oy = r * PASSO_Y;
                a.specie = specie[r];
                a.vita = (evento == 2 && r == 0) ? 3 : 1;
                a.vivo = true;
                alieni.push_back(a);
            }
        formX = 960 - (COLONNE - 1) * PASSO_X / 2;
        float altezza = 190 + std::max(0, std::min(6, IntDi(o, "discesa", 0))) * 22.0f;   // si puo' partire un po' piu' in basso
        formY = altezza;
        discesaIngresso = 520;
        dir = 1; tPasso = 0; fotogramma = 0; nota = 0;
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return !c.amico; }), colpi.end());
        tDisco = caso.F(0.45f, 0.8f) * NumDi(cfg["disco"], "ogni", 22) / (evento == 3 ? 2.0f : 1.0f);
        discoVivo = false;
        tOndata = 0; tFineOndata = -1;
        scritta = "ONDATA " + std::to_string(ondata);
        sottoScritta = NomeCielo(Cielo());
        const char* ev[5] = { "", "Pioggia di meteore!", "Alieni corazzati in prima fila", "Doppio disco bonus", "Alieni frenetici" };
        if (evento) sottoScritta += std::string("  -  ") + ev[evento];
        tScritta = 2.6f;
        Suona("st_ondata", 0.8f);
        SuonaMusica(BranoDi(TestoDi(CieloJ(Cielo()), "musica")));
        puntiDiControllo++;   // il flusso salva qui (inizio ondata)
    }

    int VivoContati() const { int n = 0; for (auto& a : alieni) n += a.vivo; return n; }
    Vector2 Dove(const Alieno& a) const { return { formX + a.ox + a.dx, formY - discesaIngresso + a.oy + a.dy }; }
    Rectangle BoxAlieno(const Alieno& a) const { Vector2 q = Dove(a); return { q.x - 36, q.y - 28, 72, 56 }; }
    // Le incursioni: un alieno lascia la formazione, punta il cannone scartando i colpi, spara da vicino e torna al suo posto dall'alto.
    float tIncursione = 5;
    void Incursioni(float dt) {
        float quante = NumDi(Ond(), "incursioni", ondata < 2 ? 0.0f : 1.0f); int n = VivoContati(), fuori = 0; for (auto& a : alieni) fuori += a.vivo && a.tuffo;
        tIncursione -= dt * regista.sfida;
        if (quante > 0 && tIncursione <= 0 && tOndata > 4 && tMorto <= 0 && n > 2 && fuori < 1 + (int)quante) {
            tIncursione = caso.F(3.5f, 7.0f) / quante; int k = caso.I(0, n - 1); bool coppia = quante > 1.3f && caso.P(0.35f);
            for (auto& a : alieni) if (a.vivo) { if (k == 0 || (coppia && k == -1)) if (!a.tuffo) { a.tuffo = 1; a.t = 0; a.vx = (px > formX + a.ox ? -1 : 1) * 240.0f; Suona("st_sirena", 0.25f, 1.6f); } k--; }
        }
        for (auto& a : alieni) {
            if (!a.vivo || !a.tuffo) continue;
            Vector2 q = Dove(a); a.t += dt;
            if (a.tuffo == 1) {
                float mira = (px - q.x) * 1.6f + 190 * std::sin(a.t * 3.6f + a.ox); for (auto& c : colpi) if (c.amico && !c.laser && std::fabs(c.p.x - q.x) < 56 && c.p.y > q.y && c.p.y < q.y + 300) mira = (c.p.x > q.x ? -1 : 1) * 520.0f;      // scarta
                a.vx += (std::max(-430.0f, std::min(430.0f, mira)) - a.vx) * std::min(1.0f, dt * 4); a.dx += a.vx * dt; a.dy += (a.t < 0.5f ? -120.0f : std::min(470.0f, 200 + a.t * 170) * (0.8f + 0.2f * regista.sfida)) * dt;
                float prima = a.t - dt; for (float ts : { 1.1f, 1.9f }) if (prima < ts && a.t >= ts && q.y < 780) { Colpo c; c.p = { q.x, q.y + 30 }; c.vy = 560 * regista.sfida; c.tipo = 1; c.amico = false; colpi.push_back(c); }
                if (tMorto <= 0 && tInvulnerabile <= 0 && std::fabs(q.x - px) < 74 && std::fabs(q.y - Y_GIOCATORE) < 56) { ColpisciAlieno(a, q); MortoGiocatore(); continue; }
                if (q.y > 1140) { a.tuffo = 2; a.dy -= q.y + 60; }
            } else {
                float l = std::hypot(a.dx, a.dy), v = 420 * dt; if (l <= v) { a.dx = a.dy = 0; a.tuffo = 0; } else { a.dx -= a.dx / l * v; a.dy -= a.dy / l * v; }
            }
        }
    }

    void Punti(int p, Vector2 dove, Color c) {
        punteggio += p;
        testi.push_back({ dove, "+" + std::to_string(p), 0.9f, c });
        if (punteggio >= prossimaVita) {
            vite++; prossimaVita += std::max(1000, IntDi(Gen(), "vitaOgni", 50000));
            Suona("st_vita");
            testi.push_back({ { 960, 600 }, "VITA EXTRA!", 1.6f, Hex(0x8aff6a) });
        }
    }

    void Scheggia(int b, int ci, int cj, float raggio, bool dalBasso) {
        for (int j = cj - 4; j <= cj + 4; j++)
            for (int i = ci - 4; i <= ci + 4; i++) {
                if (i < 0 || j < 0 || i >= BW || j >= BH || !barriere[b][j][i]) continue;
                float d = std::hypot((float)(i - ci), (float)(j - cj) * 1.2f);
                float r = raggio * Vis(0.6f, 1.25f);
                if (d < r * 0.6f) barriere[b][j][i] = 0;
                else if (d < r) barriere[b][j][i] = (unsigned char)std::max(0, barriere[b][j][i] - (Vis() < 0.6f ? 2 : 1));
                if (!barriere[b][j][i]) {
                    Particella p;
                    p.p = { BarrieraX(b) + i * CB + CB / 2.0f, Y_BARRIERE + j * CB + CB / 2.0f };
                    p.v = { Vis(-120, 120), dalBasso ? Vis(-260, -40) : Vis(40, 260) };
                    p.vita = p.durata = Vis(0.3f, 0.7f); p.r = 3; p.c = ColBarriere(); p.forma = 1; p.gravita = 500;
                    part.Aggiungi(p);
                }
            }
        Suona("st_mattone", 0.5f, Vis(0.8f, 1.3f));
    }
    // Un colpo che attraversa le barriere: true se ha colpito un mattoncino (e lo ha scheggiato).
    bool ColpoBarriere(Vector2 p, bool dalBasso, float raggio) {
        if (p.y < Y_BARRIERE - 4 || p.y > Y_BARRIERE + BH * CB + 4) return false;
        for (int b = 0; b < 4; b++) {
            float bx = BarrieraX(b);
            int i = (int)std::floor((p.x - bx) / CB), j = (int)std::floor((p.y - Y_BARRIERE) / CB);
            if (i < 0 || i >= BW || j < 0 || j >= BH) continue;
            for (int dx = -1; dx <= 1; dx++) {
                int ii = i + dx;
                if (ii >= 0 && ii < BW && barriere[b][j][ii]) { Scheggia(b, ii, j, raggio, dalBasso); return true; }
            }
        }
        return false;
    }

    void Spara() {
        int maxColpi = IntDi(Gen(), "colpi", 2) * (arma == 3 ? 2 : 1);
        int miei = 0;
        for (auto& c : colpi) miei += c.amico && !c.laser;
        if (arma == 2) {   // laser: un raggio che attraversa tutto
            bool attivo = false;
            for (auto& c : colpi) if (c.laser) attivo = true;
            if (!attivo) { colpi.push_back({ { px, Y_GIOCATORE - 70 }, 0, 0, true, true, 0 }); Suona("st_laser", 0.6f); regista.Sparo(); }
            return;
        }
        if (miei >= maxColpi || tRicarica > 0) return;
        tRicarica = arma == 3 ? 0.11f : 0.22f;
        colpi.push_back({ { px, Y_GIOCATORE - 62 }, -1500, 0, true });
        if (arma == 1) { colpi.push_back({ { px - 30, Y_GIOCATORE - 40 }, -1450, 1, true }); colpi.push_back({ { px + 30, Y_GIOCATORE - 40 }, -1450, 2, true }); }
        regista.Sparo();
        Suona("st_sparo", 0.55f, Vis(0.97f, 1.03f));
    }

    void ColpisciAlieno(Alieno& a, Vector2 dove) {
        a.vita--;
        a.lampo = 0.12f;
        if (a.vita > 0) { Suona("st_colpito", 0.5f); return; }
        a.vivo = false;
        regista.Bersaglio();
        Color col = ColSpecie(a.specie, 0);
        part.Esplosione(dove, col, 26, 520, 6, 0.6f);
        part.Esplosione(dove, WHITE, 8, 300, 4, 0.3f);
        // combo di colore
        if (a.specie == comboSpecie && tCombo > 0) combo++; else { comboSpecie = a.specie; combo = 1; }
        tCombo = 2.2f;
        int molt = std::min(5, std::max(1, combo - 1));
        Punti(IntDi(SpecieJ(a.specie), "punti", PUNTI_SPECIE[a.specie]) * molt * (a.tuffo == 1 ? 2 : 1), { dove.x, dove.y - 30 }, col);
        if (combo >= 3) { Suona("st_combo", 0.6f, 1 + combo * 0.06f); testi.push_back({ { dove.x, dove.y - 70 }, "COMBO x" + std::to_string(molt), 1.0f, col }); }
        Suona("st_alieno", 0.7f, Vis(0.9f, 1.1f));
        // a volte cade una capsula (piu' spesso a chi fa fatica)
        if (caso.P(NumDi(cfg["capsule"], "probabilita", 0.035f) / regista.sfida)) capsule.push_back({ dove, caso.I(0, 3) });
    }

    void MuoviFormazione(float dt) {
        int n = VivoContati();
        if (n == 0) return;
        // intervallo tra un passo e l'altro: piu' alieni abbattuti = piu' veloci (come nei classici)
        float base = 0.62f - std::min(0.25f, ondata * 0.012f);
        intervallo = std::max(0.035f, base * std::pow(n / 55.0f, 0.85f) / regista.sfida / std::max(0.2f, NumDi(Ond(), "velocita", 1)));
        if (evento == 4) intervallo *= 0.7f;
        tPasso -= dt;
        if (tPasso > 0) return;
        tPasso += intervallo;
        float minX = 1e9f, maxX = -1e9f;
        for (auto& a : alieni) if (a.vivo) { minX = std::min(minX, formX + a.ox); maxX = std::max(maxX, formX + a.ox); }
        bool scendi = (dir > 0 && maxX + 20 > 1920 - 70) || (dir < 0 && minX - 20 < 70);
        if (scendi) { formY += 34; dir = -dir; }
        else formX += dir * 20;
        fotogramma ^= 1;
        Suona("st_passo" + std::to_string(nota), 0.75f);
        nota = (nota + 1) % 4;
    }

    void SparaAlieni(float dt) {
        if (discesaIngresso > 0 || tOndata < 2.0f) return;   // un attimo di respiro a inizio ondata
        int maxColpi = 2 + std::min(4, ondata / 5) + (regista.sfida > 1.2f ? 1 : 0);
        int loro = 0;
        for (auto& c : colpi) loro += !c.amico;
        float freq = (0.9f + ondata * 0.05f) * regista.sfida * NumDi(Ond(), "fuoco", 1);
        if (loro >= maxColpi || !caso.P(freq * dt)) return;
        // l'alieno che spara: in fondo alla sua colonna, spesso sopra dove il giocatore sta di solito
        float mira = caso.P(ondata < 3 ? 0.3f : 0.5f) ? px : regista.abitX * 1920;
        if (caso.P(0.3f)) mira = caso.F(100, 1820);
        const Alieno* migliore = nullptr;
        float best = 1e9f;
        for (auto& a : alieni) {
            if (!a.vivo || a.tuffo) continue;
            float x = formX + a.ox;
            float d = std::fabs(x - mira) - a.oy * 0.5f;
            if (d < best) { best = d; migliore = &a; }
        }
        if (!migliore) return;
        // il piu' in basso della stessa colonna
        for (auto& a : alieni) if (a.vivo && a.ox == migliore->ox && a.oy > migliore->oy) migliore = &a;
        Colpo c;
        c.p = { formX + migliore->ox, formY + migliore->oy + 30 };
        c.vy = (380 + ondata * 8) * regista.sfida * caso.F(0.9f, 1.15f);
        c.tipo = caso.I(0, 2);
        if (c.tipo == 2) c.vy *= 1.35f;
        c.amico = false;
        colpi.push_back(c);
    }

    void MortoGiocatore() {
        if (scudo) { scudo = false; tInvulnerabile = 1.0f; Suona("st_scudo"); part.Esplosione({ px, Y_GIOCATORE - 20 }, Hex(0x5ac8ff), 30, 400, 5); return; }
        vite--;
        regista.VitaPersa();
        tMorto = 2.2f;
        tScosse = 0.6f;
        arma = 0; tArma = 0;
        part.Esplosione({ px, Y_GIOCATORE - 20 }, Hex(0x5cff9a), 60, 700, 7, 1.0f);
        part.Esplosione({ px, Y_GIOCATORE - 20 }, Hex(0xffe14a), 30, 400, 9, 0.8f);
        Suona("st_esplosione");
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return !c.amico; }), colpi.end());
    }

    void Aggiorna(float dt, const Pad& pad) override {
        tempo += dt;
        tOndata += dt;
        part.Aggiorna(dt);
        for (auto& t : testi) { t.vita -= dt; t.p.y -= 40 * dt; }
        testi.erase(std::remove_if(testi.begin(), testi.end(), [](const Testo& t) { return t.vita <= 0; }), testi.end());
        tScritta -= dt; tScosse -= dt; tCombo -= dt;
        if (finito) return;

        if (discesaIngresso > 0) discesaIngresso = std::max(0.0f, discesaIngresso - dt * 600);

        // --- il cannone ---
        if (tMorto > 0) {
            tMorto -= dt;
            if (tMorto <= 0) {
                if (vite <= 0) { finito = true; ScriviRecord(); scritta = "GAME OVER"; sottoScritta = "Punteggio " + std::to_string(punteggio); tScritta = 99; return; }
                tInvulnerabile = 2.0f; px = 960;
            }
        } else {
            float vmax = NumDi(Gen(), "velocitaCannone", 760);
            float vx = pad.x * vmax;
            if (pad.clic && pad.mouse.y > 0) vx = std::max(-vmax, std::min(vmax, (pad.mouse.x - px) * 8));
            px = std::max(80.0f, std::min(1840.0f, px + vx * dt));
            tRicarica -= dt;
            tInvulnerabile -= dt;
            if (pad.fuoco) Spara();
            regista.Osserva(dt, px / 1920, 0.5f, pad.fuoco);
            if (tArma > 0) { tArma -= dt; if (tArma <= 0) arma = 0; }
        }

        MuoviFormazione(dt);
        Incursioni(dt);
        SparaAlieni(dt);
        for (auto& a : alieni) a.lampo -= dt;

        // --- colpi ---
        for (auto& c : colpi) {
            c.t += dt;
            if (c.laser) { c.p.x = px; continue; }
            c.p.y += c.vy * dt;
            if (c.amico && c.tipo == 1) c.p.x -= 260 * dt;
            if (c.amico && c.tipo == 2) c.p.x += 260 * dt;
        }
        for (size_t i = 0; i < colpi.size(); i++) {
            Colpo& c = colpi[i];
            bool via = c.p.y < 70 || c.p.y > 1080;
            if (c.laser) {
                if (c.t > 0.45f || tMorto > 0) via = true;
                // il laser colpisce tutto lungo la colonna
                for (auto& a : alieni) if (a.vivo && std::fabs(Dove(a).x - px) < 40) ColpisciAlieno(a, Dove(a));
                for (auto& m : meteore) if (std::fabs(m.p.x - px) < m.r) m.vita = 0;
                if (discoVivo && std::fabs(discoX - px) < 110) ColpisciDisco();
            } else if (c.amico) {
                if (ColpoBarriere(c.p, true, 2.2f)) via = true;
                for (auto& a : alieni) {
                    if (via || !a.vivo) continue;
                    if (CheckCollisionPointRec(c.p, BoxAlieno(a))) { ColpisciAlieno(a, Dove(a)); via = true; }
                }
                if (!via && discoVivo && std::fabs(c.p.x - discoX) < 110 && std::fabs(c.p.y - 150) < 36) { ColpisciDisco(); via = true; }
                for (auto& m : meteore) if (!via && m.vita > 0 && Vector2Distance(c.p, m.p) < m.r) { m.vita--; via = true; if (m.vita <= 0) Punti(150, m.p, Hex(0xffc080)); }
                // un colpo contro un colpo nemico: si annullano
                for (auto& d : colpi) if (!via && !d.amico && d.vy != 0 && std::fabs(d.p.x - c.p.x) < 14 && std::fabs(d.p.y - c.p.y) < 26) { d.vy = 0; d.p.y = 9999; via = true; part.Esplosione(c.p, WHITE, 10, 200, 3, 0.3f); }
            } else {
                if (ColpoBarriere(c.p, false, 2.0f)) via = true;
                else if (tMorto <= 0 && tInvulnerabile <= 0 && std::fabs(c.p.x - px) < 52 && c.p.y > Y_GIOCATORE - 40 && c.p.y < Y_GIOCATORE + 30) { via = true; MortoGiocatore(); }
            }
            if (via) c.p.y = 99999;
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.p.y > 5000; }), colpi.end());

        // gli alieni che toccano le barriere le cancellano; se arrivano in fondo e' la fine
        for (auto& a : alieni) {
            if (!a.vivo || a.tuffo) continue;
            Rectangle r = BoxAlieno(a);
            if (r.y + r.height > Y_BARRIERE)
                for (int b = 0; b < 4; b++)
                    for (int j = 0; j < BH; j++)
                        for (int i = 0; i < BW; i++)
                            if (barriere[b][j][i] && CheckCollisionPointRec({ BarrieraX(b) + i * CB + 4.0f, Y_BARRIERE + j * CB + 4.0f }, r)) barriere[b][j][i] = 0;
            if (r.y + r.height > Y_GIOCATORE - 30 && tMorto <= 0) { vite = 1; MortoGiocatore(); formY -= 200; }
        }

        // --- disco bonus ---
        tDisco -= dt;
        if (!discoVivo && tDisco <= 0 && discesaIngresso <= 0 && VivoContati() > 6) {
            discoVivo = true; discoDir = caso.P(0.5f) ? 1.0f : -1.0f; discoX = discoDir > 0 ? -140.0f : 2060.0f;
            tDisco = caso.F(0.8f, 1.25f) * NumDi(cfg["disco"], "ogni", 22) / (evento == 3 ? 2.0f : 1.0f);
        }
        if (discoVivo) {
            discoX += discoDir * NumDi(cfg["disco"], "velocita", 330) * dt;
            tSirena -= dt;
            if (tSirena <= 0) { Suona("st_sirena", 0.45f); tSirena = 0.48f; }
            if (discoX < -200 || discoX > 2120) discoVivo = false;
        }

        // --- capsule ---
        for (auto& k : capsule) k.p.y += 220 * dt;
        for (auto& k : capsule) {
            if (tMorto <= 0 && std::fabs(k.p.x - px) < 70 && std::fabs(k.p.y - Y_GIOCATORE) < 50) {
                k.p.y = 9999;
                Suona("st_capsula");
                const char* nomi[5] = { "COLPO TRIPLO", "LASER", "SCUDO", "FUOCO RAPIDO", "VITA EXTRA" };
                testi.push_back({ { px, Y_GIOCATORE - 110 }, nomi[k.tipo], 1.3f, WHITE });
                if (k.tipo == 0) { arma = 1; tArma = NumDi(cfg["capsule"], "triplo", 12); }
                else if (k.tipo == 1) { arma = 2; tArma = NumDi(cfg["capsule"], "laser", 7); }
                else if (k.tipo == 2) scudo = true;
                else if (k.tipo == 3) { arma = 3; tArma = NumDi(cfg["capsule"], "rapido", 12); }
                else { vite++; Suona("st_vita"); }
            }
        }
        capsule.erase(std::remove_if(capsule.begin(), capsule.end(), [](const Capsula& k) { return k.p.y > 1100; }), capsule.end());

        // --- meteore (evento) ---
        if (evento == 1 && discesaIngresso <= 0) {
            tMeteore -= dt;
            if (tMeteore <= 0) { tMeteore = caso.F(1.2f, 2.6f) / regista.sfida; meteore.push_back({ { caso.F(100, 1820), -60 }, { caso.F(-80, 80), caso.F(180, 300) }, caso.F(30, 52), 0, 2 }); }
        }
        for (auto& m : meteore) {
            m.p.x += m.v.x * dt; m.p.y += m.v.y * dt; m.rot += dt * 60;
            if (m.vita > 0 && ColpoBarriere(m.p, false, 3.2f)) m.vita = 0;
            if (m.vita > 0 && tMorto <= 0 && tInvulnerabile <= 0 && Vector2Distance(m.p, { px, Y_GIOCATORE - 10 }) < m.r + 40) { m.vita = 0; MortoGiocatore(); }
            if (m.vita <= 0 && m.p.y < 2000) { part.Esplosione(m.p, Hex(0xffa060), 24, 360, 6, 0.6f); Suona("st_alieno", 0.5f, 0.7f); m.p.y = 5000; }
        }
        meteore.erase(std::remove_if(meteore.begin(), meteore.end(), [](const Meteora& m) { return m.p.y > 1150; }), meteore.end());

        // --- fine dell'ondata ---
        if (VivoContati() == 0 && tFineOndata < 0) {
            tFineOndata = 2.2f;
            regista.TappaFinita(tOndata, 45);
            int bonus = 1000 + ondata * 100;
            Punti(bonus, { 960, 520 }, Hex(0xffe14a));
            scritta = "ONDATA SUPERATA!"; sottoScritta = "Bonus " + std::to_string(bonus); tScritta = 2.0f;
        }
        if (tFineOndata > 0) {
            tFineOndata -= dt;
            if (tFineOndata <= 0) {
                if (ondata >= NOndate()) { finito = vinto = true; ScriviRecord(); scritta = TestoDi(Gen(), "fine", "STELLARIA E' SALVA!"); sottoScritta = "Hai respinto tutte le " + std::to_string(NOndate()) + " ondate"; tScritta = 99; Suona("st_vita"); return; }
                ondata++;
                if (Ond().value("barriereNuove", false)) RicostruisciBarriere();   // barriere nuove (di solito a ogni cielo nuovo)
                IniziaOndata();
            }
        }
        if (punteggio > record) record = punteggio;
    }

    void ColpisciDisco() {
        discoVivo = false;
        static const int premi[] = { 500, 800, 1000, 1500, 3000 };
        int p = premi[std::min(4, combo + caso.I(0, 2))];
        Punti(p, { discoX, 150 }, Hex(0xff8a8a));
        part.Esplosione({ discoX, 150 }, Hex(0xff5a5a), 50, 600, 7, 0.9f);
        part.Esplosione({ discoX, 150 }, Hex(0xffe14a), 30, 400, 5, 0.7f);
        Suona("st_disco");
        if (caso.P(0.5f)) capsule.push_back({ { discoX, 170 }, caso.I(0, 4) });
    }

    Pad Automatico() override {
        Pad p;
        // pilota automatico: insegue la colonna di alieni piu' vicina e schiva i colpi
        float bersaglio = px;
        float best = 1e9f;
        float vel = dir * 20 / std::max(0.03f, intervallo);   // dove sara' la formazione quando arriva il colpo
        for (auto& a : alieni) if (a.vivo) {
            if (a.tuffo) continue;
            float y = formY - discesaIngresso + a.oy;
            float x = formX + a.ox + vel * (Y_GIOCATORE - y) / 1500;
            float d = std::fabs(x - px) - a.oy * 0.3f;
            if (d < best) { best = d; bersaglio = x; }
        }
        for (auto& a : alieni) if (a.vivo && a.tuffo == 1) { Vector2 q = Dove(a); if (q.y > 480 && std::fabs(q.x - px) < 130) bersaglio = q.y > 700 ? px + (q.x < px ? 260 : -260) : q.x + a.vx * 0.2f; }
        if (discoVivo) bersaglio = discoX + discoDir * 330 * (Y_GIOCATORE - 150) / 1500;
        for (auto& k : capsule) if (k.p.y > 700) bersaglio = k.p.x;
        for (auto& c : colpi) if (!c.amico && c.p.y > 650 && std::fabs(c.p.x - px) < 70) bersaglio = px + (c.p.x < px ? 220 : -220);
        float d = bersaglio - px;
        p.x = std::fabs(d) < 10 ? 0 : std::max(-1.0f, std::min(1.0f, d / 60));
        p.fuoco = std::fabs(d) < 28;
        return p;
    }

    // ======================= DISEGNO =======================
    void Disegna() override {
        float sx = tScosse > 0 ? Vis(-8, 8) * tScosse : 0, sy = tScosse > 0 ? Vis(-8, 8) * tScosse : 0;
        Color cg = ColBarriere();
        if (!DisegnaSfondo(CieloJ(Cielo()), tempo * 20)) {
            const json& cj = CieloJ(Cielo()); Color al = ColoreDi(cj, "alto"), me = ColoreDi(cj, "medio"), ba = ColoreDi(cj, "basso"), nu = ColoreDi(cj, "nebulosa"), pi = ColoreDi(cj, "colorePianeta", Hex(0xffb06b)); int tp = IntDi(cj, "pianeta", 0), k = Cielo();
            sala::Nebulosa(Mescola(al, BLACK, 0.45f), Mescola(ba, BLACK, 0.35f), Mescola(nu, me, 0.25f), tempo * 6, tempo, 0); sala::Stelle(0, tempo * 14, tempo, 190, 0);
            float qx = k % 2 ? 1590 : 330, qy = 250 + k * 8;
            if (tp == 2) {      // buco nero: il disco di fuoco gli gira intorno
                Bagliore(qx, qy, 330, ConAlfa(pi, 0.55f));
                for (int l = 0; l < 2; l++) { if (l) { DrawCircleV({ qx, qy }, 74, BLACK); DrawRing({ qx, qy }, 73, 78, 0, 360, 60, ConAlfa(Mescola(pi, WHITE, 0.6f), 0.9f)); }
                    for (int a = 0; a < 40; a++) for (int i = 0; i < 40; i++) { float q = 96 + a * 4.4f, u = l * PI + i * PI / 40 + PI, w = u + PI / 40 + 0.01f; if (l) { u -= PI * 2; w -= PI * 2; } float g = Hash01S(a * 7) * 6, lu = 0.45f + 0.35f * std::sin(u * (2 + a % 3) - tempo * (3.4f - a * 0.05f) + g) + 0.2f * std::sin(u * 7 - tempo * 5 + g); DrawLineEx({ qx + std::cos(u) * q, qy + std::sin(u) * q * 0.22f }, { qx + std::cos(w) * q, qy + std::sin(w) * q * 0.22f }, 3.2f, ConAlfa(Mescola(Hex(0xfff0d0), Hex(0xff6a2a), a / 40.0f), std::max(0.0f, lu) * (1 - a / 44.0f))); } }
            } else if (tp != 3) sala::Pianeta(qx, qy, 118 + 12 * k, pi, tp == 1 ? 1 : k % 2 ? 3 : 0, 7 + k, tp == 1 ? 2.1f : 0);
            // il suolo della colonia: terra di un altro mondo che si perde verso l'orizzonte
            std::vector<Vector2> mm; for (int i = 0; i <= 64; i++) { float x = i * 30.0f; mm.push_back({ x, 884 - 26 - 20 * std::sin(x * 0.006f + k) - 14 * std::sin(x * 0.017f + 2 * k) - 9 * Hash01S(i + k * 70) }); }
            sala::Terreno(mm, 890, Mescola(Mescola(cg, Hex(0x5a5060), 0.72f), ba, 0.35f), Mescola(ba, BLACK, 0.4f), materia::ROCCIA, 0, 0.5f); Color te = Mescola(cg, Hex(0x7a6a68), 0.70f);
            for (float y = 884; y < 1080;) { float y2 = std::min(1080.0f, y + std::max(3.0f, (y - 870) * 0.12f)); auto U = [&](float x, float yy) { float z = 26000 / (yy - 862); return Vector2{ (x - 960) * z / 620 + 9000, z * 1.3f }; }; sala::QuadMateria(materia::SABBIA, Mescola(te, Mescola(ba, BLACK, 0.3f), std::max(0.05f, 0.75f - (y - 884) / 110)), { 0, y }, { 1920, y }, { 1920, y2 }, { 0, y2 }, U(0, y), U(1920, y), U(1920, y2), U(0, y2)); y = y2; }
            Bagliore(960, 884, 900, ConAlfa(cg, 0.16f));
        }

        // barriere a mattoncini
        for (int b = 0; b < 4; b++) {
            float bx = BarrieraX(b);
            sala::OmbraATerra(bx + BW * CB / 2.0f + 8, Y_BARRIERE + BH * CB + 2, BW * CB * 0.62f, 16, 0.8f);
            for (int j = 0; j < BH; j++)
                for (int i = 0; i < BW; i++) {
                    int v = barriere[b][j][i];
                    if (!v) continue;
                    Color c = Mescola(ColBarriere(), Hex(0xa8a49c), 0.62f); float l = (v == 3 ? 1.0f : v == 2 ? 0.74f : 0.48f) * (1.12f - 0.4f * j / BH);
                    c = { (unsigned char)std::min(255.0f, c.r * l), (unsigned char)std::min(255.0f, c.g * l), (unsigned char)std::min(255.0f, c.b * l), 255 };
                    float x = bx + i * CB, y = Y_BARRIERE + j * CB; auto Pieno = [&](int jj, int ii) { return jj >= 0 && ii >= 0 && jj < BH && ii < BW && barriere[b][jj][ii]; };
                    DrawTexturePro(materia::Di(materia::PIETRA), { (float)(b * 90 + i * CB * 2), (float)(j * CB * 2), CB * 2, CB * 2 }, { x, y, CB + 0.6f, CB + 0.6f }, { 0, 0 }, 0, c);
                    if (!Pieno(j - 1, i)) DrawRectangleRec({ x, y, CB, 3 }, ConAlfa(WHITE, 0.55f)); if (!Pieno(j, i - 1)) DrawRectangleRec({ x, y, 2, CB }, ConAlfa(WHITE, 0.30f)); if (!Pieno(j + 1, i)) DrawRectangleRec({ x, y + CB - 3, CB, 3 }, ConAlfa(BLACK, 0.55f)); if (!Pieno(j, i + 1)) DrawRectangleRec({ x + CB - 2, y, 2, CB }, ConAlfa(BLACK, 0.4f));
                    if (v == 1) { DrawLineEx({ x, y + 2 }, { x + CB, y + 6 }, 1.5f, ConAlfa(BLACK, 0.6f)); }
                }
        }

        // alieni
        for (auto& a : alieni) {
            if (!a.vivo) continue;
            Vector2 q0 = Dove(a); float x = q0.x + sx, y = q0.y + sy; if (a.tuffo == 1) Bagliore(x, y, 90, Hex(0xff5a2a, 110));
            Color glowC = ConAlfa(ColSpecie(a.specie, 0), 0.22f);
            Bagliore(x, y, 70, glowC);
            if (!DisegnaGrafica(SpecieJ(a.specie), { x, y }, 68, "corsa|fermo", tempo + a.specie * 0.2f, false, WHITE))
                gAlieni[a.specie].Disegna(x, y + 3 * std::sin(tempo * 3 + a.ox * 0.02f), 41, 0, (tempo * (a.tuffo ? 2.2f : 1.0f) + a.ox * 0.003f + a.oy * 0.002f) * 7, WHITE, a.tuffo == 1 ? std::max(-28.0f, std::min(28.0f, a.vx * -0.07f)) : 0);
            if (a.lampo > 0) Bagliore(x, y, 50, ConAlfa(WHITE, 0.6f));
            if (a.vita > 1) { DrawRingLines({ x, y }, 40, 44, 0, 360, 24, ConAlfa(Hex(0xc0e0ff), 0.6f)); }
        }

        // disco bonus
        if (discoVivo) {
            Bagliore(discoX, 150, 180, ConAlfa(Hex(0xff3a3a), 0.35f));
            Sprite(disco, discoX + sx, 150 + sy, 0.60f, 5 * std::sin(tempo * 3)); for (int i = 0; i < 7; i++) { float l = 0.5f + 0.5f * std::sin(tempo * 12 + i); Bagliore(discoX - 84 + i * 28, 158 + 8 * std::sin((i / 6.0f) * PI), 20, ConAlfa(i % 2 ? Hex(0xffe14a) : Hex(0x77ffff), 0.8f * l)); }
        }

        // meteore
        for (auto& m : meteore) { Bagliore(m.p.x, m.p.y - 20, m.r * 2, ConAlfa(Hex(0xff8040), 0.25f)); sala::Scarico(m.p.x - m.v.x * 0.05f, m.p.y - m.r * 0.5f, -90 - m.v.x * 0.1f, m.r * 3.2f, m.r * 0.8f, tempo, Hex(0xff9040)); Sprite(meteoraTex[(int)m.r % 2], m.p.x, m.p.y, m.r / 78, m.rot); }

        // capsule
        for (auto& k : capsule) {
            float pul = 1 + 0.08f * std::sin(tempo * 10);
            Bagliore(k.p.x, k.p.y, 70, ConAlfa(WHITE, 0.25f)); Sprite(capsTex[k.tipo], k.p.x, k.p.y, 0.56f * pul);
            const char* let[5] = { "3", "L", "S", "R", "+" };
            Scritta(let[k.tipo], k.p.x, k.p.y, 30, WHITE, 0, true);
        }

        // colpi
        for (auto& c : colpi) {
            if (c.laser) {
                float a = std::max(0.0f, 1 - c.t / 0.45f);
                DrawRectangleGradientH((int)px - 18, 0, 18, (int)Y_GIOCATORE - 70, ConAlfa(Hex(0xff5a5a), 0), ConAlfa(Hex(0xff8a8a), 0.7f * a));
                DrawRectangleGradientH((int)px, 0, 18, (int)Y_GIOCATORE - 70, ConAlfa(Hex(0xff8a8a), 0.7f * a), ConAlfa(Hex(0xff5a5a), 0));
                DrawRectangle((int)px - 4, 0, 8, (int)Y_GIOCATORE - 70, ConAlfa(WHITE, a));
                continue;
            }
            if (c.amico) {
                DrawRectangleGradientV((int)c.p.x - 4, (int)c.p.y, 8, 40, Hex(0xeaffff), ConAlfa(Hex(0x60ffd0), 0));
                Bagliore(c.p.x, c.p.y + 6, 28, ConAlfa(Hex(0x80ffe0), 0.7f));
            } else {
                Color col = c.tipo == 0 ? Hex(0xff6bd6) : c.tipo == 1 ? Hex(0xffa040) : Hex(0xff4040);
                if (c.tipo == 0) {   // zigzag
                    for (int k = 0; k < 5; k++) DrawLineEx({ c.p.x + (k % 2 ? 7.0f : -7.0f) * std::sin(tempo * 30), c.p.y - k * 9.0f }, { c.p.x + ((k + 1) % 2 ? 7.0f : -7.0f) * std::sin(tempo * 30), c.p.y - (k + 1) * 9.0f }, 4, col);
                } else if (c.tipo == 1) {   // a croce
                    DrawRectangle((int)c.p.x - 3, (int)c.p.y - 36, 6, 36, col);
                    float yy = c.p.y - 30 + std::fmod(tempo * 120, 24);
                    DrawRectangle((int)c.p.x - 9, (int)yy, 18, 5, col);
                } else DrawRectangle((int)c.p.x - 2, (int)c.p.y - 44, 4, 44, col);
                Bagliore(c.p.x, c.p.y - 20, 34, ConAlfa(col, 0.6f));
            }
        }

        // cannone del giocatore
        if (tMorto <= 0) {
            bool vis = tInvulnerabile <= 0 || std::fmod(tempo, 0.2f) < 0.12f;
            if (vis) {
                Bagliore(px, Y_GIOCATORE + 10, 130, ConAlfa(Hex(0x40ff90), 0.25f));
                if (!DisegnaGrafica(cfg["generale"], { px + sx, Y_GIOCATORE + sy }, 110, "fermo", tempo)) { float in = std::max(-14.0f, std::min(14.0f, (px - pxPrima) * 1.1f)); sala::OmbraATerra(px + 14, Y_GIOCATORE + 62, 60, 14, 0.6f); Sprite(cannone, px + sx, Y_GIOCATORE + sy, 0.46f, -90 + in); } pxPrima += (px - pxPrima) * 0.35f;
                // fiamme dei motori
                for (int s2 = -1; s2 <= 1; s2 += 2) sala::Scarico(px + s2 * 13, Y_GIOCATORE + 56, 90, 40, 13, tempo + s2);
                if (scudo) { DrawCircleLines((int)px, (int)Y_GIOCATORE, 70 + 3 * std::sin(tempo * 8), ConAlfa(Hex(0x5ac8ff), 0.9f)); Bagliore(px, Y_GIOCATORE, 90, ConAlfa(Hex(0x5ac8ff), 0.2f)); }
            }
        }

        part.Disegna();
        for (auto& t : testi) Scritta(t.t, t.p.x, t.p.y, 34, ConAlfa(t.c, std::min(1.0f, t.vita * 2)));

        // HUD
        DrawRectangleGradientV(0, 0, 1920, 72, Hex(0x0a0020, 200), Hex(0x0a0020, 60));
        DrawRectangle(0, 70, 1920, 2, ConAlfa(Hex(0xff5ad8), 0.7f));
        Scritta((giocatore == 0 ? "1UP  " : "2UP  ") + std::to_string(punteggio), 40, 36, 36, WHITE, -1);
        Scritta("RECORD  " + std::to_string(std::max(record, punteggio)), 960, 36, 36, Hex(0xffe38a), 0);
        Scritta("ONDATA " + std::to_string(ondata) + "/" + std::to_string(NOndate()), 1880, 36, 36, Hex(0x77ffff), 1);
        if (altroPunteggio >= 0) Scritta((giocatore == 0 ? "2UP " : "1UP ") + std::to_string(altroPunteggio), 1880, 1040, 26, Hex(0xb0b8e0), 1);
        for (int i = 0; i < std::min(vite - (tMorto > 0 ? 0 : 1), 8); i++) Sprite(cannone, 70 + i * 74.0f, 1036, 0.20f, -90);
        if (arma) {
            const char* nomi[4] = { "", "COLPO TRIPLO", "LASER", "FUOCO RAPIDO" };
            Scritta(nomi[arma], 960, 1040, 28, Hex(0xffe14a), 0);
            DrawRectangle(860, 1060, (int)std::min(200.0f, 200 * tArma / 12), 6, Hex(0xffe14a));
        } else if (tCombo > 0 && combo >= 2) Scritta("COMBO x" + std::to_string(std::min(5, combo - 1)), 960, 1040, 30, ColSpecie(std::max(0, comboSpecie), 0), 0);
        if (tScritta > 0) {
            float a = std::min(1.0f, tScritta * 2);
            Scritta(scritta, 960 + sx, 440, 96, ConAlfa(finito && !vinto ? Hex(0xff6a8a) : Hex(0xffffff), a), 0);
            Scritta(sottoScritta, 960, 530, 40, ConAlfa(Hex(0x9ff6ff), a), 0);
        }
    }

    // ======================= SALVATAGGI =======================
    std::string Stato() const override {
        json j;
        j["seme"] = std::to_string(seme);
        j["caso"] = std::to_string(caso.s);
        j["ondata"] = ondata; j["vite"] = vite; j["prossimaVita"] = prossimaVita; j["punteggio"] = punteggio; j["tempo"] = tempo;
        j["arma"] = arma; j["tArma"] = tArma; j["scudo"] = scudo; j["giocatore"] = giocatore;
        j["regista"] = json::parse(regista.Json());
        std::string b;
        for (int k = 0; k < 4; k++) for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) b += (char)('0' + barriere[k][y][x]);
        j["barriere"] = b;
        j["casoInizioOndata"] = std::to_string(casoInizioOndata);
        return j.dump();
    }
    uint64_t casoInizioOndata = 0;
    bool Ripristina(const std::string& t, std::string& errore) override {
        json j = json::parse(t, nullptr, false);
        if (!j.is_object() || !j.contains("ondata")) { errore = "dati di Stellaria non validi"; return false; }
        Nuova(1, j.value("giocatore", 0));
        try {
            caso.s = std::stoull(j.value("casoInizioOndata", j.value("caso", std::string("1"))));
            seme = std::stoull(j.value("seme", std::string("1")));
        } catch (...) { errore = "stato del caso non valido"; return false; }
        ondata = std::max(1, std::min(NOndate(), j.value("ondata", 1)));
        vite = std::max(1, j.value("vite", 3));
        prossimaVita = j.value("prossimaVita", 20000);
        punteggio = j.value("punteggio", 0);
        tempo = j.value("tempo", 0.0f);
        arma = j.value("arma", 0); tArma = j.value("tArma", 0.0f); scudo = j.value("scudo", false);
        if (j.contains("regista")) regista.DaJson(j["regista"].dump());
        std::string b = j.value("barriere", "");
        if (b.size() == (size_t)(4 * BH * BW)) {
            size_t n = 0;
            for (int k = 0; k < 4; k++) for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) barriere[k][y][x] = (unsigned char)std::max(0, std::min(3, b[n++] - '0'));
        }
        uint64_t c = caso.s;
        IniziaOndataDaSalvataggio(c);
        return true;
    }
    void IniziaOndataDaSalvataggio(uint64_t c) {
        caso.s = c;
        casoInizioOndata = c;
        int p = puntiDiControllo;
        IniziaOndata();
        puntiDiControllo = p;   // ricaricare non deve rifare subito il salvataggio automatico
    }
};

}  // namespace

std::unique_ptr<GiocoArcade> CreaStellaria() { return std::unique_ptr<GiocoArcade>(new Stellaria()); }

}  // namespace arcade
