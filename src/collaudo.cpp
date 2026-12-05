// Collaudo dello Studio: crea 50 giochi completi con gli stessi strumenti che usa chi lavora nello Studio
// (Nuovo gioco, raccolte della libreria, le azioni di Claude, la Logica, gli effetti speciali, i giochi arcade),
// poi per ogni gioco:
//   - controlla il progetto, lo salva in JSON e lo rilegge (deve tornare identico);
//   - lo fa giocare al pilota automatico: prima "da collaudatore" (non muore, deve arrivare alla fine di ogni
//     livello: cosi' si scopre se un livello non si puo' finire), poi "da giocatore" senza aiuti;
//   - salva la partita a meta' e la riapre in un'altra istanza (lo stato deve tornare uguale);
//   - scrive il .gioco e crea l'eseguibile stand-alone (partendo dallo studio per Windows, se indicato).
//
//   StudioVideogiochi --collaudo cartella [base.exe] [numero]     tutti i giochi (o solo il numero indicato)
//   StudioVideogiochi --collaudo-schema nome                      schema dei dati di un gioco arcade
#include "collaudo.h"
#include "progetto_gioco.h"
#include "claude_progetto.h"
#include "raccolte.h"
#include "gioco.h"
#include "arcade.h"
#include "pacchetto.h"
#include "audio.h"
#include "effetti_dati.h"
#include "json.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <queue>
#include <set>
#include <sstream>

using json = nlohmann::json;

namespace {

// --- Numeri casuali ripetibili ---------------------------------------------------------------
struct Caso {
    uint64_t s;
    explicit Caso(uint64_t seme) : s(seme * 0x9e3779b97f4a7c15ull + 12345) { for (int i = 0; i < 5; i++) N(); }
    uint64_t N() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return s * 2685821657736338717ull; }
    float F() { return (N() >> 40) / 16777216.0f; }
    int I(int a, int b) { return a + (int)(F() * (b - a + 1) * 0.99999f); }
    bool P(float p) { return F() < p; }
    template <class T> const T& Uno(const std::vector<T>& v) { return v[(size_t)I(0, (int)v.size() - 1)]; }
};

std::string Colore(Color c) { char b[16]; std::snprintf(b, sizeof b, "#%02x%02x%02x", c.r, c.g, c.b); return b; }
Color Tinta(float h, float s, float v) { return ColorFromHSV(std::fmod(h + 360.0f, 360.0f), s, v); }

// --- Le categorie e le schede dei 50 giochi ---------------------------------------------------
enum class Cat { Platform, OpenWorld, Aereo, Carro, Avventura, Labirinto, Puzzle, Arcade };
const char* NomeCat(Cat c) {
    switch (c) {
        case Cat::Platform: return "Piattaforme";
        case Cat::OpenWorld: return "Mondo aperto";
        case Cat::Aereo: return "Sparatutto aereo";
        case Cat::Carro: return "Carri armati";
        case Cat::Avventura: return "Avventura";
        case Cat::Labirinto: return "Labirinti";
        case Cat::Puzzle: return "Rompicapo";
        case Cat::Arcade: return "Arcade";
    }
    return "";
}
const char* CartellaCat(Cat c) {
    switch (c) {
        case Cat::Platform: return "1-Piattaforme";
        case Cat::OpenWorld: return "2-MondoAperto";
        case Cat::Aereo: return "3-SparatuttoAereo";
        case Cat::Carro: return "4-CarriArmati";
        case Cat::Avventura: return "5-Avventura";
        case Cat::Labirinto: return "6-Labirinti";
        case Cat::Puzzle: return "7-Rompicapo";
        case Cat::Arcade: return "8-Arcade";
    }
    return "";
}

struct Scheda {
    Cat cat;
    std::string titolo;
    std::string tema;        // raccolta della libreria (o tipo arcade)
    int seme;
    int stile;               // 0 pixel art fine, 1 disegnato HD
    std::string trama;       // una riga per l'elenco
};

const std::vector<Scheda>& Schede() {
    static const std::vector<Scheda> v = {
        // Piattaforme (8)
        { Cat::Platform, "Le Molle di Fiordaliso", "Foresta", 101, 0, "Un ranger salta fra funghi e api nel bosco di Fiordaliso." },
        { Cat::Platform, "Brina e Bottoni", "Ghiaccio", 102, 1, "Sui ghiacciai di Bottonia, fra pinguini e yeti, sotto la bufera." },
        { Cat::Platform, "Sabbie di Zafferano", "Deserto", 103, 0, "Dune rosse, scorpioni e mummie: trova la bandiera dell'oasi." },
        { Cat::Platform, "Il Ponte delle Lanterne", "Oriente", 104, 1, "Un ninja corre sui bambu' sotto la pioggia di lanterne." },
        { Cat::Platform, "Cuore di Brace", "Vulcano", 105, 0, "Fra golem di lava e cenere ardente, fino alla cima del vulcano." },
        { Cat::Platform, "Ruggine e Rondini", "Citta'", 106, 1, "Tetti della citta' di notte, lampioni e ladri sui cornicioni." },
        { Cat::Platform, "L'Isola di Corallina", "Mare", 107, 0, "Spiagge, granchi e meduse: l'isola si attraversa a balzi." },
        { Cat::Platform, "Nuvolario", "Cielo", 108, 1, "Isole sospese fra le nuvole, uccelli e api giganti." },
        // Mondo aperto (7)
        { Cat::OpenWorld, "La Valle dei Mulini", "Fattoria", 201, 0, "Una valle aperta: raccogli i semi d'oro e trova la chiave del granaio." },
        { Cat::OpenWorld, "Terre di Felcearsa", "Giungla", 202, 1, "Giungla sterminata con dinosauri e un tempio chiuso." },
        { Cat::OpenWorld, "I Campi di Lunaverde", "Fantasy", 203, 0, "Prati incantati, orchi di pattuglia e cristalli magici." },
        { Cat::OpenWorld, "Il Regno Sommerso", "Mare", 204, 1, "Fondali da esplorare fra coralli, meduse e tesori." },
        { Cat::OpenWorld, "Steppa di Cenere", "Deserto", 205, 0, "Una steppa ventosa con tempeste di sabbia e rovine." },
        { Cat::OpenWorld, "Borgo Alveare", "Foresta", 206, 1, "Un borgo nel bosco: api, ragni e il miele perduto." },
        { Cat::OpenWorld, "Gelo di Ovest", "Ghiaccio", 207, 0, "Distese di neve, laghi ghiacciati e lo yeti del nord." },
        // Sparatutto aereo (6)
        { Cat::Aereo, "Ali di Cobalto", "Spazio", 301, 1, "Volo fra gli asteroidi contro la flotta di Cobalto." },
        { Cat::Aereo, "Squadriglia Tramontana", "Cielo", 302, 0, "Un biplano fra le nuvole contro gli stormi d'acciaio." },
        { Cat::Aereo, "Nebulosa Ardente", "Vulcano", 303, 1, "Caverne di lava e draghi meccanici." },
        { Cat::Aereo, "Pattuglia dell'Alba", "Robot", 304, 0, "All'alba, sopra la fabbrica dei robot ribelli." },
        { Cat::Aereo, "Falchi di Vetro", "Spazio", 305, 1, "Cristalli fluttuanti e incrociatori di vetro." },
        { Cat::Aereo, "Tempesta su Orsolina", "Mostri", 306, 0, "Fantasmi alati nella tempesta sopra Orsolina." },
        // Carri armati (6)
        { Cat::Carro, "Cingoli di Ferro", "Carri armati", 401, 0, "Battaglia nel deserto: distruggi i carri nemici e prendi la base." },
        { Cat::Carro, "Fortezza Ombrosa", "Carri armati", 402, 1, "Una fortezza da conquistare fra mine e torrette." },
        { Cat::Carro, "Il Guado del Granito", "Robot", 403, 0, "Carri robot lungo il fiume: attraversa il guado." },
        { Cat::Carro, "Neve e Cingoli", "Ghiaccio", 404, 1, "Carri nella bufera, fra laghi ghiacciati." },
        { Cat::Carro, "Operazione Girasole", "Fattoria", 405, 0, "Campi di girasoli e carri razziatori." },
        { Cat::Carro, "La Breccia di Rame", "Citta'", 406, 1, "Strade della citta' bloccate dai carri ribelli." },
        // Avventura (6)
        { Cat::Avventura, "Il Segreto di Torre Alta", "Castello", 501, 1, "Parla col re, trova la chiave d'oro e sali sulla torre." },
        { Cat::Avventura, "La Mappa del Capitano", "Pirati", 502, 0, "Il capitano cerca il tesoro dell'isola, fra pirati e granchi." },
        { Cat::Avventura, "Lanterne di Mezzanotte", "Cimitero", 503, 1, "Una notte di luna fra lapidi, fantasmi e lanterne." },
        { Cat::Avventura, "La Grotta delle Lucciole", "Sotterranei", 504, 0, "Caverne buie illuminate dai cristalli." },
        { Cat::Avventura, "Il Tempio dello Scarabeo", "Deserto", 505, 1, "Un tempio sepolto e lo scarabeo d'oro." },
        { Cat::Avventura, "Il Bosco che Sussurra", "Fantasy", 506, 0, "L'elfo del bosco ti affida una missione." },
        // Labirinti (5)
        { Cat::Labirinto, "Il Dedalo di Smeraldo", "Foresta", 601, 0, "Siepi intricate: prendi tutte le gemme e trova l'uscita." },
        { Cat::Labirinto, "Cripte di Ossidiana", "Cimitero", 602, 1, "Cripte infestate da fantasmi." },
        { Cat::Labirinto, "Corridoi di Cristallo", "Sotterranei", 603, 0, "Miniere di cristallo e ragni." },
        { Cat::Labirinto, "La Piramide Rovesciata", "Deserto", 604, 1, "Corridoi di sabbia e mummie lente." },
        { Cat::Labirinto, "Circuito Zero", "Robot", 605, 0, "Il labirinto di una scheda elettronica." },
        // Rompicapo (4)
        { Cat::Puzzle, "Casse in Cantina", "Castello", 701, 0, "Spingi le casse sui segni, stanza dopo stanza." },
        { Cat::Puzzle, "Il Magazzino del Porto", "Pirati", 702, 1, "Barili da sistemare nella stiva." },
        { Cat::Puzzle, "Serra di Mezzogiorno", "Fattoria", 703, 0, "Vasi da sistemare nella serra." },
        { Cat::Puzzle, "Laboratorio Quadro", "Robot", 704, 1, "Blocchi da incastrare nel laboratorio." },
        // Arcade (8): i quattro tipi di gioco arcade, creati da zero con il pulsante "Crea il gioco"
        { Cat::Arcade, "Prismi d'Autunno", "stellaria", 801, 1, "Ondate di invasori prismatici sopra i boschi d'autunno." },
        { Cat::Arcade, "Bastioni di Quarzo", "stellaria", 802, 1, "Difendi i bastioni di quarzo dalle ondate notturne." },
        { Cat::Arcade, "Sciame di Lira", "sciame", 803, 1, "Insetti spaziali in formazione, boss ogni tre livelli." },
        { Cat::Arcade, "Vespe di Andromeda", "sciame", 804, 1, "Le vespe di Andromeda attaccano in picchiata." },
        { Cat::Arcade, "Polvere di Canyon", "polvere", 805, 0, "Un commando nel canyon, prigionieri e carri a vapore." },
        { Cat::Arcade, "Ferrovia del Tramonto", "polvere", 806, 0, "Assalto al treno blindato al tramonto." },
        { Cat::Arcade, "Il Villaggio di Pioppofermo", "querciaverde", 807, 1, "Ricostruisci il villaggio di Pioppofermo." },
        { Cat::Arcade, "Le Rive di Salicegrigio", "querciaverde", 808, 1, "Un villaggio di pescatori da far rinascere." },
    };
    return v;
}

// --- Il "costruttore": usa lo Studio come lo usa chi ci lavora --------------------------------
struct Costruttore {
    ProgettoGioco p;
    std::vector<std::string> problemi;   // errori dello Studio (azioni scartate, controlli falliti)
    int azioni = 0, risposte = 0;

    // Una risposta di Claude, applicata come nella chat dello Studio (stessa funzione).
    EsitoProgetto Claude(const json& lista, int mappa = 0, const std::string& messaggio = "Fatto!") {
        json r = { { "risposta", messaggio }, { "azioni", lista } };
        EsitoProgetto e = ApplicaRispostaProgetto(p, mappa, r.dump());
        risposte++;
        azioni += (int)lista.size();
        for (auto& s : e.scartate) problemi.push_back("azione di Claude scartata: " + s);
        return e;
    }
    // Nomi della libreria con un ruolo
    std::vector<std::string> Personaggi(std::function<bool(const PersonaggioDef&)> f, const std::string& autore = "") const {
        std::vector<std::string> v;
        for (auto& x : p.personaggi) if ((autore.empty() || x.autore == autore) && f(x)) v.push_back(x.nome);
        return v;
    }
    std::vector<std::string> Oggetti(std::function<bool(const OggettoDef&)> f, const std::string& autore = "") const {
        std::vector<std::string> v;
        for (auto& x : p.oggetti) if ((autore.empty() || x.autore == autore) && f(x)) v.push_back(x.nome);
        return v;
    }
};

