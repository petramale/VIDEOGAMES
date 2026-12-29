// SERGENTE ROCCIA - un soldato da solo risale il canyon a piedi, col mitra e le bombe a mano contate
// (genere del "commando solitario", 1985). Gioco originale di Mario Petramale - Elvantis.
//
// Il Sergente Roccia, fascia rossa in fronte, sale il Canyon del Sole fino al Cancello del Forte Scorpione.
// I soldati arrivano dai lati e dall'alto, i Lanciatori tirano bombe a mano, dalle trincee spuntano teste
// che sparano, le baracche sfornano soldati finche' una bomba non le butta giu', le moto tagliano la strada.
// I fiumi si passano solo sui ponti. Se si abbatte la guardia che scorta un prigioniero, il prigioniero corre
// dal Sergente e lo ringrazia (premio). Le casse verdi danno bombe a mano.
// Al Cancello esce l'ultima squadra: battuta quella il cancello si apre e si entra.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { SOLDATO, LANCIATORE, TRINCEA, BARACCA, MOTO, PRIGIONIERO, CANCELLO, CASSA, NTIPI };
const char* NOMI_N[NTIPI] = { "Soldato", "Lanciatore", "Trincea", "Baracca", "Moto", "Prigioniero", "Cancello", "Cassa di bombe" };
const char* COL_N[NTIPI] = { "#a87a4a", "#6a6a9a", "#8a7a5a", "#9a6a3a", "#5a5a6a", "#e8e0d0", "#7a6a5a", "#4a8a3a" };
const int PUNTI_N[NTIPI] = { 100, 200, 300, 1000, 500, 1000, 5000, 100 };

struct Ent { int tipo; float x, y, h = PI_F / 2, t = 0, tiro = 2, vx = 0; int vita = 1, stato = 0, legato = -1; bool via = false; };
struct Fiume { float y, ponte; };   // la fascia d'acqua [y-70, y+70] e il ponte largo 220 centrato in 'ponte'
struct Ost { int forma; float x, y, r; unsigned seme; };   // 0 palma, 1 sassi
struct Colpo { float x, y, vx, vy; bool nemico; bool via = false; float t = 0; };
struct Bomba { float x0, y0, x1, y1, t = 0, dur = 0.8f; bool nemico; bool via = false; };

