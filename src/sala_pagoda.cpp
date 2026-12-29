// LA PAGODA DEI CINQUE PIANI - arti marziali a scorrimento, con un capo per ogni piano (genere del maestro di
// kung fu, 1984). Gioco originale di Mario Petramale - Elvantis.
//
// Mei, giovane maestra di arti marziali, sale i cinque piani della Pagoda delle Nebbie per liberare il suo
// maestro. In ogni piano arrivano gli scagnozzi che la afferrano (si scuotono via premendo sinistra e destra),
// i lanciatori di coltelli (alti: abbassati, bassi: salta), i folletti saltellanti (si battono da accovacciati) e
// i vasi che cadono dal soffitto con dentro serpenti e draghetti. In fondo a ogni piano aspetta il capo: il
// Bastonatore, il Gigante, il Mago delle falene, lo Spadaccino e il Maestro Ombra.
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { SCAGNOZZO, COLTELLI, FOLLETTO, SERPENTE, DRAGHETTO, BASTONE, GIGANTE, MAGO, SPADA, OMBRA, NTIPI };
const char* NOMI_N[NTIPI] = { "Scagnozzo (afferra)", "Lanciatore di coltelli", "Folletto saltellante", "Serpente del vaso", "Draghetto del vaso",
                              "Il Bastonatore (capo del 1o piano)", "Il Gigante (2o piano)", "Il Mago delle falene (3o piano)", "Lo Spadaccino (4o piano)", "Il Maestro Ombra (5o piano)" };
const char* COL_N[NTIPI] = { "#7a4ab8", "#3a3a4a", "#e8c82a", "#5ab83a", "#e8543a", "#c8541a", "#5a6a3a", "#4a3ad8", "#2a6a8a", "#1a1a24" };
const int PUNTI_N[NTIPI] = { 100, 300, 200, 150, 250, 2000, 3000, 4000, 5000, 8000 };
constexpr float SUOLO = 920, LPIANO = 4200;
constexpr int CAPO0 = BASTONE;

struct Nem { int tipo; float x, y, vx, vy; int hp; float t, carica, stordito; bool vivo, tiene, basso; int dir; };
struct Lama { float x; bool alta; float vx; bool viva; };
struct Vaso { float x, y, vy; int dentro; bool vivo; };

