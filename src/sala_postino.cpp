// POSTINO IN BICICLETTA - consegna la posta lungo una via vista di sbieco (genere del ragazzo dei giornali, 1985).
// Gioco originale di Mario Petramale - Elvantis.
//
// Pietro il postino pedala lungo la via: le case con la bandierina azzurra sulla cassetta sono abbonate e
// aspettano la posta. Pietro lancia le lettere verso le case: nella cassetta valgono di piu', davanti alla porta
// un po' meno. Chi resta senza posta disdice l'abbonamento; una settimana perfetta ne porta uno nuovo.
// Sul marciapiede e sulla strada ci sono cani, ragazzi sullo skate, tosaerba scappati, bidoni, tombini aperti
// e automobili. Le lettere finiscono: i pacchi di posta sul marciapiede le ricaricano.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { CANE, SKATER, TOSAERBA, AUTO, BIDONE, TOMBINO, NTIPI };
const char* NOMI_N[NTIPI] = { "Cane del vicino", "Ragazzo sullo skate", "Tosaerba scappato", "Automobile", "Bidone", "Tombino aperto" };
const char* COL_N[NTIPI] = { "#c88a4a", "#e83a5a", "#3ab84a", "#3a7ae8", "#5a8a5a", "#3a3a40" };
const int PUNTI_N[NTIPI] = { 150, 200, 150, 0, 50, 0 };
const float RAGGIO_N[NTIPI] = { 26, 26, 30, 70, 24, 30 };

// la via: s = lungo la strada, u = di traverso (negativo = verso le case), h = altezza
constexpr float U_CASA = -520, U_CASA2 = -780, U_CASSETTA = -462, U_MARC = -380, U_CORDOLO = -270, U_STRADA = 270, U_OLTRE = 360;
constexpr float PASSO_CASA = 380, LARGO_CASA = 290, INIZIO = 700;
constexpr float UMIN = -372, UMAX = 250;
constexpr float AX = 0.94f, AY = -0.34f, BX = 0.25f, BY = 0.6f;   // direzioni sullo schermo di s e di u
constexpr float X0 = 420, Y0 = 760, UP = -300;                    // Pietro (s = cam, u = UP) sta qui

struct Casa { float s0; bool abbonata, servita; int colore, tetto; };
struct Ostacolo { int tipo; float s, u, vs, vu, t; bool vivo, scappa; float u0; };
struct Lettera { float s, u, h, vs, vu, vh; bool viva; };
struct Pacco { float s, u; bool vivo; };
struct Pozza { float s, u, r; };

