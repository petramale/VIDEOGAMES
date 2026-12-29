// Fotografa i personaggi realistici in 3D (bestiario.h) e gli oggetti (cose.h) e li scrive in una libreria esterna:
// risorse/librerie/25-PersonaggiRealistici.libreria. Serve solo quando nasce o cambia un personaggio: lo Studio legge il file.
//
//   make personaggi        (oppure: bin/crea_personaggi file.libreria [foglio.png])
#include "../src/bestiario.h"
#include "../src/cose.h"
#include "../src/raccolte.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>

using namespace bestie;

namespace {

constexpr float DENSITA = 4;      // pixel del disegno per pixel del mondo
constexpr int MASSIMO = 256;      // l'editor dei disegni arriva qui
constexpr float SCALA = 210;      // pixel per unita' del modello nelle foto

struct Ricetta {
    const char* nome;
    std::function<std::unique_ptr<Vivo>()> crea;
    float mondo;                  // pixel del mondo per unita' del modello
    TipoComportamento tipo;
    float velocita, salto; int energia, punti;
    bool vola, calpestabile;
    float corsa;                  // unita' al secondo quando corre (posa della corsa)
    float giroAli;                // chi vola: secondi di un battito (0 = cammina)
};

struct Ripresa { std::string nome; float fps; bool ripeti; std::vector<int> ordine; std::vector<Image> foto; int giu = 0; };

// Avanza il personaggio a passi piccoli: molle e ritardi si muovono come nel gioco.
void Avanza(Vivo& v, Moto& m, float sec) {
    int n = std::max(1, (int)std::lround(sec * 240)); float dt = sec / n;
    for (int i = 0; i < n; i++) { m.pos.x += m.vel.x * dt; m.tAzione += dt; m.bersaglio = { m.pos.x + 600.0f * m.verso, m.pos.y - 120 }; v.Aggiorna(dt, m); }
}
Image Scatta(Vivo& v) {
    static scu::Palco palco;
    palco.Inizia(); int i = palco.Aggiungi(v.Attore()); palco.Recita(0);
    return palco.Foto(i);
}

std::vector<Ripresa> Riprendi(const Ricetta& r) {
    std::vector<Ripresa> tutte;
    auto Nuovo = [&](Moto& m, float vx, float vy, bool terra) { auto v = r.crea(); m = Moto(); m.pos = { 300, 700 }; m.haBersaglio = true; m.vel = { vx, vy }; m.aTerra = terra; Avanza(*v, m, 1.5f); return v; };
    Moto m;
    {   // fermo: un respiro avanti e indietro (chi vola batte le ali)
        auto v = Nuovo(m, 0, 0, !r.vola); Ripresa a{ "fermo", 5, true, { 0, 1, 2, 3, 2, 1 }, {} };
        int n = 4; float passo = 0.3f;
        if (r.giroAli > 0) { n = 6; passo = r.giroAli / n; a.fps = 1 / passo; a.ordine = { 0, 1, 2, 3, 4, 5 }; }
        for (int i = 0; i < n; i++) { a.foto.push_back(Scatta(*v)); Avanza(*v, m, passo); }
        tutte.push_back(std::move(a));
    }
    {   // corsa: un ciclo intero di passi, cosi' ricomincia senza scatti
        auto v = Nuovo(m, r.corsa * SCALA, 0, !r.vola); Ripresa a{ "corsa", 12, true, {}, {} };
        const int n = 8; float passo = 1.0f / 12;
        if (r.giroAli > 0) passo = r.giroAli / n;
        else { float f0 = v->Fase(), t = 0; while (v->Fase() < f0 + 1 && t < 4) { Avanza(*v, m, 1 / 240.0f); t += 1 / 240.0f; } if (t < 3.9f) passo = t / n; }
        a.fps = std::min(24.0f, 1 / passo);
        for (int i = 0; i < n; i++) { a.foto.push_back(Scatta(*v)); a.ordine.push_back(i); Avanza(*v, m, passo); }
        tutte.push_back(std::move(a));
    }
    auto Azione_ = [&](const char* nome, Azione az, bool terra, float vy, int n, float passo, float salta, bool ripeti) {
        auto v = Nuovo(m, terra ? 0 : r.corsa * SCALA * 0.5f, 0, terra || !r.vola ? true : false);
        m.azione = az; m.tAzione = 0; m.aTerra = terra; m.vel.y = vy; Avanza(*v, m, salta);
        Ripresa a{ nome, 1 / passo, ripeti, {}, {} };
        for (int i = 0; i < n; i++) { a.foto.push_back(Scatta(*v)); a.ordine.push_back(i); Avanza(*v, m, passo); }
        tutte.push_back(std::move(a));
    };
    if (!r.vola) {
        Azione_("salto", FERMO, false, -620, 2, 0.08f, 0.10f, false);
        Azione_("caduta", FERMO, false, 520, 2, 0.12f, 0.16f, true);
    }
    Azione_("attacco", ATTACCO, !r.vola, 0, 4, 0.09f, 0.05f, false);
    Azione_("colpito", COLPITO, !r.vola, 0, 2, 0.12f, 0.06f, false);
    Azione_("vittoria", FESTA, !r.vola, 0, 8, 0.12f, 0.12f, true);
    return tutte;
}

Fotogramma DaImmagine(const Image& im) {
    Fotogramma f; f.Nuovo(im.width, im.height); const Color* c = (const Color*)im.data;
    for (size_t i = 0; i < f.px.size(); i++) f.px[i] = c[i].a < 6 ? BLANK : c[i];
    return f;
}

PersonaggioDef Componi(const Ricetta& r) {
    auto tutte = Riprendi(r);
    auto vivo = r.crea(); scu::Attore at; { Moto m; vivo->Aggiorna(0.01f, m); at = vivo->Attore(); }
    // il riquadro comune a tutte le pose: i piedi restano fermi in basso al centro
    int lato = tutte[0].foto[0].width; float ppu = lato / (at.mezzo * 2);     // pixel della foto per unita'
    float piedeX = lato * 0.5f - at.centro.x * ppu;
    int x0 = lato, x1 = 0, y0 = lato, y1 = 0, suolo = 0;
    for (size_t k = 0; k < tutte.size(); k++) for (auto& im : tutte[k].foto) {
        const Color* c = (const Color*)im.data;
        for (int y = 0; y < im.height; y++) for (int x = 0; x < im.width; x++) if (c[y * im.width + x].a > 24) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); if (k == 0) suolo = std::max(suolo, y); }
    }
    if (r.vola) suolo = y1;
    else for (auto& a : tutte) {   // nei salti le zampe scendono sotto la linea dei piedi: si alza tutta l'animazione
        int alto = lato;
        for (auto& im : a.foto) { const Color* c = (const Color*)im.data; for (int i = 0; i < im.width * im.height; i++) if (c[i].a > 24) { a.giu = std::max(a.giu, i / im.width - suolo); alto = std::min(alto, i / im.width); } }
        y0 = std::min(y0, alto - a.giu);
    }
    float mezza = std::max(piedeX - x0, x1 - piedeX) + 2; int X = (int)(piedeX - mezza), W = (int)(mezza * 2), Y = y0 - 2, H = suolo + 1 - Y;
    float mondo = r.mondo / ppu;                                               // pixel del mondo per pixel della foto
    float dens = std::min(DENSITA, MASSIMO / (std::max(W, H) * mondo + 1));
    int w = std::max(8, (int)std::lround(W * mondo * dens)), h = std::max(8, (int)std::lround(H * mondo * dens));
    PersonaggioDef p; p.nome = r.nome; p.autore = "Personaggi realistici";
    p.disegno.Nuovo(w, h, dens); p.disegno.liscio = true; p.disegno.animazioni.clear();
    for (auto& a : tutte) {
        Animazione an; an.nome = a.nome; an.fps = a.fps; an.ripeti = a.ripeti; std::vector<Fotogramma> ff;
        for (auto& im : a.foto) {
            // ritaglio (ImageResize tiene gia' conto della trasparenza: niente bordi scuri)
            Image t = GenImageColor(W, H, BLANK); Color* d = (Color*)t.data; const Color* s = (const Color*)im.data;
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int sx = x + X, sy = y + Y + a.giu; if (sx < 0 || sy < 0 || sx >= im.width || sy >= im.height) continue; d[y * W + x] = s[sy * im.width + sx]; }
            ImageResize(&t, w, h);
            ff.push_back(DaImmagine(t)); UnloadImage(t); UnloadImage(im);
        }
        for (int i : a.ordine) an.fotogrammi.push_back(ff[i]);
        p.disegno.animazioni.push_back(an);
    }
    Comportamento& c = p.comportamento; c.tipo = r.tipo; c.velocita = r.velocita; c.salto = r.salto; c.energia = r.energia; c.punti = r.punti; c.gravita = !r.vola; c.calpestabile = r.calpestabile;
    if (r.tipo == TipoComportamento::Boss) { c.vista = 220; c.attaccoOgni = 1.6f; }
    std::printf("%-16s %3dx%-3d densita' %.2f, alto %.0f nel mondo\n", r.nome, w, h, dens, h / dens);
    return p;
}

