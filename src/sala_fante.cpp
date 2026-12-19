// FANTE E CINGOLO - un soldato sale verso il fortino, sale e scende dai carri e lancia bombe a mano (genere della linea del fronte, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Il fante Tenace parte dal fondo della valle e sale verso il Fortino del Colonnello Gufo. Spara dove punta (o dove
// c'e' il mouse), lancia bombe a mano oltre i sacchetti, e se trova un carro Cingolo vuoto ci sale: il cannone spacca
// casematte e carri Bisonte e i soldati si schiacciano. Se il carro prende fuoco bisogna scendere in fretta!
// Il livello finisce con una bomba a mano dentro la porta del fortino.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { FANTE, GRANATIERE, CASAMATTA, BISONTE, CINGOLO, FORTINO, NTIPI };
const char* NOMI_N[NTIPI] = { "Fante nemico", "Granatiere", "Casamatta", "Carro Bisonte", "Carro Cingolo (vuoto)", "Fortino" };
const char* COL_N[NTIPI] = { "#8a6a4a", "#7a5a8a", "#8a8a7a", "#7a5a3a", "#5a8a3a", "#8a7a6a" };
const int PUNTI_N[NTIPI] = { 100, 200, 800, 1500, 0, 10000 };

struct Ent { int tipo; float x, y, h = -PI_F / 2, t = 0, tiro = 2; int vita = 1, stato = 0; bool via = false; float th = -PI_F / 2, brucia = 0; };
struct Ost { int forma; float x, y, r, w; unsigned seme; };   // forma 0 albero, 1 sassi, 2 sacchetti (w = larghezza)
struct Colpo { float x, y, vx, vy; bool cannone, nemico; bool via = false; float t = 0; };
struct Bomba { float x0, y0, x1, y1, t = 0, dur = 0.8f; bool nemico; bool via = false; };