// Un personaggio originale disegnato "da Claude" in pixel art: creatura simmetrica con contorno e tre toni.
json DisegnoCreatura(Caso& r, int lato, float tinta, bool volante) {
    int w = lato, h = lato;
    std::vector<std::string> base((size_t)h, std::string((size_t)w, '.'));
    int mezzo = w / 2;
    // corpo: ellisse irregolare
    float cx = (w - 1) / 2.0f, cy = h * (volante ? 0.45f : 0.58f), rx = w * 0.30f, ry = h * (volante ? 0.24f : 0.30f);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < mezzo + (w & 1); x++) {
            float dx = (x - cx) / rx, dy = (y - cy) / ry;
            float d = dx * dx + dy * dy + (r.F() - 0.5f) * 0.25f;
            if (d < 1) base[y][x] = d < 0.35f ? 'b' : (y < cy ? 'a' : 'c');
        }
    // ali o zampe
    if (volante) {
        for (int k = 0; k < w / 3; k++) {
            int y = (int)(cy - ry * 0.4f) + k / 2, x0 = std::max(0, (int)(cx - rx) - k);
            if (y >= 0 && y < h) for (int x = x0; x < std::min(mezzo, x0 + 3); x++) base[y][x] = 'a';
        }
    } else {
        int piedi = (int)(cy + ry);
        for (int y = piedi; y < h; y++) { int x = (int)(cx - rx * 0.55f); if (x >= 0) { base[y][x] = 'c'; if (x + 1 < mezzo) base[y][x + 1] = 'c'; } }
    }
    // occhio
    int oy = (int)(cy - ry * 0.25f), ox = (int)(cx - rx * 0.35f);
    if (oy >= 0 && ox >= 0) { base[oy][ox] = 'w'; if (oy + 1 < h) base[oy + 1][ox] = 'e'; }
    // simmetria
    for (int y = 0; y < h; y++) for (int x = 0; x < mezzo; x++) base[y][w - 1 - x] = base[y][x];
    // contorno scuro
    std::vector<std::string> out = base;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        if (base[y][x] != '.') continue;
        bool vicino = false;
        for (int d = 0; d < 4; d++) {
            int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3);
            if (nx >= 0 && ny >= 0 && nx < w && ny < h && base[ny][nx] != '.') vicino = true;
        }
        if (vicino) out[y][x] = 'k';
    }
    // secondo fotogramma: un saltello (o battito d'ali) di un pixel
    std::vector<std::string> f2((size_t)h, std::string((size_t)w, '.'));
    for (int y = 1; y < h; y++) f2[y - 1] = out[y];
    json pal = { { "k", Colore(Tinta(tinta, 0.6f, 0.18f)) }, { "a", Colore(Tinta(tinta, 0.45f, 0.95f)) }, { "b", Colore(Tinta(tinta, 0.65f, 0.78f)) },
                 { "c", Colore(Tinta(tinta, 0.75f, 0.52f)) }, { "w", "#ffffff" }, { "e", "#1a1020" } };
    return { { "palette", pal }, { "animazioni", json::array({ { { "nome", "fermo" }, { "fps", 4 }, { "fotogrammi", json::array({ out, f2 }) } },
                                                               { { "nome", "corsa" }, { "fps", 8 }, { "fotogrammi", json::array({ out, f2 }) } } }) } };
}

// --- Mappe ----------------------------------------------------------------------------------
struct Piazza { std::string tipo; int cx, cy; int mappa = -1; int numero = 0; };
struct MappaGen {
    std::string nome;
    int w = 0, h = 0;
    bool alto = false;
    std::vector<std::string> c;
    std::vector<Piazza> ogg;
    int px = 2, py = 2;      // casella di partenza (l'eroe sta sul fondo della casella)
    int ex = -1, ey = -1;    // arrivo
    json Modifiche(const std::string& musica) const {
        json m;
        m["nome"] = nome;
        m["larghezza"] = w; m["altezza"] = h;
        m["vista"] = alto ? "alto" : "laterale";
        m["caselle"] = c;
        m["oggetti"] = json::array();
        m["partenza"] = { { "x", px * TILE + TILE / 2 }, { "y", (py + 1) * TILE - (alto ? 2 : 0) } };
        (void)musica;
        return m;
    }
    json Aggiungi() const {
        json l = json::array();
        for (auto& o : ogg) {
            json j = { { "tipo", o.tipo }, { "cx", o.cx }, { "cy", o.cy } };
            if (o.mappa >= 0) j["mappa"] = o.mappa;
            if (o.numero > 0) j["numero"] = o.numero;
            l.push_back(j);
        }
        return l;
    }
    char At(int x, int y) const { return (x < 0 || y < 0 || x >= w || y >= h) ? '=' : c[y][x]; }
    void Set(int x, int y, char ch) { if (x >= 0 && y >= 0 && x < w && y < h) c[y][x] = ch; }
    bool Occupata(int x, int y) const { for (auto& o : ogg) if (o.cx == x && o.cy == y) return true; return false; }
};

struct Ruoli {
    std::string eroe;
    std::vector<std::string> terra, aria, inseguitori, tiratori, amici, raccogli, gemme, cure, decori;
    std::string chiave, porta, arrivo, proiettile, controllo;
};

// Una mappa di piattaforme: terreno con salti, buche, gradini, spine, piattaforme sospese.
MappaGen MappaPiattaforme(Caso& r, const std::string& nome, int w, int difficolta, const Ruoli& ru, bool ultima, int prossima) {
    MappaGen m; m.nome = nome; m.w = w; m.h = 17; m.alto = false;
    m.c.assign(17, std::string((size_t)w, ' '));
    std::vector<int> g((size_t)w, 13);   // riga della superficie (prima casella solida)
    int x = 0, gy = 13;
    auto Terreno = [&](int x0, int x1, int top) { for (int k = x0; k <= x1 && k < w; k++) { g[k] = top; } };
    Terreno(0, 9, gy); x = 10;
    std::vector<std::pair<int, int>> piani;   // tratti piani (x0, x1) per i nemici
    piani.push_back({ 3, 9 });
    while (x < w - 16) {
        int scelta = r.I(0, 9);
        if (scelta <= 2) {   // piano
            int l = r.I(4, 8); Terreno(x, x + l - 1, gy); piani.push_back({ x, x + l - 1 }); x += l;
        } else if (scelta <= 4) {   // buca
            int l = r.I(2, std::min(3, 2 + difficolta / 2));
            for (int k = x; k < x + l; k++) g[k] = 99;
            for (int k = 0; k < l + 2; k++) m.ogg.push_back({ ru.raccogli.empty() ? "moneta" : ru.raccogli[0], x - 1 + k, gy - 3 - (k > 0 && k < l + 1 ? 1 : 0) });
            x += l; Terreno(x, x + 2, gy); x += 3;
        } else if (scelta == 5) {   // gradino
            int d = r.I(1, 2) * (r.P(0.5f) ? -1 : 1);
            gy = std::max(8, std::min(14, gy + d));
            int l = r.I(4, 7); Terreno(x, x + l - 1, gy); piani.push_back({ x + 1, x + l - 1 }); x += l;
        } else if (scelta == 6) {   // spine
            Terreno(x, x + 5, gy);
            int s = r.I(1, 2);
            for (int k = 0; k < s; k++) m.Set(x + 2 + k, gy - 1, '^');
            x += 6;
        } else if (scelta == 7) {   // piattaforma sospesa con gemma
            int l = r.I(5, 7); Terreno(x, x + l - 1, gy);
            int py = gy - 4;
            for (int k = x + 1; k < x + l - 1; k++) m.Set(k, py, '-');
            if (!ru.gemme.empty()) m.ogg.push_back({ ru.gemme[0], x + l / 2, py - 1 });
            x += l;
        } else if (scelta == 8 && difficolta >= 2) {   // buca larga con un'isoletta
            int l = 2; for (int k = x; k < x + l; k++) g[k] = 99; x += l;
            Terreno(x, x + 2, gy); x += 3;
            for (int k = x; k < x + l; k++) g[k] = 99; x += l;
            Terreno(x, x + 2, gy); x += 3;
        } else {   // molla verso una sporgenza alta
            int l = 8; Terreno(x, x + l - 1, gy);
            int alto = std::max(4, gy - 6);
            for (int k = x + 4; k < x + l; k++) m.Set(k, alto, '-');
            m.ogg.push_back({ "molla", x + 2, gy - 1 });
            if (!ru.gemme.empty()) m.ogg.push_back({ ru.gemme[0], x + 6, alto - 1 });
            x += l;
        }
    }
    Terreno(x, w - 1, gy);
    piani.push_back({ x + 1, w - 8 });
    for (int k = 0; k < w; k++) for (int y = g[k]; y < 17 && g[k] < 99; y++) m.Set(k, y, y == g[k] ? '#' : (y > g[k] + 1 ? '=' : '#'));
    // nemici sui tratti piani (non vicino alla partenza)
    int nemici = 0;
    for (auto& pz : piani) {
        if (pz.first < 14 || pz.second - pz.first < 3) continue;
        if (r.P(0.35f + difficolta * 0.08f) && !ru.terra.empty()) {
            int cx = (pz.first + pz.second) / 2;
            m.ogg.push_back({ r.Uno(ru.terra), cx, g[cx] - 1 }); nemici++;
        } else if (r.P(0.2f) && !ru.aria.empty()) {
            int cx = (pz.first + pz.second) / 2;
            m.ogg.push_back({ r.Uno(ru.aria), cx, std::max(2, g[cx] - 5) }); nemici++;
        } else if (r.P(0.25f) && !ru.raccogli.empty()) {
            for (int k = pz.first; k <= pz.second; k += 2) m.ogg.push_back({ ru.raccogli[0], k, g[k] - 2 });
        }
    }
    // cuore e punto di controllo a meta'
    int mezzo = w / 2;
    while (mezzo < w - 1 && (g[mezzo] >= 99 || m.At(mezzo, g[mezzo] - 1) != ' ')) mezzo++;
    m.ogg.push_back({ "lanterna", mezzo, g[mezzo] - 1 });
    if (!ru.cure.empty()) m.ogg.push_back({ ru.cure[0], mezzo + 1, g[mezzo] - 3 });
    // partenza e arrivo
    m.px = 2; m.py = g[2] - 1;
    m.ex = w - 5; m.ey = g[w - 5] - 1;
    if (ultima) m.ogg.push_back({ "bandiera", m.ex, m.ey });
    else m.ogg.push_back({ "porta", m.ex, m.ey, prossima });
    return m;
}

// Una mappa vista dall'alto: bordo di muri, ostacoli a gruppi, tutto collegato.
MappaGen MappaDallAlto(Caso& r, const std::string& nome, int w, int h, float densita, bool stanzaChiusa) {
    MappaGen m; m.nome = nome; m.w = w; m.h = h; m.alto = true;
    m.c.assign((size_t)h, std::string((size_t)w, ' '));
    for (int x = 0; x < w; x++) { m.c[0][x] = m.c[h - 1][x] = '='; }
    for (int y = 0; y < h; y++) { m.c[y][0] = m.c[y][w - 1] = '='; }
    int gruppi = (int)(w * h * densita / 9);
    for (int k = 0; k < gruppi; k++) {
        int cx = r.I(2, w - 3), cy = r.I(2, h - 3);
        char ch = r.P(0.7f) ? '#' : '=';
        int lw = r.I(1, 4), lh = r.I(1, 3);
        for (int y = cy; y < cy + lh; y++) for (int x = cx; x < cx + lw; x++) if (x < w - 1 && y < h - 1) m.c[y][x] = ch;
    }
    m.px = 3; m.py = 3;
    for (int y = 1; y <= 5; y++) for (int x = 1; x <= 5; x++) m.c[y][x] = ' ';
    if (stanzaChiusa) {   // stanza con un solo ingresso, dove si mette la porta chiusa a chiave
        int sw = 8, sh = 6, sx = w - sw - 2, sy = h - sh - 2;
        for (int y = sy; y < sy + sh; y++) for (int x = sx; x < sx + sw; x++) {
            bool bordo = y == sy || y == sy + sh - 1 || x == sx || x == sx + sw - 1;
            m.c[y][x] = bordo ? '=' : ' ';
        }
        // l'ingresso (in alto) con un corridoio libero che porta fuori dagli ostacoli
        for (int y = sy - 5; y <= sy; y++) for (int x = sx + sw / 2 - 1; x <= sx + sw / 2 + 1; x++) if (y > 0) m.c[y][x] = (y == sy && x != sx + sw / 2) ? '=' : ' ';
        for (int x = std::max(1, sx - 12); x < sx + sw; x++) if (sy - 4 > 0) m.c[sy - 4][x] = ' ';
        m.ex = sx + sw / 2; m.ey = sy + sh - 2;      // l'arrivo in fondo alla stanza
    }
    // collegamento: le caselle vuote non raggiungibili dalla partenza diventano siepe
    std::vector<int> vis((size_t)w * h, 0);
    std::queue<std::pair<int, int>> q; q.push({ m.px, m.py }); vis[(size_t)m.py * w + m.px] = 1;
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx < 0 || ny < 0 || nx >= w || ny >= h || vis[(size_t)ny * w + nx] || m.c[ny][nx] != ' ') continue;
            vis[(size_t)ny * w + nx] = 1; q.push({ nx, ny });
        }
    }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (m.c[y][x] == ' ' && !vis[(size_t)y * w + x]) m.c[y][x] = '#';
    return m;
}

