// IL GRANDE GUADO DI RANOCCHIO LINO - attraversa la strada e poi il fiume (genere della "rana che attraversa", 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// Ranocchio Lino deve riportare a casa i suoi cinque girini: dal prato di sotto attraversa la Strada dei Carretti
// (furgoncini, trattori, biciclette, camion del latte), si riposa sull'argine e poi salta sul fiume da un tronco
// all'altro, sulle tartarughe (che ogni tanto vanno sott'acqua) e sulle file di ninfee. In alto ci sono le cinque
// tane: in ognuna va portato un girino. Una mosca d'oro in una tana vale di piu'; la serpe passeggia sull'argine e
// il luccio a volte aspetta dentro una tana. Il tempo per ogni salto verso casa e' contato.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { FURGONE, TRATTORE, BICI, CAMION, TRONCO, TARTARUGHE, NINFEE, SERPE, LUCCIO, NTIPI };
const char* NOMI_N[NTIPI] = { "Furgoncino", "Trattore", "Bicicletta", "Camion del latte", "Tronco", "Tartarughe", "Ninfee", "Serpe dell'argine", "Luccio" };
const char* COL_N[NTIPI] = { "#e84a3a", "#3aa84a", "#2a8ae8", "#f0f0f0", "#8a5a2a", "#4a8a5a", "#5ab84a", "#8ab83a", "#5a7a8a" };
constexpr int COL = 20, RIGHE = 13;
constexpr float CW = 96, RH = 76, Y0 = 92 + 10;   // la riga 12 (tane) e' in alto
inline float YRiga(int r) { return Y0 + (RIGHE - 1 - r) * RH + RH / 2; }

struct Corsia { int tipo; float vel, lungo, passo, fase; };   // lungo e passo in pixel
struct Rana { float x; int riga; };

