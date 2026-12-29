// ROVER DELLE DUNE LUNARI - un rover salta i crateri e spara in alto e in avanti (genere della pattuglia lunare, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Il rover Ciottolino corre sulle dune della luna Selenella con sei ruote molleggiate: salta i crateri, spacca i sassi
// col cannone davanti e abbatte con quello in alto i dischi che sganciano bombe (e le bombe aprono nuovi crateri!).
// Il percorso e' segnato da lettere: a ogni lettera si riparte da li', e all'ultima il livello e' finito.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { DISCO, PICCHIATORE, SASSO, MASSO, CINGOLATO, CRATERE, NTIPI };
const char* NOMI_N[NTIPI] = { "Disco bombardiere", "Picchiatore", "Sasso", "Masso", "Cingolato inseguitore", "Cratere" };
const char* COL_N[NTIPI] = { "#a85ad8", "#d85a5a", "#a89a8a", "#8a7a6a", "#6a7a5a", "#5a5068" };
const int PUNTI_N[NTIPI] = { 200, 300, 100, 300, 500, 80 };
constexpr float SUOLO = 900, LSEZ = 2600;

struct Ogg { int tipo; float x, y, vx = 0, vy = 0, t = 0, tiro = 2, w = 0; int vita = 1; bool via = false, saltato = false; };   // x nel mondo
struct Colpo { float x, y, vx, vy; int chi; bool via = false; float vita = 1; };   // chi: 0 avanti, 1 in alto, 2 bomba, 3 cingolato

