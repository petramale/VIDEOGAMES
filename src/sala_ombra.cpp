// AUTO OMBRA - l'auto spia sulla strada che sale (genere degli inseguimenti con auto armata, 1983).
// Gioco originale di Mario Petramale - Elvantis.
//
// L'agente Vera guida l'Ombra, un'auto spia color petrolio con le strisce d'oro, su una lunga strada vista
// dall'alto. Le auto della banda del Ragno cercano di buttarla fuori strada: il Riccio sperona, la Lama ha le
// ruote taglienti, l'Ariete e' blindato e il Calabrone (un elicottero) sgancia bombe. Le auto normali vanno
// rispettate: colpirle toglie punti. Il Furgone Arsenale, se ci entri da dietro, ti da' olio, fumo o missili.
// Dove la strada finisce in un molo l'Ombra diventa un motoscafo e continua sul fiume.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { CIVILE, CAMION, RICCIO, LAMA, ARIETE, FURGONE, CALABRONE, BARRACUDA, BARILE, NTIPI };
const char* NOMI_N[NTIPI] = { "Auto dei cittadini", "Camion", "Riccio (sperona)", "Lama (ruote taglienti)", "Ariete (blindato)", "Furgone Arsenale", "Calabrone (elicottero)", "Barracuda (motoscafo)", "Barile galleggiante" };
const char* COL_N[NTIPI] = { "#5aa8e8", "#e8c84a", "#c83a2a", "#8a8a9a", "#3a3a44", "#e8e8f0", "#3a5a3a", "#d8542a", "#8a5a2a" };
const int PUNTI_N[NTIPI] = { -500, -1000, 300, 500, 800, 0, 1500, 400, 100 };
enum { NIENTE, OLIO, FUMO, MISSILI };
const char* NOMI_ARMI[4] = { "", "OLIO", "FUMO", "MISSILI" };

struct Sez { float y0; bool acqua; float cx, hw; };
struct Veic { int tipo; float x, y, vy, vx; int hp; float t, giro, ux; bool vivo; float vc; };
struct Colpo { float x, y, vy; bool missile; float vx; };
struct Macchia { float x, y, t; bool fumo; };
struct Bomba { float x, y, t; };

