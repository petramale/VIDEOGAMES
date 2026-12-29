// SCAVATESORI - Ugo e la miniera del Barone Taccagno (genere "raccogli e scava", 1983-84).
// Gioco originale di Mario Petramale - Elvantis.
//
// Il Barone Taccagno ha nascosto le monete del paese nelle gallerie sotto il castello. Ugo lo scavatesori
// corre sui piani di mattoni, sale le scale, si appende alle corde e raccoglie tutte le monete: allora appare
// la scala d'oro per uscire. Gli sgherri del Barone lo inseguono: Ugo scava una buca nei mattoni accanto a
// se', lo sgherro ci cade dentro e resta incastrato (e lascia la moneta che aveva preso). Se la buca si
// richiude con lo sgherro dentro, lo sgherro torna in cima alla miniera. Ma attento: anche Ugo, se resta
// in una buca, viene sepolto!
#include "sala_guerra.h"
#include "cose.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <functional>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

// caselle: 0 vuoto, 1 mattone, 2 pietra, 3 scala, 4 corda, 5 scala d'uscita (appare alla fine)
struct Corpo { int x = 0, y = 0, d = -1; float t = 0; bool cade = false; float passi = 0; };
struct Sgherro { Corpo c; int tipo = 0; bool oro = false; float tOro = 0, trappola = 0, tRinasce = 0, tFermo = 0; int esce = 0; int x0 = 0, y0 = 0; };
struct Buco { int x, y; float t; };
struct Mossa { int x, y, a; };   // a: 0..3 direzione, 4 scava a sinistra, 5 scava a destra

const char* NOMI_N[2] = { "Sgherro", "Sgherro lesto" };
const char* COL_N[2] = { "#7a3aa8", "#c8342a" };

