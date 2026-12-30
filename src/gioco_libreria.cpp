// Il motore con la libreria del gioco: personaggi e oggetti disegnati nello studio, con i loro
// comportamenti e le loro funzioni, le caselle e gli scenari personalizzati, i brani e gli
// effetti sonori, e le regole "quando ... allora ..." scritte nella sezione Logica.
#include "gioco.h"
#include "audio.h"
#include "immagini.h"
#include "periferiche.h"
#include "rlgl.h"
#include <algorithm>
#include <cctype>

namespace {

bool Sovrappone(Rectangle a, Rectangle b) { return CheckCollisionRecs(a, b); }

std::string Minuscolo(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

bool Uguale(const std::string& a, const std::string& b) { return Minuscolo(a) == Minuscolo(b); }

// Il riquadro "pieno" del primo fotogramma, rispetto ai piedi (centro in basso), in pixel del mondo.
Rectangle BoxDisegno(const Disegno& d) {
    if (d.animazioni.empty() || d.animazioni[0].fotogrammi.empty()) return { -6, -12, 12, 12 };
    const Fotogramma& f = d.animazioni[0].fotogrammi[0];
    int x0 = f.w, y0 = f.h, x1 = -1, y1 = -1;
    for (int y = 0; y < f.h; y++)
        for (int x = 0; x < f.w; x++)
            if (f.Prendi(x, y).a > 60) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    if (x1 < 0) return { -6, -12, 12, 12 };
    float k = 1.0f / d.densita;
    float larg = (x1 - x0 + 1) * k, alt = (y1 - y0 + 1) * k;
    // un po' piu' stretto del disegno: le collisioni "giuste" sembrano piu' generose
    float cx = ((x0 + x1 + 1) / 2.0f - f.w / 2.0f) * k;
    float basso = (f.h - 1 - y1) * k;
    return { cx - larg * 0.4f, -basso - alt * 0.9f, larg * 0.8f, alt * 0.9f };
}

int TastoDaNome(const std::string& n) {
    std::string s = Minuscolo(n);
    if (s.size() == 1) {
        char c = s[0];
        if (c >= 'a' && c <= 'z') return KEY_A + (c - 'a');
        if (c >= '0' && c <= '9') return KEY_ZERO + (c - '0');
    }
    if (s == "spazio") return KEY_SPACE;
    if (s == "invio") return KEY_ENTER;
    if (s == "su") return KEY_UP;
    if (s == "giu" || s == "giu'") return KEY_DOWN;
    if (s == "sinistra") return KEY_LEFT;
    if (s == "destra") return KEY_RIGHT;
    if (s == "ctrl") return KEY_LEFT_CONTROL;
    if (s == "shift" || s == "maiuscolo") return KEY_LEFT_SHIFT;
    if (s == "tab") return KEY_TAB;
    return 0;
}

} // namespace

bool Gioco::CaricaProgetto(const ProgettoGioco& p, std::string& errore) {
    std::string problema = p.Controlla();
    if (!problema.empty()) { errore = problema; return false; }
    lib = p;
    conLibreria = true;
    // immagini importate: strati, decorazioni
    std::vector<FileIncluso> file;
    for (auto& im : lib.immagini) file.push_back(im);
    ImmaginiLisce(lib.stile == StileGrafico::Disegnato);
    ImpostaFileImmagini(file);
    gAudio.TogliSostituzioni();
    static const std::pair<const char*, Effetto> eventi[] = { { "salto", Effetto::Salto }, { "moneta", Effetto::Moneta }, { "gemma", Effetto::Gemma },
        { "colpo", Effetto::Colpo }, { "molla", Effetto::Molla }, { "forziere", Effetto::Forziere }, { "esplosione", Effetto::Esplosione },
        { "vittoria", Effetto::Vittoria }, { "passo", Effetto::Passo } };
    for (auto& e : eventi) {
        auto it = lib.suoniEventi.find(e.first);
        if (it != lib.suoniEventi.end() && !it->second.empty()) gAudio.SostituisciEffetto(e.second, lib.TrovaEffetto(it->second));
    }
    PreparaDestino();   // seme della partita: evento, relazioni, variabili casuali (prima di entrare nella mappa)
    if (!CaricaMondo(lib.mondo, errore)) return false;
    if (!eventoPartita.empty() && !ripristinando) {
        for (auto& ev : EventiPartita())
            if (eventoPartita == ev.chiave) { messaggio = std::string("Questa partita: ") + ev.nome + ". " + ev.descrizione; tMessaggio = 5; }
    }
    return true;
}

// Dopo CaricaMondo: eroe della libreria, misure dei disegni, caselle.
void Gioco::PreparaLibreria() {
    boxPersonaggi.clear(); boxOggetti.clear();
    for (auto& p : lib.personaggi) boxPersonaggi.push_back(BoxDisegno(p.disegno));
    for (auto& o : lib.oggetti) boxOggetti.push_back(BoxDisegno(o.disegno));
    eroeDef = -1;
    if (!lib.eroe.empty())
        for (size_t i = 0; i < lib.personaggi.size(); i++) if (Uguale(lib.personaggi[i].nome, lib.eroe)) eroeDef = (int)i;
    if (eroeDef >= 0) {
        const Comportamento& c = lib.personaggi[eroeDef].comportamento;
        if (c.velocita > 0) fisica.velocita = c.velocita;
        if (c.salto > 0) fisica.salto = c.salto;
        energiaMax = std::max(1, std::min(10, c.energia));
        energia = energiaMax;
    }
    livello.caselleLibreria.clear();
    livello.caselleLibreria = lib.CaselleScenario("");
    timerRegole.assign(lib.regole.size(), 0.0f);
    condizioniRegole.assign(lib.regole.size(), false);
    profiliDef.clear();
    for (auto& p : lib.personaggi) profiliDef.push_back(lib.ProfiloDi(p));
    PreparaFisica();
}

void Gioco::EntitaDellaMappa(const Mappa& m) {
    for (size_t k = 0; k < m.oggetti.size(); k++) {
        const OggettoMappa& om = m.oggetti[k];
        if (OggettoDelMotore(om.tipo)) continue;   // moneta, slime, porta... del motore (vedi mondo.h)
        int i = CreaEntita(om.tipo, { om.x, om.y });
        if (i >= 0) {
            contatoreCreati--;                 // non e' "creata durante il gioco": il suo id e' il posto nella mappa
            entita[i].uid = (int)k;
            entita[i].mappaPorta = om.mappa; entita[i].destPorta = { om.destX, om.destY };
            if (om.numero > 0) entita[i].energia = entita[i].energiaMax = om.numero;
        }
    }
    // Caselle: quelle dello scenario della mappa (terreni diversi per ogni mondo), poi quelle comuni
    livello.caselleLibreria = lib.CaselleScenario(m.scenarioLibreria);
    { const Scenario* sv = lib.TrovaScenario(m.scenarioLibreria); livello.terreno = sv ? sv->terreno : TerrenoVero{}; }
    sfondo.ColleghiArredi(lib); sfondo.larga = m.larghezza * (float)TILE;
    // Scenario della libreria
    if (const Scenario* s = m.scenarioLibreria.empty() ? nullptr : lib.TrovaScenario(m.scenarioLibreria)) {
        sfondo.tema = s->tema; sfondo.ora = s->ora; sfondo.generato = s->sfondoGenerato;
        sfondo.cieloPersonale = s->cieloPersonale; sfondo.cieloAlto = s->cieloAlto; sfondo.cieloBasso = s->cieloBasso;
        sfondo.strati = s->strati;
        if (!s->cicloGiorno) cicloGiorno = false;
        pioggia = s->pioggia;
        buio = s->buio; acqua = s->acqua;
    }
    // Brano della libreria
    if (const Brano* b = m.brano.empty() ? nullptr : lib.TrovaBrano(m.brano)) {
        gAudio.SuonaBrano(*b);
        musica = -1;
    }
}

int Gioco::CreaEntita(const std::string& nome, Vector2 pos) {
    Entita e;
    e.pos = e.origine = pos;
    e.nome = nome;
    bool trovato = false;
    for (size_t i = 0; i < lib.personaggi.size() && !trovato; i++)
        if (Uguale(lib.personaggi[i].nome, nome)) { e.personaggio = true; e.def = (int)i; trovato = true; e.energia = lib.personaggi[i].comportamento.energia; e.nome = lib.personaggi[i].nome; }
    for (size_t i = 0; i < lib.oggetti.size() && !trovato; i++)
        if (Uguale(lib.oggetti[i].nome, nome)) { e.personaggio = false; e.def = (int)i; trovato = true; e.nome = lib.oggetti[i].nome; }
    if (!trovato) return -1;
    if (e.personaggio && (int)e.def == eroeDef) return -1;   // l'eroe non si mette due volte
    if (entita.size() >= 400) return -1;                     // tetto: niente valanghe di entita' create dalle regole
    e.timer = rng.Float(0.5f, 1.5f);
    e.uid = 1000000 + contatoreCreati++;
    e.energiaMax = std::max(1, e.energia);
    if (e.personaggio) {
        const Comportamento& c = lib.personaggi[e.def].comportamento;
        e.mente.attiva = lib.varieta.mente && c.tipo != TipoComportamento::Giocatore && e.def < (int)profiliDef.size();
        if (e.mente.attiva) {
            e.mente.car = profiliDef[e.def].car;
            if (c.tipo == TipoComportamento::Parla) { auto it = fiduciaIniziale.find(e.def); e.mente.fiduciaBase = it != fiduciaIniziale.end() ? it->second : 0.1f; }
            e.mente.fiducia = e.mente.fiduciaBase;
            e.mente.tPensa = (entita.size() % 10) * 0.01f;
        }
    }
    entita.push_back(e);
    return (int)entita.size() - 1;
}

const Disegno* Gioco::DisegnoEntita(const Entita& e) const {
    if (e.personaggio) return e.def < (int)lib.personaggi.size() ? &lib.personaggi[e.def].disegno : nullptr;
    return e.def < (int)lib.oggetti.size() ? &lib.oggetti[e.def].disegno : nullptr;
}

Rectangle Gioco::BoxEntita(const Entita& e) const {
    // gli oggetti fisici: il riquadro del corpo (anche quando e' inclinato o rotola)
    if (e.corpo >= 0 && e.corpo < (int)mondoFisico.corpi.size()) {
        const fis::Corpo& c = mondoFisico.corpi[e.corpo];
        if (c.attivo && c.tipo == fis::TipoCorpo::Dinamico && c.id >= 0 && &entita[c.id] == &e) return c.Box();
    }
    const std::vector<Rectangle>& v = e.personaggio ? boxPersonaggi : boxOggetti;
    Rectangle b = e.def < (int)v.size() ? v[e.def] : Rectangle{ -6, -12, 12, 12 };
    return { e.pos.x + b.x, e.pos.y + b.y, b.width, b.height };
}

void Gioco::SuonaLibreria(const std::string& effetto, float volume) {
    if (effetto.empty()) return;
    if (const EffettoSuono* s = lib.TrovaEffetto(effetto)) gAudio.SuonaEffetto(*s, volume);
}

// Cose solide della libreria (porte chiuse, casse, piattaforme): l'eroe ci sbatte e ci sale sopra.
void Gioco::SolidiEntita(Vector2& pos, Vector2& vel, float w, float hgt, float piediPrima, bool& aTerra, int ignora) {
    appoggio = -1;
    for (size_t i = 0; i < entita.size(); i++) {
        Entita& e = entita[i];
        if ((int)i == ignora || !e.attivo || e.personaggio || e.morte > 0 || e.rotto) continue;
        if (OggettoFisico(e)) continue;   // gli oggetti fisici li tratta la fisica avanzata
        const OggettoDef& d = lib.oggetti[e.def];
        bool solido = (d.solido && !(d.funzione == FunzioneOggetto::Porta && e.aperta)) || d.funzione == FunzioneOggetto::PiattaformaMobile;
        if (!solido) continue;
        Rectangle r = BoxEntita(e);
        if (d.funzione == FunzioneOggetto::PiattaformaMobile || d.funzione == FunzioneOggetto::Cassa) { r.y = e.pos.y - BoxEntita(e).height; }
        Rectangle me = { pos.x - w / 2, pos.y - hgt, w, hgt };
        // si sale sopra
        if (vel.y >= 0 && piediPrima <= r.y + 1.5f && pos.y >= r.y && me.x + me.width > r.x + 1 && me.x < r.x + r.width - 1) {
            pos.y = r.y; vel.y = 0; aTerra = true; appoggio = (int)i;
            continue;
        }
        if (d.funzione == FunzioneOggetto::PiattaformaMobile) continue;   // attraversabile da sotto e di lato
        if (!Sovrappone(me, r)) continue;
        float sx = std::min(me.x + me.width - r.x, r.x + r.width - me.x);
        float sy = std::min(me.y + me.height - r.y, r.y + r.height - me.y);
        if (sx < sy) { pos.x += (me.x + me.width / 2 < r.x + r.width / 2) ? -sx : sx; vel.x = 0; }
        else if (me.y < r.y) { pos.y -= sy; vel.y = 0; aTerra = true; }
        else { pos.y += sy; if (vel.y < 0) vel.y = 0; }
    }
}

void Gioco::SparaDa(int i, const std::string& nome, int quanti) {
    Vector2 da, verso;
    bool amico = i < 0;
    std::string proiettile = nome;
    if (amico) {
        da = { eroe.pos.x + eroe.dir * 8, eroe.pos.y - Eroe::ALTEZZA * 0.55f };
        verso = { da.x + eroe.dir * 100, da.y };
        if (vistaAlto && modello != Modello::Sparatutto) {
            // dall'alto si spara nella direzione in cui si cammina
            Vector2 dd = { eroe.vel.x, eroe.vel.y };
            if (std::fabs(dd.x) + std::fabs(dd.y) < 1) dd = { (float)eroe.dir, 0 };
            verso = { da.x + dd.x, da.y + dd.y };
        }
        if (proiettile.empty() && eroeDef >= 0) proiettile = lib.personaggi[eroeDef].comportamento.proiettile;
    } else {
        Entita& e = entita[i];
        Rectangle b = BoxEntita(e);
        da = { e.pos.x + e.dir * b.width * 0.4f, b.y + b.height * 0.4f };
        verso = { eroe.pos.x, eroe.pos.y - 10 };
        if (proiettile.empty() && e.personaggio) proiettile = lib.personaggi[e.def].comportamento.proiettile;
        e.anim = ""; e.tAnim = 0; e.spinta = 0.5f;   // anima "attacco" per un attimo
        if (e.personaggio) {
            auto it = lib.personaggi[e.def].suoni.find("attacco");
            if (it != lib.personaggi[e.def].suoni.end()) SuonaLibreria(it->second, 0.7f);
        }
    }
    int def = -1;
    float vel = amico ? 260.0f : 110.0f;
    for (size_t k = 0; k < lib.oggetti.size(); k++)
        if (Uguale(lib.oggetti[k].nome, proiettile)) { def = (int)k; vel = std::max(60.0f, lib.oggetti[k].velocita * (amico ? 1.6f : 1.0f)); }
    if (def >= 0) SuonaLibreria(lib.oggetti[def].suono, 0.5f);
    else gAudio.Suona(Effetto::Menu, 0.35f);
    quanti = std::max(1, std::min(9, quanti));
    float ang = std::atan2(verso.y - da.y, verso.x - da.x);
    for (int q = 0; q < quanti; q++) {
        float a = ang + (q - (quanti - 1) / 2.0f) * 0.25f;
        Proiettile p{ da, { std::cos(a) * vel, std::sin(a) * vel }, amico, 3.0f, amico ? Hex(0x9ff6ff) : Hex(0xff7a3a) };
        p.disegno = def;
        p.danno = def >= 0 ? std::max(1, lib.oggetti[def].valore) : 1;
        proiettili.push_back(p);
    }
}

void Gioco::ColpisciEntita(int i, int danno) {
    Entita& e = entita[i];
    if (!e.attivo || e.morte > 0 || e.lampeggio > 0) return;
    e.energia -= danno;
    e.lampeggio = 0.5f;
    ReazioneColpo(i);
    Evento("colpisce", "eroe", e.nome, i);
    if (i >= (int)entita.size()) return;
    Entita& e2 = entita[i];   // le regole possono aver creato entita' (e spostato il vettore)
    const PersonaggioDef& p = lib.personaggi[e2.def];
    auto it = p.suoni.find("colpito");
    if (it != p.suoni.end()) SuonaLibreria(it->second); else gAudio.Suona(Effetto::Colpo, 0.7f);
    Scuoti(0.15f);
    Fermo(Sens().fermoColpo * (e2.energia <= 0 ? 1.6f : 1.0f));
    // Contraccolpo: il colpito vola un po' indietro (lontano dall'eroe).
    if (Sens().contraccolpo > 0.01f) {
        float lato = e2.pos.x >= eroe.pos.x ? 1.0f : -1.0f;
        e2.urto.x = lato * 110 * Sens().contraccolpo;
    }
    if (e2.energia <= 0) {
        e2.morte = 0.01f;
        punteggio += (int)(p.comportamento.punti * e2.puntiMolt * puntiPartitaMolt);
        ImparaMorte(i);
        auto s = p.suoni.find("sconfitto");
        if (s != p.suoni.end()) SuonaLibreria(s->second); else gAudio.Suona(Effetto::Esplosione, 0.6f);
        Rectangle b = BoxEntita(e2);
        particelle.Esplosione({ b.x + b.width / 2, b.y + b.height / 2 }, Hex(0xffd23f));
        Evento("sconfitto", e2.nome, "", i);
    }
}

bool Gioco::ProiettileSuEntita(Proiettile& p) {
    for (size_t i = 0; i < entita.size(); i++) {
        Entita& e = entita[i];
        if (!e.attivo || !e.personaggio || e.morte > 0) continue;
        bool parla = lib.personaggi[e.def].comportamento.tipo == TipoComportamento::Parla;
        if (parla && !e.mente.attiva) continue;
        if (CheckCollisionPointRec(p.pos, BoxEntita(e))) {
            if (parla) {   // un abitante non si ferisce, ma se lo ricorda
                if (e.lampeggio <= 0) { e.lampeggio = 0.4f; ReazioneColpo((int)i); }
                p.vita = 0;
                return true;
            }
            causaColpo = 2;
            ColpisciEntita((int)i, p.danno);
            causaColpo = 0;
            p.vita = 0;
            return true;
        }
    }
    return false;
}

void Gioco::AggiornaEntita(float dt, const Comandi& c) {
    asseInput = c.asse;
    Rectangle box = eroe.Box();
    if (IsKeyPressed(KEY_F9)) mostraPensieri = !mostraPensieri;
    if (pieta > 0) pieta = std::max(0.0f, pieta - dt * 0.004f);
    // Il giocatore salta vicino alle creature: le specie che lo vedono se lo ricordano.
    bool aTerra = eroe.aTerra;
    if (eroeATerraPrima && !aTerra && eroe.vel.y < -60) {
        std::set<int> viste;
        for (auto& e : entita)
            if (e.attivo && e.personaggio && e.mente.attiva && !viste.count(e.def) && std::fabs(e.pos.x - eroe.pos.x) < 120) {
                viste.insert(e.def);
                const ProfiloComportamento& pr = profiliDef[e.def];
                if (pr.imparaSpecie) { Sapere& s = sapere[lib.personaggi[e.def].nome]; s.Impara(s.saltiEroe, 1, pr.apprendimento * 0.3f); }
            }
    }
    eroeATerraPrima = aTerra;
    // Oggetti con l'indole "ricarica": tornano dopo un po' (monete che ricrescono, molle riparate...).
    for (auto& e : entita) {
        if (e.attivo || e.personaggio || e.morte > 0 || e.tRicarica <= 0) continue;
        const IndoleOggetto& ind = lib.oggetti[e.def].indole;
        if (!ind.attiva || ind.ricarica <= 0) continue;
        e.tRicarica -= dt;
        if (e.tRicarica <= 0) {
            e.attivo = true; e.pos = e.origine; e.carica = 1; e.rotto = false; e.toccando = true;
            Rectangle b = BoxEntita(e);
            particelle.Scintille({ b.x + b.width / 2, b.y + b.height / 2 }, Hex(0xb8f0ff));
        }
    }
    // L'eroe della libreria spara il suo proiettile (X o Ctrl; dall'alto anche il tasto di salto).
    if (eroeDef >= 0 && !lib.personaggi[eroeDef].comportamento.proiettile.empty() && !vinto && !finito) {
        tSparo -= dt;
        bool fuoco = IsKeyPressed(KEY_X) || IsKeyPressed(KEY_LEFT_CONTROL) || (vistaAlto && c.saltoPremuto);
        if (gInput.Joypad() >= 0 && IsGamepadButtonPressed(gInput.Joypad(), GAMEPAD_BUTTON_RIGHT_FACE_LEFT)) fuoco = true;
        if (fuoco && tSparo <= 0) {
            tSparo = 0.25f; SparaDa(-1, "", 1);
            std::set<int> viste;   // le specie vicine imparano che il giocatore spara
            for (auto& e : entita)
                if (e.attivo && e.personaggio && e.mente.attiva && !viste.count(e.def) && std::fabs(e.pos.x - eroe.pos.x) < 200) {
                    viste.insert(e.def);
                    const ProfiloComportamento& pr = profiliDef[e.def];
                    if (pr.imparaSpecie) { Sapere& s = sapere[lib.personaggi[e.def].nome]; s.Impara(s.spariEroe, 1, pr.apprendimento * 0.3f); }
                }
        }
    }
    dialogo = -1;
    size_t n = entita.size();   // le regole possono crearne altre: si aggiornano dal prossimo fotogramma
    for (size_t i = 0; i < n && i < entita.size(); i++) {
        Entita& e = entita[i];
        if (!e.attivo) continue;
        e.t += dt; e.tAnim += dt;
        if (e.lampeggio > 0) e.lampeggio -= dt;
        if (e.spinta > 0) e.spinta -= dt;
        if (e.morte > 0) { e.morte += dt; if (e.morte > 0.5f) e.attivo = false; continue; }
        Vector2 primaPos = e.pos;
        if (e.personaggio) AggiornaPersonaggio(e, (int)i, dt, box);
        else AggiornaOggettoLib(entita[i], (int)i, dt, box);
        if (i >= entita.size()) break;
        Entita& f = entita[i];
        if (f.personaggio) AggiornaInterazioniEntita(f, primaPos, dt);
        else UrtoOggetto(f, dt);
        // eventi "tocca" e "vicino" (solo quando cominciano)
        Rectangle r = BoxEntita(f);
        bool tocca = f.attivo && Sovrappone(box, r);
        if (tocca && !f.toccando) { Evento("tocca", "eroe", f.nome, (int)i); Evento("tocca", f.nome, "eroe", (int)i); }
        if (i < entita.size()) entita[i].toccando = tocca;
        if (i >= entita.size()) break;
        float dx = entita[i].pos.x - eroe.pos.x, dy = entita[i].pos.y - eroe.pos.y;
        bool vicino = dx * dx + dy * dy < 48 * 48;
        if (vicino && !entita[i].vicino) Evento("vicino", "eroe", entita[i].nome, (int)i);
        if (i < entita.size()) entita[i].vicino = vicino;
    }
    // tocchi fra personaggi e oggetti (Frasi: "when Cassa touches Interruttore", "when an enemy touches Trappola")
    TocchiFraEntita();
    // energia sotto una soglia (regole "ha energia sotto")
    for (size_t r = 0; r < lib.regole.size(); r++) {
        const Regola& rg = lib.regole[r];
        if (!rg.attiva || rg.evento != "energia") continue;
        float soglia = (float)std::atof(rg.conChi.c_str());
        if (Uguale(rg.chi, "eroe")) {   // l'eroe: scatta quando scende sotto la soglia, di nuovo dopo essere risalito
            std::pair<int, int> k{ (int)r, -1 };
            if (energia > soglia) energiaNotificata.erase(k);
            else if (!energiaNotificata.count(k) && Condizione(rg)) { energiaNotificata.insert(k); EseguiRegola(rg, -1); }
            continue;
        }
        for (size_t i = 0; i < entita.size(); i++) {
            Entita& e = entita[i];
            if (!e.attivo || !e.personaggio || !Uguale(e.nome, rg.chi) || e.energia > soglia) continue;
            if (energiaNotificata.count({ (int)r, (int)i })) continue;
            if (!Condizione(rg)) continue;
            energiaNotificata.insert({ (int)r, (int)i });
            EseguiRegola(rg, (int)i);
        }
    }
    // la piattaforma porta con se' l'eroe
    if (appoggio >= 0 && appoggio < (int)entita.size()) {
        Entita& e = entita[appoggio];
        if (!e.personaggio && lib.oggetti[e.def].funzione == FunzioneOggetto::PiattaformaMobile) eroe.pos.x += e.vel.x * dt;
    }
}

void Gioco::AggiornaPersonaggio(Entita& e, int i, float dt, Rectangle eroeBox) {
    const Comportamento& c = lib.personaggi[e.def].comportamento;
    if (e.compForzato >= 0 && e.tComp > 0) {   // comportamento imposto da un effetto speciale (o da una regola)
        MovimentoClassico(e, i, dt, (TipoComportamento)e.compForzato);
        FinePersonaggio(e, i, dt, eroeBox);
        return;
    }
    if (e.mente.attiva && c.tipo != TipoComportamento::Giocatore) { AggiornaConMente(e, i, dt, eroeBox); return; }
    MovimentoClassico(e, i, dt, c.tipo);
    FinePersonaggio(e, i, dt, eroeBox);
}

// Il comportamento "classico" scelto nella sezione Personaggi. Con la mente accesa serve per pattugliare e per il boss.
void Gioco::MovimentoClassico(Entita& e, int i, float dt, TipoComportamento tipo) {
    const PersonaggioDef& p = lib.personaggi[e.def];
    const Comportamento& c = p.comportamento;
    Rectangle b0 = BoxEntita(e);
    float w = b0.width, h = b0.height;
    float v = c.velocita * e.velMolt * velocitaMolt;
    float dx = eroe.pos.x - e.pos.x, dy = (eroe.pos.y - 10) - (e.pos.y - h / 2);
    float dist = std::sqrt(dx * dx + dy * dy);
    bool gravita = c.gravita && Laterale();
    bool vede = dist < c.vista * vistaMolt;
    switch (tipo) {
        case TipoComportamento::Pattuglia: case TipoComportamento::Giocatore: {
            if (gravita) {
                int davanti = (int)std::floor((e.pos.x + e.dir * (w / 2 + 2)) / TILE);
                int sotto = (int)std::floor((e.pos.y + 2) / TILE);
                bool vuoto = e.aTerra && !livello.Solido(davanti, sotto) && !livello.Piattaforma(davanti, sotto);
                bool muro = livello.Solido(davanti, (int)std::floor((e.pos.y - 4) / TILE));
                if (vuoto || muro) e.dir = -e.dir;
                e.vel.x = e.dir * v;
                if (c.salto > 0 && e.aTerra) { e.timer -= dt; if (e.timer <= 0) { e.vel.y = -c.salto; e.timer = rng.Float(1.5f, 3); } }
            } else {
                int davanti = (int)std::floor((e.pos.x + e.dir * (w / 2 + 2)) / TILE);
                if (livello.Solido(davanti, (int)std::floor((e.pos.y - h / 2) / TILE)) || std::fabs(e.pos.x - e.origine.x) > 96) e.dir = e.pos.x < e.origine.x ? 1 : -1;
                e.vel = { e.dir * v, 0 };
            }
            break;
        }
        case TipoComportamento::Insegue: {
            if (vede) e.dir = dx > 0 ? 1 : -1;
            if (gravita) {
                e.vel.x = vede ? e.dir * v : e.dir * v * 0.3f;
                int davanti = (int)std::floor((e.pos.x + e.dir * (w / 2 + 2)) / TILE);
                bool muro = livello.Solido(davanti, (int)std::floor((e.pos.y - 4) / TILE));
                if (muro && e.aTerra) { if (c.salto > 0) e.vel.y = -c.salto; else if (!vede) e.dir = -e.dir; }
                if (vede && c.salto > 0 && e.aTerra && dy < -24) e.vel.y = -c.salto;
            } else if (vede && dist > 1) e.vel = { dx / dist * v, dy / dist * v };
            else e.vel = { 0, 0 };
            break;
        }
        case TipoComportamento::Vola: {
            if (e.mente.attiva) {
                // con la mente si vola verso il punto dell'onda, senza "teletrasporti" dopo un inseguimento
                Vector2 t = { e.origine.x + std::sin(e.t * 0.9f * std::max(5.0f, v) / 35) * 40, e.origine.y + std::sin(e.t * 2.3f) * 14 };
                float ddx = t.x - e.pos.x, ddy = t.y - e.pos.y, l = std::sqrt(ddx * ddx + ddy * ddy);
                float vv = std::max(30.0f, v * 1.5f);
                e.vel = l > 1 ? Vector2{ ddx / l * std::min(vv, l / std::max(dt, 0.001f)), ddy / l * std::min(vv, l / std::max(dt, 0.001f)) } : Vector2{ 0, 0 };
                if (std::fabs(e.vel.x) > 1) e.dir = e.vel.x > 0 ? 1 : -1;
                break;
            }
            e.pos.x = e.origine.x + std::sin(e.t * 0.9f * v / 35) * 40;
            e.pos.y = e.origine.y + std::sin(e.t * 2.3f) * 14;
            e.dir = std::cos(e.t * 0.9f * v / 35) > 0 ? 1 : -1;
            e.vel = { 0, 0 };
            break;
        }
        case TipoComportamento::Spara: {
            if (vede) e.dir = dx > 0 ? 1 : -1;
            e.vel.x = 0;
            if (v > 0 && !vede) { e.pos.x = e.origine.x + std::sin(e.t * 0.6f) * 24; }
            e.timer -= dt;
            if (vede && e.timer <= 0) { e.timer = c.attaccoOgni; SparaDa(i, "", 1); }
            break;
        }
        case TipoComportamento::Boss: {
            e.dir = dx > 0 ? 1 : -1;
            if (gravita) {
                e.vel.x = vede ? e.dir * v : 0;
            } else if (vede) {
                // vola sopra l'eroe, un po' di lato, ondeggiando
                float tx = eroe.pos.x - e.dir * 70, ty = eroe.pos.y - 70 + std::sin(e.t * 1.7f) * 20;
                float ddx = tx - e.pos.x, ddy = ty - e.pos.y;
                float l = std::sqrt(ddx * ddx + ddy * ddy);
                e.vel = l > 2 ? Vector2{ ddx / l * v, ddy / l * v } : Vector2{ 0, 0 };
            } else e.vel = { 0, 0 };
            e.timer -= dt;
            if (vede && e.timer <= 0) {
                // con la mente: piu' aggressivo = attacca piu' spesso; la pieta' lo rallenta
                float ogni = c.attaccoOgni;
                if (e.mente.attiva) ogni *= (1.25f - 0.5f * e.mente.car.aggressivita) * (1 + pieta);
                e.timer = ogni;
                SparaDa(i, "", e.energia * 2 < c.energia ? 3 : 1);
            }
            break;
        }
        case TipoComportamento::Parla: {
            e.vel.x = 0;
            e.dir = dx > 0 ? 1 : -1;
            if (dist < 36 && !FraseUmore(e.mente, profiliDef[e.def], c.dialogo).empty()) dialogo = i;
            break;
        }
        default: e.vel.x = 0; break;
    }
}

// Movimento con le collisioni e contatto con l'eroe (comune a tutti i personaggi).
void Gioco::FinePersonaggio(Entita& e, int i, float dt, Rectangle eroeBox) {
    const PersonaggioDef& p = lib.personaggi[e.def];
    const Comportamento& c = p.comportamento;
    Rectangle b0 = BoxEntita(e);
    float w = b0.width, h = b0.height;
    bool gravita = c.gravita && Laterale();
    bool volaClassico = c.tipo == TipoComportamento::Vola && !e.mente.attiva;
    if (gravita) {
        e.vel.y = std::min(e.vel.y + fisica.gravita * dt, 420.0f);
        MuoviConCollisioni(e.pos, e.vel, std::max(4.0f, w), std::max(4.0f, h), dt, e.aTerra, true);
        if (e.pos.y > livello.Altezza() * TILE + 60) e.attivo = false;
    } else if (!volaClassico) {
        float nx = e.pos.x + e.vel.x * dt, ny = e.pos.y + e.vel.y * dt;
        if (e.mente.attiva) {
            // chi pensa non attraversa i muri
            if (livello.Solido((int)std::floor(nx / TILE), (int)std::floor((e.pos.y - h / 2) / TILE))) { nx = e.pos.x; e.bloccato = true; }
            if (livello.Solido((int)std::floor(nx / TILE), (int)std::floor((ny - h / 2) / TILE))) { ny = e.pos.y; e.bloccato = true; }
        }
        e.pos.x = nx; e.pos.y = ny;
    }
    // fisica avanzata: i personaggi sbattono contro casse e massi, li spingono, ci salgono, ne vengono schiacciati
    if (fisicaPresente && !mondoFisico.corpi.empty()) {
        RettangoloControCorpi(e.pos, e.vel, std::max(4.0f, w), std::max(4.0f, h), e.aTerra, 40, i, dt);
        if (i >= (int)entita.size() || !entita[i].attivo) return;
    }
    if (std::fabs(e.vel.x) > 1 && c.tipo != TipoComportamento::Insegue && c.tipo != TipoComportamento::Boss) e.dir = e.vel.x > 0 ? 1 : -1;
    if (c.tipo == TipoComportamento::Parla) return;
    if (e.tContatto > 0) e.tContatto -= dt;
    bool amico = e.mente.attiva && e.mente.azione == AzioneMente::Amico;
    // contatto con l'eroe
    Rectangle r = BoxEntita(e);
    if (Sovrappone(eroeBox, r) && !vinto && !finito && !amico && e.tGelo <= 0) {
        bool dallAlto = Laterale() && c.calpestabile && eroe.vel.y > 40 && eroe.pos.y < r.y + r.height * 0.55f;
        if (dallAlto) {
            causaColpo = 1;
            ColpisciEntita(i, 1);
            causaColpo = 0;
            eroe.vel.y = -230;
        } else if (c.danno > 0) {
            bool primaFerito = eroe.lampeggio <= 0;
            Ferisci(eroe.pos.x < e.pos.x ? -150.0f : 150.0f);
            if (primaFerito && eroe.lampeggio > 0 && i < (int)entita.size() && entita[i].mente.attiva) {
                Entita& f = entita[i];
                f.mente.Ricorda(TipoRicordo::HaColpitoEroe, tempo, eroe.pos, 0.6f);
                f.mente.minaccia = std::max(0.0f, f.mente.minaccia - 0.1f);
                const ProfiloComportamento& pr = profiliDef[f.def];
                if (pr.imparaSpecie) { Sapere& s = sapere[p.nome]; s.Impara(s.colpiDati, 1, pr.apprendimento); }
            }
        }
    }
}

void Gioco::AggiornaOggettoLib(Entita& e, int i, float dt, Rectangle box) {
    const OggettoDef& d = lib.oggetti[e.def];
    bool fisico = OggettoFisico(e);
    if (d.gravita && Laterale() && d.funzione != FunzioneOggetto::PiattaformaMobile && !fisico) {
        Rectangle b = BoxEntita(e);
        e.vel.y = std::min(e.vel.y + fisica.gravita * dt, 420.0f);
        e.vel.x *= 1 - std::min(1.0f, dt * 8);
        MuoviConCollisioni(e.pos, e.vel, b.width, b.height, dt, e.aTerra, true);
    }
    Rectangle r = BoxEntita(e);
    bool tocca = Sovrappone(box, r);
    if (vinto || finito) return;
    if (d.indole.attiva) {
        AggiornaIndole(e, i, dt);
        if (e.rotto) return;   // rotto o addormentato: non fa niente finche' non torna
    }
    // Il tesoro della partita brilla.
    if (e.valoreMolt > 1 && GetRandomValue(0, 100) < 6) particelle.Scintille({ r.x + r.width / 2, r.y + r.height / 2 }, Hex(0xffe27a));
    switch (d.funzione) {
        case FunzioneOggetto::Raccogli: case FunzioneOggetto::Cura: case FunzioneOggetto::Chiave: {
            if (!tocca) break;
            e.attivo = false;
            if (d.indole.attiva && d.indole.ricarica > 0) e.tRicarica = d.indole.ricarica;
            if (d.funzione == FunzioneOggetto::Raccogli) {
                punteggio += (int)(d.valore * e.valoreMolt * puntiPartitaMolt);
                std::string v = Minuscolo(d.variabile);
                if (v == "monete" || (v.empty() && Minuscolo(d.nome).find("monet") != std::string::npos)) monete++;
                else if (v == "gemme") gemme++;
                else if (!v.empty()) variabili[d.variabile] += 1;
                if (!v.empty() && v == "monete") variabili["monete"] = (float)monete;
                particelle.Scintille({ r.x + r.width / 2, r.y + r.height / 2 }, Hex(0xffd23f));
            } else if (d.funzione == FunzioneOggetto::Cura) {
                energia = std::min(energiaMax, energia + std::max(1, d.valore));
                particelle.Scintille({ r.x + r.width / 2, r.y + r.height / 2 }, Hex(0xff5c8a));
            } else {
                inventario[d.nome]++;
                particelle.Scintille({ r.x + r.width / 2, r.y + r.height / 2 }, Hex(0xffe060));
            }
            if (!d.suono.empty() && lib.TrovaEffetto(d.suono)) SuonaLibreria(d.suono, 0.8f);
            else gAudio.Suona(d.funzione == FunzioneOggetto::Raccogli ? Effetto::Moneta : Effetto::Gemma, 0.8f);
            Evento("raccoglie", "eroe", d.nome, i);
            break;
        }
        case FunzioneOggetto::Porta: {
            if (!e.aperta) {
                Rectangle vicino = { r.x - 3, r.y - 3, r.width + 6, r.height + 6 };   // anche da sopra e da sotto (viste dall'alto)
                bool chiave = d.richiede.empty() || inventario[d.richiede] > 0;
                if (Sovrappone(box, vicino) && chiave) {
                    e.aperta = true; e.anim = "aperta"; e.tAnim = 0;
                    if (!d.richiede.empty() && inventario[d.richiede] > 0) inventario[d.richiede]--;
                    SuonaLibreria(d.suono);
                    if (d.suono.empty()) gAudio.Suona(Effetto::Forziere, 0.6f);
                } else if (Sovrappone(box, vicino) && !chiave && dialogo < 0 && tMessaggio <= 0) {
                    messaggio = "Serve: " + d.richiede; tMessaggio = 1.5f;
                }
            } else if (tocca && e.mappaPorta >= 0 && !portaBloccata) VaiAMappa(e.mappaPorta, e.destPorta);
            break;
        }
        case FunzioneOggetto::Molla: {
            if (tocca && eroe.vel.y > 0 && eroe.pos.y < r.y + r.height * 0.7f) {
                eroe.vel.y = -(d.valore > 100 ? (float)d.valore : fisica.molla) * e.forza;
                if (d.indole.attiva) {   // usura e adattamento della molla
                    e.usi++;
                    e.forza = Limita(1 + d.indole.adattamento * 0.08f * e.usi, 0.5f, 1.6f);
                    e.carica -= d.indole.usura;
                    if (e.carica <= 0.001f && d.indole.usura > 0) { e.rotto = true; e.tRicarica = d.indole.ricarica; }
                }
                saltoTagliato = true;
                eroe.CambiaStato(StatoEroe::Salto);
                e.anim = "scatta"; e.tAnim = 0;
                if (!d.suono.empty() && lib.TrovaEffetto(d.suono)) SuonaLibreria(d.suono); else gAudio.Suona(Effetto::Molla);
            }
            if (e.anim == "scatta" && e.tAnim > 0.4f) e.anim.clear();
            break;
        }
        case FunzioneOggetto::Cassa: {
            if (fisico) break;   // la cassa fisica la spinge la fisica avanzata
            // si spinge camminandoci contro
            Rectangle lato = { r.x - 2, r.y + 2, r.width + 4, r.height - 4 };
            if (Sovrappone(box, lato) && std::fabs(asseInput) > 0.2f) {
                int dir = asseInput > 0 ? 1 : -1;
                if ((dir > 0 && eroe.pos.x < e.pos.x) || (dir < 0 && eroe.pos.x > e.pos.x)) {
                    float nx = e.pos.x + dir * 40 * dt;
                    int tx = (int)std::floor((nx + dir * r.width / 2) / TILE);
                    if (!livello.Solido(tx, (int)std::floor((e.pos.y - 2) / TILE))) e.pos.x = nx;
                }
            }
            break;
        }
        case FunzioneOggetto::Interruttore: {
            if (tocca && !e.toccando) {
                if (d.indole.attiva && d.indole.usura > 0) {
                    e.carica -= d.indole.usura;
                    if (e.carica <= 0.001f) { e.rotto = true; e.tRicarica = d.indole.ricarica; }
                }
                e.acceso = !e.acceso;
                e.anim = e.acceso ? "accesa" : "spenta";
                SuonaLibreria(d.suono);
                if (d.suono.empty()) gAudio.Suona(Effetto::Menu);
                for (auto& p : entita)
                    if (!p.personaggio && lib.oggetti[p.def].funzione == FunzioneOggetto::Porta && Uguale(lib.oggetti[p.def].richiede, d.nome)) {
                        p.aperta = e.acceso; p.anim = e.acceso ? "aperta" : "chiusa"; p.tAnim = 0;
                    }
            }
            break;
        }
        case FunzioneOggetto::PiattaformaMobile: {
            float x0 = e.pos.x;
            float dist = std::max(8.0f, d.distanza);
            if (d.indole.attiva && appoggio == i) {   // si consuma (o accelera) mentre l'eroe ci sta sopra
                e.carica -= d.indole.usura * dt * 0.5f;
                e.forza = Limita(e.forza + d.indole.adattamento * dt * 0.05f, 0.4f, 2.0f);
                if (e.carica <= 0 && d.indole.usura > 0) { e.rotto = true; e.tRicarica = d.indole.ricarica; appoggio = -1; }
            }
            e.pos.x = e.origine.x + std::sin(e.t * std::max(0.1f, d.velocita) * e.forza / dist) * dist;
            e.vel.x = dt > 0 ? (e.pos.x - x0) / dt : 0;
            break;
        }
        case FunzioneOggetto::Pericolo:
            if (tocca && eroe.lampeggio <= 0) {
                Ferisci(eroe.pos.x < e.pos.x ? -150.0f : 150.0f);
                if (d.indole.attiva && d.indole.usura > 0) {   // un pericolo che si consuma colpendo
                    e.carica -= d.indole.usura;
                    if (e.carica <= 0.001f) { e.rotto = true; e.tRicarica = d.indole.ricarica; }
                }
            }
            break;
        case FunzioneOggetto::Controllo:
            // punto di controllo: da qui si riparte dopo una caduta o un colpo di troppo
            if (tocca && !e.acceso) {
                e.acceso = true; e.anim = "accesa"; e.tAnim = 0;
                checkpoint = { e.pos.x, e.pos.y };
                autosalvataggi++;   // un buon momento per il salvataggio automatico
                particelle.Scintille({ r.x + r.width / 2, r.y + r.height * 0.3f }, Hex(0x9ff6ff));
                if (!d.suono.empty() && lib.TrovaEffetto(d.suono)) SuonaLibreria(d.suono); else gAudio.Suona(Effetto::Gemma, 0.7f);
                Evento("tocca", "eroe", d.nome, i);
            }
            break;
        case FunzioneOggetto::Arrivo:
            if (tocca && UscitaAperta()) {
                vinto = true; tFine = 0;
                mappaDopoVittoria = e.mappaPorta;
                if (!d.suono.empty() && lib.TrovaEffetto(d.suono)) SuonaLibreria(d.suono); else gAudio.Suona(Effetto::Vittoria);
            }
            break;
        default: break;
    }
}

// --- Regole --------------------------------------------------------------------------------

float Gioco::Valore(const std::string& v) const {
    std::string s = Minuscolo(v);
    if (s == "punti" || s == "punteggio") return (float)punteggio;
    if (s == "monete") return (float)monete;
    if (s == "gemme") return (float)gemme;
    if (s == "cuori" || s == "energia") return (float)energia;
    if (s == "vite") return (float)vite;
    if (s == "tempo") return tempo;
    auto it = variabili.find(v);
    if (it != variabili.end()) return it->second;
    for (auto& x : inventario) if (Uguale(x.first, v)) return (float)x.second;
    return 0;
}

void Gioco::ImpostaValore(const std::string& v, float x) {
    std::string s = Minuscolo(v);
    if (s == "punti" || s == "punteggio") punteggio = (int)x;
    else if (s == "monete") monete = (int)x;
    else if (s == "gemme") gemme = (int)x;
    else if (s == "cuori" || s == "energia") energia = (int)Limita(x, 0, (float)energiaMax);
    else if (s == "vite") vite = (int)x;
    else variabili[v] = x;
}

bool Gioco::Condizione(const Regola& r) const {
    if (r.variabile.empty()) return true;
    float a = Valore(r.variabile), b = r.valore;
    if (r.confronto == ">") return a > b;
    if (r.confronto == "<") return a < b;
    if (r.confronto == "<=") return a <= b;
    if (r.confronto == "==") return std::fabs(a - b) < 0.001f;
    if (r.confronto == "!=") return std::fabs(a - b) >= 0.001f;
    return a >= b;
}

void Gioco::Evento(const std::string& tipo, const std::string& chi, const std::string& conChi, int ent) {
    if (!conLibreria) return;
    // Regole che scatenano eventi che scatenano regole...: al massimo 8 livelli (niente loop infiniti).
    if (profonditaEventi >= 8) return;
    struct Guardia { int& p; Guardia(int& x) : p(x) { p++; } ~Guardia() { p--; } } guardia(profonditaEventi);
    for (size_t k = 0; k < lib.regole.size(); k++) {
        const Regola& r = lib.regole[k];
        if (!r.attiva || r.evento != tipo) continue;
        bool chiOk = Uguale(r.chi, chi) || r.chi == "*" || Uguale(r.chi, "qualsiasi");
        if (!chiOk && ent >= 0 && ent < (int)entita.size() && (r.chi == "nemici" || r.chi == "personaggi")) chiOk = GruppoFx(r.chi, ent);
        bool conOk = r.conChi.empty() || Uguale(r.conChi, conChi) || r.conChi == "*";
        if (!conOk && (r.conChi == "nemici" || r.conChi == "personaggi")) {   // "touches an enemy"
            int altro = Uguale(chi, "eroe") ? ent : entAltro;
            conOk = altro >= 0 && altro < (int)entita.size() && GruppoFx(r.conChi, altro);
        }
        if (tipo == "inizio" && !r.conChi.empty() && !Uguale(r.conChi, conChi)) conOk = false;
        if (!chiOk || !conOk || !Condizione(r)) continue;
        Regola copia = r;   // l'azione puo' cambiare la mappa o le entita'
        EseguiRegola(copia, ent);
        if (mappaVerso >= 0) return;
    }
}

void Gioco::AggiornaRegole(float dt) {
    if (timerRegole.size() != lib.regole.size()) { timerRegole.assign(lib.regole.size(), 0.0f); condizioniRegole.assign(lib.regole.size(), false); }
    if (tMessaggio > 0) tMessaggio -= dt;
    for (size_t k = 0; k < lib.regole.size() && mappaVerso < 0; k++) {
        Regola r = lib.regole[k];
        if (!r.attiva) continue;
        if (r.evento == "ogni") {
            float periodo = std::max(0.1f, (float)std::atof(r.conChi.c_str()));
            if (r.conChi.empty()) periodo = 1;
            timerRegole[k] += dt;
            if (timerRegole[k] >= periodo) { timerRegole[k] = 0; if (Condizione(r)) EseguiRegola(r, -1); }
        } else if (r.evento == "tasto") {
            int t = TastoDaNome(r.conChi);
            if (t && IsKeyPressed(t) && Condizione(r)) EseguiRegola(r, -1);
        } else if (r.evento == "clic") {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && Condizione(r)) EseguiRegola(r, -1);
        } else if (r.evento == "joypad") {
            int j = gInput.Joypad();
            if (j >= 0 && IsGamepadButtonPressed(j, std::atoi(r.conChi.c_str())) && Condizione(r)) EseguiRegola(r, -1);
        } else if (r.evento == "variabile") {
            bool ora = !r.variabile.empty() && Condizione(r);
            if (ora && !condizioniRegole[k]) EseguiRegola(r, -1);
            condizioniRegole[k] = ora;
        }
    }
}

