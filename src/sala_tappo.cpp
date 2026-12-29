// TAPPO RALLY - corsa in un grande labirinto di strade con il radar (genere dei rally nel labirinto, 1980).
// Gioco originale di Mario Petramale - Elvantis.
//
// Tappo, un pilota di sughero, guida la sua macchinina rossa in una citta' fatta di strade e giardini.
// Deve raccogliere tutte le bandierine prima di finire la benzina. Le auto nere degli Inseguitori lo
// cercano dappertutto: una nuvola di fumo (che costa benzina) le lascia ferme e confuse. I massi in mezzo
// alla strada vanno evitati. La bandierina con la stella fa valere doppio le bandierine dopo.
// Il radar a destra mostra bandierine e inseguitori.
#include "sala_guerra.h"
#include "materia.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

constexpr float VISTA_L = 1500;   // larghezza della vista (il radar sta a destra)
constexpr float CELLA = 104;      // pixel per casella sullo schermo
constexpr int CT = 64;            // pixel per casella nella texture delle strade

struct Auto { Mobile m; float stordita = 0; int vista = 0; float tRitardo = 0; };
struct Fumo { Vector2 p; float vita; int x, y; };

class Tappo : public Sala {
public:
    const char* Nome() const override { return "tappo"; }
    std::string Titolo() const override { return "Tappo Rally"; }
    std::string NomeEroe() const override { return "Tappo"; }
    const char* Missione() const override { return "Raccogli tutte le bandierine prima che finisca la benzina!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD o levetta: la macchina va sempre avanti, tu scegli dove girare",
                 "Spazio / A / clic: nuvola di fumo (ferma gli inseguitori, costa benzina)",
                 "Raccogli tutte le bandierine; quella con la stella fa valere doppio le altre",
                 "Evita i massi e guarda il radar a destra" };
    }
    json GeneralePredefinito() const override {
        return { { "colore", "#e8452c" }, { "coloreTappo", "#c8915a" }, { "velocitaEroe", 6.4 }, { "benzina", 100 }, { "consumo", 1.1 }, { "costoFumo", 4 },
                 { "puntiBandiera", 100 }, { "puntiBenzina", 10 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("colore", "Colore della macchina"), Cn("coloreTappo", "Colore di Tappo"), N("velocitaEroe", "Velocita' (caselle al secondo)", 3, 12, 0.1, "%.1f"),
                             N("benzina", "Benzina all'inizio del livello", 20, 300, 5), N("consumo", "Benzina consumata al secondo", 0, 5, 0.05, "%.2f"),
                             N("costoFumo", "Benzina per una nuvola di fumo", 0, 30, 0.5, "%.1f"), N("puntiBandiera", "Punti della prima bandierina (poi crescono)", 0, 2000, 10),
                             N("puntiBenzina", "Bonus per ogni litro rimasto", 0, 200, 1) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Giro del Borgo", "Viale dei Pini", "Circuito del Lago", "Quartiere delle Fontane", "Colline di Sughero",
                                 "La Citta' Vecchia", "Strade di Sabbia", "Notte in Citta'", "Il Grande Parco", "Il Gran Premio dei Tappi" };
        const char* giardini[10] = { "#3fae4a", "#2f8a4a", "#3a9ab0", "#7aa84a", "#a8a03a", "#a06a4a", "#d0b06a", "#4a5a9a", "#3aa86a", "#c84a6a" };
        const char* strade[10] = { "#55555f", "#4a4a55", "#50525a", "#5a5050", "#5a564a", "#4a4a4a", "#7a6a50", "#2a2a3a", "#4a5050", "#3a3a48" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "pianta", 0 }, { "larghezza", k < 3 ? 35 : 43 }, { "altezza", k < 3 ? 27 : 33 }, { "bandiere", 8 + k / 3 },
                          { "inseguitori", std::min(7, 2 + k / 2) }, { "massi", 4 + k }, { "stile", k == 5 ? 1 : k == 7 ? 2 : k == 6 ? 3 : 0 },
                          { "giardino", giardini[k] }, { "strada", strade[k] }, { "velocita", 0.92 + 0.03 * k }, { "bonus", 1000 + 300 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("pianta", "Pianta della citta' (0 = nuova ogni partita)", 0, 99999, 1), N("larghezza", "Larghezza (caselle)", 23, 63, 4),
                             N("altezza", "Altezza (caselle)", 19, 51, 2), N("bandiere", "Bandierine", 1, 30, 1), N("inseguitori", "Auto degli inseguitori", 0, 10, 1),
                             N("massi", "Massi sulla strada", 0, 40, 1), Sc("stile", "Stile dei giardini", { "Siepe", "Mattoni", "Neon", "Pietra", "Ghiaccio", "Legno" }),
                             Cn("giardino", "Colore dei giardini"), Cn("strada", "Colore delle strade") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("inseguitori", "Inseguitori", false, "Le auto nere che inseguono Tappo: colore, velocita', quanto sono furbe e quanto restano ferme nel fumo.",
                                   json::array({ Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (% di Tappo)", 50, 200, 5), N("furbizia", "Furbizia (0..1)", 0, 1, 0.05, "%.2f"),
                                                 N("fumo", "Secondi ferme nel fumo", 0, 15, 0.5, "%.1f") })));
        pred["inseguitori"] = { { "colore", "#2a2a3a" }, { "velocita", 104 }, { "furbizia", 0.75 }, { "fumo", 3.5 } };
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "ta_bandiera", "Bandierina presa" }, { "ta_stella", "Bandierina con la stella" }, { "ta_fumo", "Nuvola di fumo" }, { "ta_botto", "Scontro" },
                 { "ta_benzina", "Benzina finita" } };
    }
    void CreaSuoni() override {
        CreaSuono("ta_bandiera", 0.35f, [](float t) { float f = t < 0.1f ? 880 : t < 0.2f ? 1175 : 1568; return 0.24f * Onda(0, f * t) * 0.6f * Inviluppo(t, 0, 0.35f, 1.3f); });
        CreaSuono("ta_stella", 0.9f, [](float t) { static const float m[] = { 784, 988, 1175, 1568, 1976, 2349 }; int n = std::min(5, (int)(t * 8)); return 0.22f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.9f, 1); });
        CreaSuono("ta_fumo", 0.6f, [](float t) { static float y = 0; y += (Rumore() - y) * 0.2f; return 0.4f * y * Inviluppo(t, 0.02f, 0.6f, 1.5f); });
        CreaSuono("ta_botto", 0.7f, [](float t) { return 0.45f * Rumore() * Inviluppo(t, 0, 0.7f, 2) + 0.3f * Onda(3, 60 * t) * Inviluppo(t, 0, 0.5f, 1.5f); });
        CreaSuono("ta_benzina", 1.0f, [](float t) { return 0.24f * Onda(0, (440 - 300 * t) * t) * 0.6f * Inviluppo(t, 0, 1.0f, 1); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Tappo - Tema", 150, 8, "G5:1 A5:1 B5:1 G5:1 C6:2 B5:1 A5:1 G5:2 E5:2 D5:2 R:2 E5:1 F#5:1 G5:1 A5:1 B5:2 A5:1 G5:1 A5:4 R:4",
                    "G3:1 B3:1 D4:1 B3:1 C4:1 E4:1 G4:1 E4:1", "G2:1 G2:1 D2:1 G2:1 C2:1 C2:1 G1:1 C2:1", "K.hKS.h.K.hKS.hS", 0, 1),
            Componi("Tappo - Rettilineo", 160, 8, "E5:1 E5:1 G5:1 E5:1 A5:1 G5:1 E5:1 D5:1 C5:2 D5:1 E5:1 G5:2 R:2 A5:1 A5:1 C6:1 A5:1 G5:1 E5:1 D5:1 E5:1 C5:4",
                    "C4:1 E4:1 G4:1 E4:1 A3:1 C4:1 E4:1 C4:1", "C2:1 C3:1 C2:1 C3:1 A1:1 A2:1 A1:1 A2:1", "K.hKS.hhK.hKS.ho", 0, 1),
            Componi("Tappo - Curve in citta'", 144, 8, "D5:1 F5:1 A5:1 D6:1 C6:1 A5:1 F5:2 G5:1 A#5:1 D6:1 A#5:1 A5:2 F5:2 E5:1 G5:1 A5:1 C6:1 A#5:1 A5:1 G5:1 E5:1 D5:4",
                    "D4:2 F4:2 G4:2 A#4:2 A4:2 C5:2 D4:4", "D2:1 D3:1 A2:1 D3:1 G2:1 G3:1 D3:1 G3:1", "K.h.S.hKK.h.S.hh"),
            Componi("Tappo - Gran Premio", 168, 8, "A5:1 G5:1 E5:1 G5:1 A5:2 C6:2 B5:1 A5:1 G5:1 E5:1 D5:2 E5:2 G5:1 A5:1 B5:1 D6:1 C6:1 B5:1 A5:1 G5:1 A5:4",
                    "A3:1 C4:1 E4:1 C4:1 G3:1 B3:1 D4:1 B3:1", "A1:1 A2:1 A1:1 A2:1 G1:1 G2:1 G1:1 G2:1", "K.hKS.hKK.hKS.hS", 0, 1),
        };
    }

    // ---------------- stato ----------------
    Griglia g;
    Mobile eroe;
    int vista = 0;   // 0 destra 1 giu' 2 sinistra 3 su
    std::vector<Auto> nemici;
    std::vector<std::pair<int, int>> bandiere;   // posizioni (x = -1 presa)
    int stella = -1, presi = 0, valore = 1;
    bool doppio = false;
    std::vector<std::pair<int, int>> massi;
    std::vector<Fumo> fumi;
    float benzina = 100, tVuoto = 0, tBordo = 0;
    int startX = 1, startY = 1;
    Vector2 cam{ 0, 0 };
    Texture2D tStrade{}, tMasso[3]{}, tVivaA{}, tStellina{}; Girevole gAuto, gNem, gTappo; Volta gira;
    std::string firma, firmaStrade;

    // ---------------- grafica ----------------
    static void DipingiMacchina(K& c, const std::string& col, bool eroe, const std::string& tappo, int fot) {
        // vista dall'alto, muso verso destra
        c.save(); c.translate(128, 128);
        for (int s = -1; s <= 1; s += 2) for (int r = -1; r <= 1; r += 2) Rett(c, r * 50.0f - 18, s * 52.0f - 12, 36, 24, 8, "#222228");
        if (fot) for (int s = -1; s <= 1; s += 2) Linea(c, -110, s * 30.0f, -88, s * 30.0f, 4, "rgba(255,255,255,0.4)");
        Rett(c, -86, -50, 172, 100, 40, col);
        Lucido(c, -30, -34, 50, 10, 0, 0.35f);
        Rett(c, 58, -40, 16, 22, 6, "#fff3a0", false); Rett(c, 58, 18, 16, 22, 6, "#fff3a0", false);
        Rett(c, -82, -36, 10, 16, 4, "#ff6a5a", false); Rett(c, -82, 20, 10, 16, 4, "#ff6a5a", false);
        if (eroe) {
            Ovale(c, 10, 0, 44, 40, "rgba(160,220,255,0.75)");
            // Tappo visto dall'alto: un tappo di sughero con casco e occhialoni
            Tondo(c, 4, 0, 30, tappo);
            for (int i = 0; i < 5; i++) Tondo(c, -10.0f + (i * 37 % 20), -14.0f + (i * 23 % 26), 3, sh(tappo, -0.3f), false);
            Rett(c, 18, -22, 14, 44, 6, "#6a4a2a");
            Tondo(c, 26, -12, 9, "#9fe0ff"); Tondo(c, 26, 12, 9, "#9fe0ff");
            Linea(c, -40, 30, -70, 60, 3, "#777"); Poli(c, { -70, 60, -44, 74, -66, 84 }, "#ffe14a");
        } else {
            Rett(c, -4, -34, 50, 68, 16, "rgba(40,50,80,0.9)");
            // fari come occhi cattivi
            for (int s = -1; s <= 1; s += 2) { Ovale(c, 70, s * 28.0f, 12, 14, "#ffe86a"); Tondo(c, 73, s * 28.0f, 6, "#c02020", false); Linea(c, 58, s * 28.0f - s * 18, 82, s * 28.0f - s * 8, 5, OL); }
            Rett(c, -60, -8, 40, 16, 6, "#d8342a");
        }
        c.restore();
    }
    void PreparaGrafica() override {
        std::string col = Esa(ColoreDi(Gen(), "colore", Hex(0xe8452c))), tp = Esa(ColoreDi(Gen(), "coloreTappo", Hex(0xc8915a)));
        std::string nc = Esa(ColoreDi(cfg.contains("inseguitori") ? cfg["inseguitori"] : json::object(), "colore", Hex(0x2a2a3a)));
        std::string f = col + tp + nc;
        if (f == firma && tMasso[2].id) return;
        firma = f;
        mezzi::Tinte t; t.corpo = HexS(col); t.ali = HexS(tp); gAuto.Mezzo(mezzi::SPORTIVA, t, 24, 1.25f, 0.22f, 224, 60); Libera(tVivaA); tVivaA = mezzi::Quadro(256, 256, mezzi::SPORTIVA, t, 25, 20);
        // il tappo di sughero sul tetto
        gTappo.Scolpito([&](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::PELLE, 0.024f, 0.9f, 2.2f); p.Arto(0, { -0.62f, 0, 0 }, { 0.60f, 0, 0 }, 0.34f, 0.27f, HexS(tp), 0.01f); p.Togli({ 1.0f, 0, 0 }, { 0.32f, 0.6f, 0.6f }, 0.02f); p.Togli({ -1.08f, 0, 0 }, { 0.32f, 0.6f, 0.6f }, 0.02f); Color c = HexS(tp); p.dipingi = [=](Vector3 q, Vector3, Color b) { return std::sin(q.x * 31 + 3 * std::sin(q.y * 17)) * std::sin(q.z * 27 + q.x * 9) > 0.62f ? Mescola(c, BLACK, 0.55f) : b; }; }, 24, 1.0f, 0, 96, 60);
        mezzi::Tinte n; n.corpo = HexS(nc); n.ali = Hex(0xd8d8e0); gNem.Mezzo(mezzi::BERLINA, n, 24, 1.25f, 0.22f, 224, 60);
        for (int k = 0; k < 3; k++) { Libera(tMasso[k]); tMasso[k] = mezzi::Quadro(160, 150, mezzi::ROCCE, { Hex(0xa8a096), WHITE, WHITE, k * 0.3f }, 70.0f * k, 46); }
        Libera(tStellina); tStellina = mezzi::Quadro(96, 96, mezzi::STELLA, { Hex(0xffd23a) }, 0, 10);
    }
    void PreparaStrade() {
        std::string f = Liv().dump() + std::to_string(g.L) + std::to_string(g.A) + std::to_string(seme) + std::to_string(livello);
        if (f == firmaStrade && tStrade.id) return;
        firmaStrade = f;
        Libera(tStrade);
        std::string strada = Esa(ColoreDi(Liv(), "strada", Hex(0x55555f)));
        Image img = DipingiImmagine(g.L * CT, g.A * CT, [&](K& c) {
            // strade con la riga bianca tratteggiata
            for (int y = 0; y < g.A; y++)
                for (int x = 0; x < g.L; x++) {
                    if (g.Get(x, y) == 1) continue;
                    c.fillStyle(V(strada)); c.fillRect(x * (float)CT, y * (float)CT, CT, CT);
                    bool o = g.Get(x - 1, y) != 1 || g.Get(x + 1, y) != 1, v = g.Get(x, y - 1) != 1 || g.Get(x, y + 1) != 1;
                    c.fillStyle(V("rgba(255,255,255,0.45)"));
                    if (o && !v) c.fillRect(x * (float)CT + 8, y * (float)CT + CT / 2 - 2, CT / 2 - 6, 4);
                    if (v && !o) c.fillRect(x * (float)CT + CT / 2 - 2, y * (float)CT + 8, 4, CT / 2 - 6);
                }
        });
        {   // l'asfalto: grana, chiazze e crepe
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); Color* px = (Color*)img.data; const Color* t = materia::Punti(materia::ASFALTO);
            for (int y = 0; y < img.height; y++) for (int x = 0; x < img.width; x++) { Color& p = px[y * img.width + x]; float l = t[((y * 3 / 2) & 511) * 512 + ((x * 3 / 2) & 511)].g / 255.0f * 1.55f; p.r = (unsigned char)std::min(255.0f, p.r * l); p.g = (unsigned char)std::min(255.0f, p.g * l); p.b = (unsigned char)std::min(255.0f, p.b * l); }
        }
        Texture2D m = DipingiMuri(g, CT, IntDi(Liv(), "stile", 0), Esa(ColoreDi(Liv(), "giardino", Hex(0x3fae4a))), "", (unsigned)(livello * 17 + 3));
        // unisce: strade sotto, giardini sopra
        Image im2 = LoadImageFromTexture(m);
        ImageDraw(&img, im2, { 0, 0, (float)im2.width, (float)im2.height }, { 0, 0, (float)img.width, (float)img.height }, WHITE);
        UnloadImage(im2);
        UnloadTexture(m);
        tStrade = LoadTextureFromImage(img);
        GenTextureMipmaps(&tStrade); SetTextureFilter(tStrade, TEXTURE_FILTER_TRILINEAR);
        UnloadImage(img);
    }

    // ---------------- livello ----------------
    bool Strada(int x, int y) const { return g.Get(x, y) != 1; }
    bool Masso(int x, int y) const { for (auto& m : massi) if (m.first == x && m.second == y) return true; return false; }
    void IniziaLivello() override {
        OpzioniLabirinto o;
        o.L = std::max(23, std::min(63, IntDi(Liv(), "larghezza", 43)));
        if (o.L % 4 != 3) o.L = (o.L / 4) * 4 + 3;
        o.A = std::max(19, std::min(51, IntDi(Liv(), "altezza", 33))) | 1;
        o.casa = false; o.tunnel = false; o.anelli = 0.38f;
        Caso r;
        int pianta = IntDi(Liv(), "pianta", 0);
        if (pianta > 0) r.Semina((uint64_t)pianta * 104729 + 7); else r.Semina(seme * 7919 + (uint64_t)livello * 131 + 5);
        GeneraLabirinto(g, r, o);
        // piazze: qualche giardino in meno per avere incroci larghi
        for (int k = 0; k < g.L * g.A / 60; k++) { int x = r.I(2, g.L - 3), y = r.I(2, g.A - 3); if (g.At(x, y) == 1 && (x % 2 == 0) != (y % 2 == 0)) g.At(x, y) = 0; }
        startX = g.L / 2; if (startX % 2 == 0) startX--; startY = g.A - 2;
        // bandierine lontane dalla partenza, massi lungo le strade
        bandiere.clear(); massi.clear();
        int nb = std::max(1, std::min(30, IntDi(Liv(), "bandiere", 10))), nm = std::max(0, std::min(40, IntDi(Liv(), "massi", 6)));
        auto Occupata = [&](int x, int y) {
            if (std::abs(x - startX) + std::abs(y - startY) < 6) return true;
            for (auto& b : bandiere) if (b.first == x && b.second == y) return true;
            return Masso(x, y);
        };
        for (int tent = 0; (int)bandiere.size() < nb && tent < 5000; tent++) {
            int x = r.I(1, g.L - 2), y = r.I(1, g.A - 2);
            if (!Strada(x, y) || Occupata(x, y)) continue;
            bandiere.push_back({ x, y });
        }
        stella = bandiere.empty() ? -1 : r.I(0, (int)bandiere.size() - 1);
        for (int tent = 0; (int)massi.size() < nm && tent < 5000; tent++) {
            int x = r.I(1, g.L - 2), y = r.I(1, g.A - 2);
            if (!Strada(x, y) || Occupata(x, y)) continue;
            // un masso non deve chiudere l'unico passaggio: solo nei corridoi con almeno 2 uscite dopo
            int uscite = 0; for (int k = 0; k < 4; k++) uscite += Strada(x + DX[k], y + DY[k]);
            if (uscite != 2) continue;
            massi.push_back({ x, y });
            auto d = g.Distanze(startX, startY, [&](int a, int b) { return Strada(a, b) && !Masso(a, b); });
            bool ok = true;
            for (auto& b : bandiere) if (d[(size_t)b.second * g.L + b.first] < 0) ok = false;
            if (!ok) massi.pop_back();
        }
        presi = 0; valore = 1; doppio = false;
        benzina = NumDi(Gen(), "benzina", 100);
        Rinasci();
        PreparaStrade();
    }
    void Rinasci() override {
        eroe = Mobile{}; eroe.x = startX; eroe.y = startY; eroe.d = 3; eroe.voluta = 3; vista = 3;
        nemici.clear(); fumi.clear();
        int n = std::max(0, std::min(10, IntDi(Liv(), "inseguitori", 3)));
        for (int k = 0; k < n; k++) {
            Auto a; a.m.x = std::max(1, std::min(g.L - 2, startX - 2 + (k % 5) * 1)); a.m.y = 1;
            // posizioni di partenza in alto (sempre su strada)
            for (int tent = 0; tent < 200; tent++) { int x = caso.I(1, g.L - 2), y = caso.I(1, std::max(2, g.A / 3)); if (Strada(x, y)) { a.m.x = x; a.m.y = y; break; } }
            a.m.d = -1; a.tRitardo = 1.0f + k * 1.2f;
            nemici.push_back(a);
        }
        tVuoto = 0;
        cam = { (eroe.x + 0.5f) * CELLA - VISTA_L / 2, (eroe.y + 0.5f) * CELLA - (1080 - HUD) / 2 };
        cam.x = std::max(0.0f, std::min(g.L * CELLA - VISTA_L, cam.x));
        cam.y = std::max(0.0f, std::min(g.A * CELLA - (1080 - HUD), cam.y));
    }

    // ---------------- gioco ----------------
    Vector2 Mondo(const Mobile& m) const { Vector2 p = m.Pos(CELLA, { 0, 0 }); return p; }
    void Gioca(float dt, const Pad& p) override {
        float vel = Velocita();
        int chiesta = DirDaPad(p, eroe.d);
        if (chiesta >= 0) eroe.voluta = chiesta;
        if (eroe.d >= 0 && eroe.voluta == Opposta(eroe.d)) { eroe.x += DX[eroe.d]; eroe.y += DY[eroe.d]; eroe.d = eroe.voluta; eroe.t = 1 - eroe.t; }
        float consumo = NumDi(Gen(), "consumo", 1.1f);
        benzina -= consumo * dt;
        bool vuoto = benzina <= 0;
        if (vuoto) { benzina = 0; if (tVuoto == 0) Suona("ta_benzina"); tVuoto += dt; }
        eroe.vel = NumDi(Gen(), "velocitaEroe", 6.4f) * vel * (vuoto ? 0.45f : 1.0f);
        auto Lib = [&](int x, int y) { return Strada(x, y); };
        AvanzaMobile(g, eroe, dt, Lib, [&](Mobile& m) {
            if (m.voluta >= 0 && Lib(m.x + DX[m.voluta], m.y + DY[m.voluta])) return m.voluta;
            if (m.d >= 0 && Lib(m.x + DX[m.d], m.y + DY[m.d])) return m.d;
            // muro davanti: gira da solo (prima a destra, poi a sinistra)
            for (int k : { (m.d + 1) % 4, (m.d + 3) % 4, Opposta(m.d) }) if (m.d >= 0 && Lib(m.x + DX[k], m.y + DY[k])) return k;
            return -1;
        });
        if (eroe.d >= 0) vista = eroe.d;
        int ex = eroe.Cx(), ey = eroe.Cy();
        Vector2 pe = Mondo(eroe);
        // fumo
        if (p.fuocoP && benzina > 0.5f) {
            float costo = NumDi(Gen(), "costoFumo", 4);
            benzina = std::max(0.0f, benzina - costo);
            int bx = ex - DX[std::max(0, vista)], by = ey - DY[std::max(0, vista)];
            if (!Strada(bx, by)) { bx = ex; by = ey; }
            fumi.push_back({ { (bx + 0.5f) * CELLA, (by + 0.5f) * CELLA }, 4.0f, bx, by });
            Suona("ta_fumo");
        }
        for (auto& f : fumi) f.vita -= dt;
        fumi.erase(std::remove_if(fumi.begin(), fumi.end(), [](const Fumo& f) { return f.vita <= 0; }), fumi.end());
        // bandierine
        for (size_t i = 0; i < bandiere.size(); i++) {
            auto& b = bandiere[i];
            if (b.first < 0 || b.first != ex || b.second != ey) continue;
            Vector2 q = { (b.first + 0.5f) * CELLA - cam.x, (b.second + 0.5f) * CELLA - cam.y + HUD };
            int pt = IntDi(Gen(), "puntiBandiera", 100) * valore * (doppio ? 2 : 1);
            valore++;
            if ((int)i == stella) { doppio = true; Suona("ta_stella"); Scritta2("PUNTI DOPPI!", { q.x, q.y - 50 }, Hex(0xff9ad0), 44, 1.6f); }
            else Suona("ta_bandiera");
            Punti(pt, q, Hex(0xffe066), 40);
            part.Esplosione(q, Hex(0xffd23a), 22, 260, 6, 0.6f);
            b.first = -1; presi++;
            regista.Bersaglio();
        }
        // massi
        if (Masso(ex, ey) && eroe.t > 0.3f) { Scontro(pe); return; }
        // inseguitori
        const json& nj = cfg.contains("inseguitori") ? cfg["inseguitori"] : json::object();
        float nv = NumDi(nj, "velocita", 104) / 100.0f, furbo = NumDi(nj, "furbizia", 0.75f), tf = NumDi(nj, "fumo", 3.5f);
        for (auto& a : nemici) {
            if (a.tRitardo > 0) { a.tRitardo -= dt; continue; }
            if (a.stordita > 0) { a.stordita -= dt; continue; }
            a.m.vel = NumDi(Gen(), "velocitaEroe", 6.4f) * vel * nv * (0.85f + 0.15f * regista.sfida);
            AvanzaMobile(g, a.m, dt, Lib, [&](Mobile& m) {
                int vietata = m.d >= 0 ? Opposta(m.d) : -1;
                if (caso.P(furbo)) {
                    int d = VersoCasella(g, m.x, m.y, ex, ey, Lib, vietata);
                    if (d >= 0) return d;
                }
                int ord[4] = { 0, 1, 2, 3 };
                for (int i = 3; i > 0; i--) std::swap(ord[i], ord[caso.I(0, i)]);
                for (int d : ord) if (d != vietata && Lib(m.x + DX[d], m.y + DY[d])) return d;
                return vietata;
            });
            if (a.m.d >= 0) a.vista = a.m.d;
            Vector2 pa = Mondo(a.m);
            for (auto& f : fumi) if (Vector2Distance(pa, f.p) < CELLA * 0.7f) { a.stordita = tf; break; }
            if (a.stordita <= 0 && Vector2Distance(pa, pe) < CELLA * 0.62f) { Scontro(pe); return; }
            if (Masso(a.m.Cx(), a.m.Cy()) && a.m.t > 0.4f) { a.m.x = a.m.Cx(); a.m.y = a.m.Cy(); a.m.d = Opposta(a.m.d); a.m.t = 0; }
        }
        regista.Osserva(dt, pe.x / (g.L * CELLA), pe.y / (g.A * CELLA), p.fuoco);
        Anima(dt);
        if (presi >= (int)bandiere.size()) {
            Completa();
            int b = (int)benzina * IntDi(Gen(), "puntiBenzina", 10);
            punteggio += b; bonusLivello += b;
        }
    }
    void Scontro(Vector2 pe) {
        Suona("ta_botto");
        part.Esplosione({ pe.x - cam.x, pe.y - cam.y + HUD }, Hex(0xffa040), 40, 420, 9, 0.9f);
        Perdi();
    }
    void Anima(float dt) override {
        Vector2 pe = Mondo(eroe);
        Vector2 vuole = { pe.x - VISTA_L / 2, pe.y - (1080 - HUD) / 2 };
        vuole.x = std::max(0.0f, std::min(g.L * CELLA - VISTA_L, vuole.x));
        vuole.y = std::max(0.0f, std::min(g.A * CELLA - (1080 - HUD), vuole.y));
        cam = Vector2Lerp(cam, vuole, std::min(1.0f, dt * 8));
        (void)dt;
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        int ex = eroe.Cx(), ey = eroe.Cy();
        std::vector<int> peri(g.c.size(), 99);
        for (auto& a : nemici) {
            if (a.stordita > 0 || a.tRitardo > 0) continue;
            auto d = g.Distanze(a.m.Cx(), a.m.Cy(), [&](int x, int y) { return Strada(x, y); });
            for (size_t i = 0; i < d.size(); i++) if (d[i] >= 0) peri[i] = std::min(peri[i], d[i]);
        }
        auto Passa = [&](int x, int y) { return Strada(x, y) && !Masso(x, y) && peri[(size_t)y * g.L + x] > 2; };
        auto dist = g.Distanze(ex, ey, Passa);
        int best = -1, bv = 1 << 30;
        for (auto& b : bandiere) { if (b.first < 0) continue; int v = dist[(size_t)b.second * g.L + b.first]; if (v >= 0 && v < bv) { bv = v; best = b.second * g.L + b.first; } }
        int dir = -1;
        if (best >= 0) dir = VersoCasella(g, ex, ey, best % g.L, best / g.L, Passa);
        if (dir < 0) { int m = -1; for (int k = 0; k < 4; k++) { int nx = ex + DX[k], ny = ey + DY[k]; if (!Strada(nx, ny) || Masso(nx, ny)) continue; int v = peri[(size_t)ny * g.L + nx]; if (v > m) { m = v; dir = k; } } }
        if (dir >= 0) { p.x = (float)DX[dir]; p.y = (float)DY[dir]; }
        int vicino = 99; for (int i = 0; i < (int)peri.size(); i++) if (i == ey * g.L + ex) vicino = peri[i];
        p.fuoco = p.fuocoP = vicino <= 3 && benzina > 20 && caso.P(0.05f);
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica(); PreparaStrade();
        DrawRectangle(0, 0, 1920, 1080, Hex(0x0a0d18));
        BeginScissorMode(0, (int)HUD, (int)VISTA_L, 1080 - (int)HUD);
        if (!SfondoProprio()) DrawRectangle(0, 0, (int)VISTA_L, 1080, Hex(0x1a3a1a));
        DrawTexturePro(tStrade, { 0, 0, (float)tStrade.width, (float)tStrade.height }, { -cam.x, HUD - cam.y, g.L * CELLA, g.A * CELLA }, { 0, 0 }, 0, WHITE);
        auto Schermo = [&](float mx, float my) { return Vector2{ mx - cam.x, my - cam.y + HUD }; };
        for (auto& m : massi) { Vector2 q = Schermo((m.first + 0.5f) * CELLA, (m.second + 0.5f) * CELLA); OmbraATerra(q.x + 6, q.y + CELLA * 0.22f, CELLA * 0.5f, CELLA * 0.26f, 0.7f); arcade::Sprite(tMasso[(m.first * 3 + m.second) % 3], q.x, q.y - 4, CELLA / 160.0f * 1.02f); }
        for (size_t i = 0; i < bandiere.size(); i++) {
            auto& b = bandiere[i]; if (b.first < 0) continue;
            Vector2 q = Schermo((b.first + 0.5f) * CELLA, (b.second + 0.5f) * CELLA);
            OmbraATerra(q.x + 8, q.y + CELLA * 0.34f, CELLA * 0.34f, CELLA * 0.10f, 0.7f); materia::Bandiera(q.x - CELLA * 0.18f, q.y + CELLA * 0.34f, CELLA * 0.95f, (int)i == stella ? Hex(0xd84aa8) : Hex(0xf2c21a), tempo + i);
            if ((int)i == stella) { Bagliore(q.x, q.y - CELLA * 0.3f, CELLA * 0.6f, Hex(0xff9ad0, 80)); arcade::Sprite(tStellina, q.x + CELLA * 0.12f, q.y - CELLA * 0.36f, CELLA / 96.0f * (0.40f + 0.05f * std::sin(tempo * 5))); }
        }
        for (auto& a : nemici) {
            Vector2 q = Schermo(Mondo(a.m).x, Mondo(a.m).y);
            float rot = gira.Verso(1 + (int)(&a - &nemici[0]), a.vista * PI / 2, tempo) + (a.stordita > 0 ? 0.35f * std::sin(tempo * 9) : 0);
            Color t = a.stordita > 0 ? Hex(0xc8c8e8) : WHITE; OmbraATerra(q.x + 5, q.y + 8, CELLA * 0.52f, CELLA * 0.40f, 0.75f);
            if (!DisegnaGrafica(cfg.contains("inseguitori") ? cfg["inseguitori"] : json::object(), q, CELLA * 0.9f, "corsa|fermo", tempo, a.vista == 2))
                gNem.Disegna(q.x, q.y + CELLA * 0.10f + std::sin(tempo * 40 + rot) * 0.6f, gNem.Lato(CELLA * 1.42f), rot, 0, t);
            if (a.stordita > 0) for (int k = 0; k < 3; k++) { float an = tempo * 5 + k * 2.1f; arcade::Sprite(tStellina, q.x + std::cos(an) * 34, q.y - 44 + std::sin(an) * 11, 0.22f, tempo * 90); }
        }
        Vector2 pe = Schermo(Mondo(eroe).x, Mondo(eroe).y);
        float rot = gira.Verso(0, vista * PI / 2, tempo);
        if (InMorte()) { float k = 1 - FaseT() / DurataMorte(); rot += k * 9.4f; }
        if (!EroeProprio(pe, CELLA * 0.9f, InMorte() ? "colpito" : "corsa", vista == 2)) { OmbraATerra(pe.x + 5, pe.y + 8, CELLA * 0.54f, CELLA * 0.42f, 0.8f); float u = gAuto.Lato(CELLA * 1.5f), g = std::sin(tempo * 44) * 0.6f; gAuto.Disegna(pe.x, pe.y + CELLA * 0.10f + g, u, rot); gTappo.Disegna(pe.x - std::cos(rot) * CELLA * 0.10f, pe.y - CELLA * 0.26f - std::sin(rot) * CELLA * 0.08f + g, gTappo.Lato(CELLA * 0.62f), rot); }
        for (auto& f : fumi) { Vector2 q = Schermo(f.p.x, f.p.y); float a = std::min(1.0f, f.vita); for (int k = 0; k < 4; k++) Sbuffo(q.x + 20 * std::cos(k * 1.7f + f.p.x), q.y + 16 * std::sin(k * 1.7f + f.p.x) - (4 - f.vita) * 5, CELLA * (0.50f + (4 - f.vita) * 0.06f), ConAlfa(Hex(0xe8e8ee), a * 0.8f), k * 60 + tempo * 20); }
        EndScissorMode();
        // radar
        Rectangle r = { VISTA_L + 20, HUD + 20, 1920 - VISTA_L - 40, 0 };
        float s = r.width / g.L; r.height = s * g.A;
        DrawRectangleRounded({ r.x - 10, r.y - 10, r.width + 20, r.height + 20 }, 0.06f, 8, Hex(0x081a10));
        DrawRectangleRoundedLinesEx({ r.x - 10, r.y - 10, r.width + 20, r.height + 20 }, 0.06f, 8, 3, Hex(0x3aff8a, 160));
        for (int y = 0; y < g.A; y++) for (int x = 0; x < g.L; x++) if (Strada(x, y)) DrawRectangleV({ r.x + x * s, r.y + y * s }, { s, s }, Hex(0x1a4a2a));
        for (size_t i = 0; i < bandiere.size(); i++) if (bandiere[i].first >= 0) DrawCircleV({ r.x + (bandiere[i].first + 0.5f) * s, r.y + (bandiere[i].second + 0.5f) * s }, s * 0.9f, (int)i == stella ? Hex(0xff9ad0) : Hex(0xffe14a));
        if (((int)(tempo * 4)) % 2) for (auto& a : nemici) { Vector2 q = Mondo(a.m); DrawCircleV({ r.x + q.x / CELLA * s, r.y + q.y / CELLA * s }, s * 0.9f, Hex(0xff4a4a)); }
        Vector2 q = Mondo(eroe);
        DrawCircleV({ r.x + q.x / CELLA * s, r.y + q.y / CELLA * s }, s * 1.1f, WHITE);
        DrawRectangleLinesEx({ r.x + cam.x / CELLA * s, r.y + cam.y / CELLA * s, VISTA_L / CELLA * s, (1080 - HUD) / CELLA * s }, 2, Hex(0xffffff, 120));
        // benzina
        float by = r.y + r.height + 50;
        Scritta("BENZINA", r.x, by, 28, Hex(0xffe9a0), -1);
        float bmax = std::max(1.0f, NumDi(Gen(), "benzina", 100));
        Rectangle bb = { r.x, by + 30, r.width, 34 };
        DrawRectangleRounded(bb, 0.4f, 8, Hex(0x20202a));
        float k = std::max(0.0f, std::min(1.0f, benzina / bmax));
        DrawRectangleRounded({ bb.x + 3, bb.y + 3, (bb.width - 6) * k, bb.height - 6 }, 0.4f, 8, k > 0.3f ? Hex(0x5ad06a) : (((int)(tempo * 4)) % 2 ? Hex(0xff4a4a) : Hex(0xffb04a)));
        Scritta("BANDIERINE " + std::to_string(presi) + " / " + std::to_string(bandiere.size()), r.x, by + 110, 28, WHITE, -1);
        if (doppio) Scritta("PUNTI DOPPI", r.x, by + 152, 28, Hex(0xff9ad0), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tVivaA, x, y, 0.22f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaTappo() { return std::unique_ptr<GiocoArcade>(new Tappo()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaTappo() { return sala::CreaTappo(); }
}  // namespace arcade
