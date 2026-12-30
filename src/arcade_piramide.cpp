// BARRITO E LA PIRAMIDE DEGLI ELEMENTI - salti su una piramide di pietra che cambia colore.
// Gioco originale di Mario Petramale - Elvantis.
//
// Barrito (due zampe, una testa, due occhi grandi e il naso a tromba) riaccende gli smalti delle piramidi: salta in
// diagonale da un gradino all'altro e ogni gradino su cui atterra cambia colore. Quando tutta la piramide ha il colore
// giusto il livello e' finito. Dall'alto saltano le Raganelle, il Mollosso (un mastino di ferro su una molla) cade
// schiacciato, in fondo scatta e insegue Barrito; lo Spettro scolora i gradini, lo Scarabeo d'oro (se lo prendi) ferma
// tutti e il Ragno si arrampica di lato. Ai bordi aspettano le nuvolette, che riportano in cima.
// Nei livelli avanzati si scatenano gli elementi, su un gradino a caso e per tutti, nemici compresi: il fuoco brucia, il
// ghiaccio blocca, il fulmine blocca per 5 secondi, il terremoto fa tremare un gradino e chi c'e' sopra salta su uno vicino.
//
// Tutto e' modificabile nello Studio (sezione Gioco arcade): livelli (file di gradini, regola dei colori, colori, paesaggio
// in 3D, nuvole, nemici, quanti fuochi, gelate, fulmini e scosse al minuto, musica, effetti, sfondo), i cinque nemici
// (creatura, colori, comportamento, velocita', punti), Barrito e le regole, gli effetti sonori. Ogni partita e' diversa e il
// "regista" regola la sfida su come gioca la persona.
#include "arcade.h"
#include "ambiente.h"
#include "bestiario.h"
#include "flusso.h"
#include "json.hpp"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>

using nlohmann::json;

namespace arcade {
namespace {
using namespace arte;

constexpr float TAU = 6.2831853f;
constexpr float PI_F = 3.14159265f;
constexpr float HUD = 96;

const char* NOMI_MONDI[6] = { "Giardino Sospeso", "Spiaggia delle Palme", "Valle di Ghiaccio", "Fonderia di Fuoco", "Isole della Tempesta", "Castello che Trema" };
const char* MUSICHE[6] = { "Barrito - Giardino", "Barrito - Spiaggia", "Barrito - Ghiaccio", "Barrito - Fonderia", "Barrito - Tempesta", "Barrito - Castello" };
const char* NOMI_NEMICI[5] = { "Raganella", "Mollosso", "Spettro", "Scarabeo d'oro", "Ragno" };
const char* NOMI_REGOLE[4] = { "Un salto basta", "Due salti (colore di mezzo)", "Avanti e indietro", "Il colore torna indietro" };
const char* NOMI_COMP[5] = { "Salta in giu'", "Inseguitore (cade schiacciato, poi scatta)", "Scolora i gradini (si puo' prendere)", "Ferma tutti (si puo' prendere)", "Si arrampica di lato" };
const char* NOMI_FORME[13] = { "Raganella", "Mollosso a molla", "Spettro", "Scarabeo", "Ragno", "Rospo", "Topo", "Corvo", "Riccio", "Goblin", "Gatto", "Serpente", "Pipistrello" };

// mosse: 0 su a destra, 1 giu' a destra, 2 giu' a sinistra, 3 su a sinistra
const int MR[4] = { -1, 1, 1, -1 };
const int MC[4] = { 0, 1, 0, -1 };

uint64_t Mescola(uint64_t a, uint64_t b) { uint64_t h = a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull + (a << 6) + (a >> 2)); h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29; return h ? h : 1; }

// Chi salta da un gradino all'altro (Barrito e i nemici).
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
    int esca = -1;             // inseguitore: insegue la nuvola usata (indice), -1 = Barrito
    int id = 0, salti = 0;     // salti: quanti ne ha fatti (chi scolora e lo scarabeo dopo un po' se ne vanno)
    int blocco = 0; float tBlocco = 0;      // 1 ghiaccio, 2 fulmine
    float brucia = 0, tRuggito = 0;
};
struct Nuvoletta { int r = 0, lato = 0; bool usata = false; };
struct Testo { Vector2 p; std::string t; float vita; Color c; };