void Gioco::EseguiRegola(const Regola& r, int ent) {
    // A chi si applicano le azioni sui personaggi: quello dell'evento, oppure tutti quelli che si chiamano come 'chi'.
    std::vector<int> base;
    if (ent >= 0 && ent < (int)entita.size()) base.push_back(ent);
    else if (r.chi == "nemici" || r.chi == "personaggi")
        for (size_t i = 0; i < entita.size(); i++) { if (entita[i].attivo && GruppoFx(r.chi, (int)i)) base.push_back((int)i); }
    else if (!Uguale(r.chi, "eroe") && !Uguale(r.chi, "gioco") && r.chi != "effetto")
        for (size_t i = 0; i < entita.size(); i++) if (entita[i].attivo && Uguale(entita[i].nome, r.chi)) base.push_back((int)i);
    // le azioni nuove (spingi, rallenta, congela...) vanno all'eroe solo se la regola parla dell'eroe o dell'effetto
    bool eroeBase = base.empty() && (Uguale(r.chi, "eroe") || Uguale(r.chi, "gioco") || r.chi == "effetto" || r.chi == "*");
    for (const AzioneRegola& a : r.azioni) {
        const std::string& t = a.tipo;
        // "a chi" dell'azione (Frasi: push hero, remove Cassa, color other red...): altrimenti chi ha fatto scattare la regola
        bool eroeBersaglio = eroeBase;
        std::vector<int> bersagli = a.bersaglio.empty() ? base : BersagliAzione(a, base, ent, eroeBersaglio);
        if (t == "spingi_fx" || t == "frena" || t == "congela" || t == "scappa" || t == "comportamento" || t == "brucia" ||
            t == "scioglie" || t == "musica_prima" || t == "smorza_musica") {
            AzioneFx(a, r.conChi, bersagli, eroeBersaglio);
            continue;
        }
        if (t == "fisica_spingi" || t == "fisica_esplosione" || t == "fisica_gravita" || t == "fisica_rompi") { AzioneFisica(a, bersagli); continue; }
        if (t == "suona") SuonaLibreria(a.testo);
        else if (t == "musica") { if (const Brano* b = lib.TrovaBrano(a.testo)) { gAudio.SuonaBrano(*b); musica = -1; } }
        else if (t == "ferma_musica") { Brano silenzio; silenzio.nome = "(silenzio)"; silenzio.battute = 1; gAudio.SuonaBrano(silenzio); musica = -1; }
        else if (t == "messaggio") { messaggio = a.testo; tMessaggio = 3.5f; }
        else if (t == "aumenta") ImpostaValore(a.testo, Valore(a.testo) + (a.numero == 0 ? 1 : a.numero));
        else if (t == "imposta") ImpostaValore(a.testo, a.numero);
        else if (t == "punti") punteggio += (int)a.numero;
        else if (t == "cuori") {
            if (a.numero >= 0) energia = std::min(energiaMax, energia + std::max(1, (int)a.numero));
            else { int n = (int)-a.numero; energia -= n - 1; eroe.lampeggio = 0; Ferisci(0); }
        } else if (t == "energia") {
            for (int b : bersagli) {
                entita[b].energia += (int)a.numero;
                if (entita[b].energia <= 0 && entita[b].morte <= 0) { entita[b].energia = 1; entita[b].lampeggio = 0; ColpisciEntita(b, 1); }
            }
        } else if (t == "vai_mappa") {
            for (size_t m = 0; m < mondo.mappe.size(); m++) if (Uguale(mondo.mappe[m].nome, a.testo)) { VaiAMappa((int)m, { -1, -1 }); return; }
        } else if (t == "crea") {
            Vector2 dove = { eroe.pos.x + eroe.dir * 40, eroe.pos.y - 30 };
            if (!bersagli.empty()) { Entita& b = entita[bersagli[0]]; dove = { b.pos.x + rng.Float(-20, 20), b.pos.y - 8 }; }
            int n = std::max(1, (int)a.numero);
            for (int k = 0; k < n && k < 20; k++) CreaEntita(a.testo, { dove.x + k * 14.0f, dove.y });
            base.clear();
            if (ent >= 0 && ent < (int)entita.size()) base.push_back(ent);
        } else if (t == "togli") {
            for (int b : bersagli) {
                Rectangle bx = BoxEntita(entita[b]);
                particelle.Esplosione({ bx.x + bx.width / 2, bx.y + bx.height / 2 }, Hex(0xd0e8ff));
                entita[b].attivo = false;
            }
        } else if (t == "anima") { for (int b : bersagli) { entita[b].anim = a.testo; entita[b].tAnim = 0; } }
        else if (t == "velocita") { for (int b : bersagli) entita[b].velMolt = a.numero > 0 ? a.numero : 1; }
        else if (t == "salta") {
            if (bersagli.empty() && (Uguale(r.chi, "eroe") || (eroeBersaglio && !a.bersaglio.empty()))) eroe.vel.y = -(a.numero > 0 ? a.numero : fisica.salto);
            for (int b : bersagli) entita[b].vel.y = -(a.numero > 0 ? a.numero : 250.0f);
        } else if (t == "spara") {
            if (bersagli.empty()) SparaDa(-1, a.testo, std::max(1, (int)a.numero));
            for (int b : bersagli) SparaDa(b, a.testo, std::max(1, (int)a.numero));
        } else if (t == "colore") {
            Color c = WHITE;
            if (TestoInColore(a.testo, c)) for (int b : bersagli) entita[b].tinta = c;
        } else if (t == "apri") {
            for (auto& p : entita)
                if (!p.personaggio && lib.oggetti[p.def].funzione == FunzioneOggetto::Porta &&
                    (a.testo.empty() || Uguale(p.nome, a.testo) || Uguale(lib.oggetti[p.def].richiede, a.testo))) { p.aperta = true; p.anim = "aperta"; p.tAnim = 0; }
        } else if (t == "scuoti") Scuoti(a.numero > 0 ? a.numero : 0.4f);
        else if (t == "effetto") {
            const auto& nomi = NomiEffettoSpeciale();
            int tipo = 0;
            for (size_t k = 0; k < nomi.size(); k++) if (Uguale(nomi[k], a.testo)) tipo = (int)k;
            static const unsigned int colori[] = { 0xffd23f, 0xff8a3c, 0xff6a2c, 0xa8a4a0, 0xfff07a, 0xff5c8a, 0xb28cff,
                                                   0xffd23f, 0x9ad8ff, 0xc8b090, 0xcfe8ff, 0x7af0ff, 0xfff3b0, 0xffd23f };
            Color col = Hex(colori[tipo % 14]);
            float k = a.numero > 0 ? a.numero : 1;
            std::vector<Vector2> dove;
            for (int b : bersagli) { Rectangle bx = BoxEntita(entita[b]); dove.push_back({ bx.x + bx.width / 2, bx.y + bx.height / 2 }); }
            if (dove.empty()) dove.push_back({ eroe.pos.x, eroe.pos.y - 14 });
            for (Vector2 p : dove) {
                particelle.Effetto(tipo, p, col, k);
                if (tipo == 1 || tipo == 2 || tipo == 7 || tipo == 10 || tipo == 11 || tipo == 12)   // queste fanno anche luce
                    lampiLuce.push_back({ p, (tipo == 2 ? 220.0f : 120.0f) * std::sqrt(k), 0.5f, 0.5f, col });
            }
            if (tipo == 2) { Scuoti(0.5f); tLampo = durataLampo = 0.18f; coloreLampo = Hex(0xfff0c0); }
            if (tipo == 10) { tLampo = durataLampo = 0.12f; coloreLampo = Hex(0xe8f4ff); }
        } else if (t == "fx") {
            std::vector<Vector2> dove;
            for (int b : bersagli) { Rectangle bx = BoxEntita(entita[b]); dove.push_back({ bx.x + bx.width / 2, bx.y + bx.height }); }
            if (dove.empty()) dove.push_back(eroe.pos);
            for (Vector2 p : dove) AvviaEffetto(a.testo, p, a.numero);
        } else if (t == "fx_accendi" || t == "fx_spegni") {
            fx.Accendi(a.testo.empty() ? "tutti" : a.testo, t == "fx_accendi");
        } else if (t == "lampo") {
            Color c = WHITE; TestoInColore(a.testo, c);
            coloreLampo = c; durataLampo = tLampo = a.numero > 0 ? a.numero : 0.3f;
        } else if (t == "luce") {
            static const char* nomi[] = { "rossa", "verde", "blu", "gialla", "bianca", "viola", "azzurra" };
            static const unsigned int colori[] = { 0xff4a3a, 0x5cff7a, 0x4a7aff, 0xffd84a, 0xffffff, 0xc07aff, 0x6ae8ff };
            int stato = Uguale(a.testo, "spegni") ? 0 : 1;
            Color col{ 0, 0, 0, 0 };
            for (int k = 0; k < 7; k++) if (Uguale(a.testo, nomi[k])) col = Hex(colori[k]);
            if (bersagli.empty() && (a.bersaglio.empty() || eroeBersaglio)) { luceEroe = stato; if (col.a) luceEroeColore = col; if (a.numero > 0) luceEroeRaggio = a.numero; }
            for (int b : bersagli) { entita[b].luceStato = stato; if (col.a) entita[b].luceColore = col; if (a.numero > 0) entita[b].luceRaggio = a.numero; }
        } else if (t == "buio") buioObiettivo = Limita(a.numero, 0, 1);
        else if (t == "rallenta") rallenta = a.numero > 0 ? a.numero : 2;
        else if (t == "spingi") {
            float verso = (!bersagli.empty() && entita[bersagli[0]].pos.x > eroe.pos.x) ? -1.0f : 1.0f;
            eroe.vel.x = verso * (a.numero > 0 ? a.numero : 200);
            if (Laterale()) eroe.vel.y = -150;
        } else if (t == "fiducia" || t == "minaccia") {
            for (int b : bersagli) {
                Mente& m = entita[b].mente;
                if (!m.attiva) continue;
                if (t == "fiducia") { m.fiducia = Limita(m.fiducia + a.numero, -1, 1); if (a.numero > 0) m.Ricorda(TipoRicordo::Aiutato, tempo, eroe.pos, a.numero); }
                else m.minaccia = Limita(m.minaccia + a.numero, 0, 1);
            }
        } else if (t == "vittoria") { if (!vinto) { vinto = true; tFine = 0; gAudio.Suona(Effetto::Vittoria); } }
        else if (t == "game_over") { if (!finito) { finito = true; tFine = 0; gAudio.Suona(Effetto::Esplosione); } }
    }
}

