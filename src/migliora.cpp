// Prova e migliora (vedi migliora.h).
#include "migliora.h"
#include "pilota.h"
#include "arcade.h"
#include "audio.h"
#include "claude.h"
#include "claude_progetto.h"
#include "effetti.h"
#include "json.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <map>
#include <cstdlib>

using json = nlohmann::json;

const char* NomeBravura(Bravura b) {
    switch (b) {
        case Bravura::Esperto: return "esperto";
        case Bravura::Medio: return "medio";
        case Bravura::Principiante: return "principiante";
    }
    return "";
}

namespace {
constexpr float DT = 1 / 60.0f;
constexpr float SECONDI_GIRO = 420;       // un giro dura al massimo 7 minuti di gioco
constexpr float SECONDI_BLOCCO = 25;      // fermi senza progressi per 25 s: il giro finisce ("bloccato")

std::string Minu(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }

// Arcade: un gioco a parte, con il suo pilota automatico.
struct ArcadeInProva {
    std::unique_ptr<arcade::GiocoArcade> g;
    json dati;
    std::string tappa;
};
ArcadeInProva* gArcade = nullptr;   // (uno solo alla volta: la prova e' una sola)

uint64_t Passo(uint64_t& s) { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return s * 2685821657736338717ull; }
float Caso01(uint64_t& s) { return (Passo(s) >> 40) / 16777216.0f; }

// Punto "caldo": dove si concentrano le morti (la mediana in x e in y).
bool PuntoCaldo(const std::vector<Vector2>& v, Vector2& p) {
    if (v.empty()) return false;
    std::vector<float> xs, ys;
    for (auto& q : v) { xs.push_back(q.x); ys.push_back(q.y); }
    std::nth_element(xs.begin(), xs.begin() + xs.size() / 2, xs.end());
    std::nth_element(ys.begin(), ys.begin() + ys.size() / 2, ys.end());
    p = { xs[xs.size() / 2], ys[ys.size() / 2] };
    return true;
}

} // namespace

// Il robot dei salti: per le mappe di piattaforme pianifica il percorso con le stesse simulazioni del controllo
// dei livelli (controllo_livello.h) e lo esegue tasto per tasto; dove non sa che fare usa il pilota classico.
class RobotSalti {
public:
    RobotSalti(const ProgettoGioco& p) : p(p) {}
    void Ricomincia() { piano.clear(); fase = 0; fr = 0; mappa = -1; tRipiano = 0; }
    // errore: 0 esperto; altrimenti di quanti pixel sbaglia la partenza e quanto spesso molla il salto prima
    bool Comanda(Gioco& g, Comandi& c, float errore, uint64_t& rumore) {
        int mi = g.MappaAttuale();
        if (!MappaConSalti(&p, p.mondo, mi)) return false;
        if (mi != mappa) { mappa = mi; piano.clear(); fase = 0; }
        c = Comandi{};
        if (fase == 2) {   // in volo: ripete la mossa fino all'atterraggio
            Esegui(c, g);
            fr++;
            if (fr > 3 && g.eroe.aTerra) { fase = 0; if (!piano.empty()) piano.erase(piano.begin()); }
            if (fr > 400) { fase = 0; piano.clear(); }
            return true;
        }
        int cx, cy;
        if (!g.eroe.aTerra || !AppoggioDeiPiedi(p.mondo, mi, g.eroe.pos, cx, cy)) return fase == 1;
        tRipiano -= 1 / 60.0f;
        if (piano.empty() || piano[0].daX != cx || piano[0].daY != cy) {
            if (tRipiano > 0 && piano.empty()) return false;
            fase = 0;
            if (!Pianifica(g, cx, cy)) { tRipiano = 1.0f; return false; }
        }
        if (piano.empty()) return false;
        MossaSalto& m = piano[0];
        if (m.cammina) { c.asse = (float)m.dir; return true; }
        if (fase == 0) {   // si porta al punto di partenza, fermo
            fase = 1;
            scarto = errore > 0 ? (Caso(rumore) * 2 - 1) * errore : 0;
            corto = errore > 0 && Caso(rumore) < errore / 12 ? (int)(Caso(rumore) * 8) + 2 : 0;
        }
        float dx = m.partenzaX + scarto - g.eroe.pos.x;
        if (std::fabs(dx) > 1.2f && !m.molla) { c.asse = dx > 0 ? (std::fabs(dx) < 6 ? 0.36f : 1.0f) : (std::fabs(dx) < 6 ? -0.36f : -1.0f); return true; }
        if (std::fabs(g.eroe.vel.x) > 4) return true;   // aspetta di fermarsi
        fase = 2; fr = 0;
        Esegui(c, g);
        fr++;
        return true;
    }
private:
    const ProgettoGioco& p;
    std::vector<MossaSalto> piano;
    int fase = 0, fr = 0, mappa = -1, corto = 0;
    float scarto = 0, tRipiano = 0;
    bool doppioFatto = false;
    static float Caso(uint64_t& s) { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return ((s * 2685821657736338717ull) >> 40) / 16777216.0f; }
    void Esegui(Comandi& c, Gioco& g) {
        if (piano.empty()) return;
        const MossaSalto& m = piano[0];
        if (fr == 0) doppioFatto = false;
        c.asse = fr >= m.dirDa ? (float)m.dir : 0.0f;
        int tieni = m.tieniSalto - corto;
        c.salto = fr < tieni && m.tieniSalto > 0;
        c.saltoPremuto = fr == 0 && m.tieniSalto > 0 && !m.molla;
        if (m.doppio && !doppioFatto && fr > 4 && g.eroe.vel.y > -40 && !g.eroe.aTerra) { c.saltoPremuto = true; c.salto = true; doppioFatto = true; }
    }
    bool Pianifica(Gioco& g, int cx, int cy) {
        // obiettivi: prima le chiavi che servono, poi le uscite (come il pilota classico)
        std::vector<std::pair<int, int>> chiavi, uscite;
        std::vector<std::string> inTasca;
        for (auto& kv : g.inventario) if (kv.second > 0) inTasca.push_back(kv.first);
        bool porteChiuse = false;
        const Mappa& mp = p.mondo.mappe[(size_t)g.MappaAttuale()];
        for (auto& om : mp.oggetti)
            if (const OggettoDef* d = p.Oggetto(om.tipo))
                if (d->funzione == FunzioneOggetto::Porta && !d->richiede.empty() && g.inventario[d->richiede] <= 0) porteChiuse = true;
        for (auto& o : g.Presenti()) {
            std::pair<int, int> cas = { (int)(o.pos.x / TILE), (int)((o.pos.y - 1) / TILE) };
            std::string t = Minu(o.nome);
            const OggettoDef* d = o.libreria && !o.personaggio ? p.Oggetto(o.nome) : nullptr;
            if (d && (d->funzione == FunzioneOggetto::Chiave || d->funzione == FunzioneOggetto::Interruttore)) chiavi.push_back(cas);
            else if ((!o.libreria && (t == "bandiera" || t == "porta")) || (d && (d->funzione == FunzioneOggetto::Arrivo || d->funzione == FunzioneOggetto::Porta))) {
                if (d && d->funzione == FunzioneOggetto::Porta) {
                    bool versoMappa = false;
                    for (auto& om : mp.oggetti) if (om.tipo == o.nome && om.mappa >= 0 && (int)(om.x / TILE) == cas.first) versoMappa = true;
                    if (!versoMappa) continue;
                }
                uscite.push_back(cas); uscite.push_back({ cas.first, cas.second - 1 });
            }
        }
        if (porteChiuse && !chiavi.empty() && PianoDiSalti(&p, p.mondo, g.MappaAttuale(), cx, cy, chiavi, inTasca, piano)) return true;
        if (PianoDiSalti(&p, p.mondo, g.MappaAttuale(), cx, cy, uscite, inTasca, piano)) return true;
        return !chiavi.empty() && PianoDiSalti(&p, p.mondo, g.MappaAttuale(), cx, cy, chiavi, inTasca, piano);
    }
};

