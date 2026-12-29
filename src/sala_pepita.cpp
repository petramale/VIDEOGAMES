// CHEF PEPITA E LA TORRE DEL TRAMEZZINO - piani, scale e strati che cadono (genere dei panini da comporre, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// La cuoca Pepita prepara i tramezzini giganti: camminando sopra uno strato (pane, lattuga, formaggio,
// pomodoro, prosciutto) lo schiaccia pezzo per pezzo, e quando e' tutto schiacciato cade al piano di sotto
// (e fa cadere lo strato che trova). In fondo ci sono i piatti: si vince quando tutti i tramezzini sono pronti.
// I topi, gli scarafaggi e i ragni la inseguono su e giu' per le scale: una spolverata di farina li
// stordisce, e se uno strato cade loro addosso (o li porta giu' con se') sono punti.
#include "arcade_sala.h"
#include "ambiente.h"
#include "cose.h"
#include "materia.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Scala { float x; int f; };                    // dal piano f al piano f+1
struct Strato { int col, tipo, f; float y = 0, vy = 0; bool cade = false, nelPiatto = false; bool premuto[4] = { false, false, false, false }; int carico = 0; };
struct Nemico { int tipo = 0; int f = 0; float x = 0; int scala = -1; float t = 0; int dir = 1; float stordito = 0, attesa = 0; bool via = false; float pensa = 0; };
struct Bonus { float x; int f; float vita; int tipo; };

const char* NOMI_N[3] = { "Topo di dispensa", "Scarafaggio", "Ragno rosso" };
const char* COL_N[3] = { "#7a6450", "#4a7a3a", "#8a2a1e" };
const char* STRATI[6] = { "Pane sopra", "Lattuga", "Formaggio", "Pomodoro", "Prosciutto", "Pane sotto" };

