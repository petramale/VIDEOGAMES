// QUATTRO LAME PER ROCCA BUIA - sotterranei visti dall'alto, covi di mostri, chiavi, cibo e pozioni
// (genere dei sotterranei a quattro eroi, 1985). Gioco originale di Mario Petramale - Elvantis.
//
// Quattro eroi scendono nei sotterranei di Rocca Buia: la Cavaliera, il Cacciatore, l'Alchimista e il Giullare.
// I COVI sfornano mostri finche' non li distruggi. La salute scende piano col tempo e ai colpi dei mostri:
// il cibo la fa risalire. Le chiavi aprono le porte, le pozioni fanno sparire i mostri vicini, la botola
// porta al sotterraneo dopo. Il giocatore 2 usa l'eroe che viene dopo nella lista.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { PAVIMENTO = 0, MURO = 1, PORTA = 5 };
enum { CIBO = 1, CHIAVE = 2, POZIONE = 3, TESORO = 4, BOTOLA = 6 };
struct Mostro { Vector2 p; int tipo; float vita; float tColpo = 0; int vista = 1; };
struct Covo { int x, y, tipo; float vita, t; };
struct Colpo { Vector2 p, v; float vita; };
struct Cosa { int x, y, tipo; };

const char* CLASSI[4] = { "Cavaliera", "Cacciatore", "Alchimista", "Giullare" };
const char* NOMI_M[3] = { "Spettro", "Gnomaccio", "Diavoletto" };
const char* COL_M[3] = { "#d8e0f0", "#6aa83a", "#e83a2a" };
static Color HexS(const std::string& s) { unsigned v = 0; if (s.size() > 1) sscanf(s.c_str() + 1, "%x", &v); return Hex(v); }

