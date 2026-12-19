// CIELI DI IERI - l'aereo resta al centro e il cielo gira attorno, epoca dopo epoca (genere del pilota del tempo, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// La Lancetta, aereo del tempo, vola sempre: con le frecce si sceglie la direzione e il cielo con le nuvole scorre
// tutto intorno. In ogni epoca (biplani di tela, caccia a elica, primi jet, jet coi missili, elicotteri, dischi volanti,
// navi del futuro) arrivano squadriglie da ogni lato: abbattuti abbastanza aerei compare la Nave Madre dell'epoca.
// Abbattila e la Lancetta salta all'epoca dopo. I paracadutisti si raccolgono al volo per i punti.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { CACCIA, BOMBARDIERE, MISSILE, MADRE, PARACADUTE, NTIPI };
const char* NOMI_N[NTIPI] = { "Caccia dell'epoca", "Bombardiere", "Missile", "Nave Madre", "Paracadutista" };
const char* COL_N[NTIPI] = { "#c8a05a", "#8a8a7a", "#e8e8e8", "#6a6a5a", "#ffd23a" };
const int PUNTI_N[NTIPI] = { 100, 600, 150, 5000, 1000 };
const char* EPOCHE[8] = { "1910 - Ali di tela", "1935 - Eliche d'argento", "1950 - I primi jet", "1970 - Jet e missili",
                          "1985 - Elicotteri", "2010 - Dischi volanti", "2080 - Cristalli volanti", "3000 - Oltre il tempo" };

struct Aereo { int tipo; float x, y, h, v, t = 0, tiro = 2; int vita = 1; bool via = false; float vx = 0, vy = 0; };
struct Colpo { float x, y, vx, vy; bool nemico; float t = 0; bool via = false; };

// aereo visto dall'alto, muso a destra, in una tela 192x192 (centro 96, 96). stile = epoca 0..7
void DipingiAereo(K& c, int stile, const std::string& col, const std::string& ali, float elica) {
    std::string sc = sh(col, -0.25f);
    switch (stile) {
    case 0:   // biplano: due ali, elica
        Rett(c, 66, 26, 30, 140, 10, ali); Rett(c, 92, 34, 22, 124, 8, sh(ali, 0.15f));
        Linea(c, 80, 40, 100, 40, 3, "#5a3a1a"); Linea(c, 80, 152, 100, 152, 3, "#5a3a1a");
        Rett(c, 30, 84, 120, 24, 12, col); Poli(c, { 30, 70, 48, 90, 48, 102, 30, 122 }, sc);
        Tondo(c, 120, 96, 10, "#3a2a1a"); break;
    case 1:   // caccia a elica
        Poli(c, { 70, 20, 110, 20, 104, 172, 70, 172 }, ali);
        Ovale(c, 92, 96, 70, 16, col); Poli(c, { 22, 74, 40, 92, 40, 100, 22, 118 }, sc);
        Ovale(c, 104, 96, 14, 8, "rgba(170,230,255,0.9)", 0, false); break;
    case 2:   // primo jet: ali a freccia
        Poli(c, { 112, 96, 60, 22, 46, 22, 70, 96, 46, 170, 60, 170 }, ali);
        Ovale(c, 96, 96, 76, 14, col); Poli(c, { 22, 76, 36, 96, 22, 116 }, sc);
        Ovale(c, 128, 96, 14, 7, "rgba(170,230,255,0.9)", 0, false); break;
    case 3:   // jet a delta
        Poli(c, { 150, 96, 40, 30, 40, 162 }, ali);
        Ovale(c, 100, 96, 72, 12, col); Poli(c, { 40, 80, 60, 96, 40, 112 }, sc);
        Ovale(c, 136, 96, 14, 6, "rgba(170,230,255,0.9)", 0, false); break;
    case 4:   // elicottero
        Ovale(c, 110, 96, 36, 26, col); Rett(c, 20, 90, 80, 12, 6, sc); Rett(c, 16, 78, 14, 36, 4, sh(col, -0.35f));
        Ovale(c, 126, 96, 16, 16, "rgba(170,230,255,0.9)", 0, false);
        c.save(); c.translate(108, 96); c.rotate(elica);
        for (int i = 0; i < 4; i++) { c.rotate(PI_F / 2); Rett(c, 0, -4, 80, 8, 4, "rgba(40,40,40,0.55)", false); }
        c.restore(); break;
    case 5:   // disco volante
        Tondo(c, 96, 96, 70, sh(col, -0.15f)); Tondo(c, 96, 96, 50, col, false);
        for (int i = 0; i < 8; i++) Tondo(c, 96 + std::cos(i * PI_F / 4 + elica) * 60, 96 + std::sin(i * PI_F / 4 + elica) * 60, 6, i % 2 ? "#ffe14a" : "#5af0ff", false);
        Tondo(c, 96, 96, 24, "rgba(170,240,255,0.9)"); break;
    case 6:   // cristallo volante
        Poli(c, { 170, 96, 96, 30, 30, 96, 96, 162 }, col); Poli(c, { 170, 96, 96, 64, 60, 96, 96, 128 }, sh(col, 0.3f), false);
        Alone(c, 96, 96, 40, ali, 0.4f); break;
    default:  // nave del tempo
        Poli(c, { 176, 96, 120, 60, 40, 40, 60, 96, 40, 152, 120, 132 }, col); Tondo(c, 110, 96, 18, ali);
        Alone(c, 40, 96, 30, ali, 0.6f); break;
    }
    Lucido(c, 84, 80, 18, 6, 0);
}