// --- Interazioni degli effetti speciali (sezione Effetti speciali > Interazioni) ---------------------------

bool Gioco::GruppoFx(const std::string& gruppo, int i) const {
    if (i < 0 || i >= (int)entita.size()) return false;
    const Entita& e = entita[i];
    if (!e.personaggio) return false;
    if (gruppo == "personaggi") return true;
    const Comportamento& c = lib.personaggi[e.def].comportamento;
    bool amico = e.mente.attiva && e.mente.azione == AzioneMente::Amico;
    return c.danno > 0 && c.tipo != TipoComportamento::Parla && c.tipo != TipoComportamento::Giocatore && !amico;
}

void Gioco::EventoFx(const std::string& tipo, const std::string& effetto) {
    if (!conLibreria || profonditaEventi >= 8) return;
    struct Guardia { int& p; Guardia(int& x) : p(x) { p++; } ~Guardia() { p--; } } guardia(profonditaEventi);
    for (size_t k = 0; k < lib.regole.size(); k++) {
        if (k >= lib.regole.size()) break;
        const Regola& r = lib.regole[k];
        if (!r.attiva || r.evento != tipo || !Uguale(r.conChi, effetto) || !Condizione(r)) continue;
        Regola copia = r;
        if (r.chi == "nemici" || r.chi == "personaggi" || (!Uguale(r.chi, "eroe") && !Uguale(r.chi, "gioco") && r.chi != "effetto" && r.chi != "*")) {
            // tocca a tutti quelli del gruppo (o con quel nome) che sono nella mappa
            std::vector<int> chi;
            for (size_t i = 0; i < entita.size(); i++)
                if (entita[i].attivo && (r.chi == "nemici" || r.chi == "personaggi" ? GruppoFx(r.chi, (int)i) : Uguale(entita[i].nome, r.chi))) chi.push_back((int)i);
            for (int i : chi) { EseguiRegola(copia, i); if (mappaVerso >= 0) return; }
        } else EseguiRegola(copia, -1);
        if (mappaVerso >= 0) return;
    }
}

