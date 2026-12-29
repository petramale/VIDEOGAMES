#include "ui.h"
#include "audio.h"
#include "progetto.h"
#include "caratteri_dati.h"
#include "rlgl.h"
#include <cmath>
#include <cstring>
#include <map>
#include <vector>

namespace Ui {
namespace {
float scala = 1;
Rectangle modale{ 0, 0, 0, 0 };
bool dentroModale = false;
std::string fuoco, bozza;     // campo con la tastiera e testo in modifica
bool fuocoUsato = false;      // il campo col fuoco e' stato disegnato in questo fotogramma
float lampeggio = 0;
}

// --- Controllo delle scritte -------------------------------------------------------------------
struct TestoDisegnato { Rectangle r, vis; std::string t; int strato; bool campo; };
static bool controllo = false;
static std::vector<TestoDisegnato> testiOra;
static std::vector<std::string> problemiFatti;
static int stratoTesti = 0;      // 0 pagina, 1 finestra modale, 2 aiuto
static bool dentroCampo = false;
struct Riquadro { Rectangle r; int strato; };
static std::vector<Riquadro> riquadriOra;
static std::vector<std::string> accorciati;
static std::vector<Rectangle> zoneOra;
static void Analizza();
static void RegistraRiquadro(Rectangle r);
static void RegistraAccorciato(const std::string& intero, Rectangle r) {
    if (controllo) accorciati.push_back(TextFormat("ACCORCIATO  \"%s\" a %d,%d (largo %d)", intero.size() > 60 ? (intero.substr(0, 57) + "...").c_str() : intero.c_str(), (int)r.x, (int)r.y, (int)r.width));
}

void Inizia(float s) {
    testiOra.clear();
    riquadriOra.clear();
    accorciati.clear();
    zoneOra.clear();
    stratoTesti = 0;
    scala = Limita(s, 0.7f, 2.5f);
    modale = { 0, 0, 0, 0 };
    dentroModale = false;
    if (!fuocoUsato) fuoco.clear();   // il campo non c'e' piu' (pannello chiuso)
    fuocoUsato = false;
    lampeggio += GetFrameTime();
}

float S() { return scala; }
int T() { return (int)(17 * scala); }
int TP() { return (int)(14 * scala); }

Color Fondo() { return Hex(0x0d0f24); }
Color Pannello() { return Hex(0x161a3a); }
Color Bordo() { return Hex(0x343c78); }
Color Accento() { return Hex(0xffd23f); }
Color TestoChiaro() { return Hex(0xe8ecff); }
Color TestoSpento() { return Hex(0x8a90c0); }
Color Selezione() { return Hex(0x2e3680); }

void ImpostaModale(Rectangle r) { modale = r; }
void ApriModale() { dentroModale = true; stratoTesti = std::max(stratoTesti, 1); }
void ChiudiModale() { dentroModale = false; }

bool MouseSu(Rectangle r) {
    Vector2 m = GetMousePosition();
    if (!CheckCollisionPointRec(m, r)) return false;
    if (!dentroModale && modale.width > 0 && CheckCollisionPointRec(m, modale)) return false;
    return true;
}

bool Cliccato(Rectangle r, int tasto) { return MouseSu(r) && IsMouseButtonPressed(tasto); }

// Carattere Outfit (SIL Open Font License, risorse/caratteri), incluso nell'eseguibile.
// Ogni dimensione si prepara la prima volta che serve, alla misura esatta in pixel: il testo
// resta nitido a ogni risoluzione della finestra.
static Font CaratterePer(int dim, bool forte) {
    static std::map<int, Font> cache[2];
    dim = std::max(6, std::min(160, dim));
    auto& c = cache[forte ? 1 : 0];
    auto it = c.find(dim);
    if (it != c.end()) return it->second;
    if (!IsWindowReady()) return GetFontDefault();
    const unsigned char* dati = forte ? OUTFIT_BOLD_TTF : OUTFIT_REGULAR_TTF;
    int n = forte ? (int)sizeof(OUTFIT_BOLD_TTF) : (int)sizeof(OUTFIT_REGULAR_TTF);
    std::vector<int> codici;
    for (int k = 32; k < 256; k++) if (k < 127 || k >= 160) codici.push_back(k);
    for (int k : { 0x2022, 0x2026, 0x2014, 0x2190, 0x2192, 0x2191, 0x2193, 0x20AC, 0x2019, 0x201C, 0x201D }) codici.push_back(k);
    Font f = LoadFontFromMemory(".ttf", dati, n, dim, codici.data(), (int)codici.size());
    if (f.texture.id == 0) f = GetFontDefault();
    else {
        SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
        // Ai caratteri piccoli raylib arrotonda per difetto la larghezza dello spazio e le
        // parole si attaccano ("Apriungioco" su schermi piccoli): lo spazio ha una misura minima.
        for (int i = 0; i < f.glyphCount; i++)
            if (f.glyphs[i].value == 32) f.glyphs[i].advanceX = std::max(f.glyphs[i].advanceX, (int)std::lround(dim * 0.28f));
    }
    c[dim] = f;
    return f;
}
static float Spaziatura(int dim) { return dim * 0.02f; }
// Outfit ha lettere piu' piccole del carattere di raylib: lo ingrandisco un po' perche' riempia lo stesso spazio.
static int Misura(int dim) { return (int)std::lround(dim * 1.14f); }

static void RegistraTesto(const std::string& t, float x, float y, int dim, bool forte);
void Testo(const std::string& t, float x, float y, Color c, int dim) {
    if (dim <= 0) dim = T();
    int m = Misura(dim);
    if (controllo && c.a > 40) RegistraTesto(t, x, y, dim, false);
    DrawTextEx(CaratterePer(m, false), t.c_str(), { std::round(x), std::round(y - dim * 0.08f) }, (float)m, Spaziatura(m), c);
}

void TestoForte(const std::string& t, float x, float y, Color c, int dim) {
    if (dim <= 0) dim = T();
    int m = Misura(dim);
    if (controllo && c.a > 40) RegistraTesto(t, x, y, dim, true);
    DrawTextEx(CaratterePer(m, true), t.c_str(), { std::round(x), std::round(y - dim * 0.08f) }, (float)m, Spaziatura(m), c);
}

int Larghezza(const std::string& t, int dim) {
    if (dim <= 0) dim = T();
    int m = Misura(dim);
    return (int)std::ceil(MeasureTextEx(CaratterePer(m, false), t.c_str(), (float)m, Spaziatura(m)).x);
}

int LarghezzaForte(const std::string& t, int dim) {
    if (dim <= 0) dim = T();
    int m = Misura(dim);
    return (int)std::ceil(MeasureTextEx(CaratterePer(m, true), t.c_str(), (float)m, Spaziatura(m)).x);
}

void TestoCentrato(const std::string& t, Rectangle r, Color c, int dim) {
    if (dim <= 0) dim = T();
    Testo(t, r.x + (r.width - Larghezza(t, dim)) / 2, r.y + (r.height - dim) / 2, c, dim);
}

float TestoACapo(const std::string& t, float x, float y, float larghezza, Color c, int dim, bool disegna) {
    if (dim <= 0) dim = T();
    float riga = dim * 1.3f, yy = y;
    std::string paragrafo;
    size_t inizio = 0;
    while (inizio <= t.size()) {
        size_t a = t.find('\n', inizio);
        paragrafo = t.substr(inizio, a == std::string::npos ? std::string::npos : a - inizio);
        std::string linea, parola;
        for (size_t i = 0; i <= paragrafo.size(); i++) {
            char ch = i < paragrafo.size() ? paragrafo[i] : ' ';
            if (ch != ' ') { parola += ch; continue; }
            std::string prova = linea.empty() ? parola : linea + " " + parola;
            if (!linea.empty() && Larghezza(prova, dim) > larghezza) {
                if (disegna) Testo(linea, x, yy, c, dim);
                yy += riga;
                linea = parola;
            } else linea = prova;
            parola.clear();
        }
        if (disegna) Testo(linea, x, yy, c, dim);
        yy += riga;
        if (a == std::string::npos) break;
        inizio = a + 1;
    }
    return yy - y;
}


// Adatta un testo a una larghezza: prima lo rimpicciolisce un po', poi, se non basta, lo accorcia con "...".
// 'accorciato' dice se si e' dovuto tagliare (allora il testo intero va nel riquadro d'aiuto).
static std::string Adatta(const std::string& testo, float max, int& dim, bool& accorciato) {
    accorciato = false;
    std::string t = testo;
    if (max <= 0) { accorciato = !t.empty(); return std::string(); }
    int minimo = std::max(8, (int)(dim * 0.82f));
    while (dim > minimo && Larghezza(t, dim) > max) dim--;
    if (Larghezza(t, dim) <= max) return t;
    accorciato = true;
    while (!t.empty() && Larghezza(t + "...", dim) > max) {
        t.pop_back();
        while (!t.empty() && ((unsigned char)t.back() & 0xC0) == 0x80) t.pop_back();   // non spezzare le lettere accentate
    }
    while (!t.empty() && t.back() == ' ') t.pop_back();
    return t + "...";
}

// --- Help contestuale -------------------------------------------------------------------------
static std::string aiutoProssimo, aiutoOra, aiutoPrima;

void TestoAdattato(const std::string& t, float x, float y, float larghezza, Color c, int dim, bool forte) {
    if (dim <= 0) dim = T();
    bool corto = false;
    std::string v = Adatta(t, larghezza, dim, corto);
    if (forte) TestoForte(v, x, y, c, dim); else Testo(v, x, y, c, dim);
    if (corto) {
        RegistraAccorciato(t, { x, y, larghezza, (float)dim });
        if (MouseSu({ x, y, larghezza, (float)dim * 1.3f }) && aiutoOra.empty()) aiutoOra = t;
    }
}
static float tAiuto = 0;

void Aiuto(const std::string& testo) { aiutoProssimo = testo; }

void Suggerimento(Rectangle r, const std::string& testo) {
    if (!testo.empty() && MouseSu(r)) aiutoOra = testo;
}

// Ogni controllo si registra: se il mouse ci sta sopra, la sua spiegazione diventa quella da mostrare.
static void Registra(Rectangle r, const std::string& etichetta) {
    std::string t = aiutoProssimo;
    aiutoProssimo.clear();
    if (t.empty()) { const char* sp = Spiegazione(etichetta); if (sp) t = sp; }
    Suggerimento(r, t);
}

// Ritagli annidati: un campo dentro un pannello che scorre ritaglia solo la sua parte
// e poi rimette il ritaglio del pannello (raylib da solo ne conosce uno).
static std::vector<Rectangle> ritagli;
static void ApplicaRitaglio() {
    if (ritagli.empty()) { EndScissorMode(); return; }
    const Rectangle& r = ritagli.back();
    BeginScissorMode((int)r.x, (int)r.y, (int)std::max(0.0f, r.width), (int)std::max(0.0f, r.height));
}
void Ritaglia(int x, int y, int w, int h) {
    Rectangle r = { (float)x, (float)y, (float)std::max(0, w), (float)std::max(0, h) };
    if (!ritagli.empty()) {
        const Rectangle& p = ritagli.back();
        float x0 = std::max(r.x, p.x), y0 = std::max(r.y, p.y);
        float x1 = std::min(r.x + r.width, p.x + p.width), y1 = std::min(r.y + r.height, p.y + p.height);
        r = { x0, y0, std::max(0.0f, x1 - x0), std::max(0.0f, y1 - y0) };
    }
    ritagli.push_back(r);
    ApplicaRitaglio();
}
void FineRitaglio() {
    if (!ritagli.empty()) ritagli.pop_back();
    ApplicaRitaglio();
}

void DisegnaAiuto() {
    if (!ritagli.empty()) {   // sicurezza: nessun ritaglio resta aperto da un fotogramma all'altro
        static int avvisi = 0;
        if (avvisi++ < 5) TraceLog(LOG_WARNING, "Ui: %d ritagli rimasti aperti", (int)ritagli.size());
        ritagli.clear(); EndScissorMode();
    }
    if (!aiutoOra.empty() && aiutoOra == aiutoPrima) tAiuto += GetFrameTime(); else tAiuto = 0;
    aiutoPrima = aiutoOra;
    aiutoOra.clear();
    if (aiutoPrima.empty() || tAiuto < 0.45f || IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return;
    stratoTesti = 2;
    float s = S(), larg = 340 * s, pad = 9 * s;
    int dim = TP();
    float h = TestoACapo(aiutoPrima, 0, 0, larg, WHITE, dim, false) + 2 * pad;
    float w = std::min(larg, (float)Larghezza(aiutoPrima, dim)) + 2 * pad;
    Vector2 m = GetMousePosition();
    float x = m.x + 16 * s, y = m.y + 22 * s;
    if (x + w > GetScreenWidth() - 4) x = GetScreenWidth() - 4 - w;
    if (y + h > GetScreenHeight() - 4) y = m.y - h - 8 * s;
    float k = Limita((tAiuto - 0.45f) * 6, 0, 1);
    Rectangle r = { std::max(4.0f, x), std::max(4.0f, y), w, h };
    DrawRectangleRounded({ r.x + 3 * s, r.y + 4 * s, r.width, r.height }, 0.2f, 6, Hex(0x000000, (unsigned char)(90 * k)));
    DrawRectangleRounded(r, 0.2f, 6, Hex(0x1b2050, (unsigned char)(245 * k)));
    DrawRectangleRoundedLinesEx(r, 0.2f, 6, std::max(1.0f, s), ConAlfa(Accento(), k));
    TestoACapo(aiutoPrima, r.x + pad, r.y + pad, larg, ConAlfa(WHITE, k), dim, true);
}
bool Pulsante(Rectangle r, const std::string& testo, bool attivo, bool abilitato) {
    Registra(r, testo);
    bool sopra = abilitato && MouseSu(r);
    Color fondo = attivo ? Selezione() : sopra ? Hex(0x252b5c) : Pannello();
    DrawRectangleRounded(r, 0.25f, 6, fondo);
    DrawRectangleRoundedLinesEx(r, 0.25f, 6, std::max(1.0f, scala), attivo || sopra ? Accento() : Bordo());
    // Testo troppo lungo: prima si rimpicciolisce un po', poi si accorcia con "..." e il nome intero
    // compare fermando il mouse sopra (niente forbici: il pulsante puo' stare in un pannello che ne usa gia').
    RegistraRiquadro(r);
    int dim = TP();
    bool corto = false;
    std::string t = Adatta(testo, r.width - 10 * scala, dim, corto);
    if (corto) { RegistraAccorciato(testo, r); if (MouseSu(r) && aiutoOra.empty()) aiutoOra = testo; }
    TestoCentrato(t, r, abilitato ? (attivo ? WHITE : TestoChiaro()) : TestoSpento(), dim);
    bool premuto = sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (premuto) { gAudio.Suona(Effetto::Menu, 0.35f); TogliFuoco(); }
    return premuto;
}

bool StaScrivendo() { return !fuoco.empty(); }
void TogliFuoco() { fuoco.clear(); }
void DaiFuoco(const std::string& id) { fuoco = id; bozza.clear(); fuocoUsato = true; lampeggio = 0; }
std::string Fuoco() { return fuoco; }
void TieniFuoco(const std::string& id) { if (fuoco == id) fuocoUsato = true; }
void TestiDiCampo(bool si) { dentroCampo = si; }

bool Campo(const std::string& id, Rectangle r, std::string& testo, size_t massimo) {
    bool mio = fuoco == id;
    bool confermato = false;
    if (mio) fuocoUsato = true;
    if (!mio && Cliccato(r)) { fuoco = id; bozza = testo; mio = true; fuocoUsato = true; lampeggio = 0; }
    else if (mio && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(GetMousePosition(), r)) {
        // Clic altrove: conferma.
        if (bozza != testo) { testo = bozza; confermato = true; }
        fuoco.clear(); mio = false;
    }
    if (mio) {
        int c;
        while ((c = GetCharPressed()) > 0)
            if (c >= 32 && bozza.size() < massimo) {
                // UTF-8 per le lettere accentate.
                int n = 0;
                const char* u = CodepointToUTF8(c, &n);
                bozza.append(u, n);
            }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !bozza.empty()) {
            size_t i = bozza.size() - 1;
            while (i > 0 && ((unsigned char)bozza[i] & 0xC0) == 0x80) i--;   // toglie un carattere intero
            bozza.erase(i);
        }
        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if (ctrl && IsKeyPressed(KEY_V)) {
            const char* incolla = GetClipboardText();
            if (incolla) for (const char* p = incolla; *p && bozza.size() < massimo; p++) if (*p != '\n' && *p != '\r') bozza += *p;
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_TAB)) {
            if (bozza != testo) { testo = bozza; confermato = true; }
            fuoco.clear(); mio = false;
        } else if (IsKeyPressed(KEY_ESCAPE)) { fuoco.clear(); mio = false; }
    }
    bool sopra = MouseSu(r);
    DrawRectangleRec(r, mio ? Hex(0x0a0c1e) : Hex(0x10132c));
    DrawRectangleLinesEx(r, std::max(1.0f, scala), mio ? Accento() : sopra ? Hex(0x5a64b0) : Bordo());
    const std::string& mostra = mio ? bozza : testo;
    RegistraRiquadro(r);
    Ritaglia((int)r.x + 2, (int)r.y, (int)r.width - 4, (int)r.height);
    int dim = TP();
    // Fermo (non si sta scrivendo) e troppo lungo: un po' piu' piccolo, poi si vede l'inizio e il resto nell'aiuto.
    if (!mio) while (dim > std::max(8, (int)(TP() * 0.82f)) && Larghezza(mostra, dim) > r.width - 12 * scala) dim--;
    if (!mio && Larghezza(mostra, dim) > r.width - 12 * scala) {
        RegistraAccorciato(mostra, r);
        if (MouseSu(r) && aiutoOra.empty()) aiutoOra = mostra;
    }
    float w = (float)Larghezza(mostra, dim);
    float x = r.x + 6 * scala;
    if (mio && w > r.width - 14 * scala) x -= w - (r.width - 14 * scala);   // si vede la fine mentre si scrive
    dentroCampo = true;
    Testo(mostra, x, r.y + (r.height - dim) / 2, TestoChiaro(), dim);
    dentroCampo = false;
    if (mio && std::fmod(lampeggio, 1.0f) < 0.6f) DrawRectangle((int)(x + w + 2), (int)(r.y + 4 * scala), (int)std::max(1.0f, 2 * scala), (int)(r.height - 8 * scala), Accento());
    FineRitaglio();
    return confermato;
}

