// FOCA BREZZA E I BLOCCHI DI GHIACCIO - spingi i blocchi di ghiaccio sui nemici (genere dei labirinti di blocchi da spingere, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Brezza, una foca con la sciarpa, vive in un recinto pieno di blocchi di ghiaccio. Spingendo un blocco
// questo scivola finche' sbatte e schiaccia i Draghetti (draghetti di ghiaccio) che trova sulla strada;
// se il blocco non puo' muoversi, si rompe. Alcuni blocchi nascondono le uova dei Draghetti: rompili
// prima che si schiudano! Spingendo il muretto di neve del bordo, i Draghetti vicini restano storditi.
// Mettere in fila i tre CRISTALLI da' un grande bonus e stordisce tutti.
#include "arcade_sala.h"
#include "materia.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { VUOTO = 0, GHIACCIO = 1, CRISTALLO = 2 };
struct Fiocco { Mobile m; int el = 0; float stordito = 0, nascita = 0; bool rompe = false; int vista = 0; };
struct Scivolo { int tipo; bool uovo; int x, y; float t; int d; int schiacciati = 0; };
struct Briciola { int x, y; float t; };

const char* NOMI_F[4] = { "Draghetto Rosso", "Draghetto Verde", "Draghetto Arancio", "Draghetto Viola" };
const char* COL_F[4] = { "#e83a4a", "#3ab84a", "#ff8a1a", "#9a4ad8" };
static Color HexS(const std::string& s) { unsigned v = 0; if (s.size() > 1) sscanf(s.c_str() + 1, "%x", &v); return Hex(v); }