OggettoDef Cosa_(int cosa, const char* nome, float mondo, FunzioneOggetto f, int valore, const char* suono) {
    Image im = LoadImageFromTexture(cose::Figura(cosa)); ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); ImageAlphaCrop(&im, 0.05f);
    float k = mondo * DENSITA / std::max(im.width, im.height); ImageResize(&im, std::max(8, (int)(im.width * k)), std::max(8, (int)(im.height * k)));
    OggettoDef o; o.nome = nome; o.autore = "Personaggi realistici"; o.funzione = f; o.valore = valore; o.suono = suono;
    o.disegno.Nuovo(im.width, im.height, DENSITA); o.disegno.liscio = true; o.disegno.animazioni[0].fotogrammi[0] = DaImmagine(im); UnloadImage(im);
    return o;
}

ColoriDrago Drago(Color dorso, Color fianco, Color pancia, Color macchie, Color vela, Color iride) { ColoriDrago c; c.dorso = dorso; c.fianco = fianco; c.pancia = pancia; c.macchie = macchie; c.vela = vela; c.iride = iride; return c; }

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "Uso: crea_personaggi file.libreria [foglio.png]\n"); return 1; }
    SetTraceLogLevel(LOG_WARNING); SetConfigFlags(FLAG_WINDOW_HIDDEN); InitWindow(64, 64, "Personaggi");
    using T = TipoComportamento; const float S = SCALA;
    const std::vector<Ricetta> R = {
        { "Favilla", [=] { return CreaDrago(ColoriDrago{}, S); }, 24, T::Giocatore, 115, 305, 3, 100, false, true, 3.0f, 0 },
        { "Brezza", [=] { return CreaDrago(Drago({ 20, 66, 88, 255 }, { 38, 122, 160, 255 }, { 214, 226, 206, 255 }, { 10, 34, 46, 255 }, { 90, 156, 184, 255 }, { 250, 210, 70, 255 }), S); }, 24, T::Giocatore, 115, 305, 3, 100, false, true, 3.0f, 0 },
        { "Barrito", [=] { return CreaBarrito({ 70, 92, 104, 255 }, { 158, 84, 74, 255 }, { 158, 124, 78, 255 }, S); }, 25, T::Giocatore, 115, 305, 3, 100, false, true, 2.6f, 0 },
        { "Esploratrice", [=] { return CreaUmano(Aspetto{}, S); }, 31, T::Giocatore, 115, 305, 3, 100, false, true, 2.8f, 0 },
        { "Volpe", [=] { return CreaVolpe({ 196, 88, 30, 255 }, S); }, 24, T::Pattuglia, 60, 0, 2, 150, false, true, 3.0f, 0 },
        { "Raganella", [=] { return CreaRaganella({ 46, 150, 48, 255 }, { 30, 84, 180, 255 }, { 240, 110, 28, 255 }, S); }, 24, T::Pattuglia, 30, 180, 1, 120, false, true, 1.2f, 0 },
        { "Rospo", [=] { return CreaRospo({ 92, 88, 46, 255 }, { 206, 190, 140, 255 }, S); }, 34, T::Pattuglia, 26, 160, 1, 100, false, true, 1.2f, 0 },
        { "Pipistrello", [=] { return CreaPipistrello({ 70, 46, 38, 255 }, { 96, 52, 46, 255 }, S); }, 24, T::Vola, 40, 0, 1, 120, true, true, 1.0f, 0.561f },
        { "Scarabeo", [=] { return CreaScarabeo({ 20, 74, 58, 255 }, S); }, 34, T::Pattuglia, 34, 0, 2, 120, false, true, 1.2f, 0 },
        { "Riccio", [=] { return CreaRiccio({ 84, 62, 44, 255 }, S); }, 36, T::Pattuglia, 30, 0, 2, 150, false, false, 1.2f, 0 },
        { "Goblin", [=] { return CreaGoblin({ 98, 108, 70, 255 }, { 96, 62, 36, 255 }, S); }, 24, T::Insegue, 46, 220, 2, 200, false, true, 2.2f, 0 },
        { "Spettro", [=] { return CreaSpettro({ 96, 130, 168, 255 }, S); }, 28, T::Insegue, 28, 0, 1, 250, true, false, 0.8f, 0 },
        { "Mollosso", [=] { return CreaMollosso({ 84, 88, 98, 255 }, { 178, 132, 62, 255 }, S); }, 28, T::Insegue, 52, 260, 3, 300, false, true, 1.0f, 0 },
        { "Orso", [=] { return CreaAnimale(ORSO, { 122, 74, 42, 255 }, { 216, 176, 128, 255 }, S); }, 44, T::Insegue, 60, 0, 8, 500, false, true, 2.0f, 0 },
        { "Cane", [=] { return CreaAnimale(CANE, { 150, 104, 60, 255 }, { 240, 226, 204, 255 }, S); }, 34, T::Pattuglia, 80, 220, 2, 150, false, true, 3.0f, 0 },
        { "Topo", [=] { return CreaAnimale(TOPO, { 112, 100, 92, 255 }, { 232, 160, 160, 255 }, S); }, 30, T::Pattuglia, 70, 0, 1, 80, false, true, 2.4f, 0 },
        { "Gatto", [=] { return CreaAnimale(GATTO, { 216, 138, 58, 255 }, { 138, 74, 26, 255 }, S); }, 28, T::Pattuglia, 60, 240, 1, 100, false, true, 2.4f, 0 },
        { "Lupo", [=] { return CreaAnimale(LUPO, { 92, 94, 100, 255 }, { 206, 200, 190, 255 }, S); }, 36, T::Insegue, 85, 220, 3, 250, false, true, 3.0f, 0 },
        { "Cinghiale", [=] { return CreaAnimale(CINGHIALE, { 82, 62, 48, 255 }, { 220, 210, 190, 255 }, S); }, 42, T::Insegue, 80, 0, 4, 250, false, true, 2.6f, 0 },
        { "Pantera", [=] { return CreaAnimale(PANTERA, { 34, 32, 38, 255 }, { 90, 80, 90, 255 }, S); }, 40, T::Insegue, 95, 260, 4, 350, false, true, 3.0f, 0 },
        { "Corvo", [=] { return CreaUccello({ 34, 34, 46, 255 }, { 20, 20, 30, 255 }, { 216, 160, 48, 255 }, S); }, 24, T::Vola, 55, 0, 1, 150, true, true, 1.6f, 0.40f },
        { "Ragno", [=] { return CreaRagno({ 62, 40, 32, 255 }, { 206, 60, 34, 255 }, S); }, 24, T::Pattuglia, 45, 160, 1, 150, false, true, 1.8f, 0 },
        { "Serpente", [=] { return CreaSerpente({ 150, 100, 50, 255 }, { 226, 206, 160, 255 }, { 70, 40, 20, 255 }, S); }, 26, T::Pattuglia, 30, 0, 2, 200, false, true, 1.2f, 0 },
        { "Viverna", [=] { return CreaDrago(Drago({ 24, 74, 44, 255 }, { 50, 130, 78, 255 }, { 206, 214, 160, 255 }, { 12, 38, 22, 255 }, { 96, 170, 120, 255 }, { 240, 220, 60, 255 }), S, 1); }, 40, T::Boss, 45, 0, 30, 2000, false, true, 2.2f, 0 },
        { "Re Cenere", [=] { return CreaDrago(Drago({ 34, 28, 28, 255 }, { 66, 56, 54, 255 }, { 112, 76, 64, 255 }, { 14, 12, 12, 255 }, { 130, 26, 20, 255 }, { 255, 90, 20, 255 }), S, 1); }, 46, T::Boss, 50, 0, 45, 5000, false, true, 2.2f, 0 },
    };
    Raccolta r; r.nome = "Personaggi realistici"; r.autore = "Studio Videogiochi";
    r.descrizione = "Creature e persone scolpite in 3D, tutte animate.";
    for (auto& x : R) r.personaggi.push_back(Componi(x));
    using F = FunzioneOggetto;
    struct O { int c; const char* n; float m; F f; int v; const char* s; };
    for (const O& o : { O{ cose::CILIEGIE, "Ciliegie vere", 13, F::Raccogli, 10, "Moneta" }, O{ cose::BANANA, "Banana vera", 14, F::Raccogli, 20, "Moneta" }, O{ cose::ANGURIA, "Anguria vera", 16, F::Raccogli, 50, "Moneta" }, O{ cose::MELA, "Mela vera", 12, F::Raccogli, 20, "Moneta" }, O{ cose::UVA, "Uva vera", 14, F::Raccogli, 30, "Moneta" }, O{ cose::ARANCIA, "Arancia vera", 12, F::Raccogli, 20, "Moneta" }, O{ cose::PERA, "Pera vera", 14, F::Raccogli, 30, "Moneta" }, O{ cose::FRAGOLA, "Fragola vera", 11, F::Raccogli, 40, "Moneta" },
                         O{ cose::GEMMA_ROSSA, "Rubino", 12, F::Raccogli, 100, "Gemma" }, O{ cose::GEMMA_BLU, "Zaffiro", 12, F::Raccogli, 100, "Gemma" }, O{ cose::GEMMA_VERDE, "Smeraldo", 12, F::Raccogli, 100, "Gemma" }, O{ cose::PIETRA, "Pietra vera", 16, F::Decorazione, 0, "" },
                         O{ cose::AMPOLLA_ROSSA, "Ampolla rossa", 14, F::Cura, 1, "Cura" }, O{ cose::AMPOLLA_BLU, "Ampolla blu", 14, F::Raccogli, 150, "Gemma" }, O{ cose::AMPOLLA_ORO, "Ampolla d'oro", 14, F::Raccogli, 300, "Gemma" } }) r.oggetti.push_back(Cosa_(o.c, o.n, o.m, o.f, o.v, o.s));
    if (argc > 2) {   // foglio di controllo: una riga per personaggio
        int L = 150; Image g = GenImageColor(L * 16, L * (int)r.personaggi.size(), { 120, 132, 140, 255 }); int y = 0;
        for (auto& p : r.personaggi) { int x = 0; for (auto& a : p.disegno.animazioni) for (size_t i = 0; i < a.fotogrammi.size() && x < 16; i += a.nome == "fermo" ? 3 : a.nome == "corsa" ? 2 : a.nome == "vittoria" ? 3 : 1, x++) { auto& f = a.fotogrammi[i]; Image im{ (void*)f.px.data(), f.w, f.h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 }; float k = std::min(1.0f, (float)L / std::max(f.w, f.h)); float w = f.w * k, h = f.h * k; ImageDraw(&g, im, { 0, 0, (float)f.w, (float)f.h }, { x * L + (L - w) / 2, y * L + L - h, w, h }, WHITE); } y++; }
        ExportImage(g, argv[2]); UnloadImage(g);
    }
    std::string errore; bool ok = SalvaLibreria(argv[1], r, nullptr, errore);
    if (!ok) std::fprintf(stderr, "%s\n", errore.c_str()); else std::printf("%s: %d elementi\n", argv[1], r.Totale());
    return ok ? 0 : 1;   // la finestra nascosta si chiude da sola con il programma
}