// Etichetta a sinistra di un controllo: non deve mai finire sotto il controllo.
static void Etichetta(const std::string& etichetta, Rectangle r, float spazio) {
    int dim = TP();
    bool corto = false;
    std::string t = Adatta(etichetta, spazio - 6 * scala, dim, corto);
    if (corto) {
        RegistraAccorciato(etichetta, { r.x, r.y, spazio, r.height });
        if (MouseSu({ r.x, r.y, spazio, r.height }) && aiutoOra.empty()) aiutoOra = etichetta;
    }
    Testo(t, r.x, r.y + (r.height - dim) / 2, TestoSpento(), dim);
}

bool Numero(const std::string& id, Rectangle r, const std::string& etichetta, float& v, float minimo, float massimo,
            float passo, const char* formato) {
    Registra(r, etichetta);
    int dim = TP();
    (void)dim;
    float le = etichetta.empty() ? 0 : r.width * 0.45f;
    if (le > 0) Etichetta(etichetta, r, le);
    float b = std::min(r.height, (r.width - le) * 0.3f);
    Rectangle meno = { r.x + le, r.y, b, r.height }, piu = { r.x + r.width - b, r.y, b, r.height };
    Rectangle valore = { meno.x + b + 2, r.y, std::max(0.0f, r.width - le - 2 * b - 4), r.height };
    bool cambiato = false;
    float vecchio = v;
    if (Pulsante(meno, "-")) v -= passo;
    if (Pulsante(piu, "+")) v += passo;
    std::string testo = TextFormat(formato, v);
    if (Campo(id, valore, testo, 16)) v = (float)std::atof(testo.c_str());
    v = Limita(v, minimo, massimo);
    if (v != vecchio) cambiato = true;
    return cambiato;
}

