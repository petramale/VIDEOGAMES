// NOCCIOLA E IL FRUTTETO SOTTERRANEO - scava gallerie, raccogli i frutti, fai cadere i pesi sui bruchi.
// Gioco originale di Mario Petramale - Elvantis.
//
// Nocciola, il ghiro minatore (elmetto con la lampada e sciarpa a foglia), scende dalla sua tana nel
// terreno sotto il frutteto: dove cammina scava una galleria. Deve raccogliere tutti i frutti sepolti
// (o fermare tutti i bruchi). Dal vecchio ceppo in mezzo al campo escono i Bruchi Brontoloni, che
// camminano solo nelle gallerie e la inseguono; i Ruspini (scarabei con la pala) scavano gallerie nuove
// dritti verso di lei, e un bruco che non la raggiunge si arrabbia e si mette a scavare anche lui.
// Le angurie, le zucche, le pigne giganti e le palle di neve sepolte traballano e cadono quando sotto si
// apre una galleria: schiacciano i nemici (piu' ne prendono, piu' punti) ma anche Nocciola; spinte di lato
// si spostano di una casella. Il seme rimbalzino corre nelle gallerie, cerca il nemico piu' vicino, lo
// mette fuori gioco e poi ricresce; se non trova nessuno torna da Nocciola. A meta' dei frutti sul ceppo
// compare il barattolo di miele: chi lo prende fa uscire l'Ape Regina con due fuchi (tanti punti). Alcuni
// bruchi portano un fiore in testa: fermarli da' un petalo, con 7 petali si guadagna una vita.
//
// Tutto e' modificabile nello Studio (sezione Gioco arcade): livelli (paesaggio, frutto, peso, colori della
// terra e del cielo, buio, quanti bruchi e ruspini, quanti gruppi di frutti e pesi, velocita', miele,
// musica, effetti, sfondo), i quattro nemici, Nocciola e le regole, gli effetti sonori. Ogni partita e'
// diversa (gallerie, frutti e pesi cambiano col seme) e il "regista" regola la sfida su come gioca la persona.
#include "arcade.h"
#include "flusso.h"
#include "json.hpp"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>

using nlohmann::json;

