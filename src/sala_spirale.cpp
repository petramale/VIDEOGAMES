// SPIRALE VERSO IL SOLE - la nave gira attorno allo schermo e viaggia di pianeta in pianeta (genere della spirale orbitale, 1983).
// Gioco originale di Mario Petramale - Elvantis.
//
// La nave Girasole gira in tondo sul bordo dello schermo e spara verso il centro, dove nascono le squadriglie dello
// Sciame Freddo: entrano a spirale, si mettono in cerchio e poi scendono in picchiata verso di te. Ogni ondata
// superata e' un balzo verso il prossimo pianeta del sistema; i tre satelliti danno il colpo doppio. Il viaggio
// finisce sul Sole.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { RONZINO, FARFALLA, GEMMA, SATELLITE, NTIPI };
const char* NOMI_N[NTIPI] = { "Ronzino", "Farfalla", "Gemma", "Satellite" };
const char* COL_N[NTIPI] = { "#5ab8ff", "#ff5ac8", "#8aff5a", "#d8d8e8" };
const int PUNTI_N[NTIPI] = { 50, 80, 150, 300 };
constexpr float CXc = 960, CYc = 588, RE = 440;

struct Nem { int tipo = 0, stato = 0, slot = 0, vita = 1; float r = 0, a = 0, t = 0, a0 = 0, dir = 1, ritardo = 0, tiro = 2; bool via = false; };   // stato 0 attesa, 1 entra, 2 al posto, 3 in cerchio, 4 picchiata, 5 rientra
struct Colpo { float r, a, v; bool nemico; bool via = false; };

