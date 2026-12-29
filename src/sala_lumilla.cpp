// LUMILLA E I QUARTIERI DELLA NOTTE - labirinto da illuminare (genere dei labirinti con inseguitori, 1981).
// Gioco originale di Mario Petramale - Elvantis.
//
// Di notte la citta' e' al buio: Lumilla, una lucciola coraggiosa, accende i lumini dei quattro quartieri
// (Porto, Mercato, Torri, Giardini). Ogni lumino acceso illumina le strade intorno, cosi' piu' si gioca
// e piu' si vede. Le falene della notte la inseguono; le lanterne magiche le fanno scappare.
// I frutti girano per le strade: vanno rincorsi.
#include "sala_bocconcino.h"

namespace arcade {
namespace sala {
namespace {

const char* NOMI_FALENE[4] = { "Ombretta", "Polverina", "Notturna", "Sbadiglio" };
const char* COLORI_FALENE[4] = { "#a08a9a", "#c8a86a", "#8a7ad0", "#7aa0a0" };

class Lumilla : public Bocconcino {
public:
    const char* Nome() const override { return "lumilla"; }
    std::string Titolo() const override { return "Lumilla e i Quartieri della Notte"; }
    std::string NomeEroe() const override { return "Lumilla"; }
    const char* Missione() const override { return "Accendi tutti i lumini e riporta la luce in citta'!"; }
    const char* Cat() const override { return "falene"; }
    bool FruttoMobile() const override { return true; }
    std::vector<std::string> Aiuto() const override {
        return { "Frecce, WASD, levetta o mouse: muovi Lumilla (la svolta si prenota prima dell'incrocio)",
                 "Accendi tutti i lumini: ogni lumino acceso illumina le strade intorno",
                 "Le lanterne magiche fanno scappare le falene: acchiappale finche' sono azzurre!",
                 "I frutti girano per le strade: rincorrili per i punti" };
    }
    json GeneralePredefinito() const override {
        return { { "colore", "#5a4aa0" }, { "coloreCappello", "#ffe14a" }, { "coloreScarpe", "#ff6aa8" }, { "velocitaEroe", 7.4 },
                 { "puntiSeme", 10 }, { "puntiBacca", 50 }, { "puntiSpirito", 200 }, { "luce", 4.0 } };
    }
    json CampiGenerale() const override {
        return json::array({ Cn("colore", "Colore del corpo"), Cn("coloreCappello", "Colore della luce (coda)"), Cn("coloreScarpe", "Colore del fiocco"),
                             N("velocitaEroe", "Velocita' (caselle al secondo)", 3, 14, 0.1, "%.1f"), N("luce", "Luce di Lumilla (caselle)", 1, 12, 0.5, "%.1f"),
                             N("puntiSeme", "Punti per lumino", 0, 500, 1), N("puntiBacca", "Punti per lanterna magica", 0, 2000, 5),
                             N("puntiSpirito", "Punti per la prima falena (poi doppi)", 0, 5000, 50) });
    }
    json LivelliPredefiniti() const override {
        json a = json::array();
        const char* q[4] = { "Porto", "Mercato", "Torri", "Giardini" };
        const char* muri[4] = { "#3a6aa8", "#a85a3a", "#7a7a9a", "#3a8a5a" };
        const char* strade[4] = { "#141c30", "#2a1a14", "#1a1a24", "#10241a" };
        const int stili[4] = { 1, 5, 3, 0 };
        for (int k = 0; k < 12; k++) {
            int z = (k / 3) % 4;
            a.push_back({ { "nome", std::string("Quartiere ") + (z == 0 ? "del " : z == 1 ? "del " : z == 2 ? "delle " : "dei ") + q[z] + " " + std::to_string(k % 3 + 1) },
                          { "pianta", 0 }, { "larghezza", z == 0 ? 27 : 31 }, { "anelli", 0.16 + 0.03 * (k % 3) }, { "spiriti", std::min(4, 2 + k) },
                          { "paura", std::max(2.0, 7.0 - 0.45 * k) }, { "stile", stili[z] }, { "siepe", muri[z] }, { "prato", strade[z] },
                          { "frutto", std::min(5, k / 2) }, { "buio", std::min(0.95, 0.7 + 0.025 * k) }, { "velocita", 0.92 + 0.03 * k }, { "bonus", 600 + 250 * k } });
        }
        return a;
    }
    json CampiLivello() const override {
        json c = Bocconcino::CampiLivello();
        c.push_back(N("buio", "Buio della notte (0 = giorno, 1 = notte fonda)", 0, 1, 0.05, "%.2f"));
        return c;
    }
    void AltreCategorie(json& schema, json& pred) const override {
        schema.push_back(Categoria("falene", "Falene", true, "Le quattro falene della notte: nome, colore, come inseguono Lumilla, velocita' e quando escono dal nido.",
                                   json::array({ Tx("nome", "Nome"), Gr(), Cn("colore", "Colore"),
                                                 Sc("comportamento", "Comportamento", { "Insegue", "Anticipa", "Accerchia", "Timido", "A caso" }),
                                                 N("velocita", "Velocita' (%)", 30, 200, 5), N("uscita", "Esce dopo (secondi)", 0, 60, 0.5, "%.1f") }), 4, 4, "Falena"));
        json s = json::array();
        for (int k = 0; k < 4; k++) s.push_back({ { "nome", NOMI_FALENE[k] }, { "colore", COLORI_FALENE[k] }, { "comportamento", k == 3 ? 4 : k }, { "velocita", 90 + k * 3 }, { "uscita", k * 3.0 } });
        pred["falene"] = s;
    }
    std::vector<std::pair<std::string, std::string>> NomiSuoni() const override {
        return { { "bo_seme", "Lumino acceso" }, { "bo_bacca", "Lanterna magica" }, { "bo_spirito", "Falena acchiappata" }, { "bo_frutto", "Frutto preso" },
                 { "bo_occhi", "La falena torna al nido" } };
    }
    std::vector<Brano> Brani() const override {
        return {
            Componi("Lumilla - Tema", 112, 8, "E5:1 G5:1 B5:2 A5:1 G5:1 E5:2 D5:1 E5:1 G5:2 A5:2 B5:4 C6:1 B5:1 A5:1 G5:1 A5:2 E5:2 F#5:1 G5:1 A5:1 F#5:1 E5:4",
                    "E3:2 B3:2 C4:2 G3:2 A3:2 E4:2 B3:2 F#4:2", "E2:2 B1:2 C2:2 G1:2 A1:2 E2:2 B1:2 B1:2", "K..h.hS.K.h..hS.", 3, 1),
            Componi("Lumilla - Il Porto di notte", 124, 8, "A4:1 B4:1 C5:1 E5:1 A5:2 G5:1 E5:1 F5:2 E5:1 D5:1 C5:2 B4:2 A4:1 C5:1 E5:1 G5:1 F5:1 E5:1 D5:1 B4:1 A4:4",
                    "A3:2 C4:2 F3:2 A3:2 G3:2 B3:2 E3:2 G#3:2", "A1:1 A2:1 E2:1 A2:1 F1:1 F2:1 C2:1 F2:1 G1:1 G2:1 D2:1 G2:1 E1:1 E2:1 G#1:1 E2:1", "K.h.S.h.K.h.S.hh"),
            Componi("Lumilla - Il Mercato addormentato", 132, 8, "D5:1 F#5:1 A5:1 F#5:1 G5:1 B5:1 D6:2 C#6:1 A5:1 E5:1 G5:1 F#5:2 D5:2 E5:1 G5:1 B5:1 G5:1 A5:1 F#5:1 D5:2 E5:4",
                    "D4:2 F#4:2 G4:2 B4:2 A4:2 C#5:2 D4:4", "D2:1 A2:1 D3:1 A2:1 G2:1 D3:1 G2:1 D2:1 A1:1 E2:1 A2:1 E2:1 D2:2 R:2", "K.hhS.h.K.hhS.ho"),
            Componi("Lumilla - Le Torri della luna", 104, 8, "B4:2 E5:1 G5:1 F#5:2 E5:1 D#5:1 E5:4 G5:1 A5:1 B5:2 A5:1 G5:1 F#5:2 G5:1 F#5:1 E5:1 D#5:1 E5:4",
                    "E3:4 C3:4 A2:4 B2:4", "E2:4 C2:4 A1:4 B1:4", "K...h...S...h..h", 3, 1),
            Componi("Lumilla - I Giardini delle lucciole", 140, 8, "G5:1 A5:1 B5:1 D6:1 B5:1 A5:1 G5:2 E5:1 G5:1 A5:2 G5:4 C6:1 B5:1 A5:1 G5:1 E5:1 D5:1 G5:2 A5:1 B5:1 G5:4",
                    "G3:1 D4:1 B4:1 D4:1 C4:1 G4:1 E4:1 G4:1", "G2:2 D2:2 C2:2 D2:2", "K..hS.h.K.h.S.hh"),
        };
    }

