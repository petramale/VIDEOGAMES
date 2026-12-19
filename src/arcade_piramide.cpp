// GOCCIOLO E LA PIRAMIDE ARCOBALENO - salti su una piramide di cubi che cambiano colore.
// Gioco originale di Mario Petramale - Elvantis.
//
// Gocciolo, una gocciolina d'acqua con un germoglio in testa, deve ridare i colori alle piramidi
// del Regno Arcobaleno: salta in diagonale da un cubo all'altro e ogni cubo su cui atterra cambia colore.
// Quando tutta la piramide ha il colore giusto il livello e' finito. Dall'alto rotolano le Braci,
// la Ghianda si schiude in fondo e ne esce Spinello il riccio che insegue Gocciolo, la Brinella
// ricopre di brina i cubi gia' colorati, la Lucciola d'oro (se la prendi) ferma tutti per qualche
// secondo e il Talpone sbuca dai cubi scavando di lato. Ai bordi aspettano le nuvolette:
// saltandoci sopra Gocciolo torna in cima, e Spinello che lo insegue cade giu'.
//
// Tutto e' modificabile nello Studio (sezione Gioco arcade): livelli (quante file di cubi, regola dei
// colori, colori dei cubi e del cielo, nuvole, quanti nemici di ogni tipo, velocita', musica, effetti,
// sfondo), i cinque nemici (forma, colori, comportamento, velocita', punti), Gocciolo e le regole,
// gli effetti sonori. Ogni partita e' diversa (nuvole e nemici cambiano col seme) e il "regista"
// regola la sfida su come gioca la persona.
#include "arcade.h"
#include "flusso.h"
#include "json.hpp"
#include "raymath.h"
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
constexpr float HUD = 96;

const char* NOMI_MONDI[4] = { "Giardino di Primavera", "Dune del Tramonto", "Ghiacciaio di Cristallo", "Vulcano delle Lucciole" };
const char* NOMI_TEMI[6] = { "Giardino", "Dune", "Ghiacciaio", "Vulcano", "Notte stellata", "Grotta di cristallo" };
const char* NOMI_NEMICI[5] = { "Brace", "Spinello", "Brinella", "Lucciola d'oro", "Talpone" };
const char* NOMI_REGOLE[4] = { "Un salto basta", "Due salti (colore di mezzo)", "Avanti e indietro", "Il colore torna indietro" };
const char* NOMI_COMP[5] = { "Rimbalza in giu'", "Inseguitore (nasce da una ghianda)", "Scolora i cubi (si puo' prendere)", "Ferma tutti (si puo' prendere)", "Scava di lato" };
const char* NOMI_FORME[5] = { "Brace", "Riccio", "Fiocco di brina", "Lucciola", "Talpa" };

// mosse: 0 su a destra, 1 giu' a destra, 2 giu' a sinistra, 3 su a sinistra
const int MR[4] = { -1, 1, 1, -1 };
const int MC[4] = { 0, 1, 0, -1 };

uint64_t Mescola(uint64_t a, uint64_t b) { uint64_t h = a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull + (a << 6) + (a >> 2)); h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29; return h ? h : 1; }

// Chi salta da un cubo all'altro (Gocciolo e i nemici).
struct Salto {
    int r0 = 0, c0 = 0, r1 = 0, c1 = 0;
    float t = 1, dur = 0.3f;
    bool Fermo() const { return t >= 1; }
};
struct Nemico {
    int tipo = 0, comp = 0;
    Salto s;
    float attesa = 0.5f;
    float yEntra = 0;          // > 0: sta cadendo dal cielo sul primo cubo
    bool cade = false, dietro = false;
    Vector2 fp{ 0, 0 }; float fvy = 0, fvx = 0;
    bool uovo = false; float tSchiusa = 0;
    float fuori = 1;           // talpone: 0 dentro il cubo .. 1 fuori
    int dir = 1, lato = 0;
    float t = 0;
    bool via = false;
    int esca = -1;             // inseguitore: insegue la nuvola usata (indice), -1 = Gocciolo
};
struct Nuvoletta { int r = 0, lato = 0; bool usata = false; };
struct Testo { Vector2 p; std::string t; float vita; Color c; };

// risorse condivise (gioco e vetrina del menu)
Texture2D gSfondo{}, gCubi[4]{}, gEroe[6]{}, gNem[5][3]{}, gNuvola{};
std::string gFirmaP;
int gTemaFatto = -1;
enum { EROE_FERMO = 0, EROE_SALTO, EROE_RETRO, EROE_RETRO_SALTO, EROE_COLPITO, EROE_FESTA };

