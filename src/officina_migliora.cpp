// Sezione "Prova e migliora" dell'officina: quattro schede.
//   Sensazioni         le manopole di come "si sente" il gioco (salto, colpi, movimento) con l'anteprima dal vivo
//   Controlla i livelli il controllo automatico di tutte le mappe: dove non si arriva, chiavi dietro la loro porta...
//   Prova e migliora   il robot collaudatore gioca piu' volte, misura e propone ritocchi da accettare uno per uno
//   Diario             le prove fatte e i ritocchi accettati
// Tutto e' scritto da zero per lo Studio; ogni ritocco si annulla con Gioco > Annulla.
#include "officina.h"
#include "claude_progetto.h"
#include "controllo_livello.h"
#include "migliora.h"
#include "pilota.h"
#include "ui.h"
#include "audio.h"
#include "effetti.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>

using nlohmann::json;

namespace {

const char* SCHEDE_MIGLIORA[] = { "Sensazioni", "Controlla i livelli", "Prova e migliora", "Diario delle prove" };
const char* AIUTO_SCHEDE_MIGLIORA[] = {
    "Come si sente il gioco: salto, colpi, schiaccia e allunga, polvere. Le modifiche si vedono subito nell'anteprima.",
    "Controlla tutte le mappe: piattaforme dove non si arriva, chiavi dietro la loro porta, uscite irraggiungibili, trappole.",
    "Il robot collaudatore gioca il gioco piu' volte, misura dove si muore e propone ritocchi da accettare o rifiutare.",
    "Le prove fatte, con i numeri e i ritocchi accettati." };

struct Impegno { const char* nome; int giri; const char* spiega; };
const Impegno IMPEGNI[] = {
    { "Rapido", 3, "3 partite (una per bravura): un'idea in pochi secondi" },
    { "Normale", 8, "8 partite: numeri piu' affidabili" },
    { "Approfondito", 16, "16 partite: per rifinire il gioco prima di crearne l'exe" } };

Color ColoreGravita(int g) { return g >= 3 ? Hex(0xff4d6a) : g == 2 ? Hex(0xffa53a) : Hex(0xffd23f); }

// Una manopola a scorrimento: etichetta a sinistra, binario, pallino da trascinare e valore a destra.
bool Cursore(const std::string& id, Rectangle r, const std::string& etichetta, float& v, float lo, float hi,
             const char* formato, const std::string& aiuto) {
    static std::string preso;
    float s = Ui::S();
    float le = r.width * 0.42f, lv = 58 * s;
    Ui::TestoAdattato(etichetta, r.x, r.y + (r.height - Ui::TP()) / 2, le - 8 * s, Ui::TestoChiaro(), Ui::TP());
    Rectangle bin = { r.x + le, r.y + r.height / 2 - 3 * s, r.width - le - lv - 10 * s, 6 * s };
    Rectangle presa = { bin.x - 8 * s, r.y, bin.width + 16 * s, r.height };
    float t = hi > lo ? (v - lo) / (hi - lo) : 0;
    t = std::max(0.0f, std::min(1.0f, t));
    bool sopra = Ui::MouseSu(presa);
    DrawRectangleRounded(bin, 1, 6, Hex(0x2a2f50));
    DrawRectangleRounded({ bin.x, bin.y, bin.width * t, bin.height }, 1, 6, Ui::Accento());
    DrawCircleV({ bin.x + bin.width * t, bin.y + bin.height / 2 }, (preso == id || sopra ? 9.0f : 7.5f) * s, WHITE);
    Ui::Testo(TextFormat(formato, v), bin.x + bin.width + 12 * s, r.y + (r.height - Ui::TP()) / 2, Ui::TestoChiaro(), Ui::TP());
    Ui::Suggerimento(r, aiuto);
    float vecchio = v;
    if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) preso = id;
    if (preso == id) {
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) preso.clear();
        else {
            float k = (GetMouseX() - bin.x) / std::max(1.0f, bin.width);
            k = std::max(0.0f, std::min(1.0f, k));
            v = lo + (hi - lo) * k;
            float passo = (hi - lo) / 100;   // valori "puliti"
            v = std::round(v / passo) * passo;
        }
    }
    if (sopra) {
        float w = GetMouseWheelMove();
        if (w != 0) v = std::max(lo, std::min(hi, v + w * (hi - lo) / 20));
    }
    return v != vecchio;
}

// Altezza del testo a capo (senza disegnarlo).
float AltezzaTesto(const std::string& t, float w, int dim) { return Ui::TestoACapo(t, 0, 0, w, WHITE, dim, false); }

} // namespace

// --- Apertura e chiusura -----------------------------------------------------------------------------

void Officina::ChiudiAnteprimaSens() {
    delete pilotaSens; pilotaSens = nullptr;
    delete giocoSens; giocoSens = nullptr;
    MotoreEffetti::Silenzio();
}

void Officina::ScegliMappaSens() {
    // si preferisce una mappa vista di lato (li' si vedono salti, polvere e schiacciate)
    int n = (int)progetto.mondo.mappe.size();
    if (sensMappa < 0 || sensMappa >= n) {
        sensMappa = 0;
        for (int i = 0; i < n; i++) if (progetto.mondo.mappe[(size_t)i].vista == Vista::Laterale) { sensMappa = i; break; }
    }
}

void Officina::PreparaAnteprimaSens() {
    ChiudiAnteprimaSens();
    if (progetto.EArcade() || progetto.mondo.mappe.empty()) return;
    ScegliMappaSens();
    sensProgetto = progetto;
    sensProgetto.regole.clear();   // niente dialoghi o messaggi nell'anteprima
    sensProgetto.mondo.mappaIniziale = sensMappa;
    Gioco* g = new Gioco();
    g->mostraEsito = false;
    std::string errore;
    if (!g->CaricaProgetto(sensProgetto, errore)) { delete g; return; }
    g->cicloGiorno = false;
    g->sensazioniProva = &progetto.sensazioni;   // le manopole cambiano il gioco mentre gira
    giocoSens = g;
    pilotaSens = new Pilota(sensProgetto, CategoriaPilota(sensProgetto));
    tSens = 0;
}

void Officina::FermaProvaMigliora() {
    if (migliora && migliora->InCorso()) migliora->Ferma();
    MotoreEffetti::Silenzio();
}

void Officina::EntraMigliora() {
    if (progetto.EArcade() && schedaMigliora < 2) schedaMigliora = 2;
    controlloFatto = false;   // si ricontrolla con le ultime modifiche
}

void Officina::EsceMigliora() {
    ChiudiAnteprimaSens();
    MotoreEffetti::Silenzio();
}