class Guado : public Sala {
public:
    const char* Nome() const override { return "guado"; }
    std::string Titolo() const override { return "Il Grande Guado di Ranocchio Lino"; }
    std::string NomeEroe() const override { return "Lino"; }
    const char* Missione() const override { return "Porta i cinque girini nelle tane oltre la strada e il fiume!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce / levetta: un salto per volta (su, giu', sinistra, destra)",
                 "Clic: salta verso il punto cliccato",
                 "Sul fiume salta su tronchi, tartarughe e ninfee: l'acqua e' pericolosa!",
                 "Le tartarughe a volte vanno sott'acqua. La mosca d'oro in una tana vale 200 punti in piu'" };
    }
    json GeneralePredefinito() const override {
        return { { "pelle", "#5ac84a" }, { "pancia", "#f0f0a0" }, { "cappello", "#e8a02a" }, { "tempoSalto", 0.14 }, { "tempo", 40 }, { "puntiTana", 50 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("pelle", "Colore di Lino"), Cn("pancia", "Colore della pancia"), Cn("cappello", "Colore del cappellino"),
                             N("tempoSalto", "Durata di un salto (s)", 0.05, 0.5, 0.01, "%.2f"), N("tempo", "Secondi per ogni girino", 10, 200, 1), N("puntiTana", "Punti per ogni tana", 0, 5000, 10) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "Primavera", "Il mercato", "Dopo la pioggia", "La fiera", "Sera d'estate", "La piena", "Autunno", "Nebbia sul fiume", "Notte di luna", "Il gran guado" };
        const char* prati[10] = { "#7ac84a", "#8ac85a", "#6ab84a", "#9ac84a", "#8ab84a", "#6aa84a", "#c8a04a", "#8a9a7a", "#3a5a4a", "#7ab84a" };
        const char* acque[10] = { "#3a8ad8", "#3a9ad8", "#4a8ac8", "#3a8ae8", "#2a7ac8", "#5a7a9a", "#3a7ab8", "#6a8aa8", "#1a3a6a", "#2a6ac8" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "velocita", 1.0 + 0.1 * k }, { "traffico", std::min(1.0, 0.45 + 0.06 * k) }, { "tuffi", std::min(0.8, 0.15 + 0.07 * k) },
                          { "serpe", k >= 2 }, { "luccio", k >= 4 }, { "prato", prati[k] }, { "acqua", acque[k] }, { "bonus", 1000 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("velocita", "Velocita' di tutto (x)", 0.3, 4, 0.05, "%.2f"), N("traffico", "Quanto traffico (0..1)", 0, 1, 0.05, "%.2f"),
                             N("tuffi", "Quante tartarughe vanno sott'acqua (0..1)", 0, 1, 0.05, "%.2f"), N("serpe", "Serpe sull'argine (0/1)", 0, 1, 1), N("luccio", "Luccio nelle tane (0/1)", 0, 1, 1),
                             Cn("prato", "Colore del prato"), Cn("acqua", "Colore del fiume") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Veicoli e fiume", true, "Furgoncini, trattori, biciclette, camion, tronchi, tartarughe, ninfee, la serpe e il luccio.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5) }), NTIPI, NTIPI, "Cosa"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gu_salto", "Salto" }, { "gu_tana", "Girino a casa" }, { "gu_mosca", "Mosca d'oro" }, { "gu_splash", "Caduto in acqua" },
                 { "gu_botto", "Investito" }, { "gu_clacson", "Clacson" }, { "gu_tempo", "Tempo quasi finito" }, { "gu_tuffo", "Tartarughe sott'acqua" } };
    }
    void CreaSuoni() override {
        CreaSuono("gu_salto", 0.1f, [](float t) { return 0.12f * Onda(3, (500 + 2400 * t) * t) * Inviluppo(t, 0, 0.1f, 2); });
        CreaSuono("gu_tana", 0.6f, [](float t) { static const float m[] = { 523, 659, 784, 1047 }; int n = std::min(3, (int)(t * 7)); return 0.15f * Onda(3, m[n] * t) * Inviluppo(t, 0, 0.6f, 1.3f); });
        CreaSuono("gu_mosca", 0.5f, [](float t) { return 0.12f * Onda(3, (1200 + 400 * std::sin(t * 60)) * t) * Inviluppo(t, 0, 0.5f, 1.4f); });
        CreaSuono("gu_splash", 0.6f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.6f, 1.6f) * (0.5f + 0.5f * std::sin(t * 40)); });
        CreaSuono("gu_botto", 0.4f, [](float t) { return 0.3f * Rumore() * Inviluppo(t, 0, 0.4f, 2.2f) + 0.1f * Onda(0, (200 - 300 * t) * t) * Inviluppo(t, 0, 0.3f, 1.6f); });
        CreaSuono("gu_clacson", 0.3f, [](float t) { return 0.1f * (Onda(1, 392 * t) + Onda(1, 494 * t)) * Inviluppo(t, 0, 0.3f, 1.2f); });
        CreaSuono("gu_tempo", 0.15f, [](float t) { return 0.1f * Onda(2, 1600 * t) * Inviluppo(t, 0, 0.15f, 2); });
        CreaSuono("gu_tuffo", 0.3f, [](float t) { return 0.1f * Onda(0, (600 - 1200 * t) * t) * Inviluppo(t, 0, 0.3f, 1.4f); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Lino - Il grande guado", 140, 8, "C5:1 E5:1 G5:1 E5:1 F5:1 A5:1 G5:2 E5:1 G5:1 C6:1 G5:1 A5:1 F5:1 D5:2 E5:1 F5:1 G5:1 A5:1 G5:1 E5:1 D5:1 C5:4",
                    "C3:2 F2:2 C3:2 G2:2 C3:2 F2:2 G2:2 C3:2", "C1:1 C2:1 F0:1 F1:1 C1:1 C2:1 G0:1 G1:1", "K.hSK.hSK.hSK.hS", 3, 1),
            Componi("Lino - Strada dei carretti", 156, 8, "G5:1 G5:1 E5:1 C5:1 D5:1 E5:1 F5:1 D5:1 E5:2 C5:2 A4:1 C5:1 E5:1 G5:1 F5:1 D5:1 B4:1 D5:1 C5:4",
                    "C3:2 A2:2 F2:2 G2:2 C3:2 A2:2 D3:2 G2:2", "C1:1 C2:1 A0:1 A1:1 F0:1 F1:1 G0:1 G1:1", "KhKhShKhKhKhShKh", 3, 1),
            Componi("Lino - Sul fiume", 112, 8, "E5:2 D5:1 C5:1 D5:2 G4:2 A4:1 C5:1 E5:1 G5:1 F5:2 E5:2 D5:1 E5:1 F5:1 A5:1 G5:1 E5:1 D5:1 B4:1 C5:4",
                    "C3:2 G2:2 A2:2 E2:2 F2:2 C3:2 D3:2 G2:2", "C1:1 G0:1 A0:1 E1:1 F0:1 C1:1 D1:1 G0:1", "K..hS..hK.KhS..h"),
            Componi("Lino - Notte di luna", 100, 8, "A4:2 C5:1 E5:1 A5:2 G5:1 E5:1 F5:2 D5:2 E5:1 C5:1 A4:1 C5:1 B4:2 E4:2 A4:1 B4:1 C5:1 E5:1 D5:1 B4:1 A4:4",
                    "A2:2 F2:2 D3:2 E2:2 A2:2 F2:2 G2:2 E2:2", "A0:1 F0:1 D1:1 E0:1 A0:1 F0:1 G0:1 E0:1", "K...S...K.K.S..."),
        };
    }

    // ---------------- stato ----------------
    std::vector<Corsia> corsie;   // indice = riga (0..12); tipo -1 = riva
    bool tane[5]{};
    float rx = 960, salto = 0, sx0 = 0, sy0 = 0, tVita = 40, tMosca = 4, tLuccio = 8, serpeX = 0, tAvviso = 0, tempoCorsie = 0;
    int riga = 0, dirSalto = 0, riga0 = 0, mosca = -1, luccio = -1, rigaMax = 0, guardaVerso = 0;
    Girevole rana, tarta, serpe, moscaG; Volta gira; Texture2D tVei[4][2]{}, tTronco{}, tNinfea[3]{}, tLuccioT{}, tGirino{}, tSiepe[2]{}, tCappello{}, tCasa[3]{}, tRanaV{};
    std::string firma;

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string pe = Esa(ColoreDi(Gen(), "pelle", Hex(0x5ac84a))), pa = Esa(ColoreDi(Gen(), "pancia", Hex(0xf0f0a0))), ca = Esa(ColoreDi(Gen(), "cappello", Hex(0xe8a02a)));
        std::string f = pe + pa + ca;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xe84a3a)));
        if (f == firma && tRanaV.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xe84a3a))); };
        rana.Bestia(B_RANA, HexS(pe), HexS(pa), 4, 4, 192, 52); Libera(tRanaV); tRanaV = Dipinto(256, 256, [&](K& c) { DipingiBestia(c, B_RANA, HexS(pe), HexS(pa), 0, 0); });
        serpe.Bestia(B_SERPENTE, HexS(C(SERPE)), Hex(0xe8dca0), 2, 8, 256, 40);
        tarta.Mezzo(mezzi::TARTARUGA, { HexS(C(TARTARUGHE)) }, 2, 1.05f, 0.02f, 192, 52, 8);
        moscaG.Mezzo(mezzi::APE, { Hex(0xffc82a) }, 1, 1.0f, 0, 128, 40, 4);
        Libera(tCappello); tCappello = cose::Fotografa([&](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::STOFFA, 0.020f, 0.8f, 1.6f); p.Uovo(0, { 0, 0, 0 }, { 0.70f, 0.045f, 0.66f }, HexS(ca), 0.02f); p.Uovo(0, { 0, 0.10f, 0 }, { 0.36f, 0.28f, 0.34f }, HexS(ca), 0.05f); scu::Pelle& n = M.Nuova(scu::STOFFA, 0.018f, 0.6f, 0.5f); n.Cilindro(0, { 0, 0.11f, 0 }, 0.375f, 0.36f, 0.05f, 0.01f, Hex(0xc8342a), 0.01f); }, 0.8f, 20, 48, 128);
        const int MV[4] = { mezzi::FURGONE, mezzi::TRATTORE, mezzi::BICI, mezzi::CAMION };
        for (int k = 0; k < 4; k++) for (int v = 0; v < 2; v++) {
            float lungo = k == CAMION ? 300 : k == BICI ? 150 : k == TRATTORE ? 180 : 200; mezzi::Tinte t; t.corpo = HexS(C(k)); if (k == TRATTORE) t.ali = Hex(0xe8b82a); if (k == CAMION) t.ali = Hex(0x3a7ae8);
            Libera(tVei[k][v]);
            if (k == BICI) { if (v) { tVei[k][v] = Texture2D{}; continue; } t.ali = Hex(0xc8ccd4); Persona p; p.maglia = "#d8542a"; p.pantaloni = "#3a4a6a"; p.cappello = "coloniale"; p.coloreCappello = "#e8d8a0"; p.capelli = "#4a2a1a"; tVei[k][v] = Dipinto(320, 300, [&](K& c) { DipingiCiclista(c, p, 7, 0.1f, t); }); }
            else tVei[k][v] = mezzi::Quadro((int)lungo, 150, MV[k], t, v ? 180.0f : 0.0f, 42, 0.99f);
        }
        Libera(tTronco); tTronco = mezzi::Quadro(380, 96, mezzi::TRONCO, { HexS(C(TRONCO)) }, 0, 48, 0.99f);
        for (int k = 0; k < 3; k++) { Libera(tNinfea[k]); tNinfea[k] = mezzi::Quadro(112, 92, mezzi::NINFEA, { HexS(C(NINFEE)), k == 1 ? Hex(0xffe8f0) : Hex(0xffa0c8) }, 70.0f + 115 * k, 50, 0.99f); }
        Libera(tLuccioT); tLuccioT = mezzi::Quadro(150, 100, mezzi::LUCCIO, { HexS(C(LUCCIO)), Hex(0xe8c82a) }, 38, 30);
        Libera(tGirino); tGirino = mezzi::Quadro(100, 80, mezzi::GIRINO, { Hex(0x4a4a30) }, 40, 35);
        for (int k = 0; k < 2; k++) { Libera(tSiepe[k]); tSiepe[k] = mezzi::Quadro(180, 140, mezzi::CESPUGLIO, { k ? Hex(0x4a8a34) : Hex(0x3a7a30) }, 60.0f + 130 * k, 35, 0.99f); }
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        Caso r; r.Semina(seme * 7919 + (uint64_t)livello * 131 + 44);
        float vl = NumDi(Liv(), "velocita", 1.0f), tr = NumDi(Liv(), "traffico", 0.5f);
        corsie.assign(RIGHE, { -1, 0, 0, 0, 0 });
        for (int rr = 1; rr <= 5; rr++) {   // strada
            int tipo = rr == 1 ? TRATTORE : rr == 2 ? FURGONE : rr == 3 ? BICI : rr == 4 ? FURGONE : CAMION;
            float l = tipo == CAMION ? 300 : tipo == BICI ? 120 : tipo == TRATTORE ? 170 : 190;
            float v = (60 + rr * 22 + r.F(0, 30)) * vl * (rr % 2 ? -1 : 1);
            if (tipo == BICI) v *= 1.6f;
            corsie[rr] = { tipo, v, l, l + (2000 - 1400 * tr) * r.F(0.25f, 0.45f), r.F(0, 1000) };
        }
        for (int rr = 7; rr <= 11; rr++) {   // fiume
            int tipo = rr == 7 || rr == 10 ? TARTARUGHE : rr == 9 ? NINFEE : TRONCO;
            float l = tipo == TARTARUGHE ? (rr == 7 ? 3 : 2) * 96.0f : tipo == NINFEE ? 4 * 96.0f : (rr == 8 ? 260.0f : rr == 11 ? 380.0f : 300.0f);
            float v = (50 + (rr - 6) * 14 + r.F(0, 20)) * vl * (rr % 2 ? -1 : 1);
            corsie[rr] = { tipo, v, l, l + r.F(190, 340) + (1 - tr) * 80, r.F(0, 1000) };
        }
        for (bool& t : tane) t = false;
        mosca = -1; luccio = -1; tMosca = 4; tLuccio = 9; serpeX = 0; tempoCorsie = 0;
        Rinasci();
    }
    void Rinasci() override {
        rx = 960; riga = 0; salto = 0; rigaMax = 0; guardaVerso = 0;
        tVita = NumDi(Gen(), "tempo", 40);
    }
    void StatoExtra(json& j) const override { json t = json::array(); for (bool b : tane) t.push_back(b); j["tane"] = t; }
    void RipristinaExtra(const json& j) override { if (j.contains("tane")) for (int i = 0; i < 5 && i < (int)j["tane"].size(); i++) tane[i] = j["tane"][i].get<bool>(); }

    float TanaX(int i) const { return 192 + i * 384; }
    float Vel(int r) const { return corsie[r].vel * NumDi(Elem("nemici", corsie[r].tipo), "velocita", 100) / 100.0f; }
    // posizioni dei pezzi di una corsia al tempo t: chiama f(x0, x1, indice)
    template <class F> void Pezzi(int r, float t, F f) const {
        const Corsia& c = corsie[r];
        if (c.tipo < 0) return;
        float giro = std::ceil((1920 + 2 * c.lungo + 200) / c.passo) * c.passo;
        float off = std::fmod(c.fase + Vel(r) * t, giro); if (off < 0) off += giro;
        int n = (int)std::round(giro / c.passo);
        for (int i = 0; i < n; i++) { float x0 = std::fmod(off + i * c.passo, giro) - c.lungo - 100; f(x0, x0 + c.lungo, i); }
    }
    // la tartaruga i della corsia r e' sott'acqua al tempo t?
    int Tuffo(int r, int i, float t) const {
        if (corsie[r].tipo != TARTARUGHE) return 0;
        float q = NumDi(Liv(), "tuffi", 0.15f);
        if (Hash01((unsigned)(r * 31 + i * 7 + livello * 3)) > q) return 0;
        float u = std::fmod(t * 0.25f + Hash01((unsigned)(r * 5 + i)), 1.0f);
        return u < 0.55f ? 0 : u < 0.68f ? 1 : u < 0.88f ? 2 : 1;
    }
    // la rana in (x, r) al tempo t: 0 sicura, 1 investita, 2 in acqua; *trasc = velocita' del galleggiante
    int Stato(float x, int r, float t, float* trasc = nullptr, float marg = 0) const {
        if (trasc) *trasc = 0;
        if (x < 20 || x > 1900) return r >= 7 && r <= 11 ? 2 : 1;
        if (r >= 1 && r <= 5) { int s = 0; Pezzi(r, t, [&](float a, float b, int) { if (x > a + 14 - marg && x < b - 14 + marg) s = 1; }); return s; }
        if (r >= 7 && r <= 11) {
            int s = 2;
            Pezzi(r, t, [&](float a, float b, int i) { if (x > a + 8 + marg && x < b - 8 - marg && Tuffo(r, i, t) < 2 && Tuffo(r, i, t + marg * 0.02f) < 2) s = 0; });
            if (s == 0 && trasc) *trasc = Vel(r);
            return s;
        }
        if (r == 6 && NumDi(Liv(), "serpe", 0) > 0) { float sx = SerpeX(t); if (std::fabs(x - sx) < 110 + marg) return 1; }
        return 0;
    }
    float SerpeX(float t) const { float u = std::fmod(t * 0.07f, 2.0f); return u < 1 ? 100 + u * 1720 : 1820 - (u - 1) * 1720; }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        tempoCorsie += dt;
        float t = tempoCorsie;
        float ts = NumDi(Gen(), "tempoSalto", 0.14f);
        // mosca e luccio
        tMosca -= dt;
        if (tMosca <= 0) { tMosca = caso.F(4, 8); int k = caso.I(0, 4); mosca = (mosca < 0 && !tane[k]) ? k : -1; }
        if (NumDi(Liv(), "luccio", 0) > 0) { tLuccio -= dt; if (tLuccio <= 0) { tLuccio = caso.F(4, 7); int k = caso.I(0, 4); luccio = (luccio < 0 && !tane[k] && k != mosca) ? k : -1; } }
        // ---- salto ----
        if (salto > 0) {
            salto -= dt;
            if (salto <= 0) {
                salto = 0;
                if (riga > rigaMax) { rigaMax = riga; Punti(10, { rx, YRiga(riga) - 50 }, Hex(0xffffff), 18); }
                if (riga == 12) { Arriva(); return; }
            }
        } else {
            int dx = 0, dy = 0;
            if (p.suP) dy = 1; else if (p.giuP) dy = -1; else if (p.sxP) dx = -1; else if (p.dxP) dx = 1;
            if (p.clicP) { float mx = p.mouse.x - rx, my = YRiga(riga) - p.mouse.y; if (std::fabs(mx) > std::fabs(my)) dx = mx > 0 ? 1 : -1; else dy = my > 0 ? 1 : -1; }
            if (dx || dy) {
                int nr = Clamp(riga + dy, 0, 12);
                float nx = Clamp(rx + dx * CW, 40.0f, 1880.0f);
                if (nr != riga || nx != rx) {
                    sx0 = rx; sy0 = YRiga(riga); riga0 = riga; riga = nr; rx = nx; salto = ts; Suona("gu_salto");
                    guardaVerso = dy > 0 ? 0 : dy < 0 ? 2 : dx > 0 ? 1 : 3;
                }
            }
        }
        // ---- trascinato dal fiume ----
        if (salto <= 0) {
            float tr = 0;
            int s = Stato(rx, riga, t, &tr);
            if (riga >= 7 && riga <= 11 && s == 0) rx += tr * dt;
            s = Stato(rx, riga, t);
            if (s == 1) { Suona("gu_botto"); part.Esplosione({ rx, YRiga(riga) }, ColoreDi(Gen(), "pelle", Hex(0x5ac84a)), 16, 240, 6, 0.6f); Perdi(); return; }
            if (s == 2) { Suona("gu_splash"); part.Esplosione({ rx, YRiga(riga) }, Hex(0xd8f0ff), 24, 260, 6, 0.7f); Perdi(); return; }
        }
        // ---- tempo ----
        tVita -= dt;
        if (tVita < 6 && ((int)(tVita * 4)) != ((int)((tVita + dt) * 4))) Suona("gu_tempo");
        if (tVita <= 0) { Scritta2("TEMPO SCADUTO!", { 960, 500 }, Hex(0xff8a5a), 44, 1.0f); Perdi(); return; }
        if (((int)(t * 0.2f)) != ((int)((t - dt) * 0.2f)) && caso.P(0.3f)) Suona("gu_clacson");
        regista.Osserva(dt, rx / 1920, YRiga(riga) / 1080, false);
    }
    void Arriva() {
        int k = -1;
        for (int i = 0; i < 5; i++) if (std::fabs(rx - TanaX(i)) < 64) k = i;
        if (k < 0 || tane[k]) { Suona("gu_botto"); Scritta2(k < 0 ? "CONTRO LA SIEPE!" : "TANA GIA' PIENA!", { rx, YRiga(12) + 60 }, Hex(0xff8a5a), 30, 0.8f); Perdi(); return; }
        if (k == luccio) { Suona("gu_botto"); Scritta2("IL LUCCIO!", { rx, YRiga(12) + 60 }, Hex(0xff8a5a), 34, 0.8f); Perdi(); return; }
        tane[k] = true; Suona("gu_tana");
        int pt = IntDi(Gen(), "puntiTana", 50) + (int)tVita * 10;
        if (k == mosca) { pt += 200; mosca = -1; Suona("gu_mosca"); Scritta2("MOSCA D'ORO!", { rx, YRiga(12) + 70 }, Hex(0xffd23a), 32, 0.8f); }
        Punti(pt, { rx, YRiga(12) + 40 }, Hex(0xffe066), 28);
        regista.Bersaglio();
        bool tutte = true; for (bool b : tane) tutte = tutte && b;
        if (tutte) { Completa(); return; }
        rx = 960; riga = 0; rigaMax = 0; tVita = NumDi(Gen(), "tempo", 40);
    }

    // ---------------- pilota ----------------
    // prova le mosse e guarda dove sara' la rana nei prossimi istanti
    float Valuta(float x, int r, float t, int prof) const {
        float tr = 0;
        if (Stato(x, r, t, &tr, 26)) return -1000;
        if (r == 12) { int k = -1; for (int i = 0; i < 5; i++) if (std::fabs(x - TanaX(i)) < 50) k = i; return (k >= 0 && !tane[k] && k != luccio) ? 1000 : -1000; }
        float base = r * 40.0f - std::fabs(x - 960) * 0.01f;
        if (r >= 9) { float best = 1e9f; for (int i = 0; i < 5; i++) if (!tane[i] && i != luccio) best = std::min(best, std::fabs(x - TanaX(i))); base -= best * (r >= 11 ? 0.12f : 0.04f); }
        if (r >= 7 && (x < 140 || x > 1780)) base -= 60;
        if (prof == 0) { const float fermo = 0.12f; return Stato(x + tr * fermo, r, t + fermo, nullptr, 26) ? -500 : base; }
        float m = -1e9f;
        for (int k = 0; k < 5; k++) m = std::max(m, Figlio(x, r, t, tr, k, prof - 1));
        return std::max(m, -900.0f) * 0.98f + base * 0.02f;
    }
    // la mossa k (0 su, 1 fermo, 2 giu', 3 destra, 4 sinistra) partendo da (x, r) al tempo t
    float Figlio(float x, int r, float t, float tr, int k, int prof) const {
        const int dxs[5] = { 0, 0, 0, 1, -1 }, dys[5] = { 1, 0, -1, 0, 0 };
        float ts = NumDi(Gen(), "tempoSalto", 0.14f) + 2.0f / 60;
        if (k == 1) { const float fermo = 0.12f; return Valuta(x + tr * fermo, r, t + fermo, prof); }
        int nr = Clamp(r + dys[k], 0, 12); float nx = Clamp(x + dxs[k] * CW, 40.0f, 1880.0f);
        if (nr == r && nx == x) return -1000;
        // durante il salto la rana non viene trascinata: deve essere viva all'arrivo
        return Valuta(nx, nr, t + ts, prof);
    }
    Pad Pilota() override {
        Pad p;
        if (salto > 0) return p;
        float t = tempoCorsie;
        float tr = 0; Stato(rx, riga, t, &tr);
        float best = -1e9f; int bk = 1;
        for (int k = 0; k < 5; k++) { float v = Figlio(rx, riga, t, tr, k, 3) + (k == 1 ? 0.5f : 0); if (v > best) { best = v; bk = k; } }
        if (bk == 0) p.suP = p.su = true; else if (bk == 2) p.giuP = p.giu = true; else if (bk == 3) p.dxP = p.dx = true; else if (bk == 4) p.sxP = p.sx = true;
        return p;
    }

    // ---------------- disegno ----------------
    void Scena() override {
        PreparaGrafica();
        float t = tempoCorsie;
        Color prato = ColoreDi(Liv(), "prato", Hex(0x7ac84a)), acqua = ColoreDi(Liv(), "acqua", Hex(0x3a8ad8));
        if (!SfondoProprio()) {
            Suolo(materia::PRATO, prato, 0, 0, 0.8f, 5, 1);
            // fiume
            float yf0 = YRiga(11) - RH / 2, yf1 = YRiga(7) + RH / 2;
            FiumeAlto((yf0 + yf1) / 2, (yf1 - yf0) / 2 + 4, 0, t, acqua, Hex(0x9a7a50), 3);
            // strada: ciglio di ghiaia, asfalto, righe
            float ys0 = YRiga(5) - RH / 2, ys1 = YRiga(1) + RH / 2;
            materia::Ombra({ 0, ys0 - 12, 1920, ys1 - ys0 + 24 }, 0.30f, 14);
            materia::Lastra(materia::TERRA, { 0, ys0 - 12, 1920, ys1 - ys0 + 24 }, Hex(0xb0a080), { 0, 0 }, 0.6f, 0);
            materia::Lastra(materia::ASFALTO, { 0, ys0, 1920, ys1 - ys0 }, Hex(0x74747c), { 0, 0 }, 0.9f, 3);
            for (int rr = 1; rr < 5; rr++) { float y = YRiga(rr) - RH / 2; for (float x = 20; x < 1920; x += 120) DrawRectangle((int)x, (int)y - 3, 64, 6, Hex(0xe8e4d0, 170)); }
            DrawRectangle(0, (int)ys0 + 5, 1920, 5, Hex(0xf0ecdc, 190)); DrawRectangle(0, (int)ys1 - 10, 1920, 5, Hex(0xf0ecdc, 190));
        }
        float yt = YRiga(12);
        for (int i = 0; i < 5; i++) {   // le tane: pozze fra i cespugli
            float x = TanaX(i);
            DrawEllipse((int)x, (int)yt + 4, 74, 36, Mescola(Hex(0x7a5e3a), BLACK, 0.25f)); DrawEllipse((int)x, (int)yt + 6, 66, 30, Mescola(acqua, BLACK, 0.45f)); DrawEllipse((int)x, (int)yt + 9, 62, 25, Mescola(acqua, WHITE, 0.08f));
            for (int k = 0; k < 2; k++) { float u = std::fmod(t * 0.35f + i * 0.3f + k * 0.5f, 1.0f); DrawEllipseLines((int)x, (int)yt + 9, 56 * u, 22 * u, ConAlfa(WHITE, 0.45f * (1 - u))); }
        }
        if (!SfondoProprio()) for (int k = 0; k < 27; k++) { float x = k * 74.0f; bool tana = false; for (int i = 0; i < 5; i++) tana = tana || std::fabs(x - TanaX(i)) < 104; if (!tana) { OmbraATerra(x + 6, yt + 30, 80, 24, 0.5f); arcade::Sprite(tSiepe[k % 2], x, yt - 6 + 5 * std::sin(k * 2.1f), 0.86f); } }
        for (int i = 0; i < 5; i++) {
            float x = TanaX(i);
            if (tane[i]) arcade::Sprite(tGirino, x, yt + 2 + std::sin(tempo * 2.4f + i) * 2, 0.95f, std::sin(tempo * 1.7f + i) * 6);
            else if (i == mosca) { Bagliore(x, yt - 10, 40, Hex(0xffd23a, 90)); OmbraATerra(x, yt + 14, 22, 8, 0.5f); moscaG.Disegna(x + std::sin(tempo * 3) * 9, yt - 12 + std::sin(tempo * 7) * 5, moscaG.Lato(84), 0, tempo * 34); }
            else if (i == luccio) arcade::Sprite(tLuccioT, x, yt - 4 + std::sin(tempo * 3) * 4, 0.95f, -6 + std::sin(tempo * 2) * 5);
        }
        // corsie, dalla piu' lontana
        for (int r = 11; r >= 1; r--) {
            const Corsia& c = corsie[r];
            if (r == 6 && NumDi(Liv(), "serpe", 0) > 0) { float sx = SerpeX(t); bool va = std::fmod(t * 0.07f, 2.0f) < 1; OmbraATerra(sx, YRiga(6) + 12, 105, 22, 0.55f); serpe.Disegna(sx, YRiga(6) + 12, serpe.Lato(270), va ? 0 : PI_F, std::fmod(tempo * 9, 6.0f)); }
            if (c.tipo < 0) continue;
            float y = YRiga(r);
            bool destra = Vel(r) > 0;
            Pezzi(r, t, [&](float a, float b, int i) {
                if (b < -60 || a > 1980) return;
                float m = (a + b) / 2;
                if (DisegnaGrafica(Elem("nemici", c.tipo), { m, y }, RH * 0.9f, "corsa", tempo, !destra)) return;
                auto Scia = [&](float x, float larga) { float d = destra ? -1.0f : 1.0f; for (int k = 0; k < 3; k++) { float u = std::fmod(t * 0.9f + k / 3.0f + i * 0.17f, 1.0f); DrawLineEx({ x + d * (larga + 10 + 40 * u), y - 20 - 8 * u }, { x + d * (larga + 34 + 40 * u), y - 24 - 9 * u }, 3, ConAlfa(WHITE, 0.4f * (1 - u))); DrawLineEx({ x + d * (larga + 10 + 40 * u), y + 22 + 8 * u }, { x + d * (larga + 34 + 40 * u), y + 26 + 9 * u }, 3, ConAlfa(WHITE, 0.4f * (1 - u))); } };
                switch (c.tipo) {
                case TRONCO: { float g = std::sin(tempo * 1.6f + i) * 2; OmbraATerra(m + 6, y + 14, (b - a) * 0.5f, 34, 0.55f); DrawTexturePro(tTronco, { 0, 0, (float)tTronco.width, (float)tTronco.height }, { a - 4, y - 42 + g, b - a + 8, 84 }, { 0, 0 }, 0, WHITE); Scia(m, (b - a) / 2 - 10); break; }
                case TARTARUGHE: { int tu = Tuffo(r, i, t); for (float x = a + 48; x < b; x += 96) {
                        float u = std::fmod(t * 0.8f + x * 0.001f + i * 0.3f, 1.0f); DrawEllipseLines((int)x, (int)y + 6, 34 + 26 * u, 18 + 13 * u, ConAlfa(WHITE, (tu ? 0.6f : 0.3f) * (1 - u)));
                        if (tu < 2) { if (!tu) OmbraATerra(x + 4, y + 14, 46, 24, 0.5f); tarta.Disegna(x, y + (tu ? 8 : 2) + std::sin(tempo * 2.2f + x * 0.01f) * 2, tarta.Lato(116), destra ? 0 : PI_F, tempo * 7 + i, tu ? ConAlfa(Mescola(WHITE, acqua, 0.45f), 0.55f) : WHITE); }
                        else tarta.Disegna(x, y + 14, tarta.Lato(100), destra ? 0 : PI_F, tempo * 7 + i, ConAlfa(Mescola(acqua, BLACK, 0.6f), 0.35f)); } break; }
                case NINFEE: for (float x = a + 48; x < b; x += 96) { int q = ((int)((x - a) / 96) + i) % 3; OmbraATerra(x + 3, y + 10, 46, 26, 0.45f); arcade::Sprite(tNinfea[q], x, y + std::sin(tempo * 1.8f + q * 2 + i) * 2, 0.98f, std::sin(tempo * 0.9f + q + i) * 4); } break;
                case BICI: { float s = 0.46f, g = std::fabs(std::sin(tempo * 12 + i)) * 2; OmbraATerra(m, y + 24, 60, 12, 0.6f); arcade::Sprite(tVei[BICI][0], m, y - 36 - g, s, 0, WHITE, !destra); break; }
                default: { float g = std::sin(tempo * 38 + i) * 0.8f; OmbraATerra(m + 5, y + 14, c.lungo * 0.54f, 38, 0.75f); arcade::Sprite(tVei[c.tipo][destra ? 0 : 1], m, y - 10 + g, 1); if (((int)(tempo * 3 + i)) % 2) Sbuffo(m + (destra ? -1 : 1) * (c.lungo / 2 + 12 + std::fmod(tempo * 40, 20.0f)), y + 14, 9 + std::fmod(tempo * 14, 7.0f), Hex(0xd0d0d0, 70)); }
                }
            });
        }
        // Lino
        if (!InMorte()) {
            float x = rx, y = YRiga(riga), alto = 0;
            if (salto > 0) { float ts = NumDi(Gen(), "tempoSalto", 0.14f), u = 1 - salto / ts; x = sx0 + (rx - sx0) * u; y = sy0 + (YRiga(riga) - sy0) * u; alto = std::sin(u * PI_F) * 26; }
            float ang = guardaVerso == 0 ? -PI_F / 2 : guardaVerso == 1 ? 0.0f : guardaVerso == 2 ? PI_F / 2 : PI_F; if (InFesta()) ang = std::floor(tempo * 5) * PI_F / 2;
            OmbraATerra(x + 3 + alto * 0.3f, y + 14 + alto * 0.2f, 38 - alto * 0.3f, 18 - alto * 0.2f, 0.7f);
            if (!EroeProprio({ x, y - alto }, RH, InFesta() ? "festa" : salto > 0 ? "salto" : "fermo")) {
                float u = rana.Lato(124); rana.Disegna(x, y + 14 - alto, u, ang, salto > 0 ? 2.0f : 3.0f);
                arcade::Sprite(tCappello, x + std::cos(ang) * 13, y - 24 - alto + std::sin(ang) * 8, 0.27f, std::cos(ang) * 8);
            }
        }
    }
    void HudExtra() override {
        Scritta("TEMPO", 430, 24, 22, Hex(0xa8f0a0), -1);
        float f = Clamp(tVita / std::max(1.0f, NumDi(Gen(), "tempo", 40)), 0.0f, 1.0f);
        DrawRectangleRounded({ 430, 50, 240, 20 }, 0.5f, 6, Hex(0x1a2a1a));
        DrawRectangleRounded({ 430, 50, 240 * f, 20 }, 0.5f, 6, f < 0.2f ? Hex(0xff5a3a) : Hex(0x8ad84a));
        Scritta("GIRINI A CASA", 1260, 24, 22, Hex(0xffe066), -1);
        for (int i = 0; i < 5; i++) DrawCircleV({ 1270.0f + i * 34, 60 }, 12, tane[i] ? Hex(0x5ac84a) : Hex(0x3a3a4a));
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tRanaV, x, y - 4 * s, 0.24f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaGuado() { return std::unique_ptr<GiocoArcade>(new Guado()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaGuado() { return sala::CreaGuado(); }
}  // namespace arcade