namespace {
StatMappa& Tappa(EsitoProva& e, const std::string& nome) {
    for (auto& s : e.mappe) if (s.nome == nome) return s;
    StatMappa s; s.nome = nome; e.mappe.push_back(s);
    return e.mappe.back();
}
} // namespace

ProvaEMigliora::ProvaEMigliora() {}
ProvaEMigliora::~ProvaEMigliora() { Ferma(); }

void ProvaEMigliora::Avvia(const ProgettoGioco& p, int giri, float minuti, uint64_t s) {
    Ferma();
    progetto = p;
    esito = EsitoProva{};
    esito.arcade = p.EArcade();
    giriTot = std::max(1, giri);
    giro = 0;
    tempoMax = std::max(10.0f, minuti * 60);
    tempoUsato = 0;
    seme = s ? s : 1;
    finita = false;
    inCorso = true;
    if (!esito.arcade) {
        esito.controllo = ControllaMondo(&progetto, progetto.mondo);
        for (auto& m : progetto.mondo.mappe) { StatMappa st; st.nome = m.nome; esito.mappe.push_back(st); }
    }
    IniziaGiro();
}

void ProvaEMigliora::Ferma() {
    if (inCorso) MotoreEffetti::Silenzio();
    inCorso = false;
    g.reset();
    pilota.reset();
    if (gArcade) { delete gArcade; gArcade = nullptr; }
    robot.reset();
}

float ProvaEMigliora::Avanzamento() const {
    if (finita) return 1;
    float k = giriTot ? (giro + std::min(1.0f, secondiGiro / SECONDI_GIRO)) / giriTot : 0;
    return std::min(1.0f, std::max(k, tempoMax > 0 ? tempoUsato / tempoMax : 0));
}

std::string ProvaEMigliora::Stato() const {
    if (finita) return "Prova finita";
    if (!inCorso) return "";
    std::string s = TextFormat("Giro %d di %d (giocatore %s)", giro + 1, giriTot, NomeBravura(BravuraGiro(giro)));
    if (esito.arcade && gArcade) s += " - " + gArcade->tappa;
    else if (g && g->MappaAttuale() < (int)progetto.mondo.mappe.size()) s += " - mappa \"" + progetto.mondo.mappe[(size_t)g->MappaAttuale()].nome + "\"";
    return s;
}

int ProvaEMigliora::DaPrendere() const {
    if (!g) return 0;
    int n = 0;
    for (auto& o : g->Presenti()) {
        std::string t = Minu(o.nome);
        if (!o.libreria) { if (t == "moneta" || t == "gemma" || t == "forziere") n++; continue; }
        if (o.personaggio) continue;
        if (const OggettoDef* d = progetto.Oggetto(o.nome)) if (d->funzione == FunzioneOggetto::Raccogli) n++;
    }
    return n;
}