// --- Frasi: a chi va l'azione, tocchi fra entita', spinte agli oggetti -------------------------------------

std::vector<int> Gioco::BersagliAzione(const AzioneRegola& a, const std::vector<int>& base, int ent, bool& eroeB) const {
    std::vector<int> v;
    eroeB = false;
    const std::string& b = a.bersaglio;
    if (b == "eroe") { eroeB = true; return v; }
    if (b == "altro") {
        // l'altro del tocco: con l'eroe che tocca qualcosa e' quella cosa, fra due entita' e' la seconda
        if (entAltro >= 0 && entAltro < (int)entita.size()) v.push_back(entAltro);
        else if (ent >= 0 && !base.empty() && base[0] != ent) v.push_back(ent);
        else eroeB = true;
        return v;
    }
    for (size_t i = 0; i < entita.size(); i++) {
        if (!entita[i].attivo) continue;
        if (b == "nemici" || b == "personaggi" ? GruppoFx(b, (int)i) : Uguale(entita[i].nome, b)) v.push_back((int)i);
    }
    return v;
}

void Gioco::UrtoOggetto(Entita& e, float dt) {
    // un oggetto spinto da una regola ("push Masso right") scivola finche' non trova un muro
    if (std::fabs(e.urto.x) <= 2) { e.urto.x = 0; return; }
    const OggettoDef& d = lib.oggetti[e.def];
    if (d.funzione == FunzioneOggetto::PiattaformaMobile) { e.urto.x = 0; return; }
    float nx = e.pos.x + e.urto.x * dt;
    Rectangle bx = BoxEntita(e);
    float lato = e.urto.x > 0 ? 1.0f : -1.0f;
    if (!livello.Solido((int)std::floor((nx + lato * bx.width / 2) / TILE), (int)std::floor((e.pos.y - 4) / TILE))) { e.pos.x = nx; e.origine.x += e.urto.x * dt; }
    else e.urto.x = 0;
    e.urto.x *= std::exp(-3.5f * dt);
}

