// Fotografa i modelli in 3D dello Studio e li scrive in cinque librerie esterne, che lo Studio legge dalla cartella Librerie:
//   25-PersonaggiRealistici   creature (bestiario.h) e oggetti (cose.h)
//   26-PersoneRealistiche     le persone dei giochi della Sala (Persona, arcade_sala.h)
//   27-MezziEScenari          carri, aerei, astronavi, insetti, alberi, case (mezzi.h)
//   28-GiochiDiPiattaforme    i personaggi e gli oggetti di Lumina, Nora e Bullone, Nilo (personaggi_piattaforme.h)
//   29-GiochiArcade           i personaggi di Nocciola, Sciame, Polvere, Lince, Querciaverde (personaggi_arcade.h)
// Serve solo quando nasce o cambia un modello.
//
//   make personaggi        (oppure: bin/crea_personaggi file.libreria creature|persone|mezzi|piattaforme|arcade [foglio.png [solo]])
#include "../src/bestiario.h"
#include "../src/cose.h"
#include "../src/ambiente.h"
#include "../src/lince_forme.h"
#include "../src/frutteto_forme.h"
#include "../src/sciame_forme.h"
#include "../src/polvere_forme.h"
#include "../src/querciaverde_forme.h"
#include "../src/platform_forme.h"
#include "../src/platform_luoghi.h"
#include "../src/raccolte.h"
#include "../src/sala_guerra.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <thread>

namespace arcade { namespace sala { bestie::Aspetto VesteDi(const Persona& p); } }      // arcade_sala.cpp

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
    float mira = 999;             // persone: l'attacco punta l'arma avanti (0) invece di colpire
    bool festa = true;            // con l'animazione "vittoria"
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
        m.azione = az; m.tAzione = 0; m.aTerra = terra; m.vel.y = vy; if (az == ATTACCO && r.mira < 500) { m.mira = r.mira; m.azione = FERMO; } Avanza(*v, m, salta);
        Ripresa a{ nome, 1 / passo, ripeti, {}, {} };
        for (int i = 0; i < n; i++) { if (m.mira < 500) { m.rinculo = i == 1 ? 1 : i == 2 ? 0.5f : 0; if (i == 0) Avanza(*v, m, 0.12f); } a.foto.push_back(Scatta(*v)); a.ordine.push_back(i); Avanza(*v, m, passo); }
        tutte.push_back(std::move(a));
    };
    if (!r.vola) {
        Azione_("salto", FERMO, false, -620, 2, 0.08f, 0.10f, false);
        Azione_("caduta", FERMO, false, 520, 2, 0.12f, 0.16f, true);
    }
    Azione_("attacco", ATTACCO, !r.vola, 0, 4, 0.09f, 0.05f, false);
    Azione_("colpito", COLPITO, !r.vola, 0, 2, 0.12f, 0.06f, false);
    if (r.festa) Azione_("vittoria", FESTA, !r.vola, 0, 8, 0.12f, 0.12f, true);
    return tutte;
}

bool gLeggero = false;      // colori a 6 bit: il file pesa molto meno e a occhio e' uguale
Fotogramma DaImmagine(const Image& im) {
    Fotogramma f; f.Nuovo(im.width, im.height); const Color* c = (const Color*)im.data;
    for (size_t i = 0; i < f.px.size(); i++) f.px[i] = c[i].a < 6 ? BLANK : gLeggero ? Color{ (unsigned char)(c[i].r & 0xFC), (unsigned char)(c[i].g & 0xFC), (unsigned char)(c[i].b & 0xFC), (unsigned char)(c[i].a > 247 ? 255 : c[i].a & 0xF8) } : c[i];
    return f;
}

