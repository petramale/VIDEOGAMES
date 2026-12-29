// Prova automatica delle Frasi (StudioVideogiochi --verifica-frasi).
//   1. gli esempi pronti si traducono senza errori;
//   2. andata e ritorno: ogni regola dei giochi d'esempio, scritta in Frasi e ritradotta, torna identica;
//   3. gli errori tipici danno un messaggio in italiano (e la correzione proposta funziona);
//   4. nel motore: oggetto che tocca un oggetto, nemico che tocca un oggetto, spinta a un oggetto,
//      "a chi" delle azioni, energia dell'eroe, "every", nessun evento ripetuto mentre il tocco continua.
#include "comune.h"
#include "esempio_fisica.h"
#include "claude_progetto.h"
#include "frasi.h"
#include "gioco.h"
#include "platform_tre.h"
#include "progetto_gioco.h"
#include <cstdio>
#include <string>

namespace {

int errori = 0, prove = 0;

void Prova(const std::string& nome, bool ok, const std::string& extra = "") {
    prove++;
    if (!ok) { std::printf("FRASI: %s  FALLITO  %s\n", nome.c_str(), extra.c_str()); errori++; }
}

std::string Elenco(const RisultatoFrasi& r) {
    std::string s;
    for (auto& e : r.errori) s += "\n    riga " + std::to_string(e.riga + 1) + (e.grave ? " ERRORE: " : " avviso: ") + e.messaggio;
    return s;
}

std::string Firma(const Regola& r) {
    std::string s = r.chi + "|" + r.evento + "|" + r.conChi + "|" + r.variabile;
    if (!r.variabile.empty()) s += r.confronto + TextFormat("%g", r.valore);
    s += r.attiva ? "" : "|spenta";
    for (auto& a : r.azioni) s += TextFormat(" [%s|%s|%g|%s]", a.tipo.c_str(), a.testo.c_str(), a.numero, a.bersaglio.c_str());
    return s;
}

// Regole che in Frasi si scrivono in un altro modo equivalente: si portano alla forma che le Frasi producono.
Regola Normale(Regola r) {
    r.gruppo.clear();
    if (r.evento == "inizio" || r.evento == "ogni" || r.evento == "variabile") r.chi = "gioco";
    if (r.evento == "tasto" || r.evento == "clic" || r.evento == "joypad") r.chi = "eroe";
    if (r.chi == "qualsiasi") r.chi = "*";
    if (r.conChi == "*" || r.conChi == "qualsiasi") r.conChi.clear();
    if (r.evento == "variabile" && r.confronto.empty()) r.confronto = ">=";
    if (r.variabile.empty()) { r.confronto = ">="; r.valore = 0; }
    for (auto& a : r.azioni) {
        if (a.tipo == "aumenta" && a.numero == 0) a.numero = 1;
        if (a.tipo == "aumenta" && (a.testo == "punti" || a.testo == "punteggio")) { a.tipo = "punti"; a.testo.clear(); }
        if (a.tipo == "spingi") { a.tipo = "spingi_fx"; a.testo = "via"; a.bersaglio = "eroe"; }
        if (a.tipo == "giu'") a.testo = "giu";
        if (a.tipo == "crea" && a.numero <= 1) a.numero = 1;
        if (a.tipo == "spara" && a.numero <= 1) a.numero = 1;
        if (a.tipo == "velocita" && a.numero <= 0) a.numero = 1;
        if (a.tipo == "punti" || a.tipo == "suona" || a.tipo == "musica" || a.tipo == "vittoria" || a.tipo == "game_over" || a.tipo == "ferma_musica" ||
            a.tipo == "scuoti" || a.tipo == "buio" || a.tipo == "rallenta" || a.tipo == "musica_prima" || a.tipo == "smorza_musica" || a.tipo == "vai_mappa" ||
            a.tipo == "apri" || a.tipo == "fx_accendi" || a.tipo == "fx_spegni" || a.tipo == "brucia" || a.tipo == "scioglie")
            if (a.tipo != "punti" && a.tipo != "scuoti" && a.tipo != "buio" && a.tipo != "rallenta" && a.tipo != "smorza_musica" && a.tipo != "brucia" && a.tipo != "scioglie") a.numero = 0;
        if (a.tipo == "messaggio" || a.tipo == "suona" || a.tipo == "musica" || a.tipo == "imposta" || a.tipo == "aumenta" || a.tipo == "punti" || a.tipo == "cuori") a.bersaglio.clear();
        if (a.tipo == "punti" || a.tipo == "cuori" || a.tipo == "scuoti" || a.tipo == "buio" || a.tipo == "vittoria") a.testo.clear();
    }
    return r;
}

void AndataRitorno(const std::string& nome, const ProgettoGioco& p) {
    int n = 0;
    for (auto& r0 : p.regole) {
        if (!r0.attiva) continue;
        bool sconosciuta = false;
        for (auto& a : r0.azioni) if (a.tipo == "effetto" && a.testo.empty()) sconosciuta = true;
        if (sconosciuta) continue;
        std::string testo = RegolaInFrasi(r0);
        RisultatoFrasi t = TraduciFrasi(testo, p);
        n++;
        if (t.Gravi() > 0 || t.regole.size() != 1) { Prova(nome + ": regola in Frasi", false, "\n" + testo + Elenco(t)); continue; }
        std::string a = Firma(Normale(r0)), b = Firma(Normale(t.regole[0]));
        Prova(nome + ": andata e ritorno", a == b, "\n  prima: " + a + "\n  dopo:  " + b + "\n  testo: " + testo);
    }
    std::printf("FRASI: %s, %d regole riscritte e ritradotte\n", nome.c_str(), n);
}

void Errore(const ProgettoGioco& p, const std::string& testo, const std::string& cerca, bool conCorrezione = false) {
    RisultatoFrasi r = TraduciFrasi(testo, p);
    bool trovato = false, corretta = false;
    for (auto& e : r.errori) {
        if (e.messaggio.find(cerca) == std::string::npos) continue;
        trovato = true;
        if (conCorrezione && !e.correzione.empty()) {
            // si applica la correzione alla riga e non deve restare un errore grave su quella riga
            std::string t = testo;
            size_t a = 0;
            for (int i = 0; i < e.riga; i++) a = t.find('\n', a) + 1;
            size_t b = t.find('\n', a);
            t = t.substr(0, a) + e.correzione + (b == std::string::npos ? "" : t.substr(b));
            RisultatoFrasi r2 = TraduciFrasi(t, p);
            corretta = true;
            for (auto& e2 : r2.errori) if (e2.grave && e2.riga == e.riga) corretta = false;
            if (!corretta) std::printf("    dopo la correzione: %s%s\n", t.c_str(), Elenco(r2).c_str());
        }
    }
    Prova("errore \"" + cerca + "\" per: " + testo, trovato, Elenco(r));
    if (conCorrezione) Prova("correzione di: " + testo, corretta);
}

} // namespace

