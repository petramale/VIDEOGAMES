// Logica > Scrivi con le Frasi: il foglio del mini linguaggio delle interazioni.
//   a sinistra  il foglio (numeri di riga, parole colorate, righe sbagliate segnate) e sotto gli errori
//               spiegati in italiano, con "Correggi" quando la correzione e' sicura;
//   a destra    l'IA sempre accanto (corregge, spiega la regola, scrive quello che chiedi; l'aiuto automatico
//               spiega da solo gli errori quando ti fermi), gli esempi pronti e i modelli da inserire.
// Ogni modifica traduce subito il foglio nelle regole della Logica (CompilaFrasi): valgono nella prova F5 e negli .exe.
#include "officina.h"
#include "audio.h"
#include "ui.h"
#include <algorithm>

namespace {

Color ColoreParola(ParolaFrasi t) {
    switch (t) {
        case ParolaFrasi::Chiave: return Hex(0x5ec8ff);
        case ParolaFrasi::Azione: return Hex(0x7ee07e);
        case ParolaFrasi::Numero: return Hex(0xffd23f);
        case ParolaFrasi::Testo: return Hex(0xffa86a);
        case ParolaFrasi::Commento: return Hex(0x6f78a0);
        case ParolaFrasi::Simbolo: return Hex(0xb0b8e0);
        case ParolaFrasi::Nome: return Hex(0xf4d8ff);
        default: return Hex(0xd8dcf0);
    }
}

struct Modello { const char* titolo; const char* testo; };
const std::vector<Modello>& Modelli() {
    static const std::vector<Modello> v = {
        { "when hero touches ...", "when hero touches Cassa:\n    " },
        { "when ... touches ... (due oggetti)", "when Cassa touches Interruttore:\n    " },
        { "when an enemy touches ...", "when an enemy touches Trappola:\n    " },
        { "when hero picks up ...", "when hero picks up Moneta:\n    " },
        { "when ... is defeated", "when Drago is defeated:\n    " },
        { "when map ... starts", "when map Grotta Blu starts:\n    " },
        { "when key ... is pressed", "when key E is pressed:\n    " },
        { "every ... seconds", "every 5 seconds:\n    " },
        { "when monete >= 10", "when monete >= 10:\n    " },
        { "... if monete >= 10", " if monete >= 10" },
        { "play (un suono)", "play Colpo" },
        { "say \"...\" (un messaggio)", "say \"Ciao!\"" },
        { "score +10 / hearts -1", "score +10" },
        { "open (una porta)", "open Porta Rossa" },
        { "remove it (toglie)", "remove it" },
        { "push it right (spinge)", "push it right 300" },
        { "spawn (crea)", "spawn Pipistrello 2" },
        { "go to map", "go to map Grotta Blu" },
        { "effect explosion", "effect explosion" },
        { "flee it for 3 seconds", "flee it for 3 seconds" },
        { "win / game over", "win" },
    };
    return v;
}

// Le righe della regola in cui sta il cursore: da "when" fino alla regola dopo.
std::string RegolaAlCursore(const std::string& testo, int riga, int& da) {
    std::vector<std::string> r;
    size_t a = 0;
    while (true) {
        size_t b = testo.find('\n', a);
        r.push_back(testo.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos) break;
        a = b + 1;
    }
    auto Inizio = [&](int i) {
        size_t k = r[i].find_first_not_of(' ');
        if (k == std::string::npos) return false;
        std::string w = r[i].substr(k, 6);
        for (auto& c : w) c = (char)std::tolower((unsigned char)c);
        return w.rfind("when", 0) == 0 || w.rfind("every", 0) == 0 || w.rfind("while", 0) == 0;
    };
    riga = std::max(0, std::min(riga, (int)r.size() - 1));
    int i = riga;
    while (i > 0 && !Inizio(i)) i--;
    da = i;
    std::string t = r[i];
    for (int k = i + 1; k < (int)r.size() && !Inizio(k); k++) t += "\n" + r[k];
    return t;
}

} // namespace

