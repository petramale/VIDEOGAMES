// OLIMPIADI DEL BOSCO - sei gare di atletica a colpi di tasti (genere delle olimpiadi da sala giochi, 1983).
// Gioco originale di Mario Petramale - Elvantis.
//
// Lampo, il velocista del paese, gareggia contro Tazio, Bruno, Cesare e Vito nello stadio fra gli alberi del
// bosco. Si corre premendo a ritmo sinistra e destra (o due pulsanti alternati): piu' veloce e regolare, piu'
// si corre. Nei salti e nei lanci si preme il pulsante al momento giusto e lo si tiene per scegliere l'angolo.
// Gare: 100 metri, salto in lungo, giavellotto, 110 ostacoli, lancio del martello e salto in alto. Per passare
// alla gara dopo bisogna fare almeno il risultato di qualificazione.
#include "sala_guerra.h"
#include "cose.h"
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
constexpr int NTIPI = 4;
const char* NOMI_N[NTIPI] = { "Tazio", "Bruno", "Cesare", "Vito" };
const char* COL_N[NTIPI] = { "#a8481c", "#1c1a1e", "#d8b060", "#4a3020" };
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
        return { { "pelo", "#6a4020" }, { "maglia", "#e83a2a" }, { "pantaloncini", "#2a2a3a" }, { "spinta", 0.85 }, { "prove", 3 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("pelo", "Capelli di Lampo"), Cn("maglia", "Canottiera"), Cn("pantaloncini", "Pantaloncini"),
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
        schema.push_back(Categoria("nemici", "Rivali", true, "Gli altri atleti.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore dei capelli"), Cn("maglia", "Canottiera"), N("velocita", "Bravura (%)", 50, 150, 1) }), NTIPI, NTIPI, "Atleta"));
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
    enum { SALTO = 8, LANCIO = 9, FESTA = 10, FERMO = 14, POSE };      // 0..7 corsa, 10..13 festa
    static constexpr int TIFOSI = 9;
    Texture2D tLampo[POSE]{}, tRiv[NTIPI][POSE]{}, tPalla{}, tOst[2]{}, tAlbero[3]{}, tTifo[TIFOSI][4]{};
    std::string firma;

    // ---------------- grafica ----------------
    // un atleta vero: canottiera, pantaloncini, gambe e braccia nude
    static Persona Corridore(int k, const std::string& capelli, const std::string& maglia, const std::string& calzoni) {
        static const char* PE[5] = { "#e8b48c", "#f0c4a0", "#6a4028", "#d89a6c", "#8a5a38" }; static const int ST[5] = { 0, 3, 0, 1, 4 };
        Persona p; p.pelle = PE[(k + 1) % 5]; p.capelli = capelli; p.stileCapelli = ST[(k + 1) % 5]; p.maglia = maglia; p.pantaloni = calzoni; p.scarpe = "#f4f4f4";
        p.gambeNude = p.braccia_nude = true; p.grosso = k == 3 ? 1.12f : k == 1 ? 1.06f : 1; if (k == 0) { p.cappello = "fascia"; p.coloreCappello = maglia; } if (k == 3) p.baffi = true;
        return p;
    }
    void PreparaGrafica() override {
        std::string pe = Esa(ColoreDi(Gen(), "pelo", Hex(0x6a4020))), ma = Esa(ColoreDi(Gen(), "maglia", Hex(0xe83a2a))), ca = Esa(ColoreDi(Gen(), "pantaloncini", Hex(0x2a2a3a)));
        std::string f = pe + ma + ca;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff))) + Esa(ColoreDi(Elem("nemici", k), "maglia", Hex(0xffffff)));
        if (f == firma && tPalla.id) return;
        firma = f;
        auto Fai = [&](Texture2D* arr, const Persona& p) {
            for (int i = 0; i < POSE; i++) {
                Libera(arr[i]);
                arr[i] = Dipinto(256, 256, [&](K& c) { if (i < SALTO) DipingiPersona(c, p, 1, i / 8.0f); else if (i == SALTO) DipingiPersona(c, p, 2, 0.5f); else if (i == LANCIO) DipingiPersona(c, p, 6, 0.4f); else if (i < FERMO) DipingiPersona(c, p, 4, (i - FESTA) / 4.0f); else DipingiPersona(c, p, 0, 0); });
            }
        };
        Fai(tLampo, Corridore(-1, pe, ma, ca));
        for (int k = 0; k < NTIPI; k++) Fai(tRiv[k], Corridore(k, Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff))), Esa(ColoreDi(Elem("nemici", k), "maglia", Hex(0xffffff))), "#2a2a3a"));
        // il pubblico: gente diversa, seduta o in piedi a fare il tifo
        const char* CA[TIFOSI] = { "#3a2010", "#c89040", "#1a1a1e", "#8a4a20", "#b8b0a8", "#5a3010", "#d8b870", "#2a1810", "#a8501c" };
        const char* MG[TIFOSI] = { "#d83a3a", "#3a7ad8", "#f0c030", "#38a860", "#e8e8e8", "#8a4ab8", "#e87a2a", "#2aa8b8", "#d85a90" };
        const char* PL[4] = { "#f0c4a0", "#d89a6c", "#8a5a38", "#e8b48c" }; const char* CP[TIFOSI] = { "", "", "berretto", "", "basco", "", "visiera", "", "" };
        for (int k = 0; k < TIFOSI; k++) {
            Persona p; p.capelli = CA[k]; p.maglia = MG[k]; p.pelle = PL[k % 4]; p.stileCapelli = (k * 7) % 4; p.ciglia = k % 2; p.braccia_nude = k % 3 == 0; p.cappello = CP[k]; p.coloreCappello = MG[(k + 4) % TIFOSI];
            for (int i = 0; i < 4; i++) { Libera(tTifo[k][i]); tTifo[k][i] = Dipinto(256, 256, [&](K& c) { if (i == 0) DipingiPersona(c, p, 0, 0.2f); else DipingiPersona(c, p, 4, (i - 1) / 3.0f); }); }
        }
        Libera(tPalla); tPalla = cose::Fotografa([](scu::Modello& M) { M.Nuova(scu::METALLO, 0.02f, 0.25f, 0.4f).Palla(0, { 0, 0, 0 }, 0.6f, { 92, 92, 104, 255 }, 0.03f); }, 0.62f, 0, 20, 64);
        for (int k = 0; k < 2; k++) { Libera(tOst[k]); tOst[k] = mezzi::Quadro(200, 200, mezzi::OSTACOLO, { Hex(0xe83a2a) }, k ? 65 : 38, k ? 60 : 14, 0.99f); }
        const int AL[3] = { mezzi::QUERCIA, mezzi::PINO, mezzi::QUERCIA }; const unsigned VE[3] = { 0x4a8a3a, 0x2a6a3a, 0x6a9a3a };
        for (int k = 0; k < 3; k++) { Libera(tAlbero[k]); tAlbero[k] = mezzi::Quadro(320, 420, AL[k], { Hex(VE[k]) }, 40.0f * k, 8, 0.99f); }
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
    void Atleta(Texture2D* arr, float sx, float yy, int fr, float sc = 0.8f, float terra = 0) {
        OmbraATerra(sx, terra > 0 ? terra : yy, 62 * sc, 13 * sc, 0.6f); arcade::Sprite(arr[fr], sx, yy - 128 * sc + 8 * sc, sc);
    }
    int Gioia() const { return FESTA + ((int)(tempo * 7)) % 4; }
    // il giavellotto: centro, angolo (gradi in su) e lunghezza
    static void Giavellotto(float cx, float cy, float gradi, float l = 250) {
        float a = -gradi * DEG2RAD; Vector2 d{ std::cos(a), std::sin(a) }, p{ cx - d.x * l * 0.5f, cy - d.y * l * 0.5f }, q{ cx + d.x * l * 0.5f, cy + d.y * l * 0.5f };
        materia::Asta(p, q, 6, Hex(0xe8dcc0)); materia::Asta({ cx - d.x * 24, cy - d.y * 24 }, { cx + d.x * 24, cy + d.y * 24 }, 9, Hex(0xc83a2a)); materia::Asta({ q.x - d.x * 26, q.y - d.y * 26 }, { q.x + d.x * 8, q.y + d.y * 8 }, 5, Hex(0xb8c0cc));
    }
    void Stadio(Color cielo) {
        DrawRectangleGradientV(0, (int)HUD, 1920, 400, cielo, ColorLerp(cielo, WHITE, 0.55f)); Bagliore(1500, 190, 240, Hex(0xfff0c0, 120));
        for (int i = 0; i < 7; i++) Nuvola(Avvolgi(i * 340 + tempo * (6 + i) - camX * 0.06f, 2400) - 240, 150 + 90 * Hash01(i * 3), 320 + 160 * Hash01(i), i, 0.85f);
        for (int l = 0; l < 2; l++) for (int i = 0; i < 16; i++) { float xx = Avvolgi(i * 170 + 60 * Hash01(i + l * 40) - camX * (0.14f + 0.08f * l), 2720) - 300; float g = 0.72f + 0.25f * Hash01(i * 5 + l); arcade::Sprite(tAlbero[(i + l) % 3], xx, 372 + 26 * l - 150 * g + 60, g, 0.6f * std::sin(tempo + i), l ? WHITE : Mescola(WHITE, cielo, 0.35f)); }
        // la tribuna: gradoni di cemento e gente vera, che si alza quando c'e' da applaudire
        float cx = camX * 0.5f; bool festa = fase >= 4 || InFesta();
                for (int r = 0; r < 5; r++) {
            float y = 440 + r * 46.0f; materia::Lastra(materia::CEMENTO, { 0, y - 6, 1920, 54 }, Mescola(Hex(0xc8c0b4), BLACK, 0.06f * (r % 2)), { cx, r * 90.0f }, 0.7f, 0, 0.35f); DrawRectangle(0, (int)y - 6, 1920, 4, Hex(0xffffff, 90));
            int k0 = (int)std::floor((cx - 60) / 46);
            for (int k = k0; k < k0 + 46; k++) {
                float h = Hash01(k * 13 + r * 977 + 5000); if (h < 0.10f) continue;
                int chi = (int)(Hash01(k * 31 + r * 331 + 7000) * TIFOSI) % TIFOSI; float ritmo = std::sin(tempo * (5 + 3 * h) + k * 1.7f); bool su = festa || std::sin(tempo * 0.6f + k * 0.35f + r) > 0.93f;
                arcade::Sprite(tTifo[chi][su ? 1 + ((int)(tempo * 6 + h * 9)) % 3 : 0], k * 46 - cx + 12 * h + (r % 2) * 20, y + 8 - 40 - (su ? std::max(0.0f, ritmo) * 8 : 0), 0.36f, 0, Mescola(WHITE, Hex(0x50586a), 0.30f - 0.06f * r), h > 0.55f);
            }
        }
        // cartelloni a bordo pista
        const char* CT[6] = { "ELVANTIS", "OLIMPIADI DEL BOSCO", "FORZA LAMPO!", "PASTIFICIO TIGLI", "ELVANTIS", "GELATERIA DEL PONTE" }; const unsigned CO[6] = { 0x1a4a9a, 0x2a7a3a, 0xc8342a, 0xe8b020, 0x1a4a9a, 0xd85a90 };
        for (int k = (int)std::floor(cx / 380); k * 380 - cx < 1920; k++) { int q = ((k % 6) + 6) % 6; float xx = k * 380 - cx; materia::Lastra(materia::METALLO, { xx + 3, 640, 374, 50 }, Hex(CO[q]), { 0, k * 60.0f }, 0.8f, 5, 0.15f); Scritta(CT[q], xx + 190, 666, 26, WHITE, 0); }
        for (int k = (int)std::floor(cx / 760); k * 760 - cx < 2000; k++) materia::Bandiera(k * 760 - cx + 40, 640, 250, Hex(CO[((k * 5 + 60) % 6)]), tempo + k);
        materia::Lastra(materia::PRATO, { 0, 688, 1920, 392 }, Hex(0x6ab84a), { camX, 0 }, 0.8f, 0, 0.15f);
        for (int k = (int)std::floor(camX / 640); k * 640 - camX < 1920; k++) DrawRectangle((int)(k * 640 - camX), 944, 320, 136, Hex(0xffffff, 16));
    }
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x8ad0f8));
        if (!SfondoProprio()) Stadio(cielo);
        // pista a corsie
        materia::Lastra(materia::ASFALTO, { 0, 700, 1920, 240 }, Hex(0xe06a4a), { camX, 0 }, 0.6f, 0, 0.08f); for (int i = 0; i < 4; i++) DrawRectangleGradientV(0, 700 + i * 60, 1920, 16, Hex(0x000000, 40), Hex(0x000000, 0));
        for (int i = 0; i < 5; i++) DrawRectangle(0, 700 + i * 60, 1920, 3, Hex(0xf0f0f0, 200));
        for (int m = (int)std::floor(camX / PXM / 10) * 10; m < camX / PXM + 40; m += 10) { float sx = SX((float)m); DrawRectangle((int)sx, 700, 4, 240, Hex(0xf0f0f0, 120)); if (m >= 0) Scritta(std::to_string(m), sx + 8, 950, 22, WHITE, -1); }
        if (Corsa()) {
            float fine = gara == CENTO ? 100 : 110;
            for (int i = 0; i < 4; i++) for (int k = 0; k < 6; k++) DrawRectangle((int)SX(fine) + (k % 2) * 12, 702 + i * 60 + (k / 2) * 20, 12, 20, (k + i) % 2 ? WHITE : BLACK);
            DrawRectangle((int)SX(0), 700, 6, 240, WHITE);
        }
        if (gara == LUNGO) { DrawRectangle((int)SX(0) - 10, 880, 20, 30, WHITE); materia::Lastra(materia::SABBIA, { SX(1), 862, 10 * PXM, 66 }, Hex(0xf0dca0), { 0, 0 }, 0.6f, 6, 0.1f); for (int m = 5; m <= 9; m++) DrawRectangle((int)SX((float)m), 870, 3, 50, Hex(0x8a7a5a)); }
        if (gara == GIAVELLOTTO || gara == MARTELLO) { DrawRectangle((int)SX(gara == MARTELLO ? 1.2f : 0), 700, 8, 240, WHITE); for (int m = 20; m <= 100; m += 10) { DrawRectangle((int)SX((float)m), 860, 4, 60, Hex(0xffffff, 200)); } }
        if (gara == MARTELLO) { DrawEllipse((int)SX(0), 905, 98, 22, Hex(0xf4f4f4)); DrawEllipse((int)SX(0), 905, 90, 18, Hex(0xb8b0a8)); for (int i = 0; i < 7; i++) materia::Asta({ SX(0) - 190 + i * 22, 900.0f - i * 6 }, { SX(0) - 190 + i * 22, 640.0f - i * 6 }, 7, Hex(0xb8c0c8)); for (int i = 0; i < 11; i++) { DrawLineEx({ SX(0) - 190, 660.0f + i * 22 }, { SX(0) - 58, 624.0f + i * 22 }, 1.5f, Hex(0xf0f0f0, 150)); DrawLineEx({ SX(0) - 190 + i * 13.2f, 656 - i * 3.6f }, { SX(0) - 190 + i * 13.2f, 896 - i * 3.6f }, 1.5f, Hex(0xf0f0f0, 150)); } }
        if (gara == ALTO) {
            float bx = SX(0);
            OmbraATerra(bx + 190, SUOLO + 14, 200, 22, 0.6f); materia::Lastra(materia::PIASTRELLE, { bx + 24, SUOLO - 62, 320, 74 }, Hex(0x3a6ae8), { 0, 0 }, 1.6f, 12, 0.3f); materia::Lastra(materia::CEMENTO, { bx + 18, SUOLO - 72, 332, 18 }, Hex(0x7aa0f8), { 0, 0 }, 0.6f, 8, 0.05f);
            for (float d : { -1.0f, 94.0f }) { materia::Asta({ bx + d, SUOLO + 6 }, { bx + d, SUOLO - 2.7f * PXM }, 10, Hex(0xd8dce4)); materia::Asta({ bx + d - 24, SUOLO + 6 }, { bx + d + 24, SUOLO + 6 }, 10, Hex(0x8a929c)); }
            float by = SUOLO - altezza * PXM;
            if (!(caduto && fase >= 3)) { materia::Asta({ bx - 8, by + 4 }, { bx + 102, by + 4 }, 8, Hex(0xffd23a)); for (int i = 0; i < 3; i++) materia::Asta({ bx + 6 + i * 34, by + 4 }, { bx + 20 + i * 34, by + 4 }, 8, Hex(0x2a2a30)); }
            else materia::Asta({ bx - 6, by }, { bx + 100, SUOLO - 10 }, 8, Hex(0xffd23a));
        }
        // ostacoli e rivali (corsie piu' lontane prima)
        for (int k = (int)riv.size() - 1; k >= 0; k--) {
            float y = SUOLO - 60 * (k + 1);
            if (gara == OSTACOLI) for (size_t i = 0; i < ostacoli.size(); i++) { OmbraATerra(SX(ostacoli[i]) + 4, y, 30, 7, 0.6f); arcade::Sprite(tOst[0], SX(ostacoli[i]), y - 27, 0.30f); }
            const Rivale& r = riv[k];
            int fr = r.v > 0.5f ? ((int)(r.fase * 8)) % 8 : FERMO;
            if (r.arrivato && r.v < 1) fr = Gioia();
            bool sopra = gara == OSTACOLI && [&] { for (float o : ostacoli) if (std::fabs(r.x - o) < 0.8f) return true; return false; }();
            if (!DisegnaGrafica(Elem("nemici", r.tipo), { SX(r.x), y - 70 }, 150, "corsa", tempo, false)) Atleta(tRiv[r.tipo], SX(r.x), y - (sopra ? 40 : 0), sopra ? SALTO : fr, 0.72f, y);
        }
        if (gara == OSTACOLI) for (size_t i = 0; i < ostacoli.size(); i++) {
            float sx = SX(ostacoli[i]);
            OmbraATerra(sx + 4, SUOLO, 40, 9, 0.6f);
            if (abbattuto[i]) arcade::Sprite(tOst[1], sx + 14, SUOLO - 18, 0.36f, 84);
            else arcade::Sprite(tOst[0], sx, SUOLO - 34, 0.38f);
        }
        // Lampo
        if (!InMorte() || true) {
            float lx = SX(x), ly = SUOLO;
            int fr = FERMO;
            bool corre = v > 0.4f;
            if (fase == 1 || fase == 2) fr = corre ? ((int)(fasePasso * 8)) % 8 : FERMO;
            if (gara == OSTACOLI && tSalto > 0) { ly -= std::sin((0.5f - tSalto) / 0.5f * PI_F) * 70; fr = SALTO; }
            if (fase == 2 && gara != ALTO) fr = gara == LUNGO ? SALTO : LANCIO;
            if (gara == MARTELLO && fase <= 2) {
                fr = LANCIO; lx = SX(0);
                float a = giro;
                float hx = lx + std::cos(a) * 110, hy = SUOLO - 110 - std::sin(a) * 40;
                DrawLineEx({ lx + 10, SUOLO - 120 }, { hx, hy }, 4, Hex(0x8a8a9a));
                arcade::Sprite(tPalla, hx, hy, 0.7f);
            }
            if (fase >= 3 && (gara == LUNGO || gara == ALTO)) { lx = SX(ox); ly = SUOLO - oy * PXM; fr = fase == 3 ? (int)SALTO : (gara == ALTO && caduto ? (int)FERMO : Gioia()); }
            if (fase >= 3 && (gara == GIAVELLOTTO || gara == MARTELLO)) fr = (fase == 4 && misura >= Q()) ? Gioia() : fase == 4 ? (int)FERMO : (int)LANCIO;
            if (fase >= 4 && Corsa()) fr = Gioia();
            if (InFesta()) fr = Gioia();
            if (gara == ALTO && fase == 3) {   // salto dorsale: ruotato
                DrawTexturePro(tLampo[SALTO], { 0, 0, 256, 256 }, { lx, ly - 60, 205, 205 }, { 102, 140 }, -70 - (1 - Clamp(oy / std::max(0.5f, altezza), 0.0f, 1.0f)) * 40, WHITE);
            } else if (!EroeProprio({ lx, ly - 70 }, 160, fr < SALTO ? "corsa" : fr == FERMO ? "fermo" : fr >= FESTA ? "festa" : "salto")) Atleta(tLampo, lx, ly, fr, 0.88f, SUOLO);
            // l'attrezzo in volo
            if (fase == 2 && gara == GIAVELLOTTO) Giavellotto(lx + 10, ly - 150, ang);
            if (fase == 1 && gara == GIAVELLOTTO) Giavellotto(lx + 4, ly - 146 + 4 * std::sin(fasePasso * TAU * 2), 8);
            if (fase >= 3 && gara == GIAVELLOTTO) { float g = fase == 3 ? std::atan2(ovy, ovx) : -0.6f; Giavellotto(SX(ox) - std::cos(g) * 90, SUOLO - oy * PXM + std::sin(g) * 90, g * RAD2DEG); OmbraATerra(SX(ox) - 40, SUOLO + 4, 60, 6, 0.4f); }
            if (fase >= 3 && gara == MARTELLO) arcade::Sprite(tPalla, SX(ox), SUOLO - oy * PXM - 16, 0.7f, oy * 200);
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
    void DisegnaVita(float x0, float y0, float s) override { arcade::Sprite(tLampo[FERMO], x0, y0, 0.19f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaOlimpiadi() { return std::unique_ptr<GiocoArcade>(new Olimpiadi()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaOlimpiadi() { return sala::CreaOlimpiadi(); }
}  // namespace arcade