bool NumeroIntero(const std::string& id, Rectangle r, const std::string& etichetta, int& v, int minimo, int massimo) {
    float f = (float)v;
    bool c = Numero(id, r, etichetta, f, (float)minimo, (float)massimo, 1, "%.0f");
    v = (int)std::round(f);
    return c;
}

bool Interruttore(Rectangle r, const std::string& etichetta, bool& v) {
    Registra(r, etichetta);
    int dim = TP();
    float h = r.height * 0.7f, w = h * 1.8f;
    Rectangle tasto = { r.x + r.width - w, r.y + (r.height - h) / 2, w, h };
    (void)dim;
    RegistraRiquadro(tasto);
    Etichetta(etichetta, r, r.width - w - 4 * scala);
    bool sopra = MouseSu(r);
    DrawRectangleRounded(tasto, 1, 8, v ? Hex(0x3aa860) : Hex(0x2a2f50));
    DrawRectangleRoundedLinesEx(tasto, 1, 8, std::max(1.0f, scala), sopra ? Accento() : Bordo());
    DrawCircleV({ v ? tasto.x + w - h / 2 : tasto.x + h / 2, tasto.y + h / 2 }, h * 0.38f, WHITE);
    if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { v = !v; gAudio.Suona(Effetto::Menu, 0.35f); return true; }
    return false;
}