void Officina::ApriFoglioFrasi(int riga) {
    if (sezione != Sezione::Logica) Vai(Sezione::Logica);
    schedaLogica = 1;
    if (progetto.frasi != frasiFoglio) { foglio.Imposta(progetto.frasi); frasiFoglio = progetto.frasi; }
    if (riga >= 0) foglio.VaiA(riga);
    foglio.Fuoco();
}

int Officina::RigaFrasiDellaRegola(int indice) {
    int k = 0;
    for (int i = 0; i < indice && i < (int)progetto.regole.size(); i++) k += progetto.regole[i].gruppo == "frasi";
    RisultatoFrasi r = TraduciFrasi(progetto.frasi, progetto);
    return k < (int)r.rigaRegola.size() ? r.rigaRegola[k] : 0;
}

void Officina::FrasiCambiate() {
    if (!frasiRicordato) { Ricorda(); frasiRicordato = true; }   // un punto di Gioco > Annulla per ogni tratto di scrittura
    progetto.frasi = foglio.Testo();
    frasiFoglio = progetto.frasi;
    esitoFrasi = CompilaFrasi(progetto);
    tEsitoFrasi = 0;
    Modificato();
}

void Officina::SpostaRegoleNelFoglio() {
    std::string t;
    std::vector<Regola> restano;
    int n = 0;
    for (auto& r : progetto.regole) {
        if (r.gruppo.empty()) { t += RegolaInFrasi(r) + "\n"; n++; }
        else restano.push_back(r);
    }
    if (!n) { Avvisa("Non ci sono regole fatte con i menu da spostare (quelle degli effetti speciali restano nella loro sezione)"); ApriFoglioFrasi(); return; }
    Ricorda();
    progetto.regole = restano;
    std::string prima = progetto.frasi;
    while (!prima.empty() && (prima.back() == '\n' || prima.back() == ' ')) prima.pop_back();
    progetto.frasi = (prima.empty() ? std::string() : prima + "\n\n") + "# Regole spostate dai menu\n" + t;
    esitoFrasi = CompilaFrasi(progetto);
    Modificato();
    selRegola = 0;
    ApriFoglioFrasi();
    Avvisa(TextFormat("%d regole spostate nel foglio delle Frasi", n));
}