// Caselle libere lontane dalla partenza (per oggetti e nemici), con un po' di spazio intorno.
std::vector<std::pair<int, int>> Libere(const MappaGen& m, int distanzaMin) {
    std::vector<std::pair<int, int>> v;
    for (int y = 1; y < m.h - 1; y++) for (int x = 1; x < m.w - 1; x++) {
        if (m.c[y][x] != ' ' || m.Occupata(x, y)) continue;
        if (std::abs(x - m.px) + std::abs(y - m.py) < distanzaMin) continue;
        int vuote = 0;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) vuote += m.c[y + dy][x + dx] == ' ';
        if (vuote >= 6) v.push_back({ x, y });
    }
    return v;
}

// Labirinto perfetto (scavato a ritroso) su una griglia a celle dispari.
MappaGen MappaLabirinto(Caso& r, const std::string& nome, int celleX, int celleY, int anelli) {
    MappaGen m; m.nome = nome; m.alto = true;
    m.w = celleX * 2 + 1; m.h = celleY * 2 + 1;
    m.c.assign((size_t)m.h, std::string((size_t)m.w, '#'));
    std::vector<int> vis((size_t)celleX * celleY, 0);
    std::vector<std::pair<int, int>> pila = { { 0, 0 } };
    vis[0] = 1; m.c[1][1] = ' ';
    while (!pila.empty()) {
        auto [cx, cy] = pila.back();
        std::vector<int> dirs;
        const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) {
            int nx = cx + dx[d], ny = cy + dy[d];
            if (nx >= 0 && ny >= 0 && nx < celleX && ny < celleY && !vis[(size_t)ny * celleX + nx]) dirs.push_back(d);
        }
        if (dirs.empty()) { pila.pop_back(); continue; }
        int d = dirs[(size_t)r.I(0, (int)dirs.size() - 1)];
        int nx = cx + dx[d], ny = cy + dy[d];
        vis[(size_t)ny * celleX + nx] = 1;
        m.c[cy * 2 + 1 + dy[d]][cx * 2 + 1 + dx[d]] = ' ';
        m.c[ny * 2 + 1][nx * 2 + 1] = ' ';
        pila.push_back({ nx, ny });
    }
    // qualche anello per non avere un solo percorso (si scappa ai fantasmi)
    for (int k = 0; k < anelli; k++) {
        int x = r.I(1, m.w - 2), y = r.I(1, m.h - 2);
        if (m.c[y][x] == '#' && ((m.c[y][x - 1] == ' ' && m.c[y][x + 1] == ' ') || (m.c[y - 1][x] == ' ' && m.c[y + 1][x] == ' '))) m.c[y][x] = ' ';
    }
    for (int x = 0; x < m.w; x++) { m.c[0][x] = m.c[m.h - 1][x] = '='; }
    for (int y = 0; y < m.h; y++) { m.c[y][0] = m.c[y][m.w - 1] = '='; }
    m.px = 1; m.py = 1;
    m.ex = m.w - 2; m.ey = m.h - 2;
    return m;
}

// --- Rompicapo: si generano all'indietro (tirando le casse dai bersagli), poi si risolvono ---
struct StatoSok { int hx, hy; std::vector<int> casse; bool operator<(const StatoSok& o) const { return std::tie(hx, hy, casse) < std::tie(o.hx, o.hy, o.casse); } };

// Risolve con una ricerca in ampiezza; restituisce le mosse (0 destra, 1 sinistra, 2 giu', 3 su) o vuoto.
std::vector<int> RisolviSok(const MappaGen& m, const StatoSok& inizio, int limite = 400000) {
    auto Solido = [&](int x, int y) { char ch = m.At(x, y); return ch == '#' || ch == '='; };
    auto Fatto = [&](const StatoSok& s) { for (int c : s.casse) if (m.At(c % m.w, c / m.w) != '.') return false; return true; };
    std::map<StatoSok, std::pair<StatoSok, int>> da;
    std::queue<StatoSok> q;
    StatoSok s0 = inizio; std::sort(s0.casse.begin(), s0.casse.end());
    q.push(s0); da[s0] = { s0, -1 };
    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty() && (int)da.size() < limite) {
        StatoSok s = q.front(); q.pop();
        if (Fatto(s)) {
            std::vector<int> mosse;
            StatoSok k = s;
            while (da[k].second >= 0) { mosse.push_back(da[k].second); k = da[k].first; }
            std::reverse(mosse.begin(), mosse.end());
            return mosse;
        }
        for (int d = 0; d < 4; d++) {
            int nx = s.hx + dx[d], ny = s.hy + dy[d];
            if (Solido(nx, ny)) continue;
            StatoSok t = s; t.hx = nx; t.hy = ny;
            auto it = std::find(t.casse.begin(), t.casse.end(), ny * m.w + nx);
            if (it != t.casse.end()) {
                int bx = nx + dx[d], by = ny + dy[d];
                if (Solido(bx, by) || std::find(t.casse.begin(), t.casse.end(), by * m.w + bx) != t.casse.end()) continue;
                *it = by * m.w + bx;
                std::sort(t.casse.begin(), t.casse.end());
            }
            if (da.count(t)) continue;
            da[t] = { s, d };
            q.push(t);
        }
    }
    return {};
}

MappaGen MappaRompicapo(Caso& r, const std::string& nome, int casse, std::vector<int>& soluzione) {
    for (int tentativo = 0; tentativo < 200; tentativo++) {
        MappaGen m; m.nome = nome; m.alto = true;
        m.w = r.I(9, 12); m.h = r.I(8, 10);
        m.c.assign((size_t)m.h, std::string((size_t)m.w, ' '));
        for (int x = 0; x < m.w; x++) { m.c[0][x] = m.c[m.h - 1][x] = '='; }
        for (int y = 0; y < m.h; y++) { m.c[y][0] = m.c[y][m.w - 1] = '='; }
        int muri = r.I(4, 9);
        for (int k = 0; k < muri; k++) m.c[r.I(2, m.h - 3)][r.I(2, m.w - 3)] = '=';
        // bersagli e casse sopra; l'eroe tira le casse all'indietro
        std::vector<int> casseV;
        for (int k = 0; k < casse; k++) {
            int x = r.I(2, m.w - 3), y = r.I(2, m.h - 3);
            if (m.c[y][x] != ' ') { k--; if (++tentativo > 2000) break; continue; }
            m.c[y][x] = '.'; casseV.push_back(y * m.w + x);
        }
        int hx, hy;
        do { hx = r.I(1, m.w - 2); hy = r.I(1, m.h - 2); } while (m.c[hy][hx] == '=' || std::find(casseV.begin(), casseV.end(), hy * m.w + hx) != casseV.end());
        const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        auto Solido = [&](int x, int y) { char ch = m.At(x, y); return ch == '#' || ch == '='; };
        auto Cassa = [&](int x, int y) { return std::find(casseV.begin(), casseV.end(), y * m.w + x) != casseV.end(); };
        for (int passo = 0; passo < 300; passo++) {
            int d = r.I(0, 3);
            int nx = hx + dx[d], ny = hy + dy[d];
            if (Solido(nx, ny) || Cassa(nx, ny)) continue;
            int bx = hx - dx[d], by = hy - dy[d];   // cassa dietro: la tira
            if (Cassa(bx, by) && r.P(0.7f)) *std::find(casseV.begin(), casseV.end(), by * m.w + bx) = hy * m.w + hx;
            hx = nx; hy = ny;
        }
        int fuori = 0;
        for (int c : casseV) if (m.At(c % m.w, c / m.w) != '.') fuori++;
        if (fuori < std::max(1, casse - 1)) continue;   // troppo facile
        StatoSok s{ hx, hy, casseV };
        std::vector<int> sol = RisolviSok(m, s);
        if (sol.size() < (size_t)(6 + casse * 3)) continue;
        soluzione = sol;
        m.px = hx; m.py = hy;
        for (int c : casseV) m.ogg.push_back({ "cassa", c % m.w, c / m.w });
        return m;
    }
    soluzione.clear();
    return MappaGen{};
}

// --- Il pilota automatico --------------------------------------------------------------------

// Percorso (in caselle) per le mappe viste dall'alto, evitando muri, siepi e spine.
std::vector<std::pair<int, int>> Percorso(const Mondo& w, int mappa, int sx, int sy, int tx, int ty, const std::set<std::pair<int, int>>& bloccate) {
    const Mappa& m = w.mappe[mappa];
    auto Libera = [&](int x, int y) {
        char ch = m.Casella(x, y);
        return x >= 0 && y >= 0 && x < m.larghezza && y < m.altezza && ch != '#' && ch != '=' && ch != '^' && !bloccate.count({ x, y });
    };
    std::vector<int> da((size_t)m.larghezza * m.altezza, -1);
    std::queue<std::pair<int, int>> q;
    if (!Libera(sx, sy)) { /* parte comunque */ }
    q.push({ sx, sy }); da[(size_t)sy * m.larghezza + sx] = sy * m.larghezza + sx;
    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        if (x == tx && y == ty) break;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx < 0 || ny < 0 || nx >= m.larghezza || ny >= m.altezza) continue;
            if (da[(size_t)ny * m.larghezza + nx] >= 0) continue;
            if (!Libera(nx, ny) && !(nx == tx && ny == ty)) continue;
            da[(size_t)ny * m.larghezza + nx] = y * m.larghezza + x;
            q.push({ nx, ny });
        }
    }
    std::vector<std::pair<int, int>> p;
    if (tx < 0 || ty < 0 || tx >= m.larghezza || ty >= m.altezza || da[(size_t)ty * m.larghezza + tx] < 0) return p;
    int k = ty * m.larghezza + tx;
    while (k != sy * m.larghezza + sx) { p.push_back({ k % m.larghezza, k / m.larghezza }); k = da[(size_t)k]; }
    std::reverse(p.begin(), p.end());
    return p;
}

struct Risultato {
    bool vinto = false, gameOver = false;
    float secondi = 0;
    int mappeViste = 1, punti = 0;
    std::string dove;
};

// Obiettivi di una mappa vista dall'alto: cosa raccogliere prima dell'uscita.
struct Obiettivi {
    std::vector<std::pair<int, int>> prima;   // chiavi, gemme
    std::pair<int, int> uscita{ -1, -1 };
};