bool Scelta(Rectangle r, const std::string& etichetta, int& v, const std::vector<std::string>& voci) {
    Registra(r, etichetta);
    if (voci.empty()) return false;
    int dim = TP();
    float le = etichetta.empty() ? 0 : r.width * 0.45f;
    // Voce lunga e etichetta corta: la voce si prende un po' dello spazio dell'etichetta.
    if (le > 0) {
        float serve = Larghezza(voci[((v % (int)voci.size()) + (int)voci.size()) % (int)voci.size()], dim) + 10 * scala + 2 * std::min(r.height, (r.width - le) * 0.25f) + 4;
        if (serve > r.width - le) le = std::max(std::min(le, (float)Larghezza(etichetta, dim) + 12 * scala), std::max(r.width * 0.25f, r.width - serve));
    }
    if (le > 0) Etichetta(etichetta, r, le);
    float b = std::min(r.height, (r.width - le) * 0.25f);
    Rectangle sx = { r.x + le, r.y, b, r.height }, dx = { r.x + r.width - b, r.y, b, r.height };
    Rectangle centro = { sx.x + b + 2, r.y, r.width - le - 2 * b - 4, r.height };
    int n = (int)voci.size(), vecchio = v;
    if (Pulsante(sx, "<")) v = (v + n - 1) % n;
    if (Pulsante(dx, ">")) v = (v + 1) % n;
    if (MouseSu(centro)) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) v = (v + 1) % n;
    }
    v = (v % n + n) % n;
    DrawRectangleRec(centro, Hex(0x10132c));
    DrawRectangleLinesEx(centro, std::max(1.0f, scala), MouseSu(centro) ? Hex(0x5a64b0) : Bordo());
    // Una voce lunga si rimpicciolisce un po' e, se non basta, si accorcia con "..."
    // (il nome intero compare nel riquadro d'aiuto quando ci si ferma sopra).
    RegistraRiquadro(centro);
    int d = dim;
    bool corto = false;
    std::string voce = Adatta(voci[v], centro.width - 10 * scala, d, corto);
    if (corto) {
        RegistraAccorciato(voci[v], centro);
        if (MouseSu(centro)) aiutoOra = etichetta.empty() ? voci[v] : etichetta + ": " + voci[v];
    }
    Ritaglia((int)centro.x, (int)centro.y, (int)centro.width, (int)centro.height);
    TestoCentrato(voce, centro, TestoChiaro(), d);
    FineRitaglio();
    return v != vecchio;
}

