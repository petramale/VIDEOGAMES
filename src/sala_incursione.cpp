// INCURSIONE CARBURANTE - un jet a scorrimento sopra montagne, grotte e citta', a caccia di benzina (genere dell'incursione a sezioni, 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// Il jet Rondone vola sopra il territorio del Barone Bullone: spara davanti e sgancia bombe. La benzina cala sempre:
// si fa il pieno colpendo i serbatoi a terra. Sei sezioni: le montagne coi razzi, la grotta dei dischi volanti,
// la pioggia di meteore, la citta' dei grattacieli, il labirinto stretto e la base del Barone, da bombardare per
// finire il livello. Se la base sfugge si rifa' l'ultima sezione.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { RAZZO, DISCO, METEORA, SERBATOIO, MISTERO, BASE, NTIPI };
const char* NOMI_N[NTIPI] = { "Razzo", "Disco volante", "Meteora", "Serbatoio", "Mistero", "Base del Barone" };
const char* COL_N[NTIPI] = { "#e8342a", "#8a5ad8", "#a8703a", "#3ab84a", "#c84ad8", "#5a5a7a" };
const int PUNTI_N[NTIPI] = { 50, 100, 0, 150, 100, 800 };
const char* NOMI_SEZ[6] = { "Montagne", "Grotta dei dischi", "Meteore", "Citta'", "Labirinto", "Base" };
constexpr float PASSO = 40, LSEZ = 3200;
constexpr int NSEZ = 6;
constexpr int NP = (int)(LSEZ * NSEZ / PASSO) + 60;

struct Ogg { int tipo; float x, y, vx, vy; int stato = 0; bool via = false; float t = 0; };   // razzi: stato 1 = in volo
struct Colpo { float x, y, vx, vy; bool bomba; bool via = false; };