class Rover : public Sala {
public:
    const char* Nome() const override { return "rover"; }
    std::string Titolo() const override { return "Rover delle Dune Lunari"; }
    std::string NomeEroe() const override { return "Ciottolino"; }
    const char* Missione() const override { return "Corri sulle dune di Selenella e raggiungi tutte le lettere del percorso!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra: piu' veloce.  Sinistra: piu' piano",
                 "Su / Z / X / B / clic destro: salta (i crateri, i sassi, i colpi del cingolato)",
                 "Spazio / A / clic: spara insieme in avanti e in alto",
                 "Le bombe dei dischi aprono nuovi crateri! A ogni lettera si riparte da li'" };
    }
    json GeneralePredefinito() const override {
        return { { "carrozzeria", "#e8eef5" }, { "cupola", "#5ad8ff" }, { "ruote", "#ffb03a" }, { "lento", 170 }, { "veloce", 430 }, { "salto", 600 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("carrozzeria", "Colore della carrozzeria"), Cn("cupola", "Colore della cupola"), Cn("ruote", "Colore delle ruote"),
                             N("lento", "Velocita' piu' bassa", 60, 400, 5), N("veloce", "Velocita' piu' alta", 150, 900, 5), N("salto", "Forza del salto", 300, 1200, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[8] = { "Le Dune d'Argento", "La Valle dei Crateri", "La Pianura dei Sassi", "Il Mare della Quiete",
                                "Le Colline Blu", "La Notte dei Dischi", "Il Canyon di Selenella", "La Base del Polo" };
        const char* cieli[8] = { "#0a0a2a", "#1a0a3a", "#0a1a3a", "#1a1a2a", "#0a2a3a", "#2a0a2a", "#1a0a1a", "#0a0a1a" };
        const char* dune[8] = { "#b8a8c8", "#a898b8", "#c8b89a", "#9aa8b8", "#8a9ac8", "#b89ab0", "#c89a7a", "#d8d8e8" };
        for (int k = 0; k < 8; k++)
            a.push_back({ { "nome", nomi[k] }, { "lettere", 4 + k / 2 }, { "crateri", std::max(300, 700 - 40 * k) }, { "sassi", std::max(350, 800 - 50 * k) },
                          { "dischi", std::max(1.5, 4.5 - 0.35 * k) }, { "picchiatori", k < 2 ? 0.0 : std::min(0.5, 0.1 + 0.05 * k) }, { "cingolati", k < 3 ? 0 : 1 + (k - 3) / 2 },
                          { "cielo", cieli[k] }, { "dune", dune[k] }, { "velocita", 1.0 + 0.04 * k }, { "bonus", 2000 + 800 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("lettere", "Lettere del percorso (tappe)", 1, 26, 1), N("crateri", "Pixel medi fra i crateri", 150, 3000, 10),
                             N("sassi", "Pixel medi fra i sassi", 150, 3000, 10), N("dischi", "Secondi fra i dischi", 0.5, 15, 0.1, "%.1f"),
                             N("picchiatori", "Parte di picchiatori (0..1)", 0, 1, 0.05, "%.2f"), N("cingolati", "Cingolati inseguitori per tappa", 0, 5, 1),
                             Cn("cielo", "Colore del cielo"), Cn("dune", "Colore delle dune") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici e ostacoli", true, "Dischi bombardieri, picchiatori, sassi, massi, il cingolato che insegue e i crateri.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 20000, 10) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ro_sparo", "Sparo" }, { "ro_salto", "Salto" }, { "ro_atterra", "Atterraggio" }, { "ro_scoppio", "Esplosione" },
                 { "ro_bomba", "Bomba che cade" }, { "ro_lettera", "Lettera raggiunta" }, { "ro_sasso", "Sasso spaccato" } };
    }
    void CreaSuoni() override {
        CreaSuono("ro_sparo", 0.1f, [](float t) { return 0.12f * Onda(1, (1400 - 6000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("ro_salto", 0.3f, [](float t) { return 0.12f * Onda(3, (300 + 900 * t) * t) * Inviluppo(t, 0, 0.3f, 1.3f); });
        CreaSuono("ro_atterra", 0.15f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.15f, 2.5f) + 0.08f * Onda(0, 90 * t) * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("ro_scoppio", 0.6f, [](float t) { return 0.34f * Rumore() * Inviluppo(t, 0, 0.6f, 1.8f) + 0.14f * Onda(0, (110 - 60 * t) * t) * Inviluppo(t, 0, 0.5f, 1.4f); });
        CreaSuono("ro_bomba", 0.6f, [](float t) { return 0.08f * Onda(0, (1600 - 1800 * t) * t) * Inviluppo(t, 0, 0.6f, 1.1f); });
        CreaSuono("ro_lettera", 0.7f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 7)); return 0.16f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.7f, 1.2f); });
        CreaSuono("ro_sasso", 0.25f, [](float t) { return 0.18f * Rumore() * Inviluppo(t, 0, 0.25f, 2.5f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Rover - Sulle dune", 150, 8, "A4:1 C5:1 E5:1 A5:1 G5:1 E5:1 C5:1 E5:1 F5:1 A5:1 C6:1 A5:1 G5:2 E5:2 D5:1 F5:1 A5:1 F5:1 E5:1 G#4:1 B4:1 E5:1 A4:4",
                    "A3:1 E3:1 C3:1 E3:1 F3:1 C3:1 E3:1 G#3:1", "A1:1 A2:1 A1:1 A2:1 F1:1 F2:1 E1:1 E2:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Rover - Allegro lunare", 160, 8, "C5:1 C5:1 G5:1 C5:1 A5:1 G5:1 E5:1 C5:1 D5:1 D5:1 A5:1 D5:1 B5:1 A5:1 F5:1 D5:1 E5:1 G5:1 C6:1 G5:1 F5:1 D5:1 B4:1 G4:1",
                    "C4:1 E4:1 A3:1 C4:1 D4:1 F4:1 G3:1 B3:1", "C2:1 C3:1 A1:1 A2:1 D2:1 D3:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Rover - Notte di Selenella", 120, 8, "E5:2 D5:1 B4:1 A4:2 B4:1 D5:1 E5:2 G5:2 F#5:1 E5:1 D5:2 B4:2 A4:1 B4:1 D5:1 E5:1 F#5:1 E5:1 D5:1 B4:1 E5:4",
                    "E3:2 D3:2 C3:2 B2:2 E3:2 D3:2 C3:2 B2:2", "E1:1 E2:1 D1:1 D2:1 C1:1 C2:1 B0:1 B1:1", "K..hS..hK.KhS..h"),
            Componi("Rover - Al polo", 172, 8, "D5:1 F5:1 A5:1 D6:1 A5:1 F5:1 D5:1 A4:1 Bb4:1 D5:1 F5:1 Bb5:1 A5:2 F5:2 G5:1 A5:1 Bb5:1 A5:1 G5:1 F5:1 E5:1 C#5:1 D5:4",
                    "D3:1 A2:1 D3:1 A2:1 Bb2:1 F2:1 A2:1 C#3:1", "D1:1 D2:1 D1:1 D2:1 Bb0:1 Bb1:1 A0:1 A1:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Ogg> ogg;
    std::vector<Colpo> colpi;
    std::vector<Vector2> crateri;   // x inizio, larghezza (nel mondo)
    float camX = 0, rx = 360, ry = SUOLO, rvy = 0, vel = 260, tSparo = 0, tDisco = 3, giroRuote = 0, rimbalzo = 0;
    bool aTerra = true;
    int lettera = 0, tappeTot = 4;
    float lunghezza = 0;
    Texture2D tBase{}, tScocca{}, tRuota{}, tNem[NTIPI][2]{};
    std::string firma;

    float Bozza(float x) const { return 10 * std::sin(x * 0.01f) + 6 * std::sin(x * 0.027f + 1); }
    float Suolo(float x) const { return SUOLO + Bozza(x); }
    bool NelCratere(float x) const { for (auto& c : crateri) if (x > c.x && x < c.x + c.y) return true; return false; }

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string ca = Esa(ColoreDi(Gen(), "carrozzeria", Hex(0xe8eef5))), cu = Esa(ColoreDi(Gen(), "cupola", Hex(0x5ad8ff))), ru = Esa(ColoreDi(Gen(), "ruote", Hex(0xffb03a)));
        std::string f = ca + cu + ru;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xa85ad8)));
        if (f == firma && tRuota.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xa85ad8))); };
        Libera(tScocca); tScocca = mezzi::Quadro(320, 192, mezzi::ROVER, { HexS(ca), HexS(ru), HexS(cu) }, 0, 6);
        Libera(tBase); tBase = mezzi::Quadro(256, 160, mezzi::CITTA, { Hex(0xb8bccc), Hex(0xffd88a), WHITE }, 20, 12);
        Libera(tRuota); tRuota = mezzi::Quadro(96, 96, mezzi::RUOTA, { HexS(ru) }, 0, 0);
        for (int fr = 0; fr < 2; fr++) {
            mezzi::Tinte t; t.corpo = HexS(C(DISCO)); t.ali = fr ? Hex(0xffd23a) : Hex(0x5af0ff); t.vetro = Hex(0xb8e8ff); Libera(tNem[DISCO][fr]); tNem[DISCO][fr] = mezzi::Quadro(192, 128, mezzi::DISCO, t, 20.0f * fr, 14);
            t.corpo = HexS(C(PICCHIATORE)); t.ali = Hex(0x4a4a5c); t.vetro = Hex(0xffd23a); Libera(tNem[PICCHIATORE][fr]); tNem[PICCHIATORE][fr] = mezzi::Quadro(128, 128, mezzi::CUNEO, t, 0, fr ? 34.0f : 24.0f);
            Libera(tNem[SASSO][fr]); tNem[SASSO][fr] = mezzi::Quadro(128, 96, mezzi::ROCCE, { HexS(C(SASSO)) }, 30, 12);
            Libera(tNem[MASSO][fr]); tNem[MASSO][fr] = Dipinto(160, 160, [&](K& c) {
                PosaMezzo(c, mezzi::ASTEROIDE, C(MASSO), "#000000", "#000000", 80, 84, 150, 20, 10, 12, 0.3f);
                if (fr) { Linea(c, 60, 50, 84, 92, 4, "rgba(20,16,20,0.85)"); Linea(c, 84, 92, 70, 130, 4, "rgba(20,16,20,0.85)"); Linea(c, 84, 92, 112, 104, 3, "rgba(20,16,20,0.8)"); }
            });
            t.corpo = HexS(C(CINGOLATO)); t.ali = Hex(0xffd23a); Libera(tNem[CINGOLATO][fr]); tNem[CINGOLATO][fr] = mezzi::Quadro(256, 160, mezzi::CARRO, t, 180, 8);
            Libera(tNem[CRATERE][fr]); tNem[CRATERE][fr] = Dipinto(8, 8, [&](K& c) { Rett(c, 0, 0, 8, 8, 0, C(CRATERE), false); });
        }
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 35);
        tappeTot = std::max(1, IntDi(Liv(), "lettere", 4));
        lunghezza = tappeTot * LSEZ;
        crateri.clear(); ogg.clear();
        float pc = NumDi(Liv(), "crateri", 700), ps = NumDi(Liv(), "sassi", 800);
        for (float x = 900; x < lunghezza - 200; x += pc * r.F(0.6f, 1.4f)) {
            float rel = std::fmod(x, LSEZ); if (rel < 300) continue;
            crateri.push_back({ x, r.F(70, 150) });
        }
        for (float x = 1200; x < lunghezza - 200; x += ps * r.F(0.6f, 1.4f)) {
            if (NelCratere(x) || NelCratere(x - 120) || NelCratere(x + 120)) continue;
            float rel = std::fmod(x, LSEZ); if (rel < 300) continue;
            Ogg o; o.tipo = r.P(0.3f) ? MASSO : SASSO; o.x = x; o.y = Suolo(x); o.vita = o.tipo == MASSO ? 3 : 1; ogg.push_back(o);
        }
        lettera = 0;
        camX = 0;
        Rinasci();
    }
    void Rinasci() override {
        camX = lettera * LSEZ;
        vel = 260; rx = 360; ry = Suolo(camX + rx); rvy = 0; aTerra = true;
        colpi.clear();
        for (auto& o : ogg) if (o.tipo == DISCO || o.tipo == PICCHIATORE || o.tipo == CINGOLATO) o.via = true;
        ogg.erase(std::remove_if(ogg.begin(), ogg.end(), [](const Ogg& o) { return o.via; }), ogg.end());
        // via i crateri delle bombe vicino al via
        crateri.erase(std::remove_if(crateri.begin(), crateri.end(), [&](const Vector2& c) { return c.x > camX && c.x < camX + 700; }), crateri.end());
        tDisco = 3;
        int nc = IntDi(Liv(), "cingolati", 0);
        for (int i = 0; i < nc; i++) { Ogg o; o.tipo = CINGOLATO; o.x = camX + 1200 + i * 900; o.y = Suolo(o.x); o.vita = 2; o.t = -6.0f - i * 6; o.tiro = 2; ogg.push_back(o); }
    }
    void StatoExtra(json& j) const override { j["lettera"] = lettera; }
    void RipristinaExtra(const json& j) override { lettera = j.value("lettera", 0); }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vv = Velocita();
        float lento = NumDi(Gen(), "lento", 170), veloce = NumDi(Gen(), "veloce", 430);
        // ---- velocita' e scorrimento ----
        float voluta = p.x > 0.3f ? veloce : p.x < -0.3f ? lento : (lento + veloce) * 0.45f;
        vel += Clamp(voluta - vel, -300 * dt, 300 * dt);
        float rxVoluto = 300 + (vel - lento) / std::max(1.0f, veloce - lento) * 260;
        rx += (rxVoluto - rx) * std::min(1.0f, dt * 1.5f);
        float dcam = vel * dt;
        camX += dcam;
        for (auto& q : part.v) q.p.x -= dcam;
        giroRuote += vel * dt / 22;
        // ---- salto ----
        float wx = camX + rx;
        if ((p.suP || p.bombaP || p.saltoP) && aTerra) { rvy = -NumDi(Gen(), "salto", 600); aTerra = false; Suona("ro_salto"); }
        if (!aTerra) {
            rvy += 1400 * dt; ry += rvy * dt;
            float g = Suolo(wx);
            if (ry >= g && rvy > 0) {
                if (NelCratere(wx - 50) && NelCratere(wx + 50)) { /* cade nel cratere */ }
                else { ry = g; rvy = 0; aTerra = true; rimbalzo = 1; Suona("ro_atterra"); }
            }
            if (ry > SUOLO + 140) { Schianto(); return; }
        } else {
            ry = Suolo(wx);
            // ruote nel cratere: dentro se il centro e' sopra il buco
            if (NelCratere(wx)) { aTerra = false; rvy = 60; }
        }
        rimbalzo = std::max(0.0f, rimbalzo - dt * 3);
        // ---- lettere ----
        int arrivata = (int)(wx / LSEZ);
        if (arrivata > lettera && arrivata <= tappeTot) {
            lettera = arrivata;
            Suona("ro_lettera");
            if (lettera >= tappeTot) { Completa(); return; }
            Scritta2(std::string("LETTERA ") + (char)('A' + lettera), { 960, 360 }, Hex(0xffe14a), 52, 1.4f);
            Punti(500, { rx, ry - 140 }, Hex(0xffe066), 30);
        }
        // ---- spari ----
        tSparo -= dt;
        int av = 0, al = 0; for (auto& c : colpi) { if (c.chi == 0) av++; if (c.chi == 1) al++; }
        if (p.fuocoP || (p.fuoco && tSparo <= 0)) {
            if (tSparo <= 0) {
                tSparo = 0.22f;
                if (av < 1) colpi.push_back({ wx + 110, ry - 70, vel + 900, 0, 0, false, 0.55f });
                if (al < 3) colpi.push_back({ wx - 60, ry - 150, vel, -1100, 1, false, 1.0f });
                Suona("ro_sparo");
            }
        }
        // ---- nemici ----
        tDisco -= dt;
        if (tDisco <= 0) {
            tDisco = NumDi(Liv(), "dischi", 4.5f) * caso.F(0.6f, 1.4f) / (0.85f + 0.3f * regista.sfida);
            Ogg o; o.tipo = caso.P(NumDi(Liv(), "picchiatori", 0)) ? PICCHIATORE : DISCO;
            o.x = camX + caso.F(1400, 2000); o.y = caso.F(260, 460); o.vx = vel + caso.F(-120, 80); o.tiro = caso.F(0.8f, 2); o.t = caso.F(0, 6);
            ogg.push_back(o);
        }
        for (auto& o : ogg) {
            if (o.via) continue;
            float sx = o.x - camX;
            float v = vv * NumDi(Elem("nemici", o.tipo), "velocita", 100) / 100.0f;
            o.t += dt;
            switch (o.tipo) {
            case DISCO:
                o.x += (vel + std::sin(o.t * 0.9f) * 160) * dt; o.y += std::cos(o.t * 1.7f) * 80 * dt;
                o.tiro -= dt;
                if (o.tiro <= 0 && sx > 200 && sx < 1700) { o.tiro = caso.F(1.4f, 2.6f) / v; colpi.push_back({ o.x, o.y + 30, vel * 0.9f, 160, 2, true, 4 }); Suona("ro_bomba"); }
                if (sx < -300 || o.t > 25) o.via = true;
                break;
            case PICCHIATORE:
                if (o.vy == 0 && sx < rx + 500 && sx > rx) { float dx = wx - o.x, dy = (ry - 60) - o.y, d = std::max(1.0f, std::hypot(dx, dy)); o.vx = vel + dx / d * 420 * v; o.vy = dy / d * 420 * v; }
                if (o.vy == 0) o.x += (vel - 60) * dt; else { o.x += o.vx * dt; o.y += o.vy * dt; }
                if (o.y > SUOLO + 40 || sx < -300) o.via = true;
                break;
            case CINGOLATO:
                if (o.t < 0) { o.x = camX - 300; break; }
                o.x += (vel + (sx < rx - 380 ? 60 : -20)) * dt; o.y = Suolo(o.x);
                o.tiro -= dt;
                if (o.tiro <= 0 && sx > 0) { o.tiro = caso.F(2.2f, 3.5f) / v; colpi.push_back({ o.x + 110, o.y - 60, vel + 380, 0, 3, true, 3 }); Suona("ro_sparo"); }
                break;
            default: break;
            }
            // urti
            if (o.tipo == SASSO || o.tipo == MASSO) {
                float h = o.tipo == MASSO ? 90.0f : 52.0f;
                if (std::fabs(o.x - wx) < (o.tipo == MASSO ? 120.0f : 100.0f) && ry > o.y - h + 6) { Schianto(); return; }
                if (!o.saltato && o.x < wx - 100) { o.saltato = true; if (!aTerra) Punti(80, { o.x - camX, o.y - 120 }, Hex(0xa8f0ff), 24); }
                if (sx < -300) o.via = true;
            } else if (o.tipo != CINGOLATO || o.t >= 0) {
                float r = o.tipo == CINGOLATO ? 90.0f : 60.0f;
                if (std::fabs(o.x - wx) < r + 60 && std::fabs(o.y - (ry - 60)) < r * 0.6f + 40) { Schianto(); return; }
            }
        }
        // ---- colpi ----
        for (auto& c : colpi) {
            if (c.via) continue;
            c.vita -= dt;
            c.x += c.vx * dt; c.y += c.vy * dt;
            if (c.chi == 2) c.vy += 420 * dt;
            if (c.vita <= 0 || c.y < HUD - 40) { c.via = true; continue; }
            if (c.chi == 2) {   // bomba: a terra apre un cratere
                if (c.y >= Suolo(c.x)) {
                    c.via = true;
                    part.Esplosione({ c.x - camX, Suolo(c.x) }, Hex(0xffb04a), 18, 260, 6, 0.6f); Suona("ro_scoppio");
                    if (std::fabs(c.x - wx) < 90 && aTerra) { Schianto(); return; }
                    if (c.x > wx + 260 || c.x < wx - 200) crateri.push_back({ c.x - 45, 90 });
                    continue;
                }
                if (std::fabs(c.x - wx) < 110 && std::fabs(c.y - (ry - 70)) < 60) { c.via = true; Schianto(); return; }
                continue;
            }
            if (c.chi == 3) { if (std::fabs(c.x - wx) < 120 && std::fabs(c.y - (ry - 60)) < 40) { c.via = true; Schianto(); return; } continue; }
            for (auto& o : ogg) {
                if (o.via || (o.tipo == CINGOLATO && o.t < 0)) continue;
                bool preso = false;
                if (o.tipo == SASSO || o.tipo == MASSO) preso = c.chi == 0 && std::fabs(c.x - o.x) < 60 && c.y > o.y - (o.tipo == MASSO ? 170 : 120);
                else if (o.tipo == CINGOLATO) preso = c.chi == 0 && std::fabs(c.x - o.x) < 110 && std::fabs(c.y - (o.y - 60)) < 70;
                else preso = std::fabs(c.x - o.x) < 80 && std::fabs(c.y - o.y) < 50;
                if (preso) {
                    c.via = true;
                    if (--o.vita > 0) { part.Esplosione({ c.x - camX, c.y }, Hex(0xffffff), 6, 160, 4, 0.3f); Suona("ro_sasso"); break; }
                    Colpisci(o); break;
                }
            }
            // bombe abbattute dal colpo in alto
            if (!c.via && c.chi == 1) for (auto& b : colpi) if (!b.via && b.chi == 2 && std::hypot(b.x - c.x, b.y - c.y) < 40) { b.via = true; c.via = true; Punti(50, { b.x - camX, b.y }, Hex(0xffe066), 22); break; }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.via; }), colpi.end());
        ogg.erase(std::remove_if(ogg.begin(), ogg.end(), [](const Ogg& o) { return o.via; }), ogg.end());
        crateri.erase(std::remove_if(crateri.begin(), crateri.end(), [&](const Vector2& c) { return c.x + c.y < camX - 400; }), crateri.end());
        regista.Osserva(dt, rx / 1920, ry / 1080, p.fuoco);
    }
    void Colpisci(Ogg& o) {
        o.via = true;
        Color col = ColoreDi(Elem("nemici", o.tipo), "colore", Hex(0xa85ad8));
        Vector2 q{ o.x - camX, o.tipo == SASSO || o.tipo == MASSO ? o.y - 40 : o.y };
        part.Esplosione(q, col, 22, 320, 7, 0.7f);
        part.Esplosione(q, Hex(0xffd23a), 10, 240, 5, 0.5f);
        Suona(o.tipo == SASSO || o.tipo == MASSO ? "ro_sasso" : "ro_scoppio");
        Punti(IntDi(Elem("nemici", o.tipo), "punti", PUNTI_N[o.tipo]), { q.x, q.y - 60 }, Hex(0xffe066), 28);
        regista.Bersaglio();
    }
    void Schianto() {
        part.Esplosione({ rx, ry - 60 }, Hex(0xffffff), 40, 600, 8, 1.0f);
        part.Esplosione({ rx, ry - 60 }, ColoreDi(Gen(), "ruote", Hex(0xffb03a)), 30, 400, 7, 1.0f);
        Suona("ro_scoppio");
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float wx = camX + rx;
        p.fuoco = true; p.fuocoP = ((int)(tGioco * 8)) % 2 == 0;
        p.x = 0;
        // crateri: salta al momento giusto
        float salto = NumDi(Gen(), "salto", 600);
        float volo = 2 * salto / 1400;
        for (auto& c : crateri) {
            float d = c.x - (wx + 60);
            if (d > -c.y && d < 60 && aTerra) {
                bool basta = vel * volo > c.y + 140;
                if (basta) p.suP = p.su = true; else p.x = 1;
            }
            if (d > 60 && d < 300 && vel * volo < c.y + 160) p.x = 1;
        }
        // sassi: si spaccano, i massi se sono vicini si saltano
        for (auto& o : ogg) {
            if (o.via) continue;
            float d = o.x - wx;
            if ((o.tipo == SASSO || o.tipo == MASSO) && d > 0 && d < 520) {
                if (o.tipo == MASSO && o.vita > 1) p.x = -1;
                if (d < 150 && aTerra) { bool liberoDopo = true; for (auto& c : crateri) if (c.x > o.x && c.x < o.x + 240) liberoDopo = false; if (liberoDopo) p.suP = p.su = true; }
            }
            if (o.tipo == PICCHIATORE && o.vy != 0 && std::fabs(o.x - wx) < 300) p.x = o.x > wx ? -1.0f : 1.0f;
        }
        // bombe e colpi del cingolato
        for (auto& c : colpi) {
            if (c.chi == 2) { float tt = (Suolo(c.x) - c.y) / std::max(100.0f, c.vy + 200); float dove = c.x + (c.vx - vel) * tt; if (std::fabs(dove - wx) < 160 && tt < 1.2f) p.x = dove > wx ? -1.0f : 1.0f; }
            if (c.chi == 3 && c.x < wx && wx - c.x < 260 && aTerra) p.suP = p.su = true;
        }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x0a0a2a)), duna = ColoreDi(Liv(), "dune", Hex(0xb8a8c8));
        if (!SfondoProprio()) {
            Nebulosa(cielo, Mescola(cielo, duna, 0.3f), ConAlfa(Mescola(cielo, duna, 0.5f), 0.55f), camX * 0.02f, tempo);
            // il pianeta grande nel cielo
            float gx = 1450 - std::fmod(camX * 0.01f, 400);
            Pianeta(gx, 280, 135, Hex(0x4a86d8), 0, 12 + livello);
            // montagne lontane e cupole della base
            for (int strato = 0; strato < 2; strato++) {
                float par = strato ? 0.35f : 0.15f;
                std::vector<Vector2> m;
                for (int i = 0; i <= 1920; i += 24) { float x = camX * par + i; m.push_back({ (float)i, (strato ? 760.0f : 640.0f) - (strato ? 110 : 180) * (0.5f + 0.5f * std::sin(x * 0.004f + strato)) - 40 * std::fabs(std::sin(x * 0.013f)) }); }
                Color c = Mescola(cielo, duna, strato ? 0.55f : 0.35f);
                Terreno(m, 1080, c, Mescola(c, BLACK, 0.35f), materia::CEMENTO, camX * par, strato ? 1.1f : 0.8f);
                if (strato == 1) for (int k = 0; k < 4; k++) {
                    float x = Avvolgi(k * 700 - camX * par, 2800) - 200;
                    arcade::Sprite(tBase, x, 720, 0.9f, 0, Mescola(WHITE, c, 0.25f));
                    DrawCircleSector({ x, 762 }, 118, 180, 360, 40, ConAlfa(Hex(0x8ad8ff), 0.12f)); DrawRing({ x, 762 }, 115, 119, 180, 360, 40, ConAlfa(Hex(0xd8f0ff), 0.45f)); DrawRing({ x - 6, 762 }, 98, 108, 215, 250, 16, ConAlfa(WHITE, 0.22f));
                }
            }
        }
        // il suolo con i crateri
        std::vector<Vector2> g;
        for (int i = -24; i <= 1944; i += 24) g.push_back({ (float)i, Suolo(camX + i) });
        Terreno(g, 1080, duna, Mescola(duna, BLACK, 0.5f), materia::TERRA, camX, 1.1f);
        for (int i = 0; i < 26; i++) {      // crateri piccoli e sassi sparsi sul davanti
            float x = Avvolgi(Hash01(i * 3) * 2400 - camX, 2400) - 200, y = SUOLO + 50 + 120 * Hash01(i * 3 + 1), w = 26 + 34 * Hash01(i * 3 + 2);
            if (i % 3) { DrawEllipse((int)x, (int)y, w, w * 0.26f, ConAlfa(Mescola(duna, WHITE, 0.45f), 0.55f)); DrawEllipse((int)x + 2, (int)y + 3, w * 0.90f, w * 0.20f, Mescola(duna, BLACK, 0.55f)); DrawEllipse((int)x + 5, (int)y + 6, w * 0.66f, w * 0.11f, Mescola(duna, BLACK, 0.35f)); }
            else { OmbraATerra(x + 10, y + 8, w * 0.9f, 9, 0.6f); arcade::Sprite(tNem[SASSO][1], x, y - 6, w / 100, 0, Mescola(WHITE, duna, 0.5f), i % 2); }
        }
        Color cc = ColoreDi(Elem("nemici", CRATERE), "colore", Hex(0x5a5068));
        for (auto& c : crateri) {
            float x = c.x - camX; if (x > 1960 || x + c.y < -40) continue;
            float yl = Suolo(c.x), yr = Suolo(c.x + c.y); Color fo = Mescola(cc, WHITE, 0.25f), bu = Mescola(cielo, BLACK, 0.6f);
            // il buco: la parete di fondo di roccia, che si perde nel buio, e il labbro sbrecciato
            rlSetTexture(materia::Di(materia::ROCCIA).id); rlBegin(RL_QUADS); rlNormal3f(0, 0, 1); const int N = 14; auto P = [&](float px, float py, Color k) { rlColor4ub(k.r, k.g, k.b, 255); rlTexCoord2f((px + camX) / 360, py / 360); rlVertex2f(px, py); };
            for (int k = 0; k < N; k++) { float u = k / (float)N, w = (k + 1) / (float)N, a = x + c.y * u, b = x + c.y * w, ya = yl + (yr - yl) * u - 7, yb = yl + (yr - yl) * w - 7, da = 1 - std::fabs(2 * u - 1), db = 1 - std::fabs(2 * w - 1); Color ka = Mescola(fo, bu, 0.45f * (1 - da)), kb = Mescola(fo, bu, 0.45f * (1 - db)); P(a, ya, ka); P(a, 1080, bu); P(b, 1080, bu); P(b, yb, kb); }
            rlEnd(); rlSetTexture(0); DrawRectangleGradientV((int)x, (int)yl + 60, (int)c.y, 1080 - (int)yl - 60, ConAlfa(bu, 0), bu);
            DrawRectangleGradientH((int)x, (int)yl - 4, 26, 1084 - (int)yl, ConAlfa(BLACK, 0.6f), ConAlfa(BLACK, 0)); DrawRectangleGradientH((int)(x + c.y) - 14, (int)yr - 4, 14, 1084 - (int)yr, ConAlfa(WHITE, 0), ConAlfa(Mescola(duna, WHITE, 0.4f), 0.35f));
            for (int s = 0; s < 2; s++) arcade::Sprite(tNem[SASSO][1], s ? x + c.y + 12 : x - 12, (s ? yr : yl) - 6, 0.34f, 0, Mescola(WHITE, duna, 0.55f), s);
        }
        // ostacoli e nemici
        for (auto& o : ogg) {
            float x = o.x - camX; if (x < -260 || x > 2180) continue;
            int fr = ((int)(tempo * 6)) % 2;
            if (DisegnaGrafica(Elem("nemici", o.tipo), { x, o.y - 40 }, o.tipo == CINGOLATO ? 150 : 90, "corsa|fermo", tempo, false)) continue;
            switch (o.tipo) {
            case SASSO: arcade::Sprite(tNem[SASSO][0], x, o.y - 32, 0.66f); break;
            case MASSO: arcade::Sprite(tNem[MASSO][o.vita < 3 ? 1 : 0], x, o.y - 56, 0.8f); break;
            case DISCO: arcade::Sprite(tNem[DISCO][fr], x, o.y, 0.62f); break;
            case PICCHIATORE: Scarico(x + 34, o.y, 0, 44, 9, tempo, Hex(0xffa860)); arcade::Sprite(tNem[PICCHIATORE][fr], x, o.y, 0.62f, o.vy != 0 ? std::atan2(o.vy, o.vx - vel) * RAD2DEG : 180, WHITE); break;
            case CINGOLATO: if (o.t >= 0) arcade::Sprite(tNem[CINGOLATO][fr], x, o.y - 56, 0.72f); break;
            }
        }
        for (auto& c : colpi) {
            float x = c.x - camX;
            if (c.chi == 2) { Bagliore(x, c.y, 24, Hex(0xff5a3a, 160)); cose::Disegna(cose::PIETRA, { x, c.y }, 34, tempo * 300, Hex(0xd8a890)); }
            else if (c.chi == 3) { Bagliore(x, c.y, 22, Hex(0xff8a3a, 200)); DrawCircleV({ x, c.y }, 8, Hex(0xffe0c0)); }
            else if (c.chi == 0) LineaNeon({ x - 30, c.y }, { x + 6, c.y }, 5, Hex(0xffe14a));
            else LineaNeon({ x, c.y + 24 }, { x, c.y }, 5, Hex(0x8af8ff));
        }
        // il rover
        if (!InMorte()) {
            if (!EroeProprio({ rx, ry - 60 }, 120, InFesta() ? "festa" : "corsa")) {
                float molla = std::sin(tempo * 18) * 2 * (aTerra ? 1 : 0) + rimbalzo * 8;
                float incl = aTerra ? (Suolo(camX + rx + 60) - Suolo(camX + rx - 60)) / 120 * RAD2DEG : Clamp(rvy * 0.02f, -10.0f, 10.0f);
                OmbraATerra(rx + 6, ry - 2, aTerra ? 130 : 100, 14, aTerra ? 0.65f : 0.35f); arcade::Sprite(tScocca, rx, ry - 96 + molla, 0.70f, incl);
                if (aTerra) for (int k = 0; k < 9; k++) { float u = std::fmod(tempo * 1.8f + k * 0.111f, 1.0f); Bagliore(rx - 96 - 120 * u - 20 * Hash01(k), ry - 8 - 40 * u * Hash01(k + 9), 12 + 26 * u, ConAlfa(Mescola(duna, WHITE, 0.3f), 0.30f * (1 - u))); }
                for (int i = 0; i < 3; i++) {
                    float ox = -70 + i * 70;
                    float gy = aTerra ? Suolo(camX + rx + ox) : ry;
                    float wy = std::min(gy - 20, ry - 20 + (aTerra ? 0 : 8));
                    materia::Asta({ rx + ox * 0.8f, ry - 66 + molla }, { rx + ox, wy }, 9, Hex(0x8a8e9a));
                    arcade::Sprite(tRuota, rx + ox, wy, 0.52f, giroRuote * RAD2DEG);
                }
            }
        }
    }
    void HudExtra() override {
        Scritta("PERCORSO", 430, 26, 22, Hex(0xffd23a), -1);
        float wx = camX + rx;
        float f = Clamp(wx / std::max(1.0f, lunghezza), 0.0f, 1.0f);
        DrawRectangleRounded({ 430, 50, 260, 18 }, 0.5f, 6, Hex(0x2a2a3a));
        DrawRectangleRounded({ 430, 50, 260 * f, 18 }, 0.5f, 6, Hex(0xffb03a));
        for (int i = 0; i <= tappeTot; i++) { float x = 430 + 260.0f * i / tappeTot; Scritta(std::string(1, (char)('A' + i)), x, 78, 16, i <= lettera ? Hex(0xffe14a) : Hex(0x8a8aa8), 0); }
        Scritta(std::to_string((int)vel) + " km/h", 1260, 46, 24, Hex(0x8af8ff), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tScocca, x, y, 0.16f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaRover() { return std::unique_ptr<GiocoArcade>(new Rover()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaRover() { return sala::CreaRover(); }
}  // namespace arcade
