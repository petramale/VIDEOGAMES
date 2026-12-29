// OLIMPIADI DEL BOSCO - sei gare di atletica a colpi di tasti (genere delle olimpiadi da sala giochi, 1983).
// Gioco originale di Mario Petramale - Elvantis.
//
// Lampo, una lepre velocissima, gareggia contro la volpe, il tasso, il cervo e il cinghiale nello stadio del
// bosco. Si corre premendo a ritmo sinistra e destra (o due pulsanti alternati): piu' veloce e regolare, piu'
// si corre. Nei salti e nei lanci si preme il pulsante al momento giusto e lo si tiene per scegliere l'angolo.
// Gare: 100 metri, salto in lungo, giavellotto, 110 ostacoli, lancio del martello e salto in alto. Per passare
// alla gara dopo bisogna fare almeno il risultato di qualificazione.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { CENTO, LUNGO, GIAVELLOTTO, OSTACOLI, MARTELLO, ALTO, NGARE };
const char* NOMI_GARE[NGARE] = { "100 metri", "Salto in lungo", "Giavellotto", "110 ostacoli", "Lancio del martello", "Salto in alto" };
enum { VOLPE, TASSO, CERVO, CINGHIALE, NTIPI };
const char* NOMI_N[NTIPI] = { "Volpe", "Tasso", "Cervo", "Cinghiale" };
const char* COL_N[NTIPI] = { "#e86a2a", "#8a8a9a", "#b8783a", "#5a4a3a" };
const char* MAGLIE_N[NTIPI] = { "#2a8ae8", "#e8c82a", "#3ab86a", "#d83a5a" };
constexpr float PXM = 64;   // pixel per metro
constexpr float G = 9.8f;
constexpr float SUOLO = 900;   // linea della pista della corsia di Lampo

struct Rivale { int tipo; float x, v, vmax, tempo; bool arrivato; float fase; };

