// SCALATA AL CANTIERE VENTOSO - travi inclinate, scale e tubi che rotolano (genere delle scalate sulle travi, 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// Brontolo, l'orso dispettoso del cantiere, si e' arrampicato in cima all'impalcatura con Micio, il gattino
// della squadra, e fa rotolare giu' i tubi per le travi inclinate. Rita la carpentiera sale le scale e salta
// i tubi per arrivare in cima. La chiave inglese (a tempo) spacca tubi e scintille; i tubi che finiscono nel
// bidone in fondo fanno nascere le scintille, che salgono anche le scale. Il bonus scende col tempo.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Scala { int giu; float x; };                // da trave 'giu' a trave giu+1
struct Tubo {
    int tipo = 0;
    int trave = 0; float x = 0, y = 0;             // sulla trave (y calcolata)
    int scala = -1; float t = 0;                   // sulla scala (t 1 = in alto, 0 = in basso)
    bool cade = false; float vy = 0;               // cade dalla fine della trave
    int dir = 1; float giro = 0;
    int ultimaScala = -1;
    bool saltato = false;
};
struct Scintilla { int trave = 0; float x = 0; int dir = 1; int scala = -1; float t = 0; int su = 1; float pensa = 0; float nasce = 0.6f; };
struct Chiave { int trave; float x; bool presa = false; };

const char* NOMI_T[3] = { "Tubo d'acciaio", "Tubo blu", "Tubo di rame" };
const char* COL_T[3] = { "#a8b0c0", "#3a7ad8", "#d8803a" };

