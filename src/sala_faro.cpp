// CURVA DEL FARO - corsa in prospettiva con giro di qualifica e sorpassi (genere delle corse "da dietro l'auto", 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Nina guida la Saetta, una piccola monoposto rossa e crema. Ogni livello e' un circuito: prima un giro di
// qualifica da sola contro il tempo (piu' sei veloce, piu' parti avanti), poi la gara contro le altre monoposto,
// con il tempo che si allunga a ogni giro. Curve, salite e discese; fuori strada si rallenta e i cartelli, le palme
// e le rocce fanno male. Due marce (bassa per partire, alta per la velocita'): automatiche o a mano.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

constexpr float SEG = 200, ROADW = 2000, CAMH = 1000, DEPTH = 0.84f, PZ = CAMH * DEPTH, MAXV = 12000, CENTRI = 0.3f;
constexpr float OY = 440, HY = 560;   // orizzonte e scala verticale della proiezione
constexpr int VISTA = 260, NR = 6;
enum { PALMA, PINO, ROCCIA, FARO, CARTELLO1, CARTELLO2, CARTELLO3, CESPUGLIO, CASETTA, LAMPIONE, PORTALE, NDECO };
const float LARGO[NDECO] = { 1150, 950, 1000, 1400, 1500, 1500, 1500, 650, 1700, 420, 5200 };   // larghezza nel mondo
const char* NOMI_R[NR] = { "Ciclone Blu", "Vespa Gialla", "Smeraldo", "Lampone", "Argento", "Notte Viola" };
const char* COL_R[NR] = { "#2a6ae8", "#f0c82a", "#2ab86a", "#e84a8a", "#c8ccd8", "#7a4ad8" };

struct Seg { float curva, y0, y1; };
struct Deco { int seg, tipo; float off; };
struct Rivale { float dist, x, vel, base, tx; int tipo; float botto; };
struct Proj { float x, y, w, s; };

