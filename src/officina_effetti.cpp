// Sezione "Effetti speciali" dell'officina: il catalogo dei 30 effetti realistici (fuoco, lava,
// pioggia, fulmini, nebbia, terremoto, portali...), l'anteprima dal vivo dentro la mappa vera del
// gioco (con luci, suoni e colore della scena), le manopole di ogni effetto e la pianta della mappa
// dove si posano, si spostano e si allargano trascinandoli.
// Gli effetti posati si salvano nella mappa (Mappa::effetti); la Logica li accende e li spegne.
#include "officina.h"
#include "effetti.h"
#include "audio.h"
#include "sistema.h"
#include "ui.h"
#include <algorithm>
#include <cmath>

namespace {

struct ColonnaFx {
    Rectangle area;
    float y, s, scorri;
    ColonnaFx(Rectangle a, float sc, float scorrimento) : area(a), y(a.y - scorrimento), s(sc), scorri(scorrimento) {}
    Rectangle Riga(float h) { Rectangle r = { area.x, y, area.width, h * s }; y += h * s + 6 * s; return r; }
    bool Vede(Rectangle r) const { return r.y >= area.y - 1 && r.y + r.height <= area.y + area.height + 1; }
    void Sezione(const std::string& t) {
        y += 6 * s;
        Rectangle r = { area.x, y, area.width, 20 * s };
        if (Vede(r)) { Ui::Testo(t, area.x, y, Ui::Accento(), Ui::TP()); DrawLineEx({ area.x, y + 19 * s }, { area.x + area.width, y + 19 * s }, 1, Ui::Bordo()); }
        y += 26 * s;
    }
    float Altezza() const { return y + scorri - area.y; }
};

// Cursore da trascinare (anche con la rotella): per le manopole degli effetti.
std::string gCursorePreso;
bool Cursore(const std::string& id, Rectangle r, const std::string& etichetta, float& v, float lo, float hi, const char* formato) {
    float s = Ui::S();
    Ui::Testo(etichetta, r.x, r.y, Ui::TestoChiaro(), Ui::TP());
    std::string val = TextFormat(formato, v);
    Ui::Testo(val, r.x + r.width - Ui::Larghezza(val, Ui::TP()), r.y, WHITE, Ui::TP());
    Rectangle barra = { r.x + 6 * s, r.y + r.height - 11 * s, r.width - 12 * s, 6 * s };
    float k = Limita((v - lo) / (hi - lo), 0, 1);
    DrawRectangleRounded(barra, 1, 6, Hex(0x262b55));
    DrawRectangleRounded({ barra.x, barra.y, barra.width * k, barra.height }, 1, 6, Ui::Accento());
    if (lo < 0 && hi > 0) { float z = barra.x + barra.width * (-lo / (hi - lo)); DrawLineEx({ z, barra.y - 3 * s }, { z, barra.y + barra.height + 3 * s }, 1, Hex(0xffffff, 90)); }
    Vector2 pomo = { barra.x + barra.width * k, barra.y + barra.height / 2 };
    bool preso = gCursorePreso == id;
    Rectangle presa = { r.x, r.y + r.height * 0.35f, r.width, r.height * 0.65f };
    DrawCircleV(pomo, (preso || Ui::MouseSu(presa) ? 8.5f : 7) * s, WHITE);
    DrawCircleV(pomo, 4 * s, Ui::Accento());
    float nuovo = v;
    if (Ui::Cliccato(presa)) { gCursorePreso = id; preso = true; }
    if (preso) {
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) gCursorePreso.clear();
        else nuovo = lo + Limita((GetMousePosition().x - barra.x) / barra.width, 0, 1) * (hi - lo);
    } else if (Ui::MouseSu(r)) {
        float rot = GetMouseWheelMove();
        if (rot != 0) nuovo = Limita(v + rot * (hi - lo) / 40, lo, hi);
    }
    nuovo = std::round(nuovo * 100) / 100;
    if (std::fabs(nuovo - v) > 0.0001f) { v = nuovo; return true; }
    return false;
}

bool Pieno(char c) { return c != ' ' && c != '^' && c != '.' && c != 0; }

// Il primo terreno sotto il punto p (o p stesso se sotto c'e' il vuoto).
Vector2 TerrenoSotto(const Mappa& m, Vector2 p) {
    int tx = (int)std::floor(p.x / TILE);
    if (tx < 0 || tx >= m.larghezza) return p;
    for (int ty = std::max(0, (int)std::floor(p.y / TILE)); ty < m.altezza; ty++)
        if (Pieno(m.Casella(tx, ty))) return { p.x, (float)ty * TILE };
    return p;
}

const char* SpiegaForma(FormaFx f) {
    switch (f) {
        case FormaFx::Zona: return "Occupa un riquadro della mappa: trascinalo e allargalo nella scena o nella pianta qui sotto.";
        case FormaFx::Punto: return "Nasce in un punto (la base del riquadro) e resta acceso.";
        case FormaFx::Scena: return "Copre tutta la mappa: basta posarlo una volta.";
        default: return "Istantaneo: dura qualche secondo. Si fa partire dalla Logica, oppure da solo ogni tot secondi.";
    }
}

// Piccola icona disegnata per ogni effetto: colore naturale e un segno della famiglia.
void IconaFx(int tipo, Rectangle r, float t) {
    const InfoFx& inf = InfoEffetto(tipo);
    float cx = r.x + r.width / 2, cy = r.y + r.height / 2, u = r.height / 16;
    Color c = inf.colore;
    DrawRectangleRec(r, Hex(0x0c0f26));
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient((int)cx, (int)cy, 8 * u, ConAlfa(c, 0.45f), ConAlfa(c, 0));
    EndBlendMode();
    switch (inf.famiglia) {
        case 0: {   // fiamma
            float f = std::sin(t * 9 + tipo) * 0.6f * u;
            DrawTriangle({ cx + f, cy - 6 * u }, { cx - 4 * u, cy + 5 * u }, { cx + 4 * u, cy + 5 * u }, c);
            DrawTriangle({ cx - f * 0.5f, cy - 2 * u }, { cx - 2 * u, cy + 5 * u }, { cx + 2 * u, cy + 5 * u }, Hex(0xfff0a0));
            break;
        }
        case 1:     // gocce
            for (int k = 0; k < 3; k++) {
                float yy = std::fmod(t * 14 * u + k * 5 * u, 12 * u) - 6 * u;
                DrawLineEx({ cx - 4 * u + k * 4 * u, cy + yy }, { cx - 4.6f * u + k * 4 * u, cy + yy + 3 * u }, 1.4f * u, c);
            }
            break;
        case 2:     // folate
            for (int k = 0; k < 3; k++) {
                float yy = cy - 4 * u + k * 4 * u, sp = std::sin(t * 3 + k) * 1.5f * u;
                DrawLineEx({ cx - 6 * u + sp, yy }, { cx + 4 * u + sp, yy }, 1.2f * u, c);
            }
            if (inf.forma == FormaFx::Colpo) DrawLineStrip(std::vector<Vector2>{ { cx + u, cy - 7 * u }, { cx - 2 * u, cy }, { cx + 2 * u, cy }, { cx - u, cy + 7 * u } }.data(), 4, WHITE);
            break;
        case 3:     // rocce
            DrawPoly({ cx - 2 * u, cy + 2 * u }, 6, 4 * u, t * 20, c);
            DrawPoly({ cx + 3.5f * u, cy + 3 * u }, 5, 2.5f * u, -t * 30, Hex(0xa89478));
            break;
        case 4:     // magia: stella che gira
            DrawPoly({ cx, cy }, 4, 6 * u, t * 60, c);
            DrawPoly({ cx, cy }, 4, 3 * u, -t * 90, WHITE);
            break;
        default:    // atmosfera: sole e raggi
            DrawCircleV({ cx, cy }, 3 * u, c);
            for (int k = 0; k < 8; k++) {
                float a = k * PI / 4 + t * 0.6f;
                DrawLineEx({ cx + std::cos(a) * 4.5f * u, cy + std::sin(a) * 4.5f * u }, { cx + std::cos(a) * 7 * u, cy + std::sin(a) * 7 * u }, u, c);
            }
            break;
    }
}

