// CUCCIOLO LIANA - liane, rami e frutti che cadono (genere delle arrampicate sulle liane, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Gracchio, il corvo pasticcione, ha chiuso la mamma in una gabbia in cima alla foresta. Liana, ragazza della giungla,
// si arrampica sulle liane (con due liane insieme sale piu' in fretta), salta da una liana all'altra e sui
// rami, e arriva alla chiave della gabbia. Gracchio manda giu' i ragni lungo le liane e gli uccelli
// becchini attraversano il cielo: toccando un frutto lo si fa cadere, e il frutto spazza via chi sta sotto.
#include "arcade_sala.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Liana { float x, y1, y2; };                 // da y1 (in alto) a y2 (in basso)
struct Ramo { float x1, x2, y; };
struct Granchio { int tipo = 0; int liana = -1; float x = 0, y = 0; int v = 1; float vy = 0; bool cade = false; float attesa = 0; };
struct Uccello { int tipo = 0; float x, y, y0, dir, t = 0; bool tuffo = false; float vy = 0; };
struct Frutto { int liana; float y; int tipo; bool cade = false, via = false; float vy = 0, x = 0; int catena = 0; };

const char* NOMI_N[3] = { "Ragno azzurro", "Ragno rosso", "Becco di ferro" };
const char* COL_N[3] = { "#35507e", "#7e2a20", "#8a5a30" };

