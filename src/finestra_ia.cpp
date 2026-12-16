#include "finestra_ia.h"
#include "ui.h"
#include "audio.h"
#include "sistema.h"
#include <algorithm>
#include <cmath>

void FinestraIA::Apri(const ConfigClaude& attuale) {
    bozza = attuale;
    modelli.clear();
    esito.clear();
    cerca = false;
    scorriDx = scorriSx = 0;
}

void FinestraIA::Scegli(int fornitore) {
    if (fornitore == bozza.fornitore) return;
    bozza = ConfigClaude::Per(fornitore);
    modelli.clear();
    esito.clear();
    scorriDx = 0;
    Ui::TogliFuoco();
}

static std::string Pulito(std::string k) {
    while (!k.empty() && (k.back() == ' ' || k.back() == '\n' || k.back() == '\r' || k.back() == '\t')) k.pop_back();
    while (!k.empty() && (k[0] == ' ' || k[0] == '\t')) k.erase(0, 1);
    return k;
}

bool FinestraIA::Disegna(Rectangle r, ConfigClaude& cfg, bool occupato, std::string& avviso) {
    float s = Ui::S();
    bool scelta = false;
    const auto& tutti = FornitoriIA();
    if (bozza.fornitore < 0 || bozza.fornitore >= (int)tutti.size()) bozza = cfg;

    // Risposta di "Trova modelli".
    if (cerca) {
        tCerca += GetFrameTime();
        int st = HttpStato();
        if (st == 2 || st == 3) {
            cerca = false;
            std::string corpo = HttpRisposta(), errore;
            if (st == 2 && LeggiElencoModelli(bozza, corpo, modelli, errore)) {
                esitoBuono = true;
                esito = "Collegamento riuscito: " + std::to_string(modelli.size()) + (modelli.size() == 1 ? " modello" : " modelli") + ". Clicca quello da usare.";
                if (bozza.modello.empty() || std::find(modelli.begin(), modelli.end(), bozza.modello) == modelli.end()) {
                    if (bozza.Locale() || bozza.modello.empty()) bozza.modello = modelli[0];
                }
                gAudio.Suona(Effetto::Gemma, 0.5f);
            } else {
                esitoBuono = false;
                ChatClaude finta;
                finta.usata = bozza;
                esito = st == 2 ? errore : finta.ErroreLeggibile();
                if (st == 3 && esito.find("il server non risponde") != std::string::npos && !bozza.Locale())
                    esito = "Il server non risponde: controlla internet e l'indirizzo.";
            }
        }
    }

    Ui::TestoForte("Intelligenza artificiale", r.x, r.y, Ui::Accento(), (int)(26 * s));
    float y0 = r.y + 40 * s;
    Ui::TestoACapo("Scegli chi ti aiuta in ogni sezione. Le IA sul tuo computer sono gratis e funzionano senza internet; "
                   "quelle su internet hanno un piano gratuito con una chiave personale.",
                   r.x, y0, r.width, Ui::TestoSpento(), Ui::TP());
    y0 += Ui::TestoACapo("Scegli chi ti aiuta in ogni sezione. Le IA sul tuo computer sono gratis e funzionano senza internet; "
                         "quelle su internet hanno un piano gratuito con una chiave personale.",
                         0, 0, r.width, WHITE, Ui::TP(), false) + 10 * s;

    // --- Colonna sinistra: i fornitori -----------------------------------------------------------
    float lw = std::max(230 * s, std::min(330 * s, r.width * 0.36f));
    Rectangle sx = { r.x, y0, lw, r.y + r.height - y0 };
    DrawRectangleRounded(sx, 0.03f, 6, Hex(0x10132c));
    struct Gruppo { const char* titolo; const char* id; };
    const Gruppo gruppi[] = { { "A PAGAMENTO", "pagamento" }, { "GRATIS SUL TUO COMPUTER", "locale" }, { "GRATIS SU INTERNET", "gratis" } };
    float hb = 30 * s, tot = 0;
    for (auto& g : gruppi) {
        tot += 26 * s;
        for (auto& f : tutti) if (std::string(f.gruppo) == g.id) tot += hb + 4 * s;
        tot += 6 * s;
    }
    if (Ui::MouseSu(sx)) scorriSx -= GetMouseWheelMove() * 40 * s;
    scorriSx = Limita(scorriSx, 0, std::max(0.0f, tot + 12 * s - sx.height));
    Ui::Ritaglia((int)sx.x, (int)sx.y, (int)sx.width, (int)sx.height);
    float y = sx.y + 8 * s - scorriSx;
    for (auto& g : gruppi) {
        Ui::Testo(g.titolo, sx.x + 10 * s, y + 4 * s, Ui::TestoSpento(), (int)(12 * s));
        y += 26 * s;
        for (int i = 0; i < (int)tutti.size(); i++) {
            if (std::string(tutti[i].gruppo) != g.id) continue;
            Rectangle b = { sx.x + 8 * s, y, sx.width - 16 * s, hb };
            bool visibile = b.y + b.height > sx.y && b.y < sx.y + sx.height;
            if (Ui::Pulsante(b, tutti[i].nome, bozza.fornitore == i) && visibile && Ui::MouseSu(sx)) Scegli(i);
            if (cfg.fornitore == i) DrawCircle((int)(b.x + 10 * s), (int)(b.y + b.height / 2), 4 * s, Hex(0x7ee0a0));
            y += hb + 4 * s;
        }
        y += 6 * s;
    }
    Ui::FineRitaglio();

    // --- Colonna destra: come si prepara e impostazioni ------------------------------------------
    const FornitoreIA& f = bozza.F();
    Rectangle dx = { sx.x + sx.width + 16 * s, y0, r.x + r.width - (sx.x + sx.width + 16 * s), sx.height };
    float x = dx.x, w = dx.width - 10 * s, h = 32 * s;   // a destra resta posto per la barra di scorrimento
    float hPiede = h + 12 * s;   // pulsanti in fondo, sempre visibili
    Rectangle area = { dx.x, dx.y, dx.width, dx.height - hPiede };
    if (Ui::MouseSu(area)) scorriDx -= GetMouseWheelMove() * 40 * s;
    Ui::Ritaglia((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    y = area.y - scorriDx;
    float inizio = y;
    Ui::TestoForte(f.nome, x, y, WHITE, (int)(20 * s));
    y += 30 * s;
    std::string gr = std::string(f.gruppo) == "locale" ? "GRATIS - SUL TUO COMPUTER, SENZA INTERNET" :
                     std::string(f.gruppo) == "gratis" ? "GRATIS SU INTERNET - SERVE UNA CHIAVE GRATUITA" : "A PAGAMENTO - SERVE UNA CHIAVE";
    Color cg = std::string(f.gruppo) == "pagamento" ? Hex(0xffaa6a) : Hex(0x7ee0a0);
    float hg = Ui::TestoACapo(gr, x, y, w, cg, (int)(12 * s));
    y += hg + 4 * s;
    y += Ui::TestoACapo(f.guida, x, y, w, Ui::TestoChiaro(), Ui::TP()) + 4 * s;
    if (f.sito[0]) { y += Ui::TestoACapo(std::string("Sito: ") + f.sito, x, y, w, Ui::Accento(), Ui::TP()) + 8 * s; }
    else y += 8 * s;

    float le = std::min(120 * s, w * 0.3f);
    // Indirizzo
    Ui::Testo("Indirizzo", x, y + (h - Ui::TP()) / 2, Ui::TestoSpento(), Ui::TP());
    Ui::Campo("ia_url", { x + le, y, w - le, h }, bozza.url, 300);
    y += h + 8 * s;
    // Chiave
    bool chiaveFacoltativa = !f.serveChiave && f.api != ApiIA::Anthropic;
    Ui::Testo(chiaveFacoltativa ? "Chiave (se serve)" : "Chiave", x, y + (h - Ui::TP()) / 2, Ui::TestoSpento(), Ui::TP());
    {
        std::string prima = bozza.chiave;
        Ui::Campo("ia_chiave", { x + le, y, w - le, h }, bozza.chiave, 400);
        if (bozza.chiave != prima) bozza.chiave = Pulito(bozza.chiave);
    }
    y += h + 8 * s;
    // Modello
    Ui::Testo("Modello", x, y + (h - Ui::TP()) / 2, Ui::TestoSpento(), Ui::TP());
    float wb = std::min(170 * s, (w - le) * 0.42f);
    Ui::Campo("ia_modello", { x + le, y, w - le - wb - 6 * s, h }, bozza.modello, 200);
    bool puoCercare = !occupato && !cerca && (!f.serveChiave || !bozza.chiave.empty());
    Ui::Aiuto("Si collega all'IA e mostra i modelli che puoi usare: serve anche per controllare che tutto funzioni.");
    if (Ui::Pulsante({ x + w - wb, y, wb, h }, cerca ? "Cerco..." : "Trova modelli", true, puoCercare)) {
        if (f.serveChiave && bozza.chiave.empty()) { esito = "Prima incolla la chiave."; esitoBuono = false; }
        else { AvviaElencoModelli(bozza); cerca = true; tCerca = 0; esito.clear(); modelli.clear(); }
    }
    y += h + 8 * s;
    if (occupato && !cerca) { y += Ui::TestoACapo("L'IA sta rispondendo a una richiesta: aspetta che finisca per cercare i modelli.", x, y, w, Ui::TestoSpento(), Ui::TP()) + 6 * s; }
    if (cerca) { Ui::Testo(TextFormat("Mi collego... %.0fs", tCerca), x, y, Ui::Accento(), Ui::TP()); y += 24 * s; }
    if (!esito.empty()) y += Ui::TestoACapo(esito, x, y, w, esitoBuono ? Hex(0x7ee0a0) : Hex(0xff8a6a), Ui::TP()) + 8 * s;
    // Elenco dei modelli trovati: due colonne di pulsanti.
    if (!modelli.empty()) {
        int col = w > 520 * s ? 2 : 1;
        float bw = (w - (col - 1) * 6 * s) / col, bh = 28 * s;
        for (size_t i = 0; i < modelli.size(); i++) {
            Rectangle b = { x + (i % col) * (bw + 6 * s), y + (i / col) * (bh + 4 * s), bw, bh };
            bool visibile = b.y + b.height > area.y && b.y < area.y + area.height;
            if (Ui::Pulsante(b, modelli[i], bozza.modello == modelli[i]) && visibile && Ui::MouseSu(area)) bozza.modello = modelli[i];
        }
        y += ((modelli.size() + col - 1) / col) * (bh + 4 * s) + 6 * s;
    }
    if (bozza.Locale())
        y += Ui::TestoACapo("Consiglio: con 8 GB di memoria usa modelli da 3-4 miliardi di parametri (es. qwen3:4b, gemma3:4b); "
                            "con 16 GB o una scheda video anche da 7-14 miliardi. I modelli piccoli sbagliano di piu' le richieste "
                            "complicate: chiedi una cosa alla volta.", x, y, w, Ui::TestoSpento(), Ui::TP()) + 6 * s;
    float totDx = y + scorriDx - inizio;
    Ui::FineRitaglio();
    scorriDx = Limita(scorriDx, 0, std::max(0.0f, totDx - area.height));
    if (totDx > area.height) {   // barra di scorrimento
        float k = area.height / totDx;
        DrawRectangleRounded({ area.x + area.width - 4 * s, area.y + (scorriDx / totDx) * area.height, 4 * s, area.height * k }, 1, 4, Hex(0x5a64b0));
    }

    // Piede: stato e "Usa questa IA".
    float py = dx.y + dx.height - h;
    std::string manca = bozza.CosaManca();
    bool inUso = cfg.fornitore == bozza.fornitore;
    std::string stato = !manca.empty() ? "Per usarla " + manca : inUso ? "In uso: " + cfg.Nome() : "Pronta: " + bozza.Nome();
    float wu = std::min(200 * s, w * 0.45f);
    Ui::Testo(stato, x, py + (h - Ui::TP()) / 2, manca.empty() ? Hex(0x7ee0a0) : Hex(0xffaa6a), Ui::TP());
    if (Ui::Pulsante({ x + w - wu, py, wu, h }, "Usa questa IA", true, manca.empty() || f.api == ApiIA::Anthropic)) {
        ConfigClaude nuova = bozza;
        nuova.url = Pulito(nuova.url);
        nuova.modello = Pulito(nuova.modello);
        std::string errore;
        if (f.api == ApiIA::Anthropic && !nuova.chiave.empty() && nuova.chiave.rfind("sk-ant-", 0) != 0) avviso = "La chiave di Claude deve iniziare con sk-ant-";
        else if (!nuova.Salva(errore)) avviso = "Non riesco a salvare: " + errore;
        else {
            cfg = nuova;
            scelta = true;
            avviso = cfg.Pronta() ? "Ora ti aiuta " + cfg.Nome() + " in ogni sezione!" : "Scelta salvata: " + cfg.CosaManca();
            gAudio.Suona(Effetto::Gemma);
        }
    }
    return scelta;
}