PersonaggioDef ComponiDa(const Ricetta& r, std::vector<Ripresa> tutte, float mezzoFoto, float centroX);
PersonaggioDef Componi(const Ricetta& r) {
    auto vivo = r.crea(); scu::Attore at; { Moto m; vivo->Aggiorna(0.01f, m); at = vivo->Attore(); }
    return ComponiDa(r, Riprendi(r), at.mezzo, at.centro.x);
}
// Dalle foto delle pose al personaggio dello Studio: ritaglio comune, misura nel mondo, animazioni.
PersonaggioDef ComponiDa(const Ricetta& r, std::vector<Ripresa> tutte, float mezzoFoto, float centroX) {
    // il riquadro comune a tutte le pose: i piedi restano fermi in basso al centro
    int lato = tutte[0].foto[0].width; float ppu = lato / (mezzoFoto * 2);     // pixel della foto per unita'
    float piedeX = lato * 0.5f - centroX * ppu;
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

// Un mezzo o un animale a modello unico (mezzi.h): la fase da' le pose del movimento. 'mondo' = larghezza nel gioco.
struct Mobile { int mezzo; const char* nome; mezzi::Tinte t; float mondo; int pose; float fps, inclina, giro; TipoComportamento tipo; float velocita, salto; int energia, punti; bool vola; };
void Ritaglia(std::vector<Image>& v) {      // lo stesso ritaglio per tutte le pose
    int x0 = 9999, y0 = 9999, x1 = 0, y1 = 0;
    for (auto& im : v) { const Color* c = (const Color*)im.data; for (int y = 0; y < im.height; y++) for (int x = 0; x < im.width; x++) if (c[y * im.width + x].a > 20) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); } }
    for (auto& im : v) ImageCrop(&im, { (float)x0, (float)y0, (float)(x1 - x0 + 1), (float)(y1 - y0 + 1) });
}
PersonaggioDef Muovi(const Mobile& m) {
    arcade::sala::Girevole g; g.sbieco = m.giro; g.Mezzo(m.mezzo, m.t, 2, 1.75f, 0.35f, 768, m.inclina, std::max(2, m.pose)); std::vector<Image> v;
    for (int i = 0; i < m.pose; i++) { Image im = LoadImageFromTexture(g.v[i]); ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); v.push_back(im); }
    Ritaglia(v); float dens = std::min(DENSITA, MASSIMO / (std::max(1.0f, (float)v[0].height / v[0].width) * m.mondo + 1)); int w = (int)(m.mondo * dens), h = std::max(8, (int)(m.mondo * dens * v[0].height / v[0].width));
    PersonaggioDef p; p.nome = m.nome; p.autore = "Mezzi e scenari"; p.disegno.Nuovo(w, h, dens); p.disegno.liscio = true; p.disegno.animazioni.clear();
    Animazione corsa; corsa.nome = "corsa"; corsa.fps = m.fps; corsa.ripeti = true; for (auto& im : v) { ImageResize(&im, w, h); corsa.fotogrammi.push_back(DaImmagine(im)); UnloadImage(im); }
    Animazione fermo; fermo.nome = "fermo"; fermo.fps = m.vola ? m.fps : 4; fermo.ripeti = true; if (m.vola) fermo.fotogrammi = corsa.fotogrammi; else fermo.fotogrammi.push_back(corsa.fotogrammi[0]);
    p.disegno.animazioni.push_back(fermo); p.disegno.animazioni.push_back(corsa);
    Comportamento& c = p.comportamento; c.tipo = m.tipo; c.velocita = m.velocita; c.salto = m.salto; c.energia = m.energia; c.punti = m.punti; c.gravita = !m.vola; c.calpestabile = true;
    std::printf("%-20s %3dx%-3d %d pose\n", m.nome, w, h, (int)corsa.fotogrammi.size()); return p;
}
OggettoDef Posato(int mezzo, const char* nome, mezzi::Tinte t, float mondo, float giro, float inclina, FunzioneOggetto f, int valore, const char* suono) {
    std::vector<Image> v{ mezzi::Ritratto(mezzo, t, giro, inclina, 900) }; ImageFormat(&v[0], PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); Ritaglia(v); Image& im = v[0];
    float k = std::min(mondo * DENSITA, (float)MASSIMO) / std::max(im.width, im.height), dens = std::min(DENSITA, MASSIMO / mondo); ImageResize(&im, std::max(8, (int)(im.width * k)), std::max(8, (int)(im.height * k)));
    OggettoDef o; o.nome = nome; o.autore = "Mezzi e scenari"; o.funzione = f; o.valore = valore; o.suono = suono; o.disegno.Nuovo(im.width, im.height, dens); o.disegno.liscio = true; o.disegno.animazioni[0].fotogrammi[0] = DaImmagine(im); UnloadImage(im); return o;
}
Color C(unsigned h) { return { (unsigned char)(h >> 16), (unsigned char)(h >> 8), (unsigned char)h, 255 }; }
mezzi::Tinte Ti(unsigned a, unsigned b = 0xebebf0, unsigned v = 0x3c5a78, unsigned al = 0x2a8ae8) { mezzi::Tinte t; t.corpo = C(a); t.ali = C(b); t.vetro = C(v); t.altro = C(al); return t; }

#include "personaggi_piattaforme.h"
#include "personaggi_arcade.h"

