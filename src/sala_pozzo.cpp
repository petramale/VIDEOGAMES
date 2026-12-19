// IL POZZO DEI CRISTALLI - la navicella gira sul bordo di un pozzo di luce e spara giu' per le corsie (genere del tubo al neon, 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// L'Artiglio di Luce sta sul bordo di un pozzo scavato nel cristallo: dal fondo risalgono le Pinze (che arrivate in
// cima saltano di corsia in corsia per afferrarti), le Cisterne (che colpite si aprono in due Pinze), le Punte (che
// lasciano spine di cristallo nella corsia), i Pulsar (che fanno scintillare la corsia) e i Frizzi (che saltano fra
// le corsie). Il Lampo pulisce il pozzo una volta per livello. Alla fine ci si tuffa nel pozzo: attenti alle spine!
#include "sala_spazio.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { PINZA, CISTERNA, PUNTA, PULSAR, FRIZZO, NTIPI };
const char* NOMI_N[NTIPI] = { "Pinza", "Cisterna", "Punta", "Pulsar", "Frizzo" };
const char* COL_N[NTIPI] = { "#ff3a5a", "#b84aff", "#4aff8a", "#ffe14a", "#ff8a2a" };
const int PUNTI_N[NTIPI] = { 150, 100, 50, 200, 250 };
constexpr int NL = 16;            // corsie
constexpr float CX0 = 960, CY0 = 590;

struct Nem { int tipo = 0, corsia = 0, verso = 0; float z = 1, t = 0, salto = 0, tSalto = 0; bool via = false; int da = 0; };
struct Colpo { int corsia; float z; bool nemico; };