Color ColoreCasella(char c) {
    switch (c) {
        case '#': return Hex(0x5b7a3c);
        case '=': return Hex(0x767c8e);
        case '-': return Hex(0xb08850);
        case '^': return Hex(0xd04848);
        case '.': return Hex(0xffd23f);
        default: return Hex(0x6a7090);
    }
}

std::string TestoEffetto(int tipo, int variante) {
    const InfoFx& inf = InfoEffetto(tipo);
    std::string t = inf.chiave;
    if (variante >= 0 && variante < (int)inf.varianti.size()) t += std::string(":") + inf.varianti[variante];
    return t;
}

} // namespace

// --- Anteprima dal vivo ----------------------------------------------------------------------------

void Officina::ChiudiAnteprimaFx() {
    delete giocoFx;
    giocoFx = nullptr;
    fxIdProva = -1;
    fxFirma.clear();
    fxChiaveAnteprima.clear();
    MotoreEffetti::Silenzio();
}

void Officina::PreparaAnteprimaFx() {
    ChiudiAnteprimaFx();
    if (progetto.EArcade() || progetto.mondo.mappe.empty()) return;
    fxMappa = std::max(0, std::min(fxMappa, (int)progetto.mondo.mappe.size() - 1));
    ProgettoGioco p = progetto;
    p.regole.clear();   // niente messaggi o dialoghi nell'anteprima
    p.mondo.mappaIniziale = fxMappa;
    Gioco* g = new Gioco();
    g->mostraHud = false;
    g->mostraEsito = false;
    std::string errore;
    if (!g->CaricaProgetto(p, errore)) { delete g; Avvisa("Anteprima non disponibile: " + errore); return; }
    g->cicloGiorno = false;
    g->telecameraLibera = true;
    g->puntoTelecamera = fxFuoco;
    giocoFx = g;
    fxChiaveAnteprima = ChiaveAnteprimaFx();
}

std::string Officina::ChiaveAnteprimaFx() const {
    // Se cambia il gioco aperto, la mappa o le sue caselle, l'anteprima si ricarica.
    std::string k = percorso + "|" + progetto.mondo.titolo + "|" + std::to_string(progetto.mondo.mappe.size()) + "|" + std::to_string(fxMappa);
    if (fxMappa < (int)progetto.mondo.mappe.size()) {
        const Mappa& m = progetto.mondo.mappe[fxMappa];
        size_t h = 1469598103934665603ull;
        for (auto& riga : m.caselle) for (char c : riga) h = (h ^ (unsigned char)c) * 1099511628211ull;
        k += "|" + std::to_string(h) + "|" + std::to_string(m.oggetti.size()) + "|" + std::to_string(m.tema) + "|" + m.scenarioLibreria;
    }
    return k;
}

// --- La sezione ------------------------------------------------------------------------------------

