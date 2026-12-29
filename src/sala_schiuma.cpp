// GEMELLI SCHIUMA - Favilla e Brezza, i draghetti gemelli delle bolle (genere "bolle e stanze", 1986).
// Gioco originale di Mario Petramale - Elvantis.
//
// Dieci mondi, cento livelli. Le creature del Re Cenere hanno rubato la frutta ai draghetti. Favilla (e la gemella Brezza,
// che da' una mano da sola oppure e' il giocatore 2) soffia bolle: una bolla appena soffiata chiude dentro la creatura che tocca.
// Toccando la bolla piena la si fa scoppiare: la creatura vola via e diventa frutta, che cade, rotola e rimbalza davvero.
// Ogni dieci livelli c'e' un mostro da battere a colpi di bolle.
//
// Come ragionano le creature: conoscono la mappa (un grafo di cammini, cadute e salti), vedono e sentono, ricordano dove hanno
// visto il drago, si dividono i compiti (chi insegue, chi aggira, chi sorveglia, chi libera i compagni dalle bolle),
// schivano le bolle, prendono la mira in anticipo. Ogni attacco si annuncia, cosi' si puo' sempre schivare.
#include "arcade_sala.h"
#include "ambiente.h"
#include "bestiario.h"
#include "cose.h"
#include "fisica2d.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum Specie { ROSPO, PIPISTRELLO, SCARABEO, RICCIO, GOBLIN, SPETTRO, SPECIE };
enum Umore { PATTUGLIA, ALLERTA, CACCIA, CERCA, PREPARA, ATTACCA, STORDITO, SOCCORRE };
enum Magia { NIENTE, FULMINE, FUOCO, ACQUA };

struct Bolla { Vector2 p{}, v{}; float t = 0; int stato = 0; int tipo = -1; int chi = 0; bool arrabbiato = false, via = false; int id = 0, magia = 0; float molle = 0, vMolle = 0, giro = 0, corsa = 1; };   // stato 0 soffiata, 1 vola, 2 piena
struct Creatura {
    int tipo = 0, id = 0, ruolo = 0; float x = 0, y = 0, vx = 0, vy = 0; bool aTerra = false, arrabbiato = false, via = false; int dir = 1;
    int umore = PATTUGLIA; float tUmore = 0, tAttacco = 1, tVia = 0, tFermo = 1.4f, tSegno = 0; char segno = 0;
    Vector2 ricordo{ 0, 0 }; float memoria = 0; int meta = -1, passo = -1; char modo = 0; int schivata = -1; float mx = 0, my = 0;
};
struct Drago {
    float x = 200, y = 1000, vx = 0, vy = 0; bool aTerra = true; int vista = 1; float tSoffia = 0, tOrlo = 0, tPrenota = 0, tBotta = 0, tInv = 0; int aria = -1; bool c = true;
};
struct Lanciata { int tipo; int id; Vector2 p, v; float t = 0; int punti = 0; bool via = false; };    // creatura che vola via dopo lo scoppio
struct Frutto { int corpo, cosa, punti; float t = 0; bool via = false; };
struct Colpo { Vector2 p, v; int tipo; float t = 0, r = 16; bool via = false; };       // 0 pietra, 1 acido, 2 fuoco, 3 onda d'urto, 4 gelo, 5 foglia di vento
struct Forza { int tipo; Vector2 p, v; float t = 0; bool aTerra = false, via = false; int dir = 1; std::vector<Vector2> scia; };   // magie liberate
struct Mostro {
    int tipo = 0; float x = 960, y = 1000, vx = 0, vy = 0, e = 0, eMax = 1, tFase = 1.5f, tLampo = 0, tStor = 0, tServi = 6; int fase = 0, dir = -1, mossa = 0, colpi = 0, serie = 0; bool aTerra = true, vivo = false, morto = false; Vector2 meta{ 960, 400 };
};
struct Nodo { int c, r; };
struct Arco { int a; float costo; char modo; };                // modo 'c' cammina, 'g' giu' dal bordo, 's' salta

const char* NOMI_N[SPECIE] = { "Rospo", "Pipistrello", "Scarabeo", "Riccio", "Goblin", "Spettro" };
const char* COL_N[SPECIE] = { "#5c582e", "#462e26", "#144a3a", "#543e2c", "#626c46", "#6082a8" };
const float SCALA_N[SPECIE] = { 168, 128, 186, 186, 106, 160 };
const char* NOMI_M[10] = { "Re Gracidone", "Lingua di Veleno", "Ala Nera", "Corazza degli Abissi", "Il Gran Razziatore", "Il Mastino di Ferro", "La Viverna dei Venti", "La Dama della Nebbia", "L'Istrice Bianco", "Re Cenere" };
const char* COL_M[10] = { "#4a5626", "#2e8230", "#3a2430", "#1c4478", "#6e5a3c", "#54585f", "#3c7a5a", "#7a6ab0", "#c8d2dc", "#2a2024" };
const float SCALA_M[10] = { 560, 600, 300, 620, 270, 330, 270, 330, 600, 290 };
// come combatte: 0 salta e fa tremare il suolo, 1 vola e si tuffa, 2 carica a testa bassa, 3 lancia da lontano
const int STILE_M[10] = { 0, 0, 1, 2, 3, 0, 1, 1, 2, 1 };
const int COLPO_M[10] = { 3, 1, 5, 1, 0, 2, 5, 4, 4, 2 };

// Le piante: meta' sinistra (14 colonne), poi si specchia. Righe 3, 6, 9, 12 (il pavimento e' la 15).
const char* PIANTE[20][4] = {
    { "..######......", "########......", "....########..", "..######...###" }, { "....######....", "##....####..##", "..########....", "######....####" },
    { "########..####", "....####......", "######....####", "....########.." }, { "......########", "..######......", "########..####", "....######...." },
    { "..####..####..", "######......##", "....######....", "########..####" }, { "####......####", "..##########..", "####......####", "..########...." },
    { ".........#####", "...######.....", "######........", "...######..###" }, { "######........", "...#######....", ".......#######", "..######......" },
    { "..##########..", "####......####", "..######......", "......########" }, { "####..####..##", "....####..####", "####..####....", "....####..####" },
    { "....##########", "####..........", "....######..##", "####....######" }, { "######..######", "......####....", "..######..####", "######........" },
    { "..............", "....########..", "########..####", "..####..####.." }, { "..###..###..##", "######...#####", "...#####......", "####....######" },
    { "#####....#####", "...#######....", "#####....#####", "...#######...." }, { "......####....", "..######..####", "######......##", "..########...." },
    { "########......", "......########", "########......", "......########" }, { "...####...####", ".####...####..", "####...####...", "...####...####" },
    { "....####......", "..########....", "############..", "....######..##" }, { "######....####", "##..######....", "....######..##", "######....####" } };

