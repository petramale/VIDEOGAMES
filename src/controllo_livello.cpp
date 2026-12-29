// Controllo dei livelli (vedi controllo_livello.h).
// La simulazione del salto copia passo per passo Gioco::Fisica e Gioco::MuoviConCollisioni (gioco.cpp):
// stessa accelerazione, attrito, gravita', caduta massima, salto variabile, doppio salto, piattaforme
// attraversabili dal basso, spine. Se cambia la fisica del motore va cambiata anche qui.
#include "controllo_livello.h"
#include "progetto_gioco.h"
#include "personaggio.h"
#include "gioco.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <queue>
#include <set>

namespace {

constexpr float ACCEL = 1000, ATTRITO = 1400, CADUTA_MAX = 420;   // come in gioco.cpp
constexpr float DT = 1 / 60.0f;
constexpr float LARGO = Eroe::LARGHEZZA, ALTO = Eroe::ALTEZZA - 2;

std::string Minuscole(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }

// --- Che cosa e' un oggetto della mappa -----------------------------------------------------------
enum class Ruolo { Niente, Uscita, PortaMappa, Moneta, Gemma, Cura, Chiave, Porta, Molla, Piattaforma, Solido };

struct Cosa {
    Ruolo ruolo = Ruolo::Niente;
    std::string nome;          // nome dell'oggetto (chiavi, porte)
    std::string richiede;      // porte: cosa serve per aprirle
    float spinta = 0;          // molle
    float distanza = 0;        // piattaforme mobili
    int verso = -1;            // porte: mappa di destinazione
    int cx = 0, cy = 0;
    float x = 0, y = 0;
};

bool ApertaDallaLogica(const ProgettoGioco* lib, const std::string& porta, const std::string& richiede);
Cosa CapisciOggetto(const ProgettoGioco* lib, const OggettoMappa& o, const ParametriFisica& f) {
    Cosa c;
    c.x = o.x; c.y = o.y;
    c.cx = (int)std::floor(o.x / TILE); c.cy = (int)std::floor((o.y - 1) / TILE);
    c.nome = o.tipo;
    c.verso = o.mappa;
    if (OggettoDelMotore(o.tipo)) {
        std::string t = Minuscole(o.tipo);
        if (t == "bandiera") c.ruolo = o.mappa >= 0 ? Ruolo::PortaMappa : Ruolo::Uscita;
        else if (t == "porta") c.ruolo = o.mappa >= 0 ? Ruolo::PortaMappa : Ruolo::Uscita;
        else if (t == "moneta" || t == "forziere") c.ruolo = Ruolo::Moneta;
        else if (t == "gemma") c.ruolo = Ruolo::Gemma;
        else if (t == "cuore") c.ruolo = Ruolo::Cura;
        else if (t == "molla") { c.ruolo = Ruolo::Molla; c.spinta = f.molla; }
        return c;
    }
    if (!lib) return c;
    if (const OggettoDef* d = lib->Oggetto(o.tipo)) {
        switch (d->funzione) {
            case FunzioneOggetto::Arrivo: c.ruolo = Ruolo::Uscita; break;
            case FunzioneOggetto::Raccogli: c.ruolo = Minuscole(d->variabile) == "gemme" ? Ruolo::Gemma : Ruolo::Moneta; break;
            case FunzioneOggetto::Cura: c.ruolo = Ruolo::Cura; break;
            case FunzioneOggetto::Chiave: case FunzioneOggetto::Interruttore: c.ruolo = Ruolo::Chiave; break;
            case FunzioneOggetto::Porta:
                c.ruolo = o.mappa >= 0 ? Ruolo::PortaMappa : Ruolo::Porta;
                c.richiede = d->richiede;
                if (!c.richiede.empty() && ApertaDallaLogica(lib, d->nome, d->richiede)) c.richiede.clear();
                break;
            case FunzioneOggetto::Molla: c.ruolo = Ruolo::Molla; c.spinta = d->valore > 100 ? (float)d->valore : f.molla; break;
            case FunzioneOggetto::PiattaformaMobile: c.ruolo = Ruolo::Piattaforma; c.distanza = d->distanza; break;
            case FunzioneOggetto::Cassa: c.ruolo = Ruolo::Solido; break;
            default: if (d->solido) c.ruolo = Ruolo::Solido; break;
        }
    }
    return c;
}

// --- La griglia della mappa (con porte chiuse e oggetti solidi) -----------------------------------
struct Griglia {
    int w = 0, h = 0;
    bool chiusa = false;                 // vista dall'alto: fuori dalla mappa e' muro
    std::vector<char> c;
    char At(int x, int y) const {
        if (x < 0 || x >= w) return '=';
        if (y < 0 || y >= h) return chiusa ? '=' : ' ';
        return c[(size_t)y * w + x];
    }
    void Set(int x, int y, char v) { if (x >= 0 && y >= 0 && x < w && y < h) c[(size_t)y * w + x] = v; }
    bool Solido(int x, int y) const { char k = At(x, y); return k == '#' || k == '='; }
    bool Piatta(int x, int y) const { return At(x, y) == '-'; }
    bool Spina(int x, int y) const { return At(x, y) == '^'; }
    bool Appoggio(int x, int y) const {
        if (x < 0 || x >= w || y < 0 || y >= h - 1) return false;
        return !Solido(x, y) && !Spina(x, y) && (Solido(x, y + 1) || Piatta(x, y + 1));
    }
};

Griglia GrigliaBase(const Mappa& m) {
    Griglia g;
    g.w = m.larghezza; g.h = m.altezza;
    g.chiusa = m.vista == Vista::Alto;
    g.c.assign((size_t)g.w * g.h, ' ');
    for (int y = 0; y < g.h; y++)
        for (int x = 0; x < g.w; x++) {
            char k = m.Casella(x, y);
            // le caselle della libreria usano lettere/simboli propri: valgono come il loro carattere di base
            g.c[(size_t)y * g.w + x] = (k == '#' || k == '=' || k == '-' || k == '^') ? k : ' ';
        }
    return g;
}

ParametriFisica FisicaDi(const ProgettoGioco* lib, const Mondo& m) {
    ParametriFisica f = m.fisica;
    if (lib && !lib->eroe.empty())
        if (const PersonaggioDef* e = lib->Personaggio(lib->eroe)) {
            if (e->comportamento.velocita > 0) f.velocita = e->comportamento.velocita;
            if (e->comportamento.salto > 0) f.salto = e->comportamento.salto;
        }
    return f;
}

bool SottAcqua(const ProgettoGioco* lib, const Mappa& m) {
    if (!lib || m.scenarioLibreria.empty()) return false;
    const Scenario* s = lib->TrovaScenario(m.scenarioLibreria);
    return s && s->acqua;
}

// --- La simulazione dell'eroe ---------------------------------------------------------------------
struct Manovra {
    float startX = 0;
    int dir = 0;                 // -1, 0, 1: tasto tenuto
    int tieniSalto = 999;        // per quanti fotogrammi si tiene premuto il salto (0 = non salta: cammina)
    int dirDa = 0;               // da quale fotogramma si comincia a premere la direzione
    bool doppio = false;         // doppio salto vicino al punto piu' alto
    float spinta = 0;            // > 0: parte lanciato da una molla
};

struct Volo {
    int esito = 1;               // 0 atterra, 1 cade nel vuoto, 2 spine, 3 non e' partito
    int ax = -1, ay = -1;        // casella d'appoggio d'arrivo
    std::vector<Vector2> punti;
    std::vector<std::pair<int, int>> toccate;
};

class Simulatore {
public:
    Simulatore(const Griglia& g, const ParametriFisica& f, const Sensazioni& s) : g(g), f(f), s(s) {}