    // ---------------- grafica ----------------
    void DipingiEroeV(K& c, int vista, int ali, const std::string& corpo, const std::string& luce, const std::string& fiocco) override {
        Alone(c, vista == 0 ? 84 : 128, 140, 100, luce, 0.6f); PosaMezzo(c, mezzi::LUCCIOLA, corpo, luce, fiocco, 128, 128, 238, vista == 0 ? 12.0f : vista == 1 ? 90.0f : 270.0f, vista == 0 ? 24.0f : 40.0f, 0, ali * 0.5f);
    }
    void DipingiNemicoV(K& c, int k, const std::string& col, int fo, bool paura, bool bianco) override {
        (void)k; std::string cc = paura ? (bianco ? "#f4f8ff" : "#5a7ae8") : col; PosaMezzo(c, mezzi::FARFALLA, cc, sh(cc, 0.45f), "#3a2a1a", 128, 128, 240, 60, 52, 0, fo ? 0.75f : 0.15f);
    }
    bool DipingiSemeV(K& c) override {
        Alone(c, 32, 32, 28, "#ffd890", 0.25f);
        Rett(c, 24, 22, 16, 22, 5, "#5a4a3a"); Rett(c, 26, 25, 12, 15, 4, "#ffe9a0", false);
        Linea(c, 32, 22, 32, 15, 3, "#5a4a3a");
        return true;
    }
    bool DipingiBaccaV(K& c) override {
        Alone(c, 64, 64, 62, "#ffb84a", 0.75f);
        Rett(c, 40, 34, 48, 62, 12, "#c0603a"); Rett(c, 46, 42, 36, 46, 10, "#fff2a0");
        Tondo(c, 64, 64, 11, "#ffffff", false);
        Poli(c, { 40, 34, 64, 18, 88, 34 }, "#c0603a"); Linea(c, 64, 18, 64, 8, 4, "#5a3a2a");
        return true;
    }
    void SfondoV() override {
        Nebulosa(Hex(0x0a0f2e), Hex(0x141a3e), Hex(0x2a3a7a), tempo * 4, tempo); Stelle(0, 0, tempo, 150, HUD); Bagliore(1770, 200, 150, Hex(0xfff0c8, 60)); Pianeta(1770, 200, 58, Hex(0xf8ecc8), 2, 3);
    }

