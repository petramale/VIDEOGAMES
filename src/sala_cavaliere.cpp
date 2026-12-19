// IL CAVALIERE DI LATTA E LA NOTTE DELLE STREGHE (genere "cavaliere a scorrimento", 1985).
// Gioco originale di Mario Petramale - Elvantis.
//
// La strega Malvarosa ha rapito la principessa Viola e l'ha portata oltre il cimitero di Collenero. Ser Stagno,
// il cavaliere di latta, corre verso destra lanciando lance, pugnali, torce e asce. Al primo colpo l'armatura
// salta via e il cavaliere resta in mutande: al secondo colpo perde la vita. Zombi che escono dalla terra, corvi
// sulle lapidi, piante sputafuoco, fantasmi e il Ghignetto volante; in fondo a ogni livello un guardiano.
// I vasi lasciano armi nuove, armature e sacchetti di monete. C'e' un tempo limite e una bandiera a meta'.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Terra { float x0, x1, y; };
struct Piano { float x0, x1, y; };
struct Lapide { float x, y; int forma; };
struct Mostro { int tipo = 0; float x = 0, y = 0, vx = 0, vy = 0, t = 0, base = 0, tSparo = 2, lampo = 0; int vita = 1, dir = -1, stato = 0; bool vaso = false, via = false, attivo = false, aTerra = true; };
struct Tiro { float x, y, vx, vy, giro = 0; int arma; bool via = false; };
struct Palla { float x, y, vx, vy; bool masso = false; bool via = false; };
struct Cosa { float x, y, vy = 0; int tipo; int arma = 0; float t = 0; bool aTerra = false, via = false; };   // 0 arma, 1 armatura, 2 sacchetto, 3 chiave
struct Fiamma { float x, y, t; };

const char* NOMI_N[6] = { "Zombi", "Corvo", "Pianta sputafuoco", "Fantasma", "Ghignetto", "Guardiano" };
const char* COL_N[6] = { "#7ab06a", "#2a2a3a", "#4a9a3a", "#e8f0ff", "#d8342a", "#8a8a9a" };
const int VITA_N[6] = { 1, 1, 2, 1, 4, 14 };
const int PUNTI_N[6] = { 100, 100, 200, 200, 1000, 5000 };
const char* ARMI[4] = { "Lancia", "Pugnale", "Torcia", "Ascia" };