class LianaGioco : public Sala {
public:
    const char* Nome() const override { return "liana"; }
    std::string Titolo() const override { return "Liana della Giungla"; }
    std::string NomeEroe() const override { return "Liana"; }
    const char* Missione() const override { return "Arrampicati fino alla chiave e libera la mamma!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Su / giu': sali e scendi le liane (con due liane insieme vai piu' veloce)",
                 "Destra / sinistra sulla liana: passi a quella vicina; Spazio / A / clic: salti di lato (dove guardi)",
                 "Sui rami cammini e salti. Non cadere nel fiume!",
                 "Tocca un frutto: cade giu' e spazza via ragni e uccelli che trova" };
    }
    json GeneralePredefinito() const override {
        return { { "pelo", "#4a2a18" }, { "vestito", "#4a8a3a" }, { "sciarpa", "#e8443a" }, { "velocitaEroe", 260 }, { "arrampica", 150 }, { "puntiFrutto", 400 }, { "puntiSalto", 0 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("pelo", "Colore dei capelli"), Cn("vestito", "Colore del vestito"), Cn("sciarpa", "Colore della sciarpa"), N("velocitaEroe", "Velocita' sui rami (pixel al secondo)", 100, 500, 5),
                             N("arrampica", "Velocita' sulle liane", 60, 400, 5), N("puntiFrutto", "Punti per un nemico colpito dal frutto (poi raddoppiano)", 0, 5000, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Riva del Fiume", "Il Bosco delle Liane", "Le Cascate", "Il Ponte di Rami", "La Foresta Nebbiosa",
                                 "Il Tramonto Rosso", "La Palude", "La Notte delle Lucciole", "Il Temporale", "La Cima dell'Albero Antico" };
        const char* cieli[10] = { "#9ad8f0", "#a8e0c8", "#88c8e8", "#b0d8a0", "#c8d0d8", "#f0a878", "#a8b888", "#1a2a4a", "#5a6a7a", "#f0d890" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "liane", 10 + k / 3 }, { "rami", 3 + k % 3 }, { "frutti", 4 },
                          { "granchi", std::min(6, 2 + k / 2) }, { "uccelli", k < 2 ? 0 : std::min(4, (k - 1) / 2) }, { "arrivi", std::max(1.4, 3.4 - 0.2 * k) },
                          { "velNemici", 120 + 10 * k }, { "cielo", cieli[k] }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta della foresta (0 = nuova ogni partita)", 0, 99999, 1), N("liane", "Liane", 6, 16, 1), N("rami", "Rami", 0, 8, 1),
                             N("frutti", "Frutti sulle liane", 0, 10, 1), N("granchi", "Ragni in gioco insieme", 0, 10, 1), N("uccelli", "Uccelli in gioco insieme", 0, 6, 1),
                             N("arrivi", "Secondi fra un nemico e l'altro", 0.5, 10, 0.1, "%.1f"), N("velNemici", "Velocita' dei nemici", 40, 400, 5), Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true,
                                   "I nemici di Gracchio. Scende e risale = ragno che fa su e giu' per la liana; Scende e cade = ragno che in fondo si butta; "
                                   "Vola = uccello che attraversa il cielo; Vola e si tuffa = uccello che piomba su Liana.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), Sc("comportamento", "Comportamento", { "Scende e risale", "Scende e cade", "Vola", "Vola e si tuffa" }),
                                                 N("velocita", "Velocita' (%)", 30, 250, 5) }),
                                   1, 6, "Nemico"));
        json s = json::array();
        for (int k = 0; k < 3; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "comportamento", k == 2 ? 3 : k }, { "velocita", k == 1 ? 115 : 100 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "li_salto", "Salto" }, { "li_presa", "Presa della liana" }, { "li_frutto", "Il frutto cade" }, { "li_colpo", "Nemico colpito dal frutto" },
                 { "li_splash", "Nel fiume" }, { "li_chiave", "La chiave" }, { "li_gracchio", "Gracchio manda un nemico" } };
    }
    void CreaSuoni() override {
        CreaSuono("li_salto", 0.25f, [](float t) { return 0.22f * Onda(0, (350 + 800 * t) * t) * Inviluppo(t, 0, 0.25f, 1.4f); });
        CreaSuono("li_presa", 0.1f, [](float t) { return 0.18f * Onda(3, (600 - 300 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("li_frutto", 0.5f, [](float t) { return 0.24f * Onda(0, (900 - 700 * t) * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("li_colpo", 0.4f, [](float t) { static const float m[] = { 784, 1047, 1319, 1568 }; int n = std::min(3, (int)(t * 12)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.4f, 1.2f); });
        CreaSuono("li_splash", 0.7f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.4f; return 0.35f * y * Inviluppo(t, 0, 0.7f, 1.5f); });
        CreaSuono("li_chiave", 0.8f, [](float t) { static const float m[] = { 659, 784, 1047, 1319, 1568, 2093 }; int n = std::min(5, (int)(t * 9)); return 0.22f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.8f, 1.1f); });
        CreaSuono("li_gracchio", 0.4f, [](float t) { return 0.26f * Onda(1, (420 + 60 * std::sin(t * 70)) * t) * Inviluppo(t, 0, 0.4f, 1.6f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.3f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Liana - Tema", 138, 8, "G4:1 C5:1 E5:1 G5:1 E5:1 C5:1 D5:2 F5:1 A5:1 G5:1 F5:1 E5:2 C5:2 A4:1 C5:1 F5:1 A5:1 G5:1 E5:1 D5:1 B4:1 C5:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 G4:1 B4:1", "C2:1 G2:1 C3:1 G2:1 F2:1 C3:1 G2:1 D3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Liana - Tra le liane", 150, 8, "E5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:2 D5:1 E5:1 G5:1 E5:1 D5:2 A4:2 C5:1 D5:1 E5:1 G5:1 A5:1 C6:1 B5:1 G5:1 A5:4",
                    "A3:1 C4:1 E4:1 C4:1 G3:1 B3:1 D4:1 B3:1", "A1:1 A2:1 E2:1 A2:1 G1:1 G2:1 D2:1 G2:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Liana - Il fiume", 120, 8, "D5:2 F5:1 A5:1 G5:2 F5:1 E5:1 D5:2 A4:2 B4:1 C5:1 D5:1 E5:1 F5:2 E5:1 D5:1 C5:1 A4:1 B4:1 C#5:1 D5:4",
                    "D4:2 A3:2 G3:2 A3:2 Bb3:2 F3:2 A3:2 A3:2", "D2:1 A2:1 D2:1 A2:1 G1:1 D2:1 A1:1 E2:1", "K.h.S.h.K.h.S.hh"),
            Componi("Liana - La cima", 166, 8, "C6:1 B5:1 A5:1 G5:1 A5:1 C6:1 E6:2 D6:1 C6:1 B5:1 A5:1 B5:2 G5:2 A5:1 B5:1 C6:1 D6:1 E6:1 G6:1 F6:1 D6:1 C6:4",
                    "C4:1 E4:1 G4:1 E4:1 G3:1 B3:1 D4:1 B3:1", "C2:1 C3:1 G1:1 G2:1 A1:1 A2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Liana> liane;
    std::vector<Ramo> rami;
    std::vector<Granchio> granchi;
    std::vector<Uccello> uccelli;
    std::vector<Frutto> frutti;
    float yTop = 260, yAcqua = 1040, xGabbia = 230, xChiave = 1650, xCimaA = 1420;
    // Liana
    enum Stato { RAMO, LIANA, ARIA, ACQUA };
    Stato st = RAMO;
    float ex = 200, ey = 990, vx = 0, vy = 0;
    int lianaE = -1, ramoE = -1, vista = 1;
    float tArrivo = 2, tGracchio = 0, tAcqua = 0, padX = 0, tPresa = 0;
    Moviola corre, ferma, sale, salta, colpita, festa, gracchio, gracchioFermo, ragno[3], uccello[3];
    int LuogoSala() const override { return amb::STAGNO; }
    float OcchioSala() const override { return (ex - 960) / 960 * 0.7f; }
    float VeloSala() const override { return 0.35f; }
    Texture2D tMamma{}, tGabbia{}, tChiaveT{};
    std::string firma;

    // ---------------- grafica ----------------
    // anim: 0 fermo, 1-2 corsa, 3 sale (di schiena), 4 sale 2, 5 salto
    void PreparaGrafica() override {
        Persona p; p.capelli = Esa(ColoreDi(Gen(), "pelo", Hex(0x4a2a18))); p.sciarpa = Esa(ColoreDi(Gen(), "sciarpa", Hex(0xe8443a))); p.maglia = Esa(ColoreDi(Gen(), "vestito", Hex(0x4a8a3a)));
        p.pelle = "#d89a6c"; p.stileCapelli = 1; p.ciglia = true; p.gambeNude = true; p.braccia_nude = true; p.cintura = "#6a4426"; p.scarpe = "#7a5232";
        std::string f = p.capelli + p.sciarpa + p.maglia;
        for (int k = 0; k < 3; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0x5a8ad8)));
        if (f == firma && tChiaveT.id) return;
        firma = f;
        corre.Gente(p, 1); ferma.Gente(p, 0, 6); sale.Gente(p, 5, 6); salta.Gente(p, 2, 1); colpita.Gente(p, 3, 4); festa.Gente(p, 4, 6);
        Persona ma = p; ma.sciarpa = ""; ma.maglia = "#8a5a8a"; ma.stileCapelli = 2; ma.capelli = sh(p.capelli, 0.2f);
        Libera(tMamma); tMamma = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, ma, 0, 0); });
        Libera(tGabbia); tGabbia = Dipinto(256, 256, [&](K& c) {
            for (int i = 0; i < 8; i++) Rett(c, 24.0f + i * 29, 30, 8, 210, 3, "#7a6a5a");
            Rett(c, 14, 20, 228, 16, 6, "#5a4a3a"); Rett(c, 14, 234, 228, 16, 6, "#5a4a3a");
            Tondo(c, 128, 140, 14, "#ffd23a");
        });
        gracchio.Bestia(B_CORVO, Hex(0x22222e), Hex(0xd8a030), 1); gracchioFermo.Bestia(B_CORVO, Hex(0x22222e), Hex(0xd8a030), 0, 6);
        for (int k = 0; k < 3; k++) {
            Color cn = ColoreDi(Elem("nemici", k), "colore", Hex(0x35507e));
            ragno[k].Bestia(B_RAGNO, cn, Hex(0xf0d060), 1); uccello[k].Bestia(B_CORVO, cn, Hex(0xe0a030), 1);
        }
        
        Libera(tChiaveT); tChiaveT = Dipinto(128, 128, [&](K& c) {
            Alone(c, 64, 64, 60, "#ffe060", 0.5f);
            c.beginPath(); c.arc(40, 64, 22, 0, TAU); c.closePath(); c.fillStyle(V("#ffd23a")); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            Tondo(c, 40, 64, 9, "#a87a1a", false);
            Rett(c, 58, 58, 52, 12, 4, "#ffd23a"); Rett(c, 92, 66, 8, 18, 2, "#ffd23a"); Rett(c, 78, 66, 8, 14, 2, "#ffd23a");
        });
    }

    // ---------------- livello ----------------
    int NumNemici() const { return cfg.contains("nemici") && cfg["nemici"].is_array() && !cfg["nemici"].empty() ? (int)cfg["nemici"].size() : 1; }
    void IniziaLivello() override {
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 53 : seme * 7919 + (uint64_t)livello * 131 + 31);
        yTop = HUD + 200; yAcqua = 1030;
        xGabbia = 240; xCimaA = 1440; xChiave = 1700;
        // liane: a coppie e da sole, distribuite da sinistra a destra
        liane.clear();
        int nl = std::max(6, std::min(16, IntDi(Liv(), "liane", 10)));
        float x = 430;
        float passo = (1820.0f - 430) / (nl * 0.78f);
        while ((int)liane.size() < nl && x < 1860) {
            float y2 = 640 + r.F() * 330;
            if (liane.empty()) y2 = 960;
            if (x > xCimaA - 20) y2 = std::min(y2, 820.0f);
            liane.push_back({ x, yTop + 10, y2 });
            if (r.P(0.5f) && (int)liane.size() < nl) { liane.push_back({ x + 54, yTop + 10, std::max(600.0f, y2 - r.F() * 120) }); x += 54; }
            x += passo * (0.85f + r.F() * 0.5f);
        }
        // rami fra le liane
        rami.clear();
        rami.push_back({ 40, 380, 990 });                         // la riva di partenza
        rami.push_back({ 60, 560, yTop });                         // in cima a sinistra: la gabbia
        rami.push_back({ xCimaA, 1880, yTop });                    // in cima a destra: la chiave
        int nr = std::max(0, std::min(8, IntDi(Liv(), "rami", 3)));
        for (int t = 0; (int)rami.size() < 3 + nr && t < 200; t++) {
            float rx = 520 + r.F() * 1100, w = 150 + r.F() * 120, ry = 480 + r.F() * 380;
            bool ok = true;
            for (auto& q : rami) if (std::fabs(q.y - ry) < 140 && rx < q.x2 + 60 && rx + w > q.x1 - 60) ok = false;
            if (ok) rami.push_back({ rx, rx + w, ry });
        }
        // frutti
        frutti.clear();
        int nf = std::max(0, std::min(10, IntDi(Liv(), "frutti", 4)));
        for (int k = 0; k < nf; k++) {
            int li = r.I(0, (int)liane.size() - 1);
            frutti.push_back({ li, liane[li].y1 + 90 + r.F() * 180, r.I(0, 2) });
        }
        Rinasci();
    }
    void Rinasci() override {
        st = RAMO; ramoE = 0; ex = 160; ey = rami[0].y; vx = vy = 0; lianaE = -1; vista = 1;
        granchi.clear(); uccelli.clear(); tArrivo = 2; tAcqua = 0;
        for (auto& f : frutti) if (f.cade) f.via = true;
    }

    // ---------------- gioco ----------------
    float AltE() const { return 96; }
    int LianaVicina(float x, float y, float raggio, int esclusa = -1) const {
        int best = -1; float bd = raggio;
        for (size_t i = 0; i < liane.size(); i++) {
            if ((int)i == esclusa || y < liane[i].y1 + 20 || y > liane[i].y2 + 30) continue;
            float d = std::fabs(liane[i].x - x);
            if (d < bd) { bd = d; best = (int)i; }
        }
        return best;
    }
    int LianaDiLato(int da, int dir) const {   // la liana accanto (entro 70 pixel) da quella parte
        int best = -1; float bd = 72;
        for (size_t i = 0; i < liane.size(); i++) {
            float d = (liane[i].x - liane[da].x) * dir;
            if ((int)i == da || d <= 0 || d > bd || ey < liane[i].y1 + 10 || ey > liane[i].y2) continue;
            bd = d; best = (int)i;
        }
        return best;
    }
    bool Doppia(int li) const { for (size_t i = 0; i < liane.size(); i++) if ((int)i != li && std::fabs(liane[i].x - liane[li].x) < 70 && ey > liane[i].y1 && ey < liane[i].y2) return true; return false; }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 260), va = NumDi(Gen(), "arrampica", 150);
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        bool su = p.y < -0.5f, giu = p.y > 0.5f;
        tPresa = std::max(0.0f, tPresa - dt);
        if (st == ACQUA) { tAcqua -= dt; ey += 60 * dt; if (tAcqua <= 0) Perdi(); return; }
        if (st == RAMO) {
            const Ramo& rm = rami[ramoE];
            if (dir) { vista = dir; ex += dir * ve * dt; }
            if (ex < rm.x1 - 6 || ex > rm.x2 + 6) { st = ARIA; vx = dir * ve * 0.6f; vy = 0; }
            else if (su || giu) {
                int li = LianaVicina(ex, su ? ey - 30 : ey + 30, 26);
                if (li >= 0) { st = LIANA; lianaE = li; ex = liane[li].x; ey = std::max(liane[li].y1 + 20, std::min(liane[li].y2, ey + (su ? -24.0f : 40.0f))); }
            }
            if (st == RAMO && p.fuocoP) { st = ARIA; vy = -560; vx = dir * ve; Suona("li_salto"); }
        } else if (st == LIANA) {
            const Liana& l = liane[lianaE];
            float v = va * (Doppia(lianaE) ? 1.8f : 1.0f);
            if (su) ey -= v * dt;
            if (giu) ey += v * dt * 1.6f;
            // in cima: sale sul ramo
            if (ey < l.y1 + 20) {
                ey = l.y1 + 20;
                for (int k = 0; k < (int)rami.size(); k++) if (std::fabs(rami[k].y - l.y1 + 10) < 20 && ex >= rami[k].x1 - 10 && ex <= rami[k].x2 + 10 && su) { st = RAMO; ramoE = k; ey = rami[k].y; }
            }
            if (st == LIANA && ey > l.y2) { st = ARIA; vx = 0; vy = 60; }
            if (st == LIANA && p.fuocoP) { if (dir) vista = dir; st = ARIA; vx = vista * 330; vy = -330; tPresa = 0.22f; Suona("li_salto"); }
            if (st == LIANA && dir) {
                vista = dir;
                int k = LianaDiLato(lianaE, dir);
                if (k >= 0 && tPresa <= 0) { lianaE = k; ex = liane[k].x; tPresa = 0.18f; Suona("li_presa"); }
            }
            // un ramo proprio qui sotto i piedi (scendendo)
            if (st == LIANA && giu) for (int k = 0; k < (int)rami.size(); k++) if (ex >= rami[k].x1 && ex <= rami[k].x2 && ey >= rami[k].y && ey - v * dt * 1.6f < rami[k].y + 2) { st = RAMO; ramoE = k; ey = rami[k].y; }
        } else {   // ARIA
            float py = ey;
            vy += 1400 * dt; ey += vy * dt; ex += vx * dt;
            ex = std::max(20.0f, std::min(1900.0f, ex));
            if (vx) vista = vx > 0 ? 1 : -1;
            for (int k = 0; k < (int)rami.size(); k++)
                if (vy >= 0 && py <= rami[k].y && ey >= rami[k].y && ex >= rami[k].x1 && ex <= rami[k].x2) { st = RAMO; ramoE = k; ey = rami[k].y; vx = 0; break; }
            if (st == ARIA && tPresa <= 0) {
                int li = LianaVicina(ex, ey - AltE() * 0.5f, 22, -1);
                if (li >= 0) { st = LIANA; lianaE = li; ex = liane[li].x; ey = std::max(liane[li].y1 + 20, std::min(liane[li].y2, ey - AltE() * 0.3f)); Suona("li_presa"); }
            }
            if (st == ARIA && ey > yAcqua) { st = ACQUA; tAcqua = 1.0f; Suona("li_splash"); part.Esplosione({ ex, yAcqua }, Hex(0x9ad8ff), 30, 300, 7, 0.7f); return; }
        }
        // la chiave!
        if (st == RAMO && ramoE == 2 && ex > xChiave - 60) { Suona("li_chiave"); Completa(); return; }
        // frutti: toccandoli cadono
        Vector2 pe = { ex, ey - AltE() * 0.5f };
        for (auto& f : frutti) {
            if (f.via) continue;
            if (!f.cade) {
                Vector2 q = { liane[f.liana].x, f.y };
                if (Vector2Distance(q, pe) < 56) { f.cade = true; f.x = q.x; f.vy = 0; Suona("li_frutto"); }
                continue;
            }
            f.vy += 1200 * dt; f.y += f.vy * dt;
            for (auto& g : granchi) if (g.attesa > -50 && std::fabs(g.x - f.x) < 46 && std::fabs(g.y - f.y) < 50) { g.attesa = -99; ColpoFrutto(f, { g.x, g.y }); }
            for (auto& u : uccelli) if (u.t > -50 && std::fabs(u.x - f.x) < 50 && std::fabs(u.y - f.y) < 50) { u.t = -99; ColpoFrutto(f, { u.x, u.y }); }
            if (f.y > yAcqua) f.via = true;
        }
        // Gracchio manda i nemici
        tArrivo -= dt; tGracchio = std::max(0.0f, tGracchio - dt);
        int nn = NumNemici();
        int maxG = std::max(0, std::min(10, IntDi(Liv(), "granchi", 2))), maxU = std::max(0, std::min(6, IntDi(Liv(), "uccelli", 1)));
        if (tArrivo <= 0) {
            tArrivo = NumDi(Liv(), "arrivi", 3) * (0.7f + caso.F() * 0.6f) / (0.85f + 0.3f * regista.sfida);
            int k = caso.I(0, nn - 1), comp = IntDi(Elem("nemici", k), "comportamento", 0);
            if (comp <= 1 && (int)granchi.size() < maxG) {
                // una liana vicina a Liana (o a caso)
                int li = caso.I(0, (int)liane.size() - 1);
                if (caso.P(0.6f)) { float bd = 1e9f; for (size_t i = 0; i < liane.size(); i++) { float d = std::fabs(liane[i].x - ex) + caso.F() * 200; if (d < bd) { bd = d; li = (int)i; } } }
                Granchio g; g.tipo = k; g.liana = li; g.x = liane[li].x; g.y = liane[li].y1 + 10; g.v = 1;
                granchi.push_back(g); tGracchio = 0.6f; Suona("li_gracchio");
            } else if (comp >= 2 && (int)uccelli.size() < maxU) {
                Uccello u; u.tipo = k; u.dir = caso.P(0.5f) ? 1 : -1; u.x = u.dir > 0 ? -60 : 1980; u.y0 = u.y = 380 + caso.F() * 520;
                uccelli.push_back(u);
            }
        }
        float vn = NumDi(Liv(), "velNemici", 130) * vel;
        for (auto& g : granchi) {
            if (g.attesa < -50) continue;
            float v = vn * NumDi(Elem("nemici", g.tipo), "velocita", 100) / 100.0f;
            int comp = IntDi(Elem("nemici", g.tipo), "comportamento", 0);
            if (g.cade) { g.vy += 1200 * dt; g.y += g.vy * dt; if (g.y > yAcqua) g.attesa = -99; }
            else {
                const Liana& l = liane[g.liana];
                g.y += g.v * v * dt;
                if (g.y > l.y2) { if (comp == 1) { g.cade = true; g.vy = 0; } else { g.y = l.y2; g.v = -1; } }
                if (g.y < l.y1 + 10 && g.v < 0) g.attesa = -99;   // torna da Gracchio
            }
            if (std::fabs(g.x - pe.x) < 40 && std::fabs(g.y - pe.y) < 52) { part.Esplosione(pe, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        for (auto& u : uccelli) {
            if (u.t < -50) continue;
            float v = vn * 1.3f * NumDi(Elem("nemici", u.tipo), "velocita", 100) / 100.0f;
            int comp = IntDi(Elem("nemici", u.tipo), "comportamento", 2);
            u.t += dt; u.x += u.dir * v * dt;
            if (!u.tuffo) {
                u.y = u.y0 + std::sin(u.t * 3) * 30;
                if (comp == 3 && std::fabs(u.x - ex) < 220 && pe.y > u.y + 40 && caso.P(dt * 3)) { u.tuffo = true; u.vy = 160; }
            } else { u.vy += 500 * dt; u.y += u.vy * dt; }
            if (u.x < -100 || u.x > 2020 || u.y > yAcqua) u.t = -99;
            if (std::fabs(u.x - pe.x) < 44 && std::fabs(u.y - pe.y) < 44) { part.Esplosione(pe, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        granchi.erase(std::remove_if(granchi.begin(), granchi.end(), [](const Granchio& g) { return g.attesa < -50; }), granchi.end());
        uccelli.erase(std::remove_if(uccelli.begin(), uccelli.end(), [](const Uccello& u) { return u.t < -50; }), uccelli.end());
        regista.Osserva(dt, pe.x / 1920, pe.y / 1080, p.fuoco);
    }
    void ColpoFrutto(Frutto& f, Vector2 q) {
        int pt = IntDi(Gen(), "puntiFrutto", 400) << std::min(4, f.catena++);
        Punti(pt, q, Hex(0xffe066), 40); Suona("li_colpo");
        part.Esplosione(q, Hex(0xffd23a), 22, 280, 7, 0.6f); regista.Bersaglio();
    }
    void StatoExtra(json& j) const override {
        json a = json::array();
        for (auto& f : frutti) a.push_back(f.cade || f.via ? 1 : 0);
        j["fruttiCaduti"] = a;
    }
    void RipristinaExtra(const json& j) override {
        if (j.contains("fruttiCaduti") && j["fruttiCaduti"].is_array())
            for (size_t i = 0; i < frutti.size() && i < j["fruttiCaduti"].size(); i++) if (j["fruttiCaduti"][i].get<int>()) frutti[i].via = true;
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        Vector2 pe = { ex, ey - AltE() * 0.5f };
        if (st == ARIA || st == ACQUA) return p;
        // pericoli vicini
        auto Minaccia = [&](float x, float y) {
            for (auto& g : granchi) if (!g.cade && std::fabs(g.x - x) < 30 && (g.y - y) * g.v < 0 && std::fabs(g.y - y) < 190) return true;
            for (auto& u : uccelli) if (std::fabs(u.y - y) < 90 && (x - u.x) * u.dir > -40 && (x - u.x) * u.dir < 280) return true;
            return false;
        };
        if (st == RAMO) {
            const Ramo& rm = rami[ramoE];
            if (ramoE == 2) { p.x = 1; return p; }
            // la liana piu' a destra raggiungibile da qui
            int best = -1; float bx = -1;
            for (size_t i = 0; i < liane.size(); i++) {
                const Liana& l = liane[i];
                if (l.x > rm.x1 - 10 && l.x < rm.x2 + 10 && l.y2 > rm.y - 60 && l.y1 < rm.y - 30 && l.x > bx) { bx = l.x; best = (int)i; }
            }
            if (best >= 0 && bx > ex - 300) {
                if (std::fabs(bx - ex) > 12) { p.x = bx > ex ? 1.0f : -1.0f; return p; }
                if (!Minaccia(bx, ey - 60)) p.y = -1;
                return p;
            }
            // liane che scendono da questo ramo (in cima a sinistra)
            best = -1; bx = -1;
            for (size_t i = 0; i < liane.size(); i++) {
                const Liana& l = liane[i];
                if (l.x > rm.x1 - 10 && l.x < rm.x2 + 10 && l.y1 <= rm.y + 30 && l.y2 > rm.y + 80 && l.x > bx) { bx = l.x; best = (int)i; }
            }
            if (best >= 0) {
                if (std::fabs(bx - ex) > 12) { p.x = bx > ex ? 1.0f : -1.0f; return p; }
                p.y = 1; return p;
            }
            // nessuna liana dal ramo: salta verso destra dal bordo
            if (ex < rm.x2 - 24) { p.x = 1; return p; }
            p.x = 1; p.fuoco = p.fuocoP = true; return p;
        }
        // sulla liana
        const Liana& l = liane[lianaE];
        if (l.x >= xCimaA - 10) { p.y = -1; if (Minaccia(ex, pe.y)) { int k = LianaDiLato(lianaE, -1); if (k < 0) k = LianaDiLato(lianaE, 1); if (k >= 0) p.x = liane[k].x > ex ? 1.0f : -1.0f; } return p; }
        if (Minaccia(ex, pe.y)) {
            int k = LianaDiLato(lianaE, 1); if (k < 0) k = LianaDiLato(lianaE, -1);
            if (k >= 0 && !Minaccia(liane[k].x, pe.y)) { p.x = liane[k].x > ex ? 1.0f : -1.0f; return p; }
            // salta via, verso la liana piu' vicina senza granchi
            for (int s : { 1, -1 }) for (size_t i = 0; i < liane.size(); i++) {
                float d = (liane[i].x - ex) * s;
                if (d > 70 && d < 240 && ey > liane[i].y1 + 60 && ey < liane[i].y2 + 40 && !Minaccia(liane[i].x, pe.y)) { p.x = (float)s; p.fuoco = p.fuocoP = true; return p; }
            }
            p.y = 1; return p;
        }
        // un frutto vicino sopra con nemici sotto: prendilo
        // altezza di viaggio: un po' sopra il fondo della prossima liana a destra
        int prossima = -1; float pd = 1e9f;
        for (size_t i = 0; i < liane.size(); i++) { float d = liane[i].x - ex; if (d > 1 && d < pd) { pd = d; prossima = (int)i; } }
        if (prossima < 0) { p.y = -1; return p; }
        if (pd < 72) {
            if (ey < liane[prossima].y1 + 30) { p.y = 1; return p; }
            if (ey > liane[prossima].y2 - 10) { p.y = -1; return p; }
            p.x = 1; return p;
        }
        // salto: parti un po' sopra l'altezza giusta
        float meta = std::min(liane[prossima].y2 - 60, l.y2 - 10);
        meta = std::max(meta, std::max(liane[prossima].y1, l.y1) + 140);
        float yd = meta - pd * 0.55f;
        yd = std::max(l.y1 + 40, std::min(l.y2 - 4, yd));
        if (ey > yd + 18) { p.y = -1; return p; }
        if (ey < yd - 40) { p.y = 1; return p; }
        if (Minaccia(liane[prossima].x, meta - AltE() * 0.5f) || Minaccia(liane[prossima].x, meta - AltE() * 0.5f - 120)) return p;   // aspetta
        p.x = 1; p.fuoco = p.fuocoP = true; return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x9ad8f0));
        if (!SfondoProprio()) {
            Color basso = { (unsigned char)(cielo.r * 0.55f), (unsigned char)(cielo.g * 0.8f), (unsigned char)(cielo.b * 0.6f), 255 };
            DrawRectangleGradientV(0, 0, 1920, 1080, cielo, basso);
            Caso r; r.Semina(91 + livello);
            for (int i = 0; i < 14; i++) {   // alberi lontani
                float x = i * 150.0f + r.F() * 60, h = 380 + r.F() * 260;
                Color c = { (unsigned char)(cielo.r * 0.45f), (unsigned char)(cielo.g * 0.65f), (unsigned char)(cielo.b * 0.5f), 200 };
                DrawRectangleRec({ x - 14, 1080 - h, 28, h }, c);
                DrawCircleV({ x, 1080 - h }, 90 + r.F() * 40, c);
            }
            // chioma in alto
            for (int i = 0; i < 26; i++) DrawCircleV({ i * 78.0f, yTop - 60 + std::sin(i * 1.7f) * 20 }, 90, Hex(0x2a6a3a));
            for (int i = 0; i < 26; i++) DrawCircleV({ i * 78.0f + 30, yTop - 90 + std::cos(i * 1.3f) * 16 }, 60, Hex(0x3a8a4a));
        }
        // fiume
        for (int i = 0; i < 3; i++) DrawRectangleGradientV(0, (int)yAcqua - 10 + i * 4, 1920, 1080 - (int)yAcqua + 10, Hex(0x3a8ad8, 160), Hex(0x1a4a8a, 230));
        for (int i = 0; i < 20; i++) { float x = std::fmod(i * 120 + tempo * 40, 2000.0f) - 40; DrawLineEx({ x, yAcqua + 8 + (i % 3) * 10 }, { x + 50, yAcqua + 8 + (i % 3) * 10 }, 3, Hex(0xbfe8ff, 150)); }
        // liane
        for (auto& l : liane) {
            for (float y = l.y1; y < l.y2; y += 16) {
                float w = std::sin(y * 0.021f + l.x) * 4, w2 = std::sin((y + 16) * 0.021f + l.x) * 4;
                materia::Asta({ l.x + w, y }, { l.x + w2, std::min(l.y2, y + 17) }, 11, Hex(0x5a7a34)); materia::Asta({ l.x - w * 0.8f, y }, { l.x - w2 * 0.8f, std::min(l.y2, y + 17) }, 6, Hex(0x7a9a44));
                int q = (int)((y - l.y1) / 16); if (q % 4 == 1) { float d = (q / 4) % 2 ? 1.0f : -1.0f, o = std::sin(tempo * 1.3f + y) * 5; for (int h = 0; h < 2; h++) DrawTriangle({ l.x + d * 4, y + 6 }, h ? Vector2{ l.x + d * 34, y + 14 + o } : (d > 0 ? Vector2{ l.x + 18, y + 20 } : Vector2{ l.x - 16, y - 2 }), h ? (d > 0 ? Vector2{ l.x + 16, y - 2 } : Vector2{ l.x - 18, y + 20 }) : Vector2{ l.x + d * 34, y + 14 + o }, h ? Hex(0x5a9a3a) : Hex(0x3a7428)); }
            }
            DrawCircleV({ l.x, l.y2 }, 6, Hex(0x3a7a2a));
        }
        // rami
        for (size_t k = 0; k < rami.size(); k++) {
            const Ramo& rm = rami[k];
            bool riva = k == 0;
            materia::Ombra({ rm.x1, rm.y + 8, rm.x2 - rm.x1, 26 }, 0.35f, 22);
            if (riva) { materia::Lastra(materia::TERRA, { rm.x1, rm.y, rm.x2 - rm.x1, 1090 - rm.y }, Hex(0x8a6a44), { 0, 0 }, 1, 6, 0.4f); materia::Ciglio(materia::ERBA, rm.x1, rm.x2, rm.y + 2, 0, Hex(0x6aa040), 34); }
            else { materia::Lastra(materia::TRONCHI, { rm.x1, rm.y, rm.x2 - rm.x1, 28 }, Hex(0x9a7048), { rm.x1, k * 60.0f }, 0.5f, 8, 0.4f); materia::Ciglio(materia::MUSCHIO, rm.x1, rm.x2, rm.y + 1, (float)k * 90, Hex(0x5a9a3a), 22); }
        }
        // gabbia con la mamma, Gracchio, la chiave
        arcade::Sprite(tMamma, xGabbia, yTop - 70, 0.55f);
        arcade::Sprite(tGabbia, xGabbia, yTop - 72, 0.62f);
        arcade::Sprite(tGracchio > 0 ? gracchio.A(tempo, 20) : gracchioFermo.A(tempo, 5), xGabbia + 170, yTop - 54, 0.5f, 0, WHITE, true);
        arcade::Sprite(tChiaveT, xChiave, yTop - 46 + std::sin(tempo * 3) * 6, 0.6f);
        // frutti
        for (auto& f : frutti) {
            if (f.via) continue;
            float x = f.cade ? f.x : liane[f.liana].x;
            cose::Disegna(f.tipo == 0 ? cose::MELA : f.tipo == 1 ? cose::BANANA : cose::UVA, { x, f.y }, 72);
        }
        // granchi
        for (size_t i = 0; i < granchi.size(); i++) {
            const Granchio& g = granchi[i];
            if (!DisegnaGrafica(Elem("nemici", g.tipo), { g.x, g.y }, 70, "corsa|fermo", tempo))
                arcade::Sprite(ragno[std::min(2, g.tipo)].A(tempo + i * 0.1f, 14), g.x, g.y, 0.36f, g.cade ? tempo * 300 : (g.v > 0 ? 90.0f : -90.0f));
        }
        for (size_t i = 0; i < uccelli.size(); i++) {
            const Uccello& u = uccelli[i];
            if (!DisegnaGrafica(Elem("nemici", u.tipo), { u.x, u.y }, 70, "corsa|fermo", tempo, u.dir < 0))
                arcade::Sprite(uccello[std::min(2, u.tipo)].A(tempo + i * 0.1f, 20), u.x, u.y, 0.42f, u.tuffo ? u.dir * 30.0f : 0.0f, WHITE, u.dir < 0);
        }
        // Liana
        float sc = AltE() / 236.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : st == LIANA ? "sale" : st == ARIA ? "salto" : "corsa|fermo";
        if (!EroeProprio({ ex, ey - AltE() * 0.5f }, AltE(), an, vista < 0)) {
            Texture2D te = InMorte() ? colpita.A(tempo) : InFesta() ? festa.A(tempo, 9) : st == LIANA ? sale.A(ey / 170, 6) : st == ARIA || st == ACQUA ? salta.A(0) : std::fabs(padX) > 0.4f ? corre.A(tempo, 13) : ferma.A(tempo, 4);
            float rot = InMorte() ? std::sin(tempo * 20) * 20 : 0;
            arcade::Sprite(te, ex, ey - 118 * sc, sc, rot, WHITE, vista < 0);
        }
    }
    void Aggiorna(float dt, const Pad& p) override { padX = p.x; Sala::Aggiorna(dt, p); }
    void HudExtra() override {}
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(ferma.A(0), x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaLiana() { return std::unique_ptr<GiocoArcade>(new LianaGioco()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaLiana() { return sala::CreaLiana(); }
}  // namespace arcade
