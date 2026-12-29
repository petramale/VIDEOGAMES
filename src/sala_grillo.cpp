// GRILLO VENTAGLIO E I CANCELLETTI ROTANTI - labirinto con le porte girevoli (genere dei labirinti con i cancelli, 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// Grillo Ventaglio, un grillo verde con le ali a ventaglio, raccoglie il polline nel giardino delle aiuole.
// Nel labirinto ci sono i CANCELLETTI ROTANTI: Grillo li spinge e li gira passando, gli insetti no,
// cosi' puo' chiudere loro la strada. I cuori presi quando sono blu aumentano il moltiplicatore,
// le lettere F-I-O-R-E (che restano da un livello all'altro) danno una vita in piu'. I funghetti velenosi
// sono da evitare: gli insetti che ci vanno sopra li distruggono e tornano nella tana.
// Gli insetti escono dalla tana uno alla volta (il bordo che si illumina segna il tempo); quando sono
// usciti tutti, sulla porta compare un ortaggio: mangiarlo li congela per qualche secondo.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <deque>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { POLLINE = 1, CUORE = 2, LETTERA = 3, FUNGO = 4 };
const char* PAROLA = "FIORE";
struct Cancello { int x, y, o; float ang; };   // o: 0 si passa in orizzontale, 1 in verticale
struct Insetto { Mobile m; int el = 0, tipo = 0; float tAttesa = 0; bool fuori = false; int vista = 0; };

const char* NOMI_INS[4] = { "Scarabeo Brontolo", "Vespa Pungiglia", "Ragno Zampalunga", "Zanzara Ronzina" };
const char* COL_INS[4] = { "#d83a3a", "#ffc21a", "#7a4ad8", "#3ab0c8" };

static Color HexS(const std::string& s) { unsigned v = 0; if (s.size() > 1) sscanf(s.c_str() + 1, "%x", &v); return Hex(v); }