void Officina::ScriviFrasi(Rectangle r, float dt) {
    float s = Ui::S();
    // il foglio segue il progetto (Annulla, IA, gioco aperto...)
    if (progetto.frasi != frasiFoglio) {
        foglio.Imposta(progetto.frasi);
        frasiFoglio = progetto.frasi;
        esitoFrasi = TraduciFrasi(progetto.frasi, progetto);
    }
    tEsitoFrasi += dt;
    if (tEsitoFrasi > 0.5f) { esitoFrasi = TraduciFrasi(progetto.frasi, progetto); tEsitoFrasi = 0; }   // i nomi possono cambiare altrove
    if (foglio.tFermo > 4 || !foglio.HaFuoco()) frasiRicordato = false;

    float dxW = std::min(330 * s, r.width * 0.3f);
    Rectangle dx = { r.x + r.width - dxW, r.y, dxW, r.height };
    Rectangle sx = { r.x, r.y, r.width - dxW, r.height };
    float pad = 12 * s;

    // --- intestazione del foglio ---
    float y = sx.y + 8 * s;
    Ui::TestoForte("Frasi", sx.x + pad, y, WHITE, (int)(20 * s));
    int gravi = esitoFrasi.Gravi(), avvisi = (int)esitoFrasi.errori.size() - gravi;
    float x = sx.x + pad + Ui::LarghezzaForte("Frasi", (int)(20 * s)) + 16 * s;
    auto Conta = [&](const std::string& t, Color c) { Ui::Testo(t, x, y + 4 * s, c, Ui::TP()); x += Ui::Larghezza(t, Ui::TP()) + 14 * s; };
    Conta(TextFormat("%d regole attive", (int)esitoFrasi.regole.size()), Hex(0x7ee07e));
    if (gravi) Conta(TextFormat("%d %s", gravi, gravi == 1 ? "errore" : "errori"), Hex(0xff7a7a));
    if (avvisi) Conta(TextFormat("%d %s", avvisi, avvisi == 1 ? "avviso" : "avvisi"), Hex(0xffd23f));
    int menu = 0;
    for (auto& rg : progetto.regole) menu += rg.gruppo.empty();
    {
        float bw = 190 * s;
        Ui::Aiuto("Mostra (sotto il foglio) le regole fatte con i menu, scritte come Frasi. Da li' puoi spostarle nel foglio.");
        if (Ui::Pulsante({ sx.x + sx.width - pad - bw, y - 2 * s, bw, 28 * s }, TextFormat("Regole dei menu (%d)", menu), vediRegoleMenu)) vediRegoleMenu = !vediRegoleMenu;
    }
    y += 34 * s;

    // --- il foglio ---
    float hSotto = std::max(110 * s, sx.height * (vediRegoleMenu ? 0.38f : 0.26f));
    Rectangle rf = { sx.x + pad, y, sx.width - 2 * pad, sx.y + sx.height - y - hSotto - 10 * s };
    std::vector<int> segni;
    for (auto& e : esitoFrasi.errori) {
        if (e.riga >= (int)segni.size()) segni.resize(e.riga + 1, 0);
        segni[e.riga] = std::max(segni[e.riga], e.grave ? 2 : 1);
    }
    static std::vector<std::string> completa;
    static float tCompleta = 99;
    tCompleta += dt;
    if (tCompleta > 1) { completa = ParoleDaCompletare(progetto); tCompleta = 0; }
    const ProgettoGioco* pp = &progetto;
    bool cambiato = foglio.Disegna(rf, [pp](const std::string& riga) {
        std::vector<PezzoColorato> v;
        for (auto& p : ColoraFrasi(riga, pp)) v.push_back({ p.inizio, p.fine, ColoreParola(p.tipo) });
        return v;
    }, segni, completa);
    if (cambiato) FrasiCambiate();
    // il foglio vuoto: due righe per cominciare
    if (progetto.frasi.empty() && !foglio.HaFuoco()) {
        Ui::TestoACapo("Il foglio e' vuoto. Clicca qui e scrivi, per esempio:\n\nwhen hero touches Cassa:\n    play Colpo\n    score +10\n\n"
                       "oppure scegli un esempio pronto a destra, o chiedi all'IA di scriverlo per te.",
                       rf.x + 70 * s, rf.y + 16 * s, rf.width - 100 * s, Ui::TestoSpento(), Ui::T());
    }
    // fermando il mouse su una riga sbagliata si legge l'errore
    int rm = foglio.RigaSottoMouse();
    if (rm >= 0 && rm < (int)segni.size() && segni[rm]) {
        std::string t;
        for (auto& e : esitoFrasi.errori) if (e.riga == rm) t += (t.empty() ? "" : "\n") + e.messaggio;
        Ui::Suggerimento(rf, t);
    }

    // --- sotto: errori oppure regole dei menu ---
    Rectangle rs = { sx.x + pad, rf.y + rf.height + 10 * s, sx.width - 2 * pad, hSotto };
    DrawRectangleRec(rs, Hex(0x10132c));
    DrawRectangleLinesEx(rs, 1, Ui::Bordo());
    float ey = rs.y + 8 * s;
    if (vediRegoleMenu) {
        Ui::Testo("REGOLE FATTE CON I MENU, SCRITTE COME FRASI (si cambiano nei menu)", rs.x + 10 * s, ey, Ui::Accento(), Ui::TP());
        float bw = 210 * s;
        if (Ui::Pulsante({ rs.x + rs.width - bw - 8 * s, ey - 4 * s, bw, 26 * s }, "Sposta tutte nel foglio", false, menu > 0)) SpostaRegoleNelFoglio();
        ey += 28 * s;
        Ui::Ritaglia((int)rs.x, (int)ey, (int)rs.width, (int)(rs.y + rs.height - ey - 4 * s));
        if (Ui::MouseSu(rs)) scorriErroriFrasi -= GetMouseWheelMove() * 40 * s;
        float yy = ey - scorriErroriFrasi;
        float tot = 0;
        for (auto& rg : progetto.regole) {
            if (!rg.gruppo.empty() && rg.gruppo != "frasi" && rg.gruppo.rfind("effetto", 0) != 0) continue;
            if (rg.gruppo == "frasi") continue;
            std::string t = (rg.gruppo.rfind("effetto", 0) == 0 ? "# (effetti speciali > interazioni)\n" : "") + RegolaInFrasi(rg);
            size_t a = 0;
            while (a < t.size()) {
                size_t f = t.find('\n', a);
                if (f == std::string::npos) f = t.size();
                std::string riga = t.substr(a, f - a);
                Ui::TestoAdattato(riga, rs.x + 14 * s, yy, rs.width - 28 * s, riga.rfind("#", 0) == 0 ? Hex(0x6f78a0) : Hex(0xaab0d0), Ui::TP());
                yy += Ui::TP() * 1.5f; tot += Ui::TP() * 1.5f;
                a = f + 1;
            }
            yy += 6 * s; tot += 6 * s;
        }
        if (tot == 0) Ui::Testo("Nessuna regola fatta con i menu.", rs.x + 14 * s, yy, Ui::TestoSpento(), Ui::TP());
        Ui::FineRitaglio();
        scorriErroriFrasi = std::max(0.0f, std::min(scorriErroriFrasi, tot - (rs.height - 40 * s)));
    } else {
        if (esitoFrasi.errori.empty()) {
            Ui::Testo("Nessun errore", rs.x + 10 * s, ey, Hex(0x7ee07e), Ui::TP());
            ey += 24 * s;
            Ui::TestoACapo(esitoFrasi.regole.empty() ? "Scrivi una regola: comincia con when, every o while e finisci la riga con i due punti."
                                                     : "Tutte le regole del foglio sono attive: premi Prova (F5) per vederle nel gioco.",
                           rs.x + 10 * s, ey, rs.width - 20 * s, Ui::TestoSpento(), Ui::TP());
        } else {
            Ui::Testo("ERRORI E AVVISI (clic = vai alla riga)", rs.x + 10 * s, ey, Ui::Accento(), Ui::TP());
            ey += 24 * s;
            Ui::Ritaglia((int)rs.x, (int)ey, (int)rs.width, (int)(rs.y + rs.height - ey - 4 * s));
            if (Ui::MouseSu(rs)) scorriErroriFrasi -= GetMouseWheelMove() * 40 * s;
            float yy = ey - scorriErroriFrasi, tot = 0;
            int correggi = -1;
            for (size_t i = 0; i < esitoFrasi.errori.size(); i++) {
                const ErroreFrasi& e = esitoFrasi.errori[i];
                float bw = e.correzione.empty() ? 0 : 96 * s;
                std::string t = TextFormat("Riga %d: ", e.riga + 1) + e.messaggio;
                float h = Ui::TestoACapo(t, 0, 0, rs.width - 40 * s - bw, WHITE, Ui::TP(), false) + 10 * s;
                h = std::max(h, 30 * s);
                Rectangle q = { rs.x + 6 * s, yy, rs.width - 12 * s, h };
                bool sopra = Ui::MouseSu(q) && yy + h > ey && yy < rs.y + rs.height;
                if (sopra) DrawRectangleRec(q, Hex(0x1c2150));
                DrawCircleV({ q.x + 10 * s, yy + 12 * s }, 4.5f * s, e.grave ? Hex(0xff5a5a) : Hex(0xffd23f));
                Ui::TestoACapo(t, q.x + 22 * s, yy + 5 * s, rs.width - 40 * s - bw, e.grave ? Hex(0xffc8c8) : Hex(0xffe9a8), Ui::TP());
                if (!e.correzione.empty()) {
                    Ui::Aiuto("Mette nella riga " + std::to_string(e.riga + 1) + ": " + e.correzione);
                    if (Ui::Pulsante({ q.x + q.width - bw - 4 * s, yy + 3 * s, bw, 26 * s }, "Correggi", true)) correggi = (int)i;
                } else if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) foglio.VaiA(e.riga), foglio.Fuoco();
                yy += h + 4 * s; tot += h + 4 * s;
            }
            Ui::FineRitaglio();
            scorriErroriFrasi = std::max(0.0f, std::min(scorriErroriFrasi, tot - (rs.y + rs.height - ey - 8 * s)));
            if (correggi >= 0) {
                ErroreFrasi e = esitoFrasi.errori[correggi];
                foglio.SostituisciRiga(e.riga, e.correzione);
                FrasiCambiate();
                gAudio.Suona(Effetto::Gemma, 0.5f);
            }
        }
    }

    // --- a destra: IA, esempi, modelli ---
    DrawRectangleRec(dx, Ui::Pannello());
    DrawLineEx({ dx.x, dx.y }, { dx.x, dx.y + dx.height }, 1, Ui::Bordo());
    float px = dx.x + pad, pw = dx.width - 2 * pad, py = dx.y + 10 * s, h = 30 * s;
    Ui::Testo("L'IA ACCANTO AL FOGLIO", px, py, Ui::Accento(), Ui::TP());
    py += 22 * s;
    if (!cfg.Pronta()) {
        py += Ui::TestoACapo("Scegli un'IA (Claude, oppure una gratuita sul tuo computer o su internet) e ti aiuta mentre scrivi.", px, py, pw, Ui::TestoSpento(), Ui::TP()) + 6 * s;
        if (Ui::Pulsante({ px, py, pw, h }, "Scegli l'IA", true)) ApriFinestraIA();
        py += h + 10 * s;
    } else {
        Ui::TestoAdattato(chatInAttesa ? cfg.Sigla() + " sta pensando..." : cfg.Nome() + " e' pronta: risponde nella chat a destra.", px, py, pw,
                          chatInAttesa ? Hex(0xffd23f) : Ui::TestoSpento(), Ui::TP());
        py += 22 * s;
        Ui::Aiuto("Quando ti fermi su un errore per qualche secondo, l'IA lo spiega da sola e propone la riga giusta (senza cambiare il foglio).");
        Ui::Interruttore({ px, py, pw, 26 * s }, "Aiuto automatico sugli errori", iaFrasiAuto);
        py += 32 * s;
        bool libera = !chatInAttesa;
        Ui::Aiuto("L'IA corregge le righe sbagliate del foglio e ti spiega cosa non andava. Gioco > Annulla per tornare indietro.");
        if (Ui::Pulsante({ px, py, pw, h }, "Correggi gli errori", gravi > 0 || avvisi > 0, libera && !esitoFrasi.errori.empty())) {
            chatAperta = true;
            InviaChat("Correggi gli errori del foglio delle Frasi (cambia solo le righe sbagliate) e spiegami in parole semplici cosa era sbagliato.");
        }
        py += h + 6 * s;
        int da = 0;
        std::string regola = RegolaAlCursore(progetto.frasi, foglio.Riga(), da);
        Ui::Aiuto("L'IA ti spiega in italiano semplice la regola dove sta il cursore.");
        if (Ui::Pulsante({ px, py, pw, h }, "Spiega la regola qui", false, libera && !progetto.frasi.empty())) {
            chatAperta = true;
            InviaChat("Spiegami in parole semplici cosa fa questa regola del foglio delle Frasi (riga " + std::to_string(da + 1) +
                      ") e quando scatta nel gioco. Non cambiare niente.\n" + regola);
        }
        py += h + 8 * s;
        Ui::Testo("Chiedi all'IA di scrivere:", px, py, Ui::TestoSpento(), Ui::TP());
        py += 20 * s;
        bool invio = Ui::Campo("frasi_ia", { px, py, pw, h }, bozzaFrasiIA, 400) && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER));
        if (Ui::Fuoco() != "frasi_ia" && bozzaFrasiIA.empty())
            Ui::TestoAdattato("es. la leva accende il fuoco per 10 s", px + 8 * s, py + (h - Ui::TP()) / 2, pw - 16 * s, Hex(0x6f78a0), Ui::TP());
        py += h + 6 * s;
        if ((Ui::Pulsante({ px, py, pw, h }, "Scrivi nel foglio", true, libera && !bozzaFrasiIA.empty()) || invio) && !bozzaFrasiIA.empty() && libera) {
            chatAperta = true;
            InviaChat("Scrivi nel foglio delle Frasi (aggiungi in fondo, usa i nomi che ci sono nel gioco): " + bozzaFrasiIA);
            bozzaFrasiIA.clear();
        }
        py += h + 12 * s;
        // l'aiuto automatico: un errore fermo da qualche secondo -> l'IA lo spiega (una volta per errore)
        if (iaFrasiAuto && libera && gravi > 0 && foglio.tFermo > 4) {
            std::string firma;
            for (auto& e : esitoFrasi.errori) if (e.grave) firma += std::to_string(e.riga) + e.messaggio + "|";
            if (firma != firmaAutoIA) {
                firmaAutoIA = firma;
                std::string elenco;
                for (auto& e : esitoFrasi.errori) if (e.grave) elenco += TextFormat("riga %d: ", e.riga + 1) + e.messaggio + "\n";
                chatAperta = true;
                InviaChat("[Aiuto automatico] Nel foglio delle Frasi ci sono questi errori:\n" + elenco +
                          "Spiegameli in due righe semplici e scrivi nella risposta come va scritta la riga giusta. NON cambiare il foglio (nessuna azione).");
            }
        }
    }

    // esempi e modelli (scorrono)
    DrawLineEx({ dx.x + pad, py }, { dx.x + dx.width - pad, py }, 1, Ui::Bordo());
    py += 8 * s;
    Rectangle lista = { dx.x, py, dx.width, dx.y + dx.height - py };
    Ui::Ritaglia((int)lista.x, (int)lista.y, (int)lista.width, (int)lista.height);
    if (Ui::MouseSu(lista)) scorriAiutiFrasi -= GetMouseWheelMove() * 50 * s;
    float ly = lista.y - scorriAiutiFrasi, inizio = ly;
    Ui::Testo("ESEMPI PRONTI (clic = aggiungi in fondo)", px, ly, Ui::Accento(), Ui::TP());
    ly += 22 * s;
    for (auto& e : EsempiFrasi()) {
        Ui::Aiuto(e.testo);
        if (Ui::Pulsante({ px, ly, pw, 28 * s }, e.titolo) && ly + 28 * s > lista.y) {
            foglio.Aggiungi(e.testo);
            FrasiCambiate();
            foglio.Fuoco();
            Avvisa("Esempio aggiunto in fondo al foglio: cambia i nomi con quelli del tuo gioco");
        }
        ly += 32 * s;
    }
    ly += 10 * s;
    Ui::Testo("MODELLI (clic = scrivi dove c'e' il cursore)", px, ly, Ui::Accento(), Ui::TP());
    ly += 22 * s;
    for (auto& m : Modelli()) {
        Ui::Aiuto(std::string("Scrive nel foglio: ") + m.testo);
        if (Ui::Pulsante({ px, ly, pw, 26 * s }, m.titolo) && ly + 26 * s > lista.y) {
            foglio.Inserisci(m.testo);
            FrasiCambiate();
            foglio.Fuoco();
        }
        ly += 30 * s;
    }
    ly += 10 * s;
    ly += Ui::TestoACapo("Le parole delle Frasi sono in inglese, i nomi sono quelli del tuo gioco. Mentre scrivi, Tab completa la parola. "
                         "Le regole valgono subito: premi Prova (F5). Il manuale (capitolo Frasi) ha l'elenco completo.",
                         px, ly, pw, Ui::TestoSpento(), Ui::TP()) + 10 * s;
    Ui::FineRitaglio();
    scorriAiutiFrasi = std::max(0.0f, std::min(scorriAiutiFrasi, (ly - inizio) - lista.height + 10 * s));
}