class Pagoda : public Sala {
public:
    const char* Nome() const override { return "pagoda"; }
    std::string Titolo() const override { return "La Pagoda dei Cinque Piani"; }
    std::string NomeEroe() const override { return "Mei"; }
    const char* Missione() const override { return "Sali i cinque piani della pagoda e batti i cinque capi!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Sinistra e destra: cammina  -  Su: salta  -  Giu': abbassati",
                 "Spazio / clic: pugno  -  Z / clic destro: calcio (da accovacciata colpisce in basso)",
                 "Se ti afferrano, premi sinistra e destra per liberarti",
                 "Coltelli alti: abbassati. Coltelli bassi: salta. I folletti si battono da accovacciati" };
    }
    json GeneralePredefinito() const override {
        return { { "kimono", "#f8f4ea" }, { "cintura", "#1a1a1a" }, { "capelli", "#2a1a1a" }, { "energia", 100 }, { "tempo", 90 }, { "forza", 1 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("kimono", "Colore del kimono"), Cn("cintura", "Cintura"), Cn("capelli", "Capelli di Mei"),
                             N("energia", "Energia di Mei", 20, 500, 5), N("tempo", "Secondi per ogni piano", 20, 600, 5), N("forza", "Forza dei colpi (x)", 0.5, 5, 0.1, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Primo piano: la sala dei bastoni", "Secondo piano: la sala del gigante", "Terzo piano: la sala delle falene", "Quarto piano: la sala delle spade",
                                 "Quinto piano: il Maestro Ombra", "La seconda pagoda: i bastoni", "La seconda pagoda: il gigante", "La seconda pagoda: le falene", "La seconda pagoda: le spade", "La cima della pagoda" };
        const char* muri[5] = { "#8a2a1a", "#6a3a1a", "#3a2a5a", "#1a3a4a", "#2a1a2a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "capo", CAPO0 + k % 5 }, { "velocita", 1.0 + 0.07 * k }, { "nemici", std::min(1.0, 0.45 + 0.06 * k) },
                          { "coltelli", k >= 1 }, { "folletti", k >= 2 }, { "vasi", k >= 1 }, { "muro", muri[k % 5] }, { "forzaCapo", 1.0 + 0.15 * k }, { "bonus", 2000 + 700 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("capo", "Capo del piano (5..9)", 5, 9, 1), N("velocita", "Velocita' dei nemici (x)", 0.3, 3, 0.05, "%.2f"), N("nemici", "Quanti nemici (0..1)", 0, 1, 0.05, "%.2f"),
                             N("coltelli", "Lanciatori di coltelli (0/1)", 0, 1, 1), N("folletti", "Folletti (0/1)", 0, 1, 1), N("vasi", "Vasi dal soffitto (0/1)", 0, 1, 1),
                             Cn("muro", "Colore delle pareti"), N("forzaCapo", "Forza del capo (x)", 0.3, 5, 0.05, "%.2f") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici e capi", true, "Gli scagnozzi della pagoda e i cinque capi dei piani.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 20000, 50) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "pg_pugno", "Pugno" }, { "pg_calcio", "Calcio" }, { "pg_colpito", "Nemico colpito" }, { "pg_ahi", "Mei colpita" }, { "pg_lama", "Coltello lanciato" },
                 { "pg_vaso", "Vaso rotto" }, { "pg_libera", "Mei si libera" }, { "pg_capo", "Arriva il capo" }, { "pg_gong", "Gong del piano" }, { "pg_salto", "Salto" } };
    }
    void CreaSuoni() override {
        CreaSuono("pg_pugno", 0.12f, [](float t) { return 0.14f * Rumore() * Inviluppo(t, 0, 0.12f, 3) + 0.08f * Onda(0, 160 * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("pg_calcio", 0.16f, [](float t) { return 0.16f * Rumore() * Inviluppo(t, 0, 0.16f, 2.5f) * (0.5f + 0.5f * std::sin(t * 300)); });
        CreaSuono("pg_colpito", 0.2f, [](float t) { return 0.18f * Rumore() * Inviluppo(t, 0, 0.2f, 3) + 0.1f * Onda(0, (220 - 300 * t) * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("pg_ahi", 0.3f, [](float t) { return 0.12f * Onda(1, (700 - 500 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("pg_lama", 0.25f, [](float t) { return 0.08f * Onda(2, (1800 - 1000 * t) * t) * Inviluppo(t, 0, 0.25f, 1.5f); });
        CreaSuono("pg_vaso", 0.4f, [](float t) { return 0.25f * Rumore() * Inviluppo(t, 0, 0.4f, 2.5f) * (0.6f + 0.4f * std::sin(t * 400)); });
        CreaSuono("pg_libera", 0.3f, [](float t) { return 0.12f * Onda(3, (400 + 800 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("pg_capo", 1.0f, [](float t) { return 0.16f * (Onda(0, 98 * t) + Onda(1, 147 * t)) * Inviluppo(t, 0, 1.0f, 1.2f); });
        CreaSuono("pg_gong", 1.6f, [](float t) { return 0.2f * (Onda(0, 180 * t) * 0.6f + Onda(0, 271 * t) * 0.4f + Onda(0, 397 * t) * 0.2f) * Inviluppo(t, 0, 1.6f, 0.8f); });
        CreaSuono("pg_salto", 0.15f, [](float t) { return 0.08f * Onda(3, (300 + 600 * t) * t) * Inviluppo(t, 0, 0.15f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Mei - La pagoda delle nebbie", 128, 8, "A4:1 C5:1 D5:1 E5:2 G5:1 E5:1 D5:2 C5:1 A4:1 G4:2 A4:2 C5:1 D5:1 E5:1 G5:1 A5:2 G5:1 E5:1 D5:1 C5:1 A4:4",
                    "A2:2 G2:2 F2:2 E2:2 A2:2 C3:2 D3:2 E2:2", "A0:1 E1:1 G0:1 D1:1 F0:1 C1:1 E0:1 B0:1", "K.hSK.hSK.hSKKSS", 3, 1),
            Componi("Mei - Pugni e calci", 160, 8, "E5:1 E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 E5:1 A4:2 C5:2 D5:1 E5:1 G5:1 A5:1 C6:1 A5:1 G5:1 E5:1 A5:4",
                    "A2:2 A2:2 G2:2 E2:2 A2:2 A2:2 D3:2 E2:2", "A0:1 A1:1 A0:1 A1:1 G0:1 G1:1 E0:1 E1:1", "KhShKhShKhShKhSS", 3, 1),
            Componi("Mei - Il capo del piano", 112, 8, "D5:2 F5:1 A5:1 G#5:2 F5:1 D5:1 E5:2 C#5:2 D5:1 A4:1 F4:1 A4:1 G#4:2 E4:2 D4:4",
                    "D3:2 Bb2:2 E2:2 A2:2 D3:2 Bb2:2 E2:2 A2:2", "D1:1 A0:1 Bb0:1 F1:1 E0:1 B0:1 A0:1 E1:1", "K.KSK.hSK.KSKKSS"),
            Componi("Mei - Il maestro e' libero", 120, 8, "C5:1 D5:1 E5:1 G5:2 A5:1 G5:1 E5:2 D5:1 C5:1 A4:2 C5:2 D5:1 E5:1 G5:1 A5:1 C6:2 A5:1 G5:1 C6:4",
                    "C3:2 A2:2 F2:2 G2:2 C3:2 A2:2 F2:2 G2:2", "C1:1 G0:1 A0:1 E1:1 F0:1 C1:1 G0:1 D1:1", "K.hSK.hSK.hSKKSS"),
        };
    }

    // ---------------- stato ----------------
    std::vector<Nem> nem;
    std::vector<Lama> lame;
    std::vector<Vaso> vasi;
    float x = 200, y = SUOLO, vy = 0, energia = 100, tPiano = 90, tAtt = 0, tGen = 1, tProssimoVaso = 6, tColpita = 0, camX = 0, tPasso = 0;
    int dir = 1, guarda = 1, att = 0, scosse = 0, ultimoLato = 0;
    bool giu = false, capoArrivato = false, capoVinto = false;
    Texture2D tMei[10]{}, tNem[NTIPI][4]{}, tLama{}, tVaso{}, tFalena{}, tLanterna{};
    std::string firma;
    enum { M_FERMO, M_CORSA1, M_CORSA2, M_SALTO, M_PUGNO, M_CALCIO, M_GIU, M_CALCIOBASSO, M_COLPITA, M_FESTA };

    // ---------------- grafica ----------------
    Persona PMei() const {
        Persona p;
        p.maglia = Esa(ColoreDi(Gen(), "kimono", Hex(0xf8f4ea))); p.pantaloni = p.maglia; p.cintura = Esa(ColoreDi(Gen(), "cintura", Hex(0x1a1a1a)));
        p.capelli = Esa(ColoreDi(Gen(), "capelli", Hex(0x2a1a1a))); p.stileCapelli = 1; p.scarpe = "#2a2a2a"; p.ciglia = true; p.cappello = "fascia"; p.coloreCappello = "#e83a2a";
        return p;
    }
    Persona PNem(int k) const {
        Persona p;
        std::string c = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a4ab8)));
        p.maglia = c; p.pantaloni = sh(c, -0.3f); p.scarpe = "#1a1a1a"; p.capelli = "#1a1a1a";
        switch (k) {
        case SCAGNOZZO: p.stileCapelli = 4; p.cintura = "#e8c82a"; break;
        case COLTELLI: p.cappello = "bandana"; p.coloreCappello = "#e83a2a"; p.oggetto = "coltello"; break;
        case FOLLETTO: p.cappello = "gnomo"; p.coloreCappello = "#3ab86a"; p.grosso = 0.8f; break;
        case BASTONE: p.oggetto = "bastone"; p.baffi = true; p.grosso = 1.3f; p.cappello = "fascia"; p.coloreCappello = "#1a1a1a"; break;
        case GIGANTE: p.grosso = 1.7f; p.stileCapelli = 4; p.braccia_nude = true; p.pelle = "#c88a5a"; break;
        case MAGO: p.cappello = "mago"; p.coloreCappello = c; p.oggetto = "ampolla"; p.baffi = true; p.capelli = "#e8e8e8"; break;
        case SPADA: p.oggetto = "spada"; p.cappello = "elmetto"; p.coloreCappello = "#8a8a9a"; p.grosso = 1.2f; break;
        default: p.cappello = "cappuccio"; p.coloreCappello = c; p.oggetto = "lancia"; p.grosso = 1.3f; p.occhi = "#e83a2a"; break;
        }
        return p;
    }
    static void GambaCalcio(K& c, const Persona& p, bool basso) {
        float ay = basso ? 222 : 196;
        Arto(c, 142, ay, basso ? 236 : 232, basso ? 236 : 150, 20 * p.grosso, sh(p.pantaloni, -0.05f));
        Ovale(c, basso ? 244 : 240, basso ? 236 : 146, 16, 10, p.scarpe);
    }
    void PreparaGrafica() override {
        Persona m = PMei();
        std::string f = m.maglia + m.cintura + m.capelli;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff)));
        if (f == firma && tLanterna.id) return;
        firma = f;
        for (int i = 0; i < 10; i++) {
            Libera(tMei[i]);
            tMei[i] = Dipinto(256, 256, [&](K& c) {
                switch (i) {
                case M_FERMO: DipingiPersona(c, m, 0, 0); break;
                case M_CORSA1: DipingiPersona(c, m, 1, 0.1f); break;
                case M_CORSA2: DipingiPersona(c, m, 1, 0.6f); break;
                case M_SALTO: DipingiPersona(c, m, 2, 0.5f); break;
                case M_PUGNO: DipingiPersona(c, m, 6, 0.6f); break;
                case M_CALCIO: DipingiPersona(c, m, 0, 0); GambaCalcio(c, m, false); break;
                case M_GIU: DipingiPersona(c, m, 7, 0); break;
                case M_CALCIOBASSO: DipingiPersona(c, m, 7, 0); GambaCalcio(c, m, true); break;
                case M_COLPITA: DipingiPersona(c, m, 3, 0.5f); break;
                default: DipingiPersona(c, m, 4, 0.5f); break;
                }
            });
        }
        for (int k = 0; k < NTIPI; k++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x7a4ab8)));
            for (int i = 0; i < 4; i++) {
                Libera(tNem[k][i]);
                if (k == SERPENTE) tNem[k][i] = Dipinto(256, 128, [&](K& c) {
                    c.beginPath(); for (int j = 0; j <= 16; j++) { float xx = 20 + j * 12.0f, yy = 96 + std::sin(j * 0.8f + i * 1.5f) * 12; if (j == 0) c.moveTo(xx, yy); else c.lineTo(xx, yy); }
                    c.strokeStyle(V("#1a1a1a")); c.lineWidth(26); c.stroke(); c.strokeStyle(V(col)); c.lineWidth(18); c.stroke();
                    Ovale(c, 226, 92, 24, 16, col); Occhi(c, 232, 86, 0, 5, 0.3f, 0, "#e8c82a"); Linea(c, 248, 96, 254, 100 + (i % 2) * 6, 2, "#d8342a");
                });
                else if (k == DRAGHETTO) tNem[k][i] = Dipinto(256, 192, [&](K& c) {
                    Curva(c, 70, 140, 30, 150, 20, 110, 14, col);
                    Ovale(c, 120, 140, 50, 34, col); Ovale(c, 128, 150, 30, 18, "#f8e0a0", 0, false);
                    Poli(c, { 110, 110, 90, 60 - i * 6.0f, 140, 104 }, sh(col, 0.2f));
                    Arto(c, 100, 166, 96, 186, 10, col); Arto(c, 140, 166, 146, 186, 10, col);
                    Tondo(c, 180, 112, 30, col); Ovale(c, 206, 120, 18, 12, col); Occhi(c, 186, 104, 0, 7, 0.3f, 0, "#2a1a0a");
                    Poli(c, { 168, 84, 162, 62, 178, 82 }, "#f8e0a0"); Poli(c, { 184, 82, 186, 60, 194, 82 }, "#f8e0a0");
                    if (i >= 2) { c.glow(16, "#ffa03a"); Poli(c, { 222, 116, 256, 100, 250, 120, 256, 140 }, "#ffd04a"); c.noGlow(); }
                });
                else {
                    Persona p = PNem(k);
                    tNem[k][i] = Dipinto(256, 256, [&](K& c) {
                        if (i == 0) DipingiPersona(c, p, 1, 0.1f);
                        else if (i == 1) DipingiPersona(c, p, 1, 0.6f);
                        else if (i == 2) DipingiPersona(c, p, 6, 0.6f);
                        else DipingiPersona(c, p, 3, 0.5f);
                    });
                }
            }
        }
        Libera(tLama); tLama = Dipinto(128, 32, [&](K& c) { Poli(c, { 4, 16, 70, 8, 70, 24 }, "#d8dce8"); Rett(c, 70, 10, 50, 12, 4, "#6a3a1a"); });
        Libera(tVaso); tVaso = Dipinto(128, 160, [&](K& c) {
            Ovale(c, 64, 96, 48, 56, "#3a6ab8"); Rett(c, 40, 20, 48, 26, 6, "#3a6ab8"); Rett(c, 34, 14, 60, 12, 6, "#e8e0d0");
            Curva(c, 30, 90, 64, 70, 98, 90, 6, "#ffffff"); Curva(c, 30, 116, 64, 136, 98, 116, 6, "#ffffff"); Lucido(c, 44, 80, 8, 18);
        });
        Libera(tFalena); tFalena = Dipinto(96, 64, [&](K& c) { Ovale(c, 28, 30, 24, 18, "#c8a0f0"); Ovale(c, 68, 30, 24, 18, "#c8a0f0"); Ovale(c, 48, 34, 8, 20, "#4a3a6a"); c.glow(10, "#e0c0ff"); Tondo(c, 48, 20, 4, "#ffffff", false); c.noGlow(); });
        Libera(tLanterna); tLanterna = Dipinto(96, 160, [&](K& c) { Linea(c, 48, 0, 48, 30, 3, "#2a2a2a"); Ovale(c, 48, 86, 38, 52, "#e83a2a"); for (int i = 0; i < 3; i++) Curva(c, 14, 70 + i * 16.0f, 48, 78 + i * 16.0f, 82, 70 + i * 16.0f, 2, "#a82a1a"); Rett(c, 30, 30, 36, 10, 3, "#e8c82a"); Rett(c, 30, 134, 36, 10, 3, "#e8c82a"); Linea(c, 48, 144, 48, 158, 4, "#e8c82a"); });
    }

    // ---------------- livello ----------------
    void IniziaLivello() override { Rinasci(); }
    void Rinasci() override {
        dir = (livello % 2 == 0) ? 1 : -1;
        x = dir > 0 ? 200 : LPIANO - 200; y = SUOLO; vy = 0; guarda = dir;
        energia = NumDi(Gen(), "energia", 100); tPiano = NumDi(Gen(), "tempo", 90);
        nem.clear(); lame.clear(); vasi.clear();
        tGen = 1.5f; tProssimoVaso = 6; tAtt = 0; att = 0; scosse = 0; tColpita = 0; capoArrivato = false; capoVinto = false; giu = false;
        camX = Clamp(x - 960, 0.0f, LPIANO - 1920);
    }
    float Vn(int k) const { return Velocita() * NumDi(Elem("nemici", k), "velocita", 100) / 100.0f; }
    int Capo() const { return Clamp(IntDi(Liv(), "capo", BASTONE), (int)BASTONE, (int)OMBRA); }
    float Fine() const { return dir > 0 ? LPIANO - 260 : 260; }
    bool Tenuta() const { for (auto& n : nem) if (n.vivo && n.tiene) return true; return false; }
    void Danno(float d, const char* chi) {
        if (tColpita > 0) return;
        energia -= d; tColpita = 0.6f; Suona("pg_ahi"); Scuoti(0.15f);
        (void)chi;
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        tPiano -= dt; tColpita = std::max(0.0f, tColpita - dt);
        bool presa = Tenuta();
        // ---- comandi ----
        float mv = (p.dx ? 1.0f : 0) - (p.sx ? 1.0f : 0);
        if (std::fabs(p.x) > 0.3f) mv = p.x > 0 ? 1.0f : -1.0f;
        if (p.clic && std::fabs(p.mouse.x - (x - camX)) > 60 && !p.clicP) mv = p.mouse.x > x - camX ? 1.0f : -1.0f;
        bool aTerra = y >= SUOLO - 0.5f;
        giu = (p.giu || (p.clic && p.mouse.y > SUOLO - 60)) && aTerra;
        if (presa) {   // si scuote per liberarsi
            int lato = p.sxP ? -1 : p.dxP ? 1 : 0;
            if (lato && lato != ultimoLato) { scosse++; ultimoLato = lato; }
            energia -= 9 * dt;
            if (scosse >= 6) { for (auto& n : nem) if (n.tiene) { n.tiene = false; n.stordito = 0.8f; n.vx = (n.x < x ? -1 : 1) * 500; } scosse = 0; Suona("pg_libera"); Scritta2("LIBERA!", { x - camX, SUOLO - 260 }, Hex(0x8affa0), 30, 0.8f); }
            mv = 0;
        } else scosse = 0;
        if (mv != 0 && att == 0) guarda = mv > 0 ? 1 : -1;
        if (!giu && att == 0) x += mv * 360 * dt;
        x = Clamp(x, 80.0f, LPIANO - 80);
        if (mv != 0 && aTerra) tPasso += dt; else tPasso = 0;
        if ((p.suP || p.saltoP) && aTerra && !presa) { vy = -760; Suona("pg_salto"); }
        if (!aTerra || vy < 0) { vy += 2000 * dt; y += vy * dt; if (y >= SUOLO) { y = SUOLO; vy = 0; } }
        // ---- colpi ----
        if (att == 0 && !presa) {
            if (p.fuocoP || p.clicP) { att = 1; tAtt = 0.26f; Suona("pg_pugno"); }
            else if (p.bombaP || p.clicDxP) { att = 2; tAtt = 0.32f; Suona("pg_calcio"); }
        }
        if (att) {
            float prima = tAtt;
            tAtt -= dt;
            float colpo = att == 1 ? 0.16f : 0.2f;
            if (prima > colpo && tAtt <= colpo) Colpo(att == 2 ? 165.0f : 125.0f, giu);
            if (tAtt <= 0) att = 0;
        }
        // ---- arrivi ----
        float qn = NumDi(Liv(), "nemici", 0.5f);
        float verso = Fine() - x;
        bool vicinoCapo = std::fabs(verso) < 1100;
        tGen -= dt;
        if (tGen <= 0 && !vicinoCapo) {
            tGen = caso.F(0.8f, 2.0f) / (0.4f + qn);
            float u = caso.F();
            int t = SCAGNOZZO;
            if (u < 0.22f && NumDi(Liv(), "coltelli", 0) > 0) t = COLTELLI;
            else if (u < 0.4f && NumDi(Liv(), "folletti", 0) > 0) t = FOLLETTO;
            int lato = caso.P(0.65f) ? dir : -dir;
            float nx = camX + (lato > 0 ? 1920 + 80 : -80);
            nem.push_back({ t, nx, SUOLO, 0, 0, t == COLTELLI ? 2 : 1, 0, 0, 0, true, false, t == FOLLETTO, -lato });
        }
        if (NumDi(Liv(), "vasi", 0) > 0 && !vicinoCapo) {
            tProssimoVaso -= dt;
            if (tProssimoVaso <= 0) { tProssimoVaso = caso.F(5, 9); vasi.push_back({ x + dir * caso.F(260, 520), HUD + 60, 0, caso.I(0, 2), true }); }
        }
        if (vicinoCapo && !capoArrivato) {
            capoArrivato = true; int c = Capo();
            nem.push_back({ c, Fine() + dir * 120, SUOLO, 0, 0, (int)(10 * NumDi(Liv(), "forzaCapo", 1.0f)) + (c - BASTONE) * 2, 0, 0, 0, true, false, false, -dir });
            Suona("pg_capo"); Scritta2(std::string(NOMI_N[c]).substr(0, std::string(NOMI_N[c]).find(" (")) + "!", { 960, 300 }, Hex(0xff8a5a), 44, 1.8f);
        }
        // ---- vasi ----
        for (auto& v : vasi) {
            if (!v.vivo) continue;
            v.vy += 1400 * dt; v.y += v.vy * dt;
            if (v.y >= SUOLO - 40) {
                v.vivo = false; Suona("pg_vaso");
                part.Esplosione({ v.x - camX, SUOLO - 40 }, Hex(0x3a6ab8), 18, 280, 6, 0.6f);
                if (v.dentro < 2) nem.push_back({ v.dentro == 0 ? SERPENTE : DRAGHETTO, v.x, SUOLO, 0, 0, 1, 0, 0, 0, true, false, true, v.x < x ? 1 : -1 });
                else Scritta2("VUOTO!", { v.x - camX, SUOLO - 120 }, Hex(0xd8d8ff), 24, 0.6f);
            }
        }
        vasi.erase(std::remove_if(vasi.begin(), vasi.end(), [](const Vaso& v) { return !v.vivo; }), vasi.end());
        // ---- nemici ----
        for (auto& n : nem) {
            if (!n.vivo) continue;
            n.t += dt;
            n.stordito = std::max(0.0f, n.stordito - dt);
            float dx = x - n.x, adx = std::fabs(dx);
            int verso2 = dx > 0 ? 1 : -1;
            if (n.stordito > 0) { n.x += n.vx * dt; n.vx *= std::exp(-dt * 5); continue; }
            if (n.tipo >= CAPO0) { Capo(n, dt, dx); continue; }
            n.dir = verso2;
            float v = Vn(n.tipo);
            switch (n.tipo) {
            case SCAGNOZZO:
                if (n.tiene) { n.x = x - verso2 * 54; break; }
                n.x += verso2 * 230 * v * dt;
                if (adx < 62 && y > SUOLO - 80 && !giu) { n.tiene = true; Suona("pg_ahi"); }
                else if (adx < 62 && giu) { n.tiene = true; }
                break;
            case COLTELLI:
                if (adx > 420) n.x += verso2 * 200 * v * dt;
                else if (adx < 300) n.x -= verso2 * 150 * v * dt;
                n.carica += dt * v;
                if (n.carica > 1.6f) { n.carica = 0; bool alta = caso.P(0.5f); lame.push_back({ n.x + verso2 * 40, alta, verso2 * 620 * v, true }); Suona("pg_lama"); }
                if (adx < 60) Danno(8, "coltelli");
                break;
            case FOLLETTO:
                n.x += verso2 * 170 * v * dt;
                n.vy += 1800 * dt; n.y += n.vy * dt;
                if (n.y >= SUOLO) { n.y = SUOLO; n.vy = -caso.F(500, 800); }
                if (adx < 50 && std::fabs(n.y - y) < 120) { Danno(10, "folletto"); n.vx = -verso2 * 400; n.stordito = 0.5f; }
                break;
            case SERPENTE:
                n.x += verso2 * 140 * v * dt;
                if (adx < 56 && y > SUOLO - 60) { Danno(10, "serpente"); n.stordito = 0.6f; n.vx = -verso2 * 300; }
                break;
            case DRAGHETTO:
                if (adx > 180) n.x += verso2 * 120 * v * dt;
                n.carica += dt;
                if (n.carica > 2.2f && adx < 260) { n.carica = 0; n.t = 0; }
                if (n.t < 0.6f && n.carica < 0.6f && adx < 240 && y > SUOLO - 120 && n.t > 0.15f) Danno(14, "fuoco");
                if (n.t > 12) { n.vivo = false; part.Esplosione({ n.x - camX, SUOLO - 40 }, Hex(0xe8e8e8), 10, 200, 6, 0.5f); }
                break;
            }
        }
        // ---- coltelli ----
        for (auto& l : lame) {
            if (!l.viva) continue;
            l.x += l.vx * dt;
            float ly = l.alta ? SUOLO - 150 : SUOLO - 40;
            bool tocca = std::fabs(l.x - x) < 40 && ((l.alta && !giu && y > SUOLO - 200) || (!l.alta && y > SUOLO - 70));
            if (tocca) { l.viva = false; Danno(12, "coltello"); }
            if (l.x < camX - 200 || l.x > camX + 2120) l.viva = false;
            (void)ly;
        }
        lame.erase(std::remove_if(lame.begin(), lame.end(), [](const Lama& l) { return !l.viva; }), lame.end());
        nem.erase(std::remove_if(nem.begin(), nem.end(), [&](const Nem& n) { return !n.vivo || n.x < camX - 900 || n.x > camX + 2820; }), nem.end());
        // ---- fine piano ----
        if (capoVinto && std::fabs(x - Fine()) < 200) { Suona("pg_gong"); Completa(); return; }
        if (energia <= 0) { energia = 0; Scritta2("SENZA ENERGIA!", { x - camX, SUOLO - 300 }, Hex(0xff6a3a), 40, 1.4f); Perdi(); return; }
        if (tPiano <= 0) { tPiano = 0; Scritta2("TEMPO SCADUTO!", { 960, 400 }, Hex(0xff6a3a), 44, 1.4f); Perdi(); return; }
        camX += (Clamp(x - 960 + dir * 240, 0.0f, LPIANO - 1920) - camX) * std::min(1.0f, dt * 4);
        regista.Osserva(dt, (x - camX) / 1920, 0.8f, false);
    }
    void Capo(Nem& n, float dt, float dx) {
        float adx = std::fabs(dx);
        int verso2 = dx > 0 ? 1 : -1;
        n.dir = verso2;
        float fz = NumDi(Liv(), "forzaCapo", 1.0f);
        float portata = n.tipo == GIGANTE ? 120 : n.tipo == SPADA ? 210 : n.tipo == MAGO ? 600 : n.tipo == OMBRA ? 220 : 190;
        float v = Vn(n.tipo) * (n.tipo == OMBRA ? 260 : n.tipo == GIGANTE ? 120 : 180);
        if (n.carica > 0) {   // sta caricando il colpo: alto (basso = 0) o basso (1)
            n.carica += dt;
            if (n.carica > 0.75f / std::sqrt(fz)) {
                n.carica = 0; n.t = 0;
                if (n.tipo == MAGO) { lame.push_back({ n.x + verso2 * 50, n.basso ? false : true, verso2 * 520, true }); Suona("pg_lama"); }
                else if (adx < portata + 30) {
                    bool evitato = n.basso ? (y < SUOLO - 60) : giu;
                    if (!evitato) { Danno(10 + 6 * fz, "capo"); }
                }
                n.basso = caso.P(0.5f);
            }
            return;
        }
        if (adx > portata * 0.85f) n.x += verso2 * v * dt;
        else if (adx < 90) n.x -= verso2 * v * 0.6f * dt;
        if (n.tipo == MAGO && n.t > 4 && caso.P(dt * 0.5f)) { n.x = x + (caso.P(0.5f) ? 420 : -420); n.t = 0; part.Esplosione({ n.x - camX, SUOLO - 120 }, Hex(0xa86aff), 20, 260, 6, 0.6f); }
        n.t += dt;
        if (adx < portata && n.t > 0.9f / fz) { n.carica = 0.001f; }
    }
    void Colpo(float portata, bool basso) {
        bool calcio = att == 2;
        for (auto& n : nem) {
            if (!n.vivo) continue;
            float dx = (n.x - x) * guarda;
            float dy = std::fabs(n.y - y);
            if (dx < -20 || dx > portata || dy > 160) continue;
            bool capo = n.tipo >= CAPO0;
            if (n.basso && !capo && !basso && n.tipo != FOLLETTO) continue;   // serpenti e draghetti: solo da accovacciata
            if (n.tipo == FOLLETTO && !basso && n.y > SUOLO - 100) continue;
            n.hp -= (int)std::ceil(NumDi(Gen(), "forza", 1) * (calcio ? 2 : 1));
            Suona("pg_colpito");
            part.Esplosione({ n.x - camX, n.y - (basso ? 40 : 140) }, Hex(0xffe080), 8, 220, 4, 0.3f);
            if (n.hp <= 0) {
                n.vivo = false;
                Punti(IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]), { n.x - camX, SUOLO - 240 }, capo ? Hex(0xffd23a) : Hex(0xffe066), capo ? 40 : 24);
                if (capo) { capoVinto = true; Scritta2("CAPO SCONFITTO! VAI ALLE SCALE", { 960, 300 }, Hex(0x8affa0), 40, 2.0f); regista.Bersaglio(); }
            } else { n.stordito = capo ? 0.25f : 0.4f; n.vx = guarda * (capo ? 260 : 400); n.carica = 0; }
            if (!capo) break;   // un colpo prende un nemico solo (i capi si colpiscono sempre)
            break;
        }
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        if (Tenuta()) { int f = ((int)(tempo * 60)) % 6; if (f == 0) p.sxP = true; if (f == 3) p.dxP = true; return p; }
        // coltelli in arrivo
        for (auto& l : lame) {
            float d = (x - l.x) * (l.vx > 0 ? 1 : -1);
            if (d > 0 && d < 260) { if (l.alta) p.giu = true; else if (d < 170) p.suP = true; return p; }
        }
        // il nemico piu' vicino
        const Nem* m = nullptr; float best = 1e9f;
        for (auto& n : nem) if (n.vivo) { float d = std::fabs(n.x - x); if (d < best) { best = d; m = &n; } }
        int avanti = capoVinto ? (Fine() > x ? 1 : -1) : dir;
        if (m && best < 380) {
            int lato = m->x > x ? 1 : -1;
            bool capo = m->tipo >= CAPO0;
            if (capo && m->carica > 0.3f) { if (m->basso) p.suP = true; else p.giu = true; return p; }
            if (guarda != lato) { if (lato > 0) p.dx = true; else p.sx = true; return p; }
            float portata = capo ? 150 : 140;
            if (best < portata) {
                bool basso = m->basso || m->tipo == FOLLETTO;
                if (basso) p.giu = true;
                if (((int)(tempo * 60)) % 8 == 0) p.bombaP = true;
                return p;
            }
            if (m->tipo == COLTELLI || capo) { if (lato > 0) p.dx = true; else p.sx = true; return p; }
        }
        if (avanti > 0) p.dx = true; else p.sx = true;
        return p;
    }

    // ---------------- disegno ----------------
    int LuogoSala() const override { return amb::PAGODA; }
    float OcchioSala() const override { return std::sin(camX / 1500.0f) * 0.8f; }
    float VeloSala() const override { return 0.30f; }
    void Scena() override {
        PreparaGrafica();
        Color muro = ColoreDi(Liv(), "muro", Hex(0x8a2a1a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, (int)HUD, 1920, 900, ColorLerp(muro, BLACK, 0.4f), muro);
            // pannelli dipinti e colonne
            for (int i = (int)(camX / 480) - 1; i < camX / 480 + 6; i++) {
                float sx = i * 480 - camX * 1.0f;
                DrawRectangle((int)sx + 60, 260, 360, 440, ColorLerp(muro, Hex(0xf8e8c0), 0.75f));
                DrawRectangleLinesEx({ sx + 60, 260, 360, 440 }, 10, Hex(0x2a1a0a));
                float h = Hash01((unsigned)i * 7 + 1);
                for (int k = 0; k < 3; k++) DrawTriangle({ sx + 80 + k * 110, 640 }, { sx + 180 + k * 110, 640 }, { sx + 130 + k * 110, 420 + 60 * Hash01((unsigned)i * 3 + k) }, ColorLerp(Hex(0x6a8a7a), Hex(0x3a5a4a), h));
                DrawCircle((int)(sx + 340), 330, 30, Hex(0xe8543a, 200));
                DrawRectangle((int)sx - 30, (int)HUD, 60, (int)(SUOLO - HUD), Hex(0xa82a1a)); DrawRectangle((int)sx - 30, (int)HUD, 14, (int)(SUOLO - HUD), Hex(0xc84a3a));
                arcade::Sprite(tLanterna, sx + 240, 190 + std::sin(tempo * 1.5f + i) * 4, 0.8f, std::sin(tempo * 1.2f + i) * 4);
            }
            DrawRectangle(0, (int)HUD, 1920, 50, Hex(0x3a1a0a));
            for (int i = 0; i < 40; i++) DrawRectangle((int)(Avvolgi(i * 60 - camX, 2400) - 240), (int)HUD + 50, 30, 18, Hex(0x5a2a1a));
        }
        // le colonne vicine, che scorrono, e il pavimento
        for (int i = (int)(camX / 960) - 1; i < camX / 960 + 3; i++) {
            float sx = i * 960 + 480 - camX;
            materia::Asta({ sx, SUOLO }, { sx, HUD }, 58, ColorLerp(muro, Hex(0xc03a20), 0.5f));
            materia::Lastra(materia::PIETRA, { sx - 42, SUOLO - 26, 84, 26 }, Hex(0xb0a898), { sx, 0 }, 0.5f, 6);
            materia::Asta({ sx - 34, HUD + 40 }, { sx + 34, HUD + 40 }, 20, Hex(0xd8a848));
            arcade::Sprite(tLanterna, sx + 240, 190 + std::sin(tempo * 1.5f + i) * 4, 0.8f, std::sin(tempo * 1.2f + i) * 4);
        }
        materia::Lastra(materia::ASSI, { 0, SUOLO, 1920, 1080 - SUOLO }, Hex(0xa06a38), { camX, 0 }, 1, 6, 0.5f);
        // scale in fondo
        { float sx = Fine() - camX;
          for (int k = 0; k < 8; k++) { Rectangle g{ sx - 80 + dir * k * 22, SUOLO - k * 50 - 4, 160, 18 }; DrawRectangleRounded(g, 0.3f, 4, Hex(0x7a4a22)); DrawRectangle((int)g.x, (int)g.y, (int)g.width, 5, Hex(0xb07a40)); DrawRectangleRoundedLinesEx(g, 0.3f, 4, 2, Hex(0x2a160a)); }
          Rectangle cart{ sx - 90, SUOLO - 480, 180, 56 }; DrawRectangleRounded(cart, 0.25f, 6, ConAlfa(Hex(0x1a0e08), 0.85f)); DrawRectangleRoundedLinesEx(cart, 0.25f, 6, 3, capoVinto ? Hex(0x8affa0) : Hex(0xd8a050));
          Scritta("SCALE", sx, SUOLO - 452, 34, capoVinto ? Hex(0x8affa0) : Hex(0xf0c890), 0); }
        for (auto& v : vasi) arcade::Sprite(tVaso, v.x - camX, v.y, 0.6f, v.vy * 0.02f);
        // nemici
        for (auto& n : nem) {
            float sx = n.x - camX;
            bool capo = n.tipo >= CAPO0;
            float sc = capo ? (n.tipo == GIGANTE ? 1.15f : 0.95f) : n.tipo == FOLLETTO ? 0.6f : 0.8f;
            int fr = n.stordito > 0 ? 3 : n.carica > 0.4f || (n.tipo == COLTELLI && n.carica > 1.3f) ? 2 : ((int)(n.t * 6)) % 2;
            if (n.tiene) fr = 2;
            if (n.tipo == SERPENTE) { arcade::Sprite(tNem[n.tipo][((int)(n.t * 6)) % 2], sx, SUOLO - 30, 0.6f, 0, WHITE, n.dir < 0); continue; }
            if (n.tipo == DRAGHETTO) { int f = (n.t < 0.6f && n.carica < 0.6f && n.t > 0.15f) ? 2 : ((int)(n.t * 4)) % 2; arcade::Sprite(tNem[n.tipo][f], sx, SUOLO - 50, 0.7f, 0, WHITE, n.dir < 0); if (f == 2) for (int k = 0; k < 5; k++) Bagliore(sx + n.dir * (100 + k * 30), SUOLO - 60, 30 + k * 6, Hex(0xffa03a, 140)); continue; }
            if (capo && n.carica > 0.2f) Bagliore(sx + n.dir * 80, n.basso ? SUOLO - 40 : SUOLO - 170, 60, Hex(0xff3a2a, 150));
            if (!DisegnaGrafica(Elem("nemici", n.tipo), { sx, n.y - 100 * sc }, 200 * sc, fr == 2 ? "attacco" : "corsa", tempo, n.dir < 0))
                arcade::Sprite(tNem[n.tipo][fr], sx, n.y - 120 * sc, sc, 0, WHITE, n.dir < 0);
            if (n.tipo == MAGO && n.carica > 0) arcade::Sprite(tFalena, sx + n.dir * 60, SUOLO - 160 + std::sin(tempo * 20) * 8, 0.7f);
            if (capo) {   // barra dell'energia del capo
                int tot = (int)(10 * NumDi(Liv(), "forzaCapo", 1.0f)) + (n.tipo - BASTONE) * 2;
                DrawRectangleRounded({ sx - 80, n.y - 300 * sc, 160, 12 }, 0.5f, 4, Hex(0x1a1a1a, 200));
                DrawRectangleRounded({ sx - 80, n.y - 300 * sc, 160.0f * std::max(0, n.hp) / std::max(1, tot), 12 }, 0.5f, 4, Hex(0xff5a3a));
            }
        }
        for (auto& l : lame) {
            float ly = l.alta ? SUOLO - 150 : SUOLO - 40;
            bool falena = false;
            for (auto& n : nem) if (n.tipo == MAGO) falena = true;
            if (falena) arcade::Sprite(tFalena, l.x - camX, ly + std::sin(tempo * 25) * 6, 0.7f);
            else arcade::Sprite(tLama, l.x - camX, ly, 0.7f, 0, WHITE, l.vx < 0);
        }
        // Mei
        if (!InMorte() || ((int)(tempo * 8)) % 2) {
            int fr = M_FERMO;
            bool aTerra = y >= SUOLO - 0.5f;
            if (InFesta()) fr = M_FESTA;
            else if (tColpita > 0.4f || Tenuta()) fr = M_COLPITA;
            else if (att == 1) fr = giu ? M_CALCIOBASSO : M_PUGNO;
            else if (att == 2) fr = giu ? M_CALCIOBASSO : M_CALCIO;
            else if (giu) fr = M_GIU;
            else if (!aTerra) fr = M_SALTO;
            else if (tPasso > 0) fr = ((int)(tPasso * 7)) % 2 ? M_CORSA1 : M_CORSA2;
            float sx = x - camX;
            if (!EroeProprio({ sx, y - 90 }, 190, fr == M_CORSA1 || fr == M_CORSA2 ? "corsa" : fr == M_SALTO ? "salto" : fr == M_FESTA ? "festa" : att ? "attacco" : "fermo", guarda < 0))
                arcade::Sprite(tMei[fr], sx, y - 96, 0.8f, 0, tColpita > 0 && ((int)(tempo * 20)) % 2 ? Hex(0xffb0b0) : WHITE, guarda < 0);
        }
    }
    void HudExtra() override {
        float e = Clamp(energia / std::max(1.0f, NumDi(Gen(), "energia", 100)), 0.0f, 1.0f);
        Scritta("ENERGIA", 430, 24, 22, Hex(0xa8f0a0), -1);
        DrawRectangleRounded({ 430, 50, 240, 20 }, 0.5f, 6, Hex(0x1a1a2a));
        DrawRectangleRounded({ 430, 50, 240 * e, 20 }, 0.5f, 6, e < 0.3f ? Hex(0xff5a3a) : Hex(0x5ad85a));
        Scritta("TEMPO", 1260, 24, 22, Hex(0xffe066), -1);
        Scritta(std::to_string((int)std::ceil(tPiano)), 1260, 60, 32, tPiano < 15 ? Hex(0xff6a3a) : WHITE, -1);
        Scritta("PIANO " + std::to_string(livello % 5 + 1), 1400, 60, 28, WHITE, -1);
    }
    void DisegnaVita(float x0, float y0, float s) override { arcade::Sprite(tMei[M_FERMO], x0, y0, 0.15f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaPagoda() { return std::unique_ptr<GiocoArcade>(new Pagoda()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaPagoda() { return sala::CreaPagoda(); }
}  // namespace arcade