void ProvaEMigliora::IniziaGiro() {
    secondiGiro = 0;
    tSenzaProgressi = 0;
    fotogramma = 0;
    rumore = Mescola64(seme * 7919 + (uint64_t)giro * 104729 + 1);
    ultimiComandi = Comandi{};
    if (esito.arcade) {
        if (!gArcade) {
            gArcade = new ArcadeInProva;
            gArcade->g = arcade::Crea(progetto.arcade);
            gArcade->dati = json::parse(progetto.arcadeDati.empty() ? std::string("{}") : progetto.arcadeDati, nullptr, false);
            if (!gArcade->g || !gArcade->dati.is_object()) {
                esito.note.push_back("gioco arcade non valido");
                finita = true; inCorso = false;
                delete gArcade; gArcade = nullptr;
                return;
            }
            gArcade->g->Configura(gArcade->dati, &progetto);
            gArcade->g->Prepara();
        }
        gArcade->g->Configura(gArcade->dati, &progetto);
        gArcade->g->Nuova(Mescola64(seme + (uint64_t)giro * 31), 0);
        gArcade->tappa = gArcade->g->Tappa();
        Tappa(esito, gArcade->tappa).ingressi++;
        return;
    }
    g.reset(new Gioco);
    g->semePartita = Mescola64(seme * 31 + (uint64_t)giro * 977 + 7);
    std::string errore;
    if (!g->CaricaProgetto(progetto, errore)) {
        esito.note.push_back("il gioco non parte nel motore: " + errore);
        finita = true; inCorso = false; g.reset();
        return;
    }
    g->fx.audio = false;
    pilota.reset(new Pilota(progetto, CategoriaPilota(progetto)));
    pilota->Ricomincia(*g);
    robot.reset(new RobotSalti(progetto));
    robot->Ricomincia();
    mappaPrima = -1;
    vitePrima = g->vite;
    energiaPrima = g->energia;
    EntraMappa(g->MappaAttuale());
}

void ProvaEMigliora::EntraMappa(int m) {
    mappaPrima = m;
    tMappa = 0;
    tFermo = 0;
    controlloPos = ultimaPos = g->eroe.pos;
    presentiIngresso = presentiOra = DaPrendere();
    if (m >= 0 && m < (int)esito.mappe.size()) {
        esito.mappe[(size_t)m].ingressi++;
        esito.mappe[(size_t)m].daPrendere += presentiIngresso;
    }
}

void ProvaEMigliora::EsceMappa(bool superata) {
    if (mappaPrima < 0 || mappaPrima >= (int)esito.mappe.size()) return;
    StatMappa& st = esito.mappe[(size_t)mappaPrima];
    st.secondi += tMappa;
    if (superata) st.superate++;
    st.presi += std::max(0, presentiIngresso - (superata ? presentiOra : DaPrendere()));
    mappaPrima = -1;
}

void ProvaEMigliora::FineGiro(bool vinto) {
    Bravura b = BravuraGiro(giro);
    esito.giri++;
    esito.giriPer[(int)b]++;
    if (vinto) { esito.vittorie++; esito.vittoriePer[(int)b]++; }
    giro++;
    if (giro >= giriTot || tempoUsato >= tempoMax) {
        if (tempoUsato >= tempoMax && giro < giriTot) esito.note.push_back(TextFormat("tempo massimo raggiunto: fatti %d giri su %d", giro, giriTot));
        finita = true;
        inCorso = false;
        MotoreEffetti::Silenzio();
        g.reset(); pilota.reset();
        if (gArcade) { delete gArcade; gArcade = nullptr; }
        return;
    }
    IniziaGiro();
}