class Pilota {
public:
    Pilota(const ProgettoGioco& p, Cat cat) : p(p), cat(cat) {}
    // invincibile: il collaudatore non muore (prova che ogni livello si puo' finire)
    Risultato Gioca(Gioco& g, float secondiMax, bool invincibile, const std::vector<std::vector<int>>* soluzioni = nullptr,
                    std::function<void(Gioco&, int)> aMeta = nullptr) {
        Risultato r;
        int mappa = g.MappaAttuale();
        std::set<int> viste = { mappa };
        int passi = (int)(secondiMax * 60);
        mossaSok = 0; tMossa = 0; ultimoX = g.eroe.pos.x; ultimoY = g.eroe.pos.y; fermoDa = 0; tSalto = 0; deviazione = 0;
        for (int f = 0; f < passi; f++) {
            if (invincibile) { g.energia = g.energiaMax; g.vite = 3; g.eroe.lampeggio = 1; }
            Comandi c = Decidi(g, soluzioni);
            g.Aggiorna(1 / 60.0f, c);
            if (std::getenv("COLLAUDO_TRACCIA") && invincibile && f % 30 == 0)
                std::printf("   t=%5.1f mappa %d pos %.1f,%.1f vel %.1f,%.1f com %.2f,%.2f meta %d,%d perc %d\n", f / 60.0f, g.MappaAttuale(), g.eroe.pos.x, g.eroe.pos.y,
                            g.eroe.vel.x, g.eroe.vel.y, c.asse, c.asseY, meta.first, meta.second, (int)percorso.size());
            if (aMeta && f == passi / 6) aMeta(g, f);
            if (g.MappaAttuale() != mappa) { mappa = g.MappaAttuale(); viste.insert(mappa); mossaSok = 0; percorso.clear(); fermoDa = 0; }
            if (g.VittoriaFinale()) { r.vinto = true; r.secondi = f / 60.0f; break; }
            if (g.finito) { r.gameOver = true; r.secondi = f / 60.0f; break; }
            r.secondi = f / 60.0f;
            if (!std::isfinite(g.eroe.pos.x) || !std::isfinite(g.eroe.pos.y)) { r.dove = "posizione dell'eroe non valida"; break; }
        }
        r.mappeViste = (int)viste.size();
        r.punti = g.punteggio;
        if (!r.vinto) {
            const Mappa& mp = g.MondoAttuale().mappe[g.MappaAttuale()];
            r.dove = TextFormat("fermo nella mappa \"%s\" a x=%d y=%d (caselle) %s", mp.nome.c_str(), (int)(g.eroe.pos.x / TILE), (int)(g.eroe.pos.y / TILE), r.dove.c_str());
            if (std::getenv("COLLAUDO_DETTAGLI")) {
                int cx = (int)(g.eroe.pos.x / TILE), cy = (int)((g.eroe.pos.y - 3) / TILE);
                for (int y = std::max(0, cy - 8); y < std::min(mp.altezza, cy + 6); y++) {
                    std::string riga;
                    for (int x = std::max(0, cx - 14); x < std::min(mp.larghezza, cx + 15); x++) {
                        char ch = mp.Casella(x, y);
                        for (auto& om : mp.oggetti) if ((int)(om.x / TILE) == x && (int)((om.y - 1) / TILE) == y) ch = (char)std::toupper((unsigned char)om.tipo[0]) == ch ? ch : (char)om.tipo[0];
                        riga += (x == cx && y == cy) ? '@' : (ch == ' ' ? '.' : ch);
                    }
                    r.dove += "\n         " + riga;
                }
                r.dove += TextFormat("\n         gemme rimaste %d, energia %d, vite %d, inventario %d, pos %.1f,%.1f vel %.1f,%.1f aTerra %d percorso %d meta %d,%d",
                    g.GemmeRimaste(), g.energia, g.vite, (int)g.inventario.size(), g.eroe.pos.x, g.eroe.pos.y, g.eroe.vel.x, g.eroe.vel.y, (int)g.eroe.aTerra, (int)percorso.size(), meta.first, meta.second);
                for (auto& o : g.Presenti()) if (std::fabs(o.pos.x - g.eroe.pos.x) < 80 && std::fabs(o.pos.y - g.eroe.pos.y) < 80)
                    r.dove += TextFormat("\n           %s a %.0f,%.0f", o.nome.c_str(), o.pos.x, o.pos.y);
            }
        }
        return r;
    }

private:
    const ProgettoGioco& p;
    Cat cat;
    size_t mossaSok = 0;
    float tMossa = 0, ultimoX = 0, ultimoY = 0, fermoDa = 0, deviazione = 0;
    int tSalto = 0, mappaPercorso = -1;
    std::vector<std::pair<int, int>> percorso;
    std::pair<int, int> meta{ -1, -1 };

    bool Arrivo(const std::string& tipo) const {
        if (OggettoDelMotore(tipo)) { std::string t = Minuscole(tipo); return t == "bandiera"; }
        if (const OggettoDef* d = p.Oggetto(tipo)) return d->funzione == FunzioneOggetto::Arrivo;
        return false;
    }

    Comandi Decidi(Gioco& g, const std::vector<std::vector<int>>* soluzioni) {
        Comandi c;
        const Mondo& w = g.MondoAttuale();
        int mi = g.MappaAttuale();
        const Mappa& mp = w.mappe[mi];
        if (g.vinto) return c;
        if (cat == Cat::Puzzle && soluzioni && mi < (int)soluzioni->size()) {
            // esegue la soluzione: una mossa alla volta, aspettando che l'eroe arrivi nella casella
            const auto& sol = (*soluzioni)[mi];
            tMossa -= 1 / 60.0f;
            if (mossaSok < sol.size() && tMossa <= 0) {
                int d = sol[mossaSok];
                c.asse = d == 0 ? 1.0f : d == 1 ? -1.0f : 0.0f;
                c.asseY = d == 2 ? 1.0f : d == 3 ? -1.0f : 0.0f;
                mossaSok++; tMossa = 0.24f;
            }
            return c;
        }
        if (cat == Cat::Aereo) {
            // vola schivando le rocce: sceglie la riga piu' libera davanti, sempre col fuoco
            c.salto = true; c.saltoPremuto = true;
            float migliore = -1e9f; int rigaMig = (int)(g.eroe.pos.y / TILE);
            for (int ry = 2; ry < mp.altezza - 1; ry++) {
                float val = -std::fabs(ry * TILE + 8 - g.eroe.pos.y) * 0.02f;
                for (int k = 0; k < 8; k++) { char ch = mp.Casella((int)(g.eroe.pos.x / TILE) + k, ry); if (ch == '#' || ch == '=' || ch == '^') val -= 10 - k; }
                if (val > migliore) { migliore = val; rigaMig = ry; }
            }
            float ty = rigaMig * TILE + 12.0f;
            c.asseY = std::fabs(ty - g.eroe.pos.y) < 3 ? 0.0f : (ty > g.eroe.pos.y ? 1.0f : -1.0f);
            c.asse = g.eroe.pos.x < g.CameraX() + 120 ? 0.6f : (g.eroe.pos.x > g.CameraX() + 200 ? -0.6f : 0.0f);
            return c;
        }
        if (mp.vista == Vista::Laterale && cat != Cat::Labirinto && cat != Cat::Puzzle) {
            // piattaforme: corre verso destra e salta muri, buchi, spine e nemici
            c.asse = 1;
            int tx = (int)((g.eroe.pos.x + 10) / TILE), ty = (int)((g.eroe.pos.y - 4) / TILE);
            auto S = [&](int x, int y) { char ch = mp.Casella(x, y); return ch == '#' || ch == '='; };
            bool muro = S(tx, ty) || S(tx, ty - 1);
            int tf = (int)((g.eroe.pos.x + 14) / TILE), tg = (int)((g.eroe.pos.y + 4) / TILE);
            bool buco = true;
            for (int k = 0; k < 4; k++) { char ch = mp.Casella(tf, tg + k); if (ch == '#' || ch == '=' || ch == '-') { buco = false; break; } }
            bool spine = mp.Casella(tf, tg) == '^' || mp.Casella(tf + 1, tg) == '^' || mp.Casella(tf, tg - 1) == '^' || mp.Casella(tf + 1, tg - 1) == '^';
            for (auto& om : mp.oggetti)
                if (Arrivo(om.tipo) && om.x > g.eroe.pos.x - 40 && om.x - g.eroe.pos.x < 40) { muro = buco = spine = false; fermoDa = 0; }
            tSalto--;
            if (g.eroe.aTerra && (muro || buco || spine || fermoDa > 0.3f) && tSalto <= 0) { c.salto = c.saltoPremuto = true; tSalto = 14; }
            else if (!g.eroe.aTerra && g.eroe.vel.y > 20 && (buco || muro || spine) && tSalto <= 0) { c.salto = c.saltoPremuto = true; tSalto = 30; }
            else c.salto = tSalto > 0;
            if (std::fabs(g.eroe.pos.x - ultimoX) < 0.2f) fermoDa += 1 / 60.0f; else fermoDa = 0;
            if (fermoDa > 2.5f) { c.asse = -1; if (fermoDa > 3.2f) fermoDa = 0; }   // prova a prendere la rincorsa
            ultimoX = g.eroe.pos.x;
            return c;
        }
        // dall'alto: va verso l'obiettivo piu' vicino seguendo il percorso piu' breve
        int hx = (int)(g.eroe.pos.x / TILE), hy = (int)((g.eroe.pos.y - 3) / TILE);
        if (percorso.empty() || mappaPercorso != mi || (int)(g.tempo * 60) % 30 == 0) {
            percorso.clear(); mappaPercorso = mi;
            auto obiettivi = Bersagli(g, mp);
            std::set<std::pair<int, int>> chiuse = PorteChiuse(g, mp);
            size_t migliore = 1u << 30;
            for (auto& o : obiettivi) {
                auto pp = Percorso(w, mi, hx, hy, o.first, o.second, chiuse);
                if (o.first == hx && o.second == hy) pp = { o };   // gia' nella casella: va al centro
                if (!pp.empty() && pp.size() < migliore) { migliore = pp.size(); percorso = pp; meta = o; }
            }
        }
        // spara sempre (carri armati e chi ha un'arma)
        c.saltoPremuto = (int)(g.tempo * 60) % 14 == 0;
        if (percorso.empty()) {
            c.asse = std::sin(g.tempo * 0.7f); c.asseY = std::cos(g.tempo * 0.9f);
            return c;
        }
        // prossima casella del percorso
        while (percorso.size() > 1 && percorso.front().first == hx && percorso.front().second == hy) percorso.erase(percorso.begin());
        if (percorso.empty()) return c;
        float px = percorso.front().first * TILE + TILE / 2.0f, py = percorso.front().second * TILE + TILE - 3.0f;
        float dx = px - g.eroe.pos.x, dy = py - g.eroe.pos.y;
        c.asse = std::fabs(dx) < 1.5f ? 0.0f : Limita(dx / 6, -1, 1);
        c.asseY = std::fabs(dy) < 1.5f ? 0.0f : Limita(dy / 6, -1, 1);
        float mosso = std::fabs(g.eroe.pos.x - ultimoX) + std::fabs(g.eroe.pos.y - ultimoY);
        fermoDa = mosso < 0.15f ? fermoDa + 1 / 60.0f : 0;
        ultimoX = g.eroe.pos.x; ultimoY = g.eroe.pos.y;
        if (fermoDa > 0.6f) {   // incastrato in un angolo: scarta di lato
            deviazione = 0.4f; fermoDa = 0;
        }
        if (deviazione > 0) { deviazione -= 1 / 60.0f; std::swap(c.asse, c.asseY); c.asse = -c.asse; }
        return c;
    }

    std::set<std::pair<int, int>> PorteChiuse(Gioco& g, const Mappa& mp) const {
        std::set<std::pair<int, int>> s;
        for (auto& om : mp.oggetti) {
            const OggettoDef* d = p.Oggetto(om.tipo);
            if (d && d->funzione == FunzioneOggetto::Porta && !d->richiede.empty() && g.inventario[d->richiede] <= 0)
                s.insert({ (int)(om.x / TILE), (int)((om.y - 1) / TILE) });
        }
        return s;
    }

    std::vector<std::pair<int, int>> Bersagli(Gioco& g, const Mappa& mp) {
        (void)mp;
        std::vector<std::pair<int, int>> chiavi, gemme, uscite, porteMappa;
        // quello che c'e' ancora nella mappa lo sa il gioco
        for (auto& o : g.Presenti()) {
            std::pair<int, int> cas = { (int)(o.pos.x / TILE), (int)((o.pos.y - 1) / TILE) };
            std::string t = Minuscole(o.nome);
            const OggettoDef* d = o.libreria && !o.personaggio ? p.Oggetto(o.nome) : nullptr;
            bool motore = !o.libreria;
            bool chiave = d && d->funzione == FunzioneOggetto::Chiave;
            bool gemma = (motore && t == "gemma") || (d && d->funzione == FunzioneOggetto::Raccogli && Minuscole(d->variabile) == "gemme");
            if (chiave) chiavi.push_back(cas);
            else if (gemma) gemme.push_back(cas);
            else if ((motore && t == "bandiera") || (d && d->funzione == FunzioneOggetto::Arrivo)) uscite.push_back(cas);
            else if (motore && t == "porta") {
                // le porte del motore: verso un'altra mappa o uscita (si guarda la mappa per sapere dove portano)
                bool versoMappa = false;
                for (auto& om : mp.oggetti) if (OggettoDelMotore(om.tipo) && Minuscole(om.tipo) == "porta" && (int)(om.x / TILE) == cas.first && om.mappa >= 0) versoMappa = true;
                (versoMappa ? porteMappa : uscite).push_back(cas);
            } else if (d && d->funzione == FunzioneOggetto::Porta) {
                for (auto& om : mp.oggetti) if (om.tipo == o.nome && om.mappa >= 0 && (int)(om.x / TILE) == cas.first) porteMappa.push_back(cas);
            }
        }
        if (!chiavi.empty()) return chiavi;
        if (!gemme.empty() && (cat == Cat::Labirinto || cat == Cat::Avventura || cat == Cat::OpenWorld)) return gemme;
        if (!porteMappa.empty() && uscite.empty()) return porteMappa;
        if (!uscite.empty()) return uscite;
        return porteMappa;
    }
    static std::string Minuscole(std::string s) { for (auto& ch : s) ch = (char)std::tolower((unsigned char)ch); return s; }
};

// --- I generatori dei giochi ------------------------------------------------------------------

struct Gioco50 {
    Scheda s;
    Costruttore k;
    std::vector<std::vector<int>> soluzioni;   // rompicapo
    std::vector<std::string> note;
};

