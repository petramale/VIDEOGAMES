// ROTTA PRISMATICA - sparatutto a scorrimento orizzontale con la barra dei potenziamenti (genere della barra delle capsule, 1985).
// Gioco originale di Mario Petramale - Elvantis.
//
// La nave Prisma attraversa i mondi di cristallo del Regno Opaco. Le squadriglie rosse e i Lucciolosi lasciano
// capsule arancioni: ogni capsula sposta la luce sulla barra in basso (Velocita', Missile, Doppio, Laser, Ombra,
// Scudo) e con il tasto bomba si prende il potenziamento acceso. Le Ombre sono due navette di luce che seguono la
// scia della Prisma e sparano con lei. Montagne di cristallo, giardini di cristalli da spaccare, basi con i
// portelli, e in fondo a ogni mondo la Corazza: si buttano giu' i suoi scudi e si colpisce il nucleo.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { GIRANDOLA, LUCCIOLOSO, SALTARO, TORRETTA, PORTELLO, NIBBIO, CRISTALLO, CORAZZA, NTIPI };
const char* NOMI_N[NTIPI] = { "Girandola", "Luccioloso", "Saltaro", "Torretta", "Portello", "Nibbio", "Cristallo", "Corazza" };
const char* COL_N[NTIPI] = { "#5ab8ff", "#ff5a3a", "#8ad84a", "#a8a8c8", "#6a6a9a", "#d85ad8", "#7af0ff", "#4a5a8a" };
const int PUNTI_N[NTIPI] = { 100, 300, 150, 200, 500, 80, 50, 5000 };
const char* NOMI_POT[6] = { "VELOCITA'", "MISSILE", "DOPPIO", "LASER", "OMBRA", "SCUDO" };
const char* NOMI_SEZ[4] = { "Spazio aperto", "Montagne di cristallo", "Giardino dei cristalli", "La base" };
constexpr float PASSO = 40, LSEZ = 3000;
constexpr int NSEZ = 4;
constexpr float BOSSX = NSEZ * LSEZ;          // qui la telecamera si ferma: arena della Corazza
constexpr int NP = (int)((BOSSX + 2400) / PASSO) + 4;
constexpr int SCIA = 64;

struct Ogg { int tipo; float x, y, vx = 0, vy = 0, t = 0; int vita = 1, gruppo = -1; bool rosso = false, via = false, sotto = true; float tiro = 2; };
struct Colpo { float x, y, vx, vy; int tipo; bool nemico; bool via = false; float t = 0; };   // tipo: 0 normale, 1 laser, 2 missile
struct Capsula { float x, y; bool via = false; };