class Foca : public Sala {
public:
    const char* Nome() const override { return "foca"; }
    std::string Titolo() const override { return "Foca Brezza e i Blocchi di Ghiaccio"; }
    std::string NomeEroe() const override { return "Brezza"; }
    const char* Missione() const override { return "Spingi i blocchi di ghiaccio e schiaccia tutti i Draghetti!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD o levetta: Brezza cammina fra i blocchi",
                 "Spazio / A / clic: spingi il blocco davanti (scivola) o rompilo se non puo' muoversi",
                 "Spingi il muretto del bordo: i Draghetti vicini restano storditi (toccali per cacciarli)",
                 "Rompi i blocchi con le uova prima che si schiudano. Tre cristalli in fila: grande bonus!" };
    }
    json GeneralePredefinito() const override {
        return { { "colore", "#c8d4e0" }, { "sciarpa", "#e8342a" }, { "velocitaEroe", 5.2 }, { "puntiSchiaccia", 400 }, { "puntiUovo", 500 },
                 { "puntiStordito", 100 }, { "puntiCristalli", 5000 }, { "puntiRompi", 30 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("colore", "Colore di Brezza"), Cn("sciarpa", "Colore della sciarpa"), N("velocitaEroe", "Velocita' (caselle al secondo)", 2, 12, 0.1, "%.1f"),
                             N("puntiSchiaccia", "Punti per un Draghetto schiacciato (poi raddoppiano)", 0, 5000, 10), N("puntiUovo", "Punti per un uovo rotto", 0, 5000, 10),
                             N("puntiStordito", "Punti per un Draghetto stordito cacciato", 0, 5000, 10), N("puntiCristalli", "Punti per i tre cristalli in fila", 0, 50000, 100),
                             N("puntiRompi", "Punti per un blocco rotto", 0, 500, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La Banchisa", "Il Lago Gelato", "La Grotta Azzurra", "Il Fiordo", "L'Iceberg Grande",
                                 "La Notte Polare", "Il Ghiacciaio", "L'Aurora", "La Tormenta", "Il Polo" };
        const char* pav[10] = { "#2a5a8a", "#2a6a7a", "#1a3a6a", "#3a5a7a", "#2a4a6a", "#14203a", "#3a6a8a", "#1a2a4a", "#4a5a6a", "#2a3a5a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "uova", 6 + k / 2 }, { "attivi", std::min(5, 3 + k / 3) }, { "rompere", std::min(0.9, 0.15 + k * 0.08) },
                          { "pavimento", pav[k] }, { "muro", "#e8f4ff" }, { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 400 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del recinto (0 = nuova ogni partita)", 0, 99999, 1), N("uova", "Uova nascoste nei blocchi", 1, 16, 1),
                             N("attivi", "Draghetti in giro insieme", 1, 8, 1), N("rompere", "Quanto spesso i Draghetti rompono il ghiaccio (0..1)", 0, 1, 0.05, "%.2f"),
                             Cn("pavimento", "Colore del pavimento"), Cn("muro", "Colore del muretto di neve") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("fiocchetti", "Draghetti", true,
                                   "I draghetti di ghiaccio che nascono dalle uova: nome, colore delle squame, velocita' e furbizia. Nascono a turno nell'ordine della lista.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore del berretto"), N("velocita", "Velocita' (% di Brezza)", 30, 200, 5),
                                                 N("furbizia", "Furbizia (0..1)", 0, 1, 0.05, "%.2f") }),
                                   1, 8, "Draghetto"));
        json s = json::array();
        for (int k = 0; k < 4; k++) s.push_back({ { "nome", NOMI_F[k] }, { "colore", COL_F[k] }, { "velocita", 78 + k * 4 }, { "furbizia", 0.55 + k * 0.08 } });
        pred["fiocchetti"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "fo_spinta", "Blocco che scivola" }, { "fo_rompe", "Blocco rotto" }, { "fo_schiaccia", "Draghetto schiacciato" }, { "fo_uovo", "Uovo rotto" },
                 { "fo_nasce", "Draghetto che nasce" }, { "fo_muro", "Muretto scosso" }, { "fo_cristalli", "Tre cristalli in fila" } };
    }
    void CreaSuoni() override {
        CreaSuono("fo_spinta", 0.35f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.06f; return 0.4f * y * Inviluppo(t, 0, 0.35f, 1.2f) + 0.1f * Onda(0, (1400 - 900 * t) * t) * Inviluppo(t, 0, 0.25f, 2); });
        CreaSuono("fo_rompe", 0.35f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.35f, 2.5f) + 0.12f * Onda(0, (2600 + 800 * std::sin(t * 200)) * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("fo_schiaccia", 0.5f, [](float t) { return 0.26f * Onda(1, (700 - 500 * t) * t) * Inviluppo(t, 0, 0.5f, 1.3f) + 0.15f * Rumore() * Inviluppo(t, 0, 0.1f, 3); });
        CreaSuono("fo_uovo", 0.35f, [](float t) { static const float m[] = { 1047, 1319, 1568 }; int n = std::min(2, (int)(t * 9)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.35f, 1.3f); });
        CreaSuono("fo_nasce", 0.45f, [](float t) { return 0.2f * Onda(2, (300 + 600 * t) * t) * Inviluppo(t, 0, 0.45f, 1.2f); });
        CreaSuono("fo_muro", 0.5f, [](float t) { return 0.35f * Onda(3, (70 + 20 * std::sin(t * 90)) * t) * Inviluppo(t, 0, 0.5f, 1.4f) + 0.15f * Rumore() * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("fo_cristalli", 1.2f, [](float t) { static const float m[] = { 784, 988, 1175, 1568, 1976, 2349, 3136 }; int n = std::min(6, (int)(t * 10)); return 0.2f * Onda(3, m[n] * t) * Inviluppo(t, 0, 1.2f, 1); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Brezza - Tema", 144, 8, "G5:1 A5:1 G5:1 E5:1 C5:2 E5:2 F5:1 G5:1 A5:1 F5:1 D5:4 E5:1 F5:1 G5:1 C6:1 B5:1 A5:1 G5:1 F5:1 E5:2 D5:2 C5:4",
                    "C4:1 E4:1 G4:1 E4:1 D4:1 F4:1 A4:1 F4:1", "C2:1 G2:1 C3:1 G2:1 D2:1 A2:1 D3:1 A2:1", "K.hKS.h.K.hKS.hh", 3, 1),
            Componi("Brezza - Pattini", 156, 8, "E6:1 D6:1 C6:1 B5:1 C6:1 D6:1 E6:2 G5:1 A5:1 B5:1 C6:1 D6:2 B5:2 C6:1 B5:1 A5:1 G5:1 F5:1 E5:1 D5:1 F5:1 E5:4",
                    "C4:1 G4:1 E4:1 G4:1 G3:1 D4:1 B3:1 D4:1", "C2:1 C3:1 C2:1 C3:1 G1:1 G2:1 G1:1 G2:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Brezza - Aurora", 112, 8, "A4:2 E5:2 D5:1 C5:1 B4:2 C5:2 A4:1 B4:1 C5:2 E5:2 A5:2 G5:1 F5:1 E5:2 D5:2 C5:1 B4:1 A4:4",
                    "A3:2 E4:2 F3:2 C4:2 C4:2 G4:2 E3:2 B3:2", "A1:1 E2:1 A2:1 E2:1 F1:1 C2:1 F2:1 C2:1", "K.h.S.h.K.h.S.ho"),
            Componi("Brezza - Tormenta", 164, 8, "D5:1 D5:1 F5:1 A5:1 D6:1 C6:1 A5:2 A#5:1 A5:1 G5:1 F5:1 E5:2 C5:2 D5:1 F5:1 A5:1 C6:1 A#5:1 G5:1 E5:1 C#5:1 D5:4",
                    "D4:1 F4:1 A4:1 F4:1 A#3:1 D4:1 F4:1 D4:1", "D2:1 D3:1 D2:1 D3:1 A#1:1 A#2:1 A1:1 A2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    static constexpr int L = 13, A = 15;
    std::vector<unsigned char> campo;
    std::vector<unsigned char> uova;      // 1 = c'e' un uovo nel blocco
    std::vector<Fiocco> fio;
    std::vector<Scivolo> scivoli;
    std::vector<Briciola> briciole;
    Mobile eroe;
    int vista = 1;
    bool sinistra = false;
    float tSpinta = 0, tMuro[4] = { 0, 0, 0, 0 }, tMostraUova = 0, tNascita = 0, tLiv = 0;
    int nati = 0, catena = 0;
    bool cristalliFatti = false;
    float cella = 60;
    Vector2 orig{ 0, 0 };
    Moviola corre, ferma, spinge, colpita, festa, drago[4], dragoKO[4];
    Texture2D tGhiaccio{}, tCristallo{}, tUovo{};
    std::string firma;

    // ---------------- grafica ----------------
    // un cubo di ghiaccio visto un poco dall'alto: la faccia di sopra smussata, quella davanti piu' scura, la luce che passa dentro
    static Texture2D Cubo(Color t, bool gemma) {
        const int N = 192; std::vector<Color> o(N * N, Color{ 0, 0, 0, 0 }); const Color* g = materia::Punti(materia::GHIACCIO); const float m = 5, r = 16, alta = 40;
        auto Bordo = [&](float x, float y, float y0, float y1) { float qx = std::max(std::fabs(x - N / 2.0f) - (N / 2.0f - m - r), 0.0f), cy = (y0 + y1) / 2, qy = std::max(std::fabs(y - cy) - ((y1 - y0) / 2 - r), 0.0f); return r - std::sqrt(qx * qx + qy * qy); };
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            float d = Bordo(x + 0.5f, y + 0.5f, m, N - m), su = Bordo(x + 0.5f, y + 0.5f, m, N - m - alta); if (d <= 0) continue;
            float k = g[((y * 5 / 4 + 90) & 511) * 512 + ((x * 5 / 4 + 40) & 511)].g / 255.0f, l, bi = 0;
            if (su > 0) { float e = std::max(0.0f, 1 - su / 11), dx = (x - N / 2.0f) / N, dy = (y - (N - alta) / 2.0f) / N; l = 0.72f + 0.55f * k * k + 0.16f * (-dx - dy); bi = 0.55f * e * std::max(0.0f, 0.5f - (dx + dy) * 1.2f) + 0.10f; l -= 0.22f * e * std::max(0.0f, dx + dy); }
            else { float v = (y - (N - m - alta)) / alta; l = 0.60f + 0.34f * k - 0.26f * v; bi = 0.10f * (1 - v); }
            if (gemma) { float a = std::atan2(y - N * 0.42f, x - N / 2.0f), q = std::fabs(std::sin(a * 4 + 0.4f)), rr = std::sqrt((x - N / 2.0f) * (x - N / 2.0f) + (y - N * 0.42f) * (y - N * 0.42f)) / N; if (su > 0) { l *= 0.72f + 0.5f * q; bi += std::max(0.0f, 0.30f - rr) * 1.6f; } }
            auto Z = [&](float c) { return (unsigned char)(255 * std::max(0.0f, std::min(1.0f, c / 255.0f * l * 1.05f + bi))); }; o[y * N + x] = { Z(t.r), Z(t.g), Z(t.b), (unsigned char)(255 * std::min(1.0f, d)) };
        }
        Image im{ o.data(), N, N, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 }; Texture2D q = LoadTextureFromImage(im); GenTextureMipmaps(&q); SetTextureFilter(q, TEXTURE_FILTER_TRILINEAR); return q;
    }
    void PreparaGrafica() override {
        std::string col = Esa(ColoreDi(Gen(), "colore", Hex(0xc8d4e0))), sc = Esa(ColoreDi(Gen(), "sciarpa", Hex(0xe8342a)));
        std::string f = col + sc;
        for (int k = 0; k < 4; k++) f += Esa(ColoreDi(Elem("fiocchetti", k), "colore", HexS(COL_F[k])));
        if (f == firma && tUovo.id) return;
        firma = f;
        { Color a = HexS(col), b = HexS(sc); corre.Bestia(B_FOCA, a, b, 1); ferma.Bestia(B_FOCA, a, b, 0); spinge.Bestia(B_FOCA, a, b, 6, 6); colpita.Bestia(B_FOCA, a, b, 8); festa.Bestia(B_FOCA, a, b, 4); }
        for (int k = 0; k < 4; k++) { Color a = ColoreDi(Elem("fiocchetti", k), "colore", HexS(COL_F[k])); drago[k].Bestia(B_DRAGO, a, Hex(0xd8f4ff), 1); dragoKO[k].Bestia(B_DRAGO, a, Hex(0xd8f4ff), 8, 6); }
        Libera(tGhiaccio); tGhiaccio = Cubo(Hex(0x86cdf0), false); Libera(tCristallo); tCristallo = Cubo(Hex(0xe07ad8), true);
        Libera(tUovo); tUovo = Dipinto(128, 128, [](K& c) { Ovale(c, 64, 68, 34, 44, "#fff8e8"); Tondo(c, 50, 56, 6, "#9ad8ff", false); Tondo(c, 76, 80, 8, "#9ad8ff", false); Tondo(c, 66, 40, 5, "#9ad8ff", false); Lucido(c, 50, 44, 10, 16); });
    }

    // ---------------- livello ----------------
    int Idx(int x, int y) const { return y * L + x; }
    bool Dentro(int x, int y) const { return x >= 0 && y >= 0 && x < L && y < A; }
    unsigned char Cella(int x, int y) const { return Dentro(x, y) ? campo[Idx(x, y)] : 255; }
    bool Vuota(int x, int y) const { return Dentro(x, y) && campo[Idx(x, y)] == VUOTO && !Occupata(x, y); }
    bool Occupata(int x, int y) const { for (auto& s : scivoli) if ((s.x == x && s.y == y) || (s.d >= 0 && s.x + DX[s.d] == x && s.y + DY[s.d] == y)) return true; return false; }
    void IniziaLivello() override {
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 29 : seme * 7919 + (uint64_t)livello * 131 + 17);
        campo.assign(L * A, GHIACCIO); uova.assign(L * A, 0);
        // labirinto perfetto sulle caselle pari, poi qualche passaggio in piu'
        std::vector<int> pila = { Idx(0, 0) }; campo[Idx(0, 0)] = VUOTO;
        while (!pila.empty()) {
            int v = pila.back(); int x = v % L, y = v / L;
            int ord[4] = { 0, 1, 2, 3 }; for (int i = 3; i > 0; i--) std::swap(ord[i], ord[r.I(0, i)]);
            bool mosso = false;
            for (int d : ord) {
                int nx = x + DX[d] * 2, ny = y + DY[d] * 2;
                if (!Dentro(nx, ny) || campo[Idx(nx, ny)] == VUOTO) continue;
                campo[Idx(x + DX[d], y + DY[d])] = VUOTO; campo[Idx(nx, ny)] = VUOTO;
                pila.push_back(Idx(nx, ny)); mosso = true; break;
            }
            if (!mosso) pila.pop_back();
        }
        for (int y = 0; y < A; y++) for (int x = 0; x < L; x++) if ((x % 2) != (y % 2) && campo[Idx(x, y)] == GHIACCIO && r.P(0.1f)) campo[Idx(x, y)] = VUOTO;
        // tre cristalli lontani fra loro (non sul bordo)
        std::vector<int> blocchi;
        for (int y = 1; y < A - 1; y++) for (int x = 1; x < L - 1; x++) if (campo[Idx(x, y)] == GHIACCIO) blocchi.push_back(Idx(x, y));
        for (size_t i = blocchi.size(); i > 1; i--) std::swap(blocchi[i - 1], blocchi[r.I(0, (int)i - 1)]);
        int messi = 0;
        std::vector<int> cr;
        for (int v : blocchi) {
            if (messi >= 3) break;
            bool lontano = true; for (int c : cr) if (std::abs(c % L - v % L) + std::abs(c / L - v / L) < 4) lontano = false;
            if (!lontano) continue;
            campo[v] = CRISTALLO; cr.push_back(v); messi++;
        }
        // uova nei blocchi di ghiaccio (lontano dalla partenza in mezzo)
        int nu = std::max(1, std::min(16, IntDi(Liv(), "uova", 6))), mu = 0;
        for (int v : blocchi) {
            if (mu >= nu) break;
            if (campo[v] != GHIACCIO || (std::abs(v % L - L / 2) < 3 && std::abs(v / L - A / 2) < 3)) continue;
            uova[v] = 1; mu++;
        }
        // partenza: il centro libero
        campo[Idx(L / 2, A / 2)] = VUOTO; uova[Idx(L / 2, A / 2)] = 0;
        nati = 0; catena = 0; cristalliFatti = false; tLiv = 0; fio.clear();
        scivoli.clear(); briciole.clear();
        Rinasci();
        tMostraUova = 2.5f;
    }
    void Rinasci() override {
        eroe = Mobile{}; eroe.x = L / 2; eroe.y = A / 2; eroe.d = -1; vista = 1;
        scivoli.clear();
        for (auto& t : tMuro) t = 0;
        // i Draghetti in giro tornano nelle uova? no: si spostano lontano da Brezza
        for (auto& f : fio) {
            f.m.t = 0; f.m.d = -1; f.stordito = 0;
            if (std::abs(f.m.x - eroe.x) + std::abs(f.m.y - eroe.y) < 5) {
                for (int k = 0; k < 4; k++) { int cx = k % 2 ? L - 1 : 0, cy = k / 2 ? A - 1 : 0; if (campo[Idx(cx, cy)] == VUOTO) { f.m.x = cx; f.m.y = cy; break; } }
            }
        }
        tNascita = fio.empty() ? 2.5f : 1.0f;
    }
    int UovaRimaste() const { int n = 0; for (auto u : uova) n += u; return n; }
    void Schiudi() {
        // fa nascere un Draghetto da un uovo (il blocco sparisce)
        int scelto = -1, meglio = -1;
        for (int i = 0; i < L * A; i++) {
            if (!uova[i]) continue;
            int d = std::abs(i % L - eroe.x) + std::abs(i / L - eroe.y);
            int v = d * 7 + (int)((caso.Nuovo() >> 20) % 5);
            if (d >= 4 && v > meglio) { meglio = v; scelto = i; }
        }
        if (scelto < 0) for (int i = 0; i < L * A; i++) if (uova[i]) { scelto = i; break; }
        if (scelto < 0) return;
        uova[scelto] = 0; campo[scelto] = VUOTO;
        Fiocco f; f.m.x = scelto % L; f.m.y = scelto / L; f.nascita = 1.0f;
        int tipi = cfg.contains("fiocchetti") && cfg["fiocchetti"].is_array() && !cfg["fiocchetti"].empty() ? (int)cfg["fiocchetti"].size() : 1;
        f.el = nati % tipi; nati++;
        fio.push_back(f);
        Suona("fo_nasce");
        briciole.push_back({ f.m.x, f.m.y, 0.5f });
    }

    // ---------------- gioco ----------------
    Vector2 Centro(float x, float y) const { return { orig.x + (x + 0.5f) * cella, orig.y + (y + 0.5f) * cella }; }
    Vector2 PosS(const Scivolo& s) const { return Centro(s.x + (s.d >= 0 ? DX[s.d] * s.t : 0), s.y + (s.d >= 0 ? DY[s.d] * s.t : 0)); }
    Vector2 PosM(const Mobile& m) const { Vector2 p = m.Pos(1, { 0, 0 }); return Centro(p.x - 0.5f, p.y - 0.5f); }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        tLiv += dt;
        if (tMostraUova > 0) tMostraUova -= dt;
        for (auto& t : tMuro) t = std::max(0.0f, t - dt);
        tSpinta -= dt;
        int chiesta = DirDaPad(p, -1);
        // movimento a caselle
        if (eroe.d < 0) {
            if (chiesta >= 0) {
                vista = chiesta; if (chiesta == 0) sinistra = false; else if (chiesta == 2) sinistra = true;
                if (Vuota(eroe.x + DX[chiesta], eroe.y + DY[chiesta]) && !p.fuocoP) { eroe.d = chiesta; eroe.t = 0; }
            }
        } else if (chiesta == Opposta(eroe.d)) {
            eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; eroe.d = chiesta; eroe.t = 1 - eroe.t; vista = chiesta;
            if (chiesta == 0) sinistra = false; else if (chiesta == 2) sinistra = true;
        }
        if (eroe.d >= 0) {
            eroe.t += NumDi(Gen(), "velocitaEroe", 5.2f) * vel * dt;
            if (eroe.t >= 1) {
                eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; eroe.t = 0;
                if (chiesta >= 0 && Vuota(eroe.x + DX[chiesta], eroe.y + DY[chiesta]) && !p.fuocoP) {
                    eroe.d = chiesta; vista = chiesta; if (chiesta == 0) sinistra = false; else if (chiesta == 2) sinistra = true;
                } else { if (chiesta >= 0) vista = chiesta; eroe.d = -1; }
            }
        }
        // spinta
        if (p.fuocoP && eroe.d < 0 && tSpinta <= 0) Spingi();
        Vector2 pe = PosM(eroe);
        // blocchi che scivolano
        for (auto& s : scivoli) {
            if (s.d < 0) continue;
            s.t += 13.0f * dt;
            while (s.d >= 0) {
                int nx = s.x + DX[s.d], ny = s.y + DY[s.d];
                if (!Dentro(nx, ny) || campo[Idx(nx, ny)] != VUOTO) { s.t = 0; s.d = -1; break; }
                if (s.t < 1) break;
                s.x = nx; s.y = ny; s.t -= 1;
            }
            // schiaccia i Draghetti che tocca
            Vector2 qb = PosS(s);
            for (auto& f : fio) {
                if (f.m.x < -50) continue;
                if (Vector2Distance(PosM(f.m), qb) < cella * 0.7f) {
                    int pt = IntDi(Gen(), "puntiSchiaccia", 400) << std::min(4, s.schiacciati);
                    s.schiacciati++;
                    Suona("fo_schiaccia");
                    Punti(pt, PosM(f.m), Hex(0xffe066), 42);
                    part.Esplosione(PosM(f.m), Hex(0xf4f8ff), 30, 340, 8, 0.8f);
                    regista.Bersaglio();
                    f.m.x = -100;
                }
            }
            if (s.d < 0) { campo[Idx(s.x, s.y)] = (unsigned char)s.tipo; uova[Idx(s.x, s.y)] = s.uovo; Scuoti(0.1f); }
        }
        scivoli.erase(std::remove_if(scivoli.begin(), scivoli.end(), [](const Scivolo& s) { return s.d < 0; }), scivoli.end());
        fio.erase(std::remove_if(fio.begin(), fio.end(), [](const Fiocco& f) { return f.m.x < -50; }), fio.end());
        ControllaCristalli();
        for (auto& b : briciole) b.t -= dt;
        briciole.erase(std::remove_if(briciole.begin(), briciole.end(), [](const Briciola& b) { return b.t <= 0; }), briciole.end());
        // nascite: ce ne devono essere sempre 'attivi' in giro
        int attivi = std::max(1, std::min(8, IntDi(Liv(), "attivi", 3)));
        if ((int)fio.size() < attivi && UovaRimaste() > 0) {
            tNascita -= dt;
            if (tNascita <= 0) { Schiudi(); tNascita = fio.size() < 1 ? 0.6f : 1.6f; }
        }
        // Draghetti
        int ex = eroe.x + (eroe.d >= 0 && eroe.t > 0.5f ? DX[eroe.d] : 0), ey = eroe.y + (eroe.d >= 0 && eroe.t > 0.5f ? DY[eroe.d] : 0);
        float rompere = NumDi(Liv(), "rompere", 0.3f) * (1 + tLiv / 90.0f);
        for (auto& f : fio) {
            if (f.nascita > 0) { f.nascita -= dt; continue; }
            if (f.stordito > 0) {
                f.stordito -= dt;
                if (Vector2Distance(PosM(f.m), pe) < cella * 0.6f) {
                    Suona("fo_schiaccia"); Punti(IntDi(Gen(), "puntiStordito", 100), PosM(f.m), Hex(0x9ad8ff), 36);
                    part.Esplosione(PosM(f.m), Hex(0xf4f8ff), 20, 260, 6, 0.6f); f.m.x = -100;
                }
                continue;
            }
            const json& ej = Elem("fiocchetti", f.el);
            f.m.vel = NumDi(Gen(), "velocitaEroe", 5.2f) * vel * NumDi(ej, "velocita", 80) / 100.0f * (0.85f + 0.15f * regista.sfida);
            float furbo = NumDi(ej, "furbizia", 0.6f);
            Mobile& m = f.m;
            auto Lib = [&](int x, int y) { return Vuota(x, y); };
            Griglia gg; gg.Crea(L, A, 0);
            AvanzaMobile(gg, m, dt, Lib, [&](Mobile& mm) {
                int vietata = mm.d >= 0 ? Opposta(mm.d) : -1;
                // a volte rompe il blocco davanti verso Brezza
                int verso = std::abs(ex - mm.x) > std::abs(ey - mm.y) ? (ex > mm.x ? 0 : 2) : (ey > mm.y ? 1 : 3);
                int bx = mm.x + DX[verso], by = mm.y + DY[verso];
                if (Cella(bx, by) == GHIACCIO && !uova[Idx(bx, by)] && caso.P(rompere * 0.25f)) {
                    campo[Idx(bx, by)] = VUOTO; briciole.push_back({ bx, by, 0.4f }); Suona("fo_rompe");
                    return verso;
                }
                std::vector<int> ok;
                for (int d = 0; d < 4; d++) if (d != vietata && Lib(mm.x + DX[d], mm.y + DY[d])) ok.push_back(d);
                if (ok.empty()) return vietata;
                if (caso.P(furbo)) { int d = VersoCasella(gg, mm.x, mm.y, ex, ey, Lib, vietata); if (d >= 0) return d; }
                return ok[caso.I(0, (int)ok.size() - 1)];
            });
            if (m.d >= 0) f.vista = m.d;
            if (Vector2Distance(PosM(m), pe) < cella * 0.6f) { Suona("sa_morte"); part.Esplosione(pe, Hex(0x9ad8ff), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        fio.erase(std::remove_if(fio.begin(), fio.end(), [](const Fiocco& f) { return f.m.x < -50; }), fio.end());
        regista.Osserva(dt, (pe.x - orig.x) / (L * cella), (pe.y - orig.y) / (A * cella), p.fuoco);
        if (fio.empty() && UovaRimaste() == 0 && scivoli.empty()) {
            int b = std::max(0, (int)(90 - tLiv)) * 50;
            if (b > 0) { punteggio += b; bonusLivello += b; }
            Completa();
        }
    }
    void Spingi() {
        int d = vista;
        int bx = eroe.x + DX[d], by = eroe.y + DY[d];
        tSpinta = 0.22f;
        if (!Dentro(bx, by)) {   // il muretto del bordo
            int lato = d;
            tMuro[lato] = 0.5f; Suona("fo_muro");
            for (auto& f : fio) {
                if (f.nascita > 0) continue;
                int fx = f.m.Cx(), fy = f.m.Cy();
                bool vicino = (lato == 0 && fx == L - 1) || (lato == 2 && fx == 0) || (lato == 1 && fy == A - 1) || (lato == 3 && fy == 0);
                if (vicino) f.stordito = 4.0f;
            }
            return;
        }
        unsigned char c = campo[Idx(bx, by)];
        if (c == VUOTO) return;
        bool muove = Vuota(bx + DX[d], by + DY[d]);
        bool fioDavanti = false;
        for (auto& f : fio) if (f.m.Cx() == bx + DX[d] && f.m.Cy() == by + DY[d]) fioDavanti = true;
        if (muove || fioDavanti) {
            Scivolo s; s.tipo = c; s.uovo = uova[Idx(bx, by)]; s.x = bx; s.y = by; s.t = 0; s.d = d;
            campo[Idx(bx, by)] = VUOTO; uova[Idx(bx, by)] = 0;
            scivoli.push_back(s); Suona("fo_spinta");
        } else if (c == GHIACCIO) {
            campo[Idx(bx, by)] = VUOTO;
            briciole.push_back({ bx, by, 0.4f });
            Suona("fo_rompe");
            Vector2 q = Centro((float)bx, (float)by);
            part.Esplosione(q, Hex(0xbfe8ff), 22, 260, 6, 0.6f);
            if (uova[Idx(bx, by)]) { uova[Idx(bx, by)] = 0; Suona("fo_uovo"); Punti(IntDi(Gen(), "puntiUovo", 500), q, Hex(0xffe066), 40); regista.Bersaglio(); }
            else punteggio += IntDi(Gen(), "puntiRompi", 30);
        }
    }
    void ControllaCristalli() {
        if (cristalliFatti) return;
        std::vector<int> cr;
        for (int i = 0; i < L * A; i++) if (campo[i] == CRISTALLO) cr.push_back(i);
        if (cr.size() != 3) return;
        std::sort(cr.begin(), cr.end());
        bool riga = cr[0] / L == cr[2] / L && cr[1] == cr[0] + 1 && cr[2] == cr[1] + 1;
        bool colonna = cr[0] % L == cr[2] % L && cr[1] == cr[0] + L && cr[2] == cr[1] + L;
        if (!riga && !colonna) return;
        cristalliFatti = true;
        bool bordo = false; for (int v : cr) if (v % L == 0 || v % L == L - 1 || v / L == 0 || v / L == A - 1) bordo = true;
        int pt = IntDi(Gen(), "puntiCristalli", 5000) * (bordo ? 1 : 2);
        Suona("fo_cristalli");
        Scritta2("TRE CRISTALLI!", { 960, 480 }, Hex(0xff9ad8), 60, 2.0f);
        Punti(pt, { 960, 560 }, Hex(0xffe066), 48);
        for (auto& f : fio) f.stordito = 6;
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        if (eroe.d >= 0 && eroe.t < 0.8f) { p.x = (float)DX[eroe.d]; p.y = (float)DY[eroe.d]; return p; }
        int ex = eroe.d >= 0 ? eroe.x + DX[eroe.d] : eroe.x, ey = eroe.d >= 0 ? eroe.y + DY[eroe.d] : eroe.y;
        if (eroe.d >= 0) return p;   // lascia arrivare
        Griglia gg; gg.Crea(L, A, 0);
        std::vector<int> peri(L * A, 99);
        for (auto& f : fio) {
            if (f.stordito > 0) continue;
            auto d = gg.Distanze(f.m.Cx(), f.m.Cy(), [&](int x, int y) { return Vuota(x, y) || (x == f.m.Cx() && y == f.m.Cy()); });
            for (int i = 0; i < L * A; i++) if (d[i] >= 0) peri[i] = std::min(peri[i], d[i]);
        }
        auto Passa = [&](int x, int y) { return Vuota(x, y) && peri[Idx(x, y)] > 1; };
        // 1) un colpo pronto da qui: blocco davanti e Draghetto sulla stessa linea oltre il blocco
        for (int d = 0; d < 4; d++) {
            int bx = ex + DX[d], by = ey + DY[d];
            if (Cella(bx, by) == VUOTO || Cella(bx, by) == 255) continue;
            int x = bx + DX[d], y = by + DY[d];
            for (int k = 0; k < 12 && Dentro(x, y) && campo[Idx(x, y)] == VUOTO; k++, x += DX[d], y += DY[d])
                for (auto& f : fio) if (f.nascita <= 0 && f.m.Cx() == x && f.m.Cy() == y) { p.x = (float)DX[d]; p.y = (float)DY[d]; p.fuoco = p.fuocoP = true; return p; }
        }
        // 2) un Draghetto stordito vicino: vai a prenderlo
        auto dist = gg.Distanze(ex, ey, Passa);
        int best = -1, bv = 1 << 30, dirColpo = -1;
        for (auto& f : fio) if (f.stordito > 1.0f) { int v = dist[Idx(f.m.Cx(), f.m.Cy())]; if (v >= 0 && v < bv) { bv = v; best = Idx(f.m.Cx(), f.m.Cy()); } }
        // 3) posizioni da cui spingere un blocco verso un Draghetto
        if (best < 0)
            for (auto& f : fio) {
                if (f.nascita > 0) continue;
                for (int d = 0; d < 4; d++) {
                    int x = f.m.Cx() - DX[d], y = f.m.Cy() - DY[d];
                    while (Dentro(x, y) && campo[Idx(x, y)] == VUOTO) { x -= DX[d]; y -= DY[d]; }
                    if (!Dentro(x, y)) continue;
                    int hx = x - DX[d], hy = y - DY[d];
                    if (!Dentro(hx, hy) || campo[Idx(hx, hy)] != VUOTO) continue;
                    int v = dist[Idx(hx, hy)]; if (v >= 0 && v < bv) { bv = v; best = Idx(hx, hy); dirColpo = d; }
                }
            }
        // 4) uova: vai a romperle
        if (best < 0)
            for (int i = 0; i < L * A; i++) {
                if (!uova[i]) continue;
                for (int d = 0; d < 4; d++) {
                    int hx = i % L - DX[d], hy = i / L - DY[d];
                    if (!Dentro(hx, hy) || campo[Idx(hx, hy)] != VUOTO) continue;
                    // romperlo: deve essere bloccato dietro
                    if (Vuota(i % L + DX[d], i / L + DY[d])) continue;
                    int v = dist[Idx(hx, hy)]; if (v >= 0 && v < bv) { bv = v; best = Idx(hx, hy); dirColpo = d; }
                }
            }
        int dir = -1;
        if (best >= 0 && best == Idx(ex, ey) && dirColpo >= 0) { p.x = (float)DX[dirColpo]; p.y = (float)DY[dirColpo]; p.fuoco = p.fuocoP = true; return p; }
        if (best >= 0) dir = VersoCasella(gg, ex, ey, best % L, best / L, Passa);
        if (dir < 0 || peri[Idx(ex, ey)] <= 2) {
            int m = -1; for (int k = 0; k < 4; k++) { int nx = ex + DX[k], ny = ey + DY[k]; if (!Vuota(nx, ny)) continue; int v = peri[Idx(nx, ny)]; if (v > m) { m = v; dir = k; } }
            // in trappola: spingi o rompi il blocco verso il Draghetto vicino
            if (m <= 1) for (int k = 0; k < 4; k++) { if (Cella(ex + DX[k], ey + DY[k]) == GHIACCIO) { p.x = (float)DX[k]; p.y = (float)DY[k]; p.fuoco = p.fuocoP = true; return p; } }
        }
        if (dir >= 0) { p.x = (float)DX[dir]; p.y = (float)DY[dir]; }
        return p;
    }

    int LuogoSala() const override { return amb::GHIACCIO; }
    float VeloSala() const override { return 0.25f; }
    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        cella = std::min((1080.0f - HUD - 90) / A, 1500.0f / L);
        orig = { (1920 - L * cella) / 2, HUD + 45 + (1080 - HUD - 90 - A * cella) / 2 };
        Color pav = ColoreDi(Liv(), "pavimento", Hex(0x2a5a8a)), muro = ColoreDi(Liv(), "muro", Hex(0xe8f4ff));
        if (!SfondoProprio()) {
            DrawRectangleGradientV(0, 0, 1920, 1080, Hex(0x0a1a3a), Hex(0x1a3a6a));
            for (int i = 0; i < 60; i++) { float x = std::fmod(i * 173.0f + tempo * (20 + i % 5 * 6), 1920.0f), y = std::fmod(i * 97.0f + tempo * (40 + i % 7 * 8), 1080.0f); DrawCircleV({ x, y }, 2 + i % 3, Hex(0xffffff, 150)); }
        }
        // muretto di neve (si scuote)
        float sx[4] = { 0, 0, 0, 0 };
        for (int k = 0; k < 4; k++) sx[k] = tMuro[k] > 0 ? std::sin(tempo * 80) * 6 * tMuro[k] * 2 : 0;
        float b = cella * 0.45f, lx = L * cella, ly = A * cella; Color gh = Lerp(pav, WHITE, 0.30f);
        materia::Ombra({ orig.x - b, orig.y - b, lx + 2 * b, ly + 2 * b + 16 }, 0.5f, 40);
        materia::Lastra(materia::GHIACCIO, { orig.x, orig.y, lx, ly }, gh, { 0, 0 }, 1.5f, 0);
        materia::Ombra({ orig.x, orig.y - 2, lx, 2 }, 0.45f, 22);
        materia::Lastra(materia::GHIACCIO, { orig.x - b + sx[2], orig.y - b, b, ly + 2 * b }, muro, { 70, 30 }, 0.8f, 9);
        materia::Lastra(materia::GHIACCIO, { orig.x + lx + sx[0], orig.y - b, b, ly + 2 * b }, muro, { 10, 90 }, 0.8f, 9);
        materia::Lastra(materia::GHIACCIO, { orig.x - b, orig.y - b + sx[3], lx + 2 * b, b }, muro, { 0, 0 }, 0.8f, 9);
        materia::Lastra(materia::GHIACCIO, { orig.x - b, orig.y + ly + sx[1], lx + 2 * b, b + 14 }, muro, { 40, 60 }, 0.8f, 9, 0.25f);
        materia::Ciglio(materia::NEVE, orig.x - b, orig.x + lx + b, orig.y - b + sx[3] + 4, 0, WHITE, 26);
        materia::Ciglio(materia::NEVE, orig.x - b, orig.x + lx + b, orig.y + ly + sx[1] + 3, 330, WHITE, 22);
        // blocchi
        float s = cella / 192.0f * 1.06f;
        for (int y = 0; y < A; y++)
            for (int x = 0; x < L; x++) {
                unsigned char c = campo[Idx(x, y)];
                if (c == VUOTO) continue;
                Vector2 q = Centro((float)x, (float)y);
                arcade::Sprite(c == CRISTALLO ? tCristallo : tGhiaccio, q.x, q.y, s);
                if (uova[Idx(x, y)] && tMostraUova > 0 && ((int)(tempo * 6)) % 2) cose::Disegna(cose::UOVO, q, cella * 0.7f);
                if (c == CRISTALLO && cristalliFatti) Bagliore(q.x, q.y, cella * 0.8f, Hex(0xff9ad8, (unsigned char)(120 + 80 * std::sin(tempo * 8))));
            }
        for (auto& sc : scivoli) { Vector2 q = PosS(sc); arcade::Sprite(sc.tipo == CRISTALLO ? tCristallo : tGhiaccio, q.x, q.y, s); }
        for (auto& br : briciole) {
            Vector2 q = Centro((float)br.x, (float)br.y);
            float k = br.t / 0.5f;
            for (int i = 0; i < 6; i++) { float a = i * 1.05f; DrawRectanglePro({ q.x + std::cos(a) * (1 - k) * cella * 0.5f, q.y + std::sin(a) * (1 - k) * cella * 0.5f, cella * 0.25f * k, cella * 0.25f * k }, { 0, 0 }, a * 57, Hex(0xbfe8ff, (unsigned char)(255 * k))); }
        }
        // Draghetti
        for (size_t i = 0; i < fio.size(); i++) {
            const Fiocco& f = fio[i];
            Vector2 q = PosM(f.m);
            float sc = cella / 256.0f * 1.45f;
            if (f.nascita > 0) sc *= 1 - f.nascita * 0.7f;
            Color t = f.stordito > 0 ? Hex(0xa8c8ff) : WHITE;
            if (!DisegnaGrafica(Elem("fiocchetti", f.el), q, cella * 1.1f, f.stordito > 0 ? "colpito" : "corsa|fermo", tempo, f.vista == 2))
                arcade::Sprite(f.stordito > 0 ? dragoKO[f.el % 4].A(tempo, 8) : drago[f.el % 4].A(tempo + i * 0.17f, 13), q.x, q.y - cella * 0.12f, sc, 0, t, f.vista == 2);
            if (f.stordito > 0) for (int k = 0; k < 3; k++) { float a = tempo * 5 + k * 2.1f; DrawCircleV({ q.x + std::cos(a) * cella * 0.4f, q.y - cella * 0.55f + std::sin(a) * 6 }, cella * 0.08f, Hex(0xffe14a)); }
        }
        // Brezza
        Vector2 pe = PosM(eroe);
        float sc = cella / 256.0f * 1.55f;
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : tSpinta > 0 ? "attacco" : eroe.d >= 0 ? "corsa" : "fermo";
        if (!EroeProprio(pe, cella * 1.1f, an, sinistra)) {
            Texture2D t = InMorte() ? colpita.A(tempo, 9) : InFesta() ? festa.A(tempo, 11) : tSpinta > 0 ? spinge.A(tempo, 14) : eroe.d >= 0 ? corre.A(tempo, 13) : ferma.A(tempo, 6);
            float salto = InFesta() ? std::fabs(std::sin(tempo * 10)) * cella * 0.3f : 0;
            arcade::Sprite(t, pe.x, pe.y - cella * 0.12f - salto, sc, 0, WHITE, sinistra);
        }
    }
    static Color Lerp(Color a, Color b, float k) { return { (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k), (unsigned char)(a.b + (b.b - a.b) * k), 255 }; }
    void HudExtra() override {
        Scritta("UOVA " + std::to_string(UovaRimaste()), 1300, 24, 26, Hex(0xfff0c0), -1);
        Scritta("DRAGHETTI " + std::to_string(fio.size()), 1300, 62, 26, Hex(0x9ad8ff), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(ferma.A(0), x, y - 4, 0.22f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaFoca() { return std::unique_ptr<GiocoArcade>(new Foca()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaFoca() { return sala::CreaFoca(); }
}  // namespace arcade
