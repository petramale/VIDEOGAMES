// FRECCIA D'ARGENTO - sparatutto verticale con due armi, una per l'aria e una per il suolo (genere del mirino per le bombe, 1983).
// Gioco originale di Mario Petramale - Elvantis.
//
// La Freccia d'Argento vola sopra le terre del Regno di Ossidiana: boschi, fiumi, strade e grandi disegni nella sabbia.
// Il laser colpisce chi vola (Anelli che scartano, Trottole che inseguono, Picchi in picchiata); le bombe cadono sul
// mirino davanti alla nave e spaccano torrette, carri e cupole. Qualche bomba scopre gli Obelischi nascosti.
// In fondo a ogni terra galleggia la Fortezza Ottagonale: si abbattono i cannoni e poi si bombarda il nucleo.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { ANELLO, TROTTOLA, PICCHIO, TORRETTA, CARRO, CUPOLA, OBELISCO, FORTEZZA, NTIPI };
const char* NOMI_N[NTIPI] = { "Anello", "Trottola", "Picchio", "Torretta", "Carro", "Cupola radar", "Obelisco nascosto", "Fortezza Ottagonale" };
const char* COL_N[NTIPI] = { "#c8c8d8", "#d84a4a", "#5a8ad8", "#8a8a9a", "#7a8a5a", "#e8e0c8", "#ffd23a", "#5a5a7a" };
const int PUNTI_N[NTIPI] = { 50, 100, 150, 200, 300, 400, 2000, 6000 };
constexpr float MIRA = 300, VOLO_BOMBA = 0.45f;

struct Nem { int tipo; float x, y, vx = 0, vy = 0, t = 0, tiro = 2; int vita = 1, stato = 0; bool via = false; };   // a terra: y nel mondo; in volo: y sullo schermo
struct Colpo { float x, y, vx, vy; bool nemico; bool via = false; };
struct Bomba { float x, y0, y1, t = 0; };   // y1 = punto nel mondo dove cade