class Faro : public Sala {
public:
    const char* Nome() const override { return "faro"; }
    std::string Titolo() const override { return "Curva del Faro"; }
    std::string NomeEroe() const override { return "Nina"; }
    const char* Missione() const override { return "Qualificati e vinci la gara: il tempo si allunga a ogni giro!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Su / pulsante: accelera  -  Giu': frena  -  Sinistra e destra: sterza",
                 "Spazio / Z: cambia marcia (bassa per partire, alta per correre) se il cambio e' a mano",
                 "Mouse: tieni premuto per accelerare, sposta il mouse per sterzare",
                 "Nelle curve strette rallenta! Fuori strada si va piano e gli ostacoli ti fanno uscire di strada" };
    }
    json GeneralePredefinito() const override {
        return { { "carrozzeria", "#e83a2a" }, { "fascia", "#fff0c8" }, { "casco", "#2a8ae8" }, { "numero", "#1a1a2a" },
                 { "cambioAutomatico", 1 }, { "puntiSorpasso", 50 }, { "puntiPosizione", 600 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("carrozzeria", "Colore della Saetta"), Cn("fascia", "Colore delle fasce"), Cn("casco", "Colore del casco di Nina"), Cn("numero", "Colore del numero"),
                             N("cambioAutomatico", "Cambio automatico (0 = a mano)", 0, 1, 1), N("puntiSorpasso", "Punti per ogni sorpasso", 0, 2000, 10),
                             N("puntiPosizione", "Punti all'arrivo per ogni posizione guadagnata", 0, 5000, 50) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        struct L { const char* nome; int scen, giri, lungo; float curve, colline, velr; const char *c1, *c2, *e1, *e2, *asf, *nebbia; int mare; };
        const L l[10] = {
            { "La Curva del Faro", 0, 2, 1100, 0.45f, 0.2f, 0.78f, "#3a8ae8", "#bfe6ff", "#5ab84a", "#4aa83a", "#6a6a72", "#cfe8f8", 1 },
            { "La Collina dei Pini", 1, 2, 1300, 0.55f, 0.6f, 0.80f, "#4a9ae8", "#d8f0ff", "#4aa84a", "#3a983a", "#66666e", "#d8ecf0", 0 },
            { "Lungomare al tramonto", 0, 3, 1100, 0.6f, 0.3f, 0.82f, "#e86a4a", "#ffd08a", "#6aa84a", "#5a983a", "#5a5a66", "#ffc8a0", 1 },
            { "Il Canyon Rosso", 2, 2, 1500, 0.7f, 0.5f, 0.84f, "#4a8ad8", "#f8e0b8", "#d8a060", "#c89050", "#6a5a5a", "#f8d8b0", 0 },
            { "Vigneti d'autunno", 1, 3, 1300, 0.7f, 0.7f, 0.85f, "#6a8ac8", "#f0e0c8", "#a8a040", "#98903a", "#605e66", "#e8d8c0", 0 },
            { "Notte in citta'", 3, 3, 1200, 0.8f, 0.2f, 0.86f, "#0a0a2a", "#2a2a5a", "#2a3a4a", "#22323f", "#3a3a48", "#1a1a3a", 0 },
            { "Il Passo della Neve", 4, 2, 1700, 0.85f, 0.9f, 0.87f, "#5a8ad8", "#e8f4ff", "#e8f0f8", "#d8e4f0", "#5a5e6a", "#eef6ff", 0 },
            { "Isole e scogliere", 0, 3, 1400, 0.9f, 0.6f, 0.88f, "#2a7ad8", "#a8e0ff", "#5ab85a", "#4aa84a", "#686870", "#c0e4f8", 1 },
            { "Il deserto di mezzanotte", 2, 3, 1500, 0.95f, 0.5f, 0.89f, "#0a1430", "#3a2a5a", "#7a5a4a", "#6a4a3a", "#3a3a44", "#2a2040", 0 },
            { "Il Gran Premio del Faro", 0, 4, 1600, 1.0f, 0.8f, 0.90f, "#3a7ae8", "#c8ecff", "#5ab84a", "#4aa83a", "#6a6a72", "#d0ecf8", 1 },
        };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", l[k].nome }, { "scenario", l[k].scen }, { "giri", l[k].giri }, { "lunghezza", l[k].lungo }, { "curve", l[k].curve }, { "colline", l[k].colline },
                          { "velocitaRivali", l[k].velr }, { "rivali", 7 }, { "tolleranza", 1.0 }, { "cielo", l[k].c1 }, { "cielo2", l[k].c2 }, { "erba", l[k].e1 }, { "erba2", l[k].e2 },
                          { "asfalto", l[k].asf }, { "nebbia", l[k].nebbia }, { "mare", l[k].mare }, { "bonus", 2000 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("scenario", "Paesaggio (0 costa, 1 colline, 2 canyon, 3 citta', 4 neve)", 0, 4, 1), N("giri", "Giri di gara", 1, 9, 1),
                             N("lunghezza", "Lunghezza del circuito (pezzi di strada)", 400, 5000, 50), N("curve", "Quanto curvo (0..1)", 0, 1, 0.05, "%.2f"),
                             N("colline", "Salite e discese (0..1)", 0, 1, 0.05, "%.2f"), N("velocitaRivali", "Velocita' dei rivali (x)", 0.4, 1.2, 0.01, "%.2f"),
                             N("rivali", "Quanti rivali", 0, 11, 1), N("tolleranza", "Tempo a disposizione (x)", 0.5, 3, 0.05, "%.2f"),
                             Cn("cielo", "Colore del cielo in alto"), Cn("cielo2", "Colore del cielo all'orizzonte"), Cn("erba", "Colore del prato"), Cn("erba2", "Prato (strisce)"),
                             Cn("asfalto", "Colore dell'asfalto"), Cn("nebbia", "Colore della foschia"), N("mare", "Mare all'orizzonte (0/1)", 0, 1, 1) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Monoposto rivali", true, "Le auto avversarie: nome, colore e quanto vanno forte.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 50, 130, 1) }), NR, NR, "Auto"));
        json s = json::array();
        for (int k = 0; k < NR; k++) s.push_back({ { "nome", NOMI_R[k] }, { "colore", COL_R[k] }, { "velocita", 94 + (k * 3) % 8 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "fa_rosso", "Semaforo rosso" }, { "fa_verde", "Semaforo verde" }, { "fa_marcia", "Cambio marcia" }, { "fa_sorpasso", "Sorpasso" },
                 { "fa_botto", "Incidente" }, { "fa_stridio", "Gomme che stridono" }, { "fa_giro", "Giro completato" }, { "fa_erba", "Fuori strada" }, { "fa_urto", "Urto leggero" } };
    }
    void CreaSuoni() override {
        CreaSuono("fa_rosso", 0.3f, [](float t) { return 0.14f * Onda(1, 440 * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("fa_verde", 0.7f, [](float t) { return 0.16f * Onda(1, 880 * t) * Inviluppo(t, 0, 0.7f, 1.2f); });
        CreaSuono("fa_marcia", 0.15f, [](float t) { return 0.12f * Onda(0, (300 - 600 * t) * t) * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("fa_sorpasso", 0.35f, [](float t) { return 0.1f * Onda(3, (700 + 1400 * t) * t) * Inviluppo(t, 0, 0.35f, 1.5f); });
        CreaSuono("fa_botto", 0.9f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 0.9f, 2.4f) + 0.15f * Onda(0, (90 - 60 * t) * t) * Inviluppo(t, 0, 0.6f, 1.6f); });
        CreaSuono("fa_stridio", 0.35f, [](float t) { return 0.06f * Onda(2, (1900 + 300 * std::sin(t * 90)) * t) * Inviluppo(t, 0, 0.35f, 1.5f); });
        CreaSuono("fa_giro", 0.6f, [](float t) { static const float m[] = { 659, 784, 988, 1319 }; int n = std::min(3, (int)(t * 7)); return 0.14f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("fa_erba", 0.2f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.2f, 1.5f); });
        CreaSuono("fa_urto", 0.25f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.25f, 3) + 0.1f * Onda(0, 120 * t) * Inviluppo(t, 0, 0.2f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Nina - Curva del Faro", 150, 8, "E5:1 G5:1 A5:1 B5:1 A5:2 G5:1 E5:1 D5:1 E5:1 G5:2 E5:2 C5:1 D5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 E5:4",
                    "E3:2 C3:2 D3:2 B2:2 E3:2 C3:2 A2:2 B2:2", "E1:1 E2:1 C1:1 C2:1 D1:1 D2:1 B0:1 B1:1", "KhShKhShKhShKKSh", 3, 1),
            Componi("Nina - Rettilineo", 164, 8, "A4:1 C5:1 E5:1 A5:1 G5:1 E5:1 C5:1 E5:1 F5:2 E5:1 D5:1 C5:2 D5:2 E5:1 E5:1 G5:1 A5:1 B5:1 A5:1 G5:1 E5:1 A5:4",
                    "A2:2 F2:2 C3:2 G2:2 A2:2 F2:2 D3:2 E2:2", "A0:1 A1:1 F0:1 F1:1 C1:1 C2:1 G0:1 G1:1", "KhShKhShKhShKhSS", 3, 1),
            Componi("Nina - Notte di luci", 128, 8, "D5:2 F5:1 A5:1 C6:2 A5:1 F5:1 G5:2 E5:2 C5:1 E5:1 G5:1 Bb5:1 A5:2 F5:2 D5:1 F5:1 A5:1 F5:1 E5:1 C5:1 D5:4",
                    "D3:2 Bb2:2 C3:2 A2:2 D3:2 Bb2:2 G2:2 A2:2", "D1:1 D2:1 Bb0:1 Bb1:1 C1:1 C2:1 A0:1 A1:1", "K.hSK.hSKKhSK.hS"),
            Componi("Nina - Podio", 120, 8, "C5:1 E5:1 G5:1 C6:2 G5:1 A5:1 F5:2 A5:1 C6:1 B5:2 G5:2 E5:1 G5:1 C6:1 E6:1 D6:1 B5:1 G5:1 B5:1 C6:4",
                    "C3:2 F2:2 G2:2 E2:2 C3:2 F2:2 G2:2 C3:2", "C1:1 G0:1 F0:1 C1:1 G0:1 D1:1 E0:1 B0:1", "K.hSK.hSK.hSKKSS"),
        };
    }

    // ---------------- stato ----------------
    std::vector<Seg> segs;
    std::vector<Deco> deco;
    std::vector<std::vector<int>> decoDi;   // per ogni pezzo, gli indici delle decorazioni
    std::vector<Rivale> riv;
    float L = 1, dist = 0, px = 0, vel = 0, tGara = 0, tGiro = 0, tVia = 0, botto = 0, sterzo = 0, cielo = 0, tStrid = 0, tErba = 0, tMarcia = 0;
    int fase = 0, griglia = 8, marcia = 0, giroFatto = 0, davanti = 0, posArrivo = 0;
    Texture2D tSaetta[3]{}, tAuto[NR][3]{}, tDeco[NDECO]{}, tColli[3]{};
    std::string firma;

    // ---------------- grafica ----------------
    static void DipingiMonoposto(K& c, const std::string& b, const std::string& f, const std::string& casco, const std::string& num, int lato) {
        // vista da dietro, 512 x 300, ruote a terra in y = 286
        float s = lato == 1 ? -1.0f : lato == 2 ? 1.0f : 0.0f;
        Ovale(c, 256, 286, 236, 14, "rgba(0,0,0,0.35)", 0, false);
        auto Ruota = [&](float x) {
            Rett(c, x - 52, 168, 104, 120, 22, "#1e1e24");
            for (int i = 0; i < 5; i++) Linea(c, x - 44, 184 + i * 22.0f, x + 44, 184 + i * 22.0f, 4, "#34343c");
            Rett(c, x - 52, 168, 104, 18, 8, "#3a3a44", false);
        };
        Ruota(72); Ruota(440);
        c.save(); c.translate(256, 250); c.rotate(s * 0.04f); c.translate(-256 + s * 10, -250);
        // fondo e diffusore
        Poli(c, { 120, 250, 392, 250, 372, 282, 140, 282 }, "#2a2a32");
        for (int i = 0; i < 6; i++) Linea(c, 170 + i * 34.0f, 254, 166 + i * 36.0f, 280, 4, "#18181e");
        // pance laterali
        Poli(c, { 118, 252, 150, 170, 210, 150, 302, 150, 362, 170, 394, 252 }, b);
        Poli(c, { 130, 246, 156, 186, 356, 186, 382, 246 }, sh(b, -0.18f), false);
        // fascia e numero
        Rett(c, 196, 190, 120, 50, 14, f);
        Tondo(c, 256, 215, 20, "#ffffff");
        Linea(c, 248, 204, 258, 200, 5, num); Linea(c, 258, 200, 258, 230, 5, num);   // il numero 1
        // fanalino e scarichi
        Rett(c, 238, 244, 36, 12, 4, "#ff3a2a"); c.glow(14, "#ff3a2a"); Rett(c, 240, 246, 32, 8, 3, "#ff8a6a", false); c.noGlow();
        Tondo(c, 190, 262, 10, "#4a4a52"); Tondo(c, 190, 262, 5, "#121216", false);
        Tondo(c, 322, 262, 10, "#4a4a52"); Tondo(c, 322, 262, 5, "#121216", false);
        // presa d'aria e casco
        Poli(c, { 212, 152, 226, 96, 286, 96, 300, 152 }, sh(b, 0.08f));
        Ovale(c, 256 + s * 6, 108, 40, 38, casco);
        Rett(c, 222 + s * 6, 104, 68, 16, 7, f, false);
        Lucido(c, 240 + s * 6, 92, 14, 8);
        // alettone posteriore
        Rett(c, 150, 118, 14, 70, 4, "#2a2a32"); Rett(c, 348, 118, 14, 70, 4, "#2a2a32");
        Rett(c, 92, 66, 328, 38, 10, b);
        Rett(c, 92, 66, 328, 12, 6, f, false);
        Rett(c, 86, 54, 22, 74, 6, sh(b, -0.25f)); Rett(c, 404, 54, 22, 74, 6, sh(b, -0.25f));
        Lucido(c, 180, 76, 40, 6, 0);
        c.restore();
    }
    void PreparaGrafica() override {
        std::string b = Esa(ColoreDi(Gen(), "carrozzeria", Hex(0xe83a2a))), f = Esa(ColoreDi(Gen(), "fascia", Hex(0xfff0c8))), ca = Esa(ColoreDi(Gen(), "casco", Hex(0x2a8ae8))),
                    nu = Esa(ColoreDi(Gen(), "numero", Hex(0x1a1a2a)));
        std::string fi = b + f + ca + nu;
        for (int k = 0; k < NR; k++) fi += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x2a6ae8)));
        if (fi == firma && tColli[0].id) return;
        firma = fi;
        for (int l = 0; l < 3; l++) { Libera(tSaetta[l]); tSaetta[l] = Dipinto(512, 300, [&](K& c) { DipingiMonoposto(c, b, f, ca, nu, l); }); }
        for (int k = 0; k < NR; k++) {
            std::string rc = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x2a6ae8)));
            const char* fasce[NR] = { "#ffffff", "#2a2a2a", "#f0f0a0", "#ffffff", "#2a4ad8", "#f0c82a" };
            const char* caschi[NR] = { "#f0f0f0", "#e83a2a", "#f0c82a", "#2a2a3a", "#e84a2a", "#5af0d8" };
            for (int l = 0; l < 3; l++) { Libera(tAuto[k][l]); tAuto[k][l] = Dipinto(512, 300, [&](K& c) { DipingiMonoposto(c, rc, fasce[k], caschi[k], "#2a2a2a", l); }); }
        }
        // ---- decorazioni a bordo strada ----
        Libera(tDeco[PALMA]); tDeco[PALMA] = Dipinto(320, 480, [&](K& c) {
            Curva(c, 160, 476, 140, 300, 178, 120, 26, "#8a5a32");
            for (int i = 0; i < 12; i++) Linea(c, 150 + (i % 2) * 6.0f, 460 - i * 28.0f, 168 + (i % 2) * 6.0f, 452 - i * 28.0f, 4, "#6a4222");
            for (int i = 0; i < 7; i++) {
                float a = -PI_F + i * PI_F / 6, ex = 178 + std::cos(a) * 140, ey = 128 + std::sin(a) * 60 + 50;
                Curva(c, 178, 118, 178 + std::cos(a) * 70, 70 + std::sin(a) * 30, ex, ey, 24, i % 2 ? "#3a9a3a" : "#4ab84a");
            }
            Tondo(c, 166, 132, 12, "#7a4a22"); Tondo(c, 188, 136, 12, "#7a4a22");
        });
        Libera(tDeco[PINO]); tDeco[PINO] = Dipinto(320, 480, [&](K& c) {
            Rett(c, 146, 380, 28, 96, 6, "#6a4222");
            for (int i = 0; i < 4; i++) { float y = 380 - i * 84.0f, w = 140 - i * 26.0f; Poli(c, { 160 - w, y, 160 + w, y, 160, y - 130 }, i % 2 ? "#2a7a4a" : "#358a52"); }
            Poli(c, { 110, 230, 160, 160, 150, 240 }, "#4aa86a", false);
        });
        Libera(tDeco[ROCCIA]); tDeco[ROCCIA] = Dipinto(360, 240, [&](K& c) {
            Poli(c, { 20, 236, 40, 120, 110, 60, 200, 40, 290, 90, 340, 180, 346, 236 }, "#8a7a6a");
            Poli(c, { 110, 60, 200, 40, 230, 120, 140, 150 }, "#a8988a", false);
            Poli(c, { 230, 120, 290, 90, 340, 180, 260, 200 }, "#6a5a4a", false);
            Ovale(c, 80, 226, 50, 14, "#5aa84a", 0, false); Ovale(c, 300, 230, 44, 10, "#5aa84a", 0, false);
        });
        Libera(tDeco[FARO]); tDeco[FARO] = Dipinto(300, 760, [&](K& c) {
            Poli(c, { 40, 756, 260, 756, 240, 690, 60, 690 }, "#8a7a6a");
            Poli(c, { 80, 690, 220, 690, 196, 200, 104, 200 }, "#ffffff");
            for (int i = 0; i < 4; i++) { float y0 = 640 - i * 120.0f, k0 = (690 - y0) / 490, k1 = (690 - y0 + 50) / 490; Poli(c, { 80 + 24 * k0, y0, 220 - 24 * k0, y0, 220 - 24 * k1, y0 - 50, 80 + 24 * k1, y0 - 50 }, "#e83a2a", false); }
            Rett(c, 86, 184, 128, 24, 6, "#3a3a44");
            Rett(c, 108, 112, 84, 72, 10, "#f8f0a0"); c.glow(30, "#fff0a0"); Rett(c, 118, 122, 64, 52, 8, "#fffad8", false); c.noGlow();
            Poli(c, { 96, 116, 204, 116, 150, 56 }, "#e83a2a"); Tondo(c, 150, 52, 10, "#3a3a44");
            Rett(c, 128, 560, 44, 70, 20, "#3a4a6a");
        });
        auto Cartello = [&](int tipo) {
            return Dipinto(560, 380, [&](K& c) {
                Rett(c, 90, 250, 24, 126, 4, "#5a5a62"); Rett(c, 446, 250, 24, 126, 4, "#5a5a62");
                const char* fondo = tipo == 0 ? "#ffd23a" : tipo == 1 ? "#2a8ae8" : "#2ab86a";
                Rett(c, 16, 16, 528, 250, 18, fondo);
                Rett(c, 32, 32, 496, 218, 12, sh(fondo, 0.25f), false);
                if (tipo == 0) {   // gelato
                    Poli(c, { 230, 150, 330, 150, 280, 246 }, "#d8a050"); for (int i = 0; i < 3; i++) Linea(c, 244 + i * 22.0f, 160, 270 + i * 14.0f, 220, 4, "#b8803a");
                    Tondo(c, 258, 124, 40, "#ff8ab8"); Tondo(c, 304, 124, 40, "#fff0c8"); Tondo(c, 280, 86, 40, "#8a5a3a"); Tondo(c, 284, 50, 10, "#e83a2a");
                    for (int i = 0; i < 2; i++) { Rett(c, 60 + i * 340.0f, 90, 100, 22, 10, "#e83a2a", false); Rett(c, 60 + i * 340.0f, 130, 100, 22, 10, "#e83a2a", false); }
                } else if (tipo == 1) {   // pesce
                    Ovale(c, 270, 140, 120, 64, "#f0a03a"); Poli(c, { 380, 140, 460, 80, 460, 200 }, "#f0a03a");
                    Occhi(c, 210, 128, 0, 16, 0.2f, 0, "#1a1a1a"); Bocca(c, 172, 156, 24, 0);
                    for (int i = 0; i < 3; i++) Curva(c, 250 + i * 40.0f, 90, 270 + i * 40.0f, 140, 250 + i * 40.0f, 190, 6, "#d8802a");
                    for (int i = 0; i < 5; i++) Tondo(c, 70 + (i % 2) * 30.0f, 60 + i * 36.0f, 8 + i % 3 * 3, "#d8f0ff", false);
                } else {   // gomma a scacchi
                    Tondo(c, 170, 141, 90, "#2a2a32"); Tondo(c, 170, 141, 50, "#c8ccd8"); Tondo(c, 170, 141, 16, "#5a5a62");
                    for (int r = 0; r < 4; r++) for (int k = 0; k < 6; k++) if ((r + k) % 2 == 0) Rett(c, 290 + k * 36.0f, 70 + r * 36.0f, 36, 36, 0, "#1a1a1a", false);
                    Rett(c, 290, 70, 216, 144, 4, "rgba(0,0,0,0)");
                }
            });
        };
        for (int k = 0; k < 3; k++) { Libera(tDeco[CARTELLO1 + k]); tDeco[CARTELLO1 + k] = Cartello(k); }
        Libera(tDeco[CESPUGLIO]); tDeco[CESPUGLIO] = Dipinto(320, 200, [&](K& c) {
            Tondo(c, 90, 140, 60, "#3a8a3a"); Tondo(c, 230, 140, 64, "#3a8a3a"); Tondo(c, 160, 110, 80, "#4aa84a");
            for (int i = 0; i < 6; i++) Tondo(c, 80 + i * 34.0f, 90 + (i % 3) * 30.0f, 8, i % 2 ? "#ff8ab8" : "#fff0a0", false);
        });
        Libera(tDeco[CASETTA]); tDeco[CASETTA] = Dipinto(480, 400, [&](K& c) {
            Rett(c, 50, 170, 380, 226, 6, "#f0d8a8");
            Poli(c, { 26, 180, 240, 40, 454, 180 }, "#c8543a");
            for (int i = 0; i < 3; i++) { Rett(c, 80 + i * 120.0f, 220, 70, 70, 6, "#ffe890"); Linea(c, 115 + i * 120.0f, 220, 115 + i * 120.0f, 290, 4, "#8a5a3a"); }
            Rett(c, 200, 300, 80, 96, 8, "#8a5a3a"); Rett(c, 320, 60, 40, 80, 4, "#8a5a4a");
        });
        Libera(tDeco[LAMPIONE]); tDeco[LAMPIONE] = Dipinto(160, 560, [&](K& c) {
            Rett(c, 66, 80, 18, 476, 6, "#3a3a4a"); Rett(c, 50, 520, 50, 36, 8, "#2a2a3a");
            Curva(c, 75, 90, 75, 30, 128, 40, 12, "#3a3a4a");
            c.glow(30, "#fff0a0"); Ovale(c, 128, 52, 26, 12, "#fff6c8"); c.noGlow();
        });
        Libera(tDeco[PORTALE]); tDeco[PORTALE] = Dipinto(1040, 300, [&](K& c) {
            Rett(c, 20, 40, 44, 256, 6, "#c8ccd8"); Rett(c, 976, 40, 44, 256, 6, "#c8ccd8");
            Rett(c, 10, 20, 1020, 90, 14, "#2a2a3a");
            for (int r = 0; r < 2; r++) for (int k = 0; k < 28; k++) if ((r + k) % 2 == 0) Rett(c, 30 + k * 35.0f, 30 + r * 35.0f, 35, 35, 0, "#ffffff", false);
        });
        // colline lontane (3 tinte: verdi, rosse, notte)
        const char* tinte[3][2] = { { "#6aa86a", "#4a8a5a" }, { "#c87a4a", "#a85a3a" }, { "#3a3a6a", "#2a2a4a" } };
        for (int k = 0; k < 3; k++) {
            Libera(tColli[k]); tColli[k] = Dipinto(1920, 300, [&](K& c) {
                c.beginPath(); c.moveTo(0, 300);
                for (int i = 0; i <= 64; i++) { float x = i * 30.0f; float u = x / 1920 * 2 * PI_F; c.lineTo(x, 150 - 70 * std::sin(u * 3) - 40 * std::sin(u * 7 + 1) * std::sin(u * 2)); }
                c.lineTo(1920, 300); c.closePath(); c.fillStyle(lg(0, 60, 0, 300, { tinte[k][0], tinte[k][1] })); c.fill();
                c.beginPath(); c.moveTo(0, 300);
                for (int i = 0; i <= 64; i++) { float x = i * 30.0f; float u = x / 1920 * 2 * PI_F; c.lineTo(x, 230 - 40 * std::sin(u * 5 + 2) - 20 * std::sin(u * 13)); }
                c.lineTo(1920, 300); c.closePath(); c.fillStyle(V(sh(tinte[k][1], -0.1f))); c.fill();
            });
        }
    }

    // ---------------- circuito ----------------
    void Pezzo(Caso& r, int entra, int resta, int esce, float curva, float alto) {
        float y = segs.empty() ? 0 : segs.back().y1, yf = y + alto, n = (float)(entra + resta + esce);
        int tot = entra + resta + esce;
        for (int i = 0; i < tot; i++) {
            float cu = i < entra ? curva * (i / (float)entra) : i < entra + resta ? curva : curva * (1 - (i - entra - resta) / (float)esce);
            float u0 = i / n, u1 = (i + 1) / n;
            auto Ease = [](float u) { return (-std::cos(u * PI_F) / 2) + 0.5f; };
            segs.push_back({ cu, y + (yf - y) * Ease(u0), y + (yf - y) * Ease(u1) });
        }
        (void)r;
    }
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 42);
        int lungo = std::max(400, IntDi(Liv(), "lunghezza", 1200));
        float cv = NumDi(Liv(), "curve", 0.5f), co = NumDi(Liv(), "colline", 0.3f);
        segs.clear();
        Pezzo(r, 10, 60, 10, 0, 0);
        while ((int)segs.size() < lungo - 120) {
            int tipo = r.I(0, 9);
            int n = r.I(25, 70);
            float alto = (r.F() < co ? r.F(-1, 1) : 0) * 9000 * co;
            if (tipo < 3) Pezzo(r, 10, n, 10, 0, alto);
            else { float c = (r.P(0.5f) ? 1 : -1) * r.F(1.5f, 2 + 4.2f * cv); Pezzo(r, r.I(15, 30), n, r.I(15, 30), c, alto); }
        }
        float y = segs.back().y1;
        Pezzo(r, 20, 60, 20, 0, -y);
        Pezzo(r, 5, (int)std::max<size_t>(10, lungo - segs.size() > 0 ? 10 : 10), 5, 0, 0);
        L = segs.size() * SEG;
        // decorazioni
        deco.clear();
        int scen = IntDi(Liv(), "scenario", 0);
        std::vector<int> scelta;
        switch (scen) {
        case 0: scelta = { PALMA, PALMA, PALMA, ROCCIA, CESPUGLIO, CARTELLO1, CARTELLO2 }; break;
        case 1: scelta = { PINO, PINO, PINO, CESPUGLIO, CASETTA, CARTELLO3, CARTELLO1 }; break;
        case 2: scelta = { ROCCIA, ROCCIA, ROCCIA, CESPUGLIO, CARTELLO3, CARTELLO2 }; break;
        case 3: scelta = { CASETTA, CASETTA, CARTELLO1, CARTELLO2, CARTELLO3, PALMA }; break;
        default: scelta = { PINO, PINO, PINO, ROCCIA, CASETTA }; break;
        }
        int ns = (int)segs.size();
        deco.push_back({ 0, PORTALE, 0 });
        for (int i = 20; i < ns - 10; i++) {
            if (scen == 3 && i % 12 == 0) { deco.push_back({ i, LAMPIONE, -1.25f }); deco.push_back({ i, LAMPIONE, 1.25f }); }
            if (r.P(0.16f)) {
                int t = scelta[r.I(0, (int)scelta.size() - 1)];
                float lato = r.P(0.5f) ? 1 : -1;
                if (segs[i].curva * lato < 0 && t >= CARTELLO1 && t <= CARTELLO3) lato = -lato;   // i cartelli all'esterno delle curve
                deco.push_back({ i, t, lato * r.F(1.45f, 3.6f) });
            }
        }
        if (scen == 0) {   // il faro, sulla curva piu' stretta
            int best = 0; for (int i = 0; i < ns; i++) if (std::fabs(segs[i].curva) > std::fabs(segs[best].curva)) best = i;
            deco.push_back({ best, FARO, segs[best].curva > 0 ? -2.6f : 2.6f });
        }
        decoDi.assign(ns, {});
        for (int i = 0; i < (int)deco.size(); i++) decoDi[deco[i].seg].push_back(i);
        fase = 0; griglia = 8; cielo = 0;
        Rinasci();
    }
    float TempoGiro() const { return L / MAXV; }
    void PreparaQualifica() {
        fase = 0; dist = -PZ * 0.2f; px = 0; vel = 0; marcia = 0; botto = 0; sterzo = 0; giroFatto = 0;
        tGara = TempoGiro() * 2.4f * NumDi(Liv(), "tolleranza", 1.0f); tGiro = 0;
        riv.clear();
        float vr = NumDi(Liv(), "velocitaRivali", 0.8f);
        for (int i = 0; i < 4; i++) {   // un po' di traffico durante la qualifica
            int tp = i % NR;
            float v = MAXV * vr * 0.72f * NumDi(Elem("nemici", tp), "velocita", 100) / 100;
            riv.push_back({ L * (0.12f + 0.22f * i), (i % 2 ? 0.45f : -0.45f), v, v, (i % 2 ? 0.45f : -0.45f), tp, 0 });
        }
    }
    void PreparaGara() {
        fase = 1; tVia = 3.2f; px = griglia % 2 ? 0.45f : -0.45f; vel = 0; marcia = 0; botto = 0; sterzo = 0; giroFatto = 0;
        dist = -300 - (griglia - 1) * 520.0f - PZ;
        tGara = TempoGiro() * 1.6f * NumDi(Liv(), "tolleranza", 1.0f); tGiro = 0;
        riv.clear();
        int n = IntDi(Liv(), "rivali", 7);
        float vr = NumDi(Liv(), "velocitaRivali", 0.8f);
        int slot = 1;
        for (int i = 0; i < n; i++) {
            if (slot == griglia) slot++;
            int tp = i % NR;
            float v = MAXV * vr * (1.0f - 0.025f * (slot - 1)) * NumDi(Elem("nemici", tp), "velocita", 100) / 100;
            float x = slot % 2 ? 0.45f : -0.45f;
            riv.push_back({ -300 - (slot - 1) * 520.0f, x, 0, v, x, tp, 0 });
            slot++;
        }
        davanti = Davanti();
    }
    void Rinasci() override { if (fase == 0) PreparaQualifica(); else PreparaGara(); }
    void StatoExtra(json& j) const override { j["fase"] = fase; j["griglia"] = griglia; }
    void RipristinaExtra(const json& j) override {
        if (j.contains("fase") && j["fase"].get<int>() != 0) { griglia = j.value("griglia", 8); PreparaGara(); fase = j["fase"].get<int>(); }
    }

    int NS() const { return (int)segs.size(); }
    int SegDi(float z) const { int i = (int)std::floor(Avvolgi(z, L) / SEG); return std::min(std::max(i, 0), NS() - 1); }
    float YDi(float z) const { const Seg& s = segs[SegDi(z)]; float u = Avvolgi(z, L) / SEG - SegDi(z); return s.y0 + (s.y1 - s.y0) * u; }
    float DistAuto() const { return dist + PZ; }   // la Saetta e' PZ davanti alla telecamera
    int Davanti() const { int n = 0; for (auto& r : riv) if (r.dist > DistAuto()) n++; return n; }
    float CurvaAvanti(float z, int n) const { float m = 0; for (int i = 0; i < n; i++) m = std::max(m, std::fabs(segs[SegDi(z + i * SEG)].curva)); return m; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vl = std::max(0.3f, Velocita());
        (void)vl;
        bool autom = IntDi(Gen(), "cambioAutomatico", 1) != 0;
        if (fase == 1) {   // semaforo
            int prima = (int)std::ceil(tVia);
            tVia -= dt;
            if ((int)std::ceil(tVia) != prima && tVia > 0) Suona("fa_rosso");
            if (tVia <= 0) { fase = 2; Suona("fa_verde"); Scritta2("VIA!", { 960, 420 }, Hex(0x8aff8a), 80, 1.0f); }
            AggiornaRivali(dt, false);
            return;
        }
        tGara -= dt; tGiro += dt;
        cielo += dt * vel / MAXV * segs[SegDi(DistAuto())].curva * 40;
        // ---- comandi ----
        bool acc = p.su || p.fuoco || p.clic, fre = p.giu;
        float st = (p.dx ? 1.0f : 0) - (p.sx ? 1.0f : 0);
        if (std::fabs(p.x) > 0.25f) st = p.x;
        if (p.clic) st = Clamp((p.mouse.x - 960) / 400.0f, -1.0f, 1.0f);
        if (!autom && (p.bombaP || p.saltoP)) { marcia = 1 - marcia; Suona("fa_marcia"); tMarcia = 0.8f; }
        if (autom) {
            if (marcia == 0 && vel > MAXV * 0.55f) { marcia = 1; Suona("fa_marcia"); tMarcia = 0.8f; }
            else if (marcia == 1 && vel < MAXV * 0.3f) { marcia = 0; Suona("fa_marcia"); tMarcia = 0.8f; }
        }
        tMarcia = std::max(0.0f, tMarcia - dt);
        float sp = vel / MAXV;
        if (botto > 0) {   // fuori gara per un momento dopo l'incidente
            botto -= dt; vel = 0; acc = false; st = 0;
            if (botto <= 0) px = Clamp(px, -0.8f, 0.8f);
        }
        sterzo += (st - sterzo) * std::min(1.0f, dt * 12);
        // ---- velocita' ----
        float vmax = marcia == 0 ? MAXV * 0.62f : MAXV;
        if (acc) vel += (marcia == 0 ? MAXV / 3.0f : (sp > 0.42f ? MAXV / 5.5f : MAXV / 16)) * dt;
        else if (fre) vel -= MAXV / 1.5f * dt;
        else vel -= MAXV / 7 * dt;
        if (vel > vmax) vel = std::max(vmax, vel - MAXV / 3 * dt);
        bool fuori = std::fabs(px) > 1.05f;
        if (fuori && vel > MAXV * 0.3f) { vel -= MAXV * 0.9f * dt; tErba -= dt; if (tErba <= 0) { Suona("fa_erba"); tErba = 0.25f; Scuoti(0.08f); } }
        vel = Clamp(vel, 0.0f, MAXV);
        sp = vel / MAXV;
        // ---- sterzo e forza centrifuga ----
        float curva = segs[SegDi(DistAuto())].curva;
        px += sterzo * dt * 2 * sp;
        px -= dt * 2 * sp * sp * curva * CENTRI;
        if (std::fabs(curva) > 3 && sp > 0.7f && std::fabs(sterzo) > 0.6f) { tStrid -= dt; if (tStrid <= 0) { Suona("fa_stridio"); tStrid = 0.4f; } }
        px = Clamp(px, -2.6f, 2.6f);
        float prima = DistAuto();
        dist += vel * dt;
        // ---- ostacoli a bordo strada ----
        if (botto <= 0 && std::fabs(px) > 1.1f) {
            int s = SegDi(DistAuto());
            for (int k = 0; k < 2; k++)
                for (int i : decoDi[(s + k) % NS()]) {
                    const Deco& d = deco[i];
                    if (d.tipo == PORTALE) continue;
                    float w = LARGO[d.tipo] * (d.tipo == PALMA || d.tipo == PINO || d.tipo == LAMPIONE ? 0.3f : 0.55f) / ROADW;
                    if (std::fabs(px - d.off) < w / 2 + 0.12f) { Incidente(); k = 2; break; }
                }
        }
        // ---- rivali ----
        AggiornaRivali(dt, true);
        // ---- traguardo ----
        if (std::floor(prima / L) != std::floor(DistAuto() / L) && DistAuto() > 0) {
            int giro = (int)std::floor(DistAuto() / L);
            if (fase == 0) {
                // fine del giro di qualifica
                float t0 = TempoGiro();
                griglia = Clamp(1 + (int)std::floor((tGiro - t0 * (1.03f + 0.1f * NumDi(Liv(), "curve", 0.5f))) / (t0 * 0.035f)), 1, 8);
                Suona("fa_giro");
                Scritta2("QUALIFICA: " + std::to_string((int)tGiro) + "." + std::to_string((int)(tGiro * 10) % 10) + " s", { 960, 560 }, Hex(0xffd23a), 52, 2.2f);
                Scritta2("PARTI IN " + std::to_string(griglia) + "a POSIZIONE", { 960, 630 }, WHITE, 44, 2.2f);
                Punti((9 - griglia) * 300, { 960, 700 }, Hex(0xffe066), 34);
                PreparaGara();
                return;
            }
            int giri = std::max(1, IntDi(Liv(), "giri", 2));
            if (giro >= giri) {
                posArrivo = 1 + Davanti();
                Punti(std::max(0, (8 - posArrivo)) * IntDi(Gen(), "puntiPosizione", 600) / 2 + IntDi(Gen(), "puntiPosizione", 600), { 960, 520 }, Hex(0xffe066), 40);
                Scritta2("ARRIVO! " + std::to_string(posArrivo) + "o POSTO", { 960, 420 }, posArrivo == 1 ? Hex(0xffd23a) : WHITE, 60, 2.0f);
                Completa();
                return;
            }
            if (giro >= 1) {
                float ext = TempoGiro() * 1.25f * NumDi(Liv(), "tolleranza", 1.0f);
                tGara += ext; Suona("fa_giro");
                Scritta2("GIRO " + std::to_string(giro + 1) + " / " + std::to_string(giri) + "   +" + std::to_string((int)ext) + " s", { 960, 400 }, Hex(0x8affa0), 46, 1.6f);
                tGiro = 0;
            }
        }
        // ---- sorpassi ----
        int d = Davanti();
        if (fase == 2 && d < davanti) { Punti(IntDi(Gen(), "puntiSorpasso", 50) * (davanti - d), { 960, 700 }, Hex(0x8affff), 26); Suona("fa_sorpasso"); }
        davanti = d;
        // ---- tempo ----
        if (tGara <= 0) { tGara = 0; Scritta2(fase == 0 ? "NON QUALIFICATA!" : "TEMPO SCADUTO!", { 960, 460 }, Hex(0xff8a5a), 56, 1.4f); Perdi(); return; }
        regista.Osserva(dt, 0.5f + px * 0.2f, 0.8f, std::fabs(px) > 1);
    }
    void Incidente() {
        botto = 2.0f; vel = 0; Suona("fa_botto"); Scuoti(0.6f);
        part.Esplosione({ 960, 960 }, Hex(0xffa03a), 40, 520, 9, 1.0f);
        part.Esplosione({ 960, 960 }, Hex(0x5a5a5a), 24, 300, 12, 1.4f);
        Scritta2("INCIDENTE!", { 960, 600 }, Hex(0xff6a3a), 50, 1.4f);
    }
    void AggiornaRivali(float dt, bool corre) {
        float me = DistAuto();
        for (auto& r : riv) {
            float c = std::fabs(segs[SegDi(r.dist)].curva);
            float vt = r.base * std::min(1.0f, c > 0.5f ? 1.0f / (CENTRI * c) * 1.05f : 1.0f);
            if (fase == 1) vt = 0;
            r.vel += Clamp(vt - r.vel, -MAXV * 0.8f * dt, MAXV / 4.5f * dt);
            // si sposta se la Saetta gli e' proprio dietro
            float dz = r.dist - me;
            if (dz > 0 && dz < 1600 && std::fabs(r.x - px) < 0.5f) r.tx = Clamp(px > r.x ? px - 0.75f : px + 0.75f, -0.75f, 0.75f);
            r.x += Clamp(r.tx - r.x, -0.6f * dt, 0.6f * dt);
            r.dist += r.vel * dt;
            r.botto = std::max(0.0f, r.botto - dt);
            if (!corre || botto > 0) continue;
            // urto con la Saetta
            dz = r.dist - me;
            if (std::fabs(dz) < 380 && std::fabs(r.x - px) < 0.42f) {
                if (dz > 0 && vel > r.vel) {
                    if (vel - r.vel > MAXV * 0.32f) { Incidente(); r.botto = 1; }
                    else { vel = r.vel * 0.75f; Suona("fa_urto"); Scuoti(0.2f); px += px > r.x ? 0.12f : -0.12f; }
                } else if (dz <= 0 && r.vel > vel) { r.vel = vel * 0.8f; px += px > r.x ? 0.06f : -0.06f; }
            }
        }
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        if (fase == 1 || botto > 0) return p;
        float z = DistAuto();
        float sp = vel / MAXV;
        float cn = segs[SegDi(z + SEG * 6)].curva;
        // traiettoria: un po' verso l'interno delle curve, lontano dai rivali davanti
        float tx = Clamp(cn * 0.06f, -0.5f, 0.5f);
        for (auto& r : riv) {
            float dz = r.dist - z;
            if (dz > -200 && dz < 7000 && std::fabs(r.x - tx) < 0.5f) tx = r.x > 0 ? r.x - 0.6f : r.x + 0.6f;
        }
        tx = Clamp(tx, -0.8f, 0.8f);
        // quanto sterzare: compensa la curva e corregge verso tx
        float comp = sp * cn * CENTRI;   // sterzo che annulla la spinta
        float st = comp + (tx - px) * 3.0f;
        if (st > 0.25f) p.dx = true; else if (st < -0.25f) p.sx = true;
        p.x = Clamp(st, -1.0f, 1.0f);
        if (std::fabs(p.x) <= 0.25f) p.x = 0;
        // velocita' giusta per la curva che arriva
        float cm = CurvaAvanti(z, 40);
        float vt = cm > 0.5f ? std::min(1.0f, 0.95f / (CENTRI * cm)) : 1.0f;
        if (std::fabs(px) > 0.95f) vt = std::min(vt, 0.5f);
        if (sp > vt + 0.08f) p.giu = true; else if (sp < vt) p.su = true;
        return p;
    }

    // ---------------- disegno ----------------
    void Quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) {
        auto Tri = [&](Vector2 x, Vector2 y, Vector2 z) {
            if ((y.x - x.x) * (z.y - x.y) - (y.y - x.y) * (z.x - x.x) > 0) std::swap(y, z);
            DrawTriangle(x, y, z, col);
        };
        Tri(a, b, c); Tri(a, c, d);
    }
    void Scena() override {
        PreparaGrafica();
        Color c1 = ColoreDi(Liv(), "cielo", Hex(0x3a8ae8)), c2 = ColoreDi(Liv(), "cielo2", Hex(0xbfe6ff)), e1 = ColoreDi(Liv(), "erba", Hex(0x5ab84a)),
              e2 = ColoreDi(Liv(), "erba2", Hex(0x4aa83a)), as = ColoreDi(Liv(), "asfalto", Hex(0x6a6a72)), ne = ColoreDi(Liv(), "nebbia", Hex(0xcfe8f8));
        int scen = IntDi(Liv(), "scenario", 0);
        bool notte = scen == 3 || c1.r + c1.g + c1.b < 150;
        // cielo
        DrawRectangleGradientV(0, 0, 1920, (int)OY + 10, c1, c2);
        if (notte) { Stelle(cielo * 0.3f, 0, tempo, 160, 0); DrawCircle(1500 - (int)Avvolgi(cielo * 0.2f, 1920) % 1920 / 10, 200, 46, Hex(0xf8f4d8)); }
        else { float sx = 1400 - Avvolgi(cielo * 0.2f, 2400) * 0.2f; Bagliore(sx, 230, 220, ConAlfa(Hex(0xfff0c0), 0.5f)); DrawCircle((int)sx, 230, 60, Hex(0xfff8e0)); }
        for (int i = 0; i < 6; i++) {   // nuvole
            float x = Avvolgi(Hash01(i * 3) * 2400 - cielo * 0.5f, 2400) - 240, y = 130 + Hash01(i * 3 + 1) * 180;
            Color nc = notte ? Hex(0x3a3a5a, 120) : Hex(0xffffff, 200);
            DrawEllipse((int)x, (int)y, 120, 30, nc); DrawEllipse((int)x + 60, (int)y - 18, 70, 30, nc); DrawEllipse((int)x - 50, (int)y - 10, 60, 22, nc);
        }
        float yCam = YDi(dist) + CAMH;
        float alza = Clamp((yCam - CAMH - YDi(dist + SEG * 40)) * 0.004f, -60.0f, 60.0f);
        if (IntDi(Liv(), "mare", 0)) DrawRectangle(0, (int)(OY - 30 + alza), 1920, 1080, ColorLerp(Hex(0x2a6ab8), c2, 0.35f));
        int ct = scen == 2 ? 1 : notte ? 2 : 0;
        for (int k = 0; k < 2; k++) {
            float o = Avvolgi(cielo * (0.6f + 0.6f * k), 1920);
            float y = OY - 230 + k * 90 + alza;
            Color t = k == 0 ? ColorLerp(WHITE, c2, 0.55f) : WHITE;
            if (IntDi(Liv(), "mare", 0) && k == 0) continue;
            DrawTexturePro(tColli[ct], { 0, 0, 1920, 300 }, { -o, y, 1920, 300 }, { 0, 0 }, 0, t);
            DrawTexturePro(tColli[ct], { 0, 0, 1920, 300 }, { 1919 - o, y, 1921, 300 }, { 0, 0 }, 0, t);
        }
        DrawRectangle(0, (int)(OY + 60 + alza), 1920, 1080, e2);
        // strada, dal vicino al lontano
        struct Riga { Proj a, b; float clip; bool vis, ok; };
        static Riga righe[VISTA];
        int base = SegDi(dist);
        float pct = Avvolgi(dist, L) / SEG - base;
        float x = 0, dx = -segs[base].curva * pct;
        float maxy = 1080;
        float camX = px * ROADW;
        for (int n = 0; n < VISTA; n++) {
            int i = (base + n) % NS();
            const Seg& s = segs[i];
            float zz = (std::floor(dist / SEG) + n) * SEG - dist;   // distanza dalla telecamera dell'inizio del pezzo
            auto P = [&](float wy, float z, float ox) { Proj r; float cz = std::max(z, 1.0f); r.s = DEPTH / cz; r.x = 960 + r.s * (-camX - ox) * 960; r.y = OY - r.s * (wy - yCam) * HY; r.w = r.s * ROADW * 960; return r; };
            Proj a = P(s.y0, zz, -x), b = P(s.y1, zz + SEG, -x - dx);
            x += dx; dx += s.curva;
            righe[n] = { a, b, maxy, false, zz > PZ * 0.12f };
            if (zz <= PZ * 0.12f || b.y >= a.y || b.y >= maxy) continue;
            righe[n].vis = true;
            float f = 1 - std::exp(-std::pow(n / (float)VISTA * 2.2f, 2));   // foschia
            bool chiaro = (i / 3) % 2 == 0;
            Color g = ColorLerp(chiaro ? e1 : e2, ne, f), ro = ColorLerp(chiaro ? as : ColorLerp(as, BLACK, 0.06f), ne, f);
            Color cordolo = ColorLerp(chiaro ? Hex(0xe83a2a) : Hex(0xf8f8f8), ne, f);
            DrawRectangle(0, (int)b.y, 1920, (int)a.y - (int)b.y, g);
            float ra = a.w / 7, rb = b.w / 7;
            Quad({ a.x - a.w - ra, a.y }, { a.x - a.w, a.y }, { b.x - b.w, b.y }, { b.x - b.w - rb, b.y }, cordolo);
            Quad({ a.x + a.w + ra, a.y }, { a.x + a.w, a.y }, { b.x + b.w, b.y }, { b.x + b.w + rb, b.y }, cordolo);
            Quad({ a.x - a.w, a.y }, { a.x + a.w, a.y }, { b.x + b.w, b.y }, { b.x - b.w, b.y }, ro);
            if (chiaro) {
                float la = a.w / 40, lb = b.w / 40;
                for (int k = -1; k <= 1; k += 2) { float u = k / 3.0f; Quad({ a.x + a.w * u - la, a.y }, { a.x + a.w * u + la, a.y }, { b.x + b.w * u + lb, b.y }, { b.x + b.w * u - lb, b.y }, ColorLerp(Hex(0xf8f8f0), ne, f)); }
            }
            if (i == 0 || i == 1) {   // la linea del traguardo a scacchi
                for (int k = 0; k < 16; k++) { float u0 = -1 + k / 8.0f, u1 = u0 + 1 / 8.0f; if ((k + i) % 2) Quad({ a.x + a.w * u0, a.y }, { a.x + a.w * u1, a.y }, { b.x + b.w * u1, b.y }, { b.x + b.w * u0, b.y }, ColorLerp(WHITE, ne, f)); }
            }
            maxy = b.y;
        }
        // decorazioni e rivali, dal lontano al vicino
        for (int n = VISTA - 1; n > 0; n--) {
            const Riga& rg = righe[n];
            if (!rg.ok) continue;
            int i = (base + n) % NS();
            float f = 1 - std::exp(-std::pow(n / (float)VISTA * 2.2f, 2));
            Color tinta = ColorLerp(WHITE, ne, f * 0.85f);
            if (notte) tinta = ColorLerp(tinta, Hex(0x8a8ac8), 0.35f);
            for (int k : decoDi[i]) {
                const Deco& d = deco[k];
                float sx = rg.a.x + rg.a.s * d.off * ROADW * 960;
                Disegna(tDeco[d.tipo], sx, rg.a.y, rg.a.s * 960 * LARGO[d.tipo], d.tipo == PORTALE ? 0 : d.off < 0 ? -1 : 0, rg.clip, tinta);
                if (d.tipo == LAMPIONE) { float w = rg.a.s * 960 * LARGO[d.tipo]; Bagliore(sx + w * 0.3f, rg.a.y - w * 3.15f, w * 1.6f, Hex(0xfff0a0, 90)); }
            }
            for (auto& r : riv) {
                float z = Avvolgi(r.dist, L);
                if (SegDi(z) != i) continue;
                float u = z / SEG - SegDi(z);
                float sx = rg.a.x + (rg.b.x - rg.a.x) * u, sy = rg.a.y + (rg.b.y - rg.a.y) * u, s = rg.a.s + (rg.b.s - rg.a.s) * u;
                sx += s * r.x * ROADW * 960;
                int l = segs[i].curva > 1.5f ? 2 : segs[i].curva < -1.5f ? 1 : 0;
                Disegna(tAuto[r.tipo][l], sx, sy, s * 960 * 560, 0, rg.clip, tinta);
            }
        }
        // la Saetta
        if (!InMorte() || true) {
            int l = sterzo > 0.3f ? 2 : sterzo < -0.3f ? 1 : 0;
            float sob = vel > 100 ? std::sin(tempo * 40) * 2 * vel / MAXV : 0;
            if (std::fabs(px) > 1.05f && vel > 100) sob += std::sin(tempo * 70) * 5;
            float w = DEPTH / PZ * 960 * 560;
            if (botto > 0) {
                float a = botto * 720;
                DrawTexturePro(tSaetta[0], { 0, 0, 512, 300 }, { 960, 1040 - w * 300 / 1024, w, w * 300 / 512 }, { w / 2, w * 300 / 1024 }, a, ConAlfa(WHITE, 0.7f + 0.3f * std::sin(botto * 20)));
            } else if (!EroeProprio({ 960, 1050 + sob }, 220, sterzo > 0.3f ? "destra" : sterzo < -0.3f ? "sinistra" : "fermo"))
                DrawTexturePro(tSaetta[l], { 0, 0, 512, 300 }, { 960 - w / 2, 1060 - w * 300 / 512 + sob, w, w * 300 / 512 }, { 0, 0 }, 0, WHITE);
        }
        // semaforo
        if (fase == 1) {
            DrawRectangleRounded({ 810, 150, 300, 110 }, 0.3f, 8, Hex(0x1a1a22));
            int acc = 3 - (int)std::ceil(tVia - 0.2f);
            for (int i = 0; i < 3; i++) {
                bool on = i < acc;
                Color c = on ? Hex(0xff3a2a) : Hex(0x4a1a1a);
                DrawCircle(870 + i * 90, 205, 34, c);
                if (on) Bagliore(870 + i * 90, 205, 80, Hex(0xff3a2a, 120));
            }
        }
        if (fase == 0) Scritta("GIRO DI QUALIFICA", 960, 130, 34, Hex(0xffd23a), 0);
    }
    // disegna un'immagine con i piedi in (x, y), larga w, tagliata sotto la linea clip
    void Disegna(Texture2D t, float x, float y, float w, int lato, float clip, Color tinta) {
        if (w < 2 || !t.id) return;
        float h = w * t.height / t.width;
        float x0 = x - w / 2 + (lato < 0 ? 0 : 0);
        float y0 = y - h;
        if (y0 >= clip) return;
        float vis = std::min(h, clip - y0);
        if (vis <= 0) return;
        DrawTexturePro(t, { 0, 0, (float)t.width, t.height * vis / h }, { x0, y0, w, vis }, { 0, 0 }, 0, tinta);
    }
    void HudExtra() override {
        int tt = (int)std::ceil(tGara);
        Scritta(fase == 0 ? "QUALIFICA" : "TEMPO", 430, 24, 22, Hex(0xa8f0a0), -1);
        Scritta(std::to_string(tt), 430, 62, 40, tGara < 10 && ((int)(tempo * 4)) % 2 ? Hex(0xff6a3a) : WHITE, -1);
        int giri = std::max(1, IntDi(Liv(), "giri", 2));
        int g = std::max(0, (int)std::floor(DistAuto() / L)) + 1;
        Scritta(fase == 0 ? "1 GIRO" : "GIRO " + std::to_string(std::min(g, giri)) + "/" + std::to_string(giri), 560, 50, 28, Hex(0xffe066), -1);
        Scritta("POSIZIONE", 1260, 24, 22, Hex(0xffe066), -1);
        Scritta(fase == 0 ? "-" : std::to_string(1 + Davanti()) + " / " + std::to_string((int)riv.size() + 1), 1260, 50, 34, WHITE, -1);
        Scritta(std::to_string((int)(vel / MAXV * 300)) + " km/h", 1440, 30, 30, WHITE, -1);
        Scritta(marcia ? "ALTA" : "BASSA", 1440, 62, 22, marcia ? Hex(0x8affa0) : Hex(0xffb03a), -1);
    }
    void DisegnaVita(float x, float y, float s) override { DrawTexturePro(tSaetta[0], { 0, 0, 512, 300 }, { x - 26 * s, y - 15 * s, 52 * s, 30 * s }, { 0, 0 }, 0, WHITE); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaFaro() { return std::unique_ptr<GiocoArcade>(new Faro()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaFaro() { return sala::CreaFaro(); }
}  // namespace arcade