class Cavaliere : public Sala {
public:
    const char* Nome() const override { return "cavaliere"; }
    std::string Titolo() const override { return "Il Cavaliere di Latta e la Notte delle Streghe"; }
    std::string NomeEroe() const override { return "Ser Stagno"; }
    const char* Missione() const override { return "Attraversa la notte delle streghe e libera la principessa Viola!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: corri. Su, Z / X / B: salta",
                 "Spazio / A / clic: lancia l'arma (al massimo tre insieme)",
                 "Al primo colpo perdi l'armatura e resti in mutande: al secondo perdi una vita",
                 "Rompi i vasi: armi nuove, armature, monete. Attento al tempo e ai fossi!" };
    }
    json GeneralePredefinito() const override {
        return { { "armatura", "#b8c0cc" }, { "pennacchio", "#7a3fd5" }, { "velocitaEroe", 300 }, { "salto", 1000 }, { "puntiSacchetto", 500 }, { "puntiSecondo", 10 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("armatura", "Colore dell'armatura"), Cn("pennacchio", "Colore del pennacchio"), N("velocitaEroe", "Velocita' (pixel al secondo)", 150, 600, 5),
                             N("salto", "Forza del salto", 700, 1500, 10), N("puntiSacchetto", "Punti di un sacchetto di monete", 0, 5000, 10),
                             N("puntiSecondo", "Punti per ogni secondo avanzato", 0, 500, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Il Cimitero di Collenero", "La Foresta Stregata", "Il Villaggio in Fiamme", "Il Ponte di Ghiaccio",
                                "Le Grotte dei Pipistrelli", "La Palude delle Nebbie", "La Torre di Malvarosa", "La Sala del Trono" };
        const char* cieli[8] = { "#2a2a5a", "#1a3a3a", "#5a2a2a", "#3a4a6a", "#2a2030", "#2a3a2a", "#3a1a4a", "#4a1a2a" };
        const char* terre[8] = { "#5a4a3a", "#3a4a2a", "#5a3a2a", "#c8d8e8", "#4a3a3a", "#3a4a3a", "#5a5a6a", "#6a3a4a" };
        const char* erbe[8] = { "#4a7a3a", "#3a8a4a", "#8a6a3a", "#f0f8ff", "#6a5a5a", "#5a7a4a", "#7a7a8a", "#a84a5a" };
        const char* boss[8] = { "Ciclope di Pietra", "Grande Ceppo", "Drago di Brace", "Orso di Ghiaccio", "Pipistrellone", "Rospo Gigante", "Gargoyle", "Malvarosa" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "lunghezza", 7000 + 700 * k }, { "fossi", 20 + 5 * k }, { "piani", 4 + k / 2 }, { "zombi", k % 2 == 0 ? 4.0 : 7.0 },
                          { "corvi", 3 + k / 2 }, { "piante", k < 1 ? 1 : 2 + k / 3 }, { "fantasmi", k < 2 ? 0.0 : std::max(4.0, 9.0 - k) }, { "ghignetti", k < 1 ? 0 : 1 + k / 4 },
                          { "guardiano", boss[k] }, { "vitaGuardiano", 12 + 3 * k }, { "tempo", 200 }, { "cielo", cieli[k] }, { "terra", terre[k] }, { "erba", erbe[k] },
                          { "pianta", 0 }, { "velocita", 0.9 + 0.04 * k }, { "bonus", 2000 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lunghezza", "Lunghezza del percorso (pixel)", 3000, 30000, 100), N("fossi", "Fossi nel terreno (%)", 0, 80, 1), N("piani", "Piattaforme sospese", 0, 30, 1),
                             N("zombi", "Secondi fra uno zombi e l'altro (0 = niente)", 0, 30, 0.5, "%.1f"), N("corvi", "Corvi sulle lapidi", 0, 30, 1), N("piante", "Piante sputafuoco", 0, 20, 1),
                             N("fantasmi", "Secondi fra un fantasma e l'altro (0 = niente)", 0, 30, 0.5, "%.1f"), N("ghignetti", "Ghignetti", 0, 6, 1),
                             Tx("guardiano", "Nome del guardiano"), N("vitaGuardiano", "Colpi per battere il guardiano", 1, 80, 1), N("tempo", "Tempo (secondi)", 30, 900, 5),
                             Cn("cielo", "Colore del cielo"), Cn("terra", "Colore della terra"), Cn("erba", "Colore dell'erba"), N("pianta", "Pianta fissa (0 = nuova a ogni partita)", 0, 9999, 1) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Zombi, corvo, pianta sputafuoco, fantasma, Ghignetto e il guardiano di fine livello.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("vita", "Colpi per batterlo", 1, 80, 1), N("punti", "Punti", 0, 20000, 10) }), 6, 6, "Nemico"));
        json s = json::array();
        for (int k = 0; k < 6; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "vita", VITA_N[k] }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
        schema.push_back(Categoria("armi", "Armi", true, "Le quattro armi da lancio: lancia (dritta), pugnale (velocissimo), torcia (a parabola, brucia per terra), ascia (in alto, passa attraverso).",
                                   json::array({ Tx("nome", "Nome"), N("velocita", "Velocita' (%)", 30, 250, 5), N("danno", "Danno", 1, 10, 1), N("ricarica", "Secondi fra un lancio e l'altro", 0.05, 2, 0.05, "%.2f") }), 4, 4, "Arma"));
        json ar = json::array();
        const float ric[4] = { 0.3f, 0.18f, 0.4f, 0.42f };
        const int dan[4] = { 1, 1, 2, 2 };
        for (int k = 0; k < 4; k++) ar.push_back({ { "nome", ARMI[k] }, { "velocita", 100 }, { "danno", dan[k] }, { "ricarica", ric[k] } });
        pred["armi"] = ar;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ca_lancio", "Lancio dell'arma" }, { "ca_colpo", "Nemico colpito" }, { "ca_morto", "Nemico battuto" }, { "ca_armatura", "Armatura persa" },
                 { "ca_prende", "Oggetto preso" }, { "ca_salto", "Salto" }, { "ca_zombi", "Zombi che esce" }, { "ca_fuoco", "Palla di fuoco" }, { "ca_guardiano", "Il guardiano" }, { "ca_bandiera", "Bandiera" } };
    }
    void CreaSuoni() override {
        CreaSuono("ca_lancio", 0.15f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.15f, 2) * (0.5f + 0.5f * Onda(0, 300 * t)); });
        CreaSuono("ca_colpo", 0.12f, [](float t) { return 0.24f * Onda(1, (400 - 200 * t) * t) * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("ca_morto", 0.4f, [](float t) { return 0.24f * Rumore() * Inviluppo(t, 0, 0.4f, 2) + 0.14f * Onda(2, (300 - 200 * t) * t) * Inviluppo(t, 0, 0.4f, 1.5f); });
        CreaSuono("ca_armatura", 0.6f, [](float t) { return 0.26f * Onda(1, (900 + 300 * std::sin(t * 90)) * t) * Inviluppo(t, 0, 0.6f, 1.6f); });
        CreaSuono("ca_prende", 0.35f, [](float t) { static const float m[] = { 784, 1047, 1319, 1568 }; int n = std::min(3, (int)(t * 12)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.35f, 1.2f); });
        CreaSuono("ca_salto", 0.2f, [](float t) { return 0.16f * Onda(0, (250 + 600 * t) * t) * Inviluppo(t, 0, 0.2f, 1.4f); });
        CreaSuono("ca_zombi", 0.6f, [](float t) { return 0.2f * Onda(2, (90 + 30 * std::sin(t * 20)) * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("ca_fuoco", 0.3f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.3f, 1.4f) * (0.6f + 0.4f * std::sin(t * 200)); });
        CreaSuono("ca_guardiano", 1.2f, [](float t) { return 0.26f * Onda(2, (70 + 20 * std::sin(t * 6)) * t) * Inviluppo(t, 0, 1.2f, 1.2f); });
        CreaSuono("ca_bandiera", 0.6f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 8)); return 0.2f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.6f, 1.1f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Cavaliere - Tema", 140, 8, "D5:1 F5:1 A5:1 D6:1 C6:1 A5:1 Bb5:2 G5:1 Bb5:1 D6:1 Bb5:1 A5:2 F5:2 E5:1 G5:1 Bb5:1 G5:1 F5:1 E5:1 C#5:1 E5:1 D5:4",
                    "D4:1 F4:1 G3:1 Bb3:1 F4:1 A4:1 A3:1 C#4:1", "D2:1 D3:1 G1:1 G2:1 F2:1 F3:1 A1:1 A2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Cavaliere - Il cimitero", 156, 8, "A4:1 C5:1 E5:1 A5:1 G#5:1 E5:1 F5:2 D5:1 F5:1 A5:1 F5:1 E5:2 B4:2 C5:1 E5:1 A5:1 C6:1 B5:1 G#5:1 E5:1 G#5:1 A5:4",
                    "A3:1 E4:1 D4:1 A3:1 D4:1 F4:1 E4:1 G#3:1", "A1:1 A2:1 D2:1 D3:1 D2:1 D3:1 E2:1 E3:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Cavaliere - La foresta", 128, 8, "E5:2 G5:1 B5:1 A5:2 F#5:1 D5:1 E5:1 G5:1 B5:1 E6:1 D#6:2 B5:2 C6:1 B5:1 A5:1 G5:1 F#5:1 D#5:1 B4:1 D#5:1 E5:4",
                    "E4:2 D4:2 C4:2 B3:2 E4:2 B3:2 A3:2 B3:2", "E2:1 B2:1 D2:1 A2:1 C2:1 G2:1 B1:1 F#2:1", "K.h.S.h.K.h.S.hh"),
            Componi("Cavaliere - Il guardiano", 172, 8, "D5:1 D5:1 F5:1 D5:1 A5:1 G#5:1 A5:1 D6:1 C6:1 A5:1 F5:1 A5:1 G5:2 E5:2 D5:1 E5:1 F5:1 G5:1 A5:1 C#6:1 E6:1 C#6:1 D6:4",
                    "D4:1 F4:1 A4:1 F4:1 Bb3:1 D4:1 A3:1 C#4:1", "D2:1 D3:1 D2:1 D3:1 Bb1:1 Bb2:1 A1:1 A2:1", "KhhSKhhSKhhSKhSS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    static constexpr float SUOLO = 1080;    // sotto questo si cade nel fosso
    float lung = 8000;
    std::vector<Terra> terra;
    std::vector<Piano> piani;
    std::vector<Lapide> lapidi;
    std::vector<Mostro> mostri, mostri0;
    std::vector<Tiro> tiri;
    std::vector<Palla> palle;
    std::vector<Cosa> cose;
    std::vector<Fiamma> fiamme;
    float ex = 200, ey = 900, evx = 0, evy = 0; bool aTerra = true, armatura = true; int vista = 1, arma = 0;
    float tLancio = 0, tColpito = 0, tInv = 0, tPasso = 0, tempoRim = 200, camX = 0, tZombi = 3, tFantasma = 6;
    bool bandiera = false, guardianoVisto = false, guardianoBattuto = false;
    float xBandiera = 4000, xArena = 6000;
    int vitaBoss = 0, vitaBossMax = 1;
    Texture2D tArm[8]{}, tNudo[8]{};   // 0 fermo, 1-4 corsa, 5 salto, 6 lancio, 7 colpito
    Texture2D tFesta{}, tZomb[3]{}, tCorvo[2]{}, tPiant[2]{}, tFant{}, tGhign[2]{}, tBoss[2]{}, tArmi[4]{}, tVaso{}, tElmo{}, tSacco{}, tChiave{}, tFuoco{}, tMasso{}, tLap[3]{};
    std::string firma;

    // ---------------- grafica ----------------
    Persona Stagno(bool arm) const {
        Persona p;
        std::string ac = Esa(ColoreDi(Gen(), "armatura", Hex(0xb8c0cc)));
        if (arm) { p.cappello = "cavaliere"; p.coloreCappello = ac; p.pennacchio = Esa(ColoreDi(Gen(), "pennacchio", Hex(0x7a3fd5))); p.maglia = ac; p.pantaloni = sh(ac, -0.2f); p.guanti = sh(ac, -0.1f); p.scarpe = sh(ac, -0.35f); p.cintura = "#6b4423"; }
        else { p.maglia = "#f4f4f4"; p.gambeNude = true; p.braccia_nude = true; p.cintura = "#e83a5a"; p.scarpe = "#6a3a1a"; p.capelli = "#c8a040"; p.stileCapelli = 0; p.baffi = true; }
        p.oggetto = "lancia";
        return p;
    }
    static void DipingiCorvo(K& c, const std::string& col, int fo) {
        float a = fo ? -24.0f : 16.0f;
        Poli(c, { 30, 70, 6, 80, 10, 90, 36, 80 }, col);
        Ovale(c, 58, 72, 30, 20, col);
        Poli(c, { 48, 66, 30, 60 + a, 78, 62 }, sh(col, 0.3f));
        Tondo(c, 86, 58, 16, col);
        Poli(c, { 98, 56, 124, 62, 98, 66 }, "#e8b020");
        Occhi(c, 90, 54, 0, 6, 0.6f, 0, "#e8342a");
        Sopracciglia(c, 90, 46, 0, 10, 0.6f, "#888");
        Arto(c, 56, 88, 54, 108, 4, "#e8b020"); Arto(c, 66, 88, 68, 108, 4, "#e8b020");
    }
    static void DipingiPianta(K& c, const std::string& col, int fo) {
        Arto3(c, 64, 124, 56, 96, 66, 72, 10, "#3a7a2a");
        Ovale(c, 40, 104, 20, 8, "#4a9a3a", -0.5f); Ovale(c, 88, 100, 20, 8, "#4a9a3a", 0.5f);
        float ap = fo ? 18.0f : 6.0f;
        Ovale(c, 72, 56 - ap * 0.5f, 34, 18, col, -0.1f);
        Ovale(c, 72, 70 + ap * 0.5f, 34, 16, sh(col, -0.2f), 0.1f);
        Ovale(c, 92, 64, 14, ap * 0.6f + 2, "#8a1a2a", 0, false);
        for (int i = 0; i < 4; i++) Poli(c, { 80.0f + i * 7, 58 - ap * 0.3f, 84.0f + i * 7, 66, 88.0f + i * 7, 58 - ap * 0.3f }, "#ffffff", false);
        Occhi(c, 64, 46 - ap * 0.5f, 0, 8, 0.6f, 0, "#e8c020");
        Lucido(c, 56, 44, 10, 5);
    }
    static void DipingiFantasma(K& c, const std::string& col) {
        c.beginPath(); c.moveTo(24, 110); c.quadraticCurveTo(14, 20, 64, 16); c.quadraticCurveTo(114, 20, 104, 110);
        c.lineTo(90, 98); c.lineTo(78, 112); c.lineTo(64, 98); c.lineTo(50, 112); c.lineTo(38, 98); c.closePath();
        c.fillStyle(lg(20, 10, 110, 110, { "#ffffff", col, sh(col, -0.25f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
        Ovale(c, 52, 54, 8, 12, "#1a1a2a", 0, false); Ovale(c, 78, 54, 8, 12, "#1a1a2a", 0, false);
        Ovale(c, 66, 80, 9, 7, "#1a1a2a", 0, false);
    }
    static void DipingiGhignetto(K& c, const std::string& col, int fo) {
        float a = fo ? -30.0f : 10.0f;
        Poli(c, { 54, 70, 4, 40 + a, 16, 74 + a * 0.3f, 6, 92, 46, 86 }, "#5a1a2a");
        Poli(c, { 74, 70, 124, 40 + a, 112, 74 + a * 0.3f, 122, 92, 82, 86 }, "#5a1a2a");
        Ovale(c, 64, 80, 22, 26, col);
        Tondo(c, 64, 50, 22, col);
        Poli(c, { 46, 36, 40, 10, 56, 30 }, sh(col, -0.2f)); Poli(c, { 82, 36, 88, 10, 72, 30 }, sh(col, -0.2f));
        Occhi(c, 64, 48, 18, 7, 0, 0.3f, "#ffe03a");
        Sopracciglia(c, 64, 38, 18, 10, 0.6f, "#2a0a0a");
        Bocca(c, 64, 62, 16, 4);
        Arto(c, 56, 102, 52, 120, 6, col); Arto(c, 72, 102, 76, 120, 6, col);
        Curva(c, 50, 96, 24, 110, 30, 124, 4, sh(col, -0.2f));
    }
    static void DipingiGuardiano(K& c, const std::string& col, int fo) {
        // un gigante tondo con un occhio solo e una clava
        float z = fo ? 10.0f : -10.0f;
        Ovale(c, 128, 250, 70, 8, "rgba(0,0,0,0.3)", 0, false);
        Arto3(c, 104, 180, 96 + z, 216, 92 + z, 244, 26, sh(col, -0.15f)); Ovale(c, 98 + z, 246, 24, 10, "#4a3a2a");
        Arto3(c, 152, 180, 160 - z, 216, 164 - z, 244, 26, col); Ovale(c, 170 - z, 246, 24, 10, "#4a3a2a");
        Ovale(c, 128, 140, 66, 64, col);
        Ovale(c, 136, 156, 40, 36, sh(col, 0.25f), 0, false);
        Rett(c, 66, 172, 124, 20, 8, "#7a5a3a");
        Arto3(c, 70, 120, 44, 150, 50, 180, 20, col);
        Arto3(c, 186, 120, 212, 100, 222, 70, 20, col); Rett(c, 204, 10, 34, 70, 14, "#8a6a4a"); Tondo(c, 221, 16, 22, "#8a6a4a");
        Tondo(c, 132, 96, 26, "#ffffff"); Tondo(c, 138, 98, 13, "#d8342a"); Tondo(c, 140, 98, 6, "#1a1a1a");
        Sopracciglia(c, 132, 66, 0, 30, 0.4f, "#2a2a2a");
        Bocca(c, 132, 132, 34, 4);
        Lucido(c, 94, 104, 18, 10);
    }
    void PreparaGrafica() override {
        Persona pa = Stagno(true), pn = Stagno(false);
        std::string f = pa.maglia + pa.pennacchio;
        for (int k = 0; k < 6; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", WHITE));
        if (f == firma && tLap[2].id) return;
        firma = f;
        for (int v = 0; v < 2; v++) {
            const Persona& p = v ? pn : pa;
            Texture2D* T = v ? tNudo : tArm;
            Libera(T[0]); T[0] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
            for (int i = 0; i < 4; i++) { Libera(T[1 + i]); T[1 + i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 4.0f); }); }
            Libera(T[5]); T[5] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 2, 0.5f); });
            Libera(T[6]); T[6] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 6, 0.6f); });
            Libera(T[7]); T[7] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        }
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, pa, 4, 0.5f); });
        Persona z; z.pelle = Esa(ColoreDi(Elem("nemici", 0), "colore", Hex(0x7ab06a))); z.maglia = "#5a4a6a"; z.pantaloni = "#3a3a4a"; z.capelli = "#3a3a3a"; z.stileCapelli = 3; z.occhi = "#d83a3a"; z.braccia_nude = true; z.scarpe = "#2a2a2a";
        for (int i = 0; i < 2; i++) { Libera(tZomb[i]); tZomb[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, z, 1, i * 0.5f); }); }
        Libera(tZomb[2]); tZomb[2] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, z, 2, 0.5f); });
        for (int i = 0; i < 2; i++) {
            Libera(tCorvo[i]); tCorvo[i] = Dipinto(128, 128, [&](K& c) { DipingiCorvo(c, Esa(ColoreDi(Elem("nemici", 1), "colore", Hex(0x2a2a3a))), i); });
            Libera(tPiant[i]); tPiant[i] = Dipinto(128, 128, [&](K& c) { DipingiPianta(c, Esa(ColoreDi(Elem("nemici", 2), "colore", Hex(0x4a9a3a))), i); });
            Libera(tGhign[i]); tGhign[i] = Dipinto(128, 128, [&](K& c) { DipingiGhignetto(c, Esa(ColoreDi(Elem("nemici", 4), "colore", Hex(0xd8342a))), i); });
            Libera(tBoss[i]); tBoss[i] = Dipinto(256, 256, [&](K& c) { DipingiGuardiano(c, Esa(ColoreDi(Elem("nemici", 5), "colore", Hex(0x8a8a9a))), i); });
        }
        Libera(tFant); tFant = Dipinto(128, 128, [&](K& c) { DipingiFantasma(c, Esa(ColoreDi(Elem("nemici", 3), "colore", Hex(0xe8f0ff)))); });
        // armi
        Libera(tArmi[0]); tArmi[0] = Dipinto(128, 32, [&](K& c) { Arto(c, 6, 16, 96, 16, 6, "#a8743a"); Poli(c, { 92, 6, 124, 16, 92, 26 }, "#c8d0dc"); });
        Libera(tArmi[1]); tArmi[1] = Dipinto(128, 32, [&](K& c) { Rett(c, 30, 10, 22, 12, 4, "#6b4423"); Rett(c, 50, 6, 8, 20, 3, "#e8c040"); Poli(c, { 58, 9, 110, 16, 58, 23 }, "#dfe6f0"); });
        Libera(tArmi[2]); tArmi[2] = Dipinto(64, 64, [&](K& c) { Arto(c, 14, 54, 40, 26, 7, "#8a5a2a"); Ovale(c, 42, 20, 14, 18, "#ff8a2a", 0.6f); Ovale(c, 44, 22, 7, 10, "#ffe060", 0.6f, false); });
        Libera(tArmi[3]); tArmi[3] = Dipinto(64, 64, [&](K& c) { Arto(c, 10, 56, 46, 14, 6, "#8a5a2a"); Poli(c, { 36, 8, 58, 14, 56, 36, 40, 28 }, "#c8d0dc"); });
        Libera(tVaso); tVaso = Dipinto(64, 64, [&](K& c) { Ovale(c, 32, 38, 20, 22, "#c87a3a"); Rett(c, 20, 10, 24, 10, 4, "#a85a2a"); Linea(c, 14, 40, 50, 40, 3, "#f0c060"); Lucido(c, 24, 30, 5, 8); });
        Libera(tElmo); tElmo = Dipinto(64, 64, [&](K& c) { Ovale(c, 32, 36, 22, 22, "#b8c0cc"); Rett(c, 16, 34, 32, 6, 2, "#4a4a5a"); Poli(c, { 32, 14, 40, 2, 46, 6, 36, 16 }, "#7a3fd5"); Lucido(c, 24, 28, 6, 4); });
        Libera(tSacco); tSacco = Dipinto(64, 64, [&](K& c) { Ovale(c, 32, 40, 20, 18, "#c8a060"); Poli(c, { 22, 24, 42, 24, 36, 16, 28, 16 }, "#a8804a"); Scritta2Dummy(c); });
        Libera(tChiave); tChiave = Dipinto(96, 48, [&](K& c) { Tondo(c, 20, 24, 14, "#ffd23a"); Tondo(c, 20, 24, 6, "#2a2a2a", false); Rett(c, 32, 19, 56, 10, 3, "#ffd23a"); Rett(c, 70, 28, 8, 12, 2, "#ffd23a"); Rett(c, 82, 28, 6, 10, 2, "#ffd23a"); });
        Libera(tFuoco); tFuoco = Dipinto(64, 64, [&](K& c) { Tondo(c, 32, 32, 20, "#ff6a2a"); Tondo(c, 34, 30, 11, "#ffe060", false); });
        Libera(tMasso); tMasso = Dipinto(96, 96, [&](K& c) { Ovale(c, 48, 50, 36, 32, "#8a8478"); Tondo(c, 36, 44, 5, "#6a6458", false); Tondo(c, 60, 58, 6, "#6a6458", false); Lucido(c, 34, 34, 10, 6); });
        for (int k = 0; k < 3; k++) {
            Libera(tLap[k]);
            tLap[k] = Dipinto(128, 128, [&](K& c) {
                if (k == 0) { c.beginPath(); c.moveTo(28, 124); c.lineTo(28, 50); c.quadraticCurveTo(64, 8, 100, 50); c.lineTo(100, 124); c.closePath(); c.fillStyle(lg(28, 20, 100, 124, { "#b0b4c0", "#8a8e9a", "#5a5e6a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke(); Linea(c, 50, 64, 78, 64, 4, "#4a4e5a"); Linea(c, 64, 52, 64, 90, 4, "#4a4e5a"); }
                else if (k == 1) { Rett(c, 56, 14, 16, 110, 3, "#8a8e9a"); Rett(c, 30, 40, 68, 16, 3, "#8a8e9a"); }
                else { Rett(c, 20, 60, 88, 64, 8, "#7a7e8a"); Rett(c, 14, 54, 100, 14, 4, "#9a9eaa"); }
            });
        }
    }
    static void Scritta2Dummy(K& c) { Linea(c, 26, 40, 38, 40, 3, "#ffd23a"); Linea(c, 32, 34, 32, 48, 3, "#ffd23a"); }

    // ---------------- livello ----------------
    float SuoloA(float x) const { for (auto& t : terra) if (x >= t.x0 && x < t.x1) return t.y; return 1e9f; }
    bool Atterra(float x, float y0, float y1, float& yAt) const {
        float best = 1e9f;
        float gy = SuoloA(x);
        if (y0 <= gy + 1 && y1 >= gy) best = gy;
        for (auto& p : piani) if (x >= p.x0 && x <= p.x1 && y0 <= p.y + 1 && y1 >= p.y) best = std::min(best, p.y);
        for (auto& l : lapidi) if (std::fabs(x - l.x) < 34 && y0 <= l.y - 84 + 1 && y1 >= l.y - 84) best = std::min(best, l.y - 84);
        if (best < 1e8f) { yAt = best; return true; }
        return false;
    }
    bool Sostenuto(float x, float y) const {
        if (std::fabs(SuoloA(x) - y) < 1.5f) return true;
        for (auto& p : piani) if (x >= p.x0 && x <= p.x1 && std::fabs(p.y - y) < 1.5f) return true;
        for (auto& l : lapidi) if (std::fabs(x - l.x) < 34 && std::fabs(l.y - 84 - y) < 1.5f) return true;
        return false;
    }
    void IniziaLivello() override {
        int pianta = IntDi(Liv(), "pianta", 0);
        Caso r; r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 9 : seme * 7919 + (uint64_t)livello * 131 + 29);
        lung = std::max(3000.0f, NumDi(Liv(), "lunghezza", 8000));
        xArena = lung - 1800; xBandiera = std::floor(lung * 0.45f);
        terra.clear(); piani.clear(); lapidi.clear(); mostri0.clear();
        float fossi = NumDi(Liv(), "fossi", 20) / 100.0f;
        float x = 0, y = 900;
        while (x < lung) {
            float w = r.F(500, 1000);
            if (x < 800) w = 900;
            if (x + w > xArena - 200 || x >= xArena - 200) w = lung - x;
            terra.push_back({ x, x + w, y });
            x += w;
            if (x >= lung) break;
            if (r.P(fossi) && x < xArena - 600 && std::fabs(x - xBandiera) > 300) {
                float gap = r.F(110, 190);
                if (r.P(0.5f)) piani.push_back({ x - 40, x + gap + 40, y - 170 });   // un ponticello sopra il fosso
                x += gap;
            }
            float ny = y + (r.P(0.5f) ? -60.0f : 60.0f);
            if (ny < 780) ny = 840; if (ny > 960) ny = 900;
            if (x >= xArena - 200) ny = 900;
            y = ny;
        }
        int np = std::max(0, std::min(30, IntDi(Liv(), "piani", 4)));
        for (int k = 0; k < np; k++) {
            float px = r.F(900, xArena - 600), gy = SuoloA(px); if (gy > 2000) continue;
            piani.push_back({ px, px + r.F(220, 380), gy - r.F(170, 210) });
        }
        // lapidi (alcune coi corvi) e piante
        for (float lx = 700; lx < xArena - 300; lx += r.F(260, 520)) {
            float gy = SuoloA(lx), g2 = SuoloA(lx - 40), g3 = SuoloA(lx + 40);
            if (gy > 2000 || g2 != gy || g3 != gy || std::fabs(lx - xBandiera) < 120) continue;
            bool sottoPiano = false; for (auto& p : piani) if (lx > p.x0 - 40 && lx < p.x1 + 40 && p.y > gy - 260) sottoPiano = true;
            if (sottoPiano) continue;
            lapidi.push_back({ lx, gy, r.I(0, 2) });
        }
        int nc = std::max(0, std::min(30, IntDi(Liv(), "corvi", 3)));
        for (int k = 0; k < nc && !lapidi.empty(); k++) {
            const Lapide& l = lapidi[r.I(0, (int)lapidi.size() - 1)];
            if (l.x < 1000) continue;
            Mostro m; m.tipo = 1; m.x = l.x; m.y = l.y - 84; m.base = m.y; m.vaso = r.P(0.3f); mostri0.push_back(m);
        }
        int npi = std::max(0, std::min(20, IntDi(Liv(), "piante", 1)));
        for (int k = 0, prova = 0; k < npi && prova < 60; prova++) {
            float px = r.F(1200, xArena - 400), gy = SuoloA(px);
            if (gy > 2000 || SuoloA(px - 40) != gy || SuoloA(px + 40) != gy) continue;
            Mostro m; m.tipo = 2; m.x = px; m.y = gy; m.tSparo = r.F(1, 3); m.vaso = r.P(0.4f); mostri0.push_back(m); k++;
        }
        int ng = std::max(0, std::min(6, IntDi(Liv(), "ghignetti", 0)));
        for (int k = 0; k < ng; k++) { Mostro m; m.tipo = 4; m.x = xBandiera * 0.6f + (k + 1) * (xArena - xBandiera * 0.6f) / (ng + 1); m.y = 560; m.base = m.y; m.vaso = true; mostri0.push_back(m); }
        for (auto& m : mostri0) m.vita = std::max(1, IntDi(Elem("nemici", m.tipo), "vita", VITA_N[m.tipo]));
        bandiera = false; arma = 0; armatura = true;
        Rinasci();
    }
    void Rinasci() override {
        float x0 = bandiera ? xBandiera + 60 : 200;
        ex = x0; ey = SuoloA(ex); if (ey > 2000) ey = 900; evx = evy = 0; aTerra = true; vista = 1; armatura = true;
        tLancio = 0; tColpito = 0; tInv = 1.5f; tempoRim = NumDi(Liv(), "tempo", 200);
        mostri.clear();
        for (auto& m : mostri0) if (m.x > x0 + 500) mostri.push_back(m);
        tiri.clear(); palle.clear(); fiamme.clear(); cose.clear();
        tZombi = 3; tFantasma = 6; guardianoVisto = false; guardianoBattuto = false;
        camX = std::max(0.0f, ex - 700);
    }

    // ---------------- gioco ----------------
    float VelN(int tipo) const { return Velocita() * NumDi(Elem("nemici", tipo), "velocita", 100) / 100.0f * (0.85f + 0.25f * regista.sfida); }
    void Colpito(float daX) {
        if (tInv > 0 || InMorte()) return;
        if (armatura) {
            armatura = false; tInv = 1.6f; tColpito = 0.5f; Suona("ca_armatura");
            evx = (ex > daX ? 1 : -1) * 260.0f; evy = -500; aTerra = false;
            part.Esplosione({ ex - camX, ey - 70 }, ColoreDi(Gen(), "armatura", Hex(0xb8c0cc)), 20, 360, 8, 0.8f);
            Scuoti(0.3f);
        } else { part.Esplosione({ ex - camX, ey - 60 }, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); }
    }
    void Batti(Mostro& m) {
        m.via = true; Suona("ca_morto");
        Punti(IntDi(Elem("nemici", m.tipo), "punti", PUNTI_N[m.tipo]), { m.x - camX, m.y - 80 }, Hex(0xffe066), m.tipo >= 4 ? 44.0f : 34.0f);
        part.Esplosione({ m.x - camX, m.y - 50 }, ColoreDi(Elem("nemici", m.tipo), "colore", WHITE), 24, 300, 7, 0.7f);
        regista.Bersaglio();
        if (m.vaso) {
            Cosa c; c.x = m.x; c.y = m.y - 60; c.vy = -400;
            float k = caso.F();
            if (!armatura && k < 0.45f) c.tipo = 1;
            else if (k < 0.75f) { c.tipo = 0; c.arma = (arma + caso.I(1, 3)) % 4; }
            else c.tipo = 2;
            cose.push_back(c);
        }
        if (m.tipo == 5) {
            guardianoBattuto = true; Scuoti(0.8f);
            for (int i = 0; i < 5; i++) part.Esplosione({ m.x - camX + caso.F(-80, 80), m.y - caso.F(40, 220) }, Hex(0xffb04a), 20, 300, 8, 1.0f);
            Cosa c; c.x = m.x; c.y = m.y - 200; c.vy = -500; c.tipo = 3; cose.push_back(c);
        }
    }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 300), fs = NumDi(Gen(), "salto", 1000);
        tLancio = std::max(0.0f, tLancio - dt); tColpito = std::max(0.0f, tColpito - dt); tInv = std::max(0.0f, tInv - dt);
        tempoRim -= dt;
        if (tempoRim <= 0) { tempoRim = 0; Scritta2("TEMPO SCADUTO!", { 960, 400 }, Hex(0xff6a4a), 56, 1.6f); Perdi(); return; }
        // ---- il cavaliere ----
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        if (tColpito <= 0) {
            if (dir) vista = dir;
            if (aTerra) evx = dir * ve;
            else evx += (dir * ve - evx) * std::min(1.0f, dt * 2.5f);   // in aria si sterza poco
            if (aTerra && (p.bombaP || p.suP || p.saltoP)) { evy = -fs; aTerra = false; Suona("ca_salto"); }
        }
        float nx = std::max(camX + 30, std::min(lung - 40, ex + evx * dt));
        float gyN = SuoloA(nx + (evx > 0 ? 18 : -18));
        if (gyN < ey - 26 && gyN < 2000) nx = ex;   // gradino troppo alto: muro
        ex = nx;
        if (std::fabs(evx) > 1 && aTerra) tPasso += dt;
        if (aTerra) {
            if (!Sostenuto(ex, ey)) {
                float gy = SuoloA(ex);
                if (gy > ey && gy - ey < 70 && gy < 2000) ey = gy;   // scende un gradino
                else { aTerra = false; evy = 0; }
            }
        } else {
            evy = std::min(900.0f, evy + 2400 * dt);
            float ny = ey + evy * dt, yAt;
            if (evy > 0 && Atterra(ex, ey, ny, yAt)) { ey = yAt; evy = 0; aTerra = true; if (tColpito > 0) evx = 0; }
            else ey = ny;
            if (ey > SUOLO + 60) { part.Esplosione({ ex - camX, SUOLO - 40 }, Hex(0x6a4a3a), 20, 300, 6, 0.6f); Perdi(); return; }
        }
        // bandiera a meta'
        if (!bandiera && ex > xBandiera) { bandiera = true; Suona("ca_bandiera"); Scritta2("BANDIERA!", { xBandiera - camX, 500 }, Hex(0x9ae86a), 44, 1.4f); }
        // lancio
        int nTiri = 0; for (auto& t : tiri) if (!t.via) nTiri++;
        if (p.fuocoP && tLancio <= 0 && nTiri < 3 && tColpito <= 0) {
            const json& a = Elem("armi", arma);
            float va = NumDi(a, "velocita", 100) / 100.0f;
            tLancio = NumDi(a, "ricarica", 0.3f);
            Tiro t; t.arma = arma; t.x = ex + vista * 40; t.y = ey - 78;
            if (arma == 0) { t.vx = vista * 950 * va; t.vy = 0; }
            else if (arma == 1) { t.vx = vista * 1350 * va; t.vy = 0; }
            else if (arma == 2) { t.vx = vista * 620 * va; t.vy = -380; }
            else { t.vx = vista * 520 * va; t.vy = -760; }
            tiri.push_back(t); Suona("ca_lancio");
        }
        // camera (nell'arena del guardiano resta ferma)
        float cam = std::max(0.0f, std::min(lung - 1920, ex - 700));
        if (guardianoVisto && !guardianoBattuto) cam = std::max(cam, lung - 1920);
        camX = std::max(camX - 0.0f, cam);   // non torna indietro
        // ---- armi in volo ----
        for (auto& t : tiri) {
            if (t.via) continue;
            if (t.arma >= 2) t.vy += 1500 * dt;
            t.x += t.vx * dt; t.y += t.vy * dt; t.giro += dt * 900;
            if (t.x < camX - 60 || t.x > camX + 1980 || t.y > SUOLO + 40) t.via = true;
            if (t.arma == 2 && t.vy > 0) { float yAt; if (Atterra(t.x, t.y - t.vy * dt, t.y, yAt)) { t.via = true; fiamme.push_back({ t.x, yAt, 0 }); Suona("ca_fuoco"); } }
            int danno = std::max(1, IntDi(Elem("armi", t.arma), "danno", 1));
            for (auto& m : mostri) {
                if (m.via || !m.attivo || (m.tipo == 0 && m.stato == 0)) continue;
                float h = m.tipo == 5 ? 230.0f : 70.0f, w = m.tipo == 5 ? 90.0f : 40.0f;
                if (std::fabs(t.x - m.x) < w && t.y > m.y - h - 20 && t.y < m.y + 10) {
                    m.vita -= danno; m.lampo = 0.12f; Suona("ca_colpo");
                    if (m.vita <= 0) Batti(m);
                    if (t.arma != 3) { t.via = true; break; }
                }
            }
        }
        tiri.erase(std::remove_if(tiri.begin(), tiri.end(), [](const Tiro& t) { return t.via; }), tiri.end());
        for (auto& f : fiamme) {
            f.t += dt;
            for (auto& m : mostri) if (!m.via && m.attivo && std::fabs(m.x - f.x) < 50 && std::fabs(m.y - f.y) < 60 && m.lampo <= 0) { m.vita -= 1; m.lampo = 0.3f; if (m.vita <= 0) Batti(m); }
        }
        fiamme.erase(std::remove_if(fiamme.begin(), fiamme.end(), [](const Fiamma& f) { return f.t > 1.1f; }), fiamme.end());
        // ---- nemici che arrivano ----
        float zi = NumDi(Liv(), "zombi", 4);
        if (zi > 0 && ex < xArena - 200) {
            tZombi -= dt;
            if (tZombi <= 0) {
                tZombi = zi * caso.F(0.7f, 1.3f) / (0.85f + 0.3f * regista.sfida);
                float zx = ex + (caso.P(0.7f) ? 1 : -1) * caso.F(260, 640);
                float gy = SuoloA(zx);
                if (gy < 2000 && zx > camX + 40 && zx < camX + 1880 && SuoloA(zx - 30) == gy && SuoloA(zx + 30) == gy) {
                    Mostro m; m.tipo = 0; m.x = zx; m.y = gy; m.dir = ex > zx ? 1 : -1; m.attivo = true; m.vaso = caso.P(0.15f);
                    m.vita = std::max(1, IntDi(Elem("nemici", 0), "vita", 1)); mostri.push_back(m); Suona("ca_zombi");
                }
            }
        }
        float fi = NumDi(Liv(), "fantasmi", 0);
        if (fi > 0 && ex < xArena - 200) {
            tFantasma -= dt;
            if (tFantasma <= 0) {
                tFantasma = fi * caso.F(0.7f, 1.3f);
                Mostro m; m.tipo = 3; m.x = camX + 1980; m.y = caso.F(420, 760); m.base = m.y; m.attivo = true; m.vaso = caso.P(0.2f);
                m.vita = std::max(1, IntDi(Elem("nemici", 3), "vita", 1)); mostri.push_back(m);
            }
        }
        // il guardiano
        if (!guardianoVisto && ex > lung - 1500) {
            guardianoVisto = true; Suona("ca_guardiano");
            Mostro m; m.tipo = 5; m.x = lung - 300; m.y = SuoloA(lung - 300); if (m.y > 2000) m.y = 900; m.attivo = true; m.tSparo = 2;
            vitaBossMax = std::max(1, IntDi(Liv(), "vitaGuardiano", 12)); m.vita = vitaBossMax;
            mostri.push_back(m);
            Scritta2(TestoDi(Liv(), "guardiano", "Il Guardiano"), { 960, 380 }, Hex(0xff6a4a), 56, 2.0f);
        }
        // ---- nemici ----
        Vector2 eC{ ex, ey - 70 };
        for (auto& m : mostri) {
            if (m.via) continue;
            m.lampo = std::max(0.0f, m.lampo - dt);
            if (!m.attivo) { if (m.x < camX + 1920 + 80) m.attivo = true; else continue; }
            if (m.x < camX - 300) { m.via = true; continue; }
            m.t += dt;
            float v = VelN(m.tipo);
            switch (m.tipo) {
            case 0:   // zombi: esce dalla terra, cammina, poi ritorna sotto
                if (m.stato == 0) { if (m.t > 0.8f) { m.stato = 1; m.t = 0; } break; }
                if (m.stato == 1) {
                    float nx2 = m.x + m.dir * 110 * v * dt;
                    if (std::fabs(SuoloA(nx2) - m.y) > 1) m.dir = -m.dir; else m.x = nx2;
                    if (m.t > 7) { m.stato = 2; m.t = 0; }
                } else if (m.t > 0.8f) m.via = true;
                break;
            case 1:   // corvo: aspetta sulla lapide, poi vola verso il cavaliere ondeggiando
                if (m.stato == 0) { if (std::fabs(m.x - ex) < 520) { m.stato = 1; m.dir = ex < m.x ? -1 : 1; m.t = 0; } }
                else { m.x += m.dir * 260 * v * dt; m.base += (eC.y + 20 - m.base) * std::min(1.0f, dt * 0.8f); m.y = m.base + std::sin(m.t * 5) * 70; if (m.x < camX - 100 || m.x > camX + 2020) m.via = true; }
                break;
            case 2:   // pianta: sputa fuoco verso il cavaliere
                m.tSparo -= dt;
                if (m.tSparo <= 0 && std::fabs(m.x - ex) < 1000) {
                    m.tSparo = 2.6f / (0.85f + 0.3f * regista.sfida);
                    Vector2 d{ eC.x - m.x, eC.y - (m.y - 70) }; float l = std::max(1.0f, Vector2Length(d));
                    palle.push_back({ m.x, m.y - 70, d.x / l * 360 * v, d.y / l * 360 * v, false }); Suona("ca_fuoco");
                }
                break;
            case 3:   // fantasma: ondeggia verso sinistra
                m.x -= 190 * v * dt; m.y = m.base + std::sin(m.t * 3) * 90;
                break;
            case 4: {  // Ghignetto: resta sospeso, schiva le armi, poi si tuffa
                if (m.stato == 0) {
                    float tx = ex + (m.x > ex ? 420 : -420), ty = eC.y - 260;
                    m.x += (tx - m.x) * std::min(1.0f, dt * 1.5f); m.y += (ty - m.y) * std::min(1.0f, dt * 1.5f) + std::sin(m.t * 6) * 2;
                    for (auto& t : tiri) if (std::fabs(t.y - m.y) < 90 && (m.x - t.x) * t.vx > 0 && std::fabs(m.x - t.x) < 260 && caso.P(dt * 5)) m.y -= 140;
                    if (m.t > 2.2f / (0.8f + 0.4f * regista.sfida)) { m.stato = 1; m.t = 0; Vector2 d{ eC.x - m.x, eC.y - m.y }; float l = std::max(1.0f, Vector2Length(d)); m.vx = d.x / l * 640 * v; m.vy = d.y / l * 640 * v; }
                } else {
                    m.x += m.vx * dt; m.y += m.vy * dt;
                    if (m.t > 0.9f || m.y > ey - 20) { m.stato = 0; m.t = 0; }
                }
                m.y = std::max(HUD + 80, std::min(ey - 30, m.y));
                break;
            }
            case 5: {  // il guardiano: cammina, salta, lancia massi
                m.tSparo -= dt;
                float dist = ex - m.x;
                if (m.aTerra) {
                    if (std::fabs(dist) > 520) m.x += (dist > 0 ? 1 : -1) * 120 * v * dt;
                    else if (std::fabs(dist) < 320) m.x -= (dist > 0 ? 1 : -1) * 90 * v * dt;
                    m.x = std::max(xArena + 300, std::min(lung - 120, m.x));
                    m.dir = dist > 0 ? 1 : -1;
                    if (m.tSparo <= 0) {
                        m.tSparo = 2.0f / (0.85f + 0.3f * regista.sfida);
                        if (caso.P(0.3f)) { m.vy = -900; m.aTerra = false; }
                        else { float T = 1.1f; palle.push_back({ m.x + m.dir * 60, m.y - 220, (ex - m.x) / T, -0.5f * 1600 * T, true }); }
                    }
                } else {
                    m.vy += 2400 * dt; m.y += m.vy * dt;
                    float gy = SuoloA(m.x); if (gy > 2000) gy = 900;
                    if (m.y >= gy) { m.y = gy; m.aTerra = true; Scuoti(0.5f); if (aTerra) { evy = -380; aTerra = false; } }
                }
                break;
            }
            }
            // contatto col cavaliere
            float h = m.tipo == 5 ? 220.0f : m.tipo == 2 ? 90.0f : 70.0f, w = m.tipo == 5 ? 80.0f : 34.0f;
            bool vivo = !(m.tipo == 0 && m.stato != 1);
            float my = m.tipo == 1 || m.tipo == 3 || m.tipo == 4 ? m.y + 30 : m.y;
            if (vivo && std::fabs(m.x - ex) < w + 22 && eC.y > my - h - 40 && eC.y - 60 < my) Colpito(m.x);
            if (InMorte()) return;
        }
        mostri.erase(std::remove_if(mostri.begin(), mostri.end(), [](const Mostro& m) { return m.via; }), mostri.end());
        for (auto& pl : palle) {
            if (pl.masso) pl.vy += 1600 * dt;
            pl.x += pl.vx * dt; pl.y += pl.vy * dt;
            if (pl.y > SUOLO + 60 || pl.x < camX - 100 || pl.x > camX + 2020) pl.via = true;
            if (pl.masso && pl.vy > 0) { float gy = SuoloA(pl.x); if (pl.y > gy) { pl.via = true; part.Esplosione({ pl.x - camX, gy - 10 }, Hex(0x8a8478), 14, 240, 6, 0.5f); } }
            if (!pl.via && std::fabs(pl.x - eC.x) < (pl.masso ? 54.0f : 30.0f) && std::fabs(pl.y - eC.y) < (pl.masso ? 80.0f : 60.0f)) { pl.via = true; Colpito(pl.x); if (InMorte()) return; }
        }
        palle.erase(std::remove_if(palle.begin(), palle.end(), [](const Palla& p) { return p.via; }), palle.end());
        // ---- oggetti ----
        for (auto& c : cose) {
            c.t += dt;
            if (!c.aTerra) { c.vy = std::min(800.0f, c.vy + 1800 * dt); float ny = c.y + c.vy * dt, yAt; if (c.vy > 0 && Atterra(c.x, c.y, ny, yAt)) { c.y = yAt; c.aTerra = true; } else c.y = ny; if (c.y > SUOLO + 60) c.via = true; }
            if (c.tipo != 3 && c.t > 12) c.via = true;
            if (!c.via && std::fabs(c.x - ex) < 60 && std::fabs(c.y - 30 - eC.y) < 90) {
                c.via = true; Suona("ca_prende");
                if (c.tipo == 0) { arma = c.arma; Scritta2(TestoDi(Elem("armi", arma), "nome", ARMI[arma]), { c.x - camX, c.y - 120 }, Hex(0x9ad8ff), 36, 1.2f); }
                else if (c.tipo == 1) { armatura = true; Scritta2("ARMATURA!", { c.x - camX, c.y - 120 }, Hex(0x9ad8ff), 36, 1.2f); }
                else if (c.tipo == 2) Punti(IntDi(Gen(), "puntiSacchetto", 500), { c.x - camX, c.y - 80 }, Hex(0xffe066), 36);
                else {   // la chiave: livello finito (piu' i punti del tempo avanzato)
                    Punti(IntDi(Gen(), "puntiSecondo", 10) * (int)tempoRim, { ex - camX, ey - 160 }, Hex(0xffe066), 40);
                    Completa(); return;
                }
            }
        }
        cose.erase(std::remove_if(cose.begin(), cose.end(), [](const Cosa& c) { return c.via; }), cose.end());
        regista.Osserva(dt, (ex - camX) / 1920, ey / 1080, p.fuoco);
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        Vector2 eC{ ex, ey - 70 };
        auto salta = [&]() { if (aTerra) { p.bomba = p.bombaP = true; } };
        int vaVerso = 1;
        // oggetti utili vicini
        for (auto& c : cose) if (std::fabs(c.x - ex) < 500 && c.aTerra && (c.tipo != 0 || c.arma < 2)) { vaVerso = c.x > ex ? 1 : -1; if (std::fabs(c.x - ex) < 10) vaVerso = 0; break; }
        // il nemico piu' vicino davanti o dietro
        const Mostro* bers = nullptr; float best = 1e9f;
        for (auto& m : mostri) {
            if (m.via || !m.attivo || (m.tipo == 0 && m.stato != 1)) continue;
            float d = std::fabs(m.x - ex);
            if (m.x < ex) d *= 1.6f;
            if (d < best && d < 900) { best = d; bers = &m; }
        }
        if (bers) {
            const Mostro& m = *bers;
            float my = m.tipo == 1 || m.tipo == 3 || m.tipo == 4 ? m.y + 30 : m.y - 60;
            float dx = m.x - ex;
            if (dx * vista < 0 && std::fabs(dx) < 500) { p.x = dx > 0 ? 1.0f : -1.0f; return p; }   // si gira
            bool allineato = std::fabs(my - eC.y) < 110 || (m.tipo == 5) || (arma == 3 && my < eC.y && my > eC.y - 300);
            if (allineato && tLancio <= 0) p.fuoco = p.fuocoP = true;
            if (m.tipo == 4 && my < eC.y - 120 && std::fabs(dx) < 300 && tLancio <= 0) { salta(); p.fuoco = p.fuocoP = true; }
            bool sotto = !allineato && my > eC.y + 60;
            if (sotto) { if (std::fabs(dx) < 120 && aTerra) salta(); }
            else if (std::fabs(dx) < (m.tipo == 5 ? 380.0f : 170.0f)) { vaVerso = dx > 0 ? -1 : 1; if (m.tipo != 5 && std::fabs(dx) < 110) salta(); }
            else if (std::fabs(dx) < 420 && m.tipo != 1 && m.tipo != 4 && allineato) vaVerso = 0;
        }
        // palle e massi in arrivo
        for (auto& pl : palle) {
            float dx = pl.x - ex;
            if (std::fabs(dx) < 260 && dx * pl.vx < 0 && std::fabs(pl.y - eC.y) < 120) { salta(); break; }
            if (pl.masso && std::fabs(dx) < 200) { vaVerso = dx > 0 ? -1 : 1; }
        }
        // fossi e gradini davanti
        if (vaVerso != 0 && aTerra) {
            float dav = ex + vaVerso * 70;
            float gy = SuoloA(dav);
            bool piano = false; for (auto& pl : piani) if (dav >= pl.x0 && dav <= pl.x1 && std::fabs(pl.y - ey) < 2) piano = true;
            if (!piano && (gy > ey + 80 || gy < ey - 20)) salta();
        }
        if (guardianoBattuto) { for (auto& c : cose) if (c.tipo == 3) vaVerso = c.x > ex ? 1 : -1; }
        p.x = (float)vaVerso;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x2a2a5a)), ter = ColoreDi(Liv(), "terra", Hex(0x5a4a3a)), erba = ColoreDi(Liv(), "erba", Hex(0x4a7a3a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Color{ (unsigned char)(cielo.r * 0.5f), (unsigned char)(cielo.g * 0.5f), (unsigned char)(cielo.b * 0.5f), 255 }, cielo);
            DrawCircleGradient(1500, 260, 150, Fade(Hex(0xfff0c0), 0.25f), Fade(Hex(0xfff0c0), 0));
            DrawCircleV({ 1500, 260 }, 80, Hex(0xf8f0d0));
            DrawCircleV({ 1470, 240 }, 14, Hex(0xe0d8b8)); DrawCircleV({ 1530, 290 }, 10, Hex(0xe0d8b8));
            // colline lontane (parallasse)
            for (int i = -1; i < 8; i++) {
                float x = i * 340 - std::fmod(camX * 0.2f, 340.0f);
                DrawCircleV({ x + 170, 980 }, 300, Color{ (unsigned char)(cielo.r * 0.6f), (unsigned char)(cielo.g * 0.6f), (unsigned char)(cielo.b * 0.7f), 255 });
            }
            // alberi spogli
            for (int i = -1; i < 7; i++) {
                float x = i * 420 - std::fmod(camX * 0.5f, 420.0f) + 120;
                Color sc{ (unsigned char)(cielo.r * 0.35f), (unsigned char)(cielo.g * 0.35f), (unsigned char)(cielo.b * 0.4f), 255 };
                DrawLineEx({ x, 900 }, { x + 10, 560 }, 22, sc);
                DrawLineEx({ x + 8, 660 }, { x - 80, 580 }, 9, sc); DrawLineEx({ x + 8, 620 }, { x + 90, 540 }, 9, sc); DrawLineEx({ x - 50, 600 }, { x - 70, 540 }, 5, sc);
            }
        }
        // terreno
        for (auto& t : terra) {
            float x0 = t.x0 - camX, x1 = t.x1 - camX;
            if (x1 < -10 || x0 > 1930) continue;
            DrawRectangleGradientV((int)x0, (int)t.y, (int)(x1 - x0), (int)(1080 - t.y), ter, Color{ (unsigned char)(ter.r * 0.5f), (unsigned char)(ter.g * 0.5f), (unsigned char)(ter.b * 0.5f), 255 });
            DrawRectangleRec({ x0, t.y - 6, x1 - x0, 20 }, erba);
            DrawRectangleRec({ x0, t.y - 6, x1 - x0, 5 }, Color{ (unsigned char)std::min(255, erba.r + 60), (unsigned char)std::min(255, erba.g + 60), (unsigned char)std::min(255, erba.b + 60), 255 });
            for (float x = std::max(x0, -20.0f); x < std::min(x1, 1940.0f); x += 46) { float w = std::fmod(x + camX, 137.0f) / 137.0f; DrawCircleV({ x + 10, t.y + 50 + w * 80 }, 6 + w * 6, Color{ (unsigned char)(ter.r * 0.75f), (unsigned char)(ter.g * 0.75f), (unsigned char)(ter.b * 0.75f), 255 }); }
        }
        for (auto& pl : piani) {
            float x0 = pl.x0 - camX; if (x0 > 1930 || pl.x1 - camX < -10) continue;
            DrawRectangleRounded({ x0, pl.y, pl.x1 - pl.x0, 28 }, 0.4f, 6, Hex(0x7a7e8a));
            DrawRectangleRounded({ x0, pl.y, pl.x1 - pl.x0, 8 }, 0.5f, 6, Hex(0xa8acb8));
        }
        for (auto& l : lapidi) if (l.x - camX > -100 && l.x - camX < 2020) arcade::Sprite(tLap[l.forma], l.x - camX, l.y - 60, 0.95f);
        // bandiera
        {
            float bx = xBandiera - camX, gy = SuoloA(xBandiera); if (gy > 2000) gy = 900;
            if (bx > -100 && bx < 2020) { DrawRectangleRec({ bx - 4, gy - 220, 8, 220 }, Hex(0x8a6a4a)); Vector2 a{ bx + 4, gy - 220 }, b{ bx + 4, gy - 160 }, c{ bx + 90 + std::sin(tempo * 6) * 8, gy - 190 }; DrawTriangle(a, b, c, bandiera ? Hex(0x9ae86a) : Hex(0xd8342a)); }
        }
        for (auto& f : fiamme) { float k = 1 - f.t / 1.1f; for (int i = 0; i < 3; i++) DrawCircleGradient((int)(f.x - camX + (i - 1) * 22), (int)(f.y - 20 - std::sin(tempo * 20 + i) * 8), 30 * k + 10, Fade(Hex(0xffd040), 0.9f), Fade(Hex(0xff4020), 0)); }
        // oggetti
        for (auto& c : cose) {
            float x = c.x - camX, y = c.y - 28;
            if (c.tipo != 3 && c.t > 9 && ((int)(c.t * 8)) % 2) continue;
            if (c.tipo == 0) arcade::Sprite(tArmi[c.arma], x, y, c.arma < 2 ? 0.8f : 1.0f);
            else if (c.tipo == 1) arcade::Sprite(tElmo, x, y, 1.0f);
            else if (c.tipo == 2) arcade::Sprite(tSacco, x, y, 1.0f);
            else { DrawCircleGradient((int)x, (int)y, 60, Fade(Hex(0xffe060), 0.4f), Fade(Hex(0xffe060), 0)); arcade::Sprite(tChiave, x, y + std::sin(tempo * 4) * 6, 1.0f); }
        }
        // nemici
        for (auto& m : mostri) {
            if (m.via || !m.attivo) continue;
            float x = m.x - camX;
            Color col = m.lampo > 0 ? Color{ 255, 120, 120, 255 } : WHITE;
            bool flip = m.tipo == 1 || m.tipo == 3 || m.tipo == 4 ? (m.tipo == 3 ? true : m.dir < 0 || (m.tipo == 4 && m.x > ex)) : m.dir < 0;
            float alt = m.tipo == 5 ? 300.0f : m.tipo == 0 ? 120.0f : 90.0f;
            if (DisegnaGrafica(Elem("nemici", m.tipo), { x, m.tipo == 0 || m.tipo == 2 || m.tipo == 5 ? m.y - alt * 0.5f : m.y }, alt, "corsa|fermo", tempo, flip)) continue;
            if (m.tipo == 0) {
                float sc = 120 / 236.0f;
                float emergi = m.stato == 0 ? std::min(1.0f, m.t / 0.8f) : m.stato == 2 ? std::max(0.0f, 1 - m.t / 0.8f) : 1.0f;
                BeginScissorMode((int)(x - 100), 0, 200, (int)m.y + 4);
                arcade::Sprite(tZomb[m.stato == 1 ? ((int)(m.t * 5)) % 2 : 2], x, m.y - 118 * sc + (1 - emergi) * 120, sc, 0, Fade(col, 0.95f), m.dir < 0);
                EndScissorMode();
                if (m.stato != 1) for (int i = 0; i < 3; i++) DrawCircleV({ x - 30 + i * 30.0f, m.y - 4 }, 10, Color{ (unsigned char)(ter.r * 0.8f), (unsigned char)(ter.g * 0.8f), (unsigned char)(ter.b * 0.8f), 255 });
            } else if (m.tipo == 1) arcade::Sprite(tCorvo[m.stato == 0 ? 0 : ((int)(m.t * 10)) % 2], x, m.y - 40, 0.85f, 0, col, flip);
            else if (m.tipo == 2) arcade::Sprite(tPiant[m.tSparo < 0.4f ? 1 : 0], x, m.y - 58, 0.95f, 0, col, ex < m.x);
            else if (m.tipo == 3) arcade::Sprite(tFant, x, m.y, 0.85f, std::sin(m.t * 3) * 8, Fade(col, 0.85f), true);
            else if (m.tipo == 4) arcade::Sprite(tGhign[((int)(m.t * 12)) % 2], x, m.y, 0.95f, 0, col, flip);
            else arcade::Sprite(tBoss[((int)(m.t * 4)) % 2], x, m.y - 140, 1.15f, 0, col, m.dir < 0);
        }
        for (auto& pl : palle) arcade::Sprite(pl.masso ? tMasso : tFuoco, pl.x - camX, pl.y, pl.masso ? 1.0f : 0.8f, tempo * 400);
        for (auto& t : tiri) {
            float r = t.arma >= 2 ? t.giro : (t.vx < 0 ? 180.0f : 0.0f);
            arcade::Sprite(tArmi[t.arma], t.x - camX, t.y, t.arma < 2 ? 0.8f : 0.9f, r, WHITE, false);
        }
        // il cavaliere
        if (!(tInv > 0 && tColpito <= 0 && ((int)(tInv * 12)) % 2 && InGioco())) {
            const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : tLancio > 0.15f ? "attacco" : !aTerra ? "salto" : std::fabs(evx) > 1 ? "corsa" : "fermo";
            if (!EroeProprio({ ex - camX, ey - 60 }, 120, an, vista < 0)) {
                Texture2D* T = armatura ? tArm : tNudo;
                int a = InMorte() || tColpito > 0 ? 7 : tLancio > 0.12f ? 6 : !aTerra ? 5 : std::fabs(evx) > 1 ? 1 + ((int)(tPasso * 8)) % 4 : 0;
                const Texture2D& tx = InFesta() ? tFesta : T[a];
                float sc = 124 / 236.0f;
                arcade::Sprite(tx, ex - camX, ey - 118 * sc, sc, InMorte() ? std::sin(tempo * 20) * 25 : 0, WHITE, vista < 0);
            }
        }
        // la vita del guardiano
        if (guardianoVisto && !guardianoBattuto) {
            float k = 0; for (auto& m : mostri) if (m.tipo == 5) k = (float)m.vita / vitaBossMax;
            DrawRectangleRounded({ 660, 130, 600, 26 }, 0.5f, 6, Fade(BLACK, 0.6f));
            DrawRectangleRounded({ 664, 134, 592 * k, 18 }, 0.5f, 6, Hex(0xe8342a));
            Scritta(TestoDi(Liv(), "guardiano", "Il Guardiano"), 960, 172, 26, Hex(0xffffff), 0);
        }
    }
    void HudExtra() override {
        int s = (int)std::ceil(tempoRim);
        char b[32]; snprintf(b, sizeof b, "TEMPO %d:%02d", s / 60, s % 60);
        Scritta(b, 440, 46, 30, s < 30 ? Hex(0xff6a4a) : Hex(0x9ae86a), -1);
        Scritta(TestoDi(Elem("armi", arma), "nome", ARMI[arma]), 1300, 46, 28, Hex(0x9ad8ff), -1);
        arcade::Sprite(tArmi[arma], 1250, 46, arma < 2 ? 0.5f : 0.7f);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tArm[0], x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaCavaliere() { return std::unique_ptr<GiocoArcade>(new Cavaliere()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaCavaliere() { return sala::CreaCavaliere(); }
}  // namespace arcade