void Gioco::TocchiFraEntita() {
    // Si controllano solo le entita' che compaiono in una regola "tocca" senza l'eroe (cosi' resta leggero).
    std::set<std::string> nomi;
    bool gruppi = false, tutti = false;
    for (const Regola& r : lib.regole) {
        if (!r.attiva || r.evento != "tocca" || Uguale(r.chi, "eroe") || Uguale(r.chi, "gioco") || Uguale(r.conChi, "eroe")) continue;
        for (const std::string* x : { &r.chi, &r.conChi }) {
            if (*x == "nemici" || *x == "personaggi") gruppi = true;
            else if (x->empty() || *x == "*" || Uguale(*x, "qualsiasi")) tutti = true;
            else nomi.insert(Minuscolo(*x));
        }
    }
    if (nomi.empty() && !gruppi) { tocchiEntita.clear(); return; }
    std::vector<int> c;
    for (size_t i = 0; i < entita.size(); i++) {
        const Entita& e = entita[i];
        if (!e.attivo || e.morte > 0) continue;
        if (tutti || nomi.count(Minuscolo(e.nome)) || (gruppi && e.personaggio)) c.push_back((int)i);
    }
    std::set<std::pair<int, int>> ora;
    std::vector<std::pair<int, int>> nuovi;
    for (size_t x = 0; x < c.size(); x++) {
        Rectangle a = BoxEntita(entita[c[x]]);
        a = { a.x - 1, a.y - 1, a.width + 2, a.height + 2 };   // anche appoggiati uno accanto all'altro
        for (size_t y = x + 1; y < c.size(); y++) {
            if (!Sovrappone(a, BoxEntita(entita[c[y]]))) continue;
            std::pair<int, int> k{ c[x], c[y] };
            ora.insert(k);
            if (!tocchiEntita.count(k)) nuovi.push_back(k);
        }
    }
    tocchiEntita = ora;
    if (tocchiRifare) { tocchiRifare = false; return; }
    int prima = entAltro;
    for (auto& k : nuovi) {
        if (mappaVerso >= 0) break;
        if (k.first >= (int)entita.size() || k.second >= (int)entita.size()) break;
        std::string na = entita[k.first].nome, nb = entita[k.second].nome;
        entAltro = k.second; Evento("tocca", na, nb, k.first);
        if (mappaVerso >= 0 || k.first >= (int)entita.size() || k.second >= (int)entita.size()) break;
        entAltro = k.first; Evento("tocca", nb, na, k.second);
    }
    entAltro = prima;
}