class Pepita : public Sala {
public:
    const char* Nome() const override { return "pepita"; }
    std::string Titolo() const override { return "Chef Pepita e la Torre del Tramezzino"; }
    std::string NomeEroe() const override { return "Chef Pepita"; }
    const char* Missione() const override { return "Fai cadere tutti gli strati nei piatti!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce: cammina sui piani, su e giu' per le scale",
                 "Cammina sopra uno strato da un capo all'altro: cade al piano di sotto",
                 "Spazio / A / clic: spolverata di farina (stordisce i nemici davanti a te)",
                 "Fai cadere uno strato sui nemici, o portali giu' con lo strato: tanti punti!" };
    }
    json GeneralePredefinito() const override {
        return { { "grembiule", "#ffffff" }, { "maglia", "#e85a8a" }, { "velocitaEroe", 270 }, { "farina", 5 }, { "puntiStrato", 50 }, { "puntiSchiaccia", 500 },
                 { "stordito", 3.5 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("grembiule", "Colore del grembiule"), Cn("maglia", "Colore della maglia"), N("velocitaEroe", "Velocita' (pixel al secondo)", 100, 450, 5),
                             N("farina", "Spolverate di farina all'inizio", 0, 20, 1), N("puntiStrato", "Punti per uno strato caduto", 0, 2000, 10),
                             N("puntiSchiaccia", "Punti per un nemico schiacciato (poi raddoppiano)", 0, 5000, 10), N("stordito", "Secondi di nemico stordito", 0.5, 10, 0.5, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Prima Colazione", "Il Tramezzino del Fornaio", "La Merenda", "Il Pranzo Veloce", "Il Banchetto",
                                 "La Torre del Formaggio", "La Festa in Cucina", "La Cena di Gala", "Il Tramezzino Gigante", "Il Gran Concorso" };
        const char* pareti[10] = { "#3a5ab0", "#2a7a6a", "#8a3a6a", "#5a5a2a", "#3a3a8a", "#8a5a2a", "#2a6a3a", "#5a2a5a", "#2a4a6a", "#6a2a2a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "piani", 5 + (k >= 4 ? 1 : 0) }, { "panini", k < 2 ? 3 : 4 }, { "strati", std::min(5, 4 + k / 5) },
                          { "olive", 1 + k / 4 }, { "cetrioli", k < 1 ? 0 : 1 + k / 5 }, { "peperoncini", k < 3 ? 0 : 1 + k / 6 }, { "velNemici", 120 + 8 * k },
                          { "parete", pareti[k] }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta della cucina (0 = nuova ogni partita)", 0, 99999, 1), N("piani", "Piani", 4, 7, 1), N("panini", "Tramezzini", 2, 5, 1),
                             N("strati", "Strati per tramezzino", 3, 6, 1), N("olive", "Quanti del 1o nemico", 0, 6, 1), N("cetrioli", "Quanti del 2o nemico", 0, 6, 1),
                             N("peperoncini", "Quanti del 3o nemico", 0, 6, 1), N("velNemici", "Velocita' dei nemici", 40, 400, 5), Cn("parete", "Colore della parete") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true,
                                   "I nemici della cucina (i primi tre sono quelli contati nei livelli). Forma: topo, scarafaggio, ragno. "
                                   "Furbizia = quanto spesso scelgono la strada giusta per raggiungere Pepita.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), Sc("forma", "Forma", { "Topo di dispensa", "Scarafaggio", "Ragno rosso" }),
                                                 N("velocita", "Velocita' (%)", 30, 250, 5), N("furbizia", "Furbizia (%)", 0, 100, 5) }),
                                   1, 6, "Nemico"));
        json s = json::array();
        for (int k = 0; k < 3; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "forma", k }, { "velocita", k == 2 ? 115 : k == 1 ? 95 : 100 }, { "furbizia", 60 + k * 15 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "pe_passo", "Passo sullo strato" }, { "pe_cade", "Lo strato cade" }, { "pe_atterra", "Lo strato atterra" }, { "pe_piatto", "Strato nel piatto" },
                 { "pe_farina", "Farina" }, { "pe_schiaccia", "Nemico schiacciato" }, { "pe_bonus", "Bonus" }, { "pe_pronto", "Tramezzino pronto" } };
    }
    void CreaSuoni() override {
        CreaSuono("pe_passo", 0.08f, [](float t) { return 0.16f * Onda(3, (500 + 300 * t) * t) * Inviluppo(t, 0, 0.08f, 2); });
        CreaSuono("pe_cade", 0.5f, [](float t) { return 0.22f * Onda(0, (800 - 600 * t) * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("pe_atterra", 0.2f, [](float t) { return 0.3f * Onda(1, (140 - 60 * t) * t) * Inviluppo(t, 0, 0.2f, 2) + 0.1f * Rumore() * Inviluppo(t, 0, 0.05f, 3); });
        CreaSuono("pe_piatto", 0.3f, [](float t) { return 0.2f * Onda(3, 1568 * t) * Inviluppo(t, 0, 0.3f, 2) + 0.1f * Onda(3, 2093 * t) * Inviluppo(t, 0, 0.3f, 2); });
        CreaSuono("pe_farina", 0.3f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.5f; return 0.25f * y * Inviluppo(t, 0, 0.3f, 1.4f); });
        CreaSuono("pe_schiaccia", 0.4f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 12)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("pe_bonus", 0.5f, [](float t) { static const float m[] = { 784, 988, 1175, 1568 }; int n = std::min(3, (int)(t * 10)); return 0.2f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.1f); });
        CreaSuono("pe_pronto", 0.7f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 1319 }; int n = std::min(4, (int)(t * 8)); return 0.22f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.7f, 1.1f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Pepita - Tema", 150, 8, "C5:1 E5:1 G5:1 C6:1 B5:1 G5:1 A5:2 F5:1 A5:1 C6:1 F5:1 E5:1 G5:1 C5:2 D5:1 F5:1 A5:1 D6:1 C6:1 B5:1 G5:1 B5:1 C6:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 G4:1 B4:1", "C2:1 C3:1 E2:1 G2:1 F2:1 F3:1 G2:1 G3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Pepita - In cucina", 162, 8, "E5:1 C5:1 E5:1 G5:1 F5:1 D5:1 F5:2 A5:1 F5:1 A5:1 C6:1 B5:1 G5:1 B5:2 C6:1 B5:1 A5:1 G5:1 F5:1 E5:1 D5:1 E5:1 C5:4",
                    "C4:1 G4:1 E4:1 G4:1 D4:1 F4:1 G4:1 B4:1", "C2:1 G2:1 C2:1 G2:1 D2:1 A2:1 G2:1 D3:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Pepita - Il forno", 126, 8, "A4:1 B4:1 C5:1 E5:1 D5:2 C5:1 B4:1 A4:2 E4:2 F4:1 A4:1 C5:1 F5:1 E5:2 G#4:2 A4:1 C5:1 E5:1 A5:1 G#5:1 E5:1 B4:1 A4:4",
                    "A3:2 E4:2 F3:2 C4:2 D4:2 A3:2 E3:2 B3:2", "A1:1 E2:1 F1:1 C2:1 D2:1 A1:1 E1:1 B1:1", "K.h.S.h.K.h.S.hh"),
            Componi("Pepita - Il gran concorso", 176, 8, "G5:1 A5:1 B5:1 D6:1 C6:1 B5:1 A5:1 G5:1 E5:1 G5:1 C6:1 E6:1 D6:2 B5:2 C6:1 E6:1 G6:1 E6:1 D6:1 B5:1 C6:1 A5:1 G5:4",
                    "G4:1 B4:1 D5:1 B4:1 C4:1 E4:1 D4:1 F#4:1", "G2:1 G3:1 G2:1 G3:1 C2:1 C3:1 D2:1 D3:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    int F = 5, NB = 4, NS = 4;
    std::vector<float> yF;            // y dei piani (dall'alto)
    std::vector<float> xCol;          // centro dei tramezzini
    std::vector<Scala> scale;
    std::vector<Strato> strati;
    std::vector<int> pila;            // strati gia' nel piatto per colonna
    std::vector<Nemico> nemici;
    std::vector<Bonus> bonus;
    int farina = 5, catena = 0;
    float tCatena = 0, tFarina = 0, tBonus = 20, yPiatto = 1050;
    // Pepita
    int fE = 0, scalaE = -1; float ex = 960, st = 0; int vista = 1; float padX = 0, padY = 0, tPasso = 0;
    static constexpr float LS = 240, X0 = 150, X1 = 1770;   // larghezza di uno strato; estremi dei piani
    Moviola nem[3], nemStord[3];
    Texture2D tCorsa[8]{}, tFermo{}, tSale[2]{}, tColpo{}, tColpito{}, tFesta{}, tStrato[6]{}, tPiatto{}, tBon[3]{};
    std::string firma;

    // ---------------- grafica ----------------
    Persona Cuoca() const {
        Persona p;
        p.cappello = "cuoco"; p.coloreCappello = "#ffffff"; p.oggetto = "spargifarina";
        p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0xe85a8a))); p.salopette = Esa(ColoreDi(Gen(), "grembiule", Hex(0xffffff)));
        p.stileCapelli = 1; p.capelli = "#3a2010"; p.ciglia = true; p.occhi = "#5a3a1a"; p.pelle = "#e8b088"; p.pantaloni = "#3a3a5a";
        return p;
    }
    static void DipingiStrato(K& c, int tipo) {   // 256 x 64
        switch (tipo) {
        case 0: c.beginPath(); c.moveTo(10, 56); c.quadraticCurveTo(14, 6, 128, 6); c.quadraticCurveTo(242, 6, 246, 56); c.closePath();
            c.fillStyle(lg(0, 6, 0, 56, { "#f8c878", "#e89a40", "#c87a2a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            for (int i = 0; i < 9; i++) Ovale(c, 40.0f + i * 22, 24.0f + (i % 2) * 8, 5, 3, "#fff4d0", 0.3f, false); break;
        case 1: c.beginPath(); c.moveTo(6, 30);
            for (int i = 0; i <= 12; i++) c.quadraticCurveTo(6 + i * 20.3f - 10, i % 2 ? 6 : 54, 6 + i * 20.3f, 30);
            c.lineTo(250, 40); c.lineTo(6, 40); c.closePath(); c.fillStyle(V("#5ac84a")); c.fill(); c.strokeStyle(V("#2a7a2a")); c.lineWidth(4); c.stroke(); break;
        case 2: Rett(c, 8, 14, 240, 30, 4, "#ffd23a"); for (int i = 0; i < 5; i++) Tondo(c, 36.0f + i * 46, 30, 6, "#e8b020", false);
            Poli(c, { 40, 44, 56, 60, 72, 44 }, "#ffd23a"); Poli(c, { 160, 44, 180, 62, 196, 44 }, "#ffd23a"); break;
        case 3: for (int i = 0; i < 4; i++) { Ovale(c, 40.0f + i * 58, 30, 30, 18, "#e8342a"); Ovale(c, 40.0f + i * 58, 30, 18, 9, "#ff7a6a", 0, false); } break;
        case 4: c.beginPath(); c.moveTo(8, 20); c.quadraticCurveTo(128, 4, 248, 22); c.quadraticCurveTo(250, 40, 248, 46); c.quadraticCurveTo(128, 30, 8, 44); c.closePath();
            c.fillStyle(lg(0, 6, 0, 46, { "#ffb0b8", "#e87a8a", "#c85a6a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
            Curva(c, 20, 26, 128, 12, 236, 28, 4, "#fff0f0"); break;
        default: Rett(c, 10, 10, 236, 40, 14, "#e89a40"); Rett(c, 10, 10, 236, 12, 6, "#f8d098", false); break;
        }
    }
    void PreparaGrafica() override {
        std::string f = Esa(ColoreDi(Gen(), "maglia", Hex(0xe85a8a))) + Esa(ColoreDi(Gen(), "grembiule", Hex(0xffffff)));
        for (int k = 0; k < 3; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x3a4a2a))) + std::to_string(IntDi(Elem("nemici", k), "forma", k));
        if (f == firma && tPiatto.id) return;
        firma = f;
        Persona p = Cuoca();
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
        for (int i = 0; i < 2; i++) { Libera(tSale[i]); tSale[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 5, i * 0.5f); }); }
        Libera(tColpo); tColpo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 6, 0.5f); });
        Libera(tColpito); tColpito = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 4, 0.5f); });
        for (int k = 0; k < 3; k++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x3a4a2a)));
            int fo = std::max(0, std::min(2, IntDi(Elem("nemici", k), "forma", k)));
            int sp = fo == 0 ? B_TOPO : fo == 1 ? B_SCARABEO : B_RAGNO; Color cn = ColoreDi(Elem("nemici", k), "colore", ColoreDi(json{ { "c", COL_N[k] } }, "c", WHITE)), segno = fo == 2 ? Hex(0xffb030) : Hex(0xe8a0a0);
            nem[k].Bestia(sp, cn, segno, 1); nemStord[k].Bestia(sp, cn, segno, 8, 6);
        }
        for (int k = 0; k < 6; k++) { Libera(tStrato[k]); tStrato[k] = Dipinto(256, 64, [&](K& c) { DipingiStrato(c, k); }); }
        Libera(tPiatto); tPiatto = Dipinto(320, 64, [&](K& c) {
            Ovale(c, 160, 36, 150, 22, "#f0f0f8"); Ovale(c, 160, 32, 110, 12, "#d8d8e8", 0, false); Lucido(c, 80, 30, 30, 5, 0, 0.5f);
        });
        Libera(tBon[0]); tBon[0] = Dipinto(128, 128, [&](K& c) { Rett(c, 40, 50, 48, 60, 8, "#ffffff"); Rett(c, 86, 62, 14, 26, 6, "#ffffff"); Ovale(c, 64, 52, 24, 6, "#6a3a1a"); Curva(c, 54, 40, 60, 20, 54, 8, 4, "#c8c8d8"); });   // caffe'
        Libera(tBon[1]); tBon[1] = Dipinto(128, 128, [&](K& c) { Poli(c, { 40, 60, 88, 60, 64, 120 }, "#e8b060"); Tondo(c, 64, 52, 24, "#ff9ad8"); Tondo(c, 64, 34, 8, "#e8342a"); });   // gelato
        Libera(tBon[2]); tBon[2] = Dipinto(128, 128, [&](K& c) { Rett(c, 30, 70, 68, 40, 8, "#e85a8a"); Ovale(c, 64, 70, 34, 10, "#fff0f0"); Tondo(c, 64, 56, 10, "#e8342a"); });   // pasticcino
    }

    // ---------------- livello ----------------
    int NumTipi() const { return cfg.contains("nemici") && cfg["nemici"].is_array() && !cfg["nemici"].empty() ? (int)cfg["nemici"].size() : 1; }
    float XS(const Scala& s) const { return s.x; }
    void IniziaLivello() override {
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 61 : seme * 7919 + (uint64_t)livello * 131 + 37);
        F = std::max(4, std::min(7, IntDi(Liv(), "piani", 5)));
        NB = std::max(2, std::min(5, IntDi(Liv(), "panini", 4)));
        NS = std::max(3, std::min(6, IntDi(Liv(), "strati", 4)));
        if (NS > F) NS = F;
        yPiatto = 1030;
        float yA = HUD + 120, yB = 880;
        yF.clear(); for (int f = 0; f < F; f++) yF.push_back(yA + (yB - yA) * f / (F - 1));
        xCol.clear(); for (int b = 0; b < NB; b++) xCol.push_back(X0 + 150 + (X1 - X0 - 300) * (b + 0.5f) / NB);
        // scale fra i tramezzini (e ai lati): almeno due per ogni coppia di piani
        std::vector<float> posti;
        posti.push_back(X0 + 30);
        for (int b = 0; b + 1 < NB; b++) posti.push_back((xCol[b] + xCol[b + 1]) / 2);
        posti.push_back(X1 - 30);
        scale.clear();
        for (int f = 0; f + 1 < F; f++) {
            std::vector<int> idx(posti.size()); for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;
            for (int i = (int)idx.size() - 1; i > 0; i--) std::swap(idx[i], idx[r.I(0, i)]);
            int n = 2 + r.I(0, 1);
            for (int k = 0; k < n && k < (int)idx.size(); k++) scale.push_back({ posti[idx[k]], f });
        }
        // strati: per ogni tramezzino piani diversi, il pane sopra piu' in alto
        strati.clear();
        pila.assign(NB, 0);
        for (int b = 0; b < NB; b++) {
            std::vector<int> fs; for (int f = 0; f < F; f++) fs.push_back(f);
            for (int i = (int)fs.size() - 1; i > 0; i--) std::swap(fs[i], fs[r.I(0, i)]);
            fs.resize(NS); std::sort(fs.begin(), fs.end());
            std::vector<int> ripieni = { 1, 2, 3, 4 };
            for (int i = 3; i > 0; i--) std::swap(ripieni[i], ripieni[r.I(0, i)]);
            for (int k = 0; k < NS; k++) {
                Strato s; s.col = b; s.f = fs[k];
                s.tipo = k == 0 ? 0 : k == NS - 1 ? 5 : ripieni[(k - 1) % 4];
                s.y = yF[s.f];
                strati.push_back(s);
            }
        }
        farina = IntDi(Gen(), "farina", 5);
        bonus.clear(); tBonus = 18;
        Rinasci();
    }
    void Rinasci() override {
        fE = F - 1; scalaE = -1; ex = 960; vista = 1; tFarina = 0;
        // la cuoca parte in fondo, sul piano piu' basso
        nemici.clear();
        const char* chiavi[3] = { "olive", "cetrioli", "peperoncini" };
        int nt = NumTipi(), k = 0;
        for (int t = 0; t < 3; t++)
            for (int i = 0; i < std::max(0, std::min(6, IntDi(Liv(), chiavi[t], t == 0 ? 1 : 0))); i++) {
                Nemico n; n.tipo = std::min(t, nt - 1); n.f = k % 2 ? 0 : std::min(1, F - 1); n.x = k % 2 ? X1 - 10 : X0 + 10; n.dir = k % 2 ? -1 : 1; n.attesa = 1.0f + k * 1.6f;
                nemici.push_back(n); k++;
            }
        for (auto& s : strati) if (s.cade && !s.nelPiatto) { s.cade = false; s.y = yF[s.f]; s.vy = 0; }
    }

    // ---------------- navigazione (comune a cuoca e nemici) ----------------
    int ScalaA(int f, float x, bool giu, float raggio = 18) const {   // scala che parte dal piano f, giu' o su, vicino a x
        int best = -1; float bd = raggio;
        for (size_t i = 0; i < scale.size(); i++) {
            int fa = giu ? scale[i].f : scale[i].f + 1;
            if (fa != f) continue;
            float d = std::fabs(scale[i].x - x);
            if (d < bd) { bd = d; best = (int)i; }
        }
        return best;
    }
    // la scala migliore per andare dal piano f verso il piano tf (e la x tx)
    int ScalaVerso(int f, float x, int tf, float tx) const {
        int best = -1; float bd = 1e9f;
        bool giu = tf > f;
        for (size_t i = 0; i < scale.size(); i++) {
            int fa = giu ? scale[i].f : scale[i].f + 1;
            if (fa != f) continue;
            float d = std::fabs(scale[i].x - x) + std::fabs(scale[i].x - tx) * 0.3f;
            if (d < bd) { bd = d; best = (int)i; }
        }
        return best;
    }
    float YPos(int f, int scala, float t) const {
        if (scala >= 0) return yF[scale[scala].f] + (yF[scale[scala].f + 1] - yF[scale[scala].f]) * t;
        return yF[f];
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 230) * (0.92f + 0.08f * vel);
        int dx = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0, dy = p.y > 0.5f ? 1 : p.y < -0.5f ? -1 : 0;
        tFarina = std::max(0.0f, tFarina - dt);
        tCatena -= dt; if (tCatena <= 0) catena = 0;
        // ---- Pepita ----
        if (scalaE >= 0) {
            float lun = yF[scale[scalaE].f + 1] - yF[scale[scalaE].f];
            st += dy * ve * 0.8f * dt / lun;
            if (st <= 0) { fE = scale[scalaE].f; scalaE = -1; }
            else if (st >= 1) { fE = scale[scalaE].f + 1; scalaE = -1; }
            else if (dx && (st < 0.08f || st > 0.92f)) { fE = st < 0.5f ? scale[scalaE].f : scale[scalaE].f + 1; scalaE = -1; }
        } else {
            if (dy) {
                int s = ScalaA(fE, ex, dy > 0);
                if (s >= 0) { scalaE = s; ex = scale[s].x; st = dy > 0 ? 0.0f : 1.0f; }
            }
            if (scalaE < 0 && dx) {
                vista = dx;
                ex = std::max(X0, std::min(X1, ex + dx * ve * dt));
                // schiaccia gli strati sotto i piedi
                for (auto& s : strati) {
                    if (s.cade || s.nelPiatto || s.f != fE) continue;
                    float x0 = xCol[s.col] - LS / 2;
                    for (int k = 0; k < 4; k++) {
                        float a = x0 + k * LS / 4, b = a + LS / 4;
                        if (!s.premuto[k] && ex > a + 4 && ex < b - 4) { s.premuto[k] = true; Suona("pe_passo"); }
                    }
                    if (s.premuto[0] && s.premuto[1] && s.premuto[2] && s.premuto[3]) Cadi(s, true);
                }
            }
            if (p.fuocoP && farina > 0 && tFarina <= 0) {
                farina--; tFarina = 0.45f; Suona("pe_farina");
                part.Esplosione({ ex + vista * 70, yF[fE] - 50 }, Hex(0xffffff), 30, 160, 9, 0.6f);
            }
        }
        Vector2 pe = { ex, YPos(fE, scalaE, st) };
        // ---- strati che cadono ----
        for (size_t i = 0; i < strati.size(); i++) {
            Strato& s = strati[i];
            if (!s.cade) continue;
            s.vy = std::min(900.0f, s.vy + 1800 * dt); s.y += s.vy * dt;
            float meta = s.f + 1 < F ? yF[s.f + 1] : yPiatto - 18 - pila[s.col] * 26;
            // nemici sotto: schiacciati
            for (auto& n : nemici) {
                if (n.via || n.attesa > 0 || n.scala >= 0) continue;
                if (s.f + 1 < F && n.f == s.f + 1 && std::fabs(n.x - xCol[s.col]) < LS / 2 && s.y > meta - 60) { n.via = true; Schiaccia(n, 1); }
            }
            if (s.y >= meta) {
                s.y = meta; s.cade = false; s.vy = 0;
                if (s.f + 1 >= F) {
                    s.nelPiatto = true; pila[s.col]++; Suona("pe_piatto");
                    Punti(IntDi(Gen(), "puntiStrato", 50) * (1 + s.carico * 4), { xCol[s.col], meta - 40 }, Hex(0xffe066), 32);
                    if (pila[s.col] >= NS) { Suona("pe_pronto"); Scritta2("TRAMEZZINO PRONTO!", { xCol[s.col], meta - 140 }, Hex(0x9ae86a), 34, 1.4f); }
                } else {
                    s.f++; Suona("pe_atterra");
                    for (int k = 0; k < 4; k++) s.premuto[k] = false;
                    // c'e' gia' uno strato qui? lo spinge giu'
                    for (auto& q : strati) if (&q != &s && !q.cade && !q.nelPiatto && q.col == s.col && q.f == s.f) { Cadi(q, false); q.carico = s.carico; }
                    if (s.carico > 0) { s.carico--; if (s.carico > 0) Cadi(s, false); }
                    Punti(IntDi(Gen(), "puntiStrato", 50), { xCol[s.col], s.y - 40 }, Hex(0xffe066), 30);
                }
            }
        }
        // ---- bonus ----
        tBonus -= dt;
        if (tBonus <= 0) { tBonus = 25; bonus.push_back({ 960, F / 2, 9, caso.I(0, 2) }); }
        for (auto& b : bonus) {
            b.vita -= dt;
            if (scalaE < 0 && fE == b.f && std::fabs(b.x - ex) < 40) { b.vita = 0; farina++; Punti(500 * (1 + livello / 3), { b.x, yF[b.f] - 80 }, Hex(0x9ad8ff), 36); Suona("pe_bonus"); }
        }
        bonus.erase(std::remove_if(bonus.begin(), bonus.end(), [](const Bonus& b) { return b.vita <= 0; }), bonus.end());
        // ---- nemici ----
        float vn = NumDi(Liv(), "velNemici", 120) * vel;
        for (auto& n : nemici) {
            if (n.via) {   // torna dopo un po' da un lato
                n.attesa -= dt;
                if (n.attesa < -4) { n.via = false; n.attesa = 0; n.f = caso.I(0, F - 1); n.dir = caso.P(0.5f) ? 1 : -1; n.x = n.dir > 0 ? X0 + 10 : X1 - 10; n.scala = -1; n.stordito = 0; }
                continue;
            }
            if (n.attesa > 0) { n.attesa -= dt; continue; }
            if (n.stordito > 0) { n.stordito -= dt; continue; }
            float v = vn * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f * (0.85f + 0.3f * regista.sfida);
            int tf = scalaE >= 0 ? (st < 0.5f ? scale[scalaE].f : scale[scalaE].f + 1) : fE;
            if (n.scala >= 0) {
                const Scala& s = scale[n.scala];
                float lun = yF[s.f + 1] - yF[s.f];
                n.t += n.dir * v * 0.8f * dt / lun;
                if (n.t <= 0) { n.f = s.f; n.scala = -1; n.t = 0; n.pensa = 0; n.dir = ex > n.x ? 1 : -1; }
                else if (n.t >= 1) { n.f = s.f + 1; n.scala = -1; n.t = 0; n.pensa = 0; n.dir = ex > n.x ? 1 : -1; }
            } else {
                n.pensa -= dt;
                if (n.f == tf) { if (n.pensa <= 0) { n.dir = ex > n.x ? 1 : -1; n.pensa = 0.4f; } }
                else {
                    bool furbo = caso.F() * 100 < NumDi(Elem("nemici", n.tipo), "furbizia", 60);
                    int s = ScalaA(n.f, n.x, tf > n.f, 10);
                    if (s >= 0 && n.pensa <= 0) {
                        n.pensa = 0.8f;
                        if (furbo || caso.P(0.5f)) { n.scala = s; n.x = scale[s].x; n.t = tf > n.f ? 0.0f : 1.0f; n.dir = tf > n.f ? 1 : -1; }
                    }
                    if (n.scala < 0 && n.pensa <= 0.4f) {
                        int sv = ScalaVerso(n.f, n.x, tf, ex);
                        if (sv >= 0 && furbo) n.dir = scale[sv].x > n.x ? 1 : -1;
                    }
                }
                if (n.scala < 0) {
                    n.x += n.dir * v * dt;
                    if (n.x < X0) { n.x = X0; n.dir = 1; } if (n.x > X1) { n.x = X1; n.dir = -1; }
                }
            }
            // farina
            Vector2 q = { n.x, YPos(n.f, n.scala, n.t) };
            if (tFarina > 0 && scalaE < 0 && std::fabs(q.y - pe.y) < 30 && (q.x - ex) * vista > -20 && (q.x - ex) * vista < 150) {
                n.stordito = NumDi(Gen(), "stordito", 3.5f); Punti(100, { q.x, q.y - 90 }, Hex(0xffffff), 28);
                continue;
            }
            if (std::fabs(q.x - pe.x) < 44 && std::fabs(q.y - pe.y) < 40) { part.Esplosione({ pe.x, pe.y - 50 }, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        regista.Osserva(dt, pe.x / 1920, pe.y / 1080, p.fuoco);
        bool tutti = true; for (auto& s : strati) if (!s.nelPiatto) tutti = false;
        if (tutti) Completa();
    }
    void Cadi(Strato& s, bool daPepita) {
        if (s.cade || s.nelPiatto) return;
        s.cade = true; s.vy = 0; Suona("pe_cade");
        // i nemici che ci stanno sopra vanno giu' con lo strato
        if (daPepita) {
            int portati = 0;
            for (auto& n : nemici) if (!n.via && n.attesa <= 0 && n.scala < 0 && n.f == s.f && std::fabs(n.x - xCol[s.col]) < LS / 2 + 10) { n.via = true; Schiaccia(n, 2); portati++; }
            s.carico = portati;   // ogni nemico portato fa scendere lo strato di un piano in piu'
        }
    }
    void Schiaccia(Nemico& n, int volte) {
        n.attesa = 0; n.scala = -1;
        int pt = IntDi(Gen(), "puntiSchiaccia", 500) * volte / 2 * (1 << std::min(3, catena++));
        tCatena = 2;
        Vector2 q = { n.x, yF[std::min(F - 1, n.f)] - 50 };
        Punti(std::max(100, pt), q, Hex(0xffe066), 40); Suona("pe_schiaccia"); regista.Bersaglio();
        part.Esplosione(q, ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0x3a4a2a)), 22, 280, 7, 0.6f);
    }
    void StatoExtra(json& j) const override {
        json a = json::array();
        for (auto& s : strati) a.push_back({ s.f, s.nelPiatto ? 1 : 0, s.premuto[0] ? 1 : 0, s.premuto[1] ? 1 : 0, s.premuto[2] ? 1 : 0, s.premuto[3] ? 1 : 0 });
        j["strati"] = a; j["farina"] = farina;
    }
    void RipristinaExtra(const json& j) override {
        farina = j.value("farina", farina);
        if (!j.contains("strati") || !j["strati"].is_array()) return;
        pila.assign(NB, 0);
        for (size_t i = 0; i < strati.size() && i < j["strati"].size(); i++) {
            const json& v = j["strati"][i];
            strati[i].f = v[0].get<int>(); strati[i].nelPiatto = v[1].get<int>() != 0;
            for (int k = 0; k < 4; k++) strati[i].premuto[k] = v[2 + k].get<int>() != 0;
            strati[i].cade = false; strati[i].vy = 0;
            if (strati[i].nelPiatto) strati[i].y = yPiatto - 18 - (pila[strati[i].col]++) * 26;
            else strati[i].y = yF[strati[i].f];
        }
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float py = YPos(fE, scalaE, st);
        // pericolo vicino: farina, o scappa
        auto Vicino = [&](int f, float x, float raggio) {
            for (auto& n : nemici) {
                if (n.via || n.attesa > 0 || n.stordito > 0.3f) continue;
                if (n.scala < 0 && n.f == f && std::fabs(n.x - x) < raggio) return true;
                if (n.scala >= 0 && std::fabs(scale[n.scala].x - x) < 40 && (scale[n.scala].f == f || scale[n.scala].f + 1 == f) && std::fabs(YPos(n.f, n.scala, n.t) - yF[f]) < 120) return true;
            }
            return false;
        };
        if (scalaE >= 0) {
            const Scala& sc = scale[scalaE];
            int verso = metaF > sc.f ? 1 : -1;
            int fArr = verso > 0 ? sc.f + 1 : sc.f, fAlt = verso > 0 ? sc.f : sc.f + 1;
            for (auto& n : nemici) if (!n.via && n.attesa <= 0 && n.stordito <= 0 && n.scala == scalaE && (YPos(n.f, n.scala, n.t) - py) * verso > 0 && std::fabs(YPos(n.f, n.scala, n.t) - py) < 200) verso = -verso;
            if (verso == (metaF > sc.f ? 1 : -1) && farina == 0) { if (Vicino(fArr, sc.x, 170) && ((verso > 0 && st > 0.6f) || (verso < 0 && st < 0.4f)) && !Vicino(fAlt, sc.x, 170)) verso = -verso; }
            p.y = (float)verso; return p;
        }
        for (auto& n : nemici) {
            if (n.via || n.attesa > 0 || n.stordito > 0) continue;
            float ny = YPos(n.f, n.scala, n.t);
            bool arriva = n.scala >= 0 || (n.x - ex) * n.dir < 0 || std::fabs(n.x - ex) < 70;
            if (std::fabs(ny - py) < 60 && std::fabs(n.x - ex) < 150 && arriva) {
                if (farina > 0 && tFarina <= 0 && std::fabs(n.x - ex) < 140 && n.scala < 0) { if ((n.x - ex) * vista < 0) { p.x = n.x > ex ? 1.0f : -1.0f; return p; } p.fuoco = p.fuocoP = true; return p; }
                // una scala qui vicino, verso un piano libero?
                for (int giu = 0; giu < 2; giu++) {
                    int s = ScalaA(fE, ex, giu == 1, 60);
                    if (s < 0) continue;
                    int fd = giu ? scale[s].f + 1 : scale[s].f;
                    if (Vicino(fd, scale[s].x, 150) || (scale[s].x - ex) * (n.x - ex) > 0 && std::fabs(scale[s].x - n.x) < 60) continue;
                    if (std::fabs(scale[s].x - ex) > 4) { p.x = scale[s].x > ex ? 1.0f : -1.0f; return p; }
                    metaF = fd; p.y = giu ? 1.0f : -1.0f; return p;
                }
                p.x = n.x > ex ? -1.0f : 1.0f; return p;
            }
        }
        // scegli lo strato da schiacciare: il piu' vicino che non sta cadendo
        const Strato* meta = nullptr; float bd = 1e9f;
        for (auto& s : strati) {
            if (s.cade || s.nelPiatto) continue;
            float d = std::abs(s.f - fE) * 500 + std::fabs(xCol[s.col] - ex);
            if (d < bd) { bd = d; meta = &s; }
        }
        if (!meta) return p;
        metaF = meta->f;
        float x0 = xCol[meta->col] - LS / 2, tx = 0;
        // il primo pezzo non ancora schiacciato (andando nella direzione piu' comoda)
        int primo = -1, ultimo = -1;
        for (int k = 0; k < 4; k++) if (!meta->premuto[k]) { if (primo < 0) primo = k; ultimo = k; }
        if (fE == meta->f && scalaE < 0) {
            float a = x0 + primo * LS / 4 + LS / 8, b = x0 + ultimo * LS / 4 + LS / 8;
            tx = std::fabs(a - ex) < std::fabs(b - ex) ? a : b;
            // attraversa tutto: vai verso l'altro capo
            if (std::fabs(tx - ex) < 10) tx = tx == a ? b + 1 : a - 1;
            if (std::fabs(tx - ex) > 3) p.x = tx > ex ? 1.0f : -1.0f;
            else p.x = (float)vista;
            return p;
        }
        int s = ScalaVerso(fE, ex, meta->f, xCol[meta->col]);
        if (s < 0) return p;
        if (std::fabs(scale[s].x - ex) > 4) { p.x = scale[s].x > ex ? 1.0f : -1.0f; return p; }
        p.y = meta->f > fE ? 1.0f : -1.0f;
        return p;
    }
    int metaF = 0;

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color par = ColoreDi(Liv(), "parete", Hex(0x3a5ab0));
        if (!SfondoProprio()) {
            const float yP = 1080 - 96;                                   // la cucina: parete a piastrelle, zoccolo, mensole, lampade
            materia::Lastra(materia::PIASTRELLE, { 0, HUD, 1920, yP - HUD }, Mescola(par, WHITE, 0.34f), { 0, 0 }, 0.62f, 0, 0.35f);
            materia::Lastra(materia::ASSI, { 0, yP, 1920, 1080 - yP }, Hex(0x9a6a44), { 0, 0 }, 0.8f, 6, 0.5f); materia::Ombra({ 0, yP - 4, 1920, 4 }, 0.5f, 40);
            const float yM[3] = { 330, 560, 800 }; const int roba[] = { ::cose::VASO, ::cose::TAZZA, ::cose::PIATTO, ::cose::COSCIOTTO, ::cose::FORMAGGIO, ::cose::AMPOLLA_ORO, ::cose::MELA, ::cose::UOVO, ::cose::POMODORO, ::cose::PERA };
            for (int m = 0; m < 3; m++) for (int l = 0; l < 2; l++) {        // mensole ai lati, piu' spente dei piani di gioco
                float a = l ? X1 + 48 : -10, b = l ? 1930 : X0 - 48; if (b - a < 60) continue;
                int n = std::max(1, (int)((b - a) / 84)); for (int i = 0; i < n; i++) { int q = roba[(m * 5 + l * 3 + i * 7 + livello) % 10]; bool piatta = q == ::cose::PIATTO || q == ::cose::FORMAGGIO || q == ::cose::POMODORO; ::cose::Disegna(q, { a + (b - a) * (i + 0.5f) / n, yM[m] - (piatta ? 10 : 33) }, 72, 0, Hex(0xb4aca4)); }
                materia::Ombra({ a, yM[m] + 14, b - a, 2 }, 0.45f, 22); materia::Lastra(materia::ASSI, { a, yM[m], b - a, 16 }, Hex(0x8a5c3a), { m * 90.0f, 0 }, 0.5f, 3);
            }
            for (float x : { 480.0f, 960.0f, 1440.0f }) {                    // lampade col paralume e luce calda sulla parete
                BeginBlendMode(BLEND_ADDITIVE); DrawCircleGradient((int)x, (int)HUD + 60, 560, Hex(0xffc070, 62), Hex(0xffc070, 0)); DrawCircleGradient((int)x, (int)HUD + 46, 90, Hex(0xffe0a0, 120), Hex(0xffe0a0, 0)); EndBlendMode();
                materia::Asta({ x, HUD }, { x, HUD + 22 }, 5, Hex(0x3a3430)); DrawCircleSector({ x, HUD + 48 }, 40, 180, 360, 24, Hex(0x7a2a20)); DrawCircleSector({ x - 5, HUD + 46 }, 28, 190, 280, 16, Hex(0xb04a38)); DrawEllipse((int)x, (int)HUD + 48, 40, 7, Hex(0xfff0c0));
            }
            DrawRectangleGradientH(0, (int)HUD, 260, 1080, Hex(0x000000, 90), Hex(0x000000, 0)); DrawRectangleGradientH(1660, (int)HUD, 260, 1080, Hex(0x000000, 0), Hex(0x000000, 90));
        }
        // scale
        for (auto& s : scale) materia::Scala(s.x, yF[s.f], yF[s.f + 1], 48, Hex(0xb8c4cc));
        // piani
        for (int f = 0; f < F; f++) {
            materia::Ombra({ X0 - 30, yF[f] + 16, X1 - X0 + 60, 2 }, 0.35f, 16); materia::Lastra(materia::METALLO, { X0 - 30, yF[f], X1 - X0 + 60, 18 }, Hex(0xa8bccc), { f * 70.0f, 0 }, 0.4f, 4);
        }
        // piatti
        for (int b = 0; b < NB; b++) ::cose::Disegna(::cose::PIATTO, { xCol[b], yPiatto + 6 }, (0.95f) * 310.0f, 0, WHITE);
        // strati
        for (auto& s : strati) {
            float x0 = xCol[s.col] - LS / 2;
            for (int k = 0; k < 4; k++) {
                float abb = s.premuto[k] && !s.nelPiatto ? 8.0f : 0.0f;
                const Texture2D& st = ::cose::Figura(::cose::PANE_SOPRA + std::max(0, std::min(5, s.tipo))); Rectangle src = { k * st.width / 4.0f, st.height * 0.375f, st.width / 4.0f, st.height * 0.25f };
                Rectangle dst = { x0 + k * LS / 4, s.y - 30 + abb, LS / 4, 60 * LS / 256 * 1.0f };
                dst.height = 60 * (LS / 256.0f);
                DrawTexturePro(st, src, dst, { 0, 0 }, 0, WHITE);
            }
        }
        // bonus
        for (auto& b : bonus) ::cose::Disegna(::cose::TAZZA + b.tipo, { b.x, yF[b.f] - 44 }, (0.7f) * 104.0f, 0, WHITE);
        // nemici
        for (size_t i = 0; i < nemici.size(); i++) {
            const Nemico& n = nemici[i];
            if (n.via) continue;
            float y = YPos(n.f, n.scala, n.t);
            int k = std::min(2, n.tipo);
            float a = n.attesa > 0 ? 0.35f : 1.0f;
            if (DisegnaGrafica(Elem("nemici", n.tipo), { n.x, y - 50 }, 90, n.stordito > 0 ? "colpito" : "corsa|fermo", tempo, n.dir < 0)) continue;
            arcade::Sprite(n.stordito > 0 ? nemStord[k].A(tempo, 9) : nem[k].A(tempo + i * 0.13f, 12), n.x, y - (n.stordito > 0 ? 46 : 54), 0.45f, n.stordito > 0 ? 180.0f : 0.0f, Color{ 255, 255, 255, (unsigned char)(255 * a) }, n.dir < 0);
        }
        // nuvola di farina
        if (tFarina > 0) for (int i = 0; i < 5; i++) DrawCircleV({ ex + vista * (40 + i * 24), YPos(fE, scalaE, st) - 56 + std::sin(i * 2.0f) * 10 }, 22 + i * 3, Hex(0xffffff, (unsigned char)(200 * tFarina / 0.45f)));
        // Pepita
        float y = YPos(fE, scalaE, st);
        float AE = 120, sc = AE / 236.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : scalaE >= 0 ? "sale" : tFarina > 0 ? "attacco" : "corsa|fermo";
        if (!EroeProprio({ ex, y - AE * 0.5f }, AE, an, vista < 0)) {
            Texture2D tx = InMorte() ? tColpito : InFesta() ? tFesta : scalaE >= 0 ? tSale[((int)(st * 10)) % 2] : tFarina > 0 ? tColpo : std::fabs(padX) > 0.4f ? tCorsa[((int)(tempo * 12)) % 8] : tFermo;
            arcade::Sprite(tx, ex, y - 118 * sc, sc, 0, WHITE, vista < 0);
        }
    }
    void Aggiorna(float dt, const Pad& p) override { padX = p.x; padY = p.y; Sala::Aggiorna(dt, p); }
    void HudExtra() override {
        Scritta("FARINA " + std::to_string(farina), 520, 46, 30, Hex(0xffffff), -1);
        int fatti = 0; for (int b = 0; b < NB; b++) if (pila[b] >= NS) fatti++;
        Scritta("TRAMEZZINI " + std::to_string(fatti) + " / " + std::to_string(NB), 1260, 46, 28, Hex(0x9ae86a), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaPepita() { return std::unique_ptr<GiocoArcade>(new Pepita()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaPepita() { return sala::CreaPepita(); }
}  // namespace arcade