void Officina::AzzeraMigliora() {
    if (migliora && migliora->InCorso()) migliora->Ferma();
    delete migliora; migliora = nullptr;
    ChiudiAnteprimaSens();
    proposte.clear();
    controlloMondo.clear();
    controlloFatto = diarioScritto = copiaFatta = false;
    messaggioIA.clear();
    chatMiglioraAttesa = false;
    sensMappa = mappaControllo = -1;
    scorriMigliora = scorriProposte = 0;
    if (progetto.EArcade() && schedaMigliora < 2) schedaMigliora = 2;
}

// Ogni fotogramma dello studio (anche nelle altre sezioni): il robot continua a giocare.
void Officina::AggiornaMigliora() {
    if (migliora && migliora->InCorso()) migliora->Avanza(10);
    ControllaChatMigliora();
    if (migliora && migliora->Finita() && !diarioScritto) {
        diarioScritto = true;
        auto nuove = migliora->ProposteDelloStudio(progetto);
        proposte.clear();
        for (auto& p : nuove) proposte.push_back(p);
        progetto.diario.push_back(migliora->VoceDiario(IMPEGNI[impegnoProva].nome));
        if (progetto.diario.size() > 60) progetto.diario.erase(progetto.diario.begin());
        modificato = true;
        scorriProposte = 0;
        MotoreEffetti::Silenzio();
        gAudio.Suona(Effetto::Vittoria, 0.5f);
        Avvisa(proposte.size() == 1 ? std::string("Prova finita: 1 proposta. Accettala o scartala.")
                                     : std::string(TextFormat("Prova finita: %d proposte. Accetta o scarta ogni ritocco.", (int)proposte.size())));
    }

}

// --- La sezione ----------------------------------------------------------------------------------------

void Officina::ProvaEMiglioraSez(Rectangle r, float dt) {
    float s = Ui::S();
    Titolo({ r.x + 20 * s, r.y + 12 * s, r.width, 30 * s }, "Prova e migliora",
           progetto.EArcade() ? "il robot gioca il tuo gioco arcade e dice dove migliorarlo" : "sensazioni, controllo dei livelli e prove automatiche");
    // sotto-schede
    float x = r.x + 20 * s, y = r.y + 50 * s;
    for (int i = 0; i < 4; i++) {
        bool vis = !progetto.EArcade() || i >= 2;
        if (!vis) continue;
        float w = Ui::Larghezza(SCHEDE_MIGLIORA[i], Ui::T()) + 34 * s;
        Ui::Aiuto(AIUTO_SCHEDE_MIGLIORA[i]);
        if (Ui::Pulsante({ x, y, w, 34 * s }, SCHEDE_MIGLIORA[i], schedaMigliora == i) && schedaMigliora != i) {
            if (schedaMigliora == 0) ChiudiAnteprimaSens();
            schedaMigliora = i;
            scorriMigliora = 0;
        }
        x += w + 8 * s;
    }
    // stato della prova anche dalle altre schede
    if (migliora && migliora->InCorso() && schedaMigliora != 2) {
        std::string t = "Prova in corso: " + migliora->Stato();
        Ui::TestoAdattato(t, x + 10 * s, y + 8 * s, r.x + r.width - x - 30 * s, Hex(0xffd23f), Ui::TP());
    }
    Rectangle corpo = { r.x + 20 * s, y + 46 * s, r.width - 40 * s, r.y + r.height - (y + 46 * s) - 12 * s };
    switch (schedaMigliora) {
        case 0: SchedaSensazioni(corpo, dt); break;
        case 1: SchedaControllo(corpo); break;
        case 2: SchedaProva(corpo); break;
        default: SchedaDiario(corpo); break;
    }
}

// --- Sensazioni ------------------------------------------------------------------------------------------