    // Collisioni con le caselle: come Gioco::MuoviConCollisioni (attraversa = true).
    void Muovi(Vector2& pos, Vector2& vel, bool& aTerra) const {
        pos.x += vel.x * DT;
        Rectangle r = { pos.x - LARGO / 2, pos.y - ALTO, LARGO, ALTO };
        int ty0 = (int)std::floor(r.y / TILE), ty1 = (int)std::floor((r.y + r.height - 0.01f) / TILE);
        if (vel.x > 0) {
            int tx = (int)std::floor((r.x + r.width) / TILE);
            for (int ty = ty0; ty <= ty1; ty++) if (g.Solido(tx, ty)) { pos.x = tx * TILE - LARGO / 2 - 0.01f; vel.x = 0; break; }
        } else if (vel.x < 0) {
            int tx = (int)std::floor(r.x / TILE);
            for (int ty = ty0; ty <= ty1; ty++) if (g.Solido(tx, ty)) { pos.x = (tx + 1) * TILE + LARGO / 2 + 0.01f; vel.x = 0; break; }
        }
        float piediPrima = pos.y;
        pos.y += vel.y * DT;
        aTerra = false;
        r = { pos.x - LARGO / 2, pos.y - ALTO, LARGO, ALTO };
        int tx0 = (int)std::floor(r.x / TILE), tx1 = (int)std::floor((r.x + r.width - 0.01f) / TILE);
        if (vel.y >= 0) {
            int ty = (int)std::floor(pos.y / TILE);
            for (int tx = tx0; tx <= tx1; tx++) {
                bool piatta = g.Piatta(tx, ty) && piediPrima <= ty * TILE + 0.5f;
                if (g.Solido(tx, ty) || piatta) { pos.y = (float)ty * TILE; vel.y = 0; aTerra = true; break; }
            }
        } else {
            int ty = (int)std::floor(r.y / TILE);
            for (int tx = tx0; tx <= tx1; tx++)
                if (g.Solido(tx, ty)) { pos.y = (ty + 1) * TILE + ALTO + 0.01f; vel.y = 0; break; }
        }
    }

    // La casella d'appoggio sotto i piedi (quella del centro, altrimenti quella che regge l'eroe).
    bool CasellaDeiPiedi(Vector2 pos, int& ax, int& ay) const {
        int ty = (int)std::lround(pos.y / TILE);
        ay = ty - 1;
        int xc = (int)std::floor(pos.x / TILE);
        if (g.Appoggio(xc, ay)) { ax = xc; return true; }
        int xs = (int)std::floor((pos.x - LARGO / 2) / TILE), xd = (int)std::floor((pos.x + LARGO / 2 - 0.01f) / TILE);
        if (g.Appoggio(xs, ay)) { ax = xs; return true; }
        if (g.Appoggio(xd, ay)) { ax = xd; return true; }
        return false;
    }

    Volo Vola(int cx, int cy, const Manovra& m, bool registra) const {
        Volo v;
        Vector2 pos = { m.startX, (float)(cy + 1) * TILE }, vel = { 0, 0 };
        bool aTerra = true, tagliato = false, partito = false;
        int salti = 0;
        auto Tocca = [&]() {
            Rectangle b = { pos.x - LARGO / 2, pos.y - ALTO, LARGO, ALTO };
            for (int ty = (int)std::floor(b.y / TILE); ty <= (int)std::floor((b.y + b.height - 0.01f) / TILE); ty++)
                for (int tx = (int)std::floor(b.x / TILE); tx <= (int)std::floor((b.x + b.width - 0.01f) / TILE); tx++)
                    if (v.toccate.empty() || v.toccate.back() != std::make_pair(tx, ty)) v.toccate.push_back({ tx, ty });
        };
        for (int fr = 0; fr < 300; fr++) {
            float dir = fr >= m.dirDa ? (float)m.dir : 0.0f;
            // corsa (come Gioco::Fisica)
            if (dir != 0) {
                vel.x += dir * ACCEL * DT * (aTerra ? 1.0f : 0.75f);
                vel.x = std::max(-f.velocita, std::min(f.velocita, vel.x));
            } else if (aTerra) {
                float a = ATTRITO * DT;
                vel.x = std::fabs(vel.x) <= a ? 0 : vel.x - a * (vel.x > 0 ? 1 : -1);
            }
            bool tieni = fr < m.tieniSalto;
            if (fr == 0 && m.spinta > 0) { vel.y = -m.spinta; tagliato = true; aTerra = false; }
            else if (fr == 0 && m.tieniSalto > 0) { vel.y = -f.salto; aTerra = false; }
            else if (m.doppio && !aTerra && salti < f.saltiInAria && vel.y > -40 && fr > 4) {
                salti++; vel.y = -f.salto * 0.9f; tagliato = true;
            }
            if (!tieni && vel.y < -90 && !tagliato) { vel.y *= s.saltoCorto; tagliato = true; }
            vel.y = std::min(vel.y + f.gravita * (vel.y > 0 ? s.cadutaPesante : 1.0f) * DT, CADUTA_MAX);
            Muovi(pos, vel, aTerra);
            if (!aTerra) partito = true;
            if (registra && fr % 2 == 0) v.punti.push_back(pos);
            Tocca();
            // spine (come in Gioco::Fisica: con i piedi dentro la casella)
            Rectangle b = { pos.x - LARGO / 2, pos.y - ALTO, LARGO, ALTO };
            for (int ty = (int)(b.y / TILE); ty <= (int)((b.y + b.height) / TILE); ty++)
                for (int tx = (int)(b.x / TILE); tx <= (int)((b.x + b.width) / TILE); tx++)
                    if (g.Spina(tx, ty) && pos.y > ty * TILE + 6) { v.esito = 2; if (registra) v.punti.push_back(pos); return v; }
            if (pos.y > g.h * TILE + 40) { v.esito = 1; return v; }
            if (partito && aTerra) {
                if (registra) v.punti.push_back(pos);
                int ax, ay;
                if (CasellaDeiPiedi(pos, ax, ay)) { v.esito = 0; v.ax = ax; v.ay = ay; }
                else v.esito = 1;   // atterrato su qualcosa che non e' un appoggio (non dovrebbe succedere)
                return v;
            }
            if (!partito && fr > 40) { v.esito = 3; return v; }   // camminando non e' caduto: resta li'
        }
        v.esito = 1;
        return v;
    }

