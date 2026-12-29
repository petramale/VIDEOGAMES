// ZAPPETTA E IL SOTTOSUOLO GOMMOSO - scava le gallerie e gonfia di schiuma i mostriciattoli (genere degli scavatori, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Zappetta, una piccola minatrice con il caschetto e lo spruzzino della schiuma, scava gallerie nel terreno
// del giardino. Sotto terra vivono i Goblin e i Draghetti di fuoco (che
// sputano scintille). Lo spruzzino li avvolge di schiuma: quattro spruzzi e la bolla scoppia. I massi
// cadono se si scava sotto: schiacciano i mostri (e Zappetta!). I mostri a volte diventano fantasmi
// e passano nella terra. Quando ne resta uno solo, prova a scappare in superficie.
#include "arcade_sala.h"
#include "ambiente.h"
#include "materia.h"
#include "cose.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <deque>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

struct Mostro {
    Mobile m; int el = 0, forma = 0;
    bool fantasma = false; float gx = 0, gy = 0, tFant = 8, tStatoF = 0;
    float schiuma = 0, tSgonfia = 0;
    float tFuoco = 0; int dirFuoco = 0;   // lucertolo: >0 carica/sputa
    int vista = 0; bool fuga = false;
};
struct Masso { int x, y; int stato = 0; float t = 0, fy = 0; int schiacciati = 0; };

const char* NOMI_M[2] = { "Goblin", "Draghetto di fuoco" };
const char* COL_M[2] = { "#6a8a3a", "#b8402a" };
static Color HexS(const std::string& s) { unsigned v = 0; if (s.size() > 1) sscanf(s.c_str() + 1, "%x", &v); return Hex(v); }