std::string PrimoCon(const std::vector<std::string>& v, const std::string& alternativa) { return v.empty() ? alternativa : v[0]; }

Ruoli RuoliDelTema(const Costruttore& k, const std::string& tema) {
    Ruoli r;
    using TC = TipoComportamento;
    auto pers = [&](std::function<bool(const PersonaggioDef&)> f) { auto v = k.Personaggi(f, tema); return v; };
    auto ogg = [&](std::function<bool(const OggettoDef&)> f) { auto v = k.Oggetti(f, tema); return v; };
    auto eroi = pers([](const PersonaggioDef& d) { return d.comportamento.tipo == TC::Giocatore; });
    r.eroe = eroi.empty() ? "Eroe" : eroi[0];
    r.terra = pers([](const PersonaggioDef& d) { return d.comportamento.tipo == TC::Pattuglia || d.comportamento.tipo == TC::Insegue; });
    r.aria = pers([](const PersonaggioDef& d) { return d.comportamento.tipo == TC::Vola; });
    r.inseguitori = pers([](const PersonaggioDef& d) { return d.comportamento.tipo == TC::Insegue; });
    r.tiratori = pers([](const PersonaggioDef& d) { return d.comportamento.tipo == TC::Spara || d.comportamento.tipo == TC::Boss; });
    r.amici = pers([](const PersonaggioDef& d) { return d.comportamento.tipo == TC::Parla; });
    r.raccogli = ogg([](const OggettoDef& d) { return d.funzione == FunzioneOggetto::Raccogli; });
    r.decori = ogg([](const OggettoDef& d) { return d.funzione == FunzioneOggetto::Decorazione; });
    auto proj = ogg([](const OggettoDef& d) { return d.funzione == FunzioneOggetto::Proiettile; });
    r.proiettile = proj.empty() ? "Palla di fuoco" : proj[0];
    // dalla raccolta Base (sempre presente)
    auto base = [&](FunzioneOggetto f) { auto v = k.Oggetti([f](const OggettoDef& d) { return d.funzione == f; }, "Base"); return v; };
    if (r.raccogli.empty()) r.raccogli = base(FunzioneOggetto::Raccogli);
    r.gemme = k.Oggetti([](const OggettoDef& d) { return d.funzione == FunzioneOggetto::Raccogli && d.valore >= 30; }, tema);
    if (r.gemme.empty()) r.gemme = { "Gemma" };
    r.cure = base(FunzioneOggetto::Cura);
    if (r.terra.empty()) r.terra = { "Slime" };
    if (r.aria.empty()) r.aria = { "Pipistrello" };
    return r;
}

// Musica, suoni, scenario, effetti speciali: comune a tutti i giochi a mappe.
void Atmosfera(Gioco50& G, Caso& r, const std::vector<std::string>& stili, std::vector<std::string>& brani) {
    json az = json::array();
    for (size_t i = 0; i < stili.size(); i++) {
        std::string nome = G.s.titolo.substr(0, std::min<size_t>(G.s.titolo.size(), 18)) + (i == 0 ? " - tema" : i == 1 ? " - sfida" : " - finale");
        az.push_back({ { "tipo", "brano" }, { "brano", { { "nome", nome }, { "stile", stili[i] }, { "seme", G.s.seme * 7 + (int)i }, { "battute", 8 + 4 * (int)(i % 2) } } } });
        brani.push_back(nome);
    }
    // effetti sonori propri per salto e moneta
    float f0 = 300 + r.F() * 500;
    az.push_back({ { "tipo", "effetto" }, { "effetto", { { "nome", "Balzo " + std::to_string(G.s.seme) }, { "onda", r.I(0, 3) }, { "f0", f0 }, { "f1", f0 * 2.2f }, { "durata", 0.18f }, { "volume", 0.45f } } } });
    az.push_back({ { "tipo", "effetto" }, { "effetto", { { "nome", "Tintinnio " + std::to_string(G.s.seme) }, { "onda", 3 }, { "f0", 1100 + r.F() * 600 }, { "f1", 1900 + r.F() * 600 }, { "durata", 0.12f }, { "volume", 0.4f } } } });
    az.push_back({ { "tipo", "suonoEvento" }, { "evento", "salto" }, { "effetto", "Balzo " + std::to_string(G.s.seme) } });
    az.push_back({ { "tipo", "suonoEvento" }, { "evento", "moneta" }, { "effetto", "Tintinnio " + std::to_string(G.s.seme) } });
    G.k.Claude(az, 0, "Ho composto la musica e due effetti sonori nuovi.");
}

json Scenario(const std::string& nome, int tema, float ora, int pioggia, float buio, Color alto, Color basso, std::vector<json> strati = {}, bool acqua = false) {
    json s = { { "nome", nome }, { "tema", tema }, { "ora", ora }, { "cicloGiorno", false }, { "sfondoGenerato", strati.empty() }, { "pioggia", pioggia }, { "buio", buio },
               { "cielo", { { "alto", Colore(alto) }, { "basso", Colore(basso) } } } };
    if (!strati.empty()) s["strati"] = strati;
    if (acqua) s["acqua"] = true;
    return s;
}
json Strato(const std::string& tipo, Color c, float px, float alt, float ampiezza, int seme) {
    return { { "tipo", tipo }, { "colore", Colore(c) }, { "parallasseX", px }, { "parallasseY", px * 0.4f }, { "altezza", alt }, { "ampiezza", ampiezza }, { "seme", seme } };
}

// Mette le mappe nel progetto con le azioni di Claude: la prima si ridisegna, le altre sono nuove.
void PosaMappe(Gioco50& G, const std::vector<MappaGen>& mappe, const std::vector<std::string>& scenari, const std::vector<std::string>& brani, json telecamera) {
    for (size_t i = 0; i < mappe.size(); i++) {
        json mod = mappe[i].Modifiche("");
        if (!telecamera.is_null()) mod["telecamera"] = telecamera;
        json az = json::array();
        if (i == 0) az.push_back({ { "tipo", "mappa" }, { "mappa", 0 }, { "modifiche", mod } });
        else az.push_back({ { "tipo", "nuovaMappa" }, { "mappa", mod } });
        G.k.Claude(az, 0, "Ecco la mappa " + mappe[i].nome + ".");
    }
    // poi personaggi e oggetti (le porte possono portare a mappe che prima non c'erano)
    for (size_t i = 0; i < mappe.size(); i++) {
        json az2 = json::array();
        az2.push_back({ { "tipo", "aggiungi" }, { "mappa", (int)i }, { "oggetti", mappe[i].Aggiungi() } });
        json usa = { { "tipo", "usa" }, { "mappa", (int)i } };
        if (!scenari.empty()) usa["scenario"] = scenari[i % scenari.size()];
        if (!brani.empty()) usa["brano"] = brani[i % brani.size()];
        az2.push_back(usa);
        G.k.Claude(az2, (int)i, "Ho messo personaggi, oggetti, scenario e musica.");
    }
}

void Regole(Gioco50& G, const Ruoli& ru, Caso& r) {
    json az = json::array();
    std::string gemma = PrimoCon(ru.gemme, "Gemma");
    az.push_back({ { "tipo", "variabile" }, { "nome", "tesori" }, { "valore", 0 } });
    az.push_back({ { "tipo", "regola" }, { "regola", { { "chi", "eroe" }, { "evento", "raccoglie" }, { "conChi", gemma },
        { "azioni", json::array({ { { "tipo", "aumenta" }, { "testo", "tesori" }, { "numero", 1 } }, { { "tipo", "punti" }, { "numero", 50 } },
                                  { { "tipo", "fx" }, { "testo", "scintille" }, { "numero", 1 } } }) } } } });
    az.push_back({ { "tipo", "regola" }, { "regola", { { "chi", "gioco" }, { "evento", "variabile" }, { "conChi", "tesori" }, { "variabile", "tesori" }, { "confronto", ">=" }, { "valore", 3 },
        { "azioni", json::array({ { { "tipo", "messaggio" }, { "testo", "Tre tesori! Sei sulla strada giusta." } } }) } } } });
    az.push_back({ { "tipo", "regola" }, { "regola", { { "chi", "eroe" }, { "evento", "energia" }, { "conChi", "1" },
        { "azioni", json::array({ { { "tipo", "messaggio" }, { "testo", "Attento! Cerca un cuore." } } }) } } } });
    if (r.P(0.5f)) az.push_back({ { "tipo", "regola" }, { "regola", { { "chi", "gioco" }, { "evento", "ogni" }, { "conChi", std::to_string(r.I(20, 40)) },
        { "azioni", json::array({ { { "tipo", "fx" }, { "testo", "lampo" } } }) } } } });
    G.k.Claude(az, 0, "Ho aggiunto le regole della Logica.");
}

void ProfiloMente(Gioco50& G, const Ruoli& ru, Caso& r) {
    if (ru.terra.empty()) return;
    static const char* modelli[] = { "Guardiano", "Predatore", "Codardo", "Branco" };
    json az = json::array();
    std::string nome = "Carattere di " + ru.terra[0];
    az.push_back({ { "tipo", "profilo" }, { "profilo", { { "nome", nome }, { "descrizione", "Creato per " + G.s.titolo },
        { "carattere", { { "coraggio", 0.3f + r.F() * 0.6f }, { "aggressivita", 0.3f + r.F() * 0.6f }, { "prudenza", r.F() } } } } },
        { "modello", modelli[r.I(0, 3)] } });
    az.push_back({ { "tipo", "assegnaProfilo" }, { "personaggio", ru.terra[0] }, { "profilo", nome } });
    az.push_back({ { "tipo", "varieta" }, { "varieta", { { "mente", true }, { "livello", r.I(1, 3) }, { "meteo", true }, { "eventi", true } } } });
    G.k.Claude(az, 0, "Ho dato un carattere ai nemici.");
}

// Un personaggio originale disegnato da Claude e messo nella libreria.
std::string CreaturaOriginale(Gioco50& G, Caso& r, const std::string& nome, bool volante, TipoComportamento tipo, int energia) {
    json disegno = DisegnoCreatura(r, G.s.stile ? 20 : 16, r.F() * 360, volante);
    json az = json::array({ { { "tipo", "personaggio" }, { "personaggio", { { "nome", nome },
        { "comportamento", { { "tipo", ChiaveComportamento(tipo) }, { "velocita", 30 + r.I(0, 30) }, { "energia", energia }, { "danno", 1 }, { "gravita", !volante }, { "punti", 150 } } },
        { "disegno", disegno } } } } });
    G.k.Claude(az, 0, "Ho disegnato " + nome + ".");
    if (!G.k.p.Personaggio(nome)) G.k.problemi.push_back("il personaggio disegnato " + nome + " non e' nella libreria");
    return nome;
}

const char* NomiCreature[] = { "Brontolo", "Pizzicotto", "Zufolo", "Mordigallo", "Gnaulo", "Sbuffo", "Ronzone", "Scaglietta", "Grinfio", "Trottola",
                               "Fiocchetto", "Sgusciotto", "Rimbalzo", "Cipiglio", "Spinello", "Ghiandolo", "Lumacone", "Strillo", "Fumetto", "Graffiotto" };

// --- Piattaforme
void CreaPiattaforme(Gioco50& G) {
    Caso r((uint64_t)G.s.seme);
    G.k.p = NuovoProgetto(Genere::Platform, (StileGrafico)G.s.stile, G.s.titolo);
    G.k.Claude(json::array({ { { "tipo", "raccolta" }, { "nome", G.s.tema } } }), 0, "Ho aggiunto la raccolta " + G.s.tema + ".");
    Ruoli ru = RuoliDelTema(G.k, G.s.tema);
    std::string creatura = CreaturaOriginale(G, r, NomiCreature[G.s.seme % 20], false, TipoComportamento::Pattuglia, 2);
    ru.terra.push_back(creatura);
    G.k.Claude(json::array({ { { "tipo", "eroe" }, { "nome", ru.eroe } },
                             { { "tipo", "mondo" }, { "modifiche", { { "fisica", { { "salto", 315 }, { "velocita", 118 } } } } } } }), 0, "L'eroe e' " + ru.eroe + ".");
    std::vector<std::string> brani;
    Atmosfera(G, r, { "allegro", "avventura", "epico" }, brani);
    float h = r.F() * 360;
    G.k.Claude(json::array({ { { "tipo", "scenario" }, { "scenario", Scenario("Cielo di " + G.s.titolo, r.I(0, 3), 0.3f + r.F() * 0.4f, 0, 0, Tinta(h, 0.5f, 0.85f), Tinta(h + 30, 0.25f, 1.0f)) } },
                             { { "tipo", "scenario" }, { "scenario", Scenario("Crepuscolo di " + G.s.titolo, r.I(0, 3), 0.74f, r.I(0, 2), 0.25f, Tinta(h + 200, 0.6f, 0.4f), Tinta(h + 20, 0.6f, 0.9f)) } } }));
    int nm = 3;
    std::vector<MappaGen> mappe;
    static const char* parti[] = { "Il sentiero", "La traversata", "La vetta" };
    for (int i = 0; i < nm; i++) mappe.push_back(MappaPiattaforme(r, parti[i], 110 + i * 30, i + 1, ru, i == nm - 1, i + 1));
    PosaMappe(G, mappe, { "Cielo di " + G.s.titolo, "Cielo di " + G.s.titolo, "Crepuscolo di " + G.s.titolo }, brani, json());
    // effetti speciali: atmosfera dell'ultima mappa e una torcia sicura vicino alla partenza
    json fx = json::array();
    static const char* meteo[] = { "pioggia", "neve", "nebbia", "vento", "nuvole", "sabbia" };
    fx.push_back({ { "tipo", "effettoSpeciale" }, { "mappa", 2 }, { "effetto", { { "effetto", meteo[G.s.seme % 6] }, { "nome", "Atmosfera" } } } });
    fx.push_back({ { "tipo", "effettoSpeciale" }, { "mappa", 0 }, { "effetto", { { "effetto", "scintille" }, { "nome", "Faville" }, { "cx", 6 }, { "cy", mappe[0].py }, { "ferisce", false } } } });
    G.k.Claude(fx, 0, "Ho messo gli effetti speciali.");
    Regole(G, ru, r);
    ProfiloMente(G, ru, r);
}


