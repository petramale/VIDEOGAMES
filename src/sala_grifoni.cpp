// LA GIOSTRA DEI GRIFONI - cavalieri volanti sopra il lago di fuoco (genere delle giostre in volo, 1982).
// Gioco originale di Mario Petramale - Elvantis.
//
// Dama Ginevra cavalca Ventoso, un grifone dorato. Batti le ali per salire, sterza a destra e sinistra: lo
// schermo si avvolge ai lati. Quando due cavalieri si scontrano vince chi sta piu' in alto con la lancia. Il
// cavaliere battuto lascia un uovo: prendilo prima che si schiuda, o ne uscira' un cavaliere piu' forte. In
// basso c'e' il lago di fuoco con la Mano del Lago; se la sfida dura troppo arriva il Falco di Fuoco, che si
// batte solo colpendolo dritto sul becco.
#include "sala_guerra.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace sala {
namespace {
using namespace arte;

enum { PREDONE, CACCIATORE, SIGNORE, FALCO, MANO, NTIPI };
const char* NOMI_N[NTIPI] = { "Predone (lento)", "Cacciatore", "Signore dell'Ombra (veloce)", "Falco di Fuoco", "Mano del Lago" };
const char* COL_N[NTIPI] = { "#d84a3a", "#9aa0b0", "#3a6ad8", "#ff7a2a", "#c8541a" };
const int PUNTI_N[NTIPI] = { 500, 750, 1500, 1000, 0 };
constexpr float LAGO = 1000;   // da qui in giu' c'e' il lago di fuoco

struct Piatta { float x, y, w; };
struct Cav { int tipo; float x, y, vx, vy, t, tBatti, ali, pensa; bool aTerra, vivo, destra; int stato; float tx, ty; };   // stato 0 nasce, 1 vola
struct Uovo { float x, y, vy, t; int tipo; bool aTerra; int fase; float px; };   // fase 0 uovo, 1 cavaliere a piedi
struct Falco { float x, y, vx, t; bool vivo; };

class Grifoni : public Sala {
public:
    const char* Nome() const override { return "grifoni"; }
    std::string Titolo() const override { return "La Giostra dei Grifoni"; }
    std::string NomeEroe() const override { return "Ginevra"; }
    const char* Missione() const override { return "Batti i cavalieri dei corvi colpendoli dall'alto e raccogli le uova!"; }
    std::vector<std::string> Aiuto() const override {
        return { "Spazio / Su / pulsante: batti le ali (premi piu' volte per salire)",
                 "Sinistra e destra: vola da una parte all'altra (lo schermo si avvolge ai lati)",
                 "Nello scontro vince chi sta piu' in alto. Prendi le uova prima che si schiudano",
                 "Attenta al lago di fuoco e alla sua Mano! Il Falco di Fuoco si batte solo sul becco" };
    }
    json GeneralePredefinito() const override {
        return { { "grifone", "#e8b84a" }, { "ali", "#f8e8b0" }, { "armatura", "#d8dce8" }, { "mantello", "#2a8ae8" }, { "forzaAli", 330 }, { "gravita", 760 }, { "puntiUovo", 250 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("grifone", "Colore del grifone"), Cn("ali", "Colore delle ali"), Cn("armatura", "Armatura di Ginevra"), Cn("mantello", "Mantello"),
                             N("forzaAli", "Spinta di un colpo d'ali", 100, 800, 10), N("gravita", "Gravita'", 200, 2000, 10), N("puntiUovo", "Punti per il primo uovo", 0, 5000, 50) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* nomi[10] = { "La prima giostra", "I corvi grigi", "Il ponte che brucia", "La notte dei falchi", "Uova d'oro", "I Signori dell'Ombra",
                                 "Il lago si sveglia", "La grande giostra", "Senza ponte", "La sfida del re" };
        for (int k = 0; k < 10; k++)
            a.push_back({ { "nome", nomi[k] }, { "predoni", std::max(0, 4 - k / 2) }, { "cacciatori", std::min(4, 1 + k / 2) }, { "signori", k >= 3 ? std::min(4, (k - 1) / 2) : 0 },
                          { "schema", k % 3 }, { "mano", k >= 2 }, { "tempoFalco", std::max(35, 70 - 4 * k) }, { "schiusa", std::max(4.0, 8.0 - 0.4 * k) },
                          { "velocita", 1.0 + 0.06 * k }, { "lago", k % 2 ? "#e8541a" : "#f07a1a" }, { "cielo", k >= 5 ? "#120a24" : "#1a1438" }, { "bonus", 1500 + 500 * k } });
        return a;
    }
    json CampiLivello() const override {
        return json::array({ N("predoni", "Predoni", 0, 12, 1), N("cacciatori", "Cacciatori", 0, 12, 1), N("signori", "Signori dell'Ombra", 0, 12, 1),
                             N("schema", "Disposizione delle rocce (0..2)", 0, 2, 1), N("mano", "Mano del Lago (0/1)", 0, 1, 1), N("tempoFalco", "Secondi prima del Falco", 10, 600, 5),
                             N("schiusa", "Secondi prima che un uovo si schiuda", 1, 30, 0.5, "%.1f"), N("velocita", "Velocita' dei nemici (x)", 0.3, 3, 0.05, "%.2f"),
                             Cn("lago", "Colore del lago"), Cn("cielo", "Colore del cielo") });
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("nemici", "Nemici", true, "I cavalieri dei corvi, il Falco di Fuoco e la Mano del Lago.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"), N("velocita", "Velocita' (%)", 30, 250, 5), N("punti", "Punti", 0, 10000, 50) }), NTIPI, NTIPI, "Nemico"));
        json s = json::array();
        for (int k = 0; k < NTIPI; k++) s.push_back({ { "nome", NOMI_N[k] }, { "colore", COL_N[k] }, { "velocita", 100 }, { "punti", PUNTI_N[k] } });
        pred["nemici"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "gr_ali", "Colpo d'ali" }, { "gr_vinto", "Cavaliere battuto" }, { "gr_cozzo", "Lance che cozzano" }, { "gr_uovo", "Uovo preso" }, { "gr_schiude", "Uovo che si schiude" },
                 { "gr_nasce", "Cavaliere che arriva" }, { "gr_falco", "Falco di Fuoco" }, { "gr_mano", "Mano del Lago" }, { "gr_passo", "Passo sulla roccia" } };
    }
    void CreaSuoni() override {
        CreaSuono("gr_ali", 0.12f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.12f, 2) * (0.6f + 0.4f * std::sin(t * 200)); });
        CreaSuono("gr_vinto", 0.5f, [](float t) { return 0.14f * Onda(3, (900 - 600 * t) * t) * Inviluppo(t, 0, 0.5f, 1.4f) + 0.1f * Rumore() * Inviluppo(t, 0, 0.2f, 3); });
        CreaSuono("gr_cozzo", 0.25f, [](float t) { return 0.12f * (Onda(1, 1400 * t) + Onda(1, 1870 * t)) * Inviluppo(t, 0, 0.25f, 3); });
        CreaSuono("gr_uovo", 0.3f, [](float t) { return 0.14f * Onda(3, (800 + 1200 * t) * t) * Inviluppo(t, 0, 0.3f, 1.5f); });
        CreaSuono("gr_schiude", 0.4f, [](float t) { return 0.12f * Rumore() * Inviluppo(t, 0, 0.1f, 3) + 0.08f * Onda(2, 300 * t) * Inviluppo(t, 0, 0.4f, 1.5f); });
        CreaSuono("gr_nasce", 0.6f, [](float t) { return 0.1f * Onda(3, (200 + 600 * t) * t) * Inviluppo(t, 0, 0.6f, 1.2f); });
        CreaSuono("gr_falco", 0.8f, [](float t) { return 0.14f * Onda(2, (1200 - 500 * t + 200 * std::sin(t * 40)) * t) * Inviluppo(t, 0, 0.8f, 1.3f); });
        CreaSuono("gr_mano", 0.7f, [](float t) { return 0.2f * Rumore() * Inviluppo(t, 0, 0.7f, 1.2f) * (0.5f + 0.5f * std::sin(t * 25)) + 0.1f * Onda(0, 60 * t) * Inviluppo(t, 0, 0.7f, 1); });
        CreaSuono("gr_passo", 0.06f, [](float t) { return 0.08f * Rumore() * Inviluppo(t, 0, 0.06f, 3); });
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Ginevra - La giostra", 132, 8, "D5:1 F5:1 A5:2 G5:1 F5:1 E5:2 D5:1 E5:1 F5:1 A5:1 G5:2 E5:2 F5:1 G5:1 A5:1 C6:1 Bb5:1 A5:1 G5:1 E5:1 D5:4",
                    "D3:2 Bb2:2 C3:2 A2:2 D3:2 G2:2 A2:2 D3:2", "D1:1 A0:1 Bb0:1 F1:1 C1:1 G0:1 A0:1 E1:1", "K.hSK.hSK.hSKKSS", 3, 1),
            Componi("Ginevra - Ali nel vento", 150, 8, "A4:1 D5:1 E5:1 F5:1 E5:1 D5:1 C5:1 D5:1 A4:2 F4:1 G4:1 A4:1 C5:1 D5:2 E5:1 F5:1 G5:1 A5:1 G5:1 F5:1 E5:1 D5:4",
                    "D3:2 F2:2 C3:2 D3:2 Bb2:2 F2:2 A2:2 D3:2", "D1:1 D2:1 F0:1 F1:1 C1:1 C2:1 D1:1 D2:1", "KhShKhShKhShKhSS", 3, 1),
            Componi("Ginevra - Il lago di fuoco", 104, 8, "E4:2 G4:1 B4:1 E5:2 D#5:1 B4:1 C5:2 A4:2 B4:1 G4:1 E4:1 G4:1 F#4:2 B3:2 E4:4",
                    "E2:2 C2:2 A1:2 B1:2 E2:2 C2:2 D2:2 B1:2", "E0:1 B0:1 C1:1 G0:1 A0:1 E1:1 B0:1 F#0:1", "K...S..hK.K.S..."),
            Componi("Ginevra - Il re dei grifoni", 120, 8, "G4:1 B4:1 D5:1 G5:2 F#5:1 E5:1 D5:2 B4:1 C5:1 D5:1 E5:1 F#5:2 G5:2 A5:1 G5:1 F#5:1 E5:1 D5:1 C5:1 B4:1 G4:4",
                    "G2:2 E2:2 C3:2 D3:2 G2:2 E2:2 A2:2 D3:2", "G0:1 D1:1 E0:1 B0:1 C1:1 G0:1 D1:1 A0:1", "K.hSK.hSK.hSKKSS"),
        };
    }

    // ---------------- stato ----------------
    std::vector<Piatta> rocce;
    std::vector<Cav> cav;
    std::vector<Uovo> uova;
    std::vector<Falco> falchi;
    std::vector<Vector2> nidi;   // punti da cui arrivano i cavalieri
    float px = 960, py = 800, vx = 0, vy = 0, ali = 0, tBatti = 0, tInv = 0, tLivello = 0, tAttesaMano = 0, manoX = 0, manoY = 1200, tArrivi = 0;
    bool aTerra = false, destra = true, manoSu = false;
    int catena = 0, daNascere = 0;
    std::vector<int> coda;   // tipi dei cavalieri che devono ancora arrivare
    Texture2D tVivaG{}, tUovo[3]{}, tMano[2]{}; Girevole gEroe, gCav[3], gFalco; Moviola aPiedi[3];
    std::string firma;

    // ---------------- grafica ----------------
    // cavalcatura vista di lato, rivolta a destra, 256x256, zampe a terra in y = 236. ala: 0 su, 1 meta', 2 giu', 3 corsa a terra
    static void DipingiCavalcatura(K& c, bool grifone, const std::string& corpo, const std::string& penne, const std::string& armatura, const std::string& mantello, int ala, float f) {
        std::string scuro = sh(corpo, -0.25f);
        // coda
        if (grifone) { Curva(c, 70, 150, 30, 140, 24, 100, 10, corpo); Ovale(c, 22, 96, 10, 14, scuro); }
        else Poli(c, { 74, 140, 20, 120, 26, 150, 14, 170, 70, 166 }, scuro);
        // zampe
        float g = ala == 3 ? std::sin(f * PI_F * 2) * 18 : 0;
        if (grifone) {   // zampe dietro da leone, davanti da aquila
            Arto3(c, 90, 168, 84 - g, 204, 92 - g, 236, 14, corpo); Arto3(c, 160, 168, 172 + g, 204, 166 + g, 236, 12, "#e8c040");
        } else { Arto3(c, 104, 170, 98 - g, 204, 104 - g, 236, 8, "#e8a030"); Arto3(c, 140, 170, 146 + g, 204, 140 + g, 236, 8, "#e8a030"); }
        // ala dietro
        auto Ala = [&](float ox, float oy, float k, const std::string& col) {
            float a = ala == 0 ? -1.0f : ala == 1 ? -0.1f : ala == 2 ? 0.7f : -0.3f;
            c.save(); c.translate(ox, oy); c.rotate(a);
            Poli(c, { 0, 0, -30 * k, -70 * k, -10 * k, -110 * k, 40 * k, -96 * k, 70 * k, -60 * k, 50 * k, -10 * k }, col);
            for (int i = 0; i < 4; i++) Linea(c, 0, 0, (-14 + i * 22) * k, (-96 + i * 10) * k, 3, sh(col, -0.2f));
            c.restore();
        };
        Ala(124, 128, 0.85f, sh(penne, -0.2f));
        // corpo
        Ovale(c, 124, 148, 62, 36, corpo);
        Ovale(c, 140, 160, 34, 18, sh(corpo, 0.15f), 0, false);
        // collo e testa
        if (grifone) {
            Arto(c, 170, 140, 192, 96, 30, penne);
            Tondo(c, 198, 84, 26, penne);
            Poli(c, { 216, 76, 248, 88, 218, 100 }, "#f0b020"); Poli(c, { 216, 92, 236, 94, 218, 100 }, "#c88010", false);
            Occhi(c, 204, 78, 0, 7, 0.3f, 0, "#2a1a0a");
            Poli(c, { 184, 66, 176, 44, 194, 60 }, penne); Poli(c, { 192, 62, 190, 40, 202, 58 }, penne);
        } else {
            Arto(c, 168, 140, 186, 100, 24, corpo);
            Tondo(c, 192, 90, 24, corpo);
            Poli(c, { 208, 80, 252, 96, 208, 104 }, "#3a3a3a"); Linea(c, 210, 94, 246, 96, 2, "#5a5a5a");
            Occhi(c, 198, 84, 0, 7, 0.3f, 0, "#e83a2a");
            Sopracciglia(c, 198, 74, 0, 14, 0.6f, "#1a1a1a");
        }
        Ala(118, 130, 0.9f, penne);
        // il cavaliere
        Poli(c, { 98, 120, 70, 150, 82, 110 }, mantello);
        Rett(c, 100, 86, 40, 46, 12, armatura);
        Arto(c, 120, 126, 132, 160, 12, sh(armatura, -0.15f));
        Tondo(c, 120, 72, 26, armatura);
        Rett(c, 106, 68, 36, 9, 3, "#2a2a3a", false);   // visiera
        Poli(c, { 112, 54, 120, 30, 128, 54 }, mantello);   // pennacchio
        // lancia
        Linea(c, 92, 116, 252, 104, 7, "#a8783a"); Poli(c, { 236, 98, 256, 103, 236, 110 }, "#e0e4f0");
        Arto(c, 130, 100, 150, 112, 10, armatura);
    }
    void PreparaGrafica() override {
        std::string g = Esa(ColoreDi(Gen(), "grifone", Hex(0xe8b84a))), al = Esa(ColoreDi(Gen(), "ali", Hex(0xf8e8b0))), ar = Esa(ColoreDi(Gen(), "armatura", Hex(0xd8dce8))),
                    ma = Esa(ColoreDi(Gen(), "mantello", Hex(0x2a8ae8)));
        std::string f = g + al + ar + ma;
        for (int k = 0; k < NTIPI; k++) f += Esa(ColoreDi(Elem("nemici", k), "colore", Hex(0xffffff)));
        if (f == firma && tMano[1].id) return;
        firma = f;
        auto Cavalca = [](Girevole& q, Color corpo, Color penne, Color arma, Color manto) { mezzi::Tinte t; t.corpo = corpo; t.ali = penne; t.vetro = arma; t.altro = manto; q.sbieco = 30; q.Mezzo(mezzi::GRIFONE, t, 2, 1.36f, 0.78f, 384, 14, 6); };
        Cavalca(gEroe, HexS(g), HexS(al), HexS(ar), HexS(ma)); { mezzi::Tinte t; t.corpo = HexS(g); t.ali = HexS(al); t.vetro = HexS(ar); t.altro = HexS(ma); t.fase = 0.2f; Libera(tVivaG); tVivaG = mezzi::Quadro(256, 256, mezzi::GRIFONE, t, 24, 12); }
        for (int k = 0; k < 3; k++) {
            Color col = ColoreDi(Elem("nemici", k), "colore", Hex(0xd84a3a)); Cavalca(gCav[k], Hex(0x5a5260), Hex(0x2c2a36), col, Mescola(col, BLACK, 0.35f));
            Libera(tUovo[k]); tUovo[k] = cose::Fotografa([&](scu::Modello& M) { scu::Pelle& p = M.Nuova(scu::GUSCIO, 0.022f, 0.35f, 0.5f); p.Uovo(0, { 0, -0.05f, 0 }, { 0.36f, 0.40f, 0.36f }, Hex(0xf0e6d0), 0.02f); p.Uovo(0, { 0, 0.10f, 0 }, { 0.29f, 0.42f, 0.29f }, Hex(0xf0e6d0), 0.10f); p.dipingi = [=](Vector3 q, Vector3, Color b) { float m = std::sin(q.x * 17 + 2 * std::sin(q.y * 13)) * std::sin(q.z * 15 + q.y * 9); return m > 0.35f ? Mescola(col, b, 0.25f) : Mescola(b, Hex(0xb09a78), 0.3f * std::max(0.0f, std::sin(q.y * 40 + q.x * 30))); }; }, 0.62f, 20, 10, 128);
            Persona p; p.maglia = Esa(col); p.pantaloni = "#3a3a46"; p.cappello = "cavaliere"; p.coloreCappello = Esa(col); p.pennacchio = Esa(Mescola(col, BLACK, 0.4f)); p.scarpe = "#2a2a32"; p.guanti = "#3a3a46"; p.cintura = "#c8a040"; aPiedi[k].Gente(p, 1, 6);
        }
        std::string fc = Esa(ColoreDi(Elem("nemici", FALCO), "colore", Hex(0xff7a2a)));
        gFalco.sbieco = 28; gFalco.Mezzo(mezzi::FALCO, { HexS(fc), Mescola(HexS(fc), Hex(0xffe070), 0.7f) }, 2, 1.2f, 0, 288, 16, 6);
        for (int a = 0; a < 2; a++) { Libera(tMano[a]); mezzi::Tinte t; t.corpo = ColoreDi(Elem("nemici", MANO), "colore", Hex(0xc8541a)); t.fase = a ? 0.9f : 0.15f; tMano[a] = mezzi::Quadro(220, 340, mezzi::MANO, t, 12, 8, 0.99f); }
    }

    // ---------------- livello ----------------
    void IniziaLivello() override {
        int sc = IntDi(Liv(), "schema", 0);
        rocce.clear(); nidi.clear();
        rocce.push_back({ 360, 960, 1200 });   // il ponte sopra il lago
        if (sc == 0) { rocce.push_back({ -60, 330, 420 }); rocce.push_back({ 1560, 330, 420 }); rocce.push_back({ 700, 420, 520 }); rocce.push_back({ 180, 640, 380 }); rocce.push_back({ 1360, 640, 380 }); rocce.push_back({ 780, 760, 360 }); }
        else if (sc == 1) { rocce.push_back({ 120, 300, 360 }); rocce.push_back({ 1440, 300, 360 }); rocce.push_back({ 760, 540, 400 }); rocce.push_back({ -60, 700, 400 }); rocce.push_back({ 1580, 700, 400 }); }
        else { rocce.push_back({ 400, 280, 300 }); rocce.push_back({ 1220, 280, 300 }); rocce.push_back({ -40, 520, 360 }); rocce.push_back({ 1600, 520, 360 }); rocce.push_back({ 820, 640, 280 }); rocce.push_back({ 300, 780, 260 }); rocce.push_back({ 1360, 780, 260 }); }
        for (auto& r : rocce) if (r.w >= 300 && r.y < 900) nidi.push_back({ r.x + r.w / 2, r.y });
        nidi.push_back({ 960, 960 });
        coda.clear();
        for (int i = 0; i < IntDi(Liv(), "predoni", 3); i++) coda.push_back(PREDONE);
        for (int i = 0; i < IntDi(Liv(), "cacciatori", 1); i++) coda.push_back(CACCIATORE);
        for (int i = 0; i < IntDi(Liv(), "signori", 0); i++) coda.push_back(SIGNORE);
        cav.clear(); uova.clear(); falchi.clear();
        tLivello = 0; tArrivi = 1.5f; catena = 0;
        if (livello >= 8) rocce[0].w = 0;   // senza ponte
        Rinasci();
    }
    void Rinasci() override {
        px = 960; py = rocce[0].w > 0 ? rocce[0].y : 760; vx = vy = 0; aTerra = rocce[0].w > 0; tInv = 2.5f; destra = true; manoSu = false; tAttesaMano = 0; manoY = 1200;
        if (!aTerra) { py = 700; }
        falchi.clear();
    }
    void StatoExtra(json& j) const override { (void)j; }

    float Vl(int k) const { return Velocita() * NumDi(Elem("nemici", k), "velocita", 100) / 100.0f; }
    static float DxAvv(float a, float b) { return DiffAvvolta(a, b, 1920); }
    // muove un corpo con le rocce: ritorna true se e' a terra
    bool Muovi(float& x, float& y, float& vxx, float& vyy, float dt, float alto) {
        float ny = y + vyy * dt;
        bool terra = false;
        x = Avvolgi(x + vxx * dt, 1920);
        for (auto& r : rocce) {
            if (r.w <= 0) continue;
            bool dentro = false;
            for (int k = -1; k <= 1; k++) if (x + k * 1920 > r.x - 20 && x + k * 1920 < r.x + r.w + 20) dentro = true;
            if (!dentro) continue;
            if (vyy >= 0 && y <= r.y + 2 && ny >= r.y) { ny = r.y; vyy = 0; terra = true; }
            else if (vyy < 0 && y - alto >= r.y + 28 && ny - alto < r.y + 28) { ny = r.y + 28 + alto; vyy = -vyy * 0.4f; }
        }
        if (ny < HUD + alto) { ny = HUD + alto; vyy = std::fabs(vyy) * 0.5f; }
        y = ny;
        return terra;
    }

    // ---------------- gioco ----------------
    void Gioca(float dt, const Pad& p) override {
        tLivello += dt;
        float gr = NumDi(Gen(), "gravita", 760), fa = NumDi(Gen(), "forzaAli", 330);
        tInv = std::max(0.0f, tInv - dt);
        // ---- Ginevra ----
        bool batti = p.fuocoP || p.suP || p.saltoP || p.clicP;
        float dir = (p.dx ? 1.0f : 0) - (p.sx ? 1.0f : 0);
        if (std::fabs(p.x) > 0.3f) dir = p.x > 0 ? 1.0f : -1.0f;
        if (p.clic) dir = DxAvv(p.mouse.x, px) > 30 ? 1.0f : DxAvv(p.mouse.x, px) < -30 ? -1.0f : 0.0f;
        if (dir != 0) destra = dir > 0;
        if (batti) { vy = std::max(-560.0f, vy - fa); ali = 0.18f; Suona("gr_ali"); if (aTerra) { aTerra = false; py -= 4; } if (dir == 0) vx *= 0.9f; }
        float acc = aTerra ? 900 : 520;
        vx += dir * acc * dt;
        if (aTerra && dir == 0) vx *= std::exp(-dt * 6);
        vx = Clamp(vx, -440.0f, 440.0f);
        if (!aTerra) vy += gr * dt; else vy = 0;
        ali = std::max(0.0f, ali - dt);
        bool prima = aTerra;
        aTerra = Muovi(px, py, vx, vy, dt, 100);
        if (aTerra && !prima) vx *= 0.8f;
        if (aTerra && std::fabs(vx) > 40) { tBatti -= dt; if (tBatti <= 0) { tBatti = 0.22f; Suona("gr_passo"); } }
        // ---- il lago e la sua Mano ----
        if (py > LAGO + 30) { Bruciata("NEL LAGO DI FUOCO!"); return; }
        if (NumDi(Liv(), "mano", 0) > 0) {
            bool basso = !aTerra && py > LAGO - 110;
            if (basso && !manoSu) { tAttesaMano += dt; if (tAttesaMano > 0.5f) { manoSu = true; manoX = px; Suona("gr_mano"); } }
            if (!basso && !manoSu) tAttesaMano = 0;
            if (manoSu) {
                manoY += ((basso ? py - 40 : 1300) - manoY) * std::min(1.0f, dt * (basso ? 6.0f : 3.0f));
                manoX += Clamp(DxAvv(px, manoX), -300 * dt, 300 * dt);
                if (basso && std::fabs(DxAvv(px, manoX)) < 60 && manoY < py + 10 && tInv <= 0) { Bruciata("LA MANO DEL LAGO!"); return; }
                if (manoY > 1250) { manoSu = false; tAttesaMano = 0; }
            }
        }
        // ---- arrivi ----
        tArrivi -= dt;
        if (tArrivi <= 0 && !coda.empty()) {
            int vivi = 0; for (auto& c : cav) if (c.vivo) vivi++;
            if (vivi < 4 + livello / 3) {
                int t = coda.front(); coda.erase(coda.begin());
                Vector2 n = nidi[caso.I(0, (int)nidi.size() - 1)];
                if (std::fabs(DxAvv(n.x, px)) < 260 && std::fabs(n.y - py) < 200) n = nidi[(caso.I(0, 100)) % nidi.size()];
                cav.push_back({ t, n.x, n.y, 0, 0, 0, 0, 0, caso.F(0.2f, 1.0f), false, true, caso.P(0.5f), 0, n.x, n.y - 200 });
                Suona("gr_nasce");
            }
            tArrivi = caso.F(1.2f, 2.4f);
        }
        // ---- il Falco di Fuoco ----
        if (tLivello > NumDi(Liv(), "tempoFalco", 60) && falchi.empty()) { bool sx = caso.P(0.5f); falchi.push_back({ sx ? -160.0f : 2080.0f, caso.F(300, 700), (sx ? 1 : -1) * 520 * Vl(FALCO), 0, true }); Suona("gr_falco"); Scritta2("IL FALCO DI FUOCO!", { 960, 300 }, Hex(0xff8a3a), 40, 1.5f); }
        for (auto& f : falchi) {
            if (!f.vivo) continue;
            f.t += dt;
            f.x += f.vx * dt;
            float ty = py + std::sin(f.t * 2) * 80;
            f.y += Clamp(ty - f.y, -260 * dt, 260 * dt);
            if (f.x > 2200) { f.x = -200; } else if (f.x < -280) { f.x = 2120; }
            if (f.t > 14) f.vivo = false;
            float dx = f.x - px, dy = f.y - (py - 60);
            if (std::fabs(dx) < 100 && std::fabs(dy) < 60) {
                bool dritto = std::fabs(dy) < 34 && ((destra && dx > 0 && f.vx < 0) || (!destra && dx < 0 && f.vx > 0));
                if (dritto) { f.vivo = false; Punti(IntDi(Elem("nemici", FALCO), "punti", 1000), { f.x, f.y - 50 }, Hex(0xffd23a), 34); Suona("gr_vinto"); part.Esplosione({ f.x, f.y }, Hex(0xff8a3a), 40, 380, 8, 0.9f); Scritta2("SUL BECCO!", { f.x, f.y - 100 }, Hex(0xffd23a), 32, 1.0f); }
                else if (tInv <= 0) { Bruciata("IL FALCO DI FUOCO!"); return; }
            }
        }
        // ---- cavalieri dei corvi ----
        for (auto& c : cav) {
            if (!c.vivo) continue;
            c.t += dt;
            if (c.stato == 0) { if (c.t > 1.2f) { c.stato = 1; c.vy = -300; } continue; }
            float v = Vl(c.tipo) * (c.tipo == PREDONE ? 230 : c.tipo == CACCIATORE ? 300 : 380);
            c.pensa -= dt;
            if (c.pensa <= 0) {
                c.pensa = c.tipo == SIGNORE ? 0.5f : 1.2f;
                // il Signore cerca di stare sopra Ginevra, gli altri vagano e la inseguono un po'
                float sopra = c.tipo == SIGNORE ? 140 : c.tipo == CACCIATORE ? 60 : -40;
                c.tx = (caso.P(c.tipo == PREDONE ? 0.4f : 0.75f)) ? px : caso.F(0, 1920);
                c.ty = Clamp((caso.P(0.6f) ? py - sopra : caso.F(250, 880)), 200.0f, 880.0f);
            }
            float d = DxAvv(c.tx, c.x);
            float want = Clamp(d * 3, -v, v);
            c.vx += Clamp(want - c.vx, -500 * dt, 500 * dt);
            c.destra = c.vx >= 0;
            c.tBatti -= dt;
            if (c.y > c.ty && c.tBatti <= 0 && c.vy > -200) { c.vy -= 300; c.tBatti = c.tipo == PREDONE ? 0.32f : 0.22f; c.ali = 0.18f; }
            if (c.y > LAGO - 120 && c.vy > 0) { c.vy -= 320; c.ali = 0.18f; }
            c.ali = std::max(0.0f, c.ali - dt);
            c.vy += 700 * dt;
            c.vy = Clamp(c.vy, -520.0f, 600.0f);
            c.aTerra = Muovi(c.x, c.y, c.vx, c.vy, dt, 100);
            if (c.aTerra && caso.P(dt * 1.5f)) { c.vy = -360; }
            if (c.y > LAGO + 30) c.vivo = false;
            // scontro con Ginevra
            float dx = DxAvv(c.x, px), dy = c.y - py;
            if (std::fabs(dx) < 96 && std::fabs(dy) < 80 && tInv <= 0) {
                if (dy > 14) Vinto(c);
                else if (dy < -14) { Bruciata("COLPITA DALLA LANCIA!"); return; }
                else { Suona("gr_cozzo"); float s = dx > 0 ? 1 : -1; c.vx = s * 360; vx = -s * 360; c.vy = -150; vy = -150; part.Esplosione({ px + dx / 2, py - 70 }, Hex(0xffe080), 8, 200, 4, 0.3f); }
            }
        }
        cav.erase(std::remove_if(cav.begin(), cav.end(), [](const Cav& c) { return !c.vivo; }), cav.end());
        // ---- uova ----
        float schiusa = NumDi(Liv(), "schiusa", 7);
        for (auto& u : uova) {
            u.t += dt;
            if (u.fase == 0) {
                float zero = 0;
                if (!u.aTerra) { u.vy += 900 * dt; u.aTerra = Muovi(u.x, u.y, zero, u.vy, dt, 30); if (u.aTerra) u.vy = 0; }
                if (u.y > LAGO + 20) { u.t = -99; continue; }
                if (std::fabs(DxAvv(u.x, px)) < 70 && std::fabs(u.y - py) < 110) {
                    catena = std::min(catena + 1, 4);
                    Punti(IntDi(Gen(), "puntiUovo", 250) * catena, { u.x, u.y - 40 }, Hex(0xffe066), 28); Suona("gr_uovo");
                    if (!aTerra && py < u.y - 10) Scritta2("AL VOLO!", { u.x, u.y - 90 }, Hex(0x8affff), 26, 0.8f), Punti(250, { u.x, u.y - 70 }, Hex(0x8affff), 22);
                    u.t = -99; continue;
                }
                if (u.aTerra && u.t > schiusa) { u.fase = 1; u.t = 0; Suona("gr_schiude"); }
            } else {
                u.x = Avvolgi(u.x + (u.px > 0 ? 60 : -60) * dt, 1920);
                if (std::fabs(DxAvv(u.x, px)) < 60 && std::fabs(u.y - py) < 110) { Punti(IntDi(Gen(), "puntiUovo", 250) * 2, { u.x, u.y - 40 }, Hex(0xffe066), 28); Suona("gr_vinto"); u.t = -99; continue; }
                if (u.t > 3) {   // arriva un corvo e lo riporta in sella, piu' forte
                    int t = std::min((int)SIGNORE, u.tipo + 1);
                    cav.push_back({ t, u.x, u.y, 0, -300, 1.2f, 0, 0, 0, false, true, true, 1, u.x, u.y - 200 });
                    Suona("gr_nasce"); u.t = -99;
                }
            }
        }
        uova.erase(std::remove_if(uova.begin(), uova.end(), [](const Uovo& u) { return u.t < -50; }), uova.end());
        if (cav.empty() && uova.empty() && coda.empty()) { Completa(); return; }
        regista.Osserva(dt, px / 1920, py / 1080, false);
    }
    void Vinto(Cav& c) {
        c.vivo = false;
        Punti(IntDi(Elem("nemici", c.tipo), "punti", PUNTI_N[c.tipo]), { c.x, c.y - 120 }, Hex(0xffe066), 30);
        Suona("gr_vinto"); regista.Bersaglio();
        part.Esplosione({ c.x, c.y - 70 }, Hex(0x3a3a4a), 20, 260, 7, 0.7f);
        vy = std::min(vy, -200.0f);
        uova.push_back({ c.x, c.y - 70, c.vy * 0.3f - 100, 0, c.tipo, false, 0, c.vx });
    }
    void Bruciata(const char* perche) {
        part.Esplosione({ px, py - 70 }, Hex(0xffa03a), 36, 400, 9, 0.9f);
        Scritta2(perche, { px, py - 160 }, Hex(0xff6a3a), 36, 1.3f);
        catena = 0;
        Perdi();
    }

    // ---------------- pilota ----------------
    Pad Pilota() override {
        Pad p;
        float tx = px, ty = 600;
        // prima le uova vicine, poi il cavaliere piu' basso (da colpire dall'alto)
        float best = 1e9f;
        for (auto& u : uova) { float d = std::fabs(DxAvv(u.x, px)) + std::fabs(u.y - py) * 0.5f; if (d < best && u.y < LAGO - 20) { best = d; tx = u.x; ty = u.y - 10; } }
        if (best > 700) for (auto& c : cav) if (c.stato == 1) { float d = std::fabs(DxAvv(c.x, px)) + std::fabs(c.y - py); if (d < best) { best = d; tx = c.x; ty = c.y - 90; } }
        // pericoli: un cavaliere piu' in alto e vicino, o il falco
        for (auto& c : cav) if (c.stato == 1 && c.y < py + 10 && std::fabs(DxAvv(c.x, px)) < 260 && std::fabs(c.y - py) < 200) ty = std::min(ty, c.y - 120);
        for (auto& f : falchi) if (f.vivo && std::fabs(DxAvv(f.x, px)) < 600) { ty = f.y - 160; }
        ty = Clamp(ty, 160.0f, LAGO - 150);
        float d = DxAvv(tx, px);
        if (d > 30) p.dx = true; else if (d < -30) p.sx = true;
        bool sale = py > ty + 10 || vy > 260 || (py > LAGO - 140 && vy > -100) || (aTerra && py > ty + 5);
        // batte le ali a colpi: un colpo ogni tanto
        if (sale && ((int)(tempo * 60)) % 7 == 0) p.fuocoP = true;
        return p;
    }

    // ---------------- disegno ----------------
    static float Batte(float ali, bool terra) { return terra ? 3.0f : ali > 0 ? std::min(5.9f, (0.18f - ali) / 0.18f * 6) : 1.0f; }      // la posa delle ali
    void Scena() override {
        PreparaGrafica();
        Color cielo = ColoreDi(Liv(), "cielo", Hex(0x1a1438)), lago = ColoreDi(Liv(), "lago", Hex(0xf07a1a));
        if (!SfondoProprio()) {
            Nebulosa(cielo, ColorLerp(cielo, lago, 0.40f), Mescola(cielo, lago, 0.45f), tempo * 6, tempo);
            Stelle(0, 0, tempo, 160, HUD); Bagliore(1560, 230, 230, Hex(0xf8ecc8, 60)); Pianeta(1560, 230, 76, Hex(0xf0e4c0), 0, 5);
            for (int i = 0; i < 5; i++) Nuvola(Avvolgi(i * 470 + tempo * (6 + i * 2), 2500) - 290, 210 + 130 * Hash01(i * 7), 420 + 200 * Hash01(i), i, 0.30f, Mescola(cielo, lago, 0.45f));
            for (int l = 0; l < 2; l++) {      // montagne: le creste prendono la luce del lago
                std::vector<Vector2> m; for (int i = 0; i <= 96; i++) { float x = i * 20.0f, u = x * (l ? 0.0062f : 0.0041f) + l * 2.3f; float h = std::fabs(std::sin(u)) * 190 + std::fabs(std::sin(u * 2.3f + 1)) * 90 + 26 * std::sin(u * 9) + 12 * std::sin(u * 23); m.push_back({ x, 900 + l * 60.0f - h }); }
                Terreno(m, 1080, Mescola(Mescola(cielo, Hex(0x5a4a68), 0.30f), BLACK, 0.30f + 0.2f * l), Mescola(Mescola(cielo, lago, 0.55f), BLACK, 0.2f), materia::ROCCIA, l * 340.0f, 0.8f - 0.2f * l);
            }
        }
        // il lago di fuoco: crosta scura che si apre sulla lava
        Bagliore(960, LAGO + 20, 1100, ConAlfa(lago, 0.30f));
        DrawRectangleGradientV(0, (int)LAGO, 1920, 1080 - (int)LAGO, Mescola(lago, Hex(0xffe080), 0.55f), Mescola(lago, Hex(0x9a1808), 0.45f));
        AcquaAlta({ 0, LAGO, 1920, 1080 - LAGO }, 0, 0, tempo * 1.4f, Mescola(lago, Hex(0xffc050), 0.5f), 0.55f, 0.30f);
        for (int i = 0; i < 26; i++) { float x = Avvolgi(i * 83 + tempo * (i % 2 ? 16 : -12), 2000) - 40, y = LAGO + 14 + (i * 37) % 62, w = 26 + 34 * Hash01(i); DrawEllipse((int)x, (int)y, w, 5 + 4 * Hash01(i + 9), Hex(0x2a100c, 190)); DrawEllipse((int)x - 4, (int)y - 1, w * 0.7f, 2.5f, Hex(0x5a2418, 200)); }
        for (int i = 0; i < 48; i++) { float x = i * 41.0f; DrawEllipse((int)x, (int)(LAGO + 2 + 3 * std::sin(tempo * 2 + i)), 26, 4, Hex(0xffe890, 170)); }
        for (int i = 0; i < 7; i++) { float q = std::fmod(tempo * 0.45f + i * 0.31f, 1.0f), x = 1920 * Hash01((unsigned)(i * 13 + (int)(tempo * 0.45f + i * 0.31f) * 7)); if (q < 0.5f) Fiammata({ x, LAGO + 8 }, 34, 60 * std::sin(q * 2 * PI_F), tempo + i, 0.8f, 0, false); }
        for (int i = 0; i < 40; i++) { float q = std::fmod(tempo * (0.10f + 0.08f * Hash01(i)) + Hash01(i * 3), 1.0f), x = 1920 * Hash01(i * 5 + 1) + 40 * std::sin(tempo + i); DrawCircleV({ x, LAGO - 620 * q }, 2.4f * (1 - q) + 0.6f, Hex(0xffb050, (unsigned char)(220 * (1 - q)))); }
        // rocce sospese: sotto stalattiti, sopra muschio
        for (auto& r : rocce) {
            if (r.w <= 0) continue;
            for (int k = -1; k <= 1; k++) {
                float x = r.x + k * 1920;
                if (x > 1920 || x + r.w < 0) continue;
                std::vector<Vector2> m; int n = std::max(6, (int)(r.w / 12)); for (int i = 0; i <= n; i++) { float u = i / (float)n, e = std::min(1.0f, std::min(u, 1 - u) * r.w / 46), z = std::fabs(std::fmod((r.x + u * r.w) / 43 + 100, 1.0f) * 2 - 1); m.push_back({ x + u * r.w, r.y + 8 + e * (22 + 44 * z * Hash01((unsigned)(int)((r.x + u * r.w) / 43 + 100)) + 6 * std::sin(u * 40)) }); }
                Terreno(m, r.y, Hex(0x6a5468), Hex(0xa89098), materia::ROCCIA, r.x, 0.6f);
                materia::Lastra(materia::ROCCIA, { x, r.y, r.w, 18 }, Hex(0xa8949c), { r.x, 0 }, 0.6f, 5);
                materia::Ciglio(materia::MUSCHIO, x + 4, x + r.w - 4, r.y + 2, r.x, Hex(0x7a9a54), 22);
                for (int i = 0; i < (int)(r.w / 90); i++) Bagliore(x + 40 + i * 90, r.y + 40, 40, ConAlfa(lago, 0.10f + 0.12f * r.y / 1080));
            }
        }
        for (auto& n : nidi) DrawEllipse((int)n.x, (int)n.y + 4, 50, 8, Hex(0xa86aff, (unsigned char)(60 + 40 * std::sin(tempo * 4))));
        // uova
        for (auto& u : uova) {
            OmbraATerra(u.x, u.y + 2, 30, 8, 0.8f);
            if (u.fase == 0) arcade::Sprite(tUovo[u.tipo], u.x, u.y - 28, 0.52f, std::sin(u.t * (u.t > NumDi(Liv(), "schiusa", 7) - 2 ? 20 : 0)) * 12);
            else arcade::Sprite(aPiedi[u.tipo].A(u.t, 11), u.x, u.y - 60, 0.51f, 0, WHITE, u.px < 0);
        }
        // cavalieri
        for (auto& c : cav) {
            float a = Batte(c.ali, c.aTerra);
            float x = c.x;
            for (int k = -1; k <= 1; k++) {
                float xx = x + k * 1920; if (xx < -200 || xx > 2120) continue;
                if (c.stato == 0) { float s = std::min(1.0f, c.t / 1.2f); Bagliore(xx, c.y - 60, 120 * s, Hex(0xa86aff, 140)); gCav[c.tipo].Disegna(xx, c.y, gCav[c.tipo].Lato(276 * s), c.destra ? 0 : PI_F, 1, ConAlfa(WHITE, s)); continue; }
                if (!DisegnaGrafica(Elem("nemici", c.tipo), { xx, c.y - 70 }, 150, c.aTerra ? "corsa" : "volo", tempo, !c.destra))
                    { if (c.aTerra) OmbraATerra(xx, c.y + 2, 70, 11, 0.8f); gCav[c.tipo].Disegna(xx, c.y, gCav[c.tipo].Lato(276), c.destra ? 0 : PI_F, a, WHITE, (c.destra ? 1 : -1) * Clamp(c.vy * 0.02f, -9.0f, 9.0f)); }
            }
        }
        for (auto& f : falchi) if (f.vivo) { Bagliore(f.x, f.y, 110, Hex(0xff8a2a, 110)); gFalco.Disegna(f.x, f.y, gFalco.Lato(260), f.vx < 0 ? PI_F : 0, f.t * 18); for (int k = 0; k < 5; k++) { float q = std::fmod(f.t * 3 + k * 0.2f, 1.0f); DrawCircleV({ f.x - (f.vx < 0 ? -1 : 1) * (60 + 90 * q), f.y + 10 * std::sin(k * 2 + f.t * 6) }, 5 * (1 - q), Hex(0xffc050, (unsigned char)(220 * (1 - q)))); } }
        if (manoSu) { BeginScissorMode(0, 0, 1920, (int)LAGO + 14); arcade::Sprite(tMano[manoY < py ? 1 : 0], manoX, manoY + 150, 0.92f, std::sin(tempo * 3) * 4); EndScissorMode(); Bagliore(manoX, LAGO, 130, Hex(0xff8a3a, 130)); DrawEllipse((int)manoX, (int)LAGO + 12, 60, 8, Hex(0xffe890, 200)); }
        // Ginevra
        if (!InMorte() && (tInv <= 0 || ((int)(tempo * 10)) % 2)) {
            float a = Batte(ali, aTerra);
            for (int k = -1; k <= 1; k++) {
                float xx = px + k * 1920; if (xx < -200 || xx > 2120) continue;
                if (!EroeProprio({ xx, py - 70 }, 150, aTerra ? "corsa" : "volo", !destra)) { if (aTerra) OmbraATerra(xx, py + 2, 70, 11, 0.8f); gEroe.Disegna(xx, py, gEroe.Lato(276), destra ? 0 : PI_F, a, WHITE, (destra ? 1 : -1) * Clamp(vy * 0.02f, -9.0f, 9.0f)); }
            }
        }
    }
    void HudExtra() override {
        int n = (int)cav.size() + (int)coda.size();
        Scritta("CAVALIERI", 430, 24, 22, Hex(0xa8f0a0), -1);
        Scritta(std::to_string(n), 430, 60, 34, WHITE, -1);
        Scritta("UOVA", 560, 24, 22, Hex(0xffe066), -1);
        Scritta(std::to_string((int)uova.size()), 560, 60, 34, WHITE, -1);
        float tf = NumDi(Liv(), "tempoFalco", 60) - tLivello;
        Scritta("FALCO", 1260, 24, 22, Hex(0xff8a3a), -1);
        Scritta(tf > 0 ? std::to_string((int)tf) + " s" : "IN VOLO!", 1260, 60, 30, tf > 0 ? WHITE : Hex(0xff8a3a), -1);
    }
    void DisegnaVita(float x, float y, float s) override { arcade::Sprite(tVivaG, x, y, 0.22f * s); }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaGrifoni() { return std::unique_ptr<GiocoArcade>(new Grifoni()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaGrifoni() { return sala::CreaGrifoni(); }
}  // namespace arcade