bool Colore(const std::string& id, Rectangle r, const std::string& etichetta, Color& c) {
    Registra(r, etichetta);
    int dim = TP();
    (void)dim;
    float le = etichetta.empty() ? 0 : r.width * 0.45f;
    if (le > 0) Etichetta(etichetta, r, le);
    Rectangle campione = { r.x + le, r.y, r.height * 1.4f, r.height };
    DrawRectangleRec(campione, c);
    DrawRectangleLinesEx(campione, std::max(1.0f, scala), Bordo());
    std::string testo = ColoreInTesto(c);
    Rectangle campo = { campione.x + campione.width + 4, r.y, r.width - le - campione.width - 4, r.height };
    if (Campo(id, campo, testo, 7)) return TestoInColore(testo, c);
    return false;
}


// --- Controllo delle scritte -------------------------------------------------------------------
void ControllaTesti(bool attivo) { controllo = attivo; }
void ZonaTesti(Rectangle r) { if (controllo) zoneOra.push_back(r); }
std::vector<std::string> ProblemiTesti() { Analizza(); return problemiFatti; }

static void RegistraRiquadro(Rectangle r) {
    if (!controllo || rlGetActiveFramebuffer() != 0) return;
    if (!ritagli.empty()) {   // la parte nascosta dal ritaglio non conta
        const Rectangle& p = ritagli.back();
        float x0 = std::max(r.x, p.x), y0 = std::max(r.y, p.y);
        float x1 = std::min(r.x + r.width, p.x + p.width), y1 = std::min(r.y + r.height, p.y + p.height);
        if (x1 <= x0 || y1 <= y0) return;
        r = { x0, y0, x1 - x0, y1 - y0 };
    }
    riquadriOra.push_back({ r, stratoTesti });
}

