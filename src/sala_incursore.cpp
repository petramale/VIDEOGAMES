// L'INCURSORE SILENZIOSO - scorrimento orizzontale col coltello e le armi raccolte per strada (genere del
// "berretto del commando", 1985). Gioco originale di Mario Petramale - Elvantis.
//
// L'incursore Sparviero entra di notte nella Base del Faro per liberare i prigionieri. Ha solo il coltello:
// i soldati gli corrono incontro, i Saltatori arrivano con un calcio volante, i Tiratori sparano da lontano,
// i cani corrono bassi e i Mortai tirano dal fondo. Gli Ufficiali, abbattuti, lasciano un'arma con pochi colpi:
// il Lanciafiamme, il Razzo o le Granate (si usano con Z). Su passerelle e container si sale con le scale.
// In fondo alla base arriva il camion dell'ultima squadra: battuta quella, i prigionieri sono liberi.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { SOLDATO, SALTATORE, TIRATORE, CANE, UFFICIALE, MORTAIO, CAMION, ARMA, NTIPI };
const char* NOMI_N[NTIPI] = { "Soldato", "Saltatore", "Tiratore", "Cane da guardia", "Ufficiale", "Mortaio", "Camion della squadra", "Arma raccolta" };
const char* COL_N[NTIPI] = { "#7a7a4a", "#5a7a8a", "#8a5a4a", "#6a4a2a", "#9a3a3a", "#5a5a5a", "#5a6a4a", "#ffd23a" };
const int PUNTI_N[NTIPI] = { 100, 200, 200, 150, 500, 800, 5000, 0 };
constexpr float SUOLO = 990, ALTO = 990 - 300;
enum { NESSUNA, FIAMME, RAZZO, GRANATE };

struct Nem { int tipo; float x, y, vx = 0, vy = 0, t = 0, tiro = 2; int dir = -1, stato = 0, vita = 1, arma = 0; bool aTerra = true, via = false; };
struct Passa { float x0, x1; };   // passerella in alto (y = ALTO), con una scala al capo sinistro
struct Colpo { float x, y, vx, vy; int tipo; bool nemico; float vita = 2; bool via = false; };   // tipo 0 proiettile, 1 fiamma, 2 razzo, 3 granata, 4 granata di mortaio

