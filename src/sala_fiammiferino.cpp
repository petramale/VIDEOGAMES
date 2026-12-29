// FIAMMIFERINO E LE MICCE - salti altissimi, planate e petardi da spegnere in ordine (genere dei salti a mantello, 1984).
// Gioco originale di Mario Petramale - Elvantis.
//
// La notte della festa del paese qualcuno ha acceso le micce di tutti i petardi! Fiammiferino, col suo mantello,
// salta altissimo, plana e spegne i petardi uno a uno. Uno solo alla volta ha la miccia accesa: prenderli
// nell'ordine giusto (sempre quello acceso) da' un premio grande a fine livello. I Gufetti di latta camminano
// sulle piattaforme e, toccato il fondo, diventano Pipistrelli che inseguono; le Trottole rimbalzano.
// La Stella blu trasforma per un po' tutti i nemici in monete.
#include "sala_guerra.h"
#include "cose.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Piatta { float x, y, w; };
struct Petardo { float x, y; bool preso = false; };
struct Nemico { int tipo = 0; Vector2 p{}, v{}; int forma = 0; float t = 0, nasce = 0.8f; bool aTerra = false; bool via = false; float muta = 0; };

const char* NOMI_N[3] = { "Gufetto di latta", "Pipistrello", "Trottola" };
const char* COL_N[3] = { "#a8b0c8", "#7a4ad8", "#e8a03a" };