    // Le manovre provate da un appoggio: salti a destra, sinistra e in alto, lunghi e corti, con la
    // direzione premuta subito o dopo, doppi salti, passo giu' dal bordo; molle.
    std::vector<Manovra> Manovre(int cx, int cy, float molla) const {
        std::vector<Manovra> v;
        float centro = cx * TILE + TILE / 2.0f;
        for (int d = -1; d <= 1; d++) {
            std::vector<float> partenze = { centro };
            // dal bordo della piattaforma si salta piu' lontano
            if (d != 0 && !g.Appoggio(cx + d, cy)) partenze.push_back(centro + d * (TILE / 2.0f + LARGO / 2 - 1));
            for (float sx : partenze) {
                if (molla > 0) { Manovra m; m.startX = sx; m.dir = d; m.spinta = molla; m.tieniSalto = 0; v.push_back(m); continue; }
                Manovra lungo; lungo.startX = sx; lungo.dir = d; v.push_back(lungo);
                Manovra corto = lungo; corto.tieniSalto = 7; v.push_back(corto);
                if (d != 0) {
                    Manovra dopo = lungo; dopo.dirDa = 14; v.push_back(dopo);
                    if (!g.Appoggio(cx + d, cy)) { Manovra giu = lungo; giu.tieniSalto = 0; v.push_back(giu); }
                }
                if (f.saltiInAria > 0) { Manovra dop = lungo; dop.doppio = true; v.push_back(dop); }
            }
        }
        return v;
    }

private:
    const Griglia& g;
    ParametriFisica f;
    Sensazioni s;
};

// --- Raggiungibilita' -----------------------------------------------------------------------------
struct Raggiunti {
    std::vector<unsigned char> appoggio;   // 1 = ci si arriva in piedi
    std::vector<unsigned char> toccata;    // 1 = l'eroe ci passa (in piedi o in volo)
    std::vector<unsigned char> puoMorire;  // da questo appoggio si puo' finire nel vuoto o sulle spine
    std::map<int, std::vector<int>> archi; // appoggio -> appoggi raggiungibili (per le trappole)
};

int Chiave(int x, int y, int w) { return y * w + x; }

Raggiunti RaggiungiLaterale(const Griglia& g, const ParametriFisica& f, const Sensazioni& s, const std::vector<Cosa>& cose, int sx, int sy) {
    Raggiunti r;
    size_t n = (size_t)g.w * g.h;
    r.appoggio.assign(n, 0); r.toccata.assign(n, 0); r.puoMorire.assign(n, 0);
    Simulatore sim(g, f, s);
    std::map<int, float> molle;
    for (auto& c : cose) if (c.ruolo == Ruolo::Molla) molle[Chiave(c.cx, c.cy, g.w)] = c.spinta;
    auto Tocca = [&](int x, int y) { if (x >= 0 && y >= 0 && x < g.w && y < g.h) r.toccata[(size_t)y * g.w + x] = 1; };
    std::queue<std::pair<int, int>> q;
    if (g.Appoggio(sx, sy)) { r.appoggio[(size_t)sy * g.w + sx] = 1; q.push({ sx, sy }); }
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        int k = Chiave(x, y, g.w);
        Tocca(x, y); Tocca(x, y - 1);
        auto Aggiungi = [&](int nx, int ny) {
            r.archi[k].push_back(Chiave(nx, ny, g.w));
            unsigned char& a = r.appoggio[(size_t)ny * g.w + nx];
            if (!a) { a = 1; q.push({ nx, ny }); }
        };
        // a piedi
        for (int d = -1; d <= 1; d += 2) if (g.Appoggio(x + d, y)) Aggiungi(x + d, y);
        // in salto (e dalle molle)
        auto it = molle.find(k);
        for (const Manovra& m : sim.Manovre(x, y, it != molle.end() ? it->second : 0)) {
            Volo v = sim.Vola(x, y, m, false);
            for (auto& t : v.toccate) Tocca(t.first, t.second);
            if (v.esito == 0) { if (v.ax != x || v.ay != y) Aggiungi(v.ax, v.ay); }
            else if (v.esito == 1 || v.esito == 2) r.puoMorire[(size_t)k] = 1;
        }
    }
    return r;
}

Raggiunti RaggiungiDallAlto(const Griglia& g, int sx, int sy) {
    Raggiunti r;
    size_t n = (size_t)g.w * g.h;
    r.appoggio.assign(n, 0); r.toccata.assign(n, 0); r.puoMorire.assign(n, 1);
    if (sx < 0 || sy < 0 || sx >= g.w || sy >= g.h || g.Solido(sx, sy)) return r;
    std::queue<std::pair<int, int>> q;
    q.push({ sx, sy }); r.toccata[(size_t)sy * g.w + sx] = 1;
    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx < 0 || ny < 0 || nx >= g.w || ny >= g.h || g.Solido(nx, ny)) continue;
            unsigned char& t = r.toccata[(size_t)ny * g.w + nx];
            if (!t) { t = 1; q.push({ nx, ny }); }
        }
    }
    r.appoggio = r.toccata;
    return r;
}

std::string NomeLeggibile(const Cosa& c) {
    std::string n = c.nome;
    if (OggettoDelMotore(n) && !n.empty()) n[0] = (char)std::toupper((unsigned char)n[0]);
    return n;
}

// Una porta che si apre con la Logica (una regola la apre o da' al giocatore quello che chiede): la consideriamo aperta.
bool ApertaDallaLogica(const ProgettoGioco* lib, const std::string& porta, const std::string& richiede) {
    if (!lib) return false;
    std::string a = Minuscole(porta), b = Minuscole(richiede);
    for (auto& r : lib->regole) {
        if (!r.attiva) continue;
        for (auto& az : r.azioni) {
            std::string t = Minuscole(az.testo);
            if (!t.empty() && (t == a || t == b)) return true;
        }
    }
    // quello che chiede non e' un oggetto della libreria: puo' arrivare solo da una regola
    return !lib->Oggetto(richiede);
}

bool ModoLibero(const Mondo& w, const Mappa& m) {
    // sparatutto (si vola), rompicapo (le casse si spostano): niente salti da simulare
    return w.genere == Genere::Sparatutto || w.genere == Genere::Puzzle || m.vista == Vista::Alto;
}

} // namespace

bool AppoggioLivello(const Mondo& m, int mappa, int cx, int cy) {
    if (mappa < 0 || mappa >= (int)m.mappe.size()) return false;
    return GrigliaBase(m.mappe[mappa]).Appoggio(cx, cy);
}

void MisureSalto(const ProgettoGioco* lib, const Mondo& m, float& alto, float& lungo) {
    ParametriFisica f = FisicaDi(lib, m);
    Sensazioni s = lib ? lib->sensazioni : Sensazioni{};
    // altezza: v^2 / 2g ; lunghezza: tempo di volo (salita + discesa alla stessa quota) per la velocita'
    float h = f.salto * f.salto / (2 * f.gravita);
    float tSu = f.salto / f.gravita, tGiu = std::sqrt(2 * h / (f.gravita * s.cadutaPesante));
    alto = h / TILE;
    lungo = f.velocita * (tSu + tGiu) / TILE;
    if (f.saltiInAria > 0) { alto *= 1.8f; lungo *= 1.7f; }
}