class Roccia : public Sala {
public:
    const char* Nome() const override { return "roccia"; }
    std::string Titolo() const override { return "Sergente Roccia"; }
    std::string NomeEroe() const override { return "Roccia"; }
    const char* Missione() const override { return "Risali il Canyon del Sole ed entra nel Cancello del Forte Scorpione!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta: cammina (e punta). Il mouse, se lo muovi, sceglie dove mirare",
                 "Spazio / A / clic: mitra.  Z / X / B / clic destro: bomba a mano (sono contate: cerca le casse verdi)",
                 "I fiumi si passano solo sui ponti. Le baracche e le trincee si battono con le bombe",
                 "Abbatti la guardia di un prigioniero: correra' da te e ti dara' un premio" };
    }
    json GeneralePredefinito() const override {
        return { { "divisa", "#7a8a4a" }, { "fascia", "#d8342a" }, { "pelle", "#e8b48c" }, { "velocitaEroe", 270 }, { "bombe", 6 }, { "bombeCassa", 4 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("divisa", "Colore della divisa"), Cn("fascia", "Colore della fascia in fronte"), Cn("pelle", "Colore della pelle"),
                             N("velocitaEroe", "Velocita' del Sergente", 120, 500, 5), N("bombe", "Bombe a mano all'inizio", 0, 50, 1), N("bombeCassa", "Bombe in ogni cassa", 1, 20, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Il Canyon del Sole", "Il Fiume dei Ponti", "Le Trincee Rosse", "Il Villaggio delle Baracche",
                                "La Gola delle Moto", "Il Deserto Bianco", "Le Paludi Scure", "Il Forte Scorpione" };
        const char* sabbie[8] = { "#d8b87a", "#c8b07a", "#c89a6a", "#b8a878", "#d8a868", "#e8dcc0", "#8a9a6a", "#b88a5a" };
        const char* palme[8] = { "#4a9a3a", "#3a8a4a", "#6a8a2a", "#4a8a3a", "#5a9a3a", "#7aa04a", "#2a6a3a", "#4a7a2a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "lunghezza", 6000 + 700 * k }, { "soldati", std::max(0.6, 1.8 - 0.14 * k) }, { "lanciatori", std::min(0.5, 0.08 + 0.05 * k) },
                          { "trincee", 2 + k / 2 }, { "baracche", 1 + k / 2 }, { "fiumi", k % 3 == 1 ? 3 : 1 + k / 3 }, { "prigionieri", 2 + k / 3 }, { "casse", 3 },
                          { "squadraFinale", 8 + 2 * k }, { "tiri", std::max(1.0, 2.6 - 0.2 * k) },
                          { "sabbia", sabbie[k] }, { "palme", palme[k] }, { "velocita", 1.0 + 0.04 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lunghezza", "Strada fino al Cancello (pixel)", 2000, 30000, 100), N("soldati", "Secondi fra un soldato e l'altro", 0.2, 10, 0.1, "%.1f"),
                             N("lanciatori", "Parte di lanciatori (0..1)", 0, 1, 0.05, "%.2f"), N("trincee", "Trincee", 0, 20, 1), N("baracche", "Baracche", 0, 20, 1),
                             N("fiumi", "Fiumi con un ponte", 0, 10, 1), N("prigionieri", "Prigionieri scortati", 0, 20, 1), N("casse", "Casse di bombe", 0, 20, 1),
                             N("squadraFinale", "Soldati che escono dal Cancello", 0, 60, 1), N("tiri", "Secondi fra i tiri nemici", 0.4, 8, 0.1, "%.1f"),
                             Cn("sabbia", "Colore della sabbia"), Cn("palme", "Colore delle palme") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici e cose", true, "Soldati, lanciatori, trincee, baracche, moto, i prigionieri, il Cancello e le casse di bombe.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 50000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ro2_mitra", "Mitra" }, { "ro2_lancio", "Lancio della bomba" }, { "ro2_scoppio", "Esplosione" }, { "ro2_colpito", "Soldato colpito" },
                 { "ro2_grazie", "Prigioniero liberato" }, { "ro2_cassa", "Cassa di bombe" }, { "ro2_moto", "Moto" }, { "ro2_tiro", "Tiro nemico" } };
    }
    void CreaSuoni() override {
        CreaSuono("ro2_mitra", 0.08f, [](float t) { return 0.16f * Rumore() * Inviluppo(t, 0, 0.08f, 3) + 0.06f * Onda(1, 1100 * t) * Inviluppo(t, 0, 0.05f, 2); });
        CreaSuono("ro2_lancio", 0.25f, [](float t) { return 0.08f * Rumore() * Inviluppo(t, 0, 0.25f, 1.5f) + 0.05f * Onda(0, (500 + 600 * t) * t) * Inviluppo(t, 0, 0.25f, 1.3f); });
        CreaSuono("ro2_scoppio", 0.8f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 0.8f, 1.8f) + 0.15f * Onda(0, (80 - 40 * t) * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("ro2_colpito", 0.3f, [](float t) { return 0.14f * Onda(2, (620 - 900 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("ro2_grazie", 0.6f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 7)); return 0.15f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("ro2_cassa", 0.3f, [](float t) { static const float m[] = { 784, 1175 }; int n = std::min(1, (int)(t * 7)); return 0.14f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.3f, 1.3f); });
        CreaSuono("ro2_moto", 0.7f, [](float t) { return 0.12f * Onda(1, (70 + 60 * t + 8 * std::sin(t * 90)) * t) * Inviluppo(t, 0, 0.7f, 1.2f); });
        CreaSuono("ro2_tiro", 0.12f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.12f, 3) + 0.05f * Onda(1, 600 * t) * Inviluppo(t, 0, 0.06f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Roccia - Il canyon", 138, 8, "E5:1 E5:1 B4:1 E5:1 G5:2 F#5:1 E5:1 D5:1 E5:1 B4:2 G4:2 A4:1 B4:1 C5:1 D5:1 E5:1 G5:1 F#5:1 D5:1 E5:4",
                    "E3:2 C3:2 D3:2 B2:2 E3:2 C3:2 D3:2 B2:2", "E1:1 E2:1 C1:1 C2:1 D1:1 D2:1 B0:1 B1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Roccia - Ponti e trincee", 150, 8, "A4:1 C5:1 E5:1 A5:1 G5:1 E5:1 C5:1 D5:1 E5:2 A4:2 F5:1 E5:1 D5:1 C5:1 B4:1 G#4:1 A4:4",
                    "A2:2 F2:2 G2:2 E2:2 A2:2 F2:2 D3:2 E2:2", "A0:1 A1:1 F0:1 F1:1 G0:1 G1:1 E0:1 E1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Roccia - Corsa nel deserto", 164, 8, "D5:1 F5:1 A5:1 D6:1 C6:1 A5:1 G5:1 F5:1 E5:1 G5:1 Bb5:1 A5:1 F5:2 D5:2 E5:1 F5:1 G5:1 A5:1 Bb5:1 A5:1 G5:1 E5:1 D5:4",
                    "D3:2 Bb2:2 C3:2 A2:2 D3:2 Bb2:2 G2:2 A2:2", "D1:1 D2:1 Bb0:1 Bb1:1 C1:1 C2:1 A0:1 A1:1", "KhKhShKhKhKhShKh", 3, 1),
            Componi("Roccia - Il Forte Scorpione", 172, 8, "C5:1 C5:1 Eb5:1 G5:1 C6:1 Bb5:1 Ab5:1 G5:1 F5:1 G5:1 Ab5:1 Bb5:1 G5:2 C5:2 D5:1 Eb5:1 F5:1 G5:1 Ab5:1 G5:1 F5:1 D5:1 C5:4",
                    "C3:1 Eb3:1 Ab2:1 C3:1 F2:1 Ab2:1 G2:1 B2:1", "C1:1 C2:1 Ab0:1 Ab1:1 F0:1 F1:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Ent> ent;
    std::vector<Ost> ost;
    std::vector<Fiume> fiumi;
    std::vector<Colpo> colpi;
    std::vector<Bomba> bombe;
    float camY = -900, px = 960, py = 0, mira = -PI_F / 2, passo = 0, tSparo = 0, tBomba = 0, tSold = 2, lung = 6000;
    int bombe_ = 6, squadra = 0, salvati = 0;
    bool assalto = false, aperto = false;
    float viaPilota = 0, fermo = 0; Vector2 ultimo{ 0, 0 }, scelta{ 0, -1 };
    Texture2D tEroe[2]{}, tSol[2][2]{}, tPrig[2]{}, tChioma[3]{}, tSassi{}, tBar{}, tMoto{}, tCassa{}, tCanc[2]{}, tSacchi{};
    std::string firma;
    Vector2 S(float x, float y) const { return { x, y - camY }; }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string di = Esa(ColoreDi(Gen(), "divisa", Hex(0x7a8a4a))), fa = Esa(ColoreDi(Gen(), "fascia", Hex(0xd8342a))), pe = Esa(ColoreDi(Gen(), "pelle", Hex(0xe8b48c)));
        std::string pa = Esa(ColoreDi(Liv(), "palme", Hex(0x4a9a3a)));
        std::string f = di + fa + pe + pa;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xa87a4a)));
        if (f == firma && tBar.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xa87a4a))); };
        for (int fr = 0; fr < 2; fr++) {
            float ps = fr ? 1.0f : -1.0f;
            Libera(tEroe[fr]); tEroe[fr] = Dipinto(128, 128, [&](K& c) {   // niente elmetto: capelli scuri e fascia rossa
                DipingiSoldatoAlto(c, di, "#2a1a10", pe, ps, 1, fa);
                Rett(c, 50, 44, 8, 40, 3, fa, false);
                Linea(c, 46, 50, 30, 40 + ps * 6, 5, fa); Linea(c, 46, 54, 28, 58 + ps * 6, 5, fa);
            });
            Libera(tSol[0][fr]); tSol[0][fr] = Dipinto(128, 128, [&](K& c) { DipingiSoldatoAlto(c, C(SOLDATO), sh(C(SOLDATO), -0.25f), "#e8b48c", ps, 0); });
            Libera(tSol[1][fr]); tSol[1][fr] = Dipinto(128, 128, [&](K& c) { DipingiSoldatoAlto(c, C(LANCIATORE), sh(C(LANCIATORE), -0.25f), "#e8b48c", ps, 2, "#ffd23a"); });
            Libera(tPrig[fr]); tPrig[fr] = Dipinto(128, 128, [&](K& c) {   // prigioniero in camicia chiara, mani legate
                Ovale(c, 52 + 16 * ps, 46, 13, 8, "#5a4a3a"); Ovale(c, 52 - 16 * ps, 82, 13, 8, "#5a4a3a");
                Ovale(c, 60, 64, 22, 30, C(PRIGIONIERO));
                Arto(c, 62, 42, 82, 60, 9, C(PRIGIONIERO)); Arto(c, 62, 86, 82, 68, 9, C(PRIGIONIERO)); Tondo(c, 84, 64, 9, "#e8b48c");
                Rett(c, 78, 58, 12, 12, 3, "#8a6a3a", false);
                Tondo(c, 62, 64, 18, "#e8b48c"); Tondo(c, 58, 64, 15, "#5a3a1a");
                Lucido(c, 56, 56, 7, 4);
            });
            Libera(tCanc[fr]); tCanc[fr] = Dipinto(720, 300, [&](K& c) {   // muro del forte con la porta (fr=1 aperta)
                std::string m = C(CANCELLO);
                Rett(c, 0, 60, 720, 200, 12, sh(m, -0.2f));
                Rett(c, 0, 76, 720, 170, 10, m);
                for (int i = 0; i < 12; i++) Rett(c, 6 + i * 60.0f, 30, 44, 50, 6, sh(m, 0.12f));
                Tondo(c, 120, 160, 60, sh(m, -0.3f)); Tondo(c, 600, 160, 60, sh(m, -0.3f));
                Tondo(c, 120, 160, 40, sh(m, 0.1f)); Tondo(c, 600, 160, 40, sh(m, 0.1f));
                if (fr) Rett(c, 280, 120, 160, 180, 10, "#1a120a");
                else { Rett(c, 280, 120, 160, 180, 10, "#6a4a2a"); for (int i = 0; i < 5; i++) Rett(c, 290 + i * 30.0f, 130, 18, 160, 4, "#4a3018", false); Rett(c, 280, 180, 160, 14, 4, "#3a3a3a"); }
                // lo scorpione sulla porta
                Ovale(c, 360, 90, 30, 20, "#d8342a"); Curva(c, 380, 90, 420, 50, 390, 40, 8, "#d8342a");
                Lucido(c, 80, 90, 60, 10, 0);
            });
        }
        for (int i = 0; i < 3; i++) { Libera(tChioma[i]); tChioma[i] = Dipinto(192, 192, [&](K& c) {   // palma vista dall'alto
            c.save(); c.translate(96, 96);
            for (int k = 0; k < 7; k++) { c.rotate(2 * PI_F / 7 + i * 0.1f); Poli(c, { 0, -6, 70, -16, 92, 0, 70, 14, 0, 6 }, k % 2 ? pa : sh(pa, -0.15f)); Linea(c, 4, 0, 86, 0, 3, sh(pa, -0.35f)); }
            c.restore(); Tondo(c, 96, 96, 12, "#8a6a3a");
        }); }
        Libera(tSassi); tSassi = Dipinto(128, 128, [&](K& c) { DipingiSassi(c, "#b89a7a"); });
        Libera(tSacchi); tSacchi = Dipinto(4 * 56 + 16, 72, [&](K& c) { DipingiSacchi(c, "#c8b07a", 4); });
        Libera(tBar); tBar = Dipinto(256, 224, [&](K& c) {   // baracca col tetto di lamiera
            Rett(c, 16, 24, 224, 180, 10, sh(C(BARACCA), -0.25f));
            Rett(c, 24, 30, 208, 164, 8, C(BARACCA));
            for (int i = 0; i < 8; i++) Rett(c, 26 + i * 26.0f, 30, 14, 164, 4, sh(C(BARACCA), 0.12f), false);
            Rett(c, 100, 186, 56, 30, 6, "#1a120a");
            Lucido(c, 60, 50, 40, 10, 0);
        });
        Libera(tMoto); tMoto = Dipinto(192, 128, [&](K& c) {   // moto vista dall'alto, verso destra
            Ovale(c, 40, 64, 20, 12, "#2a2a2a"); Ovale(c, 156, 64, 20, 12, "#2a2a2a");
            Rett(c, 40, 52, 120, 24, 10, C(MOTO));
            Linea(c, 140, 40, 140, 88, 6, "#3a3a3a");
            DipingiSoldatoAlto(c, C(SOLDATO), sh(C(SOLDATO), -0.25f), "#e8b48c", 0, 0);
        });
        Libera(tCassa); tCassa = Dipinto(96, 96, [&](K& c) {
            Rett(c, 10, 14, 76, 70, 8, C(CASSA)); Rett(c, 10, 40, 76, 14, 4, sh(C(CASSA), -0.3f), false);
            Tondo(c, 48, 47, 14, "#3a4a2a"); Tondo(c, 44, 43, 4, "#ffffff", false); Lucido(c, 30, 26, 14, 6, 0);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 38);
        lung = NumDi(Liv(), "lunghezza", 6000);
        ost.clear(); ent.clear(); fiumi.clear();
        int nf = IntDi(Liv(), "fiumi", 1);
        for (int i = 0; i < nf; i++) fiumi.push_back({ -1300 - (lung - 2800) * (i + r.F(0.3f, 0.7f)) / std::max(1, nf), r.F(300, 1620) });
        auto Bagnato = [&](float y, float m) { for (auto& f : fiumi) if (std::fabs(y - f.y) < 70 + m) return true; return false; };
        for (float y = -500; y > -lung + 600; y -= r.F(70, 160)) {
            float x = r.F(80, 1840);
            if (Bagnato(y, 80)) continue;
            Ost o; o.forma = r.P(0.6f) ? 0 : 1; o.x = x; o.y = y; o.r = o.forma ? 46 : 58; o.seme = (unsigned)r.I(0, 2); ost.push_back(o);
        }
        auto Posto = [&](float y, float raggio) { for (int k = 0; k < 30; k++) { float x = r.F(200, 1720); bool ok = !Bagnato(y, raggio); for (auto& o : ost) if (std::hypot(x - o.x, y - o.y) < o.r + raggio) ok = false; if (ok) return x; } return -1.0f; };
        int nt = IntDi(Liv(), "trincee", 2), nb = IntDi(Liv(), "baracche", 1), np = IntDi(Liv(), "prigionieri", 2), nc = IntDi(Liv(), "casse", 3);
        for (int i = 0; i < nt; i++) { Ent e; e.tipo = TRINCEA; e.y = -1000 - (lung - 2200) * (i + r.F(0.2f, 0.8f)) / std::max(1, nt); e.x = Posto(e.y, 180); e.tiro = r.F(1, 3); if (e.x > 0) ent.push_back(e); }
        for (int i = 0; i < nb; i++) { Ent e; e.tipo = BARACCA; e.y = -1400 - (lung - 2600) * (i + r.F(0.2f, 0.8f)) / std::max(1, nb); e.x = Posto(e.y, 140); e.vita = 2; e.tiro = r.F(2, 4); if (e.x > 0) ent.push_back(e); }
        for (int i = 0; i < np; i++) {
            Ent g; g.tipo = SOLDATO; g.stato = 2; g.y = -800 - (lung - 2000) * (i + r.F(0.2f, 0.8f)) / std::max(1, np); g.x = r.F(300, 1620); g.tiro = 3;
            if (Bagnato(g.y, 60)) continue;
            Ent p; p.tipo = PRIGIONIERO; p.x = g.x + 60; p.y = g.y; p.legato = (int)ent.size(); ent.push_back(g); ent.push_back(p);
        }
        for (int i = 0; i < nc; i++) { Ent e; e.tipo = CASSA; e.y = -700 - (lung - 1800) * (i + r.F(0.2f, 0.8f)) / std::max(1, nc); e.x = Posto(e.y, 50); if (e.x > 0) ent.push_back(e); }
        { Ent e; e.tipo = CANCELLO; e.x = 960; e.y = -lung; ent.push_back(e); }
        ost.erase(std::remove_if(ost.begin(), ost.end(), [&](const Ost& o) { return o.y < -lung + 500 || (std::fabs(o.y) < 200 && std::fabs(o.x - 960) < 300); }), ost.end());
        for (auto& e : ent) if (e.tipo == TRINCEA || e.tipo == BARACCA) ost.erase(std::remove_if(ost.begin(), ost.end(), [&](const Ost& o) { return std::hypot(o.x - e.x, o.y - e.y) < 220; }), ost.end());
        bombe_ = IntDi(Gen(), "bombe", 6); assalto = false; aperto = false; squadra = 0; salvati = 0;
        camY = -900; px = 960; py = 0;
        Rinasci();
    }
    void Rinasci() override {
        if (py > 0) py = 0;
        for (int k = 0; k < 40 && Urta(px, py, 30); k++) { px += 40; if (px > 1800) { px = 200; py += 60; } }
        mira = -PI_F / 2;
        colpi.clear(); bombe.clear();
        for (auto& e : ent) if ((e.tipo == SOLDATO || e.tipo == LANCIATORE || e.tipo == MOTO) && e.stato != 2 && e.y > camY - 300) e.via = true;
        if (assalto && !aperto) { assalto = false; squadra = 0; }
        bombe_ = std::max(bombe_, 3);
        tSold = 2;
    }
    void StatoExtra(json& j) const override { j["bombe"] = bombe_; }
    void RipristinaExtra(const json& j) override { bombe_ = j.value("bombe", bombe_); }

    bool InAcqua(float x, float y, float r) const { for (auto& f : fiumi) if (std::fabs(y - f.y) < 70 + r * 0.3f && std::fabs(x - f.ponte) > 110 - r) return true; return false; }
    bool Urta(float x, float y, float r) const {
        for (auto& o : ost) if (std::hypot(x - o.x, y - o.y) < o.r + r) return true;
        if (InAcqua(x, y, r)) return true;
        for (auto& e : ent) {
            if (e.via) continue;
            if (e.tipo == BARACCA && std::fabs(x - e.x) < 112 + r && std::fabs(y - e.y) < 90 + r) return true;
            if (e.tipo == CANCELLO && y - r < e.y + 110 && y + r > e.y - 140 && !(aperto && std::fabs(x - e.x) < 70)) return true;
        }
        return x < 40 || x > 1880;
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float tiri = NumDi(Liv(), "tiri", 2.6f) / (0.85f + 0.3f * regista.sfida);
        // ---- muoversi ----
        float v = NumDi(Gen(), "velocitaEroe", 270);
        Vector2 m{ p.x, p.y };
        float lm = Vector2Length(m);
        if (lm > 1) m = Vector2Scale(m, 1 / lm);
        if (lm > 0.2f) {
            float nx = px + m.x * v * dt, ny = py + m.y * v * dt;
            if (!Urta(nx, py, 24)) px = nx;
            if (!Urta(px, ny, 24)) py = ny;
            passo += dt * 8;
        }
        py = std::min(py, camY + 1080 - 60);
        if (p.mouseMosso || p.clic) mira = std::atan2(p.mouse.y - (py - camY), p.mouse.x - px);
        else if (lm > 0.2f) mira = std::atan2(m.y, m.x);
        float camPrima = camY;
        camY = std::max(-lung - 260, std::min(camY, py - 560));
        for (auto& q : part.v) q.p.y += camPrima - camY;
        // ---- entra nel cancello ----
        if (aperto && py < -lung + 40) {
            Punti(IntDi(Elem("nemici", CANCELLO), "punti", PUNTI_N[CANCELLO]), S(960, -lung - 60), Hex(0xffe066), 56);
            Completa(); return;
        }
        // ---- sparare ----
        tSparo -= dt; tBomba -= dt;
        if (p.fuoco && tSparo <= 0) {
            int n = 0; for (auto& q : colpi) if (!q.nemico) n++;
            if (n < 5) { tSparo = 0.12f; colpi.push_back({ px + std::cos(mira) * 50, py + std::sin(mira) * 50, std::cos(mira) * 1000, std::sin(mira) * 1000, false }); Suona("ro2_mitra"); }
        }
        if (p.bombaP && tBomba <= 0 && bombe_ > 0) {
            tBomba = 0.6f; bombe_--;
            float d = 340;
            if (p.mouseMosso || p.clic) d = Clamp(Vector2Distance(p.mouse, S(px, py)), 120.0f, 460.0f);
            float a = (p.mouseMosso || p.clic) ? mira : -PI_F / 2 + (lm > 0.2f ? std::atan2(m.y, m.x) + PI_F / 2 : 0) * 0.5f;
            bombe.push_back({ px, py, px + std::cos(a) * d, py + std::sin(a) * d, 0, 0.8f, false });
            Suona("ro2_lancio");
        }
        // ---- arrivano i soldati ----
        tSold -= dt;
        if (tSold <= 0 && camY > -lung + 500) {
            tSold = NumDi(Liv(), "soldati", 1.8f) * caso.F(0.6f, 1.4f);
            if (caso.P(0.08f)) {   // una moto taglia la strada
                Ent e; e.tipo = MOTO; e.stato = caso.P(0.5f) ? 1 : -1; e.x = e.stato > 0 ? -120.0f : 2040.0f; e.y = camY + caso.F(200, 520); e.vx = e.stato * 520.0f;
                if (!InAcqua(960, e.y, 60)) { ent.push_back(e); Suona("ro2_moto"); }
            } else {
                Ent e; e.tipo = caso.P(NumDi(Liv(), "lanciatori", 0.1f)) ? LANCIATORE : SOLDATO;
                int lato = caso.I(0, 3);
                e.x = lato == 0 ? -40.0f : lato == 1 ? 1960.0f : caso.F(100, 1820); e.y = lato < 2 ? camY + caso.F(150, 600) : camY - 60;
                e.tiro = caso.F(1.5f, 3);
                if ((!Urta(e.x, e.y, 26) || lato < 2) && !InAcqua(e.x, e.y, 30)) ent.push_back(e);
            }
        }
        // ---- l'assalto al cancello ----
        Ent* canc = nullptr; for (auto& e : ent) if (e.tipo == CANCELLO) canc = &e;
        if (canc && !assalto && py < canc->y + 900) {
            assalto = true; squadra = IntDi(Liv(), "squadraFinale", 8); canc->tiro = 0.5f;
            Scritta2("ESCONO DAL CANCELLO!", { 960, 420 }, Hex(0xff8a5a), 46, 1.4f); Scuoti(0.4f);
        }
        if (canc && assalto && !aperto) {
            canc->tiro -= dt;
            if (canc->tiro <= 0 && squadra > 0) {
                canc->tiro = 0.7f;
                Ent e; e.tipo = caso.P(0.25f) ? LANCIATORE : SOLDATO; e.x = canc->x + caso.F(-50, 50); e.y = canc->y + 150; e.stato = 3; e.tiro = caso.F(1, 2);
                ent.push_back(e); squadra--;
            }
            int vivi = 0; for (auto& e : ent) if (!e.via && e.stato == 3) vivi++;
            if (squadra == 0 && vivi == 0) { aperto = true; Scritta2("IL CANCELLO E' APERTO! ENTRA!", { 960, 420 }, Hex(0xffe14a), 46, 1.6f); Suona("ro2_grazie"); }
        }
        // ---- nemici e cose ----
        for (size_t i = 0; i < ent.size(); i++) {
            Ent& e = ent[i];
            if (e.via) continue;
            e.t += dt;
            float sy = e.y - camY;
            if (sy < -300 || sy > 1250) { if (e.stato != 2 && (e.tipo == SOLDATO || e.tipo == LANCIATORE || e.tipo == MOTO) && sy > 1250) e.via = true; continue; }
            float ve = vel * NumDi(Elem("nemici", e.tipo), "velocita", 100) / 100.0f;
            float dx = px - e.x, dy = py - e.y, d = std::max(1.0f, std::hypot(dx, dy));
            switch (e.tipo) {
            case SOLDATO: case LANCIATORE: {
                if (e.stato == 2) {   // guardia: cammina col prigioniero, spara se vicino
                    e.x += std::sin(e.t * 0.6f) * 60 * dt; e.h = std::atan2(dy, dx);
                    e.tiro -= dt;
                    if (e.tiro <= 0 && d < 700 && sy > 40) { e.tiro = tiri * 1.4f; float sp = 380 * vel; colpi.push_back({ e.x + dx / d * 40, e.y + dy / d * 40, dx / d * sp, dy / d * sp, true }); Suona("ro2_tiro"); }
                    break;
                }
                float stare = e.tipo == LANCIATORE ? 420.0f : 300.0f;
                Vector2 dir{ dx / d, dy / d };
                if (d < stare) dir = { -dir.x, -dir.y };
                if (std::fabs(d - stare) < 60) dir = { -dir.y * std::sin(e.t), dir.x * std::sin(e.t) };
                e.h = std::atan2(dy, dx);
                float nx = e.x + dir.x * 150 * ve * dt, ny = e.y + dir.y * 150 * ve * dt;
                if (!Urta(nx, e.y, 22) || e.x < 40 || e.x > 1880) e.x = nx;
                if (!Urta(e.x, ny, 22) || e.stato == 3) e.y = ny;
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 40 && sy < 1060 && e.x > 0 && e.x < 1920) {
                    e.tiro = tiri * caso.F(0.8f, 1.4f);
                    if (e.tipo == LANCIATORE && d < 650) { bombe.push_back({ e.x, e.y, px + caso.F(-40, 40), py + caso.F(-40, 40), 0, 1.0f, true }); Suona("ro2_lancio"); }
                    else if (e.tipo == SOLDATO) { float sp = 390 * vel; colpi.push_back({ e.x + dx / d * 40, e.y + dy / d * 40, dx / d * sp, dy / d * sp, true }); Suona("ro2_tiro"); }
                }
                if (d < 44) { Schianto(); return; }
                break;
            }
            case MOTO:
                e.x += e.vx * ve * dt;
                if (e.x < -200 || e.x > 2120) e.via = true;
                if (d < 70) { Schianto(); return; }
                break;
            case TRINCEA:   // la testa spunta, spara, si riabbassa
                e.tiro -= dt;
                if (e.tiro <= 0) {
                    if (e.stato == 0) { e.stato = 1; e.tiro = 1.1f; if (sy > 40 && sy < 1040 && d < 900) { for (int k = -1; k <= 1; k += 2) { float ox = e.x + k * 90, a = std::atan2(py - e.y, px - ox), sp = 380 * vel; colpi.push_back({ ox, e.y, std::cos(a) * sp, std::sin(a) * sp, true }); } Suona("ro2_tiro"); } }
                    else { e.stato = 0; e.tiro = tiri * caso.F(0.7f, 1.2f); }
                }
                break;
            case BARACCA:
                e.tiro -= dt;
                if (e.tiro <= 0 && sy > 40 && sy < 1000) {
                    e.tiro = tiri * 1.6f;
                    Ent s; s.tipo = SOLDATO; s.x = e.x; s.y = e.y + 120; s.tiro = caso.F(1, 2); ent.push_back(s);
                }
                break;
            case PRIGIONIERO: {
                bool guardato = e.legato >= 0 && e.legato < (int)ent.size() && !ent[e.legato].via && ent[e.legato].stato == 2;
                if (guardato) { e.x = ent[e.legato].x + 60; e.y = ent[e.legato].y + 10; e.h = PI_F / 2; }
                else {
                    e.legato = -1; e.stato = 1;
                    e.h = std::atan2(dy, dx);
                    float nx = e.x + dx / d * 260 * dt, ny = e.y + dy / d * 260 * dt;
                    if (!InAcqua(nx, ny, 20)) { e.x = nx; e.y = ny; }
                    if (d < 60) {
                        e.via = true; salvati++;
                        Punti(IntDi(Elem("nemici", PRIGIONIERO), "punti", PUNTI_N[PRIGIONIERO]), S(e.x, e.y - 60), Hex(0xffe066), 32);
                        Scritta2("GRAZIE, SERGENTE!", { px, py - camY - 110 }, Hex(0xa8f0ff), 32, 1.0f);
                        Suona("ro2_grazie");
                    }
                }
                break;
            }
            case CASSA:
                if (d < 60) { e.via = true; bombe_ += IntDi(Gen(), "bombeCassa", 4); Suona("ro2_cassa"); Punti(IntDi(Elem("nemici", CASSA), "punti", 100), S(e.x, e.y - 50), Hex(0xa8f0a0), 26); Scritta2("BOMBE!", { px, py - camY - 100 }, Hex(0xa8f0a0), 30, 0.7f); }
                break;
            case CANCELLO:
                if (!assalto || aperto) break;
                e.vx -= dt;
                if (e.vx <= 0 && sy > 0) {   // le due torri sparano
                    e.vx = tiri * 0.8f;
                    for (int s = -1; s <= 1; s += 2) { float ox = e.x + s * 240, oy = e.y + 10; float a = std::atan2(py - oy, px - ox), sp = 380 * vel; colpi.push_back({ ox + std::cos(a) * 40, oy + std::sin(a) * 40, std::cos(a) * sp, std::sin(a) * sp, true }); }
                    Suona("ro2_tiro");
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
            for (auto& o : ost) if (o.forma == 1 && std::hypot(c.x - o.x, c.y - o.y) < o.r) muro = true;
            for (auto& e : ent) if (!e.via && ((e.tipo == BARACCA && std::fabs(c.x - e.x) < 110 && std::fabs(c.y - e.y) < 90) || (e.tipo == CANCELLO && c.y < e.y + 100 && c.y > e.y - 140))) muro = true;
            if (muro) { c.via = true; part.Esplosione(S(c.x, c.y), Hex(0xe8d8a0), 5, 120, 3, 0.25f); continue; }
            if (c.nemico) { if (std::hypot(c.x - px, c.y - py) < 26) { c.via = true; Schianto(); return; } continue; }
            for (auto& e : ent) {
                if (e.via) continue;
                bool preso = false;
                if (e.tipo == SOLDATO || e.tipo == LANCIATORE || e.tipo == PRIGIONIERO) preso = std::hypot(c.x - e.x, c.y - e.y) < 30;
                else if (e.tipo == MOTO) preso = std::fabs(c.x - e.x) < 80 && std::fabs(c.y - e.y) < 40;
                else if (e.tipo == TRINCEA) preso = e.stato == 1 && std::fabs(c.x - e.x) < 150 && std::fabs(c.y - e.y) < 34;
                if (preso) {
                    c.via = true;
                    if (e.tipo == PRIGIONIERO) { if (e.legato >= 0) { c.via = false; continue; } e.via = true; part.Esplosione(S(e.x, e.y), Hex(0xffffff), 8, 160, 4, 0.4f); Suona("ro2_colpito"); break; }
                    Colpisci(e, false); break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        // ---- bombe a mano ----
        for (auto& b : bombe) {
            b.t += dt;
            if (b.t >= b.dur) { b.via = true; Esplodi(b.x1, b.y1, 100, b.nemico); if (InMorte()) break; }
        }
        bombe.erase(std::remove_if(bombe.begin(), bombe.end(), [](const Bomba& b) { return b.via; }), bombe.end());
        if (InMorte()) return;
        // i prigionieri restano legati al proprio indice: si cancella solo cio' che e' lontano e non serve piu'
        regista.Osserva(dt, px / 1920, (py - camY) / 1080, p.fuoco);
    }
    void Esplodi(float x, float y, float r, bool nemico) {
        part.Esplosione(S(x, y), Hex(0xffb04a), 28, 360, 8, 0.7f);
        part.Esplosione(S(x, y), Hex(0x6a5a4a), 14, 200, 10, 1.0f);
        Suona("ro2_scoppio"); Scuoti(0.25f);
        if (std::hypot(x - px, y - py) < r + 10 && !InMorte()) { Schianto(); return; }
        if (nemico) return;
        for (auto& e : ent) {
            if (e.via || e.tipo == CANCELLO || e.tipo == CASSA || e.tipo == PRIGIONIERO) continue;
            float rr = e.tipo == BARACCA ? 110.0f : e.tipo == TRINCEA ? 120.0f : 26.0f;
            if (std::hypot(x - e.x, y - e.y) < r + rr) Colpisci(e, true);
        }
    }
    void Colpisci(Ent& e, bool bomba) {
        if (e.tipo == BARACCA || e.tipo == TRINCEA) { if (!bomba && e.tipo == BARACCA) return; if (--e.vita > 0) { Suona("ro2_colpito"); return; } }
        e.via = true;
        Color col = ColoreDi(Elem("nemici", e.tipo), "colore", Hex(0xa87a4a));
        bool grosso = e.tipo == BARACCA || e.tipo == TRINCEA || e.tipo == MOTO;
        part.Esplosione(S(e.x, e.y), col, grosso ? 30 : 12, 300, 6, 0.6f);
        Suona(grosso ? "ro2_scoppio" : "ro2_colpito");
        Punti(IntDi(Elem("nemici", e.tipo), "punti", PUNTI_N[e.tipo]), S(e.x, e.y - 50), Hex(0xffe066), grosso ? 34.0f : 26.0f);
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione(S(px, py), Hex(0xd8342a), 16, 260, 6, 0.8f);
        Suona("ro2_colpito");
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        const Ent* canc = nullptr; for (auto& e : ent) if (e.tipo == CANCELLO) canc = &e;
        Vector2 meta{ 960 + std::sin(py * 0.002f) * 300, py - 300 };
        for (auto& f : fiumi) if (f.y < py + 60 && f.y > py - 700) { meta = { f.ponte, f.y - 120 }; if (std::fabs(px - f.ponte) > 40 && py > f.y + 90) meta = { f.ponte, f.y + 130 }; break; }
        if (canc && py < canc->y + 950) meta = aperto ? Vector2{ canc->x, canc->y - 80 } : Vector2{ canc->x + std::sin(tGioco * 0.8f) * 300, canc->y + 560 };
        for (auto& e : ent) if (!e.via && (e.tipo == CASSA || (e.tipo == PRIGIONIERO && e.legato < 0)) && std::fabs(e.y - py) < 400 && !InAcqua(e.x, e.y, 20)) { meta = { e.x, e.y }; break; }
        Vector2 dir = Vector2Normalize({ meta.x - px, meta.y - py });
        for (auto& c : colpi) if (c.nemico) {
            Vector2 rel{ px - c.x, py - c.y }; float d = Vector2Length(rel);
            if (d < 320 && Vector2DotProduct(rel, { c.vx, c.vy }) > 0) { Vector2 lat = Vector2Normalize({ -c.vy, c.vx }); if (Vector2DotProduct(lat, rel) < 0) lat = Vector2Negate(lat); float miss = std::fabs(Vector2DotProduct(lat, rel)); if (miss < 90) dir = Vector2Add(dir, Vector2Scale(lat, 3.0f * (1.2f - miss / 90))); }
        }
        for (auto& b : bombe) if (b.nemico && std::hypot(b.x1 - px, b.y1 - py) < 180) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ px - b.x1, py - b.y1 }), 3));
        for (auto& e : ent) if (!e.via && (e.tipo == SOLDATO || e.tipo == LANCIATORE) && std::hypot(e.x - px, e.y - py) < 150) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize({ px - e.x, py - e.y }), 1.5f));
        for (auto& e : ent) if (!e.via && e.tipo == MOTO && std::fabs(e.y - py) < 120 && (e.x - px) * e.vx < 0) dir.y += e.y > py ? -2.0f : 2.0f;
        fermo = Vector2Distance({ px, py }, ultimo) < 0.5f ? fermo + 1.0f / 60 : 0; ultimo = { px, py };
        if (viaPilota <= 0 && (Urta(px + dir.x * 40, py + dir.y * 40, 24) || fermo > 0.6f)) {
            static const Vector2 prove[6] = { { -1, -0.3f }, { 1, -0.3f }, { -1, 0.4f }, { 1, 0.4f }, { 0, 1 }, { 0, -1 } };
            int primo = ((int)(tGioco * 7)) % 2;
            scelta = { 0, 1 };
            for (int k = 0; k < 6; k++) { Vector2 v = Vector2Normalize(prove[k < 4 ? (k ^ primo) : k]); if (!Urta(px + v.x * 90, py + v.y * 90, 24)) { scelta = v; break; } }
            viaPilota = 0.8f; fermo = 0;
        }
        if (viaPilota > 0) { viaPilota -= 1.0f / 60; dir = scelta; }
        dir = Vector2Normalize(dir);
        p.x = dir.x; p.y = dir.y;
        // mira
        const Ent* b = nullptr; float best = 1e9f;
        for (auto& e : ent) {
            if (e.via || e.tipo == CASSA || e.tipo == CANCELLO || e.tipo == PRIGIONIERO) continue;
            if (e.tipo == TRINCEA && e.stato == 0) continue;
            float sy = e.y - camY; if (sy < 30 || sy > 1060) continue;
            float d = std::hypot(e.x - px, e.y - py) * (e.tipo == BARACCA ? 1.6f : 1.0f);
            if (d < best) { best = d; b = &e; }
        }
        if (b) {
            p.mouse = S(b->x, b->y); p.mouseMosso = true;
            float d = std::hypot(b->x - px, b->y - py);
            bool duro = b->tipo == BARACCA || b->tipo == TRINCEA;
            p.fuoco = p.fuocoP = b->tipo != BARACCA;
            if ((duro || b->tipo == LANCIATORE) && d > 130 && d < 460 && bombe_ > 0) p.bomba = p.bombaP = true;
        } else { p.mouse = S(px, py - 300); p.mouseMosso = true; }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color sab = ColoreDi(Liv(), "sabbia", Hex(0xd8b87a));
        if (!SfondoProprio()) {
            DrawRectangle(0, HUD, 1920, 1080 - HUD, sab);
            for (int i = 0; i < 140; i++) {
                float y = Avvolgi(Hash01(i * 3 + 1) * 1800 - camY, 1800) - 360, x = Hash01(i * 3 + 2) * 1920;
                if (y < HUD + 30) continue;
                DrawEllipse((int)x, (int)y, 50 + 70 * Hash01(i * 5), 16 + 16 * Hash01(i * 7), ConAlfa(Mescola(sab, i % 2 ? BLACK : WHITE, 0.12f), 0.45f));
            }
            // le pareti del canyon ai lati
            for (float sy = HUD; sy < 1100; sy += 20) {
                float wy = sy + camY, l = 40 + 30 * std::sin(wy * 0.004f) + 20 * std::sin(wy * 0.013f), r = 40 + 30 * std::sin(wy * 0.005f + 2);
                DrawRectangle(0, (int)sy, (int)l, 21, Mescola(sab, Hex(0x8a4a2a), 0.5f)); DrawRectangle((int)(1920 - r), (int)sy, (int)r + 1, 21, Mescola(sab, Hex(0x8a4a2a), 0.5f));
            }
            // fiumi e ponti
            for (auto& f : fiumi) {
                float sy = f.y - camY; if (sy < -100 || sy > 1180) continue;
                DrawRectangle(0, (int)(sy - 70), 1920, 140, Hex(0x3a8ad8));
                for (int k = 0; k < 24; k++) { float x = std::fmod(k * 97.0f + tempo * 60, 1920.0f); DrawLineEx({ x, sy - 40 + (k % 5) * 18 }, { x + 40, sy - 40 + (k % 5) * 18 }, 3, ConAlfa(WHITE, 0.35f)); }
                DrawRectangle(0, (int)(sy - 74), 1920, 8, Mescola(sab, BLACK, 0.2f)); DrawRectangle(0, (int)(sy + 66), 1920, 8, Mescola(sab, WHITE, 0.2f));
                DrawRectangle((int)(f.ponte - 110), (int)(sy - 84), 220, 168, Hex(0x8a5a2a));
                for (int k = 0; k < 8; k++) DrawRectangle((int)(f.ponte - 110), (int)(sy - 80 + k * 21), 220, 4, Hex(0x5a3a1a));
                DrawRectangle((int)(f.ponte - 118), (int)(sy - 84), 10, 168, Hex(0x5a3a1a)); DrawRectangle((int)(f.ponte + 108), (int)(sy - 84), 10, 168, Hex(0x5a3a1a));
            }
        }
        for (auto& o : ost) { float sy = o.y - camY; if (sy < -120 || sy > 1200) continue; if (o.forma == 1) arcade::Sprite(tSassi, o.x, sy, o.r / 50); }
        for (auto& e : ent) {
            float sy = e.y - camY; if (e.via || sy < -320 || sy > 1300) continue;
            if (DisegnaGrafica(Elem("nemici", e.tipo), { e.x, sy }, e.tipo == CANCELLO ? 300 : e.tipo == BARACCA ? 200 : 70, "corsa|fermo", tempo, false)) continue;
            int fr = ((int)(e.t * 6)) % 2;
            switch (e.tipo) {
            case SOLDATO: case LANCIATORE: arcade::Sprite(tSol[e.tipo == SOLDATO ? 0 : 1][fr], e.x, sy, 0.8f, e.h * RAD2DEG); break;
            case PRIGIONIERO:
                arcade::Sprite(tPrig[fr], e.x, sy, 0.8f, e.h * RAD2DEG);
                if (e.legato >= 0) Scritta("AIUTO!", e.x, sy - 64, 20, ConAlfa(Hex(0xffffff), 0.6f + 0.4f * std::sin(tempo * 6)), 0);
                break;
            case MOTO: arcade::Sprite(tMoto, e.x, sy, 0.8f, e.vx < 0 ? 180 : 0); break;
            case TRINCEA: {
                DrawTexturePro(tSacchi, { 0, 0, (float)tSacchi.width, (float)tSacchi.height }, { e.x - 160, sy + 8, 320, 60 }, { 0, 0 }, 0, WHITE);
                DrawRectangleRounded({ e.x - 150, sy - 26, 300, 40 }, 0.5f, 6, Mescola(ColoreDi(Elem("nemici", TRINCEA), "colore", Hex(0x8a7a5a)), BLACK, 0.4f));
                if (e.stato == 1) for (int k = -1; k <= 1; k += 2) arcade::Sprite(tSol[0][0], e.x + k * 90, sy - 8, 0.7f, std::atan2(py - e.y, px - e.x - k * 90) * RAD2DEG);
                break;
            }
            case BARACCA: arcade::Sprite(tBar, e.x, sy, 0.9f); if (e.vita < 2) { Bagliore(e.x - 40, sy - 30, 40, Hex(0xff8a3a, 160)); } break;
            case CASSA: arcade::Sprite(tCassa, e.x, sy, 0.7f); Bagliore(e.x, sy, 30 + 8 * std::sin(tempo * 6), Hex(0xa8f0a0, 90)); break;
            case CANCELLO: arcade::Sprite(tCanc[aperto ? 1 : 0], e.x, sy, 1.0f); break;
            }
        }
        if (!InMorte() && !EroeProprio({ px, py - camY }, 70, InFesta() ? "festa" : "corsa")) arcade::Sprite(tEroe[((int)passo) % 2], px, py - camY, 0.86f, mira * RAD2DEG);
        for (auto& c : colpi) { Vector2 q = S(c.x, c.y), d = Vector2Normalize({ c.vx, c.vy }); DrawLineEx({ q.x - d.x * 16, q.y - d.y * 16 }, q, 4, c.nemico ? Hex(0xff8a5a) : Hex(0xffe14a)); }
        for (auto& b : bombe) {
            float u = b.t / b.dur;
            Vector2 q = S(b.x0 + (b.x1 - b.x0) * u, b.y0 + (b.y1 - b.y0) * u);
            float alto = std::sin(u * PI_F) * 90;
            DrawEllipse((int)q.x, (int)q.y, 10, 5, ConAlfa(BLACK, 0.3f));
            DrawCircleV({ q.x, q.y - alto }, 10, Hex(0x3a4a2a)); DrawCircleV({ q.x - 3, q.y - alto - 3 }, 3, Hex(0xffffff, 120));
        }
        for (auto& o : ost) { if (o.forma != 0) continue; float sy = o.y - camY; if (sy < -140 || sy > 1220) continue; arcade::Sprite(tChioma[o.seme % 3], o.x, sy, o.r / 64); }
    }
    void HudExtra() override {
        Scritta("BOMBE", 430, 24, 22, Hex(0xa8f0a0), -1);
        for (int i = 0; i < std::min(bombe_, 12); i++) { DrawCircleV({ 440.0f + i * 20, 60 }, 8, Hex(0x5a7a3a)); DrawCircleV({ 437.0f + i * 20, 57 }, 2, WHITE); }
        if (bombe_ > 12) Scritta("+" + std::to_string(bombe_ - 12), 690, 48, 22, WHITE, -1);
        float fatto = Clamp(-py / std::max(1.0f, lung), 0.0f, 1.0f);
        Scritta("CANCELLO", 1260, 24, 22, Hex(0xffd23a), -1);
        DrawRectangleRounded({ 1260, 50, 240, 20 }, 0.5f, 6, Hex(0x2a2a1a));
        DrawRectangleRounded({ 1260, 50, 240 * fatto, 20 }, 0.5f, 6, Hex(0xffb04a));
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tEroe[0], x, y, 0.28f * s, -90); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaRoccia() { return std::unique_ptr<GiocoArcade>(new Roccia()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaRoccia() { return sala::CreaRoccia(); }
}  // namespace arcade