class Olimpiadi : public Sala {
public:
    const char* Nome() const override { return "olimpiadi"; }
    std::string Titolo() const override { return "Olimpiadi del Bosco"; }
    std::string NomeEroe() const override { return "Lampo"; }
    const char* Missione() const override { return "Supera la qualificazione in tutte le gare dello stadio del bosco!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Corri premendo a ritmo Sinistra e Destra (oppure Spazio e Z) uno dopo l'altro",
                 "Su / C: salta, stacca o lancia. Tienilo premuto per alzare l'angolo e lascialo",
                 "Nel martello premi a ritmo per girare, poi Su per lanciare quando la palla e' davanti",
                 "Nei salti e nei lanci hai tre prove: conta la migliore" };
    }
    json GeneralePredefinito() const override {
        return { { "pelo", "#c8a878" }, { "maglia", "#e83a2a" }, { "pantaloncini", "#2a2a3a" }, { "spinta", 0.85 }, { "prove", 3 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("pelo", "Pelo di Lampo"), Cn("maglia", "Canottiera"), Cn("pantaloncini", "Pantaloncini"),
                             N("spinta", "Velocita' guadagnata a ogni passo (m/s)", 0.2, 3, 0.05, "%.2f"), N("prove", "Prove nei salti e nei lanci", 1, 9, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const float q[10] = { 12.2f, 6.6f, 50, 16.8f, 50, 1.80f, 11.4f, 7.4f, 62, 15.6f };
        const int g[10] = { CENTO, LUNGO, GIAVELLOTTO, OSTACOLI, MARTELLO, ALTO, CENTO, LUNGO, GIAVELLOTTO, OSTACOLI };
        const char* nomi[10] = { "100 metri - batteria", "Salto in lungo", "Giavellotto", "110 ostacoli", "Lancio del martello", "Salto in alto",
                                 "100 metri - finale", "Salto in lungo - finale", "Giavellotto - finale", "110 ostacoli - finale" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "gara", g[k] }, { "qualifica", q[k] }, { "rivali", 1.0 + 0.03 * k }, { "cielo", k >= 6 ? "#f0a070" : "#8ad0f8" }, { "bonus", 1500 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("gara", "Gara (0 cento, 1 lungo, 2 giavellotto, 3 ostacoli, 4 martello, 5 alto)", 0, 5, 1),
                             N("qualifica", "Risultato di qualificazione (secondi o metri)", 0.5, 200, 0.1, "%.2f"), N("rivali", "Bravura dei rivali (x)", 0.5, 2, 0.01, "%.2f"),
                             Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Rivali", true, "Gli altri atleti del bosco.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore del pelo"), Cn("maglia", "Canottiera"), N("velocita", "Bravura (%)", 50, 150, 1) }), NTIPI, NTIPI, "Atleta"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "maglia", MAGLIE_N[k] }, { "velocita", 96 + k * 2 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ol_sparo", "Colpo di partenza" }, { "ol_pronti", "Pronti" }, { "ol_passo", "Passo" }, { "ol_salto", "Salto" }, { "ol_lancio", "Lancio" },
                 { "ol_atterra", "Atterraggio" }, { "ol_nullo", "Prova nulla" }, { "ol_applausi", "Applausi" }, { "ol_ostacolo", "Ostacolo urtato" }, { "ol_record", "Qualificato" } };
    }
    void CreaSuoni() override {
        CreaSuono("ol_sparo", 0.4f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 0.4f, 3.5f); });
        CreaSuono("ol_pronti", 0.2f, [](float t) { return 0.12f * Onda(1, 660 * t) * Inviluppo(t, 0, 0.2f, 1.5f); });
        CreaSuono("ol_passo", 0.05f, [](float t) { return 0.08f * Rumore() * Inviluppo(t, 0, 0.05f, 3); });
        CreaSuono("ol_salto", 0.25f, [](float t) { return 0.1f * Onda(3, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.25f, 1.5f); });
        CreaSuono("ol_lancio", 0.35f, [](float t) { return 0.1f * Rumore() * Inviluppo(t, 0, 0.35f, 1.5f) + 0.08f * Onda(2, (500 + 600 * t) * t) * Inviluppo(t, 0, 0.3f, 2); });
        CreaSuono("ol_atterra", 0.3f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.3f, 2.5f); });
        CreaSuono("ol_nullo", 0.6f, [](float t) { return 0.12f * Onda(1, (220 - 60 * (t > 0.3f)) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("ol_applausi", 1.4f, [](float t) { return 0.16f * Rumore() * Inviluppo(t, 0.1f, 1.4f, 1.4f) * (0.6f + 0.4f * std::sin(t * 90) * std::sin(t * 37)); });
        CreaSuono("ol_ostacolo", 0.25f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.25f, 3) + 0.1f * Onda(0, 180 * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("ol_record", 0.8f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 6)); return 0.15f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.8f, 1.2f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Lampo - Lo stadio del bosco", 140, 8, "C5:1 E5:1 G5:1 C6:2 B5:1 A5:1 G5:2 E5:1 F5:1 G5:1 A5:1 G5:2 C5:1 D5:1 E5:1 G5:1 F5:1 E5:1 D5:1 B4:1 C5:4",
                    "C3:2 F2:2 G2:2 C3:2 A2:2 F2:2 G2:2 C3:2", "C1:1 G0:1 F0:1 C1:1 G0:1 D1:1 C1:1 G0:1", "K.hSK.hSK.hSKKSS", 3, 1),
            Componi("Lampo - Pronti, via!", 168, 8, "G4:1 C5:1 E5:1 G5:1 E5:1 C5:1 D5:1 E5:1 F5:2 D5:2 E5:1 G5:1 C6:1 B5:1 A5:1 G5:1 F5:1 D5:1 C5:4",
                    "C3:2 C3:2 F2:2 G2:2 C3:2 A2:2 F2:2 G2:2", "C1:1 C2:1 C1:1 C2:1 F0:1 F1:1 G0:1 G1:1", "KhShKhShKhShKhSS", 3, 1),
            Componi("Lampo - Il podio", 116, 8, "E5:2 G5:1 C6:1 B5:2 A5:1 G5:1 A5:2 F5:2 G5:1 E5:1 C5:1 E5:1 D5:2 G4:2 C5:4",
                    "C3:2 E2:2 F2:2 G2:2 C3:2 A2:2 F2:2 G2:2", "C1:1 G0:1 E0:1 B0:1 F0:1 C1:1 G0:1 D1:1", "K.hSK.hSK.hSKKSS"),
        };
    }

    // ---------------- stato ----------------
    int gara = 0, fase = 0, prova = 0, ultimoTasto = 0, bar = 0, sbagli = 0;
    float x = 0, v = 0, t = 0, tFase = 0, ang = 0, camX = 0, best = 0, misura = 0;
    float ox = 0, oy = 0, ovx = 0, ovy = 0;   // l'oggetto in volo (o Lampo stesso nei salti)
    float giro = 0, wGiro = 0, altezza = 1.6f, fasePasso = 0, tTasto = 0, tSalto = 0;
    bool nullo = false, tieni = false, caduto = false;
    std::vector<Rivale> riv;
    std::vector<float> ostacoli; std::vector<bool> abbattuto;
    Texture2D tLampo[9]{}, tRiv[NTIPI][9]{}, tGiav{}, tPalla{}, tOst{}, tAlbero{}, tTribuna{};
    std::string firma;

    // ---------------- grafica ----------------
    // atleta del bosco di lato, rivolto a destra: 256x256, piedi in y = 248. specie: -1 lepre, 0.. NTIPI
    static void DipingiAtleta(K& c, int specie, const std::string& pelo, const std::string& maglia, const std::string& calzoni, int anim, float f) {
        std::string scuro = sh(pelo, -0.25f);
        float a = f * PI_F * 2;
        float g1 = 0, g2 = 0, b1 = 0, b2 = 0, chino = 0, sal = 0;
        if (anim == 1) { g1 = std::sin(a) * 0.9f; g2 = -g1; b1 = -std::sin(a) * 0.9f; b2 = -b1; chino = 0.15f; sal = std::fabs(std::sin(a)) * 8; }
        if (anim == 2) { g1 = 0.9f; g2 = -0.3f; b1 = -1.2f; b2 = 1.0f; chino = 0.05f; }
        if (anim == 3) { g1 = 0.4f; g2 = -0.4f; b1 = -2.2f; b2 = 0.6f; chino = -0.1f; }
        if (anim == 4) { b1 = -2.6f; b2 = -2.6f; }
        float yA = 150 - sal;   // anca
        auto Gamba = [&](float q, const std::string& col) {
            float kx = 128 + std::sin(q) * 40, ky = yA + 46 + std::cos(q) * 4;
            float px = kx + std::sin(q - 0.6f) * 34 - (q < 0 ? 10 : 0), py = std::min(248.0f, ky + 46 - std::max(0.0f, q) * 10);
            Arto3(c, 128, yA, kx, ky, px, py, 14, col);
            Ovale(c, px + 8, py - 2, 16, 7, "#f0f0f0");
        };
        if (anim == 5) {   // caduto a terra
            Ovale(c, 128, 226, 70, 24, maglia); Tondo(c, 200, 220, 30, pelo); Occhi(c, 206, 214, 0, 6, 0, 0, "#2a2a2a", 1);
            return;
        }
        Gamba(g2, scuro);
        c.save(); c.translate(128, yA); c.rotate(chino); c.translate(-128, -yA);
        Arto(c, 128, yA - 70, 128 + std::sin(b2) * 50, yA - 70 + std::cos(b2) * 50, 12, scuro);
        Rett(c, 100, yA - 20, 56, 34, 12, calzoni);
        Ovale(c, 128, yA - 50, 32, 44, maglia);
        Rett(c, 112, yA - 64, 34, 26, 4, "#ffffff", false);   // pettorale
        Linea(c, 124, yA - 58, 132, yA - 58, 3, "#2a2a3a"); Linea(c, 128, yA - 58, 128, yA - 44, 3, "#2a2a3a");
        // testa
        float hx = 142, hy = yA - 112;
        if (specie < 0) { Ovale(c, hx - 18, hy - 58, 11, 40, pelo, -0.3f); Ovale(c, hx - 4, hy - 62, 11, 40, pelo, 0.1f); Ovale(c, hx - 4, hy - 62, 5, 30, "#f0b0b0", 0.1f, false); }
        else if (specie == VOLPE) { Poli(c, { hx - 26, hy - 20, hx - 20, hy - 58, hx - 4, hy - 26 }, pelo); Poli(c, { hx - 4, hy - 24, hx + 6, hy - 60, hx + 16, hy - 22 }, pelo); }
        else if (specie == CERVO) { Arto3(c, hx - 10, hy - 26, hx - 24, hy - 60, hx - 40, hy - 70, 6, "#8a6a3a"); Arto3(c, hx + 2, hy - 26, hx + 10, hy - 64, hx + 28, hy - 76, 6, "#8a6a3a"); Linea(c, hx - 22, hy - 52, hx - 8, hy - 66, 5, "#8a6a3a"); }
        else { Tondo(c, hx - 18, hy - 24, 10, scuro); Tondo(c, hx + 8, hy - 26, 10, scuro); }
        Tondo(c, hx, hy, 32, pelo);
        if (specie == TASSO) { Poli(c, { hx - 6, hy - 32, hx + 6, hy - 32, hx + 34, hy + 4, hx + 22, hy + 6 }, "#f8f8f8", false); }
        Ovale(c, hx + 28, hy + 10, 18, 13, specie == CINGHIALE ? sh(pelo, 0.15f) : "#fff4e0");
        Tondo(c, hx + 44, hy + 6, specie == CINGHIALE ? 9 : 6, specie == CINGHIALE ? "#e8a0a0" : "#3a2a2a");
        if (specie == CINGHIALE) Poli(c, { hx + 30, hy + 18, hx + 40, hy + 2, hx + 38, hy + 22 }, "#ffffff");
        if (specie < 0) { Linea(c, hx + 36, hy + 14, hx + 62, hy + 10, 2, "#3a2a2a"); Linea(c, hx + 36, hy + 18, hx + 60, hy + 22, 2, "#3a2a2a"); }
        Occhi(c, hx + 12, hy - 6, 0, 8, 0.4f, 0, "#2a2a2a", anim == 4 ? 0.6f : 0);
        if (anim == 4) Bocca(c, hx + 24, hy + 18, 14, 0);
        Arto(c, 128, yA - 70, 128 + std::sin(b1) * 50, yA - 70 + std::cos(b1) * 50, 12, pelo);
        c.restore();
        Gamba(g1, pelo);
        if (specie == VOLPE) Curva(c, 100, yA - 10, 50, yA - 20, 40, yA + 20, 18, pelo);
        if (specie < 0) Tondo(c, 98, yA - 12, 14, "#ffffff");
    }
    void PreparaGrafica() override {
        std::string pe = Esa(ColoreDi(Gen(), "pelo", Hex(0xc8a878))), ma = Esa(ColoreDi(Gen(), "maglia", Hex(0xe83a2a))), ca = Esa(ColoreDi(Gen(), "pantaloncini", Hex(0x2a2a3a)));
        std::string f = pe + ma + ca;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff))) + Esa(ColoreDi(Elem("nemici", k), "maglia", Hex(0xffffff)));
        if (f == firma && tTribuna.id) return;
        firma = f;
        // 0..5 corsa, 6 salto, 7 lancio, 8 festa (+ caduto disegnato a parte nell'indice 0 dei rivali? no: usa il salto)
        auto Fai = [&](Texture2D* arr, int specie, const std::string& p, const std::string& m, const std::string& cz) {
            for (int i = 0; i < 6; i++) { Libera(arr[i]); arr[i] = Dipinto(256, 256, [&](K& c) { DipingiAtleta(c, specie, p, m, cz, 1, i / 6.0f); }); }
            Libera(arr[6]); arr[6] = Dipinto(256, 256, [&](K& c) { DipingiAtleta(c, specie, p, m, cz, 2, 0); });
            Libera(arr[7]); arr[7] = Dipinto(256, 256, [&](K& c) { DipingiAtleta(c, specie, p, m, cz, 3, 0); });
            Libera(arr[8]); arr[8] = Dipinto(256, 256, [&](K& c) { DipingiAtleta(c, specie, p, m, cz, 4, 0); });
        };
        Fai(tLampo, -1, pe, ma, ca);
        for (int k = 0; k < NTIPI; k++) Fai(tRiv[k], k, Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff))), Esa(ColoreDi(Elem("nemici", k), "maglia", Hex(0xffffff))), "#2a2a3a");
        Libera(tGiav); tGiav = Dipinto(320, 32, [&](K& c) { Linea(c, 10, 16, 300, 16, 6, "#e8e0c8"); Poli(c, { 296, 10, 318, 16, 296, 22 }, "#8a8a9a"); Rett(c, 140, 10, 40, 12, 4, "#e83a2a", false); });
        Libera(tPalla); tPalla = Dipinto(64, 64, [&](K& c) { Tondo(c, 32, 32, 26, "#4a4a52"); Lucido(c, 24, 22, 8, 5); });
        Libera(tOst); tOst = Dipinto(128, 160, [&](K& c) {
            Rett(c, 14, 20, 100, 22, 4, "#ffffff"); for (int i = 0; i < 4; i++) Rett(c, 14 + i * 25.0f, 20, 12, 22, 0, "#e83a2a", false);
            Rett(c, 20, 40, 8, 116, 3, "#c8c8d0"); Rett(c, 100, 40, 8, 116, 3, "#c8c8d0"); Rett(c, 10, 148, 36, 10, 3, "#8a8a9a"); Rett(c, 82, 148, 36, 10, 3, "#8a8a9a");
        });
        Libera(tAlbero); tAlbero = Dipinto(256, 384, [&](K& c) {
            Rett(c, 112, 230, 32, 150, 8, "#6a4a2a");
            Tondo(c, 128, 150, 90, "#3a8a4a"); Tondo(c, 80, 190, 60, "#358040"); Tondo(c, 176, 190, 60, "#358040"); Tondo(c, 128, 110, 70, "#4aa058");
            Lucido(c, 100, 100, 24, 14);
        });
        Libera(tTribuna); tTribuna = Dipinto(960, 260, [&](K& c) {
            for (int r = 0; r < 5; r++) Rett(c, 0, 40 + r * 44.0f, 960, 44, 0, r % 2 ? "#a8784a" : "#b8885a", false);
            for (int r = 0; r < 5; r++) for (int i = 0; i < 24; i++) {
                float hx = 20 + i * 40.0f + (r % 2) * 20, hy = 30 + r * 44.0f;
                const char* cc[6] = { "#e86a2a", "#8a8a9a", "#b8783a", "#5a4a3a", "#c8a878", "#f0f0f0" };
                std::string col = cc[(int)(Hash01(r * 31 + i) * 6)];
                Tondo(c, hx, hy, 15, col, false); Tondo(c, hx - 8, hy - 12, 6, col, false); Tondo(c, hx + 8, hy - 12, 6, col, false);
                Tondo(c, hx - 4, hy - 2, 2.5f, "#1a1a1a", false); Tondo(c, hx + 4, hy - 2, 2.5f, "#1a1a1a", false);
            }
            Rett(c, 0, 250, 960, 10, 0, "#5a3a1a", false);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        gara = Clamp(IntDi(Liv(), "gara", 0), 0, NGARE - 1);
        best = 0; prova = 0; altezza = 0; sbagli = 0;
        Rinasci();
    }
    void Rinasci() override {
        if (gara == ALTO) { altezza = std::max(altezza, 1.50f); }
        best = gara == CENTO || gara == OSTACOLI ? 99 : best;
        prova = 0; sbagli = 0;
        Prepara();
    }
    void Prepara() {
        fase = 0; tFase = gara == CENTO || gara == OSTACOLI ? 2.4f : 1.4f; x = 0; v = 0; t = 0; ang = 0; nullo = false; tieni = false; caduto = false;
        camX = 0; giro = 0; wGiro = 0; tSalto = 0; misura = 0; ultimoTasto = 0;
        riv.clear(); ostacoli.clear(); abbattuto.clear();
        if (gara == CENTO || gara == OSTACOLI) {
            float q = NumDi(Liv(), "qualifica", 12), br = NumDi(Liv(), "rivali", 1.0f);
            for (int k = 0; k < 3; k++) {
                int tp = (livello + k) % NTIPI;
                float tt = q * (0.93f + 0.05f * k) / br * 100 / NumDi(Elem("nemici", tp), "velocita", 100);
                float dist = gara == CENTO ? 100 : 110;
                riv.push_back({ tp, 0, 0, dist / (tt - 1.2f), tt, false, Hash01(k * 7) });
            }
            if (gara == OSTACOLI) for (int i = 0; i < 10; i++) { ostacoli.push_back(13.72f + 9.14f * i); abbattuto.push_back(false); }
        }
        if (gara == LUNGO) x = -40;
        if (gara == GIAVELLOTTO) x = -30;
        if (gara == ALTO) x = -18;
    }
    void StatoExtra(json& j) const override { j["altezza"] = altezza; }
    void RipristinaExtra(const json& j) override { if (gara == ALTO) altezza = j.value("altezza", 1.5f); }

    float Q() const { return NumDi(Liv(), "qualifica", 10); }
    bool Corsa() const { return gara == CENTO || gara == OSTACOLI; }
    // un passo a ritmo: true se e' l'altro tasto rispetto al precedente
    void Passo(const Pad& p) {
        int k = 0;
        if (p.sxP || p.fuocoP) k = 1; else if (p.dxP || p.bombaP) k = 2;
        if (k && k != ultimoTasto) { v += NumDi(Gen(), "spinta", 0.85f) * (1.1f - v / 14); ultimoTasto = k; Suona("ol_passo"); tTasto = 0; }
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        tTasto += dt;
        bool azioneP = p.suP || p.saltoP || p.clicDxP, azione = p.su || p.salto;
        if (p.clicP) { if (p.mouse.x < 960) { Pad q; q.sxP = true; Passo(q); } else { Pad q; q.dxP = true; Passo(q); } }
        if (fase == 0) {   // pronti
            int a = (int)std::ceil(tFase);
            tFase -= dt;
            if ((int)std::ceil(tFase) != a && tFase > 0 && Corsa()) Suona("ol_pronti");
            if (tFase <= 0) { fase = 1; if (Corsa()) { Suona("ol_sparo"); Scritta2("VIA!", { 960, 400 }, Hex(0x8aff8a), 70, 0.8f); } }
            return;
        }
        if (fase == 1 && gara != MARTELLO) {   // rincorsa / corsa
            Passo(p);
            v = std::max(0.0f, v - (Corsa() ? 1.6f : 1.9f) * dt);
            v = std::min(v, 12.5f);
            x += v * dt; t += dt;
            fasePasso += v * dt * 0.45f;
            if (gara == OSTACOLI) {
                if (azioneP && tSalto <= 0 && v > 2) { tSalto = 0.5f; Suona("ol_salto"); }
                tSalto = std::max(0.0f, tSalto - dt);
                for (size_t i = 0; i < ostacoli.size(); i++)
                    if (!abbattuto[i] && x > ostacoli[i] - 0.2f && x < ostacoli[i] + 0.3f && tSalto < 0.12f) { abbattuto[i] = true; v *= 0.45f; Suona("ol_ostacolo"); Scuoti(0.15f); }
            }
            if (Corsa()) {
                AggiornaRivali(dt);
                float fine = gara == CENTO ? 100 : 110;
                if (x >= fine) { Arrivo(); return; }
                if (t > Q() * 1.8f) { Scritta2("TROPPO LENTO!", { 960, 400 }, Hex(0xff8a5a), 50, 1.4f); Perdi(); return; }
            } else {
                // il punto di stacco o di lancio
                if (gara == ALTO) {
                    if (azioneP && x > -4) { fase = 2; ang = 30; tieni = true; Suona("ol_salto"); }
                    if (x > 0.5f) { Nulla("PASSATO SOTTO L'ASTICELLA!"); return; }
                } else {
                    if (azioneP) { fase = 2; ang = 10; tieni = true; nullo = x > 0; Suona(gara == LUNGO ? "ol_salto" : "ol_lancio"); }
                    if (x > 2) { Nulla("OLTRE LA LINEA!"); return; }
                }
            }
            camX = x * PXM - 600;
            return;
        }
        if (gara == MARTELLO && fase == 1) {   // gira in pedana
            Passo(p);
            v = std::max(0.0f, v - 1.4f * dt);
            v = std::min(v, 12.5f);
            wGiro = 2 + v * 1.1f;   // giri al secondo (radianti/s * qualcosa)
            giro += wGiro * dt;
            t += dt;
            if (azioneP) {
                float a = std::fmod(giro, PI_F * 2);
                float u = std::fabs(a - PI_F * 0.25f);   // davanti e un po' in alto
                if (u < 0.45f || v < 2) {
                    fase = 3; nullo = v < 2;
                    float vs = 5 + v * 1.7f;
                    ox = 0.8f; oy = 1.6f; ovx = vs * std::cos(0.72f); ovy = vs * std::sin(0.72f);
                    Suona("ol_lancio");
                } else { Nulla("FUORI SETTORE!"); return; }
            }
            if (t > 12) { Nulla("TEMPO SCADUTO!"); return; }
            camX = -600;
            return;
        }
        if (fase == 2) {   // si tiene premuto per alzare l'angolo
            ang += 120 * dt;
            x += v * dt * (gara == ALTO ? 0.1f : 0.25f);
            if (!azione || ang >= 80) {
                float th = ang * DEG2RAD;
                fase = 3;
                if (gara == LUNGO) { ox = x; oy = 0; ovx = v * std::cos(th); ovy = v * std::sin(th) * 0.6f; }
                else if (gara == GIAVELLOTTO) { float vs = v * 2.2f; ox = x + 0.6f; oy = 1.9f; ovx = vs * std::cos(th); ovy = vs * std::sin(th); }
                else { ox = x; oy = 0; ovx = 1.0f; ovy = 2.0f + std::min(v, 9.5f) * std::sin(th) * 0.6f; }
            }
            camX = x * PXM - 600;
            return;
        }
        if (fase == 3) {   // in volo
            ovy -= G * dt;
            ox += ovx * dt; oy += ovy * dt;
            if (gara == ALTO) {
                float picco = oy + std::max(0.0f, ovy) * ovy / (2 * G);
                (void)picco;
                if (std::fabs(ox) < 0.15f && oy < altezza + 0.05f && !caduto) { caduto = true; Suona("ol_ostacolo"); }
                if (oy <= 0 && ovy < 0) { oy = 0; fase = 4; tFase = 1.6f; Suona("ol_atterra"); Risultato(); }
            } else if (oy <= 0) {
                oy = 0; fase = 4; tFase = 1.8f; Suona("ol_atterra");
                if (gara == LUNGO) { misura = ox; if (nullo) misura = 0; }
                else if (gara == GIAVELLOTTO) { misura = std::max(0.0f, ox - 0.6f); if (nullo) misura = 0; }
                else misura = nullo ? 0 : ox;
                part.Esplosione({ ox * PXM - camX, SUOLO }, Hex(0xe8d8a8), 14, 200, 5, 0.5f);
                Risultato();
            }
            camX = (gara == ALTO ? 0 : ox * PXM) - 760;
            if (gara == GIAVELLOTTO || gara == MARTELLO) camX = std::max(camX, -600.0f);
            return;
        }
        if (fase == 4) {
            tFase -= dt;
            if (tFase <= 0) Avanti();
        }
    }
    void AggiornaRivali(float dt) {
        float dist = gara == CENTO ? 100 : 110;
        for (auto& r : riv) {
            if (r.arrivato) { r.x += r.v * dt; r.v = std::max(0.0f, r.v - 4 * dt); continue; }
            r.v = std::min(r.vmax, r.v + 7 * dt);
            if (gara == OSTACOLI) for (float o : ostacoli) if (std::fabs(r.x - o) < 0.6f) r.fase += dt * 0;
            r.x += r.v * dt;
            r.fase += r.v * dt * 0.45f;
            if (r.x >= dist) { r.arrivato = true; r.tempo = t; }
        }
    }
    void Arrivo() {
        int pos = 1; for (auto& r : riv) if (r.arrivato) pos++;
        char b[64]; std::snprintf(b, sizeof b, "%.2f s", t);
        Scritta2(b, { 960, 360 }, Hex(0xffd23a), 60, 2.0f);
        Scritta2(std::to_string(pos) + (pos == 1 ? "o POSTO!" : "o posto"), { 960, 440 }, WHITE, 40, 2.0f);
        if (t <= Q()) {
            Suona("ol_record"); Suona("ol_applausi");
            Punti((int)((Q() - t) * 1000) + 1000 + (pos == 1 ? 1000 : 0), { 960, 520 }, Hex(0xffe066), 36);
            fase = 5; tFase = 1.0f; Completa();
        } else { Scritta2("NON QUALIFICATO", { 960, 600 }, Hex(0xff8a5a), 44, 2.0f); Suona("ol_nullo"); Perdi(); }
    }
    void Nulla(const char* perche) {
        Suona("ol_nullo");
        Scritta2(perche, { 960, 400 }, Hex(0xff8a5a), 46, 1.4f);
        misura = 0; nullo = true; fase = 4; tFase = 1.4f;
        if (gara == ALTO) { caduto = true; Risultato(); }
    }
    void Risultato() {
        char b[64];
        if (gara == ALTO) {
            bool ok = !caduto && !nullo;
            if (ok) { std::snprintf(b, sizeof b, "%.2f m: PASSATO!", altezza); best = altezza; Scritta2(b, { 960, 360 }, Hex(0x8affa0), 48, 1.4f); Suona("ol_applausi"); Punti((int)(altezza * 500), { 960, 440 }, Hex(0xffe066), 30); sbagli = 0; altezza += 0.10f; }
            else { std::snprintf(b, sizeof b, "%.2f m: ASTICELLA GIU'", altezza); Scritta2(b, { 960, 360 }, Hex(0xff8a5a), 44, 1.4f); sbagli++; }
            return;
        }
        if (nullo || misura <= 0) { Scritta2("PROVA NULLA", { 960, 360 }, Hex(0xff8a5a), 50, 1.4f); Suona("ol_nullo"); }
        else {
            std::snprintf(b, sizeof b, "%.2f m", misura);
            Scritta2(b, { 960, 360 }, Hex(0xffd23a), 60, 1.6f);
            if (misura > best) best = misura;
            if (misura >= Q()) Suona("ol_applausi");
        }
        prova++;
    }
    void Avanti() {
        int prove = std::max(1, IntDi(Gen(), "prove", 3));
        if (gara == ALTO) {
            if (best >= Q() && (sbagli >= 3 || altezza > Q() + 0.31f)) { Suona("ol_record"); Punti(1000, { 960, 520 }, Hex(0xffe066), 34); Completa(); return; }
            if (sbagli >= 3) { Scritta2("NON QUALIFICATO", { 960, 600 }, Hex(0xff8a5a), 44, 2.0f); altezza = 1.5f; best = 0; Perdi(); return; }
            Prepara(); return;
        }
        if (best >= Q()) { Suona("ol_record"); Punti((int)(best * 60) + 1000, { 960, 520 }, Hex(0xffe066), 34); Scritta2("QUALIFICATO!", { 960, 600 }, Hex(0x8affa0), 50, 2.0f); Completa(); return; }
        if (prova >= prove) { Scritta2("NON QUALIFICATO", { 960, 600 }, Hex(0xff8a5a), 44, 2.0f); best = 0; Perdi(); return; }
        Prepara();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        if (fase == 0 || fase >= 4) return p;
        int fr = ((int)(tempo * 60)) % 6;   // alterna sinistra e destra con un buon ritmo
        bool batti = fr == 0 || fr == 3;
        if (batti) { if (ultimoTasto == 1) p.dxP = true; else p.sxP = true; }
        if (gara == OSTACOLI && fase == 1) for (float o : ostacoli) { float d = o - x; if (d > 0 && d < 0.32f + v * 0.12f && tSalto <= 0) p.suP = true; }
        if (gara == LUNGO && fase == 1 && x > -0.35f - v * 0.017f) p.suP = p.su = true;
        if (gara == GIAVELLOTTO && fase == 1 && x > -0.4f - v * 0.017f) p.suP = p.su = true;
        if (gara == ALTO && fase == 1 && x > -1.55f && v > 5.5f) p.suP = p.su = true;
        if (gara == ALTO && fase == 1 && x > -2.5f && v > 7.0f) { p.sxP = p.dxP = false; }
        if (fase == 2) { float mira = gara == LUNGO ? 42 : gara == GIAVELLOTTO ? 40 : 68; p.su = ang < mira; }
        if (gara == MARTELLO && fase == 1 && v > 10.5f) { float a = std::fmod(giro, PI_F * 2); if (std::fabs(a - PI_F * 0.25f) < 0.25f) p.suP = true; }
        return p;
    }

    // ---------------- disegno ----------------
    float SX(float m) const { return m * PXM - camX; }
    void Atleta(Texture2D* arr, float sx, float yy, int fr, float sc = 0.8f) { arcade::Sprite(arr[fr], sx, yy - 128 * sc + 8 * sc, sc); }
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x8ad0f8));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, (int)HUD, 1920, 400, cielo, ColorLerp(cielo, WHITE, 0.5f));
            for (int i = 0; i < 12; i++) { float xx = Avvolgi(i * 260 - camX * 0.2f, 2400) - 240; arcade::Sprite(tAlbero, xx, 330, 0.9f + 0.2f * Hash01(i)); }
            for (int i = 0; i < 4; i++) { float xx = Avvolgi(i * 960 - camX * 0.5f, 3840) - 960; DrawTexture(tTribuna, (int)xx, 420, WHITE); }
            DrawRectangle(0, 680, 1920, 400, Hex(0x5ab84a));
        }
        // pista a corsie
        DrawRectangle(0, 700, 1920, 240, Hex(0xc8543a));
        for (int i = 0; i < 5; i++) DrawRectangle(0, 700 + i * 60, 1920, 3, Hex(0xf0f0f0, 200));
        for (int m = (int)std::floor(camX / PXM / 10) * 10; m < camX / PXM + 40; m += 10) { float sx = SX((float)m); DrawRectangle((int)sx, 700, 4, 240, Hex(0xf0f0f0, 120)); if (m >= 0) Scritta(std::to_string(m), sx + 8, 950, 22, WHITE, -1); }
        if (Corsa()) {
            float fine = gara == CENTO ? 100 : 110;
            for (int i = 0; i < 4; i++) for (int k = 0; k < 6; k++) DrawRectangle((int)SX(fine) + (k % 2) * 12, 702 + i * 60 + (k / 2) * 20, 12, 20, (k + i) % 2 ? WHITE : BLACK);
            DrawRectangle((int)SX(0), 700, 6, 240, WHITE);
        }
        if (gara == LUNGO) { DrawRectangle((int)SX(0) - 10, 880, 20, 30, WHITE); DrawRectangle((int)SX(1), 870, (int)(10 * PXM), 50, Hex(0xe8d8a0)); for (int m = 5; m <= 9; m++) DrawRectangle((int)SX((float)m), 870, 3, 50, Hex(0x8a7a5a)); }
        if (gara == GIAVELLOTTO || gara == MARTELLO) { DrawRectangle((int)SX(gara == MARTELLO ? 1.2f : 0), 700, 8, 240, WHITE); for (int m = 20; m <= 100; m += 10) { DrawRectangle((int)SX((float)m), 860, 4, 60, Hex(0xffffff, 200)); } }
        if (gara == MARTELLO) DrawEllipse((int)SX(0), 905, 90, 18, Hex(0xd8d8d8));
        if (gara == ALTO) {
            float bx = SX(0);
            DrawRectangle((int)bx - 6, (int)(SUOLO - 2.6f * PXM), 10, (int)(2.6f * PXM), Hex(0xd8d8e0)); DrawRectangle((int)bx + 90, (int)(SUOLO - 2.6f * PXM), 10, (int)(2.6f * PXM), Hex(0xd8d8e0));
            float by = SUOLO - altezza * PXM;
            if (!(caduto && fase >= 3)) DrawRectangle((int)bx - 6, (int)by, 106, 8, Hex(0xffd23a));
            else DrawLineEx({ bx - 6, by }, { bx + 100, SUOLO - 10 }, 8, Hex(0xffd23a));
            DrawRectangleRounded({ bx + 20, SUOLO - 50, 300, 60 }, 0.3f, 6, Hex(0x3a6ae8));
        }
        // ostacoli e rivali (corsie piu' lontane prima)
        for (int k = (int)riv.size() - 1; k >= 0; k--) {
            float y = SUOLO - 60 * (k + 1);
            if (gara == OSTACOLI) for (size_t i = 0; i < ostacoli.size(); i++) arcade::Sprite(tOst, SX(ostacoli[i]) + (k + 1) * 6, y - 22, 0.3f, 0, ConAlfa(WHITE, 0.9f));
            const Rivale& r = riv[k];
            int fr = r.v > 0.5f ? ((int)(r.fase * 6)) % 6 : 0;
            if (r.arrivato && r.v < 1) fr = 8;
            bool sopra = gara == OSTACOLI && [&] { for (float o : ostacoli) if (std::fabs(r.x - o) < 0.8f) return true; return false; }();
            if (!DisegnaGrafica(Elem("nemici", r.tipo), { SX(r.x), y - 70 }, 150, "corsa", tempo, false)) Atleta(tRiv[r.tipo], SX(r.x), y - (sopra ? 40 : 0), sopra ? 6 : fr, 0.62f);
        }
        if (gara == OSTACOLI) for (size_t i = 0; i < ostacoli.size(); i++) {
            float sx = SX(ostacoli[i]);
            if (abbattuto[i]) DrawTexturePro(tOst, { 0, 0, 128, 160 }, { sx, SUOLO - 20, 64, 80 }, { 32, 40 }, 80, WHITE);
            else arcade::Sprite(tOst, sx, SUOLO - 26, 0.36f);
        }
        // Lampo
        if (!InMorte() || true) {
            float lx = SX(x), ly = SUOLO;
            int fr = 0;
            bool corre = v > 0.4f;
            if (fase == 1 || fase == 2) fr = corre ? ((int)(fasePasso * 6)) % 6 : 0;
            if (gara == OSTACOLI && tSalto > 0) { ly -= std::sin((0.5f - tSalto) / 0.5f * PI_F) * 70; fr = 6; }
            if (fase == 2 && gara != ALTO) fr = gara == LUNGO ? 6 : 7;
            if (gara == MARTELLO && fase <= 2) {
                fr = 7; lx = SX(0);
                float a = giro;
                float hx = lx + std::cos(a) * 110, hy = SUOLO - 110 - std::sin(a) * 40;
                DrawLineEx({ lx + 10, SUOLO - 120 }, { hx, hy }, 4, Hex(0x8a8a9a));
                arcade::Sprite(tPalla, hx, hy, 0.7f);
            }
            if (fase >= 3 && (gara == LUNGO || gara == ALTO)) { lx = SX(ox); ly = SUOLO - oy * PXM; fr = fase == 3 ? 6 : (gara == ALTO && caduto ? 6 : 8); }
            if (fase >= 3 && (gara == GIAVELLOTTO || gara == MARTELLO)) fr = (fase == 4 && misura >= Q()) ? 8 : 7;
            if (fase >= 4 && Corsa()) fr = 8;
            if (InFesta()) fr = 8;
            if (gara == ALTO && fase == 3) {   // salto dorsale: ruotato
                DrawTexturePro(tLampo[6], { 0, 0, 256, 256 }, { lx, ly - 60, 205, 205 }, { 102, 140 }, -70 - (1 - Clamp(oy / std::max(0.5f, altezza), 0.0f, 1.0f)) * 40, WHITE);
            } else if (!EroeProprio({ lx, ly - 70 }, 160, fr < 6 ? "corsa" : fr == 8 ? "festa" : "salto")) Atleta(tLampo, lx, ly, fr, 0.8f);
            // l'attrezzo in volo
            if (fase == 2 && gara == GIAVELLOTTO) DrawTexturePro(tGiav, { 0, 0, 320, 32 }, { lx + 10, ly - 150, 260, 26 }, { 130, 13 }, -ang, WHITE);
            if (fase >= 3 && gara == GIAVELLOTTO) DrawTexturePro(tGiav, { 0, 0, 320, 32 }, { SX(ox), SUOLO - oy * PXM, 260, 26 }, { 216, 13 }, -std::atan2(ovy, ovx) * RAD2DEG * (fase == 3), WHITE);
            if (fase >= 3 && gara == MARTELLO) arcade::Sprite(tPalla, SX(ox), SUOLO - oy * PXM - 16, 0.7f);
        }
        // misuratore della velocita' e dell'angolo
        DrawRectangleRounded({ 60, 990, 420, 30 }, 0.5f, 6, Hex(0x1a1a2a, 200));
        DrawRectangleRounded({ 60, 990, 420 * Clamp(v / 12.5f, 0.0f, 1.0f), 30 }, 0.5f, 6, ColorLerp(Hex(0x5ad85a), Hex(0xff5a3a), v / 12.5f));
        Scritta("VELOCITA'", 70, 960, 22, WHITE, -1);
        if (fase == 2) { Scritta(std::to_string((int)ang) + " gradi", 520, 1004, 30, Hex(0xffd23a), -1); }
        if (fase == 0) Scritta(Corsa() ? "PRONTI..." : (gara == MARTELLO ? "GIRA A RITMO, POI LANCIA!" : "RINCORSA A RITMO!"), 960, 300, 48, Hex(0xffd23a), 0);
    }
    void HudExtra() override {
        char b[64];
        Scritta(NOMI_GARE[gara], 430, 24, 22, Hex(0xa8f0a0), -1);
        if (Corsa()) std::snprintf(b, sizeof b, "qualifica %.2f s", Q()); else std::snprintf(b, sizeof b, "qualifica %.2f m", Q());
        Scritta(b, 430, 60, 26, WHITE, -1);
        if (Corsa()) std::snprintf(b, sizeof b, "%.2f s", t);
        else if (gara == ALTO) std::snprintf(b, sizeof b, "asticella %.2f m", altezza);
        else std::snprintf(b, sizeof b, "migliore %.2f m", best);
        Scritta(b, 1260, 30, 28, Hex(0xffe066), -1);
        if (!Corsa() && gara != ALTO) Scritta("prova " + std::to_string(std::min(prova + 1, IntDi(Gen(), "prove", 3))) + " di " + std::to_string(IntDi(Gen(), "prove", 3)), 1260, 64, 22, WHITE, -1);
        if (gara == ALTO) Scritta("errori " + std::to_string(sbagli) + " di 3", 1260, 64, 22, WHITE, -1);
    }
    void DisegnaVita(float x0, float y0, float s) override { arcade::Sprite(tLampo[0], x0, y0, 0.15f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaOlimpiadi() { return std::unique_ptr<GiocoArcade>(new Olimpiadi()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaOlimpiadi() { return sala::CreaOlimpiadi(); }
}  // namespace arcade