bool ProvaEMigliora::Avanza(float millisecondi) {
    if (!inCorso) return false;
    auto t0 = std::chrono::steady_clock::now();
    bool mutoPrima = gAudio.muto;
    gAudio.muto = true;   // il robot gioca in silenzio
    bool tempoFinito = false;
    while (inCorso) {
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (ms >= millisecondi) break;
        if (tempoUsato + ms / 1000.0 >= tempoMax) { tempoFinito = true; break; }
        for (int k = 0; k < 30 && inCorso; k++) {
            secondiGiro += DT;
            esito.secondiGioco += DT;
            Bravura b = BravuraGiro(giro);
            if (esito.arcade) {
                arcade::GiocoArcade& a = *gArcade->g;
                a.Aggiorna(DT, a.Automatico());
                std::string t = a.Tappa();
                if (t != gArcade->tappa) {   // tappa nuova: quella prima e' superata
                    Tappa(esito, gArcade->tappa).superate++;
                    gArcade->tappa = t;
                    Tappa(esito, t).ingressi++;
                }
                if (a.finito || secondiGiro > SECONDI_GIRO) {
                    StatMappa& st = Tappa(esito, gArcade->tappa);
                    if (a.vinto) st.superate++; else st.morti++;
                    FineGiro(a.vinto);
                    break;
                }
                continue;
            }
            Gioco& G = *g;
            Comandi c;
            // nelle mappe di piattaforme il robot pianifica i salti; il medio e il principiante sbagliano di piu' la rincorsa
            float errore = b == Bravura::Esperto ? 0.0f : b == Bravura::Medio ? 3.0f : 6.0f;
            bool conSalti = robot && robot->Comanda(G, c, errore, rumore);
            if (!conSalti) {
                c = pilota->Comanda(G);
                // il giocatore medio e il principiante a volte reagiscono in ritardo (ripetono il comando di prima)
                float sbaglio = b == Bravura::Esperto ? 0.0f : b == Bravura::Medio ? 0.08f : 0.18f;
                if (sbaglio > 0 && Caso01(rumore) < sbaglio) { c.asse = ultimiComandi.asse; c.asseY = ultimiComandi.asseY; c.saltoPremuto = false; }
            }
            ultimiComandi = c;
            Vector2 prima = G.eroe.pos;
            if (((int)(secondiGiro * 60)) % 20 == 0) presentiOra = DaPrendere();
            G.Aggiorna(DT, c);
            fotogramma++;
            tMappa += DT;
            if (G.MappaAttuale() != mappaPrima) { EsceMappa(true); EntraMappa(G.MappaAttuale()); }
            StatMappa* st = mappaPrima >= 0 && mappaPrima < (int)esito.mappe.size() ? &esito.mappe[(size_t)mappaPrima] : nullptr;
            // colpi e morti (vite infinite: il robot continua per misurare tutto)
            if (G.vite < vitePrima) {
                if (std::getenv("MIGLIORA_TRACCIA")) std::printf("   morte (%s) mappa %d a %.0f,%.0f t=%.1f\n", NomeBravura(b), mappaPrima, prima.x / TILE, prima.y / TILE, secondiGiro);
                if (st) {
                    st->morti++;
                    st->puntiMorte.push_back(prima);
                    const Mappa& mp = progetto.mondo.mappe[(size_t)mappaPrima];
                    if (mp.vista == Vista::Laterale && prima.y > mp.altezza * TILE - 4) st->cadute++;
                }
                G.finito = false;
            } else if (G.energia < energiaPrima && st) { st->colpi++; if (st->puntiColpo.size() < 400) st->puntiColpo.push_back(prima); }
            if (G.vite < 3) G.vite = 3;
            vitePrima = G.vite;
            energiaPrima = G.energia;
            // progressi: se in 8 secondi non si allontana di 2 caselle e' "fermo"
            tFermo += DT;
            float d = std::fabs(G.eroe.pos.x - controlloPos.x) + std::fabs(G.eroe.pos.y - controlloPos.y);
            if (d > 2 * TILE) { controlloPos = G.eroe.pos; tFermo = 0; tSenzaProgressi = 0; }
            else if (tFermo > 8) {
                if (st && (st->puntiBlocco.empty() || std::fabs(st->puntiBlocco.back().x - G.eroe.pos.x) > 3 * TILE)) { st->blocchi++; st->puntiBlocco.push_back(G.eroe.pos); }
                tSenzaProgressi += tFermo; tFermo = 0; controlloPos = G.eroe.pos;
            }
            if (G.VittoriaFinale()) { EsceMappa(true); FineGiro(true); break; }
            if (tSenzaProgressi > SECONDI_BLOCCO || secondiGiro > SECONDI_GIRO) { EsceMappa(false); FineGiro(false); break; }
        }
    }
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    tempoUsato += (float)(ms / 1000.0);
    if (inCorso && (tempoFinito || tempoUsato >= tempoMax)) {
        esito.note.push_back(TextFormat("tempo massimo raggiunto: fatti %d giri su %d", giro, giriTot));
        if (g) EsceMappa(false);
        finita = true; inCorso = false;
        MotoreEffetti::Silenzio();
        g.reset(); pilota.reset();
        if (gArcade) { delete gArcade; gArcade = nullptr; }
    }
    gAudio.muto = mutoPrima;
    return inCorso;
}

std::string ProvaEMigliora::Riassunto() const {
    std::string r = TextFormat("%d giri, %d vinti (esperto %d/%d, medio %d/%d, principiante %d/%d), %.0f minuti di gioco simulato.",
                               esito.giri, esito.vittorie, esito.vittoriePer[0], esito.giriPer[0], esito.vittoriePer[1], esito.giriPer[1],
                               esito.vittoriePer[2], esito.giriPer[2], esito.secondiGioco / 60);
    int gravi = 0;
    for (auto& c : esito.controllo) gravi += c.Gravi();
    if (!esito.arcade) r += TextFormat(" Controllo dei livelli: %d problemi gravi.", gravi);
    return r;
}