std::vector<ArcoSalto> ArchiDiSalto(const ProgettoGioco* lib, const Mondo& w, int mappa, int cx, int cy) {
    std::vector<ArcoSalto> archi;
    if (mappa < 0 || mappa >= (int)w.mappe.size()) return archi;
    const Mappa& m = w.mappe[mappa];
    if (ModoLibero(w, m) || SottAcqua(lib, m)) return archi;
    Griglia g = GrigliaBase(m);
    if (!g.Appoggio(cx, cy)) return archi;
    ParametriFisica f = FisicaDi(lib, w);
    Sensazioni s = lib ? lib->sensazioni : Sensazioni{};
    float molla = 0;
    for (auto& o : m.oggetti) {
        Cosa c = CapisciOggetto(lib, o, f);
        if (c.ruolo == Ruolo::Molla && c.cx == cx && c.cy == cy) molla = c.spinta;
    }
    Simulatore sim(g, f, s);
    std::set<std::pair<int, int>> visti;
    for (const Manovra& mv : sim.Manovre(cx, cy, molla)) {
        if (mv.tieniSalto == 0 && mv.spinta <= 0) continue;   // il passo giu' dal bordo non e' un salto
        Volo v = sim.Vola(cx, cy, mv, true);
        if (v.esito == 3) continue;
        // un arco per arrivo (i salti che finiscono nello stesso punto sono quasi uguali)
        if (v.esito == 0) { if (v.ax == cx && v.ay == cy) continue; if (!visti.insert({ v.ax, v.ay }).second) continue; }
        ArcoSalto a;
        a.punti = std::move(v.punti);
        a.esito = v.esito;
        a.arrivoX = v.ax; a.arrivoY = v.ay;
        a.doppio = mv.doppio;
        archi.push_back(std::move(a));
    }
    return archi;
}