namespace arcade {
namespace {
using namespace arte;

constexpr float TAU = 6.2831853f;
constexpr float PI_F = 3.14159265f;
constexpr float HUD = 100;
constexpr int COLS = 16, RIGHE = 8;
constexpr float CELLA = 96, GX = 192, GY = 206;
const char* OL = "#3a2214";

const char* NOMI_MONDI[4] = { "Frutteto di primavera", "Vigna d'autunno", "Bosco dei funghi di notte", "Serra di cristallo" };
const char* NOMI_TEMI[4] = { "Primavera", "Autunno", "Notte nel bosco", "Inverno" };
const char* NOMI_FRUTTI[6] = { "Fragole", "Uva", "Mirtilli", "Lamponi", "Prugne", "Pere" };
const char* NOMI_PESI[4] = { "Anguria", "Zucca", "Pigna gigante", "Palla di neve" };
const char* NOMI_NEMICI[4] = { "Bruco Brontolone", "Ruspino", "Ape Regina", "Fuco" };

// direzioni: 0 destra, 1 giu', 2 sinistra, 3 su
const int DX[4] = { 1, 0, -1, 0 };
const int DY[4] = { 0, 1, 0, -1 };

uint64_t Mescola(uint64_t a, uint64_t b) { uint64_t h = a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull + (a << 6) + (a >> 2)); h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29; return h ? h : 1; }
float Px(float i) { return GX + i * CELLA + CELLA / 2; }
float Py(float j) { return GY + j * CELLA + CELLA / 2; }
bool Dentro(int i, int j) { return i >= 0 && j >= 0 && i < COLS && j < RIGHE; }
int Id(int i, int j) { return j * COLS + i; }

// Chi si muove sulla griglia: dalla casella (i, j) verso la direzione d, a 'p' (0..1) del tragitto.
struct Mob {
    int i = 0, j = 0, d = -1;
    float p = 0;
    float X() const { return d >= 0 ? i + DX[d] * p : (float)i; }
    float Y() const { return d >= 0 ? j + DY[d] * p : (float)j; }
    void Inverti() { if (d < 0) return; i += DX[d]; j += DY[d]; d = (d + 2) % 4; p = 1 - p; }
    int CellaI() const { return d >= 0 && p >= 0.5f ? i + DX[d] : i; }
    int CellaJ() const { return d >= 0 && p >= 0.5f ? j + DY[d] : j; }
};
struct Nemico {
    int tipo = 0;              // 0 bruco, 1 ruspino
    Mob m;
    int stato = 0;             // 0 esce dal ceppo, 1 in giro, 2 fuori gioco
    float t = 0, tStato = 0, rabbia = 0, pazienza = 0;
    bool fiore = false, schiacciato = false, via = false;
    int dirX = 1;
};
struct Ape { Vector2 p{ 0, 0 }; bool regina = false; float t = 0; bool via = false; int dirX = 1; int stato = 0; float tStato = 0; };
struct Peso { int i = 0, j = 0, stato = 0; float yf = 0, vy = 0, t = 0, spx = 0; int caduti = 0, colpiti = 0; };   // stato: 0 fermo, 1 traballa, 2 cade, 3 rotto (bonus), 4 via
struct Testo { Vector2 p; std::string t; float vita; Color c; };

// risorse condivise (gioco e vetrina del menu)
Texture2D gSfondo{}, gEroe[7]{}, gBruco[4]{}, gRuspino[2]{}, gApe[2]{}, gFuco[2]{}, gFrutto[6]{}, gPeso[4]{}, gRotto[4]{}, gCeppo{}, gMiele{}, gSeme{}, gFiore{}, gPetalo{};
std::string gFirmaF;
enum { E_FERMO = 0, E_PASSO, E_SCAVA_A, E_SCAVA_B, E_LANCIA, E_FESTA, E_COLPITO };

// ======================= DISEGNI (Pennello, alta risoluzione) =======================
void El(K& c, float x, float y, float rx, float ry, const Vernice& f, float lw = 5, float rot = 0) {
    c.beginPath(); c.ellipse(x, y, rx, ry, rot, 0, TAU); c.fillStyle(f); c.fill();
    if (lw > 0) { c.lineWidth(lw); c.strokeStyle(V(OL)); c.stroke(); }
}
void Riempi(K& c, const Vernice& f, float lw = 5) { c.closePath(); c.fillStyle(f); c.fill(); if (lw > 0) { c.lineWidth(lw); c.strokeStyle(V(OL)); c.stroke(); } }

// Nocciola: piedi in (132, 244). f: E_FERMO .. E_COLPITO
void DipingiNocciola(K& c, int f, const std::string& pelo, const std::string& elmetto, const std::string& sciarpa) {
    c.save();
    c.translate(132, 244 - (f == E_FESTA ? 8 : 0)); c.scale(0.95f, f == E_COLPITO ? 0.88f : 0.95f);
    Caso r; r.Semina(31);
    auto Pelo = [&](float cx, float cy, float rr) { return rgs(cx - rr * 0.35f, cy - rr * 0.45f, 5, rr, { { 0, sh(pelo, 0.3f) }, { 0.6f, pelo }, { 1, sh(pelo, -0.3f) } }); };
    std::string crema1 = "#fff4dc", crema2 = "#ecd2a6";
    // ombra
    El(c, 5, 0, 70, 12, V("rgba(0,0,0,0.28)"), 0);
    // coda folta
    auto Coda = [&]() {
        c.beginPath(); c.moveTo(-35, -50); c.bezierCurveTo(-80, -40, -120, -90, -110, -150); c.bezierCurveTo(-102, -200, -55, -225, -35, -195);
        c.bezierCurveTo(-25, -180, -45, -170, -60, -178); c.bezierCurveTo(-75, -150, -70, -110, -40, -95); c.bezierCurveTo(-22, -87, -20, -62, -20, -50);
    };
    Coda(); Riempi(c, rgs(-92, -160, 10, 115, { { 0, mixc(pelo, "#fff0d8", 0.6f) }, { 0.55f, mixc(pelo, "#d8c0a0", 0.35f) }, { 1, sh(pelo, -0.3f) } }), 6);
    c.save(); Coda(); c.closePath(); c.clip();
    c.strokeStyle(V("rgba(255,240,215,0.3)")); c.lineWidth(2);
    for (int i = 0; i < 22; i++) { float t = r.F(), px = -110 + t * 70 + r.F(-15, 15), py = -60 - t * 150 + r.F(-10, 10); c.beginPath(); c.moveTo(px, py); c.quadraticCurveTo(px + 8, py - 6, px + 14, py - 2); c.stroke(); }
    c.strokeStyle(V("rgba(110,75,45,0.3)"));
    for (int i = 0; i < 20; i++) { float px = r.F(-120, -40), py = r.F(-200, -70); c.beginPath(); c.moveTo(px, py); c.quadraticCurveTo(px + 6, py + 4, px + 12, py + 2); c.stroke(); }
    c.restore();
    // piede dietro
    bool passo = f == E_PASSO || f == E_SCAVA_B;
    El(c, passo ? -32.0f : -24.0f, passo ? -11.0f : -8.0f, 24, 11, lg(0, -20, 0, 0, { sh(pelo, -0.1f), sh(pelo, -0.35f) }));
    // corpo
    float bob = passo ? -3.0f : 0.0f;
    El(c, 0, -62 + bob, 52, 56, Pelo(0, -62, 70), 6);
    c.strokeStyle(V("rgba(120,75,40,0.3)"));
    for (int i = 0; i < 26; i++) { float a = r.F(0, TAU), rr = std::sqrt(r.F()); float x = std::cos(a) * 44 * rr, y = -62 + std::sin(a) * 48 * rr; c.lineWidth(r.F(1.5f, 3)); c.beginPath(); c.moveTo(x, y); c.quadraticCurveTo(x + r.F(-3, 3), y + 4, x + r.F(-4, 4), y + 8); c.stroke(); }
    El(c, 14, -52 + bob, 30, 38, lg(0, -90, 0, -14, { crema1, crema2 }), 0);
    // piede davanti
    El(c, passo ? 28.0f : 22.0f, passo ? -6.0f : -8.0f, 24, 11, lg(0, -20, 0, 0, { sh(pelo, -0.05f), sh(pelo, -0.32f) }));
    for (float tx : { 34.0f, 41.0f }) El(c, tx + (passo ? 6 : 0), -5, 3.5f, 2.5f, V("#e0c49e"), 1.5f);
    // sciarpa a foglia
    c.beginPath(); c.moveTo(-38, -104); c.bezierCurveTo(-10, -90, 30, -88, 52, -100); c.bezierCurveTo(58, -92, 55, -80, 45, -76); c.bezierCurveTo(15, -66, -20, -70, -42, -86);
    Riempi(c, lg(0, -104, 0, -70, { sh(sciarpa, 0.3f), sh(sciarpa, -0.2f) }));
    c.beginPath(); c.moveTo(-34, -88); c.bezierCurveTo(-60, -80, -75, -55, -70, -35); c.bezierCurveTo(-52, -45, -40, -60, -30, -78);
    Riempi(c, lg(-70, -80, -30, -40, { sh(sciarpa, 0.2f), sh(sciarpa, -0.3f) }));
    c.strokeStyle(V(sh(sciarpa, -0.45f))); c.lineWidth(2.5f); c.beginPath(); c.moveTo(-34, -85); c.quadraticCurveTo(-55, -68, -66, -42); c.stroke();
    // braccia
    Vernice br = Pelo(30, -60, 50);
    auto Unghie = [&](float x, std::initializer_list<float> ys) { for (float y : ys) El(c, x, y, 5, 3, V("#f4e6d4"), 2); };
    if (f == E_FERMO || f == E_PASSO) {
        c.beginPath(); c.moveTo(28, -80); c.bezierCurveTo(50, -72, 55, -55, 48, -45); c.bezierCurveTo(40, -38, 28, -45, 26, -58); Riempi(c, br);
    } else if (f == E_SCAVA_A) {
        c.beginPath(); c.moveTo(25, -82); c.bezierCurveTo(60, -90, 85, -80, 95, -66); c.bezierCurveTo(98, -56, 86, -50, 78, -56); c.bezierCurveTo(60, -62, 40, -60, 28, -62); Riempi(c, br);
        Unghie(98, { -72, -64, -56 });
        c.beginPath(); c.moveTo(20, -60); c.bezierCurveTo(45, -48, 70, -40, 80, -30); c.bezierCurveTo(82, -20, 70, -16, 64, -22); c.bezierCurveTo(50, -32, 30, -38, 18, -44); Riempi(c, br);
        Unghie(84, { -30, -23 });
    } else if (f == E_SCAVA_B) {
        c.beginPath(); c.moveTo(25, -78); c.bezierCurveTo(55, -70, 78, -58, 86, -46); c.bezierCurveTo(88, -36, 76, -32, 70, -38); c.bezierCurveTo(55, -46, 38, -52, 26, -58); Riempi(c, br);
        Unghie(88, { -48, -40 });
        c.beginPath(); c.moveTo(20, -56); c.bezierCurveTo(40, -40, 58, -24, 64, -12); c.bezierCurveTo(64, -2, 52, 0, 48, -6); c.bezierCurveTo(40, -20, 28, -34, 18, -40); Riempi(c, br);
        Unghie(64, { -8, -2 });
    } else if (f == E_LANCIA) {
        c.beginPath(); c.moveTo(28, -86); c.bezierCurveTo(60, -100, 90, -112, 108, -118); c.bezierCurveTo(118, -122, 122, -108, 112, -102); c.bezierCurveTo(90, -94, 55, -76, 30, -62); Riempi(c, br);
        Unghie(120, { -121, -112, -104 });
    } else if (f == E_FESTA) {
        c.beginPath(); c.moveTo(30, -90); c.bezierCurveTo(45, -120, 55, -150, 60, -170); c.bezierCurveTo(64, -182, 78, -178, 76, -164); c.bezierCurveTo(70, -140, 55, -105, 40, -80); Riempi(c, br);
        c.beginPath(); c.moveTo(-30, -90); c.bezierCurveTo(-45, -120, -50, -150, -52, -168); c.bezierCurveTo(-56, -180, -70, -176, -68, -162); c.bezierCurveTo(-62, -140, -50, -105, -36, -80); Riempi(c, br);
    } else {   // colpito: braccia aperte
        c.beginPath(); c.moveTo(28, -84); c.bezierCurveTo(60, -96, 84, -100, 96, -96); c.bezierCurveTo(104, -90, 96, -80, 88, -82); c.bezierCurveTo(70, -82, 50, -70, 30, -64); Riempi(c, br);
    }
    // orecchie
    El(c, -22, -200, 20, 22, Pelo(-22, -200, 26), 5, -0.3f); El(c, -22, -198, 10, 12, V("#f1a1a6"), 0, -0.3f);
    // testa
    El(c, 18, -148, 62, 56, Pelo(18, -148, 80), 6);
    c.strokeStyle(V("rgba(120,75,40,0.28)"));
    for (int i = 0; i < 20; i++) { float a = r.F(0, TAU), rr = std::sqrt(r.F()); float x = 10 + std::cos(a) * 46 * rr, y = -150 + std::sin(a) * 38 * rr; c.lineWidth(r.F(1.5f, 2.5f)); c.beginPath(); c.moveTo(x, y); c.quadraticCurveTo(x + 2, y + 3, x + r.F(-3, 3), y + 7); c.stroke(); }
    // muso
    El(c, 62, -128, 32, 24, lg(0, -150, 0, -104, { crema1, crema2 }), 5);
    El(c, 90, -136, 9, 7, rgs(88, -138, 1, 10, { { 0, "#ffc2c6" }, { 1, "#d9646f" } }), 4);
    c.strokeStyle(V(OL)); c.lineWidth(3.5f); c.beginPath(); c.moveTo(70, -118); c.quadraticCurveTo(76, -112, 84, -117); c.stroke();
    if (f != E_FERMO && f != E_PASSO) { c.fillStyle(V("#8a2f2f")); c.beginPath(); c.ellipse(77, -113, 6, 4, 0, 0, PI_F); c.fill(); }
    c.strokeStyle(V("rgba(60,35,20,0.7)")); c.lineWidth(2);
    c.beginPath(); c.moveTo(82, -128); c.lineTo(112, -140); c.stroke(); c.beginPath(); c.moveTo(82, -124); c.lineTo(112, -124); c.stroke();
    // mascherina e occhio
    El(c, 40, -150, 26, 19, V("#5a3424"), 0, -0.15f);
    if (f == E_COLPITO) {
        c.strokeStyle(V("#0c0606")); c.lineWidth(5);
        c.beginPath(); c.moveTo(32, -160); c.lineTo(52, -142); c.stroke(); c.beginPath(); c.moveTo(52, -160); c.lineTo(32, -142); c.stroke();
    } else if (f == E_FESTA) {
        c.strokeStyle(V("#0c0606")); c.lineWidth(5); c.beginPath(); c.arc(42, -145, 11, 3.5f, 6.0f); c.stroke();
    } else {
        El(c, 42, -152, 13, 17, rgs(42, -152, 2, 18, { { 0, "#3a2a2a" }, { 1, "#0c0606" } }), 3);
        El(c, 37, -159, 5, 6, V("#ffffff"), 0); El(c, 47, -145, 2.5f, 2.5f, V("#ffffff"), 0);
    }
    El(c, 22, -122, 12, 7, V("rgba(240,120,130,0.45)"), 0);
    // elmetto da minatore
    c.beginPath(); c.moveTo(-38, -170); c.bezierCurveTo(-40, -232, 70, -238, 76, -170);
    Riempi(c, lg(0, -230, 0, -170, { sh(elmetto, 0.45f), elmetto, sh(elmetto, -0.25f) }), 6);
    c.beginPath(); c.moveTo(-46, -172); c.bezierCurveTo(18, -182, 70, -178, 86, -170); c.bezierCurveTo(88, -160, 70, -160, 60, -162); c.bezierCurveTo(10, -168, -30, -164, -46, -162);
    Riempi(c, lg(0, -180, 0, -160, { sh(elmetto, -0.1f), sh(elmetto, -0.35f) }));
    c.strokeStyle(V("rgba(255,255,255,0.7)")); c.lineWidth(6); c.beginPath(); c.arc(10, -180, 40, 3.6f, 4.3f); c.stroke();
    c.strokeStyle(V(sh(elmetto, -0.3f))); c.lineWidth(4); c.beginPath(); c.moveTo(18, -226); c.quadraticCurveTo(22, -200, 20, -178); c.stroke();
    // lampada
    El(c, 62, -198, 16, 16, lg(0, -214, 0, -182, { "#e8e8ee", "#8c8c98" }), 5);
    El(c, 66, -198, 10, 10, rgs(64, -201, 1, 11, { { 0, "#ffffff" }, { 0.5f, "#fff3a8" }, { 1, "#f1c040" } }), 3);
    c.restore();
}

// Bruco Brontolone: f 0/1 cammina, 2 arrabbiato (scava), 3 fuori gioco
void DipingiBruco(K& c, int f, const std::string& col, const std::string& macchie) {
    c.save(); c.translate(166, 160); c.scale(1.55f, 1.55f);
    std::string cc = f == 2 ? mixc(col, "#ff7a3a", 0.3f) : col;
    for (int k = 3; k >= 1; k--) {
        float bx = -k * 22.0f, by = std::sin(k * 1.7f + (f == 1 ? 1.6f : 0)) * 4;
        El(c, bx, by, 20, 20, rgs(bx - 6, by - 8, 2, 22, { { 0, sh(cc, 0.45f) }, { 0.6f, cc }, { 1, sh(cc, -0.4f) } }), 4);
        El(c, bx, by - 6, 5, 4, V(macchie), 0);
        c.strokeStyle(V(OL)); c.lineWidth(4);
        float g = (f == 1 ? ((k % 2) ? 3.0f : -3.0f) : 0.0f);
        c.beginPath(); c.moveTo(bx - 4, by + 18); c.lineTo(bx - 6 + g, by + 26); c.moveTo(bx + 6, by + 18); c.lineTo(bx + 6 - g, by + 26); c.stroke();
    }
    El(c, 8, -8, 26, 24, rgs(0, -18, 2, 30, { { 0, sh(cc, 0.5f) }, { 0.6f, sh(cc, 0.08f) }, { 1, sh(cc, -0.4f) } }), 5);
    c.strokeStyle(V(OL)); c.lineWidth(4);
    c.beginPath(); c.moveTo(0, -30); c.quadraticCurveTo(-4, -46, -12, -50); c.moveTo(14, -30); c.quadraticCurveTo(18, -48, 26, -50); c.stroke();
    El(c, -12, -50, 5, 5, V("#e2283a"), 3); El(c, 26, -50, 5, 5, V("#e2283a"), 3);
    El(c, 10, -12, 7, 8, V("#ffffff"), 3); El(c, 24, -12, 7, 8, V("#ffffff"), 3);
    if (f == 3) {
        c.strokeStyle(V(OL)); c.lineWidth(4);
        for (float ex : { 10.0f, 24.0f }) { c.beginPath(); c.moveTo(ex - 5, -17); c.lineTo(ex + 5, -7); c.moveTo(ex + 5, -17); c.lineTo(ex - 5, -7); c.stroke(); }
    } else {
        El(c, 13, -11, 3.5f, 4.5f, V("#111111"), 0); El(c, 27, -11, 3.5f, 4.5f, V("#111111"), 0);
        c.strokeStyle(V(OL)); c.lineWidth(5);
        c.beginPath(); c.moveTo(3, -26); c.lineTo(15, -20); c.moveTo(31, -26); c.lineTo(20, -20); c.stroke();
        c.lineWidth(4); c.beginPath(); c.moveTo(12, 4); c.quadraticCurveTo(20, -2, 28, 4); c.stroke();
        if (f == 2) {   // mandibole da scavo e guance rosse
            El(c, 2, -2, 7, 4, V("rgba(255,80,60,0.5)"), 0);
            c.beginPath(); c.moveTo(30, 0); c.lineTo(44, -4); c.lineTo(36, 6); Riempi(c, V("#f4e6d4"), 3);
            c.beginPath(); c.moveTo(30, 6); c.lineTo(44, 10); c.lineTo(34, 12); Riempi(c, V("#f4e6d4"), 3);
        }
    }
    c.restore();
}
// Ruspino: scarabeo blu con la pala; f 0/1 zampe
void DipingiRuspino(K& c, int f, const std::string& col, const std::string& pala) {
    c.save(); c.translate(96, 140); c.scale(1.7f, 1.7f);
    c.strokeStyle(V(OL)); c.lineWidth(5);
    for (int k = 0; k < 3; k++) { float lx = -22 + k * 16.0f, g = (f == 1) == (k % 2 == 0) ? 5.0f : -5.0f; c.beginPath(); c.moveTo(lx, 10); c.lineTo(lx - 8 + g, 30); c.stroke(); }
    c.beginPath(); c.moveTo(-40, 14); c.bezierCurveTo(-40, -30, 30, -36, 34, 14);
    Riempi(c, rgs(-10, -22, 4, 50, { { 0, sh(col, 0.5f) }, { 0.5f, col }, { 1, sh(col, -0.45f) } }));
    c.strokeStyle(V(sh(col, -0.5f))); c.lineWidth(3); c.beginPath(); c.moveTo(-4, -22); c.lineTo(-4, 12); c.stroke();
    El(c, -18, -12, 10, 6, V("rgba(255,255,255,0.45)"), 0, -0.5f);
    El(c, 36, 0, 18, 16, V("#2a2a4a"), 5); El(c, 40, -4, 5, 6, V("#ffffff"), 2); El(c, 42, -3, 2.5f, 3, V("#000000"), 0);
    c.beginPath(); c.moveTo(44, -12); c.bezierCurveTo(62, -30, 80, -26, 84, -14); c.bezierCurveTo(74, -10, 62, -6, 52, -2);
    Riempi(c, lg(50, -30, 80, 0, { sh(pala, 0.2f), sh(pala, -0.35f) }), 4);
    c.restore();
}
void DipingiApe(K& c, int f, bool regina, const std::string& giallo, const std::string& nero) {
    c.save();
    if (regina) { c.translate(122, 150); c.scale(2, 2); } else { c.translate(113, 150); c.scale(3, 3); }
    float ali = f == 1 ? 0.25f : 0.0f;
    if (regina) {
        for (int s = -1; s <= 1; s += 2) { c.save(); c.rotate(s * 0.5f + s * ali); El(c, -8.0f * s, -34, 16, 26, V("rgba(220,240,255,0.75)"), 3); c.restore(); }
    } else { c.save(); c.rotate(ali); El(c, -4, -20, 10, 14, V("rgba(220,240,255,0.75)"), 3); c.restore(); }
    float rx = regina ? 34.0f : 20.0f, ry = regina ? 26.0f : 15.0f;
    El(c, 0, 0, rx, ry, lgs(-rx, 0, rx, 0, { { 0, giallo }, { 0.22f, giallo }, { 0.23f, nero }, { 0.4f, nero }, { 0.41f, giallo }, { 0.6f, giallo }, { 0.61f, nero }, { 0.78f, nero }, { 0.79f, giallo } }), regina ? 5.0f : 4.0f);
    if (regina) {
        El(c, 34, -6, 18, 18, V(giallo), 5); El(c, 40, -10, 5, 6, V("#111111"), 0); El(c, 41, -12, 2, 2, V("#ffffff"), 0);
        c.beginPath(); c.moveTo(22, -22); c.lineTo(24, -40); c.lineTo(30, -30); c.lineTo(36, -44); c.lineTo(42, -30); c.lineTo(48, -40); c.lineTo(48, -22);
        Riempi(c, lg(0, -44, 0, -22, { "#fff3a0", "#e0a010" }), 3);
        El(c, 36, -34, 3, 3, V("#e2283a"), 0);
        c.beginPath(); c.moveTo(-34, 4); c.lineTo(-46, 2); c.lineTo(-34, -4); Riempi(c, V(nero), 2);
    } else {
        El(c, 20, -2, 10, 10, V(giallo), 4); El(c, 23, -4, 3, 4, V("#111111"), 0);
    }
    c.restore();
}
void DipingiFrutto(K& c, int tipo) {
    c.save(); c.translate(64, 70); c.scale(1.6f, 1.6f);
    if (tipo == 0) {   // fragola
        c.beginPath(); c.moveTo(0, 30); c.bezierCurveTo(-28, 0, -30, -22, -14, -24); c.bezierCurveTo(-4, -26, 4, -26, 14, -24); c.bezierCurveTo(30, -22, 28, 0, 0, 30);
        Riempi(c, rgs(-8, -8, 2, 34, { { 0, "#ff7a7a" }, { 0.6f, "#e2283a" }, { 1, "#9e1426" } }), 4);
        const float sx[8] = { -10, 2, 12, -6, 6, 0, -14, 14 }, sy[8] = { -10, -12, -6, 2, 4, 16, -2, 6 };
        for (int k = 0; k < 8; k++) El(c, sx[k], sy[k], 2, 3, V("#ffe38a"), 0);
        c.beginPath(); c.moveTo(-16, -24); c.lineTo(-8, -36); c.lineTo(0, -28); c.lineTo(8, -38); c.lineTo(16, -24); c.quadraticCurveTo(0, -18, -16, -24);
        Riempi(c, V("#4fb848"), 3);
        El(c, -8, -10, 5, 8, V("rgba(255,255,255,0.5)"), 0, -0.4f);
    } else if (tipo == 1) {   // uva
        const float ax[8] = { -14, 0, 14, -16, 16, -8, 8, 0 }, ay[8] = { -14, -16, -14, 2, 2, 0, 0, 14 };
        for (int k = 0; k < 8; k++) El(c, ax[k], ay[k], 11, 11, rgs(ax[k] - 4, ay[k] - 4, 1, 12, { { 0, "#d9a0ff" }, { 0.6f, "#8a3fc0" }, { 1, "#4b1a73" } }), 3);
        for (int k = 0; k < 8; k++) El(c, ax[k] - 4, ay[k] - 4, 2.5f, 3, V("rgba(255,255,255,0.6)"), 0);
        c.strokeStyle(V("#6b4428")); c.lineWidth(4); c.beginPath(); c.moveTo(0, -26); c.quadraticCurveTo(4, -34, 10, -36); c.stroke();
        c.beginPath(); c.moveTo(2, -28); c.bezierCurveTo(-14, -40, -24, -30, -20, -24); c.bezierCurveTo(-10, -24, -4, -26, 2, -28); Riempi(c, V("#6fbf4a"), 3);
    } else if (tipo == 2) {   // mirtilli
        const float ax[4] = { -12, 12, 0, 0 }, ay[4] = { 6, 6, -10, 14 };
        for (int k = 0; k < 4; k++) {
            El(c, ax[k], ay[k], 13, 13, rgs(ax[k] - 4, ay[k] - 5, 1, 14, { { 0, "#9fc4ff" }, { 0.55f, "#3a5fc8" }, { 1, "#1c2c72" } }), 3);
            c.beginPath(); for (int q = 0; q < 5; q++) { float a = q / 5.0f * TAU; if (q == 0) c.moveTo(ax[k] + std::cos(a) * 4, ay[k] - 6 + std::sin(a) * 4); else c.lineTo(ax[k] + std::cos(a) * 4, ay[k] - 6 + std::sin(a) * 4); }
            c.closePath(); c.fillStyle(V("#1a2558")); c.fill();
        }
        c.beginPath(); c.moveTo(0, -22); c.bezierCurveTo(14, -36, 26, -28, 22, -20); c.bezierCurveTo(14, -18, 6, -20, 0, -22); Riempi(c, V("#5cc04f"), 3);
    } else if (tipo == 3) {   // lamponi (con la brina)
        for (int rr = 0; rr < 4; rr++) for (int k = 0; k <= 3 - (rr == 3 ? 1 : 0); k++) {
            float x = -15 + k * 10.0f + (rr % 2) * 5, y = -12 + rr * 10.0f;
            if (rr == 3) x += 5;
            El(c, x, y, 7, 7, rgs(x - 2, y - 2, 1, 8, { { 0, "#ffb0c8" }, { 0.6f, "#e0306a" }, { 1, "#8a1040" } }), 2);
        }
        c.beginPath(); c.moveTo(-16, -20); c.lineTo(-6, -30); c.lineTo(0, -22); c.lineTo(8, -32); c.lineTo(16, -20); c.quadraticCurveTo(0, -16, -16, -20); Riempi(c, V("#4fb848"), 3);
        for (int k = 0; k < 6; k++) El(c, -14 + k * 6.0f, -6 + (k % 3) * 10.0f, 1.6f, 1.6f, V("rgba(235,250,255,0.9)"), 0);
    } else if (tipo == 4) {   // prugna
        El(c, 0, 4, 24, 26, rgs(-8, -6, 2, 30, { { 0, "#c9a0f0" }, { 0.5f, "#6a3aa8" }, { 1, "#341460" } }), 4);
        c.strokeStyle(V("rgba(40,10,70,0.6)")); c.lineWidth(3); c.beginPath(); c.moveTo(2, -20); c.quadraticCurveTo(10, 4, 4, 28); c.stroke();
        El(c, -9, -6, 5, 9, V("rgba(255,255,255,0.45)"), 0, -0.3f);
        c.strokeStyle(V("#6b4428")); c.lineWidth(4); c.beginPath(); c.moveTo(0, -22); c.lineTo(3, -32); c.stroke();
        c.beginPath(); c.moveTo(3, -30); c.bezierCurveTo(16, -42, 26, -34, 22, -28); c.bezierCurveTo(14, -26, 8, -28, 3, -30); Riempi(c, V("#6fbf4a"), 3);
    } else {   // pera
        c.beginPath(); c.moveTo(0, -24); c.bezierCurveTo(10, -24, 12, -10, 16, -2); c.bezierCurveTo(28, 12, 22, 30, 0, 30); c.bezierCurveTo(-22, 30, -28, 12, -16, -2); c.bezierCurveTo(-12, -10, -10, -24, 0, -24);
        Riempi(c, rgs(-6, 0, 2, 32, { { 0, "#f6f0a0" }, { 0.55f, "#c8d050" }, { 1, "#7a8a20" } }), 4);
        El(c, -8, 6, 4, 8, V("rgba(255,255,255,0.45)"), 0, -0.2f);
        c.strokeStyle(V("#6b4428")); c.lineWidth(4); c.beginPath(); c.moveTo(0, -24); c.quadraticCurveTo(2, -32, -2, -36); c.stroke();
    }
    c.restore();
}
void DipingiPeso(K& c, int tipo, bool rotto) {
    c.save(); c.translate(80, 84);
    if (tipo == 0) {   // anguria
        if (rotto) {
            for (int s = -1; s <= 1; s += 2) {
                c.save(); c.translate(s * 34.0f, 20); c.rotate(s * 0.25f);
                c.beginPath(); c.moveTo(-40, 0); c.arc(0, 0, 40, PI_F, TAU); c.closePath(); c.fillStyle(V("#2f7a30")); c.fill();
                c.beginPath(); c.moveTo(-34, 0); c.arc(0, 0, 34, PI_F, TAU); c.closePath(); c.fillStyle(rgs(0, 0, 4, 34, { { 0, "#ff8a8a" }, { 1, "#e0283a" } })); c.fill();
                for (int k = 0; k < 5; k++) El(c, -20 + k * 10.0f, -14 + (k % 2) * 6.0f, 2, 3.5f, V("#1a1010"), 0);
                c.beginPath(); c.moveTo(-40, 0); c.arc(0, 0, 40, PI_F, TAU); c.closePath(); c.lineWidth(4); c.strokeStyle(V(OL)); c.stroke();
                c.restore();
            }
        } else {
            c.scale(1.6f, 1.6f);
            El(c, 0, 0, 44, 36, rgs(-14, -14, 4, 50, { { 0, "#8ee07a" }, { 0.6f, "#3a9a3a" }, { 1, "#1e5e24" } }));
            c.save(); c.beginPath(); c.ellipse(0, 0, 44, 36, 0, 0, TAU); c.clip();
            c.strokeStyle(V("#1d5a22")); c.lineWidth(7);
            for (int k = -3; k <= 3; k++) { c.beginPath(); c.moveTo(k * 13.0f, -40); c.bezierCurveTo(k * 16.0f + 6, -14, k * 16.0f - 6, 14, k * 13.0f, 40); c.stroke(); }
            c.restore();
            c.beginPath(); c.ellipse(0, 0, 44, 36, 0, 0, TAU); c.lineWidth(5); c.strokeStyle(V(OL)); c.stroke();
            El(c, -16, -16, 10, 6, V("rgba(255,255,255,0.4)"), 0, -0.5f);
        }
    } else if (tipo == 1) {   // zucca
        if (rotto) {
            for (int s = -1; s <= 1; s += 2) {
                c.save(); c.translate(s * 30.0f, 24); c.rotate(s * 0.3f);
                c.beginPath(); c.moveTo(-34, 0); c.arc(0, 0, 34, PI_F, TAU); c.closePath(); Riempi(c, rgs(0, -10, 3, 34, { { 0, "#ffd890" }, { 1, "#f08a1c" } }), 4);
                for (int k = 0; k < 6; k++) El(c, -18 + k * 7.0f, -10 - (k % 2) * 6.0f, 3, 2, V("#fff6d8"), 1);
                c.restore();
            }
        } else {
            c.scale(1.45f, 1.45f);
            const float zx[5] = { -24, 24, -12, 12, 0 }, zr[5] = { 22, 22, 26, 26, 26 };
            for (int k = 0; k < 5; k++) El(c, zx[k], 0, zr[k], 34, rgs(zx[k] - 8, -12, 3, 40, { { 0, "#ffc35a" }, { 0.6f, "#f08a1c" }, { 1, "#b0520c" } }), 4);
            c.beginPath(); c.moveTo(-6, -46); c.lineTo(6, -46); c.lineTo(6, -30); c.lineTo(-6, -30); Riempi(c, V("#5e7a2a"), 4);
            El(c, -10, -14, 6, 10, V("rgba(255,255,255,0.35)"), 0, -0.3f);
        }
    } else if (tipo == 2) {   // pigna gigante
        if (rotto) {
            Caso r; r.Semina(5);
            for (int k = 0; k < 12; k++) { float x = r.F(-60, 60), y = r.F(10, 40); c.save(); c.translate(x, y); c.rotate(r.F(0, TAU)); c.beginPath(); c.moveTo(-10, 4); c.bezierCurveTo(-6, -10, 6, -10, 10, 4); c.lineTo(0, 10); Riempi(c, rgs(0, -4, 1, 12, { { 0, "#c88a52" }, { 1, "#7a4a26" } }), 2); c.restore(); }
            El(c, 0, 30, 10, 6, V("#f0e0c0"), 2); El(c, 22, 36, 8, 5, V("#f0e0c0"), 2); El(c, -24, 34, 8, 5, V("#f0e0c0"), 2);
        } else {
            c.scale(1.55f, 1.55f);
            El(c, 0, 0, 30, 42, V("#6b4024"));
            for (int rr = -3; rr <= 3; rr++) for (int k = -2; k <= 2; k++) {
                float px = k * 11.0f + ((rr % 2) ? 5.0f : 0.0f), py = rr * 11.0f;
                if (px * px / 900 + py * py / 1764 > 0.8f) continue;
                c.beginPath(); c.moveTo(px - 8, py + 4); c.bezierCurveTo(px - 4, py - 8, px + 4, py - 8, px + 8, py + 4); c.lineTo(px, py + 8);
                Riempi(c, rgs(px, py - 4, 1, 12, { { 0, "#c88a52" }, { 1, "#7a4a26" } }), 2);
            }
        }
    } else {   // palla di neve
        if (rotto) {
            El(c, 0, 30, 64, 22, rgs(-10, 20, 4, 64, { { 0, "#ffffff" }, { 1, "#a8c8f0" } }), 4);
            for (int k = 0; k < 5; k++) { c.save(); c.translate(-40 + k * 20.0f, 6 - (k % 2) * 10.0f); c.rotate(0.8f); c.beginPath(); c.moveTo(0, -10); c.lineTo(5, 0); c.lineTo(0, 10); c.lineTo(-5, 0); Riempi(c, V("rgba(200,235,255,0.9)"), 2); c.restore(); }
        } else {
            El(c, 0, 0, 62, 60, rgs(-20, -22, 6, 70, { { 0, "#ffffff" }, { 0.6f, "#e0ecfa" }, { 1, "#8aa8d8" } }));
            c.strokeStyle(V("rgba(120,150,200,0.5)")); c.lineWidth(3);
            c.beginPath(); c.arc(-6, 6, 40, 0.3f, 1.6f); c.stroke(); c.beginPath(); c.arc(10, -4, 30, 3.6f, 4.6f); c.stroke();
            El(c, -24, -26, 12, 8, V("rgba(255,255,255,0.9)"), 0, -0.6f);
        }
    }
    c.restore();
}
void DipingiCeppo(K& c) {
    c.save(); c.translate(96, 108); c.scale(1.6f, 1.6f);
    c.beginPath(); c.moveTo(-40, -10); c.lineTo(-44, 36); c.lineTo(44, 36); c.lineTo(40, -10);
    Riempi(c, lg(-40, 0, 40, 0, { "#6b4024", "#9a6a3e", "#5a341c" }));
    c.strokeStyle(V("rgba(50,25,10,0.5)")); c.lineWidth(2.5f);
    for (int k = 0; k < 5; k++) { c.beginPath(); c.moveTo(-34 + k * 16.0f, -2); c.lineTo(-36 + k * 17.0f, 32); c.stroke(); }
    // radici
    c.beginPath(); c.moveTo(-44, 30); c.quadraticCurveTo(-60, 34, -66, 44); c.lineTo(-40, 40); Riempi(c, V("#6b4024"), 4);
    c.beginPath(); c.moveTo(44, 30); c.quadraticCurveTo(60, 34, 66, 44); c.lineTo(40, 40); Riempi(c, V("#5a341c"), 4);
    El(c, 0, -10, 40, 12, V("#e8c48c"), 5);
    c.strokeStyle(V("#b08850")); c.lineWidth(2.5f);
    for (float rr : { 8.0f, 18.0f, 28.0f }) { c.beginPath(); c.ellipse(0, -10, rr, rr * 0.3f, 0, 0, TAU); c.stroke(); }
    // il buco da cui escono i bruchi
    El(c, 0, 14, 16, 12, V("#1a0e08"), 4);
    c.restore();
}
void DipingiMiele(K& c) {
    c.save(); c.translate(64, 70); c.scale(1.6f, 1.6f);
    c.beginPath(); c.moveTo(-20, -18); c.lineTo(20, -18); c.bezierCurveTo(24, 0, 22, 22, 0, 24); c.bezierCurveTo(-22, 22, -24, 0, -20, -18);
    Riempi(c, rgs(-6, 0, 2, 30, { { 0, "#ffe38a" }, { 0.6f, "#f0a818" }, { 1, "#b06a08" } }), 4);
    c.beginPath(); c.moveTo(-22, -26); c.lineTo(22, -26); c.lineTo(22, -16); c.lineTo(-22, -16); Riempi(c, V("#e8d6b0"), 3);
    c.strokeStyle(V("#c03a2a")); c.lineWidth(3); c.beginPath(); c.moveTo(-22, -21); c.lineTo(22, -21); c.stroke();
    El(c, -8, -2, 4, 9, V("rgba(255,255,255,0.55)"), 0, -0.2f);
    c.restore();
}
void DipingiSeme(K& c) {
    c.save(); c.translate(48, 58); c.scale(1.45f, 1.45f);
    c.beginPath(); c.moveTo(0, -26); c.bezierCurveTo(22, -20, 26, 10, 0, 28); c.bezierCurveTo(-26, 10, -22, -20, 0, -26);
    Riempi(c, rgs(-6, -6, 2, 30, { { 0, "#ffe9a0" }, { 0.6f, "#e8b23a" }, { 1, "#b07818" } }), 4);
    c.strokeStyle(V("rgba(150,95,20,0.6)")); c.lineWidth(2.5f); c.beginPath(); c.moveTo(0, -20); c.quadraticCurveTo(6, 0, 0, 24); c.stroke();
    El(c, -8, -8, 4, 7, V("rgba(255,255,255,0.85)"), 0, -0.4f);
    c.strokeStyle(V("#3f8f3a")); c.lineWidth(4); c.beginPath(); c.moveTo(0, -26); c.quadraticCurveTo(2, -36, -2, -42); c.stroke();
    c.beginPath(); c.moveTo(-2, -40); c.bezierCurveTo(-16, -50, -26, -40, -22, -34); c.bezierCurveTo(-14, -36, -6, -38, -2, -40); Riempi(c, V("#6fcf5f"), 3);
    c.beginPath(); c.moveTo(0, -40); c.bezierCurveTo(12, -54, 24, -48, 22, -40); c.bezierCurveTo(14, -38, 6, -38, 0, -40); Riempi(c, V("#5cc04f"), 3);
    c.restore();
}
void DipingiFiore(K& c) {
    c.save(); c.translate(32, 32);
    for (int k = 0; k < 5; k++) { c.save(); c.rotate(k / 5.0f * TAU); El(c, 0, -13, 8, 13, rgs(0, -12, 1, 14, { { 0, "#ffe0f0" }, { 1, "#ff6fae" } }), 3); c.restore(); }
    El(c, 0, 0, 8, 8, V("#ffd23a"), 3);
    c.restore();
}
void DipingiPetalo(K& c) {
    c.save(); c.translate(24, 30); El(c, 0, 0, 12, 20, rgs(0, -6, 1, 22, { { 0, "#ffe0f0" }, { 1, "#ff6fae" } }), 3); c.restore();
}

// Lo sfondo del livello: cielo e prato in alto, la terra a strati sotto. Disegnato in coordinate 1920x1080.
void DipingiTerreno(K& c, int tema, const std::string& cielo1, const std::string& cielo2, const std::string& terra, const std::string& terra2,
                    int tana, uint64_t seme, const std::vector<std::pair<int, int>>& funghi) {
    c.save(); c.scale(1280.0f / 1920.0f, 720.0f / 1080.0f);
    Caso r; r.Semina(seme);
    // cielo
    c.fillStyle(lg(0, 0, 0, GY, { cielo1, cielo2 })); c.fillRect(0, 0, 1920, GY + 4);
    if (tema == 2) {
        for (int k = 0; k < 70; k++) El(c, r.F(0, 1920), r.F(HUD, GY - 30), r.F(1, 2.2f), r.F(1, 2.2f), V("rgba(255,255,255,0.85)"), 0);
        El(c, 1650, 150, 30, 30, rgs(1640, 140, 2, 32, { { 0, "#ffffff" }, { 1, "#fff2c8" } }), 0);
    } else if (tema == 0) {
        c.lighter(); El(c, 1580, 140, 70, 70, rgs(1580, 140, 10, 70, { { 0, "rgba(255,250,200,0.9)" }, { 1, "rgba(255,240,150,0)" } }), 0); c.normal();
        El(c, 1580, 140, 26, 26, V("#fff6c0"), 0);
    } else if (tema == 1) {
        El(c, 300, GY - 20, 90, 90, rgs(300, GY - 20, 10, 90, { { 0, "rgba(255,220,140,0.95)" }, { 1, "rgba(255,160,80,0)" } }), 0);
    } else {
        for (int k = 0; k < 90; k++) El(c, r.F(0, 1920), r.F(HUD, GY - 10), 2.5f, 2.5f, V("rgba(255,255,255,0.9)"), 0);
    }
    // alberi e piante del prato (non sopra la tana)
    float tx = Px((float)tana);
    for (int k = 0; k < 9; k++) {
        float x = 80 + k * 225 + r.F(-50, 50);
        if (std::fabs(x - tx) < 110) continue;
        float h = r.F(70, 100);
        if (tema == 0) { ColoriAlbero a{ "#6a4a2a", "#2a7a3a", "#4aa84a", "#8ad86a", "#c8f0a0", "#ffffff", "#ff5a6a" }; AlberoTondo(c, x, GY - 8, h, a, 5 + k); }
        else if (tema == 1) { ColoriAlbero a{ "#6a4a2a", "#a8401a", "#e0782a", "#ffb04a", "#ffd890", "#ffffff", "#8a3fc0" }; AlberoTondo(c, x, GY - 8, h, a, 5 + k); }
        else if (tema == 2) { ColoriFungo f{ "#e8e0d0", "#ffffff", k % 2 ? "#ff6ab8" : "#6ad0ff", "#ffffff" }; Fungo(c, x, GY - 8, h * 0.6f, f, 9 + k); }
        else { ColoriAlbero a{ "#4a3a2a", "#2a4a5a", "#3a6a7a", "#6a9aaa", "", "", "" }; a.snow = true; Pino(c, x, GY - 8, h * 1.1f, a); }
    }
    // prato (o neve)
    std::string erba1 = tema == 0 ? "#7fd65a" : tema == 1 ? "#c8b04a" : tema == 2 ? "#3f7a5a" : "#ffffff";
    std::string erba2 = tema == 0 ? "#3f9a3a" : tema == 1 ? "#7a7a2a" : tema == 2 ? "#1e4a3a" : "#b8d0f0";
    c.beginPath(); c.moveTo(0, GY + 6);
    for (int x = 0; x <= 1920; x += 12) c.lineTo((float)x, GY - 14 - ((x % 24) ? 6.0f : 14.0f) * r.F(0.6f, 1));
    c.lineTo(1920, GY + 6); c.closePath(); c.fillStyle(lg(0, GY - 26, 0, GY + 6, { erba1, erba2 })); c.fill();
    // terra a strati
    c.fillStyle(lgs(0, GY, 0, 1080, { { 0, sh(terra, 0.08f) }, { 0.4f, terra }, { 0.8f, terra2 }, { 1, sh(terra2, -0.25f) } })); c.fillRect(0, GY, 1920, 1080 - GY);
    for (int k = 1; k < 4; k++) {
        float y0 = GY + k * 200.0f;
        c.beginPath(); c.moveTo(0, y0);
        for (int x = 0; x <= 1920; x += 40) c.lineTo((float)x, y0 + std::sin(x / 180.0f + k * 2) * 18);
        for (int x = 1920; x >= 0; x -= 40) c.lineTo((float)x, y0 + 14 + std::sin(x / 160.0f + k) * 10);
        c.closePath(); c.fillStyle(V(rgba(sh(terra2, -0.3f), 0.3f))); c.fill();
    }
    std::string grana = tema == 2 ? "#9890c0" : tema == 3 ? "#e0f0ff" : sh(terra, -0.4f);
    for (int k = 0; k < 700; k++) El(c, r.F(0, 1920), r.F(GY, 1080), r.F(1, 3.5f), r.F(1, 3), V(rgba(grana, r.F(0.15f, 0.4f))), 0);
    std::string s1 = tema == 2 ? "#9a96b8" : tema == 3 ? "#e8f4ff" : "#d2b896", s2 = tema == 2 ? "#4a4660" : tema == 3 ? "#7a98c8" : "#7a6250";
    for (int k = 0; k < 80; k++) { float x = r.F(0, 1920), y = r.F(GY + 20, 1080), rr = r.F(5, 15); El(c, x, y, rr, rr * 0.7f, rgs(x - rr / 3, y - rr / 3, 1, rr, { { 0, s1 }, { 1, s2 } }), 2.5f, r.F(0, 3)); }
    c.strokeStyle(V(rgba(sh(terra, -0.6f), 0.75f))); c.lineWidth(6);
    for (int k = 0; k < 14; k++) {
        float x = r.F(0, 1920), y = GY;
        c.lineWidth(r.F(4, 9)); c.beginPath(); c.moveTo(x, y);
        for (int q = 0; q < 5; q++) { x += r.F(-30, 30); y += r.F(25, 50); c.lineTo(x, y); }
        c.stroke();
    }
    if (tema == 3) {   // cristalli di ghiaccio nella terra
        for (int k = 0; k < 18; k++) { float x = r.F(0, 1920), y = r.F(GY + 30, 1060); c.save(); c.translate(x, y); c.rotate(r.F(-0.5f, 0.5f)); c.beginPath(); c.moveTo(0, -18); c.lineTo(7, 0); c.lineTo(0, 18); c.lineTo(-7, 0); Riempi(c, V("rgba(200,235,255,0.7)"), 2); c.restore(); }
    }
    // i funghi luminosi della notte (dove la terra non e' ancora scavata)
    for (auto& f : funghi) {
        float x = Px((float)f.first), y = Py((float)f.second) + 34;
        std::string cap = (f.first + f.second) % 3 == 0 ? "#ff6ab8" : (f.first + f.second) % 3 == 1 ? "#6ad0ff" : "#9aff7a";
        c.beginPath(); c.moveTo(x - 10, y); c.lineTo(x - 8, y - 30); c.lineTo(x + 8, y - 30); c.lineTo(x + 10, y); Riempi(c, V("#efe6d0"), 4);
        c.beginPath(); c.moveTo(x - 36, y - 26); c.bezierCurveTo(x - 34, y - 68, x + 34, y - 68, x + 36, y - 26); Riempi(c, V(cap), 5);
        El(c, x - 14, y - 44, 5, 5, V("rgba(255,255,255,0.85)"), 0); El(c, x + 10, y - 52, 5, 5, V("rgba(255,255,255,0.85)"), 0);
    }
    // la tana di Nocciola nel prato
    El(c, tx, GY - 4, 58, 30, V("#2a170d"), 5);
    El(c, tx, GY, 46, 20, V("#140a05"), 0);
    // bordi del campo: un po' piu' scuri
    c.fillStyle(V("rgba(0,0,0,0.25)")); c.fillRect(0, GY, GX - 8, 1080 - GY); c.fillRect(GX + COLS * CELLA + 8, GY, 1920, 1080 - GY);
    c.fillRect(GX - 8, GY + RIGHE * CELLA + 8, COLS * CELLA + 16, 1080);
    c.restore();
}

// ======================= IL GIOCO =======================
class Frutteto : public GiocoArcade {
public:
    const char* Nome() const override { return "frutteto"; }
    std::string Titolo() const override { return "Nocciola e il Frutteto Sotterraneo"; }
    const char* ChiaveEffetti() const override { return "livelli"; }
    int IndiceEffetti() const override { return livello; }
    float TerraEffetti() const override { return GY; }
    std::string Tappa() const override { return "Livello " + std::to_string(livello + 1) + " - " + NomeLivello(livello); }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce o levetta: muoviti e scava le gallerie (nella terra vai piu' piano)",
                 "Spazio / A / clic: lancia il seme rimbalzino (cerca il bruco piu' vicino nelle gallerie, poi ricresce)",
                 "Raccogli tutti i frutti. Scava sotto angurie e zucche: cadono e schiacciano i bruchi (attenta a te!)",
                 "Spingi di lato i pesi. Il miele sul ceppo fa uscire l'Ape Regina. 7 petali = una vita in piu'" };
    }
    Brano MusicaMenu() const override { return BranoDi(TestoDi(Gen(), "musicaMenu", "Nocciola - Tema")); }