// --- Le proposte dello Studio -------------------------------------------------------------------------
std::vector<Proposta> ProvaEMigliora::ProposteDelloStudio(const ProgettoGioco& p) const {
    std::vector<Proposta> v;
    if (esito.giri == 0) return v;
    // 1. il controllo dei livelli: i problemi gravi prima di tutto
    for (auto& c : esito.controllo)
        for (auto& q : c.problemi) {
            if (q.gravita < 3) continue;
            Proposta x;
            x.titolo = "Mappa \"" + (q.mappa < (int)p.mondo.mappe.size() ? p.mondo.mappe[(size_t)q.mappa].nome : std::string("?")) + "\": " + q.titolo;
            x.perche = q.spiegazione + " " + q.consiglio;
            x.mappa = q.mappa; x.cx = q.cx; x.cy = q.cy;
            v.push_back(x);
        }
    if (esito.arcade) {
        for (auto& st : esito.mappe)
            if (st.morti >= std::max(2, esito.giri / 2)) {
                Proposta x;
                x.titolo = st.nome + ": qui la partita finisce spesso";
                x.perche = TextFormat("In %d giri su %d il pilota automatico ha perso qui. Nella scheda Gioco arcade puoi ridurre i nemici o la loro velocita' "
                                      "in questa tappa, oppure dare una vita in piu'; oppure chiedi all'IA.", st.morti, esito.giri);
                v.push_back(x);
            }
        if (v.empty()) {
            Proposta x;
            x.titolo = "Nessun punto troppo difficile";
            x.perche = "Il pilota automatico non perde sempre nello stesso punto. Puoi comunque chiedere un parere all'IA.";
            v.push_back(x);
        }
        return v;
    }
    const PersonaggioDef* eroe = !p.eroe.empty() ? p.Personaggio(p.eroe) : nullptr;
    int energiaEroe = eroe ? std::max(1, eroe->comportamento.energia) : 3;
    float giriF = (float)std::max(1, esito.giri);
    bool troppoDifficile = esito.giriPer[1] > 0 && esito.vittoriePer[1] == 0 && esito.vittoriePer[0] > 0;
    bool troppoFacile = esito.giriPer[2] > 0 && esito.vittoriePer[2] == esito.giriPer[2];
    int morteTot = 0, colpiTot = 0, caduteTot = 0;
    for (auto& st : esito.mappe) { morteTot += st.morti; colpiTot += st.colpi; caduteTot += st.cadute; }

    for (int mi = 0; mi < (int)esito.mappe.size() && mi < (int)p.mondo.mappe.size(); mi++) {
        const StatMappa& st = esito.mappe[(size_t)mi];
        const Mappa& mp = p.mondo.mappe[(size_t)mi];
        if (st.ingressi == 0) continue;
        float morti = st.morti / giriF;
        Vector2 caldo;
        bool haCaldo = PuntoCaldo(st.puntiMorte, caldo);
        // vicino al punto caldo c'e' una piattaforma mobile? il robot non le sa usare bene: meglio non proporre ritocchi
        bool mobileVicina = false;
        if (haCaldo)
            for (auto& o : mp.oggetti)
                if (const OggettoDef* d = p.Oggetto(o.tipo))
                    if (d->funzione == FunzioneOggetto::PiattaformaMobile && std::fabs(o.x - caldo.x) < 12 * TILE) mobileVicina = true;
        if (mobileVicina && morti >= 1.5f) {
            Proposta x;
            x.titolo = TextFormat("Mappa \"%s\": qui si cade spesso, vicino a una piattaforma mobile", mp.nome.c_str());
            x.perche = TextFormat("%d morti vicino alla casella %d,%d. Il robot non sa ancora aspettare le piattaforme mobili, quindi questo numero "
                                  "potrebbe essere esagerato: prova tu questo passaggio con F6 (prova da qui).", st.morti, (int)(caldo.x / TILE), (int)(caldo.y / TILE));
            x.mappa = mi; x.cx = (int)(caldo.x / TILE); x.cy = std::min(mp.altezza - 1, (int)(caldo.y / TILE));
            v.push_back(x);
            haCaldo = false;
            const_cast<StatMappa&>(st).robotInDifficolta = true;
        }
        // 2. tante morti: un punto di controllo (lanterna) prima del punto difficile
        if (morti >= 1.5f && haCaldo && mp.vista == Vista::Laterale) {
            EsitoControllo c = ControllaMappa(&p, p.mondo, mi);
            int hx = (int)(caldo.x / TILE), bx = -1, by = -1;
            float migliore = 1e9f;
            for (int y = 0; y < c.h; y++)
                for (int x = std::max(0, hx - 14); x <= hx - 3 && x < c.w; x++)
                    if (c.Cella(x, y) == 1) { float dd = (float)(hx - x) + std::fabs(y * TILE - caldo.y) / TILE * 0.5f; if (dd < migliore) { migliore = dd; bx = x; by = y; } }
            bool gia = false;
            for (auto& o : mp.oggetti) if (Minu(o.tipo) == "lanterna" && std::fabs(o.x / TILE - bx) < 8) gia = true;
            if (bx >= 0 && !gia) {
                Proposta x;
                x.titolo = TextFormat("Mappa \"%s\": un punto di controllo prima del punto difficile", mp.nome.c_str());
                x.perche = TextFormat("Il robot e' morto %d volte in %d giri, quasi sempre vicino alla casella %d,%d. Una lanterna (punto di controllo) "
                                      "alla casella %d,%d fa ripartire li' invece che dall'inizio.", st.morti, esito.giri, hx, (int)(caldo.y / TILE), bx, by);
                json a = { { "risposta", "Punto di controllo aggiunto" },
                           { "azioni", json::array({ { { "tipo", "aggiungi" }, { "mappa", mi }, { "oggetti", json::array({ { { "tipo", "lanterna" }, { "cx", bx }, { "cy", by } } }) } } }) } };
                x.azioni = a.dump();
                x.mappa = mi; x.cx = bx; x.cy = by;
                v.push_back(x);
            }
        }
        // 3. tante cadute nel vuoto: un piccolo appoggio a meta' del buco
        if (st.cadute >= std::max(2, esito.giri / 2) && haCaldo && mp.vista == Vista::Laterale) {
            int hx = (int)(caldo.x / TILE);
            auto Vuota = [&](int x) {
                if (x < 0 || x >= mp.larghezza) return false;
                for (int y = 0; y < mp.altezza; y++) { char ch = mp.Casella(x, y); if (ch == '#' || ch == '=' || ch == '-') return false; }
                return true;
            };
            int best = -1;
            for (int d = 0; d <= 6 && best < 0; d++) { if (Vuota(hx + d)) best = hx + d; else if (Vuota(hx - d)) best = hx - d; }
            if (best >= 0) {
                int a0 = best, a1 = best;
                while (Vuota(a0 - 1)) a0--;
                while (Vuota(a1 + 1)) a1++;
                int largo = a1 - a0 + 1;
                int riga = mp.altezza - 1;   // la riga del terreno al bordo sinistro del buco
                for (int y = 0; y < mp.altezza; y++) { char ch = mp.Casella(a0 - 1, y); if (ch == '#' || ch == '=' || ch == '-') { riga = y; break; } }
                if (largo >= 3) {
                    int mx = (a0 + a1) / 2;
                    Proposta x;
                    x.titolo = TextFormat("Mappa \"%s\": un appoggio nel buco di %d caselle", mp.nome.c_str(), largo);
                    x.perche = TextFormat("%d cadute nel vuoto vicino alla casella %d. Una piattaforma attraversabile a meta' del buco "
                                          "lo rende piu' facile senza toglierlo.", st.cadute, hx);
                    json az = { { "risposta", "Appoggio aggiunto" },
                                { "azioni", json::array({ { { "tipo", "rettangolo" }, { "mappa", mi }, { "x0", mx }, { "y0", riga }, { "x1", std::min(a1, mx + 1) }, { "y1", riga }, { "casella", "-" } } }) } };
                    x.azioni = az.dump();
                    x.mappa = mi; x.cx = mx; x.cy = riga;
                    v.push_back(x);
                }
            }
        }
        // 4. bloccato: da guardare
        for (size_t k = 0; k < st.puntiBlocco.size() && k < 2; k++) {
            Proposta x;
            Vector2 b = st.puntiBlocco[k];
            x.titolo = TextFormat("Mappa \"%s\": il robot si e' fermato alla casella %d,%d", mp.nome.c_str(), (int)(b.x / TILE), (int)((b.y - 1) / TILE));
            x.perche = "Non ha trovato come andare avanti. Puo' essere un passaggio difficile da capire (anche per un giocatore) o un punto chiuso: "
                       "guardalo con \"Mostra i salti\".";
            x.mappa = mi; x.cx = (int)(b.x / TILE); x.cy = (int)((b.y - 1) / TILE);
            v.push_back(x);
        }
        // 5. tanti colpi dai nemici: nemici un po' piu' lenti
        if (st.colpi / giriF >= 8 && (morti >= 1 || troppoDifficile)) {
            std::map<std::string, int> quanti;
            for (auto& o : mp.oggetti)
                if (const PersonaggioDef* q = p.Personaggio(o.tipo))
                    if (q->nome != p.eroe && q->comportamento.velocita > 10 && (q->comportamento.tipo == TipoComportamento::Insegue || q->comportamento.tipo == TipoComportamento::Pattuglia || q->comportamento.tipo == TipoComportamento::Vola))
                        quanti[q->nome]++;
            Vector2 cc;
            if (quanti.empty() && PuntoCaldo(st.puntiColpo, cc)) {
                // nemici del motore: si toglie quello piu' vicino al punto dove si viene colpiti
                static const char* nemici[] = { "slime", "pipistrello", "fantasma", "torretta" };
                int scelto = -1; float dmin = 1e9f;
                for (int k = 0; k < (int)mp.oggetti.size(); k++) {
                    std::string t = Minu(mp.oggetti[(size_t)k].tipo);
                    bool nem = false;
                    for (auto* n : nemici) if (t == n && OggettoDelMotore(mp.oggetti[(size_t)k].tipo)) nem = true;
                    if (!nem) continue;
                    float dd = std::fabs(mp.oggetti[(size_t)k].x - cc.x) + std::fabs(mp.oggetti[(size_t)k].y - cc.y);
                    if (dd < dmin) { dmin = dd; scelto = k; }
                }
                if (scelto >= 0 && dmin < 10 * TILE) {
                    const OggettoMappa& o = mp.oggetti[(size_t)scelto];
                    int ox = (int)(o.x / TILE), oy = (int)((o.y - 1) / TILE);
                    Proposta x;
                    x.titolo = TextFormat("Mappa \"%s\": togli il %s alla casella %d,%d", mp.nome.c_str(), o.tipo.c_str(), ox, oy);
                    x.perche = TextFormat("%d colpi presi in %d giri, quasi tutti vicino a lui (casella %d,%d).", st.colpi, esito.giri, (int)(cc.x / TILE), (int)(cc.y / TILE));
                    x.azioni = json{ { "risposta", "Nemico tolto" }, { "azioni", json::array({ { { "tipo", "rimuovi" }, { "mappa", mi }, { "caselle", json::array({ json::array({ ox, oy }) }) } } }) } }.dump();
                    x.mappa = mi; x.cx = ox; x.cy = oy;
                    v.push_back(x);
                }
            }
            if (!quanti.empty()) {
                json az = json::array();
                std::string nomi;
                for (auto& kv : quanti) {
                    const PersonaggioDef* q = p.Personaggio(kv.first);
                    az.push_back({ { "tipo", "personaggio" }, { "personaggio", { { "nome", q->nome }, { "comportamento", { { "velocita", std::round(q->comportamento.velocita * 0.8f) } } } } } });
                    nomi += (nomi.empty() ? "" : ", ") + q->nome;
                    if (az.size() >= 3) break;
                }
                Proposta x;
                x.titolo = TextFormat("Mappa \"%s\": nemici un po' piu' lenti (%s)", mp.nome.c_str(), nomi.c_str());
                x.perche = TextFormat("%d colpi presi e %d morti in %d giri. Rallentarli del 20%% lascia il tempo di schivarli (vale in tutte le mappe dove ci sono).",
                                      st.colpi, st.morti, esito.giri);
                x.azioni = json{ { "risposta", "Nemici rallentati" }, { "azioni", az } }.dump();
                x.mappa = mi;
                v.push_back(x);
            }
        }
        // 6. mappa molto lunga
        if (st.superate > 0 && st.secondi / std::max(1, st.ingressi) > 200) {
            Proposta x;
            x.titolo = TextFormat("Mappa \"%s\": dura piu' di tre minuti", mp.nome.c_str());
            x.perche = TextFormat("In media %.0f secondi. Valuta un punto di controllo a meta' o dividila in due mappe.", st.secondi / std::max(1, st.ingressi));
            x.mappa = mi;
            v.push_back(x);
        }
    }
    // 7. difficolta' generale (le cadute vicino alle piattaforme mobili non contano: e' il robot che non le sa usare)
    int caduteValide = 0, morteValide = 0;
    for (auto& st : esito.mappe) if (!st.robotInDifficolta) { caduteValide += st.cadute; morteValide += st.morti; }
    caduteTot = caduteValide;
    morteTot = morteValide;
    if ((troppoDifficile || (esito.vittorie == 0 && morteTot >= esito.giri * 3    )) && eroe && energiaEroe < 8) {
        Proposta x;
        x.titolo = TextFormat("Un cuore in piu' all'eroe (%d -> %d)", energiaEroe, energiaEroe + 1);
        x.perche = TextFormat("L'esperto finisce il gioco ma il giocatore medio mai (%d giri su %d persi). Un cuore in piu' perdona un errore.",
                              esito.giriPer[1] - esito.vittoriePer[1], esito.giriPer[1]);
        json a = { { "risposta", "Energia dell'eroe aumentata" },
                   { "azioni", json::array({ { { "tipo", "personaggio" }, { "personaggio", { { "nome", eroe->nome }, { "comportamento", { { "energia", energiaEroe + 1 } } } } } } }) } };
        x.azioni = a.dump();
        v.push_back(x);
    }
    if (caduteTot >= std::max(3, esito.giri) && p.sensazioni.tempoGrazia < 0.16f) {
        Proposta x;
        Sensazioni s = p.sensazioni;
        s.tempoGrazia = std::min(0.3f, s.tempoGrazia + 0.05f);
        s.memoriaTasto = std::min(0.3f, s.memoriaTasto + 0.03f);
        x.titolo = "Salti piu' perdonati sul bordo";
        x.perche = TextFormat("%d cadute nel vuoto in tutto. Con un po' piu' di tempo di grazia (%.2f -> %.2f s) si salta anche partendo un attimo dopo il bordo.",
                              caduteTot, p.sensazioni.tempoGrazia, s.tempoGrazia);
        json a = { { "risposta", "Sensazioni aggiornate" }, { "azioni", json::array({ { { "tipo", "sensazioni" }, { "sensazioni", json::parse(SensazioniInJson(s)) } } }) } };
        x.azioni = a.dump();
        v.push_back(x);
    }
    if (troppoFacile && morteTot == 0 && colpiTot <= esito.giri) {
        Proposta x;
        x.titolo = "Il gioco e' molto facile";
        x.perche = "Anche il giocatore principiante finisce sempre senza perdere vite. Puoi aggiungere nemici o salti piu' impegnativi: chiedi all'IA "
                   "\"rendi piu' interessante la seconda meta' del gioco\".";
        v.push_back(x);
    }
    if (v.empty()) {
        Proposta x;
        x.titolo = "Nessun ritocco necessario";
        x.perche = "Il robot finisce il gioco, non resta bloccato e non ci sono punti dove si muore troppo. Puoi comunque chiedere un parere all'IA.";
        v.push_back(x);
    }
    return v;
}