class Fiammiferino : public Sala {
public:
    const char* Nome() const override { return "fiammiferino"; }
    std::string Titolo() const override { return "Fiammiferino e le Micce"; }
    std::string NomeEroe() const override { return "Fiammiferino"; }
    const char* Missione() const override { return "Spegni tutti i petardi: prima quello con la miccia accesa!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra: corri e guida in aria. Spazio / A / clic: salta (con Su ancora piu' in alto)",
                 "In aria: tieni premuto il salto per planare piano piano col mantello",
                 "Prendi sempre il petardo con la miccia accesa: in ordine valgono il doppio e un premio finale",
                 "La Stella blu trasforma i nemici in monete per qualche secondo" };
    }
    json GeneralePredefinito() const override {
        return { { "mantello", "#3a6ad8" }, { "testa", "#e8342a" }, { "velocitaEroe", 380 }, { "salto", 1150 }, { "puntiPetardo", 100 }, { "puntiAcceso", 200 },
                 { "premioOrdine", 10000 }, { "stella", 6 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("mantello", "Colore del mantello"), Cn("testa", "Colore della testa"), N("velocitaEroe", "Velocita' (pixel al secondo)", 150, 700, 5),
                             N("salto", "Forza del salto", 700, 1800, 10), N("puntiPetardo", "Punti di un petardo", 0, 2000, 10), N("puntiAcceso", "Punti del petardo acceso", 0, 5000, 10),
                             N("premioOrdine", "Premio se li prendi tutti in ordine", 0, 100000, 500), N("stella", "Secondi della Stella blu", 1, 20, 0.5, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Piazza del Paese", "Il Campanile", "Il Castello in Festa", "Il Porto dei Fuochi", "La Collina delle Lanterne",
                                 "Il Ponte di Pietra", "La Fiera", "Il Faro", "Le Mura Antiche", "Il Gran Finale" };
        const char* cieli[10] = { "#1a2a5a", "#2a1a4a", "#1a3a4a", "#0a1a3a", "#2a2a5a", "#3a1a3a", "#1a2a3a", "#0a2a4a", "#2a1a2a", "#3a2a5a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "petardi", 24 }, { "piattaforme", 4 + k % 3 }, { "gufetti", std::min(6, 2 + k / 2) },
                          { "trottole", k < 2 ? 0 : 1 + k / 4 }, { "arrivi", std::max(1.5, 4.0 - 0.25 * k) }, { "velNemici", 110 + 10 * k }, { "cielo", cieli[k] },
                          { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Disposizione (0 = nuova ogni partita)", 0, 99999, 1), N("petardi", "Petardi", 6, 40, 1), N("piattaforme", "Piattaforme", 0, 10, 1),
                             N("gufetti", "Gufetti in gioco insieme", 0, 10, 1), N("trottole", "Trottole in gioco insieme", 0, 6, 1),
                             N("arrivi", "Secondi fra un nemico e l'altro", 0.5, 10, 0.1, "%.1f"), N("velNemici", "Velocita' dei nemici", 40, 400, 5), Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true,
                                   "Il 1o cammina sulle piattaforme e in fondo diventa il 2o, che vola e insegue. Il 3o rimbalza sulle pareti.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti come moneta", 0, 5000, 10) }),
                                   3, 3, "Nemico"));
        json s = json::array();
        for (int k = 0; k < 3; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", k == 1 ? 80 : 100 }, { "punti", 300 + k * 200 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "fi_salto", "Salto" }, { "fi_petardo", "Petardo spento" }, { "fi_acceso", "Petardo acceso spento" }, { "fi_stella", "Stella blu" },
                 { "fi_moneta", "Nemico moneta" }, { "fi_muta", "Il gufetto diventa pipistrello" }, { "fi_plana", "Planata" } };
    }
    void CreaSuoni() override {
        CreaSuono("fi_salto", 0.3f, [](float t) { return 0.2f * Onda(0, (300 + 1200 * t) * t) * Inviluppo(t, 0, 0.3f, 1.4f); });
        CreaSuono("fi_petardo", 0.15f, [](float t) { return 0.2f * Onda(3, 1319 * t) * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("fi_acceso", 0.35f, [](float t) { static const float m[] = { 1319, 1760, 2093 }; int n = std::min(2, (int)(t * 10)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.35f, 1.2f); });
        CreaSuono("fi_stella", 0.9f, [](float t) { static const float m[] = { 523, 659, 784, 1047, 784, 1047, 1319 }; int n = std::min(6, (int)(t * 8)); return 0.2f * Onda(0, m[n] * t) * Inviluppo(t, 0, 0.9f, 1.1f); });
        CreaSuono("fi_moneta", 0.3f, [](float t) { return 0.2f * Onda(0, (t < 0.07f ? 988 : 1568) * t) * Inviluppo(t, 0, 0.3f, 1.3f); });
        CreaSuono("fi_muta", 0.4f, [](float t) { return 0.2f * Onda(1, (200 + 600 * t) * t) * Inviluppo(t, 0, 0.4f, 1.3f); });
        CreaSuono("fi_plana", 0.2f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.1f; return 0.15f * y * Inviluppo(t, 0.05f, 0.2f, 1); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Fiammiferino - Tema", 152, 8, "E5:1 G5:1 C6:1 G5:1 A5:1 F5:1 D5:2 E5:1 G5:1 B5:1 G5:1 C6:2 G5:2 A5:1 C6:1 E6:1 C6:1 D6:1 B5:1 G5:1 B5:1 C6:4",
                    "C4:1 E4:1 G4:1 E4:1 F4:1 A4:1 G4:1 B4:1", "C2:1 G2:1 C3:1 G2:1 F2:1 C3:1 G2:1 D3:1", "K.hKS.hKK.hKS.hS", 0, 1),
            Componi("Fiammiferino - La festa", 166, 8, "G5:1 A5:1 B5:1 D6:1 B5:1 A5:1 G5:2 E5:1 G5:1 A5:1 G5:1 E5:2 D5:2 G5:1 B5:1 D6:1 G6:1 F#6:1 D6:1 A5:1 F#5:1 G5:4",
                    "G4:1 B4:1 D5:1 B4:1 C4:1 E4:1 D4:1 F#4:1", "G2:1 D3:1 G2:1 D3:1 C2:1 G2:1 D2:1 A2:1", "K.hhS.hKK.hhS.hS", 3, 1),
            Componi("Fiammiferino - La notte", 120, 8, "D5:2 F5:1 A5:1 D6:2 C6:1 A5:1 Bb5:2 G5:2 A5:1 F5:1 D5:2 E5:1 G5:1 Bb5:1 A5:1 G5:1 E5:1 C#5:1 E5:1 D5:4",
                    "D4:2 A3:2 Bb3:2 G3:2 D4:2 A3:2 G3:2 A3:2", "D2:1 A2:1 Bb1:1 F2:1 D2:1 A2:1 G1:1 A1:1", "K.h.S.h.K.h.S.hh"),
            Componi("Fiammiferino - Gran finale", 178, 8, "C6:1 D6:1 E6:1 G6:1 E6:1 D6:1 C6:1 A5:1 G5:1 A5:1 C6:1 E6:1 D6:2 G5:2 A5:1 C6:1 F6:1 E6:1 D6:1 B5:1 G5:1 B5:1 C6:4",
                    "C4:1 E4:1 G4:1 E4:1 A3:1 C4:1 E4:1 C4:1", "C2:1 C3:1 C2:1 C3:1 A1:1 A2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Piatta> piatte;
    std::vector<Petardo> petardi;
    std::vector<int> ordine;          // la sequenza delle micce accese
    int acceso = -1, inOrdine = 0, presi = 0, catena = 0;
    std::vector<Nemico> nemici;
    float tArrivo = 2, tStella = 0, tMonete = 0;
    Vector2 stella{}, vStella{}; bool stellaFuori = false; int stelleUsate = 0;
    float ex = 960, ey = 1030, vx = 0, vy = 0; bool aTerra = true, plana = false; int vista = 1; float padX = 0;
    static constexpr float YF = 1030, XA = 40, XB = 1880, AE = 104;
    Texture2D tEroe[13]{};      // 0..7 corsa, 8 fermo, 9 salto, 10 plana, 11 colpito, 12 festa
    Texture2D tPet{}, tPetAcc{}, tStellaT{}, tCase[5]{}, tLamp{}; Girevole gGufo; Moviola mPipi, mTrot;
    std::string firma;

    // ---------------- grafica ----------------
    // Fiammiferino: un acrobata coi capelli color fiamma e il mantello
    static Persona Acrobata(const std::string& capelli, const std::string& mantello) {
        Persona p; p.capelli = capelli; p.stileCapelli = 3; p.maglia = "#f2ead8"; p.pantaloni = "#2c2c3c"; p.scarpe = "#7a3a1c"; p.cintura = "#e8b83a"; p.gilet = "#7a2a24"; p.sciarpa = mantello; p.guanti = "#4a2a1a"; return p;
    }
    void PreparaGrafica() override {
        std::string mant = Esa(ColoreDi(Gen(), "mantello", Hex(0x3a6ad8))), te = Esa(ColoreDi(Gen(), "testa", Hex(0xe8342a)));
        std::string f = mant + te; Color cn[3];
        for (int k = 0; k < 3; k++) { cn[k] = ColoreDi(Elem("nemici", k), "colore", Hex(0xa8b0c8)); f += Esa(cn[k]); }
        if (f == firma && tStellaT.id) return;
        firma = f;
        Persona p = Acrobata(te, mant);
        for (int i = 0; i < 13; i++) { Libera(tEroe[i]); tEroe[i] = Dipinto(256, 256, [&](K& c) { if (i < 8) DipingiPersona(c, p, 1, i / 8.0f); else if (i == 8) DipingiPersona(c, p, 0, 0); else if (i == 9) DipingiPersona(c, p, 2, 0.4f); else if (i == 10) DipingiPersona(c, p, 2, 0.9f); else if (i == 11) DipingiPersona(c, p, 3, 0.5f); else DipingiPersona(c, p, 4, 0.5f); }); }
        { mezzi::Tinte t; t.corpo = cn[0]; t.ali = Mescola(cn[0], WHITE, 0.6f); gGufo.sbieco = 32; gGufo.Mezzo(mezzi::GUFO, t, 2, 0.98f, 0.16f, 224, 10, 6); }
        mPipi.Bestia(B_PIPISTRELLO, cn[1], Mescola(cn[1], BLACK, 0.45f), 1, 8);
        for (auto& t : mTrot.v) Libera(t);
        mTrot.v.clear();
        for (int i = 0; i < 8; i++) mTrot.v.push_back(cose::Fotografa([&](scu::Modello& M) {      // la trottola di latta, a spicchi
            Color c = cn[2]; float fa = i / 8.0f * PI_F / 2; scu::Pelle& p = M.Nuova(scu::METALLO, 0.020f, 0.18f, 0.3f); p.Uovo(0, { 0, 0.10f, 0 }, { 0.52f, 0.24f, 0.52f }, c, 0.04f); p.Arto(0, { 0, 0.02f, 0 }, { 0, -0.52f, 0 }, 0.40f, 0.05f, c, 0.06f); p.Arto(0, { 0, -0.50f, 0 }, { 0, -0.68f, 0 }, 0.045f, 0.012f, { 200, 206, 216, 255 }, 0.01f);
            p.dipingi = [=](Vector3 q, Vector3, Color b) { if (std::fabs(q.y - 0.10f) < 0.035f) return Color{ 240, 196, 60, 255 }; if (q.y < -0.48f) return b; float a = std::atan2(q.z, q.x) + fa + q.y * 1.6f, u = std::sin(a * 4); return u > 0 ? b : Mescola(b, Hex(0xfff4e0), 0.85f); };
            scu::Pelle& m = M.Nuova(scu::CUOIO, 0.018f, 0.4f, 0.4f); m.Arto(0, { 0, 0.30f, 0 }, { 0, 0.62f, 0 }, 0.055f, 0.045f, { 130, 78, 40, 255 }, 0.01f); m.Palla(0, { 0, 0.66f, 0 }, 0.085f, { 200, 60, 44, 255 }, 0.02f);
        }, 0.78f, 0, 16, 192));
        { mezzi::Tinte t; t.corpo = Hex(0xd8302a); Libera(tPet); tPet = mezzi::Quadro(112, 128, mezzi::PETARDO, t, 20, 16, 0.98f); t.fase = 1; Libera(tPetAcc); tPetAcc = mezzi::Quadro(112, 128, mezzi::PETARDO, t, 20, 16, 0.98f); }
        Libera(tStellaT); tStellaT = mezzi::Quadro(160, 160, mezzi::STELLA, { Hex(0x5aa8ff) }, 0, 8, 0.96f);
        const unsigned MU[5] = { 0xd8b890, 0xc8805a, 0xe0d0b0, 0xa8b8c0, 0xd0a0a0 }, TE[5] = { 0x9a3a2a, 0x5a4a4a, 0xa85030, 0x4a4a5a, 0x7a3030 };
        for (int k = 0; k < 5; k++) { mezzi::Tinte t; t.corpo = Hex(MU[k]); t.ali = Hex(TE[k]); t.vetro = Hex(0xffd88a); t.altro = Hex(k % 2 ? 0x3a6a5a : 0x7a3a2a); Libera(tCase[k]); tCase[k] = mezzi::Quadro(420, 460, mezzi::CASA, t, k % 2 ? 62 : 118, 6, 0.99f); }
        Libera(tLamp); tLamp = mezzi::Quadro(160, 420, mezzi::LAMPIONE, { Hex(0x2a2e38) }, 30, 6, 0.99f);
    }
    // il mantello: un telo che prende il vento della corsa e del volo
    void Mantello(Color c) const {
        float vs = vista < 0 ? -1.0f : 1.0f; Vector2 a{ ex - vs * 7, ey - AE * 0.80f }, d = plana ? Vector2{ -vs, 0.30f + 0.12f * std::sin(tempo * 4) } : Vector2{ -vx * 0.0024f - vs * 0.28f, 1.0f - vy * 0.0016f };
        float l = std::max(0.2f, std::sqrt(d.x * d.x + d.y * d.y)); d = { d.x / l, d.y / l }; Vector2 n{ -d.y, d.x }; float lu = AE * (plana ? 0.72f : 0.58f), fo = std::min(1.0f, (std::fabs(vx) + std::fabs(vy)) / 600);
        const int U = 10, W = 7; Vector2 q[U + 1][W + 1]; Color k[U + 1][W + 1];
        for (int i = 0; i <= U; i++) for (int j = 0; j <= W; j++) {
            float u = (float)i / U, v = (float)j / W - 0.5f, la = AE * (0.15f + 0.42f * std::sin(u * 1.35f)) * (plana ? 1.2f : 1), on = std::sin(u * 5.5f - tempo * (5 + 6 * fo) + v * 2) * AE * 0.055f * u * (0.5f + fo);
            q[i][j] = { a.x + d.x * lu * u + n.x * (v * la + on), a.y + d.y * lu * u + n.y * (v * la + on) + (plana ? AE * 0.16f * std::sin(u * PI_F) * -1 + AE * 0.10f * u * u : 0) };
            float s = std::sin(v * 17 + u * 2.5f + std::sin(tempo * 3) * 0.6f) * 0.5f + 0.35f * std::cos(u * 5.5f - tempo * (5 + 6 * fo) + v * 2); k[i][j] = s > 0 ? Mescola(c, WHITE, 0.30f * s) : Mescola(c, BLACK, 0.55f * -s); if (i == U) k[i][j] = Mescola(k[i][j], Hex(0xf0c850), 0.75f);
        }
        rlSetTexture(0); rlDisableBackfaceCulling(); rlBegin(RL_TRIANGLES);
        auto V = [&](int i, int j) { rlColor4ub(k[i][j].r, k[i][j].g, k[i][j].b, 255); rlVertex2f(q[i][j].x, q[i][j].y); };
        for (int i = 0; i < U; i++) for (int j = 0; j < W; j++) { V(i, j); V(i + 1, j); V(i + 1, j + 1); V(i, j); V(i + 1, j + 1); V(i, j + 1); }
        rlEnd(); rlDrawRenderBatchActive(); rlEnableBackfaceCulling();
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 71 : seme * 7919 + (uint64_t)livello * 131 + 43);
        piatte.clear();
        int np = std::max(0, std::min(10, IntDi(Liv(), "piattaforme", 4)));
        for (int t = 0; (int)piatte.size() < np && t < 400; t++) {
            Piatta q; q.w = 200 + r.F() * 220; q.x = 120 + r.F() * (1680 - q.w); q.y = 300 + r.F() * 560;
            bool ok = true;
            for (auto& o : piatte) if (q.x < o.x + o.w + 80 && q.x + q.w > o.x - 80 && std::fabs(q.y - o.y) < 170) ok = false;
            if (ok) piatte.push_back(q);
        }
        // petardi: a gruppi sulle piattaforme e nel cielo
        petardi.clear();
        int nb = std::max(6, std::min(40, IntDi(Liv(), "petardi", 24)));
        for (int t = 0; (int)petardi.size() < nb && t < 2000; t++) {
            Petardo b;
            if (!piatte.empty() && r.P(0.45f)) { const Piatta& q = piatte[r.I(0, (int)piatte.size() - 1)]; b.x = q.x + 30 + r.F() * (q.w - 60); b.y = q.y - 50; }
            else { b.x = 100 + r.F() * 1720; b.y = HUD + 110 + r.F() * 820; }
            bool ok = true;
            for (auto& o : petardi) if (std::fabs(o.x - b.x) < 80 && std::fabs(o.y - b.y) < 80) ok = false;
            for (auto& q : piatte) if (b.x > q.x - 30 && b.x < q.x + q.w + 30 && b.y > q.y - 40 && b.y < q.y + 50) ok = false;
            if (ok) petardi.push_back(b);
        }
        // l'ordine delle micce: un giro vicino-vicino partendo da uno a caso
        ordine.clear();
        std::vector<bool> usato(petardi.size(), false);
        int cur = r.I(0, (int)petardi.size() - 1);
        for (size_t k = 0; k < petardi.size(); k++) {
            ordine.push_back(cur); usato[cur] = true;
            int best = -1; float bd = 1e9f;
            for (size_t i = 0; i < petardi.size(); i++) if (!usato[i]) { float d = Vector2Distance({ petardi[i].x, petardi[i].y }, { petardi[cur].x, petardi[cur].y }) * (0.8f + r.F() * 0.4f); if (d < bd) { bd = d; best = (int)i; } }
            if (best < 0) break;
            cur = best;
        }
        acceso = -1; inOrdine = 0; presi = 0; stelleUsate = 0;
        Rinasci();
    }
    void Rinasci() override {
        ex = 960; ey = YF; vx = vy = 0; aTerra = true; plana = false; vista = 1;
        nemici.clear(); tArrivo = 2.0f; tMonete = 0; stellaFuori = false; tStella = 0;
    }
    int ProssimoAcceso() const { for (int i : ordine) if (!petardi[i].preso) return i; return -1; }

    // ---------------- gioco ----------------
    bool SuPiatta(float x, float yPrima, float yDopo, float& yAtt) const {
        if (yPrima <= YF && yDopo >= YF) { yAtt = YF; return true; }
        for (auto& q : piatte) if (x > q.x - 10 && x < q.x + q.w + 10 && yPrima <= q.y + 1 && yDopo >= q.y) { yAtt = q.y; return true; }
        return false;
    }
    bool Sostegno(float x, float y) const {
        if (std::fabs(y - YF) < 2) return true;
        for (auto& q : piatte) if (x > q.x - 10 && x < q.x + q.w + 10 && std::fabs(y - q.y) < 2) return true;
        return false;
    }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 380);
        int dir = p.x > 0.4f ? 1 : p.x < -0.4f ? -1 : 0;
        if (dir) vista = dir;
        tMonete = std::max(0.0f, tMonete - dt);
        // ---- eroe ----
        if (aTerra) {
            vx = dir * ve;
            if (!Sostegno(ex, ey)) aTerra = false;
            if (p.fuocoP) { vy = -NumDi(Gen(), "salto", 1150) * (p.y < -0.5f ? 1.25f : 1.0f); aTerra = false; Suona("fi_salto"); }
        } else {
            vx += (dir * ve * 0.9f - vx) * std::min(1.0f, dt * 6);
            if (p.fuocoP && vy < -200) vy = -200;            // ferma la salita
            plana = p.fuoco && vy > 0;
            vy += 1900 * dt;
            if (plana) vy = std::min(vy, 110.0f);
        }
        float prima = ey;
        ex = std::max(XA, std::min(XB, ex + vx * dt));
        if (!aTerra) {
            ey += vy * dt;
            if (ey < HUD + 70) { ey = HUD + 70; vy = std::max(vy, 0.0f); }
            float ya;
            if (vy >= 0 && SuPiatta(ex, prima, ey, ya)) { ey = ya; vy = 0; aTerra = true; plana = false; }
            // sotto una piattaforma: la testa batte
            if (vy < 0) for (auto& q : piatte) if (ex > q.x && ex < q.x + q.w && prima - AE >= q.y + 20 && ey - AE < q.y + 20) { ey = q.y + 20 + AE; vy = 0; }
        }
        Vector2 pe = { ex, ey - AE * 0.5f };
        // ---- petardi ----
        if (acceso < 0 || petardi[acceso].preso) acceso = -1;
        for (int i = 0; i < (int)petardi.size(); i++) {
            Petardo& b = petardi[i];
            if (b.preso || Vector2Distance({ b.x, b.y }, pe) > 62) continue;
            b.preso = true; presi++;
            bool eraAcceso = i == acceso || (acceso < 0 && presi == 1);
            if (eraAcceso) { inOrdine++; Suona("fi_acceso"); Punti(IntDi(Gen(), "puntiAcceso", 200) * (1 + livello / 3), { b.x, b.y - 40 }, Hex(0xffe066), 36); }
            else { Suona("fi_petardo"); Punti(IntDi(Gen(), "puntiPetardo", 100), { b.x, b.y - 40 }, Hex(0xffffff), 30); }
            if (eraAcceso || acceso < 0) {
                // si accende il prossimo nell'ordine dopo questo
                int pos = (int)(std::find(ordine.begin(), ordine.end(), i) - ordine.begin());
                acceso = -1;
                for (size_t k = 1; k <= ordine.size(); k++) { int j = ordine[(pos + k) % ordine.size()]; if (!petardi[j].preso) { acceso = j; break; } }
            }
            regista.Bersaglio();
            part.Esplosione({ b.x, b.y }, eraAcceso ? Hex(0xffd040) : Hex(0xff8a8a), 14, 220, 6, 0.5f);
            // la Stella blu
            int soglia = (int)petardi.size() / 3;
            if (!stellaFuori && stelleUsate < 2 && presi >= soglia * (stelleUsate + 1)) { stellaFuori = true; stella = { 960, HUD + 120 }; vStella = { 180, 140 }; tStella = 12; }
        }
        // ---- stella ----
        if (stellaFuori) {
            tStella -= dt;
            stella = Vector2Add(stella, Vector2Scale(vStella, dt));
            if (stella.x < 60 || stella.x > 1860) vStella.x = -vStella.x;
            if (stella.y < HUD + 60 || stella.y > YF - 40) vStella.y = -vStella.y;
            if (Vector2Distance(stella, pe) < 70) { stellaFuori = false; stelleUsate++; tMonete = NumDi(Gen(), "stella", 6); Suona("fi_stella"); Scritta2("MONETE!", { stella.x, stella.y - 40 }, Hex(0x9ad8ff), 42, 1.2f); }
            if (tStella <= 0) { stellaFuori = false; stelleUsate++; }
        }
        // ---- nemici ----
        tArrivo -= dt;
        int maxG = std::max(0, std::min(10, IntDi(Liv(), "gufetti", 3))), maxT = std::max(0, std::min(6, IntDi(Liv(), "trottole", 0)));
        int nG = 0, nT = 0; for (auto& n : nemici) { if (n.tipo == 2) nT++; else nG++; }
        if (tArrivo <= 0) {
            tArrivo = NumDi(Liv(), "arrivi", 3) * (0.8f + caso.F() * 0.4f) / (0.85f + 0.3f * regista.sfida);
            Nemico n;
            if (nT < maxT && (nG >= maxG || caso.P(0.3f))) { n.tipo = 2; n.p = { 960, HUD + 90 }; float a = caso.F() * PI_F; n.v = { std::cos(a) * 1, std::sin(a) * 0.6f + 0.4f }; }
            else if (nG < maxG) { n.tipo = 0; n.p = { 300 + caso.F() * 1320, HUD + 90 }; n.v = { caso.P(0.5f) ? 1.0f : -1.0f, 0 }; }
            else n.via = true;
            if (!n.via) nemici.push_back(n);
        }
        float vn = NumDi(Liv(), "velNemici", 120) * vel;
        for (auto& n : nemici) {
            if (n.via) continue;
            if (n.nasce > 0) { n.nasce -= dt; continue; }
            float v = vn * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f * (0.85f + 0.3f * regista.sfida);
            n.t += dt;
            if (n.tipo == 0) {   // cammina e cade
                float prima2 = n.p.y;
                n.p.x += n.v.x * v * dt;
                if (n.p.x < XA || n.p.x > XB) n.v.x = -n.v.x;
                if (!n.aTerra) { n.v.y += 1500 * dt; n.p.y += n.v.y * dt; float ya; if (n.v.y > 0 && SuPiatta(n.p.x, prima2, n.p.y, ya)) { n.p.y = ya; n.v.y = 0; n.aTerra = true; } }
                else if (!Sostegno(n.p.x, n.p.y)) n.aTerra = false;
                if (n.aTerra && std::fabs(n.p.y - YF) < 2) { n.muta += dt; if (n.muta > 2.5f) { n.tipo = 1; Suona("fi_muta"); n.v = { 0, -1 }; } }
            } else if (n.tipo == 1) {   // pipistrello: insegue piano piano
                Vector2 d = Vector2Subtract(pe, n.p);
                float l = Vector2Length(d);
                if (l > 1) { Vector2 dd = Vector2Scale(d, 1 / l); n.v = Vector2Lerp(n.v, dd, std::min(1.0f, dt * 0.8f)); }
                n.p = Vector2Add(n.p, Vector2Scale(n.v, v * 0.75f * dt));
            } else {   // trottola: rimbalza
                n.p = Vector2Add(n.p, Vector2Scale(Vector2Normalize(n.v), v * 1.4f * dt));
                if (n.p.x < XA + 20 || n.p.x > XB - 20) n.v.x = -n.v.x;
                if (n.p.y < HUD + 60 || n.p.y > YF - 30) n.v.y = -n.v.y;
                n.p.x = std::max(XA + 20, std::min(XB - 20, n.p.x)); n.p.y = std::max(HUD + 60, std::min(YF - 30, n.p.y));
            }
            Vector2 q = n.tipo == 0 ? Vector2{ n.p.x, n.p.y - 40 } : n.p;
            if (Vector2Distance(q, pe) < (n.tipo == 0 ? 56.0f : 48.0f)) {
                if (tMonete > 0) {
                    n.via = true; Suona("fi_moneta");
                    Punti(IntDi(Elem("nemici", n.tipo), "punti", 300) * (1 << std::min(4, catena++)), q, Hex(0xffe066), 38);
                    regista.Bersaglio();
                } else { part.Esplosione(pe, Hex(0xffb04a), 30, 320, 8, 0.8f); Perdi(); return; }
            }
        }
        if (tMonete <= 0) catena = 0;
        nemici.erase(std::remove_if(nemici.begin(), nemici.end(), [](const Nemico& n) { return n.via; }), nemici.end());
        regista.Osserva(dt, pe.x / 1920, pe.y / 1080, p.fuoco);
        if (presi >= (int)petardi.size()) {
            int premio = inOrdine >= (int)petardi.size() - 1 ? IntDi(Gen(), "premioOrdine", 10000) : inOrdine * 100;
            if (premio > 0) { Punti(premio, { 960, 520 }, Hex(0x9ae86a), 56); Scritta2(std::to_string(inOrdine) + " IN ORDINE!", { 960, 440 }, Hex(0xffe066), 48, 2.0f); }
            Completa();
        }
    }
    void StatoExtra(json& j) const override {
        json a = json::array(); for (auto& b : petardi) a.push_back(b.preso ? 1 : 0);
        j["petardi"] = a; j["acceso"] = acceso; j["inOrdine"] = inOrdine; j["stelleUsate"] = stelleUsate;
    }
    void RipristinaExtra(const json& j) override {
        if (j.contains("petardi") && j["petardi"].is_array()) { presi = 0; for (size_t i = 0; i < petardi.size() && i < j["petardi"].size(); i++) { petardi[i].preso = j["petardi"][i].get<int>() != 0; if (petardi[i].preso) presi++; } }
        acceso = j.value("acceso", acceso); inOrdine = j.value("inOrdine", inOrdine); stelleUsate = j.value("stelleUsate", stelleUsate);
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        Vector2 pe = { ex, ey - AE * 0.5f };
        // pericoli: allontanati
        if (tMonete <= 0.5f)
            for (auto& n : nemici) {
                if (n.nasce > 0) continue;
                Vector2 q = n.tipo == 0 ? Vector2{ n.p.x, n.p.y - 40 } : n.p;
                Vector2 d = Vector2Subtract(pe, q);
                // dove sara' fra poco
                Vector2 vq = n.tipo == 2 ? Vector2Scale(Vector2Normalize(n.v), 160) : n.tipo == 1 ? Vector2Scale(n.v, 120) : Vector2{ n.v.x * 120, n.aTerra ? 0.0f : 200.0f };
                Vector2 q2 = Vector2Add(q, Vector2Scale(vq, 0.35f));
                Vector2 d2 = Vector2Subtract(pe, q2);
                if (Vector2Length(d) < 210 || Vector2Length(d2) < 170) {
                    p.x = d2.x > 0 ? 1.0f : -1.0f;
                    if (ex < XA + 120 && p.x < 0) p.x = d.y > 0 ? 1.0f : 1.0f;
                    if (ex > XB - 120 && p.x > 0) p.x = -1;
                    if (aTerra && d.y < 60 && d.y > -60 && std::fabs(d.x) < 160) { p.fuoco = p.fuocoP = true; p.y = -1; }
                    else if (!aTerra && d.y > 30 && vy < 0) p.fuocoP = p.fuoco = true;   // e' sopra: smetti di salire
                    else if (!aTerra && d.y < -30 && std::fabs(d.x) > 120) p.fuoco = true;   // e' sotto ma di lato: plana via
                    return p;
                }
            }
        // meta: la stella, una moneta (nemico), o il petardo acceso (o il piu' vicino)
        Vector2 meta{ -1, -1 };
        if (stellaFuori && Vector2Distance(stella, pe) < 700) meta = stella;
        if (tMonete > 0.6f) { float bd = 1e9f; for (auto& n : nemici) { float d = Vector2Distance(n.p, pe); if (d < bd) { bd = d; meta = n.p; } } }
        if (meta.x < 0) {
            int k = acceso >= 0 ? acceso : ProssimoAcceso();
            float bd = 1e9f; int best = -1;
            for (int i = 0; i < (int)petardi.size(); i++) if (!petardi[i].preso) {
                float d = Vector2Distance({ petardi[i].x, petardi[i].y }, pe) * (i == k ? 0.45f : 1.0f);
                for (auto& n : nemici) if (Vector2Distance(n.p, { petardi[i].x, petardi[i].y }) < 180) d += 900;
                if (d < bd) { bd = d; best = i; }
            }
            if (best < 0) return p;
            meta = { petardi[best].x, petardi[best].y };
        }
        float dx = meta.x - ex, dy = meta.y - pe.y;
        if (std::fabs(dx) > 20) p.x = dx > 0 ? 1.0f : -1.0f;
        if (aTerra) {
            if (dy < -60) { p.fuoco = p.fuocoP = true; if (dy < -420) p.y = -1; }
        } else {
            if (vy < 0 && dy > -10) p.fuoco = p.fuocoP = true;        // abbastanza in alto: ferma la salita
            bool sotto = false;
            for (auto& n : nemici) if (n.p.y > pe.y && n.p.y < pe.y + 300 && std::fabs(n.p.x - ex) < 160) sotto = true;
            if (vy > 0 && dy < -10 && !sotto) p.fuoco = true;          // sta scendendo troppo: plana
            if (vy > 0 && std::fabs(dx) > 200 && dy > -60 && dy < 200 && !sotto) p.fuoco = true;   // plana per arrivarci di lato
        }
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x1a2a5a));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, cielo, Mescola(cielo, Hex(0xe8806a), 0.42f)); Stelle(0, 0, tempo, 170, HUD);
            Bagliore(1560, 210, 210, Hex(0xfff0c8, 80)); Pianeta(1560, 210, 62, Hex(0xf4e8c8), 2, 3);
            for (int i = 0; i < 6; i++) Nuvola(Avvolgi(i * 390 + tempo * (6 + i * 2), 2400) - 240, 200 + 260 * Hash01(i * 3 + livello), 380 + 160 * Hash01(i), i, 0.34f, Mescola(cielo, Hex(0xe8d0e8), 0.6f));
            // fuochi d'artificio: scoppiano, si allargano, cadono con la loro scia
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < 4; i++) {
                float t0 = tempo * 0.36f + i * 0.27f, t = t0 - std::floor(t0); unsigned g = (unsigned)std::floor(t0) * 7 + i * 131;
                float cx = 180 + 1560 * Hash01(g), cy = 200 + 260 * Hash01(g + 1), R = 130 + 110 * Hash01(g + 2); static const unsigned col[5] = { 0xff5a7a, 0x5ac8ff, 0xffd85a, 0x8aff8a, 0xd88aff }; Color c = Hex(col[g % 5]);
                if (t < 0.18f) { float k = t / 0.18f, y = 1000 + (cy - 1000) * (1 - (1 - k) * (1 - k)); DrawLineEx({ cx, y }, { cx, y + 70 * (1 - k) + 6 }, 3, Hex(0xffe0a0, 200)); continue; }
                float k = (t - 0.18f) / 0.82f, al = (1 - k) * (1 - k); Bagliore(cx, cy, R * (1.4f + k), ConAlfa(c, 0.45f * std::max(0.0f, 1 - k * 2.4f)));
                for (int m = 0; m < 56; m++) {
                    float a = m * 2.39996f, z = std::sqrt((m + 0.5f) / 56), e = 1 - std::pow(1 - k, 3.0f), e2 = 1 - std::pow(1 - std::max(0.0f, k - 0.06f), 3.0f), fx = std::cos(a) * R * z, fy = std::sin(a) * R * z;
                    Vector2 p{ cx + fx * e, cy + fy * e + 110 * k * k }, q{ cx + fx * e2, cy + fy * e2 + 110 * std::max(0.0f, k - 0.06f) * std::max(0.0f, k - 0.06f) }; DrawLineEx(q, p, 2.6f, ConAlfa(m % 4 ? c : WHITE, al)); DrawCircleV(p, 2.2f, ConAlfa(WHITE, al * (0.5f + 0.5f * std::sin(tempo * 30 + m))));
                }
            }
            EndBlendMode();
            // il paese in festa: due file di case con le finestre accese
            for (int l = 0; l < 2; l++) for (int i = 0; i < 9; i++) {
                float g = l ? 0.86f : 0.70f, x = i * 236 + (l ? 60 : -40) + 50 * Hash01(i + l * 30 + livello * 7); Color ti = Mescola(Mescola(WHITE, cielo, l ? 0.42f : 0.62f), BLACK, 0.12f);
                arcade::Sprite(tCase[(i * 2 + l + livello) % 5], x, YF - 26 - 230 * g, g, 0, ti); Bagliore(x, YF - 120 * g, 120, Hex(0xffb850, l ? 34 : 22));
            }
            materia::Lastra(materia::LASTRICO, { 0, YF - 62, 1920, 64 }, Mescola(Hex(0x8a7a78), cielo, 0.35f), { 0, 40 }, 0.45f, 0, 0.1f); DrawRectangleGradientV(0, (int)YF - 62, 1920, 24, Hex(0x000000, 90), Hex(0x000000, 0));
            for (float x : { 300.0f, 960.0f, 1620.0f }) { arcade::Sprite(tLamp, x, YF - 150, 0.74f); Bagliore(x, YF - 270, 170, Hex(0xffc860, 90)); }
            // festoni di lampadine
            for (int i = 0; i < 3; i++) for (int k = 0; k < 6; k++) {
                float x0 = k * 384.0f - i * 120, y0 = HUD + 26 + i * 22; Vector2 pr{ x0, y0 };
                for (int m = 1; m <= 8; m++) { float u = m / 8.0f; Vector2 p{ x0 + 384 * u, y0 + 74 * 4 * u * (1 - u) + 4 * std::sin(tempo * 1.3f + k + u * 3) }; DrawLineEx(pr, p, 2, Hex(0x1a1420, 220)); pr = p; static const unsigned cl[4] = { 0xff5a4a, 0xffd84a, 0x5ae07a, 0x5ab8ff }; Color c = Hex(cl[(m + k + i) % 4]); float lu = 0.65f + 0.35f * std::sin(tempo * 3 + m * 1.7f + k); Bagliore(p.x, p.y + 9, 26, ConAlfa(c, 0.5f * lu)); DrawEllipse((int)p.x, (int)p.y + 9, 5, 8, Mescola(c, WHITE, 0.35f * lu)); }
            }
        }
        // terreno
        materia::Lastra(materia::LASTRICO, { 0, YF, 1920, 1080 - YF }, Hex(0xa89a88), { 0, 0 }, 0.7f, 0, 0.4f); DrawRectangleRec({ 0, YF, 1920, 4 }, Hex(0xfff0d0, 120));
        // palchetti di legno, con le staffe di ferro e la stoffa della festa
        for (auto& q : piatte) {
            materia::Ombra({ q.x, q.y + 6, q.w, 24 }, 0.4f, 18);
            int nb = std::max(3, (int)(q.w / 44)); for (int k = 0; k < nb; k++) { float x0 = q.x + 6 + k * (q.w - 12) / nb, l = (q.w - 12) / nb, m = 2.5f * std::sin(tempo * 2.4f + k * 0.9f); static const unsigned cb[3] = { 0xd83a3a, 0xf4ead4, 0x3a6ad8 }; Color c = Hex(cb[k % 3]); DrawTriangle({ x0 + 1, q.y + 18 }, { x0 + l / 2 + m, q.y + 48 }, { x0 + l / 2, q.y + 18 }, c); DrawTriangle({ x0 + l / 2, q.y + 18 }, { x0 + l / 2 + m, q.y + 48 }, { x0 + l - 1, q.y + 18 }, Mescola(c, BLACK, 0.22f)); }
            materia::Lastra(materia::ASSI, { q.x, q.y, q.w, 24 }, Hex(0xc89a68), { q.x, q.y }, 0.55f, 5, 0.25f); for (float x : { q.x + 8, q.x + q.w - 22 }) materia::Lastra(materia::METALLO, { x, q.y - 2, 14, 28 }, Hex(0x6a7080), { x, 0 }, 0.4f, 3, 0.1f);
        }
        // petardi
        int prossimo = acceso >= 0 ? acceso : -1;
        for (int i = 0; i < (int)petardi.size(); i++) {
            const Petardo& b = petardi[i];
            if (b.preso) continue;
            bool acc = i == prossimo;
            if (acc) Bagliore(b.x, b.y, 74, Hex(0xffa030, 120)); arcade::Sprite(acc ? tPetAcc : tPet, b.x, b.y + (acc ? std::sin(tempo * 12) * 2 : 0), 0.58f, acc ? 4 * std::sin(tempo * 17) : 8 * std::sin(b.x * 0.7f + b.y));
            if (acc) { for (int k = 0; k < 9; k++) { float a = Hash01((unsigned)(tempo * 24) * 9 + k) * TAU, l = 8 + 18 * Hash01((unsigned)(tempo * 24) * 9 + k + 40); Vector2 o{ b.x + 5, b.y - 34 }; DrawLineEx(o, { o.x + std::cos(a) * l, o.y + std::sin(a) * l }, 2, Hex(k % 2 ? 0xffffff : 0xffc040)); } }
        }
        // stella
        if (stellaFuori) { Bagliore(stella.x, stella.y, 96, Hex(0x6ab8ff, 170)); arcade::Sprite(tStellaT, stella.x, stella.y, 0.52f + 0.04f * std::sin(tempo * 6), tempo * 90); }
        // nemici
        for (size_t i = 0; i < nemici.size(); i++) {
            const Nemico& n = nemici[i];
            Vector2 q = n.tipo == 0 ? Vector2{ n.p.x, n.p.y - 40 } : n.p;
            float a = n.nasce > 0 ? 0.4f : 1.0f;
            if (tMonete > 0) { Bagliore(q.x, q.y, 60, Hex(0xffd040, 90)); cose::Disegna(cose::MONETA, { q.x, q.y + 4 * std::sin(tempo * 7 + i) }, 66); continue; }
            if (DisegnaGrafica(Elem("nemici", n.tipo), q, 80, "corsa|fermo", tempo, n.v.x < 0)) continue;
Color ti = ConAlfa(WHITE, a); float fa = std::fmod(tempo * 1.6f + i * 0.31f, 1.0f);
            if (n.tipo == 0) { OmbraATerra(n.p.x, n.p.y, 34, 8, 0.6f * a); gGufo.Disegna(q.x, q.y - 3 - (std::fabs(n.v.x) > 5 ? 6 * std::fabs(std::sin(fa * TAU)) : 0), 62, n.v.x < 0 ? PI_F : 0, fa, ti); }
            else if (n.tipo == 1) arcade::Sprite(mPipi.A(tempo + i * 0.21f, 14), q.x, q.y, 0.46f, 0, ti, n.v.x < 0);
            else arcade::Sprite(mTrot.A(tempo + i * 0.1f, 40), q.x, q.y, 0.52f, 9 * std::sin(tempo * 5 + i * 2.0f), ti);
        }
        // Fiammiferino
        float sc = AE / 236.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : !aTerra ? (plana ? "salto" : "salto") : "corsa|fermo";
        if (!EroeProprio({ ex, ey - AE * 0.5f }, AE, an, vista < 0)) {
            int a = InMorte() ? 11 : InFesta() ? 12 : plana ? 10 : !aTerra ? 9 : std::fabs(vx) > 30 ? ((int)(tempo * 15)) % 8 : 8;
            if (!InMorte()) { if (aTerra) OmbraATerra(ex, ey, 36, 8, 0.6f); Mantello(ColoreDi(Gen(), "mantello", Hex(0x3a6ad8))); }
            float rot = InMorte() ? tempo * 600 : 0;
            arcade::Sprite(tEroe[a], ex, ey - 118 * sc, sc, rot, WHITE, vista < 0);
        }
    }
    void Aggiorna(float dt, const Pad& p) override { padX = p.x; Sala::Aggiorna(dt, p); }
    void HudExtra() override {
        Scritta("PETARDI " + std::to_string((int)petardi.size() - presi), 520, 46, 30, Hex(0xff8a8a), -1);
        Scritta("IN ORDINE " + std::to_string(inOrdine), 1270, 46, 28, Hex(0xffe066), -1);
        if (tMonete > 0) Scritta("MONETE " + std::to_string((int)std::ceil(tMonete)), 1520, 46, 28, Hex(0x9ad8ff), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tEroe[8], x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaFiammiferino() { return std::unique_ptr<GiocoArcade>(new Fiammiferino()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaFiammiferino() { return sala::CreaFiammiferino(); }
}  // namespace arcade
