// FIAMMIFERINO E LE MICCE - salti altissimi, planate e petardi da spegnere in ordine (genere dei salti a mantello, 1984).
// Gioco originale di Mario Petramale - Elvantis.
//
// La notte della festa del paese qualcuno ha acceso le micce di tutti i petardi! Fiammiferino, col suo mantello,
// salta altissimo, plana e spegne i petardi uno a uno. Uno solo alla volta ha la miccia accesa: prenderli
// nell'ordine giusto (sempre quello acceso) da' un premio grande a fine livello. I Gufetti di latta camminano
// sulle piattaforme e, toccato il fondo, diventano Pipistrelli che inseguono; le Trottole rimbalzano.
// La Stella blu trasforma per un po' tutti i nemici in monete.
#include "arcade_sala.h"
#include "raymath.h"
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
    Texture2D tEroe[5]{}, tNem[3][2]{}, tMonetaT{}, tPet{}, tPetAcc{}, tStellaT{}, tCorvo{};
    std::string firma;

    // ---------------- grafica ----------------
    // 0 fermo, 1-2 corsa, 3 salto, 4 plana
    static void DipingiFiammiferino(K& c, const std::string& mant, const std::string& testa, int an) {
        Ovale(c, 128, 246, 50, 8, "rgba(0,0,0,0.25)", 0, false);
        float z = an == 1 ? 12.0f : an == 2 ? -12.0f : 0.0f;
        // mantello
        if (an == 4) { c.beginPath(); c.moveTo(128, 100); c.quadraticCurveTo(10, 90, 6, 170); c.quadraticCurveTo(128, 140, 250, 170); c.quadraticCurveTo(246, 90, 128, 100); c.closePath(); }
        else { c.beginPath(); c.moveTo(110, 104); c.quadraticCurveTo(60, 160, 70 - z, 220); c.lineTo(150, 214); c.quadraticCurveTo(150, 150, 146, 104); c.closePath(); }
        c.fillStyle(lg(0, 90, 0, 220, { sh(mant, 0.3f), mant, sh(mant, -0.35f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
        // gambe di legno
        if (an == 3 || an == 4) { Arto(c, 116, 170, 100, 226, 18, "#d8a868"); Arto(c, 140, 170, 160, 222, 18, "#d8a868"); }
        else { Arto(c, 118, 170, 108 + z, 230, 18, "#d8a868"); Arto(c, 138, 170, 148 - z, 230, 18, "#d8a868"); }
        Ovale(c, an >= 3 ? 98 : 104 + z, 234, 16, 9, "#5a3a2a"); Ovale(c, an >= 3 ? 162 : 152 - z, 232, 16, 9, "#5a3a2a");
        // corpo-fiammifero
        Rett(c, 106, 100, 44, 80, 16, "#e8c088");
        Rett(c, 106, 132, 44, 14, 5, mant, false);
        // braccia
        if (an == 3) { Arto(c, 108, 112, 80, 60, 14, "#d8a868"); Arto(c, 148, 112, 176, 60, 14, "#d8a868"); }
        else if (an == 4) { Arto(c, 108, 112, 50, 120, 14, "#d8a868"); Arto(c, 148, 112, 206, 120, 14, "#d8a868"); }
        else { Arto(c, 108, 114, 92 - z * 0.5f, 164, 14, "#d8a868"); Arto(c, 148, 114, 164 + z * 0.5f, 164, 14, "#d8a868"); }
        // testa a capocchia
        c.beginPath(); c.moveTo(128, 6); c.quadraticCurveTo(190, 10, 184, 62); c.quadraticCurveTo(178, 104, 128, 106); c.quadraticCurveTo(78, 104, 72, 62); c.quadraticCurveTo(66, 10, 128, 6); c.closePath();
        c.fillStyle(rg(110, 40, 6, 80, { sh(testa, 0.4f), testa, sh(testa, -0.35f) })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(LW); c.stroke();
        Ovale(c, 128, 68, 40, 30, "#f8d8b0", 0, false);
        Occhi(c, 128, 60, 18, 9, 0.3f, 0, "#2a5ad8");
        Bocca(c, 128, 84, 16, 0);
        Lucido(c, 104, 28, 14, 8, -0.5f, 0.5f);
        // maschera da eroe
        Rett(c, 92, 50, 72, 14, 6, mant, false);
        Occhi(c, 128, 58, 18, 7, 0.3f, 0, "#2a5ad8");
    }
    static void DipingiNemico(K& c, int k, const std::string& col, int fo) {
        if (k == 0) {   // gufetto di latta
            float z = fo ? 6.0f : -6.0f;
            Arto(c, 50, 100, 44 - z, 120, 8, "#5a5a6a"); Arto(c, 78, 100, 84 + z, 120, 8, "#5a5a6a");
            Ovale(c, 64, 72, 36, 40, col);
            Poli(c, { 34, 40, 30, 14, 52, 34 }, col); Poli(c, { 94, 40, 98, 14, 76, 34 }, col);
            Tondo(c, 50, 58, 14, "#ffffff"); Tondo(c, 78, 58, 14, "#ffffff");
            Tondo(c, 50, 58, 7, "#ffb020", false); Tondo(c, 78, 58, 7, "#ffb020", false);
            Poli(c, { 58, 70, 70, 70, 64, 82 }, "#ffb020");
            for (int i = 0; i < 4; i++) Tondo(c, 46.0f + i * 12, 96, 3, sh(col, -0.35f), false);
            Lucido(c, 46, 46, 8, 5);
        } else if (k == 1) {   // pipistrello
            float a = fo ? -24.0f : 10.0f;
            Poli(c, { 60, 64, 10, 40 + a, 20, 72, 6, 84 + a * 0.3f, 50, 80 }, sh(col, -0.2f));
            Poli(c, { 68, 64, 118, 40 + a, 108, 72, 122, 84 + a * 0.3f, 78, 80 }, sh(col, -0.2f));
            Ovale(c, 64, 72, 22, 26, col);
            Poli(c, { 50, 52, 48, 32, 58, 48 }, col); Poli(c, { 78, 52, 80, 32, 70, 48 }, col);
            Occhi(c, 64, 66, 10, 6, 0, 0, "#e8342a");
            Bocca(c, 64, 82, 10, 2);
        } else {   // trottola
            c.save(); c.translate(64, 64); c.rotate(fo ? 0.4f : -0.4f); c.translate(-64, -64);
            Poli(c, { 20, 56, 108, 56, 64, 120 }, sh(col, -0.2f));
            Ovale(c, 64, 56, 46, 18, col);
            for (int i = 0; i < 3; i++) Curva(c, 26.0f + i * 10, 62, 64, 90 + i * 6, 102.0f - i * 10, 62, 4, "#ffffff");
            Rett(c, 58, 20, 12, 24, 4, "#8a5a2a");
            Occhi(c, 64, 52, 14, 6, 0, 0, "#1a1a1a");
            c.restore();
        }
    }
    static void DipingiPetardo(K& c, bool acceso) {
        if (acceso) Alone(c, 64, 64, 60, "#ffd040", 0.5f);
        c.beginPath(); c.arc(64, 76, 38, 0, TAU); c.closePath();
        c.fillStyle(rg(52, 62, 4, 44, { "#ff8a8a", "#e8342a", "#8a1a1a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
        Rett(c, 26, 70, 76, 10, 3, "#ffd23a", false);
        Rett(c, 54, 28, 20, 14, 4, "#5a5a6a");
        Curva(c, 64, 28, 74, 14, 88, 12, 4, "#5a3a1a");
        if (acceso) { for (int i = 0; i < 6; i++) { float a = i * TAU / 6; Linea(c, 90, 10, 90 + std::cos(a) * 16, 10 + std::sin(a) * 16, 3, i % 2 ? "#ffffff" : "#ffd040"); } Tondo(c, 90, 10, 6, "#ffffff", false); }
        Lucido(c, 48, 60, 12, 7);
    }
    void PreparaGrafica() override {
        std::string mant = Esa(ColoreDi(Gen(), "mantello", Hex(0x3a6ad8))), te = Esa(ColoreDi(Gen(), "testa", Hex(0xe8342a)));
        std::string f = mant + te;
        for (int k = 0; k < 3; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xa8b0c8)));
        if (f == firma && tCorvo.id) return;
        firma = f;
        for (int a = 0; a < 5; a++) { Libera(tEroe[a]); tEroe[a] = Dipinto(256, 256, [&](K& c) { DipingiFiammiferino(c, mant, te, a); }); }
        for (int k = 0; k < 3; k++) {
            std::string col = Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xa8b0c8)));
            for (int i = 0; i < 2; i++) { Libera(tNem[k][i]); tNem[k][i] = Dipinto(128, 128, [&](K& c) { DipingiNemico(c, k, col, i); }); }
        }
        Libera(tPet); tPet = Dipinto(128, 128, [&](K& c) { DipingiPetardo(c, false); });
        Libera(tPetAcc); tPetAcc = Dipinto(128, 128, [&](K& c) { DipingiPetardo(c, true); });
        Libera(tMonetaT); tMonetaT = Dipinto(96, 96, [&](K& c) {
            c.beginPath(); c.arc(48, 48, 36, 0, TAU); c.closePath(); c.fillStyle(rg(36, 34, 4, 44, { "#fff6b0", "#ffd23a", "#c8901a" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            Lucido(c, 36, 32, 8, 5);
        });
        Libera(tStellaT); tStellaT = Dipinto(128, 128, [&](K& c) {
            Alone(c, 64, 64, 62, "#6ab0ff", 0.6f);
            c.beginPath(); for (int i = 0; i < 10; i++) { float a = -PI_F / 2 + i * PI_F / 5, r = i % 2 ? 22.0f : 50.0f; if (i) c.lineTo(64 + std::cos(a) * r, 66 + std::sin(a) * r); else c.moveTo(64 + std::cos(a) * r, 66 + std::sin(a) * r); } c.closePath();
            c.fillStyle(rg(56, 54, 4, 50, { "#ffffff", "#8ac8ff", "#2a6ad8" })); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(5); c.stroke();
            Occhi(c, 64, 66, 10, 5, 0, 0, "#1a2a5a");
        });
        Libera(tCorvo); tCorvo = Dipinto(128, 128, [&](K& c) { DipingiNemico(c, 1, "#3a3a4a", 0); });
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
            DrawRectangleGradientV(0, 0, 1920, 1080, cielo, Color{ (unsigned char)std::min(255, cielo.r + 60), (unsigned char)std::min(255, cielo.g + 30), (unsigned char)std::min(255, cielo.b + 30), 255 });
            Caso r; r.Semina(31 + livello);
            for (int i = 0; i < 80; i++) { float x = r.F() * 1920, y = HUD + r.F() * 600; DrawCircleV({ x, y }, 1.5f + r.F() * 1.5f, Hex(0xffffff, (unsigned char)(120 + 100 * std::sin(tempo * 2 + i)))); }
            // fuochi d'artificio lontani
            for (int i = 0; i < 3; i++) {
                float t = std::fmod(tempo * 0.4f + i * 0.33f, 1.0f);
                float cx = 300 + i * 650 + std::sin(i * 7.0f) * 100, cy = 260 + i * 40;
                static const unsigned col[3] = { 0xff6a8a, 0x6ad8ff, 0xffe06a };
                for (int k = 0; k < 14; k++) { float a = k * TAU / 14; DrawCircleV({ cx + std::cos(a) * t * 140, cy + std::sin(a) * t * 140 + t * t * 40 }, 4 * (1 - t), Hex(col[i], (unsigned char)(200 * (1 - t)))); }
            }
            // il paese
            for (int i = 0; i < 16; i++) {
                float w = 110 + r.F() * 60, h = 140 + r.F() * 200, x = i * 124.0f - 20;
                DrawRectangleRec({ x, YF - h, w, h }, Hex(0x14182a));
                DrawTriangle({ x - 10, YF - h }, { x + w + 10, YF - h }, { x + w / 2, YF - h - 60 }, Hex(0x1a1e30));
                for (int k = 0; k < 3; k++) if (r.P(0.6f)) DrawRectangleRec({ x + 16 + k * 30, YF - h + 30 + (k % 2) * 40, 16, 22 }, Hex(0xffd88a, 170));
            }
            // festoni
            for (int i = 0; i < 4; i++) for (int k = 0; k < 24; k++) { float x = k * 84.0f, y = HUD + 40 + i * 6 + std::sin(k * 0.8f) * 20; DrawCircleV({ x, y + 30 }, 6, Hex(k % 3 == 0 ? 0xff5a5a : k % 3 == 1 ? 0x5ad85a : 0xffe05a, 180)); }
        }
        // terreno
        DrawRectangleRec({ 0, YF, 1920, 1080 - YF }, Hex(0x5a4a3a));
        DrawRectangleRec({ 0, YF, 1920, 8 }, Hex(0x9a8a6a));
        // piattaforme
        for (auto& q : piatte) {
            DrawRectangleRounded({ q.x, q.y, q.w, 22 }, 0.5f, 6, Hex(0x8a6a4a));
            DrawRectangleRounded({ q.x, q.y, q.w, 7 }, 0.6f, 6, Hex(0xd8b888));
            for (float x = q.x + 20; x < q.x + q.w - 10; x += 40) DrawCircleV({ x, q.y + 14 }, 3, Hex(0x5a3a2a));
        }
        // petardi
        int prossimo = acceso >= 0 ? acceso : -1;
        for (int i = 0; i < (int)petardi.size(); i++) {
            const Petardo& b = petardi[i];
            if (b.preso) continue;
            bool acc = i == prossimo;
            arcade::Sprite(acc ? tPetAcc : tPet, b.x, b.y + (acc ? std::sin(tempo * 12) * 2 : 0), 0.52f);
            if (acc) Bagliore(b.x + 13, b.y - 28, 30, Hex(0xffd040, 180));
        }
        // stella
        if (stellaFuori) arcade::Sprite(tStellaT, stella.x, stella.y, 0.7f, tempo * 90);
        // nemici
        for (size_t i = 0; i < nemici.size(); i++) {
            const Nemico& n = nemici[i];
            Vector2 q = n.tipo == 0 ? Vector2{ n.p.x, n.p.y - 40 } : n.p;
            float a = n.nasce > 0 ? 0.4f : 1.0f;
            if (tMonete > 0) { arcade::Sprite(tMonetaT, q.x, q.y, 0.75f, 0, WHITE, ((int)(tempo * 8) + (int)i) % 2 == 0); continue; }
            if (DisegnaGrafica(Elem("nemici", n.tipo), q, 80, "corsa|fermo", tempo, n.v.x < 0)) continue;
            arcade::Sprite(tNem[n.tipo][((int)(tempo * 8) + (int)i) % 2], q.x, q.y, 0.7f, 0, Color{ 255, 255, 255, (unsigned char)(255 * a) }, n.v.x < 0);
        }
        // Fiammiferino
        float sc = AE / 236.0f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : !aTerra ? (plana ? "salto" : "salto") : "corsa|fermo";
        if (!EroeProprio({ ex, ey - AE * 0.5f }, AE, an, vista < 0)) {
            int a = plana ? 4 : !aTerra ? 3 : std::fabs(vx) > 30 ? 1 + ((int)(tempo * 10)) % 2 : 0;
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
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tEroe[0], x, y - 2, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaFiammiferino() { return std::unique_ptr<GiocoArcade>(new Fiammiferino()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaFiammiferino() { return sala::CreaFiammiferino(); }
}  // namespace arcade