// --- L'IA ---------------------------------------------------------------------------------------------
std::string ProvaEMigliora::PromptIA() {
    return "\n\nPROVA E MIGLIORA\n"
           "Se la richiesta inizia con \"PROVA E MIGLIORA\" ricevi i numeri di un robot collaudatore che ha giocato il gioco piu' volte "
           "(tre bravure: esperto, medio, principiante) e il controllo automatico dei livelli. Rispondi SOLO con questo JSON:\n"
           "{\"risposta\":\"due righe di commento\",\"proposte\":[{\"titolo\":\"una riga\",\"perche\":\"perche' aiuta, citando i numeri\","
           "\"azioni\":[ ...azioni dello Studio come sopra... ]}]}\n"
           "Da 1 a 5 proposte, ognuna piccola e indipendente dalle altre (l'utente le accetta una per una). Correggi prima i problemi GRAVI del controllo "
           "dei livelli, poi i punti dove si muore troppo, poi il ritmo. Non stravolgere le mappe: usa rettangolo, aggiungi, rimuovi, personaggio "
           "(solo i campi da cambiare) e sensazioni. Per i giochi arcade proponi solo modifiche a parole (azioni vuote).";
}

std::string ProvaEMigliora::RichiestaPerIA(const ProgettoGioco& p) const {
    std::string t = "PROVA E MIGLIORA\n" + Riassunto() + "\n";
    if (esito.arcade) {
        t += "Gioco arcade \"" + p.arcade + "\". Tappe:\n";
        for (auto& st : esito.mappe) t += TextFormat("- %s: entrate %d, superate %d, partite finite qui %d\n", st.nome.c_str(), st.ingressi, st.superate, st.morti);
        return t;
    }
    float alto, lungo;
    MisureSalto(&p, p.mondo, alto, lungo);
    t += TextFormat("L'eroe salta %.1f caselle in alto e %.1f in lungo.\nMAPPE (numeri totali di tutti i giri):\n", alto, lungo);
    for (int i = 0; i < (int)esito.mappe.size(); i++) {
        const StatMappa& st = esito.mappe[(size_t)i];
        t += TextFormat("- mappa %d \"%s\": entrate %d, superate %d, morti %d (cadute nel vuoto %d), colpi presi %d, blocchi %d, tempo medio %.0f s, oggetti presi %d su %d",
                        i, st.nome.c_str(), st.ingressi, st.superate, st.morti, st.cadute, st.colpi, st.blocchi, st.TempoMedio(), st.presi, st.daPrendere);
        Vector2 c;
        if (PuntoCaldo(st.puntiMorte, c)) t += TextFormat(", si muore soprattutto vicino alla casella %d,%d", (int)(c.x / TILE), (int)((c.y - 1) / TILE));
        for (size_t k = 0; k < st.puntiBlocco.size() && k < 3; k++) t += TextFormat(", bloccato a %d,%d", (int)(st.puntiBlocco[k].x / TILE), (int)((st.puntiBlocco[k].y - 1) / TILE));
        t += "\n";
    }
    t += "CONTROLLO DEI LIVELLI:\n" + ProblemiInTesto(esito.controllo, p.mondo, 25);
    t += "SENSAZIONI ATTUALI: " + SensazioniInJson(p.sensazioni) + "\n";
    return t;
}