class Prismatica : public Sala {
public:
    const char* Nome() const override { return "prismatica"; }
    std::string Titolo() const override { return "Rotta Prismatica"; }
    std::string NomeEroe() const override { return "Prisma"; }
    const char* Missione() const override { return "Attraversa i mondi di cristallo e spegni il nucleo di ogni Corazza!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta: muovi la nave Prisma.  Spazio / A / clic: spara",
                 "Le capsule arancioni accendono la barra in basso: Z / X / B / clic destro prende il potenziamento acceso",
                 "Velocita', Missile (corre sul suolo), Doppio o Laser, Ombra (fino a due navette che seguono la scia), Scudo",
                 "Le squadriglie rosse distrutte tutte lasciano una capsula. In fondo: abbatti gli scudi della Corazza e colpisci il nucleo" };
    }
    json GeneralePredefinito() const override {
        return { { "scafo", "#f0f4ff" }, { "ali", "#8a5aff" }, { "vetro", "#5af0ff" }, { "velocitaEroe", 330 }, { "ombre", 2 }, { "scudo", 5 }, { "capsuleRosse", 1 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scafo", "Colore dello scafo"), Cn("ali", "Colore delle ali"), Cn("vetro", "Colore del vetro"),
                             N("velocitaEroe", "Velocita' di partenza della nave", 150, 700, 10), N("ombre", "Ombre al massimo", 0, 4, 1),
                             N("scudo", "Colpi che regge lo scudo", 1, 20, 1), N("capsuleRosse", "Capsule dalle squadriglie rosse", 0, 3, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Il Mondo Ametista", "Le Guglie di Quarzo", "Il Mare di Opale", "La Foresta di Smeraldo", "Le Caverne di Rubino",
                                "Il Ghiacciaio di Diamante", "La Nebbia di Zaffiro", "Il Cuore del Regno Opaco" };
        const char* cieli[8] = { "#1a0a3a", "#0a1a3a", "#0a2a3a", "#0a2a1a", "#2a0a1a", "#1a2a3a", "#0a0a2a", "#1a0a1a" };
        const char* cri[8] = { "#b07aff", "#e0e8ff", "#7affe0", "#5aff8a", "#ff5a7a", "#c8f8ff", "#5a8aff", "#ffb04a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "scorrimento", 150 + 8 * k }, { "ondate", std::max(1.4, 2.8 - 0.18 * k) }, { "tiri", std::max(0.9, 2.6 - 0.2 * k) },
                          { "scudiBoss", std::min(6, 3 + k / 2) }, { "colpiBoss", 8 + 2 * k }, { "cielo", cieli[k] }, { "cristallo", cri[k] },
                          { "velocita", 1.0 + 0.03 * k }, { "bonus", 3000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("scorrimento", "Velocita' di scorrimento", 60, 400, 5), N("ondate", "Secondi fra una squadriglia e l'altra", 0.5, 8, 0.1, "%.1f"),
                             N("tiri", "Secondi fra i tiri di un nemico", 0.4, 8, 0.1, "%.1f"), N("scudiBoss", "Scudi davanti al nucleo della Corazza", 0, 8, 1),
                             N("colpiBoss", "Colpi per spegnere il nucleo", 1, 60, 1), Cn("cielo", "Colore del cielo"), Cn("cristallo", "Colore dei cristalli") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Girandole in squadriglia, Lucciolosi con la capsula, Saltari, Torrette, Portelli, Nibbi, Cristalli e la Corazza.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 20000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "pr_sparo", "Sparo" }, { "pr_laser", "Laser" }, { "pr_missile", "Missile" }, { "pr_scoppio", "Esplosione" }, { "pr_capsula", "Capsula presa" },
                 { "pr_potere", "Potenziamento" }, { "pr_tiro", "Tiro nemico" }, { "pr_scudo", "Scudo colpito" }, { "pr_cristallo", "Cristallo spaccato" },
                 { "pr_allarme", "Arriva la Corazza" }, { "pr_nucleo", "Nucleo spento" } };
    }
    void CreaSuoni() override {
        CreaSuono("pr_sparo", 0.09f, [](float t) { return 0.12f * Onda(1, (2200 - 9000 * t) * t) * Inviluppo(t, 0, 0.09f, 2); });
        CreaSuono("pr_laser", 0.2f, [](float t) { return 0.1f * Onda(2, (3200 - 4000 * t) * t) * Inviluppo(t, 0, 0.2f, 1.5f); });
        CreaSuono("pr_missile", 0.3f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.3f, 1.6f) + 0.05f * Onda(0, (300 + 400 * t) * t) * Inviluppo(t, 0, 0.3f, 1.2f); });
        CreaSuono("pr_scoppio", 0.45f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.45f, 2) + 0.1f * Onda(0, (160 - 100 * t) * t) * Inviluppo(t, 0, 0.4f, 1.4f); });
        CreaSuono("pr_capsula", 0.3f, [](float t) { static const float m[] = { 784, 1047, 1319 }; int n = std::min(2, (int)(t * 10)); return 0.16f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.3f, 1.2f); });
        CreaSuono("pr_potere", 0.7f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 1319, 1568 }; int n = std::min(5, (int)(t * 9)); return 0.16f * Onda(1, m[n] * t) * Inviluppo(t, 0, 0.7f, 1.2f); });
        CreaSuono("pr_tiro", 0.15f, [](float t) { return 0.08f * Onda(2, (700 - 1600 * t) * t) * Inviluppo(t, 0, 0.15f, 1.6f); });
        CreaSuono("pr_scudo", 0.25f, [](float t) { return 0.14f * Onda(0, (1400 + 600 * std::sin(t * 80)) * t) * Inviluppo(t, 0, 0.25f, 1.5f); });
        CreaSuono("pr_cristallo", 0.3f, [](float t) { return 0.12f * Onda(0, 2600 * t) * Inviluppo(t, 0, 0.3f, 2.5f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("pr_allarme", 1.6f, [](float t) { return 0.14f * Onda(3, (std::fmod(t, 0.4f) < 0.2f ? 880 : 660) * t) * Inviluppo(t, 0, 1.6f, 1.2f); });
        CreaSuono("pr_nucleo", 2.0f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 2.0f, 1.4f) + 0.2f * Onda(0, (90 - 40 * t) * t) * Inviluppo(t, 0, 1.8f, 1.2f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Prisma - Partenza", 148, 8, "E5:1 B5:1 E6:1 D6:1 B5:1 A5:1 B5:2 G5:1 A5:1 B5:1 D6:1 E6:2 B5:2 C6:1 B5:1 A5:1 G5:1 F#5:1 G5:1 A5:1 B5:1 E5:4",
                    "E4:1 G4:1 C4:1 E4:1 G3:1 B3:1 D4:1 F#4:1", "E2:1 E3:1 C2:1 C3:1 G1:1 G2:1 D2:1 D3:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Prisma - Montagne di cristallo", 156, 8, "A5:1 C6:1 E6:1 A5:1 G5:1 B5:1 D6:1 G5:1 F5:1 A5:1 C6:1 F5:1 E5:2 G#5:2 A5:1 B5:1 C6:1 D6:1 E6:1 D6:1 C6:1 B5:1 A5:4",
                    "A3:1 C4:1 G3:1 B3:1 F3:1 A3:1 E3:1 G#3:1", "A1:1 A2:1 G1:1 G2:1 F1:1 F2:1 E1:1 E2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Prisma - Giardino", 132, 8, "D5:2 F#5:1 A5:1 B5:2 A5:1 F#5:1 G5:2 E5:2 F#5:1 A5:1 D6:1 C#6:1 B5:1 A5:1 F#5:1 E5:1 D5:4",
                    "D4:2 B3:2 G3:2 A3:2 D4:2 B3:2 G3:2 A3:2", "D2:1 B1:1 G1:1 A1:1 D2:1 B1:1 G1:1 A1:1", "K.h.S.h.K.hKS.hh"),
            Componi("Prisma - La Corazza", 176, 8, "C6:1 C6:1 Bb5:1 C6:1 Eb6:1 C6:1 Bb5:1 G5:1 Ab5:1 Ab5:1 G5:1 Ab5:1 C6:2 G5:2 F5:1 G5:1 Ab5:1 C6:1 B5:1 G5:1 D5:1 B4:1 C5:4",
                    "C4:1 Eb4:1 G4:1 Eb4:1 Ab3:1 C4:1 G3:1 B3:1", "C2:1 C3:1 C2:1 C3:1 Ab1:1 Ab2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<float> suolo, tetto;
    std::vector<Ogg> ogg;
    std::vector<Colpo> colpi;
    std::vector<Capsula> caps;
    Vector2 scia[SCIA];
    int sciaI = 0;
    float camX = 0, px = 320, py = 560, tSparo = 0, tMissile = 0, tOndata = 2, tBoss = 0;
    int sezione = 0, prossimoGruppo = 0;
    // potenziamenti
    int cap = 0, velLiv = 0, arma = 0, ombre = 0, scudo = 0; bool missile = false;
    // la Corazza
    bool bossAttivo = false, bossVinto = false; float bx = 2200, by = 560, bTiro = 2, bFlash = 0;
    std::vector<int> scudiBoss; int nucleo = 0;
    std::vector<int> gruppoVivi, gruppoTot;
    Texture2D tNave{}, tOmbra{}, tNem[NTIPI][2]{}, tCaps{};
    std::string firma;

    float Suolo(float x) const { float i = x / PASSO; int a = Clamp((int)i, 0, NP - 2); float t = Clamp(i - a, 0.0f, 1.0f); return suolo[a] + (suolo[a + 1] - suolo[a]) * t; }
    float Tetto(float x) const { float i = x / PASSO; int a = Clamp((int)i, 0, NP - 2); float t = Clamp(i - a, 0.0f, 1.0f); return tetto[a] + (tetto[a + 1] - tetto[a]) * t; }
    int Sez(float x) const { return Clamp((int)(x / LSEZ), 0, NSEZ - 1); }
    float VelNave() const { return NumDi(Gen(), "velocitaEroe", 330) * (1 + 0.28f * velLiv); }
    int MaxOmbre() const { return Clamp(IntDi(Gen(), "ombre", 2), 0, 4); }
    Vector2 PosOmbra(int i) const { return scia[(sciaI - 1 - (i + 1) * 14 + SCIA * 4) % SCIA]; }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xf0f4ff))), al = Esa(ColoreDi(Gen(), "ali", Hex(0x8a5aff))), ve = Esa(ColoreDi(Gen(), "vetro", Hex(0x5af0ff)));
        std::string f = sc + al + ve;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x5ab8ff)));
        if (f == firma && tCaps.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x5ab8ff))); };
        Libera(tNave); tNave = Dipinto(256, 128, [&](K& c) {
            DipingiNave(c, 140, 62, 0.95f, sc, al, ve, 3);
            Poli(c, { 60, 40, 110, 62, 60, 84 }, "rgba(255,255,255,0.0)", false);
        });
        Libera(tOmbra); tOmbra = Dipinto(128, 128, [&](K& c) {
            Alone(c, 64, 64, 60, ve, 0.55f);
            Ovale(c, 64, 64, 34, 24, "#ff7a2a");
            Ovale(c, 64, 64, 22, 14, "#ffd23a", false);
            Lucido(c, 54, 54, 10, 6);
        });
        Libera(tCaps); tCaps = Dipinto(128, 96, [&](K& c) {
            Alone(c, 64, 48, 50, "#ffb04a", 0.5f);
            Rett(c, 22, 22, 84, 52, 24, "#ff8a1a");
            Rett(c, 40, 30, 48, 14, 7, "#ffe08a", false);
            Lucido(c, 40, 36, 10, 5);
        });
        for (int fr = 0; fr < 2; fr++) {
            float a = fr ? 1 : 0;
            Libera(tNem[GIRANDOLA][fr]); tNem[GIRANDOLA][fr] = Dipinto(128, 128, [&](K& c) {
                c.save(); c.translate(64, 64); c.rotate(a * 0.4f);
                for (int i = 0; i < 4; i++) { c.save(); c.rotate(i * PI_F / 2); c.beginPath(); c.moveTo(0, 0); c.quadraticCurveTo(40, -30, 52, 0); c.quadraticCurveTo(30, 6, 0, 0);
                    c.fillStyle(V(i % 2 ? C(GIRANDOLA) : sh(C(GIRANDOLA), 0.3f))); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke(); c.restore(); }
                c.restore();
                Tondo(c, 64, 64, 16, "#ffffff"); Occhi(c, 64, 64, 8, 4, 0, 0, "#1a1a2a");
            });
            Libera(tNem[LUCCIOLOSO][fr]); tNem[LUCCIOLOSO][fr] = Dipinto(128, 128, [&](K& c) {
                Alone(c, 64, 64, 58, C(LUCCIOLOSO), 0.35f + 0.2f * a);
                Ovale(c, 50, 40 - 6 * a, 26, 14, "rgba(220,240,255,0.8)"); Ovale(c, 78, 40 - 6 * a, 26, 14, "rgba(220,240,255,0.8)");
                Ovale(c, 64, 70, 36, 28, C(LUCCIOLOSO));
                Ovale(c, 64, 84, 24, 12, "#ffd23a", false);
                Occhi(c, 64, 62, 22, 9, -1, 0.2f, "#1a1a2a");
                Lucido(c, 50, 54, 9, 5);
            });
            Libera(tNem[SALTARO][fr]); tNem[SALTARO][fr] = Dipinto(128, 128, [&](K& c) {
                Arto(c, 40, 80, 24 - 6 * a, 118, 9, sh(C(SALTARO), -0.3f)); Arto(c, 88, 80, 104 + 6 * a, 118, 9, sh(C(SALTARO), -0.3f));
                Ovale(c, 64, 66, 44, 34, C(SALTARO));
                Rett(c, 34, 40, 60, 14, 6, "#3a3a4a", false);
                Occhi(c, 64, 62, 20, 9, -1, 0.1f, "#1a1a2a");
                Lucido(c, 46, 52, 10, 6);
            });
            Libera(tNem[TORRETTA][fr]); tNem[TORRETTA][fr] = Dipinto(128, 128, [&](K& c) {
                Rett(c, 20, 76, 88, 48, 10, sh(C(TORRETTA), -0.2f));
                c.beginPath(); c.arc(64, 80, 36, PI_F, 0); c.closePath(); c.fillStyle(V(C(TORRETTA))); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
                Tondo(c, 64, 64, 10, a ? "#ff5a3a" : "#ffd23a");
                Lucido(c, 48, 56, 9, 5);
            });
            Libera(tNem[PORTELLO][fr]); tNem[PORTELLO][fr] = Dipinto(192, 128, [&](K& c) {
                Rett(c, 10, 40, 172, 84, 14, C(PORTELLO));
                Rett(c, 46, 20 - 14 * a, 100, 34, 8, sh(C(PORTELLO), 0.25f));
                for (int i = 0; i < 4; i++) Tondo(c, 36 + i * 40.0f, 92, 8, i % 2 ? "#ffd23a" : "#5af0ff", false);
                Lucido(c, 40, 56, 14, 6);
            });
            Libera(tNem[NIBBIO][fr]); tNem[NIBBIO][fr] = Dipinto(128, 128, [&](K& c) {
                Poli(c, { 20, 64, 90, 30 + 8 * a, 76, 64, 90, 98 - 8 * a }, C(NIBBIO));
                Ovale(c, 76, 64, 26, 14, sh(C(NIBBIO), 0.25f));
                Tondo(c, 68, 64, 7, "#ffffff"); Tondo(c, 66, 64, 3, "#1a1a2a", false);
            });
            Libera(tNem[CRISTALLO][fr]); tNem[CRISTALLO][fr] = Dipinto(128, 128, [&](K& c) {
                Poli(c, { 64, 6, 112, 48, 96, 120, 32, 120, 16, 48 }, C(CRISTALLO));
                Poli(c, { 64, 6, 80, 48, 64, 120, 48, 48 }, sh(C(CRISTALLO), 0.35f), false);
                Linea(c, 16, 48, 112, 48, 3, "rgba(255,255,255,0.7)");
                if (fr) { Linea(c, 40, 60, 60, 90, 4, "#1a1a2a"); Linea(c, 60, 90, 54, 110, 4, "#1a1a2a"); }
                Lucido(c, 44, 34, 10, 6);
            });
        }
        // la Corazza: grande nave a ventaglio col nucleo davanti
        for (int fr = 0; fr < 2; fr++) {
            Libera(tNem[CORAZZA][fr]); tNem[CORAZZA][fr] = Dipinto(512, 512, [&](K& c) {
                std::string cc = C(CORAZZA);
                Poli(c, { 470, 256, 300, 40, 140, 60, 210, 256, 140, 452, 300, 472 }, cc);
                Poli(c, { 300, 70, 420, 200, 300, 200 }, sh(cc, 0.25f), false); Poli(c, { 300, 442, 420, 312, 300, 312 }, sh(cc, 0.25f), false);
                Rett(c, 120, 110, 120, 40, 12, sh(cc, -0.2f)); Rett(c, 120, 362, 120, 40, 12, sh(cc, -0.2f));
                Rett(c, 60, 118, 70, 24, 8, "#c8c8d8"); Rett(c, 60, 370, 70, 24, 8, "#c8c8d8");
                Rett(c, 150, 196, 210, 120, 30, sh(cc, -0.35f));
                Alone(c, 130, 256, 70, fr ? "#ff5a3a" : "#5af0ff", 0.6f);
                Tondo(c, 130, 256, 40, fr ? "#ff8a5a" : "#8af8ff");
                Tondo(c, 130, 256, 20, "#ffffff", false);
                for (int i = 0; i < 4; i++) Tondo(c, 400.0f + (i % 2) * 30, 150.0f + i * 70, 10, "#ffd23a", false);
                Lucido(c, 280, 120, 30, 12);
            });
        }
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 30);
        suolo.assign(NP, 1200); tetto.assign(NP, HUD - 200);
        float g = 980, t = 220, vg = 0, vt = 0;
        for (int i = 0; i < NP; i++) {
            float x = i * PASSO; int s = x >= BOSSX ? -1 : Sez(x);
            float xs = s < 0 ? 0 : x - s * LSEZ;
            float rampa = std::min(1.0f, std::min(xs, LSEZ - xs) / 300.0f);
            switch (s) {
            case 0:   // spazio aperto: niente terreno
                suolo[i] = 1200; tetto[i] = HUD - 200; break;
            case 1: { // montagne di cristallo sopra e sotto
                vg += r.F(-16, 16); vg *= 0.9f; g += vg; if (g < 760) { g = 760; vg = 8; } if (g > 1010) { g = 1010; vg = -8; }
                vt += r.F(-14, 14); vt *= 0.9f; t += vt; if (t > 340) { t = 340; vt = -8; } if (t < HUD + 20) { t = HUD + 20; vt = 8; }
                if (g - t < 440) g = t + 440;
                suolo[i] = 1200 + (g - 1200) * rampa; tetto[i] = HUD - 200 + (t - HUD + 200) * rampa; break;
            }
            case 2:   // giardino: suolo basso e ondulato
                suolo[i] = 1200 + (960 + 30 * std::sin(x * 0.004f) - 1200) * rampa; tetto[i] = HUD - 200 + (HUD + 40 - HUD + 200) * rampa; break;
            default:  // la base: corridoio a gradini; arena aperta
                if (s < 0) { suolo[i] = 1040; tetto[i] = HUD + 10; break; }
                { int st = (int)(xs / 400); float gg = 900 + 70 * (st % 3), tt = HUD + 60 + 50 * ((st + 1) % 3);
                  suolo[i] = 1200 + (gg - 1200) * rampa; tetto[i] = HUD - 200 + (tt - HUD + 200) * rampa; }
                break;
            }
        }
        ogg.clear(); caps.clear(); colpi.clear();
        gruppoVivi.clear(); gruppoTot.clear(); prossimoGruppo = 0;
        for (int s = 1; s < NSEZ; s++) {
            for (float x = s * LSEZ + 450; x < (s + 1) * LSEZ - 300; x += r.F(260, 520)) {
                Ogg o; o.x = x;
                if (s == 2 && r.P(0.65f)) {   // ciuffi di cristalli
                    int n = r.I(2, 4); float y = Suolo(x);
                    for (int k = 0; k < n; k++) { Ogg q; q.tipo = CRISTALLO; q.x = x + r.F(-30, 30); q.y = y - 40 - k * 74; q.vita = 3; ogg.push_back(q); }
                    if (r.P(0.4f)) { int m = r.I(2, 3); float yt = Tetto(x + 80); for (int k = 0; k < m; k++) { Ogg q; q.tipo = CRISTALLO; q.x = x + 80; q.y = yt + 40 + k * 74; q.vita = 3; ogg.push_back(q); } }
                    continue;
                }
                if (s == 3 && r.P(0.4f)) { o.tipo = PORTELLO; o.vita = 6; o.sotto = r.P(0.6f); }
                else if (r.P(0.35f)) { o.tipo = SALTARO; o.vita = 1; o.sotto = true; }
                else { o.tipo = TORRETTA; o.vita = 1; o.sotto = s == 2 ? true : r.P(0.6f); }
                o.y = o.sotto ? Suolo(x) : Tetto(x);
                o.tiro = r.F(0.5f, 2.5f);
                ogg.push_back(o);
            }
        }
        scudiBoss.assign(Clamp(IntDi(Liv(), "scudiBoss", 3), 0, 8), 4);
        nucleo = std::max(1, IntDi(Liv(), "colpiBoss", 8));
        bossAttivo = false; bossVinto = false; tBoss = 0;
        camX = 0;
        Rinasci();
    }
    void Rinasci() override {
        if (camX >= BOSSX) camX = BOSSX;
        else camX = camX >= 2 * LSEZ ? 2 * LSEZ : 0;       // si riparte da meta' livello
        if (camX < BOSSX) { bossAttivo = false; tBoss = 0; }
        px = 320; py = (Suolo(camX + px) + Tetto(camX + px)) / 2; py = Clamp(py, HUD + 120.0f, 900.0f);
        for (auto& s : scia) s = { px, py };
        colpi.clear(); caps.clear();
        for (auto& o : ogg) if (o.tipo == GIRANDOLA || o.tipo == LUCCIOLOSO || o.tipo == NIBBIO || o.x < camX + 200) o.via = true;
        ogg.erase(std::remove_if(ogg.begin(), ogg.end(), [](const Ogg& o) { return o.via; }), ogg.end());
        tOndata = 2; tSparo = 0; tMissile = 0;
        if (camX >= BOSSX) { bx = 2200; bTiro = 3; }
    }
    void StatoExtra(json& j) const override {
        j["cap"] = cap; j["velLiv"] = velLiv; j["arma"] = arma; j["ombre"] = ombre; j["scudo"] = scudo; j["missile"] = missile;
    }
    void RipristinaExtra(const json& j) override {
        cap = j.value("cap", 0); velLiv = j.value("velLiv", 0); arma = j.value("arma", 0); ombre = j.value("ombre", 0); scudo = j.value("scudo", 0); missile = j.value("missile", false);
    }
    bool Puo(int k) const {
        switch (k) { case 0: return velLiv < 4; case 1: return !missile; case 2: return arma != 1; case 3: return arma != 2; case 4: return ombre < MaxOmbre(); default: return scudo <= 1; }
    }
    void Potenzia() {
        if (cap <= 0) return;
        int k = cap - 1;
        if (!Puo(k)) return;
        switch (k) {
        case 0: velLiv++; break;
        case 1: missile = true; break;
        case 2: arma = 1; break;
        case 3: arma = 2; break;
        case 4: ombre++; break;
        default: scudo = std::max(1, IntDi(Gen(), "scudo", 5)); break;
        }
        cap = 0;
        Suona("pr_potere");
        Scritta2(NOMI_POT[k], { px, py - 70 }, Hex(0xffd23a), 34, 0.9f);
    }

    // ---------------- gioco ----------------
    void Spara(Vector2 da) {   // da: sullo schermo
        da.x += camX;
        if (arma == 2) colpi.push_back({ da.x + 40, da.y, 2100, 0, 1, false });
        else colpi.push_back({ da.x + 40, da.y, 1500, 0, 0, false });
        if (arma == 1) colpi.push_back({ da.x + 20, da.y - 10, 1060, -1060, 0, false });
    }
    void NuovaOndata(float vel) {
        int quale = caso.I(0, 9);
        float y0 = caso.F(HUD + 120, 900);
        float lo = 1080, hi = HUD;
        for (float d = 1500; d <= 2100; d += 80) { lo = std::min(lo, Suolo(camX + d)); hi = std::max(hi, Tetto(camX + d)); }
        y0 = Clamp(y0, hi + 80, lo - 80);
        if (quale < 2) { Ogg o; o.tipo = LUCCIOLOSO; o.x = camX + 2000; o.y = y0; o.vx = -220; o.rosso = true; o.vita = 1; ogg.push_back(o); return; }
        bool rosso = caso.P(0.45f) && IntDi(Gen(), "capsuleRosse", 1) > 0;
        int g = prossimoGruppo++;
        gruppoVivi.push_back(5); gruppoTot.push_back(5);
        bool onda = quale < 7;
        for (int i = 0; i < 5; i++) {
            Ogg o; o.tipo = GIRANDOLA; o.x = camX + 2000 + i * 110; o.y = y0; o.gruppo = g; o.rosso = rosso; o.vita = 1; o.t = -i * 0.35f;
            o.vx = onda ? -300 * vel : -380 * vel; o.vy = onda ? 0 : (y0 > 560 ? -1 : 1); o.tiro = caso.F(1.5f, 4);
            ogg.push_back(o);
        }
    }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float scorr = NumDi(Liv(), "scorrimento", 160);
        float tiri = NumDi(Liv(), "tiri", 2.2f) / (0.85f + 0.3f * regista.sfida);
        // ---- scorrimento ----
        float camPrima = camX;
        if (camX < BOSSX) camX = std::min(BOSSX, camX + scorr * dt);
        float dcam = camX - camPrima;
        for (auto& q : part.v) q.p.x -= dcam;
        if (camX >= BOSSX && !bossAttivo && !bossVinto) {
            bossAttivo = true; bx = 2200; by = 560; bTiro = 3; tBoss = 0;
            Suona("pr_allarme"); Scritta2("ARRIVA LA CORAZZA!", { 960, 400 }, Hex(0xff7a7a), 56, 2.0f);
        }
        // ---- la nave ----
        float vn = VelNave();
        float ox = px, oy = py;
        px = Clamp(px + p.x * vn * dt, 60.0f, 1500.0f);
        py = Clamp(py + p.y * vn * dt, HUD + 30, 1050.0f);
        if (std::fabs(px - ox) + std::fabs(py - oy) > 0.5f) { scia[sciaI] = { px, py }; sciaI = (sciaI + 1) % SCIA; }
        float wx = camX + px;
        sezione = Sez(wx);
        for (float dx = -44; dx <= 50; dx += 23) if (py + 16 > Suolo(wx + dx) || py - 14 < Tetto(wx + dx)) { Schianto(); return; }
        if (p.bombaP) Potenzia();
        // ---- spari ----
        tSparo -= dt; tMissile -= dt;
        int miei = 0; for (auto& c : colpi) if (!c.nemico && c.tipo != 2) miei++;
        int sorgenti = 1 + ombre;
        if (p.fuoco && tSparo <= 0 && miei < 4 * sorgenti) {
            tSparo = arma == 2 ? 0.2f : 0.13f;
            Spara({ px, py });
            for (int i = 0; i < ombre; i++) Spara(PosOmbra(i));
            Suona(arma == 2 ? "pr_laser" : "pr_sparo");
            if (missile && tMissile <= 0) {
                tMissile = 0.7f;
                colpi.push_back({ camX + px + 10, py + 20, 380, 420, 2, false });
                for (int i = 0; i < ombre; i++) { Vector2 q = PosOmbra(i); colpi.push_back({ camX + q.x + 10, q.y + 20, 380, 420, 2, false }); }
                Suona("pr_missile");
            }
        }
        // ---- ondate ----
        if (!bossAttivo && camX < BOSSX - 600) {
            tOndata -= dt;
            if (tOndata <= 0) { tOndata = NumDi(Liv(), "ondate", 2.8f) * (0.7f + 0.6f * caso.F()) / (0.85f + 0.3f * regista.sfida); NuovaOndata(vel); }
        }
        // ---- nemici ----
        for (auto& o : ogg) {
            if (o.via) continue;
            float v = vel * NumDi(Elem("nemici", o.tipo), "velocita", 100) / 100.0f;
            o.t += dt;
            float sx = o.x - camX;
            switch (o.tipo) {
            case GIRANDOLA:
                if (o.t < 0) break;
                if (o.vy == 0) { o.x += o.vx * dt; o.y += std::cos(o.t * 3) * 220 * dt; }
                else { o.x += o.vx * dt * (o.t < 1.4f ? 1 : -0.6f); o.y += o.vy * 260 * v * dt * (o.t > 0.9f && o.t < 2.4f ? 1 : 0); }
                break;
            case LUCCIOLOSO: o.x += o.vx * v * dt; o.y += std::sin(o.t * 2) * 120 * dt; break;
            case NIBBIO: { float dy = py - o.y; o.x += o.vx * v * dt; o.y += Clamp(dy, -1.0f, 1.0f) * 160 * v * dt * (sx > px ? 1 : 0); break; }
            case SALTARO:
                if (o.vy != 0 || (sx < 1700 && caso.P(dt * 0.8f))) {
                    if (o.vy == 0) o.vy = -620;
                    o.vy += 1100 * dt; o.y += o.vy * dt; o.x += -120 * v * dt;
                    if (o.y >= Suolo(o.x)) { o.y = Suolo(o.x); o.vy = 0; }
                } else o.y = Suolo(o.x);
                break;
            case PORTELLO:
                if (sx > 200 && sx < 1800) { o.tiro -= dt; if (o.tiro <= 0) { o.tiro = tiri * 1.4f; Ogg n; n.tipo = NIBBIO; n.x = o.x; n.y = o.y + (o.sotto ? -60 : 60); n.vx = -260; n.vita = 1; ogg.push_back(n); } }
                break;
            default: break;
            }
            sx = o.x - camX;
            if (sx < -250 || (o.tipo == GIRANDOLA && o.vy != 0 && sx > 2600)) { o.via = true; if (o.gruppo >= 0) gruppoVivi[o.gruppo] = -99; continue; }
            // tiri
            if ((o.tipo == TORRETTA || o.tipo == GIRANDOLA || o.tipo == SALTARO) && sx > 300 && sx < 1850) {
                o.tiro -= dt * (o.tipo == GIRANDOLA ? 0.35f : 1.0f);
                if (o.tiro <= 0) {
                    o.tiro = tiri * (o.tipo == TORRETTA ? 1.0f : 1.6f);
                    float dx = px - sx, dy = py - o.y, d = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
                    if (d > 260) { float sp = 380 * vel; colpi.push_back({ o.x, o.y + (o.tipo == TORRETTA ? (o.sotto ? -40.0f : 40.0f) : 0.0f), dx / d * sp, dy / d * sp, 0, true }); Suona("pr_tiro"); }
                }
            }
            // urto con la nave
            Rectangle r = Box(o);
            Rectangle n{ wx - 44, py - 14, 96, 30 };
            if (CheckCollisionRecs({ r.x + 8, r.y + 8, r.width - 16, r.height - 16 }, n)) { Schianto(); return; }
        }
        // ---- la Corazza ----
        if (bossAttivo) {
            tBoss += dt;
            bx += (1480 - bx) * std::min(1.0f, dt * 0.8f);
            float lo = 1040 - 200, hi = HUD + 200;
            by = (lo + hi) / 2 + std::sin(tBoss * 0.7f) * (lo - hi) / 2;
            bFlash -= dt;
            bTiro -= dt;
            if (bTiro <= 0 && bx < 1700) {
                bTiro = std::max(0.8f, tiri * 0.9f);
                for (int s = -1; s <= 1; s += 2) colpi.push_back({ camX + bx - 160, by + s * 150, -900 * vel, 0, 1, true });
                if (scudiBoss.empty()) { float dx = px - (bx - 140), dy = py - by, d = std::max(1.0f, std::sqrt(dx * dx + dy * dy)); colpi.push_back({ camX + bx - 140, by, dx / d * 420 * vel, dy / d * 420 * vel, 0, true }); }
                Suona("pr_laser");
            }
            if (CheckCollisionRecs({ bx - 150, by - 210, 330, 420 }, { px - 44, py - 14, 96, 30 })) { Schianto(); return; }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.t += dt;
            if (c.tipo == 2 && !c.nemico) {   // missile: scende e poi corre sul suolo
                c.x += (c.vx + scorr) * dt; c.y += c.vy * dt;
                float g = Suolo(c.x);
                if (c.y + 10 > g) { if (c.vy > 0) { c.vy = 0; c.vx = 620; } c.y = g - 10; }
                if (c.vy == 0 && Suolo(c.x + 20) < c.y - 30) c.via = true;
                if (c.t > 2.2f) c.via = true;
            } else { c.x += c.vx * dt; c.y += c.vy * dt; }
            float sx = c.x - camX;
            if (sx > 1990 || sx < -60 || c.y < HUD - 40 || c.y > 1120) { c.via = true; continue; }
            if (c.nemico) {
                if (c.tipo == 1) { if (std::fabs(c.y - py) < 14 && px + 40 > sx - 60 && px - 40 < sx + 60) { if (Colpito()) return; c.via = true; } }
                else if (std::fabs(sx - px) < 34 && std::fabs(c.y - py) < 18) { if (Colpito()) return; c.via = true; }
                if (c.y > Suolo(c.x) || c.y < Tetto(c.x)) c.via = true;
                continue;
            }
            if (c.tipo != 2 && (c.y > Suolo(c.x) || c.y < Tetto(c.x))) { c.via = true; continue; }
            float lung = c.tipo == 1 ? 120.0f : 10.0f;
            for (auto& o : ogg) {
                if (o.via) continue;
                Rectangle r = Box(o);
                if (c.x + 8 > r.x && c.x - lung < r.x + r.width && c.y + 8 > r.y && c.y - 8 < r.y + r.height) {
                    if (c.tipo != 1 || o.tipo == CRISTALLO || o.tipo == PORTELLO) c.via = true;
                    Colpisci(o, c.tipo == 1 ? 2 : 1);
                    if (c.via) break;
                }
            }
            if (!c.via && bossAttivo && sx > bx - 260 && sx < bx + 200 && std::fabs(c.y - by) < 220) {
                if (std::fabs(c.y - by) < 60 && sx > bx - 260) {
                    c.via = true;
                    if (!scudiBoss.empty()) { if (--scudiBoss.back() <= 0) { scudiBoss.pop_back(); Suona("pr_cristallo"); part.Esplosione({ bx - 220 - 24.0f * scudiBoss.size(), by }, Hex(0x8af8ff), 16, 300, 6, 0.5f); } else Suona("pr_scudo"); }
                    else { bFlash = 0.08f; if (--nucleo <= 0) { VintaCorazza(); return; } Suona("pr_scudo"); }
                } else if (sx > bx - 120) { c.via = true; part.Esplosione({ sx, c.y }, Hex(0xffffff), 4, 120, 3, 0.2f); }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        ogg.erase(std::remove_if(ogg.begin(), ogg.end(), [](const Ogg& o) { return o.via; }), ogg.end());
        // ---- capsule ----
        for (auto& k : caps) {
            k.x -= 40 * dt;
            float sx = k.x - camX;
            if (sx < -60) k.via = true;
            if (std::fabs(sx - px) < 60 && std::fabs(k.y - py) < 44) {
                k.via = true; cap = cap % 6 + 1; Suona("pr_capsula");
                Punti(500, { sx, k.y - 30 }, Hex(0xffb04a), 26);
            }
        }
        caps.erase(std::remove_if(caps.begin(), caps.end(), [](const Capsula& k) { return k.via; }), caps.end());
        regista.Osserva(dt, px / 1920, py / 1080, p.fuoco);
    }
    Rectangle Box(const Ogg& o) const {
        switch (o.tipo) {
        case TORRETTA: return o.sotto ? Rectangle{ o.x - 34, o.y - 60, 68, 60 } : Rectangle{ o.x - 34, o.y, 68, 60 };
        case PORTELLO: return o.sotto ? Rectangle{ o.x - 80, o.y - 90, 160, 90 } : Rectangle{ o.x - 80, o.y, 160, 90 };
        case SALTARO: return { o.x - 36, o.y - 80, 72, 80 };
        case CRISTALLO: return { o.x - 38, o.y - 40, 76, 80 };
        case NIBBIO: return { o.x - 32, o.y - 24, 64, 48 };
        default: return { o.x - 40, o.y - 40, 80, 80 };
        }
    }
    void Colpisci(Ogg& o, int danno) {
        Color col = ColoreDi(Elem("nemici", o.tipo), "colore", Hex(0x5ab8ff));
        Rectangle r = Box(o);
        Vector2 c{ r.x + r.width / 2 - camX, r.y + r.height / 2 };
        o.vita -= danno;
        if (o.vita > 0) { part.Esplosione(c, Hex(0xffffff), 5, 140, 3, 0.2f); Suona(o.tipo == CRISTALLO ? "pr_cristallo" : "pr_scudo"); return; }
        o.via = true;
        part.Esplosione(c, col, o.tipo == PORTELLO ? 40 : 20, o.tipo == PORTELLO ? 480.0f : 320.0f, 7, 0.7f);
        part.Esplosione(c, Hex(0xffd23a), 10, 240, 5, 0.5f);
        Suona(o.tipo == CRISTALLO ? "pr_cristallo" : "pr_scoppio");
        Punti(IntDi(Elem("nemici", o.tipo), "punti", PUNTI_N[o.tipo]), { c.x, c.y - 40 }, Hex(0xffe066), 28);
        if (o.tipo == LUCCIOLOSO) caps.push_back({ o.x, o.y });
        if (o.gruppo >= 0 && o.gruppo < (int)gruppoVivi.size() && --gruppoVivi[o.gruppo] == 0 && o.rosso)
            for (int i = 0; i < IntDi(Gen(), "capsuleRosse", 1); i++) caps.push_back({ o.x + i * 70.0f, o.y });
        regista.Bersaglio();
    }
    void VintaCorazza() {
        bossAttivo = false; bossVinto = true;
        part.Esplosione({ bx, by }, Hex(0xffffff), 80, 800, 9, 1.4f);
        part.Esplosione({ bx, by }, ColoreDi(Elem("nemici", CORAZZA), "colore", Hex(0x4a5a8a)), 60, 600, 8, 1.2f);
        Suona("pr_nucleo"); Scuoti(1.2f);
        Punti(IntDi(Elem("nemici", CORAZZA), "punti", PUNTI_N[CORAZZA]), { bx, by - 120 }, Hex(0xffe066), 60);
        regista.Bersaglio();
        Completa();
    }
    bool Colpito() {   // true se la nave e' persa
        if (scudo > 0) { scudo--; Suona("pr_scudo"); part.Esplosione({ px + 50, py }, Hex(0x8af8ff), 8, 200, 4, 0.3f); return false; }
        Schianto(); return true;
    }
    void Schianto() {
        part.Esplosione({ px, py }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ px, py }, ColoreDi(Gen(), "ali", Hex(0x8a5aff)), 30, 400, 7, 1.0f);
        velLiv = 0; missile = false; arma = 0; ombre = 0; scudo = 0; cap = 0;
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float wx = camX + px;
        float lo = 1080, hi = HUD;
        for (float d = -60; d <= 360; d += 20) { lo = std::min(lo, Suolo(wx + d)); hi = std::max(hi, Tetto(wx + d)); }
        for (auto& o : ogg) if (!o.via && (o.tipo == TORRETTA || o.tipo == PORTELLO || o.tipo == SALTARO || o.tipo == CRISTALLO) && o.x > wx - 90 && o.x < wx + 260) {
            Rectangle r = Box(o);
            if (r.y + r.height / 2 > (lo + hi) / 2) lo = std::min(lo, r.y); else hi = std::max(hi, r.y + r.height);
        }
        // la meta: allineato al nemico volante piu' vicino davanti, se no al centro del corridoio
        float meta = (lo + hi) / 2, best = 1e9f;
        for (auto& o : ogg) if (!o.via && (o.tipo == GIRANDOLA || o.tipo == LUCCIOLOSO || o.tipo == NIBBIO || o.tipo == CRISTALLO) && o.x > wx + 80 && o.x < wx + 1300) {
            float d = o.x - wx; if (o.tipo == LUCCIOLOSO) d -= 400;
            if (d < best) { best = d; meta = o.y; }
        }
        for (auto& k : caps) if (k.x - wx > -40 && k.x - wx < 600) meta = k.y;
        if (bossAttivo) meta = scudiBoss.empty() || ((int)(tempo * 0.5f)) % 2 ? by : by + (by > 560 ? -260 : 260);
        // schiva colpi e nemici che arrivano
        float minX = 0;
        for (auto& c : colpi) if (c.nemico) {
            float sx = c.x - camX;
            float tt = c.vx < -1 ? (sx - px) / -c.vx : 0.4f;
            if (sx < px - 50 || tt > 0.9f) continue;
            float yy = c.y + c.vy * Clamp(tt, 0.0f, 0.9f);
            if (std::fabs(yy - py) < 70 && std::fabs(sx - px) < 420) meta = yy > py ? std::max(hi + 40, yy - 130) : std::min(lo - 40, yy + 130);
        }
        for (auto& o : ogg) if (!o.via && (o.tipo == GIRANDOLA || o.tipo == NIBBIO || o.tipo == LUCCIOLOSO || o.tipo == SALTARO)) {
            float dx = o.x - wx;
            if (dx > -60 && dx < 260 && std::fabs(o.y - py) < 90) meta = o.y > py ? std::max(hi + 40, o.y - 150) : std::min(lo - 40, o.y + 150);
        }
        meta = Clamp(meta, hi + 42, lo - 42);
        if (std::fabs(meta - py) > 8) p.y = Clamp((meta - py) / 40, -1.0f, 1.0f);
        float vuoleX = bossAttivo ? 420.0f : 360.0f;
        for (auto& k : caps) if (k.x - wx > -40 && k.x - wx < 600) vuoleX = std::min(900.0f, k.x - camX);
        p.x = Clamp((vuoleX - px) / 60, -1.0f, 1.0f) + minX;
        p.fuoco = p.fuocoP = true;
        // prende i potenziamenti in quest'ordine di preferenza
        if (cap > 0) {
            int k = cap - 1;
            bool vuole = (k == 0 && velLiv < 2) || (k == 1 && !missile) || (k == 2 && arma == 0) || (k == 4 && ombre < MaxOmbre()) || (k == 5 && scudo == 0 && ombre >= 1);
            if (vuole) p.bomba = p.bombaP = true;
        }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x1a0a3a)), cri = ColoreDi(Liv(), "cristallo", Hex(0xb07aff));
        if (!SfondoProprio()) {
            Nebulosa(cielo, Mescola(cielo, Hex(0x000008), 0.5f), ConAlfa(Mescola(cri, cielo, 0.6f), 0.35f), camX * 0.15f, tempo);
            Stelle(camX * 0.3f, 0, tempo, 160, HUD, ConAlfa(WHITE, 0.8f));
            // guglie lontane di cristallo
            std::vector<Vector2> m;
            for (int i = 0; i <= 1920; i += 24) { float x = camX * 0.25f + i; float h = 0.5f + 0.5f * std::sin(x * 0.004f) * std::sin(x * 0.0013f + 2); m.push_back({ (float)i, 1000 - 240 * h - (((int)(x / 24)) % 3 == 0 ? 50 * h : 0) }); }
            Terreno(m, 1080, ConAlfa(Mescola(cri, cielo, 0.75f), 0.55f), ConAlfa(cielo, 0.6f));
        }
        // terreno di cristallo
        int i0 = std::max(0, (int)(camX / PASSO));
        std::vector<Vector2> g, t;
        for (int i = i0; i <= i0 + 1920 / (int)PASSO + 1 && i < NP; i++) { g.push_back({ i * PASSO - camX, suolo[i] }); t.push_back({ i * PASSO - camX, tetto[i] }); }
        Color scuro = Mescola(cri, Hex(0x0a0a1a), 0.75f), medio = Mescola(cri, Hex(0x1a1a3a), 0.45f);
        bool sotto = false, sopra = false;
        for (auto& v : g) if (v.y < 1080) sotto = true;
        for (auto& v : t) if (v.y > HUD) sopra = true;
        if (sotto) {
            Terreno(g, 1080, medio, scuro);
            for (size_t k = 0; k + 1 < g.size(); k++) {
                DrawLineEx(g[k], g[k + 1], 5, Mescola(cri, WHITE, 0.45f));
                int ii = i0 + (int)k;
                if (Hash01((unsigned)(ii * 17 + livello)) > 0.55f) {   // punte di cristallo sul suolo
                    float h = 30 + 50 * Hash01((unsigned)(ii * 29 + 3));
                    Vector2 a = g[k], b = g[k + 1], cima{ (a.x + b.x) / 2 + 6, (a.y + b.y) / 2 - h };
                    DrawTriangle(b, cima, a, ConAlfa(Mescola(cri, WHITE, 0.2f), 0.85f));
                    DrawTriangle({ (a.x + b.x) / 2, (a.y + b.y) / 2 }, cima, a, ConAlfa(Mescola(cri, WHITE, 0.55f), 0.85f));
                }
            }
        }
        if (sopra) {
            Terreno(t, HUD, Mescola(cri, Hex(0x0a0a1a), 0.55f), scuro);
            for (size_t k = 0; k + 1 < t.size(); k++) {
                DrawLineEx(t[k], t[k + 1], 5, Mescola(cri, WHITE, 0.35f));
                int ii = i0 + (int)k;
                if (Hash01((unsigned)(ii * 23 + livello + 7)) > 0.6f) {
                    float h = 30 + 40 * Hash01((unsigned)(ii * 31 + 5));
                    Vector2 a = t[k], b = t[k + 1], cima{ (a.x + b.x) / 2, (a.y + b.y) / 2 + h };
                    DrawTriangle(a, cima, b, ConAlfa(Mescola(cri, WHITE, 0.25f), 0.85f));
                }
            }
        }
        // oggetti
        for (auto& o : ogg) {
            float x = o.x - camX;
            if (x < -200 || x > 2120 || (o.tipo == GIRANDOLA && o.t < 0)) continue;
            Rectangle r = Box(o);
            if (DisegnaGrafica(Elem("nemici", o.tipo), { x, r.y + r.height / 2 }, r.height, "corsa|fermo", tempo, false)) continue;
            int fr = ((int)(tempo * 6) + (int)(o.x * 0.01f)) % 2;
            Color tinta = o.rosso && o.tipo == GIRANDOLA ? Hex(0xff8a7a) : WHITE;
            switch (o.tipo) {
            case GIRANDOLA: arcade::Sprite(tNem[GIRANDOLA][0], x, o.y, 0.68f, tempo * 300, tinta); if (o.rosso) Bagliore(x, o.y, 50, Hex(0xff5a3a, 120)); break;
            case LUCCIOLOSO: arcade::Sprite(tNem[LUCCIOLOSO][fr], x, o.y, 0.72f); break;
            case NIBBIO: arcade::Sprite(tNem[NIBBIO][fr], x, o.y, 0.55f, 0, WHITE, true); break;
            case SALTARO: arcade::Sprite(tNem[SALTARO][o.vy != 0 ? 1 : fr], x, o.y - 42, 0.68f); break;
            case TORRETTA: arcade::Sprite(tNem[TORRETTA][fr], x, o.sotto ? o.y - 36 : o.y + 36, 0.62f, o.sotto ? 0 : 180); break;
            case PORTELLO: arcade::Sprite(tNem[PORTELLO][o.tiro < 0.6f ? 1 : 0], x, o.sotto ? o.y - 46 : o.y + 46, 0.9f, o.sotto ? 0 : 180); break;
            case CRISTALLO: arcade::Sprite(tNem[CRISTALLO][o.vita < 3 ? 1 : 0], x, o.y, 0.68f); break;
            default: break;
            }
        }
        // la Corazza
        if (bossAttivo) {
            if (!DisegnaGrafica(Elem("nemici", CORAZZA), { bx, by }, 440, "attacco|corsa", tempo, false))
                arcade::Sprite(tNem[CORAZZA][bFlash > 0 ? 1 : 0], bx, by, 0.9f);
            for (size_t i = 0; i < scudiBoss.size(); i++) {
                float sx = bx - 220 - 24.0f * i;
                Color sc = ConAlfa(Mescola(cri, WHITE, 0.3f), 0.5f + 0.12f * scudiBoss[i]);
                DrawRectangleRounded({ sx - 8, by - 60, 16, 120 }, 0.5f, 4, sc);
                DrawRectangleRoundedLinesEx({ sx - 8, by - 60, 16, 120 }, 0.5f, 4, 2, Hex(0xffffff, 200));
            }
        }
        // capsule
        for (auto& k : caps) { float x = k.x - camX; arcade::Sprite(tCaps, x, k.y + std::sin(tempo * 5) * 4, 0.5f); }
        // colpi
        for (auto& c : colpi) {
            float x = c.x - camX;
            if (c.nemico) {
                if (c.tipo == 1) LineaNeon({ x - 60, c.y }, { x + 60, c.y }, 6, Hex(0xff5a8a));
                else { Bagliore(x, c.y, 20, Hex(0xff5a3a, 200)); DrawCircleV({ x, c.y }, 7, Hex(0xffd0c0)); }
            } else if (c.tipo == 1) LineaNeon({ x - 120, c.y }, { x + 10, c.y }, 6, Hex(0x5af0ff));
            else if (c.tipo == 2) { DrawEllipse((int)x, (int)c.y, 16, 7, Hex(0xffd23a)); Bagliore(x - 16, c.y, 16, Hex(0xff8a1a, 200)); }
            else { float a = std::atan2(c.vy, c.vx); LineaNeon({ x - std::cos(a) * 26, c.y - std::sin(a) * 26 }, { x + std::cos(a) * 6, c.y + std::sin(a) * 6 }, 4, Hex(0xffe14a)); }
        }
        // la nave e le Ombre
        if (!InMorte()) {
            for (int i = ombre - 1; i >= 0; i--) { Vector2 q = PosOmbra(i); arcade::Sprite(tOmbra, q.x, q.y, 0.42f, tempo * 90); }
            if (!EroeProprio({ px, py }, 66, InFesta() ? "festa" : "fermo")) {
                Bagliore(px - 90, py + 2, 40 + 8 * velLiv, Hex(0x8a5aff, 180));
                arcade::Sprite(tNave, px, py, 0.6f);
            }
            if (scudo > 0) {
                Color sc = Hex(0x8af8ff, (unsigned char)(90 + 25 * scudo));
                DrawRing({ px + 30, py }, 54, 62, -70, 70, 24, sc);
            }
        }
        // la barra dei potenziamenti
        for (int k = 0; k < 6; k++) {
            Rectangle r{ 480.0f + k * 162, 1028, 154, 40 };
            bool acceso = cap == k + 1;
            Color fondo = acceso ? (((int)(tempo * 6)) % 2 ? Hex(0xffb04a, 235) : Hex(0xff8a1a, 235)) : Hex(0x1a1a3a, 190);
            DrawRectangleRounded(r, 0.35f, 6, fondo);
            DrawRectangleRoundedLinesEx(r, 0.35f, 6, 2, Puo(k) ? Hex(0xffffff, 170) : Hex(0x6a6a8a, 140));
            Scritta(Puo(k) ? NOMI_POT[k] : "--", r.x + r.width / 2, r.y + 20, 22, acceso ? Hex(0x1a1a1a) : Puo(k) ? Hex(0xe8e8ff) : Hex(0x6a6a8a), 0);
        }
    }
    void HudExtra() override {
        Scritta("POTENZA", 430, 26, 22, Hex(0xffb04a), -1);
        std::string s = "Vel " + std::to_string(velLiv) + (missile ? "  Mis" : "") + (arma == 1 ? "  Dop" : arma == 2 ? "  Las" : "") + (ombre ? "  Omb " + std::to_string(ombre) : "");
        Scritta(s, 430, 62, 20, Hex(0xe8e8ff), -1);
        if (bossAttivo) {
            Scritta("CORAZZA", 1250, 26, 22, Hex(0xff7a7a), -1);
            int tot = std::max(1, IntDi(Liv(), "colpiBoss", 8));
            DrawRectangleRounded({ 1250, 50, 300, 20 }, 0.5f, 6, Hex(0x2a1a1a));
            DrawRectangleRounded({ 1250, 50, 300.0f * nucleo / tot, 20 }, 0.5f, 6, scudiBoss.empty() ? Hex(0xff5a3a) : Hex(0x8a8aa8));
        } else {
            for (int s = 0; s < NSEZ; s++) {
                Rectangle r{ 1250.0f + s * 64, 18, 58, 30 };
                DrawRectangleRounded(r, 0.3f, 4, s < sezione ? Hex(0x5a5a8a) : s == sezione ? Hex(0xffd23a) : Hex(0x2a2a4a));
                Scritta(std::to_string(s + 1), r.x + 29, r.y + 15, 20, s == sezione ? Hex(0x1a1a1a) : WHITE, 0);
            }
            Scritta(NOMI_SEZ[sezione], 1378, 68, 22, Hex(0xffd23a), 0);
        }
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tNave, x, y, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaPrismatica() { return std::unique_ptr<GiocoArcade>(new Prismatica()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaPrismatica() { return sala::CreaPrismatica(); }
}  // namespace arcade