class Fante : public Sala {
public:
    const char* Nome() const override { return "fante"; }
    std::string Titolo() const override { return "Fante e Cingolo"; }
    std::string NomeEroe() const override { return "Tenace"; }
    const char* Missione() const override { return "Sali la valle e lancia una bomba a mano nella porta del Fortino!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta: cammina (e punta). Il mouse, se lo muovi, sceglie dove mirare",
                 "Spazio / A / clic: spara.  Z / X / B / clic destro: bomba a mano (oltre i sacchetti)",
                 "C / Maiuscolo / Y: sali sul carro Cingolo vuoto, o scendi. Col carro schiacci i soldati e spari col cannone",
                 "Se il carro prende fuoco scendi subito! Casematte e Bisonti si battono con le bombe o col cannone" };
    }
    json GeneralePredefinito() const override {
        return { { "divisa", "#5a7a3a" }, { "elmetto", "#6a8a4a" }, { "carro", "#6a8a3a" }, { "velocitaEroe", 260 }, { "velocitaCarro", 200 }, { "fuoco", 2.6 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("divisa", "Colore della divisa di Tenace"), Cn("elmetto", "Colore dell'elmetto"), Cn("carro", "Colore del carro Cingolo"),
                             N("velocitaEroe", "Velocita' del fante", 120, 500, 5), N("velocitaCarro", "Velocita' del carro", 80, 400, 5),
                             N("fuoco", "Secondi per scendere dal carro in fiamme", 0.5, 8, 0.1, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "La Valle dei Pioppi", "Il Guado dei Sassi", "La Collina dei Sacchetti", "Il Bosco dei Bisonti",
                                "La Pietraia", "Il Passo d'Autunno", "La Neve del Colonnello", "Il Fortino del Gufo" };
        const char* erbe[8] = { "#6aa84a", "#7ab05a", "#8aa84a", "#4a8a3a", "#9a9a6a", "#b08a4a", "#e8eef5", "#7a9a5a" };
        const char* alberi[8] = { "#3a8a3a", "#4a9a4a", "#5a8a2a", "#2a6a2a", "#6a7a4a", "#d87a2a", "#3a6a5a", "#3a7a3a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "lunghezza", 6000 + 700 * k }, { "fanti", std::max(0.7, 2.0 - 0.15 * k) }, { "granatieri", std::min(0.5, 0.05 + 0.06 * k) },
                          { "casematte", 3 + k }, { "bisonti", k == 0 ? 0 : 1 + k / 2 }, { "carri", std::max(1, 3 - k / 3) }, { "tiri", std::max(1.0, 2.6 - 0.2 * k) },
                          { "erba", erbe[k] }, { "alberi", alberi[k] }, { "velocita", 1.0 + 0.04 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lunghezza", "Strada fino al fortino (pixel)", 2000, 30000, 100), N("fanti", "Secondi fra un fante e l'altro", 0.2, 10, 0.1, "%.1f"),
                             N("granatieri", "Parte di granatieri (0..1)", 0, 1, 0.05, "%.2f"), N("casematte", "Casematte", 0, 30, 1), N("bisonti", "Carri Bisonte", 0, 20, 1),
                             N("carri", "Carri Cingolo vuoti", 0, 10, 1), N("tiri", "Secondi fra i tiri nemici", 0.4, 8, 0.1, "%.1f"),
                             Cn("erba", "Colore del prato"), Cn("alberi", "Colore degli alberi") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici e carri", true, "Fanti, granatieri, casematte, carri Bisonte, il carro Cingolo vuoto e il Fortino.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 50000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "fa_sparo", "Sparo del fucile" }, { "fa_cannone", "Cannone" }, { "fa_lancio", "Lancio della bomba" }, { "fa_scoppio", "Esplosione" },
                 { "fa_colpito", "Soldato colpito" }, { "fa_sali", "Sale sul carro" }, { "fa_fuoco", "Carro in fiamme" }, { "fa_tiro", "Tiro nemico" } };
    }
    void CreaSuoni() override {
        CreaSuono("fa_sparo", 0.12f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.12f, 3) + 0.08f * Onda(1, 900 * t) * Inviluppo(t, 0, 0.06f, 2); });
        CreaSuono("fa_cannone", 0.5f, [](float t) { return 0.36f * Rumore() * Inviluppo(t, 0, 0.5f, 2.2f) + 0.18f * Onda(0, (110 - 90 * t) * t) * Inviluppo(t, 0, 0.4f, 1.5f); });
        CreaSuono("fa_lancio", 0.25f, [](float t) { return 0.08f * Rumore() * Inviluppo(t, 0, 0.25f, 1.5f) + 0.05f * Onda(0, (500 + 600 * t) * t) * Inviluppo(t, 0, 0.25f, 1.3f); });
        CreaSuono("fa_scoppio", 0.8f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 0.8f, 1.8f) + 0.15f * Onda(0, (80 - 40 * t) * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("fa_colpito", 0.3f, [](float t) { return 0.14f * Onda(2, (600 - 900 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("fa_sali", 0.4f, [](float t) { static const float m[] = { 392, 523, 659 }; int n = std::min(2, (int)(t * 8)); return 0.14f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("fa_fuoco", 0.8f, [](float t) { return 0.14f * Onda(3, (std::fmod(t, 0.2f) < 0.1f ? 1000 : 700) * t) * Inviluppo(t, 0, 0.8f, 1.1f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.8f, 1); });
        CreaSuono("fa_tiro", 0.12f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.12f, 3) + 0.05f * Onda(1, 600 * t) * Inviluppo(t, 0, 0.06f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Fante - In marcia", 128, 8, "G4:1 G4:1 C5:1 E5:1 G5:2 E5:1 C5:1 D5:1 D5:1 F5:1 D5:1 B4:2 G4:2 C5:1 E5:1 G5:1 C6:1 B5:1 G5:1 D5:1 F5:1 E5:2 C5:2",
                    "C4:2 G3:2 G3:2 C4:2 C4:2 G3:2 G3:2 C4:2", "C2:1 G1:1 C2:1 G1:1 G1:1 D2:1 G1:1 D2:1", "K.S.K.S.K.S.KKS.", 3, 1),
            Componi("Fante - Il bosco", 118, 8, "E5:2 D5:1 C5:1 B4:2 A4:2 C5:1 E5:1 A5:1 G5:1 E5:2 D5:2 F5:1 E5:1 D5:1 C5:1 B4:1 C5:1 D5:1 B4:1 A4:4",
                    "A3:2 E3:2 F3:2 E3:2 A3:2 C4:2 D4:2 E3:2", "A1:1 A2:1 E1:1 E2:1 F1:1 F2:1 E1:1 E2:1", "K..hS..hK.KhS..h"),
            Componi("Fante - All'assalto", 160, 8, "D5:1 D5:1 D5:1 F5:1 A5:2 F5:1 D5:1 C5:1 C5:1 E5:1 G5:1 A5:2 E5:2 D5:1 F5:1 A5:1 D6:1 C6:1 A5:1 E5:1 C#5:1 D5:4",
                    "D3:1 F3:1 C3:1 E3:1 Bb2:1 D3:1 A2:1 C#3:1", "D1:1 D2:1 C1:1 C2:1 Bb0:1 Bb1:1 A0:1 A1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Fante - Il fortino", 140, 8, "A4:1 C5:1 E5:1 A5:1 G#5:1 E5:1 B4:1 E5:1 F5:1 E5:1 D5:1 C5:1 B4:2 E4:2 A4:1 B4:1 C5:1 D5:1 E5:1 D5:1 C5:1 B4:1 A4:4",
                    "A3:1 E3:1 E3:1 G#3:1 D3:1 F3:1 E3:1 G#3:1", "A1:1 A2:1 E1:1 E2:1 D1:1 D2:1 E1:1 E2:1", "K.hKS.hKK.hKS.hS"),
        };
    }

    // ---------------- stato ----------------
    std::vector<Ent> ent;
    std::vector<Ost> ost;
    std::vector<Colpo> colpi;
    std::vector<Bomba> bombe;
    float camY = -900, px = 960, py = 0, ph = -PI_F / 2, mira = -PI_F / 2, passo = 0, tSparo = 0, tBomba = 0, tFante = 2, cingoli = 0;
    bool inCarro = false, vinto = false; float brucia = 0, carroH = -PI_F / 2;
    float lung = 6000, viaPilota = 0, fermo = 0; Vector2 ultimo{ 0, 0 }, scelta{ 0, -1 };   // gli ultimi per il pilota
    Texture2D tSold[3][2]{}, tScafo[2]{}, tTorre[2]{}, tChioma[3]{}, tSassi{}, tSacchi{}, tCasa{}, tFort{};
    std::string firma;
    Vector2 S(float x, float y) const { return { x, y - camY }; }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string di = Esa(ColoreDi(Gen(), "divisa", Hex(0x5a7a3a))), el = Esa(ColoreDi(Gen(), "elmetto", Hex(0x6a8a4a))), ca = Esa(ColoreDi(Gen(), "carro", Hex(0x6a8a3a)));
        std::string al = Esa(ColoreDi(Liv(), "alberi", Hex(0x3a8a3a)));
        std::string f = di + el + ca + al;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x8a6a4a)));
        if (f == firma && tFort.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x8a6a4a))); };
        for (int fr = 0; fr < 2; fr++) {
            float pa = fr ? 1.0f : -1.0f;
            Libera(tSold[0][fr]); tSold[0][fr] = Dipinto(128, 128, [&](K& c) { DipingiSoldatoAlto(c, di, el, "#f5c49c", pa, 1, "#ffd23a"); });
            Libera(tSold[1][fr]); tSold[1][fr] = Dipinto(128, 128, [&](K& c) { DipingiSoldatoAlto(c, C(FANTE), sh(C(FANTE), -0.2f), "#e8b48c", pa, 0); });
            Libera(tSold[2][fr]); tSold[2][fr] = Dipinto(128, 128, [&](K& c) { DipingiSoldatoAlto(c, C(GRANATIERE), sh(C(GRANATIERE), -0.2f), "#e8b48c", pa, 2, "#d8342a"); });
            Libera(tScafo[fr]); tScafo[fr] = Dipinto(256, 192, [&](K& c) { DipingiScafoAlto(c, fr ? C(BISONTE) : ca, 0); });
            Libera(tTorre[fr]); tTorre[fr] = Dipinto(192, 128, [&](K& c) { DipingiTorretta(c, fr ? C(BISONTE) : ca); if (!fr) Tondo(c, 50, 56, 8, "#ffd23a", false); else Poli(c, { 40, 52, 56, 52, 48, 66 }, "#d8342a", false); });
        }
        for (int i = 0; i < 3; i++) { Libera(tChioma[i]); tChioma[i] = Dipinto(192, 192, [&](K& c) { DipingiChioma(c, al, 17 + i * 31); }); }
        Libera(tSassi); tSassi = Dipinto(128, 128, [&](K& c) { DipingiSassi(c, "#9a9a92"); });
        Libera(tSacchi); tSacchi = Dipinto(4 * 56 + 16, 72, [&](K& c) { DipingiSacchi(c, "#c8b07a", 4); });
        Libera(tCasa); tCasa = Dipinto(192, 192, [&](K& c) {
            Tondo(c, 96, 100, 80, sh(C(CASAMATTA), -0.15f));
            Tondo(c, 96, 96, 66, C(CASAMATTA));
            Rett(c, 60, 150, 72, 22, 6, "#1a1a1a");
            for (int i = 0; i < 6; i++) Tondo(c, 96 + std::cos(i * 1.05f) * 50, 96 + std::sin(i * 1.05f) * 50, 6, sh(C(CASAMATTA), -0.3f), false);
            Lucido(c, 70, 66, 22, 10);
        });
        Libera(tFort); tFort = Dipinto(512, 320, [&](K& c) {
            Rett(c, 20, 40, 472, 260, 20, sh(C(FORTINO), -0.2f));
            Rett(c, 40, 56, 432, 220, 16, C(FORTINO));
            for (int i = 0; i < 8; i++) Rett(c, 40 + i * 56.0f, 20, 36, 40, 6, sh(C(FORTINO), 0.1f));
            Rett(c, 200, 220, 112, 96, 14, "#2a1a10");
            Rett(c, 214, 232, 84, 84, 10, "#4a2a18", false);
            Tondo(c, 120, 140, 34, sh(C(FORTINO), -0.35f)); Tondo(c, 392, 140, 34, sh(C(FORTINO), -0.35f));
            Rett(c, 240, 90, 32, 70, 4, "#3a3a3a"); Poli(c, { 272, 92, 330, 108, 272, 124 }, "#d8342a");
            Occhi(c, 256, 186, 40, 12, 0, 0.3f, "#d8a02a");
            Sopracciglia(c, 256, 168, 40, 22, 0.5f, "#2a1a10");
            Lucido(c, 90, 76, 40, 10, 0);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 32);
        lung = NumDi(Liv(), "lunghezza", 6000);
        ost.clear(); ent.clear();
        for (float y = -500; y > -lung + 500; y -= r.F(60, 150)) {
            float x = r.F(80, 1840);
            if (std::fabs(x - Sentiero(y)) < 170) continue;
            Ost o; o.forma = r.P(0.75f) ? 0 : 1; o.x = x; o.y = y; o.r = o.forma ? 46 : 58; o.w = 0; o.seme = (unsigned)r.I(0, 2); ost.push_back(o);
        }
        for (float y = -1100; y > -lung + 900; y -= r.F(800, 1300)) {   // file di sacchetti con varchi
            for (float x = r.F(60, 300); x < 1860; x += r.F(420, 720)) { Ost o; o.forma = 2; o.x = x; o.y = y; o.r = 0; o.w = 240; o.seme = 0; ost.push_back(o); }
        }
        auto Libera = [&](float x, float y, float r0) { for (auto& o : ost) { if (o.forma == 2) { if (x > o.x - 20 - r0 && x < o.x + o.w + 20 + r0 && std::fabs(y - o.y) < 40 + r0) return false; } else if (std::hypot(x - o.x, y - o.y) < o.r + r0) return false; } return true; };
        int nc = IntDi(Liv(), "casematte", 3), nb = IntDi(Liv(), "bisonti", 0), nk = IntDi(Liv(), "carri", 2);
        for (int i = 0; i < nc; i++) { Ent e; e.tipo = CASAMATTA; e.y = -900 - (lung - 2000) * (i + 0.5f) / std::max(1, nc); e.x = r.F(200, 1720); e.vita = 2; e.tiro = r.F(1, 3); if (Libera(e.x, e.y, 90)) ent.push_back(e); }
        for (int i = 0; i < nb; i++) { Ent e; e.tipo = BISONTE; e.y = -1600 - (lung - 2600) * (i + 0.5f) / std::max(1, nb); e.x = r.F(300, 1620); e.vita = 2; e.h = PI_F / 2; e.th = PI_F / 2; ent.push_back(e); }
        for (int i = 0; i < nk; i++) { Ent e; e.tipo = CINGOLO; e.y = -400 - (lung - 1600) * i / std::max(1, nk); e.x = Sentiero(e.y) + (i % 2 ? 200 : -200); e.h = -PI_F / 2; e.th = e.h; ent.push_back(e); }
        { Ent e; e.tipo = FORTINO; e.x = 960; e.y = -lung; e.vita = 1; e.tiro = 2; ent.push_back(e); }
        // nessun riparo sul fortino
        ost.erase(std::remove_if(ost.begin(), ost.end(), [&](const Ost& o) { return o.y < -lung + 500 || (o.forma != 2 && std::fabs(o.y + 400) < 200 && std::fabs(o.x - Sentiero(o.y)) < 400); }), ost.end());
        for (auto& e : ent) if (e.tipo == CASAMATTA || e.tipo == CINGOLO) ost.erase(std::remove_if(ost.begin(), ost.end(), [&](const Ost& o) { return o.forma != 2 && std::hypot(o.x - e.x, o.y - e.y) < 170; }), ost.end());
        vinto = false;
        camY = -900; px = Sentiero(0); py = 0;
        Rinasci();
    }
    float Sentiero(float y) const { return 960 + 380 * std::sin(y * 0.0011f) + 160 * std::sin(y * 0.0031f + 1); }
    void Rinasci() override {
        px = Sentiero(py); if (py > 0) py = 0;
        for (int k = 0; k < 30 && Urta(px, py, 30); k++) px += 40;
        ph = mira = -PI_F / 2; inCarro = false; brucia = 0;
        colpi.clear(); bombe.clear();
        for (auto& e : ent) if ((e.tipo == FANTE || e.tipo == GRANATIERE) && e.y > camY - 300) e.via = true;
        tFante = 2;
    }
    void StatoExtra(json& j) const override { (void)j; }

    bool Urta(float x, float y, float r) const {
        for (auto& o : ost) {
            if (o.forma == 2) { if (x + r > o.x && x - r < o.x + o.w && y + r > o.y - 28 && y - r < o.y + 28) return true; }
            else if (std::hypot(x - o.x, y - o.y) < o.r + r) return true;
        }
        for (auto& e : ent) {
            if (e.via) continue;
            if (e.tipo == CASAMATTA && std::hypot(x - e.x, y - e.y) < 70 + r) return true;
            if (e.tipo == FORTINO && x + r > e.x - 236 && x - r < e.x + 236 && y + r > e.y - 140 && y - r < e.y + 110) return true;
        }
        return x < 40 || x > 1880;
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float tiri = NumDi(Liv(), "tiri", 2.6f) / (0.85f + 0.3f * regista.sfida);
        // ---- muoversi ----
        float v = inCarro ? NumDi(Gen(), "velocitaCarro", 200) : NumDi(Gen(), "velocitaEroe", 260);
        Vector2 m{ p.x, p.y };
        float lm = Vector2Length(m);
        if (lm > 1) m = Vector2Scale(m, 1 / lm);
        if (lm > 0.2f) {
            float voluto = std::atan2(m.y, m.x);
            if (inCarro) { float d = std::remainder(voluto - carroH, 2 * PI_F); carroH += Clamp(d, -2.4f * dt, 2.4f * dt); ph = carroH; cingoli += dt * 4; }
            else ph = voluto;
            float r = inCarro ? 64.0f : 24.0f;
            Vector2 dirm = inCarro ? Vector2{ std::cos(carroH) * lm, std::sin(carroH) * lm } : m;
            float nx = px + dirm.x * v * dt, ny = py + dirm.y * v * dt;
            if (!Urta(nx, py, r)) px = nx;
            if (!Urta(px, ny, r)) py = ny;
            passo += dt * 8;
        }
        py = std::min(py, camY + 1080 - 60);
        if (p.mouseMosso || p.clic) mira = std::atan2(p.mouse.y - (py - camY), p.mouse.x - px);
        else if (lm > 0.2f) mira = inCarro ? carroH : ph;
        if (inCarro) mira = mira;   // la torretta segue la mira
        // camera: sale soltanto
        float camPrima = camY;
        camY = std::max(-lung - 200, std::min(camY, py - 560));
        for (auto& q : part.v) q.p.y += camPrima - camY;
        // ---- carro ----
        if (p.saltoP) {
            if (inCarro) {
                inCarro = false; Ent e; e.tipo = CINGOLO; e.x = px; e.y = py; e.h = carroH; e.th = mira; e.brucia = brucia; ent.push_back(e);
                px += std::cos(carroH + PI_F / 2) * 100; py += std::sin(carroH + PI_F / 2) * 100;
                if (Urta(px, py, 24)) { px -= std::cos(carroH + PI_F / 2) * 200; py -= std::sin(carroH + PI_F / 2) * 200; }
                brucia = 0; Suona("fa_sali");
            } else for (auto& e : ent) if (!e.via && e.tipo == CINGOLO && e.brucia <= 0 && std::hypot(e.x - px, e.y - py) < 130) {
                e.via = true; inCarro = true; px = e.x; py = e.y; carroH = e.h; ph = carroH; Suona("fa_sali"); Scritta2("SUL CINGOLO!", { px, py - camY - 90 }, Hex(0xffe14a), 34, 0.8f); break;
            }
        }
        if (inCarro && brucia > 0) {
            brucia -= dt;
            if (brucia <= 0) { Esplodi(px, py, 120, false); Schianto(); return; }
        }
        // ---- sparare ----
        tSparo -= dt; tBomba -= dt;
        if (p.fuoco && tSparo <= 0) {
            if (inCarro) {
                bool c = false; for (auto& q : colpi) if (!q.nemico && q.cannone) c = true;
                if (!c) { tSparo = 0.45f; colpi.push_back({ px + std::cos(mira) * 110, py + std::sin(mira) * 110, std::cos(mira) * 1000, std::sin(mira) * 1000, true, false }); Suona("fa_cannone"); }
            } else {
                int n = 0; for (auto& q : colpi) if (!q.nemico) n++;
                if (n < 4) { tSparo = 0.15f; colpi.push_back({ px + std::cos(mira) * 50, py + std::sin(mira) * 50, std::cos(mira) * 950, std::sin(mira) * 950, false, false }); Suona("fa_sparo"); }
            }
        }
        if (p.bombaP && !inCarro && tBomba <= 0) {
            tBomba = 0.7f;
            float d = 330;
            if (p.mouseMosso || p.clic) d = Clamp(Vector2Distance(p.mouse, S(px, py)), 120.0f, 450.0f);
            bombe.push_back({ px, py, px + std::cos(mira) * d, py + std::sin(mira) * d, 0, 0.8f, false });
            Suona("fa_lancio");
        }
        // ---- arrivano i fanti ----
        tFante -= dt;
        if (tFante <= 0 && camY > -lung + 300) {
            tFante = NumDi(Liv(), "fanti", 2.0f) * caso.F(0.6f, 1.4f);
            Ent e; e.tipo = caso.P(NumDi(Liv(), "granatieri", 0.1f)) ? GRANATIERE : FANTE;
            int lato = caso.I(0, 3);
            e.x = lato == 0 ? -40.0f : lato == 1 ? 1960.0f : caso.F(100, 1820); e.y = lato < 2 ? camY + caso.F(150, 600) : camY - 60;
            e.tiro = caso.F(1.5f, 3); e.h = std::atan2(py - e.y, px - e.x);
            if (!Urta(e.x, e.y, 26) || lato < 2) ent.push_back(e);
        }
        // ---- nemici ----
        for (auto& e : ent) {
            if (e.via) continue;
            e.t += dt;
            float sy = e.y - camY;
            bool vicino = sy > -200 && sy < 1180;
            if (!vicino) continue;
            float ve = vel * NumDi(Elem("nemici", e.tipo), "velocita", 100) / 100.0f;
            float dx = px - e.x, dy = py - e.y, d = std::max(1.0f, std::hypot(dx, dy));
            switch (e.tipo) {
            case FANTE: case GRANATIERE: {
                float stare = e.tipo == GRANATIERE ? 420.0f : 330.0f;
                Vector2 dir{ dx / d, dy / d };
                if (d < stare) dir = { -dir.x, -dir.y };
                if (std::fabs(d - stare) < 60 || e.stato == 1) dir = { -dir.y * std::sin(e.t), dir.x * std::sin(e.t) };
                e.h = std::atan2(dy, dx);
                float nx = e.x + dir.x * 140 * ve * dt, ny = e.y + dir.y * 140 * ve * dt;
                if (!Urta(nx, e.y, 22)) e.x = nx;
                if (!Urta(e.x, ny, 22)) e.y = ny;
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 40 && sy < 1060 && e.x > 0 && e.x < 1920) {
                    e.tiro = tiri * caso.F(0.8f, 1.4f);
                    if (e.tipo == GRANATIERE && d < 650) { bombe.push_back({ e.x, e.y, px + caso.F(-40, 40), py + caso.F(-40, 40), 0, 1.0f, true }); Suona("fa_lancio"); }
                    else if (e.tipo == FANTE) { float sp = 380 * vel; colpi.push_back({ e.x + dx / d * 40, e.y + dy / d * 40, dx / d * sp, dy / d * sp, false, true }); Suona("fa_tiro"); }
                }
                if (inCarro && d < 80) { Colpisci(e, 1, true); }
                else if (!inCarro && d < 46) { Schianto(); return; }
                break;
            }
            case CASAMATTA:
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 60 && sy < 1040 && d < 900) {
                    e.tiro = tiri * 0.8f;
                    for (int k = -1; k <= 1; k++) { float a = std::atan2(dy, dx) + k * 0.18f, sp = 360 * vel; colpi.push_back({ e.x + std::cos(a) * 70, e.y + std::sin(a) * 70, std::cos(a) * sp, std::sin(a) * sp, false, true }); }
                    Suona("fa_tiro");
                }
                break;
            case BISONTE: {
                float voluto = d > 520 ? std::atan2(dy, dx) : e.h;
                e.h += Clamp(std::remainder(voluto - e.h, 2 * PI_F), -1.0f * dt, 1.0f * dt);
                if (d > 520) { float nx = e.x + std::cos(e.h) * 90 * ve * dt, ny = e.y + std::sin(e.h) * 90 * ve * dt; if (!Urta(nx, ny, 70)) { e.x = nx; e.y = ny; } else e.h += 0.8f * dt; }
                e.th += Clamp(std::remainder(std::atan2(dy, dx) - e.th, 2 * PI_F), -1.2f * dt, 1.2f * dt);
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 60 && sy < 1040 && std::fabs(std::remainder(std::atan2(dy, dx) - e.th, 2 * PI_F)) < 0.15f) {
                    e.tiro = tiri * 1.5f;
                    colpi.push_back({ e.x + std::cos(e.th) * 110, e.y + std::sin(e.th) * 110, std::cos(e.th) * 560 * vel, std::sin(e.th) * 560 * vel, true, true });
                    Suona("fa_cannone");
                }
                if (std::hypot(dx, dy) < (inCarro ? 140.0f : 90.0f)) { if (inCarro) { if (brucia <= 0) Incendia(); } else { Schianto(); return; } }
                break;
            }
            case CINGOLO:
                if (e.brucia > 0) { e.brucia -= dt; if (e.brucia <= 0) { e.via = true; Esplodi(e.x, e.y, 120, false); } }
                break;
            case FORTINO:
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 0) {
                    e.tiro = tiri * 0.7f;
                    for (int s = -1; s <= 1; s += 2) { float ox = e.x + s * 136, oy = e.y; float a = std::atan2(py - oy, px - ox), sp = 380 * vel; colpi.push_back({ ox + std::cos(a) * 40, oy + std::sin(a) * 40, std::cos(a) * sp, std::sin(a) * sp, false, true }); }
                    Suona("fa_tiro");
                }
                break;
            }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.t += dt;
            c.x += c.vx * dt; c.y += c.vy * dt;
            float sy = c.y - camY;
            if (c.t > 2.5f || sy < -100 || sy > 1180 || c.x < -50 || c.x > 1970) { c.via = true; continue; }
            bool muro = false;
            for (auto& o : ost) { if (o.forma == 2) { if (c.x > o.x && c.x < o.x + o.w && std::fabs(c.y - o.y) < 26) muro = true; } else if (o.forma == 1 && std::hypot(c.x - o.x, c.y - o.y) < o.r) muro = true; }
            if (muro) { c.via = true; if (c.cannone) Esplodi(c.x, c.y, 70, c.nemico); else part.Esplosione(S(c.x, c.y), Hex(0xe8d8a0), 5, 120, 3, 0.25f); continue; }
            if (c.nemico) {
                float r = inCarro ? 70.0f : 26.0f;
                if (std::hypot(c.x - px, c.y - py) < r) {
                    c.via = true;
                    if (inCarro) { if (c.cannone && brucia <= 0) Incendia(); else part.Esplosione(S(c.x, c.y), Hex(0xffffff), 5, 120, 3, 0.2f); }
                    else { Schianto(); return; }
                }
                continue;
            }
            for (auto& e : ent) {
                if (e.via || e.tipo == CINGOLO) continue;
                float r = e.tipo == FORTINO ? 0.0f : e.tipo == CASAMATTA ? 70.0f : e.tipo == BISONTE ? 80.0f : 30.0f;
                if (e.tipo == FORTINO) { if (c.x > e.x - 236 && c.x < e.x + 236 && c.y > e.y - 140 && c.y < e.y + 110) { c.via = true; if (c.cannone) Esplodi(c.x, c.y, 70, false); } continue; }
                if (std::hypot(c.x - e.x, c.y - e.y) < r) {
                    c.via = true;
                    if (c.cannone) Esplodi(c.x, c.y, 70, false);
                    else if (e.tipo == FANTE || e.tipo == GRANATIERE) Colpisci(e, 1, false);
                    else { part.Esplosione(S(c.x, c.y), Hex(0xffffff), 5, 120, 3, 0.2f); Suona("fa_colpito"); }
                    break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        // ---- bombe a mano ----
        for (auto& b : bombe) {
            b.t += dt;
            if (b.t >= b.dur) {
                b.via = true;
                Esplodi(b.x1, b.y1, 95, b.nemico);
                if (!b.nemico) for (auto& e : ent) if (!e.via && e.tipo == FORTINO && std::fabs(b.x1 - e.x) < 80 && b.y1 > e.y + 50 && b.y1 < e.y + 190) { e.via = true; vinto = true; }
                if (vinto) break;
            }
        }
        bombe.erase(std::remove_if(bombe.begin(), bombe.end(), [](const Bomba& b) { return b.via; }), bombe.end());
        if (InMorte()) return;
        if (vinto) {
            Esplodi(960, -lung, 260, false);
            Punti(IntDi(Elem("nemici", FORTINO), "punti", PUNTI_N[FORTINO]), S(960, -lung - 120), Hex(0xffe066), 60);
            Scuoti(1.2f); Completa(); return;
        }
        ent.erase(std::remove_if(ent.begin(), ent.end(), [&](const Ent& e) { return e.via || ((e.tipo == FANTE || e.tipo == GRANATIERE) && e.y - camY > 1400); }), ent.end());
        regista.Osserva(dt, px / 1920, (py - camY) / 1080, p.fuoco);
    }
    void Incendia() { brucia = NumDi(Gen(), "fuoco", 2.6f); Suona("fa_fuoco"); Scritta2("IL CARRO BRUCIA! SCENDI!", { px, py - camY - 110 }, Hex(0xff7a5a), 38, 1.5f); }
    void Esplodi(float x, float y, float r, bool nemico) {
        part.Esplosione(S(x, y), Hex(0xffb04a), 28, 360, 8, 0.7f);
        part.Esplosione(S(x, y), Hex(0x5a5a5a), 14, 200, 10, 1.0f);
        Suona("fa_scoppio"); Scuoti(0.25f);
        // il giocatore
        if (std::hypot(x - px, y - py) < r + (inCarro ? 50 : 10)) {
            if (inCarro) { if (brucia <= 0) Incendia(); }
            else if (!InMorte()) { Schianto(); return; }
        }
        if (nemico) return;
        for (auto& e : ent) {
            if (e.via || e.tipo == FORTINO) continue;
            float rr = e.tipo == CASAMATTA || e.tipo == BISONTE ? 80.0f : 26.0f;
            if (std::hypot(x - e.x, y - e.y) < r + rr) {
                if (e.tipo == CINGOLO) { if (e.brucia <= 0) e.brucia = 1.5f; continue; }
                Colpisci(e, e.tipo == CASAMATTA || e.tipo == BISONTE ? 2 : 1, false);
            }
        }
    }
    void Colpisci(Ent& e, int danno, bool schiacciato) {
        e.vita -= danno;
        if (e.vita > 0) { Suona("fa_colpito"); return; }
        e.via = true;
        Color col = ColoreDi(Elem("nemici", e.tipo), "colore", Hex(0x8a6a4a));
        part.Esplosione(S(e.x, e.y), col, e.tipo == FANTE || e.tipo == GRANATIERE ? 12 : 30, 300, 6, 0.6f);
        Suona(e.tipo == FANTE || e.tipo == GRANATIERE ? "fa_colpito" : "fa_scoppio");
        int pt = IntDi(Elem("nemici", e.tipo), "punti", PUNTI_N[e.tipo]) * (schiacciato ? 2 : 1);
        Punti(pt, S(e.x, e.y - 50), Hex(0xffe066), 30);
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione(S(px, py), Hex(0xd8342a), 16, 260, 6, 0.8f);
        Suona("fa_colpito");
        inCarro = false; brucia = 0;
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        // dove andare: su lungo il sentiero, verso il carro vuoto se c'e', verso la porta del fortino alla fine
        Vector2 meta{ Sentiero(py - 300), py - 300 };
        const Ent* fort = nullptr;
        for (auto& e : ent) if (e.tipo == FORTINO && !e.via) fort = &e;
        bool finale = fort && py < fort->y + 900;
        if (finale) meta = { fort->x + std::sin(tGioco * 0.8f) * 120, fort->y + 460 };
        if (!inCarro && !finale) for (auto& e : ent) if (!e.via && e.tipo == CINGOLO && e.brucia <= 0 && std::fabs(e.y - py) < 500) { meta = { e.x, e.y }; if (std::hypot(e.x - px, e.y - py) < 120) p.salto = p.saltoP = true; break; }
        if (inCarro && (brucia > 0 || finale)) p.salto = p.saltoP = true;
        Vector2 dir = Vector2Normalize({ meta.x - px, meta.y - py });
        // allontanati da colpi e bombe
        for (auto& c : colpi) if (c.nemico) {
            Vector2 rel{ px - c.x, py - c.y };
            float d = Vector2Length(rel);
            if (d < 320 && Vector2DotProduct(rel, { c.vx, c.vy }) > 0) { Vector2 lat{ -c.vy, c.vx }; lat = Vector2Normalize(lat); if (Vector2DotProduct(lat, rel) < 0) lat = Vector2Negate(lat); dir = Vector2Add(dir, Vector2Scale(lat, 2.2f)); }
        }
        for (auto& b : bombe) if (b.nemico && std::hypot(b.x1 - px, b.y1 - py) < 170) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ px - b.x1, py - b.y1 }), 3));
        for (auto& e : ent) if (!e.via && (e.tipo == FANTE || e.tipo == GRANATIERE) && !inCarro && std::hypot(e.x - px, e.y - py) < 140) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ px - e.x, py - e.y }), 1.5f));
        // se bloccato, gira attorno all'ostacolo
        float rr = inCarro ? 64.0f : 24.0f;
        fermo = Vector2Distance({ px, py }, ultimo) < 0.5f ? fermo + 1.0f / 60 : 0; ultimo = { px, py };
        if (viaPilota <= 0 && (Urta(px + dir.x * 40, py + dir.y * 40, rr) || fermo > 0.6f)) {
            static const Vector2 prove[6] = { { -1, -0.3f }, { 1, -0.3f }, { -1, 0.4f }, { 1, 0.4f }, { 0, 1 }, { 0, -1 } };
            int primo = ((int)(tGioco * 7)) % 2;
            scelta = { 0, 1 };
            for (int k = 0; k < 6; k++) { Vector2 v = Vector2Normalize(prove[k < 4 ? (k ^ primo) : k]); if (!Urta(px + v.x * 90, py + v.y * 90, rr)) { scelta = v; break; } }
            viaPilota = 0.9f; fermo = 0;
        }
        if (viaPilota > 0) { viaPilota -= 1.0f / 60; dir = scelta; }
        dir = Vector2Normalize(dir);
        p.x = dir.x; p.y = dir.y;
        // mira: il nemico piu' vicino sullo schermo
        const Ent* b = nullptr; float best = 1e9f;
        for (auto& e : ent) {
            if (e.via || e.tipo == CINGOLO) continue;
            float sy = e.y - camY; if (sy < 30 || sy > 1060) continue;
            float d = std::hypot(e.x - px, e.y - py) * (e.tipo == FORTINO ? 2.0f : 1.0f);
            if (d < best) { best = d; b = &e; }
        }
        if (b) {
            Vector2 bersaglio{ b->x, b->y };
            if (b->tipo == FORTINO) bersaglio = { b->x, b->y + 130 };
            p.mouse = S(bersaglio.x, bersaglio.y); p.mouseMosso = true;
            float d = std::hypot(bersaglio.x - px, bersaglio.y - py);
            bool duro = b->tipo == CASAMATTA || b->tipo == BISONTE || b->tipo == FORTINO;
            p.fuoco = p.fuocoP = !duro || inCarro;
            if (!inCarro && (duro || b->tipo == GRANATIERE || ((int)(tGioco * 2)) % 5 == 0) && d > 130 && d < 450) p.bomba = p.bombaP = true;
            if (duro && !inCarro && d > 450 && b->tipo != FORTINO) { Vector2 v = Vector2Normalize({ bersaglio.x - px, bersaglio.y - py }); p.x = (p.x + v.x) / 2; p.y = (p.y + v.y) / 2; }
        }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color erba = ColoreDi(Liv(), "erba", Hex(0x6aa84a));
        if (!SfondoProprio()) {
            DrawRectangle(0, HUD, 1920, 1080 - HUD, erba);
            // ciuffi e macchie del prato
            for (int i = 0; i < 160; i++) {
                float wy = std::floor(camY / 900) * 900 + Hash01(i * 3) * 2700 - 900;
                float y = Avvolgi(Hash01(i * 3 + 1) * 1800 - camY, 1800) - 360;
                (void)wy;
                float x = Hash01(i * 3 + 2) * 1920;
                if (y < HUD + 30) continue;
                DrawEllipse((int)x, (int)y, 40 + 60 * Hash01(i * 5), 18 + 20 * Hash01(i * 7), ConAlfa(Mescola(erba, BLACK, 0.15f), 0.4f));
                if (i % 3 == 0) DrawCircleV({ x + 20, y - 8 }, 4, ConAlfa(i % 2 ? Hex(0xfff0a0) : Hex(0xffffff), 0.8f));
            }
            // il sentiero
            Color sab = Mescola(erba, Hex(0xd8c08a), 0.6f);
            for (float sy = HUD; sy < 1100; sy += 10) {
                float x0 = Sentiero(sy + camY), x1 = Sentiero(sy + 10 + camY);
                Vector2 a{ x0 - 110, sy }, b{ x0 + 110, sy }, c{ x1 + 110, sy + 10 }, d{ x1 - 110, sy + 10 };
                DrawTriangle(a, d, c, sab); DrawTriangle(a, c, b, sab); DrawTriangle(a, c, d, sab); DrawTriangle(a, b, c, sab);
            }
            for (int i = 0; i < 40; i++) {
                float wy = std::floor(camY / 60) * 60 + i * 60, sy = wy - camY;
                DrawCircleV({ Sentiero(wy) - 80 + 160 * Hash01((unsigned)((int)wy & 0xffffff)), sy }, 4 + 3 * Hash01((unsigned)((int)wy * 3 & 0xffffff)), Mescola(sab, BLACK, 0.18f));
            }
        }
        // sacchetti e sassi (sotto), carri e nemici, alberi (sopra)
        for (auto& o : ost) {
            float sy = o.y - camY; if (sy < -120 || sy > 1200) continue;
            if (o.forma == 2) DrawTexturePro(tSacchi, { 0, 0, (float)tSacchi.width, (float)tSacchi.height }, { o.x - 8, sy - 36, o.w + 16, 72 }, { 0, 0 }, 0, WHITE);
            else if (o.forma == 1) arcade::Sprite(tSassi, o.x, sy, o.r / 50);
        }
        for (auto& e : ent) {
            float sy = e.y - camY; if (sy < -300 || sy > 1300) continue;
            if (DisegnaGrafica(Elem("nemici", e.tipo), { e.x, sy }, e.tipo == FORTINO ? 300 : e.tipo == CASAMATTA ? 150 : e.tipo == BISONTE || e.tipo == CINGOLO ? 170 : 70, "corsa|fermo", tempo, false)) continue;
            switch (e.tipo) {
            case FANTE: case GRANATIERE: arcade::Sprite(tSold[e.tipo == FANTE ? 1 : 2][((int)(e.t * 6)) % 2], e.x, sy, 0.8f, e.h * RAD2DEG); break;
            case CASAMATTA: arcade::Sprite(tCasa, e.x, sy, 0.8f, std::atan2(py - e.y, px - e.x) * RAD2DEG - 90); break;
            case BISONTE: case CINGOLO: {
                int k = e.tipo == BISONTE ? 1 : 0;
                arcade::Sprite(tScafo[k], e.x, sy, 0.7f, e.h * RAD2DEG);
                arcade::Sprite(tTorre[k], e.x + std::cos(e.th) * 28, sy + std::sin(e.th) * 28, 0.7f, e.th * RAD2DEG);
                if (e.brucia > 0) Fiamme(e.x, sy);
                if (e.tipo == CINGOLO && e.brucia <= 0 && !inCarro && std::hypot(e.x - px, e.y - py) < 300) Scritta("SALI (C)", e.x, sy - 90, 24, Hex(0xffe14a), 0);
                break;
            }
            case FORTINO: arcade::Sprite(tFort, e.x, sy, 1.0f); break;
            }
        }
        // l'eroe
        if (!InMorte()) {
            float sy = py - camY;
            if (inCarro) {
                arcade::Sprite(tScafo[0], px, sy, 0.7f, carroH * RAD2DEG);
                arcade::Sprite(tTorre[0], px + std::cos(mira) * 28, sy + std::sin(mira) * 28, 0.7f, mira * RAD2DEG);
                if (brucia > 0) Fiamme(px, sy);
            } else if (!EroeProprio({ px, sy }, 70, InFesta() ? "festa" : "corsa")) arcade::Sprite(tSold[0][((int)passo) % 2], px, sy, 0.84f, mira * RAD2DEG);
        }
        for (auto& c : colpi) {
            Vector2 q = S(c.x, c.y);
            if (c.cannone) { Bagliore(q.x, q.y, 26, Hex(0xffb04a, 200)); DrawCircleV(q, 9, Hex(0x3a3a3a)); }
            else { Vector2 d = Vector2Normalize({ c.vx, c.vy }); DrawLineEx({ q.x - d.x * 16, q.y - d.y * 16 }, q, 4, c.nemico ? Hex(0xff8a5a) : Hex(0xffe14a)); }
        }
        for (auto& b : bombe) {
            float u = b.t / b.dur;
            Vector2 q = S(b.x0 + (b.x1 - b.x0) * u, b.y0 + (b.y1 - b.y0) * u);
            float alto = std::sin(u * PI_F) * 90;
            DrawEllipse((int)q.x, (int)q.y, 10, 5, ConAlfa(BLACK, 0.3f));
            DrawCircleV({ q.x, q.y - alto }, 10, Hex(0x3a4a2a)); DrawCircleV({ q.x - 3, q.y - alto - 3 }, 3, Hex(0xffffff, 120));
        }
        for (auto& o : ost) {
            if (o.forma != 0) continue;
            float sy = o.y - camY; if (sy < -140 || sy > 1220) continue;
            arcade::Sprite(tChioma[o.seme % 3], o.x, sy, o.r / 64);
        }
    }
    void Fiamme(float x, float y) {
        for (int i = 0; i < 8; i++) {
            float t = std::fmod(tempo * 1.6f + i * 0.13f, 1.0f);
            Vector2 q{ x - 50 + 100 * Hash01(i * 7), y + 20 - 120 * t };
            Bagliore(q.x, q.y, 30 * (1 - t) + 6, ConAlfa(i % 2 ? Hex(0xffb04a) : Hex(0xff5a1a), 1 - t));
        }
    }
    void HudExtra() override {
        float fatto = Clamp(-py / std::max(1.0f, lung), 0.0f, 1.0f);
        Scritta("FORTINO", 430, 26, 22, Hex(0xffd23a), -1);
        DrawRectangleRounded({ 430, 50, 240, 20 }, 0.5f, 6, Hex(0x2a2a1a));
        DrawRectangleRounded({ 430, 50, 240 * fatto, 20 }, 0.5f, 6, Hex(0x8ad84a));
        if (inCarro) Scritta(brucia > 0 ? "IL CARRO BRUCIA!" : "SUL CINGOLO", 1260, 46, 26, brucia > 0 && ((int)(tempo * 5)) % 2 ? Hex(0xff5a3a) : Hex(0xffe14a), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tSold[0][0], x, y, 0.28f * s, -90); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaFante() { return std::unique_ptr<GiocoArcade>(new Fante()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaFante() { return sala::CreaFante(); }
}  // namespace arcade
