// Gioco d'esempio della fisica avanzata: "Torri in Bilico". Un gioco di piattaforme originale dove
// tutto il percorso si risolve con la fisica: casse da spingere per salire, un'altalena, un masso da
// far rotolare sui nemici, una torre di mattoni e vetri da far crollare con la leva della dinamite,
// anfore che si rompono e lasciano monete, palloni, ghiaccio e barili. E' un punto di partenza:
// si apre nello studio e si cambia tutto.
#include "esempio_fisica.h"
#include "raccolte.h"

namespace {

void Riempi(Mappa& m, int x0, int y0, int x1, int y1, char c) {
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) m.ImpostaCasella(x, y, c);
}

void Metti(Mappa& m, const std::string& tipo, float x, float y) {
    OggettoMappa o;
    o.tipo = tipo; o.x = x; o.y = y;
    m.oggetti.push_back(o);
}

AzioneRegola Az(const std::string& tipo, const std::string& testo = "", float numero = 0) {
    AzioneRegola a; a.tipo = tipo; a.testo = testo; a.numero = numero; return a;
}

Regola Rg(const std::string& chi, const std::string& evento, const std::string& conChi, std::vector<AzioneRegola> azioni) {
    Regola r; r.chi = chi; r.evento = evento; r.conChi = conChi; r.azioni = azioni; return r;
}

}  // namespace

void AggiungiFisicaAlProgetto(ProgettoGioco& p) {
    const Raccolta& r = CreaRaccolta(IndiceRaccolta("Fisica e crolli"), p.stile);
    for (auto& x : r.oggetti) if (!p.Oggetto(x.nome)) p.oggetti.push_back(x);
    for (auto& x : r.scenari) if (!p.TrovaScenario(x.nome)) p.scenari.push_back(x);
    for (auto& x : r.brani) if (!p.TrovaBrano(x.nome)) p.brani.push_back(x);
}

ProgettoGioco CreaTorriInBilico(StileGrafico stile) {
    ProgettoGioco p = NuovoProgetto(Genere::Platform, stile, "Torri in Bilico");
    AggiungiFisicaAlProgetto(p);
    p.mondo.autori = "Mario Petramale";
    Mappa& m = p.mondo.mappe[0];
    m.nome = "Il cantiere";
    m.Nuova(124, 20, Vista::Laterale);
    m.scenarioLibreria = "Cantiere";
    m.brano = "Torri in bilico";
    const float T = (float)TILE;
    const int S = 17;                 // riga del terreno
    const float suolo = S * T;        // y dei piedi sul terreno
    m.partenza = { 3 * T, suolo };

    // 1. La sporgenza: troppo alta per un salto, ci si sale spingendo il cassone contro il muro.
    Riempi(m, 17, 13, 24, S - 1, '#');
    Metti(m, "Cassone", 10 * T, suolo);
    for (int i = 0; i < 4; i++) Metti(m, "Moneta", (18.5f + i * 1.6f) * T, 12 * T - 4);
    Metti(m, "Pallone", 6 * T, suolo);

    // 2. L'altalena: una trave sopra un blocco di pietra, con un sasso su un lato.
    Metti(m, "Blocco di pietra", 31 * T, suolo);
    Metti(m, "Trave", 31 * T, suolo - 12);
    Metti(m, "Sasso", 29.2f * T, suolo - 20);
    for (int i = 0; i < 3; i++) Metti(m, "Moneta", (28.5f + i * 2.5f) * T, 10 * T);

    // 3. Il colle del masso: si sale con un gradino, si spinge giu' il masso e travolge gli slime nella fossa.
    Riempi(m, 36, 14, 36, S - 1, '#');
    Riempi(m, 37, 12, 43, S - 1, '#');
    Riempi(m, 44, S, 50, S + 1, ' ');
    Metti(m, "Masso rotolante", 41 * T, 12 * T);
    Metti(m, "Slime", 45 * T, (S + 2) * T);
    Metti(m, "Slime", 47.5f * T, (S + 2) * T);
    Metti(m, "Slime", 49.5f * T, (S + 2) * T);

    // 4. La torre: lastre di vetro, travi e mattoni; la leva della dinamite la fa crollare.
    Metti(m, "Leva della dinamite", 57 * T, suolo);
    float tx = 63 * T;
    Metti(m, "Lastra di vetro", tx - 26, suolo);
    Metti(m, "Lastra di vetro", tx + 26, suolo);
    Metti(m, "Trave", tx, suolo - 32);
    // muretto di mattoni (24x12) sopra la trave: due file da due, uno in cima
    for (int k = 0; k < 2; k++) Metti(m, "Mattone", tx - 12.5f + k * 25, suolo - 40);
    for (int k = 0; k < 2; k++) Metti(m, "Mattone", tx - 12.5f + k * 25, suolo - 52);
    Metti(m, "Mattone", tx, suolo - 64);
    Metti(m, "Gemma", tx, suolo - 84);
    Metti(m, "Pipistrello", 66 * T, 9 * T);

    // 5. Palloni e piattaforme sospese.
    Riempi(m, 71, 12, 76, 12, '-');
    Metti(m, "Palla di gomma", 72 * T, 12 * T);
    Metti(m, "Pallone", 70 * T, suolo);
    for (int i = 0; i < 4; i++) Metti(m, "Moneta", (71.5f + i * 1.4f) * T, 10 * T);

    // 6. Le anfore sulla mensola: buttale giu', si rompono e lasciano monete.
    Riempi(m, 81, 13, 86, 13, '#');
    for (int i = 0; i < 4; i++) Metti(m, "Anfora", (81.6f + i * 1.3f) * T, 13 * T);
    Metti(m, "Cubo di ghiaccio", 89 * T, suolo);
    Metti(m, "Cubo di ghiaccio", 90 * T, suolo);
    Metti(m, "Cubo di ghiaccio", 89.5f * T, suolo - 16);

    // 7. La piramide di barili e casse: spingi quella in basso e crolla tutto.
    float bx = 99 * T;
    for (int k = 0; k < 3; k++) Metti(m, "Cassa di legno", bx + (k - 1) * 17, suolo);
    for (int k = 0; k < 2; k++) Metti(m, "Cassa di legno", bx - 8.5f + k * 17, suolo - 16);
    Metti(m, "Barile rotolante", bx, suolo - 32);
    Metti(m, "Barile rotolante", 104 * T, suolo);

    // 8. Il traguardo, oltre un muretto da scavalcare con l'ultima cassa.
    Riempi(m, 112, 14, 113, S - 1, '#');
    Metti(m, "Cassone", 108 * T, suolo);
    Metti(m, "Bandiera", 119 * T, suolo);

    // Regole della Logica: la fisica in azione.
    p.regole.push_back(Rg("gioco", "inizio", "", { Az("messaggio", "Spingi le casse, fai rotolare il masso, salta sull'altalena!") }));
    p.regole.push_back(Rg("eroe", "tocca", "Leva della dinamite", { Az("fisica_esplosione", "", 520), Az("messaggio", "BOOM! La torre crolla") }));
    p.regole.push_back(Rg("Lastra di vetro", "si_rompe", "", { Az("punti", "", 50) }));
    p.regole.push_back(Rg("Anfora", "si_rompe", "", { Az("crea", "Moneta", 2) }));
    p.regole.push_back(Rg("Masso rotolante", "urta", "terreno", { Az("scuoti", "", 0.15f) }));
    return p;
}