class Postino : public Sala {
public:
    const char* Nome() const override { return "postino"; }
    std::string Titolo() const override { return "Postino in Bicicletta"; }
    std::string NomeEroe() const override { return "Pietro"; }
    const char* Missione() const override { return "Porta la posta a tutte le case con la bandierina azzurra!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Su e giu': verso le case o verso la strada  -  Destra: pedala piu' forte  -  Sinistra: frena",
                 "Spazio / pulsante: lancia una lettera verso le case  -  Mouse: Pietro va dove punti, clic per lanciare",
                 "Nella cassetta 250 punti, davanti alla porta 100. Chi resta senza posta disdice!",
                 "Prendi i pacchi di posta per avere altre lettere. Una settimana perfetta porta un nuovo abbonato" };
    }
    json GeneralePredefinito() const override {
        return { { "divisa", "#3a6ab8" }, { "berretto", "#2a4a8a" }, { "bicicletta", "#e83a2a" }, { "lettere", 10 }, { "letterePacco", 8 },
                 { "puntiCassetta", 250 }, { "puntiPorta", 100 }, { "puntiPerfetta", 2500 }, { "pedalata", 280 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("divisa", "Divisa di Pietro"), Cn("berretto", "Berretto"), Cn("bicicletta", "Bicicletta"),
                             N("lettere", "Lettere alla partenza", 1, 40, 1), N("letterePacco", "Lettere in un pacco", 1, 40, 1),
                             N("puntiCassetta", "Punti nella cassetta", 0, 5000, 10), N("puntiPorta", "Punti davanti alla porta", 0, 5000, 10),
                             N("puntiPerfetta", "Punti per una consegna perfetta", 0, 20000, 50), N("pedalata", "Velocita' di Pietro", 120, 600, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Via dei Tigli: lunedi'", "Via dei Tigli: martedi'", "Via dei Tigli: mercoledi'", "Via dei Tigli: giovedi'", "Via dei Tigli: venerdi'",
                                 "Viale delle Querce: lunedi'", "Viale delle Querce: martedi'", "Viale delle Querce: mercoledi'", "Viale delle Querce: giovedi'", "Viale delle Querce: venerdi'" };
        const char* prati[10] = { "#6ac84a", "#6ac84a", "#62c048", "#62c048", "#5ab844", "#7ab850", "#72b04a", "#6aa846", "#c8a04a", "#5a9a44" };
        const char* cieli[10] = { "#8ad0f8", "#9ad8f8", "#7ac8f0", "#f8c88a", "#6a8ad8", "#8ad0f8", "#b8d8e8", "#9ab8d8", "#f8a86a", "#5a6aa8" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "case", 10 + (k % 5) * 2 + (k / 5) * 2 }, { "via", k / 5 }, { "velocita", 1.0 + 0.06 * k }, { "cani", 0.2 + 0.05 * k },
                          { "skater", 0.15 + 0.05 * k }, { "tosaerba", k < 2 ? 0.0 : 0.1 + 0.03 * k }, { "auto", 0.5 + 0.1 * k }, { "bidoni", 0.35 + 0.03 * k },
                          { "tombini", k < 1 ? 0.0 : 0.1 + 0.03 * k }, { "pozze", 0.2 }, { "pacchi", 0.35 }, { "prato", prati[k] }, { "cielo", cieli[k] }, { "bonus", 1000 + 400 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("case", "Case lungo la via", 4, 40, 1), N("via", "Via (stessa via = stesse case e stessi abbonati)", 0, 20, 1),
                             N("velocita", "Velocita' degli ostacoli (x)", 0.3, 4, 0.05, "%.2f"), N("cani", "Cani (per casa, 0..1)", 0, 1, 0.05, "%.2f"),
                             N("skater", "Ragazzi sullo skate (per casa)", 0, 1, 0.05, "%.2f"), N("tosaerba", "Tosaerba scappati (per casa)", 0, 1, 0.05, "%.2f"),
                             N("auto", "Automobili (per casa)", 0, 6, 0.1, "%.1f"), N("bidoni", "Bidoni (per casa)", 0, 2, 0.05, "%.2f"),
                             N("tombini", "Tombini aperti (per casa)", 0, 1, 0.05, "%.2f"), N("pozze", "Pozzanghere (per casa)", 0, 1, 0.05, "%.2f"),
                             N("pacchi", "Pacchi di posta (per casa)", 0, 1, 0.05, "%.2f"), Cn("prato", "Colore dei prati"), Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Ostacoli", true, "Quello che Pietro trova per la via: colpirli con una lettera da' punti (le automobili no).",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 0, 300, 5), N("punti", "Punti se colpito da una lettera", 0, 5000, 5) }),
                                   NTIPI, NTIPI, "Ostacolo"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", k >= BIDONE ? 0 : 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "po_lancia", "Lettera lanciata" }, { "po_cassetta", "Lettera nella cassetta" }, { "po_porta", "Lettera alla porta" }, { "po_pacco", "Pacco di posta" },
                 { "po_campanello", "Campanello della bici" }, { "po_bau", "Cane che abbaia" }, { "po_clacson", "Clacson" }, { "po_caduta", "Caduta" }, { "po_toc", "Lettera contro il muro" } };
    }
    void CreaSuoni() override {
        CreaSuono("po_lancia", 0.18f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.18f, 1.5f) * (0.5f + 0.5f * std::sin(t * 90)); });
        CreaSuono("po_cassetta", 0.4f, [](float t) { return 0.12f * (Onda(3, 1046 * t) + (t > 0.1f ? Onda(3, 1568 * t) : 0)) * Inviluppo(t, 0, 0.4f, 1.6f); });
        CreaSuono("po_porta", 0.3f, [](float t) { return 0.14f * Onda(3, (t < 0.12f ? 784 : 659) * t) * Inviluppo(t, 0, 0.3f, 1.6f); });
        CreaSuono("po_pacco", 0.35f, [](float t) { static const float m[] = { 523, 659, 784, 1046 }; int n = std::min(3, (int)(t * 12)); return 0.11f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.35f, 1.4f); });
        CreaSuono("po_campanello", 0.5f, [](float t) { return 0.12f * (Onda(0, 2400 * t) + 0.6f * Onda(0, 3100 * t)) * Inviluppo(t, 0, 0.5f, 3) * (0.6f + 0.4f * std::sin(t * 60)); });
        CreaSuono("po_bau", 0.3f, [](float t) { float u = std::fmod(t, 0.15f); return 0.18f * Onda(1, (320 - 900 * u) * u) * Inviluppo(u, 0, 0.15f, 2) + 0.05f * Rumore() * Inviluppo(u, 0, 0.1f, 3); });
        CreaSuono("po_clacson", 0.45f, [](float t) { return 0.12f * (Onda(1, 392 * t) + Onda(1, 494 * t)) * Inviluppo(t, 0.02f, 0.45f, 1); });
        CreaSuono("po_caduta", 0.7f, [](float t) { return 0.25f * Rumore() * Inviluppo(t, 0, 0.7f, 3) + 0.1f * Onda(0, (2000 - 1500 * t) * t) * Inviluppo(t, 0, 0.3f, 2); });
        CreaSuono("po_toc", 0.12f, [](float t) { return 0.2f * Onda(0, 180 * t) * Inviluppo(t, 0, 0.12f, 3); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Pietro - Buongiorno, posta!", 138, 8, "C5:1 E5:1 G5:1 E5:1 F5:1 A5:1 G5:2 E5:1 C5:1 D5:1 E5:1 D5:2 G4:2 C5:1 E5:1 G5:1 C6:1 B5:1 G5:1 A5:1 F5:1 G5:4",
                    "C3:2 F2:2 C3:2 G2:2 C3:2 A2:2 F2:2 G2:2", "C1:1 G0:1 F0:1 C1:1 C1:1 G0:1 G0:1 D1:1", "K.hSK.hSK.hSKKSh", 3, 1),
            Componi("Pietro - Pedala pedala", 160, 8, "G5:1 G5:1 E5:1 C5:1 D5:1 E5:1 F5:1 D5:1 E5:1 E5:1 C5:1 A4:1 B4:1 C5:1 D5:2 G5:1 A5:1 G5:1 E5:1 F5:1 D5:1 B4:1 C5:4",
                    "C3:2 C3:2 G2:2 G2:2 A2:2 F2:2 G2:2 C3:2", "C1:1 C2:1 G0:1 G1:1 A0:1 F0:1 G0:1 C1:1", "KhShKhShKhShKhSS", 3, 1),
            Componi("Pietro - Il viale delle querce", 120, 8, "A4:1 C5:1 E5:1 A5:2 G5:1 E5:1 F5:2 D5:1 F5:1 E5:2 C5:2 D5:1 F5:1 A5:1 D6:2 C6:1 A5:1 B5:1 G5:1 E5:1 G#5:1 A5:4",
                    "A2:2 F2:2 D3:2 E3:2 A2:2 D3:2 G2:2 E3:2", "A0:1 E1:1 F0:1 C1:1 D1:1 A0:1 E1:1 B0:1", "K.hSK.hSKKhS.hSh"),
            Componi("Pietro - Fine giro", 104, 8, "E5:2 G5:1 E5:1 D5:2 C5:2 D5:1 E5:1 G5:1 A5:1 G5:4 A5:2 G5:1 E5:1 F5:2 D5:2 C5:1 D5:1 E5:1 D5:1 C5:4",
                    "C3:2 G2:2 F2:2 C3:2 F2:2 G2:2 F2:2 C3:2", "C1:1 G0:1 F0:1 C1:1 F0:1 G0:1 G0:1 C1:1", "K...S..hK.K.S..."),
        };
    }

    // ---------------- stato ----------------
    std::vector<Casa> case_;
    std::vector<Ostacolo> ost;
    std::vector<Lettera> lettere;
    std::vector<Pacco> pacchi;
    std::vector<Pozza> pozze;
    uint32_t abbonati = 0;          // una cifra per casa: chi aspetta la posta
    int viaCorrente = -1, nLettere = 10, perfette = 0;
    float s = 0, u = UP, v = 280, lung = 5000, tLancio = 0, tInv = 0, tPedale = 0, lancio = 0, tCampanello = 0, tFine = 0;
    bool finito = false;
    Texture2D tPietro[4]{}, tCane[2]{}, tSkater[2]{}, tTosa{}, tBidone{}, tPacco{}, tLettera{}, tAlbero{}, tCespuglio{}, tUfficio{};
    std::string firma;

    // ---------------- proiezione ----------------
    Vector2 P(float ss, float uu, float hh = 0) const { float d = ss - s, w = uu - UP; return { X0 + d * AX + w * BX, Y0 + d * AY + w * BY - hh }; }
    static void Tri(Vector2 a, Vector2 b, Vector2 c, Color col) { if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0) std::swap(b, c); DrawTriangle(a, b, c, col); }
    static void Quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) { Tri(a, b, c, col); Tri(a, c, d, col); }
    static void Bordo(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col, float w = 2) { DrawLineEx(a, b, w, col); DrawLineEx(b, c, w, col); DrawLineEx(c, d, w, col); DrawLineEx(d, a, w, col); }
    void Suolo(float s0, float s1, float u0, float u1, Color col) const { Quad(P(s0, u0), P(s1, u0), P(s1, u1), P(s0, u1), col); }
    // una scatola vista di sbieco: si vedono la faccia verso la strada (u1), quella verso chi guarda (s0) e il tetto
    void Scatola(float s0, float s1, float u0, float u1, float h0, float h1, Color col, bool bordo = true) const {
        Color lato = ColorLerp(col, BLACK, 0.28f), cima = ColorLerp(col, WHITE, 0.18f), ol = ColorLerp(col, BLACK, 0.6f);
        Quad(P(s0, u0, h0), P(s0, u1, h0), P(s0, u1, h1), P(s0, u0, h1), lato);
        Quad(P(s0, u1, h0), P(s1, u1, h0), P(s1, u1, h1), P(s0, u1, h1), col);
        Quad(P(s0, u0, h1), P(s1, u0, h1), P(s1, u1, h1), P(s0, u1, h1), cima);
        if (bordo) { Bordo(P(s0, u1, h0), P(s1, u1, h0), P(s1, u1, h1), P(s0, u1, h1), ol); Bordo(P(s0, u0, h0), P(s0, u1, h0), P(s0, u1, h1), P(s0, u0, h1), ol); Bordo(P(s0, u0, h1), P(s1, u0, h1), P(s1, u1, h1), P(s0, u1, h1), ol); }
    }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string di = Esa(ColoreDi(Gen(), "divisa", Hex(0x3a6ab8))), be = Esa(ColoreDi(Gen(), "berretto", Hex(0x2a4a8a))), bi = Esa(ColoreDi(Gen(), "bicicletta", Hex(0xe83a2a)));
        std::string f = di + be + bi;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff)));
        if (f == firma && tUfficio.id) return;
        firma = f;
        Persona pi; pi.maglia = di; pi.pantaloni = "#2a3a5a"; pi.cappello = "postino"; pi.coloreCappello = be; pi.capelli = "#6a3a1a"; pi.baffi = true; pi.scarpe = "#3a2a1a";
        for (int i = 0; i < 4; i++) {
            Libera(tPietro[i]);
            tPietro[i] = Dipinto(320, 300, [&](K& c) {
                float rr = 44, w1 = 82, w2 = 246, wy = 248;
                // ruote
                for (float wx : { w1, w2 }) {
                    c.beginPath(); c.arc(wx, wy, rr, 0, TAU); c.strokeStyle(V("#222226")); c.lineWidth(10); c.stroke();
                    c.beginPath(); c.arc(wx, wy, rr - 6, 0, TAU); c.strokeStyle(V("#9aa0aa")); c.lineWidth(2); c.stroke();
                    for (int k = 0; k < 6; k++) { float a = k * PI_F / 3 + i * 0.4f; Linea(c, wx, wy, wx + std::cos(a) * (rr - 6), wy + std::sin(a) * (rr - 6), 1.5f, "#c8ccd4"); }
                    Tondo(c, wx, wy, 6, "#5a5a60", false);
                }
                // telaio
                Linea(c, w1, wy, 150, 200, 8, bi); Linea(c, 150, 200, 182, wy, 8, bi); Linea(c, 182, wy, w1, wy, 7, bi);
                Linea(c, 150, 200, 226, 194, 8, bi); Linea(c, 226, 194, w2, wy, 8, bi); Linea(c, 182, wy, 226, 194, 7, bi);
                Linea(c, 222, 194, 230, 160, 6, "#5a5a60"); Linea(c, 216, 158, 248, 156, 7, "#2a2a30");
                Rett(c, 128, 190, 46, 12, 6, "#2a2a30");
                // borsa della posta sul portapacchi
                Rett(c, 40, 170, 70, 50, 8, "#a86a2a"); Rett(c, 40, 170, 70, 16, 6, "#8a5420", false); Tondo(c, 75, 196, 5, "#f0c040", false);
                Rett(c, 52, 158, 40, 16, 3, "#f8f8f0", false);
                // pedali
                float a = i * PI_F / 2; Linea(c, 182 + std::cos(a) * 22, wy + std::sin(a) * 22, 182 - std::cos(a) * 22, wy - std::sin(a) * 22, 6, "#3a3a40");
                c.save(); c.translate(26, -18);
                Persona q = pi;
                if (i == 3) q.oggetto = "lettera";
                DipingiPersona(c, q, i == 3 ? 6 : 7, i * 0.25f);
                c.restore();
            });
        }
        std::string cc = Esa(ColoreDi(Elem("nemici", CANE), "colore", Hex(0xc88a4a)));
        for (int i = 0; i < 2; i++) {
            Libera(tCane[i]); tCane[i] = Dipinto(200, 160, [&](K& c) {
                float g = i ? 14 : -14;
                Arto(c, 60, 100, 50 - g, 146, 13, sh(cc, -0.2f)); Arto(c, 130, 100, 140 + g, 146, 13, sh(cc, -0.2f));
                Ovale(c, 96, 96, 56, 30, cc); Ovale(c, 92, 108, 36, 14, sh(cc, 0.3f), 0, false);
                Arto(c, 70, 104, 64 + g, 148, 13, cc); Arto(c, 120, 104, 126 - g, 148, 13, cc);
                Curva(c, 42, 86, 20, 60, 14 + g, 50, 9, cc);
                Ovale(c, 152, 66, 32, 28, cc); Ovale(c, 178, 76, 18, 13, sh(cc, 0.25f)); Tondo(c, 192, 72, 7, "#2a1a1a", false);
                Ovale(c, 134, 50, 12, 24, sh(cc, -0.35f), -0.5f); Occhi(c, 162, 58, 0, 7, 0.4f, 0, "#2a1a0a");
                Bocca(c, 180, 86, 10, 1); Rett(c, 128, 84, 40, 8, 4, "#e83a3a", false);
            });
        }
        std::string sk = Esa(ColoreDi(Elem("nemici", SKATER), "colore", Hex(0xe83a5a)));
        for (int i = 0; i < 2; i++) {
            Libera(tSkater[i]); tSkater[i] = Dipinto(256, 290, [&](K& c) {
                Rett(c, 50, 252, 156, 14, 7, "#f0c040"); Tondo(c, 76, 272, 10, "#3a3a40"); Tondo(c, 180, 272, 10, "#3a3a40");
                Persona p; p.maglia = sk; p.pantaloni = "#3a5ab8"; p.cappello = "visiera"; p.coloreCappello = sk; p.scarpe = "#f8f8f8"; p.grosso = 0.9f; p.stileCapelli = 3; p.capelli = "#3a2010";
                DipingiPersona(c, p, i ? 4 : 2, 0.3f);
            });
        }
        std::string ta = Esa(ColoreDi(Elem("nemici", TOSAERBA), "colore", Hex(0x3ab84a)));
        Libera(tTosa); tTosa = Dipinto(220, 180, [&](K& c) {
            Linea(c, 70, 90, 16, 20, 8, "#5a5a60"); Linea(c, 4, 16, 30, 16, 10, "#2a2a30");
            Rett(c, 50, 80, 150, 60, 20, ta); Rett(c, 80, 60, 70, 30, 10, sh(ta, -0.2f)); Tondo(c, 115, 56, 10, "#5a5a60");
            Tondo(c, 70, 146, 20, "#2a2a30"); Tondo(c, 180, 146, 20, "#2a2a30"); Tondo(c, 70, 146, 8, "#8a8a90", false); Tondo(c, 180, 146, 8, "#8a8a90", false);
            for (int k = 0; k < 6; k++) Linea(c, 40 + k * 30, 168, 46 + k * 30, 152, 5, "#5ac83a");
            Lucido(c, 90, 92, 30, 8, 0);
        });
        std::string bd = Esa(ColoreDi(Elem("nemici", BIDONE), "colore", Hex(0x5a8a5a)));
        Libera(tBidone); tBidone = Dipinto(120, 170, [&](K& c) {
            Poli(c, { 18, 40, 102, 40, 94, 162, 26, 162 }, bd); for (int k = 0; k < 4; k++) Linea(c, 36 + k * 16, 52, 38 + k * 14, 152, 4, sh(bd, -0.25f));
            Rett(c, 10, 26, 100, 20, 8, sh(bd, -0.15f)); Rett(c, 46, 12, 28, 16, 6, sh(bd, -0.3f)); Lucido(c, 30, 80, 6, 30, 0);
        });
        Libera(tPacco); tPacco = Dipinto(130, 110, [&](K& c) {
            Rett(c, 12, 30, 106, 70, 8, "#d8b070"); Rett(c, 12, 30, 106, 18, 6, "#e8c888", false);
            Linea(c, 65, 30, 65, 100, 7, "#c8342a"); Linea(c, 12, 64, 118, 64, 7, "#c8342a");
            Rett(c, 26, 10, 50, 26, 3, "#f8f8f0"); Rett(c, 56, 6, 50, 26, 3, "#f0f4ff"); Tondo(c, 96, 18, 5, "#e83a3a", false);
        });
        Libera(tLettera); tLettera = Dipinto(80, 56, [&](K& c) {
            Rett(c, 6, 6, 68, 44, 4, "#f8f8f0"); Linea(c, 8, 8, 40, 30, 3, "#c8c8c0"); Linea(c, 72, 8, 40, 30, 3, "#c8c8c0");
            Rett(c, 54, 12, 14, 16, 2, "#e83a3a", false);
        });
        Libera(tAlbero); tAlbero = Dipinto(260, 360, [&](K& c) {
            Rett(c, 112, 200, 36, 150, 10, "#7a4a2a"); Rett(c, 112, 200, 12, 150, 6, "#9a6a3a", false);
            for (auto b : { std::array<float, 3>{ 130, 120, 92 }, std::array<float, 3>{ 70, 170, 64 }, std::array<float, 3>{ 190, 166, 66 }, std::array<float, 3>{ 130, 70, 66 } }) Tondo(c, b[0], b[1], b[2], "#3a9a3a");
            Tondo(c, 110, 100, 40, "#5ab84a", false); Tondo(c, 70, 160, 26, "#5ab84a", false);
        });
        Libera(tCespuglio); tCespuglio = Dipinto(160, 100, [&](K& c) {
            for (int k = 0; k < 4; k++) Tondo(c, 34 + k * 30.0f, 62 - (k % 2) * 12.0f, 32, "#2a8a3a");
            for (int k = 0; k < 5; k++) Tondo(c, 30 + k * 26.0f, 44 + (k % 2) * 8.0f, 5, k % 2 ? "#ff8ab8" : "#ffe066", false);
        });
        Libera(tUfficio); tUfficio = Dipinto(420, 120, [&](K& c) {
            Rett(c, 6, 6, 408, 108, 16, "#f0c020"); Rett(c, 16, 16, 388, 88, 12, "#2a4a8a");
            Rett(c, 30, 32, 60, 56, 6, "#f0c020", false); Linea(c, 32, 34, 60, 60, 4, "#2a4a8a"); Linea(c, 88, 34, 60, 60, 4, "#2a4a8a");
        });
    }

    // ---------------- livello ----------------
    int NCase() const { return Clamp(IntDi(Liv(), "case", 12), 4, 32); }
    void IniziaLivello() override {
        int via = IntDi(Liv(), "via", livello / 5);
        int n = NCase();
        Caso rv; rv.Semina(seme * 104729 + (uint64_t)via * 977 + 11);
        case_.clear();
        for (int i = 0; i < n; i++) case_.push_back({ INIZIO + i * PASSO_CASA, false, false, rv.I(0, 5), rv.I(0, 3) });
        if (via != viaCorrente || abbonati == 0) {
            viaCorrente = via; abbonati = 0;
            for (int i = 0; i < n; i++) if (rv.P(0.62f)) abbonati |= 1u << i;
            if (__builtin_popcount(abbonati) < 3) abbonati |= 1u | (1u << 3) | (1u << (n - 2));
        }
        ApplicaAbbonati();
        lung = INIZIO + n * PASSO_CASA + 500;
        // ostacoli: nuovi ogni giorno
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 48);
        ost.clear(); pacchi.clear(); pozze.clear(); lettere.clear();
        auto P_ = [&](const char* k, float d) { return NumDi(Liv(), k, d); };
        for (int i = 0; i < n; i++) {
            float s0 = INIZIO + i * PASSO_CASA;
            if (i >= 1 && r.P(P_("cani", 0.2f))) ost.push_back({ CANE, s0 + r.F(60, 230), U_CASSETTA + 20, 0, 0, 0, true, false, U_CASSETTA + 20 });
            if (r.P(P_("skater", 0.2f))) { float uu = r.F(-350, -290); ost.push_back({ SKATER, s0 + r.F(500, 900), uu, 0, 0, r.F(0, 6), true, false, uu }); }
            if (i >= 1 && r.P(P_("tosaerba", 0.1f))) ost.push_back({ TOSAERBA, s0 + r.F(80, 220), -400, 0, 0, r.F(0, 6), true, false, -400 });
            if (r.P(P_("bidoni", 0.4f))) { float uu = r.P(0.6f) ? r.F(-300, -285) : r.F(-365, -345); ost.push_back({ BIDONE, s0 + r.F(0, 340), uu, 0, 0, 0, true, false, uu }); }
            if (i >= 1 && r.P(P_("tombini", 0.1f))) { float uu = r.F(-350, -300); ost.push_back({ TOMBINO, s0 + r.F(0, 340), uu, 0, 0, 0, true, false, uu }); }
            if (r.P(P_("pozze", 0.2f))) pozze.push_back({ s0 + r.F(0, 340), r.F(-340, -120), r.F(40, 70) });
            if (r.P(P_("pacchi", 0.35f))) pacchi.push_back({ s0 + r.F(40, 340), r.P(0.7f) ? r.F(-350, -300) : r.F(-200, 0), true });
            float na = P_("auto", 1.5f), q = na - std::floor(na);
            int nau = (int)na + (r.P(q) ? 1 : 0);
            for (int k = 0; k < nau; k++) {
                bool verso = r.P(0.5f);   // verso = nella stessa direzione di Pietro
                float uu = verso ? 150 : -140;
                ost.push_back({ AUTO, s0 + r.F(0, PASSO_CASA) + (verso ? -300 : 900), uu, verso ? r.F(150, 220) : -r.F(220, 340), 0, (float)r.I(0, 4), true, false, uu });
            }
        }
        nLettere = IntDi(Gen(), "lettere", 10);
        s = 0; finito = false; tFine = 0;
        Rinasci();
    }
    void ApplicaAbbonati() { for (int i = 0; i < (int)case_.size(); i++) { case_[i].abbonata = (abbonati >> i) & 1u; case_[i].servita = false; } }
    void Rinasci() override {
        u = UP; v = NumDi(Gen(), "pedalata", 280); tLancio = 0; tInv = 2.0f; lancio = 0; lettere.clear();
        nLettere = std::max(nLettere, 5);
        for (auto& o : ost) if ((o.tipo == AUTO || o.tipo == SKATER || o.tipo == CANE) && o.s > s - 200 && o.s < s + 500) { if (o.tipo == AUTO) o.s += o.vs > 0 ? -900 : 900; else o.vivo = false; }
    }
    void StatoExtra(json& j) const override { j["abbonati"] = abbonati; j["via"] = viaCorrente; j["perfette"] = perfette; j["lettere"] = nLettere; }
    void RipristinaExtra(const json& j) override {
        abbonati = j.value("abbonati", abbonati); viaCorrente = j.value("via", viaCorrente); perfette = j.value("perfette", 0); nLettere = j.value("lettere", nLettere);
        ApplicaAbbonati();
    }
    float Vo(int k) const { return Velocita() * NumDi(Elem("nemici", k), "velocita", 100) / 100.0f; }
    float Cassetta(const Casa& c) const { return c.s0 + LARGO_CASA * 0.5f + 40; }
    float Porta(const Casa& c) const { return c.s0 + LARGO_CASA * 0.5f - 40; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        tLancio = std::max(0.0f, tLancio - dt); tInv = std::max(0.0f, tInv - dt); lancio = std::max(0.0f, lancio - dt); tCampanello -= dt;
        float base = NumDi(Gen(), "pedalata", 280);
        if (finito) {   // il giro e' finito: Pietro arriva all'ufficio postale
            tFine -= dt; s += 160 * dt; u += (UP - u) * std::min(1.0f, dt * 2);
            if (tFine <= 0) { Completa(); }
            return;
        }
        // ---- Pietro ----
        float dirU = (p.giu ? 1.0f : 0) - (p.su ? 1.0f : 0);
        float voglia = base * (p.dx ? 1.5f : p.sx ? 0.45f : 1.0f);
        if (p.clic || p.mouseMosso) {   // il mouse: Pietro va verso il punto indicato
            Vector2 m = p.mouse; float w = UP + (m.y - Y0 - (m.x - X0) * AY / AX) / (BY - BX * AY / AX);
            if (p.clic || p.mouseMosso) { if (w < u - 20) dirU = -1; else if (w > u + 20) dirU = 1; }
            if (p.clic) voglia = base * Clamp(0.5f + (m.x - X0) / 900.0f, 0.45f, 1.5f);
        }
        for (auto& pz : pozze) { float ds = s - pz.s, du = (u - pz.u) * 1.6f; if (ds * ds + du * du < pz.r * pz.r) voglia = std::min(voglia, base * 0.5f); }
        v += Clamp(voglia - v, -500 * dt, 260 * dt);
        u = Clamp(u + dirU * 330 * dt, UMIN, UMAX);
        s += v * dt; tPedale += v * dt / 90;
        if ((p.fuocoP || p.clicP) && tLancio <= 0) {
            if (nLettere > 0) { nLettere--; lettere.push_back({ s, u - 20, 60, v * 0.9f, -880, 240, true }); tLancio = 0.28f; lancio = 0.25f; Suona("po_lancia"); }
            else if (tCampanello <= 0) { Scritta2("LETTERE FINITE! PRENDI UN PACCO", { 960, 220 }, Hex(0xffb040), 34, 1.4f); tCampanello = 1.5f; }
        }
        if (p.bombaP && tCampanello <= 0) { Suona("po_campanello"); tCampanello = 0.6f; for (auto& o : ost) if (o.tipo == SKATER && o.vivo && std::fabs(o.s - s) < 500 && !o.scappa) { o.scappa = true; o.vu = 260; } }
        // ---- pacchi ----
        for (auto& pk : pacchi) if (pk.vivo && std::fabs(pk.s - s) < 50 && std::fabs(pk.u - u) < 55) {
            pk.vivo = false; int n = IntDi(Gen(), "letterePacco", 8); nLettere = std::min(40, nLettere + n); Suona("po_pacco");
            Scritta2("+" + std::to_string(n) + " LETTERE", P(pk.s, pk.u, 140), Hex(0xfff0a0), 28, 1.0f); Punti(50, P(pk.s, pk.u, 80), Hex(0xffe066), 20);
        }
        // ---- ostacoli ----
        float vsc = Velocita();
        for (auto& o : ost) {
            if (!o.vivo) continue;
            float d = o.s - s;
            switch (o.tipo) {
            case CANE:
                if (o.scappa) { o.u -= 400 * dt; if (o.u < -800) o.vivo = false; break; }
                if (d < 520 * vsc && d > -100 && o.vu == 0) { o.vu = 1; Suona("po_bau"); }
                if (o.vu > 0) { o.u = std::min(o.u + 300 * Vo(CANE) * dt, -120.0f); o.s += Clamp((s + 120) - o.s, -1.0f, 1.0f) * 180 * Vo(CANE) * dt; if (o.u >= -120) o.scappa = true; }
                break;
            case SKATER:
                if (o.scappa) { o.u += 300 * dt; o.s -= 150 * dt; if (o.u > 420) o.vivo = false; break; }
                if (d < 1500) { o.s -= 190 * Vo(SKATER) * dt; o.t += dt; o.u = o.u0 + std::sin(o.t * 1.7f) * 34; }
                break;
            case TOSAERBA:
                if (o.scappa) { o.u -= 300 * dt; if (o.u < -800) o.vivo = false; break; }
                if (d < 900) { o.t += dt * Vo(TOSAERBA); o.u = -390 + std::sin(o.t * 1.3f) * 70; }
                break;
            case AUTO:
                o.s += o.vs * vsc * dt;
                if (o.vs < 0 && o.s < s - 1200) o.vivo = false;
                break;
            default: break;
            }
            if (o.s < s - 1400) o.vivo = false;
            // urto con Pietro
            if (tInv <= 0 && !o.scappa) {
                float r = RAGGIO_N[o.tipo] + 22;
                float ls = o.tipo == AUTO ? 120.0f : r, lu = o.tipo == AUTO ? 62.0f : r;
                if (std::fabs(o.s - s) < ls && std::fabs(o.u - u) < lu) {
                    Suona(o.tipo == AUTO ? "po_clacson" : "po_caduta"); Suona("po_caduta");
                    part.Esplosione(P(s, u, 40), Hex(0xf8f8f0), 22, 260, 6, 0.8f); Scuoti(0.4f);
                    const char* perche[NTIPI] = { "IL CANE TI HA FATTO CADERE!", "SCONTRO CON LO SKATE!", "IL TOSAERBA!", "ATTENTO ALLE AUTO!", "CONTRO IL BIDONE!", "NEL TOMBINO!" };
                    Scritta2(perche[o.tipo], { 960, 230 }, Hex(0xff6a3a), 36, 1.4f);
                    if (o.tipo != AUTO && o.tipo != TOMBINO) o.vivo = false;
                    Perdi(); return;
                }
            }
        }
        ost.erase(std::remove_if(ost.begin(), ost.end(), [](const Ostacolo& o) { return !o.vivo; }), ost.end());
        // ---- lettere ----
        int pc = IntDi(Gen(), "puntiCassetta", 250), pp = IntDi(Gen(), "puntiPorta", 100);
        for (auto& l : lettere) {
            if (!l.viva) continue;
            float u0 = l.u;
            l.s += l.vs * dt; l.u += l.vu * dt; l.h += l.vh * dt; l.vh -= 900 * dt;
            // ostacoli colpiti
            for (auto& o : ost) if (o.vivo && !o.scappa && o.tipo != AUTO && o.tipo != BIDONE && o.tipo != TOMBINO && std::fabs(o.s - l.s) < 50 && std::fabs(o.u - l.u) < 50) {
                o.scappa = true; l.viva = false; Suona("po_toc");
                Punti(IntDi(Elem("nemici", o.tipo), "punti", 100), P(o.s, o.u, 120), Hex(0xffe066), 24); break;
            }
            if (!l.viva) continue;
            for (auto& c : case_) {
                float sc = Cassetta(c);
                if (u0 > U_CASSETTA && l.u <= U_CASSETTA && std::fabs(l.s - sc) < 38) {
                    l.viva = false;
                    if (c.abbonata && !c.servita) { c.servita = true; Punti(pc, P(sc, U_CASSETTA, 160), Hex(0x8affff), 30); Scritta2("IN CASSETTA!", P(sc, U_CASSETTA, 220), Hex(0x8affff), 26, 0.9f); Suona("po_cassetta"); }
                    else { Suona("po_toc"); Scritta2(c.abbonata ? "GIA' CONSEGNATA" : "NON E' ABBONATO", P(sc, U_CASSETTA, 200), Hex(0xd0d0d0), 22, 0.8f); }
                    break;
                }
                if (l.u <= U_CASA && l.s > c.s0 && l.s < c.s0 + LARGO_CASA) {
                    l.viva = false;
                    if (c.abbonata && !c.servita && std::fabs(l.s - Porta(c)) < 60) { c.servita = true; Punti(pp, P(l.s, U_CASA, 160), Hex(0xa8f0a0), 26); Suona("po_porta"); }
                    else Suona("po_toc");
                    break;
                }
            }
            if (l.u < U_CASA - 60 || l.h < -10) l.viva = false;
        }
        lettere.erase(std::remove_if(lettere.begin(), lettere.end(), [](const Lettera& l) { return !l.viva; }), lettere.end());
        // ---- case passate senza posta ----
        // ---- fine della via ----
        if (s >= lung) {
            int ab = 0, ok = 0, n = (int)case_.size();
            uint32_t nuovo = abbonati;
            for (int i = 0; i < n; i++) if (case_[i].abbonata) { ab++; if (case_[i].servita) ok++; else nuovo &= ~(1u << i); }
            if (ab > 0 && ok == ab) {
                Punti(IntDi(Gen(), "puntiPerfetta", 2500), { 960, 300 }, Hex(0xffd23a), 40);
                Scritta2("CONSEGNA PERFETTA! UN NUOVO ABBONATO", { 960, 380 }, Hex(0xffd23a), 40, 2.4f); perfette++;
                for (int i = 0; i < n; i++) if (!((nuovo >> i) & 1u)) { nuovo |= 1u << i; break; }
            } else Scritta2(std::to_string(ok) + " CONSEGNE SU " + std::to_string(ab) + (ab - ok > 0 ? "  -  " + std::to_string(ab - ok) + " DISDETTE" : ""), { 960, 380 }, Hex(0xfff0a0), 38, 2.4f);
            if (__builtin_popcount(nuovo) < 3) { for (int i = 0; i < n && __builtin_popcount(nuovo) < 3; i++) if (!((nuovo >> (n - 1 - i)) & 1u)) nuovo |= 1u << (n - 1 - i); Scritta2("IL CAPOUFFICIO TROVA NUOVI ABBONATI", { 960, 450 }, Hex(0xd0e0ff), 28, 2.4f); }
            abbonati = nuovo;
            Punti(ok * 100, { 960, 520 }, Hex(0xa8f0a0), 30);
            finito = true; tFine = 2.2f;
            return;
        }
        regista.Osserva(dt, Clamp((u - UMIN) / (UMAX - UMIN), 0.0f, 1.0f), 0.5f, false);
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        if (finito) return p;
        // dove sara' un ostacolo fra t secondi
        auto Pericolo = [&](float cu) {
            float dmax = 0;
            for (auto& o : ost) {
                if (!o.vivo || o.scappa) continue;
                float ovs = o.tipo == AUTO ? o.vs * Velocita() : o.tipo == SKATER ? -190 * Vo(SKATER) : 0;
                float rel = v - ovs; if (rel < 1) rel = 1;
                float d = o.s - s;
                float ls = o.tipo == AUTO ? 150.0f : RAGGIO_N[o.tipo] + 40;
                if (d < -ls || d > 900) continue;
                float t0 = std::max(0.0f, (d - ls) / rel), t1 = (d + ls) / rel;
                if (t0 > 2.2f) continue;
                // per arrivare a cu Pietro impiega |cu-u|/330
                float tArr = std::fabs(cu - u) / 330;
                float ou = o.u;
                if (o.tipo == CANE && o.vu > 0) ou = std::min(-120.0f, o.u + 300 * Vo(CANE) * t0);
                if (o.tipo == CANE && o.vu == 0 && d < 700) ou = o.u + 300 * Vo(CANE) * std::max(0.0f, t0 - (d - 520 * Velocita()) / rel);
                if (o.tipo == TOSAERBA) ou = -390;
                float lu = (o.tipo == AUTO ? 70.0f : o.tipo == TOSAERBA ? 110.0f : o.tipo == SKATER ? RAGGIO_N[o.tipo] + 60 : RAGGIO_N[o.tipo] + 34);
                // dove sara' Pietro fra t0 e t1 andando verso cu
                auto Ua = [&](float t) { float m = 330 * t; return cu > u ? std::min(cu, u + m) : std::max(cu, u - m); };
                float a = Ua(t0), b = Ua(t1), lo = std::min(a, b), hi = std::max(a, b);
                (void)tArr;
                if (o.tipo == SKATER) { ou = o.u0; lu = RAGGIO_N[o.tipo] + 22 + 34 + 12; }
                if (t0 < 0.15f) { lu = (o.tipo == AUTO ? 62.0f : RAGGIO_N[o.tipo] + 22) + 6; if (o.tipo == TOSAERBA) ou = o.u; }
                if (hi > ou - lu && lo < ou + lu) dmax = std::max(dmax, 3.0f - t0);
            }
            return dmax;
        };
        float meta = -325;
        // un pacco vicino quando le lettere scarseggiano
        if (nLettere < 6) for (auto& pk : pacchi) if (pk.vivo && pk.s > s + 80 && pk.s < s + 600 && pk.u < 100) { meta = pk.u; break; }
        static const float cand[] = { -360, -340, -325, -305, -285, -250, -200, -120, -40 };
        float best = 1e9f, bu = meta;
        for (float cu : cand) {
            float c = Pericolo(cu) * 1000 + std::fabs(cu - meta) * 0.6f + (cu > -270 ? 200.0f : 0);
            if (c < best) { best = c; bu = cu; }
        }
        if (bu < u - 8) p.su = true; else if (bu > u + 8) p.giu = true;
        if (best > 900) p.sx = true;
        if (tCampanello <= 0) for (auto& o : ost) if (o.tipo == SKATER && o.vivo && !o.scappa && o.s > s && o.s < s + 450) { p.bombaP = true; break; }   // non c'e' una via sicura: rallenta
        // lancia: la lettera vola a 880 verso le case e avanza con 0.9 v
        if (tLancio <= 0 && nLettere > 0) {
            float t = (u - 20 - U_CASSETTA) / 880;
            float arrivo = s + v * 0.9f * t;
            for (auto& c : case_) if (c.abbonata && !c.servita) { if (std::fabs(Cassetta(c) - arrivo) < 14) { p.fuocoP = true; break; } }
        }
        return p;
    }

    // ---------------- disegno ----------------
    struct Pezzo { float y; int tipo, i; };
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x8ad0f8)), prato = ColoreDi(Liv(), "prato", Hex(0x6ac84a));
        DrawRectangleGradientV(0, (int)HUD, 1920, 988, cielo, ColorLerp(cielo, WHITE, 0.5f));
        float sa = s - 1200, sb = s + 2600;
        // il suolo, a fasce
        Suolo(sa, sb, -2400, U_CASA2, ColorLerp(prato, BLACK, 0.12f));
        Suolo(sa, sb, U_CASA2, U_MARC, prato);
        for (float k = std::floor(sa / 200) * 200; k < sb; k += 200) if (((int)(k / 200)) % 2) Suolo(k, k + 100, U_CASA2, U_MARC, ColorLerp(prato, WHITE, 0.07f));
        Suolo(sa, sb, U_MARC, U_CORDOLO, Hex(0xc8c4bc));
        for (float k = std::floor(sa / 120) * 120; k < sb; k += 120) DrawLineEx(P(k, U_MARC), P(k, U_CORDOLO), 2, Hex(0xa8a49c));
        Suolo(sa, sb, U_CORDOLO, U_CORDOLO + 14, Hex(0xe8e4dc));
        Suolo(sa, sb, U_CORDOLO + 14, U_STRADA, Hex(0x4a4a52));
        for (float k = std::floor(sa / 240) * 240; k < sb; k += 240) Suolo(k, k + 120, -6, 6, Hex(0xf0e8a0));
        Suolo(sa, sb, U_STRADA, U_OLTRE, Hex(0xc8c4bc));
        Suolo(sa, sb, U_OLTRE, 2400, ColorLerp(prato, BLACK, 0.05f));
        // vialetti e pozzanghere
        for (auto& c : case_) { float pt = Porta(c); if (pt < sa || pt > sb) continue; Suolo(pt - 34, pt + 34, U_CASA, U_MARC, Hex(0xd8c8a8)); }
        for (auto& pz : pozze) { if (pz.s < sa || pz.s > sb) continue; Vector2 c = P(pz.s, pz.u); DrawEllipse((int)c.x, (int)c.y, pz.r * 1.1f, pz.r * 0.45f, Hex(0x5a8ab8, 200)); DrawEllipse((int)c.x - 8, (int)c.y - 4, pz.r * 0.5f, pz.r * 0.15f, Hex(0xd8f0ff, 150)); }
        for (auto& o : ost) if (o.tipo == TOMBINO && o.vivo) { Vector2 c = P(o.s, o.u); DrawEllipse((int)c.x, (int)c.y, 38, 17, Hex(0x1a1a1e)); DrawEllipseLines((int)c.x, (int)c.y, 38, 17, Hex(0xe8a020)); DrawEllipse((int)c.x + 46, (int)c.y - 14, 30, 13, Hex(0x6a6a72)); }
        // l'ufficio postale in fondo
        // pezzi da ordinare dal fondo verso chi guarda
        std::vector<Pezzo> pz;
        for (int i = 0; i < (int)case_.size(); i++) { if (case_[i].s0 + LARGO_CASA < sa || case_[i].s0 > sb) continue; pz.push_back({ P(case_[i].s0 + LARGO_CASA, U_CASA).y - 4, 0, i }); pz.push_back({ P(Cassetta(case_[i]), U_CASSETTA).y, 1, i }); }
        for (int i = 0; i < (int)ost.size(); i++) if (ost[i].vivo && ost[i].tipo != TOMBINO && ost[i].s > sa && ost[i].s < sb) pz.push_back({ P(ost[i].s, ost[i].u).y + (ost[i].tipo == AUTO ? 40 : 0), 2, i });
        for (int i = 0; i < (int)pacchi.size(); i++) if (pacchi[i].vivo && pacchi[i].s > sa && pacchi[i].s < sb) pz.push_back({ P(pacchi[i].s, pacchi[i].u).y, 3, i });
        for (float k = std::floor(sa / PASSO_CASA) * PASSO_CASA; k < sb; k += PASSO_CASA) pz.push_back({ P(k + 160, U_OLTRE + 330).y, 4, (int)(k / PASSO_CASA) });
        pz.push_back({ P(lung + 200, U_CASA).y, 6, 0 });
        if (!InMorte() || true) pz.push_back({ P(s, u).y + 1, 5, 0 });
        std::sort(pz.begin(), pz.end(), [](const Pezzo& a, const Pezzo& b) { return a.y < b.y; });
        for (auto& q : pz) {
            switch (q.tipo) {
            case 0: DisegnaCasa(case_[q.i]); break;
            case 1: DisegnaCassetta(case_[q.i]); break;
            case 2: DisegnaOstacolo(ost[q.i]); break;
            case 3: { Vector2 c = P(pacchi[q.i].s, pacchi[q.i].u); DrawEllipse((int)c.x, (int)c.y, 40, 12, Hex(0x000000, 60)); arcade::Sprite(tPacco, c.x, c.y - 30 - std::fabs(std::sin(tempo * 3)) * 6, 0.6f); } break;
            case 4: { Vector2 c = P(q.i * PASSO_CASA + 160, U_OLTRE + 330); arcade::Sprite(tAlbero, c.x, c.y - 92, 0.52f); } break;
            case 5: DisegnaPietro(); break;
            case 6: DisegnaUfficio(); break;
            }
        }
        // le lettere in volo
        for (auto& l : lettere) { Vector2 c = P(l.s, l.u); DrawEllipse((int)c.x, (int)c.y, 14, 5, Hex(0x000000, 60)); arcade::Sprite(tLettera, c.x, c.y - l.h, 0.5f, tempo * 900); }
    }
    void DisegnaCasa(const Casa& c) {
        static const unsigned MURI[6] = { 0xf0d8b0, 0xb8d8f0, 0xf0c0c0, 0xd8f0c0, 0xf0e8a0, 0xe0c8f0 }, TETTI[4] = { 0xc8483a, 0x5a5a6a, 0x8a5a3a, 0x3a6a8a };
        Color muro = Hex(MURI[c.colore]), tetto = Hex(TETTI[c.tetto]);
        if (!c.abbonata) { muro = ColorLerp(muro, Hex(0x7a7a80), 0.55f); tetto = ColorLerp(tetto, Hex(0x5a5a60), 0.5f); }
        float s0 = c.s0, s1 = c.s0 + LARGO_CASA, H = 200, R = 120, um = (U_CASA + U_CASA2) * 0.5f;
        // siepe sul retro del lotto
        Scatola(s0 + LARGO_CASA, s0 + PASSO_CASA - 10, U_CASA2, U_CASA - 40, 0, 46, Hex(0x2a8a3a), false);
        Scatola(s0, s1, U_CASA2, U_CASA, 0, H, muro);
        // tetto a capanna: falda dietro, timpano, falda davanti
        Quad(P(s0 - 14, U_CASA2 - 14, H), P(s1 + 14, U_CASA2 - 14, H), P(s1 + 14, um, H + R), P(s0 - 14, um, H + R), ColorLerp(tetto, BLACK, 0.3f));
        Tri(P(s0, U_CASA2, H), P(s0, U_CASA, H), P(s0, um, H + R), ColorLerp(muro, BLACK, 0.2f));
        Quad(P(s0 - 14, U_CASA + 14, H), P(s1 + 14, U_CASA + 14, H), P(s1 + 14, um, H + R), P(s0 - 14, um, H + R), tetto);
        for (int k = 1; k < 5; k++) { float uu = U_CASA + 14 + (um - U_CASA - 14) * k / 5.0f, hh = H + R * k / 5.0f; DrawLineEx(P(s0 - 14, uu, hh), P(s1 + 14, uu, hh), 2, ColorLerp(tetto, BLACK, 0.25f)); }
        DrawLineEx(P(s0 - 14, um, H + R), P(s1 + 14, um, H + R), 3, ColorLerp(tetto, BLACK, 0.5f));
        // camino
        Scatola(s1 - 70, s1 - 40, um - 30, um + 10, H + R * 0.6f, H + R + 40, Hex(0x9a5a4a));
        // porta e finestre sulla facciata
        float pt = Porta(c);
        Quad(P(pt - 26, U_CASA + 1, 0), P(pt + 26, U_CASA + 1, 0), P(pt + 26, U_CASA + 1, 110), P(pt - 26, U_CASA + 1, 110), c.abbonata ? Hex(0x8a4a2a) : Hex(0x5a4a40));
        { Vector2 m = P(pt + 16, U_CASA + 1, 55); DrawCircleV(m, 4, Hex(0xf0c040)); }
        Color vetro = c.abbonata ? Hex(0xa8e0ff) : Hex(0x6a7a8a);
        for (float ws : { s0 + 40, s1 - 80 }) {
            Quad(P(ws, U_CASA + 1, 80), P(ws + 50, U_CASA + 1, 80), P(ws + 50, U_CASA + 1, 150), P(ws, U_CASA + 1, 150), vetro);
            DrawLineEx(P(ws + 25, U_CASA + 1, 80), P(ws + 25, U_CASA + 1, 150), 3, WHITE); DrawLineEx(P(ws, U_CASA + 1, 115), P(ws + 50, U_CASA + 1, 115), 3, WHITE);
            Bordo(P(ws, U_CASA + 1, 80), P(ws + 50, U_CASA + 1, 80), P(ws + 50, U_CASA + 1, 150), P(ws, U_CASA + 1, 150), Hex(0xffffff), 3);
        }
        arcade::Sprite(tCespuglio, P(s0 + 60, U_CASA + 40).x, P(s0 + 60, U_CASA + 40).y - 26, 0.55f);
    }
    void DisegnaCassetta(const Casa& c) {
        float sc = Cassetta(c);
        Vector2 b = P(sc, U_CASSETTA), t = P(sc, U_CASSETTA, 70);
        DrawEllipse((int)b.x, (int)b.y, 16, 6, Hex(0x000000, 60));
        DrawLineEx(b, t, 6, Hex(0x5a4a3a));
        Scatola(sc - 22, sc + 22, U_CASSETTA - 16, U_CASSETTA + 16, 70, 104, c.abbonata ? Hex(0x3a6ad8) : Hex(0x7a7a80));
        if (c.abbonata) {
            Vector2 a = P(sc + 22, U_CASSETTA - 10, 100), f = P(sc + 22, U_CASSETTA - 10, c.servita ? 104 : 150);
            DrawLineEx(a, f, 4, Hex(0x2a2a30));
            if (!c.servita) { DrawTriangle(f, { f.x + 30, f.y + 10 }, { f.x, f.y + 22 }, Hex(0x2ad8ff)); DrawTriangleLines(f, { f.x + 30, f.y + 10 }, { f.x, f.y + 22 }, Hex(0x1a3a6a)); }
            else Scritta("OK", t.x, t.y - 60, 22, Hex(0x8affa0), 0);
        }
    }
    void DisegnaOstacolo(const Ostacolo& o) {
        Vector2 c = P(o.s, o.u);
        Color col = ColoreDi(Elem("nemici", o.tipo), "colore", Hex(0xffffff));
        if (o.tipo != AUTO) DrawEllipse((int)c.x, (int)c.y, RAGGIO_N[o.tipo] * 1.3f, RAGGIO_N[o.tipo] * 0.45f, Hex(0x000000, 60));
        const char* an = o.scappa ? "scappa" : "corsa";
        if (o.tipo != AUTO && DisegnaGrafica(Elem("nemici", o.tipo), c, 110, an, tempo, false)) return;
        switch (o.tipo) {
        case CANE: arcade::Sprite(tCane[((int)(tempo * 10)) % 2 * (o.vu > 0 ? 1 : 0)], c.x, c.y - 40, 0.55f, 0, WHITE, o.scappa); break;
        case SKATER: arcade::Sprite(tSkater[o.scappa ? 1 : 0], c.x, c.y - 74, 0.55f, std::sin(o.t * 1.7f) * 6, WHITE, true); break;
        case TOSAERBA: arcade::Sprite(tTosa, c.x, c.y - 30, 0.55f, std::sin(tempo * 30) * 2, WHITE, std::cos(o.t * 1.3f) < 0); break;
        case BIDONE: arcade::Sprite(tBidone, c.x, c.y - 40, 0.55f); break;
        case AUTO: {
            static const unsigned TINTE[5] = { 0, 0xe83a3a, 0xf0c020, 0x3ab86a, 0xe8e8f0 };
            int ti = (int)o.t; if (ti > 0 && ti < 5) col = Hex(TINTE[ti]);
            float l = 120, w = 58;
            Scatola(o.s - l, o.s + l, o.u - w, o.u + w, 14, 60, col);
            Scatola(o.s - l * 0.45f, o.s + l * 0.4f, o.u - w * 0.85f, o.u + w * 0.85f, 60, 100, ColorLerp(col, WHITE, 0.1f));
            float fr = o.vs > 0 ? o.s + l * 0.4f : o.s - l * 0.45f;
            Quad(P(o.s - l * 0.4f, o.u + w * 0.86f, 66), P(o.s + l * 0.35f, o.u + w * 0.86f, 66), P(o.s + l * 0.35f, o.u + w * 0.86f, 94), P(o.s - l * 0.4f, o.u + w * 0.86f, 94), Hex(0xa8e0ff));
            (void)fr;
            for (float ws : { o.s - l * 0.65f, o.s + l * 0.65f }) { Vector2 r = P(ws, o.u + w, 16); DrawEllipse((int)r.x, (int)r.y, 15, 17, Hex(0x1a1a1e)); DrawEllipse((int)r.x, (int)r.y, 6, 7, Hex(0x9a9aa0)); }
            Vector2 fa = P(o.vs > 0 ? o.s + l : o.s - l, o.u + w * 0.6f, 36); DrawCircleV(fa, 7, o.vs > 0 ? Hex(0xfff0a0) : Hex(0xff4a3a));
        } break;
        default: break;
        }
    }
    void DisegnaPietro() {
        Vector2 c = P(s, u);
        DrawEllipse((int)c.x, (int)c.y, 70, 16, Hex(0x000000, 70));
        if (InMorte()) { arcade::Sprite(tPietro[0], c.x, c.y - 50, 0.5f, 80); return; }
        if (tInv > 0 && ((int)(tempo * 12)) % 2) return;
        int fr = lancio > 0 ? 3 : ((int)tPedale) % 3;
        if (!EroeProprio({ c.x, c.y }, 150, lancio > 0 ? "attacco" : "corsa", false)) arcade::Sprite(tPietro[fr], c.x, c.y - 70, 0.5f, -8);
    }
    void DisegnaUfficio() {
        float s0 = lung + 100, s1 = lung + 900;
        Scatola(s0, s1, U_CASA2 - 100, U_CASA + 40, 0, 300, Hex(0xf0e8d8));
        Quad(P(s0 + 200, U_CASA + 41, 0), P(s0 + 320, U_CASA + 41, 0), P(s0 + 320, U_CASA + 41, 160), P(s0 + 200, U_CASA + 41, 160), Hex(0x2a4a8a));
        Vector2 cart = P(s0 + 260, U_CASA + 41, 240); arcade::Sprite(tUfficio, cart.x, cart.y, 0.6f, -18);
        Scritta("POSTE", cart.x + 26, cart.y - 6, 30, Hex(0xf0c020), 0);
    }
    void HudExtra() override {
        int ab = 0, ok = 0; for (auto& c : case_) if (c.abbonata) { ab++; if (c.servita) ok++; }
        Scritta("LETTERE", 430, 24, 22, Hex(0xfff0a0), -1);
        Scritta(std::to_string(nLettere), 430, 60, 34, nLettere > 3 ? WHITE : Hex(0xff8a5a), -1);
        Scritta("CONSEGNE", 1260, 24, 22, Hex(0x8affff), -1);
        Scritta(std::to_string(ok) + " / " + std::to_string(ab), 1260, 60, 30, WHITE, -1);
        // quanto manca all'ufficio postale
        float f = Clamp(s / lung, 0.0f, 1.0f);
        DrawRectangleRounded({ 560, 74, 260, 10 }, 1, 6, Hex(0x3a3a4a)); DrawRectangleRounded({ 560, 74, 260 * f, 10 }, 1, 6, Hex(0xf0c020));
    }
    void DisegnaVita(float x, float y, float s_) override { arcade::Sprite(tLettera, x, y, 0.4f * s_); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaPostino() { return std::unique_ptr<GiocoArcade>(new Postino()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaPostino() { return sala::CreaPostino(); }
}  // namespace arcade