void Gioco::AzioneFx(const AzioneRegola& a, const std::string& effetto, const std::vector<int>& bersagli, bool eroeBersaglio) {
    const std::string& t = a.tipo;
    auto z = zoneFx.find(effetto);
    bool conZona = z != zoneFx.end();
    Vector2 centro = conZona ? Vector2{ z->second.x + z->second.width / 2, z->second.y + z->second.height / 2 } : eroe.pos;
    if (t == "spingi_fx") {
        float F = a.numero > 0 ? a.numero : 220;
        auto Verso = [&](Vector2 p) -> Vector2 {
            if (a.testo == "destra") return { 1, 0 };
            if (a.testo == "sinistra") return { -1, 0 };
            if (a.testo == "su") return { 0, -1 };
            if (a.testo == "giu'" || a.testo == "giu") return { 0, 1 };
            float dx = p.x - centro.x;   // "via": lontano dal centro dell'effetto
            return { dx >= 0 ? 1.0f : -1.0f, 0 };
        };
        if (eroeBersaglio) {
            Vector2 d = Verso(eroe.pos);
            if (d.x != 0) eroe.vel.x = d.x * F;
            if (d.y != 0) eroe.vel.y = d.y * F;
            else if (Laterale()) eroe.vel.y = std::min(eroe.vel.y, -F * 0.45f);
            else eroe.pos.x += d.x * 6;
        }
        for (int b : bersagli) {
            Entita& e = entita[b];
            Vector2 d = Verso(e.pos);
            e.urto = { d.x * F, 0 };
            if (d.y != 0) e.vel.y = d.y * F; else if (Laterale() && e.aTerra) e.vel.y = -F * 0.4f;
        }
    } else if (t == "frena" || t == "congela") {
        float sec = a.numero > 0 ? a.numero : (t == "frena" ? 2.0f : 1.5f);
        if (eroeBersaglio) {
            if (t == "frena") eroeFreno = std::max(eroeFreno, sec);
            else if (eroePausaGelo <= 0) { eroeGelo = std::max(eroeGelo, sec); eroePausaGelo = eroeGelo + 1.5f; }
        }
        for (int b : bersagli) {
            Entita& e = entita[b];
            if (t == "frena") e.tFreno = std::max(e.tFreno, sec);
            else if (e.tPausaGelo <= 0) {
                e.tPausaGelo = std::max(e.tGelo, sec) + 1.5f;
                if (e.tGelo <= 0) { Rectangle bx = BoxEntita(e); particelle.Emetti({ bx.x + bx.width / 2, bx.y + bx.height / 2 }, 10, Hex(0xbfeaff), 50, 0.6f, 0, 2, true); }
                e.tGelo = std::max(e.tGelo, sec);
            }
        }
    } else if (t == "scappa") {
        float sec = a.numero > 0 ? a.numero : 3;
        for (int b : bersagli) { entita[b].tScappa = std::max(entita[b].tScappa, sec); entita[b].scappaDa = conZona ? centro : eroe.pos; }
    } else if (t == "comportamento") {
        int c = ComportamentoFxDaTesto(a.testo);
        float sec = a.numero > 0 ? a.numero : 1e9f;   // 0 = da ora in poi
        for (int b : bersagli) {
            Entita& e = entita[b];
            if (c == -2) { e.compForzato = -2; e.tComp = 0; e.tScappa = 0; }
            else if (c == -1) { e.tScappa = sec; e.scappaDa = conZona ? centro : eroe.pos; }
            else { e.compForzato = c; e.tComp = sec; e.tScappa = 0; }
        }
    } else if (t == "brucia" || t == "scioglie") {
        if (!conZona) return;
        Rectangle zz = { z->second.x - 2, z->second.y - 2, z->second.width + 4, z->second.height + 4 };
        int x0 = (int)std::floor(zz.x / TILE), x1 = (int)std::floor((zz.x + zz.width) / TILE);
        int y0 = (int)std::floor(zz.y / TILE), y1 = (int)std::floor((zz.y + zz.height) / TILE);
        std::vector<std::pair<int, int>> celle;
        for (int y = std::max(0, y0); y <= y1 && y < livello.Altezza(); y++)
            for (int x = std::max(0, x0); x <= x1 && x < livello.Larghezza(); x++)
                if (livello.Solido(x, y) || livello.Piattaforma(x, y)) celle.push_back({ x, y });
        int n = std::max(1, (int)a.numero);
        for (int k = 0; k < n && !celle.empty(); k++) {
            int j = rng.Intero(0, (int)celle.size() - 1);
            auto c = celle[j]; celle.erase(celle.begin() + j);
            livello.ImpostaCella(c.first, c.second, ' ');
            Vector2 p = { (c.first + 0.5f) * TILE, (c.second + 0.5f) * TILE };
            if (t == "brucia") { particelle.Emetti(p, 12, Hex(0xff8a3c), 60, 0.7f, -60, 2.5f, true); particelle.Emetti(p, 8, Hex(0x5a5a60), 30, 1.2f, -40, 3); }
            else particelle.Emetti(p, 14, Hex(0x8fd8ff), 50, 0.8f, 160, 2, true);
        }
    } else if (t == "musica_prima") {
        gAudio.smorzaMusica = 1;
        if (const Brano* b = branoMappa.empty() ? nullptr : lib.TrovaBrano(branoMappa)) { gAudio.SuonaBrano(*b); musica = -1; }
        else musica = musicaMappa;
    } else if (t == "smorza_musica") gAudio.smorzaMusica = Limita(a.numero, 0, 1);
}

void Gioco::AggiornaInterazioniEntita(Entita& e, Vector2 prima, float dt) {
    if (e.tComp > 0) { e.tComp -= dt; if (e.tComp <= 0) e.compForzato = -2; }
    if (e.tPausaGelo > 0) e.tPausaGelo -= dt;
    if (e.tScappa > 0) {
        e.tScappa -= dt;
        float d = e.pos.x < e.scappaDa.x ? -1.0f : 1.0f;
        float v = std::max(70.0f, lib.personaggi[e.def].comportamento.velocita * 1.8f);
        float nx = prima.x + d * v * dt;
        Rectangle b = BoxEntita(e);
        if (!livello.Solido((int)std::floor((nx + d * b.width / 2) / TILE), (int)std::floor((e.pos.y - 4) / TILE))) e.pos.x = nx;
        else if (Laterale() && e.aTerra) e.vel.y = -220;
        e.dir = (int)d;
    }
    if (e.tFreno > 0) { e.tFreno -= dt; e.pos.x = prima.x + (e.pos.x - prima.x) * 0.35f; if (!Laterale()) e.pos.y = prima.y + (e.pos.y - prima.y) * 0.35f; }
    if (e.tGelo > 0) { e.tGelo -= dt; e.pos.x = prima.x; e.vel.x = 0; if (!Laterale() || !lib.personaggi[e.def].comportamento.gravita) { e.pos.y = prima.y; e.vel.y = 0; } }
    if (std::fabs(e.urto.x) > 2) {
        float nx = e.pos.x + e.urto.x * dt;
        Rectangle b = BoxEntita(e);
        float lato = e.urto.x > 0 ? 1.0f : -1.0f;
        if (!livello.Solido((int)std::floor((nx + lato * b.width / 2) / TILE), (int)std::floor((e.pos.y - 4) / TILE))) e.pos.x = nx;
        else e.urto.x = 0;
        e.urto.x *= std::exp(-3.5f * dt);
    } else e.urto.x = 0;
}

// --- Disegno -----------------------------------------------------------------------------

void Gioco::DisegnaEntita(float cx, float cy, bool decorazioni) const {
    for (const Entita& e : entita) {
        if (!e.attivo) continue;
        bool deco = !e.personaggio && lib.oggetti[e.def].funzione == FunzioneOggetto::Decorazione;
        if (deco != decorazioni) continue;
        const Disegno* d = DisegnoEntita(e);
        if (!d) continue;
        float x = e.pos.x - cx, y = e.pos.y - cy;
        if (x < -120 || x > VW + 120 || y < -120 || y > VH + 160) continue;
        // animazione: quella chiesta da una regola, altrimenti secondo lo stato
        int anim = e.anim.empty() ? -1 : d->TrovaAnimazione(e.anim);
        if (anim < 0) {
            if (e.personaggio) {
                if (e.lampeggio > 0.25f) anim = d->TrovaAnimazione("colpito");
                if (anim < 0 && e.spinta > 0) anim = d->TrovaAnimazione("attacco");
                if (anim < 0 && (std::fabs(e.vel.x) > 1 || std::fabs(e.vel.y) > 1)) anim = d->TrovaAnimazione("corsa");
                if (anim < 0) anim = d->TrovaAnimazione("fermo");
            } else {
                const OggettoDef& o = lib.oggetti[e.def];
                if (o.funzione == FunzioneOggetto::Porta) anim = d->TrovaAnimazione(e.aperta ? "aperta" : "chiusa");
            }
            if (anim < 0) anim = 0;
        }
        float tt = e.anim.empty() && anim >= 0 ? (e.lampeggio > 0.25f || e.spinta > 0 ? e.tAnim : e.t) : e.tAnim;
        Color tinta = e.tinta;
        if (e.lampeggio > 0 && std::fmod(e.lampeggio, 0.12f) < 0.06f) tinta = Mescola(tinta, Hex(0xff6060), 0.7f);
        float scala = 1;
        if (e.tGelo > 0) tinta = Mescola(tinta, Hex(0x9fe0ff), 0.65f);   // congelato da un effetto
        if (e.morte > 0) { tinta = ConAlfa(tinta, 1 - e.morte * 2); scala = 1 + e.morte; }
        if (e.rotto) tinta = ConAlfa(Mescola(tinta, Hex(0x606070), 0.6f), 0.45f);
        else if (!e.personaggio && lib.oggetti[e.def].indole.attiva && e.carica < 0.999f) tinta = Mescola(tinta, Hex(0x8a6a50), (1 - e.carica) * 0.5f);
        if (e.personaggio && lib.personaggi[e.def].comportamento.gravita && Laterale())
            DrawEllipse((int)x, (int)y, BoxEntita(e).width * 0.5f, 1.5f, Hex(0x000000, 60));
        bool fisico = e.corpo >= 0 && OggettoFisico(e);
        bool galleggia = !e.personaggio && !fisico && (lib.oggetti[e.def].funzione == FunzioneOggetto::Raccogli || lib.oggetti[e.def].funzione == FunzioneOggetto::Cura ||
                                            lib.oggetti[e.def].funzione == FunzioneOggetto::Chiave) && !lib.oggetti[e.def].gravita;
        if (galleggia) y += std::sin(e.t * 3 + e.origine.x) * 1.5f;
        // Sensazioni: il colpito si schiaccia e diventa bianco per un attimo.
        const Sensazioni& sn = Sens();
        bool appenaColpito = e.personaggio && e.morte <= 0 && e.lampeggio > 0.3f && e.lampeggio <= 0.5f;
        float k = appenaColpito && sn.nemiciElastici ? (e.lampeggio - 0.3f) / 0.2f * sn.schiaccia : 0;
        if (k > 0.01f) {
            rlDrawRenderBatchActive(); rlPushMatrix();
            rlTranslatef(x, y, 0); rlScalef(1 + 0.35f * k, 1 - 0.28f * k, 1); rlTranslatef(-x, -y, 0);
        }
        if (fisico && e.def < (int)formeFisiche.size()) {
            // fisica avanzata: il disegno gira intorno al centro del corpo
            const FormaFisica& ff = formeFisiche[e.def];
            d->DisegnaRuotato(anim, tt, { x, y }, { x + ff.cx, y + ff.cy }, e.ang * RAD2DEG, tinta);
        } else
        d->DisegnaBase(anim, tt, { x, y }, e.dir > 0 ? false : e.personaggio, tinta, scala);
        if (appenaColpito && sn.lampoColpo && e.lampeggio > 0.41f) {
            BeginBlendMode(BLEND_ADDITIVE);
            d->DisegnaBase(anim, tt, { x, y }, e.dir > 0 ? false : e.personaggio, WHITE, scala);
            d->DisegnaBase(anim, tt, { x, y }, e.dir > 0 ? false : e.personaggio, WHITE, scala);
            EndBlendMode();
        }
        if (k > 0.01f) { rlDrawRenderBatchActive(); rlPopMatrix(); }
        if (mostraCollisioni) {
            Rectangle r = BoxEntita(e);
            DrawRectangleLinesEx({ r.x - cx, r.y - cy, r.width, r.height }, 0.5f, Hex(0xff00ff));
        }
    }
}