std::vector<Proposta> ProvaEMigliora::ProposteDallIA(const std::string& risposta, std::string& messaggio) {
    std::vector<Proposta> v;
    json j = json::parse(Claude::EstraiJson(risposta), nullptr, false);
    if (j.is_discarded() || !j.is_object()) { messaggio = risposta.size() > 400 ? risposta.substr(0, 400) + "..." : risposta; return v; }
    if (j.contains("risposta") && j["risposta"].is_string()) messaggio = j["risposta"].get<std::string>();
    if (!j.contains("proposte") || !j["proposte"].is_array()) return v;
    for (auto& x : j["proposte"]) {
        if (!x.is_object()) continue;
        Proposta p;
        p.daIA = true;
        if (x.contains("titolo") && x["titolo"].is_string()) p.titolo = x["titolo"].get<std::string>();
        if (x.contains("perche") && x["perche"].is_string()) p.perche = x["perche"].get<std::string>();
        if (x.contains("azioni") && x["azioni"].is_array() && !x["azioni"].empty())
            p.azioni = json{ { "risposta", p.titolo }, { "azioni", x["azioni"] } }.dump();
        if (!p.titolo.empty()) v.push_back(p);
    }
    return v;
}

std::string ProvaEMigliora::VoceDiario(const std::string& impegno) const {
    char data[32];
    std::time_t ora = std::time(nullptr);
    std::strftime(data, sizeof data, "%d/%m/%Y %H:%M", std::localtime(&ora));
    json j = { { "data", data }, { "impegno", impegno }, { "giri", esito.giri }, { "vittorie", esito.vittorie },
               { "riassunto", Riassunto() }, { "ritocchi", json::array() } };
    json m = json::array();
    for (auto& st : esito.mappe)
        m.push_back({ { "nome", st.nome }, { "morti", st.morti }, { "colpi", st.colpi }, { "blocchi", st.blocchi }, { "superate", st.superate },
                      { "ingressi", st.ingressi }, { "secondi", std::round(st.TempoMedio()) } });
    j["mappe"] = m;
    return j.dump();
}