void Officina::SezioneEffetti(Rectangle r, float dt) {
    float s = Ui::S();
    if (progetto.mondo.mappe.empty()) {
        Ui::TestoACapo("Questo gioco non ha mappe: crea una mappa nella sezione Mondi, poi torna qui a posare gli effetti.",
                       r.x + 40 * s, r.y + 60 * s, r.width - 80 * s, Ui::TestoSpento(), Ui::T());
        return;
    }
    fxMappa = std::max(0, std::min(fxMappa, (int)progetto.mondo.mappe.size() - 1));
    Mappa& mappa = progetto.mondo.mappe[fxMappa];
    auto& lista = mappa.effetti;
    if (fxScelto >= (int)lista.size()) fxScelto = (int)lista.size() - 1;
    if (fxFuoco.x <= 0 && fxFuoco.y <= 0) fxFuoco = { mappa.partenza.x + 90, mappa.partenza.y - 4 };
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        fxRicordato = false;
        if (fxMondoDaPassare) { MondoCambiato(); fxMondoDaPassare = false; }
    }
    // Prima di ogni modifica: una sola voce di "annulla" per ogni trascinamento.
    auto Prima = [&]() {
        if (!fxRicordato) { Ricorda(); fxRicordato = true; }
        modificato = true;
        fxMondoDaPassare = true;
    };
    if (fxTipoProva != fxCatalogo) { fxProva = ParamPredefiniti(fxCatalogo); fxTipoProva = fxCatalogo; if (giocoFx && fxIdProva >= 0) giocoFx->fx.Ferma(fxIdProva); fxIdProva = -1; }

    Rectangle sx = { r.x, r.y, 262 * s, r.height };
    Rectangle dx = { r.x + r.width - 350 * s, r.y, 350 * s, r.height };
    Rectangle centro = { sx.x + sx.width, r.y, dx.x - sx.x - sx.width, r.height };

    // --- Catalogo a sinistra, per famiglie ---
    DrawRectangleRec(sx, Ui::Pannello());
    DrawLineEx({ sx.x + sx.width, sx.y }, { sx.x + sx.width, sx.y + sx.height }, 1, Ui::Bordo());
    Ui::Testo("CATALOGO  (30 effetti)", sx.x + 10 * s, sx.y + 8 * s, Ui::Accento(), Ui::TP());
    Rectangle elenco = { sx.x, sx.y + 32 * s, sx.width, sx.height - 32 * s };
    float hv = 40 * s, hf = 26 * s;
    float totale = FamiglieEffetti().size() * hf + NumeroEffetti() * (hv + 3 * s);
    if (Ui::MouseSu(elenco)) scorriCatalogoFx -= GetMouseWheelMove() * 60 * s;
    scorriCatalogoFx = Limita(scorriCatalogoFx, 0, std::max(0.0f, totale - elenco.height + 10 * s));
    Ui::Ritaglia((int)elenco.x, (int)elenco.y, (int)elenco.width, (int)elenco.height);
    float y = elenco.y - scorriCatalogoFx;
    for (int f = 0; f < (int)FamiglieEffetti().size(); f++) {
        Ui::Testo(FamiglieEffetti()[f], sx.x + 10 * s, y + 6 * s, Hex(0x9aa4ff), Ui::TP());
        y += hf;
        for (int i = 0; i < NumeroEffetti(); i++) {
            if (InfoEffetto(i).famiglia != f) continue;
            Rectangle b = { sx.x + 8 * s, y, sx.width - 16 * s, hv };
            y += hv + 3 * s;
            if (b.y + b.height < elenco.y || b.y > elenco.y + elenco.height) continue;
            bool sel = fxScelto < 0 && i == fxCatalogo, sopra = Ui::MouseSu(b) && CheckCollisionPointRec(GetMousePosition(), elenco);
            DrawRectangleRounded(b, 0.2f, 6, sel ? Ui::Selezione() : sopra ? Hex(0x252b5c) : Hex(0x10132c));
            if (sel) DrawRectangleRoundedLinesEx(b, 0.2f, 6, 2, Ui::Accento());
            IconaFx(i, { b.x + 4 * s, b.y + 4 * s, hv - 8 * s, hv - 8 * s }, tempo);
            Ui::Testo(InfoEffetto(i).nome, b.x + hv + 6 * s, b.y + (hv - Ui::TP()) / 2, sel ? WHITE : Ui::TestoChiaro(), Ui::TP());
            int posati = 0;
            for (auto& e : lista) if (e.tipo == i) posati++;
            if (posati) { std::string n = std::to_string(posati); Ui::Testo(n, b.x + b.width - Ui::Larghezza(n, Ui::TP()) - 8 * s, b.y + (hv - Ui::TP()) / 2, Ui::Accento(), Ui::TP()); }
            if (sopra) Ui::Suggerimento(b, InfoEffetto(i).descrizione);
            if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                fxCatalogo = i; fxScelto = -1; scorriProprieta = 0;
                gAudio.Suona(Effetto::Menu, 0.3f);
            }
        }
    }
    Ui::FineRitaglio();
    if (fxTipoProva != fxCatalogo) { fxProva = ParamPredefiniti(fxCatalogo); fxTipoProva = fxCatalogo; if (giocoFx && fxIdProva >= 0) giocoFx->fx.Ferma(fxIdProva); fxIdProva = -1; }

    // --- Centro: barra, anteprima, pianta della mappa ---
    DrawRectangleRec(centro, Hex(0x11142e));
    float pad = 12 * s, x = centro.x + pad, w = centro.width - 2 * pad;
    y = centro.y + 10 * s;
    float bh = 36 * s;
    std::vector<std::string> nomiMappe;
    for (auto& m : progetto.mondo.mappe) nomiMappe.push_back(m.nome);
    int mappaPrima = fxMappa;
    float wm = std::min(300 * s, w * 0.36f);
    Ui::Aiuto("La mappa dove posare gli effetti: l'anteprima mostra proprio quella, con i suoi effetti accesi.");
    if (Ui::Scelta({ x, y, wm, bh }, "", fxMappa, nomiMappe) && fxMappa != mappaPrima) {
        fxScelto = -1;
        fxFuoco = { progetto.mondo.mappe[fxMappa].partenza.x + 90, progetto.mondo.mappe[fxMappa].partenza.y - 4 };
        return;   // si ridisegna tutto col fotogramma dopo
    }
    const InfoFx& infCat = InfoEffetto(fxCatalogo);
    float bx = x + wm + 8 * s, bw = (w - wm - 8 * s - 3 * 6 * s) / 4;
    Ui::Aiuto("Posa l'effetto scelto nel catalogo dove guarda l'anteprima (sul terreno). Ancora piu' facile: fai clic nella scena, nel punto dove lo vuoi.");
    if (Ui::Pulsante({ bx, y, bw, bh }, "Posa qui", true)) AzioneEffetti("fx:posa");
    bool colpoScelto = fxScelto >= 0 ? InfoEffetto(lista[fxScelto].tipo).forma == FormaFx::Colpo : infCat.forma == FormaFx::Colpo;
    Ui::Aiuto("Fa partire subito un effetto istantaneo (fulmine, esplosione, tuono, terremoto, frana...) per vederlo e sentirlo.");
    if (Ui::Pulsante({ bx + bw + 6 * s, y, bw, bh }, "Fai partire", false, colpoScelto && giocoFx)) AzioneEffetti("fx:parti");
    Ui::Aiuto("Accende o spegne i suoni degli effetti nell'anteprima.");
    if (Ui::Pulsante({ bx + 2 * (bw + 6 * s), y, bw, bh }, fxSuono ? "Suono: si'" : "Suono: no", fxSuono)) fxSuono = !fxSuono;
    if (Ui::Pulsante({ bx + 3 * (bw + 6 * s), y, bw, bh }, "Prova  F5")) AvviaProva();
    y += bh + 8 * s;

    // l'anteprima prende tutta la larghezza; la pianta della mappa lo spazio che resta sotto (almeno 120)
    float hMinPianta = 120 * s;
    float vw = std::min(w, (centro.y + centro.height - y - hMinPianta - 16 * s) * VW / VH), vh = vw * VH / VW;
    Rectangle vista = { x + (w - vw) / 2, y, vw, vh };
    float hPianta = centro.y + centro.height - (vista.y + vh) - 16 * s;

    // L'anteprima: il gioco vero, fermo sulla mappa, con la telecamera libera.
    if (!giocoFx || fxChiaveAnteprima != ChiaveAnteprimaFx()) PreparaAnteprimaFx();
    if (giocoFx) {
        Gioco& g = *giocoFx;
        // scelto dall'elenco o dalla pianta: l'anteprima va a guardarlo (scelto nell'anteprima: resta ferma)
        if (fxScelto != fxCentrato) {
            if (fxScelto >= 0 && !fxDaVista) {
                const EffettoMappa& e = lista[fxScelto];
                if (InfoEffetto(e.tipo).forma != FormaFx::Scena) fxFuoco = { e.zona.x + e.zona.width / 2, e.zona.y + e.zona.height / 2 };
            }
            fxCentrato = fxScelto; fxDaVista = false;
        }
        g.puntoTelecamera = fxFuoco;
        // dal punto dello schermo al punto della mappa (e ritorno), con la telecamera e lo zoom dell'anteprima
        auto VistaAMappa = [&](Vector2 m) {
            float sxv = (m.x - vista.x) / vista.width * VW, syv = (m.y - vista.y) / vista.height * VH, z = g.Zoom();
            return Vector2{ g.CameraX() + VW / 2.0f + (sxv - VW / 2.0f) / z, g.CameraY() + VH / 2.0f + (syv - VH / 2.0f) / z };
        };
        bool mouseInVista = Ui::MouseSu(vista) && finestra == 0;
        Vector2 puntoMouse = VistaAMappa(GetMousePosition());
        // gli effetti posati nella mappa: si ritoccano senza farli ripartire
        std::string firma;
        for (auto& e : lista) firma += EffettoMappaInJson(e);
        if (firma != fxFirma) { g.fx.Ritocca(lista); fxFirma = firma; }
        // l'effetto del catalogo, finche' non lo si posa
        if (fxScelto < 0) {
            // l'effetto di prova segue il mouse nell'anteprima: dove lo vedi, li' lo posi col clic
            Vector2 base = TerrenoSotto(mappa, mouseInVista ? puntoMouse : fxFuoco), gr = GrandezzaEffetto(fxCatalogo);
            Rectangle z = { base.x - gr.x / 2, base.y - gr.y, gr.x, gr.y };
            if (infCat.forma == FormaFx::Colpo) {
                tFxColpo -= dt;
                if (tFxColpo <= 0 && (fxIdProva < 0 || !g.fx.Esiste(fxIdProva))) {
                    fxIdProva = g.fx.Avvia(fxCatalogo, base, fxProva, 0, gr);
                    tFxColpo = (infCat.durata > 0 ? infCat.durata : 2) + 1.8f;
                }
            } else if (fxIdProva < 0 || !g.fx.Esiste(fxIdProva)) fxIdProva = g.fx.Avvia(fxCatalogo, base, fxProva, 0, gr);
            else g.fx.Ritocca(fxIdProva, fxProva, z);
        } else if (fxIdProva >= 0) { g.fx.Ferma(fxIdProva); fxIdProva = -1; }
        g.fx.audio = fxSuono;
        g.energia = g.energiaMax; g.vite = 3;
        ::Comandi fermo;
        g.Aggiorna(dt, fermo);
        if (g.finito || g.vinto) { PreparaAnteprimaFx(); return; }
        int scala = std::max(1, std::min(3, (int)std::ceil(vista.width / VW)));
        g.DisegnaHD(rtFx, scala);
        DrawTexturePro(rtFx.texture, { 0, 0, (float)rtFx.texture.width, -(float)rtFx.texture.height }, vista, { 0, 0 }, 0, WHITE);

        // --- Il mouse nell'anteprima: posa, scegli, sposta e allarga gli effetti direttamente sulla scena ---
        float z = g.Zoom();
        auto MappaAVista = [&](Rectangle r) {
            float kx = vista.width / VW * z, ky = vista.height / VH * z;
            return Rectangle{ vista.x + ((r.x - g.CameraX() - VW / 2.0f) * z + VW / 2.0f) * vista.width / VW,
                              vista.y + ((r.y - g.CameraY() - VH / 2.0f) * z + VH / 2.0f) * vista.height / VH, r.width * kx, r.height * ky };
        };
        Vector2 mouse = GetMousePosition();
        Ui::Ritaglia((int)vista.x, (int)vista.y, (int)vista.width, (int)vista.height);
        // quale effetto posato e' sotto il mouse (il piu' piccolo; le zone grandissime si scelgono dall'elenco o dalla pianta)
        int sotto = -1;
        float areaMin = 1e30f;
        for (int i = 0; i < (int)lista.size(); i++) {
            const EffettoMappa& e = lista[i];
            if (InfoEffetto(e.tipo).forma == FormaFx::Scena) continue;
            Rectangle q = MappaAVista(e.zona);
            if (q.width < 14 * s) { q.x -= (14 * s - q.width) / 2; q.width = 14 * s; }
            if (q.height < 14 * s) { q.y -= 14 * s - q.height; q.height = 14 * s; }
            bool grande = e.zona.width * e.zona.height > VW * VH / (z * z) * 0.3f;
            if (i == fxScelto) DrawRectangleLinesEx(q, 2, Ui::Accento());
            if (mouseInVista && CheckCollisionPointRec(mouse, q) && (!grande || i == fxScelto) && e.zona.width * e.zona.height < areaMin) { sotto = i; areaMin = e.zona.width * e.zona.height; }
        }
        Rectangle maniglia{ 0, 0, 0, 0 };
        if (fxScelto >= 0 && InfoEffetto(lista[fxScelto].tipo).forma != FormaFx::Scena) {
            Rectangle q = MappaAVista(lista[fxScelto].zona);
            maniglia = { q.x + q.width - 7 * s, q.y + q.height - 7 * s, 14 * s, 14 * s };
            DrawRectangleRec(maniglia, Ui::Accento());
            DrawRectangleLinesEx(maniglia, 1, BLACK);
        }
        bool sopraManiglia = mouseInVista && maniglia.width > 0 && CheckCollisionPointRec(mouse, maniglia);
        std::string suggerimento;
        if (sopraManiglia) suggerimento = "Trascina per allargare";
        else if (sotto >= 0) {
            DrawRectangleLinesEx(MappaAVista(lista[sotto].zona), 1.5f, WHITE);
            suggerimento = sotto == fxScelto ? "Trascina per spostare" : std::string("Clic: scegli ") + InfoEffetto(lista[sotto].tipo).nome;
        } else if (mouseInVista && fxScelto < 0) {
            // l'ombra dell'effetto che si sta per posare
            Rectangle zg;
            if (infCat.forma == FormaFx::Scena) zg = { g.CameraX(), g.CameraY(), (float)VW, (float)VH };
            else {
                Vector2 b = TerrenoSotto(mappa, puntoMouse), gr = GrandezzaEffetto(fxCatalogo);
                zg = { b.x - gr.x / 2, b.y - gr.y, gr.x, gr.y };
            }
            if (infCat.forma != FormaFx::Scena) DrawRectangleLinesEx(MappaAVista(zg), 1.5f, ConAlfa(Ui::Accento(), 0.8f));
            suggerimento = std::string("Clic: posa ") + infCat.nome + " qui";
        } else if (mouseInVista) suggerimento = "Clic fuori dagli effetti: torna al catalogo";
        if (!suggerimento.empty()) {
            float lw = Ui::Larghezza(suggerimento, Ui::TP()) + 16 * s;
            Rectangle et = { std::min(mouse.x + 16 * s, vista.x + vista.width - lw - 4 * s), std::min(mouse.y + 18 * s, vista.y + vista.height - 30 * s), lw, 26 * s };
            DrawRectangleRounded(et, 0.4f, 6, Hex(0x0b0e24, 225));
            Ui::Testo(suggerimento, et.x + 8 * s, et.y + 4 * s, WHITE, Ui::TP());
        }
        Ui::FineRitaglio();
        if (mouseInVista && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (sopraManiglia) { fxTrascina = 4; fxZonaDa = lista[fxScelto].zona; fxPresoDa = puntoMouse; }
            else if (sotto >= 0) {
                if (fxScelto != sotto) { scorriProprieta = 0; fxDaVista = true; }
                fxScelto = sotto; fxTrascina = 3; fxZonaDa = lista[fxScelto].zona; fxPresoDa = puntoMouse;
            } else if (fxScelto < 0) { fxPuntoPosa = puntoMouse; AzioneEffetti("fx:posa_vista"); fxDaVista = true; fxCentrato = fxScelto; }
            else { fxScelto = -1; fxCentrato = -1; }
        }
        if (mouseInVista && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { fxScelto = -1; fxCentrato = -1; }
        if ((fxTrascina == 3 || fxTrascina == 4) && fxScelto >= 0) {
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) fxTrascina = 0;
            else {
                Rectangle zn = fxZonaDa;
                float ddx = std::round(puntoMouse.x - fxPresoDa.x), ddy = std::round(puntoMouse.y - fxPresoDa.y);
                if (fxTrascina == 3) { zn.x += ddx; zn.y += ddy; }
                else { zn.width = std::max(8.0f, zn.width + ddx); zn.height = std::max(6.0f, zn.height + ddy); }
                Rectangle& zz = lista[fxScelto].zona;
                if (zn.x != zz.x || zn.y != zz.y || zn.width != zz.width || zn.height != zz.height) { Prima(); zz = zn; }
            }
        }
    } else DrawRectangleRec(vista, BLACK);
    DrawRectangleLinesEx(vista, 1, Ui::Bordo());
    {
        std::string t = fxScelto >= 0 ? (lista[fxScelto].nome.empty() ? InfoEffetto(lista[fxScelto].tipo).nome : lista[fxScelto].nome) + "  (nella mappa: trascinalo, il quadratino giallo lo allarga, tasto destro per lasciarlo)"
                                      : std::string(infCat.nome) + "  -  fai clic nella scena per posarlo dove vuoi";
        DrawRectangle((int)vista.x, (int)vista.y, (int)vista.width, (int)(24 * s), Hex(0x000000, 120));
        Ui::Testo(t, vista.x + 8 * s, vista.y + 4 * s, WHITE, Ui::TP());
    }

    // La pianta della mappa: caselle, partenza, riquadro dell'anteprima ed effetti posati.
    Rectangle pianta = { x, centro.y + centro.height - hPianta - 8 * s, w, hPianta };
    DrawRectangleRec(pianta, Hex(0x0b0e24));
    DrawRectangleLinesEx(pianta, 1, Ui::Bordo());
    float larg = (float)mappa.larghezza * TILE, alt = (float)mappa.altezza * TILE;
    // la mappa riempie l'altezza della pianta; se e' piu' larga si scorre (rotella o seguendo l'anteprima)
    float k = std::min(0.75f * s, (pianta.height - 30 * s) / alt);
    k = std::max(k, (pianta.width - 12 * s) / larg);
    float visibile = (pianta.width - 12 * s) / k;
    if (larg > visibile) {
        if (Ui::MouseSu(pianta) && fxTrascina == 0) fxPiantaX -= GetMouseWheelMove() * visibile * 0.15f;
        if (fxFuoco.x < fxPiantaX + visibile * 0.05f || fxFuoco.x > fxPiantaX + visibile * 0.95f) {
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) fxPiantaX = fxFuoco.x - visibile / 2;
        }
        fxPiantaX = Limita(fxPiantaX, 0, larg - visibile);
    } else fxPiantaX = 0;
    float largVista = std::min(larg, visibile);
    Rectangle mr = { pianta.x + (pianta.width - largVista * k) / 2 - fxPiantaX * k, pianta.y + 24 * s + (pianta.height - 30 * s - alt * k) / 2, larg * k, alt * k };
    Rectangle mrVista = { std::max(mr.x, pianta.x + 6 * s), mr.y, std::min(mr.width, pianta.width - 12 * s), mr.height };
    auto AMappa = [&](Vector2 p) { return Vector2{ (p.x - mr.x) / k, (p.y - mr.y) / k }; };
    auto APianta = [&](Rectangle z) { return Rectangle{ mr.x + z.x * k, mr.y + z.y * k, z.width * k, z.height * k }; };
    Ui::Testo("PIANTA DELLA MAPPA:  clic guarda li',  doppio clic posa,  trascina sposta,  angolo allarga",
              pianta.x + 8 * s, pianta.y + 5 * s, Ui::TestoSpento(), (int)(12 * s));
    DrawRectangleGradientV((int)mrVista.x, (int)mrVista.y, (int)mrVista.width, (int)mrVista.height, mappa.cieloAlto, mappa.cieloBasso);
    Ui::Ritaglia((int)mrVista.x, (int)mrVista.y, (int)mrVista.width + 1, (int)mrVista.height + 1);
    for (int ty = 0; ty < mappa.altezza; ty++)
        for (int tx = std::max(0, (int)(fxPiantaX / TILE) - 1); tx < mappa.larghezza; tx++) {
            if (mr.x + tx * TILE * k > mrVista.x + mrVista.width) break;
            char c = mappa.Casella(tx, ty);
            if (c == ' ' || c == 0) continue;
            DrawRectangleRec({ mr.x + tx * TILE * k, mr.y + ty * TILE * k, TILE * k + 0.6f, TILE * k + 0.6f }, ColoreCasella(c));
        }
    DrawCircleV({ mr.x + mappa.partenza.x * k, mr.y + (mappa.partenza.y - 8) * k }, std::max(2.5f, 5 * k), Hex(0xffffff));
    // quello che si vede nell'anteprima
    if (giocoFx) {
        Rectangle cam = APianta({ giocoFx->CameraX(), giocoFx->CameraY(), (float)VW, (float)VH });
        DrawRectangleLinesEx(cam, 1.5f, Hex(0xffffff, 150));
    }
    DrawCircleV({ mr.x + fxFuoco.x * k, mr.y + fxFuoco.y * k }, 3 * s, Ui::Accento());
    // effetti posati (quelli che coprono tutta la scena stanno nelle etichette in alto)
    int sopraFx = -1;
    Vector2 mouse = GetMousePosition();
    std::vector<int> scene;
    for (int i = 0; i < (int)lista.size(); i++) {
        const EffettoMappa& e = lista[i];
        const InfoFx& inf = InfoEffetto(e.tipo);
        if (inf.forma == FormaFx::Scena) { scene.push_back(i); continue; }
        Rectangle q = APianta(e.zona);
        if (q.width < 6) { q.x -= (6 - q.width) / 2; q.width = 6; }
        if (q.height < 6) { q.y -= 6 - q.height; q.height = 6; }
        bool sel = i == fxScelto;
        Color c = e.p.colore.a ? e.p.colore : inf.colore;
        DrawRectangleRec(q, ConAlfa(c, sel ? 0.55f : 0.32f));
        DrawRectangleLinesEx(q, sel ? 2.0f : 1.0f, sel ? Ui::Accento() : ConAlfa(c, 0.9f));
        if (!e.attivo && inf.forma != FormaFx::Colpo) DrawLineEx({ q.x, q.y }, { q.x + q.width, q.y + q.height }, 1, Hex(0xffffff, 120));
        if (CheckCollisionPointRec(mouse, q) && CheckCollisionPointRec(mouse, mrVista)) sopraFx = i;
    }
    Ui::FineRitaglio();
    // maniglia per allargare l'effetto scelto
    Rectangle maniglia{ 0, 0, 0, 0 };
    if (fxScelto >= 0 && InfoEffetto(lista[fxScelto].tipo).forma != FormaFx::Scena) {
        Rectangle q = APianta(lista[fxScelto].zona);
        maniglia = { q.x + q.width - 5 * s, q.y + q.height - 5 * s, 10 * s, 10 * s };
        if (CheckCollisionRecs(maniglia, mrVista)) DrawRectangleRec(maniglia, Ui::Accento());
        else maniglia = { 0, 0, 0, 0 };
    }
    // etichette degli effetti di scena
    float ex = pianta.x + pianta.width - 8 * s;
    for (int j = (int)scene.size() - 1; j >= 0; j--) {
        const EffettoMappa& e = lista[scene[j]];
        std::string n = e.nome.empty() ? InfoEffetto(e.tipo).nome : e.nome;
        float lw = Ui::Larghezza(n, (int)(12 * s)) + 14 * s;
        ex -= lw;
        if (ex < pianta.x + pianta.width * 0.55f) break;
        Rectangle q = { ex, pianta.y + 3 * s, lw, 18 * s };
        bool sel = scene[j] == fxScelto;
        DrawRectangleRounded(q, 0.5f, 6, sel ? Ui::Selezione() : Hex(0x262b55));
        if (sel) DrawRectangleRoundedLinesEx(q, 0.5f, 6, 1.5f, Ui::Accento());
        Ui::Testo(n, q.x + 7 * s, q.y + 2 * s, e.attivo ? WHITE : Ui::TestoSpento(), (int)(12 * s));
        if (Ui::Cliccato(q)) { fxScelto = scene[j]; scorriProprieta = 0; }
        ex -= 4 * s;
    }
    // il mouse sulla pianta
    if (Ui::MouseSu(mrVista) || fxTrascina == 1 || fxTrascina == 2) {
        Vector2 mm = AMappa(mouse);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && Ui::MouseSu(mrVista)) {
            bool doppio = GetTime() - fxUltimoClic < 0.35 && std::hypot(mouse.x - fxPuntoClic.x, mouse.y - fxPuntoClic.y) < 6 * s;
            fxUltimoClic = GetTime(); fxPuntoClic = mouse;
            if (maniglia.width > 0 && CheckCollisionPointRec(mouse, maniglia)) { fxTrascina = 2; fxZonaDa = lista[fxScelto].zona; fxPresoDa = mm; }
            else if (sopraFx >= 0 && !doppio) {
                if (fxScelto != sopraFx) scorriProprieta = 0;
                fxScelto = sopraFx; fxTrascina = 1; fxZonaDa = lista[fxScelto].zona; fxPresoDa = mm;
            } else if (doppio) {
                fxFuoco = mm;
                AzioneEffetti("fx:posa_punto");
            } else { fxFuoco = mm; if (fxScelto >= 0 && InfoEffetto(lista[fxScelto].tipo).forma != FormaFx::Scena) fxScelto = -1; }
        }
        if ((fxTrascina == 1 || fxTrascina == 2) && fxScelto >= 0) {
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) fxTrascina = 0;
            else {
                Rectangle z = fxZonaDa;
                float ddx = std::round(mm.x - fxPresoDa.x), ddy = std::round(mm.y - fxPresoDa.y);
                if (fxTrascina == 1) { z.x += ddx; z.y += ddy; }
                else { z.width = std::max(8.0f, z.width + ddx); z.height = std::max(6.0f, z.height + ddy); }
                Rectangle& zz = lista[fxScelto].zona;
                if (z.x != zz.x || z.y != zz.y || z.width != zz.width || z.height != zz.height) { Prima(); zz = z; }
                fxFuoco = { zz.x + zz.width / 2, zz.y + zz.height / 2 };
            }
        }
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) fxTrascina = 0;

    // --- A destra: le manopole ---
    DrawRectangleRec(dx, Ui::Pannello());
    DrawLineEx({ dx.x, dx.y }, { dx.x, dx.y + dx.height }, 1, Ui::Bordo());
    Rectangle area = { dx.x + 12 * s, dx.y + 10 * s, dx.width - 24 * s, dx.height - 20 * s };
    if (Ui::MouseSu(area) && gCursorePreso.empty()) {
        bool sopraCursore = false;   // la rotella sopra un cursore cambia il valore, non scorre
        (void)sopraCursore;
        scorriProprieta = std::max(0.0f, scorriProprieta - GetMouseWheelMove() * 50 * s);
    }
    ColonnaFx col(area, s, scorriProprieta);
    Ui::Ritaglia((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    EffettoMappa* E = fxScelto >= 0 ? &lista[fxScelto] : nullptr;
    int tipo = E ? E->tipo : fxCatalogo;
    const InfoFx& inf = InfoEffetto(tipo);
    ParamFx& P = E ? E->p : fxProva;
    auto Cambia = [&]() { if (E) Prima(); };
    std::string idp = E ? "fxm" + std::to_string(fxScelto) : "fxc" + std::to_string(fxCatalogo);

    Rectangle q = col.Riga(52);
    if (col.Vede(q)) {
        IconaFx(tipo, { q.x, q.y, 52 * s, 52 * s }, tempo);
        Ui::TestoForte(inf.nome, q.x + 62 * s, q.y + 2 * s, WHITE, (int)(20 * s));
        Ui::Testo(FamiglieEffetti()[inf.famiglia] + (E ? "  -  nella mappa " + mappa.nome : std::string("  -  catalogo")), q.x + 62 * s, q.y + 30 * s, Ui::TestoSpento(), Ui::TP());
    }
    q = col.Riga(0);
    float hd = Ui::TestoACapo(inf.descrizione, area.x, q.y, area.width, Ui::TestoChiaro(), Ui::TP(), false);
    q = col.Riga(hd / s);
    if (col.Vede(q)) Ui::TestoACapo(inf.descrizione, area.x, q.y, area.width, Ui::TestoChiaro(), Ui::TP());
    hd = Ui::TestoACapo(SpiegaForma(inf.forma), area.x, 0, area.width, Ui::TestoSpento(), Ui::TP(), false);
    q = col.Riga(hd / s);
    if (col.Vede(q)) Ui::TestoACapo(SpiegaForma(inf.forma), area.x, q.y, area.width, Ui::TestoSpento(), Ui::TP());

    if (!E) {
        q = col.Riga(40);
        Ui::Aiuto("Mette questo effetto nella mappa, dove guarda l'anteprima, con le manopole come le hai regolate qui sotto.");
        if (col.Vede(q) && Ui::Pulsante(q, "Posa nella mappa", true)) AzioneEffetti("fx:posa");
    } else {
        col.Sezione("EFFETTO NELLA MAPPA");
        q = col.Riga(30);
        std::string nome = E->nome;
        Ui::Aiuto("Il nome serve alla Logica: \"accendi l'effetto\", \"spegni l'effetto\" e l'evento \"tocca\". Puoi lasciarlo vuoto.");
        if (col.Vede(q)) {
            Ui::Testo("Nome", q.x, q.y + 7 * s, Ui::TestoSpento(), Ui::TP());
            if (Ui::Campo("fx_nome" + std::to_string(fxScelto), { q.x + 70 * s, q.y, q.width - 70 * s, q.height }, nome, 40) && nome != E->nome) {
                Prima();
                for (auto& rg : progetto.regole) {
                    if (!E->nome.empty() && rg.conChi == E->nome) rg.conChi = nome;
                    for (auto& a : rg.azioni) if ((a.tipo == "fx_accendi" || a.tipo == "fx_spegni") && !E->nome.empty() && a.testo == E->nome) a.testo = nome;
                }
                E->nome = nome;
            }
        }
        q = col.Riga(30);
        int t = E->tipo;
        if (col.Vede(q) && Ui::Scelta(q, "Tipo", t, NomiEffetti()) && t != E->tipo) {
            Prima();
            Rectangle z = E->zona;
            E->tipo = t; E->p = ParamPredefiniti(t);
            if (InfoEffetto(t).forma != FormaFx::Scena && z.width < 8) { Vector2 g = GrandezzaEffetto(t); z = { z.x - g.x / 2, z.y - g.y, g.x, g.y }; }
            E->zona = z;
            fxCatalogo = t;
        }
        if (inf.forma != FormaFx::Colpo) {
            q = col.Riga(30);
            bool a = E->attivo;
            Ui::Aiuto("Spento: l'effetto aspetta che una regola della Logica lo accenda.");
            if (col.Vede(q) && Ui::Interruttore(q, "Acceso quando si entra nella mappa", a)) { Prima(); E->attivo = a; }
        } else {
            q = col.Riga(30);
            float o = E->p.ogni;
            Ui::Aiuto("Ogni quanti secondi (circa, a caso) l'effetto riparte da solo. 0 = solo quando lo comanda la Logica.");
            if (col.Vede(q) && Ui::Numero(idp + "ogni", q, "Da solo ogni (s, 0 = no)", o, 0, 120, 1, "%.0f")) { Prima(); E->p.ogni = o; }
        }
    }

    col.Sezione("MANOPOLE");
    if (!inf.varianti.empty()) {
        std::vector<std::string> vv;
        for (auto v : inf.varianti) vv.push_back(v);
        q = col.Riga(30);
        int v = std::max(0, std::min(P.variante, (int)vv.size() - 1));
        if (col.Vede(q) && Ui::Scelta(q, "Tipo", v, vv)) { Cambia(); P.variante = v; }
    }
    struct Man { const char* et; float* v; float lo, hi; const char* fmt; const char* aiuto; };
    Man man[] = {
        { "Intensita'", &P.intensita, 0, 2, "%.2f", "Quantita': gocce, fiamme, densita' della nebbia, forza della scossa..." },
        { "Grandezza", &P.dimensione, 0.3f, 3, "%.2f", "Grandezza delle fiamme, delle onde, delle gocce, del fulmine..." },
        { "Velocita'", &P.velocita, 0.2f, 3, "%.2f", "Quanto e' rapido: scorrere della lava, delle nuvole, del vento..." },
        { "Vento", &P.vento, -1, 1, "%.2f", "Verso e forza del vento proprio: piega pioggia, fiamme e fumo (meno = verso sinistra)." },
    };
    for (auto& m : man) {
        q = col.Riga(36);
        if (!col.Vede(q)) continue;
        if (Ui::MouseSu(q)) Ui::Suggerimento(q, m.aiuto);
        float v = *m.v;
        if (Cursore(idp + m.et, q, m.et, v, m.lo, m.hi, m.fmt)) { Cambia(); *m.v = v; }
    }
    q = col.Riga(30);
    bool naturale = P.colore.a == 0;
    if (col.Vede(q)) {
        float w2 = q.width * 0.48f;
        if (Ui::Interruttore({ q.x, q.y, w2, q.height }, "Colore naturale", naturale)) { Cambia(); P.colore = naturale ? Color{ 0, 0, 0, 0 } : inf.colore; }
        if (!naturale) {
            Color c = P.colore;
            if (Ui::Colore(idp + "col", { q.x + w2 + 6 * s, q.y, q.width - w2 - 6 * s, q.height }, "", c)) { Cambia(); c.a = 255; P.colore = c; }
        }
    }
    q = col.Riga(30);
    float du = P.durata;
    Ui::Aiuto(inf.forma == FormaFx::Colpo ? "Quanto dura il colpo, in secondi (0 = la durata naturale)." : "Dopo quanti secondi si spegne da solo (0 = resta acceso).");
    if (col.Vede(q) && Ui::Numero(idp + "dur", q, "Durata (s, 0 = naturale)", du, 0, 600, 0.5f, "%.1f")) { Cambia(); P.durata = du; }

    col.Sezione("COSA FA");
    q = col.Riga(30);
    bool b = P.suono;
    std::string suono = inf.suono[0] ? std::string("Suono: ") + inf.suono : std::string("Suono (questo effetto e' muto)");
    if (col.Vede(q) && Ui::Interruttore(q, suono, b)) { Cambia(); P.suono = b; }
    q = col.Riga(30);
    b = P.ferisce;
    Ui::Aiuto("Se l'eroe lo tocca perde energia (lava, fuoco, scariche, veleno...).");
    if (col.Vede(q) && Ui::Interruttore(q, "Ferisce chi lo tocca", b)) { Cambia(); P.ferisce = b; }
    q = col.Riga(30);
    b = P.luce;
    Ui::Aiuto("Illumina intorno anche nel buio (fuoco, lava, fulmini, magia...).");
    if (col.Vede(q) && Ui::Interruttore(q, "Fa luce intorno", b)) { Cambia(); P.luce = b; }

    if (E) {
        if (inf.forma != FormaFx::Scena) {
            col.Sezione("POSIZIONE (pixel della mappa)");
            int vals[4] = { (int)E->zona.x, (int)E->zona.y, (int)E->zona.width, (int)E->zona.height };
            const char* et[4] = { "X (da sinistra)", "Y (dall'alto)", "Larghezza", "Altezza" };
            for (int i = 0; i < 4; i++) {
                q = col.Riga(30);
                if (col.Vede(q) && Ui::NumeroIntero(idp + "z" + std::to_string(i), q, et[i], vals[i], i < 2 ? -2000 : 4, 100000)) {
                    Prima();
                    E->zona = { (float)vals[0], (float)vals[1], (float)vals[2], (float)vals[3] };
                }
            }
        }
        col.Sezione("LOGICA: QUANDO SUCCEDE... ALLORA");
        q = col.Riga(36);
        if (col.Vede(q)) {
            const char* t = inf.forma == FormaFx::Colpo ? "Fallo partire col tasto F" : (E->attivo ? "Accendilo col tasto E" : "Accendilo col tasto E");
            Ui::Aiuto("Crea una regola nella Logica (poi puoi cambiare l'evento: quando l'eroe tocca qualcosa, raccoglie, ogni tot secondi...).");
            if (Ui::Pulsante(q, t)) AzioneEffetti("fx:regola_tasto");
        }
        q = col.Riga(36);
        Ui::Aiuto("Crea una regola: quando l'eroe tocca questo effetto succede qualcosa (un messaggio, perde energia, cambia mappa...).");
        if (col.Vede(q) && Ui::Pulsante(q, "Quando l'eroe lo tocca...")) AzioneEffetti("fx:regola_tocca");
        q = col.Riga(36);
        if (col.Vede(q)) {
            float w2 = (q.width - 6 * s) / 2;
            if (Ui::Pulsante({ q.x, q.y, w2, q.height }, "Duplica")) AzioneEffetti("fx:duplica");
            if (Ui::Pulsante({ q.x + w2 + 6 * s, q.y, w2, q.height }, "Elimina")) AzioneEffetti("fx:elimina");
        }
    } else {
        col.Sezione("LOGICA");
        std::string spiega = std::string("Una regola puo' far comparire questo effetto dove si trova l'eroe (o chi ha fatto scattare la regola) con l'azione \"effetto realistico\" e il testo \"") +
                             TestoEffetto(fxCatalogo, P.variante) + "\".";
        hd = Ui::TestoACapo(spiega, area.x, 0, area.width, Ui::TestoSpento(), Ui::TP(), false);
        q = col.Riga(hd / s);
        if (col.Vede(q)) Ui::TestoACapo(spiega, area.x, q.y, area.width, Ui::TestoSpento(), Ui::TP());
        q = col.Riga(36);
        if (col.Vede(q) && Ui::Pulsante(q, "Usalo in una regola (tasto F)")) AzioneEffetti("fx:regola_catalogo");
    }
    // effetti posati in questa mappa
    col.Sezione("IN QUESTA MAPPA (" + std::to_string(lista.size()) + ")");
    for (int i = 0; i < (int)lista.size(); i++) {
        q = col.Riga(28);
        if (!col.Vede(q)) continue;
        const EffettoMappa& e = lista[i];
        bool sel = i == fxScelto;
        if (Ui::MouseSu(q)) DrawRectangleRounded(q, 0.2f, 6, Hex(0x252b5c));
        if (sel) DrawRectangleRoundedLinesEx(q, 0.2f, 6, 1.5f, Ui::Accento());
        IconaFx(e.tipo, { q.x + 2 * s, q.y + 2 * s, q.height - 4 * s, q.height - 4 * s }, tempo);
        std::string n = std::string(InfoEffetto(e.tipo).nome) + (e.nome.empty() ? "" : "  \"" + e.nome + "\"") + (e.attivo || InfoEffetto(e.tipo).forma == FormaFx::Colpo ? "" : "  (spento)");
        Ui::Testo(n, q.x + q.height + 4 * s, q.y + (q.height - Ui::TP()) / 2, sel ? WHITE : Ui::TestoChiaro(), Ui::TP());
        if (Ui::Cliccato(q)) { fxScelto = i; fxCatalogo = e.tipo; }
    }
    if (lista.empty()) {
        q = col.Riga(40);
        if (col.Vede(q)) Ui::TestoACapo("Nessun effetto: scegline uno nel catalogo e premi \"Posa qui\", oppure fai doppio clic nella pianta.", q.x, q.y, q.width, Ui::TestoSpento(), Ui::TP());
    }
    Ui::FineRitaglio();
    scorriProprieta = std::min(scorriProprieta, std::max(0.0f, col.Altezza() - area.height));
    if (E) fxCatalogo = E->tipo;

    // Tasti: Canc elimina l'effetto scelto, Ctrl+D lo duplica.
    if (!Ui::StaScrivendo() && E) {
        if (IsKeyPressed(KEY_DELETE)) AzioneEffetti("fx:elimina");
        else if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_D)) AzioneEffetti("fx:duplica");
    }
}

