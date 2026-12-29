// IL BANCO DELLE GRANITE - servi i bagnanti lungo i banconi del chiosco (genere del barista di corsa, 1983).
// Gioco originale di Mario Petramale - Elvantis.
//
// Tina ha un chiosco sulla spiaggia con quattro banconi. Dall'altra parte arrivano i bagnanti assetati e si
// avvicinano un passo alla volta. Tina fa scivolare le granite lungo il bancone: chi la prende torna indietro
// di qualche passo, la beve e rimanda il bicchiere vuoto, che va preso prima che cada. Una granita che arriva
// in fondo senza nessuno si rompe, e un bagnante che arriva fino a Tina la fa arrabbiare: una vita persa.
// Le mance sul bancone fanno partire lo spettacolo della banda, e i bagnanti si fermano a guardare.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { SURFISTA, SIGNORA, PESCATORE, BIMBO, BAGNINO, TURISTA, NTIPI };
const char* NOMI_N[NTIPI] = { "Surfista", "Signora col cappello", "Pescatore", "Bimbo col secchiello", "Bagnino", "Turista" };
const char* COL_N[NTIPI] = { "#2ab8d8", "#e84a8a", "#3a7a5a", "#f0c82a", "#e83a2a", "#8a5ad8" };
const int PUNTI_N[NTIPI] = { 50, 50, 75, 100, 75, 50 };
constexpr int NB = 4;
constexpr float XPORTA = 250, XFINE = 1560, XTINA = 1660;
inline float YBanco(int b) { return 330 + b * 190.0f; }   // il piano del bancone

struct Cliente { int tipo, banco; float x, passo, beve, spinto; bool vivo, contento; };
struct Bicchiere { int banco; float x; bool pieno, vivo; };
struct Mancia { int banco; float x, t; };