class Piramide : public GiocoArcade {
public:
    const char* Nome() const override { return "piramide"; }
    std::string Titolo() const override { return "Barrito e la Piramide degli Elementi"; }
    const char* ChiaveEffetti() const override { return "livelli"; }
    int IndiceEffetti() const override { return livello; }
    std::string Tappa() const override { return "Livello " + std::to_string(livello + 1) + " - " + NomeLivello(livello); }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce: Su = in alto a destra, Destra = in basso a destra, Giu' = in basso a sinistra, Sinistra = in alto a sinistra",
                 "Due frecce insieme, la levetta in diagonale o un clic verso il cubo: salto in quella diagonale",
                 "Colora tutti i gradini. Le nuvolette ai bordi ti riportano in cima (e il Mollosso cade giu')",
                 "Prendi lo Scarabeo d'oro per fermare tutti; prendi lo Spettro prima che scolori i gradini",
                 "Il fuoco brucia, il ghiaccio blocca, il fulmine blocca 5 secondi, il gradino che trema ti fa saltare: vale anche per i nemici!" };
    }
    Brano MusicaMenu() const override { return BranoDi(TestoDi(Gen(), "musicaMenu", "Barrito - Tema")); }

    // --- dati del progetto ---
    const json& Gen() const { return cfg["generale"]; }
    int NLivelli() const { return cfg.contains("livelli") && cfg["livelli"].is_array() && !cfg["livelli"].empty() ? (int)cfg["livelli"].size() : 1; }
    const json& LivJ(int k) const { static const json vuoto = json::object(); return cfg.contains("livelli") && cfg["livelli"].is_array() && k >= 0 && k < (int)cfg["livelli"].size() ? cfg["livelli"][k] : vuoto; }
    const json& NemJ(int k) const { static const json vuoto = json::object(); return cfg.contains("nemici") && cfg["nemici"].is_array() && k >= 0 && k < (int)cfg["nemici"].size() ? cfg["nemici"][k] : vuoto; }
    const json& Liv() const { return LivJ(livello); }
    std::string NomeLivello(int k) const { return TestoDi(LivJ(k), "nome", std::string(NOMI_MONDI[(std::max(0, k) / 4) % 6]) + " " + std::to_string(k % 4 + 1)); }
    int Comp(int tipo) const { return std::max(0, std::min(4, IntDi(NemJ(tipo), "comportamento", tipo))); }
    int Forma(int tipo) const { return std::max(0, std::min(12, IntDi(NemJ(tipo), "forma", tipo))); }
    int Regola() const { return std::max(0, std::min(3, IntDi(Liv(), "regola", 0))); }
    int Tema() const { return std::max(0, std::min((int)amb::LUOGHI - 1, IntDi(Liv(), "tema", (int)amb::GIARDINO))); }

    json Predefiniti() const override {
        json j;
        j["generale"] = { { "nome", "Barrito" }, { "coloreCorpo", "#587a8c" }, { "coloreTromba", "#9e544a" }, { "coloreZampe", "#9e7c4e" },
                          { "coloreNuvole", "#ffffff" }, { "durataSalto", 0.30 }, { "vite", 4 }, { "vitaExtra", 8000 }, { "vitaOgni", 14000 },
                          { "puntiCubo", 25 }, { "puntiNuvola", 100 }, { "durataLucciola", 5 }, { "secondiGhiaccio", 2.5 }, { "secondiFulmine", 5 }, { "puntiBruciato", 150 }, { "dimostrazione", 5 },
                          { "musicaMenu", "Barrito - Tema" }, { "musicaFesta", "Barrito - Festa" },
                          { "missione", "Riaccendi tutti i gradini della piramide!" }, { "fine", "LE PIRAMIDI SPLENDONO DI NUOVO!" } };
        // colori degli smalti per mondo: inizio, mezzo, fine; pietra dei lati; paesaggio; regola
        const char* smalti[6][4][3] = {
            { { "#2f5fae", "#e0b83a", "#e2486e" }, { "#2a7a84", "#e0b83a", "#7cc23c" }, { "#5a4ab0", "#f0a63a", "#e8568e" }, { "#2f5fae", "#e0b83a", "#f2ecd8" } },
            { { "#1f7f9a", "#f0d070", "#f2683a" }, { "#a8503a", "#f0c050", "#38b8a8" }, { "#3a62b0", "#ffd880", "#e84a5a" }, { "#7a4a8a", "#f0c050", "#4ac0d8" } },
            { { "#24468e", "#7ab8e0", "#f0f6fa" }, { "#33347e", "#7aa8e0", "#d08af0" }, { "#1f5a7e", "#a0d8f0", "#f8e08a" }, { "#46348e", "#a0c0f0", "#8af0d0" } },
            { { "#3e2c3a", "#d8622a", "#f8c83a" }, { "#4a2630", "#c84a22", "#fff0a0" }, { "#2c2a44", "#e07a30", "#ff4a3a" }, { "#4a3030", "#d8622a", "#7ae0f0" } },
            { { "#3a4a80", "#9a8ad8", "#f8e060" }, { "#4a3a78", "#7aa0e8", "#ff8ac0" }, { "#2c5878", "#a8b8f0", "#ffd84a" }, { "#54407e", "#8ac0f0", "#f0fff8" } },
            { { "#4a3a34", "#b08a50", "#d83a3a" }, { "#34424a", "#a0a070", "#e8b83a" }, { "#443650", "#b07ab0", "#4ae0a8" }, { "#30303c", "#c8a050", "#f4e6ff" } } };
        const char* pietra[6] = { "#8e846c", "#b08a5c", "#8aa6c4", "#6a5a54", "#b8b0a4", "#7c7670" };
        const int luogo[6] = { amb::GIARDINO, amb::SPIAGGIA, amb::GHIACCIO, amb::FONDERIA, amb::ISOLE, amb::CASTELLO }, regola[6] = { 0, 1, 0, 1, 2, 3 };
        for (int w = 0; w < 6; w++)
            for (int k = 0; k < 4; k++) {
                int n = w * 4 + k;
                // gli elementi arrivano nei livelli avanzati, uno per mondo, e alla fine tutti insieme (volte al minuto)
                int ghi = w == 2 ? 8 + 2 * k : w == 3 && k >= 2 ? 5 : w == 5 ? 4 + k : 0, fuo = w == 3 ? 8 + 2 * k : w == 4 && k >= 2 ? 6 : w == 5 ? 5 + k : 0;
                int ful = w == 4 ? 8 + 2 * k : w == 5 ? 5 + k : 0, ter = w == 5 ? 12 + 2 * k : 0;
                json l = { { "nome", std::string(NOMI_MONDI[w]) + " " + std::to_string(k + 1) }, { "tema", luogo[w] }, { "righe", k < 2 ? 6 : 7 }, { "regola", (w == 2 || w == 4) && k == 3 ? 1 : regola[w] },
                           { "coloreInizio", smalti[w][k][0] }, { "coloreMezzo", smalti[w][k][1] }, { "coloreFine", smalti[w][k][2] }, { "latoSinistro", pietra[w] },
                           { "nuvole", 2 + (k % 2) }, { "quanti1", std::min(4, 1 + (w + k) / 3) }, { "quanti2", (n == 0) ? 0 : 1 },
                           { "quanti3", (w >= 1 && (w > 1 || k >= 1)) ? 1 : 0 }, { "quanti4", 1 }, { "quanti5", w >= 2 ? (w >= 4 && k >= 2 ? 2 : 1) : 0 },
                           { "fuoco", fuo }, { "ghiaccio", ghi }, { "fulmine", ful }, { "terremoto", ter },
                           { "ogni", std::max(1.6, 4.2 - 0.28 * w - 0.15 * k) }, { "velocita", 0.85 + 0.06 * w + 0.03 * k }, { "bonus", 1000 + 250 * n },
                           { "musica", MUSICHE[w] } };
                j["livelli"].push_back(l);
            }
        const char* nc[5][2] = { { "#c8381e", "#2a4ab0" }, { "#545862", "#b2843e" }, { "#8ac4ec", "#4a9aff" }, { "#d8a020", "#7a5a20" }, { "#3a2a24", "#ce3c22" } };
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
        return { { "pi_salto", "Salto di Barrito" }, { "pi_colore", "Gradino colorato" }, { "pi_mezzo", "Colore di mezzo" }, { "pi_spento", "Gradino che torna indietro" },
                 { "pi_rimbalzo", "Salto dei nemici" }, { "pi_schiusa", "Il Mollosso scatta" }, { "pi_colpito", "Barrito colpito" }, { "pi_cade", "Caduta dalla piramide" },
                 { "pi_nuvola", "Nuvoletta" }, { "pi_preso", "Nemico preso" }, { "pi_gelo", "Ghiaccio e tutti fermi" }, { "pi_brina", "Brina" },
                 { "pi_talpa", "Il ragno si arrampica" }, { "pi_spinello", "Il Mollosso cade giu'" }, { "pi_miccia", "Gradino che si arroventa" }, { "pi_fuoco", "Fuoco" },
                 { "pi_nubi", "Arriva il fulmine" }, { "pi_tuono", "Fulmine e tuono" }, { "pi_trema", "Gradino che trema" }, { "pi_crollo", "Scossa del terremoto" },
                 { "pi_festa", "Piramide completata" }, { "pi_vita", "Vita in piu'" } };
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
        for (int t = 0; t < amb::LUOGHI; t++) temi.push_back(amb::NomeLuogo(t));
        for (auto t : NOMI_REGOLE) regole.push_back(t);
        for (auto t : NOMI_COMP) comp.push_back(t);
        for (auto t : NOMI_FORME) forme.push_back(t);
        Cat("livelli", "Livelli", true, "Ogni livello e' una piramide: quante file di cubi, la regola dei colori (un salto, due salti, avanti e indietro, "
            "il colore torna indietro), i colori, il paesaggio, quante nuvolette, quanti nemici di ogni tipo e quante volte al minuto arrivano fuoco, ghiaccio, fulmine e terremoto. "
            "Il gioco finisce dopo l'ultimo livello.",
            { T("nome", "Nome"), Sf, S("tema", "Paesaggio in 3D", temi), N("righe", "File di cubi", 3, 9, 1), S("regola", "Regola dei colori", regole),
              C("coloreInizio", "Colore di partenza"), C("coloreMezzo", "Colore di mezzo"), C("coloreFine", "Colore da raggiungere"),
              C("latoSinistro", "Colore della pietra"),
              N("fuoco", "Fuoco: volte al minuto", 0, 40, 1), N("ghiaccio", "Ghiaccio: volte al minuto", 0, 40, 1), N("fulmine", "Fulmine: volte al minuto", 0, 40, 1), N("terremoto", "Terremoto: volte al minuto", 0, 40, 1),
              N("nuvole", "Nuvolette ai bordi", 0, 8, 1), N("quanti1", "Nemico 1 in campo (Raganella)", 0, 6, 1), N("quanti2", "Nemico 2 in campo (Mollosso)", 0, 3, 1),
              N("quanti3", "Nemico 3 in campo (Spettro)", 0, 4, 1), N("quanti4", "Nemico 4 in campo (Scarabeo)", 0, 3, 1), N("quanti5", "Nemico 5 in campo (Ragno)", 0, 4, 1),
              N("ogni", "Secondi fra un arrivo e l'altro", 0.5, 12, 0.1, "%.1f"), N("velocita", "Velocita' dei nemici", 0.4, 2.5, 0.05, "%.2f"),
              N("bonus", "Bonus a fine livello", 0, 20000, 50), B("musica", "Musica"), S("effetti", "Effetti speciali", VociEffettiArcade()) }, 1, 30, "Livello");
        Cat("nemici", "Nemici", true, "I cinque nemici: nome, creatura, colori, comportamento (salta in giu', inseguitore che scatta dal fondo, "
            "scolora i cubi, ferma tutti, si arrampica di lato), velocita' e punti se Barrito li prende o li fa cadere.",
            { T("nome", "Nome"), G, S("forma", "Creatura", forme), C("colore", "Colore"), C("colore2", "Secondo colore"), S("comportamento", "Comportamento", comp),
              N("velocita", "Velocita' (%)", 20, 300, 5), N("punti", "Punti", 0, 5000, 50) }, 5, 5, "Nemico");
        Cat("generale", "Barrito e regole", false, "L'eroe (nome, colori, velocita' del salto), le vite, i punti, quanto bloccano ghiaccio e fulmine, "
            "le scritte e la musica del menu.",
            { G, T("nome", "Nome dell'eroe"), C("coloreCorpo", "Colore del corpo"), C("coloreTromba", "Colore della tromba"), C("coloreZampe", "Colore delle zampe"),
              C("coloreNuvole", "Colore delle nuvolette"), N("durataSalto", "Durata del salto (s)", 0.15, 0.8, 0.01, "%.2f"), N("vite", "Vite all'inizio", 1, 9, 1),
              N("vitaExtra", "Prima vita extra a", 0, 200000, 500), N("vitaOgni", "Poi una vita ogni", 1000, 500000, 500),
              N("puntiCubo", "Punti per cubo colorato", 0, 1000, 5), N("puntiNuvola", "Bonus per nuvoletta non usata", 0, 5000, 10),
              N("durataLucciola", "Secondi di nemici fermi (Scarabeo)", 1, 20, 0.5, "%.1f"),
              N("secondiGhiaccio", "Secondi bloccati dal ghiaccio", 0.5, 15, 0.5, "%.1f"), N("secondiFulmine", "Secondi bloccati dal fulmine", 0.5, 15, 0.5, "%.1f"), N("puntiBruciato", "Punti per nemico bruciato", 0, 5000, 10),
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
    std::vector<Nemico> nemici; int prossimoId = 0;
    std::vector<float> molla, mollaV;      // ogni gradino e' su una molla: sprofonda un poco quando ci si atterra
    int blocco = 0, causa = 0; float tQuieto = 0, tBlocco = 0, lampoCielo = 0;
    // Barrito
    Salto eroe;
    enum Fase { GIOCA, CADE, NUVOLA, COLPITO, FESTA, ENTRA, DEMO };
    Fase fase = ENTRA;
    float tFase = 0, tSpawn = 2, tGelo = 0, tLivello = 0, tTieni = 0, tBuf = 0, tInvuln = 0;
    int bufDir = -1, nuvolaAttiva = -1;
    Vector2 cadeP{ 0, 0 }; float cadeVy = 0, cadeVx = 0; bool cadeDietro = false;
    int bonusMostrato = 0;
    // grafica
    std::vector<Testo> testi;
    std::string scritta, sottoScritta; float tScritta = 0, tScosse = 0;
    // geometria della piramide
    float W = 150, Y0 = 200;

    void Prepara() override { PreparaGrafica(); PreparaSuoni(); }

    // ======================= GEOMETRIA =======================
    void Geometria() {
        W = std::min({ 176.0f, 1500.0f / righe, 800.0f / (0.75f * (righe - 1) + 1) });
        float tot = (righe - 1) * 0.75f * W + W;
        Y0 = 1062 - tot + W * 0.25f;      // in basso, cosi' sulla cima resta posto per chi ci sta sopra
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

    // ======================= CREATURE =======================
    // Ogni personaggio e' un corpo vivo in 3D (bestiario.h): gli si dice dove sta, se e' in aria e che cosa fa.
    struct Figura { std::unique_ptr<bestie::Vivo> v; std::string firma; float angolo = 40; bool usata = false; Vector2 prima{ 0, 0 }; bool nuova = true; };
    std::map<int, Figura> figure;
    scu::Palco palco; amb::Fondale fondale; amb::Cubo cubi[4]; Texture2D tVita{}; std::string firmaVita, firmaCubi;
    float tVisto = 0;
    struct Messa { int k = -1; Vector2 p{ 0, 0 }; float unita = 100; Vector2 centro{ 0, 0 }; float alfa = 1; };
    static float Misura(int forma) { static const float M[13] = { 1.02f, 1.30f, 0.86f, 0.92f, 0.78f, 0.90f, 0.86f, 0.92f, 0.86f, 0.80f, 0.78f, 0.84f, 0.80f }; return M[std::max(0, std::min(12, forma))]; }
    static std::unique_ptr<bestie::Vivo> Crea(int forma, Color a, Color b, float u) {
        using namespace bestie;
        switch (forma) {
        case 0: return CreaRaganella(a, b, Tinta(b, WHITE, 0.25f), u);
        case 1: return CreaMollosso(a, b, u);
        case 2: return CreaSpettro(a, u);
        case 3: return CreaScarabeo(a, u);
        case 4: return CreaRagno(a, b, u);
        case 5: return CreaRospo(a, b, u);
        case 6: return CreaAnimale(TOPO, a, b, u);
        case 7: return CreaUccello(a, Tinta(a, BLACK, 0.3f), b, u);
        case 8: return CreaRiccio(a, u);
        case 9: return CreaGoblin(a, b, u);
        case 10: return CreaAnimale(GATTO, a, b, u);
        case 11: return CreaSerpente(a, Tinta(a, { 240, 226, 180, 255 }, 0.7f), b, u);
        default: return CreaPipistrello(a, b, u);
        }
    }
    static Color Tinta(Color a, Color b, float k) { return Color{ (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k), (unsigned char)(a.b + (b.b - a.b) * k), 255 }; }
    // id 0 = Barrito, 1.. = nemici. 'giro' = dove guarda sulla piramide (gradi: 40 = giu' a destra, -40 = su a destra, 140, 220).
    Messa Metti(int id, const std::string& firma, const std::function<std::unique_ptr<bestie::Vivo>(float)>& crea, Vector2 piedi, float unita, bool aTerra, float giro, bestie::Azione az, float tAz, float dt, Vector2 guarda, Color tinta = WHITE, float mischia = 0, float ira = 0) {
        Figura& f = figure[id]; if (f.firma != firma) { f.v = crea(100); f.firma = firma; f.nuova = true; }
        f.usata = true; f.v->scala = unita;
        bestie::Moto m; m.pos = piedi; m.aTerra = aTerra; m.azione = az; m.tAzione = tAz; m.ira = ira; m.haBersaglio = true; m.bersaglio = guarda; float ga = std::cos(giro * DEG2RAD); m.verso = ga >= 0 ? 1 : -1;
        if (f.nuova || Vector2Distance(f.prima, piedi) > W * 2.2f) { f.prima = piedi; if (f.nuova) f.angolo = giro; f.nuova = false; }
        if (dt > 0) { m.vel = { (piedi.x - f.prima.x) / dt, (piedi.y - f.prima.y) / dt }; f.prima = piedi; int n = std::max(1, std::min(6, (int)(dt * 120))); for (int i = 0; i < n; i++) f.v->Aggiorna(dt / n, m); }
        float d = std::fmod(giro - f.angolo + 540.0f, 360.0f) - 180; f.angolo += d * std::min(1.0f, dt * 13);
        scu::Attore a = f.v->Attore(); a.giro = f.angolo; a.inclina = 20; if (mischia > 0) { a.tinta = tinta; a.mischia = mischia; }
        Messa e; e.k = palco.Aggiungi(a); e.p = piedi; e.unita = a.unita; e.centro = a.centro; return e;
    }
    void Posa(const Messa& e) { if (e.k >= 0) palco.Posa_(e.k, { e.p.x + e.centro.x * e.unita * 0.0f, e.p.y - e.centro.y * e.unita }, e.alfa); }
    std::unique_ptr<bestie::Vivo> CreaEroe(float u) const { return bestie::CreaBarrito(ColoreDi(Gen(), "coloreCorpo", Hex(0x587a8c)), ColoreDi(Gen(), "coloreTromba", Hex(0x9e544a)), ColoreDi(Gen(), "coloreZampe", Hex(0x9e7c4e)), u); }
    std::string FirmaEroe() const { return "e" + Esa(ColoreDi(Gen(), "coloreCorpo", Hex(0x587a8c))) + Esa(ColoreDi(Gen(), "coloreTromba", Hex(0x9e544a))) + Esa(ColoreDi(Gen(), "coloreZampe", Hex(0x9e7c4e))); }
    void PreparaGrafica() {
        std::string f = FirmaEroe(); if (f == firmaVita || !IsWindowReady()) return; firmaVita = f; if (tVita.id) UnloadTexture(tVita);
        auto v = CreaEroe(200); bestie::Moto m; m.pos = { 200, 200 }; for (int i = 0; i < 60; i++) v->Aggiorna(1 / 60.0f, m);
        scu::Palco pa; pa.Inizia(); auto a = v->Attore(); a.giro = 35; pa.Aggiungi(a); pa.Recita(0); Image im = pa.Foto(0); tVita = LoadTextureFromImage(im); SetTextureFilter(tVita, TEXTURE_FILTER_BILINEAR); UnloadImage(im);
    }
    static int RobaDi(int l) { static const int R[amb::LUOGHI] = { amb::R_MUSCHIO, amb::R_TRONCO, amb::R_ROCCIA, amb::R_CORALLO, amb::R_MATTONI, amb::R_METALLO, amb::R_MARMO, amb::R_MUSCHIO, amb::R_GHIACCIO, amb::R_CASTELLO, amb::R_MATTONI, amb::R_CASTELLO, amb::R_TERRA, amb::R_METALLO, amb::R_TRONCO, amb::R_TERRA, amb::R_TRONCO, amb::R_GHIACCIO }; return R[std::max(0, std::min((int)amb::LUOGHI - 1, l))]; }
    void PreparaLivello() {
        const json& l = Liv(); int lu = Tema(); fondale.Prepara(lu, 2.3f + livello * 1.7f); fondale.Affina(); palco.luci = amb::LuciDi(lu);
        std::string f = std::to_string(lu); for (const char* k : { "latoSinistro", "coloreInizio", "coloreMezzo", "coloreFine" }) f += Esa(ColoreDi(l, k, Hex(0x808080)));
        if (f == firmaCubi) return;
        firmaCubi = f;
        Color lati = ColoreDi(l, "latoSinistro", Hex(0x9a7650)); int R = RobaDi(lu);
        cubi[0].Prepara(R, ColoreDi(l, "coloreInizio", Hex(0x3a7ad8)), lati, 0.8f, 0); cubi[1].Prepara(R, ColoreDi(l, "coloreMezzo", Hex(0xf0d84a)), lati, 0.5f, 0.15f);
        cubi[2].Prepara(R, ColoreDi(l, "coloreFine", Hex(0xff6aa0)), lati, 0.15f, 0.35f); cubi[3].Prepara(R, WHITE, lati, 0.05f, 1);
    }

    // ======================= SBUFFI: polvere, fumo, schegge, scintille =======================
    struct Sbuffo { int tipo; Vector2 p, v; float r, cresce, t, vita, g; Color c; bool luce; float gradi, gira; };
    std::vector<Sbuffo> sbuffi;
    void Soffia(int tipo, Vector2 p, int n, float vel, float r, float vita, Color c, float g = 0, bool luce = false, float su = 0, float cresce = 1) {
        for (int i = 0; i < n && sbuffi.size() < 900; i++) { float a = Vis(0, TAU), v = vel * Vis(0.3f, 1); sbuffi.push_back({ tipo, { p.x + Vis(-6, 6), p.y + Vis(-4, 4) }, { std::cos(a) * v, std::sin(a) * v * 0.6f - su * Vis(0.5f, 1) }, r * Vis(0.6f, 1.3f), cresce, 0, vita * Vis(0.6f, 1.2f), g, c, luce, Vis(0, 360), Vis(-300, 300) }); }
    }
    void AggiornaSbuffi(float dt) {
        for (auto& s : sbuffi) { s.t += dt; s.v.y += s.g * dt; if (s.g == 0) { s.v.x *= 1 - 2.2f * dt; s.v.y *= 1 - 2.2f * dt; } s.p.x += s.v.x * dt; s.p.y += s.v.y * dt; s.gradi += s.gira * dt; }
        sbuffi.erase(std::remove_if(sbuffi.begin(), sbuffi.end(), [](const Sbuffo& s) { return s.t >= s.vita; }), sbuffi.end());
    }
    void DisegnaSbuffi() const {
        for (int giro = 0; giro < 2; giro++) {
            if (giro) BeginBlendMode(BLEND_ADDITIVE);
            for (auto& s : sbuffi) if (s.luce == (giro == 1)) { float k = s.t / s.vita; amb::Macchia(s.tipo, s.p, s.r * (1 + s.cresce * k), ConAlfa(s.c, (s.c.a / 255.0f) * (1 - k) * std::min(1.0f, s.t * 14 + 0.3f)), s.gradi, s.tipo == 5 ? 2.2f : 1); }
            if (giro) EndBlendMode();
        }
    }

    // ======================= GLI ELEMENTI: fuoco, ghiaccio, fulmine, terremoto =======================
    // Colpiscono un gradino a caso della piramide e valgono per tutti: Barrito e nemici.
    //  fuoco: il gradino si arroventa, poi brucia; chi ci sta sopra (o ci salta) viene bruciato
    //  ghiaccio: il gradino gela; chi ci finisce sopra resta bloccato in un blocco di ghiaccio
    //  fulmine: dopo l'avviso cade una saetta: chi e' su quel gradino resta bloccato 5 secondi
    //  terremoto: un solo gradino trema e chi ci sta sopra salta su un gradino vicino, a caso
    enum { FUOCO, GHIACCIO, FULMINE, TERREMOTO, ELEMENTI };
    struct Elemento { int tipo, r, c; float t = 0; bool scattato = false, via = false; };
    std::vector<Elemento> elementi; float tEl[ELEMENTI] = { 6, 9, 12, 7 };
    static float Avviso(int tipo) { static const float A[ELEMENTI] = { 1.5f, 0.9f, 1.3f, 0.9f }; return A[tipo]; }
    static float Dura(int tipo) { static const float D[ELEMENTI] = { 5.2f, 7.0f, 1.75f, 1.6f }; return D[tipo]; }
    static const char* CampoEl(int k) { static const char* C[ELEMENTI] = { "fuoco", "ghiaccio", "fulmine", "terremoto" }; return C[k]; }
    float AlMinuto(int k) const { return std::max(0.0f, NumDi(Liv(), CampoEl(k), 0)); }
    const Elemento* ElementoIn(int r, int c) const { for (auto& e : elementi) if (!e.via && e.r == r && e.c == c) return &e; return nullptr; }
    bool Brucia(int r, int c) const { const Elemento* e = ElementoIn(r, c); return e && e->tipo == FUOCO && e->scattato && e->t < Dura(FUOCO) - 0.3f; }
    void AzzeraElementi() { elementi.clear(); for (int k = 0; k < ELEMENTI; k++) tEl[k] = (AlMinuto(k) > 0 ? 60 / AlMinuto(k) : 999) * (0.45f + 0.3f * k / 3.0f); }
    float SecondiGhiaccio() const { return std::max(0.5f, NumDi(Gen(), "secondiGhiaccio", 2.5f)); }
    float SecondiFulmine() const { return std::max(0.5f, NumDi(Gen(), "secondiFulmine", 5)); }
    void Blocca(Nemico& n, int tipo, float s) { n.blocco = tipo; n.tBlocco = s; }
    // un gradino vicino a caso, dentro la piramide
    int VicinoACaso(int r, int c) { int v[4], q = 0; for (int d = 0; d < 4; d++) if (Valida(r + MR[d], c + MC[d])) v[q++] = d; return q ? v[caso.I(0, q - 1)] : -1; }
    void AggiornaElementi(float dt) {
        for (int k = 0; k < ELEMENTI; k++) {
            float f = AlMinuto(k); if (f <= 0) continue;
            tEl[k] -= dt * (0.8f + 0.2f * regista.sfida); if (tEl[k] > 0) continue;
            tEl[k] = 60 / f * caso.F(0.75f, 1.25f);
            for (int prova = 0; prova < 12; prova++) {      // un gradino a caso (non quello in cima, da dove si comincia)
                int i = caso.I(1, (int)cubo.size() - 1), r = 0; while ((r + 1) * (r + 2) / 2 <= i) r++; int c = i - r * (r + 1) / 2;
                if (ElementoIn(r, c)) continue;
                Elemento e; e.tipo = k; e.r = r; e.c = c; elementi.push_back(e);
                Suona(k == FUOCO ? "pi_miccia" : k == GHIACCIO ? "pi_brina" : k == FULMINE ? "pi_nubi" : "pi_trema", 0.7f); break;
            }
        }
        for (auto& e : elementi) {
            float prima = e.t; e.t += dt; Vector2 p = Pos((float)e.r, (float)e.c); int i = Idx(e.r, e.c);
            if (e.tipo == TERREMOTO && e.t < Avviso(TERREMOTO) && (int)(e.t * 16) != (int)(prima * 16)) Soffia(1, { p.x + Vis(-W, W) * 0.4f, p.y + W * 0.3f }, 1, 40, W * 0.12f, 0.8f, Hex(0xb09a80, 150), 300);
            if (!e.scattato && e.t >= Avviso(e.tipo)) {
                e.scattato = true;
                if (e.tipo == FUOCO) { Suona("pi_fuoco"); Soffia(0, p, 14, 260, W * 0.10f, 0.7f, Hex(0xff8a2a), 0, true, 200); }
                if (e.tipo == GHIACCIO) { Suona("pi_gelo", 0.6f); Soffia(4, p, 12, 200, W * 0.10f, 0.9f, Hex(0xd8f4ff), 0, true, 60); }
                if (e.tipo == FULMINE) {
                    Suona("pi_tuono"); tScosse = 0.35f; lampoCielo = 1; mollaV[i] += 420; Soffia(4, p, 16, 420, W * 0.12f, 0.6f, Hex(0xcfe4ff), 500, true, 160); Soffia(1, p, 8, 120, W * 0.2f, 1.2f, Hex(0x90909a, 140), 0, false, 60);
                    if (fase == GIOCA && eroe.Fermo() && eroe.r1 == e.r && eroe.c1 == e.c && tInvuln <= 0) { blocco = 2; tBlocco = SecondiFulmine(); Suona("pi_colpito", 0.7f); testi.push_back({ { p.x, p.y - W * 1.75f }, "FULMINATO!", 1.4f, Hex(0xcfe4ff) }); }
                    for (auto& n : nemici) if (Appoggiato(n, e.r, e.c)) Blocca(n, 2, SecondiFulmine());
                }
                if (e.tipo == TERREMOTO) {
                    Suona("pi_crollo", 0.8f); mollaV[i] -= 520; Soffia(1, { p.x, p.y + W * 0.1f }, 12, 200, W * 0.18f, 0.9f, Hex(0xb8a48a, 170), 0, false, 60);
                    if (fase == GIOCA && eroe.Fermo() && eroe.r1 == e.r && eroe.c1 == e.c) { int d = VicinoACaso(e.r, e.c); if (d >= 0) { SaltaEroe(d); eroe.dur *= 1.25f; bufDir = -1; tBuf = 0; } }
                    for (auto& n : nemici) if (Appoggiato(n, e.r, e.c)) { int d = VicinoACaso(e.r, e.c); if (d >= 0) MuoviNemico(n, d); }
                }
            }
            if (e.scattato && e.tipo == FUOCO && e.t < Dura(FUOCO) - 0.3f) {
                if (fase == GIOCA && eroe.Fermo() && eroe.r1 == e.r && eroe.c1 == e.c && tInvuln <= 0) { causa = 1; Morte(false); }
                for (auto& n : nemici) if (n.brucia <= 0 && Appoggiato(n, e.r, e.c)) { n.brucia = 0.9f; Suona("pi_fuoco", 0.7f); Punti(IntDi(Gen(), "puntiBruciato", 150), { p.x, p.y - W * 0.7f }, Hex(0xffb03a)); }
            }
            if (e.scattato && e.tipo == GHIACCIO) {
                bool preso = false;
                if (fase == GIOCA && eroe.Fermo() && eroe.r1 == e.r && eroe.c1 == e.c && blocco == 0 && tInvuln <= 0) { blocco = 1; tBlocco = SecondiGhiaccio(); preso = true; testi.push_back({ { p.x, p.y - W * 1.45f }, "CONGELATO!", 1.4f, Hex(0x9ae0ff) }); }
                for (auto& n : nemici) if (n.blocco == 0 && Appoggiato(n, e.r, e.c)) { Blocca(n, 1, SecondiGhiaccio()); preso = true; }
                if (preso) { Suona("pi_gelo"); e.via = true; Soffia(4, p, 16, 260, W * 0.11f, 0.8f, Hex(0xd8f4ff), 0, true, 80); }
            }
            if (e.t >= Dura(e.tipo)) e.via = true;
        }
        elementi.erase(std::remove_if(elementi.begin(), elementi.end(), [](const Elemento& e) { return e.via; }), elementi.end());
    }
    bool Appoggiato(const Nemico& n, int r, int c) const { return !n.cade && !n.via && n.yEntra <= 0 && n.s.Fermo() && n.s.r1 == r && n.s.c1 == c; }
    void Libera(Vector2 p, int tipo) { if (tipo == 1) { Suona("pi_brina"); Soffia(5, { p.x, p.y - W * 0.3f }, 18, 380, W * 0.06f, 0.9f, Hex(0xd0f0ff, 230), 1500, false, 160, 0); Soffia(1, { p.x, p.y - W * 0.2f }, 6, 120, W * 0.2f, 0.9f, Hex(0xe8f8ff, 120)); } }
    void Fiamme(Vector2 p, float larga, float alta, float forza, int n) const {
        BeginBlendMode(BLEND_ADDITIVE);
        amb::Macchia(0, { p.x, p.y - alta * 0.25f }, larga * 1.7f, Hex(0xff5a10, (unsigned char)(110 * forza)));
        for (int i = 0; i < n; i++) {
            float q = std::fmod(tempo * (1.1f + 0.5f * std::sin(i * 7.1f)) + i * 0.618f, 1.0f), a = i * 2.4f, x = std::cos(a) * larga * std::sqrt((i % 7) / 7.0f + 0.1f) * (1 - 0.65f * q) + larga * 0.10f * std::sin(tempo * 9 + i), y = std::sin(a) * larga * 0.35f * (1 - q) - alta * q;
            float k = q < 0.15f ? q / 0.15f : 1 - (q - 0.15f) / 0.85f; Color c = q < 0.35f ? Hex(0xffd060) : q < 0.7f ? Hex(0xff7a1a) : Hex(0xc02a08);
            amb::Macchia(1, { p.x + x, p.y + y }, larga * (0.42f - 0.24f * q), ConAlfa(c, 0.62f * k * forza), tempo * 120 + i * 50, 1);
        }
        EndBlendMode();
        for (int i = 0; i < 3; i++) { float q = std::fmod(tempo * 0.7f + i * 0.33f, 1.0f); amb::Macchia(1, { p.x + 14 * std::sin(tempo * 2 + i * 2), p.y - alta * (0.9f + 0.9f * q) }, larga * (0.3f + 0.4f * q), Color{ 40, 34, 34, (unsigned char)(90 * (1 - q) * forza) }, i * 60 + tempo * 30); }
    }
    static void Saetta(Vector2 a, Vector2 b, float w, float disordine, Color c, int n = 9) {
        Vector2 pr = a, d = Vector2Subtract(b, a), o = Vector2Normalize({ -d.y, d.x });
        for (int i = 1; i <= n; i++) { float k = (float)i / n, q = i == n ? 0 : Vis(-disordine, disordine); Vector2 p{ a.x + d.x * k + o.x * q, a.y + d.y * k + o.y * q }; DrawLineEx(pr, p, w * 3.2f, ConAlfa(c, 0.22f)); DrawLineEx(pr, p, w, c); pr = p; }
    }
    // la faccia di sopra di un gradino (rombo) riempita di un colore
    void Rombo(Vector2 p, float k, Color c) const { float w = W * 0.5f * k, h = w * 0.577f; DrawTriangle({ p.x, p.y - h }, { p.x - w, p.y }, { p.x, p.y + h }, c); DrawTriangle({ p.x, p.y - h }, { p.x, p.y + h }, { p.x + w, p.y }, c); }
    void DisegnaElemento(const Elemento& e, Vector2 p) const {      // la parte a terra, subito dopo il gradino
        float av = std::min(1.0f, e.t / Avviso(e.tipo)), fi = std::min(1.0f, (Dura(e.tipo) - e.t) * 3), pu = 0.5f + 0.5f * std::sin(e.t * (8 + 10 * av));
        if (e.tipo == FUOCO) { BeginBlendMode(BLEND_ADDITIVE); Rombo(p, 0.9f, Hex(0xff3a08, (unsigned char)((60 + 110 * av * (e.scattato ? 1 : pu)) * fi))); amb::Macchia(0, p, W * 0.6f, Hex(0xff6a1a, (unsigned char)(150 * av * fi)), 0, 1.4f); EndBlendMode(); if (e.scattato) Fiamme(p, W * 0.34f, W * 0.62f, fi, 26); else Fiamme(p, W * 0.20f, W * 0.22f, 0.5f * av, 8); }
        if (e.tipo == GHIACCIO) {
            Rombo(p, 0.98f * av, Hex(0xc8ecff, (unsigned char)(190 * fi))); BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, p, W * 0.55f, Hex(0x5ab8ff, (unsigned char)(90 * fi)), 0, 1.5f); for (int i = 0; i < 5; i++) { float a = i * 1.7f; amb::Macchia(4, { p.x + std::cos(a) * W * 0.26f, p.y + std::sin(a) * W * 0.12f }, W * 0.07f * (0.4f + 0.6f * std::fabs(std::sin(tempo * 3 + i * 2))), Hex(0xffffff, (unsigned char)(220 * fi))); } EndBlendMode();
            for (int i = 0; i < 7; i++) { float a = i * 0.9f + 0.3f, r = 0.40f * av, x = p.x + std::cos(a) * W * r, y = p.y + std::sin(a) * W * r * 0.55f, h = W * (0.10f + 0.08f * std::sin(i * 5.0f)) * av; DrawTriangle({ x, y - h }, { x - W * 0.030f, y }, { x + W * 0.012f, y + 4 }, Hex(0xe8f8ff, (unsigned char)(230 * fi))); DrawTriangle({ x, y - h }, { x + W * 0.012f, y + 4 }, { x + W * 0.034f, y }, Hex(0x86c4ec, (unsigned char)(230 * fi))); }
        }
        if (e.tipo == FULMINE && !e.scattato) { BeginBlendMode(BLEND_ADDITIVE); Rombo(p, 0.9f, Hex(0x5a8aff, (unsigned char)(40 + 90 * pu))); for (int i = 0; i < 2; i++) { float a = Vis(0, TAU); Saetta(p, { p.x + std::cos(a) * W * 0.4f, p.y + std::sin(a) * W * 0.2f }, 2, 8, Hex(0xbfd8ff, 220), 5); } EndBlendMode(); }
    }
    void DisegnaCielo_() const {      // nubi scure sopra il gradino e la saetta
        for (auto& e : elementi) if (e.tipo == FULMINE) {
            Vector2 p = Pos((float)e.r, (float)e.c); float av = std::min(1.0f, e.t / 0.6f) * std::min(1.0f, (Dura(FULMINE) - e.t) * 4), y = HUD + 70;
            for (int g = 0; g < 2; g++) for (int i = 0; i < 13; i++) amb::Macchia(1, { p.x + (i - 6) * W * 0.21f, y + (g ? -14 : 16) + 18 * std::sin(i * 2.1f + g) + 5 * std::sin(tempo * 1.3f + i) }, W * (0.72f - 0.055f * std::abs(i - 6)), g ? Color{ 92, 100, 128, (unsigned char)(120 * av) } : Color{ 26, 30, 46, (unsigned char)(200 * av) }, i * 40 + g * 70 + tempo * 8);
            if (e.scattato && e.t < Avviso(FULMINE) + 0.28f) { BeginBlendMode(BLEND_ADDITIVE); for (int i = 0; i < 3; i++) Saetta({ p.x + Vis(-20, 20), y }, p, 7.0f - i * 2, W * 0.24f, i ? Hex(0x8ab0ff) : WHITE, 12); amb::Macchia(0, p, W * 1.4f, Hex(0x9ac0ff, 220)); EndBlendMode(); }
        }
    }
    // chi e' bloccato: dentro un blocco di ghiaccio, oppure scosso dalla corrente
    void DisegnaBlocco(int tipo, float resta, Vector2 p, float alto) const {
        if (tipo == 1) {
            float tr = resta < 0.7f ? Vis(-3, 3) : 0, w = W * 0.33f, d = W * 0.18f, h = alto; Vector2 o{ p.x + tr, p.y + d * 0.55f }; Vector2 a{ o.x - w, o.y - d }, b{ o.x, o.y }, c{ o.x + w, o.y - d }; auto S = [&](Vector2 q) { return Vector2{ q.x, q.y - h }; };
            Color l1 = Hex(0xb8e4ff, 62), l2 = Hex(0x5aa8e0, 72), su = Hex(0xe8f8ff, 120);
            DrawTriangle(S(a), a, b, l1); DrawTriangle(S(a), b, S(b), l1); DrawTriangle(S(b), b, c, l2); DrawTriangle(S(b), c, S(c), l2); Vector2 re{ o.x, o.y - 2 * d - h }; DrawTriangle(re, S(a), S(b), su); DrawTriangle(re, S(b), S(c), su);
            Color bo = Hex(0xffffff, 190); DrawLineEx(S(a), S(b), 3, bo); DrawLineEx(S(b), S(c), 3, bo); DrawLineEx(S(b), b, 3, bo); DrawLineEx(S(a), a, 2, ConAlfa(bo, 0.5f)); DrawLineEx(S(c), c, 2, ConAlfa(bo, 0.5f)); DrawLineEx(re, S(a), 2, bo); DrawLineEx(re, S(c), 2, bo);
            DrawTriangle({ a.x + w * 0.25f, a.y - h * 0.9f + d * 0.25f }, { a.x + w * 0.25f, a.y - h * 0.15f + d * 0.25f }, { a.x + w * 0.5f, a.y - h * 0.65f + d * 0.5f }, Hex(0xffffff, 60));
            if (resta < 1.2f) for (int i = 0; i < 4; i++) { Vector2 q{ o.x + (i - 1.5f) * w * 0.4f, o.y - h * (0.3f + 0.15f * i) }; DrawLineEx(q, { q.x + 16, q.y - 26 }, 2, WHITE); DrawLineEx({ q.x + 16, q.y - 26 }, { q.x + 6, q.y - 48 }, 2, WHITE); }
            BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, { p.x, p.y - h * 0.5f }, W * 0.6f, Hex(0x3a90d8, 34)); EndBlendMode();
        } else if (tipo == 2) {
            BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, { p.x, p.y - alto * 0.5f }, W * 0.6f, Hex(0x5a8aff, 110));
            for (int i = 0; i < 3; i++) Saetta({ p.x + Vis(-0.3f, 0.3f) * W, p.y - alto * Vis(0.05f, 1) }, { p.x + Vis(-0.3f, 0.3f) * W, p.y - alto * Vis(0.05f, 1) }, 2.2f, 12, Hex(0xd8e8ff), 6);
            for (int i = 0; i < 4; i++) { float a = tempo * 4 + i * 1.57f; amb::Macchia(4, { p.x + std::cos(a) * W * 0.3f, p.y - alto * 1.08f + std::sin(a) * W * 0.09f }, W * 0.09f, Hex(0xfff0a0)); } EndBlendMode();
            Scritta(std::to_string((int)std::ceil(resta)), p.x, p.y - alto - W * 0.30f, 30, Hex(0xd8e8ff), 0);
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
        CreaSuono("pi_miccia", 0.9f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.5f; return 0.20f * y * Inviluppo(t, 0.3f, 0.9f, 1) + 0.10f * Onda(3, (180 + 240 * t) * t) * Inviluppo(t, 0.2f, 0.9f, 1); });
        CreaSuono("pi_fuoco", 1.1f, [](float t) { static float y = 0, z = 0; y += (Rumore() - y) * 0.12f; z += (Rumore() - z) * 0.6f; return (0.75f * y + 0.10f * z * (0.5f + 0.5f * std::sin(t * 90))) * Inviluppo(t, 0.03f, 1.1f, 1.4f); });
        CreaSuono("pi_nubi", 1.1f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.03f; return 1.3f * y * Inviluppo(t, 0.4f, 1.1f, 1) + 0.05f * Onda(0, 100 * t) * (std::sin(t * 130) > 0.6f ? 1.0f : 0.0f); });
        CreaSuono("pi_tuono", 2.0f, [](float t) { static float y = 0; y += (Rumore() - y) * (t < 0.12f ? 0.9f : 0.05f); return (t < 0.12f ? 0.55f * y : 1.6f * y * (0.7f + 0.3f * std::sin(t * 23))) * Inviluppo(t, 0, 2.0f, 1.3f); });
        CreaSuono("pi_trema", 1.0f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.06f; return (1.1f * y + 0.20f * Onda(3, 46 * t)) * (0.6f + 0.4f * std::sin(t * 70)) * Inviluppo(t, 0.1f, 1.0f, 0.8f); });
        CreaSuono("pi_crollo", 0.8f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.10f; return (1.0f * y + 0.35f * Onda(3, (80 - 50 * t) * t)) * Inviluppo(t, 0, 0.8f, 1.8f); });
        CreaSuono("pi_festa", 1.8f, [](float t) {
            static const float m[] = { 523, 659, 784, 1047, 784, 1047, 1319, 1568 }; int n = std::min(7, (int)(t * 6));
            return 0.26f * (Onda(3, m[n] * t) * 0.6f + Onda(1, m[n] * 0.5f * t) * 0.4f) * Inviluppo(t, 0, 1.8f, 0.6f); });
        CreaSuono("pi_vita", 0.8f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093 }; int n = std::min(3, (int)(t * 8)); return 0.24f * Onda(0, m[n] * t) * 0.5f * Inviluppo(t, 0, 0.8f, 1); });
    }
    std::vector<Brano> BraniPredefiniti() const override {
        std::vector<Brano> b;
        b.push_back(CreaBrano("Barrito - Tema", 132, 8, {
            { "Melodia", 3, 0.32f, "C5:1 E5:1 G5:1 E5:1 A5:2 G5:2 F5:1 A5:1 G5:1 F5:1 E5:2 C5:2 D5:1 F5:1 E5:1 D5:1 C5:1 E5:1 G5:2 A5:1 G5:1 E5:1 C5:1 D5:4" },
            { "Controcanto", 1, 0.18f, "E4:2 G4:2 F4:2 A4:2 E4:2 G4:2 F4:2 B4:2" },
            { "Basso", 2, 0.38f, "C2:1 C3:1 G2:1 C3:1 F2:1 F3:1 C3:1 F3:1 C2:1 C3:1 G2:1 C3:1 G1:1 G2:1 D3:1 G2:1" },
            { "Batteria", 4, 0.42f, "K.h.S.h.K.hKS.h.", true } }));
        b.push_back(CreaBrano("Barrito - Giardino", 120, 8, {
            { "Flauto", 3, 0.34f, "G5:1 A5:1 B5:2 D6:2 B5:1 A5:1 G5:2 E5:2 D5:1 E5:1 G5:2 A5:2 G5:4 R:2 B5:1 C6:1 D6:2 E6:2 D6:1 B5:1 A5:2 G5:2 A5:1 B5:1 A5:2 G5:4" },
            { "Arpa", 1, 0.18f, "G3:1 D4:1 G4:1 B4:1 C4:1 E4:1 G4:1 C5:1 D4:1 F#4:1 A4:1 D5:1 G3:1 B3:1 D4:1 G4:1" },
            { "Basso", 2, 0.34f, "G2:2 R:2 C2:2 R:2 D2:2 R:2 G2:2 R:2" },
            { "Legnetti", 4, 0.30f, "K..hS.h.K.h.S.hh", true } }));
        b.push_back(CreaBrano("Barrito - Spiaggia", 108, 8, {
            { "Oboe", 1, 0.32f, "D5:2 E5:1 F5:1 A5:2 G#5:1 A5:1 Bb5:2 A5:2 G5:1 F5:1 E5:2 D5:2 E5:1 F5:1 G5:2 F5:1 E5:1 D5:4 R:4" },
            { "Liuto", 2, 0.18f, "D4:1 A4:1 D5:1 A4:1 Bb3:1 F4:1 Bb4:1 F4:1 C4:1 G4:1 C5:1 G4:1 A3:1 E4:1 A4:1 C#5:1" },
            { "Basso", 3, 0.42f, "D2:2 D2:1 A1:1 Bb1:2 Bb1:1 F1:1 C2:2 C2:1 G1:1 A1:2 A1:1 E1:1" },
            { "Tamburello", 4, 0.34f, "K.hhS.h.K.hhS.hS", true } }));
        b.push_back(CreaBrano("Barrito - Ghiaccio", 96, 8, {
            { "Celesta", 3, 0.32f, "E6:1 B5:1 G5:1 B5:1 E6:2 F#6:2 G6:1 F#6:1 E6:1 D6:1 B5:4 C6:1 G5:1 E5:1 G5:1 C6:2 D6:2 E6:1 D6:1 C6:1 B5:1 A5:4" },
            { "Archi", 1, 0.2f, "E3:8 C3:8 A2:8 B2:8" },
            { "Basso", 3, 0.38f, "E2:4 C2:4 A1:4 B1:4" },
            { "Campanelle", 4, 0.22f, "h..h..h.K...h..h", true } }));
        b.push_back(CreaBrano("Barrito - Fonderia", 144, 8, {
            { "Guida", 0, 0.24f, "A4:1 A4:1 C5:1 A4:1 D5:1 A4:1 E5:1 D5:1 C5:1 A4:1 G4:1 A4:1 E4:2 G4:2 A4:1 A4:1 C5:1 A4:1 E5:1 A4:1 G5:1 E5:1 D5:2 C5:2 B4:4" },
            { "Basso", 2, 0.4f, "A1:1 A1:1 A2:1 A1:1 F1:1 F1:1 F2:1 F1:1 G1:1 G1:1 G2:1 G1:1 E1:1 E1:1 E2:1 E1:1" },
            { "Batteria", 4, 0.5f, "K.hKS.hhK.KhS.ho", true } }));
        b.push_back(CreaBrano("Barrito - Tempesta", 126, 8, {
            { "Archi", 1, 0.26f, "D5:3 F5:1 A5:3 G5:1 F5:2 E5:2 D5:4 Bb4:3 D5:1 F5:3 E5:1 D5:2 C#5:2 A4:4" },
            { "Arpeggio", 3, 0.20f, "D4:1 F4:1 A4:1 D5:1 A4:1 F4:1 D4:1 F4:1 Bb3:1 D4:1 F4:1 Bb4:1 A3:1 C#4:1 E4:1 A4:1" },
            { "Basso", 2, 0.38f, "D2:2 D2:1 D2:1 D2:2 A1:2 Bb1:2 Bb1:1 F1:1 A1:2 A1:2" },
            { "Batteria", 4, 0.42f, "K..hS..hK.KhS.hS", true } }));
        b.push_back(CreaBrano("Barrito - Castello", 112, 8, {
            { "Corno", 0, 0.24f, "A4:2 C5:1 E5:1 D5:2 C5:1 B4:1 A4:2 E4:2 A4:4 F4:2 A4:1 C5:1 B4:2 G#4:2 A4:4 R:4" },
            { "Clavicembalo", 2, 0.16f, "A3:1 E4:1 A4:1 E4:1 G3:1 D4:1 G4:1 D4:1 F3:1 C4:1 F4:1 C4:1 E3:1 B3:1 E4:1 G#4:1" },
            { "Basso", 3, 0.42f, "A1:4 G1:4 F1:4 E1:4" },
            { "Tamburi", 4, 0.44f, "K...K.K.S...K.SS", true } }));
        b.push_back(CreaBrano("Barrito - Festa", 150, 4, {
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
        sbuffi.clear(); testi.clear();
        LeggiRecord();
        IniziaLivello();
        sottoScritta = TestoDi(Gen(), "missione", "Riaccendi tutti i gradini della piramide!");
    }
    void LeggiRecord() { std::ifstream f(FileAccanto(".record")); record = 0; if (f) f >> record; }
    void ScriviRecord() { if (punteggio <= record) return; record = punteggio; std::ofstream f(FileAccanto(".record")); if (f) f << record; }

    void IniziaLivello() {
        righe = std::max(3, std::min(9, IntDi(Liv(), "righe", 6)));
        Geometria();
        cubo.assign(righe * (righe + 1) / 2, 0);
        lampo.assign(cubo.size(), 0.0f); molla.assign(cubo.size(), 0.0f); mollaV = molla; blocco = causa = 0; tBlocco = 0; AzzeraElementi();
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
        giroEroe = 38;
        fase = ENTRA; tFase = 0; tSpawn = 2.2f; tGelo = 0; tLivello = 0; tInvuln = 0; bufDir = -1; tBuf = 0; nuvolaAttiva = -1; bonusMostrato = 0;
        scritta = "LIVELLO " + std::to_string(livello + 1);
        sottoScritta = NomeLivello(livello) + "  -  " + NOMI_REGOLE[Regola()];
        tScritta = 2.6f;
        if (DurataDemo() > 0) { fase = DEMO; tScritta = 0; demoUltimi = 0; }
        SuonaMusica(BranoDi(TestoDi(Liv(), "musica", std::string(MUSICHE[(livello / 4) % 6]))));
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
    // Barrito atterra su un cubo: cambia il colore secondo la regola
    void Colora(int r, int c) {
        int i = Idx(r, c), &s = cubo[i], prima = s, reg = Regola();
        if (reg == 0) s = 2;
        else if (reg == 1) s = std::min(2, s + 1);
        else if (reg == 2) s = s == 2 ? 0 : 2;
        else s = s == 2 ? 1 : s + 1;
        if (s == prima) return;
        lampo[i] = 1;
        Vector2 p = Pos((float)r, (float)c);
        if (s > prima) Soffia(4, p, 7, 230, W * 0.07f, 0.6f, ColoreCubo(s), 0, true, 90);
        if (s == 2) { Suona("pi_colore"); Punti(IntDi(Gen(), "puntiCubo", 25), { p.x, p.y + W * 0.42f }, ColoreCubo(2)); Soffia(3, p, 1, 0, W * 0.35f, 0.45f, ConAlfa(ColoreCubo(2), 0.7f), 0, true, 0, 1.6f); }
        else if (s > prima) { Suona("pi_mezzo", 0.8f); Punti(IntDi(Gen(), "puntiCubo", 25) / 2, { p.x, p.y + W * 0.42f }, ColoreCubo(1)); }
        else Suona("pi_spento");
        if (Completa()) IniziaFesta();
    }
    bool Completa() const { for (int s : cubo) if (s != 2) return false; return true; }
    void IniziaFesta() {
        fase = FESTA; tFase = 0;
        for (auto& n : nemici) if (!n.cade) { Vector2 p = Dove(n.s); Soffia(1, p, 8, 200, W * 0.2f, 0.8f, Hex(0xffffff, 170)); Soffia(4, p, 6, 260, W * 0.1f, 0.7f, Hex(0xffe8a0), 0, true); }
        nemici.clear(); elementi.clear(); blocco = 0; tBlocco = 0;
        Suona("pi_festa");
        SuonaMusica(BranoDi(TestoDi(Gen(), "musicaFesta", "Barrito - Festa")));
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
        else { fase = COLPITO; Suona("pi_colpito"); tScosse = 0.4f; Vector2 p = Dove(eroe); if (causa == 1) Suona("pi_fuoco"); else Soffia(4, { p.x, p.y - W * 0.4f }, 14, 380, W * 0.12f, 0.6f, Hex(0xffe0a0), 0, true); }
        tFase = 0;
        testi.push_back({ { Dove(eroe).x, Dove(eroe).y - W }, caduto ? "NEL VUOTO!" : causa == 1 ? "BRUCIATO!" : "PRESO!", 1.4f, Hex(0xffb03a) });
    }
    void DopoMorte(bool inCima) {
        vite--;
        nemici.clear(); AzzeraElementi(); blocco = causa = 0; tBlocco = 0;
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
            // il ragno sale da un angolo in basso
            n.lato = caso.P(0.5f) ? 0 : 1;
            int r = righe - 1, c = n.lato == 0 ? 0 : r;
            n.s.r0 = n.s.r1 = r; n.s.c0 = n.s.c1 = c; n.s.t = 1; n.yEntra = -260; n.attesa = 0.5f;
            Suona("pi_talpa", 0.7f);
        } else {
            int c = (righe > 1 && caso.P(0.5f)) ? 1 : 0, r = righe > 1 ? 1 : 0;
            if (r == 0) c = 0;
            n.s.r0 = n.s.r1 = r; n.s.c0 = n.s.c1 = c; n.s.t = 1;
            n.yEntra = 900; n.attesa = 0.35f;
            n.uovo = n.comp == 1;
            n.dir = c == 0 ? -1 : 1;
        }
        n.t = caso.F(0, 5); n.id = prossimoId = (prossimoId + 1) % 1000;
        nemici.push_back(n);
    }
    void MuoviNemico(Nemico& n, int d) {
        n.s.r0 = n.s.r1; n.s.c0 = n.s.c1; n.s.r1 += MR[d]; n.s.c1 += MC[d]; n.s.t = 0; n.s.dur = 0.34f / std::sqrt(VelNemico(n.tipo)); n.dir = (d == 0 || d == 1) ? 1 : -1; n.salti++;
        mollaV[Idx(n.s.r0, n.s.c0)] += 90;
    }
    // Dove va un nemico. Ognuno ragiona a modo suo, ma tutti guardano dove brucia:
    //  la raganella scende dalla parte dove sta andando Barrito; il Mollosso lo insegue e cerca di anticiparlo; lo spettro
    //  cerca i gradini gia' colorati e scappa se Barrito e' vicino; lo scarabeo fugge; il ragno sale verso la sua fila.
    void ScegliSalto(Nemico& n) {
        int r = n.s.r1, c = n.s.c1, er, ec; Cella(eroe, er, ec); float sf = regista.sfida;
        auto Pericolo = [&](int rr, int cc) { const Elemento* e = ElementoIn(rr, cc); return !e ? 0.0f : e->tipo == FUOCO ? 1.0f : e->tipo == TERREMOTO ? 0.1f : 0.45f; };
        if (n.comp == 4) {
            int opz[2][2]; if (n.lato == 0) { opz[0][0] = r - 1; opz[0][1] = c; opz[1][0] = r; opz[1][1] = c + 1; } else { opz[0][0] = r - 1; opz[0][1] = c - 1; opz[1][0] = r; opz[1][1] = c - 1; }
            float best = -1e9f; int k = -1; for (int q = 0; q < 2; q++) { if (!Valida(opz[q][0], opz[q][1])) continue; float v = -Vector2Distance(Pos((float)opz[q][0], (float)opz[q][1]), Pos((float)er, (float)ec)) / W * 0.6f * sf - 5 * Pericolo(opz[q][0], opz[q][1]) + caso.F(0, 1.2f); if (v > best) { best = v; k = q; } }
            if (k < 0) { n.via = true; Soffia(1, Terra(n.s), 5, 90, W * 0.16f, 0.7f, Hex(0xc0b8a8, 140)); return; }      // e' arrivato in cima: se ne va
            n.s.r0 = r; n.s.c0 = c; n.s.r1 = opz[k][0]; n.s.c1 = opz[k][1]; n.s.t = 0; n.s.dur = 0.62f / VelNemico(n.tipo); n.dir = n.s.c1 > c || (n.s.c1 == c && n.s.r1 < r) ? 1 : -1;
            Suona("pi_talpa", 0.4f); return;
        }
        int dest = -1; float best = -1e9f;
        for (int d = 0; d < 4; d++) {
            int nr = r + MR[d], nc = c + MC[d]; bool dentro = Valida(nr, nc); float v;
            Vector2 q = Pos((float)nr, (float)nc); float dE = Vector2Distance(q, Pos((float)er, (float)ec)) / W;
            if (n.comp == 1 && !n.uovo) {
                bool versoEsca = n.esca >= 0 && nuvole[n.esca].r == nr && ((nuvole[n.esca].lato == 0 && nc == -1) || (nuvole[n.esca].lato == 1 && nc == nr + 1));
                if (!dentro && !versoEsca) continue;
                Vector2 meta = Pos((float)er, (float)ec);
                if (n.esca >= 0) meta = PosNuvola(nuvole[n.esca]);
                else if (!eroe.Fermo() && Valida(eroe.r1, eroe.c1)) meta = Pos((float)eroe.r1, (float)eroe.c1);      // va dove Barrito sta per atterrare
                v = -Vector2Distance(q, meta) / W - (n.esca >= 0 ? 0.0f : 1.6f * sf * Pericolo(nr, nc)) + caso.F(0, 0.45f / std::max(0.4f, sf));
            } else if (n.comp == 2) {
                bool via = n.salti > 9; if (!dentro && !(via && MR[d] > 0)) continue;
                v = (dentro && cubo[Idx(nr, nc)] != 0 ? 2.2f : 0.0f) + (MR[d] > 0 ? 0.35f : 0.0f) - (dE < 2.2f ? (2.2f - dE) * 2.0f : 0.0f) - 3 * Pericolo(nr, nc) + caso.F(0, 1); if (via) v += MR[d] > 0 ? 6.0f : 0.0f;
            } else if (n.comp == 3) {
                bool via = n.salti > 12; if (!dentro && !(via && MR[d] > 0)) continue;
                v = std::min(dE, 4.0f) * 0.7f - 3 * Pericolo(nr, nc) + caso.F(0, 1.6f); if (via) v += MR[d] > 0 ? 6.0f : 0.0f;
            } else {
                if (MR[d] < 0) continue;      // scende sempre
                float vx = (Pos((float)er, (float)ec).x - Pos((float)r, (float)c).x) / W; v = (er > r ? 0.9f * sf * (vx * (MC[d] == 1 ? 1.0f : -1.0f) > 0.2f ? 1.0f : 0.0f) : 0.0f) - (n.uovo ? 0 : 1.6f) * Pericolo(nr, nc) + caso.F(0, 1.5f);
            }
            if (v > best) { best = v; dest = d; }
        }
        if (dest < 0) { n.attesa = 0.4f; return; }
        MuoviNemico(n, dest); n.dir = (dest == 0 || dest == 1) ? 1 : -1;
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
            n.tRuggito = std::max(0.0f, n.tRuggito - dt);
            if (n.brucia > 0) { n.brucia -= dt; if (n.brucia <= 0) { n.via = true; Soffia(1, Dove(n.s), 10, 110, W * 0.2f, 1.2f, Hex(0x2a2624, 190), 0, false, 60); Soffia(4, Dove(n.s), 8, 200, W * 0.06f, 0.8f, Hex(0xff8a2a), 300, true, 120); } if (n.s.Fermo()) continue; }
            if (n.blocco) { n.tBlocco -= dt; if (n.tBlocco <= 0) { Libera(Dove(n.s), n.blocco); n.blocco = 0; n.attesa = 0.35f; } if (n.s.Fermo()) continue; }
            if (n.yEntra > 0) {
                n.yEntra -= 2200 * dt;
                if (n.yEntra <= 0) { n.yEntra = 0; Suona("pi_rimbalzo", 0.6f); mollaV[Idx(n.s.r1, n.s.c1)] += 330; Soffia(1, Terra(n.s), 5, 120, W * 0.14f, 0.6f, Hex(0xd8ccb8, 130)); }
                continue;
            }
            if (n.yEntra < 0) { n.yEntra = std::min(0.0f, n.yEntra + 340 * dt); continue; }      // il ragno sale dal basso
            if (n.comp == 4) {
                // il ragno: cammina sul gradino accanto, aspetta, riparte
                if (!n.s.Fermo()) { n.s.t += dt / n.s.dur; if (n.s.t >= 1) { n.s.t = 1; n.attesa = 0.40f / VelNemico(n.tipo); mollaV[Idx(n.s.r1, n.s.c1)] += 60; } continue; }
                n.attesa -= dt; if (n.attesa <= 0) ScegliSalto(n);
                continue;
            }
            if (!n.s.Fermo()) {
                n.s.t += dt / n.s.dur;
                if (n.s.t >= 1) {
                    n.s.t = 1;
                    if (!Valida(n.s.r1, n.s.c1)) {
                        // fuori dalla piramide: cade
                        n.cade = true; n.fp = Terra(n.s); n.fvy = -260; n.fvx = (n.s.c1 - n.s.c0 - 0.5f * (n.s.r1 - n.s.r0)) * W * 1.2f; n.dietro = n.s.r1 < n.s.r0;
                        if (n.comp == 1 && !n.uovo) {
                            Suona("pi_spinello");
                            int pt = IntDi(NemJ(n.tipo), "punti", 500);
                            Punti(pt, { n.fp.x, n.fp.y - W }, Hex(0xffe066));
                            testi.push_back({ { n.fp.x, n.fp.y - W * 1.5f }, "MOLLOSSO GIU'!", 1.6f, Hex(0xff9aff) });
                        }
                        continue;
                    }
                    n.attesa = (0.55f + caso.F(0, 0.25f)) / VelNemico(n.tipo); mollaV[Idx(n.s.r1, n.s.c1)] += n.comp == 1 ? 330.0f : 170.0f;
                    Soffia(1, Terra(n.s), n.comp == 1 ? 4 : 2, 90, W * 0.10f, 0.5f, Hex(0xd8ccb8, 110));
                    Suona("pi_rimbalzo", 0.35f);
                    if (n.comp == 2) {
                        int i = Idx(n.s.r1, n.s.c1);
                        if (cubo[i] != 0) { cubo[i] = 0; lampo[i] = 0.8f; Suona("pi_brina", 0.6f); Soffia(4, Pos((float)n.s.r1, (float)n.s.c1), 8, 180, W * 0.08f, 0.6f, Hex(0xc0e8ff), 0, true, 60); }
                    }
                }
                continue;
            }
            // fermo su un cubo
            if (n.uovo && n.s.r1 == righe - 1) {
                n.tSchiusa += dt;
                if (n.tSchiusa > 1.1f) { n.uovo = false; n.attesa = 0.8f; n.tRuggito = 0.8f; Suona("pi_schiusa"); mollaV[Idx(n.s.r1, n.s.c1)] += 380; Soffia(4, Dove(n.s), 12, 340, W * 0.08f, 0.6f, Hex(0xffc060), 600, true, 160); }
                continue;
            }
            n.attesa -= dt;
            if (n.attesa <= 0) ScegliSalto(n);
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
    }
    // un nemico e' "a portata" di Barrito?
    bool Tocca(const Nemico& n) const {
        if (n.cade || n.yEntra != 0 || n.brucia > 0) return false;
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
        if (eroe.r1 >= 0 && Valida(eroe.r1, eroe.c1)) mollaV[Idx(eroe.r1, eroe.c1)] += 120;
        int r = eroe.r1, c = eroe.c1;
        eroe.r0 = r; eroe.c0 = c; eroe.r1 = r + MR[d]; eroe.c1 = c + MC[d]; eroe.t = 0;
        eroe.dur = std::max(0.12f, NumDi(Gen(), "durataSalto", 0.30f));
        giroEroe = d == 0 ? -38.0f : d == 1 ? 38.0f : d == 2 ? 142.0f : 218.0f;
        Suona("pi_salto", 0.6f);
    }

    void Aggiorna(float dt, const Pad& pad) override {
        tempo += dt;
        AggiornaSbuffi(dt); lampoCielo = std::max(0.0f, lampoCielo - dt * 3);
        for (size_t i = 0; i < molla.size(); i++) { mollaV[i] += (-520 * molla[i] - 15 * mollaV[i]) * dt; molla[i] += mollaV[i] * dt; }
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
        if (fase == ENTRA) {   // Barrito cade dal cielo sul primo cubo
            if (tFase > 0.9f) { fase = GIOCA; mollaV[0] += 420; Soffia(1, Pos(0, 0), 8, 170, W * 0.16f, 0.7f, Hex(0xe0d6c4, 150)); Colora(0, 0); }
            return;
        }
        if (fase == FESTA) {
            if (tFase > 3.0f) {
                if (livello + 1 >= NLivelli()) {
                    finito = vinto = true; ScriviRecord();
                    scritta = TestoDi(Gen(), "fine", "LE PIRAMIDI SPLENDONO DI NUOVO!"); sottoScritta = "Punteggio " + std::to_string(punteggio); tScritta = 99;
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
            // la nuvoletta porta Barrito in cima, poi lo lascia sul primo cubo
            AggiornaNemici(dt);
            if (tFase > 2.2f) {
                for (auto& n : nemici) if (!n.cade) { Soffia(1, Dove(n.s), 6, 150, W * 0.2f, 0.7f, Hex(0xffffff, 150)); n.via = true; }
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

        AggiornaElementi(dt);
        if (fase != GIOCA) return;
        // se sta fermo si gira verso chi guarda
        tQuieto = eroe.Fermo() ? tQuieto + dt : 0; if (tQuieto > 0.7f) { if (giroEroe < 0) giroEroe = 38; else if (giroEroe > 200) giroEroe = 142; }
        int d = DirezioneDaPad(pad, dt);
        if (tBlocco > 0) { tBlocco -= dt; d = -1; bufDir = -1; tBuf = 0; if (tBlocco <= 0) { Libera(Dove(eroe), blocco); blocco = 0; tInvuln = std::max(tInvuln, 0.6f); } }
        if (d >= 0) { bufDir = d; tBuf = 0.16f; }
        else tBuf -= dt;
        if (!eroe.Fermo()) {
            eroe.t += dt / eroe.dur;
            if (eroe.t >= 1) {
                eroe.t = 1;
                if (Valida(eroe.r1, eroe.c1)) { mollaV[Idx(eroe.r1, eroe.c1)] += 260; Soffia(1, Terra(eroe), 4, 110, W * 0.11f, 0.5f, Hex(0xe0d6c4, 130)); Colora(eroe.r1, eroe.c1); }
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
                Soffia(4, { p.x, p.y - W * 0.3f }, 16, 380, W * 0.09f, 0.7f, n.comp == 2 ? Hex(0xb0e0ff) : Hex(0xffd84a), 0, true, 60);
                if (n.comp == 3) {
                    tGelo = NumDi(Gen(), "durataLucciola", 5); Suona("pi_gelo");
                    testi.push_back({ { p.x, std::max(p.y - W, 260.0f) }, "TUTTI FERMI!", 1.6f, Hex(0xffe04a) });
                }
                continue;
            }
            if (gelato) continue;
            if (n.blocco) {      // bloccato dal ghiaccio o dal fulmine: Barrito lo spinge giu'
                if (eroe.Fermo() && !eroe.r0 && !eroe.c0 && tBlocco > 0) continue;
                if (tBlocco > 0) continue;
                Vector2 p = Terra(n.s); n.blocco = 0; n.cade = true; n.fp = p; n.fvy = -520; n.fvx = (p.x < 960 ? -1 : 1) * 420.0f; n.dietro = false; Suona("pi_preso"); Punti(IntDi(NemJ(n.tipo), "punti", 200) + 100, { p.x, p.y - W * 0.7f }, Hex(0xffe066)); continue;
            }
            if (tInvuln > 0) continue;
            causa = 0; Morte(false);
            break;
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
    }

    // ======================= PILOTA AUTOMATICO =======================
    Pad Automatico() override {
        Pad p;
        if (fase != GIOCA || !eroe.Fermo() || tBlocco > 0) return p;
        int r = eroe.r1, c = eroe.c1;
        // celle pericolose: dove sono e dove possono atterrare i nemici
        std::vector<float> rischio(cubo.size(), 0.0f);
        auto Rischia = [&](int rr, int cc, float v) { if (Valida(rr, cc)) rischio[Idx(rr, cc)] += v; };
        for (auto& e : elementi) Rischia(e.r, e.c, e.tipo == FUOCO ? 9.0f : e.tipo == FULMINE ? 6.0f : e.tipo == GHIACCIO ? 4.0f : 0.5f);
        bool inseguitoreVicino = false;
        int er = r, ec = c;
        for (auto& n : nemici) {
            if (n.cade || n.brucia > 0 || n.blocco || (tGelo > 0.6f)) continue;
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
    static float Giro(int r0, int c0, int r1, int c1) { bool su = r1 < r0, dx = su ? c1 >= c0 : c1 > c0; if (r1 == r0) return c1 > c0 ? 12.0f : 168.0f; return su ? (dx ? -38.0f : 218.0f) : (dx ? 38.0f : 142.0f); }
    float giroEroe = 38;
    Messa MettiEroe(Vector2 p, float unita, bool aTerra, bestie::Azione az, float tAz, float dt, Color tinta = WHITE, float mischia = 0) {
        Vector2 g{ p.x + std::cos(giroEroe * DEG2RAD) * 400, p.y - unita * 0.4f + (giroEroe > 0 && giroEroe < 180 ? 120.0f : -160.0f) };
        return Metti(0, FirmaEroe(), [&](float u) { return CreaEroe(u); }, p, unita, aTerra, giroEroe, az, tAz, dt, g, tinta, mischia);
    }
    Messa MettiNemico(int k, Nemico& n, Vector2 p, float dt) {
        int fo = Forma(n.tipo); const json& j = NemJ(n.tipo); Color a = ColoreDi(j, "colore", Hex(0xc8381e)), b = ColoreDi(j, "colore2", Hex(0x2a4ab0));
        using namespace bestie; Azione az = FERMO; float ta = n.t; bool terra = n.s.Fermo() && n.yEntra <= 0 && !n.cade; float mi = 0; Color ti = WHITE;
        if (n.comp == 4 || (!n.s.Fermo() && n.s.r0 == n.s.r1)) terra = !n.cade && n.yEntra <= 0;
        if (n.uovo) { az = CARICA; ta = n.tSchiusa > 0 ? n.tSchiusa : 1; } else if (n.tRuggito > 0) { az = RUGGITO; ta = 0.8f - n.tRuggito; }
        else if (terra && n.attesa < 0.16f && n.comp != 4) { az = CARICA; ta = 0.16f - n.attesa; }
        if (n.cade) { az = PRESO; } if (n.blocco == 2) { az = STORDITO; ti = Hex(0x9ac0ff); mi = 0.25f + 0.25f * std::sin(n.t * 40); } if (n.blocco == 1 || tGelo > 0) { ti = Hex(0x9ad8ff); mi = 0.40f; }
        if (n.brucia > 0) { az = bestie::COLPITO; ta = 0.9f - n.brucia; ti = Hex(0x1a1010); mi = std::min(0.9f, (0.9f - n.brucia) * 1.8f); }
        float d = n.blocco || tGelo > 0 ? 0 : dt; Vector2 g = Dove(eroe); g.y -= W * 0.3f;
        return Metti(1 + n.id, std::to_string(fo) + Esa(a) + Esa(b), [&](float u) { return Crea(fo, a, b, u); }, p, W * Misura(fo) * (n.uovo ? 0.72f : 1), terra, Giro(n.s.r0, n.s.c0, n.s.r1, n.s.c1), az, ta, d, g, ti, mi, n.comp == 1 ? 1.0f : 0.0f);
        (void)k;
    }
    bool ProprioEroe(Vector2 p, const char* an, Color t) { return DisegnaGrafica(Gen(), { p.x, p.y - W * 0.5f }, W, an, tempo, std::cos(giroEroe * DEG2RAD) < 0, t); }
    void DisegnaNuvola(Vector2 p, float t, float scala = 1) {      // una nuvola soffice, illuminata dal cielo
        Color nb = ColoreDi(Gen(), "coloreNuvole", Hex(0xffffff)); float s = W * scala; p.y += std::sin(t * 1.8f) * 6 + W * 0.10f;
        static const float X[9] = { -0.42f, 0.42f, -0.24f, 0.24f, 0, -0.32f, 0.32f, -0.10f, 0.14f }, Y[9] = { 0.05f, 0.05f, -0.03f, -0.02f, -0.07f, 0.10f, 0.10f, 0.11f, 0.12f }, R[9] = { 0.24f, 0.22f, 0.32f, 0.30f, 0.36f, 0.24f, 0.22f, 0.28f, 0.26f };
        for (int g = 0; g < 2; g++) for (int i = 0; i < 9; i++) { Vector2 q{ p.x + X[i] * s + 4 * std::sin(t * 1.3f + i), p.y + Y[i] * s + 3 * std::cos(t * 1.1f + i * 2) }; if (g == 0) amb::Macchia(0, { q.x, q.y + s * 0.10f }, R[i] * s * 1.05f, Tinta(nb, { 96, 110, 150, 255 }, 0.55f), 0, 1); else { amb::Macchia(0, q, R[i] * s, nb); amb::Macchia(1, { q.x - s * 0.04f, q.y - s * 0.05f }, R[i] * s * 0.9f, ConAlfa(WHITE, 0.6f), i * 50 + t * 6); } }
        BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, p, s * 0.8f, Hex(0xbfe0ff, (unsigned char)(50 + 30 * std::sin(t * 3))), 0, 1.4f); EndBlendMode();
    }
    void DisegnaCubo(int r, int c, int stato, float alfa = 1, float lam = 0) {
        Vector2 p = Pos((float)r, (float)c); int i = Idx(r, c); float rot = 0;
        if (alfa >= 1 && i < (int)molla.size()) { p.y += molla[i]; const Elemento* e = ElementoIn(r, c); if (e && e->tipo == TERREMOTO && e->t < Avviso(TERREMOTO) + 0.4f) { float f = std::min(1.0f, e->t * 2); p.x += std::sin(e->t * 71) * W * 0.035f * f; p.y += std::sin(e->t * 93) * W * 0.022f * f; rot = std::sin(e->t * 60) * 2.2f * f; } }
        cubi[stato].Disegna(p, W * 1.01f, ConAlfa(WHITE, alfa), rot);
        if (lam > 0) { BeginBlendMode(BLEND_ADDITIVE); cubi[3].Disegna(p, W * 1.01f, ConAlfa(WHITE, lam * 0.22f), rot); amb::Macchia(0, p, W * 0.9f, ConAlfa(ColoreCubo(stato > 2 ? 2 : stato), lam * 0.45f), 0, 1.6f); EndBlendMode(); }
    }
    // ======================= DIMOSTRAZIONE DELLA REGOLA =======================
    // Prima di ogni livello: una piccola piramide di 3 file in un riquadro; Barrito cade sul gradino in cima e salta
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
        riga = fatti == 0 ? "Guarda come si colorano i gradini..." : (fatti == 1 ? std::string("Barrito arriva sul gradino") : "Salto numero " + std::to_string(fatti - 1));
        if (fatti == 0) esito = "";
        else if (dopo == prima) esito = dopo == 2 ? "resta del colore giusto" : "resta com'e'";
        else if (dopo == 2) esito = "colore giusto!";
        else if (dopo == 1 && prima == 0) esito = "colore di mezzo: serve un altro salto";
        else if (dopo < prima) esito = dopo == 0 ? "attento: torna al colore di partenza!" : "attento: torna al colore di mezzo!";
        else esito = "";
    }
    Messa messaDemo;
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
        float Wv = W, Yv = Y0; W = 115; Y0 = 420;
        for (int r = 0; r < 3; r++) for (int c = 0; c <= r; c++) DisegnaCubo(r, c, st[r * (r + 1) / 2 + c], a * 0.999f);
        if (messaDemo.k >= 0) { Vector2 g = fatti == 0 ? Pos(0, 0) : Terra(s); amb::Macchia(0, g, W * 0.26f, Hex(0x000000, 120), 0, 1.6f); messaDemo.alfa = a; Posa(messaDemo); }
        W = Wv; Y0 = Yv;
        std::string avv; for (int k = 0; k < ELEMENTI; k++) if (AlMinuto(k) > 0) avv += (avv.empty() ? "" : "   ") + std::string(k == FUOCO ? "FUOCO: brucia" : k == GHIACCIO ? "GHIACCIO: blocca" : k == FULMINE ? "FULMINE: blocca 5 secondi" : "TERREMOTO: ti fa saltare");
        if (!avv.empty()) Scritta(avv, 960, 892, avv.size() > 60 ? 22.0f : 27.0f, ConAlfa(Hex(0xff9a5a), a), 0);
        // la sequenza dei colori, come in alto nell'HUD
        int reg = Regola();
        std::vector<int> seq = reg == 1 || reg == 3 ? std::vector<int>{ 0, 1, 2 } : std::vector<int>{ 0, 2 };
        float x0 = 960 - (seq.size() - 1) * 70.0f;
        for (size_t k = 0; k < seq.size(); k++) {
            cubi[seq[k]].Disegna({ x0 + k * 140.0f, 805 }, 92, ConAlfa(WHITE, a));
            if (k + 1 < seq.size()) Scritta(">", x0 + k * 140.0f + 70, 815, 40, ConAlfa(WHITE, a), 0);
        }
        Scritta(riga, 960, 705, 32, ConAlfa(Hex(0x9ad8ff), a), 0);
        if (!esito.empty()) Scritta(esito, 960, 752, 34, ConAlfa(esito.find("attento") == 0 ? Hex(0xffb03a) : Hex(0x7aff9a), a), 0);
        Scritta("Premi un tasto o fai clic per giocare subito", 960, 925, 26, ConAlfa(WHITE, 0.6f * a), 0);
    }

    void Disegna() override {
        PreparaGrafica(); PreparaLivello();
        float dt = tempo - tVisto; if (dt < 0 || dt > 0.25f) dt = dt < 0 ? 0 : 0.05f; tVisto = tempo;
        // --- chi c'e' in scena: prima si mettono tutti in posa, poi si disegnano dal piu' lontano al piu' vicino
        for (auto& f : figure) f.second.usata = false;
        palco.Inizia(); using namespace bestie; messaDemo.k = -1;
        struct Pezzo { float y; int chi; Messa m; Vector2 terra; float ombra; }; std::vector<Pezzo> ordine; Messa mE; Vector2 pE = Dove(eroe); float U = W * 1.16f; bool eroeCade = fase == CADE;
        if (fase == DEMO) {
            int st[6], fatti; Salto s; std::string a, b; DemoStato(tFase, st, fatti, s, a, b); float Wv = W, Yv = Y0; W = 115; Y0 = 420; Vector2 p; bool terra = true;
            if (fatti == 0) { p = Pos(0, 0); p.y -= (1 - std::min(1.0f, tFase / 0.5f)) * 500; terra = false; } else { p = Dove(s); terra = s.Fermo(); }
            giroEroe = !s.Fermo() && s.r1 < s.r0 ? 218.0f : 38.0f; messaDemo = MettiEroe(p, 113, terra, FERMO, 0, dt); W = Wv; Y0 = Yv;
        } else if (fase == ENTRA) { pE = Pos(0, 0); pE.y -= (1 - std::min(1.0f, tFase / 0.9f)) * 900; mE = MettiEroe(pE, U, false, FERMO, 0, dt); }
        else if (fase == NUVOLA && nuvolaAttiva >= 0) {
            Vector2 a = PosNuvola(nuvole[nuvolaAttiva]), b = Pos(0, 0); b.y -= W * 1.6f; float t = std::min(1.0f, tFase / 1.8f), e = t * t * (3 - 2 * t);
            pE = { a.x + (b.x - a.x) * e, a.y + (b.y - a.y) * e - std::sin(t * PI_F) * 120 }; giroEroe = a.x < 960 ? 38.0f : 142.0f; if (tFase > 1.8f) pE = { b.x, b.y + (tFase - 1.8f) / 0.4f * W * 1.6f };
            mE = MettiEroe(pE, U, tFase <= 1.8f, tFase <= 1.8f ? bestie::FESTA : FERMO, tFase, dt);
        } else {
            if (eroeCade) pE = cadeP;
            Azione az = fase == COLPITO ? bestie::COLPITO : fase == FESTA ? bestie::FESTA : eroeCade ? PRESO : blocco == 2 ? STORDITO : FERMO; Color ti = WHITE; float mi = 0;
            if (blocco == 1) { ti = Hex(0x9ad8ff); mi = 0.38f; } if (blocco == 2) { ti = Hex(0x9ac0ff); mi = 0.25f + 0.25f * std::sin(tempo * 40); } if (fase == COLPITO && causa == 1) { ti = Hex(0x181010); mi = std::min(0.85f, tFase * 1.6f); }
            if (Valida(eroe.r1, eroe.c1) && eroe.Fermo() && !eroeCade) pE.y += molla[Idx(eroe.r1, eroe.c1)];
            if (fase == FESTA) pE.y -= W * 0.25f * std::fabs(std::sin(tFase * 6));
            if (fase == COLPITO && causa == 0) pE.y -= W * 0.35f * std::sin(std::min(1.0f, tFase / 0.5f) * PI_F);
            mE = MettiEroe(pE, U, eroe.Fermo() && !eroeCade && fase != FESTA, az, tFase, blocco == 1 ? 0 : dt, ti, mi);
            if (tInvuln > 0 && ((int)(tempo * 12) % 2)) mE.alfa = 0.45f;
        }
        if (fase != DEMO) ordine.push_back({ Terra(eroe).y, -1, mE, Terra(eroe), W * 0.27f });
        for (size_t k = 0; k < nemici.size(); k++) {
            Nemico& n = nemici[k]; Vector2 p = n.cade ? n.fp : Dove(n.s); if (!n.cade) p.y -= n.yEntra; if (n.comp == 4 && !n.cade) p.y = Terra(n.s).y - n.yEntra; if (n.uovo && n.tSchiusa > 0) p.x += std::sin(n.tSchiusa * 50) * 4;
            if (!n.cade && n.s.Fermo() && n.yEntra == 0 && Valida(n.s.r1, n.s.c1)) p.y += molla[Idx(n.s.r1, n.s.c1)];
            if (n.comp == 3 && !n.cade) p.y -= 4 + 4 * std::sin(n.t * 7);
            ordine.push_back({ Terra(n.s).y + 1, (int)k, MettiNemico((int)k, n, p, dt), Terra(n.s), n.yEntra < 0 ? 0.0f : W * 0.24f });
        }
        palco.Recita(tempo); for (auto f = figure.begin(); f != figure.end();) if (!f->second.usata && f->first != 0) f = figure.erase(f); else ++f;
        std::sort(ordine.begin(), ordine.end(), [](const Pezzo& a, const Pezzo& b) { return a.y < b.y; });
        // --- il paesaggio
        if (!DisegnaSfondo(Liv(), 0)) fondale.Disegna(tempo, { (pE.x - 960) / 960 * 0.6f, (pE.y - 540) / 900 * 0.5f }, 0.30f);
        if (lampoCielo > 0) DrawRectangle(0, 0, 1920, 1080, Hex(0xd8e6ff, (unsigned char)(150 * lampoCielo)));
        Vector2 scossa = { 0, 0 }; if (tScosse > 0) scossa = { Vis(-8, 8), Vis(-8, 8) };
        rlPushMatrix(); rlTranslatef(scossa.x, scossa.y, 0);
        auto Uno = [&](Pezzo& o) {
            if (o.chi < 0) {
                bool ok = ProprioEroe(o.m.p, fase == COLPITO || eroeCade ? "colpito|fermo" : eroe.Fermo() ? "fermo" : "salto|fermo", ConAlfa(WHITE, o.m.alfa)); if (!ok) Posa(o.m);
                if (fase == COLPITO && causa == 1) Fiamme(o.m.p, W * 0.24f, W * 0.7f, std::max(0.0f, 1.2f - tFase), 18);
                if (blocco && fase == GIOCA) DisegnaBlocco(blocco, tBlocco, o.m.p, W * 1.12f);
                return;
            }
            Nemico& n = nemici[o.chi]; float al = W * 0.8f; const json& j = NemJ(n.tipo);
            if (n.comp == 3) { BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, { o.m.p.x, o.m.p.y - W * 0.25f }, W * 0.6f, Hex(0xffc030, (unsigned char)(100 + 40 * std::sin(n.t * 5)))); EndBlendMode(); }
            if (!DisegnaGrafica(j, { o.m.p.x, o.m.p.y - al / 2 }, al, n.s.Fermo() ? "fermo" : "salto|fermo", n.t, n.dir < 0, tGelo > 0 ? Hex(0xa0d8ff) : WHITE)) Posa(o.m);
            if (n.brucia > 0) Fiamme(o.m.p, W * 0.22f, W * 0.6f, std::min(1.0f, n.brucia * 2), 16);
            if (n.blocco && !n.cade) DisegnaBlocco(n.blocco, n.tBlocco, o.m.p, W * 0.86f); else if (tGelo > 0 && !n.cade) DisegnaBlocco(1, tGelo + 1, o.m.p, W * 0.80f);
        };
        // chi cade dietro la piramide
        for (auto& o : ordine) if ((o.chi < 0 && eroeCade && cadeDietro) || (o.chi >= 0 && nemici[o.chi].cade && nemici[o.chi].dietro)) Uno(o);
        // la piramide, dall'alto in basso: le file davanti coprono quelle dietro
        bool festa = fase == FESTA;
        for (int r = 0; r < righe; r++) for (int c = 0; c <= r; c++) { int i = Idx(r, c), stato = cubo[i]; if (festa) stato = ((int)(tFase * 8) + r + c) % 2 ? 2 : 3; DisegnaCubo(r, c, stato, 1, lampo[i]); }
        for (size_t k = 0; k < nuvole.size(); k++) if (!nuvole[k].usata) DisegnaNuvola(PosNuvola(nuvole[k]), tempo + k * 2.0f);
        // gli elementi e i personaggi si alternano per fila, cosi' le fiamme davanti coprono chi sta dietro
        size_t q = 0;
        for (int r = 0; r <= righe; r++) {
            for (auto& e : elementi) if (e.r == r) { Vector2 p = Pos((float)e.r, (float)e.c); p.y += molla[Idx(e.r, e.c)]; if (e.tipo == FUOCO) DisegnaElemento(e, p); else if (e.tipo != TERREMOTO) DisegnaElemento(e, p); }
            float lim = Pos((float)r, 0).y + W * 0.38f;
            for (; q < ordine.size() && (ordine[q].y < lim || r == righe); q++) {
                Pezzo& o = ordine[q]; bool cade = o.chi < 0 ? eroeCade : nemici[o.chi].cade; if (cade) continue;
                if (o.chi < 0 && fase == NUVOLA) continue;
                float su = std::max(0.0f, o.terra.y - o.m.p.y), k = std::max(0.25f, 1 - su / (W * 3)); if (o.ombra > 0 && (o.chi >= 0 || fase != NUVOLA)) amb::Macchia(0, { o.terra.x, o.terra.y + 2 }, o.ombra * k * 0.62f, Hex(0x000000, (unsigned char)(150 * k)), 0, 1.7f);
                Uno(o);
            }
        }
        for (auto& o : ordine) {
            if (o.chi < 0 && fase == NUVOLA) { if (tFase <= 1.8f) { DisegnaNuvola({ pE.x, pE.y }, tempo, 1.05f); if (Vis(0, 1) < 0.5f) Soffia(1, { pE.x, pE.y + W * 0.2f }, 1, 40, W * 0.14f, 0.8f, Hex(0xffffff, 120)); } Uno(o); }
            if ((o.chi < 0 && eroeCade && !cadeDietro) || (o.chi >= 0 && nemici[o.chi].cade && !nemici[o.chi].dietro)) Uno(o);
        }
        DisegnaCielo_(); DisegnaSbuffi();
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
        std::string chi = altroPunteggio >= 0 ? (giocatore == 0 ? "GIOCATORE 1" : "GIOCATORE 2") : TestoDi(Gen(), "nome", "Barrito");
        Scritta(chi, 40, 26, 26, Hex(0x9ad8ff), -1);
        Scritta(std::to_string(punteggio), 40, 64, 44, WHITE, -1);
        if (altroPunteggio >= 0) Scritta("altro: " + std::to_string(altroPunteggio), 300, 66, 24, ConAlfa(WHITE, 0.6f), -1);
        Scritta("LIVELLO " + std::to_string(livello + 1) + " / " + std::to_string(NLivelli()), 960, 28, 30, Hex(0xffe066), 0);
        Scritta(NomeLivello(livello), 960, 66, 30, WHITE, 0);
        Scritta("RECORD " + std::to_string(std::max(record, punteggio)), 1880, 26, 26, Hex(0xffb0d0), 1);
        // vite
        for (int i = 0; i < std::min(vite - 1, 8); i++) if (tVita.id) DrawTexturePro(tVita, { 0, 0, (float)tVita.width, (float)tVita.height }, { 1826 - i * 50.0f, 34, 62, 62 }, { 0, 0 }, 0, WHITE);
        // il colore da raggiungere (con la regola)
        float x = 560, y = 40;
        Scritta("COLORA:", x - 150, 40, 26, ConAlfa(WHITE, 0.8f), -1);
        int reg = Regola();
        std::vector<int> seq = reg == 1 || reg == 3 ? std::vector<int>{ 0, 1, 2 } : std::vector<int>{ 0, 2 };
        for (size_t k = 0; k < seq.size(); k++) {
            cubi[seq[k]].Disegna({ x + k * 70.0f, y - 8 }, 46);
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
        if (!j.is_object() || !j.contains("livello")) { errore = "dati della piramide non validi"; return false; }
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