EsitoControllo ControllaMappa(const ProgettoGioco* lib, const Mondo& w, int mi) {
    EsitoControllo e;
    e.mappa = mi;
    if (mi < 0 || mi >= (int)w.mappe.size()) return e;
    const Mappa& m = w.mappe[mi];
    ParametriFisica f = FisicaDi(lib, w);
    Sensazioni sens = lib ? lib->sensazioni : Sensazioni{};
    Griglia base = GrigliaBase(m);
    e.w = base.w; e.h = base.h;
    e.celle.assign((size_t)e.w * e.h, 0);
    auto P = [&](int grav, int cx, int cy, const std::string& t, const std::string& sp, const std::string& co) {
        ProblemaLivello p; p.gravita = grav; p.mappa = mi; p.cx = cx; p.cy = cy; p.titolo = t; p.spiegazione = sp; p.consiglio = co;
        e.problemi.push_back(p);
    };

    std::vector<Cosa> cose;
    for (auto& o : m.oggetti) cose.push_back(CapisciOggetto(lib, o, f));
    bool laterale = !ModoLibero(w, m);
    bool acqua = SottAcqua(lib, m);
    if (acqua) laterale = false;   // sott'acqua si nuota: si va ovunque come dall'alto
    e.salti = laterale;

    // piattaforme mobili: la loro corsa diventa un ponte attraversabile
    for (auto& c : cose)
        if (c.ruolo == Ruolo::Piattaforma && laterale) {
            int r = std::max(1, (int)std::ceil(c.distanza / TILE));
            for (int x = c.cx - r; x <= c.cx + r; x++) if (base.At(x, c.cy) == ' ') base.Set(x, c.cy, '-');
        }
        else if (c.ruolo == Ruolo::Solido && !base.Solido(c.cx, c.cy)) base.Set(c.cx, c.cy, '=');

    // --- partenza
    int sx = (int)std::floor(m.partenza.x / TILE), sy = (int)std::floor((m.partenza.y - 1) / TILE);
    if (base.Solido(sx, sy)) {
        P(3, sx, sy, "La partenza dell'eroe e' dentro un muro", "L'eroe nasce incastrato e non puo' muoversi.",
          "Sposta la partenza (strumento Partenza nella tavolozza) su una casella vuota.");
        return e;
    }
    if (laterale) {
        bool terreno = false;
        for (int y = sy; y < base.h; y++) if (base.Solido(sx, y + 1) || base.Piatta(sx, y + 1)) { terreno = true; sy = y; break; }
        if (!terreno) {
            P(3, sx, sy, "Sotto la partenza non c'e' terreno", "L'eroe cade nel vuoto appena comincia la partita, all'infinito.",
              "Metti una piattaforma sotto la partenza, oppure sposta la partenza sopra il terreno.");
            return e;
        }
    }

    // --- porte verso mappe che non esistono, oggetti nei muri
    for (auto& c : cose) {
        if ((c.ruolo == Ruolo::PortaMappa) && c.verso >= (int)w.mappe.size())
            P(3, c.cx, c.cy, "La porta \"" + NomeLeggibile(c) + "\" porta a una mappa che non esiste",
              "Chi la attraversa resta bloccato.", "Seleziona la porta e scegli la mappa di arrivo nel pannello Proprieta'.");
        bool conta = c.ruolo != Ruolo::Niente && c.ruolo != Ruolo::Solido && c.ruolo != Ruolo::Piattaforma && c.ruolo != Ruolo::Porta;
        if (conta && base.Solido(c.cx, c.cy))
            P(2, c.cx, c.cy, NomeLeggibile(c) + " e' dentro un muro", "Nessuno puo' toccarlo.", "Spostalo di una casella fuori dal muro.");
    }

    // --- raggiungibilita' con le chiavi che si trovano man mano
    std::set<std::string> chiavi;
    auto Griglia_ = [&](const std::set<std::string>& ch, const Cosa* aperta) {
        Griglia g = base;
        for (auto& c : cose)
            if (c.ruolo == Ruolo::Porta && !c.richiede.empty() && !ch.count(c.richiede) && &c != aperta) {
                g.Set(c.cx, c.cy, '=');
                if (laterale) g.Set(c.cx, c.cy - 1, '=');
            }
        return g;
    };
    auto Raggiungi = [&](const Griglia& g) {
        return laterale ? RaggiungiLaterale(g, f, sens, cose, sx, sy) : RaggiungiDallAlto(g, sx, sy);
    };
    auto Toccata = [&](const Raggiunti& r, const Cosa& c) {
        if (c.cx < 0 || c.cy < 0 || c.cx >= e.w || c.cy >= e.h) return false;
        size_t k = (size_t)c.cy * e.w + c.cx;
        return r.toccata[k] || r.appoggio[k];
    };
    Raggiunti r;
    Griglia g = Griglia_(chiavi, nullptr);
    for (int giro = 0; giro < 12; giro++) {
        g = Griglia_(chiavi, nullptr);
        r = Raggiungi(g);
        bool nuove = false;
        for (auto& c : cose) if (c.ruolo == Ruolo::Chiave && !chiavi.count(c.nome) && Toccata(r, c)) { chiavi.insert(c.nome); nuove = true; }
        if (!nuove) break;
    }

    // celle per l'editor
    for (int y = 0; y < e.h; y++)
        for (int x = 0; x < e.w; x++) {
            size_t k = (size_t)y * e.w + x;
            if (laterale && g.Appoggio(x, y)) { e.appoggiTotali++; if (r.appoggio[k]) { e.celle[k] = 1; e.appoggiRaggiunti++; } else e.celle[k] = 2; }
            else if (r.toccata[k]) e.celle[k] = laterale ? 4 : 1;
        }

    // --- uscite
    std::vector<const Cosa*> uscite;
    for (auto& c : cose) if (c.ruolo == Ruolo::Uscita || c.ruolo == Ruolo::PortaMappa) uscite.push_back(&c);
    bool unaUscita = false;
    for (auto* c : uscite) if (Toccata(r, *c)) unaUscita = true;
    // fisica avanzata: casse da spingere, altalene e crolli cambiano il percorso mentre si gioca, e il controllo
    // li vede fermi dove sono stati posati. Se ci sono, un'uscita "irraggiungibile" e' solo da guardare.
    int fisici = 0;
    if (lib) for (auto& o : m.oggetti) if (const OggettoDef* d = lib->Oggetto(o.tipo)) if (d->fisica.attiva) fisici++;
    if (!uscite.empty() && !unaUscita && fisici > 0) {
        const Cosa& u = *uscite[0];
        P(2, u.cx, u.cy, "Forse non si arriva all'uscita (" + NomeLeggibile(u) + ")",
          "Con i soli salti dell'eroe non c'e' un percorso, ma in questa mappa ci sono " + std::to_string(fisici) +
          " oggetti con la fisica avanzata (casse da spingere, altalene, crolli): il controllo li vede fermi dove li hai messi e non sa usarli come gradini.",
          "Se il percorso passa da li' va bene: provalo giocando (F5). Altrimenti abbassa una piattaforma o aggiungi una molla.");
    } else if (!uscite.empty() && !unaUscita) {
        const Cosa& u = *uscite[0];
        P(3, u.cx, u.cy, "Non si arriva a nessuna uscita (" + NomeLeggibile(u) + ")",
          laterale ? "Con i salti dell'eroe non c'e' un percorso dalla partenza all'uscita."
                   : "Muri o porte chiuse separano la partenza dall'uscita.",
          laterale ? "Abbassa una piattaforma, accorcia un buco o aggiungi una molla: \"Mostra i salti\" fa vedere fin dove arriva l'eroe."
                   : "Apri un varco nei muri o metti la chiave della porta dalla parte della partenza.");
    }
    if (uscite.empty() && w.genere == Genere::Platform && laterale) {
        bool boss = false;
        for (auto& o : m.oggetti) if (Minuscole(o.tipo) == "boss") boss = true;
        bool ultima = mi == (int)w.mappe.size() - 1;
        if (!boss && !ultima)
            P(1, sx, sy, "La mappa non ha un'uscita", "Senza bandiera, porta o oggetto Arrivo si passa alla mappa seguente solo con una regola della Logica.",
              "Metti una bandiera (o un oggetto con funzione Arrivo) alla fine del percorso.");
    }

    // --- porte con la chiave
    for (auto& c : cose) {
        if (c.ruolo != Ruolo::Porta || c.richiede.empty() || chiavi.count(c.richiede)) continue;
        bool chiaveQui = false, chiaveAltrove = false;
        for (auto& k : cose) if (k.ruolo == Ruolo::Chiave && k.nome == c.richiede) chiaveQui = true;
        for (int j = 0; j < (int)w.mappe.size(); j++) if (j != mi) for (auto& o : w.mappe[j].oggetti) if (o.tipo == c.richiede) chiaveAltrove = true;
        // la porta e' davvero sulla strada? (si raggiunge?)
        Griglia ga = Griglia_(chiavi, &c);
        Raggiunti ra = Raggiungi(ga);
        if (chiaveQui) {
            bool dietro = false;
            for (auto& k : cose) if (k.ruolo == Ruolo::Chiave && k.nome == c.richiede && Toccata(ra, k)) dietro = true;
            if (dietro)
                P(3, c.cx, c.cy, "\"" + c.richiede + "\" e' chiusa dietro la porta che apre (" + NomeLeggibile(c) + ")",
                  "Per prendere la chiave bisogna passare dalla porta, ma la porta si apre solo con quella chiave: il gioco si blocca.",
                  "Sposta la chiave dalla parte della partenza, oppure aggiungi un altro passaggio.");
            else
                P(2, c.cx, c.cy, "Non si arriva a \"" + c.richiede + "\" per aprire " + NomeLeggibile(c),
                  "La chiave c'e' ma l'eroe non la puo' raggiungere.", "Controlla il percorso verso la chiave con \"Mostra i salti\".");
        } else if (!chiaveAltrove) {
            bool serve = false;
            for (auto* u : uscite) if (!Toccata(r, *u) && Toccata(ra, *u)) serve = true;
            P(serve ? 3 : 2, c.cx, c.cy, NomeLeggibile(c) + " chiede \"" + c.richiede + "\", che non c'e' in nessuna mappa",
              "La porta non si potra' mai aprire.", "Metti l'oggetto \"" + c.richiede + "\" in una mappa, oppure cambia cosa chiede la porta.");
        }
    }

    // --- oggetti da prendere dove non si arriva
    int moneteFuori = 0, gemmeFuori = 0, cureFuori = 0;
    const Cosa* primaMoneta = nullptr; const Cosa* primaGemma = nullptr; const Cosa* primaCura = nullptr;
    for (auto& c : cose) {
        if (Toccata(r, c) || base.Solido(c.cx, c.cy)) continue;
        if (c.ruolo == Ruolo::Moneta) { moneteFuori++; if (!primaMoneta) primaMoneta = &c; }
        else if (c.ruolo == Ruolo::Gemma) { gemmeFuori++; if (!primaGemma) primaGemma = &c; }
        else if (c.ruolo == Ruolo::Cura) { cureFuori++; if (!primaCura) primaCura = &c; }
        else if (c.ruolo == Ruolo::Chiave) {
            bool usata = false;
            for (auto& p : cose) if (p.ruolo == Ruolo::Porta && p.richiede == c.nome) usata = true;
            if (!usata) P(2, c.cx, c.cy, "Non si arriva a \"" + NomeLeggibile(c) + "\"", "L'eroe non la puo' prendere.", "Avvicinala al percorso dell'eroe.");
        }
    }
    bool labirinto = w.genere == Genere::Labirinto;
    if (gemmeFuori)
        P(labirinto ? 3 : 2, primaGemma->cx, primaGemma->cy,
          std::to_string(gemmeFuori) + (gemmeFuori == 1 ? " gemma dove non si arriva" : " gemme dove non si arriva"),
          labirinto ? "Nei labirinti l'uscita si apre solo con tutte le gemme: la mappa non si finisce." : "Il giocatore non le potra' mai prendere.",
          "Spostale lungo il percorso o apri un passaggio.");
    if (moneteFuori)
        P(moneteFuori >= 5 ? 2 : 1, primaMoneta->cx, primaMoneta->cy,
          std::to_string(moneteFuori) + (moneteFuori == 1 ? " moneta dove non si arriva" : " monete dove non si arriva"),
          "Sono messe troppo in alto, dietro un muro o oltre un salto impossibile.", "Abbassale o aggiungi una piattaforma per arrivarci.");
    if (cureFuori)
        P(1, primaCura->cx, primaCura->cy, std::to_string(cureFuori) + (cureFuori == 1 ? " cuore dove non si arriva" : " cuori dove non si arriva"),
          "L'eroe non li potra' prendere.", "Spostali dove passa l'eroe.");

    if (laterale) {
        // --- trappole: appoggi raggiunti da cui non si arriva a un'uscita e non si puo' nemmeno cadere
        if (!uscite.empty() && unaUscita) {
            std::set<int> obiettivo;
            for (auto* u : uscite) {
                for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) {
                    int x = u->cx + dx, y = u->cy + dy;
                    if (x >= 0 && y >= 0 && x < e.w && y < e.h && r.appoggio[(size_t)y * e.w + x]) obiettivo.insert(Chiave(x, y, e.w));
                }
            }
            // gli appoggi da cui un salto tocca l'uscita: basta guardare chi la tocca camminando/saltando
            std::map<int, std::vector<int>> indietro;
            for (auto& a : r.archi) for (int b : a.second) indietro[b].push_back(a.first);
            std::vector<unsigned char> buono((size_t)e.w * e.h, 0);
            std::queue<int> q;
            for (int k : obiettivo) { buono[(size_t)k] = 1; q.push(k); }
            while (!q.empty()) {
                int k = q.front(); q.pop();
                for (int p : indietro[k]) if (!buono[(size_t)p]) { buono[(size_t)p] = 1; q.push(p); }
            }
            std::vector<unsigned char> trappola((size_t)e.w * e.h, 0);
            for (size_t k = 0; k < trappola.size(); k++)
                if (r.appoggio[k] && !buono[k] && !r.puoMorire[k]) trappola[k] = 1;
            // la trappola vale solo se dentro non si puo' morire da nessuna parte (altrimenti si riparte dal punto di controllo)
            std::vector<unsigned char> visto((size_t)e.w * e.h, 0);
            int segnalate = 0;
            for (size_t k = 0; k < trappola.size(); k++) {
                if (!trappola[k] || visto[k]) continue;
                std::vector<int> gruppo; std::queue<int> qq; qq.push((int)k); visto[k] = 1;
                bool fuga = false;
                while (!qq.empty()) {
                    int a = qq.front(); qq.pop(); gruppo.push_back(a);
                    for (int b : r.archi[a]) {
                        if (r.puoMorire[(size_t)b] || buono[(size_t)b]) fuga = true;
                        if (trappola[(size_t)b] && !visto[(size_t)b]) { visto[(size_t)b] = 1; qq.push(b); }
                    }
                }
                if (fuga) continue;
                for (int a : gruppo) e.celle[(size_t)a] = 3;
                if (segnalate++ < 4) {
                    int a = gruppo[0];
                    P(3, a % e.w, a / e.w, "Qui l'eroe resta intrappolato",
                      "Si arriva in questo punto ma poi non si riesce piu' a uscire ne' a tornare indietro, e non si puo' nemmeno cadere: il giocatore deve ricominciare.",
                      "Aggiungi un gradino o una molla per uscire, oppure allarga l'apertura.");
                }
            }
        }
        // --- piattaforme dove non si arriva (a gruppi orizzontali)
        int segnalate = 0, altre = 0;
        for (int y = 0; y < e.h; y++)
            for (int x = 0; x < e.w; x++) {
                if (e.Cella(x, y) != 2) continue;
                int x1 = x;
                while (x1 + 1 < e.w && e.Cella(x1 + 1, y) == 2) x1++;
                int lungo = x1 - x + 1;
                // solo le piattaforme "vere" (non le nicchie dentro i muri) e non chiuse sopra
                bool aperta = !base.Solido(x, y - 1) || !base.Solido(x1, y - 1);
                if (lungo >= 2 && aperta) {
                    if (segnalate < 5)
                        P(1, x, y, "Piattaforma dove non si arriva (" + std::to_string(lungo) + " caselle)",
                          "E' troppo alta o troppo lontana per i salti dell'eroe.",
                          "Se e' voluta (un segreto), va bene; altrimenti abbassala o aggiungi un gradino.");
                    else altre++;
                    segnalate++;
                }
                x = x1;
            }
        if (altre > 0) P(1, 0, 0, "Altre " + std::to_string(altre) + " piattaforme dove non si arriva", "Sono segnate in rosso sulla mappa.", "Accendi \"Mostra i salti\" per vederle.");
    }

    std::stable_sort(e.problemi.begin(), e.problemi.end(), [](const ProblemaLivello& a, const ProblemaLivello& b) { return a.gravita > b.gravita; });
    return e;
}