class Zappetta : public Sala {
public:
    const char* Nome() const override { return "zappetta"; }
    std::string Titolo() const override { return "Zappetta e il Sottosuolo Gommoso"; }
    std::string NomeEroe() const override { return "Zappetta"; }
    const char* Missione() const override { return "Scava le gallerie e gonfia di schiuma tutti i mostriciattoli!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD o levetta: Zappetta cammina e scava",
                 "Spazio / A / clic (tieni premuto): spruzza la schiuma davanti; 4 spruzzi e la bolla scoppia",
                 "Scava sotto un masso e spostati: cade e schiaccia i mostri",
                 "Piu' sono in fondo, piu' punti valgono. Attenta alle fiammate dei draghetti!" };
    }
    json GeneralePredefinito() const override {
        return { { "maglia", "#3a8ad8" }, { "salopette", "#f2c12e" }, { "casco", "#ff5a2a" }, { "velocitaEroe", 4.6 }, { "portata", 3 },
                 { "puntiScavo", 10 }, { "puntiMostro", 200 }, { "puntiMasso", 1000 }, { "puntiOrtaggio", 800 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("maglia", "Colore della maglia"), Cn("salopette", "Colore della salopette"), Cn("casco", "Colore del caschetto"),
                             N("velocitaEroe", "Velocita' (caselle al secondo)", 2, 10, 0.1, "%.1f"), N("portata", "Portata dello spruzzino (caselle)", 1, 6, 1),
                             N("puntiScavo", "Punti per ogni casella scavata", 0, 100, 1), N("puntiMostro", "Punti di un mostro (in alto; piu' giu' valgono di piu')", 0, 5000, 10),
                             N("puntiMasso", "Punti del primo mostro schiacciato", 0, 10000, 50), N("puntiOrtaggio", "Punti del primo ortaggio", 0, 10000, 50) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "L'Orto di Primavera", "Sotto il Melo", "Le Radici della Quercia", "La Cava di Argilla", "Il Campo di Patate",
                                 "Il Sottobosco", "La Collina Rossa", "Le Grotte di Gesso", "Il Vulcano Addormentato", "Il Cuore della Terra" };
        const char* t1[10] = { "#e0a860", "#d89a58", "#c88a50", "#d07a50", "#c8a068", "#a88a58", "#d06a48", "#e8d8b8", "#a86a48", "#b8784a" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "larghezza", 16 + (k > 4 ? 2 : 0) }, { "altezza", 12 }, { "muffoli", 2 + k / 2 },
                          { "lucertoli", k < 1 ? 1 : 1 + k / 3 }, { "massi", 3 + k / 3 }, { "terra", t1[k] }, { "fantasma", std::max(4.0, 11.0 - k * 0.7) },
                          { "velocita", 0.9 + 0.035 * k }, { "bonus", 1000 + 400 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta del sottosuolo (0 = nuova ogni partita)", 0, 99999, 1), N("larghezza", "Larghezza (caselle)", 10, 24, 1),
                             N("altezza", "Profondita' (caselle)", 8, 16, 1), N("muffoli", "Goblin", 0, 10, 1), N("lucertoli", "Draghetti di fuoco", 0, 10, 1),
                             N("massi", "Massi", 0, 12, 1), Cn("terra", "Colore della terra in alto (sotto e' piu' scura)"),
                             N("fantasma", "Ogni quanti secondi un mostro diventa fantasma", 2, 60, 0.5, "%.1f") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("mostri", "Mostriciattoli", true,
                                   "I due tipi di mostri del sottosuolo: il primo e' quello dei Goblin, il secondo quello dei Draghetti (che sputano scintille).",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (% di Zappetta)", 30, 200, 5),
                                                 N("furbizia", "Furbizia (0..1)", 0, 1, 0.05, "%.2f") }),
                                   2, 2, "Mostro"));
        json s = json::array();
        for (int k = 0; k < 2; k++) s.push_back({ { "nome", NOMI_M[k] }, { "colore", COL_M[k] }, { "velocita", 78 + k * 6 }, { "furbizia", 0.65 } });
        pred["mostri"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "za_scavo", "Scavo" }, { "za_spruzzo", "Spruzzo di schiuma" }, { "za_scoppio", "Bolla che scoppia" }, { "za_masso", "Masso che cade" },
                 { "za_fuoco", "Fiammata del draghetto" }, { "za_ortaggio", "Ortaggio" }, { "za_fuga", "Il mostro scappa" } };
    }
    void CreaSuoni() override {
        CreaSuono("za_scavo", 0.08f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.15f; return 0.2f * y * Inviluppo(t, 0, 0.08f, 2); });
        CreaSuono("za_spruzzo", 0.22f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.5f; return 0.22f * y * Inviluppo(t, 0, 0.22f, 1.5f) + 0.08f * Onda(0, (500 + 1500 * t) * t) * Inviluppo(t, 0, 0.2f, 2); });
        CreaSuono("za_scoppio", 0.4f, [](float t) { return 0.35f * Rumore() * Inviluppo(t, 0, 0.12f, 3) + 0.2f * Onda(0, (900 - 700 * t) * t) * Inviluppo(t, 0, 0.4f, 1.4f); });
        CreaSuono("za_masso", 0.8f, [](float t) { return 0.4f * Rumore() * Inviluppo(t, 0, 0.8f, 1.6f) + 0.3f * Onda(3, (80 - 40 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("za_fuoco", 0.6f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.3f; return 0.3f * y * Inviluppo(t, 0.05f, 0.6f, 1.2f); });
        CreaSuono("za_ortaggio", 0.5f, [](float t) { static const float m[] = { 659, 880, 1047, 1319 }; int n = std::min(3, (int)(t * 9)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.5f, 1.2f); });
        CreaSuono("za_fuga", 0.7f, [](float t) { return 0.2f * Onda(1, (900 - 600 * t) * t) * Inviluppo(t, 0, 0.7f, 1); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Zappetta - Tema", 136, 8, "C5:1 E5:1 G5:1 E5:1 F5:1 A5:1 G5:2 E5:1 G5:1 C6:1 B5:1 A5:2 G5:2 F5:1 E5:1 D5:1 F5:1 E5:1 D5:1 C5:1 D5:1 C5:4",
                    "C4:1 G4:1 E4:1 G4:1 F4:1 A4:1 C5:1 A4:1", "C2:1 C3:1 G2:1 C3:1 F2:1 F3:1 C3:1 F3:1", "K.hKS.h.K.hKS.hh", 3, 1),
            Componi("Zappetta - Gallerie", 146, 8, "A4:1 C5:1 E5:1 C5:1 D5:1 F5:1 E5:2 C5:1 E5:1 A5:1 G5:1 F5:2 E5:2 D5:1 C5:1 B4:1 D5:1 C5:1 B4:1 A4:1 B4:1 A4:4",
                    "A3:1 E4:1 C4:1 E4:1 D4:1 F4:1 A4:1 F4:1", "A1:1 A2:1 E2:1 A2:1 D2:1 D3:1 A2:1 D3:1", "K.hhS.hKK.hhS.hS", 0, 1),
            Componi("Zappetta - Sotto le radici", 124, 8, "E5:2 D5:1 C5:1 D5:2 B4:2 C5:1 D5:1 E5:1 G5:1 A5:2 G5:2 F5:1 E5:1 D5:1 C5:1 B4:1 C5:1 D5:1 B4:1 C5:4",
                    "C4:2 G4:2 G3:2 D4:2 A3:2 E4:2 F3:2 C4:2", "C2:1 G2:1 C3:1 G2:1 G1:1 D2:1 G2:1 D2:1", "K.h.S.h.K.h.S.ho"),
            Componi("Zappetta - Il cuore della terra", 156, 8, "D5:1 F5:1 A5:1 F5:1 G5:1 A#5:1 A5:2 F5:1 A5:1 D6:1 C6:1 A#5:2 A5:2 G5:1 F5:1 E5:1 G5:1 F5:1 E5:1 D5:1 E5:1 D5:4",
                    "D4:1 F4:1 A4:1 F4:1 G3:1 A#3:1 D4:1 A#3:1", "D2:1 D3:1 D2:1 D3:1 G1:1 G2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    int L = 16, A = 13;                    // A comprende la riga della superficie (y = 0)
    std::vector<unsigned char> scavata, conn;   // conn: 1 a destra, 2 in basso
    std::vector<Mostro> mostri;
    std::vector<Masso> massi;
    Mobile eroe;
    int vista = 0;                         // dove guarda (0 dx, 1 giu', 2 sx, 3 su)
    bool sinistra = false;
    float tSpruzzo = 0, tScavo = 0, tOrtaggio = 0;
    int caduti = 0, ortaggi = 0, bersaglio = -1;
    float tLiv = 0;
    float lunSpruzzo = 0;
    float cella = 72;
    Vector2 orig{ 0, 0 };
    int startX = 0;
    Moviola mostro[2], gonfio[2], soffio;
    Texture2D tTerra{}, tCorsa[8]{}, tFermo{}, tSpruzza{}, tColpito{}, tFesta{}, tOcchi{}, tMasso{}, tOrt{};
    std::string firma, firmaTerra;

    // ---------------- grafica ----------------
    Persona Zappa() const {
        Persona p;
        p.cappello = "minatore"; p.coloreCappello = Esa(ColoreDi(Gen(), "casco", Hex(0xff5a2a)));
        p.maglia = Esa(ColoreDi(Gen(), "maglia", Hex(0x3a8ad8))); p.salopette = Esa(ColoreDi(Gen(), "salopette", Hex(0xf2c12e)));
        p.pantaloni = p.salopette; p.oggetto = "spruzzino"; p.stileCapelli = 1; p.capelli = "#3a2010"; p.ciglia = true; p.occhi = "#2a8a5a";
        return p;
    }
    void PreparaGrafica() override {
        Persona p = Zappa();
        std::string f = p.maglia + p.salopette + p.coloreCappello;
        for (int k = 0; k < 2; k++) f += Esa(ColoreDi(Elem("mostri", k), "colore", HexS(COL_M[k])));
        if (f == firma && tOrt.id) return;
        firma = f;
        for (int i = 0; i < 8; i++) { Libera(tCorsa[i]); tCorsa[i] = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 1, i / 8.0f); }); }
        Libera(tFermo); tFermo = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 0, 0); });
        Libera(tSpruzza); tSpruzza = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 6, 0.5f); });
        Libera(tColpito); tColpito = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 3, 0.5f); });
        Libera(tFesta); tFesta = Dipinto(256, 256, [&](K& c) { DipingiPersona(c, p, 4, 0.5f); });
        for (int k = 0; k < 2; k++) {
            Color cm = ColoreDi(Elem("mostri", k), "colore", HexS(COL_M[k])), c2 = k ? Hex(0xf0b050) : Hex(0x6a4426);
            mostro[k].Bestia(k ? B_DRAGO : B_GOBLIN, cm, c2, 1); gonfio[k].Bestia(k ? B_DRAGO : B_GOBLIN, cm, c2, 8, 6);
            if (k) soffio.Bestia(B_DRAGO, cm, c2, 6, 5);
        }
        Libera(tOcchi); tOcchi = Dipinto(128, 128, [](K& c) { for (int s = -1; s <= 1; s += 2) { Tondo(c, 64 + s * 22.0f, 64, 18, "#ffffff"); Tondo(c, 66 + s * 22.0f, 66, 8, "#1a1a1a", false); } });
        Libera(tMasso); tMasso = Dipinto(128, 128, [](K& c) {
            Poli(c, { 14, 96, 20, 40, 52, 14, 96, 18, 116, 56, 110, 104, 64, 118 }, "#9a8a7a");
            Poli(c, { 20, 40, 52, 14, 96, 18, 70, 46, 36, 56 }, "#c8b8a8", false);
            Linea(c, 60, 60, 80, 90, 3, "rgba(60,40,30,0.6)"); Linea(c, 80, 90, 72, 108, 3, "rgba(60,40,30,0.6)");
            Lucido(c, 50, 32, 14, 6); });
        Libera(tOrt); tOrt = Dipinto(256, 256, [](K& c) {   // un ravanello gigante
            Ovale(c, 128, 236, 60, 10, "rgba(0,0,0,0.3)", 0, false);
            Poli(c, { 128, 90, 92, 20, 118, 70, 128, 14, 140, 70, 166, 24 }, "#3a9a2a");
            Tondo(c, 128, 152, 70, "#e83a6a"); Ovale(c, 128, 214, 14, 22, "#f8f0f0"); Lucido(c, 96, 120, 20, 30, -0.4f, 0.5f); });
    }
    int LuogoSala() const override { return amb::MULINI; }
    void PreparaTerra() {                    // la terra in sezione, a strati ondulati, con sassi e radici
        Color terra = ColoreDi(Liv(), "terra", Hex(0xe0a860));
        std::string f = Esa(terra) + std::to_string(L) + std::to_string(A) + std::to_string(livello);
        if (f == firmaTerra && tTerra.id) return;
        firmaTerra = f; Libera(tTerra);
        const int LT = 1920, y0 = (int)(orig.y + cella), HT = std::max(64, 1080 - y0); const float strato = (A - 1) * cella / 4;
        const Color *pt = materia::Punti(materia::TERRA), *pr = materia::Punti(materia::ROCCIA), *ps = materia::Punti(materia::SABBIA);
        Image img = GenImageColor(LT, HT, BLACK); Color* o = (Color*)img.data;
        auto Conf = [&](int k, float x) { return strato * k + std::sin(x * 0.006f + k * 2.1f + livello) * 12 + std::sin(x * 0.021f + k * 5.0f) * 5; };
        for (int y = 0; y < HT; y++) for (int x = 0; x < LT; x++) {
            int s = 0; float vicino = 99; for (int k = 1; k < 4; k++) { float d = y - Conf(k, (float)x); if (d > 0) s = k; vicino = std::min(vicino, std::fabs(d)); }
            const Color* q = s == 1 ? ps : s == 3 ? pr : pt; Color c = q[(y & 511) * 512 + ((x + s * 131) & 511)];
            float l = (0.80f - 0.15f * s) * (vicino < 7 ? 0.72f + 0.04f * vicino : 1.0f) * (0.96f + 0.05f * std::sin(x * 0.004f + y * 0.009f)); float k = 1.0f / 210;
            o[y * LT + x] = { (unsigned char)std::min(255.0f, c.r * terra.r * k * l), (unsigned char)std::min(255.0f, c.g * terra.g * k * l * (1 - 0.03f * s)), (unsigned char)std::min(255.0f, c.b * terra.b * k * l * (1 - 0.05f * s)), 255 };
        }
        arte::Caso r(livello * 13 + 5);
        auto Scuri = [&](int x, int y, float m) { if (x < 0 || y < 0 || x >= LT || y >= HT) return; Color& c = o[y * LT + x]; c.r = (unsigned char)(c.r * m); c.g = (unsigned char)(c.g * m); c.b = (unsigned char)(c.b * m); };
        for (int i = 0; i < 190; i++) {      // sassi, illuminati dall'alto a sinistra, con la loro ombra
            float cx = r() * LT, cy = 14 + r() * (HT - 14), R = 4 + r() * r() * 20, sch = 0.6f + r() * 0.3f, an = r() * 6.28f, gr = 0.62f + r() * 0.35f, ca = std::cos(an), sa = std::sin(an), bi = 0.9f + r() * 0.2f;
            for (int y = (int)(cy - R - 4); y <= cy + R + 6; y++) for (int x = (int)(cx - R - 4); x <= cx + R + 6; x++) {
                float dx = x - cx, dy = y - cy, u = (dx * ca + dy * sa) / R, v = (-dx * sa + dy * ca) / (R * sch), d = u * u + v * v;
                float ox = dx - 3, oy = dy - 4, ou = (ox * ca + oy * sa) / R, ov = (-ox * sa + oy * ca) / (R * sch), od = ou * ou + ov * ov;
                if (d < 1 && x >= 0 && y >= 0 && x < LT && y < HT) { float z = std::sqrt(1 - d), l = gr * (0.42f + 0.5f * std::max(0.0f, z * 0.7f - dx / R * 0.4f - dy / R * 0.6f)); Color c = pr[((y * 2) & 511) * 512 + ((x * 2 + i * 37) & 511)]; float a = std::min(1.0f, (1 - d) * R * 0.5f); Color& t = o[y * LT + x]; auto M = [&](unsigned char p, float q) { return (unsigned char)(p + (std::min(255.0f, q) - p) * a); }; t = { M(t.r, c.r * l * 1.12f * bi), M(t.g, c.g * l * 1.05f), M(t.b, c.b * l * 0.98f), 255 }; }
                else if (od < 1.2f) Scuri(x, y, 0.62f + 0.3f * std::max(0.0f, od - 0.2f));
            }
        }
        for (int i = 0; i < 46; i++) {       // radici che scendono dall'erba
            float x = r() * LT, y = 0, v = (r() - 0.5f) * 0.6f, sp = 2.5f + r() * 3.5f; int n = 50 + (int)(r() * 130);
            for (int k = 0; k < n && y < HT; k++) { v += (r() - 0.5f) * 0.22f; v *= 0.96f; x += v; y += 1; float w = sp * (1 - k / (float)n) + 0.6f; for (int d = (int)-w - 2; d <= w + 2; d++) { int px = (int)x + d; if (px < 0 || px >= LT) continue; if (std::fabs((float)d) <= w) { float l = 0.75f - 0.5f * d / w; o[(int)y * LT + px] = { (unsigned char)(150 * l), (unsigned char)(108 * l), (unsigned char)(66 * l), 255 }; } else if (d > 0) Scuri(px, (int)y, 0.7f); } }
        }
        tTerra = LoadTextureFromImage(img); UnloadImage(img); SetTextureFilter(tTerra, TEXTURE_FILTER_BILINEAR);
    }

    // ---------------- livello ----------------
    int Idx(int x, int y) const { return y * L + x; }
    bool Dentro(int x, int y) const { return x >= 0 && y >= 0 && x < L && y < A; }
    bool Sasso(int x, int y) const { for (auto& m : massi) if (m.stato < 2 && m.x == x && m.y == y) return true; return false; }
    bool Arco(int x, int y, int d) const {
        int nx = x + DX[d], ny = y + DY[d];
        if (!Dentro(x, y) || !Dentro(nx, ny)) return false;
        if (d == 0) return conn[Idx(x, y)] & 1;
        if (d == 2) return conn[Idx(nx, ny)] & 1;
        if (d == 1) return conn[Idx(x, y)] & 2;
        return conn[Idx(nx, ny)] & 2;
    }
    void Apri(int x, int y, int d) {
        int nx = x + DX[d], ny = y + DY[d];
        if (!Dentro(x, y) || !Dentro(nx, ny)) return;
        scavata[Idx(x, y)] = scavata[Idx(nx, ny)] = 1;
        if (d == 0) conn[Idx(x, y)] |= 1; else if (d == 2) conn[Idx(nx, ny)] |= 1; else if (d == 1) conn[Idx(x, y)] |= 2; else conn[Idx(nx, ny)] |= 2;
    }
    int Strato(int y) const { return std::max(0, std::min(3, (y - 1) * 4 / std::max(1, A - 1))); }
    void IniziaLivello() override {
        L = std::max(10, std::min(24, IntDi(Liv(), "larghezza", 16)));
        A = std::max(8, std::min(16, IntDi(Liv(), "altezza", 12))) + 1;
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        r.Semina(pianta > 0 ? (uint64_t)pianta * 7919 + 23 : seme * 7919 + (uint64_t)livello * 131 + 13);
        scavata.assign((size_t)L * A, 0); conn.assign((size_t)L * A, 0);
        for (int x = 0; x + 1 < L; x++) Apri(x, 0, 0);   // la superficie
        startX = L / 2;
        for (int y = 0; y < A / 2; y++) Apri(startX, y, 1);   // il pozzo di partenza
        mostri.clear(); massi.clear();
        int nm = std::max(0, std::min(10, IntDi(Liv(), "muffoli", 3))), nl = std::max(0, std::min(10, IntDi(Liv(), "lucertoli", 1)));
        auto Libera3 = [&](int x, int y, int d, int n) { for (int i = -1; i <= n; i++) { int a = x + DX[d] * i, b = y + DY[d] * i; if (!Dentro(a, b) || b < 2 || scavata[Idx(a, b)]) return false; if (std::abs(a - startX) < 2) return false; } return true; };
        for (int k = 0; k < nm + nl; k++) {
            for (int tent = 0; tent < 200; tent++) {
                int d = r.P(0.5f) ? 0 : 1, n = 3;
                int x = r.I(0, L - 1 - (d == 0 ? n : 0)), y = r.I(2, A - 1 - (d == 1 ? n : 0));
                if (!Libera3(x, y, d, n)) continue;
                for (int i = 0; i + 1 < n; i++) Apri(x + DX[d] * i, y + DY[d] * i, d);
                Mostro m; m.forma = k < nm ? 0 : 1; m.el = m.forma;
                m.m.x = x + DX[d]; m.m.y = y + DY[d];
                m.tFant = 4 + r.F() * NumDi(Liv(), "fantasma", 9);
                mostri.push_back(m);
                break;
            }
        }
        int nmassi = std::max(0, std::min(12, IntDi(Liv(), "massi", 3)));
        for (int tent = 0; (int)massi.size() < nmassi && tent < 500; tent++) {
            int x = r.I(0, L - 1), y = r.I(2, A - 3);
            if (scavata[Idx(x, y)] || scavata[Idx(x, y + 1)] || Sasso(x, y) || Sasso(x, y - 1) || Sasso(x, y + 1) || std::abs(x - startX) < 1) continue;
            Masso m; m.x = x; m.y = y; m.fy = (float)y; massi.push_back(m);
        }
        caduti = 0; ortaggi = 0; tOrtaggio = 0; tLiv = 0;
        Rinasci();
        PreparaTerra();
    }
    void Rinasci() override {
        eroe = Mobile{}; eroe.x = startX; eroe.y = 0; eroe.d = -1; vista = 1; sinistra = false;
        tSpruzzo = 0; bersaglio = -1; lunSpruzzo = 0;
        for (auto& m : mostri) {   // i mostri tornano nelle loro gallerie (lontano da Zappetta)
            m.fantasma = false; m.schiuma = 0; m.tFuoco = 0;
            if (m.m.y < 3 && std::abs(m.m.x - startX) < 3) { m.m.y = std::min(A - 1, m.m.y + 3); }
            m.m.t = 0; m.m.d = -1;
            m.tFant = 3 + NumDi(Liv(), "fantasma", 9) * 0.5f;
        }
    }

    // ---------------- gioco ----------------
    Vector2 Centro(float cx, float cy) const { return { orig.x + (cx + 0.5f) * cella, orig.y + (cy + 0.5f) * cella }; }
    Vector2 PosMostro(const Mostro& m) const { if (m.fantasma) return Centro(m.gx, m.gy); Vector2 p = m.m.Pos(1, { 0, 0 }); return Centro(p.x - 0.5f, p.y - 0.5f); }
    Vector2 PosEroe() const { Vector2 p = eroe.Pos(1, { 0, 0 }); return Centro(p.x - 0.5f, p.y - 0.5f); }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        tScavo -= dt;
        int chiesta = DirDaPad(p, -1);
        bool spruzza = p.fuoco;
        // movimento a caselle (si scava dove si passa); spruzzando si sta fermi ma ci si gira
        if (eroe.d < 0) {
            if (chiesta >= 0) {
                vista = chiesta; if (chiesta == 0) sinistra = false; else if (chiesta == 2) sinistra = true;
                int nx = eroe.x + DX[chiesta], ny = eroe.y + DY[chiesta];
                if (!spruzza && Dentro(nx, ny) && !Sasso(nx, ny)) { eroe.d = chiesta; eroe.t = 0; }
            }
        } else if (chiesta == Opposta(eroe.d) && !spruzza) {
            eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; eroe.d = chiesta; eroe.t = 1 - eroe.t; vista = chiesta;
            if (chiesta == 0) sinistra = false; else if (chiesta == 2) sinistra = true;
        }
        if (eroe.d >= 0) {
            int nx = eroe.x + DX[eroe.d], ny = eroe.y + DY[eroe.d];
            bool terra = !Arco(eroe.x, eroe.y, eroe.d);
            float v = NumDi(Gen(), "velocitaEroe", 4.6f) * vel * (terra ? 0.8f : 1.0f);
            eroe.t += v * dt;
            if (terra && eroe.t > 0.45f) {
                bool nuova = !scavata[Idx(nx, ny)];
                Apri(eroe.x, eroe.y, eroe.d);
                if (nuova) { punteggio += IntDi(Gen(), "puntiScavo", 10); if (tScavo <= 0) { Suona("za_scavo"); tScavo = 0.12f; } }
            }
            if (eroe.t >= 1) {
                eroe.x = nx; eroe.y = ny; eroe.t = 0;
                // continua nella stessa direzione se tieni premuto
                int c2 = chiesta;
                if (c2 >= 0 && !spruzza) { int ax = eroe.x + DX[c2], ay = eroe.y + DY[c2]; if (Dentro(ax, ay) && !Sasso(ax, ay)) { eroe.d = c2; vista = c2; } else eroe.d = -1; }
                else eroe.d = -1;
            }
        }
        Vector2 pe = PosEroe();
        // spruzzino
        Spruzza(dt, spruzza);
        // massi
        for (auto& m : massi) {
            if (m.stato == 0) {
                bool sotto = m.y + 1 < A && scavata[Idx(m.x, m.y + 1)];
                bool eroeSotto = eroe.Cx() == m.x && eroe.Cy() == m.y + 1;
                if (sotto && !eroeSotto) { m.stato = 1; m.t = 0.7f; }
            } else if (m.stato == 1) {
                m.t -= dt;
                if (m.t <= 0) { m.stato = 2; Suona("za_masso"); }
            } else if (m.stato == 2) {
                m.fy += 7.5f * dt;
                int cy = (int)std::floor(m.fy + 1);
                Vector2 q = Centro((float)m.x, m.fy);
                // schiaccia
                for (auto& mo : mostri) {
                    if (mo.fantasma) continue;
                    Vector2 pm = PosMostro(mo);
                    if (std::fabs(pm.x - q.x) < cella * 0.6f && pm.y > q.y - cella * 0.2f && pm.y < q.y + cella * 0.9f && !mo.fuga) {
                        int pt = IntDi(Gen(), "puntiMasso", 1000) * (m.schiacciati == 0 ? 1 : m.schiacciati == 1 ? 2 : 4);
                        m.schiacciati++;
                        Punti(pt, pm, Hex(0xffe066), 44);
                        part.Esplosione(pm, Hex(0xffd23a), 24, 280, 7, 0.7f);
                        mo.m.x = -100;   // tolto sotto
                    }
                }
                mostri.erase(std::remove_if(mostri.begin(), mostri.end(), [](const Mostro& mo) { return mo.m.x == -100; }), mostri.end());
                if (std::fabs(pe.x - q.x) < cella * 0.6f && pe.y > q.y && pe.y < q.y + cella * 0.9f) { Suona("sa_morte"); Perdi(); return; }
                int base = (int)std::floor(m.fy);
                if (base + 1 >= A || !scavata[Idx(m.x, base + 1)] || Sasso(m.x, base + 1)) {
                    m.fy = (float)base; m.stato = 3; m.t = 0.6f; Scuoti(0.35f);
                    part.Esplosione(Centro((float)m.x, m.fy), Hex(0xb8a898), 26, 300, 8, 0.7f);
                    caduti++;
                    if (caduti == 2 || caduti == 5) tOrtaggio = 10;
                }
                (void)cy;
            } else if (m.stato == 3) m.t -= dt;
        }
        massi.erase(std::remove_if(massi.begin(), massi.end(), [](const Masso& m) { return m.stato == 3 && m.t <= 0; }), massi.end());
        // ortaggio in mezzo al campo
        if (tOrtaggio > 0) {
            tOrtaggio -= dt;
            if (eroe.Cx() == L / 2 && eroe.Cy() == A / 2 + 1) {
                int pt = IntDi(Gen(), "puntiOrtaggio", 800) * (1 + ortaggi);
                ortaggi++; tOrtaggio = 0; Suona("za_ortaggio"); Punti(pt, pe, Hex(0xff9ad0), 46);
            }
        }
        // mostri
        tLiv += dt;
        if (mostri.size() == 1 && !mostri[0].fuga && tLiv > 8) { mostri[0].fuga = true; }
        int ex = eroe.Cx(), ey = eroe.Cy();
        std::vector<int> dist;   // distanze nelle gallerie verso Zappetta
        for (size_t i = 0; i < mostri.size(); i++) {
            Mostro& mo = mostri[i];
            const json& ej = Elem("mostri", mo.el);
            float v = NumDi(Gen(), "velocitaEroe", 4.6f) * vel * NumDi(ej, "velocita", 80) / 100.0f * (0.85f + 0.15f * regista.sfida);
            if (mo.schiuma > 0) {
                mo.tSgonfia -= dt;
                if (mo.tSgonfia <= 0) { mo.schiuma = std::max(0.0f, mo.schiuma - 1); mo.tSgonfia = 0.7f; }
                continue;
            }
            if (mo.tFuoco > 0) {   // il lucertolo sputa (fermo)
                mo.tFuoco -= dt;
                if (mo.tFuoco < 0.7f) {
                    for (int k = 1; k <= 3; k++) {
                        Vector2 f = Centro((float)(mo.m.Cx() + mo.dirFuoco * k), (float)mo.m.Cy());
                        if (Vector2Distance(f, pe) < cella * 0.55f) { Suona("sa_morte"); part.Esplosione(pe, Hex(0xff8a2a), 30, 320, 8, 0.8f); Perdi(); return; }
                    }
                }
                continue;
            }
            if (mo.fantasma) {
                mo.tStatoF += dt;
                float tx = (float)ex, ty = (float)ey;
                if (mo.fuga) { tx = 0; ty = 0; }
                Vector2 dv = { tx - mo.gx, ty - mo.gy };
                float l = Vector2Length(dv);
                if (l > 0.01f) { mo.gx += dv.x / l * v * 0.55f * dt; mo.gy += dv.y / l * v * 0.55f * dt; }
                int cx = (int)std::round(mo.gx), cy = (int)std::round(mo.gy);
                if (mo.tStatoF > 1.5f && Dentro(cx, cy) && scavata[Idx(cx, cy)] && !Sasso(cx, cy) && std::fabs(mo.gx - cx) < 0.12f && std::fabs(mo.gy - cy) < 0.12f) {
                    mo.fantasma = false; mo.m = Mobile{}; mo.m.x = cx; mo.m.y = cy; mo.tFant = 3 + caso.F() * NumDi(Liv(), "fantasma", 9);
                }
            } else {
                mo.tFant -= dt;
                mo.m.vel = v;
                Mobile& m = mo.m;
                auto Lib = [&](int x, int y) {
                    if (Sasso(x, y)) return false;
                    for (int k = 0; k < 4; k++) if (m.x + DX[k] == x && m.y + DY[k] == y) return Arco(m.x, m.y, k);
                    return false;
                };
                float furbo = NumDi(ej, "furbizia", 0.65f);
                AvanzaMobile(Griglia{}, m, dt, Lib, [&](Mobile& mm) {
                    int vietata = mm.d >= 0 ? Opposta(mm.d) : -1;
                    std::vector<int> ok;
                    for (int d = 0; d < 4; d++) if (d != vietata && Lib(mm.x + DX[d], mm.y + DY[d])) ok.push_back(d);
                    if (ok.empty()) return vietata;
                    if (mo.fuga || caso.P(furbo)) {
                        int tx = mo.fuga ? 0 : ex, ty = mo.fuga ? 0 : ey;
                        auto dd = DistTunnel(tx, ty);
                        int best = -1, bv = 1 << 30;
                        for (int d : ok) { int q = dd[Idx(mm.x + DX[d], mm.y + DY[d])]; if (q >= 0 && q < bv) { bv = q; best = d; } }
                        if (best >= 0) return best;
                    }
                    return ok[caso.I(0, (int)ok.size() - 1)];
                });
                if (m.d >= 0) mo.vista = m.d;
                // diventa fantasma per raggiungere Zappetta (o la superficie se scappa)
                bool chiuso = false;
                if (mo.fuga) { auto dd = DistTunnel(0, 0); chiuso = dd[Idx(m.Cx(), m.Cy())] < 0; }
                if (mo.tFant <= 0 || chiuso) {
                    mo.fantasma = true; mo.tStatoF = 0;
                    mo.gx = m.x + (m.d >= 0 ? DX[m.d] * m.t : 0); mo.gy = m.y + (m.d >= 0 ? DY[m.d] * m.t : 0);
                }
                // il lucertolo sputa se Zappetta e' sulla stessa riga, vicina
                if (mo.forma == 1 && !mo.fantasma && m.Cy() == ey && std::abs(m.Cx() - ex) <= 4 && caso.P(dt * 0.9f)) { mo.tFuoco = 1.2f; mo.dirFuoco = ex > m.Cx() ? 1 : -1; Suona("za_fuoco"); }
                // scappa: arrivato in superficie a sinistra se ne va
                if (mo.fuga && !mo.fantasma && m.Cy() == 0 && m.Cx() == 0) {
                    Suona("za_fuga"); Scritta2(TestoDi(ej, "nome", NOMI_M[mo.forma]) + " E' SCAPPATO!", { 960, 520 }, Hex(0xffb0d0), 44, 1.5f);
                    mo.m.x = -100; continue;
                }
            }
            if (Vector2Distance(PosMostro(mo), pe) < cella * 0.6f) { Suona("sa_morte"); part.Esplosione(pe, Hex(0xffb03a), 30, 320, 8, 0.8f); Perdi(); return; }
        }
        mostri.erase(std::remove_if(mostri.begin(), mostri.end(), [](const Mostro& mo) { return mo.m.x == -100; }), mostri.end());
        regista.Osserva(dt, (pe.x - orig.x) / (L * cella), (pe.y - orig.y) / (A * cella), p.fuoco);
        if (mostri.empty()) Completa();
        (void)dist;
    }
    std::vector<int> DistTunnel(int tx, int ty) const {
        std::vector<int> d((size_t)L * A, -1);
        if (!Dentro(tx, ty)) return d;
        std::deque<int> q; d[Idx(tx, ty)] = 0; q.push_back(Idx(tx, ty));
        while (!q.empty()) {
            int v = q.front(); q.pop_front();
            int x = v % L, y = v / L;
            for (int k = 0; k < 4; k++) {
                if (!Arco(x, y, k)) continue;
                int nx = x + DX[k], ny = y + DY[k];
                if (d[Idx(nx, ny)] >= 0 || Sasso(nx, ny)) continue;
                d[Idx(nx, ny)] = d[v] + 1; q.push_back(Idx(nx, ny));
            }
        }
        return d;
    }
    // lo spruzzo va dritto davanti finche' trova la galleria aperta (o un mostro)
    void Spruzza(float dt, bool tieni) {
        if (!tieni) { lunSpruzzo = 0; bersaglio = -1; tSpruzzo = 0; return; }
        int portata = std::max(1, IntDi(Gen(), "portata", 3));
        int x = eroe.Cx(), y = eroe.Cy(), d = vista;
        float mass = 0;
        int colpito = -1;
        for (int k = 0; k < portata; k++) {
            if (!Dentro(x + DX[d], y + DY[d]) || Sasso(x + DX[d], y + DY[d])) break;
            x += DX[d]; y += DY[d]; mass = (float)(k + 1);
            for (size_t i = 0; i < mostri.size(); i++) if (!mostri[i].fantasma && mostri[i].m.Cx() == x && mostri[i].m.Cy() == y) colpito = (int)i;
            if (colpito >= 0) break;
        }
        lunSpruzzo = std::min(mass, lunSpruzzo + dt * 14);
        tSpruzzo -= dt;
        if (tSpruzzo <= 0) {
            tSpruzzo = 0.28f;
            Suona("za_spruzzo");
            if (colpito >= 0) {
                Mostro& mo = mostri[colpito];
                mo.schiuma += 1; mo.tSgonfia = 0.9f; mo.tFuoco = 0;
                if (mo.schiuma >= 4) {
                    Vector2 pm = PosMostro(mo);
                    int pt = IntDi(Gen(), "puntiMostro", 200) + 100 * Strato(mo.m.Cy());
                    if (mo.forma == 1 && (vista == 0 || vista == 2)) pt *= 2;
                    Suona("za_scoppio");
                    Punti(pt, pm, Hex(0xffe066), 42);
                    part.Esplosione(pm, Hex(0xffffff), 34, 360, 8, 0.8f);
                    regista.Bersaglio();
                    mostri.erase(mostri.begin() + colpito);
                    lunSpruzzo = 0;
                }
            }
        }
        bersaglio = colpito;
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        int ex = eroe.Cx(), ey = eroe.Cy();
        if (eroe.d >= 0 && eroe.t < 0.75f) { p.x = (float)DX[eroe.d]; p.y = (float)DY[eroe.d]; return p; }
        int portata = std::max(1, IntDi(Gen(), "portata", 3));
        // un mostro in linea nella galleria? spruzza
        for (int d = 0; d < 4; d++) {
            int x = ex, y = ey;
            for (int k = 0; k < portata; k++) {
                if (!Dentro(x + DX[d], y + DY[d]) || Sasso(x + DX[d], y + DY[d])) break;
                x += DX[d]; y += DY[d];
                for (auto& mo : mostri) if (!mo.fantasma && mo.m.Cx() == x && mo.m.Cy() == y) { p.x = (float)DX[d]; p.y = (float)DY[d]; p.fuoco = true; return p; }
            }
        }
        // pericolo vicino: allontanati
        std::vector<int> peri((size_t)L * A, 99);
        for (auto& mo : mostri) {
            if (mo.schiuma > 0) continue;
            int mx = mo.fantasma ? (int)std::round(mo.gx) : mo.m.Cx(), my = mo.fantasma ? (int)std::round(mo.gy) : mo.m.Cy();
            for (int y = 0; y < A; y++) for (int x = 0; x < L; x++) peri[Idx(x, y)] = std::min(peri[Idx(x, y)], std::abs(x - mx) + std::abs(y - my) + (mo.fantasma ? 0 : 0));
            if (mo.forma == 1 && mo.tFuoco > 0) for (int k = -4; k <= 4; k++) if (Dentro(mx + k, my)) peri[Idx(mx + k, my)] = std::min(peri[Idx(mx + k, my)], 1);
        }
        // massi in bilico sopra: non stare sotto
        for (auto& m : massi) if (m.stato >= 1) for (int y = m.y + 1; y < A; y++) peri[Idx(m.x, y)] = 0;
        // obiettivo: una casella a 2 dal mostro piu' vicino, sulla stessa riga
        Griglia gg; gg.Crea(L, A, 0);
        auto Passa = [&](int x, int y) { return Dentro(x, y) && !Sasso(x, y) && peri[Idx(x, y)] > 1; };
        auto dist = gg.Distanze(ex, ey, Passa);
        int best = -1, bv = 1 << 30;
        for (auto& mo : mostri) {
            if (mo.fantasma) continue;
            int mx = mo.m.Cx(), my = mo.m.Cy();
            for (int d = 0; d < 4; d++)
                for (int k = 2; k <= std::max(2, std::min(3, portata)); k++) {
                    int tx = mx + DX[d] * k, ty = my + DY[d] * k; if (!Dentro(tx, ty)) continue;
                    int v = dist[Idx(tx, ty)]; if (v >= 0 && v < bv) { bv = v; best = Idx(tx, ty); }
                }
        }
        int dir = -1;
        if (best >= 0 && best != Idx(ex, ey)) dir = VersoCasella(gg, ex, ey, best % L, best / L, Passa);
        if (dir < 0 || peri[Idx(ex, ey)] <= 1) {
            int m = -1; for (int k = 0; k < 4; k++) { int nx = ex + DX[k], ny = ey + DY[k]; if (!Dentro(nx, ny) || Sasso(nx, ny)) continue; int v = peri[Idx(nx, ny)]; if (v > m) { m = v; dir = k; } }
        }
        if (dir >= 0) { p.x = (float)DX[dir]; p.y = (float)DY[dir]; }
        return p;
    }

    // ---------------- disegno ----------------
    void Anima(float dt) override { (void)dt; }
    void Scena() override {
        PreparaGrafica();
        cella = std::min((1080.0f - HUD - 40) / A, 1500.0f / L);
        orig = { (1920 - L * cella) / 2, HUD + 30 + (1080 - HUD - 40 - A * cella) / 2 };
        PreparaTerra();
        if (!SfondoProprio()) DrawRectangleGradientV(0, 0, 1920, (int)(orig.y + cella), Hex(0x6ac8ff), Hex(0xd8f2ff));
        DrawTexture(tTerra, 0, (int)(orig.y + cella), WHITE);
        { int y0 = (int)(orig.y + cella), xa = (int)orig.x, xb = (int)(orig.x + L * cella); DrawRectangleGradientH(0, y0, xa, 1080, Hex(0x000000, 150), Hex(0x000000, 40)); DrawRectangleGradientH(xb, y0, 1921 - xb, 1080, Hex(0x000000, 40), Hex(0x000000, 150)); materia::Asta({ xa - 5.0f, y0 + 6.0f }, { xa - 5.0f, 1080 }, 10, Hex(0x6a4a30)); materia::Asta({ xb + 5.0f, y0 + 6.0f }, { xb + 5.0f, 1080 }, 10, Hex(0x6a4a30)); }
        materia::Ciglio(materia::ERBA, 0, 1920, orig.y + cella, 0, Hex(0x5cb83c), 30);
        // gallerie: orlo in luce, fondo scuro di terra, ombra sotto la volta e pavimento piu' chiaro
        float w = cella * 0.78f;
        for (int pass = 0; pass < 2; pass++)
            for (int y = 1; y < A; y++)
                for (int x = 0; x < L; x++) {
                    if (!scavata[Idx(x, y)]) continue;
                    Vector2 c = Centro((float)x, (float)y);
                    float ww = pass == 0 ? w + 10 : w; Color col = pass == 0 ? Hex(0x2a160c, 190) : Hex(0x24140c);
                    if (pass == 0) DrawRectangleRounded({ c.x - ww / 2, c.y - ww / 2 + 4, ww, ww }, 0.45f, 6, Hex(0xffd8a0, 60));
                    DrawRectangleRounded({ c.x - ww / 2, c.y - ww / 2, ww, ww }, 0.45f, 6, col);
                    if (Arco(x, y, 0)) DrawRectangleV({ c.x, c.y - ww / 2 }, { cella, ww }, col);
                    if (Arco(x, y, 1)) DrawRectangleV({ c.x - ww / 2, c.y }, { ww, cella }, col);
                    if (y == 1 && Arco(x, 0, 1)) DrawRectangleV({ c.x - ww / 2, c.y - cella * 0.5f }, { ww, cella * 0.5f }, col);
                }
        for (int y = 1; y < A; y++) for (int x = 0; x < L; x++) {
            if (!scavata[Idx(x, y)]) continue;
            Vector2 c = Centro((float)x, (float)y); bool de = Arco(x, y, 0), si = x > 0 && Arco(x - 1, y, 0), giu = Arco(x, y, 1), su = Arco(x, y - 1, 1); float m = w * 0.12f;
            float xa = c.x - (si ? cella / 2 : w / 2 - m), xb = c.x + (de ? cella / 2 : w / 2 - m), ya = c.y - (su ? cella / 2 : w / 2 - m), yb = c.y + (giu ? cella / 2 : w / 2 - m);
            materia::Lastra(materia::TERRA, { xa, c.y - w / 2 + m, xb - xa, w - 2 * m }, Hex(0x6a452c), { xa, c.y }, 0.8f, 0); if (su || giu) materia::Lastra(materia::TERRA, { c.x - w / 2 + m, ya, w - 2 * m, yb - ya }, Hex(0x6a452c), { c.x, ya }, 0.8f, 0);
            if (!su) DrawRectangleGradientV((int)xa, (int)(c.y - w / 2), (int)(xb - xa), (int)(w * 0.5f), Hex(0x000000, 190), Hex(0x000000, 0));
            if (!giu) DrawRectangleGradientV((int)xa, (int)(c.y + w * 0.28f), (int)(xb - xa), (int)(w * 0.22f), Hex(0xd89a60, 0), Hex(0xd89a60, 110));
            if (!si) DrawRectangleGradientH((int)(c.x - w / 2), (int)(c.y - w / 2 + m), (int)(w * 0.3f), (int)(w - 2 * m), Hex(0x000000, 170), Hex(0x000000, 0));
            if (!de) DrawRectangleGradientH((int)(c.x + w * 0.2f), (int)(c.y - w / 2 + m), (int)(w * 0.3f), (int)(w - 2 * m), Hex(0x000000, 0), Hex(0x000000, 170));
        }
        // massi
        for (auto& m : massi) {
            Vector2 q = Centro((float)m.x, m.stato >= 2 ? m.fy : (float)m.y);
            float tr = m.stato == 1 ? std::sin(tempo * 60) * 4 : 0;
            float a = m.stato == 3 ? std::max(0.0f, m.t / 0.6f) : 1;
            ::cose::Disegna(::cose::PIETRA, { q.x + tr, q.y }, (cella / 128.0f * 1.02f) * 124.0f, 0, ConAlfa(WHITE, a));
        }
        // ortaggio
        if (tOrtaggio > 0 && (tOrtaggio > 2 || ((int)(tempo * 8)) % 2)) { Vector2 q = Centro((float)(L / 2), (float)(A / 2 + 1)); ::cose::Disegna(::cose::RAVANELLO, { q.x, q.y }, (cella / 256.0f * 1.2f) * 250.0f, 0, WHITE); }
        // mostri
        for (size_t i = 0; i < mostri.size(); i++) {
            const Mostro& mo = mostri[i];
            Vector2 q = PosMostro(mo);
            int fm = mo.forma ? 1 : 0; Texture2D tm = mo.schiuma > 0 ? gonfio[fm].A(tempo + i * 0.2f, 9) : fm && mo.tFuoco > 0 ? soffio.A(tempo, 10) : mostro[fm].A(tempo + i * 0.2f, 11);
            bool sx = mo.fantasma ? false : mo.vista == 2;
            if (mo.fantasma) { arcade::Sprite(tm, q.x, q.y, cella / 256.0f * 1.1f, 0, ConAlfa(WHITE, 0.3f)); arcade::Sprite(tOcchi, q.x, q.y, cella / 128.0f * 0.8f, 0, ConAlfa(WHITE, 0.6f + 0.3f * std::sin(tempo * 10))); continue; }
            float gonf = 1 + mo.schiuma * 0.14f;
            if (!DisegnaGrafica(Elem("mostri", mo.el), q, cella * 0.95f * gonf, "corsa|fermo", tempo, sx))
                arcade::Sprite(tm, q.x, q.y - cella * 0.06f, cella / 256.0f * 1.25f * gonf, 0, WHITE, mo.forma ? mo.vista == 2 || (mo.tFuoco > 0 && mo.dirFuoco < 0) : sx);
            if (mo.schiuma > 0) {
                float r = cella * (0.42f + mo.schiuma * 0.09f);
                DrawCircleV(q, r, Hex(0xffffff, (unsigned char)(70 + mo.schiuma * 30)));
                DrawCircleLinesV(q, r, Hex(0xbfe8ff));
                for (int k = 0; k < 5; k++) { float a = k * 1.3f + tempo; DrawCircleV({ q.x + std::cos(a) * r * 0.7f, q.y + std::sin(a) * r * 0.7f }, r * 0.12f, Hex(0xffffff, 200)); }
            }
            if (mo.tFuoco > 0) {
                if (mo.tFuoco >= 0.7f) Bagliore(q.x + mo.dirFuoco * cella * 0.5f, q.y, cella * 0.5f, Hex(0xff8a2a, 160));
                else for (int k = 1; k <= 3; k++) {
                    Vector2 f = Centro((float)(mo.m.Cx() + mo.dirFuoco * k), (float)mo.m.Cy());
                    float s = 0.6f + 0.2f * std::sin(tempo * 30 + k);
                    Bagliore(f.x, f.y, cella * s, Hex(0xff6a1a, 200));
                    DrawCircleV(f, cella * 0.22f * s, Hex(0xffe86a));
                }
            }
        }
        // spruzzo
        Vector2 pe = PosEroe();
        if (lunSpruzzo > 0) {
            Vector2 a = { pe.x + DX[vista] * cella * 0.35f, pe.y + DY[vista] * cella * 0.35f };
            Vector2 b = { pe.x + DX[vista] * cella * lunSpruzzo, pe.y + DY[vista] * cella * lunSpruzzo };
            DrawLineEx(a, b, cella * 0.16f, Hex(0xbfe8ff, 200));
            for (int k = 0; k < 6; k++) { float t = std::fmod(tempo * 3 + k / 6.0f, 1.0f); DrawCircleV(Vector2Lerp(a, b, t), cella * 0.08f, Hex(0xffffff)); }
        }
        // Zappetta
        float sc = cella * 1.7f / 256.0f;
        Vector2 piedi = { pe.x, pe.y + cella * 0.42f };
        const char* an = InMorte() ? "colpito" : InFesta() ? "festa" : lunSpruzzo > 0 ? "attacco" : eroe.d >= 0 ? "corsa" : "fermo";
        if (!EroeProprio({ piedi.x, piedi.y - cella * 0.75f }, cella * 1.5f, an, sinistra)) {
            Texture2D t = InMorte() ? tColpito : InFesta() ? tFesta : lunSpruzzo > 0 ? tSpruzza : eroe.d >= 0 ? tCorsa[((int)(tempo * 12)) % 8] : tFermo;
            float rot = 0;
            if (lunSpruzzo > 0 && vista == 1) rot = sinistra ? -60 : 60;
            if (lunSpruzzo > 0 && vista == 3) rot = sinistra ? 60 : -60;
            arcade::Sprite(t, piedi.x, piedi.y - (246 - 128) * sc, sc, rot, WHITE, sinistra);
        }
    }
    void HudExtra() override { Scritta("MOSTRI " + std::to_string(mostri.size()), 1300, 46, 28, Hex(0xffe066), -1); }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tFermo, x, y - 4, 0.24f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaZappetta() { return std::unique_ptr<GiocoArcade>(new Zappetta()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaZappetta() { return sala::CreaZappetta(); }
}  // namespace arcade