void Gioco::DisegnaEroeLibreria(Vector2 p) const {
    const Disegno& d = lib.personaggi[eroeDef].disegno;
    if (eroe.lampeggio > 0 && std::fmod(eroe.lampeggio, 0.16f) < 0.08f) return;
    const char* nome = "fermo";
    switch (eroe.stato) {
        case StatoEroe::Corsa: nome = "corsa"; break;
        case StatoEroe::Salto: nome = "salto"; break;
        case StatoEroe::Caduta: nome = "caduta"; break;
        case StatoEroe::Colpito: nome = "colpito"; break;
        case StatoEroe::Vittoria: nome = "vittoria"; break;
        default: break;
    }
    if (vistaAlto && (std::fabs(eroe.vel.x) > 5 || std::fabs(eroe.vel.y) > 5)) nome = "corsa";
    int a = d.TrovaAnimazione(nome);
    if (tSparo > 0.08f && eroe.stato != StatoEroe::Colpito) {   // appena sparato: "sparo" (o "attacco")
        int sp = d.TrovaAnimazione("sparo");
        if (sp < 0) sp = d.TrovaAnimazione("attacco");
        if (sp >= 0) a = sp;
    }
    if (a < 0 && eroe.stato == StatoEroe::Caduta) a = d.TrovaAnimazione("salto");
    if (a < 0) a = d.TrovaAnimazione("fermo");
    if (a < 0) a = 0;
    if (Laterale()) DrawEllipse((int)p.x, (int)p.y, 5, 1.2f, Hex(0x000000, 70));
    d.DisegnaBase(a, eroe.stato == StatoEroe::Corsa ? tempoVisivo : eroe.tStato, p, eroe.dir < 0);
}

void Gioco::DisegnaProiettileLib(const Proiettile& q, float cx, float cy) const {
    if (q.disegno < 0 || q.disegno >= (int)lib.oggetti.size()) return;
    const Disegno& d = lib.oggetti[q.disegno].disegno;
    Texture2D t = d.Texture(0, d.FotogrammaAl(0, tempoVisivo));
    if (!t.id) return;
    float w = t.width / d.densita, h = t.height / d.densita;
    float ang = std::atan2(q.vel.y, q.vel.x) * RAD2DEG;
    DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { q.pos.x - cx, q.pos.y - cy, w, h }, { w / 2, h / 2 }, ang, WHITE);
}

void Gioco::DisegnaPioggia() const {
    float cx = camX;
    if (pioggia >= 3) {
        // Atmosfere: particelle leggere che danno vita allo scenario.
        // 3 lucciole, 4 braci, 5 polvere, 6 bolle, 7 foglie, 8 polline, 9 coriandoli, 10 scintille magiche
        int n = pioggia == 5 ? 50 : pioggia == 9 ? 70 : 40;
        bool luce = pioggia == 3 || pioggia == 4 || pioggia == 10;
        if (luce) BeginBlendMode(BLEND_ADDITIVE);
        for (int i = 0; i < n; i++) {
            float h1 = Hash1(i * 7 + 1), h2 = Hash1(i * 13 + 5), h3 = Hash1(i * 29 + 11);
            float t = tempoVisivo, par = 0.6f + h3 * 0.5f;
            float x = 0, y = 0;
            auto Avvolgi = [&](float vx, float vy) {
                x = std::fmod(h1 * 2000 - cx * par + vx * t + 20000, (float)VW + 40) - 20;
                y = std::fmod(h2 * 1000 + vy * t + 20000, (float)VH + 40) - 20;
            };
            switch (pioggia) {
                case 3: {   // lucciole che vagano e pulsano
                    Avvolgi(std::sin(i) * 6, -4 - h3 * 4);
                    x += std::sin(t * (0.7f + h3) + i) * 14; y += std::cos(t * (0.9f + h1) + i * 2) * 8;
                    float b = 0.5f + 0.5f * std::sin(t * (2 + h2 * 3) + i);
                    DrawCircleV({ x, y }, 4.5f, ConAlfa(Hex(0xc8ff6a), 0.16f * b));
                    DrawCircleV({ x, y }, 1.4f, ConAlfa(Hex(0xf0ffb0), 0.9f * b));
                    break;
                }
                case 4: {   // braci che salgono tremolando
                    Avvolgi(8 + h3 * 10, -30 - h1 * 40);
                    x += std::sin(t * 3 + i) * 4;
                    float b = 0.6f + 0.4f * std::sin(t * 9 + i * 3);
                    DrawCircleV({ x, y }, 3.2f, ConAlfa(Hex(0xff6a1a), 0.18f * b));
                    DrawCircleV({ x, y }, 0.9f + h2 * 0.6f, ConAlfa(Hex(0xffd04a), b));
                    break;
                }
                case 5: {   // polvere portata dal vento
                    Avvolgi(-50 - h3 * 60, 6 + h1 * 8);
                    y += std::sin(t * 2 + i) * 6;
                    DrawCircleV({ x, y }, 0.7f + h2 * 1.1f, ConAlfa(Hex(0xf2deb0), 0.35f + h1 * 0.3f));
                    break;
                }
                case 6: {   // bolle che salgono ondeggiando
                    Avvolgi(0, -22 - h1 * 26);
                    x += std::sin(t * 2.2f + i) * 5;
                    float r = 1.2f + h2 * 2.6f;
                    DrawCircleLinesV({ x, y }, r, ConAlfa(Hex(0xcff4ff), 0.7f));
                    DrawCircleV({ x - r * 0.35f, y - r * 0.35f }, r * 0.3f, ConAlfa(WHITE, 0.8f));
                    break;
                }
                case 7: case 8: case 9: {   // foglie, polline, coriandoli che cadono girando
                    Avvolgi(pioggia == 8 ? 14 : 22 + h3 * 20, pioggia == 8 ? 6 + h1 * 6 : 26 + h1 * 24);
                    x += std::sin(t * 1.6f + i) * 10;
                    float a = t * (2 + h2 * 3) + i;
                    if (pioggia == 8) { DrawCircleV({ x, y }, 1.0f + h2, ConAlfa(Hex(0xfff3a0), 0.8f)); break; }
                    static const unsigned int foglie[] = { 0xd8902a, 0xc8642a, 0x8ab83a, 0xe8b84a };
                    static const unsigned int cori[] = { 0xff5a7a, 0xffd23f, 0x5ad8ff, 0x8aff6a, 0xc87aff };
                    Color c = pioggia == 7 ? Hex(foglie[i % 4]) : Hex(cori[i % 5]);
                    float w = pioggia == 7 ? 3.2f : 2.2f, hh = (pioggia == 7 ? 1.8f : 1.4f) * std::fabs(std::cos(a));
                    DrawRectanglePro({ x, y, w, std::max(0.4f, hh) }, { w / 2, hh / 2 }, a * 40, c);
                    break;
                }
                default: {  // scintille magiche
                    Avvolgi(std::sin(i * 1.3f) * 8, -8 - h3 * 8);
                    float b = 0.5f + 0.5f * std::sin(t * (3 + h2 * 4) + i);
                    static const unsigned int col[] = { 0xb08aff, 0x7af0ff, 0xff8ad8 };
                    Color c = Hex(col[i % 3]);
                    DrawCircleV({ x, y }, 3.0f, ConAlfa(c, 0.15f * b));
                    DrawLineEx({ x - 2 * b, y }, { x + 2 * b, y }, 0.6f, ConAlfa(c, b));
                    DrawLineEx({ x, y - 2 * b }, { x, y + 2 * b }, 0.6f, ConAlfa(c, b));
                    break;
                }
            }
        }
        if (luce) EndBlendMode();
        return;
    }
    for (int i = 0; i < (pioggia == 2 ? 90 : 140); i++) {
        float vel = pioggia == 2 ? 30 + Hash1(i) * 25 : 260 + Hash1(i) * 120;
        float x = std::fmod(Hash1(i * 7) * 900 - cx * 0.9f + (pioggia == 2 ? std::sin(tempoVisivo + i) * 12 : -tempoVisivo * 60) + 9000, (float)VW + 40) - 20;
        float y = std::fmod(Hash1(i * 13) * VH + tempoVisivo * vel, (float)VH + 20) - 10;
        if (pioggia == 2) DrawCircleV({ x, y }, 0.8f + Hash1(i * 3) * 0.9f, ConAlfa(WHITE, 0.85f));
        else DrawLineEx({ x, y }, { x - 2, y + 7 }, 0.6f, ConAlfa(Hex(0xb8d0ff), 0.55f));
    }
}

void Gioco::DisegnaExtraHud() const {
    // variabili del gioco (oltre a monete, gemme...)
    float y = 22;
    for (auto& v : lib.variabili) {
        std::string k = Minuscolo(v.first);
        if (k == "monete" || k == "gemme" || k == "punti") continue;
        auto it = variabili.find(v.first);
        float val = it != variabili.end() ? it->second : v.second;
        Scritta(TextFormat("%s %g", v.first.c_str(), val), 6, (int)y, 10, Hex(0xc8f0ff));
        y += 11;
    }
    // oggetti in tasca (chiavi)
    float x = VW - 8;
    for (auto& o : inventario) {
        if (o.second <= 0) continue;
        const OggettoDef* d = lib.Oggetto(o.first);
        if (!d) continue;
        x -= 16;
        d->disegno.DisegnaIn({ x, 22, 14, 14 }, 0, 0);
        if (o.second > 1) Scritta(TextFormat("%d", o.second), (int)x + 9, 31, 10, WHITE);
    }
    // barra del boss della libreria
    for (const Entita& e : entita) {
        if (!e.attivo || !e.personaggio || e.morte > 0) continue;
        const Comportamento& c = lib.personaggi[e.def].comportamento;
        if (c.tipo != TipoComportamento::Boss) continue;
        float dx = e.pos.x - eroe.pos.x;
        if (std::fabs(dx) > c.vista + 80) continue;
        float k = Limita((float)e.energia / std::max(1, c.energia), 0, 1);
        Rectangle r = { VW / 2.0f - 90, 22, 180, 7 };
        DrawRectangleRec(r, Hex(0x1a0a20, 220));
        DrawRectangle((int)r.x + 1, (int)r.y + 1, (int)((r.width - 2) * k), 5, Mescola(Hex(0xff3f6a), Hex(0xffd23f), 1 - k));
        DrawRectangleLinesEx(r, 1, Hex(0xffd2b8));
        ScrittaCentrata(e.nome.c_str(), VW / 2, 31, 10, Hex(0xffd2b8));
        break;
    }
    // dialogo di un personaggio che parla, oppure messaggio di una regola
    std::string testo, chi;
    if (dialogo >= 0 && dialogo < (int)entita.size()) {
        const Entita& d = entita[dialogo];
        testo = FraseUmore(d.mente, profiliDef[d.def], lib.personaggi[d.def].comportamento.dialogo);
        chi = d.nome;
    }
    else if (tMessaggio > 0) testo = messaggio;
    if (!testo.empty()) {
        Rectangle r = { 40, VH - 66, VW - 80, 50 };
        Pannello(r, Hex(0x1a1428, 235), Hex(0xffd2b8));
        float yy = r.y + 8;
        if (!chi.empty()) {
            if (const Disegno* d = DisegnoEntita(entita[dialogo])) d->DisegnaIn({ r.x + 6, r.y + 6, 36, 38 }, 0, tempoVisivo);
            Scritta(chi.c_str(), (int)r.x + 48, (int)yy, 10, Hex(0xffd23f));
            yy += 12;
        }
        ScrittaACapo(testo, (int)r.x + (chi.empty() ? 10 : 48), (int)yy, (int)r.width - (chi.empty() ? 20 : 58), 10, WHITE, 11);
    }
}