class Incursione : public Sala {
public:
    const char* Nome() const override { return "incursione"; }
    std::string Titolo() const override { return "Incursione Carburante"; }
    std::string NomeEroe() const override { return "Rondone"; }
    const char* Missione() const override { return "Attraversa le sei sezioni e bombarda la base del Barone Bullone!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta: muovi il jet Rondone (avanti, indietro, su, giu')",
                 "Spazio / A / clic: spara davanti.  Z / X / B / clic destro: sgancia una bomba",
                 "La benzina cala sempre: colpisci i serbatoi verdi per fare il pieno",
                 "Le meteore non si distruggono: schivale! In fondo bombarda la base" };
    }
    json GeneralePredefinito() const override {
        return { { "scafo", "#e8eef5" }, { "ali", "#3a8ad5" }, { "vetro", "#2ad8ff" }, { "velocitaEroe", 460 }, { "consumo", 2.2 }, { "pieno", 22 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("scafo", "Colore dello scafo"), Cn("ali", "Colore delle ali"), Cn("vetro", "Colore del vetro"),
                             N("velocitaEroe", "Velocita' del jet", 200, 900, 10), N("consumo", "Benzina consumata al secondo (%)", 0, 10, 0.1, "%.1f"),
                             N("pieno", "Benzina di un serbatoio (%)", 1, 100, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Il Primo Volo", "Le Valli del Barone", "La Notte Rossa", "Il Deserto di Ferro", "Le Grotte di Ghiaccio", "La Citta' delle Ciminiere", "Il Vulcano", "La Fortezza del Barone" };
        const char* cieli[8] = { "#5ab8f0", "#7a9ad8", "#3a1a3a", "#e8b070", "#8ad0e8", "#6a6a8a", "#5a2a2a", "#1a1a3a" };
        const char* terre[8] = { "#6a9a3a", "#5a8a5a", "#7a3a5a", "#c8904a", "#c8e0f0", "#7a7a8a", "#4a2a2a", "#4a4a6a" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "scorrimento", 250 + 12 * k }, { "razzi", std::min(0.85, 0.35 + 0.07 * k) }, { "dischi", std::max(0.4, 0.9 - 0.06 * k) },
                          { "meteore", std::max(0.2, 0.5 - 0.04 * k) }, { "stretto", std::max(220, 330 - 14 * k) }, { "cielo", cieli[k] }, { "terra", terre[k] },
                          { "velocita", 1.0 + 0.03 * k }, { "bonus", 2000 + 800 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("scorrimento", "Velocita' di scorrimento", 100, 600, 5), N("razzi", "Razzi che partono (0..1)", 0, 1, 0.05, "%.2f"),
                             N("dischi", "Secondi fra un disco e l'altro", 0.2, 5, 0.1, "%.1f"), N("meteore", "Secondi fra una meteora e l'altra", 0.1, 3, 0.05, "%.2f"),
                             N("stretto", "Larghezza del labirinto (pixel)", 180, 600, 5), Cn("cielo", "Colore del cielo"), Cn("terra", "Colore della terra") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Bersagli", true, "Razzi, dischi volanti, meteore, serbatoi, misteri e la base del Barone.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 5000, 5) }), NTIPI, NTIPI, "Bersaglio"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "in_sparo", "Sparo" }, { "in_bomba", "Bomba sganciata" }, { "in_scoppio", "Esplosione" }, { "in_pieno", "Pieno di benzina" },
                 { "in_razzo", "Partenza di un razzo" }, { "in_riserva", "Riserva" }, { "in_base", "Base distrutta" } };
    }
    void CreaSuoni() override {
        CreaSuono("in_sparo", 0.1f, [](float t) { return 0.14f * Onda(1, (1800 - 8000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("in_bomba", 0.4f, [](float t) { return 0.12f * Onda(0, (1200 - 1600 * t) * t) * Inviluppo(t, 0, 0.4f, 1.3f); });
        CreaSuono("in_scoppio", 0.5f, [](float t) { return 0.32f * Rumore() * Inviluppo(t, 0, 0.5f, 2) + 0.12f * Onda(0, (130 - 80 * t) * t) * Inviluppo(t, 0, 0.4f, 1.4f); });
        CreaSuono("in_pieno", 0.5f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 8)); return 0.18f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("in_razzo", 0.6f, [](float t) { return 0.18f * Rumore() * Inviluppo(t, 0, 0.6f, 1.4f) + 0.06f * Onda(1, (200 + 600 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("in_riserva", 0.5f, [](float t) { return 0.14f * Onda(3, (std::fmod(t, 0.25f) < 0.12f ? 1200 : 900) * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("in_base", 1.6f, [](float t) { return 0.42f * Rumore() * Inviluppo(t, 0, 1.6f, 1.4f) + 0.2f * Onda(0, (80 - 40 * t) * t) * Inviluppo(t, 0, 1.4f, 1.2f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Incursione - Tema", 150, 8, "G5:1 D5:1 G5:1 A5:1 B5:2 A5:1 G5:1 F#5:1 D5:1 F#5:1 A5:1 G5:2 D5:2 E5:1 G5:1 C6:1 B5:1 A5:1 F#5:1 D5:1 F#5:1 G5:4",
                    "G4:1 B4:1 D4:1 F#4:1 C4:1 E4:1 D4:1 F#4:1", "G2:1 G3:1 D2:1 D3:1 C2:1 C3:1 D2:1 D3:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Incursione - Sopra le montagne", 164, 8, "E5:1 G5:1 B5:1 E6:1 D6:1 B5:1 G5:1 B5:1 C6:1 A5:1 F#5:1 A5:1 B5:2 E5:2 F#5:1 G5:1 A5:1 B5:1 C6:1 B5:1 A5:1 F#5:1 E5:4",
                    "E4:1 G4:1 G3:1 B3:1 A3:1 C4:1 B3:1 D#4:1", "E2:1 E3:1 G1:1 G2:1 A1:1 A2:1 B1:1 B2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Incursione - Grotte", 124, 8, "D5:2 F5:1 A5:1 G5:2 E5:1 C5:1 D5:2 A4:2 Bb4:1 D5:1 F5:1 E5:1 D5:1 C5:1 A4:1 C5:1 D5:4",
                    "D4:2 C4:2 Bb3:2 A3:2 D4:2 Bb3:2 C4:2 D4:2", "D2:1 C2:1 Bb1:1 A1:1 D2:1 Bb1:1 C2:1 D2:1", "K.h.S.h.K.hKS.hh"),
            Componi("Incursione - La base", 176, 8, "A5:1 A5:1 G5:1 A5:1 C6:1 A5:1 G5:1 E5:1 F5:1 F5:1 E5:1 F5:1 A5:2 E5:2 D5:1 E5:1 F5:1 A5:1 G#5:1 E5:1 B4:1 G#4:1 A4:4",
                    "A3:1 C4:1 E4:1 C4:1 F3:1 A3:1 E3:1 G#3:1", "A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 E1:1 E2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<float> suolo, tetto;    // altezze ogni PASSO pixel
    std::vector<unsigned char> palazzo; // 1 dove c'e' un palazzo (citta')
    std::vector<Ogg> ogg;
    std::vector<Colpo> colpi;
    float camX = 0, jx = 300, jy = 500, benzina = 100, tDisco = 0, tMeteora = 0, tRiserva = 0, tSparo = 0;
    bool baseColpita = false;
    int sezione = 0;
    Texture2D tJet{}, tRazzo{}, tDisco0{}, tMeteora0{}, tSerb{}, tMist{}, tBase{};
    std::string firma;

    float Suolo(float x) const { float i = x / PASSO; int a = Clamp((int)i, 0, NP - 2); float t = Clamp(i - a, 0.0f, 1.0f); return suolo[a] + (suolo[a + 1] - suolo[a]) * t; }
    float Tetto(float x) const { float i = x / PASSO; int a = Clamp((int)i, 0, NP - 2); float t = Clamp(i - a, 0.0f, 1.0f); return tetto[a] + (tetto[a + 1] - tetto[a]) * t; }
    int Sez(float x) const { return Clamp((int)(x / LSEZ), 0, NSEZ - 1); }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string sc = Esa(ColoreDi(Gen(), "scafo", Hex(0xe8eef5))), al = Esa(ColoreDi(Gen(), "ali", Hex(0x3a8ad5))), ve = Esa(ColoreDi(Gen(), "vetro", Hex(0x2ad8ff)));
        std::string f = sc + al + ve;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xe8342a)));
        if (f == firma && tBase.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xe8342a))); };
        Libera(tJet); tJet = Dipinto(256, 128, [&](K& c) { DipingiNave(c, 136, 60, 0.95f, sc, al, ve, 2); });
        Libera(tRazzo); tRazzo = Dipinto(64, 160, [&](K& c) {
            Poli(c, { 12, 130, 2, 156, 22, 146 }, "#3a3a4a"); Poli(c, { 52, 130, 62, 156, 42, 146 }, "#3a3a4a");
            c.beginPath(); c.moveTo(32, 4); c.quadraticCurveTo(54, 40, 50, 146); c.lineTo(14, 146); c.quadraticCurveTo(10, 40, 32, 4); c.closePath();
            c.fillStyle(lg(14, 0, 50, 0, { "#ffffff", "#dfe6f2", "#8a96a8" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
            Poli(c, { 32, 4, 46, 34, 18, 34 }, C(RAZZO));
            Rett(c, 16, 90, 32, 14, 3, C(RAZZO), false);
            Tondo(c, 32, 62, 9, "#2ad8ff");
        });
        Libera(tDisco0); tDisco0 = Dipinto(160, 96, [&](K& c) {
            Alone(c, 80, 56, 60, "#d8a0ff", 0.4f);
            Ovale(c, 80, 56, 70, 20, C(DISCO));
            for (int i = 0; i < 5; i++) Tondo(c, 30 + i * 25.0f, 60, 5, i % 2 ? "#ffe14a" : "#5ad8ff", false);
            Ovale(c, 80, 40, 32, 22, "rgba(190,240,255,0.7)");
            Occhi(c, 80, 40, 18, 7, 0, 0.3f, "#2a2a2a");
            Lucido(c, 68, 30, 10, 5);
        });
        Libera(tMeteora0); tMeteora0 = Dipinto(160, 128, [&](K& c) {
            for (int i = 0; i < 3; i++) Poli(c, { 90, 40.0f + i * 20, 156, 30.0f + i * 30, 90, 70.0f + i * 10 }, i == 1 ? "#ffd23a" : "#ff6a1a", false);
            Tondo(c, 64, 64, 40, C(METEORA));
            Tondo(c, 50, 50, 9, sh(C(METEORA), -0.25f), false); Tondo(c, 76, 78, 12, sh(C(METEORA), -0.25f), false); Tondo(c, 46, 82, 6, sh(C(METEORA), -0.25f), false);
            Lucido(c, 48, 40, 12, 7);
        });
        Libera(tSerb); tSerb = Dipinto(128, 128, [&](K& c) {
            Rett(c, 20, 30, 88, 92, 16, C(SERBATOIO));
            Rett(c, 48, 14, 32, 20, 6, "#8a96a8");
            c.beginPath(); c.moveTo(64, 50); c.quadraticCurveTo(86, 80, 64, 100); c.quadraticCurveTo(42, 80, 64, 50); c.fillStyle(V("#ffe14a")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
            Lucido(c, 36, 50, 8, 20, 0);
        });
        Libera(tMist); tMist = Dipinto(128, 128, [&](K& c) {
            Rett(c, 16, 24, 96, 96, 14, C(MISTERO));
            Curva(c, 44, 54, 46, 28, 66, 28, 11, "#ffe14a"); Curva(c, 66, 28, 88, 30, 78, 56, 11, "#ffe14a"); Curva(c, 78, 56, 64, 64, 64, 82, 11, "#ffe14a"); Tondo(c, 64, 100, 7, "#ffe14a", false);
            Lucido(c, 36, 44, 12, 8);
        });
        Libera(tBase); tBase = Dipinto(320, 320, [&](K& c) {
            Rett(c, 40, 160, 240, 156, 10, C(BASE));
            for (int i = 0; i < 5; i++) Rett(c, 60.0f + i * 44, 190, 24, 30, 4, "#ffe14a", false);
            Rett(c, 110, 60, 100, 110, 10, sh(C(BASE), 0.15f));
            c.beginPath(); c.arc(160, 64, 50, PI_F, 0); c.closePath(); c.fillStyle(V("#d8342a")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            Arto(c, 160, 14, 160, -10, 6, "#3a3a4a");
            Rett(c, 130, 250, 60, 66, 8, "#2a2a3a");
            Occhi(c, 160, 110, 34, 14, 0, 0, "#d82a2a");
            Sopracciglia(c, 160, 90, 34, 18, 0.6f, "#1a1a2a");
            Lucido(c, 130, 40, 14, 8);
        });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 26);
        suolo.assign(NP, 960); tetto.assign(NP, HUD); palazzo.assign(NP, 0);
        float stretto = NumDi(Liv(), "stretto", 300);
        float g = 900, c = 300, vg = 0;
        for (int i = 0; i < NP; i++) {
            int s = Sez(i * PASSO);
            float x = i * PASSO - s * LSEZ;
            switch (s) {
            case 0:   // montagne
                vg += r.F(-14, 14); vg *= 0.92f; g += vg; if (g < 640) { g = 640; vg = 6; } if (g > 1010) { g = 1010; vg = -6; }
                suolo[i] = g; tetto[i] = HUD; break;
            case 1:   // grotta
                g += r.F(-12, 12); g = Clamp(g, 860.0f, 990.0f);
                c += r.F(-12, 12); c = Clamp(c, HUD + 60, 300.0f);
                suolo[i] = g; tetto[i] = x < 200 ? HUD + (c - HUD) * x / 200 : c; break;
            case 2:   // meteore
                g = 960 + 30 * std::sin(i * 0.15f); suolo[i] = g; tetto[i] = HUD; break;
            case 3: { // citta'
                int b = (int)(x / 160);
                float h = 640 + 320 * Hash01((unsigned)(b * 31 + livello * 7 + (int)(seme % 997)));
                suolo[i] = x < 160 ? 980 : h; palazzo[i] = x >= 160 ? 1 : 0; tetto[i] = HUD; break;
            }
            case 4: { // labirinto
                float mid = 580 + 240 * std::sin(x * 0.0021f + livello) * std::sin(x * 0.0009f + 1);
                float w = x < 300 ? stretto + (600 - stretto) * (1 - x / 300) : stretto;
                suolo[i] = std::min(1010.0f, mid + w / 2); tetto[i] = std::max(HUD, mid - w / 2); break;
            }
            default:  // base
                suolo[i] = x < 300 ? 960 : 920; tetto[i] = HUD; break;
            }
        }
        // oggetti a terra
        ogg.clear();
        for (int s = 0; s < NSEZ; s++) {
            if (s == 2) continue;
            float x0 = s * LSEZ + 400;
            for (float x = x0; x < (s + 1) * LSEZ - 200; x += r.F(170, 300)) {
                int tipo = r.P(0.5f) ? RAZZO : r.P(0.6f) ? SERBATOIO : MISTERO;
                if (s == 1 && tipo == RAZZO && r.P(0.5f)) continue;
                if (s == 5 && x > s * LSEZ + 2400) break;
                Ogg o; o.tipo = tipo; o.x = x; o.y = Suolo(x); o.vx = 0; o.vy = 0;
                if (s == 3) { float best = o.y; for (float d = -40; d <= 40; d += 20) best = std::min(best, Suolo(x + d)); o.y = best; }
                ogg.push_back(o);
            }
        }
        Ogg b; b.tipo = BASE; b.x = 5 * LSEZ + 2700; b.y = Suolo(b.x); b.vx = 0; b.vy = 0; ogg.push_back(b);
        baseColpita = false;
        camX = 0;
        Rinasci();
    }
    void Rinasci() override {
        sezione = Sez(camX + 300);
        camX = sezione * LSEZ;
        jx = 300; jy = Clamp((Suolo(camX + jx) + Tetto(camX + jx)) / 2, HUD + 80, 760.0f);
        benzina = 100; colpi.clear();
        for (auto& o : ogg) if ((o.tipo == RAZZO && o.stato == 1) || o.tipo == DISCO || o.tipo == METEORA) o.via = true;
        ogg.erase(std::remove_if(ogg.begin(), ogg.end(), [](const Ogg& o) { return o.via; }), ogg.end());
        tDisco = 1; tMeteora = 1;
    }
    void StatoExtra(json& j) const override { (void)j; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float scorr = NumDi(Liv(), "scorrimento", 260);
        float ve = NumDi(Gen(), "velocitaEroe", 460);
        // ---- scorrimento e jet ----
        float camPrima = camX;
        camX += scorr * dt;
        for (auto& q : part.v) q.p.x -= camX - camPrima;
        jx = Clamp(jx + p.x * ve * dt, 80.0f, 1100.0f);
        jy = Clamp(jy + p.y * ve * dt, HUD + 30, 1050.0f);
        float wx = camX + jx;
        sezione = Sez(wx);
        // ---- benzina ----
        benzina -= NumDi(Gen(), "consumo", 2.2f) * dt * (0.9f + 0.2f * regista.sfida);
        if (benzina < 20) { tRiserva -= dt; if (tRiserva <= 0) { tRiserva = 1.2f; Suona("in_riserva"); } }
        if (benzina <= 0) { benzina = 0; jy += 300 * dt; }
        // ---- urto col terreno ----
        for (float dx = -60; dx <= 70; dx += 26) {
            if (jy + 18 > Suolo(wx + dx) || jy - 16 < Tetto(wx + dx)) { Schianto(); return; }
        }
        // ---- spari ----
        tSparo -= dt;
        int nl = 0, nb = 0; for (auto& c : colpi) (c.bomba ? nb : nl)++;
        if (p.fuoco && tSparo <= 0 && nl < 3) { tSparo = 0.16f; colpi.push_back({ wx + 80, jy + 6, 1500, 0, false }); Suona("in_sparo"); }
        if (p.bombaP && nb < 2) { colpi.push_back({ wx + 10, jy + 26, scorr + 120, 60, true }); Suona("in_bomba"); }
        for (auto& c : colpi) {
            if (c.bomba) { c.vy += 900 * dt; c.vx = std::max(scorr * 0.5f, c.vx - 60 * dt); }
            c.x += c.vx * dt; c.y += c.vy * dt;
            if (c.x > camX + 1980) { c.via = true; continue; }
            bool terra = c.y > Suolo(c.x) || c.y < Tetto(c.x);
            for (auto& o : ogg) {
                if (o.via) continue;
                Rectangle r = Box(o);
                float rr = c.bomba ? 30.0f : 8.0f;
                if (c.x + rr > r.x && c.x - rr < r.x + r.width && c.y + rr > r.y && c.y - rr < r.y + r.height) {
                    c.via = true;
                    if (o.tipo == METEORA) break;
                    if (o.tipo == BASE && !c.bomba) break;
                    Colpisci(o);
                    break;
                }
            }
            if (!c.via && terra) { c.via = true; if (c.bomba) { part.Esplosione({ c.x - camX, std::min(c.y, Suolo(c.x)) }, Hex(0xffb04a), 16, 260, 6, 0.5f); Suona("in_scoppio"); } }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        // ---- nemici volanti ----
        if (sezione == 1) {
            tDisco -= dt;
            if (tDisco <= 0) { tDisco = NumDi(Liv(), "dischi", 0.8f) * (0.6f + 0.8f * caso.F()); Ogg o; o.tipo = DISCO; o.x = camX + 2000; o.y = 500; o.vx = -260; o.vy = 0; o.t = caso.F() * 6; ogg.push_back(o); }
        }
        if (sezione == 2) {
            tMeteora -= dt;
            if (tMeteora <= 0) { tMeteora = NumDi(Liv(), "meteore", 0.45f) * (0.5f + caso.F()); Ogg o; o.tipo = METEORA; o.x = camX + 2000; o.y = caso.F(HUD + 60, 880); o.vx = -caso.F(380, 620); o.vy = caso.F(-30, 60); ogg.push_back(o); }
        }
        float pr = NumDi(Liv(), "razzi", 0.5f);
        for (auto& o : ogg) {
            if (o.via) continue;
            float v = vel * NumDi(Elem("nemici", o.tipo), "velocita", 100) / 100.0f;
            o.t += dt;
            if (o.tipo == RAZZO) {
                if (o.stato == 0) {
                    float d = o.x - wx;
                    if (d < 700 && d > 120 && caso.P(dt * pr * 1.6f)) { o.stato = 1; o.vy = -380 * v; Suona("in_razzo"); }
                } else { o.y += o.vy * dt; o.vy -= 120 * dt; if (o.y < HUD - 150 || o.y < Tetto(o.x) - 20) o.via = true; }
            } else if (o.tipo == DISCO) {
                float g = Suolo(o.x), t = Tetto(o.x);
                o.x += o.vx * v * dt; o.y = (g + t) / 2 + std::sin(o.t * 3) * (g - t) * 0.3f;
            } else if (o.tipo == METEORA) { o.x += o.vx * v * dt; o.y += o.vy * dt; }
            if (o.x < camX - 300) { o.via = true; continue; }
            // urto col jet
            if (o.tipo == SERBATOIO || o.tipo == MISTERO || o.tipo == BASE || (o.tipo == RAZZO && o.stato == 0)) {
                Rectangle r = Box(o);
                if (CheckCollisionRecs(r, { wx - 60, jy - 16, 130, 34 })) { Schianto(); return; }
            } else {
                Rectangle r = Box(o);
                if (CheckCollisionRecs({ r.x + 10, r.y + 10, r.width - 20, r.height - 20 }, { wx - 60, jy - 14, 130, 30 })) { Schianto(); return; }
            }
        }
        ogg.erase(std::remove_if(ogg.begin(), ogg.end(), [](const Ogg& o) { return o.via; }), ogg.end());
        // ---- la base ----
        if (baseColpita) { Completa(); return; }
        if (camX > 5 * LSEZ + 2700 + 200) {   // la base e' uscita dallo schermo senza essere colpita
            Scritta2("LA BASE E' SFUGGITA! DI NUOVO!", { 960, 400 }, Hex(0xff7a7a), 46, 2.0f);
            camX = 5 * LSEZ; colpi.clear();
            jy = Clamp((Suolo(camX + jx) + Tetto(camX + jx)) / 2, HUD + 80, 760.0f);
        }
        regista.Osserva(dt, jx / 1920, jy / 1080, p.fuoco);
    }
    Rectangle Box(const Ogg& o) const {
        switch (o.tipo) {
        case RAZZO: return { o.x - 22, o.y - 108, 44, 108 };
        case DISCO: return { o.x - 60, o.y - 30, 120, 50 };
        case METEORA: return { o.x - 40, o.y - 40, 80, 80 };
        case SERBATOIO: case MISTERO: return { o.x - 40, o.y - 80, 80, 80 };
        default: return { o.x - 120, o.y - 230, 240, 230 };
        }
    }
    void Colpisci(Ogg& o) {
        o.via = true;
        Rectangle r = Box(o);
        Vector2 c{ r.x + r.width / 2 - camX, r.y + r.height / 2 };
        Color col = ColoreDi(Elem("nemici", o.tipo), "colore", Hex(0xe8342a));
        part.Esplosione(c, col, o.tipo == BASE ? 60 : 22, o.tipo == BASE ? 600.0f : 340.0f, 7, 0.8f);
        part.Esplosione(c, Hex(0xffd23a), 14, 260, 5, 0.6f);
        int pt = IntDi(Elem("nemici", o.tipo), "punti", PUNTI_N[o.tipo]);
        if (o.tipo == RAZZO && o.stato == 1) pt += 30;
        if (o.tipo == MISTERO) pt = 100 * caso.I(1, 3);
        if (o.tipo == SERBATOIO) { benzina = std::min(100.0f, benzina + NumDi(Gen(), "pieno", 22)); Suona("in_pieno"); Scritta2("BENZINA!", { c.x, c.y - 70 }, Hex(0x8affa0), 30, 0.9f); }
        else Suona("in_scoppio");
        if (o.tipo == BASE) { baseColpita = true; Suona("in_base"); Scuoti(1.0f); }
        Punti(pt, { c.x, c.y - 40 }, Hex(0xffe066), o.tipo == BASE ? 56.0f : 30.0f);
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione({ jx, jy }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ jx, jy }, ColoreDi(Gen(), "ali", Hex(0x3a8ad5)), 30, 400, 7, 1.0f);
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float wx = camX + jx;
        // il corridoio libero davanti
        float lo = 1080, hi = HUD;
        for (float d = -60; d <= 420; d += 20) { lo = std::min(lo, Suolo(wx + d)); hi = std::max(hi, Tetto(wx + d)); }
        // razzi e oggetti a terra fino a dove si arriva
        for (auto& o : ogg) if (!o.via && (o.tipo == RAZZO || o.tipo == SERBATOIO || o.tipo == MISTERO || o.tipo == BASE) && o.x > wx - 80 && o.x < wx + 300) lo = std::min(lo, Box(o).y);
        float meta = sezione == 2 ? (lo + hi) / 2 : std::max(hi + 70, lo - 150);
        if (benzina < 45 || sezione == 5) meta = std::max(hi + 70, lo - 120);
        // schiva razzi in volo, dischi e meteore
        for (auto& o : ogg) {
            if (o.via) continue;
            bool vola = (o.tipo == RAZZO && o.stato == 1) || o.tipo == DISCO || o.tipo == METEORA;
            if (!vola) continue;
            float dx = o.x - wx;
            if (dx > -80 && dx < (o.tipo == METEORA ? 520.0f : 300.0f) && std::fabs(o.y - jy) < 110) meta = o.y > jy ? std::max(hi + 50, o.y - 170) : std::min(lo - 50, o.y + 170);
            if (o.tipo == RAZZO && o.stato == 1 && dx > -30 && dx < 160 && o.y > jy) p.x = -1;
        }
        meta = Clamp(meta, hi + 45, lo - 45);
        if (std::fabs(meta - jy) > 12) p.y = Clamp((meta - jy) / 50, -1.0f, 1.0f);
        if (p.x == 0) p.x = jx < 380 ? 0.6f : jx > 520 ? -0.6f : 0;
        p.fuoco = p.fuocoP = true;
        // bombe sui bersagli davanti
        for (auto& o : ogg) if (!o.via && (o.tipo == SERBATOIO || o.tipo == MISTERO || o.tipo == BASE || (o.tipo == RAZZO && o.stato == 0))) {
            float dx = o.x - wx, h = o.y - jy;
            float tcad = std::sqrt(std::max(0.0f, 2 * h / 900));
            float dove = (NumDi(Liv(), "scorrimento", 260) + 120) * tcad - NumDi(Liv(), "scorrimento", 260) * tcad;
            if (std::fabs(dx - dove - 10) < 70 && h > 60) { p.bomba = p.bombaP = true; break; }
        }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x5ab8f0)), terra = ColoreDi(Liv(), "terra", Hex(0x6a9a3a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Mescola(cielo, Hex(0x0a0a2a), 0.45f), Mescola(cielo, WHITE, 0.25f));
            Stelle(camX * 0.2f, 0, tempo, 80, HUD, ConAlfa(WHITE, 0.5f));
            std::vector<Vector2> m;
            for (int i = 0; i <= 1920; i += 30) { float x = camX * 0.3f + i; m.push_back({ (float)i, 820 - 160 * (0.5f + 0.5f * std::sin(x * 0.003f)) - 60 * std::sin(x * 0.009f + 1) }); }
            Terreno(m, 1080, ConAlfa(Mescola(cielo, terra, 0.5f), 0.7f), ConAlfa(Mescola(cielo, Hex(0x0a0a2a), 0.4f), 0.8f));
        }
        // terreno e soffitto
        std::vector<Vector2> g, t;
        int i0 = (int)(camX / PASSO);
        for (int i = i0; i <= i0 + 1920 / (int)PASSO + 1 && i < NP; i++) { g.push_back({ i * PASSO - camX, suolo[i] }); t.push_back({ i * PASSO - camX, tetto[i] }); }
        Color scuro = Mescola(terra, Hex(0x0a0a1a), 0.6f);
        Terreno(g, 1080, terra, scuro);
        for (size_t k = 0; k + 1 < g.size(); k++) DrawLineEx(g[k], g[k + 1], 5, Mescola(terra, WHITE, 0.35f));
        bool tettoQui = false; for (auto& v : t) if (v.y > HUD + 2) tettoQui = true;
        if (tettoQui) { Terreno(t, HUD, Mescola(terra, Hex(0x0a0a1a), 0.3f), scuro); for (size_t k = 0; k + 1 < t.size(); k++) DrawLineEx(t[k], t[k + 1], 5, Mescola(terra, WHITE, 0.25f)); }
        // palazzi della citta'
        for (int i = i0; i <= i0 + 1920 / (int)PASSO + 1 && i < NP; i++) if (palazzo[i]) {
            float x = i * PASSO - camX, y = suolo[i];
            DrawRectangle((int)x, (int)y, (int)PASSO + 1, (int)(1080 - y), Mescola(Hex(0x5a6a8a), terra, 0.3f));
            for (float wy = y + 20; wy < 1060; wy += 36) if (Hash01((unsigned)(i * 13 + (int)wy)) > 0.35f) DrawRectangle((int)x + 10, (int)wy, 18, 18, Hex(0xffe14a, 220));
        }
        // oggetti
        for (auto& o : ogg) {
            float x = o.x - camX;
            if (x < -200 || x > 2120) continue;
            Rectangle r = Box(o);
            if (DisegnaGrafica(Elem("nemici", o.tipo), { x, r.y + r.height / 2 }, r.height, o.stato ? "attacco|corsa" : "fermo", tempo, false)) continue;
            switch (o.tipo) {
            case RAZZO: arcade::Sprite(tRazzo, x, o.y - 54, 0.7f); if (o.stato) Bagliore(x, o.y + 10, 40, Hex(0xffb04a, 220)); break;
            case DISCO: arcade::Sprite(tDisco0, x, o.y - 6, 0.85f); break;
            case METEORA: arcade::Sprite(tMeteora0, x + 10, o.y, 0.8f); break;
            case SERBATOIO: arcade::Sprite(tSerb, x, o.y - 40, 0.68f); break;
            case MISTERO: arcade::Sprite(tMist, x, o.y - 40, 0.68f, std::sin(tempo * 3) * 4); break;
            default: arcade::Sprite(tBase, x, o.y - 120, 0.78f); break;
            }
        }
        for (auto& c : colpi) {
            float x = c.x - camX;
            if (c.bomba) { DrawEllipse((int)x, (int)c.y, 12, 8, Hex(0x3a3a4a)); DrawCircle((int)x - 3, (int)c.y - 3, 3, Hex(0xffffff, 160)); }
            else LineaNeon({ x - 30, c.y }, { x + 10, c.y }, 4, Hex(0xffe14a));
        }
        if (!InMorte()) {
            if (!EroeProprio({ jx, jy }, 70, InFesta() ? "festa" : "fermo")) {
                Bagliore(jx - 110, jy + 4, 50, Hex(0x7ad8ff, 180));
                arcade::Sprite(tJet, jx, jy, 0.62f, Clamp(benzina <= 0 ? 20.0f : 0.0f, -20.0f, 20.0f));
            }
        }
    }
    void HudExtra() override {
        Scritta("BENZINA", 430, 26, 22, benzina < 20 && ((int)(tempo * 4)) % 2 ? Hex(0xff5a5a) : Hex(0x8affa0), -1);
        DrawRectangleRounded({ 430, 50, 240, 22 }, 0.5f, 6, Hex(0x1a2a1a));
        DrawRectangleRounded({ 430, 50, 240 * benzina / 100, 22 }, 0.5f, 6, benzina < 20 ? Hex(0xff5a3a) : Hex(0x5ad84a));
        for (int s = 0; s < NSEZ; s++) {
            Rectangle r{ 1250.0f + s * 58, 18, 52, 30 };
            DrawRectangleRounded(r, 0.3f, 4, s < sezione ? Hex(0x5a8a5a) : s == sezione ? Hex(0xffd23a) : Hex(0x2a2a4a));
            Scritta(std::to_string(s + 1), r.x + 26, r.y + 15, 20, s == sezione ? Hex(0x1a1a1a) : WHITE, 0);
        }
        Scritta(NOMI_SEZ[sezione], 1420, 68, 22, Hex(0xffd23a), 0);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tJet, x, y, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaIncursione() { return std::unique_ptr<GiocoArcade>(new Incursione()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaIncursione() { return sala::CreaIncursione(); }
}  // namespace arcade