    // ---------------- luce ----------------
    Texture2D tAcceso{};
    void HudExtra() override {
        Scritta("LUMINI DA ACCENDERE " + std::to_string(semiRimasti), 600, 46, 26, Hex(0xffe9a0), 0);
        if (tPaura > 0) Scritta("FALENE IN FUGA " + std::to_string((int)std::ceil(tPaura)), 1380, 46, 26, Hex(0x9ad8ff), 0);
    }
    std::vector<float> luci;   // per casella: lumino acceso (1) o no
    void SemeMangiatoV(int x, int y, bool bacca) override {
        if (luci.size() != g.c.size()) luci.assign(g.c.size(), 0.0f);
        luci[(size_t)y * g.L + x] = bacca ? 2.0f : 1.0f;
    }
    void IniziaLivello() override {
        Bocconcino::IniziaLivello();
        luci.assign(g.c.size(), 0.0f);
    }
    void SopraV() override {
        float buio = std::max(0.0f, std::min(1.0f, NumDi(Liv(), "buio", 0.8f)));
        if (buio <= 0.01f) return;
        if (InFesta()) buio *= std::max(0.0f, FaseT() / DurataFesta() - 0.3f);
        if (luci.size() != g.c.size()) luci.assign(g.c.size(), 0.0f);
        int VL = g.L + 1, VA = g.A + 1;
        std::vector<float> lv((size_t)VL * VA, 0.0f);
        Vector2 e = PosDi(eroe);
        float ex = (e.x - orig.x) / cella, ey = (e.y - orig.y) / cella;
        float raggio = NumDi(Gen(), "luce", 4.0f);
        if (tPaura > 0) raggio *= 1.6f;
        for (int y = 0; y < VA; y++)
            for (int x = 0; x < VL; x++) {
                float d = std::hypot(x - ex, y - ey);
                float l = std::max(0.0f, 1 - d / raggio);
                lv[(size_t)y * VL + x] = l * l * (3 - 2 * l);
            }
        for (int y = 0; y < g.A; y++)
            for (int x = 0; x < g.L; x++) {
                float s = luci[(size_t)y * g.L + x];
                if (s <= 0) continue;
                float r = s > 1.5f ? 4.0f : 1.9f;
                for (int vy = std::max(0, (int)(y - r)); vy <= std::min(VA - 1, (int)(y + r + 2)); vy++)
                    for (int vx = std::max(0, (int)(x - r)); vx <= std::min(VL - 1, (int)(x + r + 2)); vx++) {
                        float d = std::hypot(vx - (x + 0.5f), vy - (y + 0.5f));
                        float l = std::max(0.0f, 1 - d / r) * 0.85f;
                        float& q = lv[(size_t)vy * VL + vx];
                        q = std::max(q, l);
                    }
            }
        if (!tAcceso.id) tAcceso = Dipinto(64, 64, [](K& c) { Alone(c, 32, 30, 30, "#ffd890", 0.7f); Rett(c, 24, 22, 16, 22, 5, "#5a4a3a"); Rett(c, 26, 25, 12, 15, 4, "#fff6c0", false); Tondo(c, 32, 33, 5, "#ffffff", false); Linea(c, 32, 22, 32, 15, 3, "#5a4a3a"); });
        for (int y = 0; y < g.A; y++)
            for (int x = 0; x < g.L; x++)
                if (luci[(size_t)y * g.L + x] > 0.5f && luci[(size_t)y * g.L + x] < 1.5f) arcade::Sprite(tAcceso, orig.x + (x + 0.5f) * cella, orig.y + (y + 0.5f) * cella, cella / 64.0f * 0.9f);
        auto Col = [&](int x, int y) { float a = buio * 0.93f * (1 - std::min(1.0f, lv[(size_t)y * VL + x])); return Color{ 2, 3, 14, (unsigned char)(a * 255) }; };
        for (int y = 0; y < g.A; y++)
            for (int x = 0; x < g.L; x++) {
                Rectangle r = { orig.x + x * cella, orig.y + y * cella, cella + 0.5f, cella + 0.5f };
                // DrawRectangleGradientEx: in alto a sinistra, in basso a sinistra, in basso a destra, in alto a destra
                DrawRectangleGradientEx(r, Col(x, y), Col(x, y + 1), Col(x + 1, y + 1), Col(x + 1, y));
            }
        // aloni caldi dei lumini accesi
        for (int y = 0; y < g.A; y++)
            for (int x = 0; x < g.L; x++) {
                float s = luci[(size_t)y * g.L + x];
                if (s <= 0) continue;
                Bagliore(orig.x + (x + 0.5f) * cella, orig.y + (y + 0.5f) * cella, cella * (s > 1.5f ? 1.6f : 0.55f), Hex(0xffc86a, 90));
            }
        Bagliore(e.x, e.y + cella * 0.2f, cella * 1.4f, Hex(0xfff08a, 110));
    }
};

}  // namespace
std::unique_ptr<GiocoArcade> CreaLumilla() { return std::unique_ptr<GiocoArcade>(new Lumilla()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaLumilla() { return sala::CreaLumilla(); }
}  // namespace arcade