class Schiuma : public Sala {
public:
    const char* Nome() const override { return "schiuma"; }
    std::string Titolo() const override { return "Gemelli Schiuma"; }
    std::string NomeEroe() const override { return giocatore == 1 ? "Brezza" : "Favilla"; }
    const char* Missione() const override { return "Chiudi le creature nelle bolle e falle diventare frutta!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: corri. Su, Z / X / B: salta (le piattaforme si attraversano da sotto)",
                 "Spazio / A / clic: soffia una bolla. Una bolla appena soffiata chiude dentro la creatura",
                 "Tocca la bolla piena: scoppia e la creatura diventa frutta. Tante bolle insieme = frutta che vale di piu'",
                 "Tieni premuto il salto per rimbalzare sulle bolle. Le bolle con fulmine, fuoco e acqua sono armi",
                 "Ogni dieci livelli c'e' un mostro: colpiscilo con le bolle. Non perdere tempo, o arriva lo Spettro!" };
    }
    json GeneralePredefinito() const override {
        return { { "scaglie1", "#d05420" }, { "scaglie2", "#267aa0" }, { "gemello", 1 }, { "velocitaEroe", 390 }, { "salto", 1150 }, { "puntiFrutto", 500 }, { "puntiBolla", 10 }, { "puntiMostro", 10000 }, { "furbizia", 100 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scaglie1", "Scaglie di Favilla (giocatore 1)"), Cn("scaglie2", "Scaglie di Brezza (giocatore 2)"), Sc("gemello", "Il gemello gioca insieme a te (lo muove il computer)", { "No", "Si'" }),
                             N("velocitaEroe", "Velocita' (pixel al secondo)", 150, 700, 5), N("salto", "Forza del salto", 1000, 1600, 10),
                             N("furbizia", "Intelligenza delle creature (%)", 0, 200, 5), N("puntiFrutto", "Punti del primo frutto (poi doppi a catena)", 0, 5000, 10),
                             N("puntiBolla", "Punti di una bolla vuota scoppiata", 0, 500, 1), N("puntiMostro", "Punti per un mostro battuto", 0, 100000, 500) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        static const char* nomi[100] = {
            "Le Prime Bolle", "Fra le Ninfee", "Il Canneto", "Radici nell'Acqua", "Il Ponte di Muschio", "Libellule", "La Riva dei Rospi", "Acqua Ferma", "Il Tronco Cavo", "Re Gracidone",
            "Il Bosco che Gocciola", "Felci Giganti", "Il Salto dell'Acqua", "Rami Intrecciati", "La Tana dei Ricci", "Pioggia sulle Foglie", "Il Vecchio Mulattiere", "La Radura", "Dietro la Cascata", "Lingua di Veleno",
            "La Bocca della Grotta", "Cristalli", "Il Lago Nero", "Eco", "Stalattiti", "Il Pozzo dei Pipistrelli", "Luce Azzurra", "La Gola Stretta", "Il Cuore della Montagna", "Ala Nera",
            "Tra i Coralli", "Il Relitto", "Bassa Marea", "Il Giardino di Alghe", "Correnti", "La Conchiglia Rotta", "Banco d'Argento", "La Fossa", "Il Forte Sommerso", "Corazza degli Abissi",
            "Il Primo Mulino", "Vento nel Grano", "La Macina", "Tetti di Paglia", "Il Granaio", "Le Pale al Tramonto", "La Strada dei Carri", "Il Covo dei Goblin", "La Lunga Ombra", "Il Gran Razziatore",
            "I Cancelli di Ferro", "Ingranaggi", "La Colata", "Il Maglio", "Tubi Roventi", "La Caldaia", "Catene", "Scintille", "La Sala delle Presse", "Il Mastino di Ferro",
            "Sopra le Nuvole", "L'Isola Piccola", "Il Ponte di Vento", "Alberi nel Cielo", "La Cascata Capovolta", "Correnti Calde", "Il Nido", "L'Arco di Pietra", "L'Ultima Isola", "La Viverna dei Venti",
            "Il Giardino di Notte", "Lucciole", "Le Statue", "Il Roseto", "La Fontana Muta", "Il Labirinto di Siepi", "Lanterne", "Il Viale dei Cipressi", "Mezzanotte", "La Dama della Nebbia",
            "Il Passo Ghiacciato", "Neve Fresca", "Il Crepaccio", "La Grotta di Vetro", "Vento Bianco", "Il Lago Gelato", "Ghiaccioli", "Le Tracce", "La Cima", "L'Istrice Bianco",
            "Il Ponte Levatoio", "La Sala d'Armi", "Le Segrete", "La Torre Storta", "Il Corridoio dei Ritratti", "La Biblioteca Bruciata", "Il Banchetto", "La Scala a Chiocciola", "La Porta del Trono", "Re Cenere" };
        // le creature preferite di ogni mondo: rospi, pipistrelli, scarabei, ricci, goblin
        static const int gusto[10][5] = { { 4, 0, 1, 1, 0 }, { 2, 1, 0, 3, 0 }, { 1, 4, 1, 0, 0 }, { 2, 1, 3, 0, 0 }, { 0, 1, 0, 1, 4 }, { 0, 1, 3, 1, 2 }, { 0, 3, 0, 1, 2 }, { 2, 2, 1, 1, 1 }, { 1, 1, 0, 4, 1 }, { 1, 2, 2, 2, 2 } };
        const char* chi[5] = { "rospi", "pipistrelli", "scarabei", "ricci", "goblin" };
        for (int k = 0; k < 100; k++) {
            int w = k / 10, j = k % 10; bool mostro = j == 9;
            json l = { { "nome", nomi[k] }, { "luogo", w }, { "disegno", mostro ? 0 : 1 + (k * 7 + w * 3) % 20 }, { "mostro", mostro ? w + 1 : 0 }, { "energia", 16 + 3 * w },
                       { "magie", k < 3 ? 0 : mostro ? 4 : j % 4 == 3 ? 4 : 1 + (k / 2) % 3 }, { "fretta", std::max(28, 50 - k / 5) }, { "tenuta", std::max(4.5, 9.0 - 0.05 * k) }, { "corrente", mostro ? 0 : (k % 3) - 1 },
                       { "tinta", "#808080" }, { "pianta", 0 }, { "velocita", 0.88 + 0.0052 * k }, { "bonus", mostro ? 5000 + 1000 * w : 1000 + 50 * k } };
            int n[5] = { 0, 0, 0, 0, 0 };
            if (!mostro) { int tot = std::min(8, 3 + (j >= 4) + k / 22), som = 0; for (int v : gusto[w]) som += v; for (int i = 0; i < tot; i++) { int q = (i * 5 + j * 3 + w) % som, t = 0; while (q >= gusto[w][t]) q -= gusto[w][t++]; if (k == 0) t = ROSPO; n[t]++; } }
            for (int t = 0; t < 5; t++) l[chi[t]] = n[t];
            a.push_back(l);
        }
        return a;
    }
    json CampiLivello() const override {
        json lu = Sc("luogo", "Mondo (scenario 3D, terreno e luci)", { "Stagno", "Bosco della cascata", "Grotta", "Mare", "Mulini", "Fonderia", "Isole nel cielo", "Giardino di notte", "Ghiaccio", "Castello" });
        json mo = Sc("mostro", "Mostro del livello", { "Nessuno", NOMI_M[0], NOMI_M[1], NOMI_M[2], NOMI_M[3], NOMI_M[4], NOMI_M[5], NOMI_M[6], NOMI_M[7], NOMI_M[8], NOMI_M[9] });
        return json::array({ lu, N("disegno", "Disegno delle piattaforme (1-20, 0 = a caso)", 0, 20, 1), N("rospi", "Rospi", 0, 8, 1), N("pipistrelli", "Pipistrelli", 0, 8, 1), N("scarabei", "Scarabei", 0, 8, 1), N("ricci", "Ricci", 0, 8, 1), N("goblin", "Goblin", 0, 8, 1),
                             mo, N("energia", "Energia del mostro (bolle per batterlo)", 3, 200, 1), Sc("magie", "Bolle magiche", { "Nessuna", "Fulmine", "Fuoco", "Acqua", "Tutte" }),
                             N("fretta", "Secondi prima della fretta (poi lo Spettro)", 10, 180, 1), N("tenuta", "Secondi che una bolla tiene la creatura", 2, 15, 0.5, "%.1f"),
                             N("corrente", "Dove salgono le bolle (-1 sinistra, 0 centro, 1 destra)", -1, 1, 1), Cn("tinta", "Tinta delle piattaforme (grigio = naturale)"), N("pianta", "Pianta fissa (0 = varia a ogni partita)", 0, 9999, 1) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        json campi = json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5) });
        schema.push_back(Categoria("nemici", "Creature", true, "Il rospo balza addosso, il pipistrello si tuffa, lo scarabeo sputa acido, il riccio carica appallottolato, il goblin tira pietre; lo spettro arriva quando c'e' fretta e non si ferma.", campi, SPECIE, SPECIE, "Creatura"));
        schema.push_back(Categoria("mostri", "Mostri", true, "I dieci mostri: si scelgono nel campo 'Mostro del livello'. L'energia si regola nel livello.", campi, 10, 10, "Mostro"));
        json s = json::array(), m = json::array();
        for (int k = 0; k < SPECIE; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 } });
        for (int k = 0; k < 10; k++) m.push_back({ { "nome", NOMI_M[k] }, { "colore", COL_M[k] }, { "velocita", 100 } });
        pred["nemici"] = s; pred["mostri"] = m;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gs_bolla", "Bolla soffiata" }, { "gs_cattura", "Creatura nella bolla" }, { "gs_scoppio", "Bolla scoppiata" }, { "gs_frutto", "Frutto preso" },
                 { "gs_salto", "Salto" }, { "gs_rimbalzo", "Rimbalzo su una bolla" }, { "gs_fretta", "Sbrigati!" }, { "gs_spugnone", "Arriva lo Spettro" }, { "gs_sasso", "Colpo delle creature" },
                 { "gs_visto", "La creatura ti ha visto" }, { "gs_ruggito", "Ruggito del mostro" }, { "gs_tonfo", "Tonfo a terra" }, { "gs_colpito", "Mostro colpito" }, { "gs_fulmine", "Bolla fulmine" }, { "gs_fuoco", "Fiamme" }, { "gs_acqua", "Ondata" }, { "gs_potere", "Ampolla presa" }, { "gs_tocco", "Frutto che rimbalza" } };
    }
    void CreaSuoni() override {
        CreaSuono("gs_bolla", 0.20f, [](float t) { return (0.13f * Onda(3, (260 + 900 * t) * t) + 0.10f * Rumore() * (1 - t * 5)) * Inviluppo(t, 0.01f, 0.20f, 1.6f); });
        CreaSuono("gs_cattura", 0.4f, [](float t) { return 0.20f * Onda(3, (620 + 260 * std::sin(t * 46)) * t) * Inviluppo(t, 0.01f, 0.4f, 1.4f); });
        CreaSuono("gs_scoppio", 0.16f, [](float t) { return 0.26f * Rumore() * Inviluppo(t, 0, 0.05f, 2) + 0.20f * Onda(3, (900 + 2600 * t) * t) * Inviluppo(t, 0, 0.14f, 2.2f); });
        CreaSuono("gs_frutto", 0.32f, [](float t) { return (0.16f * Onda(3, (t < 0.08f ? 1175 : 1760) * t) + 0.06f * Onda(3, (t < 0.08f ? 2350 : 3520) * t)) * Inviluppo(t, 0, 0.32f, 1.5f); });
        CreaSuono("gs_salto", 0.22f, [](float t) { return (0.12f * Onda(3, (240 + 620 * t) * t) + 0.05f * Rumore()) * Inviluppo(t, 0, 0.22f, 1.5f); });
        CreaSuono("gs_rimbalzo", 0.30f, [](float t) { return 0.2f * Onda(3, (300 + 120 * std::sin(t * 60) + 900 * t) * t) * Inviluppo(t, 0, 0.30f, 1.3f); });
        CreaSuono("gs_fretta", 0.9f, [](float t) { return 0.16f * Onda(1, ((int)(t * 8) % 2 ? 880 : 1175) * t) * Inviluppo(t, 0, 0.9f, 1.1f); });
        CreaSuono("gs_spugnone", 1.4f, [](float t) { return (0.16f * Onda(3, (190 + 50 * std::sin(t * 7)) * t) + 0.10f * Onda(3, (285 + 70 * std::sin(t * 5)) * t) + 0.04f * Rumore()) * Inviluppo(t, 0.3f, 1.4f, 1.1f); });
        CreaSuono("gs_sasso", 0.16f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0.02f, 0.16f, 2) + 0.1f * Onda(1, (300 - 900 * t) * t) * Inviluppo(t, 0, 0.16f, 2); });
        CreaSuono("gs_visto", 0.18f, [](float t) { return 0.13f * Onda(1, (t < 0.06f ? 520 : 780) * t) * Inviluppo(t, 0, 0.18f, 1.4f); });
        CreaSuono("gs_ruggito", 1.3f, [](float t) { float f = 74 + 26 * std::sin(t * 3) + 10 * std::sin(t * 71); return (0.24f * Onda(2, f * t) + 0.14f * Onda(1, f * 1.51f * t) + 0.12f * Rumore() * (0.5f + 0.5f * std::sin(t * 190))) * Inviluppo(t, 0.12f, 1.3f, 1.2f); });
        CreaSuono("gs_tonfo", 0.45f, [](float t) { return 0.42f * Onda(3, (92 - 90 * t) * t) * Inviluppo(t, 0, 0.45f, 2) + 0.14f * Rumore() * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("gs_colpito", 0.25f, [](float t) { return 0.22f * Onda(2, (240 - 420 * t) * t) * Inviluppo(t, 0, 0.25f, 1.8f) + 0.16f * Rumore() * Inviluppo(t, 0, 0.07f, 2); });
        CreaSuono("gs_fulmine", 0.6f, [](float t) { return 0.32f * Rumore() * (0.4f + 0.6f * (std::sin(t * 210) > 0)) * Inviluppo(t, 0, 0.6f, 2.4f) + 0.16f * Onda(2, 58 * t) * Inviluppo(t, 0, 0.6f, 1.6f); });
        CreaSuono("gs_fuoco", 0.8f, [](float t) { return 0.20f * Rumore() * (0.6f + 0.4f * std::sin(t * 37)) * Inviluppo(t, 0.08f, 0.8f, 1.4f); });
        CreaSuono("gs_acqua", 0.9f, [](float t) { return (0.16f * Rumore() * (0.5f + 0.5f * std::sin(t * 23)) + 0.07f * Onda(3, (320 + 120 * std::sin(t * 31)) * t)) * Inviluppo(t, 0.1f, 0.9f, 1.3f); });
        CreaSuono("gs_potere", 0.6f, [](float t) { int n = (int)(t * 12); const float f[8] = { 523, 659, 784, 1047, 1319, 1568, 2093, 2093 }; return 0.16f * Onda(3, f[std::min(7, n)] * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("gs_tocco", 0.08f, [](float t) { return 0.12f * Onda(3, (260 - 900 * t) * t) * Inviluppo(t, 0, 0.08f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Schiuma - Tema", 150, 8, "C5:1 E5:1 G5:1 C6:1 B5:1 G5:1 A5:2 F5:1 A5:1 C6:1 A5:1 G5:2 E5:2 D5:1 F5:1 A5:1 F5:1 E5:1 G5:1 C6:1 G5:1 C5:4",
                    "C4:1 E4:1 F4:1 E4:1 D4:1 G4:1 E4:1 C4:1", "C2:1 C3:1 F2:1 C3:1 D2:1 G2:1 C2:1 C3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Schiuma - Il ruscello", 164, 8, "G5:1 A5:1 B5:1 D6:1 B5:1 A5:1 G5:2 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 E5:2 G5:1 B5:1 D6:1 E6:1 D6:1 B5:1 A5:1 B5:1 G5:4",
                    "G4:1 B4:1 C4:1 E4:1 A3:1 C4:1 D4:1 F#4:1", "G2:1 G3:1 C2:1 C3:1 A1:1 A2:1 D2:1 D3:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Schiuma - Bolle di notte", 126, 8, "A4:2 C5:1 E5:1 D5:2 C5:1 B4:1 C5:1 E5:1 A5:2 G5:2 E5:1 F5:1 E5:1 C5:1 D5:1 B4:1 G4:1 B4:1 A4:4",
                    "A3:2 F3:2 C4:2 G3:2 A3:2 D4:2 E4:2 E4:2", "A1:1 E2:1 F1:1 C2:1 C2:1 G2:1 G1:1 D2:1", "K.h.S.h.K.h.S.hh"),
            Componi("Schiuma - Sbrigati", 188, 8, "E5:1 G5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:1 D5:1 E5:1 G5:1 A5:2 C6:2 B5:1 A5:1 G5:1 E5:1 D5:1 E5:1 G5:1 B5:1 C6:4",
                    "C4:1 E4:1 A3:1 C4:1 F3:1 A3:1 G3:1 B3:1", "C2:1 C3:1 A1:1 A2:1 F1:1 F2:1 G1:1 G2:1", "KhhSKhhSKhhSKhSS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    static constexpr int L = 32, A = 16;
    static constexpr float C = 60, OY = HUD + 8, RB = 46, GR = 2600;
    static constexpr float SX = 2 * C, DX_ = (L - 2) * C, SUOLO = OY + (A - 1) * C;
    Griglia g;                             // 1 muro, 2 piattaforma, 3 soffitto
    std::vector<Nodo> nodi; std::vector<std::vector<Arco>> archi; std::vector<int> nodoDi;
    std::vector<Bolla> bolle; std::vector<Creatura> nemici; std::vector<Lanciata> lanciate; std::vector<Frutto> frutti; std::vector<Colpo> colpi; std::vector<Forza> forze;
    fis::Mondo mondo;
    Drago dr[2]; bool conGemello = false; Mostro mo; Vector2 pSpettro{ 960, 0 };
    float tLiv = 0, tFine = 0, tMagia = 6; bool fretta = false, spettro = false; int prossimoId = 100, g0 = 14, g1 = 17, poteri[3] = { 0, 0, 0 }, contaFrutti = 0;

    // ---------------- la stanza ----------------
    int Tile(int x, int y) const { return g.Get(x, y, 1); }
    static float Riga(int r) { return OY + r * C; }
    static float Col(int c) { return (c + 0.5f) * C; }
    bool Piatta(float x, int r) const { return Tile((int)std::floor(x / C), r) == 2; }
    bool Atterra(float x, float y0, float y1, float mezzo, float& yAt) const {
        for (int r = 1; r < A; r++) { float yt = Riga(r); if (y0 <= yt + 1 && y1 >= yt && (Piatta(x - mezzo, r) || Piatta(x + mezzo, r))) { yAt = yt; return true; } }
        return false;
    }
    bool SuPiano(float x, float y, float mezzo) const { float r = (y - OY) / C; int ri = (int)std::lround(r); return std::fabs(r - ri) < 0.02f && (Piatta(x - mezzo, ri) || Piatta(x + mezzo, ri)); }
    int NodoA(int c, int r) const { return c >= 0 && c < L && r >= 0 && r < A ? nodoDi[(size_t)r * L + c] : -1; }
    // il nodo dove si trova chi sta in (x, y): la sua casella, o quella dove cadra'
    int NodoSotto(float x, float y) const {
        int c = (int)std::floor(x / C), r0 = std::max(1, (int)std::floor((y - OY) / C + 0.3f));
        for (int d = 0; d < 4; d++) for (int s = -1; s <= 1; s += 2) { for (int r = r0; r < A; r++) { int n = NodoA(c + d * s, r); if (n >= 0) return n; } if (!d) break; }
        for (int r = 1; r < r0; r++) for (int d = -3; d <= 3; d++) { int n = NodoA(c + d, r); if (n >= 0) return n; }
        return nodi.empty() ? -1 : 0;
    }
    void CostruisciGrafo() {
        nodi.clear(); nodoDi.assign((size_t)L * A, -1);
        for (int r = 1; r < A; r++) for (int c = 2; c < L - 2; c++) if (Tile(c, r) == 2) { nodoDi[(size_t)r * L + c] = (int)nodi.size(); nodi.push_back({ c, r }); }
        archi.assign(nodi.size(), {});
        for (size_t i = 0; i < nodi.size(); i++) {
            int c = nodi[i].c, r = nodi[i].r;
            for (int s = -1; s <= 1; s += 2) {
                int v = NodoA(c + s, r); if (v >= 0) { archi[i].push_back({ v, 1, 'c' }); continue; }
                if (c + s < 2 || c + s > L - 3) continue;
                int k = 0; for (int q = r + 1; k < A; q++, k++) { int rr = q >= A ? q - A + 1 : q; int n = NodoA(c + s, rr); if (n >= 0) { archi[i].push_back({ n, 1.0f + 0.5f * k + (q >= A ? 3 : 0), 'g' }); break; } }   // cade (anche dal buco nel pavimento: rientra dall'alto)
                for (int d = 2; d <= 4; d++) for (int q = 0; q <= 2; q++) { int n = NodoA(c + s * d, r + q); if (n >= 0) archi[i].push_back({ n, d + 1.6f, 's' }); }
            }
            for (int su = 1; su <= 3; su++) for (int d = -2; d <= 2; d++) { int n = NodoA(c + d, r - su); if (n >= 0) archi[i].push_back({ n, 2.2f + 0.6f * su + std::abs(d) * 0.7f, 's' }); }
        }
    }
    // il primo arco del cammino piu' breve da 'da' ad 'a' (nullptr = arrivato o irraggiungibile)
    mutable std::vector<float> dist; mutable std::vector<int> primo;
    const Arco* Strada(int da, int a) const {
        if (da < 0 || a < 0 || da == a) return nullptr;
        dist.assign(nodi.size(), 1e9f); primo.assign(nodi.size(), -1);
        std::vector<std::pair<float, int>> coda{ { 0.0f, da } }; dist[da] = 0; auto meno = [](const std::pair<float, int>& p, const std::pair<float, int>& q) { return p > q; };
        while (!coda.empty()) {
            std::pop_heap(coda.begin(), coda.end(), meno); auto t = coda.back(); coda.pop_back(); if (t.first > dist[t.second]) continue; if (t.second == a) break;
            for (size_t k = 0; k < archi[t.second].size(); k++) { const Arco& e = archi[t.second][k]; float n = t.first + e.costo; if (n < dist[e.a]) { dist[e.a] = n; primo[e.a] = t.second == da ? (int)k : primo[t.second]; coda.push_back({ n, e.a }); std::push_heap(coda.begin(), coda.end(), meno); } }
        }
        return primo[a] < 0 ? nullptr : &archi[da][primo[a]];
    }
    void IniziaLivello() override {
        int pianta = IntDi(Liv(), "pianta", 0); Caso r; r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 5 : seme * 7919 + (uint64_t)livello * 131 + 23);
        int mostro = IntDi(Liv(), "mostro", 0), dis = IntDi(Liv(), "disegno", 0);
        g.Crea(L, A, 0);
        for (int y = 0; y < A; y++) g.At(0, y) = g.At(1, y) = g.At(L - 2, y) = g.At(L - 1, y) = 1;
        bool buco = !mostro && r.P(0.7f);
        for (int x = 2; x < L - 2; x++) { bool b = buco && x >= g0 && x <= g1; g.At(x, A - 1) = b ? 0 : 2; g.At(x, 0) = b ? 0 : 3; }
        if (mostro) {      // l'arena: mensole ai lati e una in mezzo, spazio per il mostro
            for (int x = 2; x < 7; x++) g.At(x, 12) = g.At(L - 1 - x, 12) = 2;
            for (int x = 5; x < 10; x++) g.At(x, 9) = g.At(L - 1 - x, 9) = 2;
            for (int x = 12; x < 16; x++) g.At(x, 9 - (mostro % 2) * 3) = g.At(L - 1 - x, 9 - (mostro % 2) * 3) = 2;
        } else {
            int d = dis > 0 ? (dis - 1) % 20 : r.I(0, 19); bool gira = r.P(0.35f);
            for (int q = 0; q < 4; q++) {
                std::string s = PIANTE[d][gira ? (q + 1) % 4 : q]; int ri = 3 + 3 * q;
                if (r.P(0.5f)) { std::string t = s; for (int x = 1; x < 13; x++) if (s[x] != s[x + 1] && r.P(0.4f)) t[x] = t[x + 1] = r.P(0.5f) ? '#' : '.'; s = t; }
                for (int x = 0; x < 14; x++) if (s[x] == '#') g.At(2 + x, ri) = g.At(L - 3 - x, ri) = 2;
            }
        }
        CostruisciGrafo();
        // le piattaforme che non si raggiungono dal pavimento si tolgono
        { std::vector<char> v(nodi.size(), 0); std::vector<int> q{ NodoA(4, A - 1) }; v[q[0]] = 1; while (!q.empty()) { int n = q.back(); q.pop_back(); for (auto& e : archi[n]) if (!v[e.a]) { v[e.a] = 1; q.push_back(e.a); } } bool tolto = false; for (size_t i = 0; i < nodi.size(); i++) if (!v[i]) { g.At(nodi[i].c, nodi[i].r) = 0; tolto = true; } if (tolto) CostruisciGrafo(); }
        // la fisica della frutta usa le stesse piattaforme
        mondo.Svuota(); mondo.gravita = { 0, 1900 }; std::vector<Rectangle> te; std::vector<char> una;
        for (int y = 1; y < A; y++) for (int x = 2; x < L - 2;) { if (g.At(x, y) != 2) { x++; continue; } int x0 = x; while (x < L - 2 && g.At(x, y) == 2) x++; te.push_back({ x0 * C, Riga(y), (x - x0) * C, y == A - 1 ? 200.0f : C * 0.8f }); una.push_back(y != A - 1); }
        te.push_back({ -200, -900, SX + 200, 2400 }); una.push_back(0); te.push_back({ DX_, -900, 320, 2400 }); una.push_back(0); mondo.ImpostaTerreno(te, una);
        nemici.clear(); bolle.clear(); frutti.clear(); colpi.clear(); lanciate.clear(); forze.clear(); prossimoId = 100; contaFrutti = 0;
        const char* chi[5] = { "rospi", "pipistrelli", "scarabei", "ricci", "goblin" }; int n = 0; std::vector<int> presi;
        for (int t = 0; t < 5; t++) for (int k = IntDi(Liv(), chi[t], 0); k > 0 && n < 14; k--) {
            Creatura m = Nuova_(t); std::vector<int> cand; for (size_t i = 0; i < nodi.size(); i++) if (nodi[i].r <= 9) { bool ok = true; for (int p : presi) if (nodi[p].r == nodi[i].r && std::abs(nodi[p].c - nodi[i].c) < 3) ok = false; if (ok) cand.push_back((int)i); }
            int no = cand.empty() ? r.I(0, (int)nodi.size() - 1) : cand[r.I(0, (int)cand.size() - 1)]; presi.push_back(no);
            m.x = Col(nodi[no].c); m.y = Riga(nodi[no].r) - (t == PIPISTRELLO ? 60 : 0); m.dir = r.P(0.5f) ? 1 : -1; m.ruolo = n % 3; m.tFermo = 0.9f + 0.12f * n; m.tAttacco = 1.0f + 0.4f * n; m.mx = m.x; m.my = m.y; nemici.push_back(m); n++;
        }
        mo = Mostro{}; if (mostro) { mo.tipo = std::max(0, std::min(9, mostro - 1)); mo.vivo = true; mo.eMax = mo.e = std::max(1, IntDi(Liv(), "energia", 20)); mo.x = 1500; mo.y = STILE_M[mo.tipo] == 1 ? 430.0f : SUOLO; mo.tFase = 2.2f; mo.fase = 0; mo.aTerra = STILE_M[mo.tipo] != 1; }
        Rinasci();
    }
    Creatura Nuova_(int t) { Creatura m; m.tipo = t; m.id = prossimoId++; m.aTerra = t != PIPISTRELLO; return m; }
    void Rinasci() override {
        conGemello = IntDi(Gen(), "gemello", 1) != 0 && altroPunteggio < 0;
        for (int k = 0; k < 2; k++) { dr[k] = Drago{}; dr[k].x = k ? 28 * C : 3.5f * C; dr[k].y = SUOLO; dr[k].vista = k ? -1 : 1; dr[k].tInv = 2.0f; dr[k].c = k == 0 || conGemello; }
        for (auto& b : bolle) if (b.stato == 2) Libera_(b, false);
        bolle.clear(); colpi.clear(); forze.clear(); tMagia = 6;
        for (auto& m : nemici) { m.arrabbiato = false; m.umore = PATTUGLIA; m.memoria = 0; m.tFermo = 1.0f; m.meta = m.passo = -1; if (m.y > Riga(A - 4)) for (int k = 0; k < 2; k++) if (dr[k].c && std::fabs(m.x - dr[k].x) < 420) { m.x = 960 + (m.id % 5 - 2) * 70; m.y = Riga(2); m.vx = m.vy = 0; m.aTerra = false; } }
        if (mo.vivo) { mo.fase = 0; mo.tFase = 2.0f; mo.x = 1400; mo.dir = -1; mo.vx = mo.vy = 0; if (STILE_M[mo.tipo] != 1) { mo.y = SUOLO; mo.aTerra = true; } else mo.y = 430; }
        tLiv = 0; tFine = 0; fretta = spettro = false;
    }
    void StatoExtra(json& j) const override { j["poteri"] = json::array({ poteri[0], poteri[1], poteri[2] }); }
    void RipristinaExtra(const json& j) override { if (j.contains("poteri") && j["poteri"].is_array() && j["poteri"].size() == 3) for (int k = 0; k < 3; k++) poteri[k] = j["poteri"][k].is_number() ? j["poteri"][k].get<int>() : 0; }
    void Nuova(uint64_t s, int gi) override { poteri[0] = poteri[1] = poteri[2] = 0; Sala::Nuova(s, gi); }

    // ---------------- numeri ----------------
    float Furbizia() const { return std::max(0.0f, std::min(1.6f, (0.35f + 0.0065f * livello) * regista.sfida * NumDi(Gen(), "furbizia", 100) / 100)); }
    float VelN(const Creatura& m) const { return Velocita() * NumDi(Elem("nemici", m.tipo), "velocita", 100) / 100.0f * (m.arrabbiato ? 1.45f : 1.0f); }
    static Vector2 Centro(const Creatura& m) { return { m.x, m.y - 36 }; }
    static Vector2 Centro(const Drago& d) { return { d.x, d.y - 48 }; }
    static void Avvolgi(float& y) { if (y > 1080 + 70) y = OY - 40; }
    // velocita' di un salto che parte da (x0,y0) e atterra in (x1,y1) passando 'su' pixel sopra il punto piu' alto
    static Vector2 Balzo(float x0, float y0, float x1, float y1, float su, float gr = GR) { float H = std::max(0.0f, y0 - y1) + su, t = std::sqrt(2 * H / gr) + std::sqrt(2 * std::max(1.0f, H + y1 - y0) / gr); return { (x1 - x0) / t, -std::sqrt(2 * gr * H) }; }
    const Drago& Vicino(Vector2 p) const { const Drago* m = &dr[0]; if (dr[1].c && dr[1].tBotta <= 0 && Vector2Distance(Centro(dr[1]), p) < Vector2Distance(Centro(dr[0]), p)) m = &dr[1]; return *m; }

    // ---------------- effetti ----------------
    void Schizzi(Vector2 c, int n, float v, Color col, float r = 7) { for (int i = 0; i < n; i++) { float a = Vis(0, TAU), s = v * Vis(0.3f, 1); Particella p; p.p = { c.x + std::cos(a) * RB * 0.7f, c.y + std::sin(a) * RB * 0.7f }; p.v = { std::cos(a) * s, std::sin(a) * s - 60 }; p.vita = p.durata = Vis(0.3f, 0.7f); p.r = r * Vis(0.4f, 1.1f); p.c = col; p.gravita = 1100; p.attrito = 0.985f; p.additiva = false; p.forma = 3; part.Aggiungi(p); } }
    void Fumo(Vector2 c, int n, float v, Color col, float r = 26, float du = 0.6f) { for (int i = 0; i < n; i++) { Particella p; p.p = { c.x + Vis(-10, 10), c.y + Vis(-6, 4) }; p.v = { Vis(-v, v), Vis(-v * 0.5f, 0) }; p.vita = p.durata = du * Vis(0.7f, 1.3f); p.r = r * Vis(0.6f, 1.2f); p.c = col; p.gravita = -50; p.attrito = 0.92f; p.additiva = false; p.forma = 6; part.Aggiungi(p); } }
    void Anello(Vector2 c, float r, Color col, float du = 0.35f) { Particella p; p.p = c; p.v = { 0, 0 }; p.vita = p.durata = du; p.r = r; p.c = col; p.additiva = true; p.forma = 4; part.Aggiungi(p); }
    void Stelle(Vector2 c, int n, float v, Color col, float r = 16) { for (int i = 0; i < n; i++) { float a = Vis(0, TAU), s = v * Vis(0.2f, 1); Particella p; p.p = c; p.v = { std::cos(a) * s, std::sin(a) * s }; p.vita = p.durata = Vis(0.35f, 0.9f); p.r = r * Vis(0.5f, 1.3f); p.c = col; p.gravita = 300; p.attrito = 0.95f; p.forma = 5; part.Aggiungi(p); } }

    // ---------------- bolle e frutta ----------------
    void NascePremio(Vector2 p, Vector2 v, int cosa, int punti) {
        if (frutti.size() > 60) return;
        fis::Corpo c; c.forma = fis::Forma::Palla; c.r = 24; c.p = p; c.v = v; c.w = caso.F(-8, 8); c.elasticita = 0.45f; c.attrito = 0.55f; c.rotolamento = 0.05f; c.ImpostaPeso(4); c.id = cosa; Frutto f; f.corpo = mondo.Aggiungi(c); f.cosa = cosa; f.punti = punti; frutti.push_back(f);
    }
    void Libera_(Bolla& b, bool arrabbiato) { Creatura m = Nuova_(b.tipo); m.id = b.chi; m.x = b.p.x; m.y = b.p.y + 34; m.aTerra = false; m.arrabbiato = arrabbiato || b.arrabbiato; m.tFermo = 0.35f; m.dir = b.p.x < 960 ? 1 : -1; m.mx = m.x; m.my = m.y; m.ruolo = b.chi % 3; m.tAttacco = 1.2f; nemici.push_back(m); b.via = true; Schizzi(b.p, 10, 260, Hex(0xd8f0ff)); }
    void Scaraventa(Vector2 p, int tipo, int chi, int punti, float verso) { Lanciata l; l.tipo = tipo; l.id = chi; l.p = p; l.v = { verso * caso.F(320, 620) + caso.F(-140, 140), -caso.F(820, 1150) }; l.punti = punti; lanciate.push_back(l); regista.Bersaglio(); }
    void Magia_(const Bolla& b, int verso) { Forza f; f.tipo = b.magia; f.p = b.p; f.dir = verso; f.v = b.magia == FULMINE ? Vector2{ verso * 1150.0f, 0 } : Vector2{ verso * 60.0f, 0 }; forze.push_back(f); Suona(b.magia == FULMINE ? "gs_fulmine" : b.magia == FUOCO ? "gs_fuoco" : "gs_acqua"); if (b.magia == FULMINE) { Scuoti(0.15f); Stelle(b.p, 14, 500, Hex(0xa8d8ff), 26); } }
    void Scoppia(size_t i0, int verso) {
        std::vector<int> coda{ (int)i0 }; bolle[i0].via = true; int pieni = 0, base = IntDi(Gen(), "puntiFrutto", 500); Vector2 p0 = bolle[i0].p;
        for (size_t q = 0; q < coda.size(); q++) {
            Bolla& b = bolle[coda[q]]; Schizzi(b.p, 12, 330, Hex(0xd8f0ff)); Anello(b.p, RB * 1.5f, Hex(0xa8d8ff, 150));
            if (b.stato == 2) { Scaraventa(b.p, b.tipo, b.chi, base << std::min(5, pieni), (float)verso); pieni++; }
            else if (b.magia) Magia_(b, verso);
            else Punti(IntDi(Gen(), "puntiBolla", 10), b.p, Hex(0xffffff), 24);
            // lo spostamento d'aria spinge e scuote le bolle vicine; quelle a contatto scoppiano a catena
            for (size_t k = 0; k < bolle.size(); k++) { Bolla& o = bolle[k]; if (o.via || o.stato == 0) continue; Vector2 d = Vector2Subtract(o.p, b.p); float l = std::max(1.0f, Vector2Length(d)); if ((b.stato == 2 || q == 0) && l < RB * 2 + 14) { o.via = true; coda.push_back((int)k); } else if (l < 300) { float f = 420 * (1 - l / 300); o.v = Vector2Add(o.v, Vector2Scale(d, f / l)); o.vMolle += f * 0.02f; } }
            for (auto& f : frutti) mondo.Sveglia(f.corpo);
        }
        Suona("gs_scoppio"); if (pieni) Suona("gs_cattura", 0.6f, 1.3f);
        if (pieni > 1) { Scritta2(std::to_string(pieni) + " IN FILA!", { p0.x, p0.y - 70 }, Hex(0xffe066), 46, 1.5f); Scuoti(0.12f * pieni); }
        if (pieni >= 3) NascePremio(p0, { caso.F(-120, 120), -760 }, cose::AMPOLLA_ROSSA + caso.I(0, 2), 1000);
    }

    // ---------------- il drago ----------------
    void Muovi(Drago& e, const Pad& p, float dt, bool io) {
        float ve = NumDi(Gen(), "velocitaEroe", 390) * (io && poteri[2] ? 1.25f : 1.0f), fs = NumDi(Gen(), "salto", 1150);
        e.tSoffia = std::max(0.0f, e.tSoffia - dt); e.tInv = std::max(0.0f, e.tInv - dt); e.tPrenota = std::max(0.0f, e.tPrenota - dt); e.tOrlo = std::max(0.0f, e.tOrlo - dt);
        if (e.tBotta > 0) { e.tBotta -= dt; if (e.tBotta <= 0) e.tInv = 2; }
        bool ko = e.tBotta > 0; int dir = ko ? 0 : p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0; if (dir) e.vista = dir;
        // corsa con un po' di peso: accelera, frena, in aria si corregge meno
        float meta = dir * ve, acc = e.aTerra ? (dir ? 3600.0f : 4600.0f) : 2600.0f; e.vx += std::max(-acc * dt, std::min(acc * dt, meta - e.vx));
        bool saltoP = !ko && (p.bombaP || p.suP || p.saltoP), saltoT = p.bomba || p.su || p.salto || p.y < -0.5f;
        if (saltoP) e.tPrenota = 0.12f;
        if (e.aTerra) e.tOrlo = 0.08f;
        if (e.tPrenota > 0 && e.tOrlo > 0) { e.vy = -fs; e.aTerra = false; e.tPrenota = e.tOrlo = 0; if (io) Suona("gs_salto"); Fumo({ e.x, e.y }, 4, 90, Hex(0xe8e0d0, 70), 16, 0.4f); }
        e.x += e.vx * dt; if (e.x < SX + 30) { e.x = SX + 30; e.vx = 0; } if (e.x > DX_ - 30) { e.x = DX_ - 30; e.vx = 0; }
        if (e.aTerra) { if (!SuPiano(e.x, e.y, 20)) { e.aTerra = false; e.vy = 0; } }
        else {
            e.vy = std::min(820.0f, e.vy + GR * dt * (!saltoT && e.vy < -200 ? 1.7f : 1.0f)); float ny = e.y + e.vy * dt, yAt;      // lasciando il tasto il salto e' piu' basso
            if (e.vy > 0 && Atterra(e.x, e.y, ny, 20, yAt)) { if (e.vy > 600) Fumo({ e.x, yAt }, 5, 120, Hex(0xe8e0d0, 70), 16, 0.45f); e.y = yAt; e.vy = 0; e.aTerra = true; } else e.y = ny;
            if (e.y - 84 < Riga(1) && e.vy < 0 && !(Tile((int)(e.x / C), 0) == 0)) { e.y = Riga(1) + 84; e.vy = 0; } Avvolgi(e.y);
        }
        if (!ko && p.fuocoP && e.tSoffia <= 0) { int mie = 0; for (auto& b : bolle) if (b.stato != 2 && !b.magia) mie++; if (mie < 20) {
            e.tSoffia = io && poteri[1] ? 0.17f : 0.27f; if (io) { Suona("gs_bolla"); regista.Sparo(); } Bolla b; b.id = prossimoId++; b.p = { e.x + e.vista * 46.0f, e.y - 56 }; b.corsa = io && poteri[0] ? 1.45f : 1; b.v = { e.vista * 1300.0f * b.corsa, 0 }; b.giro = Vis(0, 6); bolle.push_back(b); } }
        // rimbalza sulle bolle o le fa scoppiare
        if (ko) return; Vector2 eC = Centro(e);
        for (size_t i = 0; i < bolle.size(); i++) { Bolla& b = bolle[i]; if (b.via || b.stato == 0 || Vector2Distance(eC, b.p) > RB + 36) continue;
            if (e.vy > 0 && e.y < b.p.y + 10 && saltoT && !e.aTerra) { e.vy = -fs * 0.88f; b.v.y += 260; b.vMolle -= 7; if (io) Suona("gs_rimbalzo"); continue; }
            Scoppia(i, e.vista); }
        for (auto& f : frutti) { if (f.via || f.t < 0.35f) continue; Vector2 q = mondo.corpi[f.corpo].p; if (std::fabs(q.x - e.x) > 58 || std::fabs(q.y - eC.y) > 70) continue; f.via = true; contaFrutti++; Stelle(q, 7, 220, Hex(0xffe8a0), 14);
            if (f.cosa >= cose::AMPOLLA_ROSSA) { int k = f.cosa - cose::AMPOLLA_ROSSA; poteri[k] = 1; Suona("gs_potere"); static const char* T[3] = { "BOLLE LUNGHE!", "SOFFIO RAPIDO!", "ZAMPE VELOCI!" }; Scritta2(T[k], { q.x, q.y - 90 }, Hex(0x9ae8ff), 44, 1.6f); } else Suona("gs_frutto");
            Punti(f.punti, { q.x, q.y - 50 }, Hex(0xffe066), f.punti >= 2000 ? 48.0f : 36.0f); }
    }
    // il drago e' preso: il giocatore perde una vita, il gemello resta stordito per un po'
    bool Preso(Drago& e) {
        if (!e.c || e.tInv > 0 || e.tBotta > 0) return false;
        Stelle(Centro(e), 12, 420, Hex(0xffc060), 20); Fumo(Centro(e), 6, 160, Hex(0xffe0c0, 110));
        if (&e == &dr[1]) { e.tBotta = 4.0f; e.vy = -500; e.aTerra = false; Suona("gs_colpito"); return false; }
        poteri[0] = poteri[1] = poteri[2] = 0; e.vy = -950; e.vx = -e.vista * 160.0f; e.aTerra = false; Perdi(); return true;
    }
    bool Tocca(Vector2 c, float r) { for (auto& e : dr) if (e.c && Vector2Distance(c, { e.x, e.y - 46 }) < r + 30) if (Preso(e)) return true; return false; }

    // ---------------- la mente delle creature ----------------
    void Umore_(Creatura& m, int u) { if (m.umore == u) return; m.umore = u; m.tUmore = 0; if (u == ALLERTA) { m.segno = '!'; m.tSegno = 0.7f; Suona("gs_visto", 0.7f); } if (u == CERCA) { m.segno = '?'; m.tSegno = 1.1f; } }
    bool Vede(const Creatura& m, const Drago& d) const { float dx = d.x - m.x, dy = std::fabs(Centro(d).y - Centro(m).y), dd = std::hypot(dx, dy); if (dd < 210 + 90 * Furbizia()) return true; if (m.tipo == PIPISTRELLO) return dd < 480 + 260 * Furbizia(); return dy < 100 && dx * m.dir > 0 && std::fabs(dx) < 620 + 420 * Furbizia(); }
    void Pensa(Creatura& m, float dt, int& inAttacco, bool& soccorso) {
        const Drago& d = Vicino({ m.x, m.y }); float f = Furbizia(), dx = d.x - m.x, dy = Centro(d).y - Centro(m).y, dist = std::hypot(dx, dy);
        m.tUmore += dt; m.tSegno -= dt; m.tAttacco -= dt; m.memoria -= dt; m.tVia -= dt; bool vede = Vede(m, d) && d.tBotta <= 0; if (vede) { m.ricordo = { d.x, d.y }; m.memoria = 2.5f + 3 * f; }
        // schiva la bolla in arrivo (se se ne accorge in tempo)
        if (m.umore < PREPARA) for (auto& b : bolle) if (b.stato == 0 && !b.via && m.schivata != b.id && (m.x - b.p.x) * b.v.x > 0 && std::fabs(m.x - b.p.x) < 330 && std::fabs(b.p.y - Centro(m).y) < 62) {
            m.schivata = b.id; if (caso.P(std::min(0.72f, 0.42f * f)) && (m.x - b.p.x) * b.v.x > 90) { if (m.tipo == PIPISTRELLO) { m.vy = (m.y > 500 ? -1 : 1) * 620.0f; m.tVia = 0.4f; } else if (m.aTerra && m.tipo != SCARABEO) { m.vy = -880; m.vx = (b.v.x > 0 ? 1 : -1) * 90.0f; m.aTerra = false; m.modo = 's'; m.passo = -1; } } break; }
        switch (m.umore) {
        case PATTUGLIA: if (vede) { Umore_(m, ALLERTA); m.dir = dx > 0 ? 1 : -1; } else if (!soccorso && livello >= 5 && caso.P(dt * 0.9f * f)) for (auto& b : bolle) if (b.stato == 2 && !b.via && b.t > 1.2f) { soccorso = true; Umore_(m, SOCCORRE); m.segno = '!'; m.tSegno = 0.6f; break; } break;
        case ALLERTA: if (m.tUmore > 0.55f - 0.25f * std::min(1.0f, f)) Umore_(m, CACCIA); break;
        case CACCIA: case CERCA:
            if (m.umore == CACCIA && m.memoria <= 0) Umore_(m, CERCA); if (m.umore == CERCA) { if (vede) Umore_(m, CACCIA); else if (m.tUmore > 3.5f) Umore_(m, PATTUGLIA); }
            if (m.umore == CACCIA && vede && m.tAttacco <= 0 && (m.aTerra || m.tipo == PIPISTRELLO) && inAttacco < 1 + livello / 22 && d.tInv <= 0) {
                bool ok = false; float ax = std::fabs(dx), ay = std::fabs(dy);
                if (m.tipo == ROSPO) ok = ax > 70 && ax < 400 && ay < 260; else if (m.tipo == PIPISTRELLO) ok = dist < 460 && dist > 120; else if (m.tipo == SCARABEO) ok = ay < 55 && ax > 130 && ax < 900; else if (m.tipo == RICCIO) ok = ay < 60 && ax < 800; else ok = ax > 170 && ax < 800 && dy > -420;
                if (ok) { Umore_(m, PREPARA); m.dir = dx > 0 ? 1 : -1; m.ricordo = { d.x + d.vx * 0.32f * std::min(1.0f, f + 0.2f), d.y }; inAttacco++; }
            } break;
        case PREPARA: { static const float T[5] = { 0.42f, 0.48f, 0.55f, 0.62f, 0.45f }; if (m.tUmore < T[m.tipo]) break; Umore_(m, ATTACCA); m.meta = m.passo = -1;
            if (m.tipo == ROSPO) { float tx = std::max(SX + 40, std::min(DX_ - 40, m.ricordo.x)); Vector2 v = Balzo(m.x, m.y, tx, std::max(m.y - 240, m.ricordo.y), 90); m.vx = v.x; m.vy = v.y; m.aTerra = false; m.modo = 's'; Fumo({ m.x, m.y }, 4, 110, Hex(0xd8d0b8, 80), 16); }
            else if (m.tipo == PIPISTRELLO) { Vector2 v = Vector2Normalize(Vector2Subtract({ m.ricordo.x, m.ricordo.y - 48 }, Centro(m))); m.vx = v.x * 640 * VelN(m); m.vy = v.y * 640 * VelN(m); }
            else if (m.tipo == SCARABEO) { Colpo c; c.tipo = 1; c.p = { m.x + m.dir * 62.0f, m.y - 40 }; c.v = { m.dir * 470.0f * Velocita(), 0 }; c.r = 17; colpi.push_back(c); Suona("gs_sasso"); }
            else if (m.tipo == GOBLIN) { float T1 = std::max(0.55f, std::min(1.05f, dist / 620)); const Drago& e = d; float px = e.x + e.vx * T1 * std::min(0.85f, 0.35f + 0.4f * f), py = Centro(e).y; Colpo c; c.tipo = 0; c.p = { m.x + m.dir * 20.0f, m.y - 92 }; c.v = { (px - c.p.x) / T1, (py - c.p.y) / T1 - 0.5f * 1500 * T1 }; c.r = 18; colpi.push_back(c); Suona("gs_sasso"); } break; }
        case ATTACCA: { float fine = m.tipo == RICCIO ? 1.9f : m.tipo == PIPISTRELLO ? 0.85f : m.tipo == ROSPO ? 5.0f : 0.45f; bool stop = m.tUmore > fine || (m.tipo == ROSPO && m.aTerra); if (stop) { Umore_(m, CACCIA); m.tAttacco = (3.0f - 0.9f * std::min(1.4f, f)) * caso.F(0.8f, 1.25f); if (m.tipo == PIPISTRELLO) m.tVia = 0; } break; }
        case STORDITO: if (m.tUmore > 1.1f) Umore_(m, CACCIA); break;
        case SOCCORRE: { bool c = false; for (auto& b : bolle) if (b.stato == 2 && !b.via) c = true; if (!c || m.tUmore > 8 || (vede && dist < 260)) Umore_(m, CACCIA); else soccorso = true; break; }
        }
    }
    // dove vuole andare chi cammina
    int Meta(const Creatura& m) {
        const Drago& d = Vicino({ m.x, m.y });
        if (m.umore == SOCCORRE) { float best = 1e9f; int n = -1; for (auto& b : bolle) if (b.stato == 2 && !b.via) { float q = Vector2Distance(b.p, Centro(m)); if (q < best) { best = q; n = NodoSotto(b.p.x, b.p.y); } } if (n >= 0) return n; }
        if (m.umore == CACCIA) {
            Vector2 t = m.ricordo;
            if (m.ruolo == 1) { float s = 0; int n = 0; for (auto& o : nemici) if (&o != &m && o.umore == CACCIA) { s += o.x; n++; } t.x += n && s / n > t.x ? -230.0f : n ? 230.0f : 0.0f; t.x = std::max(SX + 40, std::min(DX_ - 40, t.x)); }     // l'aggiratore arriva dall'altra parte
            if (m.tipo == GOBLIN || m.tipo == SCARABEO) { float s = m.x > t.x ? 1.0f : -1.0f; t.x += s * 330; if (t.x > DX_ - 60 || t.x < SX + 60) t.x -= s * 660; }                                       // chi spara tiene le distanze
            (void)d; return NodoSotto(t.x, t.y - 4);
        }
        if (m.umore == CERCA) return NodoSotto(std::max(SX + 40, std::min(DX_ - 40, m.ricordo.x + caso.F(-260, 260))), m.ricordo.y - 4);
        // ronda: la vedetta sta in alto, gli altri girano
        for (int k = 0; k < 6; k++) { int n = caso.I(0, (int)nodi.size() - 1); if (m.ruolo != 2 || nodi[n].r <= 6 || k == 5) return n; } return 0;
    }
    void Cammina(Creatura& m, float dt, float vv) {
        if (m.aTerra) {
            if (!SuPiano(m.x, m.y, 16)) { m.aTerra = false; m.vy = 0; if (m.modo != 'g') m.vx = m.dir * 60.0f; return; }
            m.vx = 0; if (m.umore >= PREPARA && m.umore != SOCCORRE) return;
            int qui = NodoA((int)(m.x / C), (int)std::lround((m.y - OY) / C)); if (qui < 0) qui = NodoSotto(m.x, m.y);
            if (m.tVia <= 0 || m.meta < 0) { if (m.meta < 0 || m.umore != PATTUGLIA || m.meta == qui) { if (m.umore == PATTUGLIA && m.meta == qui && caso.P(0.5f)) { m.tVia = caso.F(0.4f, 1.3f); m.meta = -2; return; } m.meta = Meta(m); } m.tVia = m.umore == PATTUGLIA ? 1.2f : 0.35f; }
            if (m.meta == -2) return;
            const Arco* a = Strada(qui, m.meta); if (!a) { float cx = Col(nodi[qui].c); if (m.umore == PATTUGLIA) m.meta = -1; else if (std::fabs(m.ricordo.x - m.x) > 40 && m.umore == CACCIA && m.tipo != GOBLIN && m.tipo != SCARABEO) { m.dir = m.ricordo.x > m.x ? 1 : -1; if (Piatta(m.x + m.dir * 30, nodi[qui].r)) { m.vx = m.dir * vv; m.x += m.vx * dt; } } else if (m.umore == CACCIA) m.dir = m.ricordo.x > m.x ? 1 : -1; (void)cx; return; }
            int c1 = nodi[a->a].c, r1 = nodi[a->a].r; m.modo = a->modo;
            if (a->modo == 's') { float cx = Col(nodi[qui].c); if (std::fabs(cx - m.x) > vv * dt + 2) { m.dir = cx > m.x ? 1 : -1; m.vx = m.dir * vv; m.x += m.vx * dt; return; } Vector2 v = Balzo(m.x, m.y, Col(c1), Riga(r1), 46); m.vx = v.x; m.vy = v.y; m.aTerra = false; if (std::fabs(v.x) > 5) m.dir = v.x > 0 ? 1 : -1; return; }
            float tx = Col(c1); m.dir = tx > m.x ? 1 : -1; m.vx = m.dir * vv; if (m.tipo == ROSPO && m.umore == PATTUGLIA) m.vx *= 0.8f; m.x += m.vx * dt;
        } else {
            m.vy = std::min(1150.0f, m.vy + GR * dt); float ny = m.y + m.vy * dt, yAt; m.x += m.vx * dt; if (m.modo == 'g') { m.vx *= std::exp(-dt * 5); }
            if (m.x < SX + 28) { m.x = SX + 28; m.vx = 0; } if (m.x > DX_ - 28) { m.x = DX_ - 28; m.vx = 0; }
            if (m.vy > 0 && Atterra(m.x, m.y, ny, 16, yAt)) { m.y = yAt; m.vy = m.vx = 0; m.aTerra = true; m.modo = 0; m.tVia = 0; if (m.meta == -2) m.meta = -1; } else m.y = ny; Avvolgi(m.y);
        }
    }
    void AggiornaCreature(float dt) {
        int inAtt = 0; bool socc = false; for (auto& m : nemici) { if (m.umore == PREPARA || m.umore == ATTACCA) inAtt++; if (m.umore == SOCCORRE) socc = true; }
        std::vector<Colpo> nuovi;
        for (size_t i = 0; i < nemici.size(); i++) {
            Creatura& m = nemici[i]; if (m.via) continue;
            if (m.tFermo > 0) { m.tFermo -= dt; if (m.tipo != PIPISTRELLO && !m.aTerra) Cammina(m, dt, 0); continue; }
            Pensa(m, dt, inAtt, socc); float v = VelN(m);
            if (m.tipo == PIPISTRELLO) {
                const Drago& d = Vicino({ m.x, m.y }); Vector2 vo{ 0, 0 };
                if (m.umore == ATTACCA) vo = { m.vx, m.vy }; else if (m.umore == PREPARA) vo = { -m.dir * 90.0f, -110 };
                else {
                    if (m.tVia <= -1.2f || std::hypot(m.mx - m.x, m.my - m.y) < 60) { m.tVia = 0; if (m.umore == CACCIA) { float s = (m.id % 2) ? 1.0f : -1.0f; m.mx = d.x + s * caso.F(170, 300); m.my = d.y - caso.F(180, 300); } else if (m.umore == SOCCORRE) { for (auto& b : bolle) if (b.stato == 2 && !b.via) { m.mx = b.p.x; m.my = b.p.y + 36; break; } } else { m.mx = caso.F(SX + 80, DX_ - 80); m.my = caso.F(Riga(2) + 40, Riga(A - 3)); } m.mx = std::max(SX + 60, std::min(DX_ - 60, m.mx)); m.my = std::max(Riga(1) + 90, std::min(SUOLO - 60, m.my)); }
                    Vector2 q = Vector2Subtract({ m.mx, m.my }, { m.x, m.y }); float l = std::max(1.0f, Vector2Length(q)), s = (m.umore == CACCIA ? 260 : 175) * v; vo = { q.x / l * s, q.y / l * s + 60 * std::sin(tempo * 5 + m.id) };
                    for (auto& b : bolle) if (!b.via && b.stato != 2) { Vector2 e = Vector2Subtract(Centro(m), b.p); float k = Vector2Length(e); if (k < 150 && k > 1) vo = Vector2Add(vo, Vector2Scale(e, 260 * Furbizia() * (1 - k / 150) / k)); }       // gira al largo dalle bolle
                }
                if (m.umore != ATTACCA) { float k = std::min(1.0f, dt * 4); m.vx += (vo.x - m.vx) * k; m.vy += (vo.y - m.vy) * k; if (m.umore != PREPARA && std::fabs(m.vx) > 20) m.dir = m.vx > 0 ? 1 : -1; }
                m.x += m.vx * dt; m.y += m.vy * dt; if (m.x < SX + 34) { m.x = SX + 34; m.vx = std::fabs(m.vx); } if (m.x > DX_ - 34) { m.x = DX_ - 34; m.vx = -std::fabs(m.vx); } if (m.y < Riga(1) + 80) { m.y = Riga(1) + 80; m.vy = std::fabs(m.vy); } if (m.y > SUOLO - 4) { m.y = SUOLO - 4; m.vy = -std::fabs(m.vy); }
            } else if (m.tipo == RICCIO && m.umore == ATTACCA) {      // palla di aculei: corre, cade, rimbalza sul muro e resta stordito
                float vv = 590 * v * std::min(1.0f, 0.4f + m.tUmore * 3); m.vx = m.dir * vv; m.x += m.vx * dt; if (m.aTerra && ((int)(m.tUmore * 14)) != (int)((m.tUmore - dt) * 14)) Fumo({ m.x - m.dir * 26, m.y - 4 }, 1, 60, Hex(0xd8d0b8, 80), 15, 0.4f);
                if (m.x < SX + 30 || m.x > DX_ - 30) { m.x = std::max(SX + 30, std::min(DX_ - 30, m.x)); m.vy = -420; m.vx = -m.dir * 150.0f; m.aTerra = false; m.modo = 's'; Umore_(m, STORDITO); m.tAttacco = 3; Suona("gs_tonfo", 0.5f); Stelle(Centro(m), 6, 200, Hex(0xffe8a0), 14); Scuoti(0.08f); }
                else if (m.aTerra) { if (!SuPiano(m.x, m.y, 14)) { m.aTerra = false; m.vy = 0; } } else { m.vy = std::min(1000.0f, m.vy + GR * dt); float ny = m.y + m.vy * dt, yAt; if (m.vy > 0 && Atterra(m.x, m.y, ny, 14, yAt)) { m.y = yAt; m.vy = 0; m.aTerra = true; } else m.y = ny; Avvolgi(m.y); }
            } else { static const float V[5] = { 205, 0, 135, 165, 190 }; Cammina(m, dt, V[m.tipo] * v * (m.umore == PATTUGLIA ? 0.62f : 1.0f)); }
            if (m.umore == SOCCORRE) for (auto& b : bolle) if (b.stato == 2 && !b.via) { float dd = Vector2Distance(b.p, Centro(m)); if (dd < RB + 44) { int q = m.id; Libera_(b, false); Suona("gs_scoppio"); for (auto& o : nemici) if (o.id == q) Umore_(o, CACCIA); break; } if (nemici[i].aTerra && nemici[i].tipo != SCARABEO && std::fabs(b.p.x - nemici[i].x) < 60 && b.p.y < nemici[i].y && nemici[i].y - b.p.y < 260) { nemici[i].vy = -1050; nemici[i].vx = 0; nemici[i].aTerra = false; nemici[i].modo = 's'; } }
            Creatura& k = nemici[i]; if (k.umore != STORDITO && Tocca(Centro(k), 24)) return;
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Creatura& m) { return m.via; }), nemici.end());
    }

    // ---------------- i mostri ----------------
    float ScalaM() const { return SCALA_M[mo.tipo]; }
    float AltM() const { static const float H[10] = { 0.50f, 0.46f, 0.80f, 0.42f, 1.0f, 0.95f, 1.12f, 1.0f, 0.44f, 1.12f }; return H[mo.tipo] * ScalaM(); }
    Vector2 CentroM() const { return { mo.x, mo.y - AltM() * 0.5f }; }
    void ColpisciMostro(float danno, Vector2 p) {
        if (!mo.vivo || mo.morto || mo.fase == 9) return; if (mo.fase == 4) danno *= 2; mo.e -= danno; mo.tLampo = 0.12f; Suona("gs_colpito"); Punti(50, p, WHITE, 26); Schizzi(p, 14, 380, Hex(0xd8f0ff)); regista.Bersaglio();
        if (mo.e <= 0) { mo.morto = true; mo.vivo = false; mo.tFase = 0; Suona("gs_ruggito"); Scuoti(0.9f); Punti(IntDi(Gen(), "puntiMostro", 10000), CentroM(), Hex(0xffe066), 80); colpi.clear(); for (auto& m : nemici) { Scaraventa(Centro(m), m.tipo, m.id, 500, m.x > 960 ? 1.0f : -1.0f); m.via = true; } mo.vy = -700; }
    }
    void SparaM(int n, float apri, float vel) { const Drago& d = Vicino(CentroM()); Vector2 b{ mo.x + mo.dir * AltM() * 0.45f, mo.y - AltM() * 0.62f }, q = Vector2Subtract(Centro(d), b); float a = std::atan2(q.y, q.x); for (int i = 0; i < n; i++) { float w = a + (i - (n - 1) * 0.5f) * apri; Colpo c; c.tipo = COLPO_M[mo.tipo]; if (c.tipo == 3) c.tipo = 1; c.p = b; c.r = 22; if (c.tipo == 0) { float T = 0.75f + 0.12f * i; c.v = { (d.x + d.vx * 0.4f - b.x) / T + (i - (n - 1) * 0.5f) * 170, (Centro(d).y - b.y) / T - 750 * T }; c.r = 26; } else c.v = { std::cos(w) * vel, std::sin(w) * vel }; colpi.push_back(c); } Suona(COLPO_M[mo.tipo] == 2 ? "gs_fuoco" : "gs_sasso"); }
    void AggiornaMostro(float dt) {
        mo.tLampo = std::max(0.0f, mo.tLampo - dt); if (!mo.vivo) return; float ira = 1 + 0.45f * (1 - mo.e / mo.eMax), v = Velocita() * NumDi(Elem("mostri", mo.tipo), "velocita", 100) / 100 * ira; const Drago& d = Vicino(CentroM()); int st = STILE_M[mo.tipo]; bool vola = st == 1; float mezzo = 0.32f * ScalaM() * (vola ? 0.8f : 1);
        mo.tFase -= dt; mo.tServi -= dt; if (mo.fase <= 1 && mo.fase >= 0 && std::fabs(d.x - mo.x) > 30) mo.dir = d.x > mo.x ? 1 : -1;
        // chiama aiuto quando perde energia
        if (mo.tServi <= 0 && nemici.size() < 3 && mo.e < mo.eMax * 0.75f) { mo.tServi = 11 / ira; static const int S[10] = { ROSPO, RICCIO, PIPISTRELLO, SCARABEO, GOBLIN, SCARABEO, PIPISTRELLO, PIPISTRELLO, RICCIO, GOBLIN }; Creatura m = Nuova_(S[mo.tipo]); m.x = d.x < 960 ? 1560.0f : 360.0f; m.y = Riga(2); m.aTerra = false; m.tFermo = 0.2f; m.mx = m.x; m.my = m.y; m.dir = d.x < m.x ? -1 : 1; nemici.push_back(m); Fumo({ m.x, m.y - 30 }, 8, 150, Hex(0xc0b8d0, 120)); }
        switch (mo.fase) {
        case 0:   // studia: si muove poco, guarda il drago
            if (vola) { if (mo.meta.y > 700 || std::hypot(mo.meta.x - mo.x, mo.meta.y - mo.y) < 60) mo.meta = { d.x < 960 ? caso.F(1050, 1560) : caso.F(360, 870), caso.F(400, 560) }; float k = std::min(1.0f, dt * 2.2f); Vector2 q{ mo.meta.x - mo.x, mo.meta.y - mo.y }; float l = std::max(1.0f, std::hypot(q.x, q.y)); mo.vx += (q.x / l * 300 * v - mo.vx) * k; mo.vy += (q.y / l * 220 * v + 50 * std::sin(tempo * 3) - mo.vy) * k; }
            else mo.vx = std::fabs(d.x - mo.x) > 420 ? mo.dir * 95 * v : 0;
            if (mo.tFase <= 0) { mo.fase = 1; mo.tFase = (st == 2 ? 0.75f : 0.62f) / std::min(1.3f, ira); mo.vx = 0; mo.serie = 0; if (vola) mo.vy *= 0.3f; mo.mossa = st == 0 ? (mo.colpi % 3 == 2 ? 1 : 0) : st == 1 ? (mo.colpi % 2) : st == 2 ? (mo.colpi % 3 == 1 ? 1 : 0) : (mo.colpi % 3 == 2 ? 2 : 1); mo.colpi++; if (mo.colpi % 3 == 1) Suona("gs_ruggito", 0.7f); } break;
        case 1:   // si prepara: il segnale per scappare
            if (vola) { mo.vx += (-mo.dir * 60 - mo.vx) * dt * 4; mo.vy += (-70 - mo.vy) * dt * 4; } if (mo.tFase > 0) break; mo.fase = 2;
            if (mo.mossa == 1) { SparaM(ira > 1.25f ? 5 : 3, 0.24f, 430 * v); mo.tFase = 0.55f; mo.serie++; }
            else if (st == 1) { Vector2 q = Vector2Subtract({ d.x + d.vx * 0.25f, d.y - 30 }, { mo.x, mo.y }); float l = std::max(1.0f, Vector2Length(q)); mo.vx = q.x / l * 680 * v; mo.vy = q.y / l * 680 * v; mo.tFase = l / (680 * v) + 0.15f; }
            else if (st == 2) mo.tFase = 3.0f;
            else { float tx = std::max(SX + mezzo + 20, std::min(DX_ - mezzo - 20, d.x + d.vx * 0.3f)); Vector2 b = Balzo(mo.x, mo.y, tx, SUOLO, mo.tipo == 5 ? 460.0f : 360.0f, 2100); mo.vx = b.x; mo.vy = b.y; mo.aTerra = false; Fumo({ mo.x, mo.y }, 10, 300, Hex(0xd8d0b8, 110), 34); Suona("gs_salto", 1, 0.5f); } break;
        case 2:   // l'attacco
            if (mo.mossa == 1) { mo.vx = 0; if (mo.tFase <= 0) { if (ira > 1.2f && mo.serie < 2) { SparaM(3, 0.3f, 480 * v); mo.serie++; mo.tFase = 0.5f; } else { mo.fase = 3; mo.tFase = 0.5f; } } }
            else if (st == 1) { if (mo.tFase <= 0 || mo.y > SUOLO - 10) { mo.fase = 3; mo.tFase = 0.9f; mo.vy = -260; mo.meta = { mo.x < 960 ? 1400.0f : 520.0f, 430 }; } }
            else if (st == 2) { mo.vx += (mo.dir * 720 * v - mo.vx) * std::min(1.0f, dt * 3.5f); if ((int)(tempo * 16) != (int)((tempo - dt) * 16)) Fumo({ mo.x - mo.dir * mezzo, mo.y - 8 }, 2, 90, Hex(0xd8d0b8, 100), 28); if ((mo.dir > 0 && mo.x > DX_ - mezzo - 6) || (mo.dir < 0 && mo.x < SX + mezzo + 6)) { mo.fase = 4; mo.tFase = 2.0f; mo.vx = -mo.dir * 120.0f; Scuoti(0.6f); Suona("gs_tonfo"); Stelle({ mo.x + mo.dir * mezzo, CentroM().y }, 14, 420, Hex(0xffe8a0), 22); for (int i = 0; i < 3; i++) { Colpo c; c.tipo = COLPO_M[mo.tipo]; c.r = 20; c.p = { caso.F(SX + 60, DX_ - 60), Riga(1) + 10 }; c.v = { 0, 230.0f + 60 * i }; colpi.push_back(c); } } else if (mo.tFase <= 0) { mo.fase = 3; mo.tFase = 0.6f; } }
            else if (mo.aTerra) { mo.fase = ira > 1.3f && mo.serie < 1 ? 1 : 3; mo.serie++; mo.tFase = mo.fase == 1 ? 0.45f : 0.8f; mo.vx = 0; } break;
        case 3: mo.vx *= std::exp(-dt * 6); if (vola) mo.vy += (-150 - mo.vy) * dt * 3; if (mo.tFase <= 0) { mo.fase = 0; mo.tFase = caso.F(0.9f, 1.7f) / ira; } break;
        case 4: mo.vx *= std::exp(-dt * 6); if (mo.tFase <= 0) { mo.fase = 0; mo.tFase = 0.8f; } break;     // stordito: le bolle fanno il doppio
        }
        mo.x += mo.vx * dt; if (vola) { mo.y += mo.vy * dt; mo.y = std::max(Riga(1) + AltM() * 0.8f, std::min(SUOLO - 4, mo.y)); }
        else if (!mo.aTerra) { mo.vy += 2100 * dt; mo.y += mo.vy * dt; if (mo.y >= SUOLO) { mo.y = SUOLO; mo.vy = 0; mo.aTerra = true; Scuoti(0.7f); Suona("gs_tonfo"); Fumo({ mo.x, SUOLO }, 16, 460, Hex(0xd8d0b8, 120), 40, 0.8f); for (int s = -1; s <= 1; s += 2) { Colpo c; c.tipo = 3; c.p = { mo.x + s * mezzo, SUOLO - 22 }; c.v = { s * 430.0f * v, 0 }; c.r = 24; colpi.push_back(c); } for (auto& e : dr) if (e.c && e.aTerra && e.y > SUOLO - 10 && std::fabs(e.x - mo.x) < 420) { e.vy = -330; e.aTerra = false; } } }
        mo.x = std::max(SX + mezzo, std::min(DX_ - mezzo, mo.x));
        if (mo.fase != 4) for (auto& e : dr) if (e.c) { Vector2 c = CentroM(); if (std::fabs(e.x - c.x) < mezzo * 0.82f + 20 && std::fabs(e.y - 46 - c.y) < AltM() * 0.40f + 26) if (Preso(e)) return; }
    }

    // ---------------- un passo di gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        tLiv += dt;
        Muovi(dr[0], p, dt, true); if (dr[1].c) Muovi(dr[1], Guida(dr[1], false), dt, false); if (!InGioco()) return;
        AggiornaBolle(dt);
        AggiornaFrutti(dt);
        AggiornaForze(dt); if (!InGioco()) return;
        // la fretta: prima si arrabbiano, poi arriva lo Spettro che attraversa tutto
        float fr = NumDi(Liv(), "fretta", 45); bool restano = !nemici.empty();
        if (!mo.vivo && !mo.morto && !fretta && tLiv > fr && restano) { fretta = true; Suona("gs_fretta"); Scritta2("SBRIGATI!", { 960, 400 }, Hex(0xff6a4a), 68, 2.0f); for (auto& m : nemici) m.arrabbiato = true; }
        if (fretta && !spettro && tLiv > fr + 8 && restano) { spettro = true; Suona("gs_spugnone"); pSpettro = { dr[0].x < 960 ? 1700.0f : 220.0f, Riga(1) + 60 }; }
        if (spettro) { Vector2 q{ dr[0].x - pSpettro.x, dr[0].y - 30 - pSpettro.y }; float l = std::max(1.0f, Vector2Length(q)), v = (135 + 6 * (tLiv - fr - 8)) * NumDi(Elem("nemici", SPETTRO), "velocita", 100) / 100.0f; pSpettro.x += q.x / l * v * dt; pSpettro.y += q.y / l * v * dt; if (Tocca({ pSpettro.x, pSpettro.y - 60 }, 30)) return; }
        AggiornaCreature(dt); if (!InGioco()) return;
        AggiornaMostro(dt); if (!InGioco()) return;
        for (auto& c : colpi) {
            c.t += dt; if (c.tipo == 0) c.v.y += 1500 * dt; if (c.tipo == 1) c.v.y += 26 * dt; float y0 = c.p.y; c.p.x += c.v.x * dt; c.p.y += c.v.y * dt; float yAt; bool fermo = c.p.x < SX + c.r || c.p.x > DX_ - c.r || c.t > 7 || c.p.y > 1100 || c.p.y < OY;
            if (c.tipo == 0 && c.v.y > 0 && c.t > 0.25f && Atterra(c.p.x, y0 + c.r, c.p.y + c.r, 4, yAt)) fermo = true;
            if (c.tipo != 3 && c.tipo != 0) for (auto& b : bolle) if (b.stato == 0 && !b.via && Vector2Distance(b.p, c.p) < RB + c.r) { b.via = true; fermo = true; Schizzi(b.p, 10, 280, Hex(0xd8f0ff)); }         // una bolla appena soffiata ferma i colpi
            if (fermo) { c.via = true; static const unsigned K[6] = { 0x9a9084, 0x8ac83a, 0xff8a2a, 0xe8dcc0, 0xb8e8ff, 0xc8f0d8 }; if (c.tipo == 2) Stelle(c.p, 10, 300, Hex(K[2]), 18); else Schizzi({ c.p.x, c.p.y }, 9, 260, Hex(K[c.tipo]), 7); Fumo(c.p, 2, 60, Hex(K[c.tipo], 110), 18); if (c.tipo == 0) Suona("gs_tocco"); continue; }
            if (Tocca(c.p, c.r * (c.tipo == 3 ? 0.55f : 0.5f))) return;
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& s) { return s.via; }), colpi.end());
        // ---- livello ripulito ----
        bool piene = false; for (auto& b : bolle) if (b.stato == 2) piene = true;
        if (mo.morto) { mo.tFase += dt; mo.vy += 900 * dt; mo.y = std::min(SUOLO, mo.y + mo.vy * dt); if (mo.tFase > 0.5f && mo.tFase < 2.6f && (int)(mo.tFase * 14) != (int)((mo.tFase - dt) * 14)) NascePremio({ caso.F(SX + 60, DX_ - 60), OY + 20 }, { caso.F(-120, 120), 100 }, caso.P(0.2f) ? cose::GEMMA_ROSSA + caso.I(0, 2) : caso.I(0, 7), 1000); if (mo.tFase > 6.5f || (mo.tFase > 3 && frutti.empty())) Completa(); }
        else if (!mo.vivo && nemici.empty() && !piene && lanciate.empty()) { spettro = false; tFine += dt; if (tFine > 4.0f || (frutti.empty() && tFine > 0.9f)) Completa(); }
        regista.Osserva(dt, dr[0].x / 1920, dr[0].y / 1080, p.fuoco);
    }
    void AggiornaBolle(float dt) {
        float cx = 960 + 560 * NumDi(Liv(), "corrente", 0), cy = Riga(1) + RB + 14, tenuta = NumDi(Liv(), "tenuta", 7); bool fatto = false;
        for (size_t i = 0; i < bolle.size(); i++) {
            Bolla& b = bolle[i]; if (b.via) continue; b.t += dt; b.vMolle += (-b.molle * 420 - b.vMolle * 9) * dt; b.molle += b.vMolle * dt; b.molle = std::max(-0.35f, std::min(0.35f, b.molle));
            if (b.stato == 0) {
                b.p.x += b.v.x * dt; b.v.x *= std::exp(-dt * 4.2f / b.corsa); if (b.p.x < SX + RB || b.p.x > DX_ - RB) { b.p.x = std::max(SX + RB, std::min(DX_ - RB, b.p.x)); b.v.x *= -0.25f; b.vMolle += 5; b.stato = 1; } if (std::fabs(b.v.x) < 160) b.stato = 1;
                for (auto& m : nemici) { if (m.via || Vector2Distance(b.p, Centro(m)) > RB + 26) continue; if (m.tipo == RICCIO && m.umore == ATTACCA) { b.via = true; Schizzi(b.p, 10, 280, Hex(0xd8f0ff)); Suona("gs_scoppio", 0.6f); break; }      // gli aculei bucano la bolla
                    m.via = true; b.stato = 2; b.tipo = m.tipo; b.chi = m.id; b.t = 0; b.arrabbiato = m.arrabbiato; b.v.x *= 0.3f; b.vMolle += 9; Suona("gs_cattura"); fatto = true; break; }
                if (!b.via && b.stato == 0 && mo.vivo) { Vector2 c = CentroM(); if (std::fabs(b.p.x - c.x) < 0.30f * ScalaM() * 0.9f + RB * 0.6f && std::fabs(b.p.y - c.y) < AltM() * 0.5f + RB * 0.5f) { b.via = true; ColpisciMostro(1, b.p); } }
                continue;
            }
            // sale piano, portata dalla corrente, ondeggiando
            Vector2 d{ cx - b.p.x, cy - b.p.y }; float l = std::max(1.0f, Vector2Length(d)), on = b.t * 2.6f + b.giro; Vector2 vo{ d.x / l * 100 * std::min(1.0f, l / 60) + std::cos(on) * 16, d.y / l * 105 * std::min(1.0f, l / 60) + std::sin(on * 1.3f) * 20 }; if (b.p.y > cy + 200) { vo.y = std::min(vo.y, -85.0f); vo.x *= 0.45f; } if (b.stato == 2) vo.x += 34 * std::sin(b.t * 9);
            float k = std::min(1.0f, dt * 2); b.v.x += (vo.x - b.v.x) * k; b.v.y += (vo.y - b.v.y) * k; b.p.x += b.v.x * dt; b.p.y += b.v.y * dt;
            if (b.p.x < SX + RB) { b.p.x = SX + RB; b.v.x = std::fabs(b.v.x) * 0.6f; b.vMolle += 2; } if (b.p.x > DX_ - RB) { b.p.x = DX_ - RB; b.v.x = -std::fabs(b.v.x) * 0.6f; b.vMolle += 2; } if (b.p.y < Riga(1) + RB) { b.p.y = Riga(1) + RB; b.v.y = std::fabs(b.v.y) * 0.4f; }
            if (b.stato == 1 && b.t > (b.magia ? 16 : 9)) { b.via = true; Schizzi(b.p, 7, 200, Hex(0xd8f0ff)); }
            if (b.stato == 2 && b.t > tenuta) { Libera_(b, true); Suona("gs_scoppio"); }
        }
        // bolle elastiche: si urtano, si schiacciano, si scambiano la spinta
        for (size_t i = 0; i < bolle.size(); i++) for (size_t k = i + 1; k < bolle.size(); k++) { Bolla &a = bolle[i], &b = bolle[k]; if (a.via || b.via || a.stato == 0 || b.stato == 0) continue; Vector2 d = Vector2Subtract(b.p, a.p); float l = Vector2Length(d); if (l < 1 || l > RB * 2) continue; Vector2 n = Vector2Scale(d, 1 / l), s = Vector2Scale(n, (RB * 2 - l) * 0.22f); a.p = Vector2Subtract(a.p, s); b.p = Vector2Add(b.p, s); float vr = Vector2DotProduct(Vector2Subtract(b.v, a.v), n); if (vr < 0) { Vector2 j = Vector2Scale(n, vr * 0.8f); a.v = Vector2Add(a.v, j); b.v = Vector2Subtract(b.v, j); a.vMolle -= vr * 0.012f; b.vMolle -= vr * 0.012f; } }
        // nasce una bolla magica
        int mg = IntDi(Liv(), "magie", 0); tMagia -= dt; if (mg && tMagia <= 0) { tMagia = caso.F(8, 13); int c = 0; for (auto& b : bolle) if (b.magia) c++; if (c < 3) { Bolla b; b.id = prossimoId++; b.magia = mg >= 4 ? caso.I(1, 3) : mg; b.stato = 1; b.p = { caso.P(0.5f) ? SX + 90 : DX_ - 90, SUOLO - 70 }; b.v = { 0, -60 }; b.giro = 2; bolle.push_back(b); } }
        bolle.erase(std::remove_if(bolle.begin(), bolle.end(), [](const Bolla& b) { return b.via; }), bolle.end());
        if (fatto) nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Creatura& m) { return m.via; }), nemici.end());
    }
    void AggiornaFrutti(float dt) {
        for (auto& l : lanciate) { l.t += dt; l.v.y += 1900 * dt; float y0 = l.p.y; l.p.x += l.v.x * dt; l.p.y += l.v.y * dt; if (l.p.x < SX + 34) { l.p.x = SX + 34; l.v.x = std::fabs(l.v.x) * 0.8f; Fumo(l.p, 2, 60, Hex(0xe8e0d0, 80)); } if (l.p.x > DX_ - 34) { l.p.x = DX_ - 34; l.v.x = -std::fabs(l.v.x) * 0.8f; Fumo(l.p, 2, 60, Hex(0xe8e0d0, 80)); } if (l.p.y < Riga(1) + 30) { l.p.y = Riga(1) + 30; l.v.y = std::fabs(l.v.y) * 0.4f; } Avvolgi(l.p.y); float yAt;
            if (l.v.y > 0 && l.t > 0.55f && Atterra(l.p.x, y0 + 20, l.p.y + 20, 10, yAt)) { l.via = true; Fumo({ l.p.x, yAt - 20 }, 7, 170, Hex(0xf0e8ff, 130)); Stelle({ l.p.x, yAt - 24 }, 7, 240, Hex(0xffe8a0), 16); int f = l.punti >= 4000 ? cose::GEMMA_ROSSA + (l.punti / 4000) % 3 : caso.I(0, 7); NascePremio({ l.p.x, yAt - 40 }, { l.v.x * 0.5f, -430 }, f, l.punti); } }
        lanciate.erase(std::remove_if(lanciate.begin(), lanciate.end(), [](const Lanciata& l) { return l.via; }), lanciate.end());
        if (!frutti.empty()) mondo.Passo(dt);
        for (auto& f : frutti) { f.t += dt; fis::Corpo& c = mondo.corpi[f.corpo]; if (c.urto > 260) { Suona("gs_tocco", std::min(1.0f, c.urto / 900)); Fumo(c.urtoPunto, 2, 60, Hex(0xe8e0d0, 70), 12, 0.35f); } if (c.p.y > 1150) { c.p.y = OY - 40; c.p.x = std::max(SX + 40, std::min(DX_ - 40, c.p.x)); c.v.y = 100; } if (f.t > 11) f.via = true; if (f.via) mondo.Togli(f.corpo); }
        frutti.erase(std::remove_if(frutti.begin(), frutti.end(), [](const Frutto& f) { return f.via; }), frutti.end());
        if (frutti.empty() && mondo.corpi.size() > 40) mondo.corpi.clear();
    }
    void AggiornaForze(float dt) {
        for (auto& f : forze) {
            f.t += dt; float r = 60; f.scia.push_back(f.p); if (f.scia.size() > 26) f.scia.erase(f.scia.begin());
            if (f.tipo == FULMINE) { f.p.x += f.v.x * dt; r = 66; if (f.p.x < SX || f.p.x > DX_) f.via = true; }
            else { float y0 = f.p.y, yAt; if (!f.aTerra) { f.v.y = std::min(900.0f, f.v.y + 2000 * dt); f.p.y += f.v.y * dt; if (Atterra(f.p.x, y0, f.p.y, 6, yAt)) { f.p.y = yAt; f.aTerra = true; if (f.tipo == FUOCO) { f.t = 0; Stelle(f.p, 16, 460, Hex(0xffa040), 26); Scuoti(0.15f); } } if (f.p.y > 1140) { if (f.tipo == ACQUA) f.p.y = OY - 30; else f.via = true; } }
                else if (f.tipo == ACQUA) { f.p.x += f.dir * 560 * dt; if (f.p.x < SX + 30 || f.p.x > DX_ - 30) { f.p.x = std::max(SX + 30, std::min(DX_ - 30, f.p.x)); f.dir = -f.dir; } if (!SuPiano(f.p.x, f.p.y, 8)) { f.aTerra = false; f.v.y = 0; } if ((int)(f.t * 30) != (int)((f.t - dt) * 30)) Schizzi({ f.p.x, f.p.y - 10 }, 1, 260, Hex(0xb0e0ff), 9); }
                if (f.tipo == ACQUA && f.t > 5) f.via = true; if (f.tipo == FUOCO && f.aTerra) { r = 60 + 90 * std::min(1.0f, f.t * 3); if (f.t > 3.6f) f.via = true; } }
            for (auto& m : nemici) { if (m.via) continue; Vector2 c = Centro(m); bool preso = f.tipo == FUOCO && f.aTerra ? std::fabs(c.x - f.p.x) < r + 20 && std::fabs(m.y - f.p.y) < 40 : Vector2Distance(c, { f.p.x, f.p.y - (f.tipo == ACQUA ? 30.0f : 0.0f) }) < r + 14; if (preso) { m.via = true; Scaraventa(c, m.tipo, m.id, 1000, f.v.x >= 0 ? 1.0f : -1.0f); } }
            if (mo.vivo && f.scia.size() > 1 && Vector2Distance(CentroM(), f.p) < 0.4f * ScalaM() + 40 && (int)(f.t * 5) != (int)((f.t - dt) * 5)) ColpisciMostro(1.5f, f.p);
        }
        forze.erase(std::remove_if(forze.begin(), forze.end(), [](const Forza& f) { return f.via; }), forze.end());
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Creatura& m) { return m.via; }), nemici.end());
    }
    void Anima(float dt) override {
        AnimaFisica(dt);
        for (auto& e : dr) { if (!e.c) continue; if (&e == &dr[0] && InMorte()) { e.vy += 2000 * dt; e.y += e.vy * dt; e.x += e.vx * dt; } else if (!e.aTerra) { e.vy = std::min(820.0f, e.vy + GR * dt); float ny = e.y + e.vy * dt, yAt; if (e.vy > 0 && Atterra(e.x, e.y, ny, 20, yAt)) { e.y = yAt; e.vy = 0; e.aTerra = true; } else e.y = ny; Avvolgi(e.y); } if (e.aTerra) { e.vx = 0; if (InFesta()) { e.vy = -520; e.aTerra = false; } } }
    }
    void AnimaFisica(float dt) { if (!frutti.empty()) mondo.Passo(dt); for (auto& b : bolle) b.t += dt * 0.3f; }

    // ---------------- la guida automatica (dimostrazione e gemello): usa la stessa mappa delle creature ----------------
    Pad Pilota() override { return Guida(dr[0], true); }
    Pad Guida(Drago& e, bool io) {
        Pad p; if (e.tBotta > 0) return p; Vector2 eC = Centro(e); auto salta = [&]() { if (e.aTerra) p.bomba = p.bombaP = true; else if (e.vy < 0) p.bomba = true; }; auto verso = [&](float x) { if (std::fabs(x - e.x) > 14) p.x = x > e.x ? 1.0f : -1.0f; }; auto soffia = [&]() { if (e.tSoffia <= 0) p.fuoco = p.fuocoP = true; };
        if (!e.aTerra && e.vy < 0) p.bomba = true;
        // colpi in arrivo: si saltano
        for (auto& c : colpi) { Vector2 q{ c.p.x + c.v.x * 0.22f, c.p.y + c.v.y * 0.22f }; if (Vector2Distance(q, eC) < 105 || Vector2Distance(c.p, eC) < 100) { if (std::fabs(c.v.y) < 200) salta(); p.x = std::fabs(c.v.x) > 250 ? (c.p.x > e.x ? 0.0f : 0.0f) : c.p.x > e.x ? -1.0f : 1.0f; if (std::fabs(c.v.y) >= 200) p.x = c.p.x > e.x ? -1.0f : 1.0f; if (e.aria < 0 || p.x != 0) { e.aria = -1; return p; } } }
        if (mo.vivo) {
            Vector2 c = CentroM(); float dx = c.x - e.x, ax = std::fabs(dx), mezzo = 0.32f * ScalaM(); bool alto = c.y < e.y - 210 - AltM() * 0.3f, carica = STILE_M[mo.tipo] == 2 && mo.fase == 2;
            if (!e.aTerra && e.aria >= 0) e.aria = -1;
            if (carica && ax < 520 && mo.vx * -dx > 0) { salta(); if (ax < 300) p.x = -mo.dir; return p; }
            if (ax < mezzo + 190) { float via = dx > 0 ? -1.0f : 1.0f; if ((via < 0 && e.x < SX + 130) || (via > 0 && e.x > DX_ - 130)) { via = -via; salta(); } p.x = via; if (mo.fase == 4) { p.x = 0; if (dx * e.vista < 0) p.x = dx > 0 ? 1.0f : -1.0f; else soffia(); } return p; }
            if (dx * e.vista < 0) { p.x = dx > 0 ? 1.0f : -1.0f; return p; } if (ax > 480) verso(c.x); if (alto && ax < 520) salta(); soffia(); return p;
        }
        for (auto& m : nemici) {
            if (m.umore == STORDITO && m.tFermo <= 0) continue; float dx = m.x - e.x, dy = m.y - e.y, ax = std::fabs(dx);
            if (ax < 330 && std::fabs(dy) < 62) { if (dx * e.vista > 0) { soffia(); if (ax < 125) { p.x = dx > 0 ? -1.0f : 1.0f; salta(); } } else if (ax > 95) p.x = dx > 0 ? 1.0f : -1.0f; else { p.x = dx > 0 ? -1.0f : 1.0f; salta(); } if (m.tipo == RICCIO && m.umore == ATTACCA && ax < 230) salta(); e.aria = -1; return p; }
            if (ax < 130 && std::fabs(dy) < 185 && e.aTerra) { p.x = ax < 40 ? (e.x < 960 ? 1.0f : -1.0f) : dx > 0 ? -1.0f : 1.0f; e.aria = -1; return p; }
        }
        if (spettro && Vector2Distance({ pSpettro.x, pSpettro.y - 60 }, eC) < 300) p.x = pSpettro.x > e.x ? -1.0f : 1.0f;
        if (!e.aTerra) { if (e.aria >= 0) { p.x = 0; verso(Col(nodi[e.aria].c)); } return p; }
        // bersaglio: bolla piena, frutto, creatura
        int meta = -1; float best = 1e9f, tx = e.x; bool bolla = false; int qui = NodoSotto(e.x, e.y - 4); auto prova = [&](float x, float y, float peso, bool b) { float d = std::fabs(x - eC.x) + 1.6f * std::fabs(y - eC.y) + peso; if (d < best) { best = d; meta = NodoSotto(x, y); tx = x; bolla = b; } };
        for (auto& b : bolle) if (b.stato == 2) prova(b.p.x, b.p.y, io ? 0 : 250, true); if (io || mo.morto) for (auto& f : frutti) { Vector2 q = mondo.corpi[f.corpo].p; prova(q.x, q.y - 6, 60, false); }
        if (bolla) { float by = 1e9f; for (auto& b : bolle) if (b.stato == 2 && b.p.x == tx) by = b.p.y; if (std::fabs(tx - e.x) < 70 && by < e.y && e.y - by < 330) { verso(tx); salta(); return p; } }
        if (meta < 0) for (auto& m : nemici) { float x = m.x + (m.x > e.x ? -230.0f : 230.0f); x = std::max(SX + 40, std::min(DX_ - 40, x)); float d = std::fabs(m.x - e.x) + 1.8f * std::fabs(m.y - e.y); if (d < best) { best = d; if (std::fabs(m.y - e.y) < 60) { meta = qui; tx = std::fabs(m.x - e.x) > 420 ? m.x : e.x; if ((m.x - e.x) * e.vista < 0) tx = m.x; else if (std::fabs(m.x - e.x) < 560) soffia(); } else { meta = NodoSotto(x, m.y - 6); tx = x; } } }
        if (meta < 0) return p;
        const Arco* a = Strada(qui, meta); if (!a) { verso(tx); return p; }
        float cx = Col(nodi[qui].c), nx = Col(nodi[a->a].c); if (a->modo == 's') { if (std::fabs(cx - e.x) > 26) { verso(cx); return p; } e.aria = a->a; salta(); if (std::fabs(nx - e.x) > 90) verso(nx); } else { e.aria = a->modo == 'g' ? a->a : -1; verso(nx); }
        return p;
    }

    // ---------------- grafica ----------------
    struct Figura { std::unique_ptr<bestie::Vivo> v; std::string firma; bool usata = false; };
    std::map<int, Figura> figure; scu::Palco palco; amb::Fondale fondale; amb::Terreno terreno; int livTerreno = -1; uint64_t semeTerreno = 0; std::string firmaTerreno; float tVisto = 0;
    struct Posto { int k; Vector2 p; float alfa, scala, rot; };
    void PreparaGrafica() override {}
    static Color Sc_(Color c, float f) { return Color{ (unsigned char)std::min(255.0f, c.r * f), (unsigned char)std::min(255.0f, c.g * f), (unsigned char)std::min(255.0f, c.b * f), 255 }; }
    static Color Mx(Color a, Color b, float k) { return Color{ (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k), (unsigned char)(a.b + (b.b - a.b) * k), 255 }; }
    static bestie::ColoriDrago Scaglie(Color f, int k) { bestie::ColoriDrago c; if (k == 0 && f.r == 0xd0 && f.g == 0x54) return c; c.fianco = f; c.dorso = Sc_(f, 0.55f); c.macchie = Sc_(f, 0.28f); c.pancia = k == 0 ? Mx(f, { 250, 224, 180, 255 }, 0.8f) : Mx(f, { 236, 236, 208, 255 }, 0.8f); c.vela = Mx(f, WHITE, 0.2f); if (k == 1) c.iride = { 250, 210, 70, 255 }; return c; }
    // specie: 0-5 creature, 10-11 draghi, 20-29 mostri
    static std::unique_ptr<bestie::Vivo> Fai(int s, Color c) {
        switch (s) {
        case ROSPO: return bestie::CreaRospo(c, Mx(c, { 246, 226, 180, 255 }, 0.72f), SCALA_N[s]); case PIPISTRELLO: return bestie::CreaPipistrello(c, Mx(c, { 146, 70, 60, 255 }, 0.5f), SCALA_N[s]); case SCARABEO: return bestie::CreaScarabeo(c, SCALA_N[s]);
        case RICCIO: return bestie::CreaRiccio(c, SCALA_N[s]); case GOBLIN: return bestie::CreaGoblin(c, { 96, 62, 36, 255 }, SCALA_N[s]); case SPETTRO: return bestie::CreaSpettro(c, SCALA_N[s]);
        case 10: case 11: return bestie::CreaDrago(Scaglie(c, s - 10), 114);
        case 20: return bestie::CreaRospo(c, Mx(c, { 246, 226, 160, 255 }, 0.66f), SCALA_M[0]); case 21: return bestie::CreaRaganella(c, { 170, 40, 60, 255 }, { 240, 170, 28, 255 }, SCALA_M[1]); case 22: return bestie::CreaPipistrello(c, { 120, 30, 40, 255 }, SCALA_M[2]); case 23: return bestie::CreaScarabeo(c, SCALA_M[3]);
        case 24: return bestie::CreaGoblin(c, { 120, 40, 30, 255 }, SCALA_M[4]); case 25: return bestie::CreaMollosso(c, { 178, 132, 62, 255 }, SCALA_M[5]); case 27: return bestie::CreaSpettro(c, SCALA_M[7]); case 28: return bestie::CreaRiccio(c, SCALA_M[8]);
        default: { bestie::ColoriDrago d = Scaglie(c, 1); d.iride = s == 29 ? Color{ 255, 90, 20, 255 } : Color{ 240, 220, 60, 255 }; d.vela = s == 29 ? Color{ 130, 26, 20, 255 } : Mx(c, { 190, 230, 200, 255 }, 0.4f); if (s == 29) d.pancia = { 112, 76, 64, 255 }; return bestie::CreaDrago(d, SCALA_M[s - 20], 1); }
        }
    }
    int Metti(int id, int specie, const bestie::Moto& m, float dt, float misura = 1, float lampo = 0, float rolla = 0) {
        Color c = specie >= 20 ? ColoreDi(Elem("mostri", specie - 20), "colore", Hex(0x4a5626)) : specie >= 10 ? ColoreDi(Gen(), specie == 10 ? "scaglie1" : "scaglie2", specie == 10 ? Hex(0xd05420) : Hex(0x267aa0)) : ColoreDi(Elem("nemici", specie), "colore", Hex(0x5c582e));
        Figura& f = figure[id]; std::string fi = std::to_string(specie) + Esa(c); if (f.firma != fi) { f.v = Fai(specie, c); f.firma = fi; } f.usata = true;
        int n = std::max(1, std::min(40, (int)std::ceil(dt * 60 - 0.01f))); if (dt > 0) for (int i = 0; i < n; i++) f.v->Aggiorna(std::min(dt, n / 60.0f) / n, m);
        auto a = f.v->Attore(); a.unita *= misura; if (lampo > 0) { a.tinta = WHITE; a.mischia = 0.55f; } a.rolla += rolla; return palco.Aggiungi(a);
    }
    // disegna l'attore k con i piedi in p (oppure col centro in p)
    std::vector<scu::Attore> appunti;
    void Piedi(int k, Vector2 p, float unita, Vector2 centro, float alfa = 1) { palco.Posa_(k, { p.x + centro.x * unita, p.y - centro.y * unita }, alfa); }
    struct Messa { int k; Vector2 p; float unita; Vector2 centro; float alfa; bool alCentro; float ombra; };
    Messa Prepara_(int k, int id, Vector2 p, float misura, float alfa, bool alCentro, float ombra) { auto a = figure[id].v->Attore(); return { k, p, a.unita * misura, a.centro, alfa, alCentro, ombra }; }
    float SuoloSotto(float x, float y) const { for (int r = 1; r < A; r++) if (Riga(r) >= y - 6 && Piatta(x, r)) return Riga(r); return -1; }

    void Scena() override {
        float dt = std::max(0.0f, std::min(0.6f, tempo - tVisto)); tVisto = tempo; int lu = std::max(0, std::min(9, IntDi(Liv(), "luogo", (livello / 10) % 10))); float sm = (float)(lu * 3 + 2); Color tinta = ColoreDi(Liv(), "tinta", Hex(0x808080));
        if (!SfondoProprio()) { if (fondale.luogo != lu || !fondale.Pronto()) fondale.Prepara(lu, sm); else fondale.Affina(); fondale.Disegna(tempo, { (dr[0].x - 960) / 960, (dr[0].y - 600) / 600 }, 0.22f); }
        std::string ft = std::to_string(livello) + "/" + std::to_string(seme) + "/" + std::to_string(lu) + Esa(tinta) + std::to_string(IntDi(Liv(), "disegno", 0)); if (ft != firmaTerreno) { firmaTerreno = ft; terreno.Prepara(g.c, L, A, C, { 0, OY }, lu, (float)(livello % 17) + 1.3f, tinta); }
        terreno.Ombra({ 16, 22 }, 0.45f); terreno.Disegna();
        // ---- gli attori: posa e trucco ----
        palco.luci = amb::LuciDi(lu); palco.Inizia(); for (auto& f : figure) f.second.usata = false; std::vector<Messa> dietro, dentro; auto Az = [](Creatura& m) { using namespace bestie; return m.umore == PREPARA ? CARICA : m.umore == ATTACCA ? ATTACCO : m.umore == ::arcade::sala::STORDITO ? bestie::STORDITO : m.umore == ALLERTA && m.tipo == GOBLIN ? RUGGITO : FERMO; };
        for (auto& m : nemici) {
            bestie::Moto q; q.pos = { m.x, m.y }; q.vel = { m.vx, m.vy }; q.aTerra = m.aTerra; q.verso = m.dir; q.azione = Az(m); q.tAzione = m.tUmore; q.ira = m.arrabbiato ? 1.0f : m.umore == CACCIA ? 0.25f : 0; if (m.umore != PATTUGLIA) { const Drago& d = Vicino({ m.x, m.y }); q.haBersaglio = true; q.bersaglio = Centro(d); }
            if (m.tipo == PIPISTRELLO) { q.aTerra = false; } int k = Metti(m.id, m.tipo, q, dt); dietro.push_back(Prepara_(k, m.id, { m.x, m.y }, 1, 1, false, 34));
        }
        for (auto& b : bolle) if (b.stato == 2) { bestie::Moto q; q.pos = b.p; q.azione = bestie::PRESO; q.tAzione = b.t; q.aTerra = b.tipo == RICCIO || b.tipo == SCARABEO; q.verso = b.chi % 2 ? 1 : -1; q.ira = b.t / std::max(1.0f, NumDi(Liv(), "tenuta", 7)); int k = Metti(b.chi, b.tipo, q, dt, 0.66f); dentro.push_back(Prepara_(k, b.chi, b.p, 0.66f, 1, true, 0)); }
        for (auto& l : lanciate) { bestie::Moto q; q.pos = l.p; q.vel = l.v; q.aTerra = false; q.azione = bestie::COLPITO; q.tAzione = l.t; q.verso = l.v.x > 0 ? -1 : 1; int k = Metti(l.id, l.tipo, q, dt, 0.9f, 0, l.t * 620 * (l.v.x > 0 ? -1.0f : 1.0f)); dietro.push_back(Prepara_(k, l.id, l.p, 0.9f, 1, true, 0)); }
        if (mo.vivo || (mo.morto && mo.tFase < 1.6f)) { bestie::Moto q; q.pos = { mo.x, mo.y }; q.vel = { mo.vx, mo.vy }; q.aTerra = mo.aTerra; q.verso = mo.dir; q.haBersaglio = true; q.bersaglio = Centro(Vicino(CentroM())); q.ira = mo.vivo ? 0.7f * (1 - mo.e / mo.eMax) : 0; using namespace bestie; q.azione = mo.morto ? COLPITO : mo.fase == 1 ? (STILE_M[mo.tipo] == 1 ? RUGGITO : CARICA) : mo.fase == 2 && (mo.mossa == 1 || STILE_M[mo.tipo] != 0) ? ATTACCO : mo.fase == 4 ? bestie::STORDITO : FERMO; q.tAzione = mo.fase == 1 ? std::max(0.0f, 0.7f - mo.tFase) : mo.fase == 2 ? std::max(0.0f, 0.55f - mo.tFase) : tempo; if (mo.morto) q.tAzione = mo.tFase; float mis = mo.morto ? std::max(0.05f, 1 - std::max(0.0f, mo.tFase - 0.7f) / 0.9f) : 1.0f; int k = Metti(9, 20 + mo.tipo, q, dt, mis, mo.tLampo); dietro.insert(dietro.begin(), Prepara_(k, 9, { mo.x, mo.y }, mis, 1, false, 0.34f * ScalaM())); }
        if (spettro) { bestie::Moto q; q.pos = pSpettro; q.verso = dr[0].x > pSpettro.x ? 1 : -1; q.vel = { q.verso * 120.0f, 0 }; q.aTerra = false; q.haBersaglio = true; q.bersaglio = Centro(dr[0]); if (Vector2Distance(pSpettro, { dr[0].x, dr[0].y }) < 260) q.azione = bestie::ATTACCO; int k = Metti(8, SPETTRO, q, dt); dietro.push_back(Prepara_(k, 8, pSpettro, 1, 0.9f, false, 0)); }
        std::vector<Messa> draghi; bool proprio = Gen().contains("grafica") && Gen()["grafica"].is_string() && !Gen()["grafica"].get<std::string>().empty();
        for (int i = 1; i >= 0; i--) if (dr[i].c && !(i == 0 && proprio)) { const Drago& e = dr[i]; bool morto = i == 0 && InMorte(); bestie::Moto q; q.pos = { e.x, e.y }; q.vel = { InGioco() || morto ? e.vx : 0.0f, e.vy }; q.aTerra = e.aTerra; q.verso = e.vista; using namespace bestie; q.azione = morto || e.tBotta > 0 ? COLPITO : InFesta() ? bestie::FESTA : e.tSoffia > 0.02f ? ATTACCO : FERMO; q.tAzione = morto ? 1.8f - FaseT() : e.tBotta > 0 ? 4 - e.tBotta : InFesta() ? 2.4f - FaseT() : 0.27f - e.tSoffia; Vector2 bs{ 0, 0 }; float bd = 700; for (auto& m : nemici) { float dd = Vector2Distance(Centro(m), Centro(e)); if (dd < bd) { bd = dd; bs = Centro(m); } } if (mo.vivo) { bd = 1; bs = CentroM(); } if (bd < 700) { q.haBersaglio = true; q.bersaglio = bs; }
            int sp = 10 + ((i + giocatore) % 2), id = 1 + i; int k = Metti(id, sp, q, dt); float al = e.tInv > 0 && InGioco() && ((int)(e.tInv * 12)) % 2 ? 0.45f : 1.0f; draghi.push_back(Prepara_(k, id, { e.x, e.y }, 1, al, false, 40)); }
        for (auto it = figure.begin(); it != figure.end();) if (!it->second.usata && it->first >= 100) it = figure.erase(it); else ++it;
        palco.Recita(tempo);
        // ---- ombre a terra ----
        auto Ombra = [&](const Messa& m) { if (m.ombra <= 0) return; float s = SuoloSotto(m.p.x, m.p.y); if (s < 0) return; float h = std::min(1.0f, (s - m.p.y) / 260); if (h < 0) h = 0; amb::Macchia(0, { m.p.x, s + 3 }, m.ombra * (1 - 0.45f * h) * 0.52f, Color{ 0, 0, 0, (unsigned char)(190 * (1 - 0.8f * h) * m.alfa) }, 0, 3.0f); };
        for (auto& m : dietro) Ombra(m); for (auto& m : draghi) Ombra(m);
        // nei mondi bui un chiarore stacca i personaggi dallo sfondo
        static const unsigned char CHIARO[10] = { 0, 26, 74, 30, 0, 44, 0, 62, 0, 56 }; if (CHIARO[lu]) { BeginBlendMode(BLEND_ADDITIVE); for (auto* v : { &dietro, &draghi }) for (auto& m : *v) amb::Macchia(0, { m.p.x, m.p.y - (m.alCentro ? 0.0f : 44.0f) }, std::max(105.0f, m.ombra * 1.9f), Color{ 150, 180, 230, CHIARO[lu] }); EndBlendMode(); }
        auto Posa = [&](const Messa& m) { if (m.alCentro) palco.Posa_(m.k, { m.p.x + (m.centro.x * 0.0f) * m.unita, m.p.y }, m.alfa); else Piedi(m.k, m.p, m.unita, m.centro, m.alfa); };
        // ---- frutta ----
        for (auto& f : frutti) { const fis::Corpo& c = mondo.corpi[f.corpo]; if (f.t > 8 && ((int)(f.t * 8)) % 2) continue; float k = std::min(1.0f, 0.3f + f.t * 4), s = SuoloSotto(c.p.x, c.p.y); if (s > 0 && s - c.p.y < 120) amb::Macchia(0, { c.p.x, s + 2 }, 15, Color{ 0, 0, 0, (unsigned char)(170 * (1 - (s - c.p.y - 20) / 130)) }, 0, 2.6f); if (f.cosa >= cose::GEMMA_ROSSA) { BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, c.p, 62, Color{ 255, 240, 190, (unsigned char)(90 + 40 * std::sin(tempo * 6)) }); EndBlendMode(); } cose::Disegna(f.cosa, c.p, 62 * k, f.cosa >= cose::AMPOLLA_ROSSA ? 12 * std::sin(tempo * 3) : c.a * RAD2DEG); }
        // ---- creature e draghi ----
        bool pro[SPECIE]; for (int t = 0; t < SPECIE; t++) { const json& j = Elem("nemici", t); pro[t] = j.contains("grafica") && j["grafica"].is_string() && !j["grafica"].get<std::string>().empty(); }
        size_t ix = mo.vivo || (mo.morto && mo.tFase < 1.6f) ? 1 : 0; if (ix && !DisegnaGrafica(Elem("mostri", mo.tipo), CentroM(), AltM(), "corsa|fermo", tempo, mo.dir < 0)) Posa(dietro[0]);
        for (size_t i = ix; i < dietro.size(); i++) { size_t n = i - ix; if (n < nemici.size() && pro[nemici[n].tipo] && DisegnaGrafica(Elem("nemici", nemici[n].tipo), Centro(nemici[n]), 84, "corsa|fermo", tempo, nemici[n].dir < 0)) continue; Posa(dietro[i]); }
        if (proprio && dr[0].c) { const Drago& e = dr[0]; EroeProprio({ e.x, e.y - 52 }, 108, InMorte() ? "colpito" : InFesta() ? "festa" : e.tSoffia > 0.1f ? "attacco" : !e.aTerra ? "salto" : std::fabs(e.vx) > 20 ? "corsa" : "fermo", e.vista < 0); }
        for (auto& m : draghi) Posa(m);
        DisegnaColpi();
        // ---- bolle, davanti a tutto ----
        for (size_t i = 0, n = 0; i < bolle.size(); i++) if (bolle[i].stato == 2 && n < dentro.size()) Posa(dentro[n++]);
        for (auto& b : bolle) if (b.magia) DisegnaMagia(b.magia, b.p, 1);
        amb::IniziaBolle(tempo); float tenuta = std::max(1.0f, NumDi(Liv(), "tenuta", 7));
        for (auto& b : bolle) { float r = RB * (b.stato == 0 ? std::min(1.0f, 0.35f + b.t * 4) : 1.0f), v = Vector2Length(b.v), al = b.stato == 0 ? std::min(0.32f, v / 3600) : 0, on = 0.035f * std::sin(b.t * 6 + b.giro) + b.molle; float an = b.stato == 0 ? 0.0f : 20 * std::sin(b.t + b.giro); Color c{ 190, 232, 255, 255 }; float ri = 0.0f; if (b.stato == 2) { float k = b.t / tenuta; c = k < 0.5f ? Color{ 170, 240, 170, 255 } : k < 0.8f ? Color{ 255, 220, 120, 255 } : Color{ 255, 120, 90, 255 }; ri = 0.25f + 0.3f * k; if (k > 0.8f) on += 0.05f * std::sin(b.t * 34); } if (b.magia) { c = b.magia == FULMINE ? Color{ 170, 200, 255, 255 } : b.magia == FUOCO ? Color{ 255, 170, 90, 255 } : Color{ 110, 190, 255, 255 }; ri = 0.3f; } amb::Bolla(b.p, r, { 1 + al + on, 1 - al - on }, an, c, ri, b.giro); }
        amb::FineBolle(); DisegnaForze();
        // ---- segni sopra la testa ----
        for (auto& m : nemici) if (m.tSegno > 0 && m.segno) { float k = std::min(1.0f, m.tSegno * 4); Scritta(std::string(1, m.segno), m.x, m.y - 112 - 10 * k, 48, ConAlfa(m.segno == '!' ? Hex(0xff5a3a) : Hex(0xffe066), k), 0); }
        if (mo.fase == 4 && mo.vivo) for (int i = 0; i < 4; i++) amb::Macchia(4, { mo.x + std::cos(tempo * 4 + i * 1.57f) * 90, mo.y - AltM() - 10 + 16 * std::sin(tempo * 4 + i * 1.57f) }, 24, Hex(0xffe066), tempo * 90);
        if (InMorte()) amb::Macchia(0, { 960, 540 }, 1100, Color{ 60, 0, 0, 60 });
    }
    void DisegnaMagia(int k, Vector2 p, float s) {
        BeginBlendMode(BLEND_ADDITIVE);
        if (k == FULMINE) { amb::Macchia(0, p, 54 * s, Hex(0x5a8aff, 150)); for (int i = 0; i < 3; i++) Saetta({ p.x - 22 * s, p.y + Vis(-20, 20) }, { p.x + 22 * s, p.y + Vis(-20, 20) }, 3, 8, Hex(0xd8e8ff)); }
        else if (k == FUOCO) { for (int i = 0; i < 7; i++) { float q = std::fmod(tempo * 1.7f + i * 0.143f, 1.0f); amb::Macchia(1, { p.x + 11 * std::sin(i * 2.4f + tempo * 3) * s, p.y + (22 - 46 * q) * s }, (24 - 15 * q) * s, Color{ 255, (unsigned char)(190 - 130 * q), (unsigned char)(70 - 60 * q), (unsigned char)(230 * (1 - q)) }, i * 50.0f + tempo * 60); } }
        else { for (int i = 0; i < 6; i++) amb::Macchia(0, { p.x + 16 * std::sin(tempo * 2.2f + i * 1.05f) * s, p.y + (8 + 9 * std::cos(tempo * 2.9f + i * 2.0f)) * s }, 26 * s, Hex(0x2a80ff, 130)); EndBlendMode(); for (int i = 0; i < 4; i++) amb::Macchia(2, { p.x + 15 * std::sin(tempo * 2 + i * 1.6f) * s, p.y + (6 + 12 * std::cos(tempo * 2.4f + i * 1.9f)) * s }, 13 * s, Hex(0x8ad0ff)); return; }
        EndBlendMode();
    }
    static void Saetta(Vector2 a, Vector2 b, float w, float disordine, Color c, int n = 9) { Vector2 pr = a, d = Vector2Subtract(b, a), o = Vector2Normalize({ -d.y, d.x }); for (int i = 1; i <= n; i++) { float k = (float)i / n, q = i == n ? 0 : Vis(-disordine, disordine); Vector2 p{ a.x + d.x * k + o.x * q, a.y + d.y * k + o.y * q }; DrawLineEx(pr, p, w * 3.2f, ConAlfa(c, 0.22f)); DrawLineEx(pr, p, w, c); pr = p; } }
    void DisegnaColpi() {
        for (auto& c : colpi) {
            float an = std::atan2(c.v.y, c.v.x) * RAD2DEG;
            if (c.tipo == 0) cose::Disegna(cose::PIETRA, c.p, c.r * 2.9f, c.t * 560);
            else if (c.tipo == 1) { for (int i = 4; i >= 0; i--) amb::Macchia(2, { c.p.x - c.v.x * 0.016f * i, c.p.y - c.v.y * 0.016f * i + 3 * std::sin(c.t * 20 + i) }, c.r * (1.35f - 0.2f * i), Hex(0x9ad83a, 255 - 45 * i), an, 1.1f); BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, c.p, c.r * 3, Hex(0x6aa020, 110)); EndBlendMode(); }
            else if (c.tipo == 2) { BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, c.p, c.r * 4, Hex(0xff6a1a, 130)); for (int i = 0; i < 8; i++) { float k = i / 8.0f; amb::Macchia(1, { c.p.x - c.v.x * 0.10f * k + 5 * std::sin(c.t * 24 + i * 2), c.p.y - c.v.y * 0.10f * k }, c.r * (1.5f - k), Color{ 255, (unsigned char)(200 - 150 * k), (unsigned char)(80 - 70 * k), (unsigned char)(220 * (1 - k)) }, c.t * 300 + i * 40); } EndBlendMode(); }
            else if (c.tipo == 3) { for (int i = 0; i < 6; i++) amb::Macchia(1, { c.p.x - (c.v.x > 0 ? 1 : -1) * i * 13.0f, c.p.y + 10 - 8 * std::sin(c.t * 14 + i) }, 34 - i * 3.0f, Hex(0xe0d4ba, 200 - 30 * i), c.t * 200 + i * 60); BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, c.p, 60, Hex(0xffc060, 120)); EndBlendMode(); }
            else if (c.tipo == 4) { BeginBlendMode(BLEND_ADDITIVE); amb::Macchia(0, c.p, c.r * 3.4f, Hex(0x60b0ff, 150)); amb::Macchia(4, c.p, c.r * 2.2f, Hex(0xd8f4ff), c.t * 140); amb::Macchia(4, c.p, c.r * 1.7f, Hex(0xd8f4ff), c.t * 140 + 45); EndBlendMode(); }
            else { BeginBlendMode(BLEND_ADDITIVE); for (int i = 0; i < 3; i++) amb::Macchia(3, { c.p.x - c.v.x * 0.03f * i, c.p.y - c.v.y * 0.03f * i }, c.r * (1.7f - 0.3f * i), Hex(0xc0ffe0, 200 - 50 * i), an + c.t * 500, 0.65f); EndBlendMode(); }
        }
    }
    void DisegnaForze() {
        for (auto& f : forze) {
            if (f.tipo == FULMINE) { BeginBlendMode(BLEND_ADDITIVE); Vector2 c = f.scia.empty() ? f.p : f.scia.front(); for (int i = 0; i < 4; i++) Saetta(c, f.p, 4.0f - i * 0.6f, 34, i ? Hex(0x8ab0ff, 200) : Hex(0xffffff), 14); amb::Macchia(0, f.p, 150, Hex(0x6a9aff, 190)); amb::Macchia(4, f.p, 90, WHITE, tempo * 400); EndBlendMode(); }
            else if (f.tipo == FUOCO) { BeginBlendMode(BLEND_ADDITIVE); float w = f.aTerra ? 60 + 90 * std::min(1.0f, f.t * 3) : 20, sp = f.aTerra ? std::min(1.0f, (3.6f - f.t) * 2) : 1; for (int i = 0; i < 26; i++) { float q = std::fmod(tempo * 1.5f + i * 0.377f, 1.0f), x = f.p.x + (((i * 37) % 26) / 13.0f - 1) * w; if (f.aTerra && !Piatta(x, (int)std::lround((f.p.y - OY) / C))) continue; amb::Macchia(1, { x + 7 * std::sin(tempo * 5 + i), f.p.y - 6 - 82 * q * sp }, (34 - 22 * q) * sp, Color{ 255, (unsigned char)(200 - 150 * q), (unsigned char)(70 - 64 * q), (unsigned char)(210 * (1 - q)) }, i * 47.0f + tempo * 80); } amb::Macchia(0, { f.p.x, f.p.y - 30 }, 190, Hex(0xff7a20, (int)(110 * sp)), 0, 1.5f); EndBlendMode(); }
            else { int n = (int)f.scia.size(); for (int i = 0; i < n; i++) { float k = (float)(i + 1) / n; Vector2 q = f.scia[i]; amb::Macchia(2, { q.x, q.y - 14 - 12 * k + 4 * std::sin(tempo * 18 + i) }, 12 + 26 * k, Hex(0x4aa8f0, (int)(90 + 130 * k)), 0, 1.25f); } for (int i = 0; i < 5; i++) amb::Macchia(1, { f.p.x + f.dir * (8.0f + i * 6), f.p.y - 40 - 10 * std::sin(tempo * 13 + i * 2) }, 19, Hex(0xf0faff, 210), i * 70.0f + tempo * 200); }
        }
    }
    void HudExtra() override {
        int n = (int)nemici.size(); for (auto& b : bolle) if (b.stato == 2) n++;
        if (!mo.vivo) Scritta("CREATURE " + std::to_string(n), 470, 46, 28, fretta ? Hex(0xff6a4a) : Hex(0x9ae86a), -1);
        for (int k = 0; k < 3; k++) if (poteri[k]) cose::Disegna(cose::AMPOLLA_ROSSA + k, { 700.0f + k * 46, 48 }, 48);
        if (mo.vivo || mo.morto) { float k = std::max(0.0f, mo.e / mo.eMax), x = 560, w = 800, y = 1034; DrawRectangleRounded({ x - 6, y - 6, w + 12, 42 }, 0.5f, 8, Hex(0x0a0a14, 215)); DrawRectangleGradientH((int)x, (int)y, (int)(w * k), 30, Hex(0xe07a2a), Hex(0xb81a1a)); DrawRectangle((int)x, (int)y, (int)(w * k), 9, Hex(0xffffff, 50)); Scritta(TestoDi(Elem("mostri", mo.tipo), "nome", NOMI_M[mo.tipo]), 960, y + 15, 24, Hex(0xfff0dc), 0); }
    }
    float DurataFesta() const override { return 2.4f; }
    Texture2D tVita{}; std::string firmaVita;
    void DisegnaVita(float x, float y, float s) override {
        // il musetto del drago, fotografato una volta
        Color c = ColoreDi(Gen(), giocatore ? "scaglie2" : "scaglie1", giocatore ? Hex(0x267aa0) : Hex(0xd05420)); std::string f = Esa(c); if (f != firmaVita) { firmaVita = f; auto v = Fai(10 + giocatore, c); bestie::Moto m; for (int i = 0; i < 30; i++) v->Aggiorna(1 / 60.0f, m); scu::Palco& p = vitaPalco; auto a = v->Attore(); a.centro = { 0.22f, 1.02f }; a.mezzo = 0.30f; a.unita = 220; a.giro = 38; p.Inizia(); p.Aggiungi(a); p.Recita(0); Image im = p.Foto(0); if (tVita.id) UnloadTexture(tVita); tVita = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&tVita); SetTextureFilter(tVita, TEXTURE_FILTER_TRILINEAR); }
        DrawTexturePro(tVita, { 0, 0, (float)tVita.width, (float)tVita.height }, { x, y, 54 * s, 54 * s }, { 27 * s, 27 * s }, 0, WHITE);
    }
    scu::Palco vitaPalco;
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaSchiuma() { return std::unique_ptr<GiocoArcade>(new Schiuma()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaSchiuma() { return sala::CreaSchiuma(); }
}  // namespace arcade