void Officina::SchedaSensazioni(Rectangle r, float dt) {
    float s = Ui::S();
    Sensazioni& sn = progetto.sensazioni;
    Sensazioni prima = sn;
    float wSin = std::min(520 * s, r.width * 0.42f);
    Rectangle sin = { r.x, r.y, wSin, r.height };
    Rectangle des = { r.x + wSin + 20 * s, r.y, r.width - wSin - 20 * s, r.height };

    // Modelli pronti
    Ui::Testo("Modelli pronti", sin.x, sin.y, Ui::TestoSpento(), Ui::TP());
    const auto& mod = ModelliSensazioni();
    float y = sin.y + 22 * s, bw = (sin.width - 2 * 8 * s) / 3, bh = 30 * s;
    for (int i = 0; i < (int)mod.size(); i++) {
        Rectangle b = { sin.x + (i % 3) * (bw + 8 * s), y + (i / 3) * (bh + 6 * s), bw, bh };
        Ui::Aiuto(mod[(size_t)i].descrizione);
        if (Ui::Pulsante(b, mod[(size_t)i].nome, sn == mod[(size_t)i].s)) sn = mod[(size_t)i].s;
    }
    y += 2 * (bh + 6 * s) + 8 * s;

    // Le manopole, in un'area che scorre
    Rectangle area = { sin.x, y, sin.width, sin.y + sin.height - y - 44 * s };
    if (Ui::MouseSu(area) && !IsKeyDown(KEY_LEFT_SHIFT)) {
        // la rotella scorre l'elenco solo fuori dai cursori (sopra un cursore cambia il valore)
        Vector2 m = GetMousePosition();
        if (m.x < area.x + area.width * 0.42f) scorriMigliora -= GetMouseWheelMove() * 40 * s;
    }
    float alto = 3 * (26 * s) + 12 * 36 * s;
    scorriMigliora = std::max(0.0f, std::min(scorriMigliora, std::max(0.0f, alto - area.height)));
    Ui::Ritaglia((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    float yy = area.y - scorriMigliora, h = 30 * s, passo = 36 * s;
    auto Gruppo = [&](const char* t) { Ui::TestoForte(t, area.x, yy + 4 * s, Hex(0x9aa4ff), Ui::T()); yy += 30 * s; };
    auto C = [&](const char* id, const char* et, float& v, float lo, float hi, const char* f, const char* aiuto) {
        if (yy + h > area.y - 4 && yy < area.y + area.height) Cursore(std::string("sens_") + id, { area.x, yy, area.width - 6 * s, h }, et, v, lo, hi, f, aiuto);
        yy += passo;
    };
    auto I = [&](const char* et, bool& v, const char* aiuto) {
        if (yy + h > area.y - 4 && yy < area.y + area.height) { Ui::Aiuto(aiuto); Ui::Interruttore({ area.x, yy, area.width - 6 * s, h }, et, v); }
        yy += passo;
    };
    Gruppo("Salto");
    C("grazia", "Tempo di grazia dal bordo", sn.tempoGrazia, 0, 0.3f, "%.2f s", "Quanto tempo dopo aver lasciato il bordo si puo' ancora saltare. Piu' alto = salti piu' perdonati.");
    C("memoria", "Memoria del tasto salto", sn.memoriaTasto, 0, 0.3f, "%.2f s", "Un salto premuto un attimo prima di atterrare viene ricordato e fatto appena si tocca terra.");
    C("caduta", "Caduta piu' pesante", sn.cadutaPesante, 0.6f, 2.5f, "x%.2f", "La gravita' in discesa: 1 come in salita, 2 l'eroe cade due volte piu' in fretta (salti piu' secchi).");
    C("corto", "Salto corto lasciando il tasto", sn.saltoCorto, 0.2f, 1, "%.2f", "Lasciando subito il tasto il salto si accorcia: 1 = nessuna differenza, 0.3 = salto molto piu' basso.");
    Gruppo("Colpi");
    C("fermo", "Fermo-immagine sui colpi", sn.fermoColpo, 0, 0.2f, "%.2f s", "Il gioco si ferma un istante quando un colpo va a segno: da' peso all'impatto. 0 = spento.");
    C("contraccolpo", "Contraccolpo", sn.contraccolpo, 0, 2.5f, "x%.2f", "Quanto vengono spinti indietro l'eroe e i nemici colpiti.");
    C("tremolio", "Tremolio dello schermo", sn.tremolio, 0, 2.5f, "x%.2f", "La forza dello scossone dello schermo quando si viene colpiti, si atterra da molto in alto o c'e' un terremoto.");
    I("Lampo bianco sul nemico colpito", sn.lampoColpo, "Il nemico colpito diventa bianco per un attimo.");
    Gruppo("Movimento");
    C("schiaccia", "Schiaccia e allunga", sn.schiaccia, 0, 1, "%.2f", "L'eroe si allunga quando salta e si schiaccia quando atterra: 0 rigido, 1 molto elastico.");
    C("polvere", "Polvere", sn.polvere, 0, 2, "x%.2f", "Polvere all'atterraggio e nei passi: 0 niente, 2 tanta.");
    I("Scia nella corsa", sn.scia, "Una scia leggera dietro l'eroe quando corre veloce.");
    I("Anche i nemici si schiacciano", sn.nemiciElastici, "I nemici colpiti si schiacciano e tornano come molle.");
    Ui::FineRitaglio();

    float by = sin.y + sin.height - 36 * s;
    Ui::Aiuto("Riporta tutte le manopole ai valori di serie (modello Classico).");
    if (Ui::Pulsante({ sin.x, by, sin.width / 2 - 4 * s, 34 * s }, "Valori di serie")) sn = Sensazioni{};
    Ui::Aiuto("Chiedi all'IA di scegliere le sensazioni adatte al tuo gioco (le cambia con l'azione \"sensazioni\").");
    if (Ui::Pulsante({ sin.x + sin.width / 2 + 4 * s, by, sin.width / 2 - 4 * s, 34 * s }, "Chiedi all'IA", false, !chatInAttesa)) {
        chatAperta = true;
        InviaChat("Guarda il mio gioco e scegli le sensazioni di gioco piu' adatte (salto, colpi, schiaccia e allunga, polvere) "
                  "con l'azione \"sensazioni\". Spiegami in due righe perche'.");
    }

    sn.Limita();
    if (sn != prima) {
        // una sola voce di Annulla per ogni gesto (non una per ogni pixel trascinato)
        if (GetTime() - tRicordaSens > 1.5) {
            Sensazioni dopo = sn;
            sn = prima;
            Ricorda();
            sn = dopo;
        }
        tRicordaSens = GetTime();
        modificato = true;
    }

    // --- Anteprima dal vivo ---
    Ui::Testo("Anteprima dal vivo", des.x, des.y, Ui::TestoSpento(), Ui::TP());
    if (progetto.EArcade() || progetto.mondo.mappe.empty()) {
        Ui::TestoACapo("Le sensazioni valgono per i giochi a mappe (piattaforme, avventura, mondo aperto...).", des.x, des.y + 30 * s, des.width, Ui::TestoChiaro(), Ui::T());
        return;
    }
    // scelta della mappa e di chi gioca
    std::vector<std::string> nomi;
    for (auto& m : progetto.mondo.mappe) nomi.push_back(m.nome);
    ScegliMappaSens();
    int vecchiaMappa = sensMappa;
    float wScelta = std::min(360 * s, des.width * 0.55f);
    Ui::Aiuto("La mappa dove provare le sensazioni.");
    Ui::Scelta({ des.x, des.y + 22 * s, wScelta, 32 * s }, "Mappa", sensMappa, nomi);
    Ui::Aiuto("Acceso: gioca il robot. Spento: giochi tu con tastiera o joypad (il mouse deve stare sopra l'anteprima).");
    Ui::Interruttore({ des.x + wScelta + 14 * s, des.y + 22 * s, std::min(220 * s, des.width - wScelta - 14 * s), 32 * s }, "Gioca il robot", sensRobot);
    if (sensMappa != vecchiaMappa || !giocoSens) PreparaAnteprimaSens();
    if (!giocoSens) return;
    float vw = des.width, vh = vw * VH / VW;
    float maxH = des.height - 22 * s - 32 * s - 14 * s - 60 * s;
    if (vh > maxH) { vh = maxH; vw = vh * VW / VH; }
    Rectangle vista = { des.x, des.y + 22 * s + 32 * s + 12 * s, vw, vh };
    Gioco& g = *giocoSens;
    g.sensazioniProva = &progetto.sensazioni;
    ::Comandi c;
    bool tu = !sensRobot && Ui::MouseSu(vista) && finestra == 0;
    if (sensRobot) c = pilotaSens->Comanda(g);
    else if (tu) c = Comandi::DaPeriferiche();
    // l'eroe non muore nell'anteprima: si vedono colpi e contraccolpi senza finire la partita
    g.vite = 3;
    if (g.energia <= 1) g.energia = g.energiaMax;
    g.Aggiorna(dt, c);
    tSens += dt;
    if (g.finito || g.vinto || g.MappaAttuale() != sensMappa || (sensRobot && tSens > 40)) { PreparaAnteprimaSens(); if (!giocoSens) return; }
    int scala = std::max(1, std::min(3, (int)std::ceil(vista.width / VW)));
    giocoSens->DisegnaHD(rtSens, scala);
    DrawTexturePro(rtSens.texture, { 0, 0, (float)rtSens.texture.width, -(float)rtSens.texture.height }, vista, { 0, 0 }, 0, WHITE);
    DrawRectangleLinesEx(vista, std::max(1.0f, s), tu ? Ui::Accento() : Ui::Bordo());
    if (!sensRobot && !tu) {
        Rectangle et = { vista.x + vista.width / 2 - 170 * s, vista.y + vista.height - 44 * s, 340 * s, 32 * s };
        DrawRectangleRounded(et, 0.4f, 6, Hex(0x0b0e24, 210));
        Ui::TestoCentrato("Porta il mouse qui sopra per giocare", et, WHITE, Ui::TP());
    }
    float yb = vista.y + vista.height + 10 * s;
    std::string diff = DifferenzeSensazioni(Sensazioni{}, progetto.sensazioni);
    Ui::TestoACapo(diff.empty() ? "Sensazioni di serie (modello Classico)." : "Rispetto ai valori di serie: " + diff,
                   des.x, yb, des.width, Ui::TestoSpento(), Ui::TP());
}

// --- Controlla i livelli ------------------------------------------------------------------------------

void Officina::SchedaControllo(Rectangle r) {
    float s = Ui::S();
    if (!controlloFatto) {
        SincronizzaMondo();
        controlloMondo = ControllaMondo(&progetto, progetto.mondo);
        controlloFatto = true;
        if (mappaControllo >= (int)controlloMondo.size()) mappaControllo = -1;
    }
    int tot = 0, gravi = 0;
    for (auto& c : controlloMondo) { tot += (int)c.problemi.size(); gravi += c.Gravi(); }
    std::string tit = tot == 0 ? "Nessun problema: ogni mappa si puo' finire" : TextFormat("%d problemi in %d mappe, %d gravi", tot, (int)controlloMondo.size(), gravi);
    Ui::TestoForte(tit, r.x, r.y, tot == 0 ? Hex(0x5ef07e) : gravi ? Hex(0xff4d6a) : Hex(0xffd23f), Ui::T());
    float bw = 190 * s;
    Ui::Aiuto("Rifa' il controllo di tutte le mappe con le ultime modifiche.");
    if (Ui::Pulsante({ r.x + r.width - 2 * bw - 10 * s, r.y - 4 * s, bw, 32 * s }, "Ricontrolla")) controlloFatto = false;
    Ui::Aiuto("Manda all'IA scelta tutti i problemi trovati: li spiega e li corregge (poi Gioco > Annulla se non ti piace).");
    if (Ui::Pulsante({ r.x + r.width - bw, r.y - 4 * s, bw, 32 * s }, "Chiedi all'IA", true, tot > 0 && !chatInAttesa)) {
        chatAperta = true;
        InviaChat("Il controllo dei livelli ha trovato questi problemi:\n" + ProblemiInTesto(controlloMondo, progetto.mondo, 25) +
                  "Spiegami in parole semplici cosa non va e correggi i problemi gravi con le azioni sulle caselle e sugli oggetti, "
                  "senza stravolgere le mappe. Le caselle sono (x, y) partendo da 0 in alto a sinistra.");
    }
    float y = r.y + 40 * s;
    Ui::TestoACapo("Il controllo usa la stessa fisica dell'eroe del gioco: prova tutti i salti possibili da ogni appoggio. "
                   "Scegli una mappa e fai clic su un problema per vederlo nell'editor dei Mondi.",
                   r.x, y, r.width, Ui::TestoSpento(), Ui::TP());
    y += 2 * Ui::TP() + 18 * s;

    // a sinistra le mappe
    float wl = std::min(380 * s, r.width * 0.38f);
    Rectangle el = { r.x, y, wl, r.y + r.height - y };
    DrawRectangleRounded(el, 0.03f, 6, Ui::Pannello());
    float riga = 52 * s;
    Ui::Ritaglia((int)el.x, (int)el.y, (int)el.width, (int)el.height);
    float yy = el.y + 6 * s;
    {
        Rectangle q = { el.x + 6 * s, yy, el.width - 12 * s, 34 * s };
        if (Ui::Pulsante(q, "Tutte le mappe", mappaControllo < 0)) { mappaControllo = -1; scorriProposte = 0; }
        yy += 40 * s;
    }
    if (Ui::MouseSu(el)) scorriLista -= GetMouseWheelMove() * 40 * s;
    scorriLista = std::max(0.0f, std::min(scorriLista, std::max(0.0f, controlloMondo.size() * riga - (el.height - 46 * s))));
    yy -= scorriLista;
    for (int i = 0; i < (int)controlloMondo.size(); i++, yy += riga) {
        if (yy + riga < el.y + 46 * s || yy > el.y + el.height) continue;
        const EsitoControllo& c = controlloMondo[(size_t)i];
        Rectangle q = { el.x + 6 * s, yy, el.width - 12 * s, riga - 6 * s };
        bool sopra = Ui::MouseSu(q) && Ui::MouseSu(el);
        DrawRectangleRounded(q, 0.2f, 6, mappaControllo == i ? Hex(0x26306a) : sopra ? Hex(0x1a2050) : Hex(0x12163a));
        std::string nome = c.mappa < (int)progetto.mondo.mappe.size() ? progetto.mondo.mappe[(size_t)c.mappa].nome : "?";
        Color col = c.problemi.empty() ? Hex(0x5ef07e) : c.Gravi() ? Hex(0xff4d6a) : Hex(0xffd23f);
        DrawCircleV({ q.x + 14 * s, q.y + 16 * s }, 7 * s, col);
        Ui::TestoAdattato(nome, q.x + 30 * s, q.y + 6 * s, q.width - 110 * s, WHITE, Ui::TP(), true);
        std::string n = c.problemi.empty() ? "ok" : TextFormat("%d (%d gravi)", (int)c.problemi.size(), c.Gravi());
        Ui::TestoAdattato(n, q.x + q.width - 84 * s, q.y + 6 * s, 80 * s, col, Ui::TP());
        if (c.salti && c.appoggiTotali > 0) {
            float k = (float)c.appoggiRaggiunti / c.appoggiTotali;
            Rectangle b = { q.x + 30 * s, q.y + q.height - 14 * s, q.width - 120 * s, 6 * s };
            DrawRectangleRounded(b, 1, 4, Hex(0x2a2f50));
            DrawRectangleRounded({ b.x, b.y, b.width * k, b.height }, 1, 4, k > 0.97f ? Hex(0x5ef07e) : Hex(0xffd23f));
            Ui::Testo(TextFormat("%d%%", (int)std::round(k * 100)), b.x + b.width + 8 * s, b.y - 6 * s, Ui::TestoSpento(), Ui::TP());
            Ui::Suggerimento(q, TextFormat("L'eroe arriva su %d appoggi su %d.", c.appoggiRaggiunti, c.appoggiTotali));
        }
        if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { mappaControllo = i; scorriProposte = 0; }
    }
    Ui::FineRitaglio();

    // a destra i problemi
    Rectangle pr = { r.x + wl + 16 * s, y, r.width - wl - 16 * s, r.y + r.height - y };
    struct Voce { const ProblemaLivello* p; };
    std::vector<Voce> voci;
    for (auto& c : controlloMondo)
        if (mappaControllo < 0 || &c == &controlloMondo[(size_t)mappaControllo])
            for (auto& p : c.problemi) voci.push_back({ &p });
    std::stable_sort(voci.begin(), voci.end(), [](const Voce& a, const Voce& b) { return a.p->gravita > b.p->gravita; });
    if (voci.empty()) {
        Ui::TestoACapo(mappaControllo < 0 ? "Nessun problema trovato: l'eroe arriva all'uscita in ogni mappa." : "Nessun problema in questa mappa.",
                       pr.x, pr.y + 6 * s, pr.width, Hex(0x5ef07e), Ui::T());
        return;
    }
    float wt = pr.width - 150 * s;
    std::vector<float> alt;
    float tot2 = 0;
    for (auto& v : voci) { float a = 16 * s + Ui::TP() + 6 * s + AltezzaTesto(v.p->spiegazione + " " + v.p->consiglio, wt - 30 * s, Ui::TP()); alt.push_back(a); tot2 += a + 8 * s; }
    if (Ui::MouseSu(pr)) scorriProposte -= GetMouseWheelMove() * 40 * s;
    scorriProposte = std::max(0.0f, std::min(scorriProposte, std::max(0.0f, tot2 - pr.height)));
    Ui::Ritaglia((int)pr.x, (int)pr.y, (int)pr.width, (int)pr.height);
    yy = pr.y - scorriProposte;
    for (size_t i = 0; i < voci.size(); i++) {
        const ProblemaLivello& p = *voci[i].p;
        Rectangle q = { pr.x, yy, pr.width - 6 * s, alt[i] };
        yy += alt[i] + 8 * s;
        if (q.y + q.height < pr.y || q.y > pr.y + pr.height) continue;
        DrawRectangleRounded(q, 0.08f, 6, Hex(0x12163a));
        DrawRectangle((int)q.x, (int)q.y, (int)(5 * s), (int)q.height, ColoreGravita(p.gravita));
        std::string nome = p.mappa < (int)progetto.mondo.mappe.size() ? progetto.mondo.mappe[(size_t)p.mappa].nome : "?";
        std::string titolo = (mappaControllo < 0 ? nome + ": " : std::string()) + p.titolo;
        Ui::TestoAdattato(titolo, q.x + 16 * s, q.y + 8 * s, wt - 16 * s, WHITE, Ui::TP(), true);
        Ui::TestoACapo(p.spiegazione + " " + p.consiglio, q.x + 16 * s, q.y + 14 * s + Ui::TP(), wt - 30 * s, Ui::TestoSpento(), Ui::TP());
        Ui::Aiuto("Apre la mappa nell'editor dei Mondi e porta la vista su questo punto.");
        if (Ui::Pulsante({ q.x + q.width - 136 * s, q.y + 8 * s, 126 * s, 30 * s }, "Mostra")) {
            int m = p.mappa, cx = p.cx, cy = p.cy;
            Ui::FineRitaglio();
            Vai(Sezione::Mondi);
            editorMondo.MostraProblema(m, cx, cy);
            return;
        }
    }
    Ui::FineRitaglio();
}

// --- Prova e migliora ------------------------------------------------------------------------------------

void Officina::AvviaProvaMigliora() {
    if (!migliora) migliora = new ProvaEMigliora();
    if (migliora->InCorso()) return;
    SincronizzaMondo();
    if (progetto.EArcade()) SincronizzaArcade();
    if (!progetto.EArcade() && progetto.mondo.mappe.empty()) { Avvisa("Il gioco non ha ancora mappe da provare"); return; }
    uint64_t seme = (uint64_t)std::time(nullptr) * 2654435761ull + 17;
    migliora->Avvia(progetto, IMPEGNI[impegnoProva].giri, minutiProva, seme);
    diarioScritto = false;
    proposte.clear();
    messaggioIA.clear();
    copiaFatta = false;
    schedaMigliora = 2;
    Avvisa(std::string("Il robot collaudatore comincia a giocare: ") + IMPEGNI[impegnoProva].spiega);
}

void Officina::ApplicaProposta(Proposta& p) {
    if (p.azioni.empty() || p.stato != 0) return;
    // una copia del gioco com'era prima dei ritocchi, accanto al file (solo la prima volta)
    if (!copiaFatta && !percorso.empty()) {
        std::string dir = GetDirectoryPath(percorso.c_str());
        std::string copia = dir + "/" + GetFileNameWithoutExt(percorso.c_str()) + " (prima dei ritocchi).gioco";
        SincronizzaMondo();
        std::string testo = progetto.Json(false);
        std::ofstream out(copia, std::ios::binary);
        if (out) { out << testo; copiaFatta = true; }
    }
    Ricorda();
    int mappa = p.mappa >= 0 ? p.mappa : editorMondo.MappaAperta();
    EsitoProgetto e = ApplicaRispostaProgetto(progetto, mappa, p.azioni);
    if (!e.modificato) { annulla.pop_back(); p.stato = 2; Avvisa("Questo ritocco non si puo' applicare al gioco com'e' ora"); return; }
    p.stato = 1;
    MondoCambiato();
    LibreriaCambiata();
    controlloFatto = false;
    // nel diario, sotto l'ultima prova
    if (!progetto.diario.empty()) {
        json j = json::parse(progetto.diario.back(), nullptr, false);
        if (j.is_object()) {
            if (!j.contains("ritocchi") || !j["ritocchi"].is_array()) j["ritocchi"] = json::array();
            j["ritocchi"].push_back(p.titolo + (p.daIA ? " (IA)" : ""));
            progetto.diario.back() = j.dump();
        }
    }
    std::string fatte;
    for (size_t i = 0; i < e.fatte.size(); i++) fatte += (i ? "; " : "") + e.fatte[i];
    gAudio.Suona(Effetto::Gemma, 0.6f);
    Avvisa("Ritocco applicato: " + (fatte.empty() ? p.titolo : fatte) + ". Gioco > Annulla per tornare indietro");
}

void Officina::ControllaChatMigliora() {
    if (!chatMiglioraAttesa) return;
    int st = chatMigliora.Stato();
    if (st != 2 && st != 3) return;
    chatMiglioraAttesa = false;
    if (st == 3) { messaggioIA = chatMigliora.ErroreLeggibile(); return; }
    std::string msg;
    auto v = ProvaEMigliora::ProposteDallIA(chatMigliora.RispostaGrezza(), msg);
    messaggioIA = msg;
    for (auto& p : v) proposte.push_back(p);
    if (!v.empty()) gAudio.Suona(Effetto::Conferma, 0.5f);
    Avvisa(TextFormat("L'IA propone %d ritocchi", (int)v.size()));
}

void Officina::ChiediRitocchiIA() {
    if (!migliora || !migliora->Finita() || chatMiglioraAttesa) return;
    if (!cfg.Pronta()) { ApriFinestraIA(); Avvisa("Prima scegli l'IA: " + cfg.Sigla() + ", " + cfg.CosaManca()); return; }
    SincronizzaMondo();
    chatMigliora.storia.clear();
    chatMigliora.Invia(cfg, migliora->RichiestaPerIA(progetto),
                       StatoProgettoPerClaude(progetto, editorMondo.MappaAperta(), "prova e migliora", ""),
                       PromptProgetto() + ProvaEMigliora::PromptIA());
    chatMiglioraAttesa = true;
    tChatMigliora = 0;
    messaggioIA = "Sto chiedendo a " + cfg.Sigla() + "...";
}

void Officina::SchedaProva(Rectangle r) {
    float s = Ui::S();
    bool inCorso = migliora && migliora->InCorso();
    // riga dei comandi
    float x = r.x, y = r.y;
    std::vector<std::string> voci;
    for (auto& i : IMPEGNI) voci.push_back(std::string(i.nome) + " (" + std::to_string(i.giri) + " partite)");
    float ws = std::min(420 * s, r.width * 0.36f);
    Ui::Aiuto("Quante partite gioca il robot: a turno esperto, medio e principiante.");
    if (!inCorso) Ui::Scelta({ x, y, ws, 34 * s }, "Impegno", impegnoProva, voci);
    else Ui::TestoAdattato(std::string("Impegno: ") + voci[(size_t)impegnoProva], x, y + 8 * s, ws, Ui::TestoChiaro(), Ui::TP());
    x += ws + 12 * s;
    float wn = std::min(260 * s, r.width * 0.22f);
    Ui::Aiuto("Tempo massimo della prova (minuti veri): il robot si ferma comunque quando scade.");
    if (!inCorso) Ui::Numero("pm_minuti", { x, y, wn, 34 * s }, "Minuti al massimo", minutiProva, 1, 30, 1, "%.0f");
    x += wn + 12 * s;
    float wb = std::max(160 * s, r.x + r.width - x);
    wb = std::min(wb, 240 * s);
    if (!inCorso) {
        Ui::Aiuto("Il robot gioca il gioco piu' volte, misura e propone ritocchi. Puoi continuare a lavorare nelle altre sezioni.");
        if (Ui::Pulsante({ x, y, wb, 34 * s }, migliora && migliora->Finita() ? "Prova di nuovo" : "Avvia la prova", true)) AvviaProvaMigliora();
    } else if (Ui::Pulsante({ x, y, wb, 34 * s }, "Ferma la prova")) FermaProvaMigliora();
    y += 46 * s;

    if (!migliora || (!inCorso && !migliora->Finita())) {
        Ui::TestoACapo("Il robot collaudatore gioca il tuo gioco come farebbero tre giocatori diversi: un esperto, uno medio e un principiante. "
                       "Conta dove si muore, dove si resta bloccati, quanto dura ogni mappa e quali oggetti si prendono. "
                       "Poi lo Studio propone dei ritocchi: li accetti o li scarti uno per uno, e ognuno si annulla con Gioco > Annulla. "
                       "Se vuoi, anche l'IA scelta (Claude o una IA gratuita) legge i numeri e propone altri ritocchi.\n\n"
                       "Prima della prova lo Studio controlla anche i livelli (scheda Controlla i livelli).",
                       r.x, y, std::min(r.width, 900 * s), Ui::TestoChiaro(), Ui::T());
        return;
    }

    // barra di avanzamento
    float k = migliora->Avanzamento();
    Rectangle bar = { r.x, y, r.width, 12 * s };
    DrawRectangleRounded(bar, 1, 6, Hex(0x2a2f50));
    DrawRectangleRounded({ bar.x, bar.y, bar.width * k, bar.height }, 1, 6, inCorso ? Hex(0xffd23f) : Hex(0x5ef07e));
    y += 20 * s;
    Ui::TestoAdattato(inCorso ? migliora->Stato() : migliora->Riassunto(), r.x, y, r.width, inCorso ? Hex(0xffd23f) : Ui::TestoChiaro(), Ui::TP());
    y += Ui::TP() + 12 * s;

    float wl = r.width * 0.52f;
    Rectangle sin = { r.x, y, wl, r.y + r.height - y };
    Rectangle des = { r.x + wl + 16 * s, y, r.width - wl - 16 * s, r.y + r.height - y };

    // a sinistra: la partita del robot (dal vivo) e la tabella delle mappe
    float vh = std::min(sin.height * 0.5f, sin.width * VH / VW), vw = vh * VW / VH;
    Gioco* g = migliora->GiocoAttuale();
    float yt = sin.y;
    if (inCorso && (g || rtMigliora.id > 0) && !migliora->Esito().arcade) {
        Rectangle vista = { sin.x, sin.y, vw, vh };
        int scala = std::max(1, std::min(2, (int)std::ceil(vista.width / VW)));
        if (g) g->DisegnaHD(rtMigliora, scala);   // (fra una partita e l'altra resta l'ultima immagine)
        DrawTexturePro(rtMigliora.texture, { 0, 0, (float)rtMigliora.texture.width, -(float)rtMigliora.texture.height }, vista, { 0, 0 }, 0, WHITE);
        DrawRectangleLinesEx(vista, std::max(1.0f, s), Ui::Bordo());
        yt += vh + 10 * s;
    } else if (inCorso) {
        Ui::Testo("Il robot sta giocando...", sin.x, sin.y, Ui::TestoChiaro(), Ui::T());
        yt += 30 * s;
    }
    const EsitoProva& es = migliora->Esito();
    // tabella
    const char* col[] = { es.arcade ? "Tappa" : "Mappa", "Partite", "Finite", "Morti", "Cadute", "Colpi", "Blocchi", "Tempo" };
    float cw[] = { 0.34f, 0.09f, 0.09f, 0.09f, 0.09f, 0.09f, 0.09f, 0.12f };
    Rectangle tab = { sin.x, yt, sin.width, sin.y + sin.height - yt };
    float cx = tab.x;
    for (int i = 0; i < 8; i++) {
        Ui::TestoAdattato(col[i], cx + 4 * s, tab.y, tab.width * cw[i] - 6 * s, Ui::TestoSpento(), Ui::TP(), true);
        cx += tab.width * cw[i];
    }
    float rh = Ui::TP() + 10 * s, ty = tab.y + rh + 2 * s;
    Ui::Ritaglia((int)tab.x, (int)ty, (int)tab.width, (int)(tab.y + tab.height - ty));
    if (Ui::MouseSu(tab)) scorriMigliora -= GetMouseWheelMove() * 30 * s;
    scorriMigliora = std::max(0.0f, std::min(scorriMigliora, std::max(0.0f, es.mappe.size() * rh - (tab.y + tab.height - ty))));
    ty -= scorriMigliora;
    for (size_t m = 0; m < es.mappe.size(); m++, ty += rh) {
        const StatMappa& st = es.mappe[m];
        if (ty + rh < tab.y || ty > tab.y + tab.height) continue;
        if (m % 2 == 0) DrawRectangleRec({ tab.x, ty - 3 * s, tab.width, rh }, Hex(0x12163a));
        std::string v[] = { st.nome, std::to_string(st.ingressi), std::to_string(st.superate), std::to_string(st.morti),
                            es.arcade ? "-" : std::to_string(st.cadute), es.arcade ? "-" : std::to_string(st.colpi),
                            es.arcade ? "-" : std::to_string(st.blocchi), es.arcade ? std::string("-") : std::string(TextFormat("%.0f s", st.TempoMedio())) };
        cx = tab.x;
        for (int i = 0; i < 8; i++) {
            Color c = Ui::TestoChiaro();
            if (i == 3 && st.morti > std::max(2, st.ingressi)) c = Hex(0xff8a5c);
            if (i == 6 && st.blocchi > 0) c = Hex(0xffd23f);
            if (i == 0 && st.robotInDifficolta) c = Hex(0x9aa4ff);
            Ui::TestoAdattato(v[i], cx + 4 * s, ty, tab.width * cw[i] - 6 * s, c, Ui::TP());
            cx += tab.width * cw[i];
        }
        if (st.robotInDifficolta) Ui::Suggerimento({ tab.x, ty, tab.width * cw[0], rh }, "Qui il robot cade vicino a una piattaforma mobile: non le sa usare bene, guarda tu se e' davvero difficile.");
    }
    Ui::FineRitaglio();

    // a destra: le proposte
    Ui::TestoForte(proposte.empty() ? (inCorso ? "Le proposte arrivano a fine prova" : "Proposte") : TextFormat("Proposte (%d)", (int)proposte.size()),
                   des.x, des.y, WHITE, Ui::T());
    float yp = des.y + Ui::T() + 10 * s;
    if (!messaggioIA.empty()) {
        float a = AltezzaTesto("IA: " + messaggioIA, des.width, Ui::TP());
        a = std::min(a, 4.0f * (Ui::TP() + 4 * s));
        Ui::Ritaglia((int)des.x, (int)yp, (int)des.width, (int)a);
        Ui::TestoACapo("IA: " + messaggioIA, des.x, yp, des.width, Hex(0x9aa4ff), Ui::TP());
        Ui::FineRitaglio();
        yp += a + 8 * s;
    }
    float bh = 34 * s;
    Rectangle lista = { des.x, yp, des.width, des.y + des.height - yp - bh - 10 * s };
    float wt = lista.width - 16 * s;
    std::vector<float> alt;
    float tot = 0;
    for (auto& p : proposte) {
        float a = 12 * s + Ui::TP() + 6 * s + AltezzaTesto(p.perche, wt - 12 * s, Ui::TP()) + 10 * s + 30 * s + 10 * s;
        alt.push_back(a); tot += a + 8 * s;
    }
    if (Ui::MouseSu(lista)) scorriProposte -= GetMouseWheelMove() * 40 * s;
    scorriProposte = std::max(0.0f, std::min(scorriProposte, std::max(0.0f, tot - lista.height)));
    Ui::Ritaglia((int)lista.x, (int)lista.y, (int)lista.width, (int)lista.height);
    float yy = lista.y - scorriProposte;
    int daFare = 0;
    for (size_t i = 0; i < proposte.size(); i++) {
        Proposta& p = proposte[i];
        if (p.stato == 0 && !p.azioni.empty()) daFare++;
        Rectangle q = { lista.x, yy, lista.width - 6 * s, alt[i] };
        yy += alt[i] + 8 * s;
        if (q.y + q.height < lista.y || q.y > lista.y + lista.height) continue;
        DrawRectangleRounded(q, 0.08f, 6, p.stato == 1 ? Hex(0x163a2a) : p.stato == 2 ? Hex(0x15172c) : Hex(0x12163a));
        Color bordo = p.azioni.empty() ? Hex(0x7fb0ff) : p.daIA ? Hex(0xc08cff) : Ui::Accento();
        DrawRectangle((int)q.x, (int)q.y, (int)(5 * s), (int)q.height, bordo);
        std::string tit = (p.daIA ? "[IA] " : "") + p.titolo;
        Ui::TestoAdattato(tit, q.x + 14 * s, q.y + 10 * s, wt - 24 * s, p.stato == 2 ? Ui::TestoSpento() : WHITE, Ui::TP(), true);
        Ui::TestoACapo(p.perche, q.x + 14 * s, q.y + 16 * s + Ui::TP(), wt - 12 * s, Ui::TestoSpento(), Ui::TP());
        float by = q.y + q.height - 40 * s, bx = q.x + 14 * s, bw2 = std::min(150 * s, (q.width - 40 * s) / 3);
        if (p.stato == 1) Ui::Testo("Applicata", bx, by + 6 * s, Hex(0x5ef07e), Ui::TP());
        else if (p.stato == 2) Ui::Testo("Scartata", bx, by + 6 * s, Ui::TestoSpento(), Ui::TP());
        else if (p.azioni.empty()) Ui::Testo("Da guardare tu", bx, by + 6 * s, Hex(0x7fb0ff), Ui::TP());
        else {
            Ui::Aiuto("Applica questo ritocco al gioco (Gioco > Annulla per tornare indietro).");
            if (Ui::Pulsante({ bx, by, bw2, 30 * s }, "Applica", true)) ApplicaProposta(p);
            Ui::Aiuto("Non applicare questo ritocco.");
            if (Ui::Pulsante({ bx + bw2 + 8 * s, by, bw2, 30 * s }, "No, grazie")) p.stato = 2;
        }
        if (p.mappa >= 0 && !progetto.EArcade()) {
            Ui::Aiuto("Apre la mappa nell'editor dei Mondi e porta la vista su questo punto.");
            if (Ui::Pulsante({ q.x + q.width - bw2 - 10 * s, by, bw2, 30 * s }, "Mostra")) {
                int m = p.mappa, cx2 = p.cx, cy2 = p.cy;
                Ui::FineRitaglio();
                Vai(Sezione::Mondi);
                editorMondo.MostraProblema(m, cx2, cy2);
                return;
            }
        }
    }
    Ui::FineRitaglio();
    float by = des.y + des.height - bh;
    float bw3 = (des.width - 8 * s) / 2;
    Ui::Aiuto("Applica tutte le proposte non ancora decise (ognuna resta annullabile).");
    if (Ui::Pulsante({ des.x, by, bw3, bh }, TextFormat("Applica tutte (%d)", daFare), false, daFare > 0 && !inCorso)) {
        for (auto& p : proposte) if (p.stato == 0 && !p.azioni.empty()) ApplicaProposta(p);
    }
    std::string tIA = chatMiglioraAttesa ? std::string("L'IA sta pensando...") : std::string("Chiedi all'IA altri ritocchi");
    Ui::Aiuto("Manda i numeri della prova all'IA scelta (Claude o una IA gratuita): propone altri ritocchi da accettare uno per uno.");
    if (Ui::Pulsante({ des.x + bw3 + 8 * s, by, bw3, bh }, tIA, true, migliora->Finita() && !chatMiglioraAttesa)) ChiediRitocchiIA();
}

// --- Diario ------------------------------------------------------------------------------------------------

void Officina::SchedaDiario(Rectangle r) {
    float s = Ui::S();
    if (progetto.diario.empty()) {
        Ui::TestoACapo("Il diario e' vuoto. Ogni prova del robot collaudatore lascia qui una pagina con i suoi numeri e i ritocchi che hai accettato: "
                       "cosi' vedi se il gioco migliora da una prova all'altra.", r.x, r.y, std::min(r.width, 900 * s), Ui::TestoChiaro(), Ui::T());
        return;
    }
    Ui::Aiuto("Cancella tutte le pagine del diario (Gioco > Annulla per riaverle).");
    if (Ui::Pulsante({ r.x + r.width - 200 * s, r.y - 4 * s, 200 * s, 32 * s }, "Svuota il diario")) { Ricorda(); progetto.diario.clear(); return; }
    Ui::Testo(progetto.diario.size() == 1 ? std::string("1 prova") : TextFormat("%d prove, la piu' recente in alto", (int)progetto.diario.size()), r.x, r.y, Ui::TestoSpento(), Ui::TP());
    Rectangle lista = { r.x, r.y + 40 * s, r.width, r.height - 40 * s };
    float w = lista.width - 30 * s;
    struct Pagina { std::string tit, testo; std::vector<std::string> mappe; };
    std::vector<Pagina> pag;
    for (int i = (int)progetto.diario.size() - 1; i >= 0; i--) {
        json j = json::parse(progetto.diario[(size_t)i], nullptr, false);
        if (!j.is_object()) continue;
        Pagina p;
        p.tit = j.value("data", std::string("?")) + "  -  " + j.value("impegno", std::string("")) +
                TextFormat("  -  %d partite, %d vinte", j.value("giri", 0), j.value("vittorie", 0));
        p.testo = j.value("riassunto", std::string(""));
        if (j.contains("ritocchi") && j["ritocchi"].is_array() && !j["ritocchi"].empty()) {
            p.testo += "\nRitocchi accettati:";
            for (auto& x : j["ritocchi"]) if (x.is_string()) p.testo += "\n  - " + x.get<std::string>();
        } else p.testo += "\nNessun ritocco accettato.";
        if (j.contains("mappe") && j["mappe"].is_array()) {
            std::string m = "Mappe: ";
            int n = 0;
            for (auto& x : j["mappe"]) {
                if (!x.is_object() || x.value("ingressi", 1) == 0) continue;
                m += (n++ ? ", " : "") + x.value("nome", std::string("?")) + TextFormat(" (%d morti, %.0f s)", x.value("morti", 0), x.value("secondi", 0.0));
            }
            if (n) p.testo += "\n" + m;
        }
        pag.push_back(p);
    }
    std::vector<float> alt;
    float tot = 0;
    for (auto& p : pag) { float a = 14 * s + Ui::T() + 8 * s + AltezzaTesto(p.testo, w - 10 * s, Ui::TP()) + 12 * s; alt.push_back(a); tot += a + 10 * s; }
    if (Ui::MouseSu(lista)) scorriMigliora -= GetMouseWheelMove() * 40 * s;
    scorriMigliora = std::max(0.0f, std::min(scorriMigliora, std::max(0.0f, tot - lista.height)));
    Ui::Ritaglia((int)lista.x, (int)lista.y, (int)lista.width, (int)lista.height);
    float yy = lista.y - scorriMigliora;
    for (size_t i = 0; i < pag.size(); i++) {
        Rectangle q = { lista.x, yy, lista.width - 6 * s, alt[i] };
        yy += alt[i] + 10 * s;
        if (q.y + q.height < lista.y || q.y > lista.y + lista.height) continue;
        DrawRectangleRounded(q, 0.06f, 6, Hex(0x12163a));
        Ui::TestoAdattato(pag[i].tit, q.x + 14 * s, q.y + 10 * s, w, WHITE, Ui::T(), true);
        Ui::TestoACapo(pag[i].testo, q.x + 14 * s, q.y + 18 * s + Ui::T(), w - 10 * s, Ui::TestoChiaro(), Ui::TP());
    }
    Ui::FineRitaglio();
}

// --- Menu della sezione ---------------------------------------------------------------------------------------

void Officina::AzioneMigliora(const std::string& c) {
    if (c == "pm:sensazioni" && !progetto.EArcade()) { schedaMigliora = 0; scorriMigliora = 0; }
    else if (c == "pm:controllo" && !progetto.EArcade()) { if (schedaMigliora == 0) ChiudiAnteprimaSens(); schedaMigliora = 1; controlloFatto = false; }
    else if (c == "pm:avvia") { if (schedaMigliora == 0) ChiudiAnteprimaSens(); AvviaProvaMigliora(); }
    else if (c == "pm:ferma") FermaProvaMigliora();
    else if (c == "pm:ia") { schedaMigliora = 2; ChiediRitocchiIA(); }
    else if (c == "pm:diario") { if (schedaMigliora == 0) ChiudiAnteprimaSens(); schedaMigliora = 3; scorriMigliora = 0; }
    else if (c == "pm:serie" && !progetto.EArcade()) { Ricorda(); progetto.sensazioni = Sensazioni{}; Avvisa("Sensazioni riportate ai valori di serie"); }
}