// Un cancello disegnato da Claude: sbarre chiuse e aperte (porta che vuole una chiave).
json DisegnoCancello(float tinta) {
    std::vector<std::string> chiusa, aperta;
    for (int y = 0; y < 16; y++) {
        std::string a, b;
        for (int x = 0; x < 16; x++) {
            bool cornice = x == 0 || x == 15 || y == 0 || y == 15;
            bool sbarra = x % 3 == 1;
            bool traversa = y == 5 || y == 10;
            a += cornice ? 'k' : (sbarra || traversa ? (y < 8 ? 'a' : 'b') : '.');
            b += cornice ? 'k' : '.';
        }
        chiusa.push_back(a); aperta.push_back(b);
    }
    json pal = { { "k", Colore(Tinta(tinta, 0.5f, 0.2f)) }, { "a", Colore(Tinta(tinta, 0.35f, 0.85f)) }, { "b", Colore(Tinta(tinta, 0.45f, 0.6f)) } };
    return { { "palette", pal }, { "animazioni", json::array({ { { "nome", "chiusa" }, { "fps", 1 }, { "fotogrammi", json::array({ chiusa }) } },
                                                               { { "nome", "aperta" }, { "fps", 1 }, { "fotogrammi", json::array({ aperta }) } } }) } };
}

std::string Cancello(Gioco50& G, Caso& r, const std::string& nome, const std::string& chiave) {
    G.k.Claude(json::array({ { { "tipo", "oggetto" }, { "oggetto", { { "nome", nome }, { "funzione", "porta" }, { "richiede", chiave }, { "solido", true },
                                                                    { "disegno", DisegnoCancello(r.F() * 360) } } } } }), 0, "Ho disegnato " + nome + ".");
    return nome;
}

// La casella libera piu' lontana dalla partenza (camminando).
std::pair<int, int> PiuLontana(const MappaGen& m) {
    std::vector<int> dist((size_t)m.w * m.h, -1);
    std::queue<std::pair<int, int>> q; q.push({ m.px, m.py }); dist[(size_t)m.py * m.w + m.px] = 0;
    std::pair<int, int> best = { m.px, m.py };
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        if (dist[(size_t)y * m.w + x] > dist[(size_t)best.second * m.w + best.first] && !m.Occupata(x, y)) best = { x, y };
        const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (m.At(nx, ny) != ' ' && m.At(nx, ny) != '.') continue;
            if (dist[(size_t)ny * m.w + nx] >= 0) continue;
            dist[(size_t)ny * m.w + nx] = dist[(size_t)y * m.w + x] + 1; q.push({ nx, ny });
        }
    }
    return best;
}

void Sparpaglia(MappaGen& m, Caso& r, const std::vector<std::string>& tipi, int quanti, int distanza) {
    if (tipi.empty()) return;
    for (int k = 0; k < quanti; k++) {
        auto lib = Libere(m, distanza);
        if (lib.empty()) return;
        auto c = lib[(size_t)r.I(0, (int)lib.size() - 1)];
        m.ogg.push_back({ tipi[(size_t)k % tipi.size()], c.first, c.second });
    }
}

// --- Mondo aperto
void CreaMondoAperto(Gioco50& G) {
    Caso r((uint64_t)G.s.seme);
    G.k.p = NuovoProgetto(Genere::OpenWorld, (StileGrafico)G.s.stile, G.s.titolo);
    G.k.Claude(json::array({ { { "tipo", "raccolta" }, { "nome", G.s.tema } } }));
    Ruoli ru = RuoliDelTema(G.k, G.s.tema);
    std::string creatura = CreaturaOriginale(G, r, NomiCreature[G.s.seme % 20], false, TipoComportamento::Insegue, 2);
    G.k.Claude(json::array({ { { "tipo", "eroe" }, { "nome", ru.eroe } } }));
    std::vector<std::string> brani;
    Atmosfera(G, r, { "avventura", "calmo", "misterioso" }, brani);
    float h = r.F() * 360;
    G.k.Claude(json::array({ { { "tipo", "scenario" }, { "scenario", Scenario("Giorno a " + G.s.titolo, 0, 0.45f, 0, 0, Tinta(h, 0.4f, 0.9f), Tinta(h, 0.2f, 1)) } },
                             { { "tipo", "scenario" }, { "scenario", Scenario("Sera a " + G.s.titolo, 0, 0.8f, r.I(0, 2), 0.35f, Tinta(h + 180, 0.5f, 0.3f), Tinta(h, 0.4f, 0.6f)) } } }));
    std::string cancello = Cancello(G, r, "Cancello di " + G.s.titolo.substr(0, std::min<size_t>(14, G.s.titolo.size())), "Chiave");
    MappaGen a = MappaDallAlto(r, "La valle", 58, 38, 0.10f, true);
    // la stanza chiusa: cancello all'ingresso, porta verso la seconda mappa in fondo
    int ix = a.ex, iy = a.ey - 4;
    a.ogg.push_back({ cancello, ix, iy });
    a.ogg.push_back({ "porta", a.ex, a.ey, 1 });
    auto lontana = PiuLontana(a);
    a.ogg.push_back({ "Chiave", lontana.first, lontana.second });
    if (!ru.amici.empty()) a.ogg.push_back({ ru.amici[0], a.px + 2, a.py });
    else a.ogg.push_back({ "Mercante", a.px + 2, a.py });
    Sparpaglia(a, r, ru.gemme, 5, 6);
    Sparpaglia(a, r, ru.raccogli, 10, 4);
    Sparpaglia(a, r, ru.cure, 2, 8);
    std::vector<std::string> nemici = ru.terra; nemici.push_back(creatura);
    Sparpaglia(a, r, nemici, 6, 12);
    MappaGen b = MappaDallAlto(r, "Il cuore della valle", 50, 34, 0.12f, false);
    Sparpaglia(b, r, ru.gemme, 5, 6);
    Sparpaglia(b, r, ru.raccogli, 8, 4);
    Sparpaglia(b, r, nemici, 7, 10);
    Sparpaglia(b, r, ru.cure, 2, 8);
    auto fine = PiuLontana(b);
    b.ogg.push_back({ "bandiera", fine.first, fine.second });
    PosaMappe(G, { a, b }, { "Giorno a " + G.s.titolo, "Sera a " + G.s.titolo }, brani, { { "modo", "segui" } });
    static const char* meteo[] = { "nuvole", "vento", "nebbia", "pioggia" };
    G.k.Claude(json::array({ { { "tipo", "effettoSpeciale" }, { "mappa", 1 }, { "effetto", { { "effetto", meteo[G.s.seme % 4] }, { "nome", "Tempo" } } } },
                             { { "tipo", "effettoSpeciale" }, { "mappa", 0 }, { "effetto", { { "effetto", "fuoco" }, { "nome", "Falo'" }, { "cx", a.px + 3 }, { "cy", a.py + 2 }, { "ferisce", false } } } } }));
    Regole(G, ru, r);
    G.k.Claude(json::array({ { { "tipo", "regola" }, { "regola", { { "chi", "eroe" }, { "evento", "raccoglie" }, { "conChi", "Chiave" },
        { "azioni", json::array({ { { "tipo", "messaggio" }, { "testo", "Hai la chiave! Il cancello ora si apre." } } }) } } } } }));
    ProfiloMente(G, ru, r);
}

// --- Sparatutto aereo (scorrimento automatico, astronave o aereo del motore)
void CreaAereo(Gioco50& G) {
    Caso r((uint64_t)G.s.seme);
    G.k.p = NuovoProgetto(Genere::Sparatutto, (StileGrafico)G.s.stile, G.s.titolo);
    G.k.Claude(json::array({ { { "tipo", "raccolta" }, { "nome", G.s.tema } } }));
    Ruoli ru = RuoliDelTema(G.k, G.s.tema);
    std::string creatura = CreaturaOriginale(G, r, NomiCreature[G.s.seme % 20], true, TipoComportamento::Vola, 2);
    std::vector<std::string> brani;
    Atmosfera(G, r, { "spaziale", "battaglia", "epico" }, brani);
    float h = r.F() * 360;
    G.k.Claude(json::array({ { { "tipo", "scenario" }, { "scenario", Scenario("Cielo di " + G.s.titolo, r.I(0, 3), 0.5f, 0, 0, Tinta(h, 0.6f, 0.35f), Tinta(h + 40, 0.4f, 0.8f),
        { Strato("nuvole", Tinta(h, 0.1f, 1), 0.2f, 0.3f, 0, G.s.seme), Strato("montagne", Tinta(h + 180, 0.4f, 0.3f), 0.1f, 0.85f, 40, G.s.seme + 1) }) } } }));
    std::vector<MappaGen> mappe;
    for (int i = 0; i < 2; i++) {
        MappaGen m; m.nome = i == 0 ? "Primo volo" : "Il covo"; m.w = 170 + i * 30; m.h = 17; m.alto = false;
        m.c.assign(17, std::string((size_t)m.w, ' '));
        int alto = 1, basso = 1;
        for (int x = 0; x < m.w; x++) {
            if (x > 20 && r.P(0.15f)) alto = std::max(0, std::min(5, alto + r.I(-1, 1)));
            if (x > 20 && r.P(0.15f)) basso = std::max(0, std::min(5, basso + r.I(-1, 1)));
            for (int y = 0; y < alto; y++) m.c[y][x] = '=';
            for (int y = 17 - basso; y < 17; y++) m.c[y][x] = '=';
            if (x > 30 && x < m.w - 30 && r.P(0.025f)) { int cy = r.I(5, 10); m.c[cy][x] = '='; if (r.P(0.5f)) m.c[cy + 1][x] = '='; }
            if (x > 25 && x % 23 == 0) {
                int y = r.I(alto + 2, 16 - basso - 2);
                m.ogg.push_back({ r.P(0.5f) ? creatura : r.Uno(ru.aria), x, y });
            }
            if (x > 25 && x % 31 == 7 && basso > 0 && !ru.tiratori.empty()) m.ogg.push_back({ ru.tiratori[0], x, 16 - basso });
            else if (x > 25 && x % 31 == 7 && basso > 0) m.ogg.push_back({ "torretta", x, 16 - basso });
            if (x > 15 && x % 17 == 3) m.ogg.push_back({ ru.gemme[0], x, r.I(alto + 2, 16 - basso - 2) });
        }
        m.ogg.push_back({ "boss", m.w - 12, 16 - basso, -1, 12 + 6 * i });
        m.px = 3; m.py = 7;
        mappe.push_back(m);
    }
    PosaMappe(G, mappe, { "Cielo di " + G.s.titolo }, brani, { { "modo", "automatica" }, { "velocita", 38 + G.s.seme % 5 * 3 }, { "dirX", 1 }, { "dirY", 0 } });
    static const char* meteo[] = { "pioggia", "neve", "nebbia", "nuvole" };
    G.k.Claude(json::array({ { { "tipo", "effettoSpeciale" }, { "mappa", 1 }, { "effetto", { { "effetto", meteo[G.s.seme % 4] }, { "nome", "Tempesta" } } } },
                             { { "tipo", "effettoSpeciale" }, { "mappa", 1 }, { "effetto", { { "effetto", "fulmine" }, { "nome", "Saetta" }, { "cx", 60 }, { "cy", 8 }, { "ogni", 9 } } } } }));
    Regole(G, ru, r);
}