static void RegistraTesto(const std::string& t, float x, float y, int dim, bool forte) {
    if (t.empty() || t.find_first_not_of(' ') == std::string::npos) return;
    if (rlGetActiveFramebuffer() != 0) return;   // scritte dentro un'immagine (anteprima del gioco): non sono sullo schermo
    float w = (float)(forte ? LarghezzaForte(t, dim) : Larghezza(t, dim));
    Rectangle r = { x, y, w, (float)dim };
    Rectangle vis = r;
    if (!ritagli.empty()) {
        const Rectangle& p = ritagli.back();
        float x0 = std::max(r.x, p.x), y0 = std::max(r.y, p.y);
        float x1 = std::min(r.x + r.width, p.x + p.width), y1 = std::min(r.y + r.height, p.y + p.height);
        vis = { x0, y0, std::max(0.0f, x1 - x0), std::max(0.0f, y1 - y0) };
    }
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    {
        float x0 = std::max(vis.x, 0.0f), y0 = std::max(vis.y, 0.0f);
        float x1 = std::min(vis.x + vis.width, W), y1 = std::min(vis.y + vis.height, H);
        vis = { x0, y0, std::max(0.0f, x1 - x0), std::max(0.0f, y1 - y0) };
    }
    testiOra.push_back({ r, vis, t, stratoTesti, dentroCampo });
}

