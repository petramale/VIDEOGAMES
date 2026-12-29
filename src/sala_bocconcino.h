// Bocconcino: il gioco del labirinto con quattro inseguitori. Anche Lumilla parte da qui.
#pragma once
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
using namespace arte;

static const char* NOMI_SPIRITI[4] = { "Raffica", "Brezza", "Mulinello", "Zefiro" };
static const char* COLORI_SPIRITI[4] = { "#ff6a8a", "#5ad8ff", "#c88aff", "#ffb04a" };
static const char* NOMI_FRUTTI[6] = { "Ciliegie", "Fragola", "Pera", "Uva", "Anguria", "Banana" };
static const int PUNTI_FRUTTI[6] = { 100, 300, 500, 700, 1000, 2000 };

struct Spirito {
    Mobile m;
    int tipo = 0;            // 0..3: comportamento
    int stato = 0;           // 0 in casa, 1 esce, 2 libero, 3 occhietti (torna a casa)
    float attesa = 0;        // secondi prima di uscire
    bool paura = false;
};

class Bocconcino : public Sala {
public:
    // per i giochi "figli" (Lumilla): grafica e nomi diversi, stesso labirinto con inseguitori
    virtual const char* Cat() const { return "spiriti"; }

    const char* Nome() const override { return "bocconcino"; }
    std::string Titolo() const override { return "Bocconcino nel Giardino dei Semi"; }
    std::string NomeEroe() const override { return "Bocconcino"; }
    const char* Missione() const override { return "Mangia tutti i semi del giardino!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD, levetta o mouse: muovi Bocconcino (la svolta si prenota prima dell'incrocio)",
                 "Mangia tutti i semi per finire il giardino",
                 "Le bacche d'oro fanno scappare gli spiritelli: acchiappali finche' sono azzurri!",
                 "I tunnel ai lati portano dall'altra parte del giardino" };
    }

    // ---------------- dati ----------------
    json GeneralePredefinito() const override {
        return { { "colore", "#ffc928" }, { "coloreCappello", "#8a4a1f" }, { "coloreScarpe", "#e2402b" }, { "velocitaEroe", 7.2 },
                 { "puntiSeme", 10 }, { "puntiBacca", 50 }, { "puntiSpirito", 200 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("colore", "Colore del corpo"), Cn("coloreCappello", "Colore del riccio (cappello)"), Cn("coloreScarpe", "Colore delle scarpe"),
                             N("velocitaEroe", "Velocita' (caselle al secondo)", 3, 14, 0.1, "%.1f"), N("puntiSeme", "Punti per seme", 0, 500, 1),
                             N("puntiBacca", "Punti per bacca d'oro", 0, 2000, 5), N("puntiSpirito", "Punti per il primo spiritello (poi doppi)", 0, 5000, 50) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Il Prato delle Margherite", "Il Viale dei Tigli", "L'Orto Fiorito", "Il Roseto", "Il Frutteto", "Il Giardino d'Inverno",
                                 "Il Labirinto di Bosso", "La Serra delle Farfalle", "Il Giardino di Mezzanotte", "Il Giardino del Re" };
        const char* siepi[10] = { "#3fae4a", "#2f9a5a", "#5aa83a", "#c84a6a", "#7a9a2a", "#6ab0d0", "#2a7a3a", "#3aa88a", "#3a5ab0", "#d0a02a" };
        const char* prati[10] = { "#1d3a22", "#1a3328", "#2a3a1a", "#3a1f2a", "#2e3418", "#1a2a3a", "#142a1a", "#173430", "#0c1230", "#2a2210" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "larghezza", k < 3 ? 27 : 31 }, { "anelli", 0.10 + 0.02 * (k % 4) }, { "spiriti", std::min(4, 2 + k) },
                          { "paura", std::max(2.0, 8.0 - 0.6 * k) }, { "stile", k == 5 ? 4 : k == 3 ? 1 : k == 9 ? 3 : 0 }, { "siepe", siepi[k] }, { "prato", prati[k] },
                          { "frutto", std::min(5, k / 2) }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 500 + 250 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del giardino (0 = nuova ogni partita)", 0, 99999, 1), N("larghezza", "Larghezza (caselle)", 19, 35, 4),
                             N("anelli", "Passaggi in piu' (0..1)", 0, 0.6, 0.01, "%.2f"), N("spiriti", "Spiritelli in gioco", 0, 4, 1),
                             N("paura", "Secondi di paura dopo la bacca", 0, 15, 0.5, "%.1f"),
                             Sc("stile", "Stile delle siepi", { "Siepe", "Mattoni", "Neon", "Pietra", "Ghiaccio", "Legno" }), Cn("siepe", "Colore delle siepi"),
                             Cn("prato", "Colore dei sentieri"), Sc("frutto", "Frutto bonus", { "Ciliegie", "Fragola", "Pera", "Uva", "Anguria", "Banana" }) });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("spiriti", "Spiritelli", true,
                                   "I quattro spiritelli del vento: nome, colore, come inseguono Bocconcino e quanto sono veloci. Escono dalla casetta uno dopo l'altro.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"),
                                                 Sc("comportamento", "Comportamento", { "Insegue", "Anticipa", "Accerchia", "Timido", "A caso" }),
                                                 N("velocita", "Velocita' (%)", 30, 200, 5), N("uscita", "Esce dopo (secondi)", 0, 60, 0.5, "%.1f") }),
                                   4, 4, "Spiritello"));
        json s = json::array();
        for (int k = 0; k < 4; k++) s.push_back({ { "nome", NOMI_SPIRITI[k] }, { "colore", COLORI_SPIRITI[k] }, { "comportamento", k }, { "velocita", 92 + k * 2 }, { "uscita", k * 3.5 } });
        pred["spiriti"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "bo_seme", "Seme mangiato" }, { "bo_bacca", "Bacca d'oro" }, { "bo_spirito", "Spiritello acchiappato" }, { "bo_frutto", "Frutto preso" },
                 { "bo_occhi", "Occhietti che tornano a casa" } };
    }
    void CreaSuoni() override {
        CreaSuono("bo_seme", 0.09f, [](float t) { return 0.22f * Onda(1, (420 + 2600 * t) * t) * Inviluppo(t, 0, 0.09f, 1.5f); });
        CreaSuono("bo_bacca", 0.5f, [](float t) { return 0.24f * Onda(3, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.5f, 1) + 0.1f * Onda(0, (600 + 1800 * t) * t) * Inviluppo(t, 0, 0.3f, 2); });
        CreaSuono("bo_spirito", 0.55f, [](float t) { return 0.26f * Onda(1, (1600 - 1300 * t) * t) * Inviluppo(t, 0, 0.55f, 1) + 0.1f * Rumore() * Inviluppo(t, 0, 0.1f, 3); });
        CreaSuono("bo_frutto", 0.45f, [](float t) { static const float m[] = { 784, 988, 1175, 1568 }; int n = std::min(3, (int)(t * 9)); return 0.24f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.45f, 1.2f); });
        CreaSuono("bo_occhi", 0.35f, [](float t) { return 0.14f * Onda(0, (900 + 400 * std::sin(t * 60)) * t) * Inviluppo(t, 0, 0.35f, 1.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Bocconcino - Tema", 138, 8, "C5:1 E5:1 G5:1 C6:1 B5:1 G5:1 E5:2 F5:1 A5:1 C6:1 A5:1 G5:2 E5:2 D5:1 F5:1 A5:1 F5:1 E5:1 G5:1 C6:2 B5:1 A5:1 G5:1 F5:1 E5:4",
                    "E4:2 G4:2 F4:2 A4:2 E4:2 G4:2 D4:2 G4:2", "C2:1 C3:1 G2:1 C3:1 F2:1 F3:1 C3:1 F3:1 C2:1 C3:1 G2:1 C3:1 G1:1 G2:1 D3:1 G2:1", "K.h.S.h.K.hKS.h."),
            Componi("Bocconcino - Corsa nel prato", 150, 8, "G5:1 G5:1 A5:1 B5:1 D6:2 B5:2 C6:1 B5:1 A5:1 G5:1 E5:2 D5:2 E5:1 G5:1 A5:1 B5:1 A5:1 G5:1 E5:1 D5:1 G5:4 R:4",
                    "G3:1 B3:1 D4:1 B3:1 C4:1 E4:1 G4:1 E4:1", "G2:1 R:1 G2:1 D2:1 C2:1 R:1 C2:1 G1:1", "K.hhS.h.K.hhS.hS"),
            Componi("Bocconcino - Siepi di sera", 126, 8, "A4:1 C5:1 E5:1 A5:2 G5:1 E5:1 F5:2 D5:2 E5:1 C5:1 D5:1 B4:1 C5:2 A4:2 B4:1 D5:1 F5:1 E5:1 D5:1 C5:1 B4:2 A4:4",
                    "A3:2 E4:2 F3:2 C4:2 G3:2 D4:2 E3:2 B3:2", "A1:1 A2:1 E2:1 A2:1 F1:1 F2:1 C2:1 F2:1 G1:1 G2:1 D2:1 G2:1 E1:1 E2:1 B1:1 E2:1", "K.h.S.hhK.h.S.ho"),
            Componi("Bocconcino - Il frutteto", 144, 8, "E5:1 F5:1 G5:1 E5:1 C6:2 G5:2 A5:1 G5:1 F5:1 D5:1 E5:2 C5:2 D5:1 E5:1 F5:1 A5:1 G5:1 F5:1 E5:1 D5:1 C5:4 R:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 C5:1 A4:1", "C2:2 G2:2 F2:2 C2:2 D2:2 G2:2 C2:4", "K..hS.h.K.h.S.hh"),
        };
    }

    // ---------------- stato ----------------
    Griglia g;
    float cella = 42;
    Vector2 orig{ 0, 0 };
    Mobile eroe;
    int dirVista = 0;           // dove guarda (0 destra, 1 giu', 2 sinistra, 3 su)
    float bocca = 0;            // animazione della bocca
    std::vector<unsigned char> semi;   // 0 niente, 1 seme, 2 bacca
    int semiRimasti = 0, semiTotali = 0, mangiati = 0;
    std::vector<Spirito> spiriti;
    float tPaura = 0, tCaccia = 0;   // tCaccia: alternanza dispersione / inseguimento
    int faseCaccia = 0, catena = 0;
    int casaX = 0, casaY = 0, portaX = 0, portaY = 0, startX = 0, startY = 0;
    int frutto = -1; float tFrutto = 0; int fruttiUsciti = 0;
    float tSeme = 0;
    Texture2D tMuri{}, tEroe[3][3]{}, tSpirito[4][2]{}, tPauraS[2]{}, tOcchi[4]{}, tSeme2{}, tBacca{}, tFrutti[6]{};
    std::string firmaEroe, firmaMuri;

    // ---------------- grafica ----------------
    static void DipingiBocconcino(K& c, int vista, int aperta, const std::string& corpo, const std::string& cap, const std::string& scarpe) {
        // coordinate del disegno 600x720 approvato, portate in 256x256
        c.save(); c.scale(0.42f, 0.42f); c.translate(15, -60);
        // scarpe
        Arto(c, 235, 540, 222, 600, 22, sh(corpo, -0.25f)); Arto(c, 345, 540, 362, 600, 22, sh(corpo, -0.25f));
        Ovale(c, 215, 606, 48, 26, scarpe); Ovale(c, 368, 606, 48, 26, scarpe);
        Linea(c, 178, 616, 254, 616, 6, "#ffffff"); Linea(c, 332, 616, 408, 616, 6, "#ffffff");
        // corpo
        Tondo(c, 290, 400, 170, corpo);
        Lucido(c, 200, 330, 40, 18, -0.7f, 0.35f);
        // riccio (cappello)
        c.beginPath(); c.moveTo(122, 372); c.bezierCurveTo(128, 250, 215, 196, 290, 188); c.bezierCurveTo(365, 196, 452, 250, 458, 372);
        c.bezierCurveTo(430, 345, 405, 385, 372, 352); c.bezierCurveTo(340, 386, 300, 360, 290, 350); c.bezierCurveTo(280, 360, 240, 386, 208, 352);
        c.bezierCurveTo(175, 385, 150, 345, 122, 372); c.closePath();
        c.fillStyle(lg(0, 190, 0, 380, { sh(cap, 0.2f), cap, sh(cap, -0.35f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW * 1.2f); c.stroke();
        Curva(c, 190, 280, 215, 238, 288, 218, 12, "rgba(255,255,255,0.4)");
        Curva(c, 290, 190, 288, 160, 322, 132, 14, OL); Curva(c, 290, 190, 288, 160, 322, 132, 7, sh(cap, 0.1f));
        c.beginPath(); c.moveTo(318, 134); c.bezierCurveTo(340, 108, 380, 112, 392, 130); c.bezierCurveTo(370, 150, 340, 150, 318, 134); c.closePath();
        c.fillStyle(V("#5ed04a")); c.fill(); c.strokeStyle(V("#1e6a18")); c.lineWidth(5); c.stroke();
        // occhi e sopracciglia
        float ly = vista == 1 ? 0.8f : vista == 2 ? -0.9f : 0, lx = vista == 0 ? 0.7f : 0;
        Sopracciglia(c, 290, 348, 116, 62, 0.3f, OL);
        Occhi(c, 290, 405, 116, 46, lx, ly);
        Guance(c, 290, 468, 220, 22);
        // bocca
        if (aperta == 0) { Curva(c, 220, 478, 290, 520, 360, 478, LW * 1.4f, OL); }
        else {
            float h = aperta == 1 ? 50 : 112;
            c.beginPath(); c.moveTo(200, 462); c.quadraticCurveTo(290, 482, 390, 458); c.quadraticCurveTo(388, 462 + h, 296, 470 + h); c.quadraticCurveTo(206, 464 + h, 200, 462);
            c.closePath(); c.fillStyle(V("#5a0a1a")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
            c.save(); c.clip();
            c.fillStyle(V("#ffffff")); c.beginPath(); c.moveTo(214, 468); c.quadraticCurveTo(290, 484, 376, 465); c.lineTo(372, 486); c.quadraticCurveTo(292, 500, 216, 488); c.closePath(); c.fill();
            c.beginPath(); c.ellipse(296, 470 + h, 70, 30, 0, 0, TAU); c.fillStyle(V("#ff6b7a")); c.fill();
            c.restore();
        }
        c.restore();
    }
    static void DipingiSpirito(K& c, const std::string& col, int fot, bool paura, bool bianco) {
        c.save(); c.translate(128, 128);
        std::string cc = paura ? (bianco ? "#f4f8ff" : "#3a5ad8") : col;
        Alone(c, 0, 0, 120, paura ? "#6aa0ff" : col, 0.35f);
        float o = fot ? 8 : -8;
        // corpo a goccia con la coda a ricciolo
        c.beginPath(); c.moveTo(-70, 10); c.bezierCurveTo(-72, -80, 72, -86, 72, 0); c.bezierCurveTo(74, 40, 50, 60, 70 + o, 92);
        c.bezierCurveTo(30, 96 + o, 10, 70, 0, 60); c.bezierCurveTo(-20, 80, -50, 86, -64 - o, 70); c.bezierCurveTo(-50, 56, -70, 40, -70, 10); c.closePath();
        c.fillStyle(rg(-25, -35, 4, 120, { sh(cc, 0.55f), cc, sh(cc, -0.4f) })); c.fill(); c.strokeStyle(V(sh(cc, -0.65f))); c.lineWidth(7); c.stroke();
        Curva(c, -40, -40, -10, -62, 24, -56, 8, "rgba(255,255,255,0.45)");
        // riccioli di vento
        Curva(c, 80, -30, 110, -40, 118, -10, 6, rgba("#ffffff", 0.6f));
        Curva(c, 82, 0, 112, -4, 120, 24, 5, rgba("#ffffff", 0.45f));
        if (paura) {
            std::string f = bianco ? "#d8304a" : "#ffffff";
            Tondo(c, -24, -12, 9, f, false); Tondo(c, 24, -12, 9, f, false);
            c.beginPath(); c.moveTo(-40, 30); for (int k = 0; k <= 8; k++) c.lineTo(-40 + k * 10, 30 + ((k % 2) ? -8 : 8));
            c.strokeStyle(V(f)); c.lineWidth(5); c.stroke();
        } else {
            Occhi(c, 0, -10, 52, 24, 0.5f, 0.2f, "#1a3aa0");
            Sopracciglia(c, 0, -40, 52, 30, -0.5f, sh(cc, -0.7f));
            Bocca(c, 0, 26, 28, 2);
        }
        c.restore();
    }
    static void DipingiOcchi(K& c, int dir) {
        c.save(); c.translate(128, 128);
        float lx = dir == 0 ? 1 : dir == 2 ? -1 : 0, ly = dir == 1 ? 1 : dir == 3 ? -1 : 0;
        Occhi(c, 0, 0, 60, 30, lx, ly, "#1a3aa0");
        c.restore();
    }
    static void DipingiFrutto(K& c, int k) {
        c.save(); c.translate(128, 140);
        switch (k) {
        case 0:   // ciliegie
            Curva(c, -30, -10, -10, -80, 20, -90, 7, "#3a7a2a"); Curva(c, 34, 0, 30, -60, 20, -90, 7, "#3a7a2a");
            Ovale(c, 10, -92, 26, 12, "#5ed04a", -0.4f);
            Tondo(c, -34, 10, 36, "#e02a3a"); Tondo(c, 36, 20, 36, "#d01a2a"); Lucido(c, -46, -4, 10, 6); Lucido(c, 24, 6, 10, 6); break;
        case 1:   // fragola
            c.beginPath(); c.moveTo(-60, -40); c.bezierCurveTo(-70, 30, -10, 80, 0, 86); c.bezierCurveTo(10, 80, 70, 30, 60, -40); c.bezierCurveTo(30, -60, -30, -60, -60, -40); c.closePath();
            c.fillStyle(rg(-20, -20, 4, 100, { "#ff8a8a", "#e8243a", "#8a0a1a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
            for (int i = 0; i < 12; i++) Ovale(c, -36 + (i % 4) * 24 + (i / 4 % 2) * 10, -20 + (i / 4) * 30, 4, 6, "#ffe07a", 0, false);
            Poli(c, { -50, -48, -20, -70, 0, -52, 20, -70, 50, -48, 0, -36 }, "#3ab04a"); break;
        case 2:   // pera
            c.beginPath(); c.moveTo(0, -80); c.bezierCurveTo(30, -80, 30, -30, 50, 10); c.bezierCurveTo(80, 70, 30, 90, 0, 90); c.bezierCurveTo(-30, 90, -80, 70, -50, 10); c.bezierCurveTo(-30, -30, -30, -80, 0, -80); c.closePath();
            c.fillStyle(rg(-20, 0, 4, 100, { "#f8ffa0", "#b8d83a", "#6a8a1a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
            Linea(c, 0, -80, 6, -104, 7, "#6a4a2a"); Ovale(c, 26, -96, 22, 10, "#4ac04a", -0.3f); Lucido(c, -24, 10, 12, 22, 0.2f); break;
        case 3:   // uva
            for (int i = 0; i < 10; i++) { int r = i < 4 ? 0 : i < 7 ? 1 : i < 9 ? 2 : 3; int n = 4 - r; int q = i - (r == 0 ? 0 : r == 1 ? 4 : r == 2 ? 7 : 9); Tondo(c, -n * 18 + 18 + q * 36, -40 + r * 32, 22, "#8a3ad0"); }
            Linea(c, 0, -62, 4, -96, 7, "#6a4a2a"); Ovale(c, -24, -84, 26, 12, "#4ac04a", 0.4f); break;
        case 4:   // melone
            Ovale(c, 0, 0, 82, 64, "#7ac04a"); for (int i = -2; i <= 2; i++) Curva(c, i * 26, -60, i * 36, 0, i * 26, 60, 5, "#3a7a1a"); Lucido(c, -30, -30, 18, 10); break;
        default:  // ananas
            for (int i = 0; i < 5; i++) Poli(c, { (float)(-30 + i * 15), -40, (float)(-40 + i * 20), -110 + (float)std::abs(i - 2) * 16, (float)(-10 + i * 15), -40 }, "#3ab04a");
            Ovale(c, 0, 20, 52, 70, "#f0b02a");
            for (int i = -3; i <= 3; i++) { Linea(c, -50, i * 20 + 20, 50, i * 20 + 50, 3, "#a06a1a"); Linea(c, 50, i * 20 + 20, -50, i * 20 + 50, 3, "#a06a1a"); }
        }
        c.restore();
    }
    virtual void DipingiEroeV(K& c, int vista, int aperta, const std::string& a, const std::string& b, const std::string& d) { PosaMezzo(c, mezzi::BOCCONCINO, a, b, d, 128, 128, 236, vista == 0 ? 28.0f : vista == 1 ? 90.0f : 270.0f, 16, 0, aperta * 0.5f); }
    virtual void DipingiNemicoV(K& c, int k, const std::string& col, int fo, bool paura, bool bianco) { (void)k; Color a = paura ? (bianco ? Hex(0xf4f8ff) : Hex(0x3a5ad8)) : HexS(col); Alone(c, 128, 128, 112, Esa(a), 0.55f); for (int q = 0; q < 2; q++) DipingiBestia(c, B_SPETTRO, a, Mescola(a, WHITE, 0.6f), paura ? 10 : 1, fo * 0.5f); }
    virtual bool DipingiSemeV(K& c) { (void)c; return false; }
    virtual bool DipingiBaccaV(K& c) { (void)c; return false; }
    virtual void SfondoV() { Color p = Mescola(ColoreDi(Liv(), "prato", Hex(0x1d3a22)), Hex(0x4a7a3a), 0.35f); Suolo(materia::PRATO, p, 0, 0, 0.9f, 9 + livello, 1); materia::Ombra({ orig.x - 6, orig.y - 6, g.L * cella + 12, g.A * cella + 12 }, 0.6f, 34); }
    virtual void SopraV() {}                 // dopo il labirinto e i personaggi (buio, luci...)
    virtual void SemeMangiatoV(int x, int y, bool bacca) { (void)x; (void)y; (void)bacca; }
    virtual bool FruttoMobile() const { return false; }
    Mobile mFrutto;
    void PreparaGrafica() override {
        std::string corpo = Esa(ColoreDi(Gen(), "colore", Hex(0xffc928))), cap = Esa(ColoreDi(Gen(), "coloreCappello", Hex(0x8a4a1f))), sc = Esa(ColoreDi(Gen(), "coloreScarpe", Hex(0xe2402b)));
        std::string f = corpo + cap + sc + (cfg.contains(Cat()) ? cfg[Cat()].dump() : "");
        if (f == firmaEroe && tSeme2.id) return;
        firmaEroe = f;
        for (int v = 0; v < 3; v++) for (int a = 0; a < 3; a++) { Libera(tEroe[v][a]); tEroe[v][a] = Dipinto(256, 256, [&](K& c) { DipingiEroeV(c, v, a, corpo, cap, sc); }); }
        for (int k = 0; k < 4; k++) {
            std::string col = Esa(ColoreDi(Elem(Cat(), k), "colore", Hex(0xff6a8a)));
            for (int fo = 0; fo < 2; fo++) { Libera(tSpirito[k][fo]); tSpirito[k][fo] = Dipinto(256, 256, [&](K& c) { DipingiNemicoV(c, k, col, fo, false, false); }); }
        }
        for (int b = 0; b < 2; b++) { Libera(tPauraS[b]); tPauraS[b] = Dipinto(256, 256, [&](K& c) { DipingiNemicoV(c, 0, "#3a5ad8", 0, true, b == 1); }); }
        for (int d = 0; d < 4; d++) { Libera(tOcchi[d]); tOcchi[d] = Dipinto(256, 256, [&](K& c) { DipingiOcchi(c, d); }); }
        Libera(tSeme2); tSeme2 = Dipinto(64, 64, [&](K& c) { if (DipingiSemeV(c)) return;  Alone(c, 32, 32, 30, "#ffe9a0", 0.45f); c.save(); c.translate(32, 32); c.rotate(0.5f); Ovale(c, 0, 0, 8, 11, "#ffcf4a", 0, false); Lucido(c, -2, -4, 3, 4, -0.6f, 0.8f); c.restore(); });
        Libera(tBacca); tBacca = Dipinto(128, 128, [&](K& c) { if (DipingiBaccaV(c)) return;  Alone(c, 64, 64, 62, "#ffd23a", 0.7f); Tondo(c, 64, 70, 30, "#ffb81a"); Lucido(c, 54, 58, 10, 7); Ovale(c, 76, 34, 14, 7, "#5ed04a", -0.5f); });
        const int FR[6] = { cose::CILIEGIE, cose::FRAGOLA, cose::PERA, cose::UVA, cose::ANGURIA, cose::BANANA };
        for (int k = 0; k < 6; k++) { Libera(tFrutti[k]); Image im = LoadImageFromTexture(cose::Figura(FR[k])); tFrutti[k] = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&tFrutti[k]); SetTextureFilter(tFrutti[k], TEXTURE_FILTER_TRILINEAR); }
    }
    void PreparaMuri() {
        std::string f = Liv().dump() + std::to_string(g.L) + std::to_string(semiTotali) + std::to_string(seme);
        if (f == firmaMuri && tMuri.id) return;
        firmaMuri = f;
        Libera(tMuri);
        tMuri = DipingiMuri(g, (int)cella, IntDi(Liv(), "stile", 0), Esa(ColoreDi(Liv(), "siepe", Hex(0x3fae4a))), Esa(ColoreDi(Liv(), "prato", Hex(0x1d3a22))), (unsigned)(livello * 31 + 7));
    }

    // ---------------- livello ----------------
    bool LiberoEroe(int x, int y) const { unsigned char v = g.Get(x, y); return v == 0 || v == 2; }
    bool LiberoSpirito(int x, int y, const Spirito& s) const {
        unsigned char v = g.Get(x, y);
        if (v == 1) return false;
        if (v == 3 || v == 4) return s.stato == 1 || s.stato == 3 || s.stato == 0;
        return true;
    }
    void IniziaLivello() override {
        OpzioniLabirinto o;
        o.L = std::max(19, std::min(35, IntDi(Liv(), "larghezza", 31)));
        if (o.L % 4 != 3) o.L = (o.L / 4) * 4 + 3;
        o.A = 23; o.anelli = NumDi(Liv(), "anelli", 0.12f);
        int pianta = IntDi(Liv(), "pianta", 0);
        Caso r;
        if (pianta > 0) r.Semina((uint64_t)pianta * 7919 + 13); else r.Semina(seme * 7919 + (uint64_t)livello * 131 + 5);
        GeneraLabirinto(g, r, o);
        cella = std::min(966.0f / g.A, 1800.0f / g.L);
        orig = { (1920 - g.L * cella) / 2, HUD + (1080 - HUD - g.A * cella) / 2 };
        int mid = g.L / 2; if (mid % 2 == 0) mid--;
        int cy = (g.A / 2) | 1;
        casaX = mid; casaY = cy; portaX = mid; portaY = cy - 1;
        startX = mid; startY = cy + 2 + 4; if (startY >= g.A - 1 || g.Muro(startX, startY)) startY = cy + 2;
        // semi su tutti i corridoi (non nella casetta, non nel tunnel dritto vicino ai bordi)
        semi.assign(g.c.size(), 0); semiTotali = 0;
        for (int y = 1; y < g.A - 1; y++)
            for (int x = 1; x < g.L - 1; x++) {
                if (g.Get(x, y) != 0) continue;
                if (std::abs(x - mid) <= 4 && std::abs(y - cy) <= 2) continue;
                if (x == startX && y == startY) continue;
                semi[(size_t)y * g.L + x] = 1; semiTotali++;
            }
        // bacche d'oro vicino agli angoli
        int ang[4][2] = { { 1, 3 }, { g.L - 2, 3 }, { 1, g.A - 4 }, { g.L - 2, g.A - 4 } };
        for (auto& a : ang) {
            int bx = a[0], by = a[1];
            for (int rr = 0; rr < 4 && g.Get(bx, by) != 0; rr++) by += a[1] < g.A / 2 ? 1 : -1;
            if (g.Get(bx, by) == 0) { if (semi[(size_t)by * g.L + bx] == 0) semiTotali++; semi[(size_t)by * g.L + bx] = 2; }
        }
        semiRimasti = semiTotali; mangiati = 0;
        fruttiUsciti = 0; frutto = -1;
        Rinasci();
        PreparaMuri();
    }
    void Rinasci() override {
        eroe = Mobile{}; eroe.x = startX; eroe.y = startY; eroe.d = -1; eroe.voluta = 2;
        dirVista = 2; bocca = 0;
        spiriti.clear();
        int n = std::max(0, std::min(4, IntDi(Liv(), "spiriti", 4)));
        for (int k = 0; k < n; k++) {
            Spirito s; s.tipo = std::max(0, std::min(4, IntDi(Elem(Cat(), k), "comportamento", k)));
            s.m.x = k == 0 ? portaX : casaX - 2 + (k - 1) * 2; s.m.y = k == 0 ? portaY - 1 : casaY;
            s.m.d = k == 0 ? 2 : 3;
            s.stato = k == 0 ? 2 : 0;
            s.attesa = NumDi(Elem(Cat(), k), "uscita", k * 3.5f) / std::max(0.5f, regista.sfida);
            spiriti.push_back(s);
        }
        tPaura = 0; tCaccia = 0; faseCaccia = 0; catena = 0; frutto = -1;
    }

    // ---------------- movimento ----------------
    // avanza; alla casella decide con 'scegli' (che riceve la casella e la direzione attuale)
    template <class Libero, class Scegli>
    void Avanza(Mobile& m, float dt, Libero lib, Scegli scegli) {
        if (m.d < 0) { int d = scegli(m); if (d < 0 || !lib(m.x + DX[d], m.y + DY[d])) return; m.d = d; m.t = 0; }
        m.t += m.vel * dt;
        int guard = 0;
        while (m.t >= 1 && guard++ < 4) {
            m.x += DX[m.d]; m.y += DY[m.d]; m.t -= 1;
            if (g.avvolgi) m.x = ((m.x % g.L) + g.L) % g.L;
            int d = scegli(m);
            if (d >= 0 && lib(m.x + DX[d], m.y + DY[d])) m.d = d;
            else if (!lib(m.x + DX[m.d], m.y + DY[m.d])) { m.t = 0; m.d = -1; return; }
        }
    }
    Vector2 PosDi(const Mobile& m) const {
        Vector2 p = m.Pos(cella, orig);
        // tunnel: passando dal bordo si riappare dall'altra parte
        if (p.x < orig.x - cella * 0.5f) p.x += g.L * cella;
        if (p.x > orig.x + g.L * cella - cella * 0.5f) p.x -= g.L * cella;
        return p;
    }
    // il bersaglio di ogni spiritello
    void Bersaglio(const Spirito& s, int& tx, int& ty) {
        int ex = eroe.Cx(), ey = eroe.Cy(), ed = eroe.d < 0 ? dirVista : eroe.d;
        bool disperdi = faseCaccia % 2 == 0 && tCaccia < 6.0f / std::max(0.6f, regista.sfida);
        int ang[4][2] = { { g.L - 2, 0 }, { 1, 0 }, { g.L - 2, g.A - 1 }, { 1, g.A - 1 } };
        int k = (int)(&s - &spiriti[0]) % 4;
        if (disperdi && s.tipo != 4) { tx = ang[k][0]; ty = ang[k][1]; return; }
        switch (s.tipo) {
        case 0: tx = ex; ty = ey; break;
        case 1: tx = ex + DX[ed] * 4; ty = ey + DY[ed] * 4; break;
        case 2: {
            int ax = ex + DX[ed] * 2, ay = ey + DY[ed] * 2;
            int rx = spiriti.empty() ? ax : spiriti[0].m.Cx(), ry = spiriti.empty() ? ay : spiriti[0].m.Cy();
            tx = ax * 2 - rx; ty = ay * 2 - ry; break;
        }
        case 3: {
            float d = std::hypot((float)(s.m.Cx() - ex), (float)(s.m.Cy() - ey));
            if (d > 8) { tx = ex; ty = ey; } else { tx = ang[3][0]; ty = ang[3][1]; }
            break;
        }
        default: tx = caso.I(0, g.L - 1); ty = caso.I(0, g.A - 1);
        }
    }
    int SceltaSpirito(Spirito& s) {
        const Mobile& m = s.m;
        int tx = 0, ty = 0;
        if (s.stato == 3) { tx = casaX; ty = casaY; }
        else if (s.stato == 1) { tx = portaX; ty = portaY - 1; }
        else if (s.paura) {
            // a caso (ma non torna indietro)
            int ord[4] = { 0, 1, 2, 3 };
            for (int i = 3; i > 0; i--) std::swap(ord[i], ord[caso.I(0, i)]);
            for (int d : ord) if (d != Opposta(m.d) && LiberoSpirito(m.x + DX[d], m.y + DY[d], s)) return d;
            return Opposta(m.d);
        } else Bersaglio(s, tx, ty);
        int best = -1; float bd = 1e9f;
        for (int d = 0; d < 4; d++) {
            if (m.d >= 0 && d == Opposta(m.d)) continue;
            int nx = m.x + DX[d], ny = m.y + DY[d];
            if (!LiberoSpirito(nx, ny, s)) continue;
            if (s.stato == 2 && (g.Get(nx, ny) == 4)) continue;   // libero: non rientra in casa
            float dd = (float)((nx - tx) * (nx - tx) + (ny - ty) * (ny - ty));
            if (dd < bd) { bd = dd; best = d; }
        }
        if (best < 0) best = Opposta(m.d);
        return best;
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        // eroe
        int chiesta = DirDaPad(p, eroe.d);
        if (p.clic || p.mouseMosso) {
            Vector2 e = PosDi(eroe);
            Vector2 dv = { p.mouse.x - e.x, p.mouse.y - e.y };
            if (p.clic && std::hypot(dv.x, dv.y) > cella * 0.6f) chiesta = std::fabs(dv.x) > std::fabs(dv.y) ? (dv.x > 0 ? 0 : 2) : (dv.y > 0 ? 1 : 3);
        }
        if (chiesta >= 0) eroe.voluta = chiesta;
        // inversione immediata
        if (eroe.d >= 0 && eroe.voluta == Opposta(eroe.d)) { eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; if (g.avvolgi) eroe.x = (eroe.x + g.L) % g.L; eroe.d = eroe.voluta; eroe.t = 1 - eroe.t; }
        eroe.vel = NumDi(Gen(), "velocitaEroe", 7.2f) * vel * (tPaura > 0 ? 1.1f : 1.0f);
        if (eroe.x <= 1 || eroe.x >= g.L - 2) eroe.vel *= 0.85f;
        Avanza(eroe, dt, [&](int x, int y) { return LiberoEroe(x, y); }, [&](Mobile& m) { return m.voluta; });
        if (eroe.d >= 0) { dirVista = eroe.d; bocca += dt * 14; }
        // mangia
        int ex = eroe.Cx(), ey = eroe.Cy();
        if (g.Dentro(ex, ey)) {
            unsigned char& s = semi[(size_t)ey * g.L + ex];
            if (s == 1) { s = 0; SemeMangiatoV(ex, ey, false); semiRimasti--; mangiati++; punteggio += IntDi(Gen(), "puntiSeme", 10); tSeme += 1; Suona("bo_seme", 0.6f, (mangiati % 2) ? 1.0f : 1.12f); }
            else if (s == 2) {
                s = 0; SemeMangiatoV(ex, ey, true); semiRimasti--; mangiati++; Punti(IntDi(Gen(), "puntiBacca", 50), PosDi(eroe), Hex(0xffd23a), 30);
                tPaura = NumDi(Liv(), "paura", 6) * (1.3f - 0.3f * regista.sfida);
                catena = 0;
                for (auto& sp : spiriti) if (sp.stato == 2) { sp.paura = true; if (sp.m.d >= 0) { sp.m.x += DX[sp.m.d]; sp.m.y += DY[sp.m.d]; if (g.avvolgi) sp.m.x = (sp.m.x + g.L) % g.L; sp.m.d = Opposta(sp.m.d); sp.m.t = 1 - sp.m.t; } }
                Suona("bo_bacca");
                Vector2 q = PosDi(eroe);
                part.Esplosione(q, Hex(0xffd23a), 24, 260, 6, 0.6f);
            }
        }
        // frutto
        if (frutto < 0 && ((fruttiUsciti == 0 && mangiati >= semiTotali * 0.3f) || (fruttiUsciti == 1 && mangiati >= semiTotali * 0.7f))) {
            frutto = std::max(0, std::min(5, IntDi(Liv(), "frutto", 0))); tFrutto = FruttoMobile() ? 16.0f : 9.5f; fruttiUsciti++;
            if (FruttoMobile()) { mFrutto = Mobile{}; mFrutto.x = caso.P(0.5f) ? 0 : g.L - 1; mFrutto.y = casaY; mFrutto.d = mFrutto.x == 0 ? 0 : 2; mFrutto.vel = 3.2f; }
        }
        if (frutto >= 0 && FruttoMobile()) {
            Avanza(mFrutto, dt, [&](int x, int y) { unsigned char v = g.Get(x, y); return v == 0; }, [&](Mobile& m) {
                int ord[4] = { 0, 1, 2, 3 };
                for (int i = 3; i > 0; i--) std::swap(ord[i], ord[caso.I(0, i)]);
                for (int d : ord) if (d != Opposta(m.d) && g.Get(m.x + DX[d], m.y + DY[d]) == 0) return d;
                return Opposta(m.d); });
            if (Vector2Distance(PosDi(mFrutto), PosDi(eroe)) < cella * 0.7f) { Punti(PUNTI_FRUTTI[frutto], PosDi(eroe), Hex(0xff9ad0), 44); Suona("bo_frutto"); frutto = -1; }
        }
        if (frutto >= 0) {
            tFrutto -= dt;
            if (tFrutto <= 0) frutto = -1;
            else if (!FruttoMobile() && ex == casaX && ey == casaY + 2) { Punti(PUNTI_FRUTTI[frutto], PosDi(eroe), Hex(0xff9ad0), 44); Suona("bo_frutto"); frutto = -1; }
        }
        // fasi di dispersione / caccia
        if (tPaura <= 0) { tCaccia += dt; float lim = faseCaccia % 2 == 0 ? 6.0f : 20.0f; if (tCaccia > lim) { tCaccia = 0; faseCaccia++; } }
        if (tPaura > 0) { tPaura -= dt; if (tPaura <= 0) for (auto& s : spiriti) s.paura = false; }
        // spiritelli
        for (size_t i = 0; i < spiriti.size(); i++) {
            Spirito& s = spiriti[i];
            float pv = NumDi(Elem(Cat(), (int)i), "velocita", 95) / 100.0f;
            if (s.stato == 0) {
                s.attesa -= dt;
                s.m.vel = 2.5f; s.m.t += dt * 2; if (s.m.t > 1) s.m.t = 0;   // dondola in casa
                if (s.attesa <= 0) { s.stato = 1; s.m.x = portaX; s.m.y = casaY; s.m.d = -1; s.m.t = 0; }
                continue;
            }
            if (s.stato == 1) { s.m.vel = 4; s.m.x = portaX; float yy = casaY - (s.m.t += dt * 3); if (yy <= portaY - 1) { s.m.y = portaY - 1; s.m.t = 0; s.m.d = 2; s.stato = 2; s.paura = false; } else s.m.y = casaY; continue; }
            s.m.vel = s.stato == 3 ? 15.0f : s.paura ? 4.2f * vel : 6.9f * vel * pv * (0.85f + 0.15f * regista.sfida);
            if (s.stato == 2 && (s.m.x <= 1 || s.m.x >= g.L - 2)) s.m.vel *= 0.6f;
            Avanza(s.m, dt, [&](int x, int y) { return LiberoSpirito(x, y, s); }, [&](Mobile&) { return SceltaSpirito(s); });
            if (s.stato == 3 && s.m.Cx() == casaX && s.m.Cy() == casaY) { s.stato = 1; s.paura = false; s.m.t = 0; }
            if (s.stato == 2) {
                Vector2 a = PosDi(s.m), b = PosDi(eroe);
                if (Vector2Distance(a, b) < cella * 0.62f) {
                    if (s.paura) {
                        s.paura = false; s.stato = 3; catena++;
                        int pt = IntDi(Gen(), "puntiSpirito", 200) << std::min(catena - 1, 3);
                        Punti(pt, a, Hex(0x9ad8ff), 42);
                        Suona("bo_spirito"); Suona("bo_occhi", 0.5f);
                        part.Esplosione(a, Hex(0x9ad8ff), 30, 300, 7, 0.7f);
                        regista.Bersaglio();
                    } else { Perdi(); return; }
                }
            }
        }
        Vector2 e = PosDi(eroe);
        regista.Osserva(dt, e.x / 1920, e.y / 1080, false);
        if (semiRimasti <= 0) { Completa(); for (auto& s : spiriti) s.stato = std::min(s.stato, 2); }
    }
    void Anima(float dt) override {
        if (InMorte()) bocca += dt * 10;
        if (InFesta()) bocca += dt * 6;
    }

    // ---------------- pilota automatico ----------------
    Pad Pilota() override {
        Pad p;
        if (eroe.t > 0.15f && eroe.t < 0.85f && eroe.d >= 0) { p.x = (float)DX[eroe.d]; p.y = (float)DY[eroe.d]; return p; }
        int ex = eroe.d >= 0 && eroe.t >= 0.5f ? eroe.x + DX[eroe.d] : eroe.x, ey = eroe.d >= 0 && eroe.t >= 0.5f ? eroe.y + DY[eroe.d] : eroe.y;
        ex = (ex + g.L) % g.L;
        // pericolo: distanza dagli spiritelli cattivi
        std::vector<int> peri(g.c.size(), 99);
        for (auto& s : spiriti) {
            if (s.stato != 2 || s.paura) continue;
            auto d = g.Distanze(s.m.Cx(), s.m.Cy(), [&](int x, int y) { return g.Get(x, y) != 1; });
            for (size_t i = 0; i < d.size(); i++) if (d[i] >= 0) peri[i] = std::min(peri[i], d[i]);
        }
        auto Passa = [&](int x, int y) { return LiberoEroe(x, y) && peri[(size_t)y * g.L + x] > 2; };
        // obiettivo: spiritello impaurito vicino, altrimenti seme piu' vicino
        int best = -1, bv = 1 << 30;
        auto dist = g.Distanze(ex, ey, Passa);
        for (size_t i = 0; i < semi.size(); i++) {
            if (dist[i] < 0) continue;
            int v = dist[i] * 10;
            if (semi[i] == 0) continue;
            if (semi[i] == 2) v -= 30;
            if (v < bv) { bv = v; best = (int)i; }
        }
        for (auto& s : spiriti) if (s.stato == 2 && s.paura && tPaura > 1.5f) {
            int i = s.m.Cy() * g.L + s.m.Cx();
            if (i >= 0 && i < (int)dist.size() && dist[i] >= 0 && dist[i] * 10 - 60 < bv) { bv = dist[i] * 10 - 60; best = i; }
        }
        int dir = -1;
        if (best >= 0) {
            auto dd = g.Distanze(best % g.L, best / g.L, Passa);
            int m = 1 << 30;
            for (int d = 0; d < 4; d++) {
                int nx = (ex + DX[d] + g.L) % g.L, ny = ey + DY[d];
                if (!g.Dentro(nx, ny) || !LiberoEroe(nx, ny)) continue;
                int v = dd[(size_t)ny * g.L + nx];
                if (v >= 0 && v < m) { m = v; dir = d; }
            }
        }
        if (dir < 0) {   // scappa: la casella vicina piu' lontana dal pericolo
            int m = -1;
            for (int d = 0; d < 4; d++) {
                int nx = (ex + DX[d] + g.L) % g.L, ny = ey + DY[d];
                if (!g.Dentro(nx, ny) || !LiberoEroe(nx, ny)) continue;
                int v = peri[(size_t)ny * g.L + nx];
                if (v > m) { m = v; dir = d; }
            }
        }
        if (dir >= 0) { p.x = (float)DX[dir]; p.y = (float)DY[dir]; }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        PreparaMuri();
        if (!SfondoProprio()) SfondoV();
        Color tinta = WHITE;
        if (InFesta()) tinta = ((int)(FaseT() * 6)) % 2 ? WHITE : Hex(0xffffff, 140);
        DrawTexturePro(tMuri, { 0, 0, (float)tMuri.width, (float)tMuri.height }, { orig.x, orig.y, g.L * cella, g.A * cella }, { 0, 0 }, 0, tinta);
        // semi e bacche
        float s1 = cella / 64.0f * 0.9f;
        for (int y = 0; y < g.A; y++)
            for (int x = 0; x < g.L; x++) {
                unsigned char v = semi[(size_t)y * g.L + x];
                if (!v) continue;
                Vector2 c = { orig.x + (x + 0.5f) * cella, orig.y + (y + 0.5f) * cella };
                if (v == 1) arcade::Sprite(tSeme2, c.x, c.y, s1);
                else { float pul = 1 + 0.15f * std::sin(tempo * 6); if (((int)(tempo * 3)) % 2 == 0 || !InGioco()) arcade::Sprite(tBacca, c.x, c.y, cella / 128.0f * 1.25f * pul); }
            }
        if (frutto >= 0) {
            Vector2 c = FruttoMobile() ? PosDi(mFrutto) : Vector2{ orig.x + (casaX + 0.5f) * cella, orig.y + (casaY + 2.5f) * cella };
            if (FruttoMobile()) c.y -= std::fabs(std::sin(tempo * 7)) * cella * 0.3f;
            arcade::Sprite(tFrutti[frutto], c.x, c.y + std::sin(tempo * 4) * 4, cella / 256.0f * 1.6f);
        }
        // spiritelli
        for (size_t i = 0; i < spiriti.size(); i++) {
            const Spirito& s = spiriti[i];
            if (InMorte() && FaseT() < DurataMorte() - 0.6f) continue;
            Vector2 c = PosDi(s.m);
            if (s.stato == 0) c.y += std::sin(tempo * 5 + i) * cella * 0.2f;
            if (s.stato == 1) c.y = orig.y + (casaY + 0.5f - std::min(2.0f, s.m.t)) * cella;
            float sc = cella / 256.0f * 2.5f;
            int fo = ((int)(tempo * 8) + (int)i) % 2;
            bool flip = s.m.d == 2;
            if (s.stato == 3) arcade::Sprite(tOcchi[std::max(0, s.m.d)], c.x, c.y, sc * 0.8f);
            else if (s.paura) { bool bianco = tPaura < 2 && ((int)(tempo * 6)) % 2; arcade::Sprite(tPauraS[bianco], c.x, c.y + (fo ? -2 : 2), sc); }
            else if (!DisegnaGrafica(Elem(Cat(), (int)i), c, cella * 1.5f, "corsa|fermo", tempo, flip)) arcade::Sprite(tSpirito[i % 4][fo], c.x, c.y, sc, 0, WHITE, flip);
        }
        // Bocconcino
        Vector2 e = PosDi(eroe);
        int vista = dirVista == 1 ? 1 : dirVista == 3 ? 2 : 0;
        int ap = (int)bocca % 4; ap = ap == 3 ? 1 : ap;
        if (eroe.d < 0 && !InMorte()) ap = 0;
        float sc = cella / 256.0f * 2.45f, rot = 0;
        if (InMorte()) { float k = 1 - FaseT() / DurataMorte(); rot = k * 720; sc *= std::max(0.05f, 1 - k * k); ap = 2; }
        if (!EroeProprio({ e.x, e.y - cella * 0.1f }, cella * 1.6f, InMorte() ? "colpito" : eroe.d >= 0 ? "corsa" : "fermo", dirVista == 2))
            arcade::Sprite(tEroe[vista][ap], e.x, e.y - cella * 0.15f, sc, rot, WHITE, dirVista == 2);
        SopraV();
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tEroe[0][0], x, y, 0.2f * s); }
    void HudExtra() override {
        Scritta("SEMI " + std::to_string(semiRimasti), 560, 46, 26, Hex(0xffe9a0), 0);
        if (tPaura > 0) Scritta("SPIRITELLI IN FUGA " + std::to_string((int)std::ceil(tPaura)), 1380, 46, 26, Hex(0x9ad8ff), 0);
    }
};


}  // namespace sala
}  // namespace arcade