class Pozzo : public Sala {
public:
    const char* Nome() const override { return "pozzo"; }
    std::string Titolo() const override { return "Il Pozzo dei Cristalli"; }
    std::string NomeEroe() const override { return "Artiglio di Luce"; }
    const char* Missione() const override { return "Difendi il bordo del pozzo e tuffati sempre piu' giu'!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Destra / sinistra (o il mouse, o la rotella): gira sul bordo del pozzo",
                 "Spazio / A / clic: spara giu' per la corsia (tieni premuto)",
                 "Z / X / B / clic destro: il Lampo! La prima volta pulisce tutto il pozzo, la seconda un solo nemico",
                 "Alla fine del livello ti tuffi: cambia corsia per evitare le spine verdi" };
    }
    json GeneralePredefinito() const override {
        return { { "artiglio", "#ffe14a" }, { "velocitaEroe", 9 }, { "colpi", 8 }, { "velocitaColpi", 2.6 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("artiglio", "Colore dell'Artiglio"), N("velocitaEroe", "Velocita' (corsie al secondo)", 3, 25, 0.5, "%.1f"),
                             N("colpi", "Colpi insieme", 1, 16, 1), N("velocitaColpi", "Velocita' dei colpi", 0.8, 6, 0.1, "%.1f") });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[12] = { "Il Pozzo Rotondo", "La Cornice", "La Croce di Quarzo", "La Stella d'Ametista", "La Lama Piatta", "La Valle di Smeraldo",
                                 "La Conca di Rubino", "Gli Scalini di Ghiaccio", "Il Pozzo Profondo", "La Stella Nera", "La Valle dei Fulmini", "Il Cuore del Cristallo" };
        const char* tubi[12] = { "#3a7aff", "#ff3a8a", "#3affd8", "#c84aff", "#ffd23a", "#4aff6a", "#ff5a3a", "#9ad8ff", "#5a5aff", "#ff4ad8", "#d8ff4a", "#ffffff" };
        for (int k = 0; k < 12; k++)
            a.push_back({ { "nome", nomi[k] }, { "forma", k % 8 }, { "pinze", 8 + 2 * k }, { "cisterne", k < 1 ? 0 : 1 + k / 2 }, { "punte", k < 2 ? 0 : 1 + k / 3 },
                          { "pulsar", k < 4 ? 0 : (k - 2) / 2 }, { "frizzi", k < 3 ? 0 : (k - 1) / 3 }, { "salita", 0.13 + 0.012 * k }, { "uscite", std::max(0.5, 1.4 - 0.07 * k) },
                          { "tubo", tubi[k] }, { "velocita", 1.0 }, { "bonus", 1500 + 750 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ Sc("forma", "Forma del pozzo", { "cerchio", "quadrato", "croce", "stella", "linea", "valle", "conca", "scalini" }),
                             N("pinze", "Pinze", 0, 60, 1), N("cisterne", "Cisterne", 0, 30, 1), N("punte", "Punte", 0, 30, 1), N("pulsar", "Pulsar", 0, 30, 1), N("frizzi", "Frizzi", 0, 30, 1),
                             N("salita", "Velocita' di salita", 0.03, 0.6, 0.01, "%.2f"), N("uscite", "Secondi fra un nemico e l'altro", 0.2, 5, 0.1, "%.1f"),
                             Cn("tubo", "Colore del pozzo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "Pinza, Cisterna, Punta, Pulsar e Frizzo.",
                                   json::array({ Tx("nome", "Nome"), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 5000, 5) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "po_sparo", "Sparo" }, { "po_colpito", "Nemico colpito" }, { "po_lampo", "Lampo" }, { "po_presa", "Presa della Pinza" },
                 { "po_tuffo", "Tuffo nel pozzo" }, { "po_spina", "Spina colpita" }, { "po_passo", "Passo di corsia" } };
    }
    void CreaSuoni() override {
        CreaSuono("po_sparo", 0.1f, [](float t) { return 0.15f * Onda(1, (2200 - 9000 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("po_colpito", 0.35f, [](float t) { return 0.26f * Rumore() * Inviluppo(t, 0, 0.35f, 2.2f) + 0.1f * Onda(3, (600 - 900 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("po_lampo", 1.0f, [](float t) { return 0.3f * Onda(1, (100 + 3000 * t) * t) * Inviluppo(t, 0, 1.0f, 1.3f) + 0.2f * Rumore() * Inviluppo(t, 0, 1.0f, 1.6f); });
        CreaSuono("po_presa", 0.8f, [](float t) { return 0.3f * Onda(3, (400 - 300 * t + 80 * std::sin(t * 70)) * t) * Inviluppo(t, 0, 0.8f, 1.2f); });
        CreaSuono("po_tuffo", 1.6f, [](float t) { return 0.2f * Onda(0, (1200 - 600 * t) * t) * Inviluppo(t, 0, 1.6f, 1.1f) + 0.08f * Rumore() * Inviluppo(t, 0, 1.6f, 1.1f); });
        CreaSuono("po_spina", 0.08f, [](float t) { return 0.12f * Onda(1, 1300 * t) * Inviluppo(t, 0, 0.08f, 2); });
        CreaSuono("po_passo", 0.04f, [](float t) { return 0.06f * Onda(3, 300 * t) * Inviluppo(t, 0, 0.04f, 2); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Pozzo - Tema", 138, 8, "E5:1 B4:1 E5:1 G5:1 F#5:1 E5:1 D#5:2 E5:1 G5:1 B5:1 G5:1 A5:2 F#5:2 G5:1 F#5:1 E5:1 D#5:1 E5:1 F#5:1 G5:1 B4:1 E5:4",
                    "E4:1 G4:1 B3:1 D#4:1 E4:1 G4:1 A3:1 B3:1", "E2:1 E3:1 B1:1 B2:1 E2:1 E3:1 A1:1 B1:1", "K.hKS.hKK.hKS.hS", 3, 1),
            Componi("Pozzo - Corsie", 160, 8, "A5:1 E5:1 C5:1 E5:1 A5:1 B5:1 C6:2 G5:1 D5:1 B4:1 D5:1 G5:1 A5:1 B5:2 F5:1 C5:1 A4:1 C5:1 E5:1 G#5:1 B5:1 G#5:1 A5:4",
                    "A3:1 C4:1 G3:1 B3:1 F3:1 A3:1 E3:1 G#3:1", "A1:1 A2:1 G1:1 G2:1 F1:1 F2:1 E1:1 E2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Pozzo - Cristalli", 120, 8, "C#5:2 G#5:2 F#5:1 E5:1 D#5:2 E5:1 F#5:1 G#5:2 C#5:2 B4:2 A4:1 G#4:1 F#4:2 G#4:1 A4:1 B4:1 D#5:1 C#5:4",
                    "C#4:2 A3:2 B3:2 G#3:2 C#4:2 F#3:2 G#3:2 C#4:2", "C#2:1 G#2:1 A1:1 E2:1 B1:1 F#2:1 G#1:1 C#2:1", "K.h.S.h.K.hKS.hh"),
            Componi("Pozzo - Il cuore", 176, 8, "D5:1 A5:1 F5:1 D5:1 C6:1 A5:1 F5:1 A5:1 Bb5:1 G5:1 E5:1 G5:1 A5:2 E5:2 F5:1 G5:1 A5:1 D6:1 C#6:1 A5:1 E5:1 C#5:1 D5:4",
                    "D4:1 F4:1 A4:1 F4:1 G3:1 Bb3:1 A3:1 C#4:1", "D2:1 D3:1 D2:1 D3:1 G1:1 G2:1 A1:1 A2:1", "K.hKS.hKK.hKS.hS", 3, 1),
        };
    }

    // ---------------- stato ----------------
    std::vector<Vector2> bordo;   // NL+1 punti (chiusa: l'ultimo = il primo)
    bool chiusa = true;
    float spine[NL]{};            // profondita' fin dove arriva la spina (1 = nessuna, 0.2 = lunga)
    float pos = 0;                // posizione dell'artiglio (corsia, continua)
    int corsia = 0;
    std::vector<Nem> nem;
    std::vector<Colpo> colpi;
    std::vector<int> coda;        // nemici ancora da far uscire
    float tUscita = 1, tLampo = 0, zTuffo = 0, tPulsar = 0, tTiro = 0;
    int lampi = 2;
    bool tuffo = false;
    std::string firma;

    // ---------------- geometria ----------------
    static std::vector<Vector2> Perimetro(const std::vector<Vector2>& v, bool ch, int n) {
        std::vector<Vector2> pts = v; if (ch) pts.push_back(v[0]);
        float tot = 0; for (size_t i = 0; i + 1 < pts.size(); i++) tot += Vector2Distance(pts[i], pts[i + 1]);
        std::vector<Vector2> r;
        for (int k = 0; k <= n; k++) {
            float d = tot * k / n; size_t i = 0;
            while (i + 2 < pts.size() && d > Vector2Distance(pts[i], pts[i + 1])) { d -= Vector2Distance(pts[i], pts[i + 1]); i++; }
            float l = std::max(0.001f, Vector2Distance(pts[i], pts[i + 1]));
            r.push_back(Vector2Lerp(pts[i], pts[i + 1], std::min(1.0f, d / l)));
        }
        return r;
    }
    void Forma(int f) {
        std::vector<Vector2> v; chiusa = f < 4;
        switch (f) {
        case 0: for (int i = 0; i < NL; i++) { float a = -PI_F / 2 + i * TAU / NL; v.push_back({ std::cos(a) * 470, std::sin(a) * 430 }); } break;
        case 1: v = { { -440, -420 }, { 440, -420 }, { 440, 420 }, { -440, 420 } }; break;
        case 2: v = { { -150, -430 }, { 150, -430 }, { 150, -150 }, { 460, -150 }, { 460, 150 }, { 150, 150 }, { 150, 430 }, { -150, 430 }, { -150, 150 }, { -460, 150 }, { -460, -150 }, { -150, -150 } }; break;
        case 3: for (int i = 0; i < 8; i++) { float a = -PI_F / 2 + i * TAU / 8, r = i % 2 ? 250.0f : 470.0f; v.push_back({ std::cos(a) * r * 1.05f, std::sin(a) * r * 0.95f }); } break;
        case 4: v = { { -760, 360 }, { 760, 360 } }; break;
        case 5: v = { { -760, -120 }, { 0, 380 }, { 760, -120 } }; break;
        case 6: v = { { -560, -300 }, { -560, 300 }, { -280, 400 }, { 280, 400 }, { 560, 300 }, { 560, -300 } }; break;
        default: v = { { -760, 400 }, { -380, 400 }, { -380, 200 }, { 0, 200 }, { 0, 400 }, { 380, 400 }, { 380, 200 }, { 760, 200 } }; break;
        }
        if (f == 0) { v.push_back(v[0]); bordo = v; }
        else bordo = Perimetro(v, chiusa, NL);
        for (auto& p : bordo) p = { p.x * 0.9f + CX0, p.y * 0.9f + CY0 };
    }
    static float Scala(float z) { return 1.0f / (1.0f + 3.2f * z); }
    Vector2 P(int k, float z) const {
        float s = Scala(z), u = (1 - s) / (1 - Scala(1));
        Vector2 c{ CX0, CY0 - 110 * u };
        return { c.x + (bordo[k].x - CX0) * s, c.y + (bordo[k].y - CY0) * s };
    }
    Vector2 Centro(int l, float z) const { return Vector2Lerp(P(l, z), P(l + 1, z), 0.5f); }
    int Avvolgi(int l) const { return chiusa ? (l % NL + NL) % NL : std::max(0, std::min(NL - 1, l)); }
    int Verso(int da, int a) const {   // +1/-1 per andare da 'da' ad 'a' (la via piu' corta)
        if (da == a) return 0;
        if (!chiusa) return a > da ? 1 : -1;
        int d = ((a - da) % NL + NL) % NL;
        return d <= NL / 2 ? 1 : -1;
    }
    int Distanza(int a, int b) const { if (!chiusa) return std::abs(a - b); int d = std::abs(a - b) % NL; return std::min(d, NL - d); }

    void PreparaGrafica() override {}

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Forma(std::max(0, std::min(7, IntDi(Liv(), "forma", livello % 8))));
        for (auto& s : spine) s = 1;
        coda.clear();
        const char* ch[NTIPI] = { "pinze", "cisterne", "punte", "pulsar", "frizzi" };
        for (int k = 0; k < NTIPI; k++) for (int i = 0; i < std::max(0, IntDi(Liv(), ch[k], k == 0 ? 8 : 0)); i++) coda.push_back(k);
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 25);
        for (int i = (int)coda.size() - 1; i > 0; i--) std::swap(coda[i], coda[r.I(0, i)]);
        lampi = 2;
        nem.clear();
        Rinasci();
    }
    void Rinasci() override {
        // i nemici tornano in fondo al pozzo
        for (auto& n : nem) if (!n.via) coda.push_back(n.tipo);
        nem.clear(); colpi.clear();
        pos = chiusa ? 0.0f : NL / 2.0f; corsia = (int)pos;
        tuffo = false; zTuffo = 0; tUscita = 1.5f; tLampo = 0;
    }
    void StatoExtra(json& j) const override { (void)j; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        float ve = NumDi(Gen(), "velocitaEroe", 9);
        tLampo = std::max(0.0f, tLampo - dt);
        // ---- movimento sul bordo ----
        float muovi = p.x;
        if (p.rotella != 0) muovi = p.rotella > 0 ? 1.0f : -1.0f;
        int vecchia = corsia;
        if (p.mouseMosso && !tuffo) {
            // la corsia piu' vicina alla direzione del mouse
            int best = corsia; float bd = 1e9f;
            for (int l = 0; l < NL; l++) { float d = Vector2Distance(Centro(l, 0), p.mouse); if (d < bd) { bd = d; best = l; } }
            int v = Verso(corsia, best);
            if (v) muovi = (float)v;
        }
        if (std::fabs(muovi) > 0.3f) {
            pos += (muovi > 0 ? 1 : -1) * ve * dt;
            if (chiusa) pos = std::fmod(pos + NL, (float)NL); else pos = Clamp(pos, 0.0f, NL - 0.01f);
        } else {
            float c = std::floor(pos) + 0.5f; pos += (c - pos) * std::min(1.0f, 12 * dt);
        }
        corsia = Avvolgi((int)std::floor(pos));
        if (corsia != vecchia) Suona("po_passo");
        // ---- tuffo finale ----
        if (tuffo) {
            zTuffo += dt * 0.55f;
            for (auto& c : colpi) { if (!c.nemico) c.z += 2.6f * dt; }
            if (spine[corsia] < 1 && zTuffo >= spine[corsia]) {
                part.Esplosione(Centro(corsia, zTuffo), Hex(0x4aff8a), 30, 400, 6, 0.8f);
                Perdi(); return;
            }
            if (zTuffo >= 1) { Completa(); return; }
            // spara anche durante il tuffo per accorciare le spine
            if (p.fuocoP && spine[corsia] < 1) { spine[corsia] = std::min(1.0f, spine[corsia] + 0.08f); Suona("po_spina"); }
            return;
        }
        // ---- spari ----
        tTiro -= dt;
        int maxC = std::max(1, IntDi(Gen(), "colpi", 8)), miei = 0;
        for (auto& c : colpi) if (!c.nemico) miei++;
        if (p.fuoco && tTiro <= 0 && miei < maxC) { tTiro = 0.09f; colpi.push_back({ corsia, 0.0f, false }); Suona("po_sparo"); }
        if (p.bombaP && lampi > 0) {
            Suona("po_lampo"); tLampo = 0.6f; Scuoti(0.5f);
            if (lampi == 2) { for (auto& n : nem) if (!n.via) Abbatti(n, false); for (auto& c : colpi) if (c.nemico) c.z = -1; }
            else { Nem* b = nullptr; for (auto& n : nem) if (!n.via && (!b || n.z < b->z)) b = &n; if (b) Abbatti(*b, false); }
            lampi--;
        }
        // ---- nemici escono ----
        tUscita -= dt;
        if (tUscita <= 0 && !coda.empty()) {
            tUscita = NumDi(Liv(), "uscite", 1.2f) * (0.6f + 0.8f * caso.F()) / (0.85f + 0.3f * regista.sfida);
            Nem n; n.tipo = coda.back(); coda.pop_back(); n.corsia = caso.I(0, NL - 1); n.z = 1; n.t = caso.F() * 3;
            nem.push_back(n);
        }
        float sal = NumDi(Liv(), "salita", 0.14f) * vel;
        size_t nn = nem.size();
        for (size_t i = 0; i < nn; i++) {
            Nem& n = nem[i];
            if (n.via) continue;
            float v = sal * NumDi(Elem("nemici", n.tipo), "velocita", 100) / 100.0f;
            n.t += dt;
            if (n.salto > 0) { n.salto -= dt * 5; if (n.salto <= 0) { n.salto = 0; } continue; }
            switch (n.tipo) {
            case PINZA:
                if (n.z > 0) {
                    n.z = std::max(0.0f, n.z - v * dt);
                    if (caso.P(dt * 0.35f)) Salta(n, caso.P(0.5f) ? 1 : -1);
                } else {
                    n.tSalto -= dt;
                    if (n.tSalto <= 0) { n.tSalto = 0.55f / vel; int vv = Verso(n.corsia, corsia); if (vv) Salta(n, vv); }
                }
                break;
            case CISTERNA:
                n.z -= v * 0.8f * dt;
                if (n.z <= 0) Apri(n);
                break;
            case PUNTA:
                if (n.verso == 0) { n.z -= v * 1.1f * dt; spine[n.corsia] = std::min(spine[n.corsia], std::max(0.0f, n.z)); if (n.z < 0.35f + 0.2f * std::sin((float)n.corsia)) n.verso = 1; }
                else { n.z += v * dt; if (n.z >= 1) { n.via = true; coda.insert(coda.begin(), PUNTA); } }
                break;
            case PULSAR:
                if (n.z > 0) { n.z = std::max(0.0f, n.z - v * 0.7f * dt); if (caso.P(dt * 0.5f)) Salta(n, caso.P(0.5f) ? 1 : -1); }
                else { n.tSalto -= dt; if (n.tSalto <= 0) { n.tSalto = 1.0f; int vv = Verso(n.corsia, corsia); if (vv) Salta(n, vv); } }
                break;
            case FRIZZO:
                n.z += (std::sin(n.t * 2.2f) * 0.6f - 0.25f) * v * 2 * dt;
                n.z = Clamp(n.z, 0.0f, 1.0f);
                if (caso.P(dt * 1.4f)) Salta(n, caso.P(0.5f) ? 1 : -1);
                break;
            }
            // tiri verso il bordo
            if ((n.tipo == PINZA || n.tipo == CISTERNA) && n.z > 0.2f && caso.P(dt * 0.18f * (0.85f + 0.3f * regista.sfida))) colpi.push_back({ n.corsia, n.z, true });
            // presa
            bool pulsa = n.tipo == PULSAR && std::sin(n.t * 5) > 0.6f;
            if (n.corsia == corsia && n.salto <= 0 && (n.z <= 0.02f || (pulsa && n.z < 0.5f))) {
                Suona("po_presa"); part.Esplosione(Centro(corsia, 0), ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0xff3a5a)), 30, 400, 6, 0.8f);
                Perdi(); return;
            }
        }
        nem.erase(std::remove_if(nem.begin(), nem.end(), [](const Nem& n) { return n.via; }), nem.end());
        // ---- colpi ----
        float vc = NumDi(Gen(), "velocitaColpi", 2.6f);
        for (auto& c : colpi) {
            if (c.z < 0) continue;
            if (c.nemico) {
                c.z -= 0.5f * vel * dt;
                if (c.z <= 0) { if (c.corsia == corsia) { part.Esplosione(Centro(corsia, 0), Hex(0xffffff), 20, 300, 5, 0.6f); Perdi(); return; } c.z = -1; }
                continue;
            }
            float z0 = c.z; c.z += vc * dt;
            for (auto& n : nem) {
                if (n.via || n.corsia != c.corsia || n.salto > 0.5f) continue;
                if (n.z >= z0 - 0.05f && n.z <= c.z + 0.04f) { Abbatti(n, true); c.z = -1; break; }
            }
            if (c.z < 0) continue;
            for (auto& d : colpi) if (d.nemico && d.z >= 0 && d.corsia == c.corsia && d.z >= z0 - 0.04f && d.z <= c.z + 0.04f) { d.z = -1; c.z = -1; Punti(10, Centro(c.corsia, z0), Hex(0xffffff), 20); break; }
            if (c.z < 0) continue;
            if (spine[c.corsia] < 1 && c.z >= spine[c.corsia]) { spine[c.corsia] = std::min(1.0f, spine[c.corsia] + 0.06f); if (spine[c.corsia] > 0.97f) spine[c.corsia] = 1; c.z = -1; Suona("po_spina"); Punti(3, Centro(c.corsia, spine[c.corsia]), Hex(0x4aff8a), 18); continue; }
            if (c.z > 1) c.z = -1;
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const Colpo& c) { return c.z < 0; }), colpi.end());
        // ---- livello finito: si va al tuffo ----
        if (coda.empty() && nem.empty()) { tuffo = true; zTuffo = 0; colpi.clear(); Suona("po_tuffo"); Scritta2("TUFFATI!", { 960, 300 }, Hex(0xffe14a), 60, 1.4f); }
        regista.Osserva(dt, Centro(corsia, 0).x / 1920, Centro(corsia, 0).y / 1080, p.fuoco);
    }
    void Salta(Nem& n, int v) {
        int a = chiusa ? (n.corsia + v + NL) % NL : n.corsia + v;
        if (a < 0 || a >= NL) return;
        n.da = n.corsia; n.corsia = a; n.salto = 1;
    }
    void Apri(Nem& n) {
        n.via = true;
        for (int s = -1; s <= 1; s += 2) { Nem p; p.tipo = PINZA; p.corsia = Avvolgi(n.corsia + s); p.z = std::max(0.0f, n.z); p.da = n.corsia; p.salto = 1; nem.push_back(p); }
    }
    void Abbatti(Nem& n, bool apre) {
        if (n.via) return;
        Vector2 q = Centro(n.corsia, std::max(0.0f, n.z));
        Color col = ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0xff3a5a));
        part.Esplosione(q, col, 22, 380 * Scala(n.z) + 100, 6, 0.6f);
        Punti(IntDi(Elem("nemici", n.tipo), "punti", PUNTI_N[n.tipo]), { q.x, q.y - 30 }, Hex(0xffe066), 30);
        Suona("po_colpito");
        regista.Bersaglio();
        if (n.tipo == CISTERNA && apre) { Apri(n); return; }
        n.via = true;
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        int meta = corsia;
        if (tuffo) {
            // la corsia senza spine piu' vicina
            int best = corsia, bd = 99;
            for (int l = 0; l < NL; l++) if (spine[l] >= 1) { int d = Distanza(l, corsia); if (d < bd) { bd = d; best = l; } }
            meta = best;
            if (bd == 99) { p.fuoco = p.fuocoP = true; return p; }
        } else {
            // pericolo: una pinza sul bordo vicina, o un colpo nemico nella corsia
            float best = 1e9f;
            for (auto& n : nem) {
                float s = n.z * 10 + Distanza(n.corsia, corsia) * 0.6f;
                if (n.tipo == PINZA && n.z <= 0.02f) s -= 4;
                if (s < best) { best = s; meta = n.corsia; }
            }
            int vicine = 0; for (auto& n : nem) if (n.z <= 0.05f && Distanza(n.corsia, corsia) <= 1) vicine++;
            if (vicine >= 1 && lampi > 0) { for (auto& n : nem) if (n.z <= 0.05f && Distanza(n.corsia, corsia) == 1 && n.tSalto < 0.2f) p.bomba = p.bombaP = true; }
            for (auto& c : colpi) if (c.nemico && c.corsia == corsia && c.z < 0.25f) { meta = Avvolgi(corsia + 2); }
            for (auto& n : nem) if (n.tipo == PULSAR && n.corsia == meta && n.z < 0.5f && std::sin(n.t * 5) > 0.3f) meta = Avvolgi(meta + 1);
            p.fuoco = p.fuocoP = true;
        }
        int v = Verso(corsia, meta);
        float frac = pos - std::floor(pos);
        if (v) p.x = (float)v;
        else if (std::fabs(frac - 0.5f) > 0.25f) p.x = 0;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        Color tubo = ColoreDi(Liv(), "tubo", Hex(0x3a7aff));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Hex(0x02020a), Hex(0x0a0620));
            Stelle(0, 0, tempo, 160);
            // cristalli che galleggiano
            for (int i = 0; i < 14; i++) {
                float x = Hash01(i * 3) * 1920, y = HUD + Hash01(i * 3 + 1) * 980 + std::sin(tempo * 0.4f + i) * 20, r = 30 + 60 * Hash01(i * 3 + 2);
                float a = tempo * 0.2f * (i % 2 ? 1 : -1) + i;
                Vector2 v[6]; for (int k = 0; k < 6; k++) { float aa = a + k * TAU / 6; v[k] = { x + std::cos(aa) * r * (k % 2 ? 0.5f : 1.0f), y + std::sin(aa) * r }; }
                for (int k = 0; k < 6; k++) DrawLineEx(v[k], v[(k + 1) % 6], 2, ConAlfa(Mescola(tubo, WHITE, 0.4f), 0.18f));
            }
        }
        float zEroe = tuffo ? zTuffo : 0;
        // il pozzo: anelli di profondita', bordi delle corsie
        for (int r = 0; r <= 8; r++) {
            float z = r / 8.0f;
            float a = 0.15f + 0.25f * (1 - z);
            for (int k = 0; k < NL; k++) DrawLineEx(P(k, z), P(k + 1, z), r == 0 ? 3.0f : 1.5f, ConAlfa(tubo, r == 0 ? 0.9f : a));
        }
        for (int k = 0; k <= NL; k++) LineaNeon(P(k, 0), P(k, 1), 2.5f, ConAlfa(tubo, 0.85f));
        // la corsia dell'artiglio si accende
        {
            Vector2 a = P(corsia, 0), b = P(corsia + 1, 0), c = P(corsia + 1, 1), d = P(corsia, 1);
            DrawTriangle(a, c, b, ConAlfa(tubo, 0.12f)); DrawTriangle(a, d, c, ConAlfa(tubo, 0.12f));
            DrawTriangle(a, b, c, ConAlfa(tubo, 0.12f)); DrawTriangle(a, c, d, ConAlfa(tubo, 0.12f));
        }
        // spine
        for (int l = 0; l < NL; l++) if (spine[l] < 1) { LineaNeon(Centro(l, 1), Centro(l, spine[l]), 4, Hex(0x4aff8a)); Bagliore(Centro(l, spine[l]).x, Centro(l, spine[l]).y, 14, Hex(0x4aff8a, 200)); }
        // nemici
        for (auto& n : nem) {
            Color col = ColoreDi(Elem("nemici", n.tipo), "colore", Hex(0xff3a5a));
            float z = std::max(0.0f, n.z);
            Vector2 a = P(n.corsia, z), b = P(n.corsia + 1, z);
            if (n.salto > 0) { float t = n.salto; Vector2 a0 = P(n.da, z), b0 = P(n.da + 1, z); a = Vector2Lerp(a, a0, t); b = Vector2Lerp(b, b0, t); }
            Vector2 c = Vector2Lerp(a, b, 0.5f), dz = Vector2Subtract(Centro(n.corsia, std::min(1.0f, z + 0.06f)), Centro(n.corsia, z));
            float w = Vector2Distance(a, b);
            Vector2 u = Vector2Normalize(Vector2Subtract(b, a)), nn = { -u.y, u.x };
            if (Vector2DotProduct(nn, dz) < 0) nn = { -nn.x, -nn.y };
            float h = w * 0.35f;
            switch (n.tipo) {
            case PINZA: {   // un fiocco: due triangoli
                Vector2 m = Vector2Add(c, Vector2Scale(nn, h));
                LineaNeon(a, m, 3, col); LineaNeon(m, b, 3, col); LineaNeon(a, Vector2Add(b, Vector2Scale(nn, h * 2)), 3, col); LineaNeon(b, Vector2Add(a, Vector2Scale(nn, h * 2)), 3, col);
                break;
            }
            case CISTERNA: {
                Vector2 v1 = Vector2Add(c, Vector2Scale(nn, -h)), v2 = Vector2Add(c, Vector2Scale(u, w * 0.4f)), v3 = Vector2Add(c, Vector2Scale(nn, h)), v4 = Vector2Add(c, Vector2Scale(u, -w * 0.4f));
                LineaNeon(v1, v2, 3, col); LineaNeon(v2, v3, 3, col); LineaNeon(v3, v4, 3, col); LineaNeon(v4, v1, 3, col);
                LineaNeon(v1, v3, 2, Mescola(col, WHITE, 0.4f)); LineaNeon(v2, v4, 2, Mescola(col, WHITE, 0.4f));
                break;
            }
            case PUNTA: {
                Vector2 prev = c;
                for (int k = 1; k <= 16; k++) { float a2 = k * 0.7f + tempo * 6, r = w * 0.03f * k; Vector2 q{ c.x + std::cos(a2) * r, c.y + std::sin(a2) * r }; LineaNeon(prev, q, 2, col); prev = q; }
                break;
            }
            case PULSAR: {
                bool pulsa = std::sin(n.t * 5) > 0.6f;
                Vector2 prev = a;
                for (int k = 1; k <= 6; k++) { Vector2 q = Vector2Add(Vector2Lerp(a, b, k / 6.0f), Vector2Scale(nn, (k % 2 ? 1 : -1) * h * (pulsa ? 1.2f : 0.5f))); if (k == 6) q = b; LineaNeon(prev, q, 3, pulsa ? WHITE : col); prev = q; }
                if (pulsa) for (int r = 0; r < 6; r++) { Vector2 a3 = P(n.corsia, r / 6.0f), b3 = P(n.corsia + 1, r / 6.0f); DrawLineEx(a3, b3, 3, ConAlfa(col, 0.5f)); }
                break;
            }
            default: {
                for (int k = 0; k < 5; k++) { float a2 = k * TAU / 5 + tempo * 8; Vector2 q{ c.x + std::cos(a2) * w * 0.4f, c.y + std::sin(a2) * w * 0.4f }; LineaNeon(c, q, 3, ColorFromHSV(std::fmod(k * 72 + tempo * 300, 360), 0.7f, 1)); }
                break;
            }
            }
        }
        // colpi
        for (auto& c : colpi) {
            Vector2 q = Centro(c.corsia, std::min(1.0f, c.z));
            float r = 14 * Scala(c.z) + 3;
            if (c.nemico) { Bagliore(q.x, q.y, r * 3, Hex(0xff5a5a, 200)); DrawPoly(q, 4, r, tempo * 300, Hex(0xffb0b0)); }
            else { Bagliore(q.x, q.y, r * 2.5f, Hex(0xffffa0, 200)); DrawCircleV(q, r, WHITE); }
        }
        // l'artiglio
        if (!InMorte()) {
            Color ca = ColoreDi(Gen(), "artiglio", Hex(0xffe14a));
            float fx = pos - std::floor(pos);
            Vector2 a = P(corsia, zEroe), b = P(corsia + 1, zEroe);
            Vector2 c = Vector2Lerp(a, b, Clamp(fx, 0.15f, 0.85f));
            Vector2 inn = Vector2Subtract(Centro(corsia, std::min(1.0f, zEroe + 0.05f)), Centro(corsia, zEroe));
            inn = Vector2Normalize(inn);
            float w = Vector2Distance(a, b);
            Vector2 out = { -inn.x * w * 0.3f, -inn.y * w * 0.3f };
            Vector2 k1 = Vector2Add(a, Vector2Scale(out, 0.6f)), k2 = Vector2Add(b, Vector2Scale(out, 0.6f)), tip = Vector2Add(c, Vector2Scale(inn, w * 0.15f));
            Vector2 back = Vector2Add(c, Vector2Scale(out, 1.4f));
            LineaNeon(a, k1, 4, ca); LineaNeon(k1, back, 4, ca); LineaNeon(back, k2, 4, ca); LineaNeon(k2, b, 4, ca);
            LineaNeon(a, tip, 3, ca); LineaNeon(tip, b, 3, ca);
            Bagliore(c.x, c.y, w * 0.6f, ConAlfa(ca, 0.35f));
        }
        if (tLampo > 0) DrawRectangle(0, 0, 1920, 1080, ConAlfa(WHITE, tLampo));
    }
    void HudExtra() override {
        Scritta("LAMPI", 430, 30, 22, Hex(0xffe14a), -1);
        for (int i = 0; i < lampi; i++) { Vector2 c{ 450.0f + i * 34, 64 }; DrawPoly(c, 3, 12, -90, Hex(0xffe14a)); }
        Scritta("NEMICI " + std::to_string(coda.size() + nem.size()), 1420, 46, 26, Hex(0xff8aa0), 0);
    }
    void DisegnaVita(float x, float y, float s) override {
        Color ca = ColoreDi(Gen(), "artiglio", Hex(0xffe14a));
        Vector2 a{ x - 22 * s, y + 8 * s }, b{ x + 22 * s, y + 8 * s }, t{ x, y - 14 * s };
        DrawLineEx(a, t, 4, ca); DrawLineEx(t, b, 4, ca); DrawLineEx(a, { x, y }, 3, ca); DrawLineEx({ x, y }, b, 3, ca);
    }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaPozzo() { return std::unique_ptr<GiocoArcade>(new Pozzo()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaPozzo() { return sala::CreaPozzo(); }
}  // namespace arcade