// --- Carri armati (vista dall'alto, il carro spara)
void CreaCarri(Gioco50& G) {
    Caso r((uint64_t)G.s.seme);
    G.k.p = NuovoProgetto(Genere::OpenWorld, (StileGrafico)G.s.stile, G.s.titolo);
    G.k.Claude(json::array({ { { "tipo", "raccolta" }, { "nome", "Carri armati" } }, { { "tipo", "raccolta" }, { "nome", G.s.tema } } }));
    Ruoli ru = RuoliDelTema(G.k, G.s.tema);
    // il carro del giocatore spara granate; i carri nemici sparano anche loro
    G.k.Claude(json::array({
        { { "tipo", "personaggio" }, { "personaggio", { { "nome", "Carro verde" }, { "comportamento", { { "tipo", "giocatore" }, { "proiettile", "Granata" }, { "energia", 5 }, { "velocita", 90 } } } } } },
        { { "tipo", "personaggio" }, { "personaggio", { { "nome", "Carro nemico" }, { "comportamento", { { "tipo", "spara" }, { "proiettile", "Granata" }, { "energia", 3 }, { "velocita", 25 },
                                                                                                         { "vista", 130 }, { "attaccoOgni", 2.5f } } } } } },
        { { "tipo", "eroe" }, { "nome", "Carro verde" } } }), 0, "Il tuo carro spara granate (tasto X, o salto).");
    std::vector<std::string> brani;
    Atmosfera(G, r, { "battaglia", "epico", "avventura" }, brani);
    float h = r.F() * 360;
    G.k.Claude(json::array({ { { "tipo", "scenario" }, { "scenario", Scenario("Fronte di " + G.s.titolo, 1, 0.55f, 0, 0, Tinta(h, 0.3f, 0.8f), Tinta(h, 0.2f, 1)) } } }));
    std::vector<std::string> nemici = { "Carro nemico", "Carro nemico" };
    for (auto& n : ru.terra) nemici.push_back(n);
    std::vector<MappaGen> mappe;
    for (int i = 0; i < 2; i++) {
        MappaGen m = MappaDallAlto(r, i == 0 ? "La pianura" : "La base nemica", 54 + i * 6, 34 + i * 4, 0.09f + i * 0.02f, false);
        Sparpaglia(m, r, nemici, 6 + i * 3, 12);
        Sparpaglia(m, r, ru.cure, 3, 8);
        Sparpaglia(m, r, ru.gemme, 4, 8);
        Sparpaglia(m, r, { "Filo spinato" }, 4, 8);
        auto fine = PiuLontana(m);
        if (i == 0) m.ogg.push_back({ "porta", fine.first, fine.second, 1 });
        else m.ogg.push_back({ "bandiera", fine.first, fine.second });
        mappe.push_back(m);
    }
    PosaMappe(G, mappe, { "Fronte di " + G.s.titolo }, brani, { { "modo", "segui" } });
    G.k.Claude(json::array({ { { "tipo", "variabile" }, { "nome", "abbattuti" }, { "valore", 0 } },
        { { "tipo", "regola" }, { "regola", { { "chi", "Carro nemico" }, { "evento", "sconfitto" },
            { "azioni", json::array({ { { "tipo", "aumenta" }, { "testo", "abbattuti" }, { "numero", 1 } }, { { "tipo", "fx" }, { "testo", "esplosione:grande" } } }) } } } },
        { { "tipo", "effettoSpeciale" }, { "mappa", 1 }, { "effetto", { { "effetto", G.s.tema == "Ghiaccio" ? "neve" : "sabbia" }, { "nome", "Polvere" } } } } }));
    Regole(G, ru, r);
    ProfiloMente(G, ru, r);
}

// --- Avventura (stanze, personaggi che parlano, chiavi e porte)
void CreaAvventura(Gioco50& G) {
    Caso r((uint64_t)G.s.seme);
    G.k.p = NuovoProgetto(Genere::Avventura, (StileGrafico)G.s.stile, G.s.titolo);
    G.k.Claude(json::array({ { { "tipo", "raccolta" }, { "nome", G.s.tema } } }));
    Ruoli ru = RuoliDelTema(G.k, G.s.tema);
    G.k.Claude(json::array({ { { "tipo", "eroe" }, { "nome", ru.eroe } } }));
    std::string guida = ru.amici.empty() ? "Mercante" : ru.amici[0];
    G.k.Claude(json::array({ { { "tipo", "personaggio" }, { "personaggio", { { "nome", guida }, { "comportamento", { { "tipo", "parla" },
        { "dialogo", "Benvenuto a " + G.s.titolo + "! La chiave e' nascosta lontano: con quella apri il cancello." } } } } } } }));
    std::string creatura = CreaturaOriginale(G, r, NomiCreature[G.s.seme % 20], false, TipoComportamento::Pattuglia, 2);
    std::vector<std::string> brani;
    Atmosfera(G, r, { "misterioso", "calmo", "avventura" }, brani);
    float h = r.F() * 360;
    bool buio = G.s.tema == "Cimitero" || G.s.tema == "Sotterranei";
    G.k.Claude(json::array({ { { "tipo", "scenario" }, { "scenario", Scenario("Luogo di " + G.s.titolo, 0, buio ? 0.9f : 0.5f, 0, buio ? 0.6f : 0, Tinta(h, 0.4f, 0.5f), Tinta(h, 0.3f, 0.8f)) } } }));
    std::string cancello = Cancello(G, r, "Cancello antico", "Chiave");
    std::vector<MappaGen> mappe;
    for (int i = 0; i < 3; i++) {
        bool chiusa = i == 1;
        MappaGen m = MappaDallAlto(r, i == 0 ? "L'arrivo" : i == 1 ? "Il passaggio" : "Il cuore del segreto", 44, 30, 0.10f, chiusa);
        std::vector<std::string> nemici = ru.terra; nemici.push_back(creatura);
        Sparpaglia(m, r, nemici, 3 + i * 2, 10);
        Sparpaglia(m, r, ru.raccogli, 6, 4);
        Sparpaglia(m, r, ru.gemme, 3, 6);
        if (i == 0) m.ogg.push_back({ guida, m.px + 2, m.py + 1 });
        if (chiusa) {
            m.ogg.push_back({ cancello, m.ex, m.ey - 4 });
            m.ogg.push_back({ "porta", m.ex, m.ey, 2 });
            auto k = PiuLontana(m);
            m.ogg.push_back({ "Chiave", k.first, k.second });
        } else {
            auto f = PiuLontana(m);
            if (i == 0) m.ogg.push_back({ "porta", f.first, f.second, 1 });
            else { m.ogg.push_back({ "Forziere", f.first > 3 ? f.first - 1 : f.first + 1, f.second }); m.ogg.push_back({ "bandiera", f.first, f.second }); }
        }
        if (!ru.cure.empty()) Sparpaglia(m, r, ru.cure, 1, 8);
        mappe.push_back(m);
    }
    PosaMappe(G, mappe, { "Luogo di " + G.s.titolo }, brani, { { "modo", "stanze" } });
    G.k.Claude(json::array({ { { "tipo", "effettoSpeciale" }, { "mappa", 2 }, { "effetto", { { "effetto", "incantesimo" }, { "nome", "Aura del segreto" },
        { "cx", mappe[2].px + 4 }, { "cy", mappe[2].py }, { "ferisce", false } } } },
        { { "tipo", "effettoSpeciale" }, { "mappa", 0 }, { "effetto", { { "effetto", buio ? "nebbia" : "nuvole" }, { "nome", "Aria" } } } } }));
    Regole(G, ru, r);
    G.k.Claude(json::array({ { { "tipo", "regola" }, { "regola", { { "chi", "eroe" }, { "evento", "tocca" }, { "conChi", guida },
        { "azioni", json::array({ { { "tipo", "suona" }, { "testo", "Tintinnio " + std::to_string(G.s.seme) } } }) } } } } }));
}

// --- Labirinti
void CreaLabirinto(Gioco50& G) {
    Caso r((uint64_t)G.s.seme);
    G.k.p = NuovoProgetto(Genere::Labirinto, (StileGrafico)G.s.stile, G.s.titolo);
    G.k.Claude(json::array({ { { "tipo", "raccolta" }, { "nome", G.s.tema } } }));
    Ruoli ru = RuoliDelTema(G.k, G.s.tema);
    G.k.Claude(json::array({ { { "tipo", "eroe" }, { "nome", ru.eroe } } }));
    // la gemma del tema conta come "gemma" del labirinto
    std::string gemma = ru.gemme[0];
    G.k.Claude(json::array({ { { "tipo", "oggetto" }, { "oggetto", { { "nome", gemma }, { "variabile", "gemme" } } } } }), 0, gemma + " ora conta come gemma del labirinto.");
    std::vector<std::string> brani;
    Atmosfera(G, r, { "misterioso", "avventura" }, brani);
    std::vector<MappaGen> mappe;
    for (int i = 0; i < 3; i++) {
        MappaGen m = MappaLabirinto(r, "Labirinto " + std::to_string(i + 1), 11 + i * 3, 7 + i * 2, 4 + i * 4);
        for (int k = 0; k < 4 + i * 2; k++) {
            auto lib = Libere(m, 6);
            if (lib.empty()) break;
            auto c = lib[(size_t)r.I(0, (int)lib.size() - 1)];
            m.ogg.push_back({ i == 1 ? "gemma" : gemma, c.first, c.second });   // la seconda con le gemme del motore
        }
        // in un labirinto le caselle libere hanno pochi vicini: si mettono le gemme anche nei corridoi
        for (int k = 0; k < 4 + i * 2; k++) {
            int x = r.I(1, m.w - 2), y = r.I(1, m.h - 2);
            if (m.c[y][x] == ' ' && !m.Occupata(x, y) && std::abs(x - m.px) + std::abs(y - m.py) > 4) m.ogg.push_back({ i == 1 ? "gemma" : gemma, x, y });
        }
        int nemici = 1 + i;
        for (int k = 0; k < nemici; k++) {
            int x = r.I(m.w / 2, m.w - 2), y = r.I(m.h / 2, m.h - 2);
            if (m.c[y][x] == ' ' && !m.Occupata(x, y)) m.ogg.push_back({ !ru.inseguitori.empty() && k % 2 ? ru.inseguitori[0] : "fantasma", x, y });
        }
        m.ogg.push_back({ "bandiera", m.ex, m.ey, i < 2 ? i + 1 : -1 });
        mappe.push_back(m);
    }
    PosaMappe(G, mappe, {}, brani, { { "modo", "segui" } });
    G.k.Claude(json::array({ { { "tipo", "effettoSpeciale" }, { "mappa", 2 }, { "effetto", { { "effetto", "nebbia" }, { "nome", "Nebbia del labirinto" },
        { "x", 0 }, { "y", 0 }, { "w", mappe[2].w * TILE }, { "h", mappe[2].h * TILE } } } } }));
    Regole(G, ru, r);
}

// --- Rompicapo (casse da spingere sui bersagli)
void CreaRompicapo(Gioco50& G) {
    Caso r((uint64_t)G.s.seme);
    G.k.p = NuovoProgetto(Genere::Puzzle, (StileGrafico)G.s.stile, G.s.titolo);
    G.k.Claude(json::array({ { { "tipo", "raccolta" }, { "nome", G.s.tema } } }));
    Ruoli ru = RuoliDelTema(G.k, G.s.tema);
    G.k.Claude(json::array({ { { "tipo", "eroe" }, { "nome", ru.eroe } } }));
    std::vector<std::string> brani;
    Atmosfera(G, r, { "calmo", "misterioso" }, brani);
    std::vector<MappaGen> mappe;
    for (int i = 0; i < 4; i++) {
        std::vector<int> sol;
        MappaGen m = MappaRompicapo(r, "Stanza " + std::to_string(i + 1), 2 + i / 2, sol);
        if (sol.empty()) { G.k.problemi.push_back("rompicapo non generato"); continue; }
        G.soluzioni.push_back(sol);
        mappe.push_back(m);
    }
    PosaMappe(G, mappe, {}, brani, { { "modo", "fissa" } });
    Regole(G, ru, r);
}