    // --- dati del progetto ---
    const json& Gen() const { static const json vuoto = json::object(); return cfg.contains("generale") ? cfg["generale"] : vuoto; }
    int NLivelli() const { return cfg.contains("livelli") && cfg["livelli"].is_array() && !cfg["livelli"].empty() ? (int)cfg["livelli"].size() : 1; }
    const json& LivJ(int k) const { static const json vuoto = json::object(); return cfg.contains("livelli") && cfg["livelli"].is_array() && k >= 0 && k < (int)cfg["livelli"].size() ? cfg["livelli"][k] : vuoto; }
    const json& NemJ(int k) const { static const json vuoto = json::object(); return cfg.contains("nemici") && cfg["nemici"].is_array() && k >= 0 && k < (int)cfg["nemici"].size() ? cfg["nemici"][k] : vuoto; }
    const json& Liv() const { return LivJ(livello); }
    std::string NomeLivello(int k) const { return TestoDi(LivJ(k), "nome", std::string(NOMI_MONDI[(std::max(0, k) / 6) % 4]) + " " + std::to_string(k % 6 + 1)); }
    int Tema() const { return std::max(0, std::min(3, IntDi(Liv(), "tema", 0))); }
    int TipoFrutto() const { return std::max(0, std::min(5, IntDi(Liv(), "frutto", 0))); }
    int TipoPeso() const { return std::max(0, std::min(3, IntDi(Liv(), "peso", 0))); }