class Cieli : public Sala {
public:
    const char* Nome() const override { return "cieli"; }
    std::string Titolo() const override { return "Cieli di Ieri"; }
    std::string NomeEroe() const override { return "Lancetta"; }
    const char* Missione() const override { return "Vola di epoca in epoca e abbatti ogni Nave Madre!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta (anche in diagonale) o mouse: la Lancetta gira verso dove indichi. Vola sempre",
                 "Spazio / A / clic: spara davanti",
                 "La barra in alto si riempie con gli abbattimenti: poi arriva la Nave Madre, abbattila per cambiare epoca",
                 "Prendi al volo i paracadutisti: ognuno vale di piu' del precedente" };
    }
    json GeneralePredefinito() const override {
        return { { "scafo", "#f0f4ff" }, { "ali", "#d8342a" }, { "velocitaEroe", 430 }, { "giro", 3.6 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scafo", "Colore della Lancetta"), Cn("ali", "Colore delle ali"), N("velocitaEroe", "Velocita' della Lancetta", 200, 900, 10),
                             N("giro", "Velocita' di virata", 1, 8, 0.1, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* cieli[8] = { "#7ac8f0", "#8ab8e0", "#5aa0d8", "#e8a86a", "#4a7ab0", "#1a2a5a", "#5a3a8a", "#0a0a2a" };
        const char* nem[8] = { "#c8a05a", "#7a8a5a", "#a8a8b0", "#6a7a8a", "#4a6a3a", "#a8b0c0", "#7af0ff", "#ff7ad8" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", EPOCHE[k] }, { "epoca", k }, { "abbattimenti", 28 + 3 * k }, { "squadriglie", std::max(1.3, 2.7 - 0.18 * k) }, { "missili", k < 3 ? 0.0 : std::min(0.4, 0.1 + 0.05 * k) },
                          { "colpiMadre", 8 + 2 * k }, { "cielo", cieli[k] }, { "coloreNemici", nem[k] }, { "velocita", 1.0 + 0.04 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ Sc("epoca", "Epoca (forma degli aerei)", { "1910", "1935", "1950", "1970", "1985", "2010", "2080", "3000" }),
                             N("abbattimenti", "Abbattimenti prima della Nave Madre", 1, 200, 1), N("squadriglie", "Secondi fra le squadriglie", 0.4, 10, 0.1, "%.1f"),
                             N("missili", "Probabilita' dei missili (0..1)", 0, 1, 0.05, "%.2f"), N("colpiMadre", "Colpi per la Nave Madre", 1, 80, 1),
                             Cn("cielo", "Colore del cielo"), Cn("coloreNemici", "Colore degli aerei nemici") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Caccia e bombardieri dell'epoca, missili, la Nave Madre e i paracadutisti da salvare.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 50000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ci_sparo", "Sparo" }, { "ci_scoppio", "Aereo abbattuto" }, { "ci_tiro", "Sparo nemico" }, { "ci_missile", "Missile in arrivo" },
                 { "ci_madre", "Arriva la Nave Madre" }, { "ci_colpo", "Colpo sulla Nave Madre" }, { "ci_salvo", "Paracadutista preso" }, { "ci_tempo", "Salto nel tempo" } };
    }
    void CreaSuoni() override {
        CreaSuono("ci_sparo", 0.08f, [](float t) { return 0.12f * Onda(1, (1600 - 6000 * t) * t) * Inviluppo(t, 0, 0.08f, 2); });
        CreaSuono("ci_scoppio", 0.5f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.5f, 2) + 0.1f * Onda(0, (150 - 100 * t) * t) * Inviluppo(t, 0, 0.4f, 1.4f); });
        CreaSuono("ci_tiro", 0.1f, [](float t) { return 0.08f * Onda(2, (900 - 2000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("ci_missile", 0.6f, [](float t) { return 0.08f * Rumore() * Inviluppo(t, 0, 0.6f, 1.2f) + 0.06f * Onda(0, (400 + 800 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("ci_madre", 1.5f, [](float t) { return 0.14f * Onda(3, (std::fmod(t, 0.5f) < 0.25f ? 440 : 330) * t) * Inviluppo(t, 0, 1.5f, 1.2f); });
        CreaSuono("ci_colpo", 0.15f, [](float t) { return 0.14f * Onda(0, (500 - 800 * t) * t) * Inviluppo(t, 0, 0.15f, 2) + 0.08f * Rumore() * Inviluppo(t, 0, 0.08f, 2); });
        CreaSuono("ci_salvo", 0.5f, [](float t) { static const float m[] = { 659, 784, 1047, 1319 }; int n = std::min(3, (int)(t * 8)); return 0.16f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("ci_tempo", 1.6f, [](float t) { return 0.14f * Onda(0, (200 + 1600 * t * t) * t) * Inviluppo(t, 0, 1.6f, 1.1f) + 0.05f * Rumore() * Inviluppo(t, 0, 1.6f, 1.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Cieli - In volo", 140, 8, "C5:1 E5:1 G5:1 C6:2 B5:1 A5:1 G5:1 F5:1 A5:1 C6:1 F6:2 E6:1 D6:1 C6:1 B5:1 D6:1 G5:1 B5:1 D6:1 C6:2 G5:2",
                    "C4:2 F3:2 F3:2 G3:2 C4:2 F3:2 G3:2 C4:2", "C2:1 C3:1 F1:1 F2:1 F1:1 F2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Cieli - Le nuvole", 124, 8, "G5:2 E5:1 D5:1 C5:2 D5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:4 E5:1 G5:1 C6:1 B5:1 A5:1 G5:1 E5:1 D5:1 C5:4",
                    "C4:2 A3:2 F3:2 G3:2 C4:2 A3:2 F3:2 G3:2", "C2:1 A1:1 F1:1 G1:1 C2:1 A1:1 F1:1 G1:1", "K..hS..hK.KhS..h"),
            Componi("Cieli - Battaglia", 168, 8, "A5:1 A5:1 E5:1 A5:1 C6:1 B5:1 A5:1 E5:1 F5:1 F5:1 C5:1 F5:1 A5:1 G5:1 F5:1 E5:1 D5:1 E5:1 F5:1 G5:1 A5:1 B5:1 G#5:1 E5:1",
                    "A3:1 C4:1 F3:1 A3:1 D3:1 F3:1 E3:1 G#3:1", "A1:1 A2:1 F1:1 F2:1 D1:1 D2:1 E1:1 E2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Cieli - La Nave Madre", 150, 8, "D5:1 F5:1 A5:1 D6:1 C#6:1 A5:1 E5:1 A5:1 Bb5:1 G5:1 E5:1 C#5:1 D5:2 A4:2 D5:1 E5:1 F5:1 G5:1 A5:1 Bb5:1 C#6:1 E6:1 D6:4",
                    "D3:1 F3:1 A2:1 C#3:1 G2:1 Bb2:1 A2:1 C#3:1", "D1:1 D2:1 A0:1 A1:1 G0:1 G1:1 A0:1 A1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Aereo> nem;
    std::vector<Colpo> colpi;
    float wx = 0, wy = 0, ang = 0, tSparo = 0, tSquad = 2, tSalto = 0;
    int abbattuti = 0, madreColpi = 0, salvati = 0; bool madreFuori = false;
    Texture2D tMio{}, tNem[8][2]{}, tBomb[8]{}, tMadre[8]{}, tMiss{}, tPara{}, tNube[4]{};
    std::string firma;
    int Epoca() const { return Clamp(IntDi(Liv(), "epoca", livello % 8), 0, 7); }
    Vector2 S(float x, float y) const { return { 960 + x - wx, 588 + y - wy }; }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xf0f4ff))), al = Esa(ColoreDi(Gen(), "ali", Hex(0xd8342a)));
        std::string cn = Esa(ColoreDi(Liv(), "coloreNemici", Hex(0xc8a05a)));
        std::string f = sc + al + cn + std::to_string(Epoca());
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xc8a05a)));
        if (f == firma && tPara.id) return;
        firma = f;
        int e = Epoca();
        Libera(tMio); tMio = Dipinto(192, 192, [&](K& c) { DipingiAereo(c, 3, sc, al, 0); Tondo(c, 60, 96, 7, "#ffd23a", false); });
        for (int fr = 0; fr < 2; fr++) { Libera(tNem[e][fr]); tNem[e][fr] = Dipinto(192, 192, [&](K& c) { DipingiAereo(c, e, cn, sh(cn, 0.2f), fr * 0.7f); }); }
        Libera(tBomb[e]); tBomb[e] = Dipinto(256, 256, [&](K& c) {
            std::string b = Esa(ColoreDi(Elem("nemici", BOMBARDIERE), "colore", Hex(0x8a8a7a)));
            c.save(); c.translate(128, 128); c.scale(1.3f, 1.3f); c.translate(-96, -96); DipingiAereo(c, e == 4 ? 4 : e == 5 ? 5 : e < 2 ? 1 : 2, b, sh(b, 0.2f), 0.3f); c.restore();
            for (int i = 0; i < 2; i++) Tondo(c, 120, 70.0f + i * 116, 12, "#3a3a3a");
        });
        Libera(tMadre[e]); tMadre[e] = Dipinto(640, 320, [&](K& c) {
            std::string m = Esa(ColoreDi(Elem("nemici", MADRE), "colore", Hex(0x6a6a5a)));
            if (e <= 1) {   // dirigibile
                Ovale(c, 320, 160, 290, 110, m); Ovale(c, 320, 130, 240, 50, sh(m, 0.2f), 0, false);
                Rett(c, 250, 250, 140, 40, 14, sh(m, -0.3f));
                Poli(c, { 40, 160, 0, 60, 60, 120 }, sh(m, -0.2f)); Poli(c, { 40, 160, 0, 260, 60, 200 }, sh(m, -0.2f));
            } else if (e <= 3) {   // grande bombardiere
                Poli(c, { 600, 160, 360, 10, 300, 10, 330, 160, 300, 310, 360, 310 }, sh(m, 0.1f));
                Ovale(c, 330, 160, 290, 46, m); Poli(c, { 40, 100, 90, 160, 40, 220 }, sh(m, -0.2f));
                for (int i = 0; i < 4; i++) Tondo(c, 400, 60.0f + i * 66 + (i > 1 ? 68 : 0) - (i > 1 ? 0 : 0), 16, "#3a3a3a");
            } else if (e == 4) {   // elicottero gigante
                Ovale(c, 360, 160, 220, 90, m); Rett(c, 40, 140, 220, 40, 16, sh(m, -0.2f)); Tondo(c, 530, 160, 50, "rgba(170,230,255,0.9)");
            } else {   // astronave madre
                Tondo(c, 320, 160, 150, sh(m, -0.1f)); Tondo(c, 320, 160, 110, m, false);
                for (int i = 0; i < 12; i++) Tondo(c, 320 + std::cos(i * 0.52f) * 130, 160 + std::sin(i * 0.52f) * 130, 10, i % 2 ? "#ffe14a" : "#ff5a5a", false);
            }
            Alone(c, 470, 160, 40, "#ff5a3a", 0.7f);
            Tondo(c, 470, 160, 22, "#ff8a5a");
            Lucido(c, 260, 100, 60, 18, 0);
        });
        Libera(tMiss); tMiss = Dipinto(128, 64, [&](K& c) { Rett(c, 20, 24, 80, 16, 8, "#e8e8e8"); Poli(c, { 100, 24, 120, 32, 100, 40 }, "#d8342a"); Poli(c, { 20, 24, 8, 12, 30, 24 }, "#8a8a8a"); Poli(c, { 20, 40, 8, 52, 30, 40 }, "#8a8a8a"); });
        Libera(tPara); tPara = Dipinto(128, 160, [&](K& c) {
            c.beginPath(); c.arc(64, 60, 56, PI_F, 0); c.closePath(); c.fillStyle(V("#ffffff")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
            for (int i = 0; i < 4; i++) Rett(c, 8 + i * 28.0f, 30, 14, 30, 4, i % 2 ? "#ffd23a" : "#d8342a", false);
            for (int i = -1; i <= 1; i += 2) Linea(c, 64 + i * 54, 60, 64 + i * 8, 120, 2, "#3a3a3a");
            Tondo(c, 64, 116, 12, "#f5c49c"); Rett(c, 54, 124, 20, 26, 6, "#5a7a3a");
        });
        for (int i = 0; i < 4; i++) {
            Libera(tNube[i]); tNube[i] = Dipinto(384, 192, [&](K& c) {
                for (int k = 0; k < 7; k++) {
                    float x = 60 + k * 44 + Hash01(i * 13 + k) * 20, y = 110 - std::sin(k * 0.45f) * 40 + Hash01(i * 17 + k) * 20;
                    c.beginPath(); c.arc(x, y, 44 + 20 * Hash01(i * 7 + k), 0, 2 * PI_F); c.fillStyle(V("#ffffff")); c.fill();
                }
                c.beginPath(); c.ellipse(192, 140, 170, 30, 0, 0, 2 * PI_F); c.fillStyle(V("#e8eef8")); c.fill();
            });
        }
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        nem.clear(); colpi.clear();
        abbattuti = 0; madreFuori = false; madreColpi = 0; salvati = 0;
        wx = 0; wy = 0; ang = 0;
        tSalto = 1.5f;
        Rinasci();
    }
    void Rinasci() override {
        colpi.clear();
        for (auto& n : nem) if (n.tipo != MADRE) n.via = true;
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Aereo& n) { return n.via; }), nem.end());
        tSquad = 1.5f;
    }
    void StatoExtra(json& j) const override { j["abbattuti"] = abbattuti; }
    void RipristinaExtra(const json& j) override { abbattuti = j.value("abbattuti", 0); }

    void Squadriglia(float vel) {
        float a = caso.F(0, 2 * PI_F);
        float cx = wx + std::cos(a) * 1150, cy = wy + std::sin(a) * 720;
        float h = std::atan2(wy - cy, wx - cx) + caso.F(-0.4f, 0.4f);
        float u = caso.F();
        if (u < NumDi(Liv(), "missili", 0)) {
            Aereo m; m.tipo = MISSILE; m.x = cx; m.y = cy; m.h = h; m.v = 520 * vel; m.vita = 1; nem.push_back(m); Suona("ci_missile"); return;
        }
        if (u > 0.85f) { Aereo b; b.tipo = BOMBARDIERE; b.x = cx; b.y = cy; b.h = h; b.v = 160 * vel; b.vita = 4; b.tiro = 1.5f; nem.push_back(b); return; }
        if (caso.P(0.1f)) { Aereo p; p.tipo = PARACADUTE; p.x = cx; p.y = wy - 700; p.h = PI_F / 2; p.v = 50; nem.push_back(p); }
        int n = caso.I(3, 5);
        for (int i = 0; i < n; i++) {
            Aereo e; e.tipo = CACCIA; e.h = h; e.v = 330 * vel;
            e.x = cx - std::cos(h) * i * 90 + std::cos(h + PI_F / 2) * (i % 2 ? 50 : -50) * (i > 0);
            e.y = cy - std::sin(h) * i * 90 + std::sin(h + PI_F / 2) * (i % 2 ? 50 : -50) * (i > 0);
            e.t = -i * 0.15f; e.tiro = caso.F(1.5f, 4); nem.push_back(e);
        }
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float tiri = 3.4f / (0.85f + 0.3f * regista.sfida);
        if (tSalto > 0) tSalto -= dt;
        // ---- la Lancetta ----
        float voluto = ang; bool gira = false;
        if (p.mouseMosso || p.clic) { Vector2 d{ p.mouse.x - 960, p.mouse.y - 588 }; if (Vector2Length(d) > 40) { voluto = std::atan2(d.y, d.x); gira = true; } }
        else if (std::fabs(p.x) > 0.3f || std::fabs(p.y) > 0.3f) { voluto = std::atan2(p.y, p.x); gira = true; }
        if (gira) { float d = std::remainder(voluto - ang, 2 * PI_F), s = NumDi(Gen(), "giro", 3.6f) * dt; ang += std::fabs(d) < s ? d : (d > 0 ? s : -s); }
        ang = std::remainder(ang, 2 * PI_F);
        float ve = NumDi(Gen(), "velocitaEroe", 430);
        float dx = std::cos(ang) * ve * dt, dy = std::sin(ang) * ve * dt;
        wx += dx; wy += dy;
        for (auto& q : part.v) { q.p.x -= dx; q.p.y -= dy; }
        // ---- sparo ----
        tSparo -= dt;
        int miei = 0; for (auto& c : colpi) if (!c.nemico) miei++;
        if (p.fuoco && tSparo <= 0 && miei < 8) {
            tSparo = 0.1f;
            colpi.push_back({ wx + std::cos(ang) * 50, wy + std::sin(ang) * 50, std::cos(ang) * (1300 + ve), std::sin(ang) * (1300 + ve), false });
            Suona("ci_sparo");
        }
        // ---- squadriglie e Nave Madre ----
        int serve = std::max(1, IntDi(Liv(), "abbattimenti", 30));
        if (abbattuti >= serve && !madreFuori) {
            madreFuori = true; madreColpi = std::max(1, IntDi(Liv(), "colpiMadre", 8));
            Aereo m; m.tipo = MADRE; m.h = caso.P(0.5f) ? 0 : PI_F; m.x = wx - std::cos(m.h) * 1300; m.y = wy + caso.F(-300, 300); m.v = 130 * vel; m.vita = madreColpi; m.tiro = 2; nem.push_back(m);
            Suona("ci_madre"); Scritta2("ARRIVA LA NAVE MADRE!", { 960, 330 }, Hex(0xff7a5a), 52, 2.0f);
        }
        tSquad -= dt;
        int quanti = 0; for (auto& n : nem) if (n.tipo == CACCIA) quanti++;
        if (tSquad <= 0 && quanti < 14) { tSquad = NumDi(Liv(), "squadriglie", 3) * caso.F(0.6f, 1.3f) / (0.85f + 0.3f * regista.sfida); Squadriglia(vel); }
        // ---- nemici ----
        for (auto& n : nem) {
            if (n.via) continue;
            n.t += dt;
            if (n.t < 0) continue;
            float v = vel * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f;
            float ddx = wx - n.x, ddy = wy - n.y, d = std::max(1.0f, std::hypot(ddx, ddy));
            float verso = std::atan2(ddy, ddx);
            switch (n.tipo) {
            case CACCIA: {
                float df = std::remainder(verso - n.h, 2 * PI_F);
                n.h += Clamp(df, -1.0f, 1.0f) * (d < 400 ? 0.3f : 1.1f) * dt;
                n.tiro -= dt;
                if (n.tiro <= 0 && d < 900 && std::fabs(df) < 0.5f) { n.tiro = tiri * caso.F(0.8f, 1.5f); float sp = 420 * vel; colpi.push_back({ n.x, n.y, ddx / d * sp + std::cos(n.h) * n.v * 0.3f, ddy / d * sp + std::sin(n.h) * n.v * 0.3f, true }); Suona("ci_tiro"); }
                break;
            }
            case BOMBARDIERE:
                n.tiro -= dt;
                if (n.tiro <= 0 && d < 1000) { n.tiro = tiri * 0.9f; float sp = 300 * vel; colpi.push_back({ n.x, n.y, ddx / d * sp, ddy / d * sp, true }); }
                break;
            case MISSILE: { float df = std::remainder(verso - n.h, 2 * PI_F); n.h += Clamp(df, -1.0f, 1.0f) * 1.6f * dt; if (n.t > 7) n.via = true; break; }
            case MADRE:
                if (std::fabs(n.x - wx) > 1500) n.h = n.x < wx ? 0 : PI_F;
                n.tiro -= dt;
                if (n.tiro <= 0 && d < 1100) { n.tiro = tiri * 0.6f; for (int k = -1; k <= 1; k++) { float a = verso + k * 0.25f, sp = 330 * vel; colpi.push_back({ n.x, n.y, std::cos(a) * sp, std::sin(a) * sp, true }); } Suona("ci_tiro"); }
                break;
            case PARACADUTE: n.x += std::sin(n.t) * 30 * dt; break;
            }
            n.x += std::cos(n.h) * n.v * v * dt; n.y += std::sin(n.h) * n.v * v * dt;
            if (d > 2600 && n.tipo != MADRE) n.via = true;
            // urto con la Lancetta
            float r = n.tipo == MADRE ? 180.0f : n.tipo == BOMBARDIERE ? 70.0f : n.tipo == PARACADUTE ? 60.0f : 42.0f;
            if (d < r && tSalto <= 0) {
                if (n.tipo == PARACADUTE) { n.via = true; salvati++; int pt = std::min(5000, IntDi(Elem("nemici", PARACADUTE), "punti", 1000) * salvati); Punti(pt, S(n.x, n.y - 60), Hex(0xffe066), 34); Suona("ci_salvo"); continue; }
                Schianto(); return;
            }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.t += dt; c.x += c.vx * dt; c.y += c.vy * dt;
            if (c.t > 1.4f) { c.via = true; continue; }
            if (c.nemico) {
                if (tSalto <= 0 && std::hypot(c.x - wx, c.y - wy) < 26) { c.via = true; Schianto(); return; }
                continue;
            }
            for (auto& n : nem) {
                if (n.via || n.t < 0 || n.tipo == PARACADUTE) continue;
                float r = n.tipo == MADRE ? 190.0f : n.tipo == BOMBARDIERE ? 80.0f : 48.0f;
                if (std::hypot(c.x - n.x, c.y - n.y) < r) {
                    c.via = true;
                    if (--n.vita > 0) { Suona(n.tipo == MADRE ? "ci_colpo" : "ci_scoppio"); part.Esplosione(S(c.x, c.y), Hex(0xffffff), 6, 160, 4, 0.3f); if (n.tipo == MADRE) madreColpi = n.vita; break; }
                    Abbatti(n);
                    if (n.tipo == MADRE) { madreColpi = 0; Completa(); return; }
                    break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Aereo& n) { return n.via; }), nem.end());
        regista.Osserva(dt, 0.5f + 0.4f * std::cos(ang), 0.5f + 0.4f * std::sin(ang), p.fuoco);
    }
    void Abbatti(Aereo& n) {
        n.via = true;
        Color col = n.tipo == CACCIA ? ColoreDi(Liv(), "coloreNemici", Hex(0xc8a05a)) : ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0xc8a05a));
        Vector2 q = S(n.x, n.y);
        part.Esplosione(q, col, n.tipo == MADRE ? 80 : 20, n.tipo == MADRE ? 700.0f : 320.0f, 7, 0.8f);
        part.Esplosione(q, Hex(0xffb04a), n.tipo == MADRE ? 50 : 12, 260, 6, 0.6f);
        Suona("ci_scoppio");
        if (n.tipo == MADRE) { Scuoti(1.2f); Suona("ci_tempo"); }
        Punti(IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]), { q.x, q.y - 50 }, Hex(0xffe066), n.tipo == MADRE ? 60.0f : 30.0f);
        if (n.tipo == CACCIA || n.tipo == BOMBARDIERE || n.tipo == MISSILE) abbattuti++;
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione({ 960, 588 }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ 960, 588 }, ColoreDi(Gen(), "ali", Hex(0xd8342a)), 30, 400, 7, 1.0f);
        Suona("ci_scoppio");
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        const Aereo* b = nullptr; float best = 1e9f;
        for (auto& n : nem) {
            if (n.t < 0) continue;
            float d = std::hypot(n.x - wx, n.y - wy);
            if (n.tipo == PARACADUTE) d *= 0.5f;
            if (n.tipo == MADRE) d *= 0.6f;
            if (d < best) { best = d; b = &n; }
        }
        float voluto = ang + 0.3f;
        if (b) {
            float tt = best / 1700;
            float tx = b->x + std::cos(b->h) * b->v * tt, ty = b->y + std::sin(b->h) * b->v * tt;
            voluto = std::atan2(ty - wy, tx - wx);
            if (b->tipo != PARACADUTE && best < 260) voluto += 1.4f;   // troppo vicino: scarta
        }
        for (auto& c : colpi) if (c.nemico) {
            Vector2 rel{ wx - c.x, wy - c.y };
            float d = Vector2Length(rel);
            if (d < 360 && Vector2DotProduct(rel, { c.vx, c.vy }) > 0) {
                float lat = std::atan2(c.vy, c.vx) + PI_F / 2;
                if (std::cos(lat - ang) < 0) lat += PI_F;
                voluto = lat; break;
            }
        }
        for (auto& n : nem) if (n.tipo == MISSILE && std::hypot(n.x - wx, n.y - wy) < 300) { voluto = n.h + PI_F / 2; break; }
        p.x = std::cos(voluto); p.y = std::sin(voluto);
        p.fuoco = p.fuocoP = true;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x7ac8f0));
        int e = Epoca();
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, HUD, 1920, 1080 - HUD, Mescola(cielo, WHITE, 0.15f), Mescola(cielo, BLACK, 0.12f));
            if (e >= 5) Stelle(wx * 0.05f, wy * 0.05f, tempo, 120, HUD, ConAlfa(WHITE, 0.7f));
            // nuvole basse (lente)
            Nuvole(0.45f, 14, 0.45f, 0.75f, cielo);
        }
        // nemici
        for (auto& n : nem) {
            if (n.t < 0) continue;
            Vector2 q = S(n.x, n.y);
            if (q.x < -400 || q.x > 2320 || q.y < -300 || q.y > 1400) continue;
            float h = n.tipo == PARACADUTE ? 0 : n.h * RAD2DEG;
            if (DisegnaGrafica(Elem("nemici", n.tipo), q, n.tipo == MADRE ? 300 : n.tipo == BOMBARDIERE ? 160 : 90, "corsa|fermo", tempo, false)) continue;
            switch (n.tipo) {
            case CACCIA: arcade::Sprite(tNem[e][((int)(tempo * 12)) % 2], q.x, q.y, 0.55f, h); break;
            case BOMBARDIERE: arcade::Sprite(tBomb[e], q.x, q.y, 0.65f, h); break;
            case MISSILE: Bagliore(q.x - std::cos(n.h) * 40, q.y - std::sin(n.h) * 40, 26, Hex(0xffb04a, 200)); arcade::Sprite(tMiss, q.x, q.y, 0.6f, h); break;
            case MADRE: arcade::Sprite(tMadre[e], q.x, q.y, 0.75f, n.h > 1.5f ? 0 : 0, WHITE, n.h > 1.5f); break;
            case PARACADUTE: arcade::Sprite(tPara, q.x, q.y, 0.55f, std::sin(n.t * 2) * 10); break;
            }
        }
        for (auto& c : colpi) {
            Vector2 q = S(c.x, c.y);
            if (c.nemico) { Bagliore(q.x, q.y, 18, Hex(0xff5a3a, 200)); DrawCircleV(q, 6, Hex(0xffe0d0)); }
            else { Vector2 d = Vector2Normalize({ c.vx, c.vy }); LineaNeon({ q.x - d.x * 22, q.y - d.y * 22 }, q, 4, Hex(0xffe14a)); }
        }
        // la Lancetta
        if (!InMorte() && (tSalto <= 0 || ((int)(tempo * 10)) % 2)) {
            if (!EroeProprio({ 960, 588 }, 80, InFesta() ? "festa" : "fermo")) {
                Bagliore(960 - std::cos(ang) * 46, 588 - std::sin(ang) * 46, 30, Hex(0xffb04a, 180));
                arcade::Sprite(tMio, 960, 588, 0.6f, ang * RAD2DEG);
            }
        }
        // nuvole alte (veloci, velate)
        if (!SfondoProprio()) Nuvole(1.25f, 6, 0.3f, 1.3f, cielo, 77);
    }
    void Nuvole(float par, int n, float alfa, float scala, Color cielo, int seme0 = 0) {
        const float W = 2800, H = 1800;
        for (int i = 0; i < n; i++) {
            float x = Avvolgi(Hash01(seme0 + i * 5) * W - wx * par, W) - 440;
            float y = Avvolgi(Hash01(seme0 + i * 5 + 1) * H - wy * par, H) - 360;
            float s = scala * (0.7f + 0.6f * Hash01(seme0 + i * 5 + 2));
            arcade::Sprite(tNube[i % 4], x, y, s, 0, ConAlfa(Mescola(WHITE, cielo, 0.15f), alfa));
        }
    }
    void HudExtra() override {
        int serve = std::max(1, IntDi(Liv(), "abbattimenti", 30));
        Scritta(madreFuori ? "NAVE MADRE" : "ABBATTUTI", 430, 26, 22, madreFuori ? Hex(0xff7a5a) : Hex(0x8ad8ff), -1);
        DrawRectangleRounded({ 430, 50, 240, 20 }, 0.5f, 6, Hex(0x1a2a3a));
        float f = madreFuori ? (float)madreColpi / std::max(1, IntDi(Liv(), "colpiMadre", 8)) : std::min(1.0f, (float)abbattuti / serve);
        DrawRectangleRounded({ 430, 50, 240 * f, 20 }, 0.5f, 6, madreFuori ? Hex(0xff5a3a) : Hex(0x5ad8ff));
        if (salvati > 0) { arcade::Sprite(tPara, 1280, 50, 0.3f); Scritta("x " + std::to_string(salvati), 1310, 50, 26, Hex(0xffd23a), -1); }
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tMio, x, y, 0.2f * s, -90); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaCieli() { return std::unique_ptr<GiocoArcade>(new Cieli()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaCieli() { return sala::CreaCieli(); }
}  // namespace arcade