class Incursore : public Sala {
public:
    const char* Nome() const override { return "incursore"; }
    std::string Titolo() const override { return "L'Incursore Silenzioso"; }
    std::string NomeEroe() const override { return "Sparviero"; }
    const char* Missione() const override { return "Attraversa la Base del Faro col coltello e libera i prigionieri!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Sinistra / Destra: corri.  Su / C / Y: salta (vicino a una scala: sali)  Giu': scendi dalla scala",
                 "Spazio / A / clic: coltello (davanti a te)",
                 "Z / X / B / clic destro: l'arma raccolta (Lanciafiamme, Razzo o Granate: pochi colpi!)",
                 "Gli Ufficiali lasciano le armi. In fondo alla base batti la squadra del camion" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#3a4a3a" }, { "berretto", "#2a8a5a" }, { "pantaloni", "#2a2a3a" }, { "velocitaEroe", 360 }, { "salto", 900 }, { "colpiArma", 3 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore della maglia"), Cn("berretto", "Colore del basco"), Cn("pantaloni", "Colore dei pantaloni"),
                             N("velocitaEroe", "Velocita' di corsa", 150, 700, 10), N("salto", "Forza del salto", 500, 1500, 10), N("colpiArma", "Colpi di ogni arma raccolta", 1, 20, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Il Porto del Faro", "I Magazzini", "Il Ponte di Ferro", "La Pista degli Aerei",
                                "La Ferrovia", "Il Deposito di Carburante", "La Torre Radio", "Il Faro" };
        const char* cieli[8] = { "#1a2a4a", "#2a1a3a", "#1a3a4a", "#3a2a1a", "#1a1a3a", "#3a1a1a", "#0a1a2a", "#1a1a2a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "lunghezza", 9000 + 900 * k }, { "soldati", std::max(0.5, 1.4 - 0.1 * k) }, { "saltatori", std::min(0.45, 0.1 + 0.05 * k) },
                          { "tiratori", std::min(0.4, 0.08 + 0.04 * k) }, { "cani", k >= 1 ? 0.12 : 0.0 }, { "ufficiali", 4 + k / 2 }, { "mortai", k / 2 },
                          { "passerelle", 3 + k / 2 }, { "squadra", 8 + 2 * k }, { "cielo", cieli[k] }, { "velocita", 1.0 + 0.04 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lunghezza", "Lunghezza della base (pixel)", 3000, 60000, 100), N("soldati", "Secondi fra un nemico e l'altro", 0.2, 6, 0.1, "%.1f"),
                             N("saltatori", "Parte di saltatori (0..1)", 0, 1, 0.05, "%.2f"), N("tiratori", "Parte di tiratori (0..1)", 0, 1, 0.05, "%.2f"),
                             N("cani", "Parte di cani (0..1)", 0, 1, 0.05, "%.2f"), N("ufficiali", "Ufficiali con un'arma", 0, 30, 1), N("mortai", "Mortai", 0, 20, 1),
                             N("passerelle", "Passerelle con la scala", 0, 30, 1), N("squadra", "Soldati della squadra del camion", 0, 60, 1), Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Soldati, saltatori, tiratori, cani, ufficiali (lasciano le armi), mortai, il camion e il colore delle armi.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 50000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "in_coltello", "Coltello" }, { "in_colpito", "Nemico colpito" }, { "in_fiamme", "Lanciafiamme" }, { "in_razzo", "Razzo" },
                 { "in_scoppio", "Esplosione" }, { "in_arma", "Arma raccolta" }, { "in_tiro", "Tiro nemico" }, { "in_salto", "Salto" } };
    }
    void CreaSuoni() override {
        CreaSuono("in_coltello", 0.12f, [](float t) { return 0.1f * Rumore() * Inviluppo(t, 0, 0.12f, 2.5f) + 0.06f * Onda(2, (2600 - 8000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("in_colpito", 0.25f, [](float t) { return 0.14f * Onda(2, (520 - 800 * t) * t) * Inviluppo(t, 0, 0.25f, 1.5f) + 0.06f * Rumore() * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("in_fiamme", 0.5f, [](float t) { return 0.22f * Rumore() * Inviluppo(t, 0, 0.5f, 1.2f) + 0.05f * Onda(0, 90 * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("in_razzo", 0.6f, [](float t) { return 0.16f * Rumore() * Inviluppo(t, 0, 0.6f, 1.4f) + 0.08f * Onda(1, (300 + 500 * t) * t) * Inviluppo(t, 0, 0.6f, 1.4f); });
        CreaSuono("in_scoppio", 0.8f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 0.8f, 1.8f) + 0.15f * Onda(0, (80 - 40 * t) * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("in_arma", 0.4f, [](float t) { static const float m[] = { 523, 784, 1047 }; int n = std::min(2, (int)(t * 8)); return 0.15f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.3f); });
        CreaSuono("in_tiro", 0.12f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.12f, 3) + 0.05f * Onda(1, 600 * t) * Inviluppo(t, 0, 0.06f, 2); });
        CreaSuono("in_salto", 0.2f, [](float t) { return 0.08f * Onda(0, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.2f, 1.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Incursore - Notte al porto", 132, 8, "A4:1 C5:1 E5:1 A5:1 G5:1 E5:1 F5:1 E5:1 D5:2 A4:2 C5:1 D5:1 E5:1 G5:1 F5:1 D5:1 E5:1 C5:1 A4:4",
                    "A2:2 F2:2 D3:2 E2:2 A2:2 F2:2 G2:2 E2:2", "A0:1 A1:1 F0:1 F1:1 D1:1 D2:1 E0:1 E1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Incursore - Silenzio", 120, 8, "E5:2 B4:1 E5:1 G5:2 F#5:1 E5:1 D5:2 A4:2 B4:1 D5:1 F#5:1 A5:1 G5:1 F#5:1 D5:1 B4:1 E5:4",
                    "E3:2 C3:2 D3:2 B2:2 E3:2 C3:2 D3:2 B2:2", "E1:1 E2:1 C1:1 C2:1 D1:1 D2:1 B0:1 B1:1", "K..hS..hK.KhS..h"),
            Componi("Incursore - Di corsa", 166, 8, "D5:1 F5:1 A5:1 F5:1 G5:1 E5:1 C5:1 E5:1 F5:1 D5:1 Bb4:1 D5:1 E5:2 A4:2 D5:1 E5:1 F5:1 G5:1 A5:1 C6:1 Bb5:1 G5:1 A5:4",
                    "D3:2 C3:2 Bb2:2 A2:2 D3:2 C3:2 G2:2 A2:2", "D1:1 D2:1 C1:1 C2:1 Bb0:1 Bb1:1 A0:1 A1:1", "KhKhShKhKhKhShKh", 3, 1),
            Componi("Incursore - Il faro", 174, 8, "C5:1 G5:1 Eb5:1 G5:1 C6:1 G5:1 Ab5:1 G5:1 F5:1 Eb5:1 D5:1 G4:1 C5:2 Eb5:2 F5:1 G5:1 Ab5:1 Bb5:1 G5:1 F5:1 D5:1 B4:1 C5:4",
                    "C3:1 Eb3:1 Ab2:1 C3:1 F2:1 Ab2:1 G2:1 B2:1", "C1:1 C2:1 Ab0:1 Ab1:1 F0:1 F1:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Nem> nem;
    std::vector<Passa> passe;
    std::vector<Colpo> colpi;
    std::vector<float> ufficiali, mortai;   // x dove compaiono
    float camX = 0, hx = 300, hy = SUOLO, hvy = 0, tColt = 0, tAttacco = 0, tSold = 2, lung = 9000, passo = 0;
    int dir = 1, arma = NESSUNA, munizioni = 0, squadra = 0, prossimoUff = 0, prossimoMort = 0;
    bool aTerra = true, inScala = false, camion = false, liberi = false, corre = false;
    Texture2D tCorsa[8]{}, tFermo{}, tSalto{}, tColpo[2]{}, tNem[5][4]{}, tCane[2]{}, tMortaio{}, tCamion{}, tArmi[4]{};
    std::string firma;

    Persona Sparviero(bool coltello) const {
        Persona p;
        p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0x3a4a3a))); p.pantaloni = Esa(ColoreDi(Gen(), "pantaloni", Hex(0x2a2a3a)));
        p.cappello = "basco"; p.coloreCappello = Esa(ColoreDi(Gen(), "berretto", Hex(0x2a8a5a)));
        p.capelli = "#2a1a10"; p.stileCapelli = 0; p.scarpe = "#1a1a1a"; p.cintura = "#5a4a2a"; p.guanti = "#3a3a3a"; p.fuliggine = true;
        if (coltello) p.oggetto = "coltello";
        return p;
    }
    Persona Nemico(int k) const {
        Persona p;
        std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a7a4a)));
        p.maglia = col; p.pantaloni = sh(col, -0.3f); p.scarpe = "#2a2a2a"; p.capelli = "#3a2a1a";
        p.cappello = k == UFFICIALE ? "berretto" : k == SALTATORE ? "fascia" : "elmetto"; p.coloreCappello = k == UFFICIALE ? "#3a3a3a" : sh(col, -0.2f);
        if (k == UFFICIALE) { p.baffi = true; p.cintura = "#ffd23a"; }
        if (k == TIRATORE) p.oggetto = "fucile";
        if (k == SALTATORE) p.gambeNude = false;
        return p;
    }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string f = Esa(ColoreDi(Gen(), "maglia", Hex(0x3a4a3a))) + Esa(ColoreDi(Gen(), "berretto", Hex(0x2a8a5a))) + Esa(ColoreDi(Gen(), "pantaloni", Hex(0x2a2a3a)));
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a7a4a)));
        if (f == firma && tFermo.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a7a4a))); };
        Persona s = Sparviero(false), sc = Sparviero(true);
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, s, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, s, 0, 0); });
        Libera(tSalto); tSalto = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, s, 2, 0.5f); });
        for (int i = 0; i < 2; i++) { Libera(tColpo[i]); tColpo[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, sc, 6, 0.3f + i * 0.5f); }); }
        for (int k = 0; k < 5; k++) {
            Persona p = Nemico(k);
            for (int i = 0; i < 4; i++) { Libera(tNem[k][i]); tNem[k][i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, k == SALTATORE && i == 3 ? 2 : k == TIRATORE && i == 3 ? 6 : 1, i / 4.0f); }); }
        }
        for (int fr = 0; fr < 2; fr++) {
            Libera(tCane[fr]); tCane[fr] = Dipinto(192, 128, [&](K& c) {   // cane da guardia di profilo, verso destra
                std::string b = C(CANE);
                float g = fr ? 14.0f : -14.0f;
                Arto(c, 60, 80, 50 + g, 118, 9, sh(b, -0.2f)); Arto(c, 128, 80, 138 - g, 118, 9, sh(b, -0.2f));
                Ovale(c, 94, 74, 50, 24, b);
                Curva(c, 46, 66, 24, 50, 18, 34 + g * 0.5f, 8, b);
                Ovale(c, 150, 54, 24, 20, b); Ovale(c, 172, 62, 16, 10, sh(b, 0.1f)); Tondo(c, 186, 60, 5, "#1a1a1a", false);
                Poli(c, { 136, 40, 140, 18, 152, 38 }, sh(b, -0.3f));
                Tondo(c, 156, 48, 4, "#ffffff", false); Tondo(c, 157, 48, 2, "#1a1a1a", false);
                Rett(c, 128, 66, 22, 8, 3, "#d8342a", false);
            });
        }
        Libera(tMortaio); tMortaio = Dipinto(192, 160, [&](K& c) {
            Rett(c, 30, 120, 132, 30, 8, "#6a6a5a");
            for (int i = 0; i < 4; i++) Ovale(c, 44 + i * 34.0f, 116, 18, 10, "#c8b07a");
            c.save(); c.translate(96, 110); c.rotate(-0.6f); Rett(c, -12, -80, 24, 84, 8, C(MORTAIO)); c.restore();
            Tondo(c, 96, 110, 14, sh(C(MORTAIO), -0.3f));
        });
        Libera(tCamion); tCamion = Dipinto(512, 288, [&](K& c) {   // camion telonato verso sinistra
            std::string b = C(CAMION);
            Rett(c, 150, 40, 340, 190, 20, sh(b, 0.1f));
            for (int i = 0; i < 5; i++) Linea(c, 170 + i * 66.0f, 46, 170 + i * 66.0f, 226, 4, sh(b, -0.2f));
            Rett(c, 20, 110, 140, 120, 18, b);
            Rett(c, 36, 124, 70, 50, 8, "#bfe8ff");
            Rett(c, 10, 200, 490, 34, 10, sh(b, -0.35f));
            for (float x : { 80.0f, 300.0f, 420.0f }) { Tondo(c, x, 240, 36, "#1a1a1a"); Tondo(c, x, 240, 14, "#8a8a8a"); }
            Tondo(c, 24, 196, 10, "#ffe04a", false);
            Lucido(c, 200, 60, 80, 12, 0);
        });
        for (int k = 1; k < 4; k++) {
            Libera(tArmi[k]); tArmi[k] = Dipinto(160, 96, [&](K& c) {
                Rett(c, 6, 50, 148, 40, 8, "#5a5a3a");
                if (k == FIAMME) { Rett(c, 20, 30, 110, 18, 6, "#5a5a6a"); Tondo(c, 40, 30, 18, "#d8342a"); Poli(c, { 130, 30, 156, 22, 156, 46, 130, 42 }, "#ff8a3a"); }
                else if (k == RAZZO) { Rett(c, 10, 28, 140, 22, 10, "#4a5a3a"); Poli(c, { 150, 30, 160, 39, 150, 48 }, "#d8342a"); }
                else { for (int i = 0; i < 3; i++) { Ovale(c, 40 + i * 40.0f, 36, 16, 20, "#3a5a2a"); Rett(c, 34 + i * 40.0f, 12, 12, 10, 3, "#8a8a8a"); } }
            });
        }
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 40);
        lung = NumDi(Liv(), "lunghezza", 9000);
        nem.clear(); colpi.clear(); passe.clear(); ufficiali.clear(); mortai.clear();
        int np = IntDi(Liv(), "passerelle", 3);
        for (int i = 0; i < np; i++) { float x0 = 1400 + (lung - 3200) * (i + r.F(0.1f, 0.5f)) / std::max(1, np); passe.push_back({ x0, x0 + r.F(600, 1100) }); }
        int nu = IntDi(Liv(), "ufficiali", 4), nm = IntDi(Liv(), "mortai", 0);
        for (int i = 0; i < nu; i++) ufficiali.push_back(1100 + (lung - 2400) * (i + r.F(0.2f, 0.8f)) / std::max(1, nu));
        for (int i = 0; i < nm; i++) mortai.push_back(2000 + (lung - 3400) * (i + r.F(0.2f, 0.8f)) / std::max(1, nm));
        camX = 0; hx = 300; arma = NESSUNA; munizioni = 0; camion = false; liberi = false; squadra = 0; prossimoUff = 0; prossimoMort = 0;
        Rinasci();
    }
    void Rinasci() override {
        hy = SUOLO; hvy = 0; aTerra = true; inScala = false; dir = 1; tAttacco = 0;
        hx = std::max(hx, camX + 300);
        colpi.clear();
        for (auto& n : nem) if (n.tipo != MORTAIO && n.tipo != CAMION && std::fabs(n.x - hx) < 900) n.via = true;
        if (camion && !liberi) { camion = false; squadra = 0; for (auto& n : nem) if (n.tipo == CAMION) n.via = true; }
        tSold = 2;
    }
    void StatoExtra(json& j) const override { j["arma"] = arma; j["munizioni"] = munizioni; j["x"] = hx; j["cam"] = camX; }
    void RipristinaExtra(const json& j) override {
        arma = j.value("arma", 0); munizioni = j.value("munizioni", 0);
        float x = j.value("x", hx); camX = j.value("cam", camX); hx = x;
        prossimoUff = 0; while (prossimoUff < (int)ufficiali.size() && ufficiali[prossimoUff] < camX + 1900) prossimoUff++;
        prossimoMort = 0; while (prossimoMort < (int)mortai.size() && mortai[prossimoMort] < camX + 1900) prossimoMort++;
    }

    const Passa* SuPassa(float x) const { for (auto& p : passe) if (x > p.x0 && x < p.x1) return &p; return nullptr; }
    const Passa* Scala(float x) const { for (auto& p : passe) if (std::fabs(x - (p.x0 + 40)) < 40) return &p; return nullptr; }
    float Pavimento(float x, float y) const { const Passa* p = SuPassa(x); if (p && y <= ALTO + 4) return ALTO; return SUOLO; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita() * (0.85f + 0.3f * regista.sfida);
        float ve = NumDi(Gen(), "velocitaEroe", 360);
        // ---- muoversi ----
        const Passa* sc = Scala(hx);
        if (inScala) {
            hy += (p.y < -0.3f ? -1 : p.y > 0.3f ? 1 : 0) * 300 * dt;
            if (hy <= ALTO) { hy = ALTO; inScala = false; aTerra = true; }
            if (hy >= SUOLO) { hy = SUOLO; inScala = false; aTerra = true; }
            if (!sc) inScala = false;
        } else {
            corre = std::fabs(p.x) > 0.3f && tAttacco <= 0.1f;
            if (corre) { dir = p.x > 0 ? 1 : -1; hx += dir * ve * dt; passo += dt * 12; }
            hx = Clamp(hx, camX + 40, lung + 400);
            if (sc && aTerra && ((p.y < -0.3f && hy > ALTO + 10) || (p.y > 0.3f && hy < SUOLO - 10))) { inScala = true; hx = sc->x0 + 40; }
            else if ((p.saltoP || p.suP) && aTerra && !sc) { hvy = -NumDi(Gen(), "salto", 900); aTerra = false; Suona("in_salto"); }
            if (p.y > 0.3f && aTerra && hy < SUOLO - 10 && !sc) { aTerra = false; hy += 6; }   // scende dalla passerella
            if (!aTerra) {
                hvy += 2400 * dt; float prima = hy; hy += hvy * dt;
                float pav = (prima <= ALTO + 2 && SuPassa(hx)) ? ALTO : SUOLO;
                if (hvy > 0 && prima <= ALTO + 2 && hy >= ALTO && SuPassa(hx) && p.y <= 0.3f) pav = ALTO;
                if (hvy > 0 && hy >= pav && (pav == SUOLO || prima <= ALTO + 2)) { hy = pav; hvy = 0; aTerra = true; }
                if (hy >= SUOLO) { hy = SUOLO; hvy = 0; aTerra = true; }
            } else if (hy < SUOLO - 10 && !SuPassa(hx)) { aTerra = false; hvy = 0; }
        }
        float cam0 = camX;
        camX = std::max(camX, std::min(hx - 700, lung - 1500));
        for (auto& q : part.v) q.p.x -= camX - cam0;
        // ---- attacchi ----
        tColt -= dt; tAttacco -= dt;
        if ((p.fuocoP || (p.fuoco && tColt <= -0.1f)) && tColt <= 0) {
            tColt = 0.18f; tAttacco = 0.16f; Suona("in_coltello");
            for (auto& n : nem) {
                if (n.via || n.tipo == MORTAIO || n.tipo == ARMA || n.tipo == CAMION) continue;
                float dx = (n.x - hx) * dir;
                if (dx > -20 && dx < 115 && std::fabs(n.y - hy) < 150) Colpisci(n);
            }
        }
        if ((p.bombaP || p.clicDxP) && arma != NESSUNA && munizioni > 0) {
            munizioni--;
            if (arma == FIAMME) { for (int i = 0; i < 9; i++) colpi.push_back({ hx + dir * 60.0f, hy - 100 + caso.F(-20, 20), dir * caso.F(500, 800), caso.F(-80, 80), 1, false, 0.55f }); Suona("in_fiamme"); }
            else if (arma == RAZZO) { colpi.push_back({ hx + dir * 70.0f, hy - 110, dir * 900.0f, 0, 2, false, 3 }); Suona("in_razzo"); }
            else { colpi.push_back({ hx + dir * 30.0f, hy - 140, dir * 520.0f, -620, 3, false, 3 }); Suona("in_salto"); }
            if (munizioni <= 0) arma = NESSUNA;
        }
        // ---- arrivano i nemici ----
        tSold -= dt;
        if (tSold <= 0 && !camion) {
            tSold = NumDi(Liv(), "soldati", 1.4f) * caso.F(0.6f, 1.4f);
            Nem n; float u = caso.F();
            float ps = NumDi(Liv(), "saltatori", 0.1f), pt = NumDi(Liv(), "tiratori", 0.08f), pc = NumDi(Liv(), "cani", 0);
            n.tipo = u < ps ? SALTATORE : u < ps + pt ? TIRATORE : u < ps + pt + pc ? CANE : SOLDATO;
            bool davanti = caso.P(0.75f);
            n.x = davanti ? camX + 1980 : camX - 60; n.dir = davanti ? -1 : 1;
            n.y = SUOLO;
            if (SuPassa(n.x) && caso.P(0.5f)) n.y = ALTO;
            n.tiro = caso.F(1, 2.5f);
            nem.push_back(n);
        }
        if (prossimoUff < (int)ufficiali.size() && ufficiali[prossimoUff] < camX + 1900) {
            Nem n; n.tipo = UFFICIALE; n.x = camX + 1980; n.dir = -1; n.y = SUOLO; n.arma = 1 + prossimoUff % 3; nem.push_back(n); prossimoUff++;
        }
        if (prossimoMort < (int)mortai.size() && mortai[prossimoMort] < camX + 1900) {
            Nem n; n.tipo = MORTAIO; n.x = mortai[prossimoMort] + 300; n.y = SUOLO - 10; n.tiro = 2; n.vita = 1; nem.push_back(n); prossimoMort++;
        }
        if (!camion && camX >= lung - 1520) {
            camion = true; squadra = IntDi(Liv(), "squadra", 8);
            Nem n; n.tipo = CAMION; n.x = camX + 2300; n.y = SUOLO; n.vx = -300; n.tiro = 1.5f; nem.push_back(n);
            Scritta2("ARRIVA IL CAMION!", { 960, 400 }, Hex(0xff8a5a), 50, 1.4f);
        }
        // ---- nemici ----
        std::vector<Nem> nuovi;
        for (auto& n : nem) {
            if (n.via) continue;
            n.t += dt;
            float v = vel * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f;
            float dx = hx - n.x;
            switch (n.tipo) {
            case SOLDATO: case UFFICIALE: case CANE: case SALTATORE: case TIRATORE: {
                float corsa = n.tipo == CANE ? 460.0f : n.tipo == UFFICIALE ? 200.0f : 240.0f;
                if (n.tipo == TIRATORE && std::fabs(dx) < 900 && n.stato == 0) { n.dir = dx > 0 ? 1 : -1; n.tiro -= dt; if (n.tiro <= 0 && std::fabs(n.y - hy) < 60) { n.tiro = caso.F(1.6f, 2.6f); n.stato = 1; colpi.push_back({ n.x + n.dir * 60.0f, n.y - 120, n.dir * 520.0f * v, 0, 0, true, 3 }); Suona("in_tiro"); } if (n.t > 7) n.stato = 2; break; }
                if (n.tipo == TIRATORE && n.stato == 1) { n.tiro -= dt; if (n.tiro <= 1.0f) n.stato = 0; break; }
                if (n.tipo != CANE && n.t > 1.2f && std::fabs(dx) > 200 && (dx > 0) != (n.dir > 0) && n.stato == 0) { n.dir = -n.dir; n.stato = 3; }
                if (n.tipo == SALTATORE && n.aTerra && std::fabs(dx) < 320 && (dx > 0) == (n.dir > 0) && n.stato != 4) { n.vy = -700; n.aTerra = false; n.stato = 4; }
                n.x += n.dir * corsa * v * dt;
                // dall'alto si salta giu' quando la passerella finisce o il giocatore e' sotto
                if (n.y < SUOLO - 10 && n.aTerra && (!SuPassa(n.x) || (std::fabs(dx) < 200 && hy > SUOLO - 10))) { n.aTerra = false; n.vy = -200; }
                if (!n.aTerra) { n.vy += 2400 * dt; n.y += n.vy * dt; float pav = n.vy > 0 && n.y - n.vy * dt <= ALTO + 2 && SuPassa(n.x) ? ALTO : SUOLO; if (n.y >= pav) { n.y = pav; n.vy = 0; n.aTerra = true; if (n.stato == 4) n.stato = 5; } }
                if (n.x < camX - 300 || n.x > camX + 2300) n.via = true;
                float alt = n.tipo == CANE ? 50.0f : 150.0f;
                if (std::fabs(dx) < (n.tipo == CANE ? 54.0f : 40.0f) && hy > n.y - alt - 20 && hy - 150 < n.y) { Schianto(); return; }
                break;
            }
            case MORTAIO:
                n.tiro -= dt;
                if (n.tiro <= 0 && n.x > camX + 200 && n.x < camX + 1900) { n.tiro = caso.F(2.4f, 3.6f); float t = 1.4f; colpi.push_back({ n.x - 20, n.y - 120, (hx - n.x) / t, -0.5f * 1400 * t, 4, true, 4 }); Suona("in_tiro"); }
                if (n.x < camX - 300) n.via = true;
                break;
            case CAMION:
                if (n.x > camX + 1500) n.x += n.vx * dt;
                else {
                    n.tiro -= dt;
                    if (n.tiro <= 0 && squadra > 0) {
                        n.tiro = 0.9f; squadra--;
                        Nem s; s.tipo = caso.P(0.3f) ? SALTATORE : SOLDATO; s.x = n.x - 60; s.y = SUOLO; s.dir = -1; s.stato = 0; s.t = 0; nuovi.push_back(s);
                    }
                }
                break;
            case ARMA:
                n.vy += 1600 * dt; n.y = std::min(SUOLO, n.y + n.vy * dt);
                if (std::fabs(dx) < 70 && std::fabs(n.y - hy) < 80) {
                    n.via = true; arma = n.arma; munizioni = IntDi(Gen(), "colpiArma", 3); Suona("in_arma");
                    const char* nomi[4] = { "", "LANCIAFIAMME!", "RAZZO!", "GRANATE!" };
                    Scritta2(nomi[arma], { hx - camX, hy - 240 }, ColoreDi(Elem("nemici", ARMA), "colore", Hex(0xffd23a)), 40, 1.0f);
                }
                if (n.x < camX - 200) n.via = true;
                break;
            }
        }
        nem.insert(nem.end(), nuovi.begin(), nuovi.end());
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.vita -= dt;
            c.x += c.vx * dt; c.y += c.vy * dt;
            if (c.tipo == 3 || c.tipo == 4) c.vy += 1400 * dt;
            if (c.vita <= 0 || c.x < camX - 100 || c.x > camX + 2020) { c.via = true; continue; }
            if (c.tipo >= 3 && c.y >= SUOLO - 10) { c.via = true; Esplodi(c.x, SUOLO - 30, 130, c.nemico); if (InMorte()) return; continue; }
            if (c.nemico) {
                if (std::fabs(c.x - hx) < 30 && c.y > hy - 170 && c.y < hy) { c.via = true; Schianto(); return; }
                continue;
            }
            for (auto& n : nem) {
                if (n.via || n.tipo == ARMA) continue;
                float hgt = n.tipo == CAMION ? 260.0f : n.tipo == MORTAIO ? 120.0f : n.tipo == CANE ? 60.0f : 160.0f, w = n.tipo == CAMION ? 240.0f : 50.0f;
                if (std::fabs(c.x - n.x) < w && c.y > n.y - hgt && c.y < n.y + 10) {
                    if (c.tipo == 2) { c.via = true; Esplodi(c.x, c.y, 140, false); break; }
                    if (c.tipo == 1) { if (n.tipo != CAMION) Colpisci(n); continue; }
                    c.via = true; if (n.tipo != CAMION) Colpisci(n); break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Nem& n) { return n.via; }), nem.end());
        // ---- la squadra battuta: liberi ----
        if (camion && !liberi && squadra == 0) {
            bool resta = false; for (auto& n : nem) if (n.tipo != ARMA && n.tipo != CAMION && n.tipo != MORTAIO) resta = true;
            if (!resta) {
                liberi = true;
                for (auto& n : nem) if (n.tipo == CAMION) { n.via = true; part.Esplosione({ n.x - camX, n.y - 120 }, Hex(0xffb04a), 60, 600, 9, 1.0f); }
                Punti(IntDi(Elem("nemici", CAMION), "punti", PUNTI_N[CAMION]), { 960, 420 }, Hex(0xffe066), 56);
                Scritta2("PRIGIONIERI LIBERI!", { 960, 340 }, Hex(0xa8f0ff), 52, 1.6f);
                Scuoti(0.8f); Completa(); return;
            }
        }
        regista.Osserva(dt, (hx - camX) / 1920, hy / 1080, p.fuoco);
    }
    void Esplodi(float x, float y, float r, bool nemico) {
        part.Esplosione({ x - camX, y }, Hex(0xffb04a), 30, 380, 8, 0.7f);
        part.Esplosione({ x - camX, y }, Hex(0x5a5a5a), 12, 200, 10, 1.0f);
        Suona("in_scoppio"); Scuoti(0.3f);
        if (nemico) { if (std::fabs(x - hx) < r * 0.7f && hy > y - 160) Schianto(); return; }
        for (auto& n : nem) if (!n.via && n.tipo != ARMA && n.tipo != CAMION && std::fabs(n.x - x) < r && std::fabs(n.y - 60 - y) < r + 60) Colpisci(n);
    }
    void Colpisci(Nem& n) {
        if (n.via) return;
        n.via = true;
        Color col = ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0x7a7a4a));
        part.Esplosione({ n.x - camX, n.y - 80 }, col, n.tipo == MORTAIO ? 30 : 12, 280, 6, 0.6f);
        Suona(n.tipo == MORTAIO ? "in_scoppio" : "in_colpito");
        Punti(IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]), { n.x - camX, n.y - 200 }, Hex(0xffe066), 26);
        regista.Bersaglio();
        if (n.tipo == UFFICIALE) { Nem a; a.tipo = ARMA; a.x = n.x; a.y = n.y - 100; a.arma = n.arma; nem.push_back(a); }
    }
    void Schianto() {
        part.Esplosione({ hx - camX, hy - 90 }, Hex(0xd8342a), 16, 260, 6, 0.8f);
        Suona("in_colpito");
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        p.x = 1;
        if (inScala) { p.y = -1; return p; }
        const Nem* vic = nullptr; float bd = 1e9f; int quanti = 0;
        for (auto& n : nem) {
            if (n.via || n.tipo == ARMA || n.tipo == MORTAIO || n.tipo == CAMION) continue;
            float d = std::fabs(n.x - hx);
            if (std::fabs(n.y - hy) > 150) continue;
            if (d < 420) quanti++;
            if (d < bd) { bd = d; vic = &n; }
        }
        if (vic) {
            int verso = vic->x > hx ? 1 : -1;
            float dx = std::fabs(vic->x - hx);
            float portata = vic->tipo == CANE ? 150.0f : 125.0f;
            if (dx < 340) p.x = 0;
            if (verso != dir && dx < 360) p.x = (float)verso;
            if (dx < portata && verso == dir) p.fuoco = p.fuocoP = true;
        }
        if (arma != NESSUNA && quanti >= 2) p.bomba = p.bombaP = ((int)(tGioco * 4)) % 2 == 0;
        for (auto& n : nem) if (!n.via && n.tipo == ARMA && n.x > hx - 300 && n.x < hx + 600) p.x = n.x > hx ? 1.0f : -1.0f;
        // salta i colpi
        for (auto& c : colpi) if (c.nemico && c.tipo == 0 && std::fabs(c.x - hx) < 220 && (c.x - hx) * c.vx < 0 && aTerra && std::fabs(c.y - (hy - 120)) < 60) p.saltoP = p.salto = true;
        for (auto& c : colpi) if (c.nemico && c.tipo == 4 && c.vy > 0 && std::fabs(c.x + c.vx * 0.3f - hx) < 140) p.x = c.x > hx ? -1.0f : 1.0f;
        if (hy < SUOLO - 10 && aTerra) p.y = 1;
        return p;
    }

    // ---------------- disegno ----------------
    int LuogoSala() const override { return amb::PORTO; }
    float OcchioSala() const override { return std::min(1.0f, camX / 7000.0f) * 1.6f - 0.8f; }
    float VeloSala() const override { return 0.16f; }
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x1a2a4a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, HUD, 1920, (int)SUOLO - HUD, cielo, Mescola(cielo, Hex(0xff9a5a), 0.25f));
            Stelle(camX * 0.05f, 0, tempo, 90, HUD, ConAlfa(WHITE, 0.6f));
            DrawCircleV({ 1500 - std::fmod(camX * 0.02f, 300), 230 }, 70, Hex(0xfff0c8, 220));
            // il faro lontano, col fascio che gira
            float fx = 1700 - std::fmod(camX * 0.05f, 2400) + (camX * 0.05f > 2400 ? 0 : 0);
            DrawRectangle((int)fx - 20, 320, 40, 340, Hex(0xd8d0c0, 140));
            float a = tempo * 0.8f;
            DrawTriangle({ fx, 330 }, { fx + std::cos(a) * 900, 330 + std::sin(a) * 140 - 60 }, { fx + std::cos(a) * 900, 330 + std::sin(a) * 140 + 60 }, Hex(0xfff0a0, 40));
            DrawTriangle({ fx, 330 }, { fx + std::cos(a) * 900, 330 + std::sin(a) * 140 + 60 }, { fx + std::cos(a) * 900, 330 + std::sin(a) * 140 - 60 }, Hex(0xfff0a0, 40));
            // capannoni e gru sullo sfondo
            for (int i = -1; i < 10; i++) {
                float wx = std::floor(camX * 0.5f / 400) * 400 + i * 400, x = wx - camX * 0.5f;
                unsigned h = (unsigned)((int)(wx / 400) * 7 + 3);
                float alt = 180 + 160 * Hash01(h);
                DrawRectangle((int)x, (int)(SUOLO - 60 - alt), 360, (int)alt, Mescola(cielo, BLACK, 0.45f));
                for (int k = 0; k < 4; k++) if (Hash01(h + k) > 0.5f) DrawRectangle((int)x + 30 + k * 80, (int)(SUOLO - 30 - alt), 30, 20, Hex(0xffe08a, 120));
                if (Hash01(h * 3) > 0.7f) { DrawRectangle((int)x + 300, (int)(SUOLO - 460), 16, 400, Mescola(cielo, BLACK, 0.6f)); DrawLineEx({ x + 308, SUOLO - 460 }, { x + 120, SUOLO - 430 }, 8, Mescola(cielo, BLACK, 0.6f)); }
            }
        }
        // il molo
        materia::Lastra(materia::LASTRICO, { 0, SUOLO, 1920, 1080 - SUOLO }, Hex(0x787c8a), { camX, 0 }, 0.9f, 5, 0.5f);
        // passerelle e scale
        for (auto& pa : passe) {
            float x0 = pa.x0 - camX, x1 = pa.x1 - camX; if (x1 < -50 || x0 > 1970) continue;
            for (float x = x0 + 60; x < x1; x += 180) materia::Asta({ x + 7, SUOLO }, { x + 7, ALTO + 20 }, 16, Hex(0x6a7080));
            for (float x = x0 + 60; x + 180 < x1; x += 180) { materia::Asta({ x + 7, SUOLO - 10 }, { x + 187, ALTO + 30 }, 5, Hex(0x565c6a)); materia::Asta({ x + 187, SUOLO - 10 }, { x + 7, ALTO + 30 }, 5, Hex(0x565c6a)); }
            materia::Ombra({ x0, ALTO + 8, x1 - x0, 18 }, 0.4f, 24);
            materia::Lastra(materia::METALLO, { x0, ALTO, x1 - x0, 26 }, Hex(0x8a90a0), { camX, 30 }, 0.55f, 5);
            for (float x = x0; x < x1; x += 60) materia::Asta({ x, ALTO }, { x, ALTO - 50 }, 5, Hex(0x9aa0b0));
            materia::Asta({ x0, ALTO - 50 }, { x1, ALTO - 50 }, 7, Hex(0xb0b6c6)); materia::Asta({ x0, ALTO - 26 }, { x1, ALTO - 26 }, 4, Hex(0x9aa0b0));
            materia::Scala(x0 + 40, ALTO - 50, SUOLO, 54, Hex(0xc8a04a));
        }
        for (auto& n : nem) {
            float x = n.x - camX; if (x < -400 || x > 2320) continue;
            int fr = ((int)(n.t * 10)) % 4;
            if (DisegnaGrafica(Elem("nemici", n.tipo), { x, n.y - 80 }, n.tipo == CAMION ? 260 : 160, "corsa", tempo, n.dir < 0)) continue;
            switch (n.tipo) {
            case CANE: arcade::Sprite(tCane[fr % 2], x, n.y - 54, 0.7f, 0, WHITE, n.dir < 0); break;
            case MORTAIO: arcade::Sprite(tMortaio, x, n.y - 70, 0.9f); break;
            case CAMION: arcade::Sprite(tCamion, x, n.y - 136, 0.95f); break;
            case ARMA: { Color c = ColoreDi(Elem("nemici", ARMA), "colore", Hex(0xffd23a)); Bagliore(x, n.y - 40, 50 + 8 * std::sin(tempo * 8), ConAlfa(c, 0.5f)); arcade::Sprite(tArmi[n.arma], x, n.y - 46, 0.8f); break; }
            default: {
                int k = std::min(n.tipo, 4);
                int f2 = (n.tipo == SALTATORE && !n.aTerra) || (n.tipo == TIRATORE && n.stato == 1) ? 3 : fr % 3;
                if (n.tipo == TIRATORE && n.stato == 0) f2 = 0;
                arcade::Sprite(tNem[k][f2], x, n.y - 118 * 0.62f, 0.62f, 0, WHITE, n.dir < 0);
            }
            }
        }
        // Sparviero
        if (!InMorte()) {
            float x = hx - camX;
            if (!EroeProprio({ x, hy - 80 }, 160, InFesta() ? "festa" : tAttacco > 0 ? "attacco" : !aTerra ? "salto" : "corsa", dir < 0)) {
                const Texture2D* t = &tFermo;
                if (tAttacco > 0) t = &tColpo[tAttacco > 0.11f ? 0 : 1];
                else if (inScala) t = &tCorsa[((int)(hy / 30)) % 8];
                else if (!aTerra) t = &tSalto;
                else if (corre) t = &tCorsa[((int)passo) % 8];
                arcade::Sprite(*t, x, hy - 118 * 0.62f, 0.62f, 0, WHITE, dir < 0);
            }
        }
        for (auto& c : colpi) {
            float x = c.x - camX;
            if (c.tipo == 0) { DrawLineEx({ x - c.vx * 0.03f, c.y }, { x, c.y }, 4, Hex(0xffb05a)); }
            else if (c.tipo == 1) { float u = 1 - c.vita / 0.55f; Bagliore(x, c.y, 26 + 30 * u, ConAlfa(u < 0.5f ? Hex(0xffe04a) : Hex(0xff5a1a), 0.9f - 0.6f * u)); }
            else if (c.tipo == 2) { DrawRectangleRounded({ x - 26, c.y - 7, 52, 14 }, 0.6f, 6, Hex(0x5a6a4a)); Bagliore(x - c.vx / std::fabs(c.vx) * 30, c.y, 20, Hex(0xffb04a, 220)); }
            else { DrawCircleV({ x, c.y }, 11, c.tipo == 4 ? Hex(0x3a3a3a) : Hex(0x3a5a2a)); DrawCircleV({ x - 3, c.y - 3 }, 3, Hex(0xffffff, 120)); }
        }
    }
    void HudExtra() override {
        const char* nomi[4] = { "COLTELLO", "LANCIAFIAMME", "RAZZO", "GRANATE" };
        Scritta("ARMA", 430, 24, 22, Hex(0xffd23a), -1);
        Scritta(std::string(nomi[arma]) + (arma ? "  x" + std::to_string(munizioni) : ""), 430, 52, 26, WHITE, -1);
        float f = Clamp(camX / std::max(1.0f, lung - 1500), 0.0f, 1.0f);
        Scritta("PRIGIONIERI", 1260, 24, 22, Hex(0xa8f0ff), -1);
        DrawRectangleRounded({ 1260, 50, 240, 20 }, 0.5f, 6, Hex(0x1a2a3a));
        DrawRectangleRounded({ 1260, 50, 240 * f, 20 }, 0.5f, 6, Hex(0xa8f0ff));
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 2, 0.16f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaIncursore() { return std::unique_ptr<GiocoArcade>(new Incursore()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaIncursore() { return sala::CreaIncursore(); }
}  // namespace arcade