static std::string Corto(const std::string& t) { return t.size() > 50 ? t.substr(0, 47) + "..." : t; }

static void Analizza() {
    problemiFatti = accorciati;
    auto& v = testiOra;
    // Scritte che escono dalla loro parte di finestra (per esempio finiscono sotto la chat).
    for (const auto& a : v) {
        if (a.vis.width <= 0 || a.strato != 0) continue;
        Rectangle t = { a.vis.x + 2, a.vis.y + a.vis.height * 0.3f, std::max(0.0f, a.vis.width - 4), a.vis.height * 0.4f };
        for (const auto& z : zoneOra) {
            bool inizia = t.x >= z.x && t.x < z.x + z.width && t.y >= z.y && t.y < z.y + z.height;
            bool esce = t.x + t.width > z.x + z.width + 1 || t.y + t.height > z.y + z.height + 1;
            if (inizia && esce) {
                problemiFatti.push_back(TextFormat("ESCE DAL PANNELLO  \"%s\" a %d,%d (pannello fino a %d,%d)", Corto(a.t).c_str(), (int)a.r.x, (int)a.r.y,
                                                   (int)(z.x + z.width), (int)(z.y + z.height)));
                break;
            }
        }
    }
    // Scritte che finiscono in parte sopra un controllo (pulsante, campo, scelta, interruttore) senza starci dentro.
    for (const auto& a : v) {
        if (a.vis.width <= 0 || a.campo || a.vis.height < a.r.height * 0.6f) continue;
        Rectangle t = { a.vis.x + 1, a.vis.y + a.vis.height * 0.25f, std::max(0.0f, a.vis.width - 2), a.vis.height * 0.5f };
        for (const auto& q : riquadriOra) {
            if (q.strato != a.strato) continue;
            bool tocca = t.x < q.r.x + q.r.width && t.x + t.width > q.r.x && t.y < q.r.y + q.r.height && t.y + t.height > q.r.y;
            bool dentro = t.x >= q.r.x - 1 && t.x + t.width <= q.r.x + q.r.width + 1 && t.y >= q.r.y - 1 && t.y + t.height <= q.r.y + q.r.height + 1;
            if (tocca && !dentro) {
                problemiFatti.push_back(TextFormat("SOPRA UN CONTROLLO  \"%s\" a %d,%d (controllo %d,%d %dx%d)", Corto(a.t).c_str(), (int)a.r.x, (int)a.r.y,
                                                   (int)q.r.x, (int)q.r.y, (int)q.r.width, (int)q.r.height));
                break;
            }
        }
    }
    for (size_t i = 0; i < v.size(); i++) {
        const auto& a = v[i];
        if (a.vis.width <= 0 || a.vis.height <= 0) continue;   // tutto fuori dal ritaglio: scorre fuori vista
        // Tagliato: si vede solo una parte in larghezza (non conta il campo di testo, che scorre apposta)
        // oppure meno della meta' in altezza (riga a meta' in un elenco che scorre: normale, non si segnala).
        if (!a.campo && a.vis.height >= a.r.height * 0.6f && a.vis.width < a.r.width - 3)
            problemiFatti.push_back(TextFormat("TAGLIATO  \"%s\" (si vede %d px su %d) a %d,%d", Corto(a.t).c_str(), (int)a.vis.width, (int)a.r.width, (int)a.r.x, (int)a.r.y));
        for (size_t k = i + 1; k < v.size(); k++) {
            const auto& b = v[k];
            if (b.strato != a.strato || b.vis.width <= 0) continue;
            if (a.t == b.t && std::fabs(a.r.x - b.r.x) < 4 && std::fabs(a.r.y - b.r.y) < 4) continue;   // ombra
            float x0 = std::max(a.vis.x, b.vis.x), y0 = std::max(a.vis.y + a.vis.height * 0.2f, b.vis.y + b.vis.height * 0.2f);
            float x1 = std::min(a.vis.x + a.vis.width, b.vis.x + b.vis.width), y1 = std::min(a.vis.y + a.vis.height * 0.9f, b.vis.y + b.vis.height * 0.9f);
            if (x1 - x0 > 3 && y1 - y0 > 2)
                problemiFatti.push_back(TextFormat("SOVRAPPOSTI  \"%s\" (%d,%d)  e  \"%s\" (%d,%d)", Corto(a.t).c_str(), (int)a.r.x, (int)a.r.y,
                                                   Corto(b.t).c_str(), (int)b.r.x, (int)b.r.y));
        }
    }
}

}