    json Predefiniti() const override {
        json j;
        j["generale"] = { { "nome", "Nocciola" }, { "colorePelo", "#c58c55" }, { "coloreElmetto", "#f5c22c" }, { "coloreSciarpa", "#3fa34d" },
                          { "velocita", 3.3 }, { "vite", 3 }, { "vitaExtra", 20000 }, { "vitaOgni", 30000 },
                          { "puntiFrutto", 50 }, { "puntiFila", 500 }, { "puntiSchiaccia", 1000 }, { "puntiRotto", 500 }, { "puntiMiele", 1000 },
                          { "ricrescita", 2.5 }, { "durataSeme", 3.2 }, { "velocitaSeme", 9 }, { "petaliVita", 7 },
                          { "musicaMenu", "Nocciola - Tema" }, { "musicaFesta", "Nocciola - Festa" },
                          { "missione", "Salva i frutti del frutteto dai Bruchi Brontoloni!" }, { "fine", "IL FRUTTETO E' SALVO! GRAZIE, NOCCIOLA!" } };
        const char* terra[4][2] = { { "#8a5a32", "#5a3622" }, { "#9a5634", "#5e2c1c" }, { "#4e4258", "#262036" }, { "#7a6a7a", "#3a3a56" } };
        const char* cieli[4][2] = { { "#7cc8ff", "#d6f0ff" }, { "#f6a86a", "#ffe2b0" }, { "#0c1236", "#2a2f66" }, { "#a8c8f0", "#eef6ff" } };
        const int frutti[4] = { 0, 1, 2, 3 };
        for (int w = 0; w < 4; w++)
            for (int k = 0; k < 6; k++) {
                int n = w * 6 + k;
                json l = { { "nome", std::string(NOMI_MONDI[w]) + " " + std::to_string(k + 1) }, { "tema", w },
                           { "frutto", k == 5 ? (w + 4) % 6 : frutti[w] }, { "peso", w },
                           { "terra", terra[w][0] }, { "terra2", terra[w][1] }, { "cielo", cieli[w][0] }, { "cielo2", cieli[w][1] },
                           { "buio", w == 2 ? 0.62 : 0.0 }, { "gruppi", 3 + (k >= 3 ? 1 : 0) + (w >= 2 ? 1 : 0) }, { "pesi", 3 + (k % 3) },
                           { "bruchi", 4 + w + k / 2 }, { "ruspini", n == 0 ? 0 : (k >= 2 ? 1 + w / 2 : (w > 0 ? 1 : 0)) }, { "inCampo", 3 + (w >= 2 ? 1 : 0) + (k >= 4 ? 1 : 0) },
                           { "ogni", std::max(1.6, 4.6 - 0.35 * w - 0.12 * k) }, { "velocita", 0.82 + 0.06 * w + 0.025 * k },
                           { "fiori", 25 }, { "miele", 1 }, { "bonus", 1000 + 250 * n }, { "sorpresa", 1 },
                           { "musica", std::string("Nocciola - ") + NOMI_MONDI[w] } };
                j["livelli"].push_back(l);
            }
        const char* nc[4][2] = { { "#7ccf48", "#ffd84a" }, { "#2f6fd0", "#e8e8f0" }, { "#ffd23a", "#3a2414" }, { "#ffd23a", "#3a2414" } };
        const int vel[4] = { 100, 85, 70, 90 }, pt[4] = { 500, 800, 4000, 1000 };
        for (int k = 0; k < 4; k++)
            j["nemici"].push_back({ { "nome", NOMI_NEMICI[k] }, { "colore", nc[k][0] }, { "colore2", nc[k][1] }, { "velocita", vel[k] }, { "punti", pt[k] } });
        j["nemici"][0]["pazienza"] = 7;
        json su = json::object();
        for (auto& n : NomiSuoni()) su[n.first] = "";
        j["suoni"] = su;
        return j;
    }
    static std::vector<std::pair<std::string, std::string>> NomiSuoni() {
        return { { "fr_scava", "Nocciola scava" }, { "fr_frutto", "Frutto raccolto" }, { "fr_fila", "Otto frutti di fila" }, { "fr_seme", "Lancio del seme" },
                 { "fr_rimbalzo", "Il seme rimbalza" }, { "fr_preso", "Nemico fermato dal seme" }, { "fr_ricresce", "Il seme e' ricresciuto" },
                 { "fr_traballa", "Un peso traballa" }, { "fr_cade", "Un peso cade" }, { "fr_schiaccia", "Nemici schiacciati" }, { "fr_rotto", "Bonus del peso rotto" },
                 { "fr_spinge", "Peso spinto" }, { "fr_esce", "Un bruco esce dal ceppo" }, { "fr_rabbia", "Un bruco si arrabbia" }, { "fr_miele", "Barattolo di miele" },
                 { "fr_ape", "Arriva l'Ape Regina" }, { "fr_petalo", "Petalo raccolto" }, { "fr_vita", "Vita in piu'" }, { "fr_colpita", "Nocciola colpita" }, { "fr_festa", "Livello completato" } };
    }
    json Schema() const override {
        json voci = json::array();
        auto Cat = [&](const char* chiave, const char* nome, bool lista, const char* aiuto, json campi, int min = 0, int max = 0, const char* elemento = "") {
            json c = { { "chiave", chiave }, { "nome", nome }, { "lista", lista }, { "aiuto", aiuto }, { "campi", campi } };
            if (lista) { c["min"] = min; c["max"] = max; c["elemento"] = elemento; }
            voci.push_back(c);
        };
        auto N = [](const char* k, const char* n, double mi, double ma, double passo, const char* f = "%.0f") { return json{ { "chiave", k }, { "nome", n }, { "tipo", "numero" }, { "min", mi }, { "max", ma }, { "passo", passo }, { "formato", f } }; };
        auto C = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "colore" } }; };
        auto T = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "testo" } }; };
        auto S = [](const char* k, const char* n, json v) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "scelta" }, { "voci", v } }; };
        auto B = [](const char* k, const char* n) { return json{ { "chiave", k }, { "nome", n }, { "tipo", "brano" } }; };
        json G = { { "chiave", "grafica" }, { "nome", "Grafica" }, { "tipo", "grafica" } };
        json Sf = { { "chiave", "sfondo" }, { "nome", "Sfondo" }, { "tipo", "sfondo" } };
        json temi = json::array(), frutti = json::array(), pesi = json::array(), sino = json::array({ "No", "Si'" });
        for (auto t : NOMI_TEMI) temi.push_back(t);
        for (auto t : NOMI_FRUTTI) frutti.push_back(t);
        for (auto t : NOMI_PESI) pesi.push_back(t);
        Cat("livelli", "Livelli", true, "Ogni livello e' un pezzo di terreno di 16x8 caselle sotto il prato: il paesaggio, il frutto da raccogliere, "
            "il peso che cade (anguria, zucca, pigna, palla di neve), i colori della terra e del cielo, quanto e' buio, quanti gruppi di frutti e quanti pesi, "
            "quanti bruchi e ruspini escono dal ceppo e quanti insieme, ogni quanti secondi, la velocita', i bruchi col fiore e il miele dell'Ape Regina. "
            "Con 'Gallerie nuove ogni partita' su Si' le gallerie e i frutti cambiano a ogni partita. Il gioco finisce dopo l'ultimo livello.",
            { T("nome", "Nome"), Sf, S("tema", "Paesaggio", temi), S("frutto", "Frutto", frutti), S("peso", "Peso che cade", pesi),
              C("terra", "Terra in alto"), C("terra2", "Terra in basso"), C("cielo", "Cielo in alto"), C("cielo2", "Cielo in basso"),
              N("buio", "Buio (0 = giorno)", 0, 0.9, 0.05, "%.2f"), N("gruppi", "Gruppi di frutti", 1, 8, 1), N("pesi", "Pesi nella terra", 0, 10, 1),
              N("bruchi", "Bruchi da fermare", 0, 30, 1), N("ruspini", "Ruspini da fermare", 0, 12, 1), N("inCampo", "Nemici in campo insieme", 1, 10, 1),
              N("ogni", "Secondi fra un nemico e l'altro", 0.5, 15, 0.1, "%.1f"), N("velocita", "Velocita' dei nemici", 0.4, 2.5, 0.05, "%.2f"),
              N("fiori", "Bruchi col fiore (%)", 0, 100, 5), S("miele", "Miele e Ape Regina", sino), N("bonus", "Bonus a fine livello", 0, 20000, 50),
              S("sorpresa", "Gallerie nuove ogni partita", sino), B("musica", "Musica"), S("effetti", "Effetti speciali", VociEffettiArcade()) }, 1, 40, "Livello");
        Cat("nemici", "Nemici", true, "I quattro nemici: il Bruco Brontolone (cammina nelle gallerie e insegue; se non arriva da Nocciola per 'Pazienza' secondi "
            "si arrabbia e scava), il Ruspino (scava dritto verso di lei), l'Ape Regina e il Fuco (escono dal miele e volano attraverso la terra). "
            "Nome, grafica, colori, velocita' e punti.",
            { T("nome", "Nome"), G, C("colore", "Colore"), C("colore2", "Secondo colore"), N("velocita", "Velocita' (%)", 20, 300, 5), N("punti", "Punti", 0, 20000, 50),
              N("pazienza", "Pazienza prima di arrabbiarsi (s, solo bruco)", 1, 60, 0.5, "%.1f") }, 4, 4, "Nemico");
        Cat("generale", "Nocciola e regole", false, "L'eroina (nome, grafica, colori del pelo, dell'elmetto e della sciarpa, velocita'), le vite, i punti, "
            "il seme rimbalzino (velocita', quanto dura il lancio, dopo quanto ricresce), i petali per una vita, le scritte e la musica del menu.",
            { G, T("nome", "Nome dell'eroina"), C("colorePelo", "Colore del pelo"), C("coloreElmetto", "Colore dell'elmetto"), C("coloreSciarpa", "Colore della sciarpa"),
              N("velocita", "Velocita' (caselle al secondo)", 1.5, 7, 0.1, "%.1f"), N("vite", "Vite all'inizio", 1, 9, 1),
              N("vitaExtra", "Prima vita extra a", 0, 500000, 500), N("vitaOgni", "Poi una vita ogni", 1000, 500000, 500),
              N("puntiFrutto", "Punti per frutto", 0, 1000, 5), N("puntiFila", "Bonus 8 frutti di fila", 0, 10000, 50), N("puntiSchiaccia", "Punti per nemico schiacciato", 0, 10000, 50),
              N("puntiRotto", "Punti del peso rotto", 0, 10000, 50), N("puntiMiele", "Punti del miele", 0, 10000, 50),
              N("velocitaSeme", "Velocita' del seme", 3, 20, 0.5, "%.1f"), N("durataSeme", "Durata del lancio (s)", 0.5, 10, 0.1, "%.1f"), N("ricrescita", "Il seme ricresce dopo (s)", 0, 15, 0.1, "%.1f"),
              N("petaliVita", "Petali per una vita", 1, 20, 1),
              B("musicaMenu", "Musica del menu"), B("musicaFesta", "Musica del livello completato"), T("missione", "Scritta della missione"), T("fine", "Scritta della vittoria") });
        json su = json::array();
        for (auto& n : NomiSuoni()) su.push_back({ { "chiave", n.first }, { "nome", n.second }, { "tipo", "effetto" } });
        Cat("suoni", "Effetti sonori", false, "Ogni suono del gioco: lascia 'predefinito' o scegli un effetto creato nella sezione Audio.", su);
        return voci;
    }
    int Tappe() const override { return NLivelli(); }
    void IniziaDa(int tappa) override { livello = std::max(0, std::min(NLivelli() - 1, tappa)); IniziaLivello(); }

    // ======================= STATO =======================
    Caso caso;
    uint64_t seme = 1;
    Regista regista;
    int livello = 0, vite = 3, prossimaVita = 20000, record = 0, petali = 0;
    std::vector<uint8_t> scavo, eh, ev, frutto;      // celle scavate, gallerie orizzontali (i->i+1) e verticali (j->j+1), frutti
    std::vector<Peso> pesi;
    std::vector<Nemico> nemici;
    std::vector<Ape> api;
    std::vector<std::pair<int, int>> funghi;
    int tana = 7, ceppoI = 7, ceppoJ = 4;
    int fruttiTotali = 0, daBruchi = 0, daRuspini = 0, sconfitti = 0, totNemici = 0;
    bool miele = false, mieleUsato = false;
    // Nocciola
    Mob eroe;
    int dirX = 1, faccia = 0;
    float tPasso = 0, tUltimoFrutto = -10;
    int fila = 0;
    // il seme
    int semeStato = 0;   // 0 in mano, 1 corre nelle gallerie, 2 ricresce, 3 torna
    Mob semeM; Vector2 semeLibero{ 0, 0 }; float semeT = 0;
    std::vector<Vector2> scia;
    enum Fase { GIOCA, COLPITA, FESTA, ENTRA };
    Fase fase = ENTRA;
    float tFase = 0, tSpawn = 2, tLivello = 0, tInvuln = 0;
    int bonusMostrato = 0;
    // grafica
    Particelle part;
    std::vector<Testo> testi;
    std::string scritta, sottoScritta; float tScritta = 0, tScosse = 0;

    void Prepara() override { PreparaGrafica(); PreparaSuoni(); }

    // ======================= GRIGLIA =======================
    bool Scavata(int i, int j) const { return Dentro(i, j) && scavo[Id(i, j)]; }
    bool Aperta(int i, int j, int d) const {
        int ni = i + DX[d], nj = j + DY[d];
        if (!Dentro(i, j) || !Dentro(ni, nj)) return false;
        if (d == 0) return eh[Id(i, j)] != 0;
        if (d == 2) return eh[Id(ni, nj)] != 0;
        if (d == 1) return ev[Id(i, j)] != 0;
        return ev[Id(ni, nj)] != 0;
    }
    void Apri(int i, int j, int d) {
        int ni = i + DX[d], nj = j + DY[d];
        if (!Dentro(i, j) || !Dentro(ni, nj)) return;
        scavo[Id(i, j)] = scavo[Id(ni, nj)] = 1;
        if (d == 0) eh[Id(i, j)] = 1; else if (d == 2) eh[Id(ni, nj)] = 1; else if (d == 1) ev[Id(i, j)] = 1; else ev[Id(ni, nj)] = 1;
    }
    int PesoIn(int i, int j) const {
        for (size_t k = 0; k < pesi.size(); k++) if (pesi[k].i == i && pesi[k].j == j && (pesi[k].stato == 0 || pesi[k].stato == 1)) return (int)k;
        return -1;
    }
    // distanze (in passi) da una casella a tutte le altre, solo nelle gallerie
    void Distanze(int si, int sj, std::vector<int>& d) const {
        d.assign(COLS * RIGHE, 9999);
        if (!Dentro(si, sj)) return;
        std::vector<int> fila{ Id(si, sj) }; d[Id(si, sj)] = 0;
        for (size_t q = 0; q < fila.size(); q++) {
            int c = fila[q], i = c % COLS, j = c / COLS;
            for (int k = 0; k < 4; k++) {
                if (!Aperta(i, j, k)) continue;
                int ni = i + DX[k], nj = j + DY[k], n = Id(ni, nj);
                if (d[n] <= d[c] + 1 || PesoIn(ni, nj) >= 0) continue;
                d[n] = d[c] + 1; fila.push_back(n);
            }
        }
    }

    // ======================= GRAFICA =======================
    std::string FirmaGrafica() const {
        return Gen().value("colorePelo", std::string()) + Gen().value("coloreElmetto", std::string()) + Gen().value("coloreSciarpa", std::string()) +
               (cfg.contains("nemici") ? cfg["nemici"].dump() : std::string());
    }
    void PreparaGrafica() {
        std::string firma = FirmaGrafica();
        if (gSeme.id && firma == gFirmaF) return;
        if (gSeme.id) {
            for (auto& t : gEroe) UnloadTexture(t);
            for (auto& t : gBruco) UnloadTexture(t);
            for (auto& t : gRuspino) UnloadTexture(t);
            for (auto& t : gApe) UnloadTexture(t);
            for (auto& t : gFuco) UnloadTexture(t);
        } else {
            for (int k = 0; k < 6; k++) gFrutto[k] = Dipingi(128, 128, [&](K& c) { DipingiFrutto(c, k); });
            for (int k = 0; k < 4; k++) { gPeso[k] = Dipingi(160, 160, [&](K& c) { DipingiPeso(c, k, false); }); gRotto[k] = Dipingi(160, 160, [&](K& c) { DipingiPeso(c, k, true); }); }
            gCeppo = Dipingi(192, 192, [&](K& c) { DipingiCeppo(c); });
            gMiele = Dipingi(128, 128, [&](K& c) { DipingiMiele(c); });
            gSeme = Dipingi(96, 96, [&](K& c) { DipingiSeme(c); });
            gFiore = Dipingi(64, 64, [&](K& c) { DipingiFiore(c); });
            gPetalo = Dipingi(48, 60, [&](K& c) { DipingiPetalo(c); });
        }
        gFirmaF = firma;
        std::string pelo = Esa(ColoreDi(Gen(), "colorePelo", Hex(0xc58c55))), elm = Esa(ColoreDi(Gen(), "coloreElmetto", Hex(0xf5c22c))), sci = Esa(ColoreDi(Gen(), "coloreSciarpa", Hex(0x3fa34d)));
        for (int f = 0; f < 7; f++) gEroe[f] = Dipingi(256, 256, [&](K& c) { DipingiNocciola(c, f, pelo, elm, sci); });
        std::string b1 = Esa(ColoreDi(NemJ(0), "colore", Hex(0x7ccf48))), b2 = Esa(ColoreDi(NemJ(0), "colore2", Hex(0xffd84a)));
        for (int f = 0; f < 4; f++) gBruco[f] = Dipingi(256, 256, [&](K& c) { DipingiBruco(c, f, b1, b2); });
        std::string r1 = Esa(ColoreDi(NemJ(1), "colore", Hex(0x2f6fd0))), r2 = Esa(ColoreDi(NemJ(1), "colore2", Hex(0xe8e8f0)));
        for (int f = 0; f < 2; f++) gRuspino[f] = Dipingi(256, 256, [&](K& c) { DipingiRuspino(c, f, r1, r2); });
        std::string a1 = Esa(ColoreDi(NemJ(2), "colore", Hex(0xffd23a))), a2 = Esa(ColoreDi(NemJ(2), "colore2", Hex(0x3a2414)));
        std::string f1 = Esa(ColoreDi(NemJ(3), "colore", Hex(0xffd23a))), f2 = Esa(ColoreDi(NemJ(3), "colore2", Hex(0x3a2414)));
        for (int f = 0; f < 2; f++) { gApe[f] = Dipingi(256, 256, [&](K& c) { DipingiApe(c, f, true, a1, a2); }); gFuco[f] = Dipingi(256, 256, [&](K& c) { DipingiApe(c, f, false, f1, f2); }); }
    }
    std::string firmaLivello;
    Color cBordo{}, cBuio{}, cPavimento{}, cBuio2{};
    void PreparaLivello() {
        const json& l = Liv();
        std::string f = l.dump() + std::to_string(livello) + "/" + std::to_string(tana) + "/" + std::to_string(funghi.size()) + "/" + std::to_string(seme);
        if (f == firmaLivello && gSfondo.id) return;
        firmaLivello = f;
        if (gSfondo.id) UnloadTexture(gSfondo);
        std::string t1 = Esa(ColoreDi(l, "terra", Hex(0x8a5a32))), t2 = Esa(ColoreDi(l, "terra2", Hex(0x5a3622)));
        std::string c1 = Esa(ColoreDi(l, "cielo", Hex(0x7cc8ff))), c2 = Esa(ColoreDi(l, "cielo2", Hex(0xd6f0ff)));
        int tema = Tema();
        auto fu = funghi;
        gSfondo = Dipingi(1280, 720, [&](K& c) { DipingiTerreno(c, tema, c1, c2, t1, t2, tana, Mescola(seme, livello + 77), fu); });
        Color t = ColoreDi(l, "terra", Hex(0x8a5a32));
        auto Scuro = [&](float k) { return Color{ (unsigned char)(t.r * k), (unsigned char)(t.g * k), (unsigned char)(t.b * k), 255 }; };
        cBordo = Scuro(0.5f); cBuio = Scuro(0.22f); cBuio2 = Scuro(0.15f); cPavimento = Scuro(0.62f); cPavimento.a = 140;
    }

    // ======================= SUONI E MUSICA =======================
    void PreparaSuoni() {
        CreaSuono("fr_scava", 0.12f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.25f; return 0.3f * y * Inviluppo(t, 0.01f, 0.12f, 2); });
        CreaSuono("fr_frutto", 0.16f, [](float t) { float f = t < 0.05f ? 988 : 1319; return 0.24f * (Onda(3, f * t) + 0.3f * Onda(1, f * 2 * t)) * Inviluppo(t, 0, 0.16f, 1.6f); });
        CreaSuono("fr_fila", 0.7f, [](float t) { static const float m[] = { 784, 988, 1175, 1568, 1976 }; int n = std::min(4, (int)(t * 8)); return 0.26f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.7f, 1); });
        CreaSuono("fr_seme", 0.22f, [](float t) { return 0.26f * Onda(1, (500 + 1400 * t) * t) * Inviluppo(t, 0, 0.22f, 1.5f); });
        CreaSuono("fr_rimbalzo", 0.1f, [](float t) { return 0.2f * Onda(3, (1200 - 3000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("fr_preso", 0.4f, [](float t) { static const float m[] = { 659, 880, 1319 }; int n = std::min(2, (int)(t * 9)); return 0.26f * Onda(0, m[n] * t) * 0.6f * Inviluppo(t, 0, 0.4f, 1.3f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.05f, 3); });
        CreaSuono("fr_ricresce", 0.35f, [](float t) { return 0.2f * Onda(3, (300 + 900 * t) * t) * Inviluppo(t, 0.02f, 0.35f, 1.5f); });
        CreaSuono("fr_traballa", 0.5f, [](float t) { return 0.22f * Onda(3, 110 * t) * (0.5f + 0.5f * std::sin(t * 60)) * Inviluppo(t, 0, 0.5f, 1); });
        CreaSuono("fr_cade", 0.5f, [](float t) { return 0.26f * Onda(2, (600 * std::exp(-t * 3) + 70) * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("fr_schiaccia", 0.45f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 0.18f, 2) + 0.3f * Onda(3, (160 - 200 * t) * t) * Inviluppo(t, 0, 0.45f, 1.5f); });
        CreaSuono("fr_rotto", 0.5f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093 }; int n = std::min(3, (int)(t * 10)); return 0.24f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("fr_spinge", 0.2f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.08f; return 0.4f * y * Inviluppo(t, 0, 0.2f, 1.5f); });
        CreaSuono("fr_esce", 0.3f, [](float t) { return 0.2f * Onda(2, (180 + 200 * std::sin(t * 30)) * t) * Inviluppo(t, 0.02f, 0.3f, 1.5f); });
        CreaSuono("fr_rabbia", 0.4f, [](float t) { return 0.24f * Onda(0, (220 + 80 * std::sin(t * 50)) * t) * 0.5f * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("fr_miele", 0.6f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 7)); return 0.26f * (Onda(3, m[n] * t) + 0.4f * Onda(3, m[n] * 2 * t)) * Inviluppo(t, 0, 0.6f, 1); });
        CreaSuono("fr_ape", 1.0f, [](float t) { return 0.18f * Onda(2, (220 + 30 * std::sin(t * 40)) * t) * Inviluppo(t, 0.05f, 1.0f, 1) + 0.1f * Onda(2, (330 + 20 * std::sin(t * 37)) * t) * Inviluppo(t, 0.05f, 1.0f, 1); });
        CreaSuono("fr_petalo", 0.45f, [](float t) { static const float m[] = { 1568, 1976, 2349 }; int n = std::min(2, (int)(t * 8)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.45f, 1.2f); });
        CreaSuono("fr_vita", 0.8f, [](float t) { static const float m[] = { 1047, 1319, 1568, 2093 }; int n = std::min(3, (int)(t * 8)); return 0.24f * Onda(0, m[n] * t) * 0.5f * Inviluppo(t, 0, 0.8f, 1); });
        CreaSuono("fr_colpita", 1.0f, [](float t) { float f = 600 * std::exp(-t * 1.8f) + 40 * std::sin(t * 50); return 0.3f * Onda(1, f * t) * Inviluppo(t, 0, 1.0f, 1.2f) + 0.15f * Rumore() * Inviluppo(t, 0, 0.12f, 2); });
        CreaSuono("fr_festa", 1.8f, [](float t) {
            static const float m[] = { 784, 988, 1175, 1568, 1175, 1568, 1976, 2349 }; int n = std::min(7, (int)(t * 6));
            return 0.24f * (Onda(3, m[n] * t) * 0.6f + Onda(1, m[n] * 0.5f * t) * 0.4f) * Inviluppo(t, 0, 1.8f, 0.6f); });
    }
    std::vector<Brano> BraniPredefiniti() const override {
        std::vector<Brano> b;
        b.push_back(CreaBrano("Nocciola - Tema", 140, 8, {
            { "Melodia", 3, 0.32f, "E5:1 G5:1 C6:1 G5:1 A5:1 F5:1 D5:2 E5:1 G5:1 B5:1 G5:1 C6:2 R:2 A5:1 C6:1 F6:1 C6:1 B5:1 G5:1 E5:2 F5:1 E5:1 D5:1 B4:1 C5:4" },
            { "Controcanto", 1, 0.16f, "C4:2 E4:2 B3:2 D4:2 A3:2 C4:2 G3:2 B3:2" },
            { "Basso", 2, 0.36f, "C3:1 G2:1 C3:1 G2:1 G2:1 D3:1 G2:1 D3:1 F2:1 C3:1 F2:1 C3:1 G2:1 D3:1 C3:2" },
            { "Batteria", 4, 0.4f, "K.hSK.h.K.hSKhS.", true } }));
        b.push_back(CreaBrano("Nocciola - Frutteto di primavera", 126, 8, {
            { "Flauto", 3, 0.32f, "D5:1 G5:1 B5:1 A5:1 G5:2 D5:2 E5:1 G5:1 C6:1 B5:1 A5:4 B5:1 D6:1 G6:1 F#6:1 E6:2 D6:2 C6:1 B5:1 A5:1 F#5:1 G5:4" },
            { "Arpa", 1, 0.18f, "G3:1 B3:1 D4:1 B3:1 C4:1 E4:1 G4:1 E4:1 D4:1 F#4:1 A4:1 F#4:1 G3:1 B3:1 D4:1 G4:1" },
            { "Basso", 2, 0.34f, "G2:2 D2:2 C2:2 G2:2 D2:2 A2:2 G2:4" },
            { "Legnetti", 4, 0.3f, "K.h.S.hhK.h.S.h.", true } }));
        b.push_back(CreaBrano("Nocciola - Vigna d'autunno", 112, 8, {
            { "Oboe", 1, 0.32f, "A4:2 C5:1 E5:1 D5:2 C5:1 B4:1 A4:1 B4:1 C5:1 D5:1 E5:4 F5:2 E5:1 D5:1 C5:2 B4:1 A4:1 G#4:1 A4:1 B4:1 G#4:1 A4:4" },
            { "Chitarra", 2, 0.16f, "A3:1 E4:1 A4:1 E4:1 F3:1 C4:1 F4:1 C4:1 D3:1 A3:1 D4:1 A3:1 E3:1 B3:1 E4:1 G#4:1" },
            { "Basso", 3, 0.4f, "A1:2 A2:2 F1:2 F2:2 D2:2 D2:2 E1:2 E2:2" },
            { "Tamburello", 4, 0.32f, "K.hhS.h.K.hhS.hS", true } }));
        b.push_back(CreaBrano("Nocciola - Bosco dei funghi di notte", 92, 8, {
            { "Celesta", 3, 0.3f, "B5:1 E6:1 G6:1 F#6:1 E6:2 B5:2 C6:1 B5:1 A5:1 G5:1 F#5:4 G5:1 B5:1 E6:1 D6:1 C6:2 A5:2 B5:1 A5:1 G5:1 F#5:1 E5:4" },
            { "Archi", 1, 0.2f, "E3:8 C3:8 A2:8 B2:8" },
            { "Basso", 3, 0.36f, "E2:4 C2:4 A1:4 B1:4" },
            { "Campanelle", 4, 0.22f, "h...h...h...h.K.", true } }));
        b.push_back(CreaBrano("Nocciola - Serra di cristallo", 104, 8, {
            { "Carillon", 3, 0.3f, "F#5:1 A5:1 D6:1 A5:1 G5:1 B5:1 E6:2 D6:1 C#6:1 B5:1 A5:1 F#5:4 G5:1 B5:1 D6:1 G6:1 F#6:1 E6:1 D6:2 C#6:1 E6:1 A5:1 C#6:1 D6:4" },
            { "Archi", 1, 0.2f, "D3:8 G2:8 B2:8 A2:8" },
            { "Basso", 3, 0.36f, "D2:4 G1:4 B1:4 A1:4" },
            { "Sonagli", 4, 0.24f, "h.h.K.h.h.h.K.hh", true } }));
        b.push_back(CreaBrano("Nocciola - Festa", 150, 4, {
            { "Trombe", 0, 0.26f, "G5:1 C6:1 E6:1 G6:2 E6:1 G6:2 F6:1 D6:1 B5:1 G5:1 C6:4" },
            { "Basso", 2, 0.36f, "C3:1 G2:1 E3:1 G2:1 F2:1 C3:1 G2:1 B2:1 C3:4 G2:2 C3:2" },
            { "Batteria", 4, 0.45f, "K.S.K.S.KKS.K.SS", true } }));
        return b;
    }

    // ======================= PARTITA =======================
    void Nuova(uint64_t s, int g) override {
        seme = s; giocatore = g;
        caso.Semina(s ^ 0x5ca70ull);
        regista = Regista{};
        livello = 0; punteggio = 0; tempo = 0; petali = 0;
        finito = vinto = false; puntiDiControllo = 0;
        vite = std::max(1, IntDi(Gen(), "vite", 3));
        prossimaVita = IntDi(Gen(), "vitaExtra", 20000);
        if (prossimaVita <= 0) prossimaVita = 1 << 30;
        part.v.clear(); testi.clear();
        LeggiRecord();
        IniziaLivello();
        sottoScritta = TestoDi(Gen(), "missione", "Salva i frutti del frutteto dai Bruchi Brontoloni!");
    }
    void LeggiRecord() { std::ifstream f(FileAccanto(".record")); record = 0; if (f) f >> record; }
    void ScriviRecord() { if (punteggio <= record) return; record = punteggio; std::ofstream f(FileAccanto(".record")); if (f) f << record; }

    // Il terreno del livello: la galleria dalla tana, quella verso il ceppo, qualche galleria in piu', i gruppi di frutti e i pesi.
    void Genera() {
        scavo.assign(COLS * RIGHE, 0); eh.assign(COLS * RIGHE, 0); ev.assign(COLS * RIGHE, 0); frutto.assign(COLS * RIGHE, 0);
        pesi.clear(); funghi.clear();
        uint64_t base = IntDi(Liv(), "sorpresa", 1) ? Mescola(seme, (uint64_t)livello * 131 + 7) : Mescola(4242, (uint64_t)livello * 131 + 7);
        Caso q; q.Semina(base);
        ceppoI = 7 + q.I(0, 1); ceppoJ = 4;
        do { tana = q.I(2, 13); } while (std::abs(tana - ceppoI) < 2);
        int rA = q.I(1, 2);
        for (int j = 0; j < rA; j++) Apri(tana, j, 1);
        for (int i = std::min(tana, ceppoI); i < std::max(tana, ceppoI); i++) Apri(i, rA, 0);
        for (int j = rA; j < ceppoJ; j++) Apri(ceppoI, j, 1);
        scavo[Id(tana, 0)] = 1;
        // una o due gallerie in piu'
        int extra = q.I(1, 2);
        for (int e = 0; e < extra; e++) {
            int r = q.I(5, 7), a = q.I(0, 8), len = q.I(4, 7);
            int b = std::min(COLS - 1, a + len);
            for (int i = a; i < b; i++) Apri(i, r, 0);
            int col = q.P(0.5f) ? a : b;
            // la collega alla galleria del ceppo o la lascia chiusa (si scopre scavando)
            if (q.P(0.6f)) { for (int j = ceppoJ; j < r; j++) Apri(ceppoI, j, 1); for (int i = std::min(col, ceppoI); i < std::max(col, ceppoI); i++) Apri(i, r, 0); }
        }
        // gruppi di frutti
        int gruppi = std::max(1, std::min(8, IntDi(Liv(), "gruppi", 3)));
        fruttiTotali = 0;
        for (int g = 0, prove = 0; g < gruppi && prove < 400; prove++) {
            int w = q.P(0.5f) ? 3 : 2, h = w == 3 ? 2 : (q.P(0.5f) ? 3 : 4);
            int i0 = q.I(0, COLS - w), j0 = q.I(0, RIGHE - h);
            bool ok = true;
            for (int j = j0 - 1; j <= j0 + h && ok; j++) for (int i = i0 - 1; i <= i0 + w && ok; i++) {
                if (!Dentro(i, j)) continue;
                bool dentro = i >= i0 && i < i0 + w && j >= j0 && j < j0 + h;
                if (dentro && (scavo[Id(i, j)] || (i == ceppoI && j == ceppoJ) || (i == tana && j <= 1))) ok = false;
                if (frutto[Id(i, j)]) ok = false;
            }
            if (!ok) continue;
            for (int j = j0; j < j0 + h; j++) for (int i = i0; i < i0 + w; i++) { frutto[Id(i, j)] = 1; fruttiTotali++; }
            g++;
        }
        // pesi: nella terra, con terra sotto, lontani dalla tana
        int np = std::max(0, std::min(10, IntDi(Liv(), "pesi", 3)));
        for (int k = 0, prove = 0; k < np && prove < 400; prove++) {
            int i = q.I(0, COLS - 1), j = q.I(0, RIGHE - 3);
            if (scavo[Id(i, j)] || frutto[Id(i, j)] || scavo[Id(i, j + 1)] || std::abs(i - tana) < 1 || PesoIn(i, j) >= 0 || PesoIn(i, j + 1) >= 0 || PesoIn(i, j - 1) >= 0) continue;
            if (std::abs(i - ceppoI) <= 1 && std::abs(j - ceppoJ) <= 1) continue;
            Peso p; p.i = i; p.j = j; pesi.push_back(p); k++;
        }
        // funghi luminosi (solo decorazione, di notte)
        if (NumDi(Liv(), "buio", 0) > 0.05f)
            for (int k = 0, prove = 0; k < 6 && prove < 200; prove++) {
                int i = q.I(0, COLS - 1), j = q.I(0, RIGHE - 1);
                if (scavo[Id(i, j)] || frutto[Id(i, j)] || PesoIn(i, j) >= 0 || (i == ceppoI && j == ceppoJ)) continue;
                funghi.push_back({ i, j }); k++;
            }
    }
    void IniziaLivello() {
        Genera();
        nemici.clear(); api.clear(); scia.clear();
        daBruchi = std::max(0, IntDi(Liv(), "bruchi", 5)); daRuspini = std::max(0, IntDi(Liv(), "ruspini", 0));
        totNemici = daBruchi + daRuspini; sconfitti = 0;
        miele = false; mieleUsato = false;
        Ripartenza();
        fase = ENTRA; tFase = 0; tLivello = 0; bonusMostrato = 0; fila = 0;
        scritta = "LIVELLO " + std::to_string(livello + 1);
        sottoScritta = NomeLivello(livello) + "  -  raccogli " + std::to_string(fruttiTotali) + " " + Minuscolo(NOMI_FRUTTI[TipoFrutto()]);
        tScritta = 2.6f;
        SuonaMusica(BranoDi(TestoDi(Liv(), "musica", std::string("Nocciola - ") + NOMI_MONDI[(livello / 6) % 4])));
        puntiDiControllo++;
    }
    static std::string Minuscolo(std::string s) { for (auto& ch : s) ch = (char)std::tolower((unsigned char)ch); return s; }
    void Ripartenza() {
        eroe = Mob{}; eroe.i = tana; eroe.j = 0; eroe.d = -1; eroe.p = 0;
        dirX = 1; faccia = 1;
        semeStato = 0; semeT = 0; scia.clear();
        tSpawn = 2.4f; tInvuln = 1.2f;
    }

    void Punti(int p, Vector2 dove, Color c) {
        if (p <= 0) return;
        punteggio += p;
        testi.push_back({ dove, "+" + std::to_string(p), 1.0f, c });
        while (punteggio >= prossimaVita) {
            vite++; Suona("fr_vita");
            testi.push_back({ { dove.x, dove.y - 50 }, "VITA IN PIU'!", 1.6f, Hex(0x7aff9a) });
            prossimaVita += std::max(1000, IntDi(Gen(), "vitaOgni", 30000));
        }
    }
    int Alive() const { int n = 0; for (auto& e : nemici) if (e.stato < 2) n++; return n; }
    int FruttiRimasti() const { int n = 0; for (auto f : frutto) n += f; return n; }

    // ---- Nocciola ----
    float VelEroe() const { return std::max(1.0f, NumDi(Gen(), "velocita", 3.3f)); }
    void Arriva(int i, int j) {
        scavo[Id(i, j)] = 1;
        Vector2 p = { Px((float)i), Py((float)j) };
        if (frutto[Id(i, j)]) {
            frutto[Id(i, j)] = 0;
            Suona("fr_frutto", 0.8f);
            fila = (tempo - tUltimoFrutto < 0.9f) ? fila + 1 : 1;
            tUltimoFrutto = tempo;
            Punti(IntDi(Gen(), "puntiFrutto", 50), { p.x, p.y - 40 }, Hex(0xffe066));
            part.Esplosione(p, Hex(0xff8aa0), 8, 220, 4, 0.4f);
            if (fila >= 8) { fila = 0; Suona("fr_fila"); Punti(IntDi(Gen(), "puntiFila", 500), { p.x, p.y - 90 }, Hex(0x7affe0)); testi.push_back({ { p.x, p.y - 130 }, "8 DI FILA!", 1.4f, Hex(0x7affe0) }); }
            if (!mieleUsato && !miele && IntDi(Liv(), "miele", 1) && FruttiRimasti() * 2 <= fruttiTotali) {
                miele = true; Suona("fr_miele", 0.7f);
                testi.push_back({ { Px((float)ceppoI), Py((float)ceppoJ) - 90 }, "IL MIELE!", 1.6f, Hex(0xffd23a) });
            }
            if (FruttiRimasti() == 0) { IniziaFesta(); return; }
        }
        for (auto& w : pesi) if (w.stato == 3 && w.i == i && w.j == j) {
            w.stato = 4; Suona("fr_rotto");
            Punti(IntDi(Gen(), "puntiRotto", 500), { p.x, p.y - 50 }, Hex(0xffb0d0));
        }
        if (miele && i == ceppoI && j == ceppoJ) {
            miele = false; mieleUsato = true;
            Suona("fr_ape");
            Punti(IntDi(Gen(), "puntiMiele", 1000), { p.x, p.y - 50 }, Hex(0xffd23a));
            testi.push_back({ { p.x, p.y - 110 }, "ARRIVA L'APE REGINA!", 1.8f, Hex(0xffd23a) });
            Ape a; a.regina = true; a.p = { (float)ceppoI, (float)ceppoJ - 0.6f }; api.push_back(a);
            for (int s = -1; s <= 1; s += 2) { Ape b; b.p = { (float)ceppoI + s * 0.8f, (float)ceppoJ - 0.4f }; b.t = s * 1.5f; api.push_back(b); }
        }
    }
    void MuoviEroe(float dt, int want) {
        Mob& m = eroe;
        if (m.d >= 0) {
            if (want >= 0 && want == (m.d + 2) % 4) m.Inverti();
            bool terra = !Aperta(m.i, m.j, m.d);
            float v = VelEroe() * (terra ? 0.7f : 1.0f);
            m.p += v * dt;
            tPasso += dt * (terra ? 8 : 6);
            if (terra && Vis() < 0.25f) {
                Vector2 q = { Px(m.X()) + DX[m.d] * 40.0f, Py(m.Y()) + DY[m.d] * 40.0f };
                part.Aggiungi({ q, { Vis(-120, 120), Vis(-200, -40) }, 0.5f, 0.5f, Vis(3, 7), ColoreDi(Liv(), "terra", Hex(0x8a5a32)), 0.96f, 600, false });
                if (Vis() < 0.3f) Suona("fr_scava", 0.35f);
            }
            if (m.p >= 1) {
                int ni = m.i + DX[m.d], nj = m.j + DY[m.d];
                Apri(m.i, m.j, m.d);
                m.i = ni; m.j = nj; m.p = 0; m.d = -1;
                Arriva(ni, nj);
            }
            return;
        }
        if (want < 0) return;
        faccia = want;
        if (DX[want]) dirX = DX[want];
        int ni = m.i + DX[want], nj = m.j + DY[want];
        if (!Dentro(ni, nj)) return;
        int pk = PesoIn(ni, nj);
        if (pk >= 0) {
            if (DY[want] != 0 || pesi[pk].stato != 0) return;
            int bi = ni + DX[want];
            if (!Dentro(bi, nj) || PesoIn(bi, nj) >= 0) return;
            for (auto& e : nemici) if (e.stato < 2 && e.m.CellaI() == bi && e.m.CellaJ() == nj) return;
            pesi[pk].i = bi; pesi[pk].spx = (float)-DX[want];
            Suona("fr_spinge", 0.6f);
        }
        m.d = want; m.p = 0;
    }

    // ---- il seme rimbalzino ----
    float VelSeme() const { return std::max(2.0f, NumDi(Gen(), "velocitaSeme", 9)); }
    bool NemicoRaggiungibile(int i, int j, int& primo) const {
        // il primo passo verso il nemico (o l'ape) piu' vicino, nelle gallerie
        std::vector<int> d;
        Distanze(i, j, d);
        int best = 9999, bi = -1, bj = -1;
        for (auto& e : nemici) if (e.stato == 1) { int c = Id(e.m.CellaI(), e.m.CellaJ()); if (d[c] < best) { best = d[c]; bi = e.m.CellaI(); bj = e.m.CellaJ(); } }
        for (auto& a : api) if (!a.via && a.stato == 0) { int ai = (int)std::lround(a.p.x), aj = (int)std::lround(a.p.y); if (Dentro(ai, aj) && d[Id(ai, aj)] < best) { best = d[Id(ai, aj)]; bi = ai; bj = aj; } }
        if (bi < 0 || best == 0 || best > 10) return false;
        // risale dal nemico verso (i, j)
        std::vector<int> dn; Distanze(bi, bj, dn);
        primo = -1; int bd = 9999;
        for (int k = 0; k < 4; k++) if (Aperta(i, j, k)) { int ni = i + DX[k], nj = j + DY[k]; if (dn[Id(ni, nj)] < bd) { bd = dn[Id(ni, nj)]; primo = k; } }
        return primo >= 0;
    }
    void LanciaSeme() {
        if (semeStato != 0) return;
        int ci = eroe.CellaI(), cj = eroe.CellaJ();
        int d = -1;
        if (Aperta(ci, cj, faccia)) d = faccia;
        else { int pr; if (NemicoRaggiungibile(ci, cj, pr)) d = pr; else for (int k = 0; k < 4; k++) if (Aperta(ci, cj, k)) { d = k; break; } }
        semeM = Mob{}; semeM.i = ci; semeM.j = cj; semeM.d = d; semeM.p = 0;
        semeT = 0; scia.clear();
        Suona("fr_seme");
        regista.Sparo();
        if (d < 0) { semeStato = 3; semeLibero = { (float)ci, (float)cj }; return; }
        semeStato = 1;
    }
    void AggiornaSeme(float dt) {
        if (semeStato == 2) {
            semeT -= dt;
            if (semeT <= 0) { semeStato = 0; Suona("fr_ricresce", 0.6f); testi.push_back({ { Px(eroe.X()), Py(eroe.Y()) - 80 }, "SEME PRONTO", 0.9f, Hex(0x9be07a) }); }
            return;
        }
        if (semeStato == 3) {
            Vector2 meta = { eroe.X(), eroe.Y() };
            Vector2 dd = Vector2Subtract(meta, semeLibero);
            float l = Vector2Length(dd), v = VelSeme() * 1.3f * dt;
            if (l <= v) { semeStato = 0; scia.clear(); return; }
            semeLibero = Vector2Add(semeLibero, Vector2Scale(dd, v / l));
            scia.push_back({ Px(semeLibero.x), Py(semeLibero.y) });
            if (scia.size() > 12) scia.erase(scia.begin());
            return;
        }
        if (semeStato != 1) return;
        semeT += dt;
        float resta = VelSeme() * dt;
        for (int giro = 0; giro < 4 && resta > 0; giro++) {
            if (semeM.d < 0) break;
            float passo = std::min(resta, 1 - semeM.p);
            semeM.p += passo; resta -= passo;
            if (semeM.p >= 1) {
                semeM.i += DX[semeM.d]; semeM.j += DY[semeM.d]; semeM.p = 0;
                int vecchia = semeM.d, pr;
                if (NemicoRaggiungibile(semeM.i, semeM.j, pr)) semeM.d = pr;
                else if (Aperta(semeM.i, semeM.j, vecchia)) semeM.d = vecchia;
                else {
                    std::vector<int> op;
                    for (int k = 0; k < 4; k++) if (k != (vecchia + 2) % 4 && Aperta(semeM.i, semeM.j, k)) op.push_back(k);
                    if (!op.empty()) semeM.d = op[caso.I(0, (int)op.size() - 1)];
                    else semeM.d = (vecchia + 2) % 4;
                    Suona("fr_rimbalzo", 0.4f);
                    part.Esplosione({ Px((float)semeM.i), Py((float)semeM.j) }, Hex(0xffe066), 5, 160, 3, 0.3f);
                }
            }
        }
        scia.push_back({ Px(semeM.X()), Py(semeM.Y()) });
        if (scia.size() > 12) scia.erase(scia.begin());
        // colpisce?
        Vector2 sp = { semeM.X(), semeM.Y() };
        for (auto& e : nemici) {
            if (e.stato != 1) continue;
            if (Vector2Distance(sp, { e.m.X(), e.m.Y() }) < 0.55f) { Sconfitto(e, false); SemePerso(sp); return; }
        }
        for (auto& a : api) {
            if (a.via || a.stato != 0) continue;
            if (Vector2Distance(sp, a.p) < 0.6f) { ApeSconfitta(a); SemePerso(sp); return; }
        }
        if (semeT > NumDi(Gen(), "durataSeme", 3.2f)) { semeStato = 3; semeLibero = sp; }
    }
    // il seme ricresce piu' lentamente andando avanti nei livelli (e se il regista vede che si gioca bene)
    float TempoRicrescita() const { return std::max(0.0f, NumDi(Gen(), "ricrescita", 2.5f)) * (1 + 0.06f * livello) * (0.85f + 0.15f * regista.sfida); }
    void SemePerso(Vector2 sp) {
        regista.Bersaglio();
        semeStato = 2; semeT = TempoRicrescita();
        part.Esplosione({ Px(sp.x), Py(sp.y) }, Hex(0xfff0a0), 18, 360, 5, 0.5f);
        scia.clear();
    }

    // ---- nemici ----
    float VelNemico(int k) const { return 2.3f * std::max(0.2f, NumDi(NemJ(k), "velocita", 100) / 100.0f) * std::max(0.3f, NumDi(Liv(), "velocita", 1.0f)) * (0.85f + 0.15f * regista.sfida); }
    void Esce() {
        int max = std::max(1, IntDi(Liv(), "inCampo", 3));
        if (Alive() >= max || daBruchi + daRuspini <= 0) return;
        // il ceppo e' occupato?
        for (auto& e : nemici) if (e.stato < 2 && e.m.CellaI() == ceppoI && e.m.CellaJ() == ceppoJ) return;
        Nemico n;
        int tot = daBruchi + daRuspini;
        n.tipo = (daRuspini > 0 && caso.F() * tot < daRuspini) ? 1 : 0;
        if (n.tipo) daRuspini--; else daBruchi--;
        n.m.i = ceppoI; n.m.j = ceppoJ; n.m.d = -1;
        n.stato = 0; n.tStato = 0.7f;
        n.fiore = n.tipo == 0 && caso.F() * 100 < NumDi(Liv(), "fiori", 25);
        n.pazienza = 0; n.t = caso.F(0, 5);
        nemici.push_back(n);
        Suona("fr_esce", 0.5f);
    }
    bool Scava(const Nemico& n) const { return n.tipo == 1 || n.rabbia > 0; }
    bool Libera(int i, int j) const { return Dentro(i, j) && PesoIn(i, j) < 0; }
    void Decidi(Nemico& n, const std::vector<int>& distEroe) {
        int i = n.m.i, j = n.m.j, indietro = n.m.d >= 0 ? (n.m.d + 2) % 4 : -1;
        int ultima = n.dirX;   // non usato per la scelta
        (void)ultima;
        std::vector<int> op;
        bool scava = Scava(n);
        for (int k = 0; k < 4; k++) {
            int ni = i + DX[k], nj = j + DY[k];
            if (!Libera(ni, nj)) continue;
            if (!scava && !Aperta(i, j, k)) continue;
            op.push_back(k);
        }
        n.m.d = -1;
        if (op.empty()) return;
        int scelta = -1;
        float casuale = 0.18f / std::max(0.6f, regista.sfida);
        if (scava) {
            float ex = eroe.X(), ey = eroe.Y();
            float best = 1e9f;
            for (int k : op) {
                if (k == indietro && op.size() > 1) continue;
                float dd = std::fabs(i + DX[k] - ex) + std::fabs(j + DY[k] - ey) + (Aperta(i, j, k) ? -0.3f : 0) + caso.F(0, 0.5f);
                if (dd < best) { best = dd; scelta = k; }
            }
        } else {
            int best = 9999;
            for (int k : op) { int dd = distEroe[Id(i + DX[k], j + DY[k])]; if (dd < best || (dd == best && caso.P(0.5f))) { best = dd; scelta = k; } }
            if (best >= 9999) {
                // non sa dove sia Nocciola: gira a caso (evita di tornare indietro)
                std::vector<int> av; for (int k : op) if (k != indietro) av.push_back(k);
                if (av.empty()) av = op;
                scelta = av[caso.I(0, (int)av.size() - 1)];
            } else if (caso.P(casuale)) {
                std::vector<int> av; for (int k : op) if (k != indietro) av.push_back(k);
                if (!av.empty()) scelta = av[caso.I(0, (int)av.size() - 1)];
            }
        }
        if (scelta < 0) scelta = op[0];
        n.m.d = scelta; n.m.p = 0;
        if (DX[scelta]) n.dirX = DX[scelta];
    }
    void Sconfitto(Nemico& e, bool schiacciato) {
        if (e.stato >= 2) return;
        e.stato = 2; e.tStato = schiacciato ? 1.0f : 0.6f; e.schiacciato = schiacciato;
        sconfitti++;
        Vector2 p = { Px(e.m.X()), Py(e.m.Y()) };
        if (!schiacciato) {
            Suona("fr_preso");
            Punti(IntDi(NemJ(e.tipo), "punti", e.tipo ? 800 : 500), { p.x, p.y - 50 }, Hex(0xffe066));
            part.Esplosione(p, e.tipo ? Hex(0x8fd0ff) : Hex(0xc6f27a), 20, 360, 5, 0.6f);
        }
        if (e.fiore) {
            e.fiore = false; petali++;
            Suona("fr_petalo");
            testi.push_back({ { p.x, p.y - 100 }, "PETALO " + std::to_string(petali) + "/" + std::to_string(PetaliVita()), 1.4f, Hex(0xffb6d8) });
            if (petali >= PetaliVita()) {
                petali = 0; vite++; Suona("fr_vita");
                testi.push_back({ { p.x, p.y - 150 }, "UNA VITA IN PIU'!", 1.8f, Hex(0xff8cc6) });
            }
        }
        if (sconfitti >= totNemici && daBruchi + daRuspini == 0 && FruttiRimasti() > 0 && fase == GIOCA) {
            testi.push_back({ { 960, 500 }, "TUTTI I BRUCHI FERMATI!", 2.0f, Hex(0x7affe0) });
            IniziaFesta();
        }
    }
    int PetaliVita() const { return std::max(1, IntDi(Gen(), "petaliVita", 7)); }
    void ApeSconfitta(Ape& a) {
        if (a.stato) return;
        a.stato = 1; a.tStato = 0.8f;
        Vector2 p = { Px(a.p.x), Py(a.p.y) };
        Suona("fr_preso");
        Punti(IntDi(NemJ(a.regina ? 2 : 3), "punti", a.regina ? 4000 : 1000), { p.x, p.y - 50 }, Hex(0xffd23a));
        part.Esplosione(p, Hex(0xffd23a), 26, 400, 5, 0.7f);
    }
    void AggiornaNemici(float dt) {
        std::vector<int> distEroe;
        Distanze(eroe.CellaI(), eroe.CellaJ(), distEroe);
        float pazienza = NumDi(NemJ(0), "pazienza", 7) / std::max(0.6f, regista.sfida);
        for (auto& n : nemici) {
            n.t += dt;
            if (n.stato == 2) { n.tStato -= dt; if (n.tStato <= 0) n.via = true; continue; }
            if (n.stato == 0) { n.tStato -= dt; if (n.tStato <= 0) n.stato = 1; continue; }
            if (n.rabbia > 0) n.rabbia -= dt;
            if (n.tipo == 0 && n.rabbia <= 0) {
                if (distEroe[Id(n.m.CellaI(), n.m.CellaJ())] >= 9999) n.pazienza += dt; else n.pazienza = std::max(0.0f, n.pazienza - dt * 2);
                if (n.pazienza > pazienza) {
                    n.pazienza = 0; n.rabbia = 5; Suona("fr_rabbia", 0.6f);
                    testi.push_back({ { Px(n.m.X()), Py(n.m.Y()) - 70 }, "GRRR!", 1.0f, Hex(0xff8a5a) });
                }
            }
            if (n.m.d < 0) { Decidi(n, distEroe); if (n.m.d < 0) continue; }
            // la casella davanti si e' riempita con un peso? torna indietro
            int ni = n.m.i + DX[n.m.d], nj = n.m.j + DY[n.m.d];
            if (PesoIn(ni, nj) >= 0) { n.m.Inverti(); continue; }
            bool terra = !Aperta(n.m.i, n.m.j, n.m.d);
            if (terra && !Scava(n)) { n.m.Inverti(); continue; }
            float v = VelNemico(n.tipo) * (terra ? 0.55f : 1.0f);
            n.m.p += v * dt;
            if (terra && Vis() < 0.15f) part.Aggiungi({ { Px(n.m.X()) + DX[n.m.d] * 40.0f, Py(n.m.Y()) + DY[n.m.d] * 40.0f }, { Vis(-100, 100), Vis(-160, -40) }, 0.5f, 0.5f, Vis(3, 6), ColoreDi(Liv(), "terra", Hex(0x8a5a32)), 0.96f, 600, false });
            if (n.m.p >= 1) {
                if (terra) Apri(n.m.i, n.m.j, n.m.d);
                n.m.i = ni; n.m.j = nj; n.m.p = 0;
                Decidi(n, distEroe);
            }
        }
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
        // le api volano attraverso la terra verso Nocciola
        for (auto& a : api) {
            a.t += dt;
            if (a.stato) { a.tStato -= dt; if (a.tStato <= 0) a.via = true; continue; }
            Vector2 meta = { eroe.X(), eroe.Y() };
            Vector2 d = Vector2Subtract(meta, a.p);
            float l = std::max(0.001f, Vector2Length(d));
            float v = (a.regina ? 1.25f : 1.6f) * std::max(0.2f, NumDi(NemJ(a.regina ? 2 : 3), "velocita", a.regina ? 70 : 90) / 80.0f) * (0.85f + 0.15f * regista.sfida);
            Vector2 n = { -d.y / l, d.x / l };
            float ondula = a.regina ? 0.3f : 0.9f;
            a.p.x += (d.x / l * v + n.x * std::sin(a.t * 3) * ondula) * dt;
            a.p.y += (d.y / l * v + n.y * std::sin(a.t * 3) * ondula) * dt;
            a.p.x = std::max(-0.3f, std::min(COLS - 0.7f, a.p.x)); a.p.y = std::max(-0.3f, std::min(RIGHE - 0.7f, a.p.y));
            a.dirX = d.x >= 0 ? 1 : -1;
        }
        api.erase(std::remove_if(api.begin(), api.end(), [](const Ape& a) { return a.via; }), api.end());
    }

    // ---- i pesi ----
    void AggiornaPesi(float dt) {
        for (auto& w : pesi) {
            if (w.spx != 0) { float v = VelEroe() * dt; if (std::fabs(w.spx) <= v) w.spx = 0; else w.spx -= (w.spx > 0 ? v : -v); }
            if (w.stato == 0) {
                if (w.j + 1 < RIGHE && scavo[Id(w.i, w.j + 1)] && PesoIn(w.i, w.j + 1) < 0 && w.spx == 0) { w.stato = 1; w.t = 0.85f; Suona("fr_traballa", 0.6f); }
            } else if (w.stato == 1) {
                w.t -= dt;
                if (w.t <= 0) { w.stato = 2; w.vy = 0; w.yf = 0; w.caduti = 0; w.colpiti = 0; Suona("fr_cade", 0.7f); }
            } else if (w.stato == 2) {
                w.vy = std::min(9.0f, w.vy + 26 * dt);
                w.yf += w.vy * dt;
                bool fermo = false;
                while (w.yf >= 1) {
                    w.yf -= 1; w.j++; w.caduti++;
                    scavo[Id(w.i, w.j)] = 1; ev[Id(w.i, w.j - 1)] = 1;
                    if (w.j + 1 >= RIGHE || !scavo[Id(w.i, w.j + 1)] || PesoIn(w.i, w.j + 1) >= 0) { fermo = true; break; }
                }
                // schiaccia chi sta sotto
                float wy = w.j + w.yf;
                for (auto& e : nemici) {
                    if (e.stato != 1) continue;
                    float ex = e.m.X(), ey = e.m.Y();
                    if (std::fabs(ex - w.i) < 0.6f && ey - wy > -0.2f && ey - wy < 0.9f) { Sconfitto(e, true); w.colpiti++; }
                }
                for (auto& a : api) if (!a.stato && std::fabs(a.p.x - w.i) < 0.6f && a.p.y - wy > -0.2f && a.p.y - wy < 0.9f) ApeSconfitta(a);
                if (fase == GIOCA && tInvuln <= 0) {
                    float ex = eroe.X(), ey = eroe.Y();
                    if (std::fabs(ex - w.i) < 0.55f && ey - wy > 0.1f && ey - wy < 0.8f) { Morte(true); }
                }
                if (fermo) {
                    w.yf = 0;
                    Vector2 p = { Px((float)w.i), Py((float)w.j) };
                    tScosse = std::max(tScosse, 0.2f);
                    part.Esplosione({ p.x, p.y + 30 }, ColoreDi(Liv(), "terra", Hex(0x8a5a32)), 14, 260, 6, 0.5f);
                    if (w.colpiti > 0) {
                        Suona("fr_schiaccia");
                        int pt = IntDi(Gen(), "puntiSchiaccia", 1000) * (1 << std::min(4, w.colpiti - 1));
                        Punti(pt, { p.x, p.y - 60 }, Hex(0xffe066));
                        if (w.colpiti >= 2) testi.push_back({ { p.x, p.y - 120 }, w.colpiti == 2 ? "DUE IN UN COLPO!" : "TANTI IN UN COLPO!", 1.6f, Hex(0xfff1d6) });
                    }
                    if (w.caduti >= 2) { w.stato = 3; w.t = 9; }
                    else w.stato = 0;
                }
            } else if (w.stato == 3) {
                w.t -= dt;
                if (w.t <= 0) w.stato = 4;
            }
        }
        pesi.erase(std::remove_if(pesi.begin(), pesi.end(), [](const Peso& w) { return w.stato == 4; }), pesi.end());
    }

    // ---- fine livello, colpi ----
    void IniziaFesta() {
        if (fase == FESTA) return;
        fase = FESTA; tFase = 0;
        for (auto& n : nemici) if (n.stato < 2) part.Esplosione({ Px(n.m.X()), Py(n.m.Y()) }, Hex(0xffffff), 10, 260, 4, 0.5f);
        nemici.clear(); api.clear();
        Suona("fr_festa");
        SuonaMusica(BranoDi(TestoDi(Gen(), "musicaFesta", "Nocciola - Festa")));
        scritta = FruttiRimasti() == 0 ? "FRUTTETO SALVATO!" : "BRUCHI FERMATI!"; sottoScritta = ""; tScritta = 2.6f;
        regista.TappaFinita(tLivello, 40 + fruttiTotali * 1.5f);
        int bonus = IntDi(Liv(), "bonus", 1000);
        bonusMostrato = bonus;
        Punti(bonus, { 960, 420 }, Hex(0xffe066));
    }
    void Morte(bool schiacciata) {
        if (fase != GIOCA) return;
        regista.VitaPersa();
        fase = COLPITA; tFase = 0;
        Suona("fr_colpita"); tScosse = 0.4f;
        Vector2 p = { Px(eroe.X()), Py(eroe.Y()) };
        part.Esplosione(p, Hex(0xf3dfb9), 26, 380, 6, 0.7f);
        testi.push_back({ { p.x, p.y - 80 }, schiacciata ? "SPLAT!" : "AHIA!", 1.4f, Hex(0xff9a7a) });
    }
    void DopoMorte() {
        vite--;
        // i nemici in giro tornano nel ceppo
        for (auto& n : nemici) if (n.stato < 2) { if (n.tipo) daRuspini++; else daBruchi++; }
        nemici.clear(); api.clear();
        for (auto& w : pesi) if (w.stato == 1) { w.stato = 0; }
        if (vite <= 0) {
            finito = true; ScriviRecord();
            scritta = "PARTITA FINITA"; sottoScritta = "Punteggio " + std::to_string(punteggio); tScritta = 99;
            return;
        }
        Ripartenza();
        fase = ENTRA; tFase = 0;
    }

    // ---- comandi ----
    int DirezioneDaPad(const Pad& pad) const {
        if (pad.clic) {
            float dx = pad.mouse.x - Px(eroe.X()), dy = pad.mouse.y - Py(eroe.Y());
            if (std::fabs(dx) + std::fabs(dy) > 30) return std::fabs(dx) > std::fabs(dy) ? (dx > 0 ? 0 : 2) : (dy > 0 ? 1 : 3);
        }
        float ax = pad.x, ay = pad.y;
        if (std::fabs(ax) < 0.35f && std::fabs(ay) < 0.35f) return -1;
        // con due direzioni insieme: prima quella nuova (per girare agli incroci)
        bool hx = std::fabs(ax) >= 0.35f, hy = std::fabs(ay) >= 0.35f;
        if (hx && hy) {
            int dh = ax > 0 ? 0 : 2, dv = ay > 0 ? 1 : 3;
            if (eroe.d == 0 || eroe.d == 2) return eroe.p < 0.02f ? dv : eroe.d == dh ? dh : dh;
            return eroe.p < 0.02f ? dh : dv;
        }
        if (hx) return ax > 0 ? 0 : 2;
        return ay > 0 ? 1 : 3;
    }

    void Aggiorna(float dt, const Pad& pad) override {
        tempo += dt;
        part.Aggiorna(dt);
        for (auto& t : testi) { t.vita -= dt; t.p.y -= 60 * dt; }
        testi.erase(std::remove_if(testi.begin(), testi.end(), [](const Testo& t) { return t.vita <= 0; }), testi.end());
        tScritta -= dt; tScosse -= dt;
        if (finito) return;
        tFase += dt;
        regista.Osserva(dt, Px(eroe.X()) / 1920.0f, Py(eroe.Y()) / 1080.0f, pad.fuoco);
        if (fase == ENTRA) { if (tFase > 1.0f) { fase = GIOCA; tInvuln = 1.0f; Arriva(eroe.i, eroe.j); } return; }
        if (fase == FESTA) {
            if (tFase > 3.0f) {
                if (livello + 1 >= NLivelli()) {
                    finito = vinto = true; ScriviRecord();
                    scritta = TestoDi(Gen(), "fine", "IL FRUTTETO E' SALVO! GRAZIE, NOCCIOLA!"); sottoScritta = "Punteggio " + std::to_string(punteggio); tScritta = 99;
                    return;
                }
                livello++;
                IniziaLivello();
            }
            return;
        }
        if (fase == COLPITA) { if (tFase > 1.8f) DopoMorte(); return; }

        // ---- in gioco ----
        tLivello += dt;
        tInvuln -= dt;
        tSpawn -= dt * (0.75f + 0.25f * regista.sfida);
        if (tSpawn <= 0) { Esce(); tSpawn = std::max(0.5f, NumDi(Liv(), "ogni", 4)) * caso.F(0.8f, 1.2f); }
        int want = DirezioneDaPad(pad);
        MuoviEroe(dt, want);
        if (fase != GIOCA) return;
        if ((pad.fuocoP && !pad.clicP) || pad.clicDxP || pad.bombaP) LanciaSeme();  // il clic sinistro serve a muoversi
        AggiornaSeme(dt);
        AggiornaPesi(dt);
        if (fase != GIOCA) return;
        AggiornaNemici(dt);
        if (fase != GIOCA) return;
        // contatti
        if (tInvuln <= 0) {
            Vector2 e = { eroe.X(), eroe.Y() };
            for (auto& n : nemici) if (n.stato == 1 && Vector2Distance(e, { n.m.X(), n.m.Y() }) < 0.55f) { Morte(false); return; }
            for (auto& a : api) if (!a.stato && Vector2Distance(e, a.p) < 0.55f) { Morte(false); return; }
        }
    }

    // ======================= PILOTA AUTOMATICO =======================
    Pad Automatico() override {
        Pad p;
        if (fase != GIOCA) return p;
        const int NC = COLS * RIGHE;
        std::vector<float> rischio(NC, 0.0f);
        auto Rischia = [&](int i, int j, float v) { if (Dentro(i, j)) rischio[Id(i, j)] += v; };
        int ei = eroe.CellaI(), ej = eroe.CellaJ();
        int nemiciVicini = 0;
        for (auto& n : nemici) {
            if (n.stato == 2) continue;
            int a = n.m.CellaI(), b = n.m.CellaJ();
            if (Scava(n)) {
                for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) { int md = std::abs(di) + std::abs(dj); if (md <= 2) Rischia(a + di, b + dj, md == 0 ? 30.0f : md == 1 ? 14.0f : 4.0f); }
            } else {
                std::vector<int> d; Distanze(a, b, d);
                for (int c = 0; c < NC; c++) if (d[c] <= 3) rischio[c] += d[c] == 0 ? 30.0f : d[c] == 1 ? 14.0f : d[c] == 2 ? 6.0f : 2.0f;
                if (n.m.d >= 0) Rischia(n.m.i + DX[n.m.d], n.m.j + DY[n.m.d], 20);
            }
            if (std::abs(a - ei) + std::abs(b - ej) <= 3) nemiciVicini++;
        }
        for (auto& a : api) { if (a.stato) continue; int ai = (int)std::lround(a.p.x), aj = (int)std::lround(a.p.y); for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) { int md = std::abs(di) + std::abs(dj); if (md <= 2) Rischia(ai + di, aj + dj, md == 0 ? 30.0f : md == 1 ? 14.0f : 4.0f); } }
        for (auto& w : pesi) {
            if (w.stato == 1 || w.stato == 2) { for (int j = w.j + 1; j < RIGHE; j++) { Rischia(w.i, j, 40); if (!scavo[Id(w.i, j)]) break; } }
            if (w.stato == 0 && w.j + 1 < RIGHE && !scavo[Id(w.i, w.j + 1)]) Rischia(w.i, w.j + 1, 8);
        }
        // seme: se c'e' un nemico raggiungibile nelle gallerie, lancia
        int pr;
        if (semeStato == 0 && (NemicoRaggiungibile(ei, ej, pr) || nemiciVicini > 0)) p.fuocoP = p.fuoco = true;
        // distanza da ogni casella al frutto piu' vicino (Dijkstra semplice, la terra costa di piu')
        std::vector<float> dist(NC, 1e9f);
        std::vector<int> fila;
        for (int c = 0; c < NC; c++) if (frutto[c]) { dist[c] = 0; fila.push_back(c); }
        for (auto& w : pesi) if (w.stato == 3) { dist[Id(w.i, w.j)] = -2; fila.push_back(Id(w.i, w.j)); }
        if (miele) { dist[Id(ceppoI, ceppoJ)] = 1; fila.push_back(Id(ceppoI, ceppoJ)); }
        for (int giro = 0; giro < 60 && !fila.empty(); giro++) {
            std::vector<int> nuova;
            for (int c : fila) {
                int i = c % COLS, j = c / COLS;
                for (int k = 0; k < 4; k++) {
                    int ni = i + DX[k], nj = j + DY[k];
                    if (!Dentro(ni, nj) || PesoIn(ni, nj) >= 0) continue;
                    int n = Id(ni, nj);
                    float costo = (Aperta(i, j, k) ? 1.0f : 1.45f) + rischio[n] * 0.35f;
                    if (dist[c] + costo < dist[n]) { dist[n] = dist[c] + costo; nuova.push_back(n); }
                }
            }
            fila = nuova;
        }
        auto Valore = [&](int k) -> float {
            int ni = eroe.i + DX[k], nj = eroe.j + DY[k];
            if (eroe.d >= 0) { ni = eroe.i + DX[k]; nj = eroe.j + DY[k]; }
            if (!Dentro(ni, nj) || PesoIn(ni, nj) >= 0) return -1e9f;
            return -dist[Id(ni, nj)] * 2 - rischio[Id(ni, nj)] * 1.2f;
        };
        int scelta = -1; float best = -1e9f;
        if (eroe.d < 0) {
            float qui = -dist[Id(eroe.i, eroe.j)] * 2 - rischio[Id(eroe.i, eroe.j)] * 1.2f;
            for (int k = 0; k < 4; k++) { float v = Valore(k) + caso.F(0, 0.2f); if (v > best) { best = v; scelta = k; } }
            if (scelta >= 0 && best < qui - 6 && rischio[Id(eroe.i, eroe.j)] < 10) scelta = -1;   // meglio aspettare
        } else {
            // a meta' strada: va avanti o torna indietro
            int avanti = eroe.d, dietro = (eroe.d + 2) % 4;
            int ai = eroe.i + DX[avanti], aj = eroe.j + DY[avanti];
            float va = -dist[Id(ai, aj)] * 2 - rischio[Id(ai, aj)] * 1.2f;
            float vd = -dist[Id(eroe.i, eroe.j)] * 2 - rischio[Id(eroe.i, eroe.j)] * 1.2f;
            scelta = (vd > va + 8) ? dietro : avanti;
        }
        if (scelta >= 0) { p.x = (float)DX[scelta]; p.y = (float)DY[scelta]; }
        return p;
    }

    // ======================= DISEGNO =======================
    void Segmento(Vector2 a, Vector2 b, float w, Color c) { DrawLineEx(a, b, w, c); DrawCircleV(a, w / 2, c); DrawCircleV(b, w / 2, c); }
    void DisegnaGallerie() {
        struct Tratto { Vector2 a, b; };
        std::vector<Tratto> tr;
        std::vector<Vector2> nodi;
        for (int j = 0; j < RIGHE; j++) for (int i = 0; i < COLS; i++) {
            if (!scavo[Id(i, j)]) continue;
            nodi.push_back({ Px((float)i), Py((float)j) });
            if (i + 1 < COLS && eh[Id(i, j)]) tr.push_back({ { Px((float)i), Py((float)j) }, { Px((float)i + 1), Py((float)j) } });
            if (j + 1 < RIGHE && ev[Id(i, j)]) tr.push_back({ { Px((float)i), Py((float)j) }, { Px((float)i), Py((float)j + 1) } });
        }
        // la galleria della tana fino al prato
        tr.push_back({ { Px((float)tana), GY - 10 }, { Px((float)tana), Py(0) } });
        // chi sta scavando adesso
        auto Scavo = [&](const Mob& m) { if (m.d >= 0 && !Aperta(m.i, m.j, m.d)) tr.push_back({ { Px((float)m.i), Py((float)m.j) }, { Px(m.X()), Py(m.Y()) } }); };
        Scavo(eroe);
        for (auto& n : nemici) if (n.stato == 1) Scavo(n.m);
        for (auto& w : pesi) if (w.stato == 2) tr.push_back({ { Px((float)w.i), Py((float)w.j) }, { Px((float)w.i), Py(w.j + w.yf) } });
        float ws[3] = { 92, 78, 46 };
        Color cs[3] = { cBordo, cBuio, cBuio2 };
        for (int k = 0; k < 3; k++) {
            for (auto& t : tr) Segmento(t.a, t.b, ws[k], cs[k]);
            for (auto& n : nodi) DrawCircleV(n, ws[k] / 2, cs[k]);
        }
    }
    void DisegnaEroe(Vector2 pos, int f, Color tinta = WHITE) {
        float h = CELLA * 1.08f;
        const char* anim = f == E_SCAVA_A || f == E_SCAVA_B ? "corsa|fermo" : f == E_COLPITO ? "colpito|fermo" : f == E_FESTA ? "vittoria|fermo" : f == E_LANCIA ? "attacco|fermo" : f == E_PASSO ? "corsa|fermo" : "fermo";
        if (DisegnaGrafica(Gen(), { pos.x, pos.y - 4 }, h, anim, tempo, dirX < 0, tinta)) return;
        Sprite(gEroe[f], pos.x, pos.y - 6, 0.43f, 0, tinta, dirX < 0);
    }
    void Disegna() override {
        PreparaLivello();
        Vector2 scossa = { 0, 0 };
        if (tScosse > 0) scossa = { Vis(-6, 6), Vis(-6, 6) };
        if (!DisegnaSfondo(Liv(), 0)) Sprite(gSfondo, 960, 540, 1.5f);
        rlPushMatrix();
        rlTranslatef(scossa.x, scossa.y, 0);
        DisegnaGallerie();
        float buio = std::max(0.0f, std::min(0.9f, NumDi(Liv(), "buio", 0)));
        // il ceppo e il miele
        Sprite(gCeppo, Px((float)ceppoI), Py((float)ceppoJ) + 8, 0.52f);
        if (miele) {
            float b = std::sin(tempo * 4) * 4;
            BeginBlendMode(BLEND_ADDITIVE); Bagliore(Px((float)ceppoI), Py((float)ceppoJ) - 30, 70, Hex(0xffc040, 110)); EndBlendMode();
            Sprite(gMiele, Px((float)ceppoI), Py((float)ceppoJ) - 34 + b, 0.5f);
        }
        // funghi luminosi
        if (buio > 0) {
            BeginBlendMode(BLEND_ADDITIVE);
            for (auto& f : funghi) if (!scavo[Id(f.first, f.second)]) {
                Color c = (f.first + f.second) % 3 == 0 ? Hex(0xff6ab8, 70) : (f.first + f.second) % 3 == 1 ? Hex(0x6ad0ff, 70) : Hex(0x9aff7a, 70);
                Bagliore(Px((float)f.first), Py((float)f.second) + 4, 80 + 8 * std::sin(tempo * 2 + f.first), c);
            }
            EndBlendMode();
        }
        // frutti
        int tf = TipoFrutto();
        for (int j = 0; j < RIGHE; j++) for (int i = 0; i < COLS; i++)
            if (frutto[Id(i, j)]) {
                Sprite(gFrutto[tf], Px((float)i), Py((float)j) + 4 + std::sin(tempo * 2 + i * 0.7f + j) * 2, 0.6f);
            }
        // pesi
        int tp = TipoPeso();
        for (auto& w : pesi) {
            float x = Px(w.i + w.spx), y = Py(w.j + w.yf) + 4;
            if (w.stato == 3) { float a = std::min(1.0f, w.t); Sprite(gRotto[tp], x, y + 6, 0.55f, 0, ConAlfa(WHITE, a)); continue; }
            float rot = w.stato == 1 ? std::sin(tempo * 40) * 8 : 0;
            Sprite(gPeso[tp], x, y, 0.55f, rot);
        }
        // nemici
        for (auto& n : nemici) {
            Vector2 p = { Px(n.m.X()), Py(n.m.Y()) };
            float sc = 0.42f;
            Color tinta = WHITE;
            if (n.stato == 0) { float k = 1 - n.tStato / 0.7f; sc *= 0.4f + 0.6f * k; tinta = ConAlfa(WHITE, 0.4f + 0.6f * k); }
            if (n.stato == 2) {
                float k = n.tStato;
                if (n.schiacciato) { DrawTexturePro(n.tipo ? gRuspino[0] : gBruco[3], { 0, 0, (float)(n.dirX < 0 ? -256 : 256), 256 }, { p.x, p.y + 30, 256 * sc, 256 * sc * 0.35f }, { 128 * sc, 128 * sc * 0.35f }, 0, ConAlfa(WHITE, std::min(1.0f, k))); continue; }
                tinta = ConAlfa(WHITE, std::min(1.0f, k * 2)); sc *= 1 + (0.6f - k) * 0.8f;
            }
            float bob = n.stato == 1 ? std::sin(n.t * 10) * 2 : 0;
            int nt = n.tipo;
            float h = CELLA * 0.95f;
            if (DisegnaGrafica(NemJ(nt), { p.x, p.y + bob }, h, n.stato == 2 ? "colpito|fermo" : "corsa|fermo", n.t, n.dirX < 0, tinta)) {}
            else if (nt == 0) Sprite(gBruco[n.stato == 2 ? 3 : n.rabbia > 0 ? 2 : ((int)(n.t * 6) % 2)], p.x, p.y + bob, sc, 0, tinta, n.dirX < 0);
            else Sprite(gRuspino[(int)(n.t * 8) % 2], p.x, p.y + bob, sc, 0, tinta, n.dirX < 0);
            if (n.fiore && n.stato < 2) Sprite(gFiore, p.x + (n.dirX < 0 ? -14.0f : 14.0f), p.y - 40 + bob, 0.55f, std::sin(n.t * 3) * 15);
            if (n.rabbia > 0 && n.stato == 1 && ((int)(n.t * 6) % 2)) Scritta("!", p.x, p.y - 56, 34, Hex(0xff6a3a), 0);
        }
        // seme
        if (semeStato == 1 || semeStato == 3) {
            BeginBlendMode(BLEND_ADDITIVE);
            for (size_t k = 0; k < scia.size(); k++) { float a = (k + 1) / (float)scia.size(); DrawCircleV(scia[k], 6 * a + 2, ConAlfa(Hex(0xffe680), 0.6f * a)); }
            EndBlendMode();
            Vector2 sp = semeStato == 1 ? Vector2{ Px(semeM.X()), Py(semeM.Y()) } : Vector2{ Px(semeLibero.x), Py(semeLibero.y) };
            BeginBlendMode(BLEND_ADDITIVE); Bagliore(sp.x, sp.y, 46, Hex(0xfff0a0, 150)); EndBlendMode();
            Sprite(gSeme, sp.x, sp.y, 0.42f, tempo * 600);
        }
        // Nocciola
        if (fase == ENTRA) {
            float k = std::min(1.0f, tFase / 1.0f);
            Vector2 pos = { Px((float)tana), GY - 40 + (Py(0) - (GY - 40)) * k };
            DisegnaEroe(pos, E_PASSO);
        } else {
            Vector2 pos = { Px(eroe.X()), Py(eroe.Y()) };
            int f;
            if (fase == COLPITA) f = E_COLPITO;
            else if (fase == FESTA) f = E_FESTA;
            else if (semeStato == 1 && semeT < 0.25f) f = E_LANCIA;
            else if (eroe.d >= 0) { bool terra = !Aperta(eroe.i, eroe.j, eroe.d); f = terra ? (((int)tPasso) % 2 ? E_SCAVA_A : E_SCAVA_B) : (((int)tPasso) % 2 ? E_PASSO : E_FERMO); }
            else f = E_FERMO;
            Color tinta = tInvuln > 0 && fase == GIOCA && ((int)(tempo * 12) % 2) ? ConAlfa(WHITE, 0.5f) : WHITE;
            DisegnaEroe(pos, f, tinta);
        }
        // api
        for (auto& a : api) {
            Vector2 p = { Px(a.p.x), Py(a.p.y) };
            Color tinta = a.stato ? ConAlfa(WHITE, a.tStato) : WHITE;
            int nt = a.regina ? 2 : 3;
            if (!DisegnaGrafica(NemJ(nt), p, CELLA * (a.regina ? 1.0f : 0.7f), "volo|fermo", a.t, a.dirX < 0, tinta))
                Sprite(a.regina ? gApe[(int)(a.t * 14) % 2] : gFuco[(int)(a.t * 16) % 2], p.x, p.y, a.regina ? 0.5f : 0.32f, 0, tinta, a.dirX < 0);
        }
        part.Disegna();
        if (buio > 0) DisegnaBuio(buio);
        rlPopMatrix();
        for (auto& t : testi) Scritta(t.t, t.p.x, t.p.y, 40, ConAlfa(t.c, std::min(1.0f, t.vita * 2)), 0);
        DisegnaHud();
        if (tScritta > 0) {
            float a = std::min(1.0f, tScritta * 2);
            Scritta(scritta, 960, 470, 78, ConAlfa(Hex(0xffe066), a), 0);
            if (!sottoScritta.empty()) Scritta(sottoScritta, 960, 560, 36, ConAlfa(WHITE, a), 0);
        }
        if (fase == FESTA && bonusMostrato > 0 && tFase > 0.6f) Scritta("BONUS " + std::to_string(bonusMostrato), 960, 640, 48, Hex(0x7affe0), 0);
    }
    // Il buio della notte: una griglia di quadratini piu' o meno scuri, chiari vicino alle luci.
    void DisegnaBuio(float buio) {
        struct Luce { Vector2 p; float r; };
        std::vector<Luce> luci;
        Vector2 e = { Px(eroe.X()), Py(eroe.Y()) };
        if (fase == ENTRA) e = { Px((float)tana), Py(0) };
        luci.push_back({ e, 300 });
        for (auto& f : funghi) if (!scavo[Id(f.first, f.second)]) luci.push_back({ { Px((float)f.first), Py((float)f.second) }, 170 });
        luci.push_back({ { Px((float)ceppoI), Py((float)ceppoJ) }, miele ? 190.0f : 120.0f });
        if (semeStato == 1) luci.push_back({ { Px(semeM.X()), Py(semeM.Y()) }, 130 });
        int fd = faccia;
        Vector2 dirL = { (float)DX[fd], (float)DY[fd] };
        if (fd == 1 || fd == 3) dirL = { 0, (float)DY[fd] };
        auto Alfa = [&](float x, float y) {
            float l = 0;
            for (auto& s : luci) { float d = std::sqrt((x - s.p.x) * (x - s.p.x) + (y - s.p.y) * (y - s.p.y)); float k = 1 - std::min(1.0f, std::max(0.0f, (d - s.r * 0.35f) / (s.r * 0.65f))); l = std::max(l, k); }
            // il fascio della lampada
            float vx = x - e.x, vy = y - e.y, lungo = vx * dirL.x + vy * dirL.y, largo = std::fabs(vx * dirL.y - vy * dirL.x);
            if (lungo > 0 && lungo < 520 && largo < 40 + lungo * 0.42f) l = std::max(l, 0.85f * (1 - lungo / 520));
            return (unsigned char)(255 * buio * (1 - l));
        };
        const float passo = 40;
        int nx = (int)(1920 / passo) + 1, ny = (int)((1080 - GY) / passo) + 1;
        std::vector<unsigned char> a((nx + 1) * (ny + 1));
        for (int y = 0; y <= ny; y++) for (int x = 0; x <= nx; x++) a[y * (nx + 1) + x] = Alfa(x * passo, GY + y * passo);
        rlBegin(RL_TRIANGLES);
        for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) {
            float x0 = x * passo, y0 = GY + y * passo, x1 = x0 + passo, y1 = y0 + passo;
            unsigned char a00 = a[y * (nx + 1) + x], a10 = a[y * (nx + 1) + x + 1], a01 = a[(y + 1) * (nx + 1) + x], a11 = a[(y + 1) * (nx + 1) + x + 1];
            rlColor4ub(4, 4, 16, a00); rlVertex2f(x0, y0);
            rlColor4ub(4, 4, 16, a01); rlVertex2f(x0, y1);
            rlColor4ub(4, 4, 16, a10); rlVertex2f(x1, y0);
            rlColor4ub(4, 4, 16, a10); rlVertex2f(x1, y0);
            rlColor4ub(4, 4, 16, a01); rlVertex2f(x0, y1);
            rlColor4ub(4, 4, 16, a11); rlVertex2f(x1, y1);
        }
        rlEnd();
    }
    void DisegnaHud() {
        DrawRectangleGradientV(0, 0, 1920, (int)HUD, Hex(0x140a04, 240), Hex(0x321c0e, 230));
        DrawRectangle(0, (int)HUD - 3, 1920, 3, Hex(0xffd34d));
        std::string chi = altroPunteggio >= 0 ? (giocatore == 0 ? "GIOCATORE 1" : "GIOCATORE 2") : TestoDi(Gen(), "nome", "Nocciola");
        Scritta(chi, 40, 24, 28, Hex(0x9be07a), -1);
        Scritta(std::to_string(punteggio), 40, 64, 44, WHITE, -1);
        if (altroPunteggio >= 0) Scritta("altro: " + std::to_string(altroPunteggio), 300, 66, 24, ConAlfa(WHITE, 0.6f), -1);
        Scritta("LIVELLO " + std::to_string(livello + 1) + " / " + std::to_string(NLivelli()), 960, 26, 32, Hex(0xffe066), 0);
        Scritta(NomeLivello(livello), 960, 66, 32, Hex(0xfff1d6), 0);
        // petali
        Scritta("PETALI", 470, 30, 24, Hex(0xffb6d8), -1);
        int pv = PetaliVita();
        for (int k = 0; k < pv && k < 12; k++) {
            float a = k / (float)pv * TAU - PI_F / 2, x = 640 + std::cos(a) * 24, y = 52 + std::sin(a) * 24;
            Sprite(gPetalo, x, y, 0.55f, a * 57.3f + 90, k < petali ? WHITE : Hex(0xffffff, 40));
        }
        DrawCircleV({ 640, 52 }, 9, Hex(0xffd23a));
        // frutti rimasti
        Sprite(gFrutto[TipoFrutto()], 1250, 50, 0.4f);
        Scritta("x " + std::to_string(FruttiRimasti()), 1290, 50, 36, WHITE, -1);
        // nemici ancora da fermare
        Sprite(gBruco[0], 1415, 52, 0.3f);
        Scritta("x " + std::to_string(std::max(0, totNemici - sconfitti)), 1460, 50, 36, WHITE, -1);
        // il seme
        float sx = 1590;
        Scritta("SEME", sx - 40, 30, 22, Hex(0x9be07a), -1);
        Color ts = semeStato == 0 ? WHITE : Hex(0xffffff, 70);
        Sprite(gSeme, sx + 50, 50, 0.36f, 0, ts);
        if (semeStato == 2) {
            float tot = std::max(0.1f, TempoRicrescita());
            DrawRectangle((int)sx - 40, 72, 70, 8, Hex(0x000000, 120));
            DrawRectangle((int)sx - 40, 72, (int)(70 * (1 - semeT / tot)), 8, Hex(0x9be07a));
        }
        Scritta("RECORD " + std::to_string(std::max(record, punteggio)), 1880, 24, 26, Hex(0xffb6d8), 1);
        for (int i = 0; i < std::min(vite - 1, 6); i++) Sprite(gEroe[E_FERMO], 1850 - i * 52.0f, 68, 0.17f);
    }

    // ======================= SALVATAGGI =======================
    static std::string Bit(const std::vector<uint8_t>& v) { std::string s; for (auto b : v) s += b ? '1' : '0'; return s; }
    static void DaBit(const std::string& s, std::vector<uint8_t>& v) { for (size_t i = 0; i < v.size() && i < s.size(); i++) v[i] = s[i] == '1'; }
    std::string Stato() const override {
        json j;
        j["seme"] = std::to_string(seme);
        j["caso"] = std::to_string(caso.s);
        j["livello"] = livello; j["vite"] = vite; j["prossimaVita"] = prossimaVita; j["petali"] = petali;
        j["punteggio"] = punteggio; j["tempo"] = tempo; j["giocatore"] = giocatore;
        j["scavo"] = Bit(scavo); j["eh"] = Bit(eh); j["ev"] = Bit(ev); j["frutti"] = Bit(frutto);
        json p = json::array();
        for (auto& w : pesi) if (w.stato == 0 || w.stato == 1 || w.stato == 3) p.push_back({ w.i, w.j, w.stato == 3 ? 3 : 0 });
        j["pesi"] = p;
        j["daBruchi"] = daBruchi; j["daRuspini"] = daRuspini; j["sconfitti"] = sconfitti;
        j["miele"] = miele; j["mieleUsato"] = mieleUsato;
        j["eroe"] = { eroe.i, eroe.j };
        j["regista"] = json::parse(regista.Json());
        return j.dump();
    }
    bool Ripristina(const std::string& t, std::string& errore) override {
        json j = json::parse(t, nullptr, false);
        if (!j.is_object() || !j.contains("livello")) { errore = "dati di Nocciola non validi"; return false; }
        uint64_t s = 1, c = 1;
        try { s = std::stoull(j.value("seme", std::string("1"))); c = std::stoull(j.value("caso", std::string("1"))); }
        catch (...) { errore = "stato del caso non valido"; return false; }
        int pc = puntiDiControllo;
        Nuova(s, j.value("giocatore", 0));
        livello = std::max(0, std::min(NLivelli() - 1, j.value("livello", 0)));
        if (livello > 0) IniziaLivello();
        tScritta = 0;
        punteggio = j.value("punteggio", 0); tempo = j.value("tempo", 0.0f);
        vite = std::max(1, j.value("vite", 3)); prossimaVita = j.value("prossimaVita", 20000); petali = j.value("petali", 0);
        DaBit(j.value("scavo", std::string()), scavo); DaBit(j.value("eh", std::string()), eh); DaBit(j.value("ev", std::string()), ev); DaBit(j.value("frutti", std::string()), frutto);
        if (j.contains("pesi") && j["pesi"].is_array()) {
            pesi.clear();
            for (auto& w : j["pesi"]) if (w.is_array() && w.size() == 3) { Peso p; p.i = w[0].get<int>(); p.j = w[1].get<int>(); p.stato = w[2].get<int>() == 3 ? 3 : 0; if (p.stato == 3) p.t = 9; if (Dentro(p.i, p.j)) pesi.push_back(p); }
        }
        daBruchi = j.value("daBruchi", daBruchi); daRuspini = j.value("daRuspini", daRuspini); sconfitti = j.value("sconfitti", 0);
        miele = j.value("miele", false); mieleUsato = j.value("mieleUsato", false);
        if (j.contains("eroe") && j["eroe"].is_array() && j["eroe"].size() == 2) {
            int i = j["eroe"][0].get<int>(), jj = j["eroe"][1].get<int>();
            if (Dentro(i, jj)) { eroe.i = i; eroe.j = jj; eroe.d = -1; eroe.p = 0; }
        }
        if (j.contains("regista")) regista.DaJson(j["regista"].dump());
        caso.s = c;
        puntiDiControllo = pc;
        return true;
    }
};

}  // namespace

std::unique_ptr<GiocoArcade> CreaFrutteto() { return std::unique_ptr<GiocoArcade>(new Frutteto()); }

}  // namespace arcade