class Freccia : public Sala {
public:
    const char* Nome() const override { return "freccia"; }
    std::string Titolo() const override { return "Freccia d'Argento"; }
    std::string NomeEroe() const override { return "Freccia"; }
    const char* Missione() const override { return "Attraversa il Regno di Ossidiana e bombarda il nucleo della Fortezza!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta / mouse: muovi la Freccia d'Argento",
                 "Spazio / A / clic: laser contro chi vola",
                 "Z / X / B / clic destro: bomba sul mirino davanti alla nave (torrette, carri, cupole, la Fortezza)",
                 "Il mirino diventa rosso sopra un bersaglio a terra. Qualche bomba scopre un Obelisco nascosto!" };
    }
    json GeneralePredefinito() const override {
        return { { "scafo", "#e8eef5" }, { "ali", "#5a8ad8" }, { "vetro", "#5af0ff" }, { "velocitaEroe", 520 }, { "obelischi", 3 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scafo", "Colore dello scafo"), Cn("ali", "Colore delle ali"), Cn("vetro", "Colore del vetro"),
                             N("velocitaEroe", "Velocita' della nave", 200, 1000, 10), N("obelischi", "Obelischi nascosti per terra", 0, 20, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Le Foreste del Nord", "Il Fiume d'Argento", "Le Strade di Pietra", "I Disegni nella Sabbia",
                                "Le Paludi Verdi", "Il Deserto Rosso", "Le Montagne di Ossidiana", "Il Cuore del Regno" };
        const char* terre[8] = { "#5a9a4a", "#6aa85a", "#8a9a6a", "#d8b87a", "#4a7a5a", "#c87a4a", "#5a5a6a", "#3a3a5a" };
        const char* boschi[8] = { "#2a6a2a", "#3a7a3a", "#4a7a3a", "#8a8a4a", "#2a5a3a", "#8a4a2a", "#3a4a3a", "#2a2a4a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "lunghezza", 7000 + 600 * k }, { "scorrimento", 110 + 6 * k }, { "aria", std::max(0.6, 1.6 - 0.12 * k) },
                          { "terra", std::max(180, 380 - 25 * k) }, { "tiri", std::max(1.1, 3.0 - 0.22 * k) }, { "colpiFortezza", 4 + k },
                          { "suolo", terre[k] }, { "boschi", boschi[k] }, { "velocita", 1.0 + 0.04 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lunghezza", "Lunghezza della terra (pixel)", 2000, 40000, 100), N("scorrimento", "Velocita' di scorrimento", 40, 400, 5),
                             N("aria", "Secondi fra i nemici in volo", 0.2, 6, 0.1, "%.1f"), N("terra", "Pixel fra i bersagli a terra", 80, 1500, 10),
                             N("tiri", "Secondi fra i tiri nemici", 0.4, 8, 0.1, "%.1f"), N("colpiFortezza", "Bombe per il nucleo della Fortezza", 1, 40, 1),
                             Cn("suolo", "Colore del suolo"), Cn("boschi", "Colore dei boschi") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "In volo: Anelli, Trottole, Picchi. A terra: Torrette, Carri, Cupole, Obelischi nascosti e la Fortezza Ottagonale.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 50000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "fr_laser", "Laser" }, { "fr_bomba", "Bomba sganciata" }, { "fr_boom", "Bomba a terra" }, { "fr_scoppio", "Nemico in volo abbattuto" },
                 { "fr_tiro", "Tiro nemico" }, { "fr_segreto", "Obelisco scoperto" }, { "fr_fortezza", "Arriva la Fortezza" }, { "fr_nucleo", "Nucleo distrutto" } };
    }
    void CreaSuoni() override {
        CreaSuono("fr_laser", 0.1f, [](float t) { return 0.12f * Onda(2, (2400 - 9000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("fr_bomba", 0.45f, [](float t) { return 0.1f * Onda(0, (1400 - 1800 * t) * t) * Inviluppo(t, 0, 0.45f, 1.2f); });
        CreaSuono("fr_boom", 0.5f, [](float t) { return 0.32f * Rumore() * Inviluppo(t, 0, 0.5f, 2) + 0.14f * Onda(0, (100 - 60 * t) * t) * Inviluppo(t, 0, 0.4f, 1.4f); });
        CreaSuono("fr_scoppio", 0.3f, [](float t) { return 0.24f * Rumore() * Inviluppo(t, 0, 0.3f, 2.2f) + 0.08f * Onda(1, (500 - 600 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("fr_tiro", 0.12f, [](float t) { return 0.08f * Onda(2, (800 - 2000 * t) * t) * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("fr_segreto", 0.9f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 1319 }; int n = std::min(4, (int)(t * 7)); return 0.16f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.9f, 1.2f); });
        CreaSuono("fr_fortezza", 1.6f, [](float t) { return 0.14f * Onda(1, (110 + 20 * std::sin(t * 12)) * t) * Inviluppo(t, 0, 1.6f, 1.1f); });
        CreaSuono("fr_nucleo", 2.0f, [](float t) { return 0.42f * Rumore() * Inviluppo(t, 0, 2.0f, 1.4f) + 0.2f * Onda(0, (80 - 40 * t) * t) * Inviluppo(t, 0, 1.8f, 1.2f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Freccia - Decollo", 136, 8, "E5:2 G5:1 B5:1 A5:2 G5:1 E5:1 D5:2 E5:1 G5:1 A5:4 B5:1 A5:1 G5:1 E5:1 D5:1 E5:1 G5:1 D5:1 E5:4",
                    "E3:2 C3:2 D3:2 A2:2 E3:2 C3:2 D3:2 E3:2", "E1:1 E2:1 C1:1 C2:1 D1:1 D2:1 A0:1 A1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Freccia - Sopra i boschi", 122, 8, "B4:1 E5:1 F#5:1 G5:2 F#5:1 E5:1 D5:1 E5:2 B4:2 C5:1 E5:1 G5:1 A5:1 B5:2 A5:1 G5:1 F#5:1 D5:1 E5:4",
                    "E3:2 G3:2 D3:2 B2:2 C3:2 G3:2 D3:2 E3:2", "E1:1 G1:1 D1:1 B0:1 C1:1 G1:1 D1:1 E1:1", "K..hS..hK.KhS..h"),
            Componi("Freccia - Nella sabbia", 150, 8, "D5:1 F5:1 A5:1 D6:1 C6:1 A5:1 F5:1 A5:1 Bb5:1 G5:1 E5:1 G5:1 A5:2 E5:2 F5:1 G5:1 A5:1 C6:1 Bb5:1 G5:1 E5:1 C#5:1 D5:4",
                    "D3:1 F3:1 F3:1 A3:1 G2:1 Bb2:1 A2:1 C#3:1", "D1:1 D2:1 F1:1 F2:1 G0:1 G1:1 A0:1 A1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Freccia - La Fortezza", 172, 8, "C5:1 C5:1 G5:1 C5:1 Eb5:1 F5:1 G5:1 Bb5:1 Ab5:1 G5:1 F5:1 Eb5:1 D5:2 G4:2 C5:1 D5:1 Eb5:1 F5:1 G5:1 Ab5:1 B5:1 D6:1 C6:4",
                    "C3:1 Eb3:1 Ab2:1 C3:1 F2:1 Ab2:1 G2:1 B2:1", "C1:1 C2:1 Ab0:1 Ab1:1 F0:1 F1:1 G0:1 G1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Nem> aria, terra;
    std::vector<Colpo> colpi;
    std::vector<Bomba> bombe;
    std::vector<Vector2> segreti;   // obelischi nascosti (mondo)
    float camY = 0, px = 960, py = 860, tSparo = 0, tAria = 2, lung = 7000;
    bool fortezzaFuori = false;
    Texture2D tNave{}, tNem[NTIPI][2]{}; Girevole gAlb[3], gCannone, gCupola, gObelisco; Corazzato gCarro;
    std::string firma;

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xe8eef5))), al = Esa(ColoreDi(Gen(), "ali", Hex(0x5a8ad8))), ve = Esa(ColoreDi(Gen(), "vetro", Hex(0x5af0ff)));
        std::string bo = Esa(ColoreDi(Liv(), "boschi", Hex(0x2a6a2a)));
        std::string f = sc + al + ve + bo;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xc8c8d8)));
        if (f == firma && tNave.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xc8c8d8))); };
        Libera(tNave); tNave = mezzi::Quadro(192, 192, mezzi::CUNEO, { HexS(sc), HexS(al), HexS(ve) }, 90, 90, 0.95f, 180);      // dall'alto, muso in su
        for (int fr = 0; fr < 2; fr++) {
            Libera(tNem[ANELLO][fr]); tNem[ANELLO][fr] = mezzi::Quadro(128, 128, mezzi::ANELLO, { HexS(C(ANELLO)), fr ? Hex(0xff5a5a) : Hex(0x5af0ff), Hex(0x5af0ff) }, 30.0f * fr, 62);
            Libera(tNem[TROTTOLA][fr]); tNem[TROTTOLA][fr] = mezzi::Quadro(128, 128, mezzi::GIRANDOLA, { HexS(C(TROTTOLA)), Hex(0xf0e0c0), Hex(0xffd23a) }, 20.0f * fr, 90);
            Libera(tNem[PICCHIO][fr]); tNem[PICCHIO][fr] = mezzi::Quadro(128, 128, mezzi::CACCIA_STELLARE, { HexS(C(PICCHIO)), HexS(sh(C(PICCHIO), 0.3f)), fr ? Hex(0xffd23a) : WHITE }, 90, 90);
            Libera(tNem[FORTEZZA][fr]); tNem[FORTEZZA][fr] = Dipinto(560, 560, [&](K& c) { PosaMezzo(c, mezzi::STAZIONE, C(FORTEZZA), "#ffd23a", fr ? "#ff5a3a" : "#ff8a3a", 280, 280, 540, 0, 90); Alone(c, 280, 280, 60, fr ? "#ff5a3a" : "#ff8a3a", 0.7f); });
        }
        mezzi::Tinte t; t.corpo = HexS(C(TORRETTA)); t.ali = Hex(0xffd23a); gCannone.Mezzo(mezzi::CANNONE, t, 24, 1.3f, 0.2f, 192); t.corpo = HexS(C(CUPOLA)); t.ali = Hex(0xd8dce4); gCupola.Mezzo(mezzi::ANTENNA, t, 16, 1.25f, 0, 192);
        t.corpo = HexS(C(OBELISCO)); t.ali = Hex(0xf0c850); t.vetro = Hex(0xffa040); gObelisco.Mezzo(mezzi::OBELISCO, t, 1, 1.05f, 0.9f, 256); gCarro.Crea(HexS(C(CARRO)));
        t = mezzi::Tinte(); t.corpo = HexS(bo); for (int i = 0; i < 3; i++) gAlb[i].Mezzo(i == 1 ? mezzi::PINO : mezzi::QUERCIA, t, 1, 1.35f, 0.95f, 256, i == 2 ? 66.0f : 56.0f);
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 34);
        lung = NumDi(Liv(), "lunghezza", 7000);
        terra.clear(); aria.clear(); colpi.clear(); bombe.clear(); segreti.clear();
        float passo = NumDi(Liv(), "terra", 380);
        for (float y = -900; y > -lung + 600; y -= passo * r.F(0.6f, 1.4f)) {
            Nem n; n.y = y; n.x = r.F(160, 1760);
            float u = r.F();
            n.tipo = u < 0.5f ? TORRETTA : u < 0.75f ? CUPOLA : CARRO;
            if (n.tipo == CARRO) { n.x = Strada(y); n.vy = 40; }
            n.tiro = r.F(1, 3);
            terra.push_back(n);
        }
        int ns = IntDi(Gen(), "obelischi", 3);
        for (int i = 0; i < ns; i++) segreti.push_back({ r.F(300, 1620), -1200 - (lung - 2000) * (i + r.F(0.2f, 0.8f)) / std::max(1, ns) });
        fortezzaFuori = false;
        camY = 0;
        Rinasci();
    }
    float Strada(float y) const { return 960 + 560 * std::sin(y * 0.0007f + livello) + 120 * std::sin(y * 0.0023f); }
    void Rinasci() override {
        px = 960; py = 860; colpi.clear(); bombe.clear(); aria.clear();
        if (!fortezzaFuori && camY < -lung + 1400) camY = -lung + 1400;   // si riparte poco prima della Fortezza
        tAria = 2;
    }
    void StatoExtra(json& j) const override { (void)j; }

    Vector2 Mirino() const { return { px, py - MIRA }; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float tiri = NumDi(Liv(), "tiri", 2.6f) / (0.85f + 0.3f * regista.sfida);
        // ---- scorrimento: si ferma sulla Fortezza ----
        float scorr = NumDi(Liv(), "scorrimento", 110);
        float camPrima = camY;
        if (camY > -lung) camY = std::max(-lung, camY - scorr * dt);
        for (auto& q : part.v) q.p.y += camPrima - camY;
        if (!fortezzaFuori && camY <= -lung + 900) {
            fortezzaFuori = true;
            Nem f; f.tipo = FORTEZZA; f.x = 960; f.y = -lung + 400; f.vita = std::max(1, IntDi(Liv(), "colpiFortezza", 4)); f.stato = 4; f.tiro = 2; terra.push_back(f);
            for (int i = 0; i < 4; i++) { Nem t; t.tipo = TORRETTA; t.x = 960 + std::cos(i * PI_F / 2 + PI_F / 4) * 170; t.y = -lung + 400 + std::sin(i * PI_F / 2 + PI_F / 4) * 170; t.stato = 9; t.tiro = 1 + i * 0.4f; terra.push_back(t); }
            Suona("fr_fortezza"); Scritta2("LA FORTEZZA OTTAGONALE!", { 960, 330 }, Hex(0xff7a5a), 50, 2.0f);
        }
        // ---- la nave ----
        float ve = NumDi(Gen(), "velocitaEroe", 520);
        if (p.mouseMosso || p.clic) { Vector2 d{ p.mouse.x - px, p.mouse.y - py }; float l = Vector2Length(d); if (l > 4) { float s = std::min(l, ve * dt); px += d.x / l * s; py += d.y / l * s; } }
        else { px += p.x * ve * dt; py += p.y * ve * dt; }
        px = Clamp(px, 60.0f, 1860.0f); py = Clamp(py, HUD + 380.0f, 1030.0f);
        // ---- armi ----
        tSparo -= dt;
        int miei = 0; for (auto& c : colpi) if (!c.nemico) miei++;
        if (p.fuoco && tSparo <= 0 && miei < 6) { tSparo = 0.11f; colpi.push_back({ px - 14, py - 60, 0, -1500, false }); colpi.push_back({ px + 14, py - 60, 0, -1500, false }); Suona("fr_laser"); }
        if (p.bombaP && bombe.empty()) { bombe.push_back({ px, py - 40, py - MIRA + camY + scorr * VOLO_BOMBA * 0, 0 }); bombe.back().y1 = Mirino().y + camY; Suona("fr_bomba"); }
        // ---- bombe ----
        for (auto& b : bombe) {
            b.t += dt;
            if (b.t >= VOLO_BOMBA) {
                float wy = b.y1, x = b.x;
                part.Esplosione({ x, wy - camY }, Hex(0xffb04a), 22, 260, 7, 0.6f);
                part.Esplosione({ x, wy - camY }, Hex(0x5a4a3a), 10, 140, 9, 0.8f);
                Suona("fr_boom");
                bool preso = false;
                for (auto& n : terra) {
                    if (n.via) continue;
                    float r = n.tipo == FORTEZZA ? 70.0f : n.tipo == CARRO ? 70.0f : 60.0f;
                    if (std::hypot(n.x - x, n.y - wy) < r) {
                        if (n.tipo == FORTEZZA) {
                            bool cannoni = false; for (auto& t : terra) if (!t.via && t.stato == 9) cannoni = true;
                            if (cannoni) { Scritta2("PRIMA I CANNONI!", { x, wy - camY - 60 }, Hex(0xff7a7a), 30, 0.8f); continue; }
                            if (--n.vita > 0) { Suona("fr_boom"); preso = true; continue; }
                        }
                        Colpisci(n, true); preso = true;
                    }
                }
                for (auto& s : segreti) if (!preso && s.y < 1e8f && std::hypot(s.x - x, s.y - wy) < 160) {
                    Nem o; o.tipo = OBELISCO; o.x = s.x; o.y = s.y; o.vita = 1; terra.push_back(o); s.y = 1e9f;
                    Suona("fr_segreto"); Scritta2("UN OBELISCO NASCOSTO!", { o.x, o.y - camY - 120 }, Hex(0xffe14a), 34, 1.2f);
                    Punti(IntDi(Elem("nemici", OBELISCO), "punti", PUNTI_N[OBELISCO]), { o.x, o.y - camY - 60 }, Hex(0xffe066), 40);
                }
                b.t = 99;
            }
        }
        bombe.erase(std::remove_if(bombe.begin(), bombe.end(), [](const Bomba& b) { return b.t >= 99; }), bombe.end());
        for (auto& n : terra) if (n.tipo == FORTEZZA && n.via && fortezzaFuori) { Completa(); return; }
        // ---- a terra ----
        for (auto& n : terra) {
            if (n.via) continue;
            n.t += dt;
            float sy = n.y - camY;
            if (sy > 1250) { n.via = true; continue; }
            if (sy < -200) continue;
            if (n.tipo == CARRO) { n.y += n.vy * vel * dt; n.x += (Strada(n.y) - n.x) * std::min(1.0f, dt * 2); }
            if (n.tipo == TORRETTA || n.tipo == CARRO || n.tipo == FORTEZZA) {
                n.tiro -= dt;
                if (n.tiro <= 0 && sy > HUD && sy < py - 120) {
                    n.tiro = tiri * (n.tipo == FORTEZZA ? 0.5f : 1.0f) * caso.F(0.8f, 1.3f);
                    float dx = px - n.x, dy = py - sy, d = std::max(1.0f, std::hypot(dx, dy)), sp = 330 * vel;
                    colpi.push_back({ n.x, sy, dx / d * sp, dy / d * sp, true }); Suona("fr_tiro");
                }
            }
        }
        // ---- in volo ----
        tAria -= dt;
        if (tAria <= 0 && camY > -lung + 400) {
            tAria = NumDi(Liv(), "aria", 1.6f) * caso.F(0.6f, 1.4f) / (0.85f + 0.3f * regista.sfida);
            int tipo = caso.P(0.5f) ? ANELLO : caso.P(0.5f) ? TROTTOLA : PICCHIO;
            int n = tipo == ANELLO ? caso.I(3, 5) : tipo == PICCHIO ? caso.I(1, 3) : 1;
            float x0 = caso.F(200, 1720);
            for (int i = 0; i < n; i++) { Nem a; a.tipo = tipo; a.x = x0 + (i - n / 2) * 110; a.y = HUD - 60 - i * 70; a.vy = tipo == PICCHIO ? 560 : 300; a.tiro = caso.F(0.6f, 2); aria.push_back(a); }
        }
        for (auto& a : aria) {
            if (a.via) continue;
            float v = vel * NumDi(Elem("nemici", a.tipo), "velocita", 100) / 100.0f;
            a.t += dt;
            switch (a.tipo) {
            case ANELLO:   // scende, scarta se allineato, poi risale
                if (a.stato == 0) { a.y += a.vy * v * dt; if (std::fabs(a.x - px) < 80) a.x += (a.x < px ? -1 : 1) * 380 * v * dt; if (a.y > py - 320 || a.t > 2.2f) a.stato = 1; }
                else { a.y -= 380 * v * dt; a.x += std::sin(a.t * 4) * 200 * dt; }
                break;
            case TROTTOLA: { float dx = px - a.x, dy = py - a.y, d = std::max(1.0f, std::hypot(dx, dy)); a.vx += dx / d * 600 * dt; a.vy += dy / d * 600 * dt; float s = std::hypot(a.vx, a.vy), m = 330 * v; if (s > m) { a.vx *= m / s; a.vy *= m / s; } a.x += a.vx * dt; a.y += a.vy * dt; if (a.t > 7) a.stato = 1; if (a.stato) a.y -= 600 * dt; break; }
            default: a.y += a.vy * v * dt; break;
            }
            a.tiro -= dt;
            if (a.tiro <= 0 && a.y > HUD && a.y < py - 150 && a.tipo != TROTTOLA) { a.tiro = tiri * 1.4f; float dx = px - a.x, dy = py - a.y, d = std::max(1.0f, std::hypot(dx, dy)), sp = 360 * vel; colpi.push_back({ a.x, a.y, dx / d * sp, dy / d * sp, true }); Suona("fr_tiro"); }
            if (a.y > 1200 || a.y < HUD - 400 || a.x < -200 || a.x > 2120) { a.via = true; continue; }
            if (std::hypot(a.x - px, a.y - py) < 56) { Schianto(); return; }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.x += c.vx * dt; c.y += c.vy * dt;
            if (c.y < HUD - 40 || c.y > 1120 || c.x < -40 || c.x > 1960) { c.via = true; continue; }
            if (c.nemico) { if (std::hypot(c.x - px, c.y - py) < 26) { c.via = true; Schianto(); return; } continue; }
            for (auto& a : aria) if (!a.via && std::hypot(a.x - c.x, a.y - c.y) < 50) { c.via = true; Colpisci(a, false); break; }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        aria.erase(std::remove_if(aria.begin(), aria.end(), [](const Nem& n) { return n.via; }), aria.end());
        terra.erase(std::remove_if(terra.begin(), terra.end(), [](const Nem& n) { return n.via && n.tipo != FORTEZZA; }), terra.end());
        regista.Osserva(dt, px / 1920, py / 1080, p.fuoco);
    }
    void Colpisci(Nem& n, bool aTerra) {
        n.via = true;
        Color col = ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0xc8c8d8));
        Vector2 q{ n.x, aTerra ? n.y - camY : n.y };
        part.Esplosione(q, col, n.tipo == FORTEZZA ? 90 : 20, n.tipo == FORTEZZA ? 800.0f : 300.0f, 7, 0.7f);
        if (!aTerra) Suona("fr_scoppio");
        if (n.tipo == FORTEZZA) { Suona("fr_nucleo"); Scuoti(1.3f); }
        Punti(IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]), { q.x, q.y - 50 }, Hex(0xffe066), n.tipo == FORTEZZA ? 60.0f : 28.0f);
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione({ px, py }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ px, py }, ColoreDi(Gen(), "ali", Hex(0x5a8ad8)), 30, 400, 7, 1.0f);
        Suona("fr_scoppio");
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float scorr = NumDi(Liv(), "scorrimento", 110);
        float vx = 960, vy = 860;
        // bersaglio a terra davanti: allineati per la bomba
        const Nem* g = nullptr; float best = 1e9f;
        bool cannoni = false; for (auto& t : terra) if (!t.via && t.stato == 9) cannoni = true;
        for (auto& n : terra) {
            if (n.via || n.tipo == OBELISCO) continue;
            if (n.tipo == FORTEZZA && cannoni) continue;
            float sy = n.y - camY;
            if (sy < HUD + 40 || sy > 800) continue;
            float d = std::fabs(n.x - px) + std::fabs(sy - 420) * 0.5f;
            if (d < best) { best = d; g = &n; }
        }
        if (g) {
            float sy = g->y - camY + (g->tipo == CARRO ? g->vy * VOLO_BOMBA : 0) + scorr * VOLO_BOMBA * (camY > -lung ? 1 : 0);
            vx = g->x; vy = Clamp(sy + MIRA, HUD + 380.0f, 1030.0f);
            if (std::fabs(g->x - px) < 40 && std::fabs(sy - (py - MIRA)) < 50) p.bomba = p.bombaP = true;
        } else {
            const Nem* a0 = nullptr; float b2 = 1e9f;
            for (auto& a : aria) { float d = std::fabs(a.x - px); if (a.y < py && d < b2) { b2 = d; a0 = &a; } }
            if (a0) vx = a0->x;
        }
        // schiva
        Vector2 dir{ vx - px, vy - py };
        float l = Vector2Length(dir); dir = l > 1 ? Vector2Scale(dir, 1 / l) : Vector2{ 0, 0 };
        if (l < 10) dir = { 0, 0 };
        for (auto& c : colpi) if (c.nemico) {
            Vector2 rel{ px - c.x, py - c.y }; float d = Vector2Length(rel);
            if (d < 360 && Vector2DotProduct(rel, { c.vx, c.vy }) > 0) { Vector2 lat = Vector2Normalize({ -c.vy, c.vx }); if (Vector2DotProduct(lat, rel) < 0) lat = Vector2Negate(lat); float miss = std::fabs(Vector2DotProduct(lat, rel)); if (miss < 130) dir = Vector2Add(dir, Vector2Scale(lat, 4.0f * (1.2f - miss / 130) * (1.4f - d / 360))); }
        }
        for (auto& a : aria) { Vector2 rel{ px - a.x, py - a.y }; float d = Vector2Length(rel); if (d < (a.tipo == TROTTOLA ? 320.0f : 220.0f)) dir = Vector2Add(dir, Vector2Scale(Vector2Normalize(rel), 3.0f)); }
        if (px < 220) dir.x += (220 - px) / 80; if (px > 1700) dir.x -= (px - 1700) / 80;
        if (py > 960) dir.y -= (py - 960) / 50;
        float L = Vector2Length(dir); if (L > 1) dir = Vector2Scale(dir, 1 / L);
        p.x = dir.x; p.y = dir.y;
        p.fuoco = p.fuocoP = true;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color suolo = ColoreDi(Liv(), "suolo", Hex(0x5a9a4a));
        if (!SfondoProprio()) {
            float verde = std::max(0.0f, std::min(1.0f, (suolo.g - 0.5f * suolo.r - 0.5f * suolo.b) / 40.0f)); bool prato = verde > 0.5f;
            Suolo(prato ? materia::PRATO : materia::SABBIA, suolo, 0, camY, prato ? 0.7f : 0.9f, (unsigned)livello + 31, 0.7f);
            const float T = 180;
            int r0 = (int)std::floor((camY + HUD) / T) - 1, r1 = (int)std::floor((camY + 1080) / T) + 1;
            // il fiume, dove c'e'
            auto Letto = [&](float wy) { return 960 + 700 * std::sin(wy / T * 0.08f + livello * 2); };
            for (int r = r0; r <= r1; r++) if (std::sin(r * 0.05f + livello) > 0.2f) {
                float y0 = std::max(HUD, r * T - camY), y1 = std::min(1080.0f, (r + 1) * T - camY); if (y1 <= y0) continue;
                Nastro(materia::TERRA, Mescola(suolo, Hex(0x8a6a44), 0.65f), Letto, 108, y0, y1, camY, 40); Nastro(materia::ONDE, Mescola(Hex(0x3a86c0), suolo, 0.12f), Letto, 86, y0, y1, camY, 14, 1, -tempo * 30);
            }
            // campi coltivati visti dall'alto e disegni antichi
            for (int r = r0; r <= r1; r++) {
                float sy = r * T - camY;
                if (Hash01((unsigned)(r * 7 + livello * 131)) > 0.9f) {
                    float cx = 300 + 1300 * Hash01((unsigned)(r * 11 + 5)), cy = sy + 90;
                    Color l = ConAlfa(Mescola(suolo, WHITE, 0.55f), 0.55f), o = ConAlfa(BLACK, 0.18f);
                    for (int s = 0; s < 2; s++) { float d = s ? 0.0f : 4.0f; Color q = s ? l : o; for (int i = 0; i < 6; i++) { float an = i * PI_F / 3; DrawLineEx({ cx + d, cy + d }, { cx + d + std::cos(an) * 140, cy + d + std::sin(an) * 140 }, 7, q); } DrawRing({ cx + d, cy + d }, 136, 143, 0, 360, 48, q); DrawRing({ cx + d, cy + d }, 66, 73, 0, 360, 36, q); }
                }
            }
            // la strada
            Nastro(materia::ASFALTO, Mescola(suolo, Hex(0x77716a), 0.9f), [&](float y) { return Strada(y); }, 46, HUD, 1080, camY, 9, 0.8f);
            for (float wy = std::floor((camY + HUD) / 60) * 60; wy < camY + 1080; wy += 60) { float a = wy - camY, b = a + 26; if (a > HUD) DrawLineEx({ Strada(wy), a }, { Strada(wy + 26), b }, 5, Hex(0xe8e4d0, 190)); }
            // boschi
            for (int r = r0; r <= r1; r++) for (int k = 0; k < 4; k++) {
                unsigned h = (unsigned)(r * 4 + k + 1000);
                if (Hash01(h * 3) < 0.45f) continue;
                float x = Hash01(h * 3 + 1) * 1920, y = r * T + Hash01(h * 3 + 2) * T - camY;
                if (std::fabs(x - Strada(r * T)) < 120) continue;
                for (int q = 0; q < 3; q++) { float s = (50 + 26 * Hash01(h * 5 + q)) * (q ? 0.75f : 1), ax = x + (q ? (q * 2 - 3) * 44.0f : 0), ay = y + (q ? 10 + 20 * Hash01(h * 5 + q + 7) : 0); OmbraATerra(ax + 16, ay + 10, s * 0.85f, s * 0.6f, 0.65f); gAlb[(h + q) % 3].Disegna(ax, ay + s * 0.45f, s, 0); }
            }
        }
        // a terra
        for (auto& n : terra) {
            if (n.via || n.stato == 9) continue;
            float sy = n.y - camY; if (sy < -300 || sy > 1300) continue;
            int fr = ((int)(tempo * 4 + n.x)) % 2;
            if (DisegnaGrafica(Elem("nemici", n.tipo), { n.x, sy }, n.tipo == FORTEZZA ? 480 : 90, "fermo", tempo, false)) continue;
            switch (n.tipo) {
            case TORRETTA: OmbraATerra(n.x + 8, sy + 10, 50, 32, 0.6f); gCannone.Disegna(n.x, sy + 8, 52, std::atan2(py - sy, px - n.x)); break;
            case CARRO: gCarro.Disegna(n.x, sy, PI_F / 2, std::atan2(py - sy, px - n.x), 104); break;
            case CUPOLA: OmbraATerra(n.x + 8, sy + 20, 46, 26, 0.6f); gCupola.Disegna(n.x, sy, 52, tempo * 1.4f); break;
            case OBELISCO: OmbraATerra(n.x + 26, sy + 16, 46, 16, 0.6f); gObelisco.Disegna(n.x, sy + 14, 70, 0); if (fr) Bagliore(n.x, sy - 34, 26, Hex(0xffa040, 120)); break;
            case FORTEZZA: OmbraATerra(n.x + 60, sy + 80, 260, 250, 0.7f); arcade::Sprite(tNem[FORTEZZA][fr], n.x, sy, 0.9f, tempo * 6); break;
            }
        }
        for (auto& n : terra) if (n.tipo == TORRETTA && n.stato == 9 && !n.via) { float sy = n.y - camY; gCannone.Disegna(n.x, sy + 8, 58, std::atan2(py - sy, px - n.x)); }
        // bombe che cadono
        for (auto& b : bombe) {
            float u = b.t / VOLO_BOMBA;
            float y = b.y0 + (b.y1 - camY - b.y0) * u;
            Granata({ b.x + 40 * (1 - u), y + 60 * (1 - u) }, 60 * (1 - u), b.t * 300);
        }
        // in volo (ombre poi aerei)
        for (auto& a : aria) OmbraATerra(a.x + 40, a.y + 60, 34, 26, 0.4f);
        for (auto& a : aria) {
            if (DisegnaGrafica(Elem("nemici", a.tipo), { a.x, a.y }, 80, "corsa", tempo, false)) continue;
            int fr = ((int)(tempo * 10)) % 2;
            arcade::Sprite(tNem[a.tipo][fr], a.x, a.y, 0.62f, a.tipo == TROTTOLA ? tempo * 400 : 0);
        }
        for (auto& c : colpi) {
            if (c.nemico) { Bagliore(c.x, c.y, 18, Hex(0xff5a3a, 200)); DrawCircleV({ c.x, c.y }, 6, Hex(0xffe0d0)); }
            else LineaNeon({ c.x, c.y + 26 }, { c.x, c.y }, 4, Hex(0x8af8ff));
        }
        // la nave e il mirino
        if (!InMorte()) {
            OmbraATerra(px + 50, py + 70, 46, 40, 0.45f);
            if (!EroeProprio({ px, py }, 90, InFesta() ? "festa" : "fermo")) { Scarico(px, py + 40, 90, 48, 12, tempo); arcade::Sprite(tNave, px, py, 0.55f); }
            Vector2 m = Mirino();
            bool sopra = false;
            for (auto& n : terra) if (!n.via && std::hypot(n.x - m.x, n.y - camY - m.y) < 60) sopra = true;
            Color mc = sopra && ((int)(tempo * 8)) % 2 ? Hex(0xff5a3a) : Hex(0xffffff, 200);
            DrawRing(m, 22, 26, 0, 360, 32, mc);
            for (int i = 0; i < 4; i++) { float a = i * PI_F / 2; DrawLineEx({ m.x + std::cos(a) * 28, m.y + std::sin(a) * 28 }, { m.x + std::cos(a) * 42, m.y + std::sin(a) * 42 }, 3, mc); }
        }
    }
    void HudExtra() override {
        float f = Clamp(-camY / std::max(1.0f, lung), 0.0f, 1.0f);
        Scritta("FORTEZZA", 430, 26, 22, Hex(0xffd23a), -1);
        DrawRectangleRounded({ 430, 50, 240, 20 }, 0.5f, 6, Hex(0x2a2a1a));
        DrawRectangleRounded({ 430, 50, 240 * f, 20 }, 0.5f, 6, Hex(0x8af8ff));
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tNave, x, y, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaFreccia() { return std::unique_ptr<GiocoArcade>(new Freccia()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaFreccia() { return sala::CreaFreccia(); }
}  // namespace arcade