class Scavatesori : public Sala {
public:
    const char* Nome() const override { return "scavatesori"; }
    std::string Titolo() const override { return "Scavatesori"; }
    std::string NomeEroe() const override { return "Ugo"; }
    const char* Missione() const override { return "Raccogli tutte le monete e fuggi dalla scala d'oro!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce: corri, sali e scendi le scale, appenditi alle corde (giu' per lasciarle)",
                 "Spazio / A / clic: scava una buca davanti a te. Z / X / B: scava dietro",
                 "Gli sgherri cadono nelle buche: passaci sopra! Se la buca si chiude, tornano in cima",
                 "Prese tutte le monete appare la scala d'oro: salila fino in cima" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#3f8a3a" }, { "fascia", "#d8342a" }, { "velocitaEroe", 6.0 }, { "puntiMoneta", 250 }, { "puntiTrappola", 75 }, { "puntiSepolto", 300 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore della maglia di Ugo"), Cn("fascia", "Colore della fascia"),
                             N("velocitaEroe", "Velocita' di Ugo (caselle al secondo)", 2, 12, 0.5, "%.1f"),
                             N("puntiMoneta", "Punti di una moneta", 0, 5000, 10), N("puntiTrappola", "Punti per uno sgherro in buca", 0, 2000, 5),
                             N("puntiSepolto", "Punti per uno sgherro sepolto", 0, 5000, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Cantina del Barone", "Il Pozzo delle Monete", "Le Gallerie Strette", "Il Magazzino delle Corde", "La Sala delle Colonne",
                                 "I Cunicoli Gemelli", "La Volta di Pietra", "Il Labirinto di Scale", "La Cripta del Tesoro", "La Cassaforte del Barone" };
        const char* fondi[10] = { "#2a2440", "#1e2c3a", "#2c2a22", "#22303a", "#30243a", "#1a2a2a", "#2a2a30", "#3a2420", "#20203a", "#3a3020" };
        const char* matt[10] = { "#c0603a", "#b8704a", "#a85a3a", "#c87a4a", "#9a5a5a", "#b8683a", "#8a6a5a", "#c05a4a", "#a0603a", "#d08a3a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "monete", 6 + k / 2 }, { "sgherri", std::min(6, 1 + (k + 1) / 2) }, { "lesti", k < 4 ? 0 : (k - 2) / 3 },
                          { "buche", std::max(4.0, 6.5 - 0.2 * k) }, { "trappola", 3.4 }, { "varchi", std::min(2, k / 3) }, { "corde", 2 + k % 3 },
                          { "pietra", 15 + 6 * k }, { "fondo", fondi[k] }, { "mattone", matt[k] }, { "pianta", 0 },
                          { "velocita", 0.9 + 0.03 * k }, { "bonus", 1500 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("monete", "Monete da raccogliere", 1, 24, 1), N("sgherri", "Sgherri", 0, 8, 1), N("lesti", "Di cui lesti", 0, 8, 1),
                             N("buche", "Secondi prima che una buca si richiuda", 2, 15, 0.5, "%.1f"), N("trappola", "Secondi di uno sgherro in buca", 1, 10, 0.1, "%.1f"),
                             N("varchi", "Varchi nei piani (per piano)", 0, 3, 1), N("corde", "Corde", 0, 8, 1), N("pietra", "Pietra nei piani (%)", 0, 100, 1),
                             Cn("fondo", "Colore della galleria"), Cn("mattone", "Colore dei mattoni"), N("pianta", "Pianta fissa (0 = nuova a ogni partita)", 0, 9999, 1) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Sgherri", true, "Gli sgherri del Barone: il primo e' quello normale, il secondo quello lesto.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore della divisa"), N("velocita", "Velocita' (%)", 30, 250, 5) }), 2, 2, "Sgherro"));
        json s = json::array();
        for (int k = 0; k < 2; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", k ? 135 : 100 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "sc_scava", "Scava una buca" }, { "sc_moneta", "Moneta" }, { "sc_trappola", "Sgherro in buca" }, { "sc_sepolto", "Sgherro sepolto" },
                 { "sc_uscita", "Appare la scala d'oro" }, { "sc_cade", "Caduta" }, { "sc_chiude", "Buca che si chiude" } };
    }
    void CreaSuoni() override {
        CreaSuono("sc_scava", 0.3f, [](float t) { return 0.26f * Rumore() * Inviluppo(t, 0, 0.3f, 1.5f) * (0.6f + 0.4f * std::sin(t * 120)); });
        CreaSuono("sc_moneta", 0.3f, [](float t) { return 0.2f * Onda(3, (t < 0.07f ? 1319 : 1976) * t) * Inviluppo(t, 0, 0.3f, 1.3f); });
        CreaSuono("sc_trappola", 0.35f, [](float t) { return 0.22f * Onda(1, (700 - 500 * t) * t) * Inviluppo(t, 0, 0.35f, 1.4f); });
        CreaSuono("sc_sepolto", 0.6f, [](float t) { return 0.24f * Rumore() * Inviluppo(t, 0, 0.6f, 2) + 0.18f * Onda(0, (180 - 80 * t) * t) * Inviluppo(t, 0, 0.6f, 1.5f); });
        CreaSuono("sc_uscita", 1.0f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 1319, 1568 }; int n = std::min(5, (int)(t * 8)); return 0.2f * Onda(0, m[n] * t) * Inviluppo(t, 0, 1.0f, 1.1f); });
        CreaSuono("sc_cade", 0.4f, [](float t) { return 0.12f * Onda(0, (900 - 600 * t) * t) * Inviluppo(t, 0, 0.4f, 1.5f); });
        CreaSuono("sc_chiude", 0.25f, [](float t) { return 0.18f * Rumore() * Inviluppo(t, 0, 0.25f, 2.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Scavatesori - Tema", 144, 8, "E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:2 D5:1 E5:1 G5:1 E5:1 D5:2 A4:2 C5:1 D5:1 E5:1 G5:1 A5:1 C6:1 B5:1 G5:1 A5:4",
                    "A3:1 C4:1 E4:1 C4:1 F3:1 A3:1 G3:1 B3:1", "A1:1 A2:1 E2:1 A2:1 F1:1 F2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Scavatesori - Le gallerie", 160, 8, "A4:1 C5:1 E5:1 A5:1 G5:1 E5:1 D5:1 C5:1 D5:1 F5:1 A5:1 F5:1 E5:2 C5:2 B4:1 D5:1 G5:1 B5:1 A5:1 G5:1 E5:1 C5:1 A4:4",
                    "A3:1 E4:1 D4:1 A3:1 D4:1 F4:1 E4:1 C4:1", "A1:1 E2:1 D2:1 A1:1 D2:1 D2:1 E2:1 A1:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Scavatesori - Corde e scale", 132, 8, "D5:1 E5:1 F5:1 A5:1 G5:2 E5:2 F5:1 E5:1 D5:1 C5:1 D5:2 A4:2 B4:1 C5:1 D5:1 F5:1 E5:1 C5:1 A4:1 C5:1 D5:4",
                    "D4:1 F4:1 C4:1 E4:1 Bb3:1 D4:1 A3:1 C#4:1", "D2:1 D3:1 C2:1 C3:1 Bb1:1 Bb2:1 A1:1 A2:1", "K.h.S.hKK.h.S.hh"),
            Componi("Scavatesori - La cassaforte", 176, 8, "E5:1 E5:1 G5:1 E5:1 B5:1 A5:1 G5:1 E5:1 F#5:1 G5:1 A5:1 B5:1 C6:2 B5:2 A5:1 G5:1 F#5:1 E5:1 D#5:1 F#5:1 B4:1 D#5:1 E5:4",
                    "E4:1 G4:1 B4:1 G4:1 C4:1 E4:1 B3:1 D#4:1", "E2:1 E3:1 E2:1 E3:1 C2:1 C3:1 B1:1 B2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    static constexpr int L = 28, A = 16;
    static constexpr float C = 60, OX = 120, OY = HUD + 16;
    Griglia g, g0;                  // g0 = la pianta all'inizio (per ricominciare dopo una vita persa)
    std::vector<char> oro, oro0;
    std::vector<Sgherro> sgherri;
    std::vector<Buco> buchi;
    Corpo e; int vista = 1; float tScava = 0; int scavoPrenotato = 0; float tPrenota = 0;
    int xVia = 1, yVia = 14, xUscita = 10;
    bool uscita = false;
    int moneteTot = 0;
    float tLuce = 0;
    Texture2D tCorsa[8]{}, tFermo{}, tSale[4]{}, tCade{}, tScavaT{}, tColpito{}, tFesta{};
    Texture2D tG[2][14]{};   // 0-7 corsa, 8 fermo, 9-12 sale, 13 in buca
    std::string firma;

    // ---------------- grafica ----------------
    Persona Ugo() const {
        Persona p;
        p.cappello = "fascia"; p.coloreCappello = Esa(ColoreDi(Gen(), "fascia", Hex(0xd8342a)));
        p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0x3f8a3a))); p.pantaloni = "#5a4030"; p.scarpe = "#3a2414";
        p.capelli = "#5a3010"; p.stileCapelli = 3; p.oggetto = "pala";
        return p;
    }
    Persona Sgh(int k) const {
        Persona p;
        std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a3aa8)));
        p.cappello = "berretto"; p.coloreCappello = sh(col, -0.15f); p.maglia = col; p.pantaloni = "#2a2a3a"; p.scarpe = "#1a1a1a";
        p.pelle = "#e8b48a"; p.capelli = "#2a1a10"; p.baffi = true; p.cintura = "#e8c040"; p.grosso = 1.12f; p.occhi = "#3a2a1a";
        return p;
    }
    void PreparaGrafica() override {
        Persona u = Ugo();
        std::string f = u.maglia + u.coloreCappello;
        for (int k = 0; k < 2; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a3aa8)));
        if (f == firma && tFesta.id) return;
        firma = f;
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, u, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, u, 0, 0); });
        for (int i = 0; i < 4; i++) { Libera(tSale[i]); tSale[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, u, 5, i * 0.25f); }); }
        Libera(tCade); tCade = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, u, 2, 0.5f); });
        Libera(tScavaT); tScavaT = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, u, 6, 0.6f); });
        Libera(tColpito); tColpito = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, u, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, u, 4, 0.5f); });
        for (int k = 0; k < 2; k++) {
            Persona s = Sgh(k);
            for (int i = 0; i < 8; i++) { Libera(tG[k][i]); tG[k][i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, s, 1, i / 8.0f); }); }
            Libera(tG[k][8]); tG[k][8] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, s, 0, 0); });
            for (int i = 0; i < 4; i++) { Libera(tG[k][9 + i]); tG[k][9 + i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, s, 5, i * 0.25f); }); }
            Libera(tG[k][13]); tG[k][13] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, s, 3, 0.5f); });
        }
    }

    // ---------------- caselle ----------------
    int T(int x, int y) const { return g.Get(x, y, 2); }
    bool Solido(int x, int y) const { int t = T(x, y); return t == 1 || t == 2; }
    bool ScalaA(int x, int y) const { int t = T(x, y); return t == 3 || (t == 5 && uscita); }
    bool Passa(int x, int y) const { return g.Dentro(x, y) && !Solido(x, y); }
    bool InBuca(const Sgherro& s) const { return s.trappola > 0 && s.tRinasce <= 0; }
    bool SgherroFermo(int x, int y) const {
        for (auto& s : sgherri) if (InBuca(s) && s.c.x == x && s.c.y == y) return true;
        return false;
    }
    bool Sostenuto(int x, int y) const {
        return ScalaA(x, y) || T(x, y) == 4 || y + 1 >= A || Solido(x, y + 1) || ScalaA(x, y + 1) || SgherroFermo(x, y + 1);
    }
    bool Puo(int x, int y, int d) const {
        int nx = x + DX[d], ny = y + DY[d];
        if (!Passa(nx, ny)) return false;
        if (d == 3) return ScalaA(x, y);
        return true;
    }
    const Buco* BucoA(int x, int y) const { for (auto& b : buchi) if (b.x == x && b.y == y) return &b; return nullptr; }
    bool PuoScavare(int x, int y, int s) const {
        int cx = x + s;
        if (!g.Dentro(cx, y + 1) || !Sostenuto(x, y) || T(x, y) == 3) return false;
        if (T(cx, y + 1) != 1 || BucoA(cx, y + 1)) return false;
        int t = T(cx, y);
        if (t != 0 && t != 4) return false;
        if (t == 0 && uscita && T(cx, y) == 5) return false;
        return true;
    }
    void Mosse(int x, int y, bool scavo, std::vector<Mossa>& out) const {
        out.clear();
        if (!Sostenuto(x, y)) { if (Passa(x, y + 1)) out.push_back({ x, y + 1, 1 }); return; }
        for (int d = 0; d < 4; d++) if (Puo(x, y, d)) out.push_back({ x + DX[d], y + DY[d], d });
        if (scavo) for (int s = -1; s <= 1; s += 2) if (PuoScavare(x, y, s)) out.push_back({ x + s, y + 1, s < 0 ? 4 : 5 });
    }
    // ricerca in ampiezza: la prima mossa per arrivare a una casella "meta"; -1 se non si arriva, -2 se gia' arrivati
    int Primo(int sx, int sy, const std::function<bool(int, int)>& meta, bool scavo, const std::vector<char>* evita) const {
        if (meta(sx, sy)) return -2;
        std::vector<int> primo((size_t)L * A, -1);
        std::vector<char> visto((size_t)L * A, 0);
        std::vector<int> coda; coda.reserve(L * A);
        coda.push_back(sy * L + sx); visto[sy * L + sx] = 1;
        std::vector<Mossa> mv;
        for (size_t q = 0; q < coda.size(); q++) {
            int i = coda[q], x = i % L, y = i / L;
            Mosse(x, y, scavo, mv);
            for (auto& m : mv) {
                if (!g.Dentro(m.x, m.y)) continue;
                int j = m.y * L + m.x;
                if (visto[j] || (evita && (*evita)[j])) continue;
                visto[j] = 1; primo[j] = q == 0 ? m.a : primo[i];
                if (meta(m.x, m.y)) return primo[j];
                coda.push_back(j);
            }
        }
        return -1;
    }
    std::vector<char> Raggiunte(int sx, int sy) const {
        std::vector<char> visto((size_t)L * A, 0);
        std::vector<int> coda{ sy * L + sx }; visto[sy * L + sx] = 1;
        std::vector<Mossa> mv;
        for (size_t q = 0; q < coda.size(); q++) {
            int i = coda[q];
            Mosse(i % L, i / L, false, mv);
            for (auto& m : mv) { if (!g.Dentro(m.x, m.y)) continue; int j = m.y * L + m.x; if (!visto[j]) { visto[j] = 1; coda.push_back(j); } }
        }
        return visto;
    }

    // ---------------- livello ----------------
    bool Genera(Caso& r, bool semplice) {
        g.Crea(L, A, 0);
        const int piani[4] = { 12, 9, 6, 3 };
        int varchi = semplice ? 0 : std::max(0, std::min(3, IntDi(Liv(), "varchi", 1)));
        float pietra = NumDi(Liv(), "pietra", 20) / 100.0f;
        for (int x = 0; x < L; x++) g.At(x, A - 1) = 1;   // il fondo: mattoni, con qualche lastra di pietra
        for (int n = 0; n < 3; n++) if (r.P(pietra)) { int a = r.I(0, L - 5), w = r.I(2, 5); for (int x = a; x < a + w; x++) g.At(x, A - 1) = 2; }
        std::vector<int> scaleDi[4];
        for (int k = 0; k < 4; k++) {
            int R = piani[k];
            for (int x = 0; x < L; x++) g.At(x, R) = 1;
            for (int n = 0; n < 4; n++) if (r.P(pietra)) { int a = r.I(0, L - 4), w = r.I(2, 4); for (int x = a; x < a + w && x < L; x++) g.At(x, R) = 2; }
            int nv = varchi ? r.I(0, varchi) : 0;
            for (int n = 0; n < nv; n++) {
                int a = r.I(3, L - 6), w = r.I(1, 2);
                for (int x = a; x < a + w; x++) g.At(x, R) = 0;
                if (r.P(0.5f)) for (int x = a - 1; x <= a + w; x++) if (g.At(x, R - 1) == 0) g.At(x, R - 1) = 4;   // una corda sopra il varco
            }
            // scale dal piano di sotto (riga R+2) a questo (riga R-1)
            int ns = r.I(2, 3);
            for (int n = 0, prova = 0; n < ns && prova < 60; prova++) {
                int c = r.I(1, L - 2);
                bool ok = g.At(c, R) != 0 && g.At(c, R - 1) != 4;
                for (int o : scaleDi[k]) if (std::abs(o - c) < 4) ok = false;
                if (!ok) continue;
                scaleDi[k].push_back(c); n++;
                for (int y = R - 1; y <= R + 2; y++) g.At(c, y) = 3;
            }
        }
        // corde appese sotto i piani, che partono da una scala
        int nc = semplice ? 0 : std::max(0, std::min(8, IntDi(Liv(), "corde", 2)));
        for (int n = 0, prova = 0; n < nc && prova < 40; prova++) {
            int k = r.I(0, 3), R = piani[k];
            if (scaleDi[k].empty()) continue;
            int c = scaleDi[k][r.I(0, (int)scaleDi[k].size() - 1)], s = r.P(0.5f) ? 1 : -1, w = r.I(3, 7), y = R + 1;
            int fatte = 0;
            for (int i = 1; i <= w; i++) { int x = c + s * i; if (x < 0 || x >= L || g.At(x, y) != 0) break; g.At(x, y) = 4; fatte++; }
            if (fatte) n++;
        }
        // la scala d'uscita (nascosta) sopra l'ultimo piano
        for (int prova = 0; prova < 50; prova++) {
            int c = r.I(2, L - 3);
            if (g.At(c, 2) == 0 && g.At(c, 1) == 0 && Solido(c, 3)) { xUscita = c; break; }
            if (prova == 49) { xUscita = 2; g.At(2, 3) = 1; g.At(2, 2) = 0; }
        }
        for (int y = 0; y <= 2; y++) g.At(xUscita, y) = 5;
        // Ugo parte in basso
        xVia = r.P(0.5f) ? 1 : L - 2; yVia = A - 2;
        if (g.At(xVia, yVia) != 0) g.At(xVia, yVia) = 0;
        // monete
        int nm = std::max(1, std::min(24, IntDi(Liv(), "monete", 8)));
        oro.assign((size_t)L * A, 0);
        sgherri.clear(); buchi.clear(); uscita = false;
        std::vector<int> posti;
        for (int y = 2; y < A - 1; y++)
            for (int x = 0; x < L; x++) {
                int t = g.At(x, y);
                if ((t == 0 || t == 4) && Sostenuto(x, y) && !(x == xVia && y == yVia) && !(x == xUscita && y <= 2)) posti.push_back(y * L + x);
            }
        for (int n = 0, prova = 0; n < nm && prova < 400 && !posti.empty(); prova++) {
            int i = posti[r.I(0, (int)posti.size() - 1)];
            int x = i % L, y = i / L;
            bool vicino = false;
            for (int yy = y - 1; yy <= y + 1; yy++) for (int xx = x - 2; xx <= x + 2; xx++) if (g.Dentro(xx, yy) && oro[yy * L + xx]) vicino = true;
            if (vicino || std::abs(x - xVia) + std::abs(y - yVia) < 4) continue;
            oro[i] = 1; n++;
        }
        // si arriva a tutte le monete, e da ognuna alla scala d'uscita?
        uscita = true;
        auto da = Raggiunte(xVia, yVia);
        bool ok = da[2 * L + xUscita] != 0;
        for (int i = 0; i < L * A && ok; i++)
            if (oro[i]) { if (!da[i]) ok = false; else { auto r2 = Raggiunte(i % L, i / L); if (!r2[2 * L + xUscita]) ok = false; } }
        uscita = false;
        return ok;
    }
    void IniziaLivello() override {
        int pianta = IntDi(Liv(), "pianta", 0);
        Caso r; r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 3 : seme * 7919 + (uint64_t)livello * 131 + 17);
        bool ok = false;
        for (int prova = 0; prova < 40 && !ok; prova++) ok = Genera(r, false);
        if (!ok) Genera(r, true);
        g0 = g; oro0 = oro;
        moneteTot = 0; for (char o : oro) moneteTot += o;
        // gli sgherri sui piani in alto, lontani da Ugo
        int ns = std::max(0, std::min(8, IntDi(Liv(), "sgherri", 2))), nl = std::max(0, std::min(ns, IntDi(Liv(), "lesti", 0)));
        sgherri.clear();
        std::vector<int> posti;
        for (int y : { 2, 5, 8, 11 })
            for (int x = 0; x < L; x++) if (g.At(x, y) == 0 && Sostenuto(x, y) && std::abs(x - xVia) >= 6) posti.push_back(y * L + x);
        for (int n = 0; n < ns && !posti.empty(); n++) {
            int k = r.I(0, (int)posti.size() - 1);
            Sgherro s; s.x0 = posti[k] % L; s.y0 = posti[k] / L; s.tipo = n >= ns - nl ? 1 : 0;
            sgherri.push_back(s);
            posti.erase(posti.begin() + k);
        }
        Rinasci();
    }
    void Rinasci() override {
        g = g0; oro = oro0; buchi.clear(); uscita = false;
        e = Corpo(); e.x = xVia; e.y = yVia; vista = xVia < L / 2 ? 1 : -1; tScava = 0; scavoPrenotato = 0;
        for (size_t i = 0; i < sgherri.size(); i++) {
            Sgherro& s = sgherri[i];
            int tipo = s.tipo, x0 = s.x0, y0 = s.y0;
            s = Sgherro(); s.tipo = tipo; s.x0 = x0; s.y0 = y0; s.c.x = x0; s.c.y = y0; s.tFermo = 1.2f + 0.4f * i;
        }
    }
    int Rimaste() const { int n = 0; for (char o : oro) n += o; for (auto& s : sgherri) n += s.oro ? 1 : 0; return n; }

    // ---------------- gioco ----------------
    float FX(const Corpo& c) const { return c.x + (c.d >= 0 ? DX[c.d] * c.t : 0.0f); }
    float FY(const Corpo& c) const { return c.y + (c.d >= 0 ? DY[c.d] * c.t : 0.0f); }
    int ArrX(const Corpo& c) const { return c.d >= 0 ? c.x + DX[c.d] : c.x; }
    int ArrY(const Corpo& c) const { return c.d >= 0 ? c.y + DY[c.d] : c.y; }

    void DecidiEroe(const Pad& p) {
        e.cade = false;
        if (!Sostenuto(e.x, e.y)) { e.d = 1; e.cade = true; return; }
        int dir = p.x > 0.4f ? 0 : p.x < -0.4f ? 2 : -1;
        int ver = p.y < -0.5f ? 3 : p.y > 0.5f ? 1 : -1;
        e.d = -1;
        if (ver >= 0 && Puo(e.x, e.y, ver)) e.d = ver;
        else if (dir >= 0) { vista = dir == 0 ? 1 : -1; if (Puo(e.x, e.y, dir)) e.d = dir; }
    }
    bool Scava(int s) {
        if (!PuoScavare(e.x, e.y, s)) return false;
        for (auto& sg : sgherri) if (sg.tRinasce <= 0 && ArrX(sg.c) == e.x + s && (ArrY(sg.c) == e.y || sg.c.y == e.y)) return false;
        vista = s; tScava = 0.3f; e.d = -1; e.t = 0;
        buchi.push_back({ e.x + s, e.y + 1, 0 });
        Suona("sc_scava");
        part.Esplosione({ OX + (e.x + s + 0.5f) * C, OY + (e.y + 1.2f) * C }, ColoreDi(Liv(), "mattone", Hex(0xc0603a)), 12, 160, 5, 0.5f);
        return true;
    }
    void ArrivaEroe() {
        if (e.y <= 0) { Punti(500, { OX + (e.x + 0.5f) * C, OY + 40 }, Hex(0xffe066), 36); Completa(); return; }
        int i = e.y * L + e.x;
        if (oro[i]) {
            oro[i] = 0; Suona("sc_moneta");
            Punti(IntDi(Gen(), "puntiMoneta", 250), { OX + (e.x + 0.5f) * C, OY + e.y * C }, Hex(0xffe066), 34);
            part.Esplosione({ OX + (e.x + 0.5f) * C, OY + (e.y + 0.5f) * C }, Hex(0xffd84a), 14, 220, 5, 0.5f);
        }
    }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 6);
        tLuce += dt;
        // ---- buche ----
        float durata = NumDi(Liv(), "buche", 6);
        for (auto& b : buchi) {
            float prima = b.t; b.t += dt;
            if (prima < 0.25f && b.t >= 0.25f) g.At(b.x, b.y) = 0;
            if (prima < durata - 0.5f && b.t >= durata - 0.5f) Suona("sc_chiude");
        }
        for (size_t k = 0; k < buchi.size();) {
            Buco& b = buchi[k];
            if (b.t < durata) { k++; continue; }
            g.At(b.x, b.y) = 1;
            if ((e.x == b.x && e.y == b.y) || (ArrX(e) == b.x && ArrY(e) == b.y)) { part.Esplosione({ OX + (b.x + 0.5f) * C, OY + (b.y + 0.5f) * C }, Hex(0xffb04a), 30, 300, 8, 0.8f); Perdi(); return; }
            for (auto& s : sgherri)
                if (s.tRinasce <= 0 && ((s.c.x == b.x && s.c.y == b.y) || (ArrX(s.c) == b.x && ArrY(s.c) == b.y))) {
                    Suona("sc_sepolto"); Punti(IntDi(Gen(), "puntiSepolto", 300), { OX + (b.x + 0.5f) * C, OY + b.y * C }, Hex(0xffe066), 36);
                    part.Esplosione({ OX + (b.x + 0.5f) * C, OY + (b.y + 0.5f) * C }, Hex(0xb08a5a), 20, 240, 6, 0.6f);
                    s.tRinasce = 1.4f; s.trappola = 0; s.esce = 0; s.c.d = -1; s.c.t = 0; regista.Bersaglio();
                }
            buchi.erase(buchi.begin() + k);
        }
        // ---- Ugo ----
        tScava = std::max(0.0f, tScava - dt);
        tPrenota = std::max(0.0f, tPrenota - dt);
        if (p.fuocoP) { scavoPrenotato = vista; tPrenota = 0.3f; }
        if (p.bombaP) { scavoPrenotato = -vista; tPrenota = 0.3f; }
        if (tPrenota <= 0) scavoPrenotato = 0;
        if (tScava <= 0) {
            if (scavoPrenotato && e.d < 0) { Scava(scavoPrenotato); scavoPrenotato = 0; }
            if (tScava <= 0) {
                if (e.d < 0) DecidiEroe(p);
                else if (!e.cade) {   // si puo' tornare indietro a meta' passo
                    int dir = p.x > 0.4f ? 0 : p.x < -0.4f ? 2 : p.y < -0.5f ? 3 : p.y > 0.5f ? 1 : -1;
                    if (dir >= 0 && dir == Opposta(e.d)) { e.x += DX[e.d]; e.y += DY[e.d]; e.d = dir; e.t = 1 - e.t; if (dir == 0 || dir == 2) vista = dir == 0 ? 1 : -1; }
                }
                if (e.d >= 0) {
                    e.t += (e.cade ? 9.0f : ve) * dt;
                    if (e.d == 0 || e.d == 2) e.passi += ve * dt;
                    int guard = 0;
                    while (e.t >= 1 && guard++ < 3) {
                        e.x += DX[e.d]; e.y += DY[e.d]; e.t -= 1;
                        ArrivaEroe();
                        if (!InGioco()) return;
                        if (scavoPrenotato && Sostenuto(e.x, e.y) && Scava(scavoPrenotato)) { scavoPrenotato = 0; break; }
                        DecidiEroe(p);
                        if (e.d < 0) { e.t = 0; break; }
                    }
                }
            }
        }
        // ---- monete finite: la scala d'oro ----
        if (!uscita && Rimaste() == 0) {
            uscita = true; Suona("sc_uscita"); Scritta2("LA SCALA D'ORO!", { OX + (xUscita + 0.5f) * C, OY + 120 }, Hex(0xffe066), 44, 2.0f);
            part.Esplosione({ OX + (xUscita + 0.5f) * C, OY + 1.5f * C }, Hex(0xffd84a), 40, 300, 6, 1.0f);
        }
        // ---- sgherri ----
        float durTrap = NumDi(Liv(), "trappola", 3.4f);
        int hx = ArrX(e), hy = ArrY(e);
        for (size_t i = 0; i < sgherri.size(); i++) {
            Sgherro& s = sgherri[i];
            if (s.tRinasce > 0) {
                s.tRinasce -= dt;
                if (s.tRinasce <= 0) {   // torna in cima alla miniera
                    for (int prova = 0; prova < 40; prova++) {
                        int x = caso.I(0, L - 1);
                        if (Passa(x, 0) && Passa(x, 1) && T(x, 0) != 5 && std::abs(x - e.x) >= 4) { s.c = Corpo(); s.c.x = x; s.c.y = 0; break; }
                        if (prova == 39) { s.c = Corpo(); s.c.x = s.x0; s.c.y = s.y0; }
                    }
                    s.oro = false; s.tFermo = 0.3f;
                }
                continue;
            }
            float v = 4.0f * vel * NumDi(Elem("nemici", s.tipo), "velocita", 100) / 100.0f * (0.85f + 0.25f * regista.sfida);
            if (s.trappola > 0) {
                s.trappola -= dt;
                if (s.trappola <= 0) { s.esce = 1; s.c.d = 3; s.c.t = 0; }
                else continue;
            }
            if (s.tFermo > 0) { s.tFermo -= dt; continue; }
            if (s.oro) s.tOro -= dt;
            if (s.c.d < 0) DecidiSgherro(s, (int)i, hx, hy);
            if (s.c.d >= 0) {
                s.c.t += (s.c.cade ? 8.0f : s.esce ? v * 0.7f : v) * dt;
                if (s.c.d == 0 || s.c.d == 2) s.c.passi += v * dt;
                int guard = 0;
                while (s.c.t >= 1 && guard++ < 3) {
                    s.c.x += DX[s.c.d]; s.c.y += DY[s.c.d]; s.c.t -= 1;
                    ArrivaSgherro(s);
                    if (s.trappola > 0) break;
                    DecidiSgherro(s, (int)i, hx, hy);
                    if (s.c.d < 0) { s.c.t = 0; break; }
                }
            }
            // preso!
            if (s.trappola <= 0 && std::fabs(FX(s.c) - FX(e)) < 0.65f && std::fabs(FY(s.c) - FY(e)) < 0.7f) {
                part.Esplosione({ OX + (FX(e) + 0.5f) * C, OY + (FY(e) + 0.5f) * C }, Hex(0xffb04a), 30, 320, 8, 0.8f);
                Perdi(); return;
            }
        }
        regista.Osserva(dt, (OX + FX(e) * C) / 1920, (OY + FY(e) * C) / 1080, p.fuoco);
    }
    bool Occupata(int x, int y, int io) const {
        for (size_t k = 0; k < sgherri.size(); k++) {
            if ((int)k == io || sgherri[k].tRinasce > 0) continue;
            const Corpo& c = sgherri[k].c;
            if ((c.x == x && c.y == y) || (ArrX(c) == x && ArrY(c) == y)) return true;
        }
        return false;
    }
    void ArrivaSgherro(Sgherro& s) {
        int x = s.c.x, y = s.c.y;
        if (s.esce == 2) s.esce = 0;
        if (s.c.cade && BucoA(x, y) && T(x, y) == 0 && s.esce == 0) {   // cade in una buca
            s.trappola = NumDi(Liv(), "trappola", 3.4f); s.c.d = -1; s.c.t = 0; s.c.cade = false;
            Suona("sc_trappola"); Punti(IntDi(Gen(), "puntiTrappola", 75), { OX + (x + 0.5f) * C, OY + y * C }, Hex(0xffffff), 30); regista.Bersaglio();
            if (s.oro) { s.oro = false; if (g.Dentro(x, y - 1) && !oro[(y - 1) * L + x]) oro[(y - 1) * L + x] = 1; }
            return;
        }
        int i = y * L + x;
        if (!s.oro && oro[i] && caso.P(0.5f)) { s.oro = true; oro[i] = 0; s.tOro = caso.F(3, 9); }
        else if (s.oro && s.tOro <= 0 && !oro[i] && T(x, y) == 0 && Sostenuto(x, y) && !BucoA(x, y + 1)) { s.oro = false; oro[i] = 1; }
    }
    void DecidiSgherro(Sgherro& s, int io, int hx, int hy) {
        Corpo& c = s.c;
        c.cade = false;
        if (s.esce == 1) {   // e' salito sul bordo della buca: ora di lato
            int pref = hx >= c.x ? 1 : -1;
            int d = -1;
            for (int sg : { pref, -pref }) if (Passa(c.x + sg, c.y) && !Occupata(c.x + sg, c.y, io)) { d = sg > 0 ? 0 : 2; break; }
            s.esce = d >= 0 ? 2 : 0; c.d = d; return;
        }
        if (!Sostenuto(c.x, c.y)) { c.d = 1; c.cade = true; return; }
        int d = -1;
        if (caso.P(0.1f * (1.3f - regista.sfida))) {
            std::vector<Mossa> mv; Mosse(c.x, c.y, false, mv);
            if (!mv.empty()) d = mv[caso.I(0, (int)mv.size() - 1)].a;
        } else {
            d = Primo(c.x, c.y, [&](int x, int y) { return x == hx && y == hy; }, false, nullptr);
            if (d == -1 || d == -2) {
                d = -1;
                int s2 = hx > c.x ? 0 : hx < c.x ? 2 : -1;
                if (s2 >= 0 && Puo(c.x, c.y, s2)) d = s2;
            }
        }
        if (d >= 0 && d != 1 && Occupata(c.x + DX[d], c.y + DY[d], io)) d = -1;
        c.d = d;
        if (d < 0) s.tFermo = 0.15f;
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        if (tScava > 0) return p;
        int x = ArrX(e), y = ArrY(e);
        // celle da evitare: gli sgherri liberi e intorno
        std::vector<char> evita((size_t)L * A, 0);
        for (auto& s : sgherri) {
            if (s.tRinasce > 0) continue;
            if (InBuca(s)) {   // sta per uscire dalla buca: non starci sopra
                if (s.trappola < 1.2f && g.Dentro(s.c.x, s.c.y - 1)) evita[(s.c.y - 1) * L + s.c.x] = 1;
                continue;
            }
            int cs[2][2] = { { s.c.x, s.c.y }, { ArrX(s.c), ArrY(s.c) } };
            for (auto& q : cs)
                for (int d = -1; d < 4; d++) {
                    int xx = q[0] + (d >= 0 ? DX[d] : 0), yy = q[1] + (d >= 0 ? DY[d] : 0);
                    if (g.Dentro(xx, yy) && !(xx == x && yy == y)) evita[yy * L + xx] = 1;
                }
        }
        // uno sgherro arriva sulla stessa riga: buca!
        if (e.d < 0 && Sostenuto(x, y))
            for (auto& s : sgherri) {
                if (s.tRinasce > 0 || InBuca(s) || s.esce) continue;
                if (ArrY(s.c) != y && s.c.y != y) continue;
                float dx = FX(s.c) - x;
                int sg = dx > 0 ? 1 : -1;
                if (std::fabs(dx) > 1.6f && std::fabs(dx) < 4.2f && PuoScavare(x, y, sg)) {
                    if (sg == vista) p.fuoco = p.fuocoP = true; else p.bomba = p.bombaP = true;
                    return p;
                }
            }
        // a meta' passo verso uno sgherro: indietro
        if (e.d >= 0 && !e.cade)
            for (auto& s : sgherri) {
                if (s.tRinasce > 0 || InBuca(s)) continue;
                if (std::fabs(FX(s.c) - x) < 1.7f && std::fabs(FY(s.c) - y) < 0.9f && std::fabs(FX(s.c) - FX(e)) > 0.3f) {
                    int o = Opposta(e.d);
                    if (o == 0) p.x = 1; else if (o == 2) p.x = -1; else if (o == 3) p.y = -1; else p.y = 1;
                    return p;
                }
            }
        int a;
        if (Rimaste() > 0) a = Primo(x, y, [&](int xx, int yy) { return oro[yy * L + xx] != 0; }, true, &evita);
        else a = Primo(x, y, [&](int xx, int yy) { return xx == xUscita && yy == 0; }, true, &evita);
        if (a == -1) {   // niente strada larga: si evitano solo le caselle degli sgherri
            std::vector<char> ev2((size_t)L * A, 0);
            for (auto& s : sgherri) {
                if (s.tRinasce > 0 || InBuca(s)) continue;
                if (g.Dentro(s.c.x, s.c.y)) ev2[s.c.y * L + s.c.x] = 1;
                if (g.Dentro(ArrX(s.c), ArrY(s.c))) ev2[ArrY(s.c) * L + ArrX(s.c)] = 1;
            }
            ev2[y * L + x] = 0;
            if (Rimaste() > 0) a = Primo(x, y, [&](int xx, int yy) { return oro[yy * L + xx] != 0; }, true, &ev2);
            else a = Primo(x, y, [&](int xx, int yy) { return xx == xUscita && yy == 0; }, true, &ev2);
        }
        if (a == -1) {   // niente strada: via dallo sgherro piu' vicino, verso dove ci si puo' muovere di piu'
            auto lontano = [&](int xx, int yy) {
                float m = 99;
                for (auto& s : sgherri) if (s.tRinasce <= 0 && !InBuca(s)) m = std::min(m, std::fabs(FX(s.c) - xx) + 1.5f * std::fabs(FY(s.c) - yy));
                return m;
            };
            std::vector<Mossa> mv, mv2; Mosse(x, y, false, mv);
            float best = lontano(x, y); int bd = -1;
            for (auto& m : mv) { Mosse(m.x, m.y, false, mv2); float v = lontano(m.x, m.y) + 0.3f * mv2.size(); if (v > best) { best = v; bd = m.a; } }
            if (bd == 0) p.x = 1; else if (bd == 2) p.x = -1; else if (bd == 3) p.y = -1; else if (bd == 1) p.y = 1;
            return p;
        }
        if (a == -2) return p;
        if (a >= 4) {
            int sg = a == 4 ? -1 : 1;
            if (e.d >= 0) return p;   // prima si ferma
            if (sg == vista) p.fuoco = p.fuocoP = true; else p.bomba = p.bombaP = true;
            return p;
        }
        if (a == 0) p.x = 1; else if (a == 2) p.x = -1; else if (a == 3) p.y = -1; else if (a == 1) p.y = 1;
        return p;
    }

    // ---------------- disegno ----------------
    // il mattone: 'da' = quanto manca dall'alto (0 intero, 1 scavato del tutto)
    void Mattone(int x, int y, float da, Color c) {
        if (da >= 0.98f) return; Rectangle q{ OX + x * C, OY + (y + da) * C, C, C * (1 - da) };
        materia::Lastra(materia::MATTONI, q, c, { q.x, q.y }, 0.42f, 0, 0.12f); if (da > 0) DrawRectangleRec({ q.x, q.y, q.width, 5 }, Hex(0x2a1810, 160));
    }
    void ScalaV(int x, int y, Color c, float a) {
        float px = OX + x * C, py = OY + y * C; Color k = ConAlfa(c, a);
        for (int i = 0; i < 3; i++) materia::Asta({ px + 11, py + C * (i + 0.5f) / 3 }, { px + C - 11, py + C * (i + 0.5f) / 3 }, 6.5f, k);
        for (float d : { 12.0f, C - 12.0f }) materia::Asta({ px + d, py }, { px + d, py + C }, 9, k);
    }
    void MucchioOro(float px, float py, float g) {
        const float m[7][2] = { { -15, 9 }, { 0, 11 }, { 15, 9 }, { -8, 1 }, { 8, 1 }, { 0, -8 }, { 3, 6 } };
        OmbraATerra(px, py + 20 * g, 30 * g, 7 * g, 0.7f); for (int i = 0; i < 7; i++) cose::Disegna(cose::MONETA, { px + m[i][0] * g, py + m[i][1] * g }, 27 * g);
    }
    void DisegnaPersona(const Texture2D& tx, float fx, float fy, bool flip, float rot = 0, float alt = 74) {
        float sc = alt / 236.0f;
        float px = OX + (fx + 0.5f) * C, piedi = OY + (fy + 1) * C - 2;
        arcade::Sprite(tx, px, piedi - 118 * sc, sc, rot, WHITE, flip);
    }
    int LuogoSala() const override { return amb::GROTTA; }
    float VeloSala() const override { return 0.45f; }
    void Scena() override {
        PreparaGrafica();
        Color fondo = ColoreDi(Liv(), "fondo", Hex(0x2a2440));
        if (!SfondoProprio()) {
            materia::Lastra(materia::ROCCIA, { 0, HUD, 1920, 1080 - HUD }, Mescola(fondo, WHITE, 0.10f), { 0, 0 }, 1.5f, 0, 0.3f);
            for (int i = 0; i < 60; i++) { float x = 1920 * Hash01(i * 5 + livello * 91), y = HUD + 1000 * Hash01(i * 5 + 1); float l = 0.5f + 0.5f * std::sin(tLuce * (1 + Hash01(i)) + i * 2.0f); DrawCircleV({ x, y }, 1.5f + 1.5f * Hash01(i + 9), Hex(i % 3 ? 0xffe08a : 0x9ad8ff, (unsigned char)(170 * l))); }
            // l'armatura della miniera, con le lanterne accese
            Color le = Mescola(Hex(0x6a4a30), fondo, 0.35f);
            for (float y : { HUD + 26.0f, 620.0f }) { materia::Lastra(materia::ASSI, { 0, y, 1920, 26 }, le, { 0, y }, 0.6f, 5, 0.3f); DrawRectangleGradientV(0, (int)y + 26, 1920, 26, Hex(0x000000, 110), Hex(0x000000, 0)); }
            for (int i = 0; i < 6; i++) {
                float x = 160 + i * 330.0f, y = 300 + (i % 2) * 360, fl = 0.85f + 0.15f * std::sin(tLuce * 7 + i * 2.1f);
                materia::Lastra(materia::ASSI, { x - 4, HUD, 30, 1080 - HUD }, le, { x, 0 }, 0.6f, 6, 0.1f); materia::Striscia(materia::ASSI, { x - 70, HUD + 130 }, { x + 11, HUD + 52 }, 16, le, 0.6f); materia::Striscia(materia::ASSI, { x + 11, HUD + 52 }, { x + 92, HUD + 130 }, 16, le, 0.6f);
                Bagliore(x + 11, y, 230 * fl, Hex(0xffb050, 120)); Bagliore(x + 11, y, 80 * fl, Hex(0xffe0a0, 150)); cose::Disegna(cose::TORCIA, { x + 11, y + 26 }, 74); Fiammata({ x + 11, y + 2 }, 24, 50, tLuce + i, 1, 0, false);
            }
        }
        DrawRectangleRec({ OX - 6, OY - 6, L * C + 12, A * C + 12 }, Fade(BLACK, 0.30f));
        float durata = NumDi(Liv(), "buche", 6); Color matt = ColoreDi(Liv(), "mattone", Hex(0xc0603a));
        for (int y = 0; y < A; y++)
            for (int x = 0; x < L; x++) {
                int t = g.At(x, y);
                float px = OX + x * C, py = OY + y * C;
                if (t == 2) materia::Lastra(materia::PIETRA, { px, py, C, C }, Hex(0x9aa2b4), { px, py }, 0.45f, 5, 0.15f);
                else if (t == 3) ScalaV(x, y, Hex(0xb07a42), 1);
                else if (t == 4) { float s = 3 * std::sin(tLuce * 1.6f + x * 0.5f); materia::Asta({ px, py + 10 + s * 0.3f }, { px + C, py + 10 + s * 0.3f }, 8, Hex(0xc8a468)); for (int k = 0; k < 6; k++) DrawLineEx({ px + k * C / 6, py + 13 }, { px + (k + 0.7f) * C / 6, py + 7 }, 1.8f, Hex(0x5a3a18, 170)); }
                else if (t == 5 && uscita) { Bagliore(px + C / 2, py + C / 2, C, Hex(0xffd040, 80)); ScalaV(x, y, Hex(0xf0c038), 0.8f + 0.2f * std::sin(tLuce * 6)); }
                else if (t == 1) { const Buco* b = BucoA(x, y); Mattone(x, y, b ? std::min(1.0f, b->t / 0.25f) : 0, matt); }
                if (t == 1 || t == 2) {      // luce sull'orlo di sopra, ombra sotto e di lato
                    auto Pieno = [&](int a, int b) { int q = T(a, b); return q == 1 || q == 2; };
                    if (!Pieno(x, y - 1) && !BucoA(x, y)) { DrawRectangleRec({ px, py, C, 3 }, Hex(0xffe8c0, 120)); DrawRectangleRec({ px, py + 3, C, 3 }, Hex(0xffe8c0, 40)); }
                    if (!Pieno(x, y + 1) && y + 1 < A) DrawRectangleGradientV((int)px, (int)(py + C), (int)C, 18, Hex(0x000000, 130), Hex(0x000000, 0));
                    if (!Pieno(x + 1, y) && x + 1 < L) DrawRectangleGradientH((int)(px + C), (int)py, 10, (int)C, Hex(0x000000, 90), Hex(0x000000, 0));
                }
            }
        // le buche: buio dentro, e il mattone che ricresce dal basso
        for (auto& b : buchi) {
            if (b.t < 0.25f) continue;
            DrawRectangleGradientV((int)(OX + b.x * C + 4), (int)(OY + b.y * C), (int)C - 8, (int)C, Fade(BLACK, 0.15f), Fade(BLACK, 0.55f));
            float rest = durata - b.t;
            if (rest < 0.6f) Mattone(b.x, b.y, std::max(0.0f, rest / 0.6f), matt);
        }
        // monete
        for (int i = 0; i < L * A; i++)
            if (oro[i]) {
                int x = i % L, y = i / L;
                float px = OX + (x + 0.5f) * C, py = OY + (y + 0.62f) * C;
                DrawCircleGradient((int)px, (int)py, 34, Fade(Hex(0xffe060), 0.25f + 0.1f * std::sin(tLuce * 4 + i)), Fade(Hex(0xffe060), 0));
                MucchioOro(px, py, 0.95f);
            }
        // sgherri
        for (size_t i = 0; i < sgherri.size(); i++) {
            const Sgherro& s = sgherri[i];
            if (s.tRinasce > 0) continue;
            bool flip = s.c.d == 2 || (s.c.d < 0 && e.x < s.c.x);
            int fr = 8;
            if (s.trappola > 0) fr = 13;
            else if (s.c.cade) fr = 13;
            else if (s.c.d == 1 || s.c.d == 3 || (ScalaA(s.c.x, s.c.y) && !Solido(s.c.x, s.c.y + 1) && s.c.d < 0)) fr = 9 + ((int)((FY(s.c) + FX(s.c)) * 5)) % 4;
            else if (s.c.d == 0 || s.c.d == 2) fr = ((int)(s.c.passi * 4.4f)) % 8;
            float fx = FX(s.c), fy = FY(s.c);
            if (T(s.c.x, s.c.y) == 4 && s.c.d != 1) fy += 0.3f;
            float tr = s.trappola > 0 ? std::sin(tLuce * 30) * 6 : 0;
            if (DisegnaGrafica(Elem("nemici", s.tipo), { OX + (fx + 0.5f) * C, OY + (fy + 0.5f) * C }, 74, "corsa|fermo", tempo, flip)) continue;
            Bagliore(OX + (fx + 0.5f) * C, OY + (fy + 0.5f) * C, 78, ConAlfa(Mescola(ColoreDi(Elem("nemici", s.tipo), "colore", Hex(0x7a3aa8)), WHITE, 0.4f), 0.30f)); DisegnaPersona(tG[s.tipo][fr], fx, fy, flip, tr);
            if (s.oro) MucchioOro(OX + (fx + 0.5f) * C, OY + (fy - 0.25f) * C, 0.55f);
        }
        // Ugo
        float fx = FX(e), fy = FY(e);
        bool suCorda = T(e.x, e.y) == 4 && e.d != 1 && !e.cade;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : tScava > 0 ? "attacco" : e.cade ? "salto" : (e.d == 1 || e.d == 3) ? "sale" : e.d >= 0 ? "corsa" : "fermo";
        if (!EroeProprio({ OX + (fx + 0.5f) * C, OY + (fy + 0.5f) * C }, 74, an, vista < 0)) {
            Bagliore(OX + (fx + 0.5f) * C, OY + (fy + 0.45f) * C, 130, Hex(0xffd890, 90)); const Texture2D* tx = &tFermo;
            if (InMorte()) tx = &tColpito;
            else if (InFesta()) tx = &tFesta;
            else if (tScava > 0) tx = &tScavaT;
            else if (e.cade) tx = &tCade;
            else if (e.d == 1 || e.d == 3 || suCorda || (ScalaA(e.x, e.y) && !Solido(e.x, e.y + 1) && e.d < 0)) tx = &tSale[((int)((fy + fx) * 5)) % 4];
            else if (e.d == 0 || e.d == 2) tx = &tCorsa[((int)(e.passi * 4.4f)) % 8];
            float rot = InMorte() ? std::sin(tempo * 20) * 20 : 0;
            DisegnaPersona(*tx, fx, fy + (suCorda ? 0.3f : 0), vista < 0, rot);
        }
    }
    void Aggiorna(float dt, const Pad& p) override {
        if (!InGioco()) tLuce += dt;
        Sala::Aggiorna(dt, p);
    }
    void HudExtra() override {
        Scritta("MONETE " + std::to_string(moneteTot - Rimaste()) + " / " + std::to_string(moneteTot), 520, 46, 30, uscita ? Hex(0xffe066) : Hex(0x9ae86a), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaScavatesori() { return std::unique_ptr<GiocoArcade>(new Scavatesori()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaScavatesori() { return sala::CreaScavatesori(); }
}  // namespace arcade