void Gioco::DisegnaHD(RenderTexture2D& rt, int scala) {
    scala = std::max(1, std::min(6, scala));
    if (rt.id == 0 || rt.texture.width != VW * scala) {
        if (rt.id) UnloadRenderTexture(rt);
        rt = LoadRenderTexture(VW * scala, VH * scala);
        SetTextureFilter(rt.texture, TEXTURE_FILTER_BILINEAR);
    }
    float prima = gScalaHD;
    gScalaHD = (float)scala;
    BeginTextureMode(rt);
    ClearBackground(BLACK);
    BaseHD();
    rtHD = &rt;
    Disegna();
    rtHD = nullptr;
    EndMode2D();
    // Le cose semitrasparenti (buio, pioggia, nebbia...) abbassano l'alfa della texture: qui la si
    // riporta a 255 senza toccare i colori, cosi' l'immagine resta piena sia a schermo sia nelle foto.
    rlDrawRenderBatchActive();
    rlSetBlendFactorsSeparate(0 /*GL_ZERO*/, 1 /*GL_ONE*/, 1 /*GL_ONE*/, 0 /*GL_ZERO*/, 0x8006, 0x8006);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    DrawRectangle(0, 0, rt.texture.width, rt.texture.height, WHITE);
    EndBlendMode();
    EndTextureMode();
    gScalaHD = prima;
}

// Scie: dietro a chi si muove (e un poco anche da fermo) escono particelle di luce, fumo, foglie...
void Gioco::AggiornaScie(float dt) {
    auto Emetti = [&](const LuceDef& L, float& t, Vector2 pos, Vector2 vel, float verso) {
        if (L.scia <= 0) return;
        float v = std::sqrt(vel.x * vel.x + vel.y * vel.y);
        t -= dt * (0.35f + std::min(1.0f, v / 120.0f));
        if (t > 0) return;
        t += 0.045f;
        particelle.Scia(L.scia, pos, L.coloreScia, verso);
    };
    if (eroeDef >= 0 && eroeDef < (int)lib.personaggi.size())
        Emetti(lib.personaggi[eroeDef].luce, tSciaEroe, { eroe.pos.x, eroe.pos.y - 10 }, eroe.vel, (float)eroe.dir);
    for (Entita& e : entita) {
        if (!e.attivo) continue;
        const LuceDef& L = e.personaggio ? lib.personaggi[e.def].luce : lib.oggetti[e.def].luce;
        if (L.scia <= 0) continue;
        Rectangle b = BoxEntita(e);
        Emetti(L, e.tScia, { b.x + b.width / 2, b.y + b.height / 2 }, e.vel, (float)e.dir);
    }
}

// Luci del gioco. Negli scenari bui un velo scuro copre tutto, con "buchi" di luce intorno all'eroe
// (la sua lanterna), ai personaggi e agli oggetti che portano una luce, ai proiettili e ai bagliori
// delle esplosioni. Le luci "proprie" (Personaggi/Oggetti > Luce ed effetti) hanno colore, raggio,
// intensita', tremolio di fiamma, pulsazione e un alone colorato che si vede anche di giorno.
// Il velo e' una griglia di quadratini con i colori sfumati agli angoli: morbido e veloce.
void Gioco::DisegnaLuci(float cx, float cy) const {
    struct Luce { float x, y, r, forza, alone; Color c; };
    std::vector<Luce> luci;
    auto Schermo = [&](float wx, float wy) { return Vector2{ ((wx - cx) - VW / 2.0f) * zoom + VW / 2.0f, ((wy - cy) - VH / 2.0f) * zoom + VH / 2.0f }; };
    auto Fuori = [&](Vector2 s, float r) { return s.x < -r || s.x > VW + r || s.y < -r || s.y > VH + r; };
    // Raggio che vive: tremolio di fiamma e pulsazione lenta, sfasati per ciascuna luce.
    auto Vivo = [&](const LuceDef& L, float fase) {
        float k = 1 + L.tremolio * (0.10f * std::sin(tempoVisivo * 9 + fase) + 0.06f * std::sin(tempoVisivo * 23 + fase * 1.7f) + 0.04f * std::sin(tempoVisivo * 41 + fase * 3.1f));
        k *= 1 + L.pulsazione * 0.3f * std::sin(tempoVisivo * 3 + fase);
        return k;
    };
    auto Aggiungi = [&](const LuceDef& L, Vector2 s, float fase, float raggio, Color col) {
        float r = raggio * zoom * Vivo(L, fase);
        if (r <= 1 || Fuori(s, r)) return;
        luci.push_back({ s.x, s.y, r, Limita(L.intensita, 0, 2), L.alone, col });
    };
    // L'eroe
    {
        LuceDef L;   // automatica: la lanterna
        L.colore = Hex(0xffc860); L.raggio = 92; L.tremolio = 0.3f; L.alone = 0.35f; L.alto = 12;
        bool accesa = true, automatica = true;
        if (conLibreria && eroeDef >= 0 && eroeDef < (int)lib.personaggi.size()) {
            const LuceDef& d = lib.personaggi[eroeDef].luce;
            if (d.modo == 1) { L = d; automatica = false; }
            else if (d.modo == 2) accesa = false;
        }
        if (luceEroe == 0) accesa = false;
        if (luceEroe == 1) {
            accesa = true;
            if (luceEroeColore.a) { L.colore = luceEroeColore; automatica = false; }
            if (luceEroeRaggio > 0) L.raggio = luceEroeRaggio;
        }
        if (accesa && (buio > 0 || !automatica)) Aggiungi(L, Schermo(eroe.pos.x, eroe.pos.y - L.alto), 0, L.raggio, L.colore);
    }
    int n = 0;
    for (const Entita& en : entita) {
        n++;
        if (!en.attivo) continue;
        const LuceDef& d = en.personaggio ? lib.personaggi[en.def].luce : lib.oggetti[en.def].luce;
        LuceDef L = d;
        float r = 0;
        bool propria = d.modo == 1;
        if (d.modo == 0) {
            L.colore = Hex(0xffe0a0); L.alone = 0; L.tremolio = 0; L.pulsazione = 0; L.intensita = 1;
            if (en.personaggio) r = 16;   // gli occhi dei nemici brillano nel buio
            else {
                switch (lib.oggetti[en.def].funzione) {
                    case FunzioneOggetto::Raccogli: case FunzioneOggetto::Cura: case FunzioneOggetto::Chiave: r = 26; break;
                    case FunzioneOggetto::Arrivo: r = 70; break;
                    case FunzioneOggetto::Controllo: r = en.acceso ? 80 : 22; break;
                    case FunzioneOggetto::Interruttore: r = en.acceso ? 50 : 0; break;
                    default: break;
                }
            }
        } else if (d.modo == 1) r = d.raggio;
        if (en.luceStato == 0) r = 0;
        if (en.luceStato == 1) {
            if (r <= 0) r = d.modo == 1 ? d.raggio : 90;
            if (en.luceRaggio > 0) r = en.luceRaggio;
            if (en.luceColore.a) { L.colore = en.luceColore; propria = true; if (L.alone <= 0) L.alone = 0.35f; if (L.tremolio <= 0) L.tremolio = 0.2f; }
        }
        if (r <= 0 || (buio <= 0 && !propria)) continue;
        Rectangle b = BoxEntita(en);
        float alto = propria ? L.alto - 12 : 0;
        size_t prima = luci.size();
        Aggiungi(L, Schermo(b.x + b.width / 2, b.y + b.height / 2 - alto), n * 1.37f, r, L.colore);
        // (Aggiungi scarta le luci fuori dallo schermo: si tocca solo quella appena aggiunta)
        if (!propria && luci.size() > prima) luci.back().alone = 0;
    }
    if (buio > 0)
        for (const Proiettile& q : proiettili) { Vector2 s = Schermo(q.pos.x, q.pos.y); if (!Fuori(s, 22 * zoom)) luci.push_back({ s.x, s.y, 22 * zoom, 1, 0, q.colore }); }
    for (const LampoLuce& l : lampiLuce) {
        float k = Limita(l.t / std::max(0.01f, l.durata), 0, 1);
        Vector2 s = Schermo(l.pos.x, l.pos.y);
        float r = l.r * zoom * (0.6f + 0.4f * k);
        if (!Fuori(s, r)) luci.push_back({ s.x, s.y, r, 1.3f * k, 0.6f * k, l.colore });
    }
    {   // le luci degli effetti speciali (fuoco, lava, fulmini, magia...)
        std::vector<LuceFx> lf;
        fx.Luci(lf);
        for (const LuceFx& l : lf) {
            Vector2 s = Schermo(l.pos.x, l.pos.y);
            float r = l.raggio * zoom;
            if (r > 1 && !Fuori(s, r)) luci.push_back({ s.x, s.y, r, Limita(l.forza, 0, 2), 0.22f, l.colore });
        }
    }
    const float lampoFx = fx.Lampo();
    if (buio > 0) {
        const int passo = 6;
        const int nx = VW / passo + 2, ny = VH / passo + 2;
        std::vector<unsigned char> a((size_t)nx * ny);
        for (int j = 0; j < ny; j++)
            for (int i = 0; i < nx; i++) {
                float x = (float)i * passo, y = (float)j * passo, l = 0;
                for (const Luce& L : luci) {
                    float dx = x - L.x, dy = y - L.y, d2 = dx * dx + dy * dy;
                    if (d2 >= L.r * L.r) continue;
                    float v = 1 - std::sqrt(d2) / L.r;
                    v = v * v * (3 - 2 * v) * L.forza;
                    l = std::max(l, std::min(1.0f, v));
                }
                a[(size_t)j * nx + i] = (unsigned char)(255 * buio * (1 - l) * (1 - 0.85f * lampoFx));
            }
        const Color base = Hex(0x05040f);
        auto C = [&](int i, int j) { Color c = base; c.a = a[(size_t)j * nx + i]; return c; };
        for (int j = 0; j + 1 < ny; j++)
            for (int i = 0; i + 1 < nx; i++) {
                Color c00 = C(i, j), c10 = C(i + 1, j), c01 = C(i, j + 1), c11 = C(i + 1, j + 1);
                if (c00.a == 0 && c10.a == 0 && c01.a == 0 && c11.a == 0) continue;
                DrawRectangleGradientEx({ (float)i * passo, (float)j * passo, (float)passo, (float)passo }, c00, c01, c11, c10);
            }
    }
    // Aloni colorati: la luce tinge l'aria intorno (piu' forte al buio, tenue di giorno).
    BeginBlendMode(BLEND_ADDITIVE);
    for (const Luce& L : luci) {
        if (L.alone <= 0) continue;
        float forza = L.alone * std::min(1.0f, L.forza) * (0.45f + 0.55f * buio);
        unsigned char al = (unsigned char)Limita(110 * forza, 0, 255);
        DrawCircleGradient((int)L.x, (int)L.y, L.r * 0.75f, ConAlfa(L.c, al / 255.0f), ConAlfa(L.c, 0));
        DrawCircleGradient((int)L.x, (int)L.y, L.r * 0.22f, ConAlfa(Mescola(L.c, WHITE, 0.5f), std::min(1.0f, al / 180.0f)), ConAlfa(L.c, 0));
    }
    EndBlendMode();
    // Lampo su tutto lo schermo
    if (tLampo > 0 && durataLampo > 0) DrawRectangle(0, 0, VW, VH, ConAlfa(coloreLampo, 0.85f * Limita(tLampo / durataLampo, 0, 1)));
}