// Accede alle parti interne del gioco (dichiarata friend in gioco.h).
int VerificaFrasi() {
    SetTraceLogLevel(LOG_WARNING);
    ProgettoGioco lumina = piatt::CreaLumina();
    ProgettoGioco nora = piatt::CreaNoraEBullone();
    ProgettoGioco nilo = piatt::CreaNilo();

    // 1. esempi
    for (auto& e : EsempiFrasi()) {
        RisultatoFrasi r = TraduciFrasi(e.testo, lumina);
        Prova(std::string("esempio \"") + e.titolo + "\"", r.Gravi() == 0 && !r.regole.empty(), Elenco(r));
    }
    // tutti gli esempi insieme, in un foglio solo
    std::string tutti;
    for (auto& e : EsempiFrasi()) tutti += std::string(e.testo) + "\n";
    RisultatoFrasi rt = TraduciFrasi(tutti, lumina);
    Prova("tutti gli esempi insieme", rt.Gravi() == 0 && rt.frasiTotali == (int)rt.regole.size(), Elenco(rt));

    // 2. andata e ritorno
    AndataRitorno("Lumina", lumina);
    AndataRitorno("Nora e Bullone", nora);
    AndataRitorno("Nilo", nilo);
    {
        ProgettoGioco torri = CreaTorriInBilico();
        AndataRitorno("Torri in Bilico (fisica avanzata)", torri);
        for (auto& e : EsempiFrasi()) if (std::string(e.titolo).find("Fisica") == 0) {
            RisultatoFrasi rf = TraduciFrasi(e.testo, torri);
            Prova("esempio della fisica con i nomi di Torri in Bilico", rf.errori.empty() && rf.regole.size() == 3, Elenco(rf));
        }
    }
    for (int g = 0; g < (int)Genere::Totale; g++) {
        ProgettoGioco p = NuovoProgetto((Genere)g, StileGrafico::PixelFine, "Prova");
        AndataRitorno(NomeGenere((Genere)g), p);
    }
    // tutte le azioni e tutti gli eventi, uno per uno
    {
        ProgettoGioco p = lumina;
        std::string nemico, oggetto;
        for (auto& x : p.personaggi) if (x.comportamento.tipo != TipoComportamento::Giocatore && nemico.empty()) nemico = x.nome;
        for (auto& x : p.oggetti) if (oggetto.empty()) oggetto = x.nome;
        std::vector<Regola> tutte;
        for (auto& ev : TipiEvento()) {
            Regola r; r.evento = ev; r.chi = ev.compare(0, 3, "fx_") == 0 ? "eroe" : nemico;
            if (ev == "tocca" || ev == "vicino" || ev == "raccoglie" || ev == "colpisce") r.conChi = oggetto;
            if (ev == "fx_dentro" || ev == "fx_esce" || ev == "fx_acceso" || ev == "fx_spento" || ev == "fx_mentre") { r.conChi = "Fuoco 1"; if (ev != "fx_dentro" && ev != "fx_esce") r.chi = "effetto"; }
            if (ev == "tasto") r.conChi = "SPAZIO";
            if (ev == "ogni") r.conChi = "2.5";
            if (ev == "joypad") r.conChi = "3";
            if (ev == "energia") r.conChi = "2";
            if (ev == "variabile") { r.variabile = "monete"; r.confronto = "!="; r.valore = 4; }
            if (ev == "urta") r.conChi = "terreno";
            r.azioni.push_back({ "suona", p.effetti.empty() ? "" : p.effetti[0].nome, 0 });
            tutte.push_back(r);
        }
        Regola r; r.chi = nemico; r.evento = "tocca"; r.conChi = "nemici";
        std::vector<std::string> fx = { "fuoco", "pioggia:temporale" };
        for (auto& t : TipiAzione()) {
            AzioneRegola a; a.tipo = t;
            if (t == "suona") a.testo = p.effetti[0].nome;
            else if (t == "musica") a.testo = p.brani[0].nome;
            else if (t == "messaggio") a.testo = "Ciao, eroe!";
            else if (t == "aumenta") { a.testo = "monete"; a.numero = 2; }
            else if (t == "imposta") { a.testo = "monete"; a.numero = 7; }
            else if (t == "punti" || t == "cuori" || t == "energia") a.numero = -3;
            else if (t == "vai_mappa") a.testo = p.mondo.mappe.back().nome;
            else if (t == "crea") { a.testo = nemico; a.numero = 3; }
            else if (t == "togli") a.bersaglio = oggetto;
            else if (t == "anima") { a.testo = "attacco"; a.bersaglio = "altro"; }
            else if (t == "velocita") { a.numero = 1.5f; a.bersaglio = "nemici"; }
            else if (t == "salta") { a.numero = 300; a.bersaglio = "eroe"; }
            else if (t == "spara") a.numero = 3;
            else if (t == "colore") a.testo = "#ff4a3a";
            else if (t == "apri") a.testo = oggetto;
            else if (t == "scuoti") a.numero = 0.4f;
            else if (t == "fiducia" || t == "minaccia") a.numero = 0.3f;
            else if (t == "effetto") { a.testo = "grande esplosione"; a.numero = 2; }
            else if (t == "lampo") { a.testo = "#ffffff"; a.numero = 0.3f; }
            else if (t == "luce") { a.testo = "rossa"; a.numero = 120; }
            else if (t == "buio") a.numero = 0.5f;
            else if (t == "rallenta") a.numero = 2;
            else if (t == "fx") { a.testo = "pioggia:temporale"; a.numero = 10; }
            else if (t == "fx_accendi" || t == "fx_spegni") a.testo = "Fuoco 1";
            else if (t == "spingi_fx") { a.testo = "destra"; a.numero = 300; a.bersaglio = oggetto; }
            else if (t == "frena" || t == "congela" || t == "scappa") a.numero = 3;
            else if (t == "comportamento") { a.testo = "insegue"; a.numero = 5; }
            else if (t == "brucia" || t == "scioglie") a.numero = 4;
            else if (t == "smorza_musica") a.numero = 0.4f;
            else if (t == "fisica_spingi") { a.testo = "su"; a.numero = 400; a.bersaglio = oggetto; }
            else if (t == "fisica_esplosione") a.numero = 520;
            else if (t == "fisica_gravita") a.numero = -1;
            else if (t == "fisica_rompi") a.bersaglio = oggetto;
            r.azioni.push_back(a);
        }
        tutte.push_back(r);
        // fisica avanzata: urta senza "contro", contro un oggetto, e le azioni senza numeri
        Regola u; u.chi = oggetto; u.evento = "urta";
        u.azioni.push_back({ "fisica_spingi", "", 0 }); u.azioni.push_back({ "fisica_esplosione", "", 0 });
        tutte.push_back(u);
        u.conChi = oggetto; u.azioni.clear(); u.azioni.push_back({ "fisica_rompi", "", 0 });
        tutte.push_back(u);
        ProgettoGioco q = p;
        q.regole = tutte;
        q.variabili["monete"] = 0;
        // un effetto posato chiamato "Fuoco 1"
        EffettoMappa em; em.nome = "Fuoco 1"; q.mondo.mappe[0].effetti.push_back(em);
        AndataRitorno("tutti gli eventi e le azioni", q);
    }

    // 3. errori tipici (con i nomi di Lumina)
    std::string cosa = lumina.oggetti.empty() ? "Cassa" : lumina.oggetti[0].nome;
    std::string storpiato = cosa.substr(0, cosa.size() - 1) + "x";
    Errore(lumina, "when hero touches " + cosa + "\n    score +1", "Manca il \":\"", true);
    Errore(lumina, "quando eroe tocca " + cosa + ":\n    suona " + (lumina.effetti.empty() ? "Colpo" : lumina.effetti[0].nome), "parole delle Frasi sono in inglese", true);
    Errore(lumina, "when hero touches " + storpiato + ":\n    score +1", "Forse volevi", true);
    Errore(lumina, "when hero touches " + cosa + ":\n    plai Colpo", "Forse volevi \"play\"", true);
    Errore(lumina, "    score +1", "non appartiene a nessuna regola");
    Errore(lumina, "when hero touches " + cosa + ":", "non fa niente");
    Errore(lumina, "when hero touches " + cosa + " if monete:\n    score +1", "La condizione si scrive");
    Errore(lumina, "when hero touches " + cosa + " if monete > 1 and vite > 1:\n    score +1", "una sola condizione");
    Errore(lumina, "every seconds:\n    score +1", "quanti secondi");
    Errore(lumina, "when hero tuches " + cosa + ":\n    score +1", "Forse volevi \"touches\"", true);
    Errore(lumina, "when key PIPPO is pressed:\n    score +1", "Non conosco il tasto");
    Errore(lumina, "when hero touches " + cosa + ":\n    say \"ciao", "Manca la virgoletta");
    Errore(lumina, "when hero touches " + cosa + ":\n    monete 5", "monete +5", true);
    Errore(lumina, "when hero touches " + cosa + ":\n    color it rosso", "Non conosco il colore");
    Errore(lumina, "when hero touches " + cosa + ":\n    fx fuocx", "Forse volevi \"fuoco\"", true);
    Errore(lumina, "when hero touches " + cosa + ":\n    wait 2 seconds", "\"wait\" non esiste");
    Errore(lumina, "when monete >= 3 if vite > 1:\n    win", "la condizione c'e' gia'");
    Errore(lumina, "when " + cosa + " crashes into:\n    score +1", "Contro che cosa");
    Errore(lumina, "when hero touches " + cosa + ":\n    launch it sideways", "launch it up 400");
    Errore(lumina, "when hero touches " + cosa + ":\n    gravity", "gravity 0.3");
    Errore(lumina, "when hero touches " + cosa + ":\n    lancia it", "si scrive \"launch\"", true);
    // una frase sbagliata non ferma le altre
    {
        RisultatoFrasi r = TraduciFrasi("when hero touches " + cosa + ":\n    plai Colpo\nwhen game starts:\n    say \"ciao\"\n", lumina);
        Prova("una regola sbagliata non blocca le altre", r.regole.size() == 1 && r.frasiTotali == 2 && r.Gravi() == 1, Elenco(r));
    }
    // appunti, righe vuote, virgole, maiuscole, virgolette tipografiche
    {
        RisultatoFrasi r = TraduciFrasi("# appunto\n\nWHEN Hero Touches " + cosa + ": Score +5, SAY \xE2\x80\x9C" "Bravo!\xE2\x80\x9D  # fine\n", lumina);
        Prova("maiuscole, appunti, virgole", r.Gravi() == 0 && r.regole.size() == 1 && r.regole[0].azioni.size() == 2 &&
              r.regole[0].azioni[1].testo == "Bravo!" && r.regole[0].azioni[0].tipo == "punti", Elenco(r));
    }
    // CompilaFrasi lascia stare le regole fatte con i menu e rimette quelle del foglio al loro posto
    {
        ProgettoGioco p = lumina;
        size_t prima = p.regole.size();
        p.frasi = "when game starts:\n    say \"uno\"\nevery 3 seconds:\n    score +1\n";
        CompilaFrasi(p);
        Prova("CompilaFrasi aggiunge", p.regole.size() == prima + 2);
        p.frasi = "when game starts:\n    say \"due\"\n";
        CompilaFrasi(p);
        int n = 0;
        for (auto& r : p.regole) n += r.gruppo == "frasi";
        Prova("CompilaFrasi sostituisce", p.regole.size() == prima + 1 && n == 1);
        std::string errore;
        ProgettoGioco letto;
        Prova("le Frasi si salvano nel .gioco", letto.DaJson(p.Json(), errore) && letto.frasi == p.frasi && letto.regole.size() == p.regole.size(), errore);
    }

    // L'IA: il suo stato contiene il foglio e la guida; l'azione "frasi" scrive nel foglio
    {
        ProgettoGioco p = lumina;
        p.frasi = "when hero touches X:\n    plai Colpo\n";
        std::string st = StatoProgettoPerClaude(p, 0, "logica (foglio delle Frasi)", "");
        Prova("stato per l'IA: foglio, errori e guida", st.find("foglioFrasi") != std::string::npos && st.find("guidaFrasi") != std::string::npos &&
              st.find("plai") != std::string::npos);
        std::string risposta = "{\"risposta\":\"Ecco la regola\",\"azioni\":[{\"tipo\":\"frasi\",\"modo\":\"sostituisci\",\"testo\":"
                               "\"1| when game starts:\\n2|     say \\\"ciao\\\"\\n\"}]}";
        EsitoProgetto e = ApplicaRispostaProgetto(p, 0, risposta);
        Prova("l'IA riscrive il foglio (e toglie i numeri di riga)", e.modificato && p.frasi.find("when game starts:") == 0 && p.frasi.find("|") == std::string::npos,
              p.frasi + " / " + (e.scartate.empty() ? "" : e.scartate[0]));
        int n = 0;
        for (auto& r : p.regole) n += r.gruppo == "frasi";
        Prova("l'IA: le regole del foglio sono attive", n == 1);
        risposta = "{\"risposta\":\"ok\",\"azioni\":[{\"tipo\":\"frasi\",\"modo\":\"aggiungi\",\"testo\":\"every 2 seconds:\\n    score +1\"}]}";
        e = ApplicaRispostaProgetto(p, 0, risposta);
        n = 0;
        for (auto& r : p.regole) n += r.gruppo == "frasi";
        Prova("l'IA aggiunge in fondo", n == 2 && p.frasi.find("when game starts:") == 0, p.frasi);
    }

    // 4. nel motore
    {
        ProgettoGioco p = NuovoProgetto(Genere::Platform, StileGrafico::PixelFine, "Prova Frasi");
        OggettoDef base = p.oggetti[0];
        auto Ogg = [&](const char* nome, FunzioneOggetto f) { OggettoDef o = base; o.nome = nome; o.funzione = f; o.gravita = false; p.oggetti.push_back(o); };
        Ogg("Cassa", FunzioneOggetto::Decorazione);
        Ogg("Interruttore", FunzioneOggetto::Decorazione);
        Ogg("Trappola", FunzioneOggetto::Decorazione);
        Ogg("Masso", FunzioneOggetto::Decorazione);
        Ogg("Lanterna", FunzioneOggetto::Decorazione);
        std::string nemico;
        for (auto& x : p.personaggi) if (x.comportamento.tipo != TipoComportamento::Giocatore && x.comportamento.danno > 0 && nemico.empty()) nemico = x.nome;
        Prova("c'e' un nemico nel modello", !nemico.empty());
        p.variabili["casse"] = 0; p.variabili["trappole"] = 0; p.variabili["giri"] = 0; p.variabili["paura"] = 0; p.variabili["altri"] = 0;
        p.frasi =
            "when Cassa touches Interruttore:\n    casse +1\n    color other red\n"
            "when an enemy touches Trappola:\n    remove it\n    trappole +1\n"
            "when Lanterna touches an enemy:\n    altri +1\n"
            "when hero touches Masso:\n    push it right 300\n"
            "every 1 seconds if giri < 3:\n    giri +1\n"
            "when hero has energy below 2:\n    paura +1\n";
        RisultatoFrasi r = CompilaFrasi(p);
        Prova("frasi della prova del motore", r.Gravi() == 0 && r.regole.size() == 6, Elenco(r));
        Gioco g;
        std::string errore;
        Prova("carica il gioco", g.CaricaProgetto(p, errore), errore);
        g.entita.clear();   // solo le entita' della prova
        g.tocchiEntita.clear();
        Vector2 e0 = g.eroe.pos;
        auto Passi = [&](int n) { Comandi c; for (int i = 0; i < n; i++) g.Aggiorna(1 / 60.0f, c); };
        int cassa = g.CreaEntita("Cassa", { e0.x + 300, e0.y });
        int inter = g.CreaEntita("Interruttore", { e0.x + 500, e0.y });
        Passi(10);
        Prova("nessun tocco se sono lontani", g.Valore("casse") == 0);
        g.entita[cassa].pos = g.entita[inter].pos;
        Passi(1);
        Prova("Cassa tocca Interruttore", g.Valore("casse") == 1, TextFormat("casse = %g", g.Valore("casse")));
        Passi(60);
        Prova("il tocco che continua non riscatta", g.Valore("casse") == 1, TextFormat("casse = %g", g.Valore("casse")));
        Prova("color other: l'interruttore diventa rosso", g.entita[inter].tinta.r == 0xff && g.entita[inter].tinta.g == 0x4a);
        g.entita[cassa].pos.x += 200;
        Passi(2);
        g.entita[cassa].pos = g.entita[inter].pos;
        Passi(2);
        Prova("staccati e riattaccati: riscatta", g.Valore("casse") == 2, TextFormat("casse = %g", g.Valore("casse")));

        int trap = g.CreaEntita("Trappola", { e0.x + 900, e0.y });
        int nem = g.CreaEntita(nemico, { e0.x + 900, e0.y });
        Prova("nemico creato", trap >= 0 && nem >= 0);
        Passi(2);
        if (nem >= 0) Prova("il nemico sulla trappola sparisce", !g.entita[nem].attivo && g.Valore("trappole") == 1, TextFormat("trappole = %g", g.Valore("trappole")));

        int lan = g.CreaEntita("Lanterna", { e0.x + 1300, e0.y });
        int nem2 = g.CreaEntita(nemico, { e0.x + 1300, e0.y });
        Passi(2);
        Prova("oggetto che tocca un nemico (touches an enemy)", lan >= 0 && nem2 >= 0 && g.Valore("altri") >= 1, TextFormat("altri = %g", g.Valore("altri")));

        int masso = g.CreaEntita("Masso", { g.eroe.pos.x, g.eroe.pos.y });
        float x0 = g.entita[masso].pos.x;
        Passi(30);
        Prova("push it right: il masso scivola", g.entita[masso].pos.x > x0 + 20, TextFormat("da %g a %g", x0, g.entita[masso].pos.x));

        Passi(60 * 5);
        Prova("every 1 seconds if giri < 3", g.Valore("giri") == 3, TextFormat("giri = %g", g.Valore("giri")));
        g.energia = 1;
        Passi(2);
        Prova("hero has energy below 2", g.Valore("paura") == 1, TextFormat("paura = %g", g.Valore("paura")));
        Passi(30);
        Prova("energia: una volta sola finche' resta sotto", g.Valore("paura") == 1);
        g.energia = 3; Passi(2); g.energia = 1; Passi(2);
        Prova("energia: riscatta dopo essere risalita", g.Valore("paura") == 2, TextFormat("paura = %g", g.Valore("paura")));
    }

    std::printf("FRASI: %d prove, %d fallite\n", prove, errori);
    return errori;
}