class Piramide : public GiocoArcade {
public:
    const char* Nome() const override { return "piramide"; }
    std::string Titolo() const override { return "Gocciolo e la Piramide Arcobaleno"; }
    const char* ChiaveEffetti() const override { return "livelli"; }
    int IndiceEffetti() const override { return livello; }
    std::string Tappa() const override { return "Livello " + std::to_string(livello + 1) + " - " + NomeLivello(livello); }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce: Su = in alto a destra, Destra = in basso a destra, Giu' = in basso a sinistra, Sinistra = in alto a sinistra",
                 "Due frecce insieme, la levetta in diagonale o un clic verso il cubo: salto in quella diagonale",
                 "Colora tutti i cubi. Le nuvolette ai bordi ti riportano in cima (e Spinello cade giu')",
                 "Prendi la Lucciola d'oro per fermare tutti; prendi la Brinella prima che scolori i cubi" };
    }
    Brano MusicaMenu() const override { return BranoDi(TestoDi(Gen(), "musicaMenu", "Gocciolo - Tema")); }

    // --- dati del progetto ---
    const json& Gen() const { return cfg["generale"]; }
    int NLivelli() const { return cfg.contains("livelli") && cfg["livelli"].is_array() && !cfg["livelli"].empty() ? (int)cfg["livelli"].size() : 1; }
    const json& LivJ(int k) const { static const json vuoto = json::object(); return cfg.contains("livelli") && cfg["livelli"].is_array() && k >= 0 && k < (int)cfg["livelli"].size() ? cfg["livelli"][k] : vuoto; }
    const json& NemJ(int k) const { static const json vuoto = json::object(); return cfg.contains("nemici") && cfg["nemici"].is_array() && k >= 0 && k < (int)cfg["nemici"].size() ? cfg["nemici"][k] : vuoto; }
    const json& Liv() const { return LivJ(livello); }
    std::string NomeLivello(int k) const { return TestoDi(LivJ(k), "nome", std::string(NOMI_MONDI[(std::max(0, k) / 4) % 4]) + " " + std::to_string(k % 4 + 1)); }
    int Comp(int tipo) const { return std::max(0, std::min(4, IntDi(NemJ(tipo), "comportamento", tipo))); }
    int Forma(int tipo) const { return std::max(0, std::min(4, IntDi(NemJ(tipo), "forma", tipo))); }
    int Regola() const { return std::max(0, std::min(3, IntDi(Liv(), "regola", 0))); }
    int Tema() const { return std::max(0, std::min(5, IntDi(Liv(), "tema", 0))); }

    json Predefiniti() const override {
        json j;
        j["generale"] = { { "nome", "Gocciolo" }, { "coloreCorpo", "#4ab8ff" }, { "coloreFoglia", "#5ad06a" }, { "coloreStivali", "#ff8a3a" },
                          { "coloreNuvole", "#ffffff" }, { "durataSalto", 0.30 }, { "vite", 4 }, { "vitaExtra", 8000 }, { "vitaOgni", 14000 },
                          { "puntiCubo", 25 }, { "puntiNuvola", 100 }, { "durataLucciola", 5 }, { "dimostrazione", 5 },
                          { "musicaMenu", "Gocciolo - Tema" }, { "musicaFesta", "Gocciolo - Festa" },
                          { "missione", "Ridai i colori alle piramidi del Regno Arcobaleno!" }, { "fine", "IL REGNO ARCOBALENO HA DI NUOVO I SUOI COLORI!" } };
        // colori per mondo: inizio, mezzo, fine x 4 giri, lati sinistro/destro, cielo alto/basso
        const char* ini[4][4] = { { "#3a7ad8", "#3a9ab0", "#6a5ad0", "#3a7ad8" }, { "#b8683a", "#a04a5a", "#c8784a", "#8a5a3a" },
                                  { "#2a4aa0", "#3a3a90", "#2a5a8a", "#4a3a9a" }, { "#4a2a5a", "#5a2a3a", "#3a2a4a", "#5a3040" } };
        const char* mez[4][4] = { { "#f0d84a", "#f0d84a", "#ffb84a", "#f0d84a" }, { "#ffe07a", "#ffd04a", "#ffe07a", "#fff09a" },
                                  { "#9ad8ff", "#8ac8f0", "#aae0ff", "#b0d0ff" }, { "#ff8a3a", "#ff7a2a", "#ff9a4a", "#ff6a3a" } };
        const char* fin[4][4] = { { "#ff6aa0", "#7ad84a", "#ff6aa0", "#ffffff" }, { "#4ad8c8", "#5ae0a0", "#4ab8ff", "#4ad8c8" },
                                  { "#f6fbff", "#e8b0ff", "#f6fbff", "#b0ffe0" }, { "#ffe04a", "#fff6a0", "#ffe04a", "#ffd0f0" } };
        const char* lati[4][2] = { { "#9a7650", "#62482e" }, { "#e0aa6a", "#a8703a" }, { "#7a9ac8", "#405a8a" }, { "#4a3e48", "#241c26" } };
        const char* cieli[4][2] = { { "#6ac0ff", "#e8f8ff" }, { "#ff8a4a", "#ffe0a0" }, { "#0a1440", "#3a2a70" }, { "#1a0610", "#8a2a1a" } };
        for (int w = 0; w < 4; w++)
            for (int k = 0; k < 4; k++) {
                int n = w * 4 + k;
                json l = { { "nome", std::string(NOMI_MONDI[w]) + " " + std::to_string(k + 1) }, { "tema", w }, { "righe", k < 2 ? 6 : 7 }, { "regola", w },
                           { "coloreInizio", ini[w][k] }, { "coloreMezzo", mez[w][k] }, { "coloreFine", fin[w][k] },
                           { "latoSinistro", lati[w][0] }, { "latoDestro", lati[w][1] }, { "cielo", cieli[w][0] }, { "cielo2", cieli[w][1] },
                           { "nuvole", 2 + (k % 2) }, { "quanti1", std::min(4, 1 + (w + k) / 3) }, { "quanti2", (n == 0) ? 0 : 1 },
                           { "quanti3", (w >= 1 && (w > 1 || k >= 1)) ? 1 : 0 }, { "quanti4", 1 }, { "quanti5", w >= 2 ? (w == 3 && k >= 2 ? 2 : 1) : 0 },
                           { "ogni", std::max(1.5, 4.2 - 0.35 * w - 0.15 * k) }, { "velocita", 0.85 + 0.08 * w + 0.03 * k }, { "bonus", 1000 + 250 * n },
                           { "musica", std::string("Gocciolo - ") + NOMI_MONDI[w] } };
                j["livelli"].push_back(l);
            }
        const char* nc[5][2] = { { "#ff5a2a", "#ffe07a" }, { "#7a5aa0", "#f2c8a0" }, { "#bfeaff", "#4a9aff" }, { "#ffd84a", "#7a5a20" }, { "#5a4a5a", "#ff9ab0" } };
        const int vel[5] = { 100, 100, 90, 110, 80 }, pt[5] = { 0, 500, 300, 100, 0 };
        for (int k = 0; k < 5; k++)
            j["nemici"].push_back({ { "nome", NOMI_NEMICI[k] }, { "forma", k }, { "colore", nc[k][0] }, { "colore2", nc[k][1] }, { "comportamento", k },
                                    { "velocita", vel[k] }, { "punti", pt[k] } });
        json su = json::object();
        for (auto& n : NomiSuoni()) su[n.first] = "";
        j["suoni"] = su;
        return j;
    }
    static std::vector<std::pair<std::string, std::string>> NomiSuoni() {
        return { { "pi_salto", "Salto di Gocciolo" }, { "pi_colore", "Cubo colorato" }, { "pi_mezzo", "Colore di mezzo" }, { "pi_spento", "Cubo che torna indietro" },
                 { "pi_rimbalzo", "Rimbalzo dei nemici" }, { "pi_schiusa", "La ghianda si schiude" }, { "pi_colpito", "Gocciolo colpito" }, { "pi_cade", "Caduta dalla piramide" },
                 { "pi_nuvola", "Nuvoletta" }, { "pi_preso", "Nemico preso" }, { "pi_gelo", "Tutti fermi" }, { "pi_brina", "Brina sul cubo" },
                 { "pi_talpa", "Il talpone scava" }, { "pi_spinello", "Spinello cade giu'" }, { "pi_festa", "Piramide completata" }, { "pi_vita", "Vita in piu'" } };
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
        json temi = json::array(), regole = json::array(), comp = json::array(), forme = json::array();
        for (auto t : NOMI_TEMI) temi.push_back(t);
        for (auto t : NOMI_REGOLE) regole.push_back(t);
        for (auto t : NOMI_COMP) comp.push_back(t);
        for (auto t : NOMI_FORME) forme.push_back(t);
        Cat("livelli", "Livelli", true, "Ogni livello e' una piramide: quante file di cubi, la regola dei colori (un salto, due salti, avanti e indietro, "
            "il colore torna indietro), i tre colori dei cubi, i lati, il cielo, quante nuvolette e quanti nemici di ogni tipo possono stare in campo insieme. "
            "Il gioco finisce dopo l'ultimo livello.",
            { T("nome", "Nome"), Sf, S("tema", "Paesaggio", temi), N("righe", "File di cubi", 3, 9, 1), S("regola", "Regola dei colori", regole),
              C("coloreInizio", "Colore di partenza"), C("coloreMezzo", "Colore di mezzo"), C("coloreFine", "Colore da raggiungere"),
              C("latoSinistro", "Lato sinistro dei cubi"), C("latoDestro", "Lato destro dei cubi"), C("cielo", "Cielo in alto"), C("cielo2", "Cielo in basso"),
              N("nuvole", "Nuvolette ai bordi", 0, 8, 1), N("quanti1", "Nemico 1 in campo (Brace)", 0, 6, 1), N("quanti2", "Nemico 2 in campo (Spinello)", 0, 3, 1),
              N("quanti3", "Nemico 3 in campo (Brinella)", 0, 4, 1), N("quanti4", "Nemico 4 in campo (Lucciola)", 0, 3, 1), N("quanti5", "Nemico 5 in campo (Talpone)", 0, 4, 1),
              N("ogni", "Secondi fra un arrivo e l'altro", 0.5, 12, 0.1, "%.1f"), N("velocita", "Velocita' dei nemici", 0.4, 2.5, 0.05, "%.2f"),
              N("bonus", "Bonus a fine livello", 0, 20000, 50), B("musica", "Musica"), S("effetti", "Effetti speciali", VociEffettiArcade()) }, 1, 30, "Livello");
        Cat("nemici", "Nemici", true, "I cinque nemici: nome, forma, colori, comportamento (rimbalza in giu', inseguitore che nasce da una ghianda, "
            "scolora i cubi, ferma tutti, scava di lato), velocita' e punti se Gocciolo li prende o li fa cadere.",
            { T("nome", "Nome"), G, S("forma", "Forma", forme), C("colore", "Colore"), C("colore2", "Secondo colore"), S("comportamento", "Comportamento", comp),
              N("velocita", "Velocita' (%)", 20, 300, 5), N("punti", "Punti", 0, 5000, 50) }, 5, 5, "Nemico");
        Cat("generale", "Gocciolo e regole", false, "L'eroe (nome, colori, velocita' del salto), le vite, i punti, la durata della Lucciola, "
            "le scritte e la musica del menu.",
            { G, T("nome", "Nome dell'eroe"), C("coloreCorpo", "Colore del corpo"), C("coloreFoglia", "Colore del germoglio"), C("coloreStivali", "Colore degli stivali"),
              C("coloreNuvole", "Colore delle nuvolette"), N("durataSalto", "Durata del salto (s)", 0.15, 0.8, 0.01, "%.2f"), N("vite", "Vite all'inizio", 1, 9, 1),
              N("vitaExtra", "Prima vita extra a", 0, 200000, 500), N("vitaOgni", "Poi una vita ogni", 1000, 500000, 500),
              N("puntiCubo", "Punti per cubo colorato", 0, 1000, 5), N("puntiNuvola", "Bonus per nuvoletta non usata", 0, 5000, 10),
              N("durataLucciola", "Secondi di nemici fermi", 1, 20, 0.5, "%.1f"),
              N("dimostrazione", "Dimostrazione prima del livello (s, 0 = no)", 0, 12, 0.5, "%.1f"),
              B("musicaMenu", "Musica del menu"), B("musicaFesta", "Musica della piramide completata"), T("missione", "Scritta della missione"), T("fine", "Scritta della vittoria") });
        json su = json::array();
        for (auto& n : NomiSuoni()) su.push_back({ { "chiave", n.first }, { "nome", n.second }, { "tipo", "effetto" } });
        Cat("suoni", "Effetti sonori", false, "Ogni suono del gioco: lascia 'predefinito' o scegli un effetto creato nella sezione Audio.", su);
        return voci;
    }
    int Tappe() const override { return NLivelli(); }
    void IniziaDa(int tappa) override {
        livello = std::max(0, std::min(NLivelli() - 1, tappa));
        IniziaLivello();
    }

    // ======================= STATO =======================
    Caso caso;
    uint64_t seme = 1;
    Regista regista;
    int livello = 0, vite = 4, prossimaVita = 8000, record = 0;
    int righe = 6;
    std::vector<int> cubo;                 // stato del colore di ogni cubo (0 partenza, 1 mezzo, 2 fine)
    std::vector<float> lampo;              // lampo quando cambia colore
    std::vector<Nuvoletta> nuvole;
    std::vector<Nemico> nemici;
    // Gocciolo
    Salto eroe;
    int dirEroe = 1; bool retro = false;
    enum Fase { GIOCA, CADE, NUVOLA, COLPITO, FESTA, ENTRA, DEMO };
    Fase fase = ENTRA;
    float tFase = 0, tSpawn = 2, tGelo = 0, tLivello = 0, tTieni = 0, tBuf = 0, tInvuln = 0;
    int bufDir = -1, nuvolaAttiva = -1;
    Vector2 cadeP{ 0, 0 }; float cadeVy = 0, cadeVx = 0; bool cadeDietro = false;
    int bonusMostrato = 0;
    // grafica
    Particelle part;
    std::vector<Testo> testi;
    std::string scritta, sottoScritta; float tScritta = 0, tScosse = 0;
    // geometria della piramide
    float W = 150, Y0 = 200;

    void Prepara() override { PreparaGrafica(); PreparaSuoni(); }

    // ======================= GEOMETRIA =======================
    void Geometria() {
        W = std::min({ 176.0f, 1500.0f / righe, 860.0f / (0.75f * (righe - 1) + 1) });
        float tot = (righe - 1) * 0.75f * W + W;
        Y0 = HUD + (1080 - HUD - tot) / 2 + W * 0.25f + 10;
    }
    Vector2 Pos(float r, float c) const { return { 960 + (c - r * 0.5f) * W, Y0 + r * 0.75f * W }; }
    bool Valida(int r, int c) const { return r >= 0 && r < righe && c >= 0 && c <= r; }
    int Idx(int r, int c) const { return r * (r + 1) / 2 + c; }
    int NuvolaIn(int r, int c) const {
        for (size_t i = 0; i < nuvole.size(); i++) {
            if (nuvole[i].usata) continue;
            if (nuvole[i].r == r && ((nuvole[i].lato == 0 && c == -1) || (nuvole[i].lato == 1 && c == r + 1))) return (int)i;
        }
        return -1;
    }
    Vector2 PosNuvola(const Nuvoletta& n) const { return Pos((float)n.r, n.lato == 0 ? -1.0f : (float)n.r + 1); }
    // posizione "a terra" e altezza del salto
    Vector2 Terra(const Salto& s) const {
        Vector2 a = Pos((float)s.r0, (float)s.c0), b = Pos((float)s.r1, (float)s.c1);
        float t = std::min(1.0f, s.t);
        return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
    }
    float Arco(const Salto& s) const {
        if (s.Fermo()) return 0;
        float h = W * (s.r1 < s.r0 ? 0.62f : 0.38f);
        return std::sin(PI_F * std::min(1.0f, s.t)) * h;
    }
    Vector2 Dove(const Salto& s) const { Vector2 g = Terra(s); g.y -= Arco(s); return g; }
    // cella occupata adesso (prima meta' del salto: quella di partenza)
    void Cella(const Salto& s, int& r, int& c) const { if (s.t < 0.5f) { r = s.r0; c = s.c0; } else { r = s.r1; c = s.c1; } }

    // ======================= GRAFICA =======================
    std::string FirmaGrafica() const {
        std::string f = Gen().value("coloreCorpo", std::string()) + Gen().value("coloreFoglia", std::string()) + Gen().value("coloreStivali", std::string()) +
                        Gen().value("coloreNuvole", std::string());
        f += cfg.contains("nemici") ? cfg["nemici"].dump() : std::string();
        return f;
    }
    void PreparaGrafica() {
        std::string firma = FirmaGrafica();
        if (gNuvola.id && firma == gFirmaP) return;
        if (gNuvola.id) {
            for (auto& t : gEroe) UnloadTexture(t);
            for (auto& n : gNem) for (auto& t : n) UnloadTexture(t);
            UnloadTexture(gNuvola);
        }
        gFirmaP = firma;
        std::string corpo = Esa(ColoreDi(Gen(), "coloreCorpo", Hex(0x4ab8ff))), foglia = Esa(ColoreDi(Gen(), "coloreFoglia", Hex(0x5ad06a)));
        std::string stivali = Esa(ColoreDi(Gen(), "coloreStivali", Hex(0xff8a3a)));
        for (int f = 0; f < 6; f++) gEroe[f] = Dipingi(256, 256, [&](K& c) { DipingiEroe(c, f, corpo, foglia, stivali); });
        for (int k = 0; k < 5; k++) {
            std::string c1 = Esa(ColoreDi(NemJ(k), "colore", Hex(0xff5a2a))), c2 = Esa(ColoreDi(NemJ(k), "colore2", Hex(0xffe07a)));
            int forma = Forma(k);
            for (int f = 0; f < 3; f++) gNem[k][f] = Dipingi(256, 256, [&](K& c) { DipingiNemico(c, forma, f, c1, c2); });
        }
        std::string nb = Esa(ColoreDi(Gen(), "coloreNuvole", Hex(0xffffff)));
        gNuvola = Dipingi(320, 200, [&](K& c) { DipingiNuvola(c, nb); });
    }
    // grafica del livello: cubi nei tre colori (piu' quello della festa) e il paesaggio
    std::string firmaLivello;
    void PreparaLivello() {
        const json& l = Liv();
        std::string f = l.dump() + std::to_string(livello);
        if (f == firmaLivello && gSfondo.id) return;
        firmaLivello = f;
        if (gSfondo.id) { UnloadTexture(gSfondo); for (auto& t : gCubi) UnloadTexture(t); }
        std::string sx = Esa(ColoreDi(l, "latoSinistro", Hex(0x9a7650))), dx = Esa(ColoreDi(l, "latoDestro", Hex(0x62482e)));
        std::string col[3] = { Esa(ColoreDi(l, "coloreInizio", Hex(0x3a7ad8))), Esa(ColoreDi(l, "coloreMezzo", Hex(0xf0d84a))), Esa(ColoreDi(l, "coloreFine", Hex(0xff6aa0))) };
        int tema = Tema();
        for (int k = 0; k < 3; k++) gCubi[k] = Dipingi(256, 256, [&](K& c) { DipingiCubo(c, col[k], sx, dx, tema, false); });
        gCubi[3] = Dipingi(256, 256, [&](K& c) { DipingiCubo(c, "#ffffff", sx, dx, tema, true); });
        std::string c1 = Esa(ColoreDi(l, "cielo", Hex(0x6ac0ff))), c2 = Esa(ColoreDi(l, "cielo2", Hex(0xe8f8ff)));
        gSfondo = Dipingi(1280, 720, [&](K& c) { DipingiSfondo(c, tema, c1, c2, livello); });
        gTemaFatto = tema;
    }

    static void Rombo(K& c, float cx, float cy, float rx, float ry) {
        c.beginPath(); c.moveTo(cx, cy - ry); c.lineTo(cx + rx, cy); c.lineTo(cx, cy + ry); c.lineTo(cx - rx, cy); c.closePath();
    }
    static void DipingiCubo(K& c, const std::string& top, const std::string& sx, const std::string& dx, int tema, bool festa) {
        // faccia sinistra
        c.beginPath(); c.moveTo(0, 64); c.lineTo(128, 128); c.lineTo(128, 256); c.lineTo(0, 192); c.closePath();
        c.fillStyle(lg(0, 64, 128, 256, { sh(sx, 0.12f), sx, sh(sx, -0.22f) })); c.fill();
        // faccia destra
        c.beginPath(); c.moveTo(128, 128); c.lineTo(256, 64); c.lineTo(256, 192); c.lineTo(128, 256); c.closePath();
        c.fillStyle(lg(256, 64, 128, 256, { sh(dx, 0.08f), dx, sh(dx, -0.3f) })); c.fill();
        // il materiale dei lati, secondo il paesaggio
        c.save();
        c.beginPath(); c.moveTo(0, 64); c.lineTo(128, 128); c.lineTo(256, 64); c.lineTo(256, 192); c.lineTo(128, 256); c.lineTo(0, 192); c.closePath(); c.clip();
        Caso r; r.Semina(31 + tema);
        if (tema == 0 || tema == 1 || tema == 4) {   // mattoni / arenaria / marmo
            c.strokeStyle(V(tema == 4 ? "rgba(255,255,255,0.16)" : "rgba(0,0,0,0.22)")); c.lineWidth(3);
            for (int k = 1; k < 4; k++) {
                c.beginPath(); c.moveTo(0, 64 + k * 32); c.lineTo(128, 128 + k * 32); c.lineTo(256, 64 + k * 32); c.stroke();
                for (int q = 0; q < 2; q++) {
                    float x = 32 + q * 64 + (k % 2) * 32;
                    c.beginPath(); c.moveTo(x, 64 + (k - 1) * 32 + x * 0.5f); c.lineTo(x, 64 + k * 32 + x * 0.5f); c.stroke();
                    float x2 = 256 - x;
                    c.beginPath(); c.moveTo(x2, 64 + (k - 1) * 32 + (256 - x2) * 0.5f); c.lineTo(x2, 64 + k * 32 + (256 - x2) * 0.5f); c.stroke();
                }
            }
            if (tema == 0) {   // muschio in alto
                c.fillStyle(V("rgba(90,200,90,0.75)"));
                for (int q = 0; q < 26; q++) { float x = q * 10.0f + r.F(0, 6); float y = x < 128 ? 64 + x * 0.5f : 128 - (x - 128) * 0.5f; c.beginPath(); c.ellipse(x, y + 4, 7, 5 + r.F(0, 6), 0, 0, TAU); c.fill(); }
            }
        } else if (tema == 2) {   // ghiaccio: riflessi diagonali
            c.lighter();
            for (int q = 0; q < 6; q++) {
                float x = r.F(0, 240);
                c.fillStyle(V("rgba(220,240,255,0.16)"));
                c.beginPath(); c.moveTo(x, 40); c.lineTo(x + 18, 40); c.lineTo(x - 50, 256); c.lineTo(x - 68, 256); c.closePath(); c.fill();
            }
            c.normal();
        } else if (tema == 3) {   // basalto con crepe di lava
            c.strokeStyle(V("rgba(255,120,40,0.85)")); c.lineWidth(3);
            for (int q = 0; q < 4; q++) {
                float x = r.F(10, 246), y = 110 + r.F(0, 40);
                c.beginPath(); c.moveTo(x, y);
                for (int s = 0; s < 6; s++) { x += r.F(-14, 14); y += r.F(10, 22); c.lineTo(x, y); }
                c.stroke();
            }
        } else {   // cristallo: sfaccettature
            c.strokeStyle(V("rgba(255,255,255,0.28)")); c.lineWidth(2);
            for (int q = 0; q < 6; q++) { c.beginPath(); c.moveTo(r.F(0, 256), 70); c.lineTo(r.F(0, 256), 256); c.stroke(); }
        }
        c.restore();
        // spigolo verticale e bordi
        c.strokeStyle(V("rgba(255,255,255,0.25)")); c.lineWidth(2.5f); c.beginPath(); c.moveTo(128, 130); c.lineTo(128, 254); c.stroke();
        // faccia di sopra: la piastrella che cambia colore
        Rombo(c, 128, 64, 128, 64);
        c.fillStyle(lg(40, 10, 200, 120, { sh(top, 0.35f), top, sh(top, -0.18f) })); c.fill();
        Rombo(c, 128, 64, 96, 48);
        c.fillStyle(lg(60, 20, 190, 110, { sh(top, 0.18f), sh(top, -0.05f) })); c.fill();
        c.strokeStyle(V(rgba("#ffffff", 0.45f))); c.lineWidth(3); c.stroke();
        c.fillStyle(V(rgba("#ffffff", 0.32f))); c.beginPath(); c.ellipse(92, 50, 34, 12, -0.45f, 0, TAU); c.fill();
        if (festa) {
            c.lighter(); c.fillStyle(rg(128, 64, 0, 110, { "rgba(255,255,255,0.9)", "rgba(255,255,255,0)" })); Rombo(c, 128, 64, 128, 64); c.fill(); c.normal();
        }
        // contorno
        c.beginPath(); c.moveTo(128, 0); c.lineTo(256, 64); c.lineTo(256, 192); c.lineTo(128, 256); c.lineTo(0, 192); c.lineTo(0, 64); c.closePath();
        c.strokeStyle(V("rgba(0,0,0,0.55)")); c.lineWidth(3); c.stroke();
        c.strokeStyle(V("rgba(0,0,0,0.35)")); c.lineWidth(2); c.beginPath(); c.moveTo(0, 64); c.lineTo(128, 128); c.lineTo(256, 64); c.stroke();
    }

    // Gocciolo: piedi in (128, 246). f: 0 fermo, 1 salto, 2 di schiena, 3 di schiena in salto, 4 colpito, 5 festa
    static void DipingiEroe(K& c, int f, const std::string& corpo, const std::string& foglia, const std::string& stivali) {
        bool salto = f == 1 || f == 3, schiena = f == 2 || f == 3, colpito = f == 4, festa = f == 5;
        float sx = salto ? 0.88f : colpito ? 1.18f : 1, sy = salto ? 1.12f : colpito ? 0.82f : 1;
        // ombra
        if (!salto) { c.fillStyle(V("rgba(0,0,0,0.25)")); c.beginPath(); c.ellipse(128, 246, 62, 10, 0, 0, TAU); c.fill(); }
        // stivali
        auto Stivale = [&](float x, float y, float rot) {
            c.save(); c.translate(x, y); c.rotate(rot);
            c.fillStyle(lg(0, -14, 0, 14, { sh(stivali, 0.25f), stivali, sh(stivali, -0.3f) }));
            c.beginPath(); c.ellipse(4, 0, 26, 14, 0, 0, TAU); c.fill();
            c.strokeStyle(V(sh(stivali, -0.5f))); c.lineWidth(3); c.stroke();
            c.fillStyle(V("rgba(255,255,255,0.4)")); c.beginPath(); c.ellipse(-2, -6, 10, 4, 0, 0, TAU); c.fill();
            c.restore();
        };
        if (salto) { Stivale(100, 226, 0.5f); Stivale(158, 226, -0.5f); }
        else { Stivale(98, 236, 0); Stivale(160, 236, 0); }
        c.save();
        c.translate(128, 236); c.scale(sx, sy); c.translate(-128, -236);
        // il corpo a goccia (punta piegata all'indietro)
        auto Goccia = [&]() {
            c.beginPath(); c.moveTo(112, 40);
            c.bezierCurveTo(140, 80, 196, 118, 194, 164);
            c.arc(128, 166, 66, 0, PI_F);
            c.bezierCurveTo(62, 116, 96, 84, 112, 40);
            c.closePath();
        };
        c.glow(10, rgba(corpo, 0.6f));
        Goccia(); c.fillStyle(rgs(108, 130, 10, 120, { { 0, sh(corpo, 0.55f) }, { 0.45f, corpo }, { 1, sh(corpo, -0.35f) } })); c.fill();
        c.noGlow();
        Goccia(); c.strokeStyle(V(sh(corpo, -0.5f))); c.lineWidth(4); c.stroke();
        // riflessi d'acqua
        c.fillStyle(V("rgba(255,255,255,0.55)")); c.beginPath(); c.ellipse(92, 128, 12, 26, 0.35f, 0, TAU); c.fill();
        c.fillStyle(V("rgba(255,255,255,0.8)")); c.beginPath(); c.arc(100, 96, 6, 0, TAU); c.fill();
        c.fillStyle(V(rgba(sh(corpo, 0.6f), 0.35f))); c.beginPath(); c.ellipse(140, 206, 40, 12, 0, 0, TAU); c.fill();
        // germoglio
        c.strokeStyle(V(sh(foglia, -0.3f))); c.lineWidth(5); c.beginPath(); c.moveTo(112, 42); c.quadraticCurveTo(104, 22, 114, 10); c.stroke();
        for (int s = -1; s <= 1; s += 2) {
            c.save(); c.translate(114, 14); c.rotate(s * 0.9f + (festa ? 0.2f : 0));
            c.fillStyle(lg(0, -8, 0, 8, { sh(foglia, 0.3f), foglia, sh(foglia, -0.25f) }));
            c.beginPath(); c.moveTo(0, 0); c.quadraticCurveTo(s * 14.0f, -16, s * 34.0f, -2); c.quadraticCurveTo(s * 16.0f, 10, 0, 0); c.fill();
            c.strokeStyle(V(sh(foglia, -0.45f))); c.lineWidth(2); c.stroke();
            c.restore();
        }
        if (!schiena) {
            // occhi verso destra
            float ey = salto ? 146 : 152;
            for (int e = 0; e < 2; e++) {
                float ex = 132 + e * 40.0f;
                if (colpito) {
                    c.strokeStyle(V("#1a2a4a")); c.lineWidth(4); c.beginPath();
                    for (int q = 0; q < 24; q++) { float a = q * 0.55f, rr = 2 + q * 0.6f; float x = ex + std::cos(a) * rr, y = ey + std::sin(a) * rr; if (q == 0) c.moveTo(x, y); else c.lineTo(x, y); }
                    c.stroke();
                    continue;
                }
                c.fillStyle(V("#ffffff")); c.beginPath(); c.ellipse(ex, ey, 15, 19, 0, 0, TAU); c.fill();
                c.strokeStyle(V("#1a2a4a")); c.lineWidth(3); c.stroke();
                if (festa) { c.strokeStyle(V("#1a2a4a")); c.lineWidth(5); c.beginPath(); c.arc(ex, ey + 6, 9, PI_F * 1.1f, PI_F * 1.9f); c.stroke(); continue; }
                c.fillStyle(V("#1a2a4a")); c.beginPath(); c.ellipse(ex + 5, ey + 4, 8, 10, 0, 0, TAU); c.fill();
                c.fillStyle(V("#ffffff")); c.beginPath(); c.arc(ex + 8, ey - 1, 3.5f, 0, TAU); c.fill();
            }
            // guance e bocca
            c.fillStyle(V("rgba(255,120,150,0.55)")); c.beginPath(); c.ellipse(118, 186, 12, 7, 0, 0, TAU); c.fill(); c.beginPath(); c.ellipse(188, 184, 10, 6, 0, 0, TAU); c.fill();
            c.strokeStyle(V("#1a2a4a")); c.lineWidth(4);
            if (salto) { c.fillStyle(V("#7a2a3a")); c.beginPath(); c.ellipse(160, 190, 8, 10, 0, 0, TAU); c.fill(); c.stroke(); }
            else if (colpito) { c.beginPath(); c.moveTo(140, 194); for (int q = 1; q <= 6; q++) c.lineTo(140 + q * 7.0f, 194 + (q % 2 ? -5.0f : 5.0f)); c.stroke(); }
            else { c.beginPath(); c.arc(160, 182, 14, 0.2f, PI_F - 0.2f); c.stroke(); }
        } else {
            // di schiena: una conchiglia-zainetto
            c.fillStyle(rg(110, 170, 4, 40, { "#fff0e0", "#f0b890", "#c07850" })); c.beginPath(); c.ellipse(112, 170, 34, 30, 0, 0, TAU); c.fill();
            c.strokeStyle(V("#8a4a30")); c.lineWidth(3); c.stroke();
            for (int q = -2; q <= 2; q++) { c.beginPath(); c.moveTo(112, 196); c.lineTo(112 + q * 14.0f, 146); c.stroke(); }
        }
        c.restore();
    }

    // Nemici: piedi in (128, 246). f: 0 normale, 1 schiacciato (atterraggio), 2 forma alternativa (ghianda / dentro il cubo)
    static void DipingiNemico(K& c, int forma, int f, const std::string& c1, const std::string& c2) {
        float sx = f == 1 ? 1.15f : 1, sy = f == 1 ? 0.85f : 1;
        c.fillStyle(V("rgba(0,0,0,0.25)")); c.beginPath(); c.ellipse(128, 246, 54, 9, 0, 0, TAU); c.fill();
        c.save(); c.translate(128, 246); c.scale(sx, sy); c.translate(-128, -246);
        auto Occhi = [&](float x, float y, float d, bool arrabbiato) {
            for (int e = 0; e < 2; e++) {
                float ex = x + e * d;
                c.fillStyle(V("#ffffff")); c.beginPath(); c.ellipse(ex, y, 11, 13, 0, 0, TAU); c.fill();
                c.strokeStyle(V("#1a1010")); c.lineWidth(2.5f); c.stroke();
                c.fillStyle(V("#1a1010")); c.beginPath(); c.arc(ex + 3, y + 2, 6, 0, TAU); c.fill();
                c.fillStyle(V("#ffffff")); c.beginPath(); c.arc(ex + 5, y - 1, 2.2f, 0, TAU); c.fill();
                if (arrabbiato) { c.strokeStyle(V("#1a1010")); c.lineWidth(5); c.beginPath(); c.moveTo(ex - 12, y - 18 + (e ? 6 : 0)); c.lineTo(ex + 12, y - 18 + (e ? 0 : 6)); c.stroke(); }
            }
        };
        if (forma == 0) {   // Brace: palla di fuoco
            c.save(); c.lighter();
            c.fillStyle(rgs(128, 120, 0, 120, { { 0, rgba(c2, 0.7f) }, { 1, rgba(c1, 0) } })); c.beginPath(); c.arc(128, 170, 120, 0, TAU); c.fill();
            c.restore();
            c.fillStyle(lg(128, 60, 128, 140, { "#ffffff", c2, rgba(c1, 0.0f) }));
            c.beginPath(); c.moveTo(96, 130); c.quadraticCurveTo(104, 70, 128, 60); c.quadraticCurveTo(124, 96, 146, 84); c.quadraticCurveTo(160, 108, 160, 130); c.closePath(); c.fill();
            c.fillStyle(rgs(108, 150, 4, 78, { { 0, "#fffbe0" }, { 0.35f, c2 }, { 0.75f, c1 }, { 1, sh(c1, -0.45f) } }));
            c.beginPath(); c.arc(128, 176, 68, 0, TAU); c.fill();
            c.strokeStyle(V(rgba(sh(c1, -0.6f), 0.8f))); c.lineWidth(4);
            c.beginPath(); c.moveTo(80, 196); c.lineTo(100, 206); c.lineTo(96, 226); c.stroke();
            c.beginPath(); c.moveTo(176, 150); c.lineTo(164, 168); c.lineTo(180, 184); c.stroke();
            Occhi(110, 168, 34, true);
        } else if (forma == 1) {
            if (f == 2) {   // la ghianda
                c.fillStyle(lg(80, 150, 180, 240, { sh(c2, -0.1f), "#b8783a", "#6a3a1a" }));
                c.beginPath(); c.ellipse(128, 186, 50, 60, 0, 0, TAU); c.fill(); c.strokeStyle(V("#3a1a0a")); c.lineWidth(3); c.stroke();
                c.fillStyle(V("rgba(255,255,255,0.4)")); c.beginPath(); c.ellipse(108, 180, 10, 24, 0.2f, 0, TAU); c.fill();
                c.fillStyle(lg(70, 110, 190, 150, { "#a8865a", "#6a5030", "#4a3418" })); c.beginPath(); c.ellipse(128, 136, 60, 30, 0, PI_F, TAU); c.lineTo(188, 140); c.quadraticCurveTo(128, 160, 68, 140); c.closePath(); c.fill();
                c.strokeStyle(V("#2a1a08")); c.lineWidth(2.5f); c.stroke();
                for (int q = 0; q < 7; q++) { c.beginPath(); c.moveTo(76 + q * 16.0f, 112 + std::abs(q - 3) * 3.0f); c.lineTo(84 + q * 16.0f, 146); c.stroke(); }
                c.strokeStyle(V("#4a3418")); c.lineWidth(6); c.beginPath(); c.moveTo(128, 108); c.quadraticCurveTo(132, 90, 146, 86); c.stroke();
                c.strokeStyle(V("#1a0a04")); c.lineWidth(3); c.beginPath(); c.arc(116, 192, 7, 0.2f, PI_F - 0.2f); c.stroke(); c.beginPath(); c.arc(144, 192, 7, 0.2f, PI_F - 0.2f); c.stroke();
            } else {        // Spinello il riccio
                c.fillStyle(V(sh(c1, -0.35f)));
                for (int q = 0; q < 11; q++) {
                    float a = PI_F + 0.15f + q * (PI_F * 0.95f / 10), r0 = 58, r1 = 96 + (q % 2) * 14;
                    c.beginPath(); c.moveTo(118 + std::cos(a - 0.17f) * r0, 180 + std::sin(a - 0.17f) * r0); c.lineTo(118 + std::cos(a) * r1, 180 + std::sin(a) * r1);
                    c.lineTo(118 + std::cos(a + 0.17f) * r0, 180 + std::sin(a + 0.17f) * r0); c.closePath(); c.fill();
                }
                c.fillStyle(rgs(100, 150, 6, 80, { { 0, sh(c1, 0.35f) }, { 0.6f, c1 }, { 1, sh(c1, -0.4f) } })); c.beginPath(); c.ellipse(120, 182, 70, 60, 0, 0, TAU); c.fill();
                c.strokeStyle(V(sh(c1, -0.6f))); c.lineWidth(3); c.stroke();
                // muso
                c.fillStyle(lg(150, 160, 210, 210, { sh(c2, 0.2f), c2, sh(c2, -0.2f) }));
                c.beginPath(); c.moveTo(140, 150); c.quadraticCurveTo(206, 168, 214, 196); c.quadraticCurveTo(190, 226, 140, 226); c.closePath(); c.fill();
                c.strokeStyle(V(sh(c2, -0.55f))); c.lineWidth(3); c.stroke();
                c.fillStyle(V("#ff6a8a")); c.beginPath(); c.arc(214, 194, 9, 0, TAU); c.fill();
                c.fillStyle(V("#1a1010")); c.beginPath(); c.ellipse(168, 176, 8, 11, 0, 0, TAU); c.fill();
                c.fillStyle(V("#ffffff")); c.beginPath(); c.arc(170, 172, 3, 0, TAU); c.fill();
                c.strokeStyle(V("#1a1010")); c.lineWidth(5); c.beginPath(); c.moveTo(152, 156); c.lineTo(180, 164); c.stroke();
                c.strokeStyle(V("#1a1010")); c.lineWidth(3); c.beginPath(); c.moveTo(178, 210); c.lineTo(196, 206); c.stroke();
                c.fillStyle(V(sh(c2, -0.3f))); c.beginPath(); c.ellipse(100, 240, 16, 8, 0, 0, TAU); c.fill(); c.beginPath(); c.ellipse(150, 240, 16, 8, 0, 0, TAU); c.fill();
            }
        } else if (forma == 2) {   // Brinella: fiocco di brina con il visino
            c.save(); c.lighter(); c.fillStyle(rgs(128, 160, 0, 110, { { 0, rgba(c1, 0.6f) }, { 1, rgba(c2, 0) } })); c.beginPath(); c.arc(128, 160, 110, 0, TAU); c.fill(); c.restore();
            c.strokeStyle(V(c1)); c.lineWidth(9);
            for (int q = 0; q < 6; q++) {
                float a = q * TAU / 6 + 0.26f, x1 = 128 + std::cos(a) * 92, y1 = 160 + std::sin(a) * 92;
                c.beginPath(); c.moveTo(128, 160); c.lineTo(x1, y1); c.stroke();
                for (int s = -1; s <= 1; s += 2) {
                    float xm = 128 + std::cos(a) * 62, ym = 160 + std::sin(a) * 62;
                    c.beginPath(); c.moveTo(xm, ym); c.lineTo(xm + std::cos(a + s * 0.8f) * 24, ym + std::sin(a + s * 0.8f) * 24); c.stroke();
                }
            }
            c.strokeStyle(V(c2)); c.lineWidth(3);
            for (int q = 0; q < 6; q++) { float a = q * TAU / 6 + 0.26f; c.beginPath(); c.moveTo(128, 160); c.lineTo(128 + std::cos(a) * 92, 160 + std::sin(a) * 92); c.stroke(); }
            c.fillStyle(rgs(118, 150, 4, 50, { { 0, "#ffffff" }, { 0.6f, sh(c1, 0.3f) }, { 1, c2 } })); c.beginPath(); c.arc(128, 160, 46, 0, TAU); c.fill();
            c.strokeStyle(V(sh(c2, -0.4f))); c.lineWidth(3); c.stroke();
            c.fillStyle(V("#1a2a5a")); c.beginPath(); c.ellipse(114, 156, 6, 9, 0, 0, TAU); c.fill(); c.beginPath(); c.ellipse(144, 156, 6, 9, 0, 0, TAU); c.fill();
            c.fillStyle(V("rgba(255,140,190,0.6)")); c.beginPath(); c.ellipse(104, 174, 8, 5, 0, 0, TAU); c.fill(); c.beginPath(); c.ellipse(154, 174, 8, 5, 0, 0, TAU); c.fill();
            c.strokeStyle(V("#1a2a5a")); c.lineWidth(3); c.beginPath(); c.arc(129, 170, 8, 0.3f, PI_F - 0.3f); c.stroke();
        } else if (forma == 3) {   // Lucciola d'oro
            c.save(); c.lighter(); c.fillStyle(rgs(128, 170, 0, 120, { { 0, rgba(c1, 0.75f) }, { 1, rgba(c1, 0) } })); c.beginPath(); c.arc(128, 170, 120, 0, TAU); c.fill(); c.restore();
            for (int s = -1; s <= 1; s += 2) {
                c.save(); c.translate(128 + s * 20.0f, 130); c.rotate(s * (f == 1 ? 0.2f : 0.6f));
                c.fillStyle(V("rgba(230,250,255,0.6)")); c.beginPath(); c.ellipse(s * 34.0f, -10, 40, 20, 0, 0, TAU); c.fill();
                c.strokeStyle(V("rgba(255,255,255,0.9)")); c.lineWidth(2); c.stroke();
                c.restore();
            }
            c.fillStyle(rgs(118, 176, 4, 60, { { 0, "#ffffff" }, { 0.4f, c1 }, { 1, sh(c1, -0.3f) } })); c.beginPath(); c.ellipse(128, 186, 52, 50, 0, 0, TAU); c.fill();
            c.fillStyle(V(c2)); c.beginPath(); c.ellipse(128, 136, 40, 30, 0, 0, TAU); c.fill();
            c.strokeStyle(V(sh(c2, -0.4f))); c.lineWidth(3); c.stroke();
            c.strokeStyle(V(c2)); c.lineWidth(4);
            for (int s = -1; s <= 1; s += 2) { c.beginPath(); c.moveTo(128 + s * 14.0f, 110); c.quadraticCurveTo(128 + s * 24.0f, 80, 128 + s * 40.0f, 84); c.stroke(); c.fillStyle(V(c1)); c.beginPath(); c.arc(128 + s * 40.0f, 84, 7, 0, TAU); c.fill(); }
            c.fillStyle(V("#ffffff")); c.beginPath(); c.ellipse(114, 134, 9, 11, 0, 0, TAU); c.fill(); c.beginPath(); c.ellipse(142, 134, 9, 11, 0, 0, TAU); c.fill();
            c.fillStyle(V("#1a1408")); c.beginPath(); c.arc(116, 136, 5, 0, TAU); c.fill(); c.beginPath(); c.arc(144, 136, 5, 0, TAU); c.fill();
            c.strokeStyle(V("rgba(120,80,20,0.6)")); c.lineWidth(3); for (int q = 0; q < 3; q++) { c.beginPath(); c.moveTo(88, 186 + q * 16.0f); c.quadraticCurveTo(128, 196 + q * 16.0f, 168, 186 + q * 16.0f); c.stroke(); }
        } else {   // Talpone con l'elmetto da minatore
            c.fillStyle(rgs(104, 160, 6, 90, { { 0, sh(c1, 0.35f) }, { 0.6f, c1 }, { 1, sh(c1, -0.45f) } })); c.beginPath(); c.ellipse(128, 180, 74, 66, 0, 0, TAU); c.fill();
            c.strokeStyle(V(sh(c1, -0.6f))); c.lineWidth(3); c.stroke();
            c.fillStyle(V(rgba(sh(c1, 0.5f), 0.6f))); c.beginPath(); c.ellipse(128, 200, 44, 34, 0, 0, TAU); c.fill();
            // elmetto
            c.fillStyle(lg(70, 100, 180, 140, { "#ffe07a", "#e0a020", "#a06a10" })); c.beginPath(); c.ellipse(128, 132, 62, 40, 0, PI_F, TAU); c.closePath(); c.fill();
            c.strokeStyle(V("#6a4008")); c.lineWidth(3); c.stroke();
            c.fillStyle(V("#a06a10")); c.fillRect(62, 128, 132, 10);
            c.save(); c.lighter(); c.fillStyle(rg(128, 104, 0, 34, { "rgba(255,255,220,0.95)", "rgba(255,240,150,0)" })); c.beginPath(); c.arc(128, 104, 34, 0, TAU); c.fill(); c.restore();
            c.fillStyle(V("#fffbe0")); c.beginPath(); c.arc(128, 104, 10, 0, TAU); c.fill();
            // occhietti, naso, baffi
            c.fillStyle(V("#1a1010")); c.beginPath(); c.arc(108, 160, 5, 0, TAU); c.fill(); c.beginPath(); c.arc(148, 160, 5, 0, TAU); c.fill();
            c.fillStyle(rg(124, 178, 2, 16, { "#ffd0e0", c2, sh(c2, -0.3f) })); c.beginPath(); c.ellipse(128, 182, 16, 12, 0, 0, TAU); c.fill();
            c.strokeStyle(V("rgba(20,10,10,0.7)")); c.lineWidth(2);
            for (int s = -1; s <= 1; s += 2) for (int q = -1; q <= 1; q++) { c.beginPath(); c.moveTo(128 + s * 18.0f, 184 + q * 4.0f); c.lineTo(128 + s * 48.0f, 180 + q * 10.0f); c.stroke(); }
            // zampe con artigli
            for (int s = -1; s <= 1; s += 2) {
                c.fillStyle(V(c2)); c.beginPath(); c.ellipse(128 + s * 60.0f, 216, 24, 16, s * 0.4f, 0, TAU); c.fill();
                c.strokeStyle(V("#f6f0e0")); c.lineWidth(4);
                for (int q = -1; q <= 1; q++) { c.beginPath(); c.moveTo(128 + s * 74.0f, 210 + q * 8.0f); c.lineTo(128 + s * 90.0f, 214 + q * 10.0f); c.stroke(); }
            }
        }
        c.restore();
    }
    static void DipingiNuvola(K& c, const std::string& col) {
        // arcobaleno sotto
        const char* arc[5] = { "#ff5a5a", "#ffb03a", "#ffe04a", "#5ad06a", "#4a9aff" };
        for (int q = 0; q < 5; q++) { c.strokeStyle(V(rgba(arc[q], 0.7f))); c.lineWidth(6); c.beginPath(); c.arc(160, 190, 120 - q * 7.0f, PI_F * 1.1f, PI_F * 1.9f); c.stroke(); }
        const float bx[7] = { 70, 112, 160, 210, 250, 130, 190 }, by[7] = { 128, 98, 84, 98, 128, 140, 140 }, br[7] = { 40, 52, 62, 50, 38, 44, 44 };
        c.glow(12, "rgba(255,255,255,0.7)");
        for (int q = 0; q < 7; q++) { c.fillStyle(rgs(bx[q] - 10, by[q] - 16, 4, br[q] * 1.2f, { { 0, "#ffffff" }, { 0.6f, col }, { 1, sh(mixc(col, "#b0a0e0", 0.35f), -0.1f) } })); c.beginPath(); c.arc(bx[q], by[q], br[q], 0, TAU); c.fill(); }
        c.noGlow();
        c.strokeStyle(V("#5a4a8a")); c.lineWidth(3);
        c.beginPath(); c.arc(140, 116, 8, PI_F * 1.1f, PI_F * 1.9f); c.stroke(); c.beginPath(); c.arc(180, 116, 8, PI_F * 1.1f, PI_F * 1.9f); c.stroke();
        c.beginPath(); c.arc(160, 128, 8, 0.3f, PI_F - 0.3f); c.stroke();
        c.fillStyle(V("rgba(255,150,190,0.55)")); c.beginPath(); c.ellipse(124, 132, 9, 5, 0, 0, TAU); c.fill(); c.beginPath(); c.ellipse(196, 132, 9, 5, 0, 0, TAU); c.fill();
    }
    static void DipingiSfondo(K& c, int tema, const std::string& c1, const std::string& c2, int seme) {
        Cielo s;
        s.fermate = { c1, mixc(c1, c2, 0.5f), c2 };
        if (tema == 0) { s.sole[0] = 1060; s.sole[1] = 130; s.sole[2] = 46; s.coloreSole = "#fff2a0"; s.raggi = true; s.nuvole = { { 120, { "#ffffff", "#ffffff", "#d0e0f0" } }, { 200, { "#ffffff", "#ffffff", "#d8e8f8" } } }; }
        else if (tema == 1) { s.sole[0] = 300; s.sole[1] = 420; s.sole[2] = 90; s.coloreSole = "#ffd070"; }
        else if (tema == 2) { s.stelle = true; s.aurora = true; s.luna[0] = 1080; s.luna[1] = 110; s.luna[2] = 40; s.coloreLuna = "#e8f0ff"; }
        else if (tema == 3) { s.stelle = false; s.nuvole = { { 140, { "#5a2020", "#8a3a2a", "#2a0a0a" } } }; }
        else if (tema == 4) { s.stelle = true; s.luna[0] = 220; s.luna[1] = 130; s.luna[2] = 52; s.coloreLuna = "#fff6d0"; s.nuvole = { { 200, { "#3a3a6a", "#5a5a8a", "#1a1a3a" } } }; }
        else { s.stelle = false; }
        DisegnaCielo(c, s);
        Cresta lontana, vicina;
        lontana.seme = 11 + seme; vicina.seme = 23 + seme;
        lontana.base = 560; lontana.amp = 180; vicina.base = 660; vicina.amp = 120;
        if (tema == 0) {
            lontana.top = "#7ab8d8"; lontana.bot = "#a8d8e8"; lontana.haze = "#e8f8ff";
            vicina.top = "#5ab04a"; vicina.bot = "#3a8a3a"; vicina.light = "#8ad86a"; vicina.shade = "#2a6a2a";
        } else if (tema == 1) {
            lontana.top = "#d8905a"; lontana.bot = "#e8b07a"; lontana.haze = "#ffe0a0"; lontana.strata = "rgba(120,60,20,0.3)";
            vicina.top = "#f0c070"; vicina.bot = "#d89a50"; vicina.light = "#ffe0a0"; vicina.shade = "#b07a3a"; vicina.k = 12;
        } else if (tema == 2) {
            lontana.top = "#4a5a9a"; lontana.bot = "#6a7ab8"; lontana.punte = true; lontana.haze = "#3a2a70";
            vicina.top = "#a8c8f0"; vicina.bot = "#6a8ac8"; vicina.light = "#e8f4ff"; vicina.shade = "#4a6aa8"; vicina.punte = true;
        } else if (tema == 3) {
            lontana.top = "#3a1a20"; lontana.bot = "#5a2a20"; lontana.punte = true; lontana.lava = true; lontana.haze = "#8a2a1a"; lontana.hazeA = 0.4f;
            vicina.top = "#2a1418"; vicina.bot = "#140a0c"; vicina.light = "#5a2a2a"; vicina.lava = true;
        } else if (tema == 4) {
            lontana.top = "#2a2a5a"; lontana.bot = "#3a3a70"; lontana.haze = "#1a1a40";
            vicina.top = "#1a1a3a"; vicina.bot = "#0a0a1a"; vicina.light = "#3a3a6a";
        } else {
            lontana.top = "#3a1a5a"; lontana.bot = "#2a1040"; lontana.soffitto = true; lontana.base = 520; lontana.amp = 160;
            vicina.top = "#2a1040"; vicina.bot = "#140820"; vicina.light = "#6a3a9a"; vicina.punte = true;
        }
        c.save(); c.scale(1280.0f / 1920.0f, 1); DisegnaCresta(c, lontana); DisegnaCresta(c, vicina); c.restore();
        Caso r; r.Semina(900 + seme);
        if (tema == 0) {
            ColoriAlbero a{ "#6a4a2a", "#2a7a3a", "#4aa84a", "#8ad86a", "#c8f0a0", "#ffffff", "#ff6a8a" };
            for (int q = 0; q < 7; q++) { float x = q < 3 ? r.F(20, 320) : q < 6 ? r.F(960, 1260) : r.F(20, 1260); AlberoTondo(c, x, 690 + r.F(0, 20), r.F(110, 170), a, 5 + q); }
            ColoriFiore fi{ "#3a8a3a", "#5ab04a", "#ff7ab0", "#ffe07a" };
            for (int q = 0; q < 24; q++) { float x = q % 2 ? r.F(0, 330) : r.F(950, 1280); Fiore(c, x, 712, r.F(26, 46), fi, 40 + q); }
        } else if (tema == 1) {
            ColoriAlbero a{ "#6a8a3a", "#3a7a3a", "#5a9a4a", "#8ac86a", "", "", "" };
            Cactus(c, 160, 700, 150, a); Cactus(c, 1140, 706, 120, a); Cactus(c, 1230, 712, 80, a);
        } else if (tema == 2) {
            ColoriAlbero a{ "#4a3a2a", "#2a4a5a", "#3a6a7a", "#6a9aaa", "", "", "" }; a.snow = true;
            for (int q = 0; q < 8; q++) { float x = q % 2 ? r.F(10, 320) : r.F(960, 1270); Pino(c, x, 716, r.F(120, 220), a); }
        } else if (tema == 3) {
            c.save(); c.lighter();
            for (int q = 0; q < 40; q++) { float x = r.F(0, 1280), y = r.F(300, 700); c.fillStyle(V(rgba("#ff9a3a", r.F(0.2f, 0.7f)))); c.beginPath(); c.arc(x, y, r.F(1, 3), 0, TAU); c.fill(); }
            c.restore();
        } else if (tema == 4) {
            ColoriAlbero a{ "#3a2a3a", "#1a3a3a", "#2a5a4a", "#4a8a6a", "", "", "" };
            Isola(c, 1080, 300, 180, "#4a3a5a", "#3a7a5a", a, 9); Isola(c, 170, 420, 120, "#4a3a5a", "#3a7a5a", a, 13);
        } else {
            ColoriCristallo cr{ "#3a1a6a", "#8a4ad0", "#e0b0ff", "#c870ff" };
            for (int q = 0; q < 9; q++) { float x = q % 2 ? r.F(10, 330) : r.F(950, 1270); Cristalli(c, x, 716, r.F(80, 200), cr, 70 + q); }
        }
    }

    // ======================= SUONI =======================
    void PreparaSuoni() {
        CreaSuono("pi_salto", 0.18f, [](float t) { return 0.3f * Onda(3, (380 + 900 * t) * t) * Inviluppo(t, 0, 0.18f, 1.5f) + 0.08f * Onda(1, (760 + 1800 * t) * t) * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("pi_colore", 0.22f, [](float t) { float f = t < 0.08f ? 784 : 1175; return 0.26f * (Onda(3, f * t) + 0.3f * Onda(1, f * 2 * t)) * Inviluppo(t, 0, 0.22f, 1.5f); });
        CreaSuono("pi_mezzo", 0.18f, [](float t) { float f = t < 0.07f ? 659 : 880; return 0.24f * Onda(3, f * t) * Inviluppo(t, 0, 0.18f, 1.5f); });
        CreaSuono("pi_spento", 0.25f, [](float t) { return 0.24f * Onda(1, (700 - 1200 * t) * t) * Inviluppo(t, 0, 0.25f, 1.5f); });
        CreaSuono("pi_rimbalzo", 0.12f, [](float t) { return 0.22f * Onda(3, (140 - 200 * t) * t) * Inviluppo(t, 0, 0.12f, 2) + 0.1f * Rumore() * Inviluppo(t, 0, 0.04f, 3); });
        CreaSuono("pi_schiusa", 0.5f, [](float t) { return 0.25f * Rumore() * Inviluppo(t, 0, 0.12f, 2) + 0.25f * Onda(2, (200 + 400 * t) * t) * Inviluppo(t, 0.05f, 0.5f, 1.5f); });
        CreaSuono("pi_colpito", 0.9f, [](float t) {
            float f = 520 * std::exp(-t * 1.6f) + 40 * std::sin(t * 60);
            return 0.35f * Onda(0, f * t) * Inviluppo(t, 0, 0.9f, 1.2f) * 0.6f + 0.2f * Rumore() * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("pi_cade", 1.2f, [](float t) { return 0.32f * Onda(3, (900 * std::exp(-t * 1.5f) + 80) * t) * Inviluppo(t, 0, 1.2f, 1); });
        CreaSuono("pi_nuvola", 1.0f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 1319, 1568 }; int n = std::min(5, (int)(t * 7)); return 0.24f * Onda(3, m[n] * t) * Inviluppo(t, 0, 1.0f, 0.8f) + 0.08f * Rumore() * Inviluppo(t, 0.3f, 1.0f, 1); });
        CreaSuono("pi_preso", 0.45f, [](float t) { static const float m[] = { 880, 1109, 1319, 1760 }; int n = std::min(3, (int)(t * 10)); return 0.28f * Onda(1, m[n] * t) * Inviluppo(t, 0, 0.45f, 1.2f); });
        CreaSuono("pi_gelo", 1.0f, [](float t) { return 0.2f * (Onda(3, 1568 * t) + Onda(3, 2093 * t) * 0.6f + Onda(3, 2637 * t) * 0.4f) * Inviluppo(t, 0, 1.0f, 1) * (0.6f + 0.4f * std::sin(t * 50)); });
        CreaSuono("pi_brina", 0.35f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.7f; return 0.18f * y * Inviluppo(t, 0, 0.35f, 1.5f) + 0.12f * Onda(3, 2400 * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("pi_talpa", 0.3f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.15f; return 0.4f * y * Inviluppo(t, 0.02f, 0.3f, 1.5f); });
        CreaSuono("pi_spinello", 1.4f, [](float t) { return 0.3f * Onda(2, (700 * std::exp(-t * 2.2f) + 60) * t) * Inviluppo(t, 0, 1.4f, 1) + (t > 1.1f ? 0.4f * Rumore() * Inviluppo(t - 1.1f, 0, 0.3f, 2) : 0.0f); });
        CreaSuono("pi_festa", 1.8f, [](float t) {
            static const float m[] = { 523, 659, 784, 1047, 784, 1047, 1319, 1568 }; int n = std::min(7, (int)(t * 6));
            return 0.26f * (Onda(3, m[n] * t) * 0.6f + Onda(1, m[n] * 0.5f * t) * 0.4f) * Inviluppo(t, 0, 1.8f, 0.6f); });
        CreaSuono("pi_vita", 0.8f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093 }; int n = std::min(3, (int)(t * 8)); return 0.24f * Onda(0, m[n] * t) * 0.5f * Inviluppo(t, 0, 0.8f, 1); });
    }
    std::vector<Brano> BraniPredefiniti() const override {
        std::vector<Brano> b;
        b.push_back(CreaBrano("Gocciolo - Tema", 132, 8, {
            { "Melodia", 3, 0.32f, "C5:1 E5:1 G5:1 E5:1 A5:2 G5:2 F5:1 A5:1 G5:1 F5:1 E5:2 C5:2 D5:1 F5:1 E5:1 D5:1 C5:1 E5:1 G5:2 A5:1 G5:1 E5:1 C5:1 D5:4" },
            { "Controcanto", 1, 0.18f, "E4:2 G4:2 F4:2 A4:2 E4:2 G4:2 F4:2 B4:2" },
            { "Basso", 2, 0.38f, "C2:1 C3:1 G2:1 C3:1 F2:1 F3:1 C3:1 F3:1 C2:1 C3:1 G2:1 C3:1 G1:1 G2:1 D3:1 G2:1" },
            { "Batteria", 4, 0.42f, "K.h.S.h.K.hKS.h.", true } }));
        b.push_back(CreaBrano("Gocciolo - Giardino di Primavera", 120, 8, {
            { "Flauto", 3, 0.34f, "G5:1 A5:1 B5:2 D6:2 B5:1 A5:1 G5:2 E5:2 D5:1 E5:1 G5:2 A5:2 G5:4 R:2 B5:1 C6:1 D6:2 E6:2 D6:1 B5:1 A5:2 G5:2 A5:1 B5:1 A5:2 G5:4" },
            { "Arpa", 1, 0.18f, "G3:1 D4:1 G4:1 B4:1 C4:1 E4:1 G4:1 C5:1 D4:1 F#4:1 A4:1 D5:1 G3:1 B3:1 D4:1 G4:1" },
            { "Basso", 2, 0.34f, "G2:2 R:2 C2:2 R:2 D2:2 R:2 G2:2 R:2" },
            { "Legnetti", 4, 0.30f, "K..hS.h.K.h.S.hh", true } }));
        b.push_back(CreaBrano("Gocciolo - Dune del Tramonto", 108, 8, {
            { "Oboe", 1, 0.32f, "D5:2 E5:1 F5:1 A5:2 G#5:1 A5:1 Bb5:2 A5:2 G5:1 F5:1 E5:2 D5:2 E5:1 F5:1 G5:2 F5:1 E5:1 D5:4 R:4" },
            { "Liuto", 2, 0.18f, "D4:1 A4:1 D5:1 A4:1 Bb3:1 F4:1 Bb4:1 F4:1 C4:1 G4:1 C5:1 G4:1 A3:1 E4:1 A4:1 C#5:1" },
            { "Basso", 3, 0.42f, "D2:2 D2:1 A1:1 Bb1:2 Bb1:1 F1:1 C2:2 C2:1 G1:1 A1:2 A1:1 E1:1" },
            { "Tamburello", 4, 0.34f, "K.hhS.h.K.hhS.hS", true } }));
        b.push_back(CreaBrano("Gocciolo - Ghiacciaio di Cristallo", 96, 8, {
            { "Celesta", 3, 0.32f, "E6:1 B5:1 G5:1 B5:1 E6:2 F#6:2 G6:1 F#6:1 E6:1 D6:1 B5:4 C6:1 G5:1 E5:1 G5:1 C6:2 D6:2 E6:1 D6:1 C6:1 B5:1 A5:4" },
            { "Archi", 1, 0.2f, "E3:8 C3:8 A2:8 B2:8" },
            { "Basso", 3, 0.38f, "E2:4 C2:4 A1:4 B1:4" },
            { "Campanelle", 4, 0.22f, "h..h..h.K...h..h", true } }));
        b.push_back(CreaBrano("Gocciolo - Vulcano delle Lucciole", 144, 8, {
            { "Guida", 0, 0.24f, "A4:1 A4:1 C5:1 A4:1 D5:1 A4:1 E5:1 D5:1 C5:1 A4:1 G4:1 A4:1 E4:2 G4:2 A4:1 A4:1 C5:1 A4:1 E5:1 A4:1 G5:1 E5:1 D5:2 C5:2 B4:4" },
            { "Basso", 2, 0.4f, "A1:1 A1:1 A2:1 A1:1 F1:1 F1:1 F2:1 F1:1 G1:1 G1:1 G2:1 G1:1 E1:1 E1:1 E2:1 E1:1" },
            { "Batteria", 4, 0.5f, "K.hKS.hhK.KhS.ho", true } }));
        b.push_back(CreaBrano("Gocciolo - Festa", 150, 4, {
            { "Trombe", 0, 0.28f, "C5:1 E5:1 G5:1 C6:1 G5:1 C6:2 R:1 D6:1 E6:2 D6:1 C6:1 G5:2 C6:2" },
            { "Basso", 2, 0.36f, "C3:1 G2:1 C3:1 G2:1 F2:1 C3:1 G2:1 D3:1" },
            { "Batteria", 4, 0.45f, "K.S.K.S.KKS.K.SS", true } }));
        return b;
    }

    // ======================= PARTITA =======================
    void Nuova(uint64_t s, int g) override {
        seme = s; giocatore = g;
        caso.Semina(s ^ 0x9a51d0ull);
        regista = Regista{};
        livello = 0; punteggio = 0; tempo = 0;
        finito = vinto = false; puntiDiControllo = 0;
        vite = std::max(1, IntDi(Gen(), "vite", 4));
        prossimaVita = IntDi(Gen(), "vitaExtra", 8000);
        if (prossimaVita <= 0) prossimaVita = 1 << 30;
        part.v.clear(); testi.clear();
        LeggiRecord();
        IniziaLivello();
        sottoScritta = TestoDi(Gen(), "missione", "Ridai i colori alle piramidi del Regno Arcobaleno!");
    }
    void LeggiRecord() { std::ifstream f(FileAccanto(".record")); record = 0; if (f) f >> record; }
    void ScriviRecord() { if (punteggio <= record) return; record = punteggio; std::ofstream f(FileAccanto(".record")); if (f) f << record; }

    void IniziaLivello() {
        righe = std::max(3, std::min(9, IntDi(Liv(), "righe", 6)));
        Geometria();
        cubo.assign(righe * (righe + 1) / 2, 0);
        lampo.assign(cubo.size(), 0.0f);
        nemici.clear();
        // le nuvolette: sempre le stesse per questo seme e questo livello
        nuvole.clear();
        int nn = std::max(0, std::min(8, IntDi(Liv(), "nuvole", 2)));
        std::vector<std::pair<int, int>> posti;
        for (int r = 0; r <= righe - 2; r++) for (int l = 0; l < 2; l++) posti.push_back({ r, l });
        Caso q; q.Semina(Mescola(seme, (uint64_t)livello * 977 + 13));
        for (int i = (int)posti.size() - 1; i > 0; i--) std::swap(posti[i], posti[q.I(0, i)]);
        // prima i posti piu' in basso (piu' utili), poi a caso
        std::stable_sort(posti.begin(), posti.end(), [](const std::pair<int, int>& a, const std::pair<int, int>& b) { return (a.first >= 2) > (b.first >= 2); });
        for (int i = 0; i < nn && i < (int)posti.size(); i++) nuvole.push_back({ posti[i].first, posti[i].second, false });
        eroe = Salto{}; eroe.r0 = eroe.r1 = 0; eroe.c0 = eroe.c1 = 0; eroe.t = 1;
        dirEroe = 1; retro = false;
        fase = ENTRA; tFase = 0; tSpawn = 2.2f; tGelo = 0; tLivello = 0; tInvuln = 0; bufDir = -1; tBuf = 0; nuvolaAttiva = -1; bonusMostrato = 0;
        scritta = "LIVELLO " + std::to_string(livello + 1);
        sottoScritta = NomeLivello(livello) + "  -  " + NOMI_REGOLE[Regola()];
        tScritta = 2.6f;
        if (DurataDemo() > 0) { fase = DEMO; tScritta = 0; demoUltimi = 0; }
        SuonaMusica(BranoDi(TestoDi(Liv(), "musica", std::string("Gocciolo - ") + NOMI_MONDI[(livello / 4) % 4])));
        puntiDiControllo++;
    }

    void Punti(int p, Vector2 dove, Color c) {
        if (p <= 0) return;
        punteggio += p;
        testi.push_back({ dove, "+" + std::to_string(p), 1.0f, c });
        while (punteggio >= prossimaVita) {
            vite++; Suona("pi_vita");
            testi.push_back({ { dove.x, dove.y - 50 }, "VITA IN PIU'!", 1.6f, Hex(0x7aff9a) });
            prossimaVita += std::max(1000, IntDi(Gen(), "vitaOgni", 14000));
        }
    }
    Color ColoreCubo(int stato) const {
        const char* k = stato == 0 ? "coloreInizio" : stato == 1 ? "coloreMezzo" : "coloreFine";
        return ColoreDi(Liv(), k, Hex(stato == 0 ? 0x3a7ad8 : stato == 1 ? 0xf0d84a : 0xff6aa0));
    }
    // Gocciolo atterra su un cubo: cambia il colore secondo la regola
    void Colora(int r, int c) {
        int i = Idx(r, c), &s = cubo[i], prima = s, reg = Regola();
        if (reg == 0) s = 2;
        else if (reg == 1) s = std::min(2, s + 1);
        else if (reg == 2) s = s == 2 ? 0 : 2;
        else s = s == 2 ? 1 : s + 1;
        if (s == prima) return;
        lampo[i] = 1;
        Vector2 p = Pos((float)r, (float)c);
        if (s == 2) { Suona("pi_colore"); Punti(IntDi(Gen(), "puntiCubo", 25), { p.x, p.y - W * 0.6f }, ColoreCubo(2)); part.Esplosione(p, ColoreCubo(2), 14, 260, 5, 0.5f); }
        else if (s > prima) { Suona("pi_mezzo", 0.8f); Punti(IntDi(Gen(), "puntiCubo", 25) / 2, { p.x, p.y - W * 0.6f }, ColoreCubo(1)); }
        else Suona("pi_spento");
        if (Completa()) IniziaFesta();
    }
    bool Completa() const { for (int s : cubo) if (s != 2) return false; return true; }
    void IniziaFesta() {
        fase = FESTA; tFase = 0;
        for (auto& n : nemici) if (!n.cade) { Vector2 p = Dove(n.s); part.Esplosione(p, Hex(0xffffff), 12, 300, 4, 0.5f); }
        nemici.clear();
        Suona("pi_festa");
        SuonaMusica(BranoDi(TestoDi(Gen(), "musicaFesta", "Gocciolo - Festa")));
        scritta = "PIRAMIDE COMPLETATA!"; sottoScritta = ""; tScritta = 2.6f;
        regista.TappaFinita(tLivello, 30 + righe * righe * 1.2f);
        int bonus = IntDi(Liv(), "bonus", 1000);
        int libere = 0; for (auto& n : nuvole) if (!n.usata) libere++;
        int bn = libere * IntDi(Gen(), "puntiNuvola", 100);
        bonusMostrato = bonus + bn;
        Punti(bonus + bn, { 960, Y0 - W * 0.8f }, Hex(0xffe066));
    }
    void Morte(bool caduto) {
        if (fase == COLPITO || fase == CADE || fase == FESTA) return;
        regista.VitaPersa();
        if (caduto) { fase = CADE; Suona("pi_cade"); }
        else { fase = COLPITO; Suona("pi_colpito"); tScosse = 0.4f; Vector2 p = Dove(eroe); part.Esplosione({ p.x, p.y - W * 0.4f }, Hex(0x9ad8ff), 30, 420, 6, 0.7f); }
        tFase = 0;
        testi.push_back({ { Dove(eroe).x, Dove(eroe).y - W }, "SPLASH!", 1.4f, Hex(0x9ad8ff) });
    }
    void DopoMorte(bool inCima) {
        vite--;
        nemici.clear();
        if (vite <= 0) {
            finito = true; ScriviRecord();
            scritta = "PARTITA FINITA"; sottoScritta = "Punteggio " + std::to_string(punteggio); tScritta = 99;
            return;
        }
        int r, c; Cella(eroe, r, c);
        if (inCima || !Valida(r, c)) { r = 0; c = 0; }
        eroe = Salto{}; eroe.r0 = eroe.r1 = r; eroe.c0 = eroe.c1 = c; eroe.t = 1;
        fase = GIOCA; tInvuln = 1.2f; tSpawn = 2.5f; bufDir = -1;
    }

    // ---- nemici ----
    int Quanti(int tipo) const { return std::max(0, IntDi(Liv(), ("quanti" + std::to_string(tipo + 1)).c_str(), 0)); }
    int InCampo(int tipo) const { int n = 0; for (auto& e : nemici) if (e.tipo == tipo && !e.via) n++; return n; }
    float VelNemico(int tipo) const { return std::max(0.2f, NumDi(NemJ(tipo), "velocita", 100) / 100.0f) * std::max(0.3f, NumDi(Liv(), "velocita", 1.0f)) * (0.8f + 0.2f * regista.sfida); }
    void Arriva() {
        std::vector<int> scelte; std::vector<float> pesi; float tot = 0;
        for (int k = 0; k < 5; k++) {
            int q = Quanti(k);
            if (q <= 0 || InCampo(k) >= q) continue;
            int comp = Comp(k);
            float p = comp == 0 ? 5.0f : comp == 1 ? 3.0f : comp == 4 ? 2.0f : 1.5f;
            scelte.push_back(k); pesi.push_back(p); tot += p;
        }
        if (scelte.empty()) return;
        float u = caso.F() * tot; int tipo = scelte.back();
        for (size_t i = 0; i < scelte.size(); i++) { if (u < pesi[i]) { tipo = scelte[i]; break; } u -= pesi[i]; }
        Nemico n; n.tipo = tipo; n.comp = Comp(tipo);
        if (n.comp == 4) {
            // il talpone sbuca da un angolo in basso
            n.lato = caso.P(0.5f) ? 0 : 1;
            int r = righe - 1, c = n.lato == 0 ? 0 : r;
            n.s.r0 = n.s.r1 = r; n.s.c0 = n.s.c1 = c; n.s.t = 1; n.fuori = 0; n.attesa = 0.6f;
            Suona("pi_talpa", 0.7f);
        } else {
            int c = (righe > 1 && caso.P(0.5f)) ? 1 : 0, r = righe > 1 ? 1 : 0;
            if (r == 0) c = 0;
            n.s.r0 = n.s.r1 = r; n.s.c0 = n.s.c1 = c; n.s.t = 1;
            n.yEntra = 900; n.attesa = 0.35f;
            n.uovo = n.comp == 1;
            n.dir = c == 0 ? -1 : 1;
        }
        n.t = caso.F(0, 5);
        nemici.push_back(n);
    }
    // dove puo' andare un nemico
    void ScegliSalto(Nemico& n) {
        int r = n.s.r1, c = n.s.c1;
        int dest = -1;
        if (n.comp == 1 && !n.uovo) {
            // inseguitore: si avvicina a Gocciolo (o alla nuvola su cui e' scappato)
            Vector2 meta;
            if (n.esca >= 0) meta = PosNuvola(nuvole[n.esca]);
            else { int er, ec; Cella(eroe, er, ec); meta = Pos((float)er, (float)ec); }
            float best = 1e9f;
            for (int d = 0; d < 4; d++) {
                int nr = r + MR[d], nc = c + MC[d];
                bool versoEsca = n.esca >= 0 && nuvole[n.esca].r == nr && ((nuvole[n.esca].lato == 0 && nc == -1) || (nuvole[n.esca].lato == 1 && nc == nr + 1));
                if (!Valida(nr, nc) && !versoEsca) continue;
                Vector2 p = Pos((float)nr, (float)nc);
                float dd = Vector2Distance(p, meta) + caso.F(0, W * 0.15f);
                if (dd < best) { best = dd; dest = d; }
            }
        } else if (n.comp == 4) {
            // talpone: sale di lato verso l'altro bordo
            int opz[2][2] = { { 0, -1 }, { 0, -1 } };
            if (n.lato == 0) { opz[0][0] = r - 1; opz[0][1] = c; opz[1][0] = r; opz[1][1] = c + 1; }
            else { opz[0][0] = r - 1; opz[0][1] = c - 1; opz[1][0] = r; opz[1][1] = c - 1; }
            int k = caso.P(0.5f) ? 0 : 1;
            int nr = opz[k][0], nc = opz[k][1];
            if (!Valida(nr, nc)) { k = 1 - k; nr = opz[k][0]; nc = opz[k][1]; }
            if (!Valida(nr, nc)) { n.via = true; return; }   // e' arrivato in cima: se ne va
            n.s.r0 = r; n.s.c0 = c; n.s.r1 = nr; n.s.c1 = nc; n.s.t = 0; n.s.dur = 0.5f / VelNemico(n.tipo);
            n.dir = nc > c || (nc == c && nr < r) ? 1 : -1;
            Suona("pi_talpa", 0.4f);
            return;
        } else {
            dest = caso.P(0.5f) ? 1 : 2;
        }
        if (dest < 0) return;
        n.s.r0 = r; n.s.c0 = c; n.s.r1 = r + MR[dest]; n.s.c1 = c + MC[dest]; n.s.t = 0;
        n.s.dur = 0.34f / std::sqrt(VelNemico(n.tipo));
        n.dir = (dest == 0 || dest == 1) ? 1 : -1;
    }
    void AggiornaNemici(float dt) {
        bool gelo = tGelo > 0;
        for (auto& n : nemici) {
            n.t += dt;
            if (n.cade) {
                n.fvy += 2600 * dt; n.fp.y += n.fvy * dt; n.fp.x += n.fvx * dt;
                if (n.fp.y > 1500) n.via = true;
                continue;
            }
            if (gelo) continue;
            if (n.yEntra > 0) {
                n.yEntra -= 2200 * dt;
                if (n.yEntra <= 0) { n.yEntra = 0; Suona("pi_rimbalzo", 0.6f); }
                continue;
            }
            if (n.comp == 4) {
                // il talpone: esce, aspetta, rientra, scava fino al cubo dopo
                if (!n.s.Fermo()) {
                    n.fuori = std::max(0.0f, n.fuori - dt * 5);
                    n.s.t += dt / n.s.dur;
                    if (n.s.t >= 1) { n.s.t = 1; n.attesa = 0.55f / VelNemico(n.tipo); }
                    continue;
                }
                n.fuori = std::min(1.0f, n.fuori + dt * 4);
                n.attesa -= dt;
                if (n.attesa <= 0 && n.fuori >= 1) ScegliSalto(n);
                continue;
            }
            if (!n.s.Fermo()) {
                n.s.t += dt / n.s.dur;
                if (n.s.t >= 1) {
                    n.s.t = 1;
                    if (!Valida(n.s.r1, n.s.c1)) {
                        // fuori dalla piramide: cade
                        n.cade = true; n.fp = Terra(n.s); n.fvy = -200; n.fvx = (n.s.c1 - n.s.c0 - 0.5f * (n.s.r1 - n.s.r0)) * W * 1.2f; n.dietro = n.s.r1 < n.s.r0;
                        if (n.comp == 1 && !n.uovo) {
                            Suona("pi_spinello");
                            int pt = IntDi(NemJ(n.tipo), "punti", 500);
                            Punti(pt, { n.fp.x, n.fp.y - W }, Hex(0xffe066));
                            testi.push_back({ { n.fp.x, n.fp.y - W * 1.5f }, "SPINELLO GIU'!", 1.6f, Hex(0xff9aff) });
                        }
                        continue;
                    }
                    n.attesa = (0.55f + caso.F(0, 0.25f)) / VelNemico(n.tipo);
                    Suona("pi_rimbalzo", 0.35f);
                    if (n.comp == 2) {
                        int i = Idx(n.s.r1, n.s.c1);
                        if (cubo[i] != 0) { cubo[i] = 0; lampo[i] = 0.8f; Suona("pi_brina", 0.6f); part.Esplosione(Pos((float)n.s.r1, (float)n.s.c1), Hex(0xe0f6ff), 10, 200, 4, 0.5f); }
                    }
                }
                continue;
            }
            // fermo su un cubo
            if (n.uovo && n.s.r1 == righe - 1) {
                n.tSchiusa += dt;
                if (n.tSchiusa > 1.1f) { n.uovo = false; n.attesa = 0.4f; Suona("pi_schiusa"); part.Esplosione(Dove(n.s), Hex(0xb8783a), 16, 300, 5, 0.5f); }
                continue;
            }
            n.attesa -= dt;
            if (n.attesa <= 0) ScegliSalto(n);
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
    }
    // un nemico e' "a portata" di Gocciolo?
    bool Tocca(const Nemico& n) const {
        if (n.cade || n.yEntra > 0) return false;
        if (n.comp == 4 && n.fuori < 0.6f) return false;
        if (n.comp == 4 && !n.s.Fermo()) return false;
        Vector2 a = Terra(eroe), b = Terra(n.s);
        if (Vector2Distance(a, b) > W * 0.42f) return false;
        return std::fabs(Arco(eroe) - Arco(n.s)) < W * 0.4f;
    }

    // ---- comandi ----
    int DirezioneDaPad(const Pad& pad, float dt) {
        float ax = pad.x, ay = pad.y;
        if (pad.clicP) {
            Vector2 e = Dove(eroe);
            float dx = pad.mouse.x - e.x, dy = pad.mouse.y - (e.y + W * 0.2f);
            if (std::fabs(dx) + std::fabs(dy) > 20) return dx >= 0 ? (dy < 0 ? 0 : 1) : (dy < 0 ? 3 : 2);
        }
        bool hx = std::fabs(ax) > 0.4f, hy = std::fabs(ay) > 0.4f;
        if (hx && hy) { tTieni = 0; return ax > 0 ? (ay < 0 ? 0 : 1) : (ay < 0 ? 3 : 2); }
        if (hx || hy) {
            tTieni += dt;
            if (tTieni < 0.06f) return -1;
            if (hy) return ay < 0 ? 0 : 2;
            return ax > 0 ? 1 : 3;
        }
        tTieni = 0;
        return -1;
    }
    void SaltaEroe(int d) {
        int r = eroe.r1, c = eroe.c1;
        eroe.r0 = r; eroe.c0 = c; eroe.r1 = r + MR[d]; eroe.c1 = c + MC[d]; eroe.t = 0;
        eroe.dur = std::max(0.12f, NumDi(Gen(), "durataSalto", 0.30f));
        dirEroe = (d == 0 || d == 1) ? 1 : -1;
        retro = d == 0 || d == 3;
        Suona("pi_salto", 0.6f);
        if (getenv("PIRAMIDE_TRACCIA")) std::printf("salto %d: da %d,%d a %d,%d (t=%.2f)\n", d, eroe.r0, eroe.c0, eroe.r1, eroe.c1, tempo), std::fflush(stdout);
    }

    void Aggiorna(float dt, const Pad& pad) override {
        tempo += dt;
        part.Aggiorna(dt);
        for (auto& t : testi) { t.vita -= dt; t.p.y -= 60 * dt; }
        testi.erase(std::remove_if(testi.begin(), testi.end(), [](const Testo& t) { return t.vita <= 0; }), testi.end());
        tScritta -= dt; tScosse -= dt;
        for (auto& l : lampo) l = std::max(0.0f, l - dt * 2.5f);
        if (finito) return;
        tFase += dt;
        {
            Vector2 e = Terra(eroe);
            regista.Osserva(dt, e.x / 1920.0f, e.y / 1080.0f, false);
        }

        if (fase == DEMO) {   // la dimostrazione della regola dei colori
            int k = 0; int st[6]; Salto sd; std::string a, b;
            DemoStato(tFase, st, k, sd, a, b);
            if (k > demoUltimi) { demoUltimi = k; Suona(st[0] == 2 || st[2] == 2 ? "pi_colore" : "pi_mezzo", 0.5f); }
            bool salta = tFase > 0.4f && (pad.fuocoP || pad.clicP || pad.conferma || pad.bombaP || pad.suP || pad.giuP || pad.sxP || pad.dxP);
            if (tFase >= DurataDemo() || salta) { fase = ENTRA; tFase = 0; tScritta = 2.6f; }
            return;
        }
        if (fase == ENTRA) {   // Gocciolo cade dal cielo sul primo cubo
            if (tFase > 0.9f) { fase = GIOCA; Colora(0, 0); }
            return;
        }
        if (fase == FESTA) {
            if (tFase > 3.0f) {
                if (livello + 1 >= NLivelli()) {
                    finito = vinto = true; ScriviRecord();
                    scritta = TestoDi(Gen(), "fine", "IL REGNO ARCOBALENO HA DI NUOVO I SUOI COLORI!"); sottoScritta = "Punteggio " + std::to_string(punteggio); tScritta = 99;
                    return;
                }
                livello++;
                IniziaLivello();
            }
            return;
        }
        if (fase == COLPITO) { if (tFase > 1.6f) DopoMorte(false); return; }
        if (fase == CADE) {
            cadeVy += 2600 * dt; cadeP.y += cadeVy * dt; cadeP.x += cadeVx * dt;
            if (tFase > 1.4f) DopoMorte(true);
            AggiornaNemici(dt);
            return;
        }
        if (fase == NUVOLA) {
            // la nuvoletta porta Gocciolo in cima, poi lo lascia sul primo cubo
            AggiornaNemici(dt);
            if (tFase > 2.2f) {
                for (auto& n : nemici) if (!n.cade) { part.Esplosione(Dove(n.s), Hex(0xffffff), 10, 260, 4, 0.5f); n.via = true; }
                nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
                eroe = Salto{}; eroe.t = 1;
                fase = GIOCA; tInvuln = 0.8f; nuvolaAttiva = -1; tSpawn = std::max(tSpawn, 1.5f);
                Colora(0, 0);
            }
            return;
        }

        // ---- in gioco ----
        tLivello += dt;
        tInvuln -= dt;
        if (tGelo > 0) tGelo -= dt;
        tSpawn -= dt * (0.7f + 0.3f * regista.sfida);
        if (tSpawn <= 0) { Arriva(); tSpawn = std::max(0.5f, NumDi(Liv(), "ogni", 3.5f)) * caso.F(0.8f, 1.2f); }

        int d = DirezioneDaPad(pad, dt);
        if (d >= 0) { bufDir = d; tBuf = 0.16f; }
        else tBuf -= dt;
        if (!eroe.Fermo()) {
            eroe.t += dt / eroe.dur;
            if (eroe.t >= 1) {
                eroe.t = 1;
                if (Valida(eroe.r1, eroe.c1)) Colora(eroe.r1, eroe.c1);
                else {
                    int nv = NuvolaIn(eroe.r1, eroe.c1);
                    if (nv >= 0) {
                        nuvole[nv].usata = true; nuvolaAttiva = nv; fase = NUVOLA; tFase = 0;
                        Suona("pi_nuvola");
                        for (auto& n : nemici) if (n.comp == 1 && !n.uovo && !n.cade) n.esca = nv;
                        return;
                    }
                    cadeP = Terra(eroe); cadeVy = -150; cadeVx = (eroe.c1 - eroe.c0 - 0.5f * (eroe.r1 - eroe.r0)) * W * 1.2f;
                    cadeDietro = eroe.r1 < eroe.r0;
                    Morte(true);
                    return;
                }
                if (fase != GIOCA) return;
            }
        } else if (tBuf > 0 && bufDir >= 0) {
            SaltaEroe(bufDir); bufDir = -1; tBuf = 0;
        }

        AggiornaNemici(dt);
        // contatti
        for (auto& n : nemici) {
            if (!Tocca(n)) continue;
            bool gelato = tGelo > 0;
            if (n.comp == 2 || n.comp == 3) {
                n.via = true;
                Vector2 p = Dove(n.s);
                Punti(IntDi(NemJ(n.tipo), "punti", n.comp == 2 ? 300 : 100), { p.x, p.y - W * 0.6f }, Hex(0xffe066));
                Suona("pi_preso");
                part.Esplosione(p, n.comp == 2 ? Hex(0xe0f6ff) : Hex(0xffe04a), 24, 380, 5, 0.6f);
                if (n.comp == 3) {
                    tGelo = NumDi(Gen(), "durataLucciola", 5); Suona("pi_gelo");
                    testi.push_back({ { p.x, p.y - W }, "TUTTI FERMI!", 1.6f, Hex(0xffe04a) });
                }
                continue;
            }
            if (gelato || tInvuln > 0) continue;
            Morte(false);
            break;
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
    }

    // ======================= PILOTA AUTOMATICO =======================
    Pad Automatico() override {
        Pad p;
        if (fase != GIOCA || !eroe.Fermo()) return p;
        int r = eroe.r1, c = eroe.c1;
        // celle pericolose: dove sono e dove possono atterrare i nemici
        std::vector<float> rischio(cubo.size(), 0.0f);
        auto Rischia = [&](int rr, int cc, float v) { if (Valida(rr, cc)) rischio[Idx(rr, cc)] += v; };
        bool inseguitoreVicino = false;
        int er = r, ec = c;
        for (auto& n : nemici) {
            if (n.cade || (tGelo > 0.6f)) continue;
            if (n.comp == 2 || n.comp == 3) continue;   // si possono prendere
            int a = n.s.r1, b = n.s.c1;
            if (n.yEntra > 0) { Rischia(a, b, 3); continue; }
            Rischia(n.s.r0, n.s.c0, n.s.Fermo() ? 0 : 1); Rischia(a, b, 5);
            if (n.comp == 4) { Rischia(a - 1, b + (n.lato == 0 ? 0 : -1), 2); Rischia(a, b + (n.lato == 0 ? 1 : -1), 2); continue; }
            if (n.comp == 1 && !n.uovo) {
                for (int d = 0; d < 4; d++) Rischia(a + MR[d], b + MC[d], 3);
                if (std::abs(a - er) + std::abs(b - ec) <= 2) inseguitoreVicino = true;
            } else { Rischia(a + 1, b, 2.5f); Rischia(a + 1, b + 1, 2.5f); }
        }
        // celle da colorare (con la regola "avanti e indietro" non si ripassa sui cubi fatti)
        int reg = Regola();
        auto Valore = [&](int rr, int cc) -> float {
            int s = cubo[Idx(rr, cc)];
            if (s == 2) return reg >= 2 ? -3.0f : 0.0f;
            return 1.0f;
        };
        // distanza (con pesi) da ogni cella a un cubo da colorare: Dijkstra semplice sulla piramide
        int nc = (int)cubo.size();
        std::vector<float> dist(nc, 1e9f);
        std::vector<int> fila;
        for (int rr = 0; rr < righe; rr++) for (int cc = 0; cc <= rr; cc++) if (cubo[Idx(rr, cc)] != 2) { dist[Idx(rr, cc)] = 0; fila.push_back(Idx(rr, cc)); }
        for (int giro = 0; giro < righe * 3 && !fila.empty(); giro++) {
            std::vector<int> nuova;
            for (int rr = 0; rr < righe; rr++) for (int cc = 0; cc <= rr; cc++) {
                int i = Idx(rr, cc);
                for (int d = 0; d < 4; d++) {
                    int ar = rr + MR[d], ac = cc + MC[d];
                    if (!Valida(ar, ac)) continue;
                    float costo = 1 + (cubo[i] == 2 && reg >= 2 ? 2.5f : 0) + rischio[i] * 0.5f;
                    if (dist[Idx(ar, ac)] + costo < dist[i]) { dist[i] = dist[Idx(ar, ac)] + costo; nuova.push_back(i); }
                }
            }
            fila = nuova;
        }
        int scelta = -1; float best = -1e9f;
        for (int d = 0; d < 4; d++) {
            int nr = r + MR[d], ncl = c + MC[d];
            float v;
            if (!Valida(nr, ncl)) {
                if (NuvolaIn(nr, ncl) < 0) continue;
                v = inseguitoreVicino ? 50.0f : -40.0f;
                if (rischio[Idx(r, c)] > 4) v += 30;
            } else {
                int i = Idx(nr, ncl);
                v = -dist[i] * 2 + Valore(nr, ncl) * 3 - rischio[i] * 12;
                for (auto& n : nemici) if ((n.comp == 2 || n.comp == 3) && !n.cade && n.yEntra <= 0 && n.s.r1 == nr && n.s.c1 == ncl) v += 6;
                v += caso.F(0, 0.4f);
            }
            if (v > best) { best = v; scelta = d; }
        }
        if (scelta < 0) return p;
        // se sta fermo e' piu' sicuro, aspetta un attimo
        if (best < -30 && rischio[Idx(r, c)] < 1) return p;
        const float px[4] = { 1, 1, -1, -1 }, py[4] = { -1, 1, 1, -1 };
        p.x = px[scelta]; p.y = py[scelta];
        return p;
    }

    // ======================= DISEGNO =======================
    void DisegnaEroeIn(Vector2 piedi, int f, float scala, Color tinta = WHITE) {
        float h = W * 1.05f * scala;
        if (DisegnaGrafica(Gen(), { piedi.x, piedi.y - h / 2 }, h, f == EROE_SALTO || f == EROE_RETRO_SALTO ? "salto|fermo" : f == EROE_COLPITO ? "colpito|fermo" : "fermo",
                           tempo, dirEroe < 0, tinta)) return;
        Texture2D& t = gEroe[f];
        float s = h / 256.0f * 1.15f;
        Sprite(t, piedi.x, piedi.y - 118 * s, s, 0, tinta, dirEroe < 0);
    }
    void DisegnaNemico(const Nemico& n, Vector2 piedi) {
        float h = W * 0.8f;
        int f = n.uovo ? 2 : (n.s.Fermo() && n.attesa > 0 && n.t - (int)n.t < 0.12f ? 1 : 0);
        if (n.comp == 4) {
            // il talpone sbuca dal cubo: si vede solo la parte fuori
            float fu = n.fuori;
            if (fu <= 0.02f) {
                if (Vis() < 0.3f) part.Aggiungi({ { piedi.x + Vis(-20, 20), piedi.y }, { Vis(-60, 60), Vis(-160, -60) }, 0.5f, 0.5f, Vis(2, 5), Hex(0x8a6a4a), 0.97f, 300, false });
                return;
            }
            Texture2D& t = gNem[n.tipo][0];
            float s = h / 256.0f * 1.2f;
            Rectangle src = { 0, 0, (float)t.width * (n.dir < 0 ? -1.0f : 1.0f), (float)t.height * fu };
            Rectangle dst = { piedi.x, piedi.y - t.height * s * fu + 10 * s, t.width * s, t.height * s * fu };
            if (!DisegnaGrafica(NemJ(n.tipo), { piedi.x, piedi.y - h * fu / 2 }, h * fu, "fermo", n.t, n.dir < 0, tGelo > 0 ? Hex(0xa0d8ff) : WHITE))
                DrawTexturePro(t, src, dst, { t.width * s / 2, 0 }, 0, tGelo > 0 ? Hex(0xa0d8ff) : WHITE);
            return;
        }
        Color tinta = tGelo > 0 ? Hex(0xa0d8ff) : WHITE;
        if (n.uovo || !DisegnaGrafica(NemJ(n.tipo), { piedi.x, piedi.y - h / 2 }, h, n.s.Fermo() ? "fermo" : "salto|fermo", n.t, n.dir < 0, tinta)) {
            float s = h / 256.0f * 1.25f;
            float bob = n.comp == 3 ? std::sin(n.t * 8) * 6 : 0;
            Sprite(gNem[n.tipo][f], piedi.x, piedi.y - 118 * s + bob, s, 0, tinta, n.dir < 0);
        }
        if (tGelo > 0) { DrawCircleV({ piedi.x, piedi.y - h * 0.45f }, h * 0.55f, Hex(0xbfe8ff, 70)); DrawCircleLinesV({ piedi.x, piedi.y - h * 0.45f }, h * 0.55f, Hex(0xe8f8ff, 160)); }
    }
    void DisegnaNuvola(Vector2 p, float t, float scala = 1) {
        float w = W * 1.25f * scala;
        Sprite(gNuvola, p.x, p.y + std::sin(t * 2.2f) * 6, w / 320.0f, 0, WHITE);
    }
    // ======================= DIMOSTRAZIONE DELLA REGOLA =======================
    // Prima di ogni livello: una piccola piramide di 3 file in un riquadro; Gocciolo cade sul cubo in cima e salta
    // avanti e indietro fra il cubo in cima e quello sotto a destra, cosi' si vede come cambiano i colori con la regola.
    int demoUltimi = 0;
    float DurataDemo() const { return std::max(0.0f, std::min(12.0f, NumDi(Gen(), "dimostrazione", 5))); }
    static int ApplicaRegola(int reg, int s) {
        if (reg == 0) return 2;
        if (reg == 1) return std::min(2, s + 1);
        if (reg == 2) return s == 2 ? 0 : 2;
        return s == 2 ? 1 : s + 1;
    }
    // Stato della dimostrazione all'istante t: colori dei 6 cubi, atterraggi fatti, salto in corso, scritte.
    void DemoStato(float t, int st[6], int& fatti, Salto& s, std::string& riga, std::string& esito) const {
        static const int PR[5] = { 0, 1, 0, 1, 0 }, PC[5] = { 0, 1, 0, 1, 0 };
        float D = std::max(2.5f, DurataDemo());
        float h = (D - 1.4f) / 4, durS = std::min(0.4f, h * 0.6f);
        for (int i = 0; i < 6; i++) st[i] = 0;
        int reg = Regola();
        fatti = 0;
        s = Salto{}; s.t = 1;
        int prima = 0, dopo = 0;
        for (int k = 0; k < 5; k++) {
            float atterra = k == 0 ? 0.5f : 0.5f + k * h;
            if (t < atterra) {
                if (k > 0) { s.r0 = PR[k - 1]; s.c0 = PC[k - 1]; s.r1 = PR[k]; s.c1 = PC[k]; s.dur = durS; s.t = std::max(0.0f, 1 - (atterra - t) / durS); }
                break;
            }
            int i = PR[k] * (PR[k] + 1) / 2 + PC[k];
            prima = st[i]; st[i] = ApplicaRegola(reg, st[i]); dopo = st[i];
            fatti = k + 1;
            s.r0 = s.r1 = PR[k]; s.c0 = s.c1 = PC[k]; s.t = 1;
        }
        riga = fatti == 0 ? "Guarda come si colorano i cubi..." : (fatti == 1 ? std::string("Gocciolo arriva sul cubo") : "Salto numero " + std::to_string(fatti - 1));
        if (fatti == 0) esito = "";
        else if (dopo == prima) esito = dopo == 2 ? "resta del colore giusto" : "resta com'e'";
        else if (dopo == 2) esito = "colore giusto!";
        else if (dopo == 1 && prima == 0) esito = "colore di mezzo: serve un altro salto";
        else if (dopo < prima) esito = dopo == 0 ? "attento: torna al colore di partenza!" : "attento: torna al colore di mezzo!";
        else esito = "";
    }
    void DisegnaDemo() {
        int st[6], fatti; Salto s; std::string riga, esito;
        DemoStato(tFase, st, fatti, s, riga, esito);
        float a = std::min(1.0f, tFase * 4);
        DrawRectangle(0, 0, 1920, 1080, Hex(0x06061a, (unsigned char)(150 * a)));
        Rectangle f = { 460, 150, 1000, 820 };
        DrawRectangleRounded(f, 0.06f, 8, Hex(0x14143a, (unsigned char)(248 * a)));
        DrawRectangleRoundedLinesEx(f, 0.06f, 8, 4, ConAlfa(Hex(0xffe066), a));
        Scritta("LIVELLO " + std::to_string(livello + 1) + "  -  " + NomeLivello(livello), 960, 192, 40, ConAlfa(Hex(0xffe066), a), 0);
        Scritta(std::string("Regola: ") + NOMI_REGOLE[Regola()], 960, 240, 34, ConAlfa(WHITE, a), 0);
        // la piccola piramide (3 file) con la stessa geometria, ma piu' piccola e al centro del riquadro
        float Wv = W, Yv = Y0;
        W = 115; Y0 = 420;
        float sc = W / 256.0f;
        for (int r = 0; r < 3; r++)
            for (int c = 0; c <= r; c++) {
                Vector2 p = Pos((float)r, (float)c);
                Sprite(gCubi[st[r * (r + 1) / 2 + c]], p.x, p.y + W * 0.25f, sc, 0, ConAlfa(WHITE, a));
            }
        Vector2 piedi;
        int fot;
        if (fatti == 0) { piedi = Pos(0, 0); piedi.y -= (1 - std::min(1.0f, tFase / 0.5f)) * 500; fot = EROE_SALTO; }
        else { piedi = Dove(s); fot = s.Fermo() ? (s.r1 == 1 ? EROE_FERMO : EROE_RETRO) : (s.r1 < s.r0 ? EROE_RETRO_SALTO : EROE_SALTO); }
        int dirV = dirEroe; dirEroe = 1;
        if (fatti > 0 || tFase > 0.05f) DisegnaEroeIn(piedi, fot, 1, ConAlfa(WHITE, a));
        dirEroe = dirV;
        W = Wv; Y0 = Yv;
        // la sequenza dei colori, come in alto nell'HUD
        int reg = Regola();
        std::vector<int> seq = reg == 1 || reg == 3 ? std::vector<int>{ 0, 1, 2 } : std::vector<int>{ 0, 2 };
        float x0 = 960 - (seq.size() - 1) * 70.0f;
        for (size_t k = 0; k < seq.size(); k++) {
            Sprite(gCubi[seq[k]], x0 + k * 140.0f, 840, 0.4f, 0, ConAlfa(WHITE, a));
            if (k + 1 < seq.size()) Scritta(">", x0 + k * 140.0f + 70, 830, 40, ConAlfa(WHITE, a), 0);
        }
        Scritta(riga, 960, 705, 32, ConAlfa(Hex(0x9ad8ff), a), 0);
        if (!esito.empty()) Scritta(esito, 960, 752, 34, ConAlfa(esito.find("attento") == 0 ? Hex(0xffb03a) : Hex(0x7aff9a), a), 0);
        Scritta("Premi un tasto o fai clic per giocare subito", 960, 925, 26, ConAlfa(WHITE, 0.6f * a), 0);
    }

    void Disegna() override {
        PreparaLivello();
        Vector2 scossa = { 0, 0 };
        if (tScosse > 0) scossa = { Vis(-8, 8), Vis(-8, 8) };
        if (!DisegnaSfondo(Liv(), 0)) Sprite(gSfondo, 960, 540, 1.5f);
        rlPushMatrix();
        rlTranslatef(scossa.x, scossa.y, 0);
        // chi cade dietro la piramide
        for (auto& n : nemici) if (n.cade && n.dietro) DisegnaNemico(n, n.fp);
        if (fase == CADE && cadeDietro) DisegnaEroeIn(cadeP, EROE_COLPITO, 1);
        // la piramide (dall'alto in basso: le file davanti coprono quelle dietro)
        float s = W / 256.0f;
        bool festa = fase == FESTA;
        for (int r = 0; r < righe; r++)
            for (int c = 0; c <= r; c++) {
                Vector2 p = Pos((float)r, (float)c);
                int i = Idx(r, c);
                int stato = cubo[i];
                if (festa) stato = ((int)(tFase * 8) + r + c) % 2 ? 2 : 3;
                float sale = lampo[i] > 0 ? -std::sin(lampo[i] * PI_F) * W * 0.06f : 0;
                Sprite(gCubi[stato], p.x, p.y + W * 0.25f + sale, s, 0, WHITE);
                if (lampo[i] > 0) {
                    BeginBlendMode(BLEND_ADDITIVE);
                    Sprite(gCubi[3], p.x, p.y + W * 0.25f + sale, s, 0, ConAlfa(WHITE, lampo[i] * 0.5f));
                    EndBlendMode();
                }
            }
        // le nuvolette
        for (size_t k = 0; k < nuvole.size(); k++) {
            if (nuvole[k].usata && (int)k != nuvolaAttiva) continue;
            if ((int)k == nuvolaAttiva) continue;
            DisegnaNuvola(PosNuvola(nuvole[k]), tempo + k);
        }
        // nemici e Gocciolo, dal piu' lontano al piu' vicino
        struct Pezzo { float y; int chi; };
        std::vector<Pezzo> ordine;
        for (size_t k = 0; k < nemici.size(); k++) if (!nemici[k].cade) ordine.push_back({ Terra(nemici[k].s).y + 1, (int)k });
        if (fase != CADE && fase != DEMO) ordine.push_back({ Terra(eroe).y, -1 });
        std::sort(ordine.begin(), ordine.end(), [](const Pezzo& a, const Pezzo& b) { return a.y < b.y; });
        for (auto& o : ordine) {
            if (o.chi >= 0) {
                const Nemico& n = nemici[o.chi];
                Vector2 p = Dove(n.s);
                if (n.yEntra > 0) p.y -= n.yEntra;
                if (n.uovo && n.tSchiusa > 0) p.x += std::sin(n.tSchiusa * 50) * 4;
                // ombra sul cubo
                if (n.comp != 4) { Vector2 g = Terra(n.s); DrawEllipse((int)g.x, (int)g.y, W * 0.22f, W * 0.07f, Hex(0x000000, 60)); }
                DisegnaNemico(n, p);
                continue;
            }
            if (fase == ENTRA) {
                Vector2 p = Pos(0, 0); p.y -= (1 - std::min(1.0f, tFase / 0.9f)) * 900;
                DisegnaEroeIn(p, EROE_SALTO, 1);
                continue;
            }
            if (fase == NUVOLA && nuvolaAttiva >= 0) {
                Vector2 a = PosNuvola(nuvole[nuvolaAttiva]), b = Pos(0, 0); b.y -= W * 1.6f;
                float t = std::min(1.0f, tFase / 1.8f), e = t * t * (3 - 2 * t);
                Vector2 p = { a.x + (b.x - a.x) * e, a.y + (b.y - a.y) * e - std::sin(t * PI_F) * 120 };
                if (tFase > 1.8f) p = { b.x, b.y + (tFase - 1.8f) / 0.4f * W * 1.6f };
                if (tFase <= 1.8f) {
                    DisegnaNuvola({ p.x, p.y + W * 0.05f }, tempo, 1);
                    for (int q = 0; q < 2; q++) part.Aggiungi({ { p.x + Vis(-40, 40), p.y + W * 0.2f }, { Vis(-40, 40), Vis(20, 80) }, 0.6f, 0.6f, Vis(3, 7), Hex(0xffffff, 200), 0.96f, 0, true });
                }
                DisegnaEroeIn({ p.x, p.y - W * 0.1f }, tFase > 1.8f ? EROE_SALTO : EROE_FESTA, 1);
                continue;
            }
            Vector2 p = Dove(eroe);
            Vector2 g = Terra(eroe);
            DrawEllipse((int)g.x, (int)g.y, W * 0.26f, W * 0.08f, Hex(0x000000, 70));
            int f = fase == COLPITO ? EROE_COLPITO : fase == FESTA ? EROE_FESTA : eroe.Fermo() ? (retro ? EROE_RETRO : EROE_FERMO) : (retro ? EROE_RETRO_SALTO : EROE_SALTO);
            Color tinta = tInvuln > 0 && ((int)(tempo * 12) % 2) ? ConAlfa(WHITE, 0.5f) : WHITE;
            DisegnaEroeIn(p, f, 1, tinta);
        }
        for (auto& n : nemici) if (n.cade && !n.dietro) DisegnaNemico(n, n.fp);
        if (fase == CADE && !cadeDietro) DisegnaEroeIn(cadeP, EROE_COLPITO, 1);
        part.Disegna();
        rlPopMatrix();
        for (auto& t : testi) Scritta(t.t, t.p.x, t.p.y, 40, ConAlfa(t.c, std::min(1.0f, t.vita * 2)), 0);
        DisegnaHud();
        if (fase == DEMO) DisegnaDemo();
        if (tScritta > 0) {
            float a = std::min(1.0f, tScritta * 2);
            Scritta(scritta, 960, 470, 78, ConAlfa(Hex(0xffe066), a), 0);
            if (!sottoScritta.empty()) Scritta(sottoScritta, 960, 560, 36, ConAlfa(WHITE, a), 0);
        }
        if (fase == FESTA && bonusMostrato > 0 && tFase > 0.6f) Scritta("BONUS " + std::to_string(bonusMostrato), 960, 640, 48, Hex(0x7affe0), 0);
    }
    void DisegnaHud() {
        DrawRectangleGradientV(0, 0, 1920, (int)HUD, Hex(0x0a0a1e, 200), Hex(0x0a0a1e, 90));
        // (Scritta: y e' il centro della riga)
        std::string chi = altroPunteggio >= 0 ? (giocatore == 0 ? "GIOCATORE 1" : "GIOCATORE 2") : TestoDi(Gen(), "nome", "Gocciolo");
        Scritta(chi, 40, 26, 26, Hex(0x9ad8ff), -1);
        Scritta(std::to_string(punteggio), 40, 64, 44, WHITE, -1);
        if (altroPunteggio >= 0) Scritta("altro: " + std::to_string(altroPunteggio), 300, 66, 24, ConAlfa(WHITE, 0.6f), -1);
        Scritta("LIVELLO " + std::to_string(livello + 1) + " / " + std::to_string(NLivelli()), 960, 28, 30, Hex(0xffe066), 0);
        Scritta(NomeLivello(livello), 960, 66, 30, WHITE, 0);
        Scritta("RECORD " + std::to_string(std::max(record, punteggio)), 1880, 26, 26, Hex(0xffb0d0), 1);
        // vite
        for (int i = 0; i < std::min(vite - 1, 8); i++) Sprite(gEroe[EROE_FERMO], 1860 - i * 54.0f, 66, 0.2f);
        // il colore da raggiungere (con la regola)
        float x = 560, y = 40;
        Scritta("COLORA:", x - 150, 40, 26, ConAlfa(WHITE, 0.8f), -1);
        int reg = Regola();
        std::vector<int> seq = reg == 1 || reg == 3 ? std::vector<int>{ 0, 1, 2 } : std::vector<int>{ 0, 2 };
        for (size_t k = 0; k < seq.size(); k++) {
            Sprite(gCubi[seq[k]], x + k * 70.0f, y, 0.2f);
            if (k + 1 < seq.size()) Scritta(">", x + k * 70.0f + 35, y - 4, 26, WHITE, 0);
        }
        if (reg >= 2) Scritta(reg == 2 ? "ripassarci lo fa tornare indietro!" : "se ci ripassi torna al colore di mezzo!", x - 150, 82, 20, Hex(0xffb03a), -1);
        if (tGelo > 0) Scritta("TUTTI FERMI " + std::to_string((int)std::ceil(tGelo)), 1440, 40, 30, Hex(0xffe04a), 0);
    }

    // ======================= SALVATAGGI =======================
    std::string Stato() const override {
        json j;
        j["seme"] = std::to_string(seme);
        j["caso"] = std::to_string(caso.s);
        j["livello"] = livello; j["vite"] = vite; j["prossimaVita"] = prossimaVita;
        j["punteggio"] = punteggio; j["tempo"] = tempo; j["giocatore"] = giocatore;
        std::string q;
        for (int s : cubo) q += (char)('0' + s);
        j["cubi"] = q;
        std::string nv;
        for (auto& n : nuvole) nv += n.usata ? '1' : '0';
        j["nuvole"] = nv;
        j["eroe"] = { eroe.r1, eroe.c1 };
        j["regista"] = json::parse(regista.Json());
        return j.dump();
    }
    bool Ripristina(const std::string& t, std::string& errore) override {
        json j = json::parse(t, nullptr, false);
        if (!j.is_object() || !j.contains("livello")) { errore = "dati di Gocciolo non validi"; return false; }
        uint64_t s = 1, c = 1;
        try { s = std::stoull(j.value("seme", std::string("1"))); c = std::stoull(j.value("caso", std::string("1"))); }
        catch (...) { errore = "stato del caso non valido"; return false; }
        int p = puntiDiControllo;
        Nuova(s, j.value("giocatore", 0));
        livello = std::max(0, std::min(NLivelli() - 1, j.value("livello", 0)));
        if (livello > 0) IniziaLivello();
        tScritta = 0;
        punteggio = j.value("punteggio", 0); tempo = j.value("tempo", 0.0f);
        vite = std::max(1, j.value("vite", 3)); prossimaVita = j.value("prossimaVita", 8000);
        std::string q = j.value("cubi", std::string()), nv = j.value("nuvole", std::string());
        for (size_t i = 0; i < cubo.size() && i < q.size(); i++) cubo[i] = std::max(0, std::min(2, q[i] - '0'));
        for (size_t i = 0; i < nuvole.size() && i < nv.size(); i++) nuvole[i].usata = nv[i] == '1';
        if (j.contains("eroe") && j["eroe"].is_array() && j["eroe"].size() == 2) {
            int r = j["eroe"][0].get<int>(), cc = j["eroe"][1].get<int>();
            if (Valida(r, cc)) { eroe.r0 = eroe.r1 = r; eroe.c0 = eroe.c1 = cc; eroe.t = 1; }
        }
        if (j.contains("regista")) regista.DaJson(j["regista"].dump());
        caso.s = c;
        puntiDiControllo = p;
        return true;
    }
};

}  // namespace

std::unique_ptr<GiocoArcade> CreaPiramide() { return std::unique_ptr<GiocoArcade>(new Piramide()); }

}  // namespace arcade