void Persone(Raccolta& r) {
    using arcade::sala::Persona; using T = TipoComportamento;
    auto Vesti = [](const std::function<void(Persona&)>& f) { Persona p; p.pelle = "#e8b48c"; f(p); return p; };
    struct Chi { const char* nome; Persona p; T tipo; float velocita, salto; int energia, punti; };
    const std::vector<Chi> V = {
        { "Muratrice", Vesti([](Persona& p) { p.capelli = "#7a3a18"; p.stileCapelli = 1; p.ciglia = true; p.maglia = "#f0e8d8"; p.salopette = "#e87a1a"; p.cappello = "lavoro"; p.coloreCappello = "#f2c12e"; p.guanti = "#8a6a3a"; }), T::Giocatore, 115, 305, 3, 100 },
        { "Minatore", Vesti([](Persona& p) { p.capelli = "#3a2414"; p.maglia = "#a84a2a"; p.pantaloni = "#3a4a6a"; p.cappello = "minatore"; p.oggetto = "pala"; p.baffi = true; p.cintura = "#5a3a1a"; }), T::Giocatore, 110, 300, 3, 100 },
        { "Cavaliere", Vesti([](Persona& p) { p.cappello = "cavaliere"; p.coloreCappello = "#b8c0cc"; p.pennacchio = "#d8342a"; p.maglia = "#8a94a4"; p.pantaloni = "#5a6474"; p.scarpe = "#7a8494"; p.guanti = "#8a94a4"; p.oggetto = "spada"; p.scudo = "#b03030"; p.grosso = 1.1f; }), T::Giocatore, 105, 290, 4, 100 },
        { "Arciera", Vesti([](Persona& p) { p.capelli = "#a8501c"; p.stileCapelli = 2; p.ciglia = true; p.maglia = "#3a7a3a"; p.pantaloni = "#5a4028"; p.oggetto = "arco"; p.cintura = "#3a2414"; p.gilet = "#5a4020"; }), T::Giocatore, 125, 315, 3, 100 },
        { "Mago", Vesti([](Persona& p) { p.capelli = "#d8d8dc"; p.stileCapelli = 2; p.baffi = true; p.cappello = "mago"; p.coloreCappello = "#4a3ab8"; p.maglia = "#4a3ab8"; p.pantaloni = "#2a2468"; p.oggetto = "bastone"; p.cintura = "#e8c040"; }), T::Parla, 40, 0, 3, 100 },
        { "Spazzacamino", Vesti([](Persona& p) { p.capelli = "#2a1a10"; p.cappello = "cilindro"; p.coloreCappello = "#24242c"; p.maglia = "#5a5a66"; p.pantaloni = "#2a2a32"; p.sciarpa = "#c83a2a"; p.oggetto = "scopino"; p.fuliggine = true; }), T::Giocatore, 115, 305, 3, 100 },
        { "Cuoco", Vesti([](Persona& p) { p.capelli = "#2a1a10"; p.cappello = "cuoco"; p.coloreCappello = "#f8f8f8"; p.maglia = "#f4f4f4"; p.pantaloni = "#3a3a48"; p.baffi = true; p.sciarpa = "#d8342a"; p.grosso = 1.18f; }), T::Parla, 40, 0, 3, 100 },
        { "Postino", Vesti([](Persona& p) { p.capelli = "#5a3010"; p.cappello = "postino"; p.coloreCappello = "#2a4a9a"; p.maglia = "#3a5ab8"; p.pantaloni = "#2a3458"; p.oggetto = "lettera"; }), T::Parla, 60, 0, 3, 100 },
        { "Velocista", Vesti([](Persona& p) { p.capelli = "#6a4020"; p.maglia = "#e83a2a"; p.pantaloni = "#2a2a3a"; p.scarpe = "#f4f4f4"; p.gambeNude = p.braccia_nude = true; p.cappello = "fascia"; p.coloreCappello = "#e83a2a"; }), T::Giocatore, 150, 320, 3, 100 },
        { "Acrobata", Vesti([](Persona& p) { p.capelli = "#e8342a"; p.stileCapelli = 3; p.maglia = "#f2ead8"; p.gilet = "#7a2a24"; p.pantaloni = "#2c2c3c"; p.sciarpa = "#3a6ad8"; p.cintura = "#e8b83a"; }), T::Giocatore, 125, 340, 3, 100 },
        { "Pilota", Vesti([](Persona& p) { p.capelli = "#3a2010"; p.cappello = "pilota"; p.coloreCappello = "#7a5030"; p.maglia = "#7a5a38"; p.pantaloni = "#4a4a3a"; p.sciarpa = "#f0f0e8"; p.guanti = "#5a3a1a"; }), T::Giocatore, 115, 305, 3, 100 },
        { "Astronauta", Vesti([](Persona& p) { p.cappello = "visiera"; p.coloreCappello = "#e8eaf0"; p.maglia = "#e4e6ee"; p.pantaloni = "#d0d4e0"; p.scarpe = "#5a6474"; p.guanti = "#e87a2a"; p.cintura = "#e87a2a"; p.oggetto = "blaster"; }), T::Giocatore, 105, 330, 3, 100 },
        { "Soldato", arcade::sala::Soldato("#5a6a3a", "#4a5a30", "#e0b088", "fucile"), T::Spara, 45, 0, 2, 200 },
        { "Sentinella", arcade::sala::Soldato("#6a6a72", "#4a4a54", "#e8b48c", "fucile", "#b02a2a"), T::Spara, 45, 0, 3, 250 },
        { "Guerriero", arcade::sala::Soldato("#4a5a3a", "#2a1a10", "#c88a5c", "ascia", "#c8342a", true), T::Insegue, 70, 240, 3, 250 },
        { "Sgherro", Vesti([](Persona& p) { p.capelli = "#1a1410"; p.cappello = "berretto"; p.coloreCappello = "#5a2a80"; p.maglia = "#7a3aa8"; p.pantaloni = "#2a2a3a"; p.baffi = true; p.cintura = "#e8c040"; p.grosso = 1.12f; }), T::Insegue, 60, 200, 2, 200 },
        { "Pirata", Vesti([](Persona& p) { p.capelli = "#1a1410"; p.stileCapelli = 2; p.cappello = "bandana"; p.coloreCappello = "#c8342a"; p.maglia = "#f0e8d8"; p.gilet = "#4a2a1a"; p.pantaloni = "#3a3a5a"; p.oggetto = "spada"; p.baffi = true; p.pelle = "#c88a5c"; }), T::Insegue, 65, 220, 3, 250 },
        { "Regina", Vesti([](Persona& p) { p.capelli = "#d8b060"; p.stileCapelli = 2; p.ciglia = true; p.cappello = "corona"; p.coloreCappello = "#f0c030"; p.maglia = "#a82a5a"; p.pantaloni = "#6a1a3a"; p.cintura = "#f0c030"; }), T::Parla, 40, 0, 3, 100 },
    };
    for (auto& c : V) { Persona p = c.p; r.personaggi.push_back(Componi({ c.nome, [=] { return CreaUmano(arcade::sala::VesteDi(p), SCALA); }, 31, c.tipo, c.velocita, c.salto, c.energia, c.punti, false, true, 2.8f, 0 })); r.personaggi.back().autore = "Persone realistiche"; }
}
void MezziEScenari(Raccolta& r) {
    using namespace mezzi; using T = TipoComportamento; using F = FunzioneOggetto;
    const std::vector<Mobile> M = {
        { GRIFONE, "Cavaliere sul grifone", Ti(0xc89a4a, 0xf0e0b0, 0xb8c0cc, 0x2a8ae8), 60, 8, 12, 12, 20, T::Vola, 70, 0, 3, 300, true }, { GUFO, "Gufo", Ti(0x8a6a48, 0xf0e4cc), 26, 8, 14, 8, 25, T::Vola, 40, 0, 1, 120, true },
        { mezzi::FALCO, "Falco di brace", Ti(0xe8541a, 0xffc040), 44, 8, 14, 14, 15, T::Vola, 95, 0, 2, 250, true }, { mezzi::FENICE, "Fenice", Ti(0xe8481a, 0xffb030), 60, 8, 12, 16, 20, T::Boss, 60, 0, 20, 2000, true },
        { mezzi::APE, "Ape", Ti(0xf0b020, 0xf4f4ff), 20, 6, 24, 14, 20, T::Vola, 45, 0, 1, 100, true }, { mezzi::FARFALLA, "Farfalla", Ti(0x3a7ad8, 0xe87a2a), 22, 8, 14, 30, 25, T::Vola, 25, 0, 1, 80, true },
        { mezzi::ZANZARA, "Zanzara", Ti(0x5a5048, 0xe8f0ff), 20, 6, 24, 14, 20, T::Vola, 60, 0, 1, 120, true }, { mezzi::LUCCIOLA, "Lucciola", Ti(0xf0d040, 0xf4fff0), 18, 6, 24, 20, 20, T::Vola, 25, 0, 1, 60, true },
        { mezzi::GRILLO, "Grillo", Ti(0x5a9a3a, 0x3a7a2a), 26, 6, 14, 14, 20, T::Pattuglia, 45, 260, 1, 100, false }, { mezzi::COCCINELLA, "Coccinella", Ti(0xd82a20, 0x1a1a1a), 18, 6, 12, 18, 25, T::Pattuglia, 25, 0, 1, 60, false },
        { mezzi::TARTARUGA, "Tartaruga", Ti(0x5a8a3a, 0x7a5a30), 34, 8, 8, 14, 20, T::Pattuglia, 16, 0, 3, 120, false }, { mezzi::BOCCONCINO, "Bocconcino", Ti(0xffc820, 0x7a3a1a, 0xe85a1a, 0x3a7ad8), 26, 8, 14, 8, 25, T::Giocatore, 115, 305, 3, 100, false },
        { mezzi::BARATTOLO, "Barattolo di vernice", Ti(0x2a8ae8, 0xf4ead0), 26, 8, 12, 12, 25, T::Pattuglia, 45, 180, 2, 150, false }, { mezzi::CAMMINATORE, "Camminatore", Ti(0x8a94a4, 0xd87a2a), 40, 8, 8, 8, 15, T::Spara, 30, 0, 5, 400, false },
        { mezzi::ROBOT, "Robot", Ti(0x8a94a4, 0xd8a030), 30, 8, 10, 6, 25, T::Pattuglia, 35, 0, 3, 250, false }, { mezzi::ELICOTTERO, "Elicottero", Ti(0x5a6a3a, 0xc8c8c8), 80, 6, 24, 10, 10, T::Spara, 60, 0, 6, 500, true },
        { mezzi::CARRO, "Carro armato", Ti(0x6a7048, 0x4a4e34), 70, 1, 8, 10, 12, T::Spara, 30, 0, 8, 600, false }, { mezzi::DISCO, "Disco volante", Ti(0xa8b0c0, 0x5af0c0), 56, 6, 12, 12, 0, T::Vola, 55, 0, 3, 300, true },
        { mezzi::BIPLANO, "Biplano", Ti(0xc8342a, 0xf0e8d0), 66, 1, 8, 12, 12, T::Vola, 80, 0, 3, 300, true }, { mezzi::JET, "Jet", Ti(0x7a8494, 0xd8342a), 76, 1, 8, 12, 12, T::Vola, 120, 0, 4, 400, true },
    };
    for (auto& m : M) r.personaggi.push_back(Muovi(m));
    struct P { int m; const char* n; mezzi::Tinte t; float l, g, i; F f; int v; const char* s; };
    const std::vector<P> O = {
        { QUERCIA, "Quercia", Ti(0x4a8a3a), 110, 20, 6, F::Decorazione, 0, "" }, { PINO, "Abete", Ti(0x2a6a3a), 110, 20, 6, F::Decorazione, 0, "" }, { PALMA, "Palma", Ti(0x5a9a3a), 110, 40, 6, F::Decorazione, 0, "" }, { CESPUGLIO, "Cespuglio", Ti(0x4a8a3a), 36, 0, 8, F::Decorazione, 0, "" }, { ROCCE, "Rocce", Ti(0x8a8478), 44, 20, 10, F::Decorazione, 0, "" }, { SACCHI, "Sacchi di sabbia", Ti(0xb8a070), 44, 20, 12, F::Decorazione, 0, "" },
        { CASA, "Casa di paese", Ti(0xe0c8a0, 0x9a3a2a, 0x7ab0d8, 0x3a6a5a), 128, 60, 6, F::Decorazione, 0, "" }, { CASA, "Casa di mattoni", Ti(0xc07a58, 0x5a4a4a, 0x7ab0d8, 0x7a3a2a), 128, 120, 6, F::Decorazione, 0, "" }, { BARACCA, "Baracca", Ti(0x8a6a48), 100, 30, 8, F::Decorazione, 0, "" }, { FARO, "Faro", Ti(0xd8342a), 128, 20, 4, F::Decorazione, 0, "" }, { LAMPIONE, "Lampione", Ti(0x2a2e38), 80, 25, 4, F::Decorazione, 0, "" }, { OMBRELLONE, "Ombrellone", Ti(0xd8342a, 0xf8f4e8), 60, 20, 12, F::Decorazione, 0, "" }, { TEMPIO, "Tempio", Ti(0xc8b890), 128, 30, 8, F::Decorazione, 0, "" }, { OBELISCO, "Obelisco", Ti(0xc8b080), 90, 20, 6, F::Decorazione, 0, "" }, { CASAMATTA, "Bunker", Ti(0x8a8c84), 90, 25, 8, F::Decorazione, 0, "" }, { ROVINE, "Rovine", Ti(0xa8a090), 100, 25, 8, F::Decorazione, 0, "" },
        { BERLINA, "Automobile", Ti(0x2a6ad8), 76, 20, 10, F::Decorazione, 0, "" }, { SPORTIVA, "Auto sportiva", Ti(0xd8201a), 76, 20, 10, F::Decorazione, 0, "" }, { FURGONE, "Furgone", Ti(0xf0f0f0), 84, 20, 10, F::Decorazione, 0, "" }, { CAMION, "Camion", Ti(0x3a8a4a), 110, 20, 10, F::Decorazione, 0, "" }, { TRATTORE, "Trattore", Ti(0xd8481a), 64, 20, 10, F::Decorazione, 0, "" }, { MOTO, "Motocicletta", Ti(0x1a1a22), 44, 15, 8, F::Decorazione, 0, "" }, { BICI, "Bicicletta", Ti(0x2aa86a), 40, 12, 6, F::Decorazione, 0, "" }, { MOTOSCAFO, "Motoscafo", Ti(0xf0f0f0, 0xd8342a), 80, 20, 12, F::Decorazione, 0, "" },
        { NAVETTA, "Navetta spaziale", Ti(0xe8e8f0, 0x2a8ae8), 70, 20, 14, F::Decorazione, 0, "" }, { RAZZO, "Razzo", Ti(0xe8e8f0, 0xd8342a), 90, 20, 8, F::Decorazione, 0, "" }, { SATELLITE, "Satellite", Ti(0xc8c8d0), 60, 25, 14, F::Decorazione, 0, "" }, { ASTEROIDE, "Asteroide", Ti(0x8a7a70), 44, 20, 20, F::Pericolo, 1, "" },
        { CRISTALLO, "Cristallo", Ti(0x3ad8e8), 26, 20, 10, F::Raccogli, 100, "Gemma" }, { MINA, "Mina", Ti(0x3a3a44), 26, 20, 14, F::Pericolo, 1, "" }, { FUSTO, "Fusto", Ti(0xd84a2a), 24, 20, 14, F::Decorazione, 0, "" }, { mezzi::CASSA, "Cassa rinforzata", Ti(0xa87a48), 28, 25, 16, F::Cassa, 1, "" }, { PETARDO, "Petardo", Ti(0xd8302a), 18, 20, 14, F::Raccogli, 50, "Moneta" }, { OSTACOLO, "Ostacolo da corsa", Ti(0xe83a2a), 36, 40, 12, F::Decorazione, 0, "" }, { SPILLATRICE, "Macchina delle granite", Ti(0xe8e4e0), 40, -14, 12, F::Decorazione, 0, "" }, { GRANITA, "Granita", Ti(0xf0305a, 0x3ad8a8), 14, 0, 12, F::Cura, 1, "Cura" },
        { mezzi::STELLA, "Stella", Ti(0xffc820), 18, 0, 8, F::Raccogli, 200, "Gemma" }, { mezzi::CUORE, "Cuore", Ti(0xe8203a), 16, 0, 8, F::Cura, 1, "Cura" }, { FUNGO, "Fungo", Ti(0xd8302a, 0xf4ead8), 18, 20, 12, F::Molla, 1, "" }, { mezzi::FIORE, "Fiore", Ti(0xe85a9a, 0xffd040), 18, 0, 12, F::Decorazione, 0, "" }, { PACCO, "Pacco", Ti(0xc89a60, 0xd8342a), 18, 25, 18, F::Raccogli, 50, "Moneta" }, { PORTALE, "Traguardo", Ti(0x8a8f9a, 0x6a5aff), 60, 20, 6, F::Arrivo, 0, "" },
        { CAROTA, "Carota", Ti(0xe87a1a), 16, 0, 10, F::Raccogli, 20, "Moneta" }, { MELANZANA, "Melanzana", Ti(0x4a1a5a), 16, 0, 10, F::Raccogli, 20, "Moneta" }, { ZUCCA, "Zucca", Ti(0xe8801a), 18, 0, 12, F::Raccogli, 30, "Moneta" }, { PEPERONE, "Peperone", Ti(0xd8201a), 15, 0, 10, F::Raccogli, 20, "Moneta" }, { mezzi::POMODORO, "Pomodoro intero", Ti(0xe0281a), 14, 0, 12, F::Raccogli, 20, "Moneta" },
    };
    for (auto& o : O) r.oggetti.push_back(Posato(o.m, o.n, o.t, o.l, o.g, o.i, o.f, o.v, o.s));
    std::printf("%d oggetti\n", (int)r.oggetti.size());
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "Uso: crea_personaggi file.libreria creature|persone|mezzi|piattaforme|arcade [foglio.png [solo]]\n"); return 1; }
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
        { "Foca", [=] { return CreaFoca({ 92, 104, 122, 255 }, { 206, 212, 218, 255 }, S); }, 26, T::Pattuglia, 40, 0, 2, 120, false, true, 1.4f, 0 },
        { "Viverna", [=] { return CreaDrago(Drago({ 24, 74, 44, 255 }, { 50, 130, 78, 255 }, { 206, 214, 160, 255 }, { 12, 38, 22, 255 }, { 96, 170, 120, 255 }, { 240, 220, 60, 255 }), S, 1); }, 40, T::Boss, 45, 0, 30, 2000, false, true, 2.2f, 0 },
        { "Re Cenere", [=] { return CreaDrago(Drago({ 34, 28, 28, 255 }, { 66, 56, 54, 255 }, { 112, 76, 64, 255 }, { 14, 12, 12, 255 }, { 130, 26, 20, 255 }, { 255, 90, 20, 255 }), S, 1); }, 46, T::Boss, 50, 0, 45, 5000, false, true, 2.2f, 0 },
    };
    Raccolta r; r.autore = "Studio Videogiochi"; const std::string quale = argc > 2 ? argv[2] : "creature";
    if (quale == "persone") { r.nome = "Persone realistiche"; r.descrizione = "Gente in 3D con tutte le animazioni: mestieri, soldati, cavalieri, atleti."; Persone(r); }
    else if (quale == "mezzi") { r.nome = "Mezzi e scenari"; r.descrizione = "Carri, aerei, astronavi, insetti, alberi, case e ortaggi scolpiti in 3D."; MezziEScenari(r); }
    else if (quale == "piattaforme") { r.nome = "Giochi di piattaforme"; r.descrizione = "I personaggi, gli oggetti e i luoghi in 3D di Lumina, Nora e Bullone, Nilo."; const std::string solo = argc > 4 ? argv[4] : ""; Piattaforme(r, solo); OggettiPiattaforme(r, solo); if (solo.empty()) LuoghiPiattaforme(r); }
    else if (quale == "arcade") { r.nome = "Personaggi dei giochi arcade"; r.descrizione = "Nocciola, i robot di Lince, pistoleri e macchine a vapore, la gente e i mostri di Querciaverde."; PersonaggiArcade(r, argc > 4 ? argv[4] : ""); }
    else { r.nome = "Personaggi realistici"; r.descrizione = "Creature scolpite in 3D, tutte animate, e oggetti veri."; }
    if (quale == "creature") for (auto& x : R) r.personaggi.push_back(Componi(x));
    using F = FunzioneOggetto;
    struct O { int c; const char* n; float m; F f; int v; const char* s; };
    if (quale == "creature") for (const O& o : { O{ cose::MONETA, "Moneta d'oro", 11, F::Raccogli, 10, "Moneta" }, O{ cose::SCRIGNO, "Scrigno", 26, F::Raccogli, 500, "Gemma" }, O{ cose::CORONA, "Corona", 18, F::Raccogli, 500, "Gemma" }, O{ cose::CHIAVE, "Chiave vera", 14, F::Chiave, 1, "Moneta" }, O{ cose::QUADRO, "Quadro", 22, F::Raccogli, 300, "Gemma" }, O{ cose::STATUA, "Statua", 40, F::Decorazione, 0, "" }, O{ cose::VASO, "Vaso", 20, F::Raccogli, 100, "Gemma" }, O{ cose::OROLOGIO, "Orologio", 20, F::Raccogli, 200, "Gemma" }, O{ cose::COSCIOTTO, "Cosciotto", 16, F::Cura, 1, "Cura" }, O{ cose::UOVO, "Uovo", 12, F::Raccogli, 50, "Moneta" }, O{ cose::BIDONE, "Bidone", 28, F::Decorazione, 0, "" }, O{ cose::LAPIDE, "Lapide", 32, F::Decorazione, 0, "" }, O{ cose::CAMPANA, "Campana", 22, F::Interruttore, 1, "" }, O{ cose::TORCIA, "Torcia", 26, F::Decorazione, 0, "" }, O{ cose::ELMO, "Elmo", 18, F::Raccogli, 150, "Gemma" }, O{ cose::SACCO, "Sacco di monete", 20, F::Raccogli, 250, "Moneta" }, O{ cose::GELATO, "Gelato", 15, F::Cura, 1, "Cura" }, O{ cose::PASTICCINO, "Pasticcino", 14, F::Raccogli, 40, "Moneta" }, O{ cose::TOTEM, "Totem", 44, F::Decorazione, 0, "" },
                         O{ cose::PUGNALE, "Pugnale", 16, F::Raccogli, 100, "Moneta" }, O{ cose::ASCIA, "Ascia di pietra", 22, F::Raccogli, 150, "Moneta" }, O{ cose::CHIAVE_INGLESE, "Chiave inglese", 16, F::Raccogli, 50, "Moneta" },
                          O{ cose::CILIEGIE, "Ciliegie vere", 13, F::Raccogli, 10, "Moneta" }, O{ cose::BANANA, "Banana vera", 14, F::Raccogli, 20, "Moneta" }, O{ cose::ANGURIA, "Anguria vera", 16, F::Raccogli, 50, "Moneta" }, O{ cose::MELA, "Mela vera", 12, F::Raccogli, 20, "Moneta" }, O{ cose::UVA, "Uva vera", 14, F::Raccogli, 30, "Moneta" }, O{ cose::ARANCIA, "Arancia vera", 12, F::Raccogli, 20, "Moneta" }, O{ cose::PERA, "Pera vera", 14, F::Raccogli, 30, "Moneta" }, O{ cose::FRAGOLA, "Fragola vera", 11, F::Raccogli, 40, "Moneta" },
                         O{ cose::GEMMA_ROSSA, "Rubino", 12, F::Raccogli, 100, "Gemma" }, O{ cose::GEMMA_BLU, "Zaffiro", 12, F::Raccogli, 100, "Gemma" }, O{ cose::GEMMA_VERDE, "Smeraldo", 12, F::Raccogli, 100, "Gemma" }, O{ cose::PIETRA, "Pietra vera", 16, F::Decorazione, 0, "" },
                         O{ cose::AMPOLLA_ROSSA, "Ampolla rossa", 14, F::Cura, 1, "Cura" }, O{ cose::AMPOLLA_BLU, "Ampolla blu", 14, F::Raccogli, 150, "Gemma" }, O{ cose::AMPOLLA_ORO, "Ampolla d'oro", 14, F::Raccogli, 300, "Gemma" } }) r.oggetti.push_back(Cosa_(o.c, o.n, o.m, o.f, o.v, o.s));
    if (argc > 3) {   // foglio di controllo: una riga per personaggio
        int L = 150; Image g = GenImageColor(L * 16, L * ((int)r.personaggi.size() + ((int)r.oggetti.size() + 15) / 16), { 120, 132, 140, 255 }); int y = 0;
        for (auto& p : r.personaggi) { int x = 0; for (auto& a : p.disegno.animazioni) for (size_t i = 0; i < a.fotogrammi.size() && x < 16; i += a.nome == "fermo" ? 3 : a.nome == "corsa" ? 2 : a.nome == "vittoria" ? 3 : 1, x++) { auto& f = a.fotogrammi[i]; Image im{ (void*)f.px.data(), f.w, f.h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 }; float k = std::min(1.0f, (float)L / std::max(f.w, f.h)); float w = f.w * k, h = f.h * k; ImageDraw(&g, im, { 0, 0, (float)f.w, (float)f.h }, { x * L + (L - w) / 2, y * L + L - h, w, h }, WHITE); } y++; }
        for (size_t i = 0; i < r.oggetti.size(); i++) { auto& f = r.oggetti[i].disegno.animazioni[0].fotogrammi[0]; Image im{ (void*)f.px.data(), f.w, f.h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 }; float k = std::min(1.0f, (float)L / std::max(f.w, f.h)); ImageDraw(&g, im, { 0, 0, (float)f.w, (float)f.h }, { (float)(i % 16) * L, (float)L * ((int)r.personaggi.size() + (int)i / 16), f.w * k, f.h * k }, WHITE); }
        ExportImage(g, argv[3]); UnloadImage(g);
    }
    std::string errore; bool ok = SalvaLibreria(argv[1], r, nullptr, errore);
    if (!ok) std::fprintf(stderr, "%s\n", errore.c_str()); else std::printf("%s: %d elementi\n", argv[1], r.Totale());
    return ok ? 0 : 1;   // la finestra nascosta si chiude da sola con il programma
}