class Cantiere : public Sala {
public:
    const char* Nome() const override { return "cantiere"; }
    std::string Titolo() const override { return "Scalata al Cantiere Ventoso"; }
    std::string NomeEroe() const override { return "Rita la carpentiera"; }
    const char* Missione() const override { return "Sali in cima all'impalcatura e salva Micio!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: cammina sulle travi. Su / giu': sali e scendi le scale",
                 "Spazio / A / clic: salta i tubi (ogni tubo saltato vale punti)",
                 "La chiave inglese spacca tubi e scintille per qualche secondo (ma con lei non si sale)",
                 "I tubi che finiscono nel bidone fanno nascere le scintille. Il bonus scende col tempo!" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#3ad0a0" }, { "salopette", "#ffab45" }, { "casco", "#f2c12e" }, { "velocitaEroe", 250 }, { "salto", 560 },
                 { "puntiSalto", 100 }, { "puntiChiave", 300 }, { "durataChiave", 8 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore della maglia"), Cn("salopette", "Colore della salopette"), Cn("casco", "Colore del casco"),
                             N("velocitaEroe", "Velocita' (pixel al secondo)", 100, 500, 5), N("salto", "Forza del salto", 300, 900, 10),
                             N("puntiSalto", "Punti per un tubo saltato", 0, 5000, 10), N("puntiChiave", "Punti per un tubo spaccato", 0, 5000, 10),
                             N("durataChiave", "Secondi della chiave inglese", 2, 30, 0.5, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Le Fondamenta", "Il Primo Ponteggio", "La Gru Rossa", "Il Vento del Pomeriggio", "Le Travi Storte",
                                 "Il Tramonto sul Cantiere", "La Torre d'Acciaio", "Il Cantiere di Notte", "La Bufera", "In Cima al Grattacielo" };
        const char* travi[10] = { "#d8443a", "#d8443a", "#e8603a", "#c8343a", "#d85a2a", "#e84a5a", "#8a9ab0", "#5a8ad8", "#9a5ad8", "#e8b03a" };
        const char* cieli[10] = { "#8ac8f0", "#9ad0f8", "#a8d8f0", "#f0c890", "#f0b080", "#f08a6a", "#c8b0e0", "#2a3a6a", "#4a4a6a", "#ff9a6a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "travi", std::min(7, 5 + k / 4) }, { "scale", 2 + (k % 3 == 2 ? 1 : 0) },
                          { "lancio", std::max(1.3, 3.0 - 0.18 * k) }, { "velTubi", 190 + 12 * k }, { "scendeScala", 22 + 3 * k },
                          { "scintille", std::min(5, 1 + k / 2) }, { "chiavi", k < 6 ? 2 : 1 }, { "tempo", 80 + 4 * k },
                          { "colore", travi[k] }, { "cielo", cieli[k] }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del cantiere (0 = nuova ogni partita)", 0, 99999, 1), N("travi", "Travi (piani)", 4, 7, 1),
                             N("scale", "Scale fra una trave e l'altra", 1, 4, 1), N("lancio", "Secondi fra un tubo e l'altro", 0.5, 8, 0.1, "%.1f"),
                             N("velTubi", "Velocita' dei tubi (pixel al secondo)", 60, 500, 5), N("scendeScala", "Tubi che scendono le scale (%)", 0, 100, 1),
                             N("scintille", "Scintille al massimo", 0, 8, 1), N("chiavi", "Chiavi inglesi", 0, 4, 1), N("tempo", "Secondi per arrivare in cima", 20, 300, 5),
                             Cn("colore", "Colore delle travi"), Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("tubi", "Tubi", true,
                                   "I tubi che Brontolo fa rotolare: nome, colore, quanto spesso escono e cosa fanno. "
                                   "Rotola = segue le travi; Scende le scale = prende ogni scala che trova; Veloce = rotola piu' svelto.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), Sc("comportamento", "Comportamento", { "Rotola", "Scende le scale", "Veloce" }),
                                                 N("frequenza", "Quanto spesso esce (peso)", 0, 100, 1) }),
                                   1, 6, "Tubo"));
        json s = json::array();
        for (int k = 0; k < 3; k++) s.push_back({ { "nome", NOMI_T[k] }, { "colore", COL_T[k] }, { "comportamento", k }, { "frequenza", k == 0 ? 70 : 15 } });
        pred["tubi"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ca_salto", "Salto" }, { "ca_passo", "Passo sulla trave" }, { "ca_tubo", "Tubo lanciato" }, { "ca_saltato", "Tubo saltato" },
                 { "ca_chiave", "Chiave inglese" }, { "ca_spacca", "Tubo spaccato" }, { "ca_fiamma", "Scintilla dal bidone" }, { "ca_orso", "Brontolo si batte il petto" } };
    }
    void CreaSuoni() override {
        CreaSuono("ca_salto", 0.25f, [](float t) { return 0.22f * Onda(0, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.25f, 1.4f); });
        CreaSuono("ca_passo", 0.06f, [](float t) { return 0.12f * Onda(3, 180 * t) * Inviluppo(t, 0, 0.06f, 2); });
        CreaSuono("ca_tubo", 0.4f, [](float t) { return 0.28f * Onda(1, (220 - 120 * t) * t) * Inviluppo(t, 0, 0.4f, 1.3f) + 0.12f * Rumore() * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("ca_saltato", 0.3f, [](float t) { static const float m[] = { 1047, 1319, 1568 }; int n = std::min(2, (int)(t * 10)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.3f, 1.2f); });
        CreaSuono("ca_chiave", 0.7f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 1319 }; int n = std::min(4, (int)(t * 8)); return 0.22f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.7f, 1.1f); });
        CreaSuono("ca_spacca", 0.35f, [](float t) { return 0.32f * Rumore() * Inviluppo(t, 0, 0.35f, 2) + 0.2f * Onda(1, (700 - 500 * t) * t) * Inviluppo(t, 0, 0.2f, 1.5f); });
        CreaSuono("ca_fiamma", 0.6f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.25f; return 0.3f * y * Inviluppo(t, 0.05f, 0.6f, 1.2f); });
        CreaSuono("ca_orso", 0.5f, [](float t) { return 0.35f * Onda(0, (80 + 20 * std::sin(t * 40)) * t) * Inviluppo(t, 0, 0.5f, 1.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Cantiere - Tema", 140, 8, "C5:1 E5:1 G5:1 E5:1 A5:2 G5:2 F5:1 A5:1 C6:1 A5:1 G5:2 E5:2 D5:1 F5:1 A5:1 F5:1 G5:1 B5:1 D6:1 B5:1 C6:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 C5:1 A4:1", "C2:1 G2:1 C3:1 G2:1 F2:1 C3:1 F2:1 C3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Cantiere - Le travi", 156, 8, "E5:1 E5:1 G5:1 E5:1 D5:1 C5:1 D5:2 E5:1 G5:1 A5:1 G5:1 E5:2 C5:2 F5:1 A5:1 C6:1 A5:1 G5:1 E5:1 D5:1 E5:1 C5:4",
                    "C4:1 G4:1 E4:1 G4:1 A3:1 E4:1 C4:1 E4:1", "C2:1 C3:1 G2:1 C3:1 A1:1 A2:1 E2:1 A2:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Cantiere - Il vento", 128, 8, "A4:1 C5:1 E5:1 A5:2 G5:1 E5:1 F5:2 D5:2 E5:1 C5:1 A4:2 B4:1 D5:1 F5:1 E5:1 D5:1 B4:1 C5:1 A4:1 E5:4",
                    "A3:2 E4:2 D4:2 F4:2 A3:2 C4:2 E3:2 G#3:2", "A1:1 E2:1 A2:1 E2:1 D2:1 A2:1 E2:1 B1:1", "K.h.S.h.K.h.S.hh"),
            Componi("Cantiere - In cima", 170, 8, "G5:1 B5:1 D6:1 B5:1 C6:1 A5:1 F#5:1 A5:1 G5:1 B5:1 D6:1 G6:1 F#6:2 D6:2 E6:1 C6:1 A5:1 C6:1 B5:1 G5:1 A5:1 F#5:1 G5:4",
                    "G4:1 B4:1 D5:1 B4:1 C4:1 E4:1 D4:1 F#4:1", "G2:1 G3:1 D2:1 D3:1 C2:1 C3:1 D2:1 D3:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    int T = 6;                                  // travi
    std::vector<int> dirT;                      // verso della discesa di ogni trave (+1 destra, -1 sinistra)
    std::vector<float> xa, xb;                  // estremi di ogni trave
    std::vector<Scala> scale;
    std::vector<Tubo> tubi;
    std::vector<Scintilla> scintille;
    std::vector<Chiave> chiavi;
    float hT = 150, y0 = 1030, inclin = 34;
    // Rita
    int trave = 0; float ex = 0, ey = 0;        // ey = altezza sopra la trave (salto, >0 in aria)
    float vy = 0; bool inAria = false; float vxSalto = 0;
    int scalaE = -1; float st = 0;              // sulla scala (st 0 basso .. 1 alto)
    int vista = 1; float passoT = 0, tChiave = 0;
    float tLancio = 1.5f, tempoRimasto = 90, tOrso = 0;
    float xPiatt = 960;                         // la piattaforma di Micio sopra l'ultima trave
    bool arrivata = false;
    Texture2D tCorsa[8]{}, tFermo{}, tSaltoT{}, tSale[2]{}, tColpo[2]{}, tColpito{}, tFesta{};
    Texture2D tOrsoT[2]{}, tTubo[6]{}, tScint[2]{}, tBidone{}, tMicio{}, tChiaveT{};
    std::string firma;

    // ---------------- grafica ----------------
    Persona Rita(bool martello) const {
        Persona p;
        p.cappello = "lavoro"; p.coloreCappello = Esa(ColoreDi(Gen(), "casco", Hex(0xf2c12e)));
        p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0x3ad0a0))); p.salopette = Esa(ColoreDi(Gen(), "salopette", Hex(0xffab45)));
        p.stileCapelli = 1; p.capelli = "#c0602a"; p.ciglia = true; p.occhi = "#2a8a3a"; p.scarpe = "#7a4a2a";
        if (martello) p.oggetto = "martello";
        return p;
    }
    static void DipingiOrso(K& c, int fo) {
        std::string pel = "#8a5a32";
        Ovale(c, 128, 244, 90, 10, "rgba(0,0,0,0.3)", 0, false);
        float b = fo ? -26.0f : 0.0f;   // braccia alzate (si batte il petto) o giu'
        Ovale(c, 84, 226, 30, 16, sh(pel, -0.2f)); Ovale(c, 172, 226, 30, 16, sh(pel, -0.2f));
        Ovale(c, 128, 168, 76, 72, pel);
        Ovale(c, 128, 178, 46, 46, "#d8b088");
        // gilet da cantiere arancione
        c.beginPath(); c.moveTo(62, 130); c.quadraticCurveTo(70, 220, 92, 232); c.lineTo(100, 140); c.closePath(); c.fillStyle(V("#ff8a2a")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
        c.beginPath(); c.moveTo(194, 130); c.quadraticCurveTo(186, 220, 164, 232); c.lineTo(156, 140); c.closePath(); c.fillStyle(V("#ff8a2a")); c.fill(); c.stroke();
        Linea(c, 70, 186, 96, 186, 6, "#f0f0f0"); Linea(c, 160, 186, 186, 186, 6, "#f0f0f0");
        Arto(c, 66, 140, 40, 120 + b * 2, 30, pel); Arto(c, 190, 140, 216, 120 + b * 2, 30, pel);
        Tondo(c, 40, 116 + b * 2, 20, sh(pel, -0.15f)); Tondo(c, 216, 116 + b * 2, 20, sh(pel, -0.15f));
        // testa
        Tondo(c, 82, 50, 20, pel); Tondo(c, 174, 50, 20, pel); Tondo(c, 82, 50, 10, "#d8a078", false); Tondo(c, 174, 50, 10, "#d8a078", false);
        Ovale(c, 128, 84, 58, 50, pel);
        Ovale(c, 128, 104, 30, 22, "#d8b088");
        Tondo(c, 128, 94, 9, "#2a1a1a");
        Occhi(c, 128, 72, 24, 9, 0, 0.3f, "#3a2a1a");
        Sopracciglia(c, 128, 58, 24, 18, 0.35f, "#3a2210");
        Bocca(c, 128, 114, 22, 2);
        Lucido(c, 96, 140, 18, 10, -0.5f, 0.3f);
    }
    static void DipingiTubo(K& c, const std::string& col, bool rotto) {
        if (rotto) {
            for (int i = 0; i < 5; i++) { float a = i * 1.26f; Poli(c, { 64 + std::cos(a) * 10, 64 + std::sin(a) * 10, 64 + std::cos(a + 0.4f) * 50, 64 + std::sin(a + 0.4f) * 50, 64 + std::cos(a + 0.9f) * 46, 64 + std::sin(a + 0.9f) * 46 }, col); }
            return;
        }
        c.beginPath(); c.arc(64, 64, 54, 0, TAU); c.closePath();
        c.fillStyle(rg(48, 46, 4, 60, { sh(col, 0.45f), col, sh(col, -0.4f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
        Tondo(c, 64, 64, 34, sh(col, -0.25f));
        Tondo(c, 64, 64, 22, "#1e1e26");
        for (int i = 0; i < 6; i++) { float a = i * TAU / 6; Tondo(c, 64 + std::cos(a) * 44, 64 + std::sin(a) * 44, 4, sh(col, -0.5f), false); }
        Lucido(c, 44, 36, 14, 7, -0.7f, 0.5f);
    }
    static void DipingiScintilla(K& c, int fo) {
        Alone(c, 64, 64, 60, "#ffb030", 0.6f);
        float s = fo ? 1.1f : 0.95f;
        c.beginPath(); c.moveTo(64, 10 * s); c.quadraticCurveTo(100, 50, 96, 80); c.quadraticCurveTo(90, 112, 64, 112); c.quadraticCurveTo(36, 112, 32, 80); c.quadraticCurveTo(30, 50, 64, 10 * s); c.closePath();
        c.fillStyle(rg(64, 80, 4, 50, { "#fff8c0", "#ffd040", "#ff6a1a" })); c.fill(); c.strokeStyle(V("#b8300a")); c.lineWidth(4); c.stroke();
        Occhi(c, 64, 78, 14, 7, 0, 0, "#3a1a0a");
        Bocca(c, 64, 96, 12, 1);
    }
    void PreparaGrafica() override {
        std::string f = Esa(ColoreDi(Gen(), "maglia", Hex(0x3ad0a0))) + Esa(ColoreDi(Gen(), "salopette", Hex(0xffab45))) + Esa(ColoreDi(Gen(), "casco", Hex(0xf2c12e)));
        int nt = NumTipi();
        for (int k = 0; k < std::min(nt, 6); k++) f += Esa(ColoreDi(Elem("tubi", k), "colore", Hex(0xa8b0c0)));
        if (f == firma && tChiaveT.id) return;
        firma = f;
        Persona p = Rita(false), pm = Rita(true);
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
        Libera(tSaltoT); tSaltoT = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 2, 0.5f); });
        for (int i = 0; i < 2; i++) { Libera(tSale[i]); tSale[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 5, i * 0.5f); }); }
        for (int i = 0; i < 2; i++) { Libera(tColpo[i]); tColpo[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, pm, 6, i * 0.5f); }); }
        Libera(tColpito); tColpito = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 4, 0.5f); });
        for (int i = 0; i < 2; i++) { Libera(tOrsoT[i]); tOrsoT[i] = Dipinto(256, 256, [&](K& c) { DipingiOrso(c, i); }); }
        for (int k = 0; k < 6; k++) {
            std::string col = k < nt ? Esa(ColoreDi(Elem("tubi", k), "colore", Hex(0xa8b0c0))) : std::string("#a8b0c0");
            Libera(tTubo[k]); tTubo[k] = Dipinto(128, 128, [&](K& c) { DipingiTubo(c, col, false); });
        }
        for (int i = 0; i < 2; i++) { Libera(tScint[i]); tScint[i] = Dipinto(128, 128, [&](K& c) { DipingiScintilla(c, i); }); }
        Libera(tBidone); tBidone = Dipinto(128, 160, [&](K& c) {
            Rett(c, 20, 40, 88, 112, 10, "#3a5ab0");
            for (int i = 0; i < 2; i++) Rett(c, 16, 64.0f + i * 44, 96, 10, 4, "#2a3a80");
            Rett(c, 34, 80, 60, 26, 4, "#f0f0f0"); Linea(c, 44, 93, 84, 93, 4, "#d8342a");
            Lucido(c, 40, 70, 8, 30, 0, 0.35f);
        });
        Libera(tMicio); tMicio = Dipinto(128, 128, [&](K& c) {
            Ovale(c, 64, 120, 34, 6, "rgba(0,0,0,0.3)", 0, false);
            Curva(c, 88, 100, 120, 80, 108, 50, 10, "#f0a050");
            Ovale(c, 64, 96, 30, 24, "#f0a050");
            Poli(c, { 36, 50, 40, 14, 60, 40 }, "#f0a050"); Poli(c, { 92, 50, 88, 14, 68, 40 }, "#f0a050");
            Tondo(c, 64, 58, 30, "#f0a050");
            Linea(c, 50, 36, 54, 48, 4, "#c0702a"); Linea(c, 64, 32, 64, 46, 4, "#c0702a"); Linea(c, 78, 36, 74, 48, 4, "#c0702a");
            Occhi(c, 64, 58, 13, 7, 0, 0, "#3ab04a");
            Tondo(c, 64, 70, 4, "#e85a7a", false);
            Linea(c, 30, 66, 48, 70, 2, OL); Linea(c, 98, 66, 80, 70, 2, OL);
        });
        Libera(tChiaveT); tChiaveT = Dipinto(128, 128, [&](K& c) {
            Alone(c, 64, 64, 60, "#ffe060", 0.4f);
            Arto(c, 30, 98, 82, 46, 16, "#b8c0d0");
            c.beginPath(); c.arc(90, 38, 24, 0, TAU); c.closePath(); c.fillStyle(V("#b8c0d0")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            Poli(c, { 90, 38, 120, 20, 118, 46 }, "#1e1e26", false);
            Tondo(c, 30, 98, 12, "#d8342a");
            Lucido(c, 60, 66, 10, 4, -0.8f, 0.5f);
        });
    }

    // ---------------- livello ----------------
    int NumTipi() const { return cfg.contains("tubi") && cfg["tubi"].is_array() && !cfg["tubi"].empty() ? (int)cfg["tubi"].size() : 1; }
    // altezza (y dello schermo) della trave j alla x
    float YT(int j, float x) const {
        float base = y0 - j * hT;
        if (j == 0) return base - (x - 960) / 1600.0f * inclin * 0.3f * dirT[0];
        return base + dirT[j] * (x - 960) / 1600.0f * inclin;
    }
    bool SuTrave(int j, float x) const { return x >= xa[j] - 2 && x <= xb[j] + 2; }
    void IniziaLivello() override {
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 41 : seme * 7919 + (uint64_t)livello * 131 + 29);
        T = std::max(4, std::min(7, IntDi(Liv(), "travi", 6)));
        y0 = 1040; hT = (y0 - (HUD + 260)) / (T - 1);
        inclin = std::min(40.0f, hT * 0.24f);
        dirT.assign(T, 1); xa.assign(T, 150); xb.assign(T, 1770);
        for (int j = T - 1; j >= 1; j--) dirT[j] = ((T - 1 - j) % 2 == 0) ? 1 : -1;
        dirT[0] = -dirT[1];   // in fondo i tubi rotolano verso il bidone (dall'altra parte di dove arrivano)
        for (int j = 1; j < T; j++) { if (dirT[j] > 0) xb[j] = 1630; else xa[j] = 290; }
        xa[T - 1] = 150; xb[T - 1] = 1630;   // in cima l'orso a sinistra
        // scale fra le travi (nella parte comune)
        scale.clear();
        int ns = std::max(1, std::min(4, IntDi(Liv(), "scale", 2)));
        for (int j = 0; j < T - 1; j++) {
            float a = std::max(xa[j], xa[j + 1]) + 70, b = std::min(xb[j], xb[j + 1]) - 70;
            std::vector<float> prese;
            for (int t = 0; (int)prese.size() < ns && t < 200; t++) {
                float x = a + r.F() * (b - a);
                if (j == T - 2 && x < 420) continue;   // non sotto l'orso
                if (j == 0 && std::fabs(x - (dirT[0] < 0 ? xa[0] : xb[0])) < 220) continue;   // non sopra il bidone
                bool ok = true; for (float q : prese) if (std::fabs(q - x) < 220) ok = false;
                if (ok) prese.push_back(x);
            }
            for (float x : prese) scale.push_back({ j, x });
        }
        xPiatt = 900 + r.F() * 300;
        // chiavi inglesi
        chiavi.clear();
        int nk = std::max(0, std::min(4, IntDi(Liv(), "chiavi", 2)));
        for (int k = 0; k < nk; k++) {
            int j = 1 + (k * 2 + r.I(0, 1)) % std::max(1, T - 2);
            chiavi.push_back({ j, xa[j] + 120 + r.F() * (xb[j] - xa[j] - 240) });
        }
        tempoRimasto = NumDi(Liv(), "tempo", 90);
        arrivata = false;
        Rinasci();
    }
    void Rinasci() override {
        trave = 0; ex = dirT[0] < 0 ? xb[0] - 90 : xa[0] + 90; ey = 0; vy = 0; inAria = false; scalaE = -1; vista = dirT[0] < 0 ? -1 : 1;
        tubi.clear(); scintille.clear(); tChiave = 0; tLancio = 1.6f; tOrso = 0;
        for (auto& c : chiavi) c.presa = false;
    }

    // ---------------- gioco ----------------
    Vector2 PosEroe() const {
        if (scalaE >= 0) { const Scala& s = scale[scalaE]; float a = YT(s.giu, s.x), b = YT(s.giu + 1, s.x); return { s.x, a + (b - a) * st }; }
        return { ex, YT(trave, ex) - ey };
    }
    int ScalaVicina(int j, float x, bool sopra) const {   // sopra = la scala che sale da j, altrimenti quella che scende
        int best = -1; float bd = 24;
        for (size_t i = 0; i < scale.size(); i++) {
            if ((sopra ? scale[i].giu : scale[i].giu + 1) != j) continue;
            float d = std::fabs(scale[i].x - x);
            if (d < bd) { bd = d; best = (int)i; }
        }
        return best;
    }
    float AltEroe() const { return std::min(hT * 0.78f, 128.0f); }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 250) * (0.92f + 0.08f * vel);
        tempoRimasto -= dt;
        if (tempoRimasto <= 0) { tempoRimasto = 0; Scritta2("TEMPO SCADUTO!", { 960, 500 }, Hex(0xff7a5a), 48, 1.6f); Perdi(); return; }
        tChiave = std::max(0.0f, tChiave - dt);
        tOrso = std::max(0.0f, tOrso - dt);
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        bool su = p.y < -0.5f, giu = p.y > 0.5f;
        // ---- Rita ----
        if (scalaE >= 0) {
            float lun = std::max(40.0f, YT(scale[scalaE].giu, scale[scalaE].x) - YT(scale[scalaE].giu + 1, scale[scalaE].x));
            if (su) st += ve * 0.55f * dt / lun;
            if (giu) st -= ve * 0.55f * dt / lun;
            if (st >= 1) { trave = scale[scalaE].giu + 1; ex = scale[scalaE].x; scalaE = -1; ey = 0; }
            else if (st <= 0) { trave = scale[scalaE].giu; ex = scale[scalaE].x; scalaE = -1; ey = 0; }
        } else if (inAria) {
            ex = std::max(xa[trave] + 10, std::min(xb[trave] - 10, ex + vxSalto * dt));
            vy -= 1500 * dt; ey += vy * dt;
            if (ey <= 0) { ey = 0; inAria = false; }
        } else {
            if (dir) {
                vista = dir; ex = std::max(xa[trave] + 10, std::min(xb[trave] - 10, ex + dir * ve * dt));
                passoT += dt; if (passoT > 0.28f) { passoT = 0; Suona("ca_passo"); }
            }
            if (tChiave <= 0) {
                int s = su ? ScalaVicina(trave, ex, true) : giu ? ScalaVicina(trave, ex, false) : -1;
                if (s >= 0) { scalaE = s; st = su ? 0.0f : 1.0f; ex = scale[s].x; }
            }
            if (p.fuocoP && scalaE < 0) {
                inAria = true; vy = NumDi(Gen(), "salto", 560); vxSalto = dir * ve; ey = 0.01f; Suona("ca_salto");
                for (auto& t : tubi) t.saltato = false;
            }
        }
        for (auto& c : chiavi)
            if (!c.presa && scalaE < 0 && c.trave == trave && std::fabs(c.x - ex) < 34 && ey < 120) {
                c.presa = true; tChiave = NumDi(Gen(), "durataChiave", 8); Suona("ca_chiave");
                Scritta2("CHIAVE INGLESE!", { ex, YT(trave, ex) - 160 }, Hex(0xffe066), 36, 1.0f);
            }
        // arrivata in cima: la piattaforma di Micio
        if (scalaE < 0 && trave == T - 1 && std::fabs(ex - xPiatt) < 60 && !inAria) {
            int extra = (int)tempoRimasto * 10;
            if (extra > 0) Punti(extra, { xPiatt, YT(T - 1, xPiatt) - 200 }, Hex(0x9ae86a), 44);
            Suona("ca_orso");
            Completa(); return;
        }
        // ---- l'orso lancia i tubi ----
        tLancio -= dt;
        if (tLancio <= 0) {
            float base = NumDi(Liv(), "lancio", 2.5f);
            tLancio = base * (0.75f + caso.F() * 0.5f) / (0.85f + 0.3f * regista.sfida);
            if (tubi.size() < 14) {
                Tubo t; t.tipo = ScegliTipo(); t.trave = T - 1; t.x = xa[T - 1] + 170; t.dir = 1;
                tubi.push_back(t); tOrso = 0.5f; Suona("ca_tubo");
            }
        }
        Vector2 pe = PosEroe();
        float hE = AltEroe();
        float vt = NumDi(Liv(), "velTubi", 200) * vel;
        int maxSc = std::max(0, std::min(8, IntDi(Liv(), "scintille", 2)));
        for (auto& t : tubi) {
            int comp = IntDi(Elem("tubi", t.tipo), "comportamento", 0);
            float v = vt * (comp == 2 ? 1.45f : 1.0f);
            if (t.scala >= 0) {
                const Scala& s = scale[t.scala];
                float lun = std::max(40.0f, YT(s.giu, s.x) - YT(s.giu + 1, s.x));
                t.t -= v * 0.7f * dt / lun;
                t.x = s.x; t.y = YT(s.giu + 1, s.x) + (YT(s.giu, s.x) - YT(s.giu + 1, s.x)) * (1 - t.t);
                if (t.t <= 0) { t.trave = s.giu; t.scala = -1; t.dir = dirT[t.trave]; t.y = YT(t.trave, t.x); t.ultimaScala = -1; }
            } else if (t.cade) {
                t.vy += 1800 * dt; t.y += t.vy * dt; t.x += t.dir * v * 0.3f * dt;
                float yd = YT(t.trave, t.x);
                if (t.y >= yd) { t.y = yd; t.cade = false; t.vy = 0; t.dir = dirT[t.trave]; Scuoti(0.12f); }
            } else {
                float prima = t.x;
                t.x += t.dir * v * dt; t.giro += t.dir * v * dt / 30;
                t.y = YT(t.trave, t.x);
                // una scala che scende da questa trave?
                if (t.trave > 0)
                    for (size_t i = 0; i < scale.size(); i++) {
                        const Scala& s = scale[i];
                        if (s.giu + 1 != t.trave || (int)i == t.ultimaScala) continue;
                        if ((prima - s.x) * (t.x - s.x) > 0) continue;
                        t.ultimaScala = (int)i;
                        float pr = IntDi(Liv(), "scendeScala", 25) / 100.0f;
                        if (comp == 1) pr = 1;
                        else if (pe.y > t.y + 20 && std::fabs(pe.x - s.x) < 300) pr += 0.15f * regista.sfida;   // furbo: scende verso Rita
                        if (caso.P(pr)) { t.scala = (int)i; t.t = 1; t.x = s.x; break; }
                    }
                if (t.scala < 0 && (t.x > xb[t.trave] || t.x < xa[t.trave])) {
                    if (t.trave == 0) {   // nel bidone
                        t.trave = -1;
                        if ((int)scintille.size() < maxSc) {
                            Scintilla s; s.trave = 0; s.x = dirT[0] < 0 ? xa[0] + 70 : xb[0] - 70; s.dir = -dirT[0];
                            scintille.push_back(s); Suona("ca_fiamma");
                        }
                        part.Esplosione({ dirT[0] < 0 ? xa[0] + 20 : xb[0] - 20, YT(0, dirT[0] < 0 ? xa[0] : xb[0]) - 120 }, Hex(0xffa030), 20, 260, 7, 0.6f);
                    } else { t.trave--; t.cade = true; t.vy = 0; }
                }
            }
            if (t.trave < 0) continue;
            // contro Rita
            Vector2 q = { t.x, t.y - 26 };
            if (tChiave > 0 && scalaE < 0 && std::fabs(q.x - (pe.x + vista * 50)) < 60 && std::fabs(q.y - (pe.y - hE * 0.4f)) < hE * 0.6f) {
                t.trave = -1; Suona("ca_spacca");
                Punti(IntDi(Gen(), "puntiChiave", 300), q, Hex(0xffe066), 38); part.Esplosione(q, ColoreDi(Elem("tubi", t.tipo), "colore", Hex(0xa8b0c0)), 22, 300, 7, 0.6f);
                regista.Bersaglio(); continue;
            }
            bool tocca = std::fabs(q.x - pe.x) < 40 && q.y - 24 < pe.y && q.y + 24 > pe.y - hE * 0.85f;
            if (tocca) { part.Esplosione(pe, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
            // saltato
            if (inAria && !t.saltato && !t.cade && t.scala < 0 && t.trave == trave && std::fabs(q.x - pe.x) < 22 && pe.y < q.y - 20) {
                t.saltato = true; Suona("ca_saltato"); Punti(IntDi(Gen(), "puntiSalto", 100), { pe.x, pe.y - hE - 20 }, Hex(0x9ad8ff), 34);
                regista.Bersaglio();
            }
        }
        tubi.erase(std::remove_if(tubi.begin(), tubi.end(), [](const Tubo& t) { return t.trave < 0; }), tubi.end());
        // ---- scintille ----
        int travE = scalaE >= 0 ? scale[scalaE].giu : trave;
        for (auto& s : scintille) {
            if (s.nasce > 0) { s.nasce -= dt; continue; }
            float v = vt * 0.42f * (0.85f + 0.3f * regista.sfida);
            if (s.scala >= 0) {
                const Scala& sc = scale[s.scala];
                float lun = std::max(40.0f, YT(sc.giu, sc.x) - YT(sc.giu + 1, sc.x));
                s.t += s.su * v * 0.6f * dt / lun;
                if (s.t >= 1) { s.trave = sc.giu + 1; s.x = sc.x; s.scala = -1; s.pensa = 0.6f; }
                else if (s.t <= 0) { s.trave = sc.giu; s.x = sc.x; s.scala = -1; s.pensa = 0.6f; }
            } else {
                s.pensa -= dt;
                if (s.trave == travE && caso.P(dt * 1.5f)) s.dir = pe.x > s.x ? 1 : -1;
                float nx = s.x + s.dir * v * dt;
                if (nx < xa[s.trave] + 20 || nx > xb[s.trave] - 20) s.dir = -s.dir;
                else s.x = nx;
                if (s.pensa <= 0) {
                    bool sale = travE > s.trave || (travE == s.trave ? false : false);
                    int k = sale ? ScalaVicina(s.trave, s.x, true) : (travE < s.trave ? ScalaVicina(s.trave, s.x, false) : -1);
                    if (k < 0 && caso.P(0.02f)) k = ScalaVicina(s.trave, s.x, caso.P(0.5f));
                    if (k >= 0 && (scale[k].giu == s.trave || scale[k].giu + 1 == s.trave)) {
                        s.scala = k; s.su = scale[k].giu == s.trave ? 1 : -1; s.t = s.su > 0 ? 0.0f : 1.0f; s.x = scale[k].x;
                    }
                }
            }
            Vector2 q = PosScint(s);
            if (tChiave > 0 && scalaE < 0 && std::fabs(q.x - (pe.x + vista * 50)) < 60 && std::fabs(q.y - (pe.y - hE * 0.4f)) < hE * 0.6f) {
                s.nasce = -99; Suona("ca_spacca"); Punti(IntDi(Gen(), "puntiChiave", 300) * 2, q, Hex(0xffe066), 38);
                part.Esplosione(q, Hex(0xffb030), 24, 300, 7, 0.6f); regista.Bersaglio(); continue;
            }
            if (std::fabs(q.x - pe.x) < 38 && q.y > pe.y - hE * 0.85f && q.y - 30 < pe.y) { part.Esplosione(pe, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        scintille.erase(std::remove_if(scintille.begin(), scintille.end(), [](const Scintilla& s) { return s.nasce < -50; }), scintille.end());
        regista.Osserva(dt, pe.x / 1920, pe.y / 1080, p.fuoco);
    }
    int ScegliTipo() {
        int n = NumTipi(); float tot = 0;
        for (int k = 0; k < n; k++) tot += std::max(0.0f, NumDi(Elem("tubi", k), "frequenza", 10));
        if (tot <= 0) return 0;
        float r = caso.F() * tot;
        for (int k = 0; k < n; k++) { r -= std::max(0.0f, NumDi(Elem("tubi", k), "frequenza", 10)); if (r <= 0) return k; }
        return 0;
    }
    Vector2 PosScint(const Scintilla& s) const {
        if (s.scala >= 0) { const Scala& sc = scale[s.scala]; float a = YT(sc.giu, sc.x), b = YT(sc.giu + 1, sc.x); return { sc.x, a + (b - a) * s.t - 30 }; }
        return { s.x, YT(s.trave, s.x) - 30 };
    }
    void StatoExtra(json& j) const override { j["tempoRimasto"] = tempoRimasto; }
    void RipristinaExtra(const json& j) override { tempoRimasto = j.value("tempoRimasto", tempoRimasto); }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        Vector2 pe = PosEroe();
        if (scalaE >= 0) {
            // sale; se un tubo sta per scendere sulla stessa scala, torna giu'
            bool pericolo = false;
            for (auto& t : tubi) if (t.scala == scalaE) pericolo = true;
            for (auto& s : scintille) if (s.scala == scalaE && s.nasce <= 0) pericolo = true;
            p.y = pericolo && st < 0.5f ? 1.0f : -1.0f;
            return p;
        }
        if (inAria) return p;
        float vt = NumDi(Liv(), "velTubi", 200) * Velocita(), ve = NumDi(Gen(), "velocitaEroe", 250);
        // un tubo che arriva sulla stessa trave: salta andandogli incontro
        for (auto& t : tubi) {
            if (t.scala >= 0 || t.cade || t.trave != trave) continue;
            int comp = IntDi(Elem("tubi", t.tipo), "comportamento", 0);
            float v = vt * (comp == 2 ? 1.45f : 1.0f);
            float d = (pe.x - t.x) * t.dir;
            if (d <= -30) continue;
            float chiude = v + ve;
            if (d < chiude * 0.36f) { p.fuoco = p.fuocoP = true; p.x = (float)-t.dir; if (pe.x + p.x * 60 < xa[trave] + 20 || pe.x + p.x * 60 > xb[trave] - 20) p.x = 0; return p; }
        }
        for (auto& s : scintille) {
            if (s.scala >= 0 || s.trave != trave || s.nasce > 0) continue;
            if (std::fabs(s.x - pe.x) < 110 && tChiave <= 0) { p.fuoco = p.fuocoP = true; p.x = s.x > pe.x ? 1.0f : -1.0f; return p; }
        }
        // un tubo che scende da una scala proprio qui: spostati dalla parte da cui non rotolera'
        for (auto& t : tubi) {
            if (t.scala < 0 || scale[t.scala].giu != trave) continue;
            float lx = scale[t.scala].x;
            float rel = (pe.x - lx) * dirT[trave];
            if (rel > -70 && rel < 140) { p.x = (float)-dirT[trave]; if ((pe.x + p.x * 40 < xa[trave] + 20) || (pe.x + p.x * 40 > xb[trave] - 20)) p.x = 0; return p; }
        }
        float meta;
        if (trave == T - 1) meta = xPiatt;
        else {
            int best = -1; float bd = 1e9f;
            for (size_t i = 0; i < scale.size(); i++) if (scale[i].giu == trave) {
                float d = std::fabs(scale[i].x - pe.x);
                // evita una scala con un tubo sopra che sta per scendere
                for (auto& t : tubi) if (t.scala == (int)i) d += 600;
                if (d < bd) { bd = d; best = (int)i; }
            }
            if (best < 0) return p;
            meta = scale[best].x;
            if (std::fabs(meta - pe.x) < 10 && tChiave <= 0) {
                // aspetta se un tubo sulla trave di sopra sta passando sopra la scala
                for (auto& t : tubi) if (t.trave == trave + 1 && t.scala < 0 && (meta - t.x) * t.dir > -40 && (meta - t.x) * t.dir < 260) { p.x = (float)-dirT[trave]; return p; }
                p.y = -1; return p;
            }
        }
        // chiave inglese vicina sulla stessa trave
        for (auto& c : chiavi) if (!c.presa && c.trave == trave && std::fabs(c.x - pe.x) < 260) meta = c.x;
        if (std::fabs(meta - pe.x) > 6) p.x = meta > pe.x ? 1.0f : -1.0f;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x8ac8f0));
        Color trv = ColoreDi(Liv(), "colore", Hex(0xd8443a));
        if (!SfondoProprio()) {
            Color basso = { (unsigned char)std::min(255, cielo.r + 50), (unsigned char)std::min(255, cielo.g + 40), (unsigned char)std::min(255, cielo.b + 20), 255 };
            DrawRectangleGradientV(0, 0, 1920, 1080, cielo, basso);
            // citta' lontana
            Caso r; r.Semina(77 + livello);
            for (int i = 0; i < 26; i++) {
                float w = 50 + r.F() * 70, h = 120 + r.F() * 360, x = i * 76.0f - 20;
                Color c = { (unsigned char)(cielo.r * 0.55f), (unsigned char)(cielo.g * 0.6f), (unsigned char)(cielo.b * 0.72f), 255 };
                DrawRectangleRec({ x, 1080 - h, w, h }, c);
                for (int k = 0; k < (int)(h / 40); k++) if (r.P(0.4f)) DrawRectangleRec({ x + 10 + (k % 2) * 22, 1080 - h + 16 + k * 36, 12, 16 }, Hex(0xfff0a0, 120));
            }
            // gru sullo sfondo
            DrawRectangleRec({ 1800, HUD + 40, 26, 1000 }, Hex(0xe8b03a, 140));
            DrawRectangleRec({ 1500, HUD + 40, 400, 18 }, Hex(0xe8b03a, 140));
            // vento
            for (int i = 0; i < 6; i++) { float x = std::fmod(tempo * (160 + i * 30) + i * 400, 2200.0f) - 140; float y = HUD + 120 + i * 140; DrawLineEx({ x, y }, { x + 90, y - 4 }, 3, Hex(0xffffff, 90)); }
        }
        // scale
        for (auto& s : scale) {
            float a = YT(s.giu, s.x), b = YT(s.giu + 1, s.x);
            Color cs = Hex(0xf0e0c0);
            DrawRectangleRec({ s.x - 26, b, 7, a - b }, cs); DrawRectangleRec({ s.x + 19, b, 7, a - b }, cs);
            for (float y = b + 14; y < a - 4; y += 22) DrawRectangleRec({ s.x - 20, y, 40, 6 }, cs);
        }
        // travi a traliccio
        for (int j = 0; j < T; j++) {
            float x1 = xa[j], x2 = xb[j];
            Vector2 A = { x1, YT(j, x1) }, B = { x2, YT(j, x2) };
            float sp = 26;
            DrawTriangle(A, { B.x, B.y + sp }, B, trv); DrawTriangle(A, { A.x, A.y + sp }, { B.x, B.y + sp }, trv);
            Color sc = { (unsigned char)(trv.r * 0.6f), (unsigned char)(trv.g * 0.6f), (unsigned char)(trv.b * 0.6f), 255 };
            DrawLineEx(A, B, 5, sc); DrawLineEx({ A.x, A.y + sp }, { B.x, B.y + sp }, 5, sc);
            for (float x = x1; x < x2 - 30; x += 52) {
                float ya = YT(j, x), yb = YT(j, x + 26), yc = YT(j, x + 52);
                DrawLineEx({ x, ya + sp }, { x + 26, yb }, 4, sc); DrawLineEx({ x + 26, yb }, { x + 52, yc + sp }, 4, sc);
            }
            DrawLineEx({ A.x, A.y + 2 }, { B.x, B.y + 2 }, 3, Hex(0xffffff, 110));
        }
        // piattaforma di Micio in cima
        float yp = YT(T - 1, xPiatt) - hT * 0.95f;
        DrawRectangleRec({ xPiatt - 110, yp, 220, 22 }, trv);
        DrawRectangleLinesEx({ xPiatt - 110, yp, 220, 22 }, 4, Hex(0x5a1a1a));
        {
            float a = YT(T - 1, xPiatt), b = yp + 22;
            DrawRectangleRec({ xPiatt - 26, b, 7, a - b }, Hex(0xf0e0c0)); DrawRectangleRec({ xPiatt + 19, b, 7, a - b }, Hex(0xf0e0c0));
            for (float y = b + 14; y < a - 4; y += 22) DrawRectangleRec({ xPiatt - 20, y, 40, 6 }, Hex(0xf0e0c0));
        }
        arcade::Sprite(tMicio, xPiatt + 50, yp - 46 + std::sin(tempo * 5) * 3, 0.8f);
        if (((int)(tempo * 2)) % 2 == 0 && InGioco()) Scritta("AIUTO!", xPiatt + 50, yp - 120, 30, Hex(0xffffff), 0);
        // il bidone in fondo
        float xb0 = dirT[0] < 0 ? xa[0] + 40 : xb[0] - 40;
        arcade::Sprite(tBidone, xb0, YT(0, xb0) - 80, 0.9f);
        for (int i = 0; i < 4; i++) { float f = std::sin(tempo * 9 + i) * 8; DrawCircleV({ xb0 - 24 + i * 16, YT(0, xb0) - 150 - std::fabs(f) }, 12 + f * 0.4f, Hex(i % 2 ? 0xffd040 : 0xff7a1a, 220)); }
        Bagliore(xb0, YT(0, xb0) - 150, 70, Hex(0xff9a30, 140));
        // l'orso Brontolo
        float xo = xa[T - 1] + 80;
        float so = std::min(0.8f, hT * 1.05f / 256.0f);
        arcade::Sprite(tOrsoT[tOrso > 0 || ((int)(tempo * 1.5f)) % 4 == 0 ? 1 : 0], xo, YT(T - 1, xo) - 120 * so, so);
        // chiavi inglesi
        for (auto& c : chiavi) if (!c.presa) arcade::Sprite(tChiaveT, c.x, YT(c.trave, c.x) - 52 + std::sin(tempo * 4 + c.x) * 5, 0.55f);
        // tubi
        for (auto& t : tubi) {
            int k = std::min(5, t.tipo);
            if (!DisegnaGrafica(Elem("tubi", t.tipo), { t.x, t.y - 26 }, 52, "corsa|fermo", tempo, t.dir < 0))
                arcade::Sprite(tTubo[k], t.x, t.y - 26, 0.42f, t.scala >= 0 ? 0 : t.giro * 57.3f);
        }
        // scintille
        for (size_t i = 0; i < scintille.size(); i++) {
            const Scintilla& s = scintille[i];
            Vector2 q = PosScint(s);
            float a = s.nasce > 0 ? 1 - s.nasce / 0.6f : 1;
            arcade::Sprite(tScint[((int)(tempo * 10) + (int)i) % 2], q.x, q.y, 0.5f * a);
        }
        // Rita
        Vector2 pe = PosEroe();
        float hE = AltEroe(), sc = hE / 236.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : scalaE >= 0 ? "sale" : inAria ? "salto" : tChiave > 0 ? "attacco" : "corsa|fermo";
        if (!EroeProprio({ pe.x, pe.y - hE * 0.5f }, hE, an, vista < 0)) {
            Texture2D tx;
            if (InMorte()) tx = tColpito;
            else if (InFesta()) tx = tFesta;
            else if (scalaE >= 0) tx = tSale[((int)(st * 8)) % 2];
            else if (tChiave > 0) tx = tColpo[((int)(tempo * 6)) % 2];
            else if (inAria) tx = tSaltoT;
            else if (std::fabs(PadUltimo()) > 0) tx = tCorsa[((int)(tempo * 12)) % 8];
            else tx = tFermo;
            arcade::Sprite(tx, pe.x, pe.y - 118 * sc, sc, 0, WHITE, vista < 0);
            if (tChiave > 0 && tChiave < 2 && ((int)(tempo * 8)) % 2) Bagliore(pe.x, pe.y - hE * 0.5f, hE * 0.6f, Hex(0xffe060, 120));
        }
    }
    float padX = 0;
    float PadUltimo() const { return padX; }
    void Aggiorna(float dt, const Pad& p) override { padX = p.x; Sala::Aggiorna(dt, p); }
    void HudExtra() override {
        Color c = tempoRimasto < 15 && ((int)(tempo * 3)) % 2 ? Hex(0xff5a4a) : Hex(0x9ae86a);
        Scritta("BONUS " + std::to_string((int)tempoRimasto * 10), 520, 46, 30, c, -1);
        if (tChiave > 0) Scritta("CHIAVE " + std::to_string((int)std::ceil(tChiave)), 1300, 46, 28, Hex(0xffe066), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaCantiere() { return std::unique_ptr<GiocoArcade>(new Cantiere()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaCantiere() { return sala::CreaCantiere(); }
}  // namespace arcade