class Granite : public Sala {
public:
    const char* Nome() const override { return "granite"; }
    std::string Titolo() const override { return "Il Banco delle Granite"; }
    std::string NomeEroe() const override { return "Tina"; }
    const char* Missione() const override { return "Servi le granite a tutti i bagnanti e prendi i bicchieri vuoti!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Su e giu': cambia bancone  -  Sinistra e destra: cammina lungo il bancone",
                 "Spazio / pulsante / clic: fai scivolare una granita",
                 "Prendi i bicchieri vuoti prima che cadano: stai in fondo al bancone giusto",
                 "Non lanciare granite dove non c'e' nessuno! Le mance fanno suonare la banda" };
    }
    json GeneralePredefinito() const override {
        return { { "grembiule", "#ff8ab8" }, { "maglia", "#ffffff" }, { "capelli", "#a8542a" }, { "velocitaGranita", 560 }, { "velocitaBicchiere", 300 }, { "puntiBicchiere", 100 }, { "puntiMancia", 1500 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("grembiule", "Grembiule di Tina"), Cn("maglia", "Maglietta"), Cn("capelli", "Capelli"),
                             N("velocitaGranita", "Velocita' delle granite", 200, 1500, 10), N("velocitaBicchiere", "Velocita' dei bicchieri vuoti", 100, 1000, 10),
                             N("puntiBicchiere", "Punti per un bicchiere preso", 0, 2000, 10), N("puntiMancia", "Punti per una mancia", 0, 10000, 50) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Mattina tranquilla", "Arrivano i surfisti", "Mezzogiorno", "La gita della scuola", "Ferragosto", "Il torneo di pallavolo",
                                 "Tramonto", "La festa in spiaggia", "Notte di stelle cadenti", "Il chiosco piu' famoso" };
        const char* cieli[10] = { "#8ad0f8", "#7ac8f8", "#6ac0f8", "#8ad8f0", "#5ab8f8", "#7ac0f0", "#f8a86a", "#e8786a", "#1a2a5a", "#8ad0f8" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "banconi", std::min(4, 2 + k / 2) }, { "clienti", 3 + k / 2 }, { "velocita", 1.0 + 0.09 * k }, { "arrivi", std::max(1.2, 3.0 - 0.18 * k) },
                          { "spinta", std::max(160.0, 320.0 - 15.0 * k) }, { "mance", 0.15 }, { "cielo", cieli[k] }, { "bonus", 1500 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("banconi", "Banconi in uso (1..4)", 1, 4, 1), N("clienti", "Bagnanti per ogni bancone", 1, 40, 1), N("velocita", "Velocita' dei bagnanti (x)", 0.3, 4, 0.05, "%.2f"),
                             N("arrivi", "Secondi fra un arrivo e l'altro", 0.3, 10, 0.1, "%.1f"), N("spinta", "Quanto indietreggia chi prende la granita", 0, 1200, 10),
                             N("mance", "Probabilita' di una mancia (0..1)", 0, 1, 0.05, "%.2f"), Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Bagnanti", true, "I clienti del chiosco: ognuno ha la sua velocita' e i suoi punti.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 300, 5), N("punti", "Punti", 0, 5000, 5) }), NTIPI, NTIPI, "Bagnante"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", k == BIMBO ? 140 : k == BAGNINO ? 80 : 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gb_lancia", "Granita lanciata" }, { "gb_presa", "Granita presa" }, { "gb_vuoto", "Bicchiere vuoto preso" }, { "gb_rotto", "Bicchiere rotto" },
                 { "gb_esce", "Bagnante contento" }, { "gb_mancia", "Mancia" }, { "gb_passo", "Cambio bancone" }, { "gb_rabbia", "Bagnante arrabbiato" } };
    }
    void CreaSuoni() override {
        CreaSuono("gb_lancia", 0.2f, [](float t) { return 0.1f * Rumore() * Inviluppo(t, 0, 0.2f, 1.8f) + 0.06f * Onda(3, (900 - 400 * t) * t) * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("gb_presa", 0.15f, [](float t) { return 0.12f * Onda(1, 660 * t) * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("gb_vuoto", 0.15f, [](float t) { return 0.1f * (Onda(3, 1568 * t) + Onda(3, 2093 * t)) * Inviluppo(t, 0, 0.15f, 2.5f); });
        CreaSuono("gb_rotto", 0.5f, [](float t) { return 0.25f * Rumore() * Inviluppo(t, 0, 0.5f, 2.5f) * (0.6f + 0.4f * std::sin(t * 300)); });
        CreaSuono("gb_esce", 0.4f, [](float t) { static const float m[] = { 523, 659, 784 }; int n = std::min(2, (int)(t * 8)); return 0.12f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.4f); });
        CreaSuono("gb_mancia", 0.5f, [](float t) { return 0.12f * Onda(3, (1400 + 400 * (t > 0.1f)) * t) * Inviluppo(t, 0, 0.5f, 1.5f); });
        CreaSuono("gb_passo", 0.06f, [](float t) { return 0.06f * Onda(0, 300 * t) * Inviluppo(t, 0, 0.06f, 2); });
        CreaSuono("gb_rabbia", 0.6f, [](float t) { return 0.12f * Onda(1, (300 - 150 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Tina - Il chiosco", 132, 8, "G5:1 E5:1 C5:1 E5:1 G5:1 A5:1 G5:2 F5:1 D5:1 B4:1 D5:1 F5:1 G5:1 F5:2 E5:1 G5:1 C6:1 B5:1 A5:1 G5:1 F5:1 D5:1 C5:4",
                    "C3:2 A2:2 F2:2 G2:2 C3:2 A2:2 D3:2 G2:2", "C1:1 G0:1 A0:1 E1:1 F0:1 C1:1 G0:1 D1:1", "K.hSK.hSK.hSKKSS", 3, 1),
            Componi("Tina - Granite al volo", 156, 8, "C5:1 D5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:1 A4:1 C5:1 D5:1 E5:2 G4:2 A4:1 C5:1 D5:1 E5:1 G5:1 E5:1 D5:1 C5:4",
                    "C3:2 F2:2 G2:2 C3:2 A2:2 F2:2 G2:2 C3:2", "C1:1 C2:1 F0:1 F1:1 G0:1 G1:1 C1:1 C2:1", "KhShKhShKhShKhSS", 3, 1),
            Componi("Tina - La banda", 120, 8, "F5:1 A5:1 C6:1 A5:1 Bb5:1 G5:1 E5:1 G5:1 F5:2 C5:2 D5:1 F5:1 Bb5:1 A5:1 G5:2 C6:2 A5:1 F5:1 G5:1 E5:1 F5:4",
                    "F2:2 Bb2:2 C3:2 F2:2 Bb2:2 G2:2 C3:2 F2:2", "F0:1 C1:1 Bb0:1 F1:1 C1:1 G0:1 F0:1 C1:1", "K.hSK.hSK.hSKKSS"),
            Componi("Tina - Stelle cadenti", 100, 8, "E5:2 G5:1 B5:1 E6:2 D6:1 B5:1 C6:2 A5:2 B5:1 G5:1 E5:1 G5:1 F#5:2 B4:2 E5:4",
                    "E3:2 C3:2 A2:2 B2:2 E3:2 C3:2 D3:2 B2:2", "E1:1 B0:1 C1:1 G0:1 A0:1 E1:1 B0:1 F#0:1", "K...S..hK.K.S..."),
        };
    }

    // ---------------- stato ----------------
    std::vector<Cliente> clienti;
    std::vector<Bicchiere> bicchieri;
    std::vector<Mancia> mance;
    int banco = 0, daArrivare[NB]{}, nBanchi = 4, guarda = 0;
    float tx = XTINA, tLancio = 0, tCambio = 0, tArrivo[NB]{}, tBanda = 0, tCorsa = 0;
    Texture2D tTina[5]{}, tCli[NTIPI][4]{}, tPieno{}, tVuoto{}, tMoneta{}, tBanda2[2]{}, tOmbrellone{}, tMacchina{};
    std::string firma;

    // ---------------- grafica ----------------
    Persona Tipo(int k) const {
        Persona p;
        std::string c = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x2ab8d8)));
        p.maglia = c; p.gambeNude = true; p.braccia_nude = true; p.scarpe = "#e8c88a";
        switch (k) {
        case SURFISTA: p.capelli = "#f0d070"; p.stileCapelli = 3; p.pantaloni = "#f07a2a"; p.pelle = "#e0a070"; break;
        case SIGNORA: p.capelli = "#5a3010"; p.stileCapelli = 2; p.cappello = "coloniale"; p.coloreCappello = "#f8e0a0"; p.pantaloni = c; p.ciglia = true; break;
        case PESCATORE: p.cappello = "berretto"; p.coloreCappello = "#3a5a8a"; p.baffi = true; p.pantaloni = "#5a6a8a"; p.gilet = "#c8a050"; p.grosso = 1.15f; break;
        case BIMBO: p.capelli = "#3a2010"; p.stileCapelli = 1; p.pantaloni = "#3a8ae8"; p.grosso = 0.85f; break;
        case BAGNINO: p.capelli = "#2a1a0a"; p.cappello = "visiera"; p.coloreCappello = "#e83a2a"; p.maglia = "#e83a2a"; p.pantaloni = "#e83a2a"; p.pelle = "#c88a5a"; p.grosso = 1.2f; break;
        default: p.capelli = "#8a8a8a"; p.cappello = "basco"; p.coloreCappello = "#5a3a8a"; p.pantaloni = "#f0f0d0"; p.baffi = true; break;
        }
        return p;
    }
    void PreparaGrafica() override {
        std::string gr = Esa(ColoreDi(Gen(), "grembiule", Hex(0xff8ab8))), ma = Esa(ColoreDi(Gen(), "maglia", Hex(0xffffff))), ca = Esa(ColoreDi(Gen(), "capelli", Hex(0xa8542a)));
        std::string f = gr + ma + ca;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff)));
        if (f == firma && tMacchina.id) return;
        firma = f;
        Persona t; t.maglia = ma; t.salopette = gr; t.capelli = ca; t.stileCapelli = 1; t.ciglia = true; t.pantaloni = "#3a6ab8"; t.cappello = "visiera"; t.coloreCappello = gr; t.braccia_nude = true;
        for (int i = 0; i < 5; i++) {
            Libera(tTina[i]);
            tTina[i] = Dipinto(256, 256, [&](K& c) {
                Persona q = t;
                if (i == 3) { q.oggetto = "granita"; DipingiPersona(c, q, 6, 0.6f); }
                else if (i == 4) DipingiPersona(c, q, 3, 0.5f);
                else if (i == 0) DipingiPersona(c, q, 0, 0);
                else DipingiPersona(c, q, 1, i == 1 ? 0.1f : 0.6f);
            });
        }
        for (int k = 0; k < NTIPI; k++) {
            Persona p = Tipo(k);
            for (int i = 0; i < 4; i++) {
                Libera(tCli[k][i]);
                tCli[k][i] = Dipinto(256, 256, [&](K& c) {
                    Persona q = p;
                    if (i == 2) { q.oggetto = "granita"; DipingiPersona(c, q, 0, 0); }
                    else if (i == 3) DipingiPersona(c, q, 4, 0.5f);
                    else DipingiPersona(c, q, 1, i == 0 ? 0.1f : 0.6f);
                });
            }
        }
        Libera(tPieno); tPieno = Dipinto(96, 128, [&](K& c) {
            Poli(c, { 22, 40, 74, 40, 66, 120, 30, 120 }, "rgba(220,240,255,0.85)");
            Poli(c, { 25, 52, 71, 52, 66, 116, 30, 116 }, "#ff5a7a", false);
            Ovale(c, 48, 42, 30, 16, "#ff8aa8"); Ovale(c, 40, 34, 14, 8, "#ffd0e0", 0, false);
            Linea(c, 56, 40, 70, 4, 5, "#3ad8a8"); Tondo(c, 34, 30, 6, "#e83a2a", false);
        });
        Libera(tVuoto); tVuoto = Dipinto(96, 128, [&](K& c) {
            Poli(c, { 22, 40, 74, 40, 66, 120, 30, 120 }, "rgba(220,240,255,0.6)");
            Poli(c, { 30, 104, 66, 104, 66, 116, 30, 116 }, "rgba(255,120,150,0.6)", false);
            Lucido(c, 34, 70, 4, 20, 0);
        });
        Libera(tMoneta); tMoneta = Dipinto(64, 64, [&](K& c) { Tondo(c, 32, 32, 24, "#ffd23a"); Tondo(c, 32, 32, 16, "#ffe880", false); Linea(c, 32, 22, 32, 42, 4, "#c8a020"); Lucido(c, 24, 22, 8, 5); });
        for (int i = 0; i < 2; i++) {
            Libera(tBanda2[i]); tBanda2[i] = Dipinto(256, 256, [&](K& c) {
                Persona b; b.maglia = i ? "#3a8ae8" : "#e8c040"; b.cappello = i ? "cilindro" : "basco"; b.coloreCappello = "#2a2a3a"; b.pantaloni = "#2a2a3a"; b.baffi = i == 1;
                DipingiPersona(c, b, 4, 0.5f);
            });
        }
        Libera(tOmbrellone); tOmbrellone = Dipinto(256, 300, [&](K& c) {
            Linea(c, 128, 60, 128, 296, 8, "#d8d8d8");
            for (int i = 0; i < 6; i++) { float a0 = PI_F + i * PI_F / 6, a1 = a0 + PI_F / 6; Poli(c, { 128, 30, 128 + std::cos(a0) * 120, 30 - std::sin(a0) * 60 + 50, 128 + std::cos(a1) * 120, 30 - std::sin(a1) * 60 + 50 }, i % 2 ? "#ffffff" : "#e83a5a"); }
        });
        Libera(tMacchina); tMacchina = Dipinto(160, 220, [&](K& c) {
            Rett(c, 20, 20, 120, 190, 16, "#e8e8f0");
            for (int i = 0; i < 3; i++) { const char* g[3] = { "#ff5a7a", "#ffd23a", "#5ad8a8" }; Rett(c, 34 + i * 32.0f, 40, 26, 70, 8, g[i]); Lucido(c, 40 + i * 32.0f, 56, 5, 14, 0); }
            Rett(c, 40, 130, 80, 20, 6, "#8a8a9a"); for (int i = 0; i < 3; i++) Rett(c, 50 + i * 24.0f, 150, 10, 24, 3, "#5a5a6a");
            Rett(c, 30, 186, 100, 14, 6, "#c8c8d8");
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        nBanchi = Clamp(IntDi(Liv(), "banconi", 4), 1, NB);
        int n = IntDi(Liv(), "clienti", 4);
        for (int b = 0; b < NB; b++) { daArrivare[b] = b < nBanchi ? n : 0; tArrivo[b] = 1.0f + b * 0.7f; }
        clienti.clear(); bicchieri.clear(); mance.clear(); tBanda = 0;
        Rinasci();
    }
    void Rinasci() override {
        banco = std::min(banco, nBanchi - 1); tx = XTINA; tLancio = 0; tCambio = 0; guarda = 0;
        bicchieri.clear();
        // i bagnanti si allontanano un po'
        for (auto& c : clienti) c.x = std::max(XPORTA + 20, c.x - 400);
    }
    void StatoExtra(json& j) const override { json a = json::array(); for (int b = 0; b < NB; b++) a.push_back(daArrivare[b]); j["daArrivare"] = a; }
    void RipristinaExtra(const json& j) override { if (j.contains("daArrivare")) for (int b = 0; b < NB && b < (int)j["daArrivare"].size(); b++) daArrivare[b] = j["daArrivare"][b]; }

    float Vc(int k) const { return Velocita() * NumDi(Elem("nemici", k), "velocita", 100) / 100.0f; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vg = NumDi(Gen(), "velocitaGranita", 560), vb = NumDi(Gen(), "velocitaBicchiere", 300);
        tLancio = std::max(0.0f, tLancio - dt); tCambio = std::max(0.0f, tCambio - dt);
        tBanda = std::max(0.0f, tBanda - dt);
        // ---- Tina ----
        int nb = banco;
        if (p.suP) nb = banco - 1; else if (p.giuP) nb = banco + 1;
        if (p.clicP) { for (int b = 0; b < nBanchi; b++) if (std::fabs(p.mouse.y - (YBanco(b) - 60)) < 95) nb = b; }
        nb = Clamp(nb, 0, nBanchi - 1);
        if (nb != banco) { banco = nb; tx = XTINA; Suona("gb_passo"); tCambio = 0.1f; }
        float dir = (p.dx ? 1.0f : 0) - (p.sx ? 1.0f : 0);
        if (p.clic && std::fabs(p.mouse.y - (YBanco(banco) - 60)) < 95 && p.mouse.x < XFINE) dir = p.mouse.x < tx - 30 ? -1.0f : p.mouse.x > tx + 30 ? 1.0f : 0.0f;
        tx = Clamp(tx + dir * 620 * dt, XPORTA + 120, XTINA);
        if (dir != 0) tCorsa += dt; else tCorsa = 0;
        bool lancia = p.fuocoP || (p.clicP && p.mouse.x >= XFINE);
        if (lancia && tLancio <= 0) {
            if (tx < XTINA - 10) tx = XTINA;   // le granite si fanno alla macchina
            bicchieri.push_back({ banco, XFINE - 40, true, true }); tLancio = 0.18f; guarda = 1; Suona("gb_lancia");
        }
        if (tLancio <= 0.05f) guarda = 0;
        // mance sul bancone
        for (auto& m : mance) {
            m.t += dt;
            if (m.banco == banco && std::fabs(m.x - tx) < 70) { m.t = 99; Punti(IntDi(Gen(), "puntiMancia", 1500), { m.x, YBanco(m.banco) - 120 }, Hex(0xffd23a), 30); Suona("gb_mancia"); tBanda = 3.0f; Scritta2("SUONA LA BANDA!", { 960, 200 }, Hex(0xffd23a), 40, 1.6f); }
        }
        mance.erase(std::remove_if(mance.begin(), mance.end(), [](const Mancia& m) { return m.t > 12; }), mance.end());
        // ---- arrivi ----
        float ritmo = NumDi(Liv(), "arrivi", 2.5f);
        for (int b = 0; b < nBanchi; b++) {
            tArrivo[b] -= dt;
            if (tArrivo[b] <= 0 && daArrivare[b] > 0) {
                bool libero = true; for (auto& c : clienti) if (c.banco == b && c.x < XPORTA + 120) libero = false;
                if (libero) { int t = caso.I(0, NTIPI - 1); clienti.push_back({ t, b, XPORTA, caso.F(0, 1), 0, 0, true, false }); daArrivare[b]--; }
                tArrivo[b] = ritmo * caso.F(0.7f, 1.4f);
            }
        }
        // ---- bagnanti ----
        float spinta = NumDi(Liv(), "spinta", 300);
        for (auto& c : clienti) {
            if (!c.vivo) continue;
            if (c.contento) { c.x -= 420 * dt; if (c.x < XPORTA - 60) c.vivo = false; continue; }
            if (c.spinto > 0) { float s = std::min(c.spinto, 900 * dt); c.x -= s; c.spinto -= s; if (c.x < XPORTA - 10) { Esce(c); } continue; }
            if (c.beve > 0) {
                c.beve -= dt;
                if (c.beve <= 0) { bicchieri.push_back({ c.banco, c.x + 30, false, true }); }
                continue;
            }
            if (tBanda > 0) continue;   // guardano la banda
            // avanza a passi: cammina, poi si ferma un attimo
            c.passo += dt * Vc(c.tipo) * 0.9f;
            float u = std::fmod(c.passo, 1.0f);
            if (u < 0.55f) c.x += 95 * dt * Vc(c.tipo) * 1.6f;
            if (c.x > XFINE - 60) { Scritta2("UN BAGNANTE ARRABBIATO!", { c.x, YBanco(c.banco) - 200 }, Hex(0xff6a3a), 32, 1.4f); Suona("gb_rabbia"); Perdi(); return; }
        }
        // ---- granite e bicchieri ----
        for (auto& g : bicchieri) {
            if (!g.vivo) continue;
            if (g.pieno) {
                g.x -= vg * dt;
                // il primo bagnante che incontra (il piu' vicino a Tina) la prende
                Cliente* chi = nullptr;
                for (auto& c : clienti) if (c.vivo && !c.contento && c.banco == g.banco && c.beve <= 0 && c.spinto <= 0 && g.x <= c.x + 40 && g.x > c.x - 40) if (!chi || c.x > chi->x) chi = &c;
                if (chi) {
                    g.vivo = false; Suona("gb_presa");
                    chi->spinto = spinta * caso.F(0.8f, 1.2f) * (chi->tipo == BAGNINO ? 0.7f : 1.0f); chi->beve = 1.1f;
                    Punti(IntDi(Elem("nemici", chi->tipo), "punti", 50), { chi->x, YBanco(chi->banco) - 200 }, Hex(0xffe066), 24);
                    if (caso.P(NumDi(Liv(), "mance", 0.15f))) mance.push_back({ chi->banco, chi->x + 60, 0 });
                } else if (g.x < XPORTA - 10) { g.vivo = false; Rotto(g.banco, XPORTA + 20, "GRANITA SPRECATA!"); return; }
            } else {
                g.x += vb * dt;
                if (g.banco == banco && g.x >= tx - 50 && g.x < tx + 30) { g.vivo = false; Punti(IntDi(Gen(), "puntiBicchiere", 100), { tx, YBanco(banco) - 200 }, Hex(0x8affff), 22); Suona("gb_vuoto"); continue; }
                if (g.x > XFINE + 50) { g.vivo = false; Rotto(g.banco, XFINE + 60, "BICCHIERE ROTTO!"); return; }
            }
        }
        bicchieri.erase(std::remove_if(bicchieri.begin(), bicchieri.end(), [](const Bicchiere& b) { return !b.vivo; }), bicchieri.end());
        clienti.erase(std::remove_if(clienti.begin(), clienti.end(), [](const Cliente& c) { return !c.vivo; }), clienti.end());
        // ---- fine del turno ----
        bool resta = !bicchieri.empty();
        for (int b = 0; b < NB; b++) if (daArrivare[b] > 0) resta = true;
        for (auto& c : clienti) if (!c.contento) resta = true;
        if (!resta) { Completa(); return; }
        regista.Osserva(dt, tx / 1920, YBanco(banco) / 1080, false);
    }
    void Esce(Cliente& c) { c.contento = true; c.spinto = 0; c.beve = 0; Suona("gb_esce"); Punti(IntDi(Elem("nemici", c.tipo), "punti", 50) * 2, { XPORTA + 60, YBanco(c.banco) - 220 }, Hex(0x8affa0), 26); regista.Bersaglio(); }
    void Rotto(int b, float x, const char* perche) {
        Suona("gb_rotto");
        part.Esplosione({ x, YBanco(b) }, Hex(0xd8f0ff), 24, 300, 5, 0.6f);
        Scritta2(perche, { x < 960 ? 500.0f : 1400.0f, YBanco(b) - 200 }, Hex(0xff6a3a), 34, 1.4f);
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float vb = NumDi(Gen(), "velocitaBicchiere", 300), vg = NumDi(Gen(), "velocitaGranita", 560);
        // 1) un bicchiere vuoto che sta per cadere
        int vuole = -1; float urg = 1e9f;
        for (auto& g : bicchieri) if (!g.pieno) { float t = (XFINE + 50 - g.x) / vb; if (t < urg) { urg = t; vuole = g.banco; } }
        float tCambi = 0.2f;
        if (vuole >= 0 && urg > 2.4f + std::abs(vuole - banco) * tCambi) vuole = -1;   // c'e' tempo
        // 2) il banco con il bagnante piu' vicino e senza abbastanza granite in viaggio
        if (vuole < 0) {
            float best = -1e9f;
            for (int b = 0; b < nBanchi; b++) {
                int n = 0, g = 0; float xm = -1;
                for (auto& c : clienti) if (c.banco == b && !c.contento && c.spinto <= 0) { n++; xm = std::max(xm, c.x); }
                for (auto& q : bicchieri) if (q.banco == b && q.pieno) g++;
                if (n > g) { float v = xm - std::abs(b - banco) * 40; if (v > best) { best = v; vuole = b; } }
            }
        }
        // 3) una mancia vicina sul banco giusto
        float mx = -1;
        for (auto& m : mance) if (m.banco == banco && m.x > XFINE - 700) mx = m.x;
        if (vuole >= 0 && vuole != banco) { if (vuole < banco) p.suP = p.su = true; else p.giuP = p.giu = true; return p; }
        // vicino a un bicchiere in arrivo: resta in fondo
        bool arriva = false; for (auto& g : bicchieri) if (!g.pieno && g.banco == banco && (XFINE - g.x) / vb < 1.6f) arriva = true;
        if (mx > 0 && !arriva) { if (tx > mx + 20) p.sx = true; return p; }
        if (tx < XTINA - 5) { p.dx = true; return p; }
        // lancia se sul banco ci sono piu' bagnanti che granite in viaggio
        int n = 0, g = 0; for (auto& c : clienti) if (c.banco == banco && !c.contento && c.spinto <= 0) n++;
        for (auto& q : bicchieri) if (q.banco == banco && q.pieno) g++;
        (void)vg;
        if (n > g && tLancio <= 0) p.fuocoP = true;
        return p;
    }

    // ---------------- disegno ----------------
    int LuogoSala() const override { return amb::SPIAGGIA; }
    float VeloSala() const override { return 0.10f; }
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x8ad0f8));
        bool notte = cielo.r + cielo.g + cielo.b < 200;
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, (int)HUD, 1920, 200, cielo, ColorLerp(cielo, WHITE, 0.4f));
            if (notte) Stelle(0, 0, tempo, 120, HUD);
            DrawRectangle(0, 270, 1920, 50, notte ? Hex(0x1a3a6a) : Hex(0x2a8ad8));
            for (int i = 0; i < 20; i++) DrawEllipse((int)Avvolgi(i * 120 + tempo * 20, 1920), 285 + (i % 3) * 10, 30, 3, Hex(0xffffff, 120));
            DrawRectangleGradientV(0, 315, 1920, 765, notte ? Hex(0x8a7a5a) : Hex(0xf0dca0), notte ? Hex(0x6a5a40) : Hex(0xe0c080));
        }
        // tetto del chiosco
        materia::Ombra({ 1600, HUD, 320, 988 }, 0.35f, 40);
        materia::Lastra(materia::ASSI, { 1600, HUD, 320, 988 }, notte ? Hex(0x6a4632) : Hex(0xb07444), { 0, 0 }, 0.8f, 6);
        for (int b = 0; b < NB; b++) {
            float y = YBanco(b);
            bool attivo = b < nBanchi;
            // l'ombrellone all'ingresso
            arcade::Sprite(tOmbrellone, XPORTA - 120, y - 110, 0.6f);
            // i bagnanti di questo bancone (dietro al bancone)
            for (auto& c : clienti) {
                if (c.banco != b) continue;
                int fr = c.contento ? 3 : c.beve > 0 ? 2 : (std::fmod(c.passo, 1.0f) < 0.55f && tBanda <= 0 ? (((int)(c.passo * 6)) % 2) : 0);
                if (!DisegnaGrafica(Elem("nemici", c.tipo), { c.x, y + 10 }, 170, c.contento ? "festa" : "corsa", tempo, c.contento))
                    arcade::Sprite(tCli[c.tipo][fr], c.x, y - 58, 0.78f, 0, WHITE, c.contento);
            }
            // il bancone
            Color legno = attivo ? Hex(0x3ab8c8) : Hex(0x8a8a8a);
            materia::Ombra({ XPORTA - 20, y + 30, XFINE - XPORTA + 70, 66 }, 0.4f, 26);
            materia::Lastra(materia::ASSI, { XPORTA - 20, y + 18, XFINE - XPORTA + 70, 70 }, ColorLerp(legno, Hex(0x8a6a48), 0.35f), { b * 170.0f, b * 60.0f }, 0.45f, 5, 0.35f);
            materia::Ombra({ XPORTA - 24, y + 16, XFINE - XPORTA + 78, 4 }, 0.4f, 10);
            materia::Lastra(materia::ASSI, { XPORTA - 30, y - 8, XFINE - XPORTA + 90, 28 }, attivo ? Hex(0xd8a468) : Hex(0x9a9288), { b * 90.0f, 14 }, 0.55f, 6);
            arcade::Sprite(tMacchina, XFINE + 90, y - 20, 0.55f);
            for (auto& m : mance) if (m.banco == b) arcade::Sprite(tMoneta, m.x, y - 12 + std::sin(tempo * 4) * 2, 0.6f);
            for (auto& g : bicchieri) if (g.banco == b) arcade::Sprite(g.pieno ? tPieno : tVuoto, g.x, y - 34, 0.55f);
            // Tina
            if (b == banco && !InMorte()) {
                int fr = InFesta() ? 0 : guarda ? 3 : tCorsa > 0 ? 1 + ((int)(tCorsa * 8)) % 2 : 0;
                if (!EroeProprio({ tx + 20, y + 10 }, 170, tCorsa > 0 ? "corsa" : "fermo", true)) arcade::Sprite(tTina[fr], tx + 20, y - 24, 0.78f, 0, WHITE, true);
            }
            if (b == banco && InMorte()) arcade::Sprite(tTina[4], tx + 20, y - 24, 0.78f, 0, WHITE, true);
        }
        if (tBanda > 0) for (int i = 0; i < 3; i++) arcade::Sprite(tBanda2[i % 2], 700 + i * 240, 210 + std::sin(tempo * 8 + i) * 10, 0.55f, std::sin(tempo * 6 + i) * 8);
    }
    void HudExtra() override {
        int n = (int)clienti.size(); for (int b = 0; b < NB; b++) n += daArrivare[b];
        Scritta("BAGNANTI", 430, 24, 22, Hex(0xa8f0a0), -1);
        Scritta(std::to_string(n), 430, 60, 34, WHITE, -1);
        Scritta("BANCONE", 1260, 24, 22, Hex(0xffe066), -1);
        Scritta(std::to_string(banco + 1) + " / " + std::to_string(nBanchi), 1260, 60, 30, WHITE, -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tPieno, x, y, 0.3f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaGranite() { return std::unique_ptr<GiocoArcade>(new Granite()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaGranite() { return sala::CreaGranite(); }
}  // namespace arcade