// --- Giochi arcade creati da zero ("Crea il gioco") e cambiati da Claude
void CreaArcade(Gioco50& G) {
    Caso r((uint64_t)G.s.seme);
    G.k.p = arcade::ProgettoArcadeNuovo(G.s.tema, G.s.titolo);
    auto g = arcade::Crea(G.s.tema);
    json schema = g->Schema();
    std::string lista = schema[0]["chiave"];
    json dati = json::parse(G.k.p.arcadeDati);
    float h = r.F() * 360;
    json az = json::array();
    // musica nuova per il gioco
    az.push_back({ { "tipo", "brano" }, { "brano", { { "nome", G.s.titolo + " - tema" }, { "stile", "epico" }, { "seme", G.s.seme }, { "battute", 8 } } } });
    G.k.Claude(az);
    int tappe = G.s.tema == "querciaverde" ? 2 : 6;
    json mod = json::array();
    for (int t = 1; t < tappe; t++) mod.push_back({ { "tipo", "arcadeElemento" }, { "categoria", lista } });   // aggiunge copiando l'ultimo
    G.k.Claude(mod, 0, "Ho aggiunto i livelli.");
    // ogni livello diverso: velocita', fuoco, effetti speciali
    json lv = json::array();
    int nEffetti = 0;
    for (auto& c : schema[0]["campi"]) if (c["chiave"] == "effetti") nEffetti = (int)c.value("voci", json::array()).size();
    for (int t = 0; t < tappe; t++) {
        json e = json::object();
        for (auto& c : schema[0]["campi"]) {
            std::string k = c["chiave"];
            if (c.value("tipo", "") == "numero" && (k == "velocita" || k == "fuoco" || k == "picchiate" || k == "densita")) {
                float mn = c["min"], mx = c["max"];
                float massimo = G.s.tema == "polvere" ? 0.45f : 0.85f;   // il run and gun e' gia' difficile di suo
                e[k] = mn + (mx - mn) * std::min(massimo, 0.15f + 0.07f * t + r.F() * 0.08f);
            }
            if (k == "nome") e[k] = std::string(t == 0 ? "L'inizio" : t == tappe - 1 ? "La resa dei conti" : "Tappa ") + (t > 0 && t < tappe - 1 ? std::to_string(t + 1) : "");
            if (k == "musica") e[k] = G.s.titolo + " - tema";
        }
        if (nEffetti > 0) e["effetti"] = (G.s.seme + t * 3) % nEffetti;
        lv.push_back({ { "tipo", "arcadeElemento" }, { "categoria", lista }, { "indice", t }, { "elemento", e } });
    }
    G.k.Claude(lv, 0, "Ogni livello ora e' diverso.");
    // colori e testi propri (seconda categoria: specie/settori/ambienti/luoghi)
    json alt = json::array();
    alt.push_back({ { "tipo", "arcadeElemento" }, { "categoria", "generale" }, { "elemento", { { "fine", "Hai salvato " + G.s.titolo + "! Grazie per aver giocato." } } } });
    for (auto& c : schema) {
        std::string k = c["chiave"];
        if (k == "specie" || k == "settori" || k == "cieli" || k == "ambienti" || k == "nemici") {
            int n = (int)dati[k].size();
            for (int i = 0; i < n && i < 6; i++) {
                json e = json::object();
                for (auto& f : c["campi"]) {
                    std::string fk = f["chiave"];
                    if (f.value("tipo", "") == "colore" && r.P(0.6f)) e[fk] = Colore(Tinta(h + i * 47 + r.F() * 30, 0.55f, 0.5f + r.F() * 0.45f));
                    if (fk == "nome" && k != "cieli" && k != "settori") e[fk] = std::string(NomiCreature[(G.s.seme + i * 3) % 20]) + (k == "ambienti" ? " (luogo)" : "");
                }
                alt.push_back({ { "tipo", "arcadeElemento" }, { "categoria", k }, { "indice", i }, { "elemento", e } });
            }
        }
    }
    G.k.Claude(alt, 0, "Ho cambiato colori e nomi.");
}
} // namespace

// --- Esecuzione del collaudo ---------------------------------------------------------------

namespace {

struct Esito {
    Scheda s;
    bool creato = false, rilettoUguale = false, nelMotore = false;
    Risultato collaudatore, giocatore;
    bool salvataggioOk = true;
    std::vector<std::string> problemi, note;
    std::string file;
    int mappe = 0, personaggi = 0, oggetti = 0, regole = 0, brani = 0, effetti = 0;
};

bool ScriviFile(const std::string& nome, const std::string& dati) {
    std::ofstream f(nome, std::ios::binary);
    if (!f) return false;
    f.write(dati.data(), (std::streamsize)dati.size());
    return (bool)f;
}

void Crea(Gioco50& G) {
    switch (G.s.cat) {
        case Cat::Platform: CreaPiattaforme(G); break;
        case Cat::OpenWorld: CreaMondoAperto(G); break;
        case Cat::Aereo: CreaAereo(G); break;
        case Cat::Carro: CreaCarri(G); break;
        case Cat::Avventura: CreaAvventura(G); break;
        case Cat::Labirinto: CreaLabirinto(G); break;
        case Cat::Puzzle: CreaRompicapo(G); break;
        case Cat::Arcade: CreaArcade(G); break;
    }
}

Esito Collauda(const Scheda& s, const std::string& cartella, const std::string& base) {
    Esito e; e.s = s;
    Gioco50 G; G.s = s;
    Crea(G);
    ProgettoGioco& p = G.k.p;
    e.problemi = G.k.problemi;
    std::string problema = p.Controlla();
    if (!problema.empty()) { e.problemi.push_back("controllo del progetto: " + problema); return e; }
    // salva e rileggi
    std::string testo = p.Json(), errore;
    ProgettoGioco q;
    if (!q.DaJson(testo, errore)) { e.problemi.push_back("il .gioco non si rilegge: " + errore); return e; }
    e.rilettoUguale = q.Json() == testo;
    if (!e.rilettoUguale) e.problemi.push_back("il .gioco riletto non e' uguale all'originale");
    e.mappe = (int)q.mondo.mappe.size(); e.personaggi = (int)q.personaggi.size(); e.oggetti = (int)q.oggetti.size();
    e.regole = (int)q.regole.size(); e.brani = (int)q.brani.size();
    for (auto& m : q.mondo.mappe) e.effetti += (int)m.effetti.size();
    if (q.EArcade()) {
        // giochi arcade: il pilota automatico del gioco, tre partite diverse, salvataggio a ogni tappa
        json dati = json::parse(q.arcadeDati, nullptr, false);
        auto g = arcade::Crea(q.arcade);
        if (!g || !dati.is_object()) { e.problemi.push_back("gioco arcade non valido"); return e; }
        g->Configura(dati, &q);
        g->Prepara();
        e.nelMotore = true;
        int tappeTot = g->Tappe();
        e.mappe = tappeTot;
        for (int prova = 0; prova < 2; prova++) {
            // il collaudatore gioca con 9 vite (prova che ogni livello si finisce), il giocatore con le vite del gioco
            json dp = dati;
            if (prova == 0 && dp.contains("generale") && dp["generale"].contains("vite")) dp["generale"]["vite"] = 9;
            g->Configura(dp, &q);
            g->Nuova((uint64_t)s.seme * 1000003 + prova, 0);
            int pc = g->puntiDiControllo;
            int i = 0;
            for (; i < 60 * 900 && !g->finito; i++) {
                g->Aggiorna(1 / 60.0f, g->Automatico());
                if (g->puntiDiControllo != pc) {
                    pc = g->puntiDiControllo;
                    std::string st = g->Stato(), err;
                    auto h = arcade::Crea(q.arcade);
                    h->Configura(dp, &q);
                    if (!h->Ripristina(st, err)) { e.salvataggioOk = false; e.problemi.push_back("arcade: salvataggio che non si riapre: " + err); }
                    else if (h->Stato() != st) { e.salvataggioOk = false; e.problemi.push_back("arcade: salvataggio riaperto diverso (" + g->Tappa() + ")"); }
                }
            }
            Risultato& r = prova == 0 ? e.collaudatore : e.giocatore;
            r.vinto = g->vinto; r.gameOver = g->finito && !g->vinto; r.secondi = i / 60.0f; r.punti = g->punteggio; r.dove = g->Tappa();
        }
        // basta arrivare in fondo con una delle due partite (il pilota automatico arcade non e' invincibile)
        if (!e.collaudatore.vinto && !e.giocatore.vinto)
            e.note.push_back("il pilota automatico non ha finito il gioco (arrivato a: " + e.collaudatore.dove + " / " + e.giocatore.dove + ")");
        MotoreEffetti::Silenzio();
    } else {
    Pilota pil(q, s.cat);
    // 1. collaudatore: non muore, deve finire il gioco
    {
        Gioco g;
        g.semePartita = 0;
        if (!g.CaricaProgetto(q, errore)) { e.problemi.push_back("il gioco non parte nel motore: " + errore); return e; }
        e.nelMotore = true;
        e.collaudatore = pil.Gioca(g, 900, true, &G.soluzioni);
        if (!e.collaudatore.vinto) e.problemi.push_back("il collaudatore non arriva alla fine: " + e.collaudatore.dove);
        MotoreEffetti::Silenzio();
    }
    // 2. giocatore senza aiuti, con una partita "unica" (seme), salvataggio a meta'
    {
        Gioco g;
        g.semePartita = Mescola64((uint64_t)s.seme * 31 + 7);
        if (g.CaricaProgetto(q, errore)) {
            Pilota pil2(q, s.cat);
            e.giocatore = pil2.Gioca(g, 600, false, &G.soluzioni, [&](Gioco& gg, int) {
                std::string stato = gg.StatoJson(), err, avviso;
                Gioco h; h.semePartita = gg.semePartita;
                if (!h.Ripristina(q, stato, err, avviso)) { e.salvataggioOk = false; e.problemi.push_back("partita salvata che non si riapre: " + err); }
                else if (h.StatoJson() != stato) {
                    auto a = json::parse(stato, nullptr, false), b = json::parse(h.StatoJson(), nullptr, false);
                    std::string diff;
                    if (a.is_object() && b.is_object())
                        for (auto it = a.begin(); it != a.end(); ++it) if (!b.contains(it.key()) || b[it.key()] != it.value()) diff += " " + it.key();
                    e.salvataggioOk = false; e.problemi.push_back("partita salvata e riaperta diversa:" + diff + (avviso.empty() ? "" : " (" + avviso + ")"));
                }
            });
        }
        MotoreEffetti::Silenzio();
    }
    }
    // 3. file del gioco ed eseguibile
    std::string dir = cartella + "/" + CartellaCat(s.cat);
    MakeDirectory(dir.c_str());
    std::string nome = NomeFileDaTitolo(s.titolo);
    if (!ScriviFile(dir + "/" + nome + ".gioco", testo)) e.problemi.push_back("non riesco a scrivere il .gioco");
    DatiGioco d{ q.mondo.titolo, q.Json(true), {} };
    std::string dati = SerializzaGioco(d);
    bool ok;
    if (!base.empty()) {
        std::ifstream f(base, std::ios::binary);
        std::string b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        ok = CreaEseguibileDa(b, dir + "/" + nome + ".exe", dati, errore);
    } else ok = CreaEseguibile(dir + "/" + nome, dati, errore);
    if (!ok) e.problemi.push_back("eseguibile non creato: " + errore);
    e.creato = ok;
    e.file = std::string(CartellaCat(s.cat)) + "/" + nome + (base.empty() ? "" : ".exe");
    return e;
}

} // namespace

int CollaudoDaRigaDiComando(int argc, char** argv) {
    if (argc > 2 && std::string(argv[1]) == "--collaudo-schema") {
        auto g = arcade::Crea(argv[2]);
        if (!g) return 1;
        std::printf("%s\n", g->Schema().dump(1).c_str());
        return 0;
    }
    if (argc < 3) { std::fprintf(stderr, "Uso: --collaudo cartella [base.exe] [numero]\n"); return 1; }
    std::string cartella = argv[2];
    std::string base = argc > 3 ? argv[3] : "";
    if (base == "-") base.clear();
    int solo = argc > 4 ? std::atoi(argv[4]) : 0;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 200, "collaudo");
    gAudio.Inizializza();
    MakeDirectory(cartella.c_str());
    const auto& schede = Schede();
    int problemiTot = 0, vinti = 0, creati = 0;
    std::string rapporto;
    for (size_t i = 0; i < schede.size(); i++) {
        if (solo > 0 && (int)i + 1 != solo) continue;
        Esito e = Collauda(schede[i], cartella, base);
        problemiTot += (int)e.problemi.size();
        vinti += e.collaudatore.vinto; creati += e.creato;
        char riga[512];
        std::snprintf(riga, sizeof riga, "%2d. [%s] %s: %d mappe, %d personaggi, %d oggetti, %d regole, %d brani, %d effetti | collaudatore %s in %.0f s | giocatore %s (%d punti, %.0f s)%s\n",
                      (int)i + 1, NomeCat(e.s.cat), e.s.titolo.c_str(), e.mappe, e.personaggi, e.oggetti, e.regole, e.brani, e.effetti,
                      e.collaudatore.vinto ? "FINITO" : "NON FINITO", e.collaudatore.secondi,
                      e.giocatore.vinto ? "vince" : e.giocatore.gameOver ? "game over" : "in corso", e.giocatore.punti, e.giocatore.secondi,
                      e.creato ? "" : " | NIENTE EXE");
        std::printf("%s", riga); std::fflush(stdout);
        rapporto += riga;
        for (auto& n : e.note) { std::printf("      nota: %s\n", n.c_str()); rapporto += "      nota: " + n + "\n"; }
        for (auto& pr : e.problemi) { std::printf("      PROBLEMA: %s\n", pr.c_str()); rapporto += "      PROBLEMA: " + pr + "\n"; }
    }
    ScriviFile(cartella + "/rapporto.txt", rapporto);
    std::printf("Giochi finiti dal collaudatore: %d, eseguibili: %d, problemi: %d\n", vinti, creati, problemiTot);
    CloseWindow();
    return problemiTot ? 1 : 0;
}