class Spirale : public Sala {
public:
    const char* Nome() const override { return "spirale"; }
    std::string Titolo() const override { return "Spirale verso il Sole"; }
    std::string NomeEroe() const override { return "Girasole"; }
    const char* Missione() const override { return "Viaggia di pianeta in pianeta fino al Sole!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta (o il mouse): la nave gira verso la direzione che indichi",
                 "Spazio / A / clic: spara verso il centro (tieni premuto)",
                 "Abbatti il satellite di mezzo: dà il colpo doppio",
                 "Ogni ondata superata è un balzo verso il prossimo pianeta" };
    }
    json GeneralePredefinito() const override {
        return { { "petali", "#ffd23a" }, { "scafo", "#f4f4f8" }, { "vetro", "#2ab8f0" }, { "velocitaEroe", 3.4 }, { "colpi", 3 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("petali", "Colore dei petali"), Cn("scafo", "Colore dello scafo"), Cn("vetro", "Colore del vetro"),
                             N("velocitaEroe", "Velocita' di rotazione", 1, 8, 0.1, "%.1f"), N("colpi", "Colpi insieme", 1, 8, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Verso Brina", "Verso Ocra", "Verso Smeraldo", "Verso il Gigante Azzurro", "Verso gli Anelli di Seta", "Verso Rubino", "Verso Ambra", "Verso il Sole" };
        const char* pian[8] = { "#c8e8ff", "#d8a05a", "#4ad88a", "#4a7aff", "#e8d8a8", "#ff4a5a", "#ffb03a", "#ffe14a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "ondate", 2 + k / 3 }, { "squadriglie", 4 }, { "picchiate", std::max(0.5, 1.6 - 0.12 * k) }, { "tiri", std::max(0.5, 1.4 - 0.1 * k) },
                          { "satelliti", 1 }, { "pianeta", pian[k] }, { "velocita", 0.9 + 0.05 * k }, { "bonus", 2000 + 1000 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("ondate", "Balzi fino al pianeta", 1, 8, 1), N("squadriglie", "Squadriglie di 8 per ondata", 1, 6, 1),
                             N("picchiate", "Secondi fra una picchiata e l'altra", 0.2, 6, 0.1, "%.1f"), N("tiri", "Secondi fra un tiro e l'altro", 0.2, 6, 0.1, "%.1f"),
                             N("satelliti", "Satelliti (0 = no, 1 = si')", 0, 1, 1), Cn("pianeta", "Colore del pianeta d'arrivo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Ronzino, Farfalla, Gemma (due colpi) e Satellite.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 5000, 5) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "sp_sparo", "Sparo" }, { "sp_colpito", "Nemico colpito" }, { "sp_balzo", "Balzo" }, { "sp_doppio", "Colpo doppio" },
                 { "sp_picchiata", "Picchiata" }, { "sp_tiro", "Tiro nemico" } };
    }
    void CreaSuoni() override {
        CreaSuono("sp_sparo", 0.1f, [](float t) { return 0.13f * Onda(1, (1900 - 7000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("sp_colpito", 0.3f, [](float t) { return 0.24f * Rumore() * Inviluppo(t, 0, 0.3f, 2.2f) + 0.1f * Onda(3, (800 - 1200 * t) * t) * Inviluppo(t, 0, 0.25f, 1.5f); });
        CreaSuono("sp_balzo", 1.4f, [](float t) { return 0.2f * Onda(0, (200 + 1800 * t) * t) * Inviluppo(t, 0, 1.4f, 1.1f) + 0.06f * Rumore() * Inviluppo(t, 0, 1.4f, 1.2f); });
        CreaSuono("sp_doppio", 0.6f, [](float t) { static const float m[] = { 659, 784, 988, 1319 }; int n = std::min(3, (int)(t * 8)); return 0.18f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("sp_picchiata", 0.5f, [](float t) { return 0.12f * Onda(1, (1300 - 1000 * t) * t) * Inviluppo(t, 0, 0.5f, 1.3f); });
        CreaSuono("sp_tiro", 0.14f, [](float t) { return 0.1f * Onda(3, (700 - 1600 * t) * t) * Inviluppo(t, 0, 0.14f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Spirale - Tema", 128, 8, "D5:1 F#5:1 A5:1 D6:2 C#6:1 A5:1 B5:2 G5:1 B5:1 A5:2 F#5:2 G5:1 F#5:1 E5:1 C#5:1 D5:1 E5:1 F#5:1 A4:1 D5:4",
                    "D4:1 F#4:1 A4:1 F#4:1 G4:1 B4:1 A4:1 C#5:1", "D2:1 A2:1 D3:1 A2:1 G1:1 D2:1 A1:1 E2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Spirale - Il balzo", 162, 8, "A5:1 B5:1 C#6:1 E6:1 D6:1 C#6:1 B5:1 A5:1 F#5:1 A5:1 B5:2 E5:2 F#5:1 G#5:1 A5:1 C#6:1 B5:1 G#5:1 E5:1 G#5:1 A5:4",
                    "A4:1 C#5:1 F#4:1 A4:1 D4:1 F#4:1 E4:1 G#4:1", "A2:1 A3:1 F#2:1 F#3:1 D2:1 D3:1 E2:1 E3:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Spirale - Orbita lenta", 108, 8, "E5:2 G#5:1 B5:1 A5:2 F#5:2 G#5:1 E5:1 C#5:2 B4:2 A4:1 C#5:1 E5:1 G#5:1 F#5:1 D#5:1 B4:1 D#5:1 E5:4",
                    "E4:2 C#4:2 A3:2 B3:2 E4:2 A3:2 B3:2 E4:2", "E2:1 C#2:1 A1:1 B1:1 E2:1 A1:1 B1:1 E2:1", "K.h.S.h.K.hKS.hh"),
            Componi("Spirale - Il Sole", 180, 8, "C6:1 B5:1 A5:1 G5:1 A5:1 C6:1 E6:2 D6:1 C6:1 B5:1 G5:1 A5:2 E5:2 F5:1 G5:1 A5:1 C6:1 B5:1 G5:1 D5:1 B4:1 C5:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 G4:1 B4:1", "C2:1 C3:1 C2:1 C3:1 F1:1 F2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    float ang = PI_F / 2, tTiro = 0, tPicchiata = 3, tBalzo = 0, giroAnello = 0;
    int ondata = 0, doppio = 0;
    bool satelliti = false;
    std::vector<Nem> nem;
    std::vector<Colpo> colpi;
    Texture2D tNave{}, tNem[NTIPI][2]{};
    std::string firma;

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string pe = Esa(ColoreDi(Gen(), "petali", Hex(0xffd23a))), sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xf4f4f8))), ve = Esa(ColoreDi(Gen(), "vetro", Hex(0x2ab8f0)));
        std::string f = pe + sc + ve;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x5ab8ff)));
        if (f == firma && tNem[SATELLITE][1].id) return;
        firma = f;
        Libera(tNave); tNave = Dipinto(192, 192, [&](K& c) {   // vista dall'alto, punta verso l'alto
            for (int i = 0; i < 10; i++) { float a = i * TAU / 10; Ovale(c, 96 + std::cos(a) * 52, 104 + std::sin(a) * 52, 22, 11, pe, a); }
            c.save(); c.translate(96, 100); c.rotate(-PI_F / 2); c.translate(-96, -100);
            DipingiNave(c, 100, 100, 0.62f, sc, "#e8a020", ve, 1, true);
            c.restore();
        });
        for (int k = 0; k < NTIPI; k++) for (int i = 0; i < 2; i++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x5ab8ff)));
            Libera(tNem[k][i]); tNem[k][i] = Dipinto(128, 128, [&](K& c) {
                float b = i ? 8.0f : -8.0f;
                if (k == RONZINO) {
                    Ovale(c, 34, 50 + b, 26, 14, "rgba(200,240,255,0.7)", -0.5f); Ovale(c, 94, 50 + b, 26, 14, "rgba(200,240,255,0.7)", 0.5f);
                    Ovale(c, 64, 70, 26, 34, col); for (int s = 0; s < 3; s++) Rett(c, 40, 62.0f + s * 14, 48, 6, 3, sh(col, -0.35f), false);
                    Tondo(c, 64, 40, 20, sh(col, 0.2f)); Occhi(c, 64, 38, 16, 7, 0, 0.5f, "#2a2a2a");
                } else if (k == FARFALLA) {
                    Ovale(c, 34, 50 + b, 30, 26, col, -0.4f); Ovale(c, 94, 50 + b, 30, 26, col, 0.4f);
                    Ovale(c, 38, 88 - b, 20, 16, sh(col, -0.2f), 0.4f); Ovale(c, 90, 88 - b, 20, 16, sh(col, -0.2f), -0.4f);
                    Tondo(c, 34, 50 + b, 9, "#ffe14a", false); Tondo(c, 94, 50 + b, 9, "#ffe14a", false);
                    Ovale(c, 64, 68, 10, 34, "#3a2a4a"); Occhi(c, 64, 40, 12, 6, 0, 0.5f, "#2a2a2a");
                } else if (k == GEMMA) {
                    Alone(c, 64, 64, 56, col, 0.4f);
                    Poli(c, { 64, 10, 108, 50, 64, 118, 20, 50 }, col); Poli(c, { 64, 10, 84, 50, 64, 118, 44, 50 }, sh(col, 0.35f), false);
                    Occhi(c, 64, 52, 18, 8, 0, 0.3f, "#1a2a1a"); Sopracciglia(c, 64, 40, 18, 10, 0.6f, "#1a2a1a");
                } else {
                    Rett(c, 6, 52, 36, 24, 4, "#3a6ad8"); Rett(c, 86, 52, 36, 24, 4, "#3a6ad8");
                    for (int s = 0; s < 3; s++) { Linea(c, 12.0f + s * 11, 54, 12.0f + s * 11, 74, 2, "#9ad8ff"); Linea(c, 92.0f + s * 11, 54, 92.0f + s * 11, 74, 2, "#9ad8ff"); }
                    Tondo(c, 64, 64, 26, col); Tondo(c, 64, 64, 12, i ? "#ffe14a" : "#ff5a3a"); Arto(c, 64, 38, 64, 16, 4, "#5a5a6a"); Tondo(c, 64, 14, 6, "#ff5a3a");
                }
                Lucido(c, 52, 50, 8, 5);
            });
        }
    }

    // ---------------- livello ----------------
    void IniziaLivello() override { ondata = 0; doppio = 0; PreparaOndata(); Rinasci(); }
    void PreparaOndata() {
        nem.clear();
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + ondata * 17 + 29);
        int ns = std::max(1, std::min(6, IntDi(Liv(), "squadriglie", 4)));
        int slot = 0;
        for (int g = 0; g < ns; g++) {
            int tipo = g == ns - 1 && livello >= 1 ? GEMMA : (g % 2 ? FARFALLA : RONZINO);
            float a0 = r.F() * TAU, dir = r.P(0.5f) ? 1.0f : -1.0f;
            for (int i = 0; i < 8; i++) {
                Nem n; n.tipo = tipo; n.vita = tipo == GEMMA ? 2 : 1; n.stato = 0; n.ritardo = g * 3.2f + i * 0.14f + 1.0f; n.a0 = a0; n.dir = dir; n.slot = slot++; n.tiro = r.F(1, 4);
                nem.push_back(n);
            }
        }
        satelliti = false; tBalzo = 0;
    }
    void Rinasci() override {
        ang = PI_F / 2; colpi.clear(); tPicchiata = 3;
        for (auto& n : nem) if (n.stato == 4) { n.stato = 5; n.t = 0; }
    }
    void StatoExtra(json& j) const override { j["doppio"] = doppio; }
    void RipristinaExtra(const json& j) override { doppio = j.value("doppio", 0); }

    // ---------------- gioco ----------------
    Vector2 Pos(float r, float a) const { return { CXc + std::cos(a) * r, CYc + std::sin(a) * r * 0.95f }; }
    static float Scala(float r) { return 0.22f + 0.78f * Clamp(r / RE, 0.0f, 1.2f); }
    float PostoR(int slot) const { return slot % 2 ? 150.0f : 230.0f; }
    float PostoA(int slot) const { int n = (int)nem.size(); (void)n; return (slot / 2) * TAU / 16 + (slot % 2 ? TAU / 32 : 0) + giroAnello; }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 3.4f);
        // ---- balzo fra le ondate ----
        if (tBalzo > 0) {
            tBalzo -= dt;
            if (tBalzo <= 0) {
                if (ondata + 1 >= std::max(1, IntDi(Liv(), "ondate", 2))) { Completa(); return; }
                ondata++; PreparaOndata();
            }
            return;
        }
        // ---- la nave ----
        float voluto = ang; bool muovi = false;
        if (p.mouseMosso || p.clic) { voluto = std::atan2((p.mouse.y - CYc) / 0.95f, p.mouse.x - CXc); muovi = Vector2Distance(p.mouse, { CXc, CYc }) > 60; }
        else if (std::fabs(p.x) > 0.3f || std::fabs(p.y) > 0.3f) { voluto = std::atan2(p.y, p.x); muovi = true; }
        if (muovi) { float d = std::remainder(voluto - ang, TAU); float s = ve * dt; ang += std::fabs(d) < s ? d : (d > 0 ? s : -s); }
        ang = std::remainder(ang, TAU);
        tTiro -= dt;
        int miei = 0; for (auto& c : colpi) if (!c.nemico) miei++;
        int maxC = std::max(1, IntDi(Gen(), "colpi", 3)) * (doppio ? 2 : 1);
        if (p.fuoco && tTiro <= 0 && miei < maxC) {
            tTiro = 0.14f;
            if (doppio) { colpi.push_back({ RE - 40, ang - 0.05f, 1300, false }); colpi.push_back({ RE - 40, ang + 0.05f, 1300, false }); }
            else colpi.push_back({ RE - 40, ang, 1300, false });
            Suona("sp_sparo");
        }
        // ---- nemici ----
        giroAnello += dt * 0.25f;
        float tiri = NumDi(Liv(), "tiri", 1.2f) / (0.85f + 0.3f * regista.sfida);
        tPicchiata -= dt;
        bool tuttiDentro = true; for (auto& n : nem) if (n.stato < 3 && n.tipo != SATELLITE) tuttiDentro = false;
        if (tPicchiata <= 0 && tuttiDentro) {
            tPicchiata = NumDi(Liv(), "picchiate", 1.2f) * (0.6f + 0.8f * caso.F()) / (0.85f + 0.3f * regista.sfida);
            std::vector<int> c; for (size_t i = 0; i < nem.size(); i++) if (nem[i].stato == 3) c.push_back((int)i);
            if (!c.empty()) { Nem& n = nem[c[caso.I(0, (int)c.size() - 1)]]; n.stato = 4; n.t = 0; Suona("sp_picchiata"); }
        }
        if (tuttiDentro && !satelliti && IntDi(Liv(), "satelliti", 1)) {
            satelliti = true;
            float a = caso.F() * TAU;
            for (int i = 0; i < 3; i++) { Nem s; s.tipo = SATELLITE; s.stato = 6; s.r = 0; s.a = a + (i - 1) * 0.5f; s.slot = i; s.vita = 1; s.t = 0; nem.push_back(s); }
        }
        for (auto& n : nem) {
            if (n.via) continue;
            float v = vel * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f;
            n.t += dt * v;
            switch (n.stato) {
            case 0: n.ritardo -= dt; if (n.ritardo <= 0) { n.stato = 1; n.t = 0; } break;
            case 1: {   // spirale d'entrata
                float t = n.t / 2.4f;
                n.r = 20 + 320 * std::sin(PI_F * std::min(t, 1.0f) * 0.85f);
                n.a = n.a0 + n.dir * t * 5.0f;
                if (t >= 1) { n.stato = 2; n.t = 0; }
                break;
            }
            case 2: {   // va al suo posto nel cerchio
                float tr = PostoR(n.slot), ta = PostoA(n.slot);
                n.r += (tr - n.r) * std::min(1.0f, dt * 3); float d = std::remainder(ta - n.a, TAU); n.a += d * std::min(1.0f, dt * 3);
                if (std::fabs(n.r - tr) < 6 && std::fabs(d) < 0.05f) n.stato = 3;
                break;
            }
            case 3: n.r = PostoR(n.slot) + std::sin(tempo * 3 + n.slot) * 8; n.a = PostoA(n.slot); break;
            case 4: {   // picchiata verso la nave
                n.r += 330 * v * dt;
                float d = std::remainder(ang - n.a, TAU); n.a += Clamp(d, -1.0f, 1.0f) * 1.1f * dt + std::sin(n.t * 6) * 0.6f * dt;
                n.tiro -= dt;
                if (n.tiro <= 0 && n.r < RE - 120) { n.tiro = tiri; colpi.push_back({ n.r + 20, n.a, 380 * vel, true }); Suona("sp_tiro"); }
                if (n.r > RE + 120) { n.stato = 5; n.r = 0; n.t = 0; }
                break;
            }
            case 5: n.r += 260 * dt; if (n.r > 60) n.stato = 2; break;
            case 6: {   // satelliti: escono e girano
                n.r = std::min(260.0f, n.r + 120 * dt); n.a += 0.5f * dt;
                n.tiro -= dt; if (n.tiro <= 0 && n.r > 200) { n.tiro = tiri * 2; colpi.push_back({ n.r + 20, n.a, 340 * vel, true }); }
                if (n.t > 14) n.via = true;
                break;
            }
            }
            // anche dal cerchio qualche tiro
            if (n.stato == 3 && caso.P(dt / (tiri * 18))) { colpi.push_back({ n.r + 20, n.a, 340 * vel, true }); Suona("sp_tiro"); }
            // urto con la nave
            if (n.r > RE - 50 && n.r < RE + 50 && std::fabs(std::remainder(n.a - ang, TAU)) * RE < 60) { Schianto(); return; }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            if (c.nemico) {
                c.r += c.v * dt;
                if (c.r > RE - 30 && c.r < RE + 30 && std::fabs(std::remainder(c.a - ang, TAU)) * RE < 34) { Schianto(); return; }
                if (c.r > RE + 200) c.via = true;
                continue;
            }
            float r0 = c.r; c.r -= c.v * dt;
            if (c.r < 30) { c.via = true; continue; }
            for (auto& n : nem) {
                if (n.via || n.stato == 0) continue;
                float s = Scala(n.r);
                if (n.r <= r0 + 20 * s && n.r >= c.r - 20 * s && std::fabs(std::remainder(n.a - c.a, TAU)) * std::max(n.r, 60.0f) < 48 * s + 8) {
                    c.via = true;
                    if (--n.vita > 0) { Suona("sp_colpito"); part.Esplosione(Pos(n.r, n.a), Hex(0xffffff), 6, 160, 4, 0.3f); break; }
                    Abbatti(n);
                    break;
                }
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Nem& n) { return n.via; }), nem.end());
        // ---- ondata finita ----
        bool restano = false; for (auto& n : nem) if (n.tipo != SATELLITE) restano = true;
        if (!restano) {
            nem.clear(); colpi.clear();
            tBalzo = 2.4f; Suona("sp_balzo");
            int tot = std::max(1, IntDi(Liv(), "ondate", 2));
            if (ondata + 1 < tot) Scritta2(std::to_string(tot - ondata - 1) + (tot - ondata - 1 == 1 ? " BALZO" : " BALZI") + " ALL'ARRIVO", { 960, 420 }, Hex(0xffe14a), 50, 2.0f);
            else Scritta2("ARRIVO!", { 960, 420 }, Hex(0x8affa0), 60, 2.0f);
        }
        regista.Osserva(dt, Pos(RE, ang).x / 1920, Pos(RE, ang).y / 1080, p.fuoco);
    }
    void Abbatti(Nem& n) {
        n.via = true;
        Vector2 q = Pos(n.r, n.a);
        part.Esplosione(q, ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0x5ab8ff)), 18, 320 * Scala(n.r), 6 * Scala(n.r) + 2, 0.6f);
        int pt = IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]) * (n.stato == 4 ? 2 : 1);
        Punti(pt, { q.x, q.y - 30 }, Hex(0xffe066), 28);
        Suona("sp_colpito");
        regista.Bersaglio();
        if (n.tipo == SATELLITE && n.slot == 1) { doppio = 1; Suona("sp_doppio"); Scritta2("COLPO DOPPIO!", { q.x, q.y - 70 }, Hex(0x8affa0), 40, 1.4f); }
    }
    void Schianto() {
        Vector2 q = Pos(RE, ang);
        part.Esplosione(q, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione(q, ColoreDi(Gen(), "petali", Hex(0xffd23a)), 30, 400, 7, 1.0f);
        doppio = 0;
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float voluto = ang;
        // il bersaglio: chi e' in picchiata, poi il satellite di mezzo, poi il piu' vicino come angolo
        const Nem* b = nullptr; float best = 1e9f;
        for (auto& n : nem) {
            if (n.stato == 0 || n.stato == 5) continue;
            float d = std::fabs(std::remainder(n.a - ang, TAU)) * 3 - (n.stato == 4 ? 2 : 0) - (n.tipo == SATELLITE && n.slot == 1 ? 1.5f : 0);
            if (d < best) { best = d; b = &n; }
        }
        if (b) voluto = b->a + (b->stato == 1 ? b->dir * 0.25f : 0);
        // schiva: colpi e nemici in picchiata che arrivano sul mio angolo
        for (auto& c : colpi) if (c.nemico && c.r > RE - 260 && std::fabs(std::remainder(c.a - ang, TAU)) * RE < 70) voluto = ang + (std::remainder(c.a - ang, TAU) > 0 ? -0.6f : 0.6f);
        for (auto& n : nem) if (n.stato == 4 && n.r > RE - 150 && std::fabs(std::remainder(n.a - ang, TAU)) * RE < 110) voluto = ang + (std::remainder(n.a - ang, TAU) > 0 ? -0.8f : 0.8f);
        if (std::fabs(std::remainder(voluto - ang, TAU)) > 0.02f) { p.x = std::cos(voluto); p.y = std::sin(voluto); }
        p.fuoco = p.fuocoP = true;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color pian = ColoreDi(Liv(), "pianeta", Hex(0xc8e8ff));
        float corsa = tBalzo > 0 ? 6.0f : 1.0f;
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Hex(0x02020a), Hex(0x0a0820));
            // stelle che corrono verso l'esterno
            for (int i = 0; i < 220; i++) {
                float a = Hash01(i * 3) * TAU, v = 0.3f + Hash01(i * 3 + 1);
                float r = std::fmod(Hash01(i * 3 + 2) * 900 + tempo * 160 * v * corsa, 900);
                float rr = r * r / 900;
                Vector2 q{ CXc + std::cos(a) * rr * 1.2f, CYc + std::sin(a) * rr };
                float l = (2 + rr * 0.02f) * corsa;
                Vector2 q2{ q.x - std::cos(a) * l * 1.2f, q.y - std::sin(a) * l };
                DrawLineEx(q2, q, 1 + rr / 400, ConAlfa(WHITE, 0.3f + 0.7f * rr / 900));
            }
            // il pianeta d'arrivo cresce a ogni balzo
            int tot = std::max(1, IntDi(Liv(), "ondate", 2));
            float g = 30 + 120 * (ondata + (tBalzo > 0 ? 1.0f - tBalzo / 2.4f : 0)) / tot;
            Bagliore(CXc, CYc, g * 2.2f, ConAlfa(pian, 0.35f));
            DrawCircleGradient((int)CXc, (int)CYc, g, Mescola(pian, WHITE, 0.4f), Mescola(pian, Hex(0x05031a), 0.5f));
            if (livello == 7) for (int i = 0; i < 12; i++) { float a = i * TAU / 12 + tempo * 0.3f; DrawLineEx({ CXc + std::cos(a) * g, CYc + std::sin(a) * g }, { CXc + std::cos(a) * g * 1.5f, CYc + std::sin(a) * g * 1.5f }, 4, ConAlfa(pian, 0.6f)); }
        }
        // l'orbita
        DrawEllipseLines((int)CXc, (int)CYc, RE, RE * 0.95f, Hex(0x5ad8ff, 50));
        // nemici
        for (auto& n : nem) {
            if (n.stato == 0) continue;
            Vector2 q = Pos(n.r, n.a);
            float s = Scala(n.r);
            if (DisegnaGrafica(Elem("nemici", n.tipo), q, 80 * s, n.stato == 4 ? "attacco|corsa" : "corsa|fermo", tempo, false)) continue;
            float rot = n.a * RAD2DEG + 90 + (n.stato == 4 ? 180 : 0);
            if (n.tipo == SATELLITE) rot = tempo * 60;
            arcade::Sprite(tNem[n.tipo][((int)(tempo * 8) + n.slot) % 2], q.x, q.y, 0.92f * s, rot);
        }
        for (auto& c : colpi) {
            Vector2 q = Pos(c.r, c.a);
            float s = Scala(c.r);
            if (c.nemico) { Bagliore(q.x, q.y, 22 * s + 6, Hex(0xff5a8a, 220)); DrawCircleV(q, 6 * s + 2, Hex(0xffd0e0)); }
            else { Vector2 q2 = Pos(c.r + 30 * s, c.a); LineaNeon(q2, q, 4 * s + 1, Hex(0xffe14a)); }
        }
        if (!InMorte()) {
            Vector2 q = Pos(RE, ang);
            if (!EroeProprio(q, 90, InFesta() ? "festa" : "fermo")) {
                Bagliore(q.x + std::cos(ang) * 50, q.y + std::sin(ang) * 50, 50, Hex(0x7ad8ff, 160));
                arcade::Sprite(tNave, q.x, q.y, 0.62f, ang * RAD2DEG - 90);
            }
        }
    }
    void HudExtra() override {
        if (doppio) Scritta("COLPO DOPPIO", 430, 46, 26, Hex(0x8affa0), -1);
        int tot = std::max(1, IntDi(Liv(), "ondate", 2));
        Scritta("BALZO " + std::to_string(std::min(tot, ondata + 1)) + " / " + std::to_string(tot), 1420, 46, 26, Hex(0xffd23a), 0);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tNave, x, y, 0.22f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaSpirale() { return std::unique_ptr<GiocoArcade>(new Spirale()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaSpirale() { return sala::CreaSpirale(); }
}  // namespace arcade
