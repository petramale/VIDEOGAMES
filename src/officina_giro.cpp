// Giro di prova delle schermate: lo studio passa da solo per ogni sezione, scheda e finestra,
// cosi' si possono fotografare tutte e controllare che nessuna scritta sia coperta o tagliata
// (StudioVideogiochi --giro-foto cartella [larghezza altezza]).
#include "officina.h"
#include "arcade.h"
#include "ui.h"
#include "platform_tre.h"
#include "immagini.h"

bool Officina::PassoGiro(int i, std::string& nome) {
    struct Passo { std::string nome; std::function<void()> fai; };
    std::vector<Passo> passi;
    auto Pulisci = [this]() { finestra = 0; menuAperto = -1; chatAperta = true; Ui::TogliFuoco(); guidaArcade = false; tAvviso = 0; editorMondo.TogliAvviso(); };
    auto Sez = [&](const std::string& n, Sezione z, std::function<void()> extra = nullptr) {
        passi.push_back({ n, [this, z, extra, Pulisci]() { Pulisci(); Vai(z); if (extra) extra(); } });
    };
    // Prima un gioco ricco (il grande platform di Lumina): nomi lunghi, tante regole e personaggi.
    passi.push_back({ "lumina-home", [this, Pulisci]() {
        Pulisci();
        progetto = piatt::CreaLumina();
        percorso.clear();
        selPersonaggio = selOggetto = selScenario = selCasella = selBrano = selEffetto = selRegola = 0;
        for (auto& im : progetto.immagini) AggiungiFileImmagine(im.first, im.second);
        annulla.clear(); ripeti.clear();
        editorDisegno.Chiudi();
        editorMondo.Apri(progetto.mondo, "", "");
        LibreriaCambiata();
        Vai(Sezione::Home);
    } });
    Sez("mondi", Sezione::Mondi);
    Sez("personaggi", Sezione::Personaggi);
    Sez("oggetti", Sezione::Oggetti);
    Sez("animazioni", Sezione::Animazioni);
    Sez("scenari", Sezione::Scenari, [this]() { schedaScenari = 0; });
    Sez("scenari-caselle", Sezione::Scenari, [this]() { schedaScenari = 1; });
    Sez("effetti-speciali", Sezione::Effetti);
    Sez("audio-musica", Sezione::Audio, [this]() { schedaAudio = 0; });
    Sez("audio-effetti", Sezione::Audio, [this]() { schedaAudio = 1; });
    Sez("audio-eventi", Sezione::Audio, [this]() { schedaAudio = 2; });
    Sez("logica", Sezione::Logica, [this]() { schedaLogica = 0; });
    // Il foglio delle Frasi: vuoto, pieno (con un errore e un avviso), con le regole dei menu, e una sua regola vista dai menu.
    Sez("frasi-vuoto", Sezione::Logica, [this]() { schedaLogica = 1; vediRegoleMenu = false; progetto.frasi.clear(); CompilaFrasi(progetto); });
    auto Pieno = [this]() {
        std::string ogg = progetto.oggetti.size() > 1 ? progetto.oggetti[1].nome : "Cassa", ogg2 = progetto.oggetti.size() > 2 ? progetto.oggetti[2].nome : "Leva";
        std::string nemico;
        for (auto& x : progetto.personaggi) if (x.comportamento.tipo != TipoComportamento::Giocatore && nemico.empty()) nemico = x.nome;
        std::string suono = progetto.effetti.empty() ? "Colpo" : progetto.effetti[0].nome;
        progetto.frasi = "# Le interazioni di questo mondo\nwhen hero touches " + ogg + ":\n    play " + suono + "\n    score +10\n    say \"Hai trovato " + ogg + "!\"\n\n"
                         "# un oggetto che tocca un altro oggetto\nwhen " + ogg + " touches " + ogg2 + ":\n    open all doors, shake 0.3\n\n"
                         "when an enemy touches " + ogg2 + ":\n    remove it\n    effect explosion\n\n"
                         "every 10 seconds if pipistrelli < 5:\n    spawn " + nemico + " 2\n    pipistrelli +2\n\n"
                         "when " + nemico + " is defeated:\n    plai " + suono + "\n\nwhen hero touches Cassx:\n    push it right 300\n";
        CompilaFrasi(progetto);
        frasiFoglio = "-";   // ricarica il foglio
    };
    Sez("frasi", Sezione::Logica, [this, Pieno]() { schedaLogica = 1; vediRegoleMenu = false; Pieno(); });
    Sez("frasi-regole-menu", Sezione::Logica, [this]() { schedaLogica = 1; vediRegoleMenu = true; });
    Sez("logica-regola-frasi", Sezione::Logica, [this]() {
        schedaLogica = 0;
        for (int k = 0; k < (int)progetto.regole.size(); k++) if (progetto.regole[k].gruppo == "frasi") { selRegola = k; break; }
    });
    Sez("librerie", Sezione::Librerie);
    Sez("comandi", Sezione::Comandi);
    for (int k = 0; k < 5; k++) Sez("comportamenti-" + std::to_string(k), Sezione::Comportamenti, [this, k]() { schedaComp = k; });
    Sez("chat-chiusa", Sezione::Personaggi, [this]() { chatAperta = false; });
    const char* nomiFin[] = { "", "nuovo-gioco", "apri", "aiuto", "salva-con-nome", "stile", "intelligenza-artificiale" };
    for (int f = 1; f <= 6; f++)
        passi.push_back({ std::string("finestra-") + nomiFin[f], [this, f, Pulisci]() { Pulisci(); Vai(Sezione::Home); if (f == 6) ApriFinestraIA(); else finestra = f; } });
    for (int m = 0; m < 4; m++)
        passi.push_back({ "menu-" + std::to_string(m), [this, m, Pulisci]() { Pulisci(); Vai(Sezione::Personaggi); menuAperto = m; } });
    // Un gioco arcade: le sue sezioni.
    passi.push_back({ "arcade", [this, Pulisci]() { Pulisci(); auto n = arcade::Nomi(); if (!n.empty()) ApriArcade(n[0]); guidaArcade = false; Vai(Sezione::Arcade); } });
    passi.push_back({ "arcade-guida", [this, Pulisci]() { Pulisci(); guidaArcade = true; sceltaArcade = false; Vai(Sezione::Arcade); } });
    for (int c = 1; c < 6; c++)
        passi.push_back({ "arcade-cat" + std::to_string(c), [this, c, Pulisci]() { Pulisci(); Vai(Sezione::Arcade); SincronizzaArcade(); if (c < (int)schemaArcade.size()) { catArcade = c; selArcade = 0; } } });
    // La scelta dei giochi arcade, la finestra "Nuovo gioco" con il genere Arcade e Agente Lince con le sue schede.
    passi.push_back({ "arcade-scelta", [this, Pulisci]() { Pulisci(); Vai(Sezione::Arcade); sceltaArcade = true; } });
    passi.push_back({ "finestra-nuovo-arcade", [this, Pulisci]() { Pulisci(); sceltaArcade = false; genereNuovo = (int)Genere::Totale; arcadeNuovo = 4; arcadeEsempio = 0; finestra = 1; } });
    passi.push_back({ "lince", [this, Pulisci]() { Pulisci(); ApriArcade("lince"); guidaArcade = false; sceltaArcade = false; Vai(Sezione::Arcade); } });
    for (int c = 1; c < 5; c++)
        passi.push_back({ "lince-cat" + std::to_string(c), [this, c, Pulisci]() { Pulisci(); Vai(Sezione::Arcade); SincronizzaArcade(); if (c < (int)schemaArcade.size()) { catArcade = c; selArcade = 0; } } });
    if (i < 0 || i >= (int)passi.size()) return false;
    nome = passi[i].nome;
    passi[i].fai();
    return true;
}