class Ombra : public Sala {
public:
    const char* Nome() const override { return "ombra"; }
    std::string Titolo() const override { return "Auto Ombra"; }
    std::string NomeEroe() const override { return "Vera"; }
    const char* Missione() const override { return "Arriva alla base: butta fuori strada la banda del Ragno e rispetta i cittadini!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Su: accelera  -  Giu': frena  -  Sinistra e destra: sterza",
                 "Spazio / clic: mitragliatrici davanti  -  Z / clic destro: arma del furgone (olio, fumo, missili)",
                 "Entra da dietro nel Furgone Arsenale per avere un'arma nuova",
                 "Non colpire le auto dei cittadini! Spingi i nemici fuori strada. Sull'acqua l'Ombra diventa motoscafo" };
    }
    json GeneralePredefinito() const override {
        return { { "carrozzeria", "#1a5a6a" }, { "strisce", "#e8c04a" }, { "vetri", "#8ad8f0" }, { "cariche", 12 }, { "puntiStrada", 25 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("carrozzeria", "Colore dell'Ombra"), Cn("strisce", "Colore delle strisce"), Cn("vetri", "Colore dei vetri"),
                             N("cariche", "Colpi di ogni arma del furgone", 1, 99, 1), N("puntiStrada", "Punti ogni 100 metri", 0, 500, 5) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La strada costiera", "Il bosco dei pini", "Il fiume dei mulini", "Il deserto", "Le colline in autunno", "La palude",
                                 "La strada di notte", "Il grande lago", "La neve", "La base del Ragno" };
        const char* terre[10] = { "#7ac84a", "#4a984a", "#6ab84a", "#e8c88a", "#c8a04a", "#6a8a4a", "#2a3a2a", "#7ab85a", "#eef4fa", "#6a6a5a" };
        const char* acque[10] = { "#2a8ad8", "#2a7ac8", "#3a8ad8", "#3a9ac8", "#3a7ab8", "#4a7a6a", "#1a3a6a", "#2a7ae8", "#5a8ab8", "#2a5a8a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "lunghezza", 26000 + 3000 * k }, { "velocita", 1.0 + 0.06 * k }, { "nemici", std::min(1.0, 0.35 + 0.07 * k) },
                          { "traffico", 0.6 }, { "acqua", k == 2 || k == 5 || k == 7 || k == 9 ? 2 : (k >= 3 ? 1 : 0) }, { "elicottero", k >= 2 }, { "ariete", k >= 1 },
                          { "curve", std::min(1.0, 0.3 + 0.08 * k) }, { "terra", terre[k] }, { "fiume", acque[k] }, { "notte", k == 6 }, { "bonus", 2000 + 600 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lunghezza", "Lunghezza della strada (pixel)", 5000, 200000, 1000), N("velocita", "Velocita' dei nemici (x)", 0.3, 3, 0.05, "%.2f"),
                             N("nemici", "Quanti nemici (0..1)", 0, 1, 0.05, "%.2f"), N("traffico", "Quante auto dei cittadini (0..1)", 0, 1, 0.05, "%.2f"),
                             N("acqua", "Tratti sul fiume", 0, 6, 1), N("elicottero", "Elicottero Calabrone (0/1)", 0, 1, 1), N("ariete", "Ariete blindato (0/1)", 0, 1, 1),
                             N("curve", "Quanto curva la strada (0..1)", 0, 1, 0.05, "%.2f"), Cn("terra", "Colore del terreno"), Cn("fiume", "Colore dell'acqua"),
                             N("notte", "Di notte (0/1)", 0, 1, 1) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Veicoli", true, "Le auto dei cittadini, la banda del Ragno, il furgone, l'elicottero, i motoscafi e i barili.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", -5000, 10000, 50) }), NTIPI, NTIPI, "Veicolo"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "om_spara", "Mitragliatrici" }, { "om_botto", "Esplosione" }, { "om_urto", "Urto" }, { "om_arma", "Arma dal furgone" }, { "om_olio", "Olio" },
                 { "om_fumo", "Fumo" }, { "om_missile", "Missile" }, { "om_splash", "Diventa motoscafo" }, { "om_civile", "Cittadino colpito" }, { "om_elica", "Elicottero" } };
    }
    void CreaSuoni() override {
        CreaSuono("om_spara", 0.07f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.07f, 2.5f) + 0.06f * Onda(1, 180 * t) * Inviluppo(t, 0, 0.05f, 2); });
        CreaSuono("om_botto", 0.8f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 0.8f, 2.2f) + 0.12f * Onda(0, (110 - 80 * t) * t) * Inviluppo(t, 0, 0.6f, 1.5f); });
        CreaSuono("om_urto", 0.2f, [](float t) { return 0.22f * Rumore() * Inviluppo(t, 0, 0.2f, 3) + 0.08f * Onda(0, 140 * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("om_arma", 0.6f, [](float t) { static const float m[] = { 392, 523, 659, 784 }; int n = std::min(3, (int)(t * 7)); return 0.14f * Onda(1, m[n] * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("om_olio", 0.4f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.4f, 1.2f) * (0.5f + 0.5f * std::sin(t * 50)); });
        CreaSuono("om_fumo", 0.6f, [](float t) { return 0.14f * Rumore() * Inviluppo(t, 0, 0.6f, 1.0f); });
        CreaSuono("om_missile", 0.5f, [](float t) { return 0.1f * Onda(2, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.5f, 1.3f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.5f, 2); });
        CreaSuono("om_splash", 0.7f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.7f, 1.6f) * (0.5f + 0.5f * std::sin(t * 30)); });
        CreaSuono("om_civile", 0.5f, [](float t) { return 0.12f * Onda(1, (600 - 400 * t) * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("om_elica", 0.3f, [](float t) { return 0.08f * Rumore() * (0.5f + 0.5f * std::sin(t * 120)) * Inviluppo(t, 0, 0.3f, 1.2f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Vera - Auto Ombra", 150, 8, "E4:1 E4:1 G4:1 E4:1 A4:1 E4:1 B4:1 A4:1 E4:1 E4:1 G4:1 E4:1 D5:1 C5:1 B4:2 E5:1 D5:1 B4:1 G4:1 A4:2 B4:2 E4:4",
                    "E2:2 E2:2 C3:2 B2:2 E2:2 E2:2 A2:2 B2:2", "E1:1 E1:1 G1:1 E1:1 A1:1 E1:1 B1:1 A1:1", "KhShKhShKhShKKSh", 3, 1),
            Componi("Vera - Inseguimento", 168, 8, "A4:1 C5:1 A4:1 D5:1 A4:1 E5:1 D5:1 C5:1 A4:1 C5:1 A4:1 G5:1 F5:1 E5:1 D5:2 E5:1 F5:1 E5:1 D5:1 C5:1 B4:1 A4:2",
                    "A2:2 F2:2 G2:2 E2:2 A2:2 F2:2 D3:2 E2:2", "A0:1 A1:1 F0:1 F1:1 G0:1 G1:1 E0:1 E1:1", "KhShKhShKhShKhSS", 3, 1),
            Componi("Vera - Sul fiume", 132, 8, "D5:2 A4:1 D5:1 F5:2 E5:1 D5:1 C5:2 A4:2 D5:1 F5:1 A5:2 G5:1 F5:1 E5:2 C5:2 D5:4",
                    "D3:2 Bb2:2 C3:2 A2:2 D3:2 F2:2 C3:2 D3:2", "D1:1 A0:1 Bb0:1 F1:1 C1:1 G0:1 A0:1 E1:1", "K.hSK.hSKKhSK.hS"),
            Componi("Vera - Notte di spie", 116, 8, "B4:2 D5:1 F#5:1 B5:2 A5:1 F#5:1 G5:2 E5:2 F#5:1 D5:1 B4:1 D5:1 C#5:2 F#4:2 B4:4",
                    "B2:2 G2:2 E2:2 F#2:2 B2:2 G2:2 A2:2 F#2:2", "B0:1 F#1:1 G0:1 D1:1 E0:1 B0:1 F#0:1 C#1:1", "K...S..hK.K.S..."),
        };
    }

    // ---------------- stato ----------------
    std::vector<Sez> sez;
    std::vector<Veic> veic;
    std::vector<Colpo> colpi;
    std::vector<Macchia> macchie;
    std::vector<Bomba> bombe;
    float camY = 0, ex = 960, ey = 0, vel = 0, spinta = 0, tSparo = 0, tGen = 1, tFurgone = 12, tElic = 20, fine = 1, metri = 0, tInv = 0;
    int arma = NIENTE, cariche = 0, prossimaArma = OLIO;
    bool barca = false;
    Texture2D tAuto[2]{}, tBarca[2]{}, tVei[NTIPI]{}, tElica{}, tChioma[3]{}, tSassi{}, tCasa[3]{}, tCanne{}, tMolo{}; Girevole fusto;
    std::string firma;
    static constexpr float EY = 300;   // l'Ombra sta 300 pixel sopra il fondo dello schermo

    // ---------------- grafica ----------------
    static void DipingiAuto(K& c, const std::string& b, const std::string& s, const std::string& v, int tipo) {
        // vista dall'alto, muso in su, 128 x 224
        Rett(c, 10, 36, 20, 44, 6, "#1a1a1e"); Rett(c, 98, 36, 20, 44, 6, "#1a1a1e");
        Rett(c, 10, 150, 20, 48, 6, "#1a1a1e"); Rett(c, 98, 150, 20, 48, 6, "#1a1a1e");
        if (tipo == LAMA) for (int i = 0; i < 4; i++) { float x = i % 2 ? 122 : 6, y = i < 2 ? 58 : 174; Poli(c, { x, y - 26, x + (i % 2 ? 18 : -18), y, x, y + 26 }, "#e0e4f0"); }
        if (tipo == RICCIO) for (int i = 0; i < 6; i++) Poli(c, { 20 + i * 18.0f, 12, 29 + i * 18.0f, -4, 38 + i * 18.0f, 12 }, "#c8ccd8");
        Rett(c, 18, 10, 92, 204, 34, b);
        Rett(c, 26, 52, 76, 46, 14, v);
        Rett(c, 30, 150, 68, 30, 10, sh(v, -0.2f));
        Rett(c, 30, 100, 68, 48, 10, sh(b, -0.12f), false);
        if (tipo < 0) { Rett(c, 50, 12, 10, 200, 4, s, false); Rett(c, 68, 12, 10, 200, 4, s, false); }
        if (tipo == ARIETE) { Rett(c, 14, 4, 100, 26, 8, "#5a5a64"); for (int i = 0; i < 5; i++) Tondo(c, 30 + i * 17.0f, 17, 4, "#8a8a94", false); }
        Ovale(c, 34, 18, 10, 6, "#fff8c8", 0, false); Ovale(c, 94, 18, 10, 6, "#fff8c8", 0, false);
        Rett(c, 26, 204, 18, 8, 3, "#ff3a2a", false); Rett(c, 84, 204, 18, 8, 3, "#ff3a2a", false);
        Lucido(c, 40, 40, 16, 30, 0.2f);
    }
    static void DipingiBarca(K& c, const std::string& b, const std::string& s, const std::string& v, bool nemica) {
        // motoscafo dall'alto, prua in su, 128 x 240
        Poli(c, { 64, 0, 116, 70, 116, 226, 12, 226, 12, 70 }, b);
        Poli(c, { 64, 14, 104, 74, 24, 74 }, sh(b, 0.15f), false);
        Rett(c, 30, 90, 68, 56, 14, v);
        Rett(c, 24, 160, 80, 56, 10, nemica ? "#5a3a2a" : "#e8e0d0", false);
        Linea(c, 64, 20, 64, 220, 6, s);
        Rett(c, 46, 222, 36, 16, 4, "#3a3a44");
        Lucido(c, 40, 60, 12, 30, 0.3f);
    }
    void PreparaGrafica() override {
        std::string b = Esa(ColoreDi(Gen(), "carrozzeria", Hex(0x1a5a6a))), s = Esa(ColoreDi(Gen(), "strisce", Hex(0xe8c04a))), v = Esa(ColoreDi(Gen(), "vetri", Hex(0x8ad8f0)));
        std::string f = b + s + v;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff)));
        if (f == firma && tCanne.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff))); };
        for (int i = 0; i < 2; i++) {
            mezzi::Tinte t; t.corpo = i ? HexS(sh(b, 0.25f)) : HexS(b); t.ali = HexS(s); t.vetro = Mescola(HexS(v), BLACK, 0.45f);
            Libera(tAuto[i]); tAuto[i] = mezzi::Quadro(150, 230, mezzi::SPORTIVA, t, 270, 58, 0.99f);
            Libera(tBarca[i]); tBarca[i] = mezzi::Quadro(150, 240, mezzi::MOTOSCAFO, t, 270, 58, 0.99f);
        }
        const int MV[NTIPI] = { 0 }; (void)MV;
        for (int k = 0; k < NTIPI; k++) {
            Libera(tVei[k]); mezzi::Tinte t; t.corpo = HexS(C(k)); t.ali = k == FURGONE ? Hex(0xc83a2a) : Hex(0xe8e8ee);
            int m = k == CIVILE ? mezzi::BERLINA : k == RICCIO || k == LAMA ? mezzi::SPORTIVA : k == ARIETE ? mezzi::BERLINA : k == CAMION ? mezzi::CAMION : k == FURGONE ? mezzi::FURGONE : k == CALABRONE ? mezzi::ELICOTTERO : k == BARRACUDA ? mezzi::MOTOSCAFO : mezzi::FUSTO;
            if (k == CAMION || k == FURGONE) tVei[k] = mezzi::Quadro(180, 330, m, t, 270, 55, 0.99f);
            else if (k == CALABRONE) tVei[k] = mezzi::Quadro(280, 280, m, t, 90, 55, 0.99f);
            else if (k == BARILE) tVei[k] = mezzi::Quadro(110, 130, m, t, 0, 42);
            else tVei[k] = mezzi::Quadro(150, 230, m, t, 270, 58, 0.99f);
        }
        Libera(tElica); tElica = Dipinto(256, 256, [&](K& c) { Linea(c, 10, 128, 246, 128, 10, "rgba(40,40,40,0.55)"); Linea(c, 128, 10, 128, 246, 10, "rgba(40,40,40,0.55)"); });
        const char* verdi[3] = { "#3a9a3a", "#4aa84a", "#2a7a3a" };
        for (int k = 0; k < 3; k++) { Libera(tChioma[k]); tChioma[k] = mezzi::Quadro(192, 192, k == 1 ? mezzi::PINO : mezzi::QUERCIA, { HexS(verdi[k]) }, 40.0f * k, 58); }
        Libera(tSassi); tSassi = mezzi::Quadro(128, 128, mezzi::ROCCE, { Hex(0x9a8a7a) }, 40, 50);
        const unsigned MU[3] = { 0xe8d8b8, 0xb8c8d0, 0xd8b098 }, TE[3] = { 0xa84a34, 0x4a5662, 0x6a4a34 };
        for (int k = 0; k < 3; k++) { Libera(tCasa[k]); mezzi::Tinte t; t.corpo = Hex(MU[k]); t.ali = Hex(TE[k]); t.vetro = Hex(0x5a3a2a); t.altro = Hex(TE[(k + 1) % 3]); tCasa[k] = mezzi::Quadro(320, 300, mezzi::CASA, t, k * 14.0f - 14, 44, 0.98f); }
        Libera(tCanne); tCanne = Dipinto(128, 128, [&](K& c) { for (int i = 0; i < 9; i++) { float a = -0.8f + i * 0.2f; Linea(c, 64, 110, 64 + std::sin(a) * 54, 110 - std::cos(a) * 90, 5, i % 2 ? "#6a8a3a" : "#8aa84a"); } });
    }

    // ---------------- percorso ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 43);
        float lun = NumDi(Liv(), "lunghezza", 26000), cv = NumDi(Liv(), "curve", 0.4f);
        int acque = IntDi(Liv(), "acqua", 0);
        sez.clear();
        sez.push_back({ -2000, false, 960, 340 });
        float y = 1500;
        std::vector<float> doveAcqua;
        for (int i = 0; i < acque; i++) doveAcqua.push_back(lun * (i + 1) / (acque + 1.0f));
        size_t ia = 0;
        while (y < lun) {
            if (ia < doveAcqua.size() && y >= doveAcqua[ia]) {
                float l = r.F(5000, 7000);
                sez.push_back({ y, true, 960 + r.F(-200, 200) * cv, r.F(520, 640) });
                y += l; ia++;
                sez.push_back({ y, false, sez[sez.size() - 2].cx, 340 });
                y += 900;
                continue;
            }
            float l = r.F(1200, 2600);
            float hw = r.P(0.25f) ? r.F(220, 260) : r.F(300, 420);
            float cx = Clamp(sez.back().cx + r.F(-420, 420) * cv, 600.0f, 1320.0f);
            sez.push_back({ y, false, cx, hw });
            y += l;
        }
        sez.push_back({ lun, false, 960, 360 });
        fine = lun + 1200;
        veic.clear(); colpi.clear(); macchie.clear(); bombe.clear();
        tGen = 1.5f; tFurgone = 8; tElic = 25; arma = NIENTE; cariche = 0;
        camY = 0;
        Rinasci();
    }
    void Rinasci() override {
        ey = camY + EY; ex = Centro(ey); vel = 520; spinta = 0; tInv = 2.0f; barca = Acqua(ey);
        veic.erase(std::remove_if(veic.begin(), veic.end(), [&](const Veic& v) { return std::fabs(v.y - ey) < 700; }), veic.end());
        bombe.clear();
    }
    void StatoExtra(json& j) const override { j["arma"] = arma; j["cariche"] = cariche; j["prossima"] = prossimaArma; }
    void RipristinaExtra(const json& j) override { arma = j.value("arma", 0); cariche = j.value("cariche", 0); prossimaArma = j.value("prossima", (int)OLIO); }

    int SezDi(float y) const { int i = 0; for (int k = 0; k < (int)sez.size(); k++) if (sez[k].y0 <= y) i = k; return i; }
    // centro e mezza larghezza della strada (o del fiume): nei primi 600 pixel di ogni tratto si passa dal tratto prima
    void Forma(float y, float& cx, float& hw) const {
        int i = SezDi(y);
        const Sez& s = sez[i];
        if (i == 0 || sez[i].acqua != sez[i - 1].acqua) { cx = s.cx; hw = s.hw; if (i > 0) { float u = Clamp((y - s.y0) / 300, 0.0f, 1.0f); cx = sez[i - 1].cx + (s.cx - sez[i - 1].cx) * u; } return; }
        float u = Clamp((y - s.y0) / 600, 0.0f, 1.0f); u = u * u * (3 - 2 * u);
        cx = sez[i - 1].cx + (s.cx - sez[i - 1].cx) * u; hw = sez[i - 1].hw + (s.hw - sez[i - 1].hw) * u;
    }
    float Centro(float y) const { float c, h; Forma(y, c, h); return c; }
    float Mezza(float y) const { float c, h; Forma(y, c, h); return h; }
    bool Acqua(float y) const { return sez[SezDi(y)].acqua; }
    float SY(float wy) const { return 1080 - (wy - camY); }
    float Vel(int k) const { return NumDi(Elem("nemici", k), "velocita", 100) / 100.0f; }

    // ---------------- gioco ----------------
    void Nasce(int tipo, bool dietro) {
        Veic v{ tipo, 0, 0, 0, 0, 1, 0, 0, caso.F(-0.6f, 0.6f), true, 0 };
        float vl = Velocita();
        v.y = dietro ? camY - 160 : camY + 1080 - HUD + 200;
        switch (tipo) {
        case CIVILE: v.vy = caso.F(380, 480); break;
        case CAMION: v.vy = caso.F(330, 400); v.hp = 2; break;
        case RICCIO: v.vy = dietro ? 760 * vl : 420; v.hp = 2; break;
        case LAMA: v.vy = dietro ? 820 * vl : 420; v.hp = 1; break;
        case ARIETE: v.vy = 380; v.hp = 99; break;
        case FURGONE: v.vy = 700; v.hp = 99; v.ux = 0; break;
        case CALABRONE: v.y = camY + 1080 - HUD + 100; v.vy = 0; v.hp = 3; v.x = caso.F(500, 1400); break;
        case BARRACUDA: v.vy = dietro ? 760 * vl : 360; v.hp = 2; break;
        case BARILE: v.vy = 60; v.hp = 1; break;
        }
        v.vy *= Vel(tipo);
        if (tipo != CALABRONE) v.x = Centro(v.y) + v.ux * Mezza(v.y);
        veic.push_back(v);
    }
    bool Fuori(float x, float y, float marg) const { float c, h; Forma(y, c, h); return std::fabs(x - c) > h + marg; }
    void Distruggi(Veic& v, bool fuoriStrada) {
        if (!v.vivo) return;
        v.vivo = false;
        int pt = IntDi(Elem("nemici", v.tipo), "punti", PUNTI_N[v.tipo]);
        part.Esplosione({ v.x, SY(v.y) }, Hex(0xffa03a), 30, 380, 8, 0.8f);
        part.Esplosione({ v.x, SY(v.y) }, Hex(0x4a4a4a), 16, 200, 10, 1.1f);
        Suona("om_botto"); Scuoti(0.25f);
        if (pt < 0) { punteggio = std::max(0, punteggio + pt); Suona("om_civile"); Scritta2("NON I CITTADINI! " + std::to_string(pt), { v.x, SY(v.y) - 40 }, Hex(0xff6a5a), 30, 1.2f); }
        else if (pt > 0) { Punti(pt, { v.x, SY(v.y) - 40 }, fuoriStrada ? Hex(0x8affff) : Hex(0xffe066), 28); regista.Bersaglio(); }
        if (fuoriStrada && pt > 0) Scritta2("FUORI STRADA!", { v.x, SY(v.y) - 80 }, Hex(0x8affff), 26, 0.9f);
    }
    void Gioca(float dt, const Pad& p) override {
        float vl = Velocita();
        // ---- l'Ombra ----
        float vmax = barca ? 760 : 860;
        if (p.su) vel += 520 * dt; else if (p.giu) vel -= 700 * dt; else vel += (560 - vel) * std::min(1.0f, dt * 1.5f);
        vel = Clamp(vel, 260.0f, vmax);
        float st = (p.dx ? 1.0f : 0) - (p.sx ? 1.0f : 0);
        if (std::fabs(p.x) > 0.25f) st = p.x;
        if (p.mouseMosso || p.clic) { float d = p.mouse.x - ex; if (std::fabs(d) > 12) st = Clamp(d / 120, -1.0f, 1.0f); }
        ex += (st * 560 + spinta) * dt;
        spinta *= std::exp(-dt * 6);
        ey += vel * dt;
        camY = ey - EY;
        metri += vel * dt;
        while (metri >= 1000) { metri -= 1000; punteggio += IntDi(Gen(), "puntiStrada", 25); }
        tInv = std::max(0.0f, tInv - dt);
        bool acqua = Acqua(ey);
        if (acqua != barca) {
            barca = acqua; Suona("om_splash");
            part.Esplosione({ ex, SY(ey) }, acqua ? Hex(0xd8f0ff) : Hex(0xc8a070), 30, 300, 8, 0.8f);
            Scritta2(acqua ? "MOTOSCAFO!" : "DI NUOVO SU STRADA!", { ex, SY(ey) - 120 }, Hex(0x8affff), 36, 1.2f);
        }
        if (Fuori(ex, ey, 12)) { Schianto(barca ? "SUGLI SCOGLI!" : "FUORI STRADA!"); return; }
        if (ey >= fine) { Completa(); return; }
        // ---- armi ----
        tSparo -= dt;
        if ((p.fuoco || p.clic) && tSparo <= 0) {
            tSparo = 0.11f; Suona("om_spara");
            colpi.push_back({ ex - 18, ey + 90, vel + 1500, false, 0 }); colpi.push_back({ ex + 18, ey + 90, vel + 1500, false, 0 });
        }
        if ((p.bombaP || p.clicDxP) && arma != NIENTE && cariche > 0) {
            cariche--;
            if (arma == OLIO) { macchie.push_back({ ex, ey - 120, 6, false }); Suona("om_olio"); }
            else if (arma == FUMO) { macchie.push_back({ ex, ey - 100, 2.2f, true }); Suona("om_fumo"); }
            else { colpi.push_back({ ex, ey + 100, vel + 600, true, 0 }); Suona("om_missile"); }
            if (cariche <= 0) arma = NIENTE;
        }
        for (auto& c : colpi) {
            if (c.missile) {   // cerca il bersaglio piu' vicino davanti
                Veic* m = nullptr; float best = 1e9f;
                for (auto& v : veic) if (v.vivo && v.tipo != CIVILE && v.tipo != CAMION && v.tipo != FURGONE && v.y > c.y - 50) { float d = std::fabs(v.y - c.y) + std::fabs(v.x - c.x); if (d < best) { best = d; m = &v; } }
                if (m) c.vx += Clamp(m->x - c.x, -1.0f, 1.0f) * 2400 * dt;
                c.vx *= std::exp(-dt * 2); c.vy += 900 * dt;
                c.x += c.vx * dt;
                if (((int)(tempo * 30)) % 2) part.Esplosione({ c.x, SY(c.y) + 30 }, Hex(0xd8d8d8), 1, 40, 5, 0.4f);
            }
            c.y += c.vy * dt;
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [&](const Colpo& c) { return c.y > camY + 1080 - HUD + 100 || c.y > ey + (c.missile ? 1400 : 760); }), colpi.end());
        for (auto& m : macchie) { m.t -= dt; }
        macchie.erase(std::remove_if(macchie.begin(), macchie.end(), [&](const Macchia& m) { return m.t <= 0 || m.y < camY - 300; }), macchie.end());
        // ---- arrivi ----
        tGen -= dt;
        float qn = NumDi(Liv(), "nemici", 0.4f), qt = NumDi(Liv(), "traffico", 0.6f);
        if (tGen <= 0) {
            tGen = caso.F(0.9f, 2.0f) / (0.5f + qn);
            if (ey < fine - 1600) {
                if (acqua) Nasce(caso.P(0.55f) ? BARRACUDA : BARILE, caso.P(0.35f));
                else if (caso.P(qt * 0.6f)) Nasce(caso.P(0.75f) ? CIVILE : CAMION, false);
                else {
                    float u = caso.F();
                    int t = u < 0.45f ? RICCIO : u < 0.8f ? LAMA : (NumDi(Liv(), "ariete", 0) > 0 ? ARIETE : RICCIO);
                    Nasce(t, t != ARIETE && caso.P(0.6f));
                }
            }
        }
        tFurgone -= dt;
        if (tFurgone <= 0 && !acqua && ey < fine - 3000) { tFurgone = caso.F(18, 26); Nasce(FURGONE, true); Scritta2("ARRIVA IL FURGONE ARSENALE!", { 960, 300 }, Hex(0xffd23a), 32, 1.5f); }
        if (NumDi(Liv(), "elicottero", 0) > 0) {
            tElic -= dt;
            bool c = false; for (auto& v : veic) if (v.vivo && v.tipo == CALABRONE) c = true;
            if (tElic <= 0 && !c) { tElic = caso.F(25, 35); Nasce(CALABRONE, false); Suona("om_elica"); }
        }
        // ---- veicoli ----
        for (auto& v : veic) {
            if (!v.vivo) continue;
            v.t += dt;
            float c, h; Forma(v.y, c, h);
            if (v.tipo == CALABRONE) {
                // resta sopra la strada davanti all'Ombra e sgancia bombe
                float ty = ey + 620;
                v.y += (ty - v.y) * std::min(1.0f, dt * 1.5f) + vel * dt * 0.0f;
                v.y = std::max(v.y, ey + 400);
                v.x += Clamp(ex - v.x, -260 * dt * vl, 260 * dt * vl);
                v.giro += dt;
                if (v.giro > 2.2f / vl && v.t > 2) { v.giro = 0; bombe.push_back({ ex + caso.F(-80, 80), ey + caso.F(380, 520), 1.4f }); }
                if (v.t > 18) { v.y += 1400 * dt; if (v.y > camY + 1400) v.vivo = false; }
                continue;
            }
            // le auto non vanno sul fiume e le barche non vanno su strada: entrano nel molo e spariscono
            if ((v.tipo == BARRACUDA || v.tipo == BARILE) != Acqua(v.y)) { v.vivo = false; continue; }
            float tx = c + v.ux * h;
            if (v.tipo == RICCIO || v.tipo == BARRACUDA) {   // sperona: si affianca e spinge
                if (std::fabs(v.y - ey) < 260) { tx = ex + (v.x < ex ? -60 : 60); if (std::fabs(v.x - ex) < 160) v.giro += dt; }
                float vy = std::fabs(v.y - ey) < 200 ? vel : v.vy;
                v.y += vy * dt;
            } else if (v.tipo == LAMA) {   // si mette di fianco, carica le lame (giro 0..1) e poi taglia di lato; dopo passa avanti
                if (v.giro >= 0 && v.y > ey - 220 && v.y < ey + 140) {
                    if (v.giro == 0) v.vc = vel;   // tiene la velocita' che aveva l'Ombra: se freni ti passa davanti
                    tx = ex + (v.x < ex ? -150 : 150); v.y += v.vc * dt;
                    v.giro += dt;
                    if (v.giro > 1.3f) { if (std::fabs(v.x - ex) < 230) v.vx = (v.x < ex ? 1 : -1) * 700; v.giro = -1; Suona("om_urto"); }
                } else v.y += (v.giro < 0 ? std::max(v.vy, vel + 260) : v.vy) * dt;
            } else if (v.tipo == FURGONE) {
                tx = c; v.y += (v.y < ey + 200 ? vel + 140 : std::max(vel - 60, 300.0f)) * dt;
                if (v.t > 16) v.y += 600 * dt;
            } else v.y += v.vy * dt;
            v.x += Clamp(tx - v.x, -300 * dt, 300 * dt);
            v.x += v.vx * dt; v.vx *= std::exp(-dt * 3);
            // olio e fumo
            for (auto& m : macchie) if (std::fabs(m.x - v.x) < (m.fumo ? 140 : 90) && std::fabs(m.y - v.y) < (m.fumo ? 160 : 70) && v.tipo != FURGONE && !(m.fumo && v.tipo == ARIETE) && v.tipo != BARILE) { v.vx = (v.x < c ? -1 : 1) * 900; }
            if (Fuori(v.x, v.y, 30)) { Distruggi(v, true); continue; }
        }
        // ---- colpi contro i veicoli ----
        for (auto& c : colpi) {
            for (auto& v : veic) {
                if (!v.vivo || v.tipo == FURGONE) continue;
                if (v.tipo == CALABRONE && !c.missile) continue;
                float w = v.tipo == CAMION ? 70 : v.tipo == CALABRONE ? 90 : 56, hh = v.tipo == CAMION ? 150 : 110;
                if (std::fabs(c.x - v.x) < w && std::fabs(c.y - v.y) < hh) {
                    c.y = 1e9f;
                    if (v.tipo == ARIETE && !c.missile) { part.Esplosione({ c.x, SY(c.y) }, Hex(0xffe080), 4, 120, 3, 0.2f); break; }
                    v.hp -= c.missile ? 99 : 1;
                    if (v.hp <= 0) Distruggi(v, false); else part.Esplosione({ v.x, SY(v.y) }, Hex(0xffd080), 6, 160, 4, 0.3f);
                    break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.y > 1e8f; }), colpi.end());
        // ---- urti con l'Ombra ----
        for (auto& v : veic) {
            if (!v.vivo || v.tipo == CALABRONE) continue;
            float w = (v.tipo == CAMION || v.tipo == FURGONE) ? 72 : 52, hh = (v.tipo == CAMION || v.tipo == FURGONE) ? 150 : 100;
            float dx = v.x - ex, dy = v.y - ey;
            if (std::fabs(dx) < w + 48 && std::fabs(dy) < hh + 100) {
                if (v.tipo == FURGONE) {
                    if (dy > 140 && std::fabs(dx) < 50) { Arma(); v.t = 16; continue; }
                    spinta = dx > 0 ? -400 : 400; continue;
                }
                if (v.tipo == BARILE) { Distruggi(v, false); if (tInv <= 0) { Schianto("UN BARILE!"); return; } continue; }
                if (v.tipo == LAMA && std::fabs(dy) < 120 && std::fabs(v.vx) > 300 && tInv <= 0) { Schianto("LA LAMA!"); return; }
                Suona("om_urto"); Scuoti(0.15f);
                if (std::fabs(dy) < hh) {   // urto di fianco: si spingono
                    float k = v.tipo == ARIETE ? 0.2f : v.tipo == CAMION ? 0.4f : 1.0f;
                    v.vx = (dx > 0 ? 1 : -1) * 700 * k; spinta = (dx > 0 ? -1 : 1) * (v.tipo == RICCIO || v.tipo == BARRACUDA ? 480 : 260) * (1.2f - k * 0.5f);
                    v.x += (dx > 0 ? 1 : -1) * 6; ex -= (dx > 0 ? 1 : -1) * 6;
                } else if (dy > 0) { vel = std::min(vel, v.vy - 40); ey = v.y - hh - 100; }
                else { v.y = ey - hh - 101; }
            }
        }
        // ---- bombe ----
        for (auto& b : bombe) {
            b.t -= dt;
            if (b.t <= 0) {
                part.Esplosione({ b.x, SY(b.y) }, Hex(0xffa03a), 30, 360, 9, 0.8f); Suona("om_botto"); Scuoti(0.3f);
                if (std::fabs(b.x - ex) < 100 && std::fabs(b.y - ey) < 130 && tInv <= 0) { Schianto("LA BOMBA!"); return; }
                for (auto& v : veic) if (v.vivo && v.tipo != CALABRONE && std::fabs(b.x - v.x) < 100 && std::fabs(b.y - v.y) < 130) Distruggi(v, false);
            }
        }
        bombe.erase(std::remove_if(bombe.begin(), bombe.end(), [](const Bomba& b) { return b.t <= 0; }), bombe.end());
        veic.erase(std::remove_if(veic.begin(), veic.end(), [&](const Veic& v) { return !v.vivo || v.y < camY - 500 || v.y > camY + 2600; }), veic.end());
        regista.Osserva(dt, ex / 1920, 0.7f, false);
    }
    void Arma() {
        arma = prossimaArma; cariche = IntDi(Gen(), "cariche", 12);
        prossimaArma = prossimaArma == OLIO ? FUMO : prossimaArma == FUMO ? MISSILI : OLIO;
        Suona("om_arma");
        Scritta2(std::string("ARMA: ") + NOMI_ARMI[arma], { ex, SY(ey) - 160 }, Hex(0xffd23a), 36, 1.4f);
        Punti(200, { ex, SY(ey) - 110 }, Hex(0xffe066), 24);
    }
    void Schianto(const char* perche) {
        part.Esplosione({ ex, SY(ey) }, Hex(0xffa03a), 44, 480, 10, 1.0f);
        part.Esplosione({ ex, SY(ey) }, Hex(0x4a4a4a), 24, 260, 12, 1.3f);
        Suona("om_botto");
        Scritta2(perche, { ex, SY(ey) - 120 }, Hex(0xff6a3a), 40, 1.4f);
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float c, h; Forma(ey + 260, c, h);
        float tx = c;
        // il furgone: mettiti dietro
        bool furgone = false;
        for (auto& v : veic) if (v.vivo && v.tipo == FURGONE && v.y > ey && v.y < ey + 900) { tx = v.x; furgone = true; }
        // stai lontano dalle auto vicine e dai barili davanti
        float pericolo = 0, lamaVc = 0; int lama = 0;
        for (auto& v : veic) {
            if (!v.vivo || v.tipo == FURGONE || v.tipo == CALABRONE) continue;
            float dy = v.y - ey;
            if (dy > -260 && dy < (furgone ? 180 : 600) && std::fabs(v.x - tx) < 130) {
                float a = Centro(v.y) - Mezza(v.y) + 70, b = Centro(v.y) + Mezza(v.y) - 70;
                float s1 = v.x - 150, s2 = v.x + 150;
                tx = (s1 > a && (std::fabs(s1 - ex) < std::fabs(s2 - ex) || s2 > b)) ? s1 : s2;
            }
            if (v.tipo == LAMA || v.tipo == RICCIO || v.tipo == BARRACUDA) if (std::fabs(v.y - ey) < 200) pericolo = 1;
            if (v.tipo == LAMA && v.giro > 0 && std::fabs(v.y - ey) < 260) { lama = v.x < ex ? -1 : 1; lamaVc = v.vc; }
        }
        for (auto& b : bombe) if (std::fabs(b.y - ey) < 500 && std::fabs(b.x - tx) < 140) tx = b.x + (b.x < c ? 220 : -220);
        if (lama) tx = ex - lama * 260;
        tx = Clamp(tx, c - h + 60, c + h - 60);
        float d = tx - ex;
        if (d > 14) p.dx = true; else if (d < -14) p.sx = true;
        p.x = Clamp(d / 60, -1.0f, 1.0f); if (std::fabs(p.x) < 0.25f) p.x = 0;
        // spara se davanti c'e' un nemico e non un cittadino
        bool nemico = false, civile = false;
        for (auto& v : veic) {
            if (!v.vivo || v.y < ey || v.y > ey + 800 || std::fabs(v.x - ex) > 70) continue;
            if (v.tipo == CIVILE || v.tipo == CAMION) civile = true; else if (v.tipo != FURGONE && v.tipo != ARIETE) nemico = true;
        }
        p.fuoco = nemico && !civile;
        if (arma == MISSILI) for (auto& v : veic) if (v.vivo && (v.tipo == CALABRONE || v.tipo == ARIETE) && v.y > ey) p.bombaP = ((int)(tempo * 4)) % 4 == 0;
        if ((arma == OLIO || arma == FUMO) && pericolo > 0) p.bombaP = ((int)(tempo * 4)) % 3 == 0;
        if (lama) { if (lamaVc > 560) p.giu = true; else p.su = true; }
        else if (furgone) p.su = true;
        else if (pericolo > 0) p.su = true;
        else if (Mezza(ey + 300) < 260) p.giu = true;
        return p;
    }

    // ---------------- disegno ----------------
    static void Tri(Vector2 a, Vector2 b, Vector2 c, Color col) { if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0) std::swap(b, c); DrawTriangle(a, b, c, col); }
    static void Fascia(float c0, float h0, float c1, float h1, float y0, float y1, Color col) { Tri({ c0 - h0, y0 }, { c1 - h1, y1 }, { c0 + h0, y0 }, col); Tri({ c1 - h1, y1 }, { c1 + h1, y1 }, { c0 + h0, y0 }, col); }
    void Spuma(float x, float y, float s) const {      // la scia di una barca
        for (int i = 0; i < 9; i++) { float u = std::fmod(tempo * 1.6f + i / 9.0f + s * 0.01f, 1.0f), l = (i % 3) - 1.0f; Sbuffo(x + l * (18 + 46 * u), y + 10 + 120 * u, 14 + 26 * u, Hex(0xffffff, (unsigned char)(150 * (1 - u))), i * 70 + tempo * 40); }
    }
    void Scena() override {
        PreparaGrafica();
        Color terra = ColoreDi(Liv(), "terra", Hex(0x7ac84a)), fiume = ColoreDi(Liv(), "fiume", Hex(0x2a8ad8));
        bool notte = NumDi(Liv(), "notte", 0) > 0;
        const float oy = -(camY + 1080);
        Suolo(materia::PRATO, terra, 0, oy, 0.9f, 7, 1);
        // strada e fiume, un nastro per ogni tratto
        auto CX = [&](float v) { return Centro(-v); };
        for (int giro = 0; giro < 2; giro++) for (size_t i = 0; i < sez.size(); i++) {
            float a = SY(i + 1 < sez.size() ? sez[i + 1].y0 : 1e7f), b = SY(sez[i].y0); if (sez[i].acqua != (giro == 0)) continue;
            if (i == 0) b = 1080; a = std::max(a, HUD); b = std::min(b, 1080.0f); if (b <= a) continue;
            auto M = [&](float k) { return [this, k](float v) { return Mezza(-v) + k; }; };
            if (sez[i].acqua) {
                Nastro(materia::SABBIA, Hex(0xd8c490), CX, M(52), a, b, oy, 40, 0.8f); Nastro(materia::TERRA, Hex(0x6a5a3a), CX, M(14), a, b, oy, 22, 0.7f);
                Nastro(materia::ONDE, Mescola(fiume, WHITE, 0.10f), CX, M(4), a, b, oy, 16, 1.1f, tempo * 46); Nastro(materia::ONDE, ConAlfa(Mescola(fiume, WHITE, 0.6f), 0.35f), CX, M(-6), a, b, oy, 30, 0.7f, tempo * 90 + 200);
                for (int l = -1; l <= 1; l += 2) Riga([&, l](float v) { return Centro(-v) + l * (Mezza(-v) - 4 + 5 * std::sin(v * 0.03f + tempo * 2)); }, 4, a, b, oy, Hex(0xffffff, 80));
            } else {
                Nastro(materia::TERRA, Hex(0xb09a74), CX, M(46), a, b, oy, 44, 0.7f);
                Nastro(materia::ASFALTO, Hex(0x72727c), CX, M(12), a, b, oy, 8, 1.0f);
                for (int l = -1; l <= 1; l += 2) { Riga([&, l](float v) { return Centro(-v) + l * (Mezza(-v) - 4); }, 7, a, b, oy, Hex(0xf4f0e0, 210)); Riga([&, l](float v) { return Centro(-v) + l * Mezza(-v) * 0.5f; }, 6, a, b, oy, Hex(0xe8e4d4, 150), 72); }
                Riga(CX, 8, a, b, oy, Hex(0xf0c850, 210), 108);
            }
        }
        // moli tra strada e fiume
        for (size_t i = 1; i < sez.size(); i++) {
            if (sez[i].acqua == sez[i - 1].acqua) continue;
            float sy = SY(sez[i].y0);
            if (sy < HUD - 100 || sy > 1180) continue;
            float c = Centro(sez[i].y0);
            materia::Ombra({ c - 300, sy - 34, 600, 78 }, 0.5f, 20);
            materia::Lastra(materia::ASSI, { c - 300, sy - 36, 600, 72 }, Hex(0xa8784a), { 0, 0 }, 0.6f, 6);
            for (int k = -1; k <= 1; k += 2) for (int j = 0; j < 2; j++) { OmbraATerra(c + k * 290 + 5, sy - 20 + j * 46, 18, 12, 0.6f); materia::Asta({ c + k * 290.0f, sy - 52 + j * 46 }, { c + k * 290.0f, sy - 18 + j * 46 }, 22, Hex(0x7a5232)); }
            Scritta(sez[i].acqua ? "MOLO" : "RAMPA", c, sy, 28, Hex(0xffe8a0), 0);
        }
        // arrivo
        { float sy = SY(fine); if (sy > HUD - 200 && sy < 1180) { float c = Centro(fine), h = Mezza(fine); for (int k = 0; k < 20; k++) for (int r = 0; r < 2; r++) if ((k + r) % 2) DrawRectangle((int)(c - h + k * h / 10), (int)(sy - 40 + r * 40), (int)(h / 10) + 1, 40, WHITE); Scritta("BASE SEGRETA", c, sy - 90, 40, Hex(0xffd23a), 0); } }
        // alberi, sassi e case ai lati
        for (float wy = std::floor(camY / 150) * 150 + 1350; wy > camY - 300; wy -= 150) {
            for (int lato = -1; lato <= 1; lato += 2) {
                unsigned k = (unsigned)(wy / 150) * 2 + (lato > 0);
                if (Hash01(k * 13) < 0.35f) continue;
                float c, h; Forma(wy, c, h);
                float x = c + lato * (h + 140 + Hash01(k * 17) * 500);
                float u = Hash01(k * 19);
                float sy = SY(wy);
                if (Acqua(wy)) { OmbraATerra(x, sy + 34, 50, 16, 0.4f); arcade::Sprite(tCanne, x, sy, 0.9f, std::sin(tempo * 1.4f + k) * 3); continue; }
                if (u < 0.6f) { float g = 0.9f + Hash01(k * 23) * 0.5f; OmbraATerra(x + 26, sy + 52 * g, 84 * g, 40 * g, 0.6f); arcade::Sprite(tChioma[k % 3], x, sy, g); }
                else if (u < 0.8f) { OmbraATerra(x + 8, sy + 24, 56, 28, 0.6f); arcade::Sprite(tSassi, x, sy, 0.9f); }
                else { OmbraATerra(x + 20, sy + 60, 160, 90, 0.7f); arcade::Sprite(tCasa[k % 3], x, sy, 0.9f); }
            }
        }
        // olio e fumo
        for (auto& m : macchie) {
            float sy = SY(m.y);
            if (m.fumo) { float r = 90 + (2.2f - m.t) * 40; for (int i = 0; i < 7; i++) Sbuffo(m.x + std::cos(i * 0.9f) * r * 0.55f * (i > 0), sy + std::sin(i * 0.9f) * r * 0.5f * (i > 0), r * (0.62f + 0.12f * (i % 3)), Hex(0xe0e0e6, (unsigned char)(200 * std::min(1.0f, m.t))), i * 50 + tempo * 20); }
            else { for (int i = 0; i < 4; i++) DrawEllipse((int)(m.x + 26 * std::cos(i * 1.8f)), (int)(sy + 14 * std::sin(i * 1.8f)), 58, 32, Hex(0x14141c, 170)); DrawEllipse((int)m.x - 22, (int)sy - 12, 34, 10, Hex(0x7a6ab0, 90)); DrawEllipse((int)m.x + 20, (int)sy + 8, 22, 6, Hex(0x4a9a8a, 80)); }
        }
        for (auto& b : bombe) { float sy = SY(b.y); float r = 60 + 40 * (1.4f - b.t); DrawCircleLines((int)b.x, (int)sy, r, Hex(0xff3a2a)); DrawCircleV({ b.x, sy }, 20 * (1.4f - b.t) + 6, Hex(0x2a2a2a, 200)); }
        // veicoli
        for (auto& v : veic) {
            if (!v.vivo || v.tipo == CALABRONE) continue;
            float sy = SY(v.y);
            float sc = v.tipo == BARILE ? 0.75f : 0.97f;
            bool grosso = v.tipo == CAMION || v.tipo == FURGONE, inAcqua = v.tipo == BARRACUDA;
            if (inAcqua) Spuma(v.x, sy + 80, v.t + v.x); else OmbraATerra(v.x + 12, sy + (v.tipo == BARILE ? 26 : 16), v.tipo == BARILE ? 34 : grosso ? 84 : 64, v.tipo == BARILE ? 18 : grosso ? 150 : 106, 0.75f);
            if (!DisegnaGrafica(Elem("nemici", v.tipo), { v.x, sy }, 200, "fermo", tempo, false))
                arcade::Sprite(tVei[v.tipo], v.x, sy + (inAcqua ? std::sin(tempo * 9 + v.x) * 2 : 0), sc, v.tipo == BARILE ? std::sin(v.t * 5) * 14 : v.vx * 0.02f);
            if (v.tipo == LAMA && v.giro > 0) Bagliore(v.x + (v.x < ex ? 60 : -60), sy, 40 + 50 * v.giro, Hex(0xff5a3a, (unsigned char)(120 + 80 * std::min(1.3f, v.giro))));
        }
        // l'Ombra
        if (!InMorte()) {
            float sy = SY(ey);
            if (tInv <= 0 || ((int)(tempo * 12)) % 2) {
                if (barca) Spuma(ex, sy + 84, 0); else { OmbraATerra(ex + 12, sy + 16, 66, 106, 0.8f); if (vel > 200) for (int l = -1; l <= 1; l += 2) Sbuffo(ex + l * 34 + 6 * std::sin(tempo * 30 + l), sy + 112 + std::fmod(tempo * 160, 30.0f), 12, Hex(0xc8c8c8, 60), tempo * 200); }
                if (!EroeProprio({ ex, sy }, 220, barca ? "barca" : "fermo")) arcade::Sprite(barca ? tBarca[0] : tAuto[0], ex, sy, 1.0f, spinta * -0.01f);
            }
        }
        // colpi
        for (auto& c : colpi) {
            float sy = SY(c.y);
            if (c.missile) { Pallottola({ c.x, sy }, { 0, -900 }, Hex(0xffa03a)); materia::Asta({ c.x, sy + 18 }, { c.x, sy - 24 }, 13, Hex(0xd8dce4)); DrawTriangle({ c.x, sy - 40 }, { c.x - 6, sy - 24 }, { c.x + 6, sy - 24 }, Hex(0xc83a2a)); Fiammata({ c.x, sy + 18 }, 16, -46, tempo, 1, 0, false); }
            else Pallottola({ c.x, sy }, { 0, -900 }, Hex(0xffd040));
        }
        // l'elicottero vola sopra a tutto
        for (auto& v : veic) {
            if (!v.vivo || v.tipo != CALABRONE) continue;
            float sy = SY(v.y);
            OmbraATerra(v.x + 70, sy + 110, 80, 90, 0.5f);
            if (!DisegnaGrafica(Elem("nemici", v.tipo), { v.x, sy }, 240, "fermo", tempo, false)) arcade::Sprite(tVei[CALABRONE], v.x, sy + std::sin(tempo * 3) * 4, 0.92f, v.vx * -0.02f);
            for (int i = 0; i < 3; i++) arcade::Sprite(tElica, v.x, sy - 30, 1.05f, tempo * 1400 + i * 14, ConAlfa(WHITE, 0.6f - 0.18f * i));
        }
        if (notte) {   // buio con i fari dell'Ombra
            float sy = SY(ey);
            Buio({ ex, sy - 190 }, 150, 760, 0.80f, Hex(0xfff0c0, 34));
            for (int l = -1; l <= 1; l += 2) { Bagliore(ex + l * 34, sy - 108, 34, Hex(0xfff4d0, 170)); Bagliore(ex + l * 40, sy - 250, 150, Hex(0xfff0c0, 50)); }
        }
    }
    void HudExtra() override {
        Scritta("ARMA", 430, 24, 22, Hex(0xa8f0a0), -1);
        Scritta(arma == NIENTE ? "solo mitragliatrici" : std::string(NOMI_ARMI[arma]) + " x" + std::to_string(cariche), 430, 58, 28, arma == NIENTE ? Hex(0xc8c8d0) : Hex(0xffd23a), -1);
        Scritta("ALLA BASE", 1260, 24, 22, Hex(0xffe066), -1);
        float f = Clamp(ey / std::max(1.0f, fine), 0.0f, 1.0f);
        DrawRectangleRounded({ 1260, 50, 240, 20 }, 0.5f, 6, Hex(0x1a1a2a));
        DrawRectangleRounded({ 1260, 50, 240 * f, 20 }, 0.5f, 6, Hex(0x5ad8e8));
        Scritta(std::to_string((int)(vel * 0.25f)) + " km/h", 1520, 60, 24, WHITE, -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tAuto[0], x, y, 0.16f * s, 90); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaOmbra() { return std::unique_ptr<GiocoArcade>(new Ombra()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaOmbra() { return sala::CreaOmbra(); }
}  // namespace arcade