std::vector<EsitoControllo> ControllaMondo(const ProgettoGioco* lib, const Mondo& m) {
    std::vector<EsitoControllo> v;
    for (int i = 0; i < (int)m.mappe.size(); i++) v.push_back(ControllaMappa(lib, m, i));
    // porte che chiedono una chiave che c'e' solo in un'altra mappa: avviso leggero (dipende dall'ordine di gioco)
    return v;
}

std::string ProblemiInTesto(const std::vector<EsitoControllo>& esiti, const Mondo& m, int massimo) {
    std::string t;
    int n = 0;
    for (auto& e : esiti) {
        for (auto& p : e.problemi) {
            if (n++ >= massimo) break;
            const char* g = p.gravita >= 3 ? "GRAVE" : p.gravita == 2 ? "attenzione" : "consiglio";
            std::string mappa = p.mappa < (int)m.mappe.size() ? m.mappe[p.mappa].nome : "?";
            t += "- [" + std::string(g) + "] mappa " + std::to_string(p.mappa) + " \"" + mappa + "\" casella " + std::to_string(p.cx) + "," +
                 std::to_string(p.cy) + ": " + p.titolo + ". " + p.spiegazione + "\n";
        }
    }
    if (n > massimo) t += "- ... e altri " + std::to_string(n - massimo) + " problemi\n";
    if (t.empty()) t = "Nessun problema trovato.\n";
    return t;
}

// --- Navigatore per il robot ----------------------------------------------------------------------
bool MappaConSalti(const ProgettoGioco* lib, const Mondo& w, int mi) {
    if (mi < 0 || mi >= (int)w.mappe.size()) return false;
    const Mappa& m = w.mappe[(size_t)mi];
    return !ModoLibero(w, m) && !SottAcqua(lib, m);
}

bool AppoggioDeiPiedi(const Mondo& w, int mi, Vector2 piedi, int& cx, int& cy) {
    if (mi < 0 || mi >= (int)w.mappe.size()) return false;
    Griglia g = GrigliaBase(w.mappe[(size_t)mi]);
    Simulatore sim(g, w.fisica, Sensazioni{});
    return sim.CasellaDeiPiedi(piedi, cx, cy);
}

