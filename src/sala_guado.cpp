// IL GRANDE GUADO DI RANOCCHIO LINO - attraversa la strada e poi il fiume (genere della "rana che attraversa", 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// Ranocchio Lino deve riportare a casa i suoi cinque girini: dal prato di sotto attraversa la Strada dei Carretti
// (furgoncini, trattori, biciclette, camion del latte), si riposa sull'argine e poi salta sul fiume da un tronco
// all'altro, sulle tartarughe (che ogni tanto vanno sott'acqua) e sulle file di ninfee. In alto ci sono le cinque
// tane: in ognuna va portato un girino. Una mosca d'oro in una tana vale di piu'; la serpe passeggia sull'argine e
// il luccio a volte aspetta dentro una tana. Il tempo per ogni salto verso casa e' contato.
#include "sala_spazio.h"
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
    Texture2D tRana[3]{}, tVei[4]{}, tTronco{}, tTarta[3]{}, tNinfea{}, tSerpe[2]{}, tLuccioT{}, tGirino{}, tMoscaT{};
    std::string firma;

    // ---------------- grafica ----------------
    void PreparaGrafica() override {
        std::string pe = Esa(ColoreDi(Gen(), "pelle", Hex(0x5ac84a))), pa = Esa(ColoreDi(Gen(), "pancia", Hex(0xf0f0a0))), ca = Esa(ColoreDi(Gen(), "cappello", Hex(0xe8a02a)));
        std::string f = pe + pa + ca;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xe84a3a)));
        if (f == firma && tMoscaT.id) return;
        firma = f;
        auto C = [&](int k) { return Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xe84a3a))); };
        for (int a = 0; a < 3; a++) {   // vista dall'alto, muso in su: 0 seduta, 1 in salto, 2 festa
            Libera(tRana[a]); tRana[a] = Dipinto(160, 160, [&](K& c) {
                float g = a == 1 ? 1.0f : 0.0f;
                // zampe dietro (allungate in salto)
                Arto(c, 56, 110, 30 - 6 * g, 130 + 20 * g, 14, sh(pe, -0.15f)); Arto(c, 104, 110, 130 + 6 * g, 130 + 20 * g, 14, sh(pe, -0.15f));
                Ovale(c, 26 - 6 * g, 136 + 20 * g, 14, 9, sh(pe, -0.25f)); Ovale(c, 134 + 6 * g, 136 + 20 * g, 14, 9, sh(pe, -0.25f));
                Arto(c, 56, 70, 34, 52 - 10 * g, 11, pe); Arto(c, 104, 70, 126, 52 - 10 * g, 11, pe);
                Ovale(c, 80, 88, 40, 46, pe);
                Ovale(c, 80, 96, 24, 28, pa, 0, false);
                for (int i = 0; i < 4; i++) Tondo(c, 62 + (i % 2) * 34.0f, 78 + (i / 2) * 26.0f, 5, sh(pe, -0.25f), false);
                Tondo(c, 62, 50, 16, pe); Tondo(c, 98, 50, 16, pe);
                Occhi(c, 80, 48, 36, 11, 0, -0.6f, "#3a2a1a", 0);
                Ovale(c, 80, 32, 22, 10, ca); Rett(c, 70, 18, 20, 16, 6, ca);   // cappellino da pescatore
                if (a == 2) Bocca(c, 80, 70, 24, 0);
                Lucido(c, 66, 74, 10, 6);
            });
        }
        for (int k = 0; k < 4; k++) {
            float lungo = k == CAMION ? 300 : k == BICI ? 120 : k == TRATTORE ? 170 : 190;
            Libera(tVei[k]); tVei[k] = Dipinto((int)lungo + 20, 96, [&](K& c) {   // visti dall'alto, muso a destra
                std::string b = C(k);
                float L = lungo;
                if (k == BICI) {
                    Ovale(c, 26, 48, 18, 6, "#2a2a2a"); Ovale(c, L - 10, 48, 18, 6, "#2a2a2a");
                    Linea(c, 26, 48, L - 10, 48, 6, b); Linea(c, L - 20, 30, L - 20, 66, 5, "#3a3a3a");
                    Tondo(c, 66, 48, 20, "#f5c49c"); Ovale(c, 66, 48, 22, 16, b); Tondo(c, 72, 48, 12, "#5a3010");
                    return;
                }
                for (float x : { 34.0f, L - 30 }) { Rett(c, x - 16, 6, 32, 14, 5, "#2a2a2a"); Rett(c, x - 16, 76, 32, 14, 5, "#2a2a2a"); }
                if (k == CAMION) { Rett(c, 10, 14, L - 80, 68, 10, b); for (int i = 0; i < 4; i++) Tondo(c, 50 + i * 50.0f, 48, 14, "#d8e8f8", false); Rett(c, L - 70, 18, 62, 60, 14, "#3a7ae8"); Rett(c, L - 40, 24, 24, 48, 6, "#bfe8ff"); }
                else if (k == TRATTORE) { Rett(c, 20, 0, 60, 96, 10, "#2a2a2a"); Rett(c, 30, 20, L - 50, 56, 12, b); Rett(c, 40, 26, 50, 44, 8, sh(b, -0.2f)); Rett(c, L - 40, 30, 30, 36, 6, sh(b, 0.2f)); Tondo(c, L - 50, 30, 7, "#3a3a3a"); }
                else { Rett(c, 10, 12, L - 10, 72, 20, b); Rett(c, L - 70, 20, 40, 56, 10, "#bfe8ff"); Rett(c, 30, 20, 60, 56, 10, sh(b, 0.2f)); Tondo(c, L - 6, 22, 6, "#ffe04a", false); Tondo(c, L - 6, 74, 6, "#ffe04a", false); }
                Lucido(c, 40, 24, 30, 6, 0);
            });
        }
        Libera(tTronco); tTronco = Dipinto(256, 80, [&](K& c) {
            std::string b = C(TRONCO);
            Rett(c, 4, 8, 248, 64, 30, b);
            for (int i = 0; i < 6; i++) Linea(c, 30 + i * 36.0f, 20, 50 + i * 36.0f, 20, 3, sh(b, -0.3f));
            Ovale(c, 238, 40, 14, 30, sh(b, 0.3f)); Ovale(c, 238, 40, 8, 18, sh(b, 0.1f), 0, false);
            Lucido(c, 80, 22, 60, 6, 0);
        });
        for (int a = 0; a < 3; a++) {   // 0 a galla, 1 mezzo sotto, 2 sotto
            Libera(tTarta[a]); tTarta[a] = Dipinto(96, 96, [&](K& c) {
                std::string b = C(TARTARUGHE);
                if (a == 2) { for (int i = 0; i < 3; i++) { c.beginPath(); c.arc(48, 48, 14 + i * 12.0f, 0, 2 * PI_F); c.strokeStyle(V("rgba(255,255,255,0.4)")); c.lineWidth(3); c.stroke(); } return; }
                std::string al = a == 1 ? "0.55" : "1";
                Ovale(c, 82, 48, 12, 10, "#a8c87a"); Tondo(c, 86, 44, 3, "#1a1a1a", false);
                for (int i = 0; i < 4; i++) Ovale(c, 30 + (i / 2) * 36.0f, 20 + (i % 2) * 56.0f, 10, 8, "#a8c87a");
                Ovale(c, 46, 48, 34, 30, a == 1 ? sh(b, 0.35f) : b);
                for (int i = 0; i < 3; i++) Tondo(c, 32 + i * 14.0f, 48, 8, sh(b, -0.2f), false);
                Lucido(c, 36, 32, 12, 6);
            });
        }
        Libera(tNinfea); tNinfea = Dipinto(96, 96, [&](K& c) {
            std::string b = C(NINFEE);
            c.beginPath(); c.moveTo(48, 48); c.arc(48, 48, 42, 0.3f, 2 * PI_F - 0.1f); c.closePath(); c.fillStyle(V(b)); c.fill(); c.strokeStyle(V(OL)); c.lineWidth(4); c.stroke();
            for (int i = 0; i < 5; i++) Linea(c, 48, 48, 48 + std::cos(i * 1.2f + 0.8f) * 34, 48 + std::sin(i * 1.2f + 0.8f) * 34, 2, sh(b, -0.25f));
            Tondo(c, 34, 36, 8, "#ffb0d0", false);
        });
        for (int fr = 0; fr < 2; fr++) {
            Libera(tSerpe[fr]); tSerpe[fr] = Dipinto(256, 64, [&](K& c) {
                std::string b = C(SERPE);
                c.beginPath(); for (int i = 0; i <= 20; i++) { float x = 20 + i * 10.0f, y = 32 + std::sin(i * 0.7f + fr * 1.5f) * 12; if (i == 0) c.moveTo(x, y); else c.lineTo(x, y); }
                c.strokeStyle(V(OL)); c.lineWidth(20); c.stroke(); c.strokeStyle(V(b)); c.lineWidth(13); c.stroke();
                Ovale(c, 226, 32 + std::sin(20 * 0.7f + fr * 1.5f) * 12, 20, 14, b); Tondo(c, 232, 26 + std::sin(20 * 0.7f + fr * 1.5f) * 12, 4, "#1a1a1a", false);
                Linea(c, 244, 32, 256, 30 + fr * 6, 2, "#d8342a");
            });
        }
        Libera(tLuccioT); tLuccioT = Dipinto(128, 96, [&](K& c) {
            std::string b = C(LUCCIO);
            Ovale(c, 64, 50, 50, 34, b); Poli(c, { 64, 70, 40, 88, 88, 88 }, "#d8342a");
            for (int i = 0; i < 7; i++) Poli(c, { 30 + i * 10.0f, 66, 35 + i * 10.0f, 76, 40 + i * 10.0f, 66 }, "#ffffff", false);
            Occhi(c, 64, 36, 40, 10, 0, 0.4f, "#e8c82a");
            Sopracciglia(c, 64, 22, 40, 16, 0.5f, "#2a2a2a");
        });
        Libera(tGirino); tGirino = Dipinto(96, 96, [&](K& c) { Curva(c, 48, 52, 30, 76, 54, 90, 8, "#3a3a2a"); Tondo(c, 48, 42, 20, "#3a4a2a"); Occhi(c, 48, 38, 16, 6, 0, 0.3f, "#2a2a2a"); Bocca(c, 48, 50, 10, 0); });
        Libera(tMoscaT); tMoscaT = Dipinto(64, 64, [&](K& c) { Ovale(c, 20, 26, 14, 8, "rgba(255,255,255,0.7)"); Ovale(c, 44, 26, 14, 8, "rgba(255,255,255,0.7)"); Ovale(c, 32, 36, 10, 14, "#ffd23a"); Tondo(c, 32, 22, 8, "#3a3a2a"); });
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
            DrawRectangle(0, HUD, 1920, 1080 - HUD, prato);
            // fiume
            float yf0 = YRiga(11) - RH / 2, yf1 = YRiga(7) + RH / 2;
            DrawRectangleGradientV(0, (int)yf0, 1920, (int)(yf1 - yf0), Mescola(acqua, WHITE, 0.1f), Mescola(acqua, BLACK, 0.15f));
            for (int k = 0; k < 60; k++) { float x = std::fmod(k * 137.0f + t * (k % 2 ? 30 : -30) + 4000, 1920.0f), y = yf0 + 10 + Hash01((unsigned)k) * (yf1 - yf0 - 20); DrawLineEx({ x, y }, { x + 30, y }, 3, ConAlfa(WHITE, 0.25f)); }
            // strada
            float ys0 = YRiga(5) - RH / 2, ys1 = YRiga(1) + RH / 2;
            DrawRectangle(0, (int)ys0, 1920, (int)(ys1 - ys0), Hex(0x4a4a52));
            for (int rr = 1; rr < 5; rr++) { float y = YRiga(rr) - RH / 2; for (float x = 0; x < 1920; x += 120) DrawRectangle((int)x, (int)y - 3, 60, 6, Hex(0xf0f0e0)); }
            DrawRectangle(0, (int)ys0 - 6, 1920, 6, Hex(0xd8d0b0)); DrawRectangle(0, (int)ys1, 1920, 6, Hex(0xd8d0b0));
            // argine e prati
            for (int rr : { 0, 6 }) { float y = YRiga(rr); for (int k = 0; k < 40; k++) { float x = k * 48.0f + (rr ? 20 : 0); DrawCircleV({ x, y + 20 * std::sin(k * 1.3f) }, 4, ConAlfa(k % 3 ? Hex(0xffffff) : Hex(0xffe04a), 0.7f)); } }
            // la siepe con le tane in alto
            float yt = YRiga(12);
            DrawRectangle(0, (int)(yt - RH / 2), 1920, (int)RH, Mescola(prato, BLACK, 0.35f));
            for (int k = 0; k < 48; k++) DrawCircleV({ k * 42.0f, yt - 20 + (k % 2) * 14.0f }, 24, Mescola(prato, BLACK, 0.2f + 0.1f * (k % 2)));
        }
        float yt = YRiga(12);
        for (int i = 0; i < 5; i++) {
            float x = TanaX(i);
            DrawEllipse((int)x, (int)yt, 62, 34, Mescola(acqua, BLACK, 0.3f));
            DrawEllipse((int)x, (int)yt, 54, 28, acqua);
            if (tane[i]) arcade::Sprite(tGirino, x, yt, 0.7f);
            else if (i == mosca) { arcade::Sprite(tMoscaT, x, yt + std::sin(tempo * 6) * 4, 0.9f); Bagliore(x, yt, 30, Hex(0xffd23a, 100)); }
            else if (i == luccio) arcade::Sprite(tLuccioT, x, yt + 6, 0.7f);
        }
        // corsie
        for (int r = 1; r < 12; r++) {
            const Corsia& c = corsie[r];
            if (c.tipo < 0) continue;
            float y = YRiga(r);
            bool destra = Vel(r) > 0;
            Pezzi(r, t, [&](float a, float b, int i) {
                if (b < -60 || a > 1980) return;
                float m = (a + b) / 2;
                if (DisegnaGrafica(Elem("nemici", c.tipo), { m, y }, RH * 0.9f, "corsa", tempo, !destra)) return;
                switch (c.tipo) {
                case TRONCO: DrawTexturePro(tTronco, { 0, 0, (float)tTronco.width, (float)tTronco.height }, { a, y - 32, b - a, 64 }, { 0, 0 }, 0, WHITE); break;
                case TARTARUGHE: { int tu = Tuffo(r, i, t); for (float x = a + 48; x < b; x += 96) arcade::Sprite(tTarta[tu], x, y, 0.8f, destra ? 0 : 180); break; }
                case NINFEE: for (float x = a + 48; x < b; x += 96) arcade::Sprite(tNinfea, x, y + std::sin(tempo * 2 + x) * 3, 0.85f, x * 3); break;
                default: arcade::Sprite(tVei[c.tipo], m, y, 0.8f, destra ? 0 : 180);
                }
            });
        }
        if (NumDi(Liv(), "serpe", 0) > 0) { float sx = SerpeX(t); bool va = std::fmod(t * 0.07f, 2.0f) < 1; arcade::Sprite(tSerpe[((int)(tempo * 6)) % 2], sx, YRiga(6), 0.8f, va ? 0 : 180); }
        // Lino
        if (!InMorte()) {
            float x = rx, y = YRiga(riga), alto = 0;
            if (salto > 0) { float ts = NumDi(Gen(), "tempoSalto", 0.14f), u = 1 - salto / ts; x = sx0 + (rx - sx0) * u; y = sy0 + (YRiga(riga) - sy0) * u; alto = std::sin(u * PI_F) * 26; }
            DrawEllipse((int)x, (int)y + 16, 30, 10, ConAlfa(BLACK, 0.25f));
            if (!EroeProprio({ x, y - alto }, RH, InFesta() ? "festa" : salto > 0 ? "salto" : "fermo"))
                arcade::Sprite(tRana[InFesta() ? 2 : salto > 0 ? 1 : 0], x, y - alto, 0.55f, guardaVerso * 90.0f);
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
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tRana[0], x, y, 0.2f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaGuado() { return std::unique_ptr<GiocoArcade>(new Guado()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaGuado() { return sala::CreaGuado(); }
}  // namespace arcade