class Grillo : public Sala {
public:
    const char* Nome() const override { return "grillo"; }
    std::string Titolo() const override { return "Grillo Ventaglio e i Cancelletti Rotanti"; }
    std::string NomeEroe() const override { return "Grillo Ventaglio"; }
    const char* Missione() const override { return "Raccogli tutto il polline: gira i cancelletti per chiudere la strada agli insetti!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD o levetta: Grillo corre nel labirinto",
                 "I cancelletti verdi girano quando ci passi: gli insetti non li possono spingere",
                 "Cuori presi quando sono BLU: moltiplicatore x2, x3, x5",
                 "Lettere F-I-O-R-E: vita in piu'. Evita i funghetti velenosi!",
                 "Quando tutti gli insetti sono usciti, mangia l'ortaggio sulla porta: li congela" };
    }
    json GeneralePredefinito() const override {
        return { { "colore", "#5ac83a" }, { "ali", "#a8f0ff" }, { "velocitaEroe", 6.0 }, { "puntiPolline", 10 }, { "puntiCuore", 100 },
                 { "puntiLettera", 300 }, { "puntiOrtaggio", 1000 }, { "gelo", 6 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("colore", "Colore di Grillo"), Cn("ali", "Colore delle ali"), N("velocitaEroe", "Velocita' (caselle al secondo)", 3, 12, 0.1, "%.1f"),
                             N("puntiPolline", "Punti del polline (per il moltiplicatore)", 0, 200, 1), N("puntiCuore", "Punti di un cuore", 0, 5000, 10),
                             N("puntiLettera", "Punti di una lettera", 0, 5000, 10), N("puntiOrtaggio", "Punti dell'ortaggio", 0, 20000, 100),
                             N("gelo", "Secondi di gelo dopo l'ortaggio", 0, 20, 0.5, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "L'Aiuola delle Margherite", "Il Prato dei Trifogli", "Il Roseto", "L'Orto della Nonna", "Lo Stagno delle Ninfee",
                                 "Il Campo di Girasoli", "Il Bosco di Felci", "Il Giardino d'Inverno", "La Serra Tropicale", "Il Giardino del Re" };
        const char* siepi[10] = { "#4aa83a", "#3a9a5a", "#c84a6a", "#7a9a3a", "#3a8aa8", "#c8a83a", "#2a7a4a", "#8ab0c8", "#3ab07a", "#a83ac8" };
        const char* prati[10] = { "#2a4a1a", "#1f4028", "#4a2a30", "#3a3a1a", "#1a3a48", "#4a4020", "#1a3020", "#3a4858", "#1a4030", "#3a2048" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "larghezza", k < 4 ? 23 : 27 }, { "altezza", 19 }, { "cancelli", 10 + k / 2 },
                          { "insetti", std::min(4, 3 + k / 3) }, { "uscita", std::max(3.0, 8.0 - k * 0.5) }, { "funghi", 2 + k / 2 }, { "cuori", 3 },
                          { "stile", k == 3 ? 5 : k == 7 ? 4 : k == 9 ? 1 : 0 }, { "siepe", siepi[k] }, { "prato", prati[k] },
                          { "ortaggio", k % 5 }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 800 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del giardino (0 = nuova ogni partita)", 0, 99999, 1), N("larghezza", "Larghezza (caselle)", 19, 35, 4),
                             N("altezza", "Altezza (caselle)", 15, 25, 2), N("cancelli", "Cancelletti rotanti", 0, 30, 1), N("insetti", "Insetti in gioco", 0, 8, 1),
                             N("uscita", "Secondi fra un insetto e l'altro", 1, 30, 0.5, "%.1f"), N("funghi", "Funghetti velenosi", 0, 20, 1), N("cuori", "Cuori", 0, 10, 1),
                             Sc("stile", "Stile delle siepi", { "Siepe", "Mattoni", "Neon", "Pietra", "Ghiaccio", "Legno" }), Cn("siepe", "Colore delle siepi"),
                             Cn("prato", "Colore dei sentieri"), Sc("ortaggio", "Ortaggio bonus", { "Pomodoro", "Carota", "Melanzana", "Zucca", "Peperone" }) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("insetti", "Insetti", true,
                                   "Gli insetti che escono dalla tana: nome, aspetto, colore, come inseguono Grillo e quanto sono veloci.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Sc("forma", "Aspetto", { "Scarabeo", "Vespa", "Ragno", "Zanzara" }), Cn("colore", "Colore"),
                                                 Sc("comportamento", "Comportamento", { "Insegue", "Anticipa", "A caso", "Timido" }), N("velocita", "Velocita' (% di Grillo)", 30, 200, 5) }),
                                   1, 8, "Insetto"));
        json s = json::array();
        for (int k = 0; k < 4; k++) s.push_back({ { "nome", NOMI_INS[k] }, { "forma", k }, { "colore", COL_INS[k] }, { "comportamento", k }, { "velocita", 88 + k * 3 } });
        pred["insetti"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gr_polline", "Polline" }, { "gr_cuore", "Cuore" }, { "gr_lettera", "Lettera" }, { "gr_cancello", "Cancelletto girato" },
                 { "gr_uscita", "Un insetto esce dalla tana" }, { "gr_ortaggio", "Ortaggio (gelo)" }, { "gr_fungo", "Fungo distrutto" } };
    }
    void CreaSuoni() override {
        CreaSuono("gr_polline", 0.07f, [](float t) { return 0.18f * Onda(0, (1200 + 1800 * t) * t) * 0.7f * Inviluppo(t, 0, 0.07f, 1.5f); });
        CreaSuono("gr_cuore", 0.4f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 10)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("gr_lettera", 0.6f, [](float t) { static const float m[] = { 784, 1047, 1319, 1568, 2093 }; int n = std::min(4, (int)(t * 9)); return 0.2f * Onda(0, m[n] * t) * 0.7f * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("gr_cancello", 0.18f, [](float t) { return 0.2f * Onda(1, (180 + 120 * t) * t) * Inviluppo(t, 0, 0.18f, 2) + 0.08f * Rumore() * Inviluppo(t, 0, 0.05f, 3); });
        CreaSuono("gr_uscita", 0.5f, [](float t) { return 0.16f * Onda(2, (220 + 60 * std::sin(t * 70)) * t) * Inviluppo(t, 0.02f, 0.5f, 1.2f); });
        CreaSuono("gr_ortaggio", 0.9f, [](float t) { return 0.2f * Onda(3, (1600 - 1200 * t) * t) * Inviluppo(t, 0, 0.9f, 1) + 0.1f * Onda(0, (2400 - 1600 * t) * t) * Inviluppo(t, 0, 0.6f, 1.4f); });
        CreaSuono("gr_fungo", 0.4f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.4f, 2) + 0.15f * Onda(3, 90 * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Grillo - Tema", 140, 8, "E5:1 G5:1 A5:1 B5:1 A5:1 G5:1 E5:2 D5:1 E5:1 G5:1 A5:1 G5:2 R:2 E5:1 G5:1 A5:1 C6:1 B5:1 A5:1 G5:1 B5:1 A5:4 R:4",
                    "A3:1 C4:1 E4:1 C4:1 G3:1 B3:1 D4:1 B3:1", "A1:1 A2:1 E2:1 A2:1 G1:1 G2:1 D2:1 G2:1", "K.hKS.h.K.hKS.hh", 0, 1),
            Componi("Grillo - Salti nel prato", 152, 8, "C6:1 B5:1 A5:1 G5:1 A5:1 B5:1 C6:2 E6:1 D6:1 C6:1 B5:1 A5:2 G5:2 F5:1 G5:1 A5:1 C6:1 B5:1 G5:1 E5:1 D5:1 C5:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 C5:1 A4:1", "C2:1 G2:1 C3:1 G2:1 F2:1 C3:1 F3:1 C3:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Grillo - Notte di lucciole", 118, 8, "D5:2 F5:1 A5:1 G5:2 E5:2 F5:1 D5:1 E5:1 C5:1 D5:4 A4:1 D5:1 F5:1 A5:1 C6:2 A5:2 G5:1 E5:1 F5:1 E5:1 D5:4",
                    "D4:2 A4:2 C4:2 G4:2 A#3:2 F4:2 A3:2 E4:2", "D2:1 A2:1 D3:1 A2:1 C2:1 G2:1 C3:1 G2:1", "K.h.S.h.K.h.S.hh"),
            Componi("Grillo - Il giardino del re", 158, 8, "G5:1 B5:1 D6:1 B5:1 C6:1 A5:1 F#5:2 G5:1 B5:1 D6:1 G6:1 F#6:2 D6:2 E6:1 C6:1 A5:1 C6:1 B5:1 G5:1 A5:1 F#5:1 G5:4",
                    "G3:1 B3:1 D4:1 B3:1 D4:1 F#4:1 A4:1 F#4:1", "G1:1 G2:1 G1:1 G2:1 D2:1 D3:1 D2:1 D3:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    Griglia g;
    std::vector<unsigned char> ogg;      // POLLINE, CUORE, LETTERA, FUNGO
    std::vector<int> letteraDi;          // per le caselle LETTERA: quale lettera (0..4)
    std::vector<int> cancIdx;            // indice del cancelletto per casella (-1)
    std::vector<Cancello> cancelli;
    std::vector<Insetto> ins;
    Mobile eroe;
    int vista = 2;
    int rimasti = 0, molt = 1, lettere = 0, usciti = 0;
    float tUscita = 0, tGelo = 0, tLiv = 0;
    bool ortaggio = false, ortaggioPreso = false;
    float cella = 40;
    Vector2 orig{ 0, 0 };
    int casaX = 0, casaY = 0, portaX = 0, portaY = 0, startX = 0, startY = 0;
    Texture2D tMuri{}, tGrillo[2]{}, tIns[4][2]{}, tPolline{}, tCuoreB{}, tCuoreR{}, tFungo{}, tFiore{}, tOrt[5]{};
    std::string firma, firmaMuri;

    // ---------------- grafica ----------------
    static void DipingiGrillo(K& c, const std::string& col, const std::string& ali, int fo) {
        // visto dall'alto, testa a destra
        c.save(); c.translate(128, 128);
        float z = fo ? 8.0f : -8.0f;
        // zampe posteriori grandi (a zig-zag) e zampette
        for (int s = -1; s <= 1; s += 2) {
            Arto3(c, -10, s * 22.0f, -46, s * (62.0f + z), -92, s * 40.0f, 12, sh(col, -0.15f));
            Arto3(c, 26, s * 18.0f, 30 + z, s * 46.0f, 52, s * 58.0f, 8, sh(col, -0.2f));
            Arto3(c, 8, s * 20.0f, 0 - z, s * 50.0f, -12, s * 64.0f, 8, sh(col, -0.2f));
        }
        Ovale(c, -30, 0, 62, 30, col);                       // addome
        for (int i = 0; i < 4; i++) Curva(c, -70.0f + i * 18, -24, -64.0f + i * 18, 0, -70.0f + i * 18, 24, 3, sh(col, -0.3f));
        // ali a ventaglio
        for (int s = -1; s <= 1; s += 2) {
            c.beginPath(); c.moveTo(20, s * 4.0f); c.quadraticCurveTo(-30, s * 46.0f, -96, s * 20.0f); c.quadraticCurveTo(-40, s * 4.0f, 20, s * 4.0f); c.closePath();
            c.fillStyle(lg(20, 0, -96, 0, { "rgba(255,255,255,0.85)", ali, sh(ali, -0.2f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
            for (int k = 0; k < 4; k++) Linea(c, 16, s * 4.0f, -88.0f + k * 8, s * (16.0f + k * 7), 2, "rgba(40,90,120,0.6)");
        }
        Ovale(c, 34, 0, 26, 22, sh(col, 0.08f));             // torace
        Ovale(c, 66, 0, 24, 24, col);                        // testa
        for (int s = -1; s <= 1; s += 2) {
            Tondo(c, 76, s * 15.0f, 11, "#ffffff"); Tondo(c, 80, s * 15.0f, 6, "#1a1a1a", false); Tondo(c, 82, s * 13.0f, 2.5f, "#ffffff", false);
            Curva(c, 84, s * 8.0f, 120, s * 20.0f, 116, s * (70.0f + z), 3, OL);   // antenne
        }
        Lucido(c, -40, -12, 26, 8, 0, 0.4f);
        c.restore();
    }
    static void DipingiInsetto(K& c, int forma, const std::string& col, int fo) {
        c.save(); c.translate(128, 128);
        float z = fo ? 9.0f : -9.0f;
        int zampe = forma == 2 ? 4 : 3;
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < zampe; i++) {
                float x = -24.0f + i * (forma == 2 ? 18 : 24), zz = (i % 2 ? z : -z);
                Arto3(c, x, s * 16.0f, x + zz, s * 52.0f, x - 10 + zz, s * (forma == 2 ? 84.0f : 70.0f), forma == 3 ? 5 : 8, "#2a2228");
            }
        if (forma == 1 || forma == 3)   // ali trasparenti
            for (int s = -1; s <= 1; s += 2) Ovale(c, -10, s * 34.0f, 44, 18, "rgba(220,240,255,0.55)", s * 0.3f);
        if (forma == 0) {   // scarabeo: guscio a due meta' con puntini
            Ovale(c, -14, 0, 66, 50, col);
            Linea(c, -78, 0, 50, 0, 4, OL);
            for (int i = 0; i < 6; i++) Tondo(c, -50.0f + (i / 2) * 30, (i % 2 ? 1 : -1) * (18.0f + (i / 2) * 4), 8, sh(col, -0.55f), false);
        } else if (forma == 1) {   // vespa: righe
            Ovale(c, -30, 0, 54, 30, col);
            for (int i = 0; i < 3; i++) Rett(c, -66.0f + i * 22, -28, 10, 56, 4, "#2a2228", false);
            Poli(c, { -84, -4, -104, 0, -84, 4 }, "#2a2228");
        } else if (forma == 2) {   // ragno: tondo e peloso
            Tondo(c, -26, 0, 46, col);
            Poli(c, { -40, -20, -20, 0, -40, 20, -60, 0 }, sh(col, 0.4f), false);
        } else {   // zanzara: sottile
            Ovale(c, -30, 0, 60, 16, col);
            for (int i = 0; i < 4; i++) Linea(c, -70.0f + i * 18, -12, -70.0f + i * 18, 12, 3, sh(col, -0.4f));
        }
        Ovale(c, 40, 0, 32, 30, sh(col, -0.25f));            // testa
        // occhi cattivi
        for (int s = -1; s <= 1; s += 2) {
            Ovale(c, 52, s * 14.0f, 12, 10, "#ffffff"); Tondo(c, 57, s * 14.0f, 5.5f, "#c01818", false);
            Linea(c, 40, s * 26.0f, 64, s * 6.0f, 5, OL);
        }
        if (forma == 3) Linea(c, 70, 0, 116, 0, 4, OL);      // pungiglione della zanzara
        else for (int s = -1; s <= 1; s += 2) Curva(c, 66, s * 8.0f, 84, s * 18.0f, 82, s * 2.0f, 5, OL);   // tenaglie
        Lucido(c, -20, -16, 22, 8, 0, 0.45f);
        c.restore();
    }
    static void DipingiOrtaggio(K& c, int k) {
        Ovale(c, 128, 232, 70, 14, "rgba(0,0,0,0.3)", 0, false);
        switch (k) {
        case 0: Tondo(c, 128, 150, 76, "#e83a2a"); Poli(c, { 128, 70, 96, 60, 116, 84, 128, 56, 140, 84, 160, 60 }, "#3a9a2a"); break;
        case 1: Poli(c, { 80, 90, 176, 90, 132, 236 }, "#ff8a1a"); for (int i = 0; i < 4; i++) Linea(c, 100.0f + i * 6, 120.0f + i * 26, 124.0f + i * 4, 120.0f + i * 26, 4, "#c85a0a");
                Poli(c, { 128, 92, 100, 30, 124, 70, 130, 24, 140, 70, 162, 34 }, "#3a9a2a"); break;
        case 2: Ovale(c, 128, 160, 56, 80, "#6a2a8a", 0.3f); Poli(c, { 96, 90, 128, 70, 166, 86, 150, 104, 110, 104 }, "#3a9a2a"); break;
        case 3: for (int i = -1; i <= 1; i++) Ovale(c, 128 + i * 40.0f, 156, 52, 70, "#ff9a2a"); Rett(c, 120, 74, 18, 26, 6, "#5a7a2a"); break;
        default: Ovale(c, 128, 156, 64, 78, "#3ac83a"); Rett(c, 118, 66, 20, 24, 6, "#2a7a2a"); break;
        }
        Lucido(c, 96, 118, 18, 30, -0.4f, 0.5f);
    }
    void PreparaGrafica() override {
        std::string col = Esa(ColoreDi(Gen(), "colore", Hex(0x5ac83a))), ali = Esa(ColoreDi(Gen(), "ali", Hex(0xa8f0ff)));
        std::string f = col + ali;
        for (int k = 0; k < 4; k++) f += Esa(ColoreDi(Elem("insetti", k), "colore", HexS(COL_INS[k]))) + std::to_string(IntDi(Elem("insetti", k), "forma", k));
        if (f == firma && tOrt[4].id) return;
        firma = f;
        for (int fo = 0; fo < 2; fo++) { Libera(tGrillo[fo]); tGrillo[fo] = Dipinto(256, 256, [&](K& c) { DipingiGrillo(c, col, ali, fo); }); }
        for (int k = 0; k < 4; k++) {
            std::string ic = Esa(ColoreDi(Elem("insetti", k), "colore", HexS(COL_INS[k])));
            int forma = std::max(0, std::min(3, IntDi(Elem("insetti", k), "forma", k)));
            for (int fo = 0; fo < 2; fo++) { Libera(tIns[k][fo]); tIns[k][fo] = Dipinto(256, 256, [&](K& c) { DipingiInsetto(c, forma, ic, fo); }); }
        }
        Libera(tPolline); tPolline = Dipinto(64, 64, [](K& c) { Alone(c, 32, 32, 26, "#fff2a0", 0.5f); Tondo(c, 32, 32, 9, "#ffd83a", false); Tondo(c, 29, 29, 3.5f, "#ffffff", false); });
        auto Cuore = [](K& c, const std::string& col) {
            c.beginPath(); c.moveTo(64, 112); c.bezierCurveTo(4, 70, 18, 16, 64, 42); c.bezierCurveTo(110, 16, 124, 70, 64, 112); c.closePath();
            c.fillStyle(lg(20, 20, 110, 110, { sh(col, 0.35f), col, sh(col, -0.3f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(6); c.stroke(); Lucido(c, 40, 46, 12, 7); };
        Libera(tCuoreB); tCuoreB = Dipinto(128, 128, [&](K& c) { Cuore(c, "#3a8aff"); });
        Libera(tCuoreR); tCuoreR = Dipinto(128, 128, [&](K& c) { Cuore(c, "#ff3a5a"); });
        Libera(tFungo); tFungo = Dipinto(128, 128, [](K& c) {
            Rett(c, 48, 60, 32, 52, 12, "#f4ead8");
            c.beginPath(); c.moveTo(10, 70); c.quadraticCurveTo(64, -14, 118, 70); c.closePath(); c.fillStyle(lg(0, 10, 0, 70, { "#ff5a4a", "#c81a1a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(6); c.stroke();
            Tondo(c, 40, 46, 8, "#ffffff", false); Tondo(c, 74, 34, 10, "#ffffff", false); Tondo(c, 96, 56, 6, "#ffffff", false);
            Linea(c, 52, 78, 60, 86, 4, OL); Linea(c, 60, 78, 52, 86, 4, OL); Linea(c, 68, 78, 76, 86, 4, OL); Linea(c, 76, 78, 68, 86, 4, OL);
            Curva(c, 54, 100, 64, 94, 74, 100, 4, OL); });
        Libera(tFiore); tFiore = Dipinto(128, 128, [](K& c) { for (int i = 0; i < 8; i++) { float a = i * TAU / 8; Ovale(c, 64 + std::cos(a) * 34, 64 + std::sin(a) * 34, 20, 13, "#ffffff", a); } Tondo(c, 64, 64, 34, "#ffe14a"); });
        for (int k = 0; k < 5; k++) { Libera(tOrt[k]); tOrt[k] = Dipinto(256, 256, [&](K& c) { DipingiOrtaggio(c, k); }); }
    }
    void PreparaMuri() {
        std::string f = Liv().dump() + std::to_string(g.L) + std::to_string(g.A) + std::to_string(seme) + std::to_string(livello);
        if (f == firmaMuri && tMuri.id) return;
        firmaMuri = f;
        Libera(tMuri);
        tMuri = DipingiMuri(g, 64, IntDi(Liv(), "stile", 0), Esa(ColoreDi(Liv(), "siepe", Hex(0x4aa83a))), Esa(ColoreDi(Liv(), "prato", Hex(0x2a4a1a))), (unsigned)(livello * 37 + 11));
    }

    // ---------------- livello ----------------
    int Idx(int x, int y) const { return y * g.L + x; }
    bool Corridoio(int x, int y) const { unsigned char v = g.Get(x, y); return v == 0; }
    static int Asse(int d) { return d % 2; }   // 0 orizzontale, 1 verticale
    // un insetto puo' passare da (x, y) alla vicina in direzione d?
    bool PassaInsetto(int x, int y, int d) const {
        int nx = x + DX[d], ny = y + DY[d];
        if (!Corridoio(nx, ny)) return false;
        int a = cancIdx[Idx(nx, ny)]; if (a >= 0 && cancelli[a].o != Asse(d)) return false;
        if (g.Dentro(x, y)) { int b = cancIdx[Idx(x, y)]; if (b >= 0 && cancelli[b].o != Asse(d)) return false; }
        return true;
    }
    // distanze di ogni casella da (tx, ty) per gli insetti (rispettando i cancelletti)
    std::vector<int> DistInsetti(int tx, int ty) const {
        std::vector<int> d(g.c.size(), -1);
        if (!g.Dentro(tx, ty)) return d;
        std::deque<int> q; d[Idx(tx, ty)] = 0; q.push_back(Idx(tx, ty));
        while (!q.empty()) {
            int v = q.front(); q.pop_front();
            int x = v % g.L, y = v / g.L;
            for (int k = 0; k < 4; k++) {
                int ux = x - DX[k], uy = y - DY[k];   // da u si va in v con direzione k
                if (!g.Dentro(ux, uy) || !Corridoio(ux, uy) || d[Idx(ux, uy)] >= 0) continue;
                if (!PassaInsetto(ux, uy, k)) continue;
                d[Idx(ux, uy)] = d[v] + 1; q.push_back(Idx(ux, uy));
            }
        }
        return d;
    }
    void IniziaLivello() override {
        OpzioniLabirinto o;
        o.L = std::max(19, std::min(35, IntDi(Liv(), "larghezza", 23)));
        if (o.L % 4 != 3) o.L = (o.L / 4) * 4 + 3;
        o.A = std::max(15, std::min(25, IntDi(Liv(), "altezza", 19))) | 1;
        o.casa = true; o.tunnel = false; o.anelli = 0.2f;
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 17 : seme * 7919 + (uint64_t)livello * 131 + 9);
        GeneraLabirinto(g, r, o);
        cella = std::min((1080.0f - HUD - 70) / g.A, 1760.0f / g.L);
        orig = { (1920 - g.L * cella) / 2, HUD + 40 + (1080 - HUD - 50 - g.A * cella) / 2 };
        int mid = g.L / 2; if (mid % 2 == 0) mid--;
        int cy = (g.A / 2) | 1;
        casaX = mid; casaY = cy; portaX = mid; portaY = cy - 1;
        startX = mid; startY = std::min(g.A - 2, cy + 4); if (!Corridoio(startX, startY)) startY = cy + 2;
        // cancelletti sugli incroci a quattro vie
        cancIdx.assign(g.c.size(), -1); cancelli.clear();
        std::vector<int> incroci;
        for (int y = 1; y < g.A - 1; y++)
            for (int x = 1; x < g.L - 1; x++) {
                if (!Corridoio(x, y)) continue;
                int n = 0; for (int k = 0; k < 4; k++) n += Corridoio(x + DX[k], y + DY[k]);
                if (n < 3) continue;
                if (std::abs(x - mid) <= 4 && std::abs(y - cy) <= 2) continue;
                if (std::abs(x - startX) + std::abs(y - startY) < 3) continue;
                incroci.push_back(Idx(x, y));
            }
        for (size_t i = incroci.size(); i > 1; i--) std::swap(incroci[i - 1], incroci[r.I(0, (int)i - 1)]);
        int nc = std::max(0, std::min(30, IntDi(Liv(), "cancelli", 10)));
        for (int v : incroci) {
            if ((int)cancelli.size() >= nc) break;
            int x = v % g.L, y = v / g.L;
            bool vicino = false; for (auto& c : cancelli) if (std::abs(c.x - x) + std::abs(c.y - y) < 3) vicino = true;
            if (vicino) continue;
            int oo = r.I(0, 1);
            cancIdx[v] = (int)cancelli.size(); cancelli.push_back({ x, y, oo, oo ? 90.0f : 0.0f });
        }
        // polline, cuori, lettere, funghi
        ogg.assign(g.c.size(), 0); letteraDi.assign(g.c.size(), -1);
        std::vector<int> libere;
        for (int y = 1; y < g.A - 1; y++)
            for (int x = 1; x < g.L - 1; x++) {
                if (!Corridoio(x, y)) continue;
                if (std::abs(x - mid) <= 4 && std::abs(y - cy) <= 2) continue;
                if (x == startX && y == startY) continue;
                ogg[Idx(x, y)] = POLLINE;
                if (cancIdx[Idx(x, y)] < 0 && std::abs(x - startX) + std::abs(y - startY) > 4) libere.push_back(Idx(x, y));
            }
        for (size_t i = libere.size(); i > 1; i--) std::swap(libere[i - 1], libere[r.I(0, (int)i - 1)]);
        size_t p = 0;
        int nCuori = std::max(0, std::min(10, IntDi(Liv(), "cuori", 3))), nFunghi = std::max(0, std::min(20, IntDi(Liv(), "funghi", 3)));
        for (int k = 0; k < nCuori && p < libere.size(); k++) ogg[libere[p++]] = CUORE;
        if (livello == 0 && puntiDiControllo == 0) lettere = 0;
        for (int k = 0; k < 5 && p < libere.size(); k++) if (!(lettere & (1 << k))) { ogg[libere[p]] = LETTERA; letteraDi[libere[p]] = k; p++; }
        for (int k = 0; k < nFunghi && p < libere.size(); k++) {
            int v = libere[p++];
            // un fungo non deve chiudere un corridoio: solo dove ci sono almeno 3 uscite... o in un corridoio dritto con giri intorno
            ogg[v] = FUNGO;
            auto d = g.Distanze(startX, startY, [&](int a, int b) { return Corridoio(a, b) && ogg[Idx(a, b)] != FUNGO; });
            bool ok = true; for (int i = 0; i < (int)ogg.size() && ok; i++) if (ogg[i] && ogg[i] != FUNGO && d[i] < 0) ok = false;
            if (!ok) ogg[v] = POLLINE;
        }
        rimasti = 0; for (auto v : ogg) rimasti += v && v != FUNGO;
        molt = 1; usciti = 0; ortaggio = false; ortaggioPreso = false; tLiv = 0;
        Rinasci();
        PreparaMuri();
    }
    void Rinasci() override {
        eroe = Mobile{}; eroe.x = startX; eroe.y = startY; eroe.d = -1; eroe.voluta = -1; vista = 2;
        ins.clear(); usciti = 0; tGelo = 0;
        int n = std::max(0, std::min(8, IntDi(Liv(), "insetti", 4)));
        int tipi = cfg.contains("insetti") && cfg["insetti"].is_array() && !cfg["insetti"].empty() ? (int)cfg["insetti"].size() : 1;
        for (int k = 0; k < n; k++) {
            Insetto s; s.el = k % tipi; s.tipo = std::max(0, std::min(3, IntDi(Elem("insetti", s.el), "comportamento", 0)));
            s.m.x = casaX - 2 + (k % 3) * 2; s.m.y = casaY; s.fuori = false;
            ins.push_back(s);
        }
        tUscita = 1.5f;   // il primo esce presto
    }
    void Prendi(int x, int y) {
        int i = Idx(x, y); unsigned char v = ogg[i];
        if (!v || v == FUNGO) return;
        Vector2 c = { orig.x + (x + 0.5f) * cella, orig.y + (y + 0.5f) * cella };
        ogg[i] = 0; rimasti--;
        if (v == POLLINE) { punteggio += IntDi(Gen(), "puntiPolline", 10) * molt; Suona("gr_polline"); }
        else if (v == CUORE) {
            Suona("gr_cuore");
            if (CuoreBlu()) { molt = molt == 1 ? 2 : molt == 2 ? 3 : 5; Scritta2("x" + std::to_string(molt), { c.x, c.y - 40 }, Hex(0x7ab0ff), 52, 1.4f); }
            Punti(IntDi(Gen(), "puntiCuore", 100) * molt, c, Hex(0xff9ad0), 36);
            part.Esplosione(c, CuoreBlu() ? Hex(0x7ab0ff) : Hex(0xff5a7a), 20, 240, 6, 0.6f);
        } else if (v == LETTERA) {
            int k = letteraDi[i];
            Suona("gr_lettera");
            if (k >= 0) lettere |= 1 << k;
            Punti(IntDi(Gen(), "puntiLettera", 300), c, Hex(0xffe066), 38);
            if (lettere == 31) {
                lettere = 0; vite++; Suona("sa_vita");
                Scritta2("F I O R E !  VITA IN PIU'", { 960, 520 }, Hex(0xffe066), 54, 2.0f);
            }
        }
        regista.Bersaglio();
    }
    bool CuoreBlu() const { return std::fmod(tLiv, 3.0f) < 1.4f; }

    // ---------------- gioco ----------------
    Vector2 PosDi(const Mobile& m) const { return m.Pos(cella, orig); }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        tLiv += dt;
        int chiesta = DirDaPad(p, eroe.d);
        if (chiesta >= 0) eroe.voluta = chiesta;
        auto LibE = [&](int x, int y) { return Corridoio(x, y); };
        if (eroe.d >= 0 && eroe.voluta == Opposta(eroe.d)) { eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; eroe.d = eroe.voluta; eroe.t = 1 - eroe.t; }
        eroe.vel = NumDi(Gen(), "velocitaEroe", 6.0f) * vel;
        AvanzaMobile(g, eroe, dt, LibE, [&](Mobile& m) {
            if (m.voluta >= 0 && LibE(m.x + DX[m.voluta], m.y + DY[m.voluta])) return m.voluta;
            if (m.d >= 0 && LibE(m.x + DX[m.d], m.y + DY[m.d])) return m.d;
            return -1;
        });
        if (eroe.d >= 0) vista = eroe.d;
        // i cancelletti girano al passaggio di Grillo
        for (int k = 0; k < 2; k++) {
            int cx = k ? eroe.Cx() : eroe.x, cy = k ? eroe.Cy() : eroe.y;
            int a = g.Dentro(cx, cy) ? cancIdx[Idx(cx, cy)] : -1;
            if (a >= 0 && eroe.d >= 0 && cancelli[a].o != Asse(eroe.d)) { cancelli[a].o = Asse(eroe.d); Suona("gr_cancello"); }
        }
        for (auto& c : cancelli) { float bersaglio = c.o ? 90.0f : 0.0f; c.ang += (bersaglio - c.ang) * std::min(1.0f, dt * 14); }
        Prendi(eroe.Cx(), eroe.Cy());
        Vector2 pe = PosDi(eroe);
        if (ogg[Idx(eroe.Cx(), eroe.Cy())] == FUNGO && eroe.t > 0.25f && eroe.t < 0.75f) { Suona("sa_morte"); part.Esplosione(pe, Hex(0xff4a3a), 30, 320, 8, 0.8f); Perdi(); return; }
        if (ogg[Idx(eroe.x, eroe.y)] == FUNGO) { Suona("sa_morte"); part.Esplosione(pe, Hex(0xff4a3a), 30, 320, 8, 0.8f); Perdi(); return; }
        // ortaggio
        if (ortaggio && eroe.Cx() == portaX && eroe.Cy() == portaY - 1) {
            ortaggio = false; ortaggioPreso = true; tGelo = NumDi(Gen(), "gelo", 6);
            Suona("gr_ortaggio");
            Punti(IntDi(Gen(), "puntiOrtaggio", 1000), pe, Hex(0x9affb0), 46);
            part.Esplosione(pe, Hex(0x9ae8ff), 40, 420, 8, 1.0f);
        }
        if (tGelo > 0) tGelo -= dt;
        // tana: escono uno alla volta
        float attesa = NumDi(Liv(), "uscita", 6);
        if (usciti < (int)ins.size()) {
            tUscita -= dt;
            if (tUscita <= 0) {
                Insetto& s = ins[usciti++];
                s.fuori = true; s.m = Mobile{}; s.m.x = portaX; s.m.y = portaY - 1; s.m.d = -1;
                Suona("gr_uscita");
                tUscita = attesa;
                if (usciti == (int)ins.size() && !ortaggioPreso) ortaggio = true;
            }
        }
        // insetti
        int ex = eroe.Cx(), ey = eroe.Cy();
        std::vector<int> distE;   // distanze verso Grillo (calcolate una volta)
        for (auto& s : ins) {
            if (!s.fuori || tGelo > 0) continue;
            const json& ej = Elem("insetti", s.el);
            s.m.vel = NumDi(Gen(), "velocitaEroe", 6.0f) * vel * NumDi(ej, "velocita", 90) / 100.0f * (0.85f + 0.15f * regista.sfida);
            Mobile& m = s.m;
            auto Lib = [&](int x, int y) {
                int d = -1; for (int k = 0; k < 4; k++) if (m.x + DX[k] == x && m.y + DY[k] == y) d = k;
                return d >= 0 && PassaInsetto(m.x, m.y, d);
            };
            AvanzaMobile(g, m, dt, Lib, [&](Mobile& mm) { return ScegliInsetto(s, mm, ex, ey, distE); });
            if (m.d >= 0) s.vista = m.d;
            // funghi: l'insetto lo distrugge e torna nella tana
            int ix = m.Cx(), iy = m.Cy();
            if (g.Dentro(ix, iy) && ogg[Idx(ix, iy)] == FUNGO) {
                ogg[Idx(ix, iy)] = 0; Suona("gr_fungo");
                Vector2 q = PosDi(m);
                part.Esplosione(q, Hex(0xff6a4a), 26, 300, 7, 0.7f);
                size_t qi = (size_t)(&s - &ins[0]);
                Insetto torna = s;
                torna.fuori = false; torna.m = Mobile{}; torna.m.x = casaX - 2 + (int)(ins.size() % 3) * 2; torna.m.y = casaY;
                ins.erase(ins.begin() + qi); ins.push_back(torna);   // torna in fondo alla fila della tana
                usciti--; if (usciti < (int)ins.size() && tUscita < 1.5f) tUscita = std::max(tUscita, 1.5f);
                break;
            }
            if (Vector2Distance(PosDi(m), pe) < cella * 0.7f) { Suona("sa_morte"); part.Esplosione(pe, Hex(0x9aff6a), 36, 380, 9, 0.9f); Perdi(); return; }
        }
        regista.Osserva(dt, (pe.x - orig.x) / (g.L * cella), (pe.y - orig.y) / (g.A * cella), false);
        if (rimasti <= 0) Completa();
    }
    int ScegliInsetto(Insetto& s, Mobile& m, int ex, int ey, std::vector<int>& distE) {
        int vietata = m.d >= 0 ? Opposta(m.d) : -1;
        std::vector<int> ok;
        for (int d = 0; d < 4; d++) if (d != vietata && PassaInsetto(m.x, m.y, d)) ok.push_back(d);
        if (ok.empty()) return vietata >= 0 && PassaInsetto(m.x, m.y, vietata) ? vietata : -1;
        int tipo = s.tipo;
        float dist = (float)(std::abs(m.x - ex) + std::abs(m.y - ey));
        if (tipo == 3 && dist < 6) tipo = 4;   // timido: vicino scappa
        if (tipo == 2 || !caso.P(0.55f + 0.3f * std::min(1.0f, regista.sfida - 0.4f))) return ok[caso.I(0, (int)ok.size() - 1)];
        int tx = ex, ty = ey;
        if (tipo == 1 && eroe.d >= 0) { for (int i = 0; i < 4 && Corridoio(tx + DX[eroe.d], ty + DY[eroe.d]); i++) { tx += DX[eroe.d]; ty += DY[eroe.d]; } }
        std::vector<int> local;
        const std::vector<int>* dd;
        if (tx == ex && ty == ey) { if (distE.empty()) distE = DistInsetti(ex, ey); dd = &distE; }
        else { local = DistInsetti(tx, ty); dd = &local; }
        int best = ok[0], bv = tipo == 4 ? -1 : 1 << 30;
        for (int d : ok) {
            int v = (*dd)[Idx(m.x + DX[d], m.y + DY[d])]; if (v < 0) v = 999;
            if (tipo == 4 ? v > bv : v < bv) { bv = v; best = d; }
        }
        return best;
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        int ex = eroe.Cx(), ey = eroe.Cy();
        std::vector<int> peri(g.c.size(), 99);
        if (tGelo <= 1)
            for (auto& s : ins) {
                if (!s.fuori) continue;
                auto d = g.Distanze(s.m.Cx(), s.m.Cy(), [&](int x, int y) { return Corridoio(x, y); });
                for (size_t i = 0; i < d.size(); i++) if (d[i] >= 0) peri[i] = std::min(peri[i], d[i]);
            }
        auto Sicuro = [&](int x, int y) { return Corridoio(x, y) && ogg[Idx(x, y)] != FUNGO; };
        auto Passa = [&](int x, int y) { return Sicuro(x, y) && peri[Idx(x, y)] > 2; };
        auto Cerca = [&](const std::function<bool(int, int)>& passa) {
            auto dist = g.Distanze(ex, ey, passa);
            int best = -1, bv = 1 << 30;
            for (int i = 0; i < (int)dist.size(); i++) {
                if (dist[i] < 0) continue;
                bool vuole = ogg[i] && ogg[i] != FUNGO;
                if (ortaggio && i == Idx(portaX, portaY - 1)) vuole = true;
                if (vuole && dist[i] < bv) { bv = dist[i]; best = i; }
            }
            return best >= 0 ? VersoCasella(g, ex, ey, best % g.L, best / g.L, passa) : -1;
        };
        int dir = Cerca(Passa);
        if (dir < 0 && peri[Idx(ex, ey)] > 4) dir = Cerca(Sicuro);
        if (dir < 0) { int mm = -1; for (int k = 0; k < 4; k++) { int nx = ex + DX[k], ny = ey + DY[k]; if (!Sicuro(nx, ny)) continue; int v = peri[Idx(nx, ny)]; if (v > mm) { mm = v; dir = k; } } }
        if (dir >= 0) { p.x = (float)DX[dir]; p.y = (float)DY[dir]; }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica(); PreparaMuri();
        if (!SfondoProprio()) DrawRectangleGradientV(0, 0, 1920, 1080, sh2(ColoreDi(Liv(), "prato", Hex(0x2a4a1a)), 0.6f), Hex(0x0a120a));
        // il bordo del tempo della tana (si illumina girando)
        float attesa = std::max(0.5f, NumDi(Liv(), "uscita", 6));
        float k = usciti < (int)ins.size() ? 1 - std::max(0.0f, tUscita) / attesa : 1;
        Rectangle b = { orig.x - 14, orig.y - 14, g.L * cella + 28, g.A * cella + 28 };
        DrawRectangleRoundedLinesEx(b, 0.03f, 8, 10, Hex(0x1a1a22, 200));
        float per = 2 * (b.width + b.height), lun = per * k;
        auto Seg = [&](float x1, float y1, float x2, float y2) {
            float l = std::fabs(x2 - x1) + std::fabs(y2 - y1);
            if (lun <= 0) return;
            float q = std::min(1.0f, lun / l); lun -= l;
            DrawLineEx({ x1, y1 }, { x1 + (x2 - x1) * q, y1 + (y2 - y1) * q }, 9, usciti < (int)ins.size() ? Hex(0xffd23a) : Hex(0x6aff8a, 160));
        };
        Seg(b.x + b.width / 2, b.y, b.x + b.width, b.y); Seg(b.x + b.width, b.y, b.x + b.width, b.y + b.height); Seg(b.x + b.width, b.y + b.height, b.x, b.y + b.height);
        Seg(b.x, b.y + b.height, b.x, b.y); Seg(b.x, b.y, b.x + b.width / 2, b.y);
        Color tinta = InFesta() && ((int)(FaseT() * 6)) % 2 ? Hex(0xffffff, 150) : WHITE;
        DrawTexturePro(tMuri, { 0, 0, (float)tMuri.width, (float)tMuri.height }, { orig.x, orig.y, g.L * cella, g.A * cella }, { 0, 0 }, 0, tinta);
        // oggetti
        for (int y = 0; y < g.A; y++)
            for (int x = 0; x < g.L; x++) {
                unsigned char v = ogg[Idx(x, y)];
                if (!v) continue;
                Vector2 c = { orig.x + (x + 0.5f) * cella, orig.y + (y + 0.5f) * cella };
                if (v == POLLINE) arcade::Sprite(tPolline, c.x, c.y, cella / 64.0f * 0.8f);
                else if (v == CUORE) arcade::Sprite(CuoreBlu() ? tCuoreB : tCuoreR, c.x, c.y, cella / 128.0f * 0.95f * (1 + 0.08f * std::sin(tempo * 7)));
                else if (v == FUNGO) arcade::Sprite(tFungo, c.x, c.y, cella / 128.0f * 1.0f);
                else if (v == LETTERA) {
                    arcade::Sprite(tFiore, c.x, c.y, cella / 128.0f * 1.05f, tempo * 30);
                    int l = letteraDi[Idx(x, y)];
                    Scritta(std::string(1, PAROLA[std::max(0, l)]), c.x, c.y + 1, (int)(cella * 0.62f), Hex(0xc8341a), 0, false);
                }
            }
        // cancelletti
        for (auto& c : cancelli) {
            Vector2 q = { orig.x + (c.x + 0.5f) * cella, orig.y + (c.y + 0.5f) * cella };
            float a = c.ang * DEG2RAD, l = cella * 0.98f;
            Vector2 d = { std::cos(a) * l, std::sin(a) * l };
            DrawLineEx({ q.x - d.x, q.y - d.y }, { q.x + d.x, q.y + d.y }, cella * 0.32f, Hex(0x1a2a10));
            DrawLineEx({ q.x - d.x, q.y - d.y }, { q.x + d.x, q.y + d.y }, cella * 0.2f, Hex(0x8ae04a));
            DrawLineEx({ q.x - d.x * 0.9f, q.y - d.y * 0.9f - 2 }, { q.x + d.x * 0.9f, q.y + d.y * 0.9f - 2 }, cella * 0.06f, Hex(0xd8ffb0));
            DrawCircleV(q, cella * 0.2f, Hex(0x1a2a10)); DrawCircleV(q, cella * 0.13f, Hex(0xffe14a));
        }
        // ortaggio sulla porta
        if (ortaggio) {
            Vector2 q = { orig.x + (portaX + 0.5f) * cella, orig.y + (portaY - 0.5f) * cella };
            Bagliore(q.x, q.y, cella * 1.4f, Hex(0xfff0a0, 120));
            arcade::Sprite(tOrt[std::max(0, std::min(4, IntDi(Liv(), "ortaggio", 0)))], q.x, q.y - 6 + std::sin(tempo * 5) * 4, cella / 256.0f * 1.5f);
        }
        // insetti
        for (size_t i = 0; i < ins.size(); i++) {
            const Insetto& s = ins[i];
            Vector2 c = PosDi(s.m);
            float rot = s.vista * 90.0f;
            if (!s.fuori) { c.y += std::sin(tempo * 5 + i) * cella * 0.2f; rot = 270; }
            int fo = ((int)(tempo * 9) + (int)i) % 2;
            Color t = tGelo > 0 ? Hex(0xa8d8ff) : WHITE;
            if (!DisegnaGrafica(Elem("insetti", s.el), c, cella * 1.2f, "corsa|fermo", tempo, s.vista == 2))
                arcade::Sprite(tIns[s.el % 4][tGelo > 0 ? 0 : fo], c.x, c.y, cella / 256.0f * 1.75f, rot, t);
            if (tGelo > 0) DrawCircleLinesV(c, cella * 0.7f, Hex(0xd8f0ff, 160));
        }
        // Grillo
        Vector2 pe = PosDi(eroe);
        float rot = vista * 90.0f;
        if (InMorte()) rot += (1 - FaseT() / DurataMorte()) * 720;
        float sc = cella / 256.0f * 1.85f * (InFesta() ? 1 + 0.1f * std::sin(tempo * 14) : 1);
        if (!EroeProprio(pe, cella * 1.3f, InMorte() ? "colpito" : InFesta() ? "festa" : "corsa", vista == 2))
            arcade::Sprite(tGrillo[eroe.d >= 0 ? ((int)(tempo * 10)) % 2 : 0], pe.x, pe.y, sc, rot);
    }
    static Color sh2(Color c, float k) { return { (unsigned char)(c.r * k), (unsigned char)(c.g * k), (unsigned char)(c.b * k), 255 }; }
    void HudExtra() override {
        for (int k = 0; k < 5; k++) {
            float x = 1250 + k * 44.0f;
            bool ha = lettere & (1 << k);
            DrawCircleV({ x, 46 }, 19, ha ? Hex(0xffe14a) : Hex(0x2a2a3a));
            Scritta(std::string(1, PAROLA[k]), x, 44, 28, ha ? Hex(0xc8341a) : Hex(0x6a6a7a), 0, false);
        }
        Scritta("x" + std::to_string(molt), 1500, 30, 34, molt > 1 ? Hex(0x7ab0ff) : Hex(0x6a6a7a), -1);
        if (tGelo > 0) Scritta("GELO " + std::to_string((int)std::ceil(tGelo)), 520, 62, 28, Hex(0x9ad8ff), -1);
    }
    void StatoExtra(json& j) const override { j["lettere"] = lettere; }
    void RipristinaExtra(const json& j) override { lettere = j.value("lettere", 0); }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tGrillo[0], x, y, 0.2f * s, -90); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaGrillo() { return std::unique_ptr<GiocoArcade>(new Grillo()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaGrillo() { return sala::CreaGrillo(); }
}  // namespace arcade