void Officina::AzioneEffetti(const std::string& c) {
    if (progetto.mondo.mappe.empty()) return;
    fxMappa = std::max(0, std::min(fxMappa, (int)progetto.mondo.mappe.size() - 1));
    Mappa& m = progetto.mondo.mappe[fxMappa];
    auto& lista = m.effetti;
    bool scelto = fxScelto >= 0 && fxScelto < (int)lista.size();
    auto NomeLibero = [&](const std::string& base) {
        for (int n = 1;; n++) {
            std::string nome = base + (n > 1 ? " " + std::to_string(n) : "");
            bool usato = false;
            for (auto& mm : progetto.mondo.mappe) for (auto& e : mm.effetti) if (e.nome == nome) usato = true;
            if (!usato) return nome;
        }
    };
    auto NuovaRegola = [&](Regola rg) {
        progetto.regole.push_back(rg);
        selRegola = (int)progetto.regole.size() - 1;
        modificato = true;
        MondoCambiato();
        Vai(Sezione::Logica);
    };
    if (c == "fx:posa" || c == "fx:posa_punto" || c == "fx:posa_vista") {
        int tipo = fxCatalogo;
        const InfoFx& inf = InfoEffetto(tipo);
        Ricorda();
        EffettoMappa e;
        e.tipo = tipo;
        e.p = (fxTipoProva == tipo) ? fxProva : ParamPredefiniti(tipo);
        if (inf.forma == FormaFx::Scena) e.zona = { 0, 0, (float)m.larghezza * TILE, (float)m.altezza * TILE };
        else {
            Vector2 base = c == "fx:posa" ? TerrenoSotto(m, fxFuoco) : c == "fx:posa_vista" ? TerrenoSotto(m, fxPuntoPosa) : fxFuoco;
            Vector2 g = GrandezzaEffetto(tipo);
            e.zona = { std::round(base.x - g.x / 2), std::round(base.y - g.y), g.x, g.y };
            // pozze (lava, acqua, fango, ghiaccio): scavate nel terreno, col pelo appena sopra l'erba
            Fx f = (Fx)tipo;
            if (f == Fx::Lava || f == Fx::Acqua || f == Fx::Fango || f == Fx::Ghiaccio) e.zona.y = std::round(base.y - 3);
        }
        // i colpi posati partono da soli ogni tanto, cosi' si vedono subito (0 = solo dalla Logica)
        if (inf.forma == FormaFx::Colpo && e.p.ogni <= 0) e.p.ogni = 6;
        lista.push_back(e);
        fxScelto = (int)lista.size() - 1;
        modificato = true;
        MondoCambiato();
        Avvisa(std::string(inf.nome) + " posato nella mappa " + m.nome);
        gAudio.Suona(Effetto::Conferma, 0.4f);
    } else if (c == "fx:parti") {
        if (!giocoFx) return;
        if (scelto) {
            const EffettoMappa& e = lista[fxScelto];
            giocoFx->fx.Avvia(e.tipo, { e.zona.x + e.zona.width / 2, e.zona.y + e.zona.height }, e.p, 0, { e.zona.width, e.zona.height });
        } else {
            Vector2 base = TerrenoSotto(m, fxFuoco);
            fxIdProva = giocoFx->fx.Avvia(fxCatalogo, base, fxProva, 0, GrandezzaEffetto(fxCatalogo));
            tFxColpo = 4;
        }
    } else if (c == "fx:elimina" && scelto) {
        Ricorda();
        lista.erase(lista.begin() + fxScelto);
        fxScelto = std::min(fxScelto, (int)lista.size() - 1);
        modificato = true;
        MondoCambiato();
    } else if (c == "fx:duplica" && scelto) {
        Ricorda();
        EffettoMappa e = lista[fxScelto];
        if (InfoEffetto(e.tipo).forma != FormaFx::Scena) e.zona.x += e.zona.width + 16;
        if (!e.nome.empty()) e.nome = NomeLibero(e.nome);
        lista.push_back(e);
        fxScelto = (int)lista.size() - 1;
        modificato = true;
        MondoCambiato();
    } else if (c == "fx:regola_tasto" && scelto) {
        Ricorda();
        EffettoMappa& e = lista[fxScelto];
        bool colpo = InfoEffetto(e.tipo).forma == FormaFx::Colpo;
        if (e.nome.empty()) e.nome = NomeLibero(InfoEffetto(e.tipo).nome);
        if (colpo) e.p.ogni = 0; else e.attivo = false;
        Regola rg;
        rg.chi = "eroe"; rg.evento = "tasto"; rg.conChi = colpo ? "F" : "E";
        AzioneRegola a; a.tipo = "fx_accendi"; a.testo = e.nome;
        rg.azioni.push_back(a);
        Avvisa("Nuova regola: col tasto " + rg.conChi + " parte \"" + e.nome + "\". Cambia pure l'evento qui nella Logica.");
        NuovaRegola(rg);
    } else if (c == "fx:regola_tocca" && scelto) {
        Ricorda();
        EffettoMappa& e = lista[fxScelto];
        if (e.nome.empty()) e.nome = NomeLibero(InfoEffetto(e.tipo).nome);
        Regola rg;
        rg.chi = "eroe"; rg.evento = "tocca"; rg.conChi = e.nome;
        AzioneRegola a; a.tipo = "messaggio"; a.testo = std::string("Attento: ") + InfoEffetto(e.tipo).nome + "!";
        rg.azioni.push_back(a);
        Avvisa("Nuova regola: quando l'eroe tocca \"" + e.nome + "\". Scegli cosa succede in ALLORA.");
        NuovaRegola(rg);
    } else if (c == "fx:regola_catalogo") {
        Ricorda();
        Regola rg;
        rg.chi = "eroe"; rg.evento = "tasto"; rg.conChi = "F";
        AzioneRegola a; a.tipo = "fx"; a.testo = TestoEffetto(fxCatalogo, fxProva.variante);
        rg.azioni.push_back(a);
        Avvisa("Nuova regola: col tasto F compare " + std::string(InfoEffetto(fxCatalogo).nome) + " dove si trova l'eroe.");
        NuovaRegola(rg);
    }
}