bool PianoDiSalti(const ProgettoGioco* lib, const Mondo& w, int mi, int sx, int sy, const std::vector<std::pair<int, int>>& obiettivi,
                  const std::vector<std::string>& chiavi, std::vector<MossaSalto>& piano) {
    piano.clear();
    if (!MappaConSalti(lib, w, mi) || obiettivi.empty()) return false;
    const Mappa& m = w.mappe[(size_t)mi];
    ParametriFisica f = FisicaDi(lib, w);
    Sensazioni sens = lib ? lib->sensazioni : Sensazioni{};
    Griglia g = GrigliaBase(m);
    std::vector<Cosa> cose;
    for (auto& o : m.oggetti) cose.push_back(CapisciOggetto(lib, o, f));
    for (auto& c : cose) {
        if (c.ruolo == Ruolo::Piattaforma) { int r = std::max(1, (int)std::ceil(c.distanza / TILE)); for (int x = c.cx - r; x <= c.cx + r; x++) if (g.At(x, c.cy) == ' ') g.Set(x, c.cy, '-'); }
        else if (c.ruolo == Ruolo::Solido && !g.Solido(c.cx, c.cy)) g.Set(c.cx, c.cy, '=');
        else if (c.ruolo == Ruolo::Porta && !c.richiede.empty() && std::find(chiavi.begin(), chiavi.end(), c.richiede) == chiavi.end()) { g.Set(c.cx, c.cy, '='); g.Set(c.cx, c.cy - 1, '='); }
    }
    if (!g.Appoggio(sx, sy)) return false;
    std::set<std::pair<int, int>> meta(obiettivi.begin(), obiettivi.end());
    auto Tocca = [&](int x, int y) { return meta.count({ x, y }) > 0; };
    std::map<int, float> molle;
    for (auto& c : cose) if (c.ruolo == Ruolo::Molla) molle[c.cy * g.w + c.cx] = c.spinta;
    Simulatore sim(g, f, sens);
    // ricerca in ampiezza sugli appoggi: per ognuno la mossa che ci porta
    std::map<int, std::pair<int, MossaSalto>> da;   // appoggio -> (appoggio precedente, mossa)
    std::queue<std::pair<int, int>> q;
    int inizio = sy * g.w + sx;
    da[inizio] = { -1, MossaSalto{} };
    q.push({ sx, sy });
    int arrivo = -1;
    MossaSalto ultima;
    bool conUltima = false;
    int esplorati = 0;
    while (!q.empty() && arrivo < 0 && esplorati < 4000) {
        auto [x, y] = q.front(); q.pop();
        esplorati++;
        int k = y * g.w + x;
        if (Tocca(x, y) || Tocca(x, y - 1)) { arrivo = k; break; }
        auto Aggiungi = [&](int nx, int ny, const MossaSalto& mv) {
            int nk = ny * g.w + nx;
            if (da.count(nk)) return;
            da[nk] = { k, mv };
            q.push({ nx, ny });
        };
        for (int d = -1; d <= 1; d += 2)
            if (g.Appoggio(x + d, y)) { MossaSalto mv; mv.cammina = true; mv.dir = d; mv.daX = x; mv.daY = y; mv.aX = x + d; mv.aY = y; Aggiungi(x + d, y, mv); }
        auto it = molle.find(k);
        for (const Manovra& man : sim.Manovre(x, y, it != molle.end() ? it->second : 0)) {
            Volo v = sim.Vola(x, y, man, false);
            MossaSalto mv;
            mv.partenzaX = man.startX; mv.dir = man.dir; mv.tieniSalto = man.tieniSalto; mv.dirDa = man.dirDa; mv.doppio = man.doppio;
            mv.molla = man.spinta > 0; mv.daX = x; mv.daY = y;
            if (man.tieniSalto == 0 && man.spinta <= 0) mv.cammina = false;   // passo giu' dal bordo: si cammina oltre
            bool toccaMeta = false;
            for (auto& t : v.toccate) if (Tocca(t.first, t.second)) toccaMeta = true;
            if (toccaMeta && v.esito != 2) { arrivo = k; ultima = mv; ultima.aX = v.ax; ultima.aY = v.ay; conUltima = true; break; }
            if (v.esito == 0 && (v.ax != x || v.ay != y)) { mv.aX = v.ax; mv.aY = v.ay; Aggiungi(v.ax, v.ay, mv); }
        }
    }
    if (arrivo < 0) return false;
    std::vector<MossaSalto> inverso;
    if (conUltima) inverso.push_back(ultima);
    for (int k = arrivo; k != inizio;) {
        auto& p = da[k];
        inverso.push_back(p.second);
        k = p.first;
    }
    piano.assign(inverso.rbegin(), inverso.rend());
    return true;
}

// --- Riga di comando: StudioVideogiochi --controlla-livelli file.gioco ------------------------------
#include <chrono>
int VerificaControlloLivelli();
int ControllaLivelliDaRigaDiComando(int argc, char** argv) {
    (void)argc;
    if (std::string(argv[2]) == "--prova") return VerificaControlloLivelli() ? 1 : 0;
    char* testo = LoadFileText(argv[2]);
    if (!testo) { std::printf("non riesco a leggere %s\n", argv[2]); return 1; }
    ProgettoGioco p;
    std::string errore;
    bool ok = p.Carica(testo, errore);
    UnloadFileText(testo);
    if (!ok) { std::printf("file non valido: %s\n", errore.c_str()); return 1; }
    auto t0 = std::chrono::steady_clock::now();
    auto esiti = ControllaMondo(&p, p.mondo);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    int gravi = 0;
    for (auto& e : esiti) {
        const Mappa& m = p.mondo.mappe[e.mappa];
        std::printf("mappa %d \"%s\" %dx%d %s: appoggi raggiunti %d/%d, problemi %d\n", e.mappa, m.nome.c_str(), m.larghezza, m.altezza,
                    e.salti ? "(salti simulati)" : "(percorso)", e.appoggiRaggiunti, e.appoggiTotali, (int)e.problemi.size());
        for (auto& q : e.problemi) std::printf("   [%d] (%d,%d) %s\n", q.gravita, q.cx, q.cy, q.titolo.c_str());
        gravi += e.Gravi();
    }
    float alto, lungo;
    MisureSalto(&p, p.mondo, alto, lungo);
    std::printf("salto dell'eroe: %.1f caselle in alto, %.1f in lungo. %d problemi gravi. Tempo %.0f ms\n", alto, lungo, gravi, ms);
    return 0;
}

// --- Prova automatica del controllo (StudioVideogiochi --controlla-livelli --prova) -----------------
namespace {
Mondo MondoProva(const std::vector<std::string>& righe, Vista vista = Vista::Laterale) {
    Mondo w;
    w.genere = vista == Vista::Alto ? Genere::Avventura : Genere::Platform;
    Mappa m;
    m.nome = "prova";
    m.vista = vista;
    m.altezza = (int)righe.size(); m.larghezza = (int)righe[0].size();
    m.caselle.assign(m.altezza, std::string(m.larghezza, ' '));
    for (int y = 0; y < m.altezza; y++)
        for (int x = 0; x < m.larghezza; x++) {
            char c = righe[y][x];
            Vector2 p = { x * (float)TILE + TILE / 2.0f, (y + 1) * (float)TILE };
            if (c == 'P') m.partenza = p;
            else if (c == 'F') m.oggetti.push_back({ "bandiera", p.x, p.y });
            else if (c == 'K') m.oggetti.push_back({ "Chiave", p.x, p.y });
            else if (c == 'D') m.oggetti.push_back({ "Porta", p.x, p.y });
            else if (c == 'M') m.oggetti.push_back({ "moneta", p.x, p.y - 8 });
            else if (c == 'S') m.oggetti.push_back({ "molla", p.x, p.y });
            else if (c != '.') m.caselle[y][x] = c;
        }
    w.mappe.push_back(m);
    return w;
}
}