class Rocca : public Sala {
public:
    const char* Nome() const override { return "rocca"; }
    std::string Titolo() const override { return "Quattro Lame per Rocca Buia"; }
    std::string NomeEroe() const override { return "Le Quattro Lame"; }
    const char* Missione() const override { return "Distruggi i covi dei mostri e trova la botola che scende!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD o levetta: cammina (8 direzioni)",
                 "Spazio / A / clic: lancia l'arma dove guardi (sparando si sta fermi)",
                 "Z / B / clic destro: pozione, fa sparire i mostri vicini",
                 "La salute scende col tempo: mangia! Le chiavi aprono le porte, la botola porta giu'" };
    }
    int Classe() const { int c = cfg.is_object() && cfg.contains("generale") ? std::max(0, std::min(3, IntDi(Gen(), "classe", 0))) : 0; return (c + giocatore) % 4; }
    json GeneralePredefinito() const override {
        return { { "classe", 0 }, { "salute", 1500 }, { "consumo", 1.0 }, { "cibo", 150 }, { "puntiMostro", 10 }, { "puntiCovo", 100 }, { "puntiTesoro", 250 } };
    }
    json CampiGenerale() const override {
        return json::array({ Sc("classe", "Eroe del giocatore 1", { "Cavaliera", "Cacciatore", "Alchimista", "Giullare" }),
                             N("salute", "Salute all'inizio di ogni vita", 100, 9999, 50), N("consumo", "Salute persa ogni secondo", 0, 10, 0.1, "%.1f"),
                             N("cibo", "Salute data dal cibo", 0, 2000, 10), N("puntiMostro", "Punti per un mostro", 0, 1000, 1),
                             N("puntiCovo", "Punti per un covo distrutto", 0, 5000, 10), N("puntiTesoro", "Punti di un forziere", 0, 5000, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Le Cantine", "La Prigione", "Il Pozzo dei Gnomacci", "La Sala delle Armi", "Le Catacombe",
                                 "La Fucina", "Il Labirinto di Spettri", "La Biblioteca Maledetta", "Il Covo dei Diavoletti", "La Sala del Trono Buio" };
        const char* pietre[10] = { "#8a7a6a", "#6a6a7a", "#7a6a4a", "#8a8a9a", "#6a5a5a", "#9a5a3a", "#5a6a7a", "#7a5a7a", "#8a3a2a", "#4a4a6a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "stanze", 10 + k }, { "covi", 4 + k }, { "porte", 1 + k / 3 }, { "cibi", 4 + k / 3 },
                          { "pozioni", 2 }, { "tesori", 5 + k / 2 }, { "mostri", 14 + k * 2 }, { "tipo", k % 3 }, { "pietra", pietre[k] }, { "pavimento", "#2a2420" },
                          { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del sotterraneo (0 = nuova ogni partita)", 0, 99999, 1), N("stanze", "Stanze", 4, 30, 1),
                             N("covi", "Covi di mostri", 0, 30, 1), N("porte", "Porte chiuse", 0, 8, 1), N("cibi", "Cibi", 0, 20, 1), N("pozioni", "Pozioni", 0, 10, 1),
                             N("tesori", "Forzieri", 0, 30, 1), N("mostri", "Mostri insieme (al massimo)", 1, 60, 1),
                             Sc("tipo", "Mostri piu' frequenti", { "Spettri", "Gnomacci", "Diavoletti" }), Cn("pietra", "Colore dei muri"), Cn("pavimento", "Colore del pavimento") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("mostri", "Mostri", true,
                                   "I tre tipi di mostri dei covi: nome, colore, velocita', colpi per abbatterli e quanta salute tolgono.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (caselle al secondo)", 0.5, 10, 0.1, "%.1f"),
                                                 N("vita", "Colpi per abbatterlo", 1, 20, 1), N("danno", "Salute tolta a ogni colpo", 0, 200, 1) }),
                                   3, 3, "Mostro"));
        json s = json::array();
        for (int k = 0; k < 3; k++) s.push_back({ { "nome", NOMI_M[k] }, { "colore", COL_M[k] }, { "velocita", 2.6 + k * 0.4 }, { "vita", 1 + k }, { "danno", 10 + k * 5 } });
        pred["mostri"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ro_lancio", "Arma lanciata" }, { "ro_colpo", "Mostro colpito" }, { "ro_covo", "Covo distrutto" }, { "ro_cibo", "Cibo" }, { "ro_chiave", "Chiave" },
                 { "ro_porta", "Porta aperta" }, { "ro_pozione", "Pozione" }, { "ro_tesoro", "Forziere" }, { "ro_ahi", "Ferita" }, { "ro_botola", "Botola" } };
    }
    void CreaSuoni() override {
        CreaSuono("ro_lancio", 0.15f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.4f; return 0.18f * y * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("ro_colpo", 0.2f, [](float t) { return 0.25f * Onda(1, (500 - 300 * t * 4) * t) * Inviluppo(t, 0, 0.2f, 2) + 0.12f * Rumore() * Inviluppo(t, 0, 0.06f, 3); });
        CreaSuono("ro_covo", 0.7f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 0.7f, 1.8f) + 0.2f * Onda(3, (120 - 60 * t) * t) * Inviluppo(t, 0, 0.5f, 1.3f); });
        CreaSuono("ro_cibo", 0.4f, [](float t) { return 0.2f * Onda(0, (300 + 200 * std::sin(t * 40)) * t) * 0.7f * Inviluppo(t, 0, 0.4f, 1.3f); });
        CreaSuono("ro_chiave", 0.4f, [](float t) { static const float m[] = { 1319, 1760 }; int n = std::min(1, (int)(t * 7)); return 0.2f * Onda(0, m[n] * t) * 0.7f * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("ro_porta", 0.6f, [](float t) { return 0.3f * Onda(3, (80 + 30 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f) + 0.12f * Rumore() * Inviluppo(t, 0, 0.6f, 2); });
        CreaSuono("ro_pozione", 1.0f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 1.0f, 1.5f) + 0.2f * Onda(0, (200 + 1800 * t) * t) * Inviluppo(t, 0, 0.8f, 1.2f); });
        CreaSuono("ro_tesoro", 0.4f, [](float t) { static const float m[] = { 880, 1109, 1319, 1760 }; int n = std::min(3, (int)(t * 10)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("ro_ahi", 0.15f, [](float t) { return 0.2f * Onda(2, (220 - 100 * t) * t) * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("ro_botola", 1.2f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 784, 1047, 1319 }; int n = std::min(6, (int)(t * 6)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 1.2f, 1); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Rocca Buia - Tema", 120, 8, "D5:2 A4:1 D5:1 F5:2 E5:1 D5:1 C5:2 A4:2 R:2 D5:1 E5:1 F5:1 G5:1 A5:2 G5:1 F5:1 E5:1 C5:1 D5:4",
                    "D4:2 A4:2 C4:2 G4:2 A#3:2 F4:2 A3:2 E4:2", "D2:1 A2:1 D3:1 A2:1 C2:1 G2:1 C3:1 G2:1", "K.h.S.hKK.h.S.hh", 0, 1),
            Componi("Rocca Buia - Nei sotterranei", 136, 8, "A4:1 C5:1 D5:1 E5:1 G5:1 E5:1 D5:2 C5:1 D5:1 E5:1 A4:1 C5:2 A4:2 G4:1 A4:1 C5:1 D5:1 E5:1 G5:1 A5:1 G5:1 E5:4",
                    "A3:1 E4:1 A4:1 E4:1 F3:1 C4:1 F4:1 C4:1", "A1:1 A2:1 E2:1 A2:1 F1:1 F2:1 C2:1 F2:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Rocca Buia - Le catacombe", 104, 8, "E5:2 G5:1 F#5:1 E5:2 B4:2 C5:1 D5:1 E5:1 D5:1 B4:4 E5:1 F#5:1 G5:1 A5:1 B5:2 A5:1 G5:1 F#5:1 D#5:1 E5:4",
                    "E4:2 B4:2 C4:2 G4:2 A3:2 E4:2 B3:2 F#4:2", "E2:1 B2:1 E3:1 B2:1 C2:1 G2:1 C3:1 G2:1", "K.h.S.h.K.h.S.ho"),
            Componi("Rocca Buia - Il trono buio", 148, 8, "D5:1 F5:1 A5:1 D6:1 C#6:1 A5:1 E5:2 F5:1 G5:1 A5:1 A#5:1 A5:2 F5:2 G5:1 F5:1 E5:1 D5:1 C#5:1 E5:1 A4:1 C#5:1 D5:4",
                    "D4:1 F4:1 A4:1 F4:1 A3:1 C#4:1 E4:1 C#4:1", "D2:1 D3:1 D2:1 D3:1 A1:1 A2:1 A1:1 A2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    Griglia g;
    std::vector<unsigned char> cose;   // per casella
    std::vector<Mostro> mostri;
    std::vector<Covo> covi;
    std::vector<Colpo> colpi;
    Vector2 eroe{ 0, 0 };              // in caselle
    Vector2 guarda{ 1, 0 };
    float salute = 1500, tColpo = 0, tPozione = 0, tFlusso = 0, tAhi = 0;
    int chiavi = 0, pozioni = 0, startX = 2, startY = 2;
    bool sinistra = false, cammina = false;
    std::vector<int> flusso;           // distanze dei mostri verso l'eroe
    float cella = 72;
    Vector2 cam{ 0, 0 };
    Texture2D tMuri{}, tCorsa[8]{}, tFermo{}, tLancia{}, tKO{}, tFesta{}, tMostro[3][2]{}, tCovo[3]{}, tCose[7]{}, tArma{}, tPorta{};
    std::string firma, firmaMuri;
    int classeDipinta = -1;

    // ---------------- grafica ----------------
    Persona Eroe(int k) const {
        Persona p;
        if (k == 0) { p.cappello = "cavaliere"; p.maglia = "#b8c0cc"; p.pantaloni = "#7a8290"; p.oggetto = "spada"; p.scudo = "#c8342a"; p.stileCapelli = 2; p.capelli = "#e8c060"; p.ciglia = true; }
        else if (k == 1) { p.cappello = "cappuccio"; p.coloreCappello = "#3a7a3a"; p.maglia = "#4a8a3a"; p.pantaloni = "#6a4a2a"; p.oggetto = "arco"; p.cintura = "#5a3a1a"; }
        else if (k == 2) { p.cappello = "mago"; p.coloreCappello = "#5a3ab0"; p.maglia = "#6a4ac8"; p.pantaloni = "#3a2a6a"; p.oggetto = "ampolla"; p.ciglia = true; p.stileCapelli = 1; p.capelli = "#c8c8d0"; }
        else { p.cappello = "giullare"; p.coloreCappello = "#e8342a"; p.maglia = "#ffd23a"; p.pantaloni = "#3a6ad8"; p.oggetto = "bastone"; }
        return p;
    }
    static void DipingiMostro(K& c, int k, const std::string& col, int fo) {
        float z = fo ? 6.0f : -6.0f;
        Ovale(c, 128, 238, 60, 12, "rgba(0,0,0,0.3)", 0, false);
        if (k == 0) {   // spettro: lenzuolo che svolazza
            c.beginPath(); c.moveTo(60, 220); c.lineTo(60, 120); c.quadraticCurveTo(64, 40, 128, 40); c.quadraticCurveTo(192, 40, 196, 120); c.lineTo(196, 220);
            for (int i = 0; i < 4; i++) c.quadraticCurveTo(180.0f - i * 34, 200 + (i % 2 ? z : -z) * 2, 162.0f - i * 34, 220);
            c.closePath(); c.fillStyle(lg(60, 40, 196, 220, { "#ffffff", col, sh(col, -0.25f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
            Ovale(c, 108, 110, 14, 22, "#1a1a2a"); Ovale(c, 150, 110, 14, 22, "#1a1a2a"); Ovale(c, 128, 160, 16, 12, "#1a1a2a");
            Arto(c, 70, 140, 30, 120 + z, 18, col);
        } else if (k == 1) {   // gnomaccio con la clava
            Arto(c, 104, 190, 96 + z, 234, 18, sh(col, -0.2f)); Arto(c, 150, 190, 158 - z, 234, 18, sh(col, -0.2f));
            Rett(c, 86, 120, 84, 84, 26, "#7a5a3a");
            Tondo(c, 128, 96, 48, col);
            Poli(c, { 84, 84, 40, 70, 86, 104 }, col); Poli(c, { 172, 84, 216, 70, 170, 104 }, col);
            Occhi(c, 128, 90, 20, 10, 0.4f, 0, "#ffd000"); Sopracciglia(c, 128, 74, 20, 18, 0.6f, OL); Bocca(c, 128, 120, 30, 4);
            Arto(c, 168, 140, 204, 110 + z, 14, col); Arto(c, 204, 110 + z, 226, 60 + z, 18, "#8a5a2a"); Tondo(c, 228, 54 + z, 16, "#8a5a2a");
        } else {   // diavoletto col forcone
            Poli(c, { 60, 200, 20, 220, 40, 200 }, col);
            Curva(c, 80, 190, 30, 200 + z, 28, 160, 6, OL);
            Arto(c, 108, 190, 100 + z, 234, 16, sh(col, -0.2f)); Arto(c, 148, 190, 156 - z, 234, 16, sh(col, -0.2f));
            Ovale(c, 128, 160, 46, 50, col);
            Tondo(c, 128, 96, 44, col);
            Poli(c, { 96, 70, 84, 30, 108, 60 }, "#f4e8d0"); Poli(c, { 160, 70, 172, 30, 148, 60 }, "#f4e8d0");
            Occhi(c, 128, 92, 18, 10, 0.5f, 0, "#ffe000"); Sopracciglia(c, 128, 76, 18, 18, 0.6f, OL); Bocca(c, 128, 118, 28, 2);
            Linea(c, 186, 220, 206, 40, 6, "#5a5a6a"); Poli(c, { 194, 50, 206, 14, 218, 50 }, "#8a8a9a"); Poli(c, { 184, 54, 190, 26, 198, 54 }, "#8a8a9a"); Poli(c, { 214, 54, 222, 26, 228, 54 }, "#8a8a9a");
        }
    }
    void PreparaGrafica() override {
        int k = Classe();
        std::string f = std::to_string(k);
        for (int i = 0; i < 3; i++) f += Esa(ColoreDi(Elem("mostri", i), "colore", HexS(COL_M[i])));
        if (f == firma && tPorta.id) return;
        firma = f;
        Persona p = Eroe(k);
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
        Libera(tLancia); tLancia = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 6, 0.5f); });
        Libera(tKO); tKO = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 4, 0.5f); });
        for (int m = 0; m < 3; m++) {
            std::string col = Esa(ColoreDi(Elem("mostri", m), "colore", HexS(COL_M[m])));
            for (int fo = 0; fo < 2; fo++) { Libera(tMostro[m][fo]); tMostro[m][fo] = Dipinto(256, 256, [&](K& c) { DipingiMostro(c, m, col, fo); }); }
            Libera(tCovo[m]); tCovo[m] = Dipinto(128, 128, [&](K& c) {
                Poli(c, { 10, 118, 20, 40, 64, 10, 108, 40, 118, 118 }, "#6a5a4a");
                for (int i = 0; i < 4; i++) Linea(c, 20, 50.0f + i * 18, 108, 50.0f + i * 18, 3, "#4a3a2a");
                Ovale(c, 64, 90, 26, 28, "#0a0808"); Alone(c, 64, 90, 30, col, 0.5f);
                Occhi(c, 64, 86, 12, 6, 0, 0, "#ff3a2a"); });
        }
        // arma della classe
        Libera(tArma); tArma = Dipinto(64, 64, [&](K& c) {
            if (k == 0) { Linea(c, 8, 32, 50, 32, 8, OL); Linea(c, 8, 32, 50, 32, 4, "#d8dde8"); Poli(c, { 50, 24, 62, 32, 50, 40 }, "#d8dde8"); Linea(c, 16, 22, 16, 42, 6, "#c8a040"); }
            else if (k == 1) { Linea(c, 4, 32, 54, 32, 4, "#8a5a2a"); Poli(c, { 54, 26, 64, 32, 54, 38 }, "#a8a8b8"); Poli(c, { 4, 26, 12, 32, 4, 38 }, "#e83a2a", false); }
            else if (k == 2) { Alone(c, 32, 32, 26, "#7aff8a", 0.7f); Tondo(c, 32, 34, 12, "#5ee07a"); Rett(c, 28, 14, 8, 10, 2, "#cde"); }
            else { for (int i = 0; i < 5; i++) { float a = -PI_F / 2 + i * TAU / 5; Linea(c, 32, 32, 32 + std::cos(a) * 24, 32 + std::sin(a) * 24, 6, "#ffd23a"); } Tondo(c, 32, 32, 9, "#e83a2a"); }
        });
        // oggetti
        for (int t = 1; t < 7; t++) {
            Libera(tCose[t]); tCose[t] = Dipinto(128, 128, [&](K& c) {
                if (t == CIBO) { Ovale(c, 64, 96, 50, 16, "#c8c8d8"); Ovale(c, 56, 72, 36, 26, "#c87a3a"); Lucido(c, 46, 62, 12, 6); Linea(c, 84, 72, 108, 52, 8, "#f4ead8"); Tondo(c, 110, 50, 8, "#f4ead8"); Tondo(c, 82, 86, 14, "#e83a3a"); }
                else if (t == CHIAVE) { Alone(c, 64, 64, 50, "#fff0a0", 0.4f); Tondo(c, 38, 64, 20, "#ffd23a"); Tondo(c, 38, 64, 8, "#5a3a10", false); Rett(c, 54, 58, 56, 12, 5, "#ffd23a"); Rett(c, 92, 68, 8, 16, 3, "#ffd23a"); }
                else if (t == POZIONE) { Alone(c, 64, 70, 46, "#9a7aff", 0.5f); Tondo(c, 64, 78, 30, "#7a4ad8"); Rett(c, 56, 30, 16, 24, 4, "#c8d0e0"); Rett(c, 52, 22, 24, 10, 4, "#8a5a2a"); Lucido(c, 52, 66, 8, 12); }
                else if (t == TESORO) { Rett(c, 16, 52, 96, 60, 10, "#8a4a1a"); c.beginPath(); c.moveTo(16, 58); c.quadraticCurveTo(64, 12, 112, 58); c.closePath(); c.fillStyle(V("#a85a2a")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke(); Rett(c, 56, 54, 16, 20, 3, "#ffd23a"); for (int i = 0; i < 4; i++) Tondo(c, 30.0f + i * 22, 50, 7, "#ffe04a", false); }
                else if (t == BOTOLA) { Rett(c, 10, 10, 108, 108, 10, "#3a2a1a"); for (int i = 0; i < 4; i++) Rett(c, 20, 24.0f + i * 22, 88, 14, 4, "#0a0806"); Alone(c, 64, 64, 50, "#6ad0ff", 0.35f); }
            });
        }
        Libera(tPorta); tPorta = Dipinto(128, 128, [](K& c) { Rett(c, 4, 4, 120, 120, 8, "#7a4a1a"); for (int i = 0; i < 5; i++) Rett(c, 10.0f + i * 22, 8, 18, 112, 4, "#9a5a2a"); Rett(c, 4, 30, 120, 12, 3, "#3a3a4a"); Rett(c, 4, 86, 120, 12, 3, "#3a3a4a"); Tondo(c, 64, 64, 12, "#ffd23a"); });
    }
    void PreparaMuri() {
        std::string f = Liv().dump() + std::to_string(g.L) + std::to_string(seme) + std::to_string(livello);
        if (f == firmaMuri && tMuri.id) return;
        firmaMuri = f;
        Libera(tMuri);
        Griglia gm = g; for (auto& v : gm.c) if (v == PORTA) v = 0;
        tMuri = DipingiMuri(gm, 48, 3, Esa(ColoreDi(Liv(), "pietra", Hex(0x8a7a6a))), Esa(ColoreDi(Liv(), "pavimento", Hex(0x2a2420))), (unsigned)(livello * 43 + 9));
    }

    // ---------------- livello ----------------
    int Idx(int x, int y) const { return y * g.L + x; }
    bool Solido(int x, int y) const { unsigned char v = g.Get(x, y); return v == MURO || v == PORTA; }
    void IniziaLivello() override {
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 41 : seme * 7919 + (uint64_t)livello * 131 + 29);
        g.Crea(49, 33, MURO); g.avvolgi = false;
        // stanze e corridoi
        struct St { int x, y, w, h; };
        std::vector<St> st;
        int ns = std::max(4, std::min(30, IntDi(Liv(), "stanze", 10)));
        for (int t = 0; (int)st.size() < ns && t < 800; t++) {
            St s{ 0, 0, r.I(4, 9), r.I(3, 7) };
            s.x = r.I(1, g.L - s.w - 2); s.y = r.I(1, g.A - s.h - 2);
            bool sov = false; for (auto& q : st) if (s.x < q.x + q.w + 1 && q.x < s.x + s.w + 1 && s.y < q.y + q.h + 1 && q.y < s.y + s.h + 1) sov = true;
            if (sov) continue;
            st.push_back(s);
            for (int y = s.y; y < s.y + s.h; y++) for (int x = s.x; x < s.x + s.w; x++) g.At(x, y) = PAVIMENTO;
        }
        std::sort(st.begin(), st.end(), [](const St& a, const St& b) { return a.x + a.y * 0.3f < b.x + b.y * 0.3f; });
        auto Centro = [](const St& s) { return std::make_pair(s.x + s.w / 2, s.y + s.h / 2); };
        std::vector<std::pair<int, int>> passaggi;   // caselle di corridoio (per le porte)
        auto Scava = [&](int x1, int y1, int x2, int y2) {
            int x = x1, y = y1;
            bool prima = r.P(0.5f);
            auto Metti = [&](int a, int b) { if (g.At(a, b) == MURO) { g.At(a, b) = PAVIMENTO; passaggi.push_back({ a, b }); } };
            if (prima) { while (x != x2) { Metti(x, y); x += x2 > x ? 1 : -1; } while (y != y2) { Metti(x, y); y += y2 > y ? 1 : -1; } }
            else { while (y != y2) { Metti(x, y); y += y2 > y ? 1 : -1; } while (x != x2) { Metti(x, y); x += x2 > x ? 1 : -1; } }
        };
        for (size_t i = 1; i < st.size(); i++) { auto a = Centro(st[i - 1]), b = Centro(st[i]); Scava(a.first, a.second, b.first, b.second); }
        for (int k = 0; k < (int)st.size() / 3; k++) { int a = r.I(0, (int)st.size() - 1), b = r.I(0, (int)st.size() - 1); auto p = Centro(st[a]), q = Centro(st[b]); Scava(p.first, p.second, q.first, q.second); }
        // partenza nella prima stanza, botola nella stanza piu' lontana
        startX = Centro(st[0]).first; startY = Centro(st[0]).second;
        cose.assign(g.c.size(), 0);
        auto d0 = g.Distanze(startX, startY, [&](int x, int y) { return !Solido(x, y); });
        int fx = startX, fy = startY, fd = -1;
        for (auto& s : st) { auto c = Centro(s); int v = d0[Idx(c.first, c.second)]; if (v > fd) { fd = v; fx = c.first; fy = c.second; } }
        cose[Idx(fx, fy)] = BOTOLA;
        // porte: su caselle di corridoio strette (muro ai due lati), lungo la strada per la botola
        int np = std::max(0, std::min(8, IntDi(Liv(), "porte", 2)));
        std::vector<std::pair<int, int>> strada;
        { int x = fx, y = fy; for (int k = 0; k < 2000 && !(x == startX && y == startY); k++) { strada.push_back({ x, y }); int dv = d0[Idx(x, y)]; bool mosso = false; for (int d = 0; d < 4; d++) { int nx = x + DX[d], ny = y + DY[d]; if (g.Dentro(nx, ny) && d0[Idx(nx, ny)] == dv - 1) { x = nx; y = ny; mosso = true; break; } } if (!mosso) break; } }
        int messe = 0;
        for (size_t i = 3; i + 3 < strada.size() && messe < np; i += std::max<size_t>(4, strada.size() / (np + 1))) {
            int x = strada[i].first, y = strada[i].second;
            bool stretto = (Solido(x - 1, y) && Solido(x + 1, y)) || (Solido(x, y - 1) && Solido(x, y + 1));
            bool corr = false; for (auto& p : passaggi) if (p.first == x && p.second == y) corr = true;
            if (!stretto || !corr) continue;
            g.At(x, y) = PORTA; messe++;
        }
        // chiavi: una per porta, sempre raggiungibile prima della porta (la si mette nella zona gia' aperta)
        std::vector<int> libere;
        for (int y = 1; y < g.A - 1; y++) for (int x = 1; x < g.L - 1; x++) if (g.At(x, y) == PAVIMENTO && !cose[Idx(x, y)] && std::abs(x - startX) + std::abs(y - startY) > 2) libere.push_back(Idx(x, y));
        for (size_t i = libere.size(); i > 1; i--) std::swap(libere[i - 1], libere[r.I(0, (int)i - 1)]);
        {
            Griglia aperta = g;
            for (int k = 0; k < messe; k++) {
                auto d = aperta.Distanze(startX, startY, [&](int x, int y) { unsigned char v = aperta.Get(x, y); return v != MURO && v != PORTA; });
                for (int v : libere) if (d[v] > 0 && !cose[v]) { cose[v] = CHIAVE; break; }
                // apre (nella copia) la porta raggiungibile piu' vicina
                int best = -1, bv = 1 << 30;
                for (int y = 0; y < g.A; y++) for (int x = 0; x < g.L; x++) if (aperta.At(x, y) == PORTA)
                    for (int dd = 0; dd < 4; dd++) { int nx = x + DX[dd], ny = y + DY[dd]; if (aperta.Dentro(nx, ny) && d[Idx(nx, ny)] >= 0 && d[Idx(nx, ny)] < bv) { bv = d[Idx(nx, ny)]; best = Idx(x, y); } }
                if (best >= 0) aperta.c[best] = PAVIMENTO;
            }
        }
        auto Metti = [&](int tipo, int n) { for (int v : libere) { if (n <= 0) break; if (cose[v]) continue; cose[v] = (unsigned char)tipo; n--; } };
        Metti(CIBO, std::max(0, std::min(20, IntDi(Liv(), "cibi", 4))));
        Metti(POZIONE, std::max(0, std::min(10, IntDi(Liv(), "pozioni", 2))));
        Metti(TESORO, std::max(0, std::min(30, IntDi(Liv(), "tesori", 5))));
        // covi: nelle stanze lontane dalla partenza
        covi.clear();
        int nc = std::max(0, std::min(30, IntDi(Liv(), "covi", 6))), tipo = std::max(0, std::min(2, IntDi(Liv(), "tipo", 0)));
        for (int v : libere) {
            if ((int)covi.size() >= nc) break;
            int x = v % g.L, y = v / g.L;
            if (cose[v] || std::abs(x - startX) + std::abs(y - startY) < 9) continue;
            bool vicino = false; for (auto& c : covi) if (std::abs(c.x - x) + std::abs(c.y - y) < 5) vicino = true;
            if (vicino) continue;
            int tp = r.P(0.6f) ? tipo : r.I(0, 2);
            covi.push_back({ x, y, tp, 3.0f + tp * 2, 1.0f + r.F() * 3 });
        }
        mostri.clear(); colpi.clear();
        if (livello == 0 && puntiDiControllo == 0) { chiavi = 0; pozioni = 0; }
        cam = { 0, 0 };
        Rinasci();
        PreparaMuri();
    }
    void Rinasci() override {
        eroe = { startX + 0.5f, startY + 0.5f };
        salute = NumDi(Gen(), "salute", 1500);
        // via i mostri vicini alla partenza
        mostri.erase(std::remove_if(mostri.begin(), mostri.end(), [&](const Mostro& m) { return Vector2Distance(m.p, eroe) < 8; }), mostri.end());
        colpi.clear();
        tAhi = 0; tPozione = 0;
        cam = { eroe.x * cella - 960, eroe.y * cella - (1080 + HUD) / 2 + HUD };
        LimitaCam();
    }
    void LimitaCam() {
        cam.x = std::max(0.0f, std::min(g.L * cella - 1920, cam.x));
        cam.y = std::max(-HUD, std::min(g.A * cella - 1080, cam.y));
    }
    // movimento con urti contro i muri (raggio r in caselle)
    bool Libero(Vector2 p, float r) const {
        for (int k = 0; k < 4; k++) { float x = p.x + (k % 2 ? r : -r), y = p.y + (k / 2 ? r : -r); if (Solido((int)std::floor(x), (int)std::floor(y))) return false; }
        return true;
    }
    void Muovi(Vector2& p, Vector2 d, float r) {
        Vector2 a = { p.x + d.x, p.y }; if (Libero(a, r)) p.x = a.x;
        Vector2 b = { p.x, p.y + d.y }; if (Libero(b, r)) p.y = b.y;
    }

    // ---------------- gioco ----------------
    float Vel() const { static const float v[4] = { 4.6f, 5.6f, 4.9f, 6.2f }; return v[Classe()]; }
    float Danno() const { static const float v[4] = { 3, 2, 2, 1.5f }; return v[Classe()]; }
    float Armatura() const { static const float v[4] = { 0.55f, 0.85f, 1.0f, 0.75f }; return v[Classe()]; }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        tColpo -= dt; tAhi -= dt;
        if (tPozione > 0) tPozione -= dt;
        salute -= NumDi(Gen(), "consumo", 1.0f) * dt;
        Vector2 dir = { p.x, p.y };
        if (std::fabs(dir.x) < 0.3f) dir.x = 0; if (std::fabs(dir.y) < 0.3f) dir.y = 0;
        float l = Vector2Length(dir);
        cammina = false;
        if (l > 0.01f) {
            dir = Vector2Scale(dir, 1 / l);
            guarda = { dir.x > 0.3f ? 1.0f : dir.x < -0.3f ? -1.0f : 0.0f, dir.y > 0.3f ? 1.0f : dir.y < -0.3f ? -1.0f : 0.0f };
            if (guarda.x != 0) sinistra = guarda.x < 0;
            if (!p.fuoco) { Muovi(eroe, Vector2Scale(dir, Vel() * vel * dt), 0.3f); cammina = true; }
        }
        // lancio
        if (p.fuoco && tColpo <= 0 && colpi.size() < 4) {
            Vector2 v = Vector2Normalize(guarda);
            float sp = Classe() == 1 ? 18.0f : 13.0f;
            colpi.push_back({ Vector2Add(eroe, Vector2Scale(v, 0.4f)), Vector2Scale(v, sp), 1.2f });
            tColpo = Classe() == 1 ? 0.22f : 0.3f; Suona("ro_lancio");
        }
        for (auto& c : colpi) {
            c.p = Vector2Add(c.p, Vector2Scale(c.v, dt)); c.vita -= dt;
            if (Solido((int)std::floor(c.p.x), (int)std::floor(c.p.y))) { c.vita = 0; continue; }
            for (auto& m : mostri) if (m.vita > 0 && Vector2Distance(m.p, c.p) < 0.5f) {
                m.vita -= Danno(); c.vita = Classe() == 3 ? c.vita : 0;   // il giullare trapassa
                Suona("ro_colpo");
                if (m.vita <= 0) { Punti(IntDi(Gen(), "puntiMostro", 10) * (1 + m.tipo), Schermo(m.p), Hex(0xffe066), 28); part.Esplosione(Schermo(m.p), ColoreDi(Elem("mostri", m.tipo), "colore", HexS(COL_M[m.tipo])), 14, 220, 6, 0.5f); }
                if (c.vita <= 0) break;
            }
            if (c.vita <= 0) continue;
            for (auto& cv : covi) if (cv.vita > 0 && std::fabs(cv.x + 0.5f - c.p.x) < 0.6f && std::fabs(cv.y + 0.5f - c.p.y) < 0.6f) {
                cv.vita -= Danno(); c.vita = 0; Suona("ro_colpo");
                if (cv.vita <= 0) { Suona("ro_covo"); Punti(IntDi(Gen(), "puntiCovo", 100), Schermo({ cv.x + 0.5f, cv.y + 0.5f }), Hex(0xffe066), 36); part.Esplosione(Schermo({ cv.x + 0.5f, cv.y + 0.5f }), Hex(0xa89a8a), 30, 320, 8, 0.8f); regista.Bersaglio(); }
                break;
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.vita <= 0; }), colpi.end());
        mostri.erase(std::remove_if(mostri.begin(), mostri.end(), [](const Mostro& m) { return m.vita <= 0; }), mostri.end());
        covi.erase(std::remove_if(covi.begin(), covi.end(), [](const Covo& c) { return c.vita <= 0; }), covi.end());
        // pozione
        if (p.bombaP && pozioni > 0) {
            pozioni--; tPozione = 0.8f; Suona("ro_pozione"); Scuoti(0.5f);
            float r = Classe() == 2 ? 14.0f : 9.0f;
            for (auto& m : mostri) if (Vector2Distance(m.p, eroe) < r) { m.vita = 0; punteggio += IntDi(Gen(), "puntiMostro", 10); }
            if (Classe() == 2) for (auto& cv : covi) if (Vector2Distance({ cv.x + 0.5f, cv.y + 0.5f }, eroe) < r) cv.vita = 0;
            mostri.erase(std::remove_if(mostri.begin(), mostri.end(), [](const Mostro& m) { return m.vita <= 0; }), mostri.end());
            covi.erase(std::remove_if(covi.begin(), covi.end(), [](const Covo& c) { return c.vita <= 0; }), covi.end());
        }
        // oggetti e porte
        int ex = (int)std::floor(eroe.x), ey = (int)std::floor(eroe.y);
        unsigned char& o = cose[Idx(ex, ey)];
        if (o && o != BOTOLA) {
            Vector2 q = Schermo({ ex + 0.5f, ey + 0.5f });
            if (o == CIBO) { salute += NumDi(Gen(), "cibo", 150); Suona("ro_cibo"); Scritta2("+" + std::to_string(IntDi(Gen(), "cibo", 150)), q, Hex(0x9aff9a), 34, 1.0f); }
            else if (o == CHIAVE) { chiavi++; Suona("ro_chiave"); }
            else if (o == POZIONE) { pozioni++; Suona("ro_chiave"); }
            else if (o == TESORO) { Suona("ro_tesoro"); Punti(IntDi(Gen(), "puntiTesoro", 250), q, Hex(0xffe066), 36); }
            part.Esplosione(q, Hex(0xffd23a), 14, 200, 5, 0.5f);
            o = 0;
        }
        if (chiavi > 0)
            for (int d = 0; d < 4; d++) {
                int nx = (int)std::floor(eroe.x + DX[d] * 0.45f), ny = (int)std::floor(eroe.y + DY[d] * 0.45f);
                if (g.Get(nx, ny) == PORTA) { ApriPorta(nx, ny); chiavi--; Suona("ro_porta"); break; }
            }
        if (cose[Idx(ex, ey)] == BOTOLA) { Suona("ro_botola"); Completa(); return; }
        // covi: sfornano mostri
        int maxm = std::max(1, std::min(60, IntDi(Liv(), "mostri", 16)));
        for (auto& cv : covi) {
            if (Vector2Distance({ cv.x + 0.5f, cv.y + 0.5f }, eroe) > 16) continue;
            cv.t -= dt;
            if (cv.t <= 0 && (int)mostri.size() < maxm) {
                cv.t = (2.2f + caso.F() * 2.0f) / (0.85f + 0.15f * regista.sfida);
                for (int d = 0; d < 4; d++) {
                    int nx = cv.x + DX[(d + (int)(caso.F() * 4)) % 4], ny = cv.y + DY[(d + (int)(caso.F() * 4)) % 4];
                    if (!Solido(nx, ny)) { const json& mj = Elem("mostri", cv.tipo); mostri.push_back({ { nx + 0.5f, ny + 0.5f }, cv.tipo, NumDi(mj, "vita", 1.0f + cv.tipo) }); break; }
                }
            }
        }
        // mostri: seguono il "flusso" verso l'eroe
        tFlusso -= dt;
        if (tFlusso <= 0 || flusso.size() != g.c.size()) { tFlusso = 0.3f; flusso = g.Distanze(ex, ey, [&](int x, int y) { return !Solido(x, y); }); }
        for (auto& m : mostri) {
            const json& mj = Elem("mostri", m.tipo);
            float v = NumDi(mj, "velocita", 2.6f) * vel * (0.85f + 0.15f * regista.sfida);
            int mx = (int)std::floor(m.p.x), my = (int)std::floor(m.p.y);
            Vector2 meta = eroe;
            if (Vector2Distance(m.p, eroe) > 1.5f) {
                int best = -1, bv = flusso[Idx(mx, my)] < 0 ? 1 << 30 : flusso[Idx(mx, my)];
                for (int d = 0; d < 4; d++) { int nx = mx + DX[d], ny = my + DY[d]; if (!g.Dentro(nx, ny)) continue; int q = flusso[Idx(nx, ny)]; if (q >= 0 && q < bv) { bv = q; best = d; } }
                if (best >= 0) meta = { mx + DX[best] + 0.5f, my + DY[best] + 0.5f };
            }
            Vector2 d = Vector2Subtract(meta, m.p);
            float dl = Vector2Length(d);
            if (dl > 0.05f) { Muovi(m.p, Vector2Scale(d, v * dt / dl), 0.28f); if (std::fabs(d.x) > 0.1f) m.vista = d.x > 0 ? 1 : -1; }
            // un po' di distanza fra i mostri
            m.tColpo -= dt;
            if (Vector2Distance(m.p, eroe) < 0.62f && m.tColpo <= 0) {
                m.tColpo = 0.6f;
                salute -= NumDi(mj, "danno", 10) * Armatura();
                if (tAhi <= 0) { Suona("ro_ahi"); tAhi = 0.25f; }
                if (m.tipo == 0) m.vita = 0;   // lo spettro si dissolve colpendo
            }
        }
        for (size_t i = 0; i < mostri.size(); i++) for (size_t j = i + 1; j < mostri.size(); j++) {
            Vector2 d = Vector2Subtract(mostri[j].p, mostri[i].p); float dl = Vector2Length(d);
            if (dl < 0.55f && dl > 0.001f) { Vector2 s = Vector2Scale(d, (0.55f - dl) * 0.5f / dl); Muovi(mostri[i].p, Vector2Negate(s), 0.28f); Muovi(mostri[j].p, s, 0.28f); }
        }
        mostri.erase(std::remove_if(mostri.begin(), mostri.end(), [](const Mostro& m) { return m.vita <= 0; }), mostri.end());
        if (salute <= 0) { salute = 0; Suona("sa_morte"); part.Esplosione(Schermo(eroe), Hex(0xff4a3a), 30, 320, 8, 0.8f); Perdi(); return; }
        regista.Osserva(dt, eroe.x / g.L, eroe.y / g.A, p.fuoco);
        Anima(dt);
    }
    void ApriPorta(int x, int y) {
        // apre la porta e quelle attaccate
        std::vector<int> pila = { Idx(x, y) };
        while (!pila.empty()) {
            int v = pila.back(); pila.pop_back();
            if (g.c[v] != PORTA) continue;
            g.c[v] = PAVIMENTO;
            part.Esplosione(Schermo({ v % g.L + 0.5f, v / g.L + 0.5f }), Hex(0x9a5a2a), 16, 220, 6, 0.6f);
            for (int d = 0; d < 4; d++) { int nx = v % g.L + DX[d], ny = v / g.L + DY[d]; if (g.Dentro(nx, ny) && g.At(nx, ny) == PORTA) pila.push_back(Idx(nx, ny)); }
        }
        PreparaMuri();
    }
    Vector2 Schermo(Vector2 m) const { return { m.x * cella - cam.x, m.y * cella - cam.y }; }
    void Anima(float dt) override {
        Vector2 vuole = { eroe.x * cella - 960, eroe.y * cella - (1080 + HUD) / 2 };
        cam = Vector2Lerp(cam, vuole, std::min(1.0f, dt * 6));
        LimitaCam();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p = Pilota2();
        // se spara da tanto senza abbattere niente, per un po' cammina
        if (p.fuoco) { tSparoVano += 1.0f / 60; if (punteggio != puntiVisti) { puntiVisti = punteggio; tSparoVano = 0; } }
        if (tSparoVano > 4) { tSparoVano = -2; }
        if (tSparoVano < 0) { tSparoVano += 1.0f / 60; if (tSparoVano >= 0) tSparoVano = 0; else { bool f = senzaSparo; senzaSparo = true; p = Pilota2(); senzaSparo = f; if (tSparoVano > -0.02f) tSparoVano = 0; } }
        return p;
    }
    float tSparoVano = 0; int puntiVisti = 0; bool senzaSparo = false;
    Pad Pilota2() {
        Pad p;
        int ex = (int)std::floor(eroe.x), ey = (int)std::floor(eroe.y);
        // mostri o covi vicini in linea (8 direzioni): spara
        auto InLinea = [&](Vector2 q, float raggio) -> int {
            Vector2 d = Vector2Subtract(q, eroe); float l = Vector2Length(d);
            if (l > raggio || l < 0.2f) return -1;
            float a = std::atan2(d.y, d.x); int k = ((int)std::round(a / (PI_F / 4)) + 8) % 8;
            float ak = k * PI_F / 4;
            if (std::fabs(std::sin(a - ak)) * l > 0.35f) return -1;
            // vista libera lungo la strada vera del colpo
            Vector2 u8 = Vector2Normalize({ (float)std::round(std::cos(ak)), (float)std::round(std::sin(ak)) });
            Vector2 s0 = Vector2Add(eroe, Vector2Scale(u8, 0.4f));
            for (float t = 0; t < l - 0.5f; t += 0.04f) { Vector2 s = Vector2Add(s0, Vector2Scale(u8, t)); if (Solido((int)std::floor(s.x), (int)std::floor(s.y))) return -1; }
            return k;
        };
        int k = -1; float bd = 1e9f;
        for (auto& m : mostri) { float dd = Vector2Distance(m.p, eroe); int kk = InLinea(m.p, 7); if (kk >= 0 && dd < bd) { bd = dd; k = kk; } }
        if (k < 0) for (auto& cv : covi) { Vector2 q = { cv.x + 0.5f, cv.y + 0.5f }; float dd = Vector2Distance(q, eroe); int kk = InLinea(q, 7); if (kk >= 0 && dd < bd) { bd = dd; k = kk; } }
        int vicini = 0; for (auto& m : mostri) if (Vector2Distance(m.p, eroe) < 2.5f) vicini++;
        if (vicini >= 4 && pozioni > 0) { p.bomba = p.bombaP = true; return p; }
        if (k >= 0 && !senzaSparo && (bd < 5 || salute > 300)) { p.x = std::cos(k * PI_F / 4); p.y = std::sin(k * PI_F / 4); p.fuoco = p.fuocoP = true; return p; }
        // dove andare: cibo se serve, poi botola; chiavi se la strada e' chiusa; covi da distruggere vicino
        auto dist = g.Distanze(ex, ey, [&](int x, int y) { return !Solido(x, y); });
        int meta = -1, bv = 1 << 30;
        auto Prova = [&](int i, int peso) { if (i >= 0 && dist[i] >= 0 && dist[i] + peso < bv) { bv = dist[i] + peso; meta = i; } };
        auto ProvaNo = [&](int i, int peso) { if (i != Idx(ex, ey)) Prova(i, peso); };
        for (int i = 0; i < (int)cose.size(); i++) {
            if (!cose[i]) continue;
            if (cose[i] == BOTOLA) Prova(i, 0);
            else if (cose[i] == CIBO) { if (salute < 600 || dist[i] < 8) Prova(i, salute < 600 ? -40 : 6); }
            else if (cose[i] == CHIAVE) Prova(i, chiavi > 0 ? 30 : -6);
            else if (dist[i] >= 0 && dist[i] < 8) Prova(i, 6);
        }
        if (chiavi > 0)
            for (int y = 0; y < g.A; y++) for (int x = 0; x < g.L; x++) if (g.At(x, y) == PORTA)
                for (int d = 0; d < 4; d++) { int nx = x + DX[d], ny = y + DY[d]; if (g.Dentro(nx, ny)) Prova(Idx(nx, ny), -5); }
        for (auto& cv : covi) for (int d = 0; d < 4; d++) { int nx = cv.x + DX[d] * 3, ny = cv.y + DY[d] * 3; if (g.Dentro(nx, ny) && !Solido(nx, ny) && dist[Idx(nx, ny)] >= 0 && dist[Idx(nx, ny)] < 7) ProvaNo(Idx(nx, ny), 8); }
        int dirc = -1;
        if (meta >= 0) {
            // vai verso la prossima casella del percorso
            if (meta == Idx(ex, ey)) {
                // vicino alla porta: spingi verso la porta
                for (int d = 0; d < 4; d++) if (g.Get(ex + DX[d], ey + DY[d]) == PORTA) dirc = d;
            } else dirc = VersoCasella(g, ex, ey, meta % g.L, meta / g.L, [&](int x, int y) { return !Solido(x, y); });
        }
        if (dirc >= 0) {
            Vector2 t = { ex + DX[dirc] + 0.5f, ey + DY[dirc] + 0.5f };
            // resta al centro del corridoio
            Vector2 d = Vector2Subtract(t, eroe);
            if (DX[dirc] != 0) d.y = (ey + 0.5f - eroe.y) * 3; else d.x = (ex + 0.5f - eroe.x) * 3;
            float l = Vector2Length(d); if (l > 0.01f) { p.x = d.x / l; p.y = d.y / l; }
        }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica(); PreparaMuri();
        if (!SfondoProprio()) DrawRectangle(0, 0, 1920, 1080, Hex(0x0a0808));
        DrawTexturePro(tMuri, { 0, 0, (float)tMuri.width, (float)tMuri.height }, { -cam.x, -cam.y, g.L * cella, g.A * cella }, { 0, 0 }, 0, WHITE);
        int x0 = std::max(0, (int)(cam.x / cella) - 1), x1 = std::min(g.L - 1, (int)((cam.x + 1920) / cella) + 1);
        int y0 = std::max(0, (int)(cam.y / cella) - 1), y1 = std::min(g.A - 1, (int)((cam.y + 1080) / cella) + 1);
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                Vector2 q = Schermo({ x + 0.5f, y + 0.5f });
                if (g.At(x, y) == PORTA) arcade::Sprite(tPorta, q.x, q.y, cella / 128.0f);
                unsigned char o = cose[Idx(x, y)];
                if (o) arcade::Sprite(tCose[o], q.x, q.y + (o == BOTOLA ? 0 : std::sin(tempo * 4 + x) * 3), cella / 128.0f * (o == BOTOLA ? 1.0f : 0.8f));
            }
        for (auto& cv : covi) { Vector2 q = Schermo({ cv.x + 0.5f, cv.y + 0.5f }); arcade::Sprite(tCovo[cv.tipo], q.x, q.y, cella / 128.0f * 1.05f); }
        for (size_t i = 0; i < mostri.size(); i++) {
            const Mostro& m = mostri[i];
            Vector2 q = Schermo(m.p);
            if (q.x < -100 || q.x > 2020 || q.y < -100 || q.y > 1180) continue;
            int fo = ((int)(tempo * 8) + (int)i) % 2;
            if (!DisegnaGrafica(Elem("mostri", m.tipo), q, cella * 0.95f, "corsa|fermo", tempo, m.vista < 0))
                arcade::Sprite(tMostro[m.tipo][fo], q.x, q.y - cella * 0.1f, cella / 256.0f * 1.15f, 0, m.tipo == 0 ? Hex(0xffffff, 220) : WHITE, m.vista < 0);
        }
        for (auto& c : colpi) { Vector2 q = Schermo(c.p); arcade::Sprite(tArma, q.x, q.y, cella / 64.0f * 0.6f, Classe() == 3 ? tempo * 900 : std::atan2(c.v.y, c.v.x) * RAD2DEG); }
        // eroe
        Vector2 pe = Schermo(eroe);
        float sc = cella * 1.45f / 256.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : tColpo > 0.1f ? "attacco" : cammina ? "corsa" : "fermo";
        if (!EroeProprio({ pe.x, pe.y - cella * 0.25f }, cella * 1.3f, an, sinistra)) {
            Texture2D t = InMorte() ? tKO : InFesta() ? tFesta : tColpo > 0.1f ? tLancia : cammina ? tCorsa[((int)(tempo * 12)) % 8] : tFermo;
            Color tinta = tAhi > 0.1f ? Hex(0xff9a9a) : WHITE;
            arcade::Sprite(t, pe.x, pe.y + cella * 0.42f - (246 - 128) * sc, sc, 0, tinta, sinistra);
        }
        // luce intorno all'eroe
        for (int k = 0; k < 16; k++) { float rr = 560 + k * 40; DrawRing(pe, rr, rr + 41, 0, 360, 64, Hex(0x000000, (unsigned char)std::min(190, 6 + k * 12))); }
        DrawRing(pe, 560 + 16 * 40, 2800, 0, 360, 64, Hex(0x000000, 190));
        if (tPozione > 0) DrawCircleV(pe, (0.8f - tPozione) * 1400, Hex(0xb89aff, (unsigned char)(200 * tPozione)));
    }
    void HudExtra() override {
        Color c = salute < 300 && ((int)(tempo * 4)) % 2 ? Hex(0xff4a3a) : Hex(0x9aff9a);
        Scritta("SALUTE " + std::to_string((int)std::ceil(salute)), 420, 46, 32, c, -1);
        Scritta("CHIAVI " + std::to_string(chiavi), 1250, 24, 24, Hex(0xffe066), -1);
        Scritta("POZIONI " + std::to_string(pozioni), 1250, 62, 24, Hex(0xc8a8ff), -1);
        Scritta("COVI " + std::to_string(covi.size()), 1450, 24, 24, Hex(0xffb08a), -1);
    }
    void StatoExtra(json& j) const override { j["chiavi"] = chiavi; j["pozioni"] = pozioni; }
    void RipristinaExtra(const json& j) override { chiavi = j.value("chiavi", 0); pozioni = j.value("pozioni", 0); }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 4, 0.24f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaRocca() { return std::unique_ptr<GiocoArcade>(new Rocca()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaRocca() { return sala::CreaRocca(); }
}  // namespace arcade