// --- Riga di comando ----------------------------------------------------------------------------------
int ProvaEMiglioraDaRigaDiComando(int argc, char** argv) {
    char* testo = LoadFileText(argv[2]);
    if (!testo) { std::printf("non riesco a leggere %s\n", argv[2]); return 1; }
    ProgettoGioco p;
    std::string errore;
    bool ok = p.Carica(testo, errore);
    UnloadFileText(testo);
    if (!ok) { std::printf("file non valido: %s\n", errore.c_str()); return 1; }
    int giri = argc > 3 ? std::atoi(argv[3]) : 3;
    ProvaEMigliora pm;
    uint64_t seme = 1;
    if (const char* e = getenv("MIGLIORA_SEME")) seme = (uint64_t)std::strtoull(e, nullptr, 10);
    pm.Avvia(p, giri, 30, seme ? seme : 1);
    auto t0 = std::chrono::steady_clock::now();
    while (pm.Avanza(200)) {}
    double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    const EsitoProva& e = pm.Esito();
    std::printf("%s\n(%.1f s di calcolo)\n", pm.Riassunto().c_str(), s);
    for (auto& n : e.note) std::printf("nota: %s\n", n.c_str());
    for (auto& st : e.mappe)
        std::printf("  %-32s entrate %2d superate %2d morti %2d (cadute %d) colpi %2d blocchi %d tempo %4.0f s presi %d/%d\n", st.nome.c_str(), st.ingressi,
                    st.superate, st.morti, st.cadute, st.colpi, st.blocchi, st.TempoMedio(), st.presi, st.daPrendere);
    std::printf("PROPOSTE:\n");
    auto proposte = pm.ProposteDelloStudio(p);
    for (auto& q : proposte) std::printf("  - %s%s\n      %s\n", q.titolo.c_str(), q.azioni.empty() ? " (da guardare)" : "", q.perche.c_str());
    // le proposte con azioni si devono poter applicare
    for (auto& q : proposte) {
        if (q.azioni.empty()) continue;
        ProgettoGioco c = p;
        EsitoProgetto ep = ApplicaRispostaProgetto(c, 0, q.azioni);
        std::printf("  applico \"%s\": %d fatte, %d scartate %s\n", q.titolo.c_str(), (int)ep.fatte.size(), (int)ep.scartate.size(),
                    ep.scartate.empty() ? "" : ep.scartate[0].c_str());
    }
    if (argc > 4) std::printf("\nRICHIESTA PER L'IA:\n%s\n", pm.RichiestaPerIA(p).c_str());
    return 0;
}