int VerificaControlloLivelli() {
    ProgettoGioco lib;
    OggettoDef k; k.nome = "Chiave"; k.funzione = FunzioneOggetto::Chiave; lib.oggetti.push_back(k);
    OggettoDef d; d.nome = "Porta"; d.funzione = FunzioneOggetto::Porta; d.richiede = "Chiave"; d.solido = true; lib.oggetti.push_back(d);
    ImpostaNomiLibreria({ "Chiave", "Porta" });
    int errori = 0;
    auto Prova = [&](const char* nome, const Mondo& w, const char* atteso, int gravitaMin) {
        EsitoControllo e = ControllaMappa(&lib, w, 0);
        bool trovato = false;
        for (auto& p : e.problemi) if ((!atteso[0] || p.titolo.find(atteso) != std::string::npos) && p.gravita >= gravitaMin) trovato = true;
        bool nessunoSerio = true;
        for (auto& p : e.problemi) if (p.gravita >= 2) nessunoSerio = false;
        bool ok = atteso[0] ? trovato : nessunoSerio;
        std::printf("%s %-34s %d problemi", ok ? "OK " : "ERR", nome, (int)e.problemi.size());
        for (auto& p : e.problemi) std::printf(" | [%d] %s", p.gravita, p.titolo.c_str());
        std::printf("\n");
        if (!ok) errori++;
    };
    const std::string V(30, '.');
    std::vector<std::string> base(10, V);
    auto Terreno = [&](std::vector<std::string> r, int y0, int x0, int x1, char c = '#') { for (int y = y0; y < (int)r.size(); y++) for (int x = x0; x <= x1; x++) r[y][x] = c; return r; };
    {   // pianura: nessun problema
        auto r = Terreno(base, 8, 0, 29); r[7][2] = 'P'; r[7][25] = 'F';
        Prova("pianura", MondoProva(r), "", 0);
    }
    {   // buco di 3 caselle: si salta
        auto r = Terreno(Terreno(base, 8, 0, 12), 8, 16, 29); r[7][2] = 'P'; r[7][25] = 'F';
        Prova("buco di 3 caselle", MondoProva(r), "", 0);
    }
    {   // buco di 9 caselle: impossibile
        auto r = Terreno(Terreno(base, 8, 0, 9), 8, 19, 29); r[7][2] = 'P'; r[7][25] = 'F';
        Prova("buco di 9 caselle", MondoProva(r), "Non si arriva a nessuna uscita", 3);
    }
    {   // muro alto 6: impossibile; con una molla si passa
        auto r = Terreno(Terreno(base, 8, 0, 29), 2, 14, 15); r[7][2] = 'P'; r[7][25] = 'F';
        Prova("muro alto 6", MondoProva(r), "Non si arriva a nessuna uscita", 3);
        r[7][11] = 'S';
        Prova("muro alto 6 con una molla", MondoProva(r), "", 0);
    }
    {   // muro alto 3: si salta
        auto r = Terreno(Terreno(base, 8, 0, 29), 5, 14, 15); r[7][2] = 'P'; r[7][25] = 'F';
        Prova("muro alto 3", MondoProva(r), "", 0);
    }
    {   // piattaforma troppo alta, con moneta sopra
        auto r = Terreno(base, 8, 0, 29); for (int x = 10; x <= 14; x++) r[1][x] = '='; r[0][12] = 'M'; r[7][2] = 'P'; r[7][25] = 'F';
        Prova("piattaforma troppo alta", MondoProva(r), "Piattaforma dove non si arriva", 1);
        Prova("moneta troppo alta", MondoProva(r), "moneta dove non si arriva", 1);
    }
    {   // fossa senza uscita (nessuna spina, nessun vuoto): trappola
        std::vector<std::string> r(16, V);
        r = Terreno(r, 8, 0, 29);
        for (int y = 8; y <= 13; y++) { r[y][12] = '.'; r[y][13] = '.'; }
        r[7][2] = 'P'; r[7][25] = 'F';
        Prova("fossa senza uscita", MondoProva(r), "intrappolato", 3);
        for (int y = 9; y <= 13; y += 2) r[y][11] = '.';   // gradini dentro la fossa: si risale
        for (int y = 9; y <= 13; y += 2) r[y][11] = '.';
        r[11][11] = '.'; r[12][11] = '#'; r[10][11] = '#'; r[9][11] = '.';
        Prova("fossa con i gradini", MondoProva(r), "", 0);
    }
    {   // chiave dietro la porta che apre
        auto r = Terreno(base, 8, 0, 29);
        for (int y = 0; y <= 4; y++) for (int x = 0; x < 30; x++) r[y][x] = '#';   // soffitto: la porta non si scavalca
        r[7][2] = 'P'; r[7][10] = 'D'; r[7][15] = 'K'; r[7][25] = 'F';
        Prova("chiave dietro la porta", MondoProva(r), "dietro la porta che apre", 3);
        std::swap(r[7][10], r[7][15]); r[7][10] = 'K'; r[7][15] = 'D';
        Prova("chiave prima della porta", MondoProva(r), "", 0);
    }
    {   // dall'alto: uscita chiusa da muri
        std::vector<std::string> r(12, std::string(20, '.'));
        for (int x = 0; x < 20; x++) r[6][x] = '#';
        r[2][3] = 'P'; r[9][15] = 'F';
        Prova("dall'alto: muro che divide", MondoProva(r, Vista::Alto), "Non si arriva a nessuna uscita", 3);
        r[6][8] = '.';
        Prova("dall'alto: con un varco", MondoProva(r, Vista::Alto), "", 0);
    }
    {   // partenza nel muro
        auto r = Terreno(base, 8, 0, 29); r[8][2] = 'P'; r[7][25] = 'F';
        auto w = MondoProva(r); w.mappe[0].caselle[8][2] = '#';
        Prova("partenza nel muro", w, "dentro un muro", 3);
    }
    // Fedelta' con il motore vero: buchi e muri sempre piu' grandi; il controllo e il motore devono essere d'accordo.
    for (int tipo = 0; tipo < 2; tipo++)
        for (int n = 2; n <= 8; n++) {
            std::vector<std::string> r(12, std::string(40, '.'));
            for (int y = 9; y < 12; y++) for (int x = 0; x < 40; x++) r[y][x] = '#';
            if (tipo == 0) for (int x = 12; x < 12 + n; x++) for (int y = 9; y < 12; y++) r[y][x] = '.';
            else for (int y = 9 - n; y < 9; y++) for (int x = 14; x <= 16; x++) r[y][x] = '#';
            r[8][3] = 'P'; r[8][34] = 'F';
            Mondo w = MondoProva(r);
            EsitoControllo e = ControllaMappa(nullptr, w, 0);
            bool dice = true;
            for (auto& p : e.problemi) if (p.titolo.find("uscita") != std::string::npos) dice = false;
            // il motore: corre a destra e salta tenendo premuto quando arriva al bordo o al muro
            Gioco g;
            std::string err;
            g.CaricaMondo(w, err);
            bool arriva = false;
            for (int f = 0; f < 60 * 12 && !arriva; f++) {
                Comandi c; c.asse = 1;
                int tx = (int)((g.eroe.pos.x) / TILE), ty = (int)((g.eroe.pos.y + 2) / TILE);
                bool bordo = tipo == 0 && r[ty < 12 ? ty : 11][std::min(39, tx + 1)] == '.' && g.eroe.pos.x > (tx + 1) * TILE - 6;
                bool muro = tipo == 1 && tx + 1 >= 14 && tx + 1 <= 16 && g.eroe.pos.x > 13 * TILE;
                c.salto = true; c.saltoPremuto = g.eroe.aTerra && (bordo || muro);
                g.Aggiorna(1 / 60.0f, c);
                if (g.eroe.pos.x > 30 * TILE) arriva = true;
            }
            bool ok = dice == arriva;
            std::printf("%s %s di %d: controllo %s, motore %s\n", ok ? "OK " : "ERR", tipo == 0 ? "buco" : "muro", n,
                        dice ? "si passa" : "non si passa", arriva ? "passa" : "non passa");
            if (!ok) errori++;
        }
    std::printf("%s\n", errori ? "CI SONO ERRORI" : "tutto bene");
    return errori;
}
