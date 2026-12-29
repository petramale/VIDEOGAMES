// Frasi: il mini linguaggio delle interazioni (vedi frasi.h).
// Il testo si legge riga per riga: "when ...:" / "every ...:" / "while ...:" aprono una regola, le righe
// che seguono (o quello che sta dopo i due punti, separato da virgole) sono le sue azioni.
#include "frasi.h"
#include "effetti_dati.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>

namespace {

// --- Piccoli aiuti ---------------------------------------------------------------------------

std::string Min(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }
bool Ug(const std::string& a, const std::string& b) { return Min(a) == Min(b); }
std::string Num(float v) {
    char b[32];
    std::snprintf(b, sizeof b, "%g", v);
    return b;
}
std::string Segno(float v) { return (v >= 0 ? "+" : "") + Num(v); }
std::string Pulisci(const std::string& s) {   // spazi in testa e in coda, spazi multipli
    std::string r;
    bool spazio = false;
    for (char c : s) {
        if (c == ' ' || c == '\t') { spazio = !r.empty(); continue; }
        if (spazio) r += ' ';
        spazio = false;
        r += c;
    }
    return r;
}

int Distanza(const std::string& a0, const std::string& b0) {
    std::string a = Min(a0), b = Min(b0);
    std::vector<int> d(b.size() + 1);
    for (size_t j = 0; j <= b.size(); j++) d[j] = (int)j;
    for (size_t i = 1; i <= a.size(); i++) {
        int prec = d[0];
        d[0] = (int)i;
        for (size_t j = 1; j <= b.size(); j++) {
            int t = d[j];
            d[j] = std::min({ d[j] + 1, d[j - 1] + 1, prec + (a[i - 1] == b[j - 1] ? 0 : 1) });
            prec = t;
        }
    }
    return d[b.size()];
}

// Il nome piu' vicino (per "Forse volevi ...?"), vuoto se nessuno somiglia abbastanza.
std::string Vicino(const std::string& x, const std::vector<std::string>& elenco) {
    std::string meglio;
    int best = 1 << 30;
    for (auto& n : elenco) {
        int d = Distanza(x, n);
        if (d < best) { best = d; meglio = n; }
    }
    int soglia = std::max(2, (int)x.size() / 3);
    return best <= soglia ? meglio : std::string();
}

// --- Le parole -------------------------------------------------------------------------------

struct Tok {
    std::string t, low;
    int tipo = 0;          // 0 parola, 1 numero, 2 testo tra virgolette, 3 ':' o ',', 4 confronto
    int inizio = 0, fine = 0;
    bool chiuso = true;    // testo con le virgolette chiuse
    float n = 0;
};

bool InizioCommento(const std::string& s, size_t i) {
    if (s[i] != '#') return false;
    size_t k = 0;
    while (k < i && (s[k] == ' ' || s[k] == '\t')) k++;
    if (k == i) return true;                            // # all'inizio della riga
    return i + 1 >= s.size() || s[i + 1] == ' ';        // " # appunto" (un colore #ff0000 non ha lo spazio)
}

bool Cifra(char c) { return c >= '0' && c <= '9'; }

std::vector<Tok> Parole(const std::string& s, int& commento) {
    std::vector<Tok> v;
    commento = -1;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = (unsigned char)s[i];
        if (c == ' ' || c == '\t' || c == '\r') { i++; continue; }
        if (InizioCommento(s, i)) { commento = (int)i; break; }
        Tok k;
        k.inizio = (int)i;
        bool apre = c == '"' || (c == 0xE2 && i + 2 < s.size() && (unsigned char)s[i + 1] == 0x80 && ((unsigned char)s[i + 2] == 0x9C || (unsigned char)s[i + 2] == 0x9D));
        if (apre) {
            size_t j = i + (c == '"' ? 1 : 3);
            k.tipo = 2;
            k.chiuso = false;
            while (j < s.size()) {
                if (s[j] == '"') { k.chiuso = true; break; }
                if ((unsigned char)s[j] == 0xE2 && j + 2 < s.size() && (unsigned char)s[j + 1] == 0x80 && ((unsigned char)s[j + 2] == 0x9D || (unsigned char)s[j + 2] == 0x9C)) { k.chiuso = true; break; }
                k.t += s[j];
                j++;
            }
            if (k.chiuso) j += s[j] == '"' ? 1 : 3;
            i = j;
        } else if (c == ':' || c == ',') {
            k.tipo = 3; k.t = std::string(1, (char)c); i++;
        } else if (c == '>' || c == '<' || c == '=' || c == '!') {
            k.tipo = 4; k.t = std::string(1, (char)c); i++;
            if (i < s.size() && s[i] == '=') { k.t += '='; i++; }
        } else {
            size_t j = i;
            while (j < s.size()) {
                char d = s[j];
                if (d == ' ' || d == '\t' || d == ':' || d == ',' || d == '"' || d == '>' || d == '<' || d == '=' || d == '!') break;
                if (d == '#' && InizioCommento(s, j)) break;
                if ((unsigned char)d == 0xE2 && j + 2 < s.size() && (unsigned char)s[j + 1] == 0x80 && ((unsigned char)s[j + 2] == 0x9C || (unsigned char)s[j + 2] == 0x9D)) break;
                j++;
            }
            k.t = s.substr(i, j - i);
            // numero: +10, -1, 0.5, 3
            size_t a = (k.t[0] == '+' || k.t[0] == '-') ? 1 : 0;
            bool numero = a < k.t.size();
            int punti = 0;
            for (size_t q = a; q < k.t.size(); q++) {
                if (k.t[q] == '.') punti++;
                else if (!Cifra(k.t[q])) numero = false;
            }
            if (numero && punti <= 1 && k.t.back() != '.') { k.tipo = 1; k.n = (float)std::atof(k.t.c_str()); }
            i = j;
        }
        k.fine = (int)i;
        k.low = Min(k.t);
        v.push_back(k);
    }
    return v;
}

// Le azioni (prima parola) e le parole chiave, per i colori e il completamento.
const std::vector<std::string>& Verbi() {
    static const std::vector<std::string> v = { "play", "music", "stop", "say", "score", "points", "hearts", "set", "go", "spawn", "remove",
        "animate", "speed", "jump", "shoot", "color", "open", "shake", "push", "win", "lose", "game", "effect", "fx", "turn", "flash",
        "light", "darkness", "slow", "freeze", "flee", "scare", "behave", "burn", "melt", "energy", "trust", "fear",
        "launch", "blast", "gravity", "break" };
    return v;
}
const std::vector<std::string>& Chiavi() {
    static const std::vector<std::string> v = { "when", "if", "every", "while", "seconds", "second", "hero", "an", "a", "the", "enemy",
        "enemies", "character", "characters", "anything", "something", "touches", "picks", "up", "collects", "hits", "is", "defeated",
        "hurt", "near", "gets", "jumps", "enters", "leaves", "has", "below", "becomes", "friend", "calls", "for", "help", "flees",
        "turns", "on", "off", "starts", "map", "key", "pressed", "mouse", "clicked", "button", "it", "other", "to", "left", "right",
        "down", "away", "all", "doors", "over", "back", "volume", "motion", "game", "crashes", "into", "ground", "breaks" };
    return v;
}
bool E(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }

// Parole italiane al posto di quelle inglesi: si spiega e si propone la correzione.
const std::map<std::string, std::string>& Italiane() {
    static const std::map<std::string, std::string> m = {
        { "quando", "when" }, { "ogni", "every" }, { "mentre", "while" }, { "se", "if" }, { "eroe", "hero" }, { "tocca", "touches" },
        { "raccoglie", "picks up" }, { "colpisce", "hits" }, { "suona", "play" }, { "apri", "open" }, { "togli", "remove" },
        { "crea", "spawn" }, { "spingi", "push" }, { "vittoria", "win" }, { "scuoti", "shake" }, { "salta", "jump" },
        { "spara", "shoot" }, { "entra", "enters" }, { "esce", "leaves" }, { "dici", "say" }, { "messaggio", "say" },
        { "mostra", "say" }, { "lui", "it" }, { "secondi", "seconds" }, { "urta", "crashes" }, { "lancia", "launch" },
        { "rompi", "break" }, { "gravita", "gravity" } };
    return m;
}

// --- I nomi del gioco -------------------------------------------------------------------------

struct Nomi {
    std::vector<std::string> cose, fx, suoni, brani, mappe, variabili, proiettili, catalogoFx;
    std::set<std::string> paroleNomi;   // tutte le parole che compaiono nei nomi (per non scambiarle per italiano)
    explicit Nomi(const ProgettoGioco& p) {
        for (auto& x : p.personaggi) cose.push_back(x.nome);
        for (auto& x : p.oggetti) { cose.push_back(x.nome); if (x.funzione == FunzioneOggetto::Proiettile) proiettili.push_back(x.nome); }
        for (auto& m : p.mondo.mappe) {
            mappe.push_back(m.nome);
            for (auto& e : m.effetti) if (!e.nome.empty() && !E(fx, e.nome)) fx.push_back(e.nome);
        }
        for (auto& x : p.effetti) suoni.push_back(x.nome);
        for (auto& x : p.brani) brani.push_back(x.nome);
        for (auto& v : p.variabili) variabili.push_back(v.first);
        for (int i = 0; i < NumeroEffetti(); i++) {
            catalogoFx.push_back(InfoEffetto(i).chiave);
            for (auto v : InfoEffetto(i).varianti) catalogoFx.push_back(std::string(InfoEffetto(i).chiave) + ":" + v);
        }
        for (auto* el : { &cose, &fx, &suoni, &brani, &mappe, &variabili }) {
            for (auto& n : *el) {
                int c;
                for (auto& t : Parole(n, c)) paroleNomi.insert(t.low);
            }
        }
    }
};

std::string Unisci(const std::vector<Tok>& v, int a, int b) {
    std::string s;
    for (int i = a; i < b; i++) { if (i > a) s += ' '; s += v[i].t; }
    return s;
}

// Il nome piu' lungo dell'elenco che comincia alla parola i (e finisce prima di 'fine'): quante parole prende.
int Cerca(const std::vector<Tok>& v, int i, int fine, const std::vector<std::string>& elenco, std::string& nome) {
    for (int b = fine; b > i; b--) {
        std::string s = Min(Unisci(v, i, b));
        for (auto& n : elenco)
            if (Min(Pulisci(n)) == s) { nome = n; return b - i; }
    }
    return 0;
}

// --- La traduzione ----------------------------------------------------------------------------

struct Traduttore {
    const ProgettoGioco& p;
    Nomi nomi;
    RisultatoFrasi ris;
    int riga = 0;
    std::string testoRiga;
    bool rigaGrave = false;

    explicit Traduttore(const ProgettoGioco& pr) : p(pr), nomi(pr) {}

    void Errore(const std::string& m, const std::string& corr = "", bool grave = true) {
        for (auto& e : ris.errori) if (e.riga == riga && e.messaggio == m) return;
        ris.errori.push_back({ riga, grave, m, corr });
        if (grave) rigaGrave = true;
    }
    // La riga con le parole [a, b) sostituite.
    std::string Sostituisci(const std::vector<Tok>& v, int a, int b, const std::string& con) const {
        if (a >= (int)v.size() || a >= b) return "";
        return testoRiga.substr(0, v[a].inizio) + con + testoRiga.substr(v[b - 1].fine);
    }

    // Un nome di un elenco (o scritto tra virgolette). Se non c'e' nel gioco: avviso con il piu' simile.
    std::string Nome(const std::vector<Tok>& v, int a, int b, const std::vector<std::string>& elenco, const char* cosa) {
        if (a >= b) return "";
        if (b - a == 1 && v[a].tipo == 2) return v[a].t;
        std::string trovato;
        if (Cerca(v, a, b, elenco, trovato) == b - a) return trovato;
        std::string scritto = Unisci(v, a, b);
        if (!elenco.empty()) {
            std::string forse = Vicino(scritto, elenco);
            if (!forse.empty())
                Errore("Non conosco " + std::string(cosa) + " \"" + scritto + "\" in questo gioco. Forse volevi \"" + forse + "\"?",
                       Sostituisci(v, a, b, forse), false);
            else
                Errore("Non c'e' " + std::string(cosa) + " \"" + scritto + "\" in questo gioco: la regola vale, ma scatta solo se lo crei.", "", false);
        }
        return scritto;
    }

    // --- Chi fa l'azione ---
    // Restituisce l'indice dopo il soggetto; chi = "eroe", "nemici", "personaggi", "*", un nome.
    int Soggetto(const std::vector<Tok>& v, int i, int fine, std::string& chi) {
        if (i < fine && v[i].low == "the") i++;
        if (i >= fine) return i;
        const std::string& w = v[i].low;
        std::string w2 = i + 1 < fine ? v[i + 1].low : "";
        if (w == "hero") { chi = "eroe"; return i + 1; }
        if ((w == "an" || w == "any" || w == "every") && (w2 == "enemy")) { chi = "nemici"; return i + 2; }
        if (w == "enemy" || w == "enemies") { chi = "nemici"; return i + 1; }
        if ((w == "a" || w == "any" || w == "every") && (w2 == "character")) { chi = "personaggi"; return i + 2; }
        if (w == "character" || w == "characters") { chi = "personaggi"; return i + 1; }
        if (w == "anything" || w == "anyone" || w == "something" || w == "someone") { chi = "*"; return i + 1; }
        std::string n;
        int k = Cerca(v, i, fine, nomi.cose, n);
        if (k > 0) { chi = n; return i + k; }
        // nome sconosciuto: fino al verbo
        static const std::vector<std::string> verbi = { "touches", "picks", "collects", "hits", "is", "gets", "comes", "approaches", "jumps",
            "enters", "leaves", "exits", "has", "becomes", "calls", "flees", "runs", "turns", "starts", "dies", "crashes", "bumps", "breaks",
            "tocca", "raccoglie", "colpisce" };
        int j = i;
        while (j < fine && !E(verbi, v[j].low)) j++;
        if (j == i) return i;
        chi = Nome(v, i, j, nomi.cose, "il personaggio o l'oggetto");
        return j;
    }

    // L'altro della frase: "hero", "anything", "an enemy", un nome (anche un effetto posato).
    std::string Oggetto(const std::vector<Tok>& v, int i, int fine, bool conEffetti) {
        if (i < fine && v[i].low == "the") i++;
        if (i >= fine) return "";
        const std::string& w = v[i].low;
        std::string w2 = i + 1 < fine ? v[i + 1].low : "";
        if (w == "hero" && i + 1 == fine) return "eroe";
        if ((w == "anything" || w == "something" || w == "anyone") && i + 1 == fine) return "";
        if (((w == "an" || w == "any") && w2 == "enemy" && i + 2 == fine) || ((w == "enemy" || w == "enemies") && i + 1 == fine)) return "nemici";
        if (((w == "a" || w == "any") && w2 == "character" && i + 2 == fine) || ((w == "character" || w == "characters") && i + 1 == fine)) return "personaggi";
        std::vector<std::string> el = nomi.cose;
        if (conEffetti) el.insert(el.end(), nomi.fx.begin(), nomi.fx.end());
        return Nome(v, i, fine, el, "il personaggio o l'oggetto");
    }

    // --- La condizione: if monete >= 10 ---
    bool Condizione(const std::vector<Tok>& v, int i, int fine, Regola& r) {
        if (i >= fine) { Errore("Dopo \"if\" scrivi la condizione, per esempio: if monete >= 10"); return false; }
        for (int k = i; k < fine; k++)
            if (v[k].low == "and" || v[k].low == "or") { Errore("Per ora una regola puo' avere una sola condizione \"if\" (niente \"and\" / \"or\"): dividila in due regole."); return false; }
        int op = -1;
        for (int k = i; k < fine; k++) if (v[k].tipo == 4) { op = k; break; }
        if (op < 0 || op == i || op + 1 >= fine || v[op + 1].tipo != 1 || op + 2 != fine) {
            Errore("La condizione si scrive cosi': if monete >= 10  (un nome, un confronto tra >= <= = != > <, un numero).");
            return false;
        }
        std::string c = v[op].t;
        if (c == "=") c = "==";
        if (c == "!") { Errore("Il confronto \"diverso\" si scrive !="); return false; }
        r.variabile = Variabile(v, i, op);
        r.confronto = c;
        r.valore = v[op + 1].n;
        return true;
    }
    std::string Variabile(const std::vector<Tok>& v, int a, int b) {
        std::string s = Min(Unisci(v, a, b));
        if (s == "score" || s == "points") return "punti";
        if (s == "hearts" || s == "energy") return "cuori";
        if (s == "coins") return "monete";
        if (s == "gems") return "gemme";
        if (s == "lives") return "vite";
        if (s == "time") return "tempo";
        std::string n;
        if (Cerca(v, a, b, nomi.variabili, n) == b - a) return n;
        return Unisci(v, a, b);
    }

    // --- L'intestazione: when/every/while ... ---
    bool Intestazione(const std::vector<Tok>& v, int fine, Regola& r) {
        const std::string& k0 = v[0].low;
        // la condizione facoltativa
        int se = -1;
        for (int k = 1; k < fine; k++) if (v[k].low == "if" && v[k].tipo == 0) { se = k; break; }
        int fineH = se >= 0 ? se : fine;
        bool ok = true;
        if (k0 == "every") {
            if (fineH < 2 || v[1].tipo != 1 || v[1].n <= 0) { Errore("Dopo \"every\" scrivi quanti secondi, per esempio: every 5 seconds:"); return false; }
            r.chi = "gioco"; r.evento = "ogni"; r.conChi = Num(v[1].n);
            if (fineH > 2 && !(fineH == 3 && (v[2].low == "seconds" || v[2].low == "second" || v[2].low == "s")))
                Errore("Dopo il numero scrivi solo \"seconds\", per esempio: every 5 seconds:");
        } else if (k0 == "while") {
            // while Fuoco 1 is on
            int fin = fineH;
            if (fin >= 3 && v[fin - 1].low == "on" && v[fin - 2].low == "is") fin -= 2;
            else { Errore("Si scrive cosi': while Fuoco 1 is on:  (\"mentre l'effetto e' acceso\", ogni secondo)."); return false; }
            r.chi = "effetto"; r.evento = "fx_mentre";
            r.conChi = Nome(v, 1, fin, nomi.fx, "l'effetto");
        } else {
            ok = Quando(v, 1, fineH, r);
        }
        if (!ok) return false;
        if (se >= 0) {
            if (r.evento == "variabile") { Errore("Con \"when monete >= 10\" la condizione c'e' gia': togli la parte \"if\"."); return false; }
            if (!Condizione(v, se + 1, fine, r)) return false;
        }
        return true;
    }

    bool Quando(const std::vector<Tok>& v, int i, int fine, Regola& r) {
        auto Low = [&](int k) { return k < fine ? v[k].low : std::string(); };
        if (i >= fine) { Errore("Dopo \"when\" scrivi cosa succede, per esempio: when hero touches Cassa:"); return false; }
        // when game starts / when the game starts
        if ((Low(i) == "game" && Low(i + 1) == "starts" && i + 2 == fine) || (Low(i) == "the" && Low(i + 1) == "game" && Low(i + 2) == "starts" && i + 3 == fine)) {
            r.chi = "gioco"; r.evento = "inizio"; return true;
        }
        // when map Grotta Blu starts
        if (Low(i) == "map" || (Low(i) == "the" && Low(i + 1) == "map")) {
            int a = Low(i) == "map" ? i + 1 : i + 2;
            if (fine - 1 < a || Low(fine - 1) != "starts") { Errore("Si scrive cosi': when map Grotta Blu starts:"); return false; }
            r.chi = "gioco"; r.evento = "inizio";
            r.conChi = Nome(v, a, fine - 1, nomi.mappe, "la mappa");
            return true;
        }
        // when key E is pressed
        if (Low(i) == "key") {
            int b = fine;
            if (Low(b - 1) == "pressed") b--;
            if (Low(b - 1) == "is") b--;
            if (b != i + 2) { Errore("Si scrive cosi': when key E is pressed:  (un tasto: A-Z, 0-9, SPACE, ENTER, UP, DOWN, LEFT, RIGHT, CTRL, SHIFT, TAB)."); return false; }
            std::string t = Tasto(v[i + 1].t);
            if (t.empty()) { Errore("Non conosco il tasto \"" + v[i + 1].t + "\". Puoi usare: A-Z, 0-9, SPACE, ENTER, UP, DOWN, LEFT, RIGHT, CTRL, SHIFT, TAB."); return false; }
            r.chi = "eroe"; r.evento = "tasto"; r.conChi = t;
            return true;
        }
        if (Low(i) == "mouse" || (Low(i) == "the" && Low(i + 1) == "mouse")) { r.chi = "eroe"; r.evento = "clic"; return true; }
        if (Low(i) == "button") {
            if (i + 1 >= fine || v[i + 1].tipo != 1) { Errore("Si scrive cosi': when button 1 is pressed:  (il pulsante del joypad, da 1 a 17)."); return false; }
            r.chi = "eroe"; r.evento = "joypad"; r.conChi = Num(v[i + 1].n);
            return true;
        }
        // when monete >= 10
        for (int k = i; k < fine; k++)
            if (v[k].tipo == 4) {
                r.chi = "gioco"; r.evento = "variabile";
                return Condizione(v, i, fine, r);
            }
        // when Fuoco 1 turns on / off
        if (fine - i >= 3 && Low(fine - 2) == "turns" && (Low(fine - 1) == "on" || Low(fine - 1) == "off")) {
            r.chi = "effetto"; r.evento = Low(fine - 1) == "on" ? "fx_acceso" : "fx_spento";
            r.conChi = Nome(v, i, fine - 2, nomi.fx, "l'effetto");
            return true;
        }
        // chi + verbo
        std::string chi;
        int j = Soggetto(v, i, fine, chi);
        if (chi.empty() || j == i) { Errore("Non capisco chi fa l'azione: comincia con hero, an enemy, a character, anything o il nome di un personaggio o di un oggetto."); return false; }
        r.chi = chi;
        if (j >= fine) { Errore("Manca cosa fa " + Unisci(v, i, j) + ": per esempio touches, picks up, hits, is defeated, enters..."); return false; }
        std::string w = Low(j), w2 = Low(j + 1);
        auto Con = [&](int a, const char* ev, bool serve, bool effetti) {
            r.evento = ev;
            if (a >= fine) {
                if (serve) { Errore(std::string("Manca con chi: per esempio when hero ") + (std::string(ev) == "raccoglie" ? "picks up Moneta" : "touches Cassa") + ":"); return false; }
                return true;
            }
            r.conChi = Oggetto(v, a, fine, effetti);
            return true;
        };
        auto Fine = [&](int a, const char* ev) {
            r.evento = ev;
            if (a < fine) { Errore("Dopo \"" + Unisci(v, j, a) + "\" non serve altro: togli \"" + Unisci(v, a, fine) + "\"."); return false; }
            return true;
        };
        if (w == "touches" || w == "touch") return Con(j + 1, "tocca", false, true);
        if ((w == "picks" && w2 == "up")) return Con(j + 2, "raccoglie", true, false);
        if (w == "collects") return Con(j + 1, "raccoglie", true, false);
        if (w == "hits") return Con(j + 1, "colpisce", false, false);
        if (w == "approaches") return Con(j + 1, "vicino", false, false);
        if ((w == "is" || w == "gets" || w == "comes") && w2 == "near") return Con(j + 2, "vicino", false, false);
        if (w == "is" && (w2 == "defeated" || w2 == "beaten")) return Fine(j + 2, "sconfitto");
        if (w == "dies") return Fine(j + 1, "sconfitto");
        if ((w == "is" || w == "gets") && w2 == "hurt") return Fine(j + 2, "ferito");
        if (w == "jumps") return Fine(j + 1, "salta");
        if (w == "flees" || (w == "runs" && w2 == "away")) return Fine(j + (w == "runs" ? 2 : 1), "fugge");
        if (w == "becomes") {
            int a = j + 1;
            if (Low(a) == "a") a++;
            if (Low(a) != "friend") { Errore("Si scrive cosi': when Lupo becomes friend:"); return false; }
            return Fine(a + 1, "diventa_amico");
        }
        if (w == "calls" && w2 == "for" && Low(j + 2) == "help") return Fine(j + 3, "chiama_aiuto");
        if (w == "enters") { r.evento = "fx_dentro"; if (j + 1 >= fine) { Errore("Manca in quale effetto: when an enemy enters Fuoco 1:"); return false; } r.conChi = Nome(v, j + 1, fine, nomi.fx, "l'effetto"); return true; }
        if (w == "leaves" || w == "exits") { r.evento = "fx_esce"; if (j + 1 >= fine) { Errore("Manca da quale effetto: when hero leaves Fuoco 1:"); return false; } r.conChi = Nome(v, j + 1, fine, nomi.fx, "l'effetto"); return true; }
        if ((w == "has" && w2 == "energy" && Low(j + 2) == "below") || (w == "energy" && w2 == "below")) {
            int a = w == "has" ? j + 3 : j + 2;
            if (a + 1 != fine || v[a].tipo != 1) { Errore("Si scrive cosi': when hero has energy below 2:"); return false; }
            r.evento = "energia"; r.conChi = Num(v[a].n);
            return true;
        }
        // fisica avanzata: when Masso crashes / crashes into the ground / crashes into Cassa, when Vetro breaks
        if (w == "crashes" || w == "bumps") {
            r.evento = "urta";
            int a = j + 1;
            if (a < fine && (Low(a) == "into" || Low(a) == "against" || Low(a) == "on")) a++;
            if (a < fine && Low(a) == "the") a++;
            if (a >= fine) { if (a > j + 1) { Errore("Contro che cosa? Per esempio: when Masso crashes into the ground:  oppure  when Masso crashes into Cassa:"); return false; } return true; }
            if (a + 1 == fine && (Low(a) == "ground" || Low(a) == "floor" || Low(a) == "terrain")) { r.conChi = "terreno"; return true; }
            r.conChi = Nome(v, a, fine, nomi.cose, "l'oggetto");
            return true;
        }
        if (w == "breaks") return Fine(j + 1, "si_rompe");
        static const std::vector<std::string> eventi = { "touches", "picks up", "collects", "hits", "is defeated", "is hurt", "is near", "jumps",
                                                         "enters", "leaves", "has energy below", "becomes friend", "calls for help", "flees",
                                                         "crashes", "breaks" };
        std::string forse = Vicino(w, eventi);
        Errore("Non capisco \"" + v[j].t + "\". Dopo chi fa l'azione scrivi cosa succede: touches, picks up, hits, is defeated, is hurt, is near, jumps, enters, leaves..." +
               (forse.empty() ? std::string() : " Forse volevi \"" + forse + "\"?"),
               forse.empty() ? "" : Sostituisci(v, j, j + 1, forse));
        return false;
    }

    static std::string Tasto(const std::string& t0) {
        std::string t = Min(t0);
        if (t.size() == 1 && ((t[0] >= 'a' && t[0] <= 'z') || Cifra(t[0]))) return std::string(1, (char)std::toupper((unsigned char)t[0]));
        static const std::map<std::string, std::string> m = { { "space", "SPAZIO" }, { "enter", "INVIO" }, { "up", "SU" }, { "down", "GIU" },
            { "left", "SINISTRA" }, { "right", "DESTRA" }, { "ctrl", "CTRL" }, { "shift", "SHIFT" }, { "tab", "TAB" } };
        auto it = m.find(t);
        return it == m.end() ? "" : it->second;
    }

    // --- Le azioni ---
    // A chi: it / hero / other / enemies / un nome. Restituisce l'indice dopo (o i se non c'e').
    int Bersaglio(const std::vector<Tok>& v, int i, int fine, std::string& b) {
        b.clear();
        if (i >= fine) return i;
        const std::string& w = v[i].low;
        if (w == "it" || w == "them") return i + 1;
        if (w == "hero") { b = "eroe"; return i + 1; }
        if (w == "other") { b = "altro"; return i + 1; }
        if (w == "enemies" || (w == "all" && i + 1 < fine && v[i + 1].low == "enemies")) { b = "nemici"; return i + (w == "all" ? 2 : 1); }
        if (w == "characters") { b = "personaggi"; return i + 1; }
        std::string n;
        int k = Cerca(v, i, fine, nomi.cose, n);
        if (k > 0) { b = n; return i + k; }
        return i;
    }
    // Un numero in fondo (facoltativo): toglie anche "for" e "seconds".
    bool NumeroInFondo(const std::vector<Tok>& v, int a, int& fine, float& n) {
        int f = fine;
        if (f > a && (v[f - 1].low == "seconds" || v[f - 1].low == "second" || v[f - 1].low == "s")) f--;
        if (f > a && v[f - 1].tipo == 1) {
            n = v[f - 1].n;
            f--;
            if (f > a && v[f - 1].low == "for") f--;
            fine = f;
            return true;
        }
        return false;
    }
    void Avanzo(const std::vector<Tok>& v, int a, int fine, const std::string& verbo) {
        if (a < fine) Errore("Non capisco \"" + Unisci(v, a, fine) + "\" dopo \"" + verbo + "\".");
    }

    bool Azione(const std::vector<Tok>& v, int a, int fine, Regola& r) {
        if (a >= fine) return true;
        AzioneRegola z;
        const std::string w = v[a].low;
        std::string w2 = a + 1 < fine ? v[a + 1].low : "";
        auto Ok = [&]() { r.azioni.push_back(z); return true; };
        auto Resto = [&](int i) { return Unisci(v, i, fine); };
        float n = 0;
        int f = fine;
        std::string b;
        if (w == "wait") { Errore("\"wait\" non esiste ancora. Per le cose che si ripetono usa una regola \"every 5 seconds:\"."); return false; }
        if (w == "stop" && w2 == "music") { z.tipo = "ferma_musica"; Avanzo(v, a + 2, fine, "stop music"); return Ok(); }
        if (w == "music") {
            if (w2 == "back") { z.tipo = "musica_prima"; Avanzo(v, a + 2, fine, "music back"); return Ok(); }
            if (w2 == "volume") {
                if (a + 3 != fine || v[a + 2].tipo != 1) { Errore("Si scrive cosi': music volume 0.5  (da 0 a 1)."); return false; }
                z.tipo = "smorza_musica"; z.numero = v[a + 2].n; return Ok();
            }
            if (a + 1 >= fine) { Errore("Quale musica? Per esempio: music Tema della Grotta"); return false; }
            z.tipo = "musica"; z.testo = Nome(v, a + 1, fine, nomi.brani, "la musica"); return Ok();
        }
        if (w == "play") {
            if (a + 1 >= fine) { Errore("Quale suono? Per esempio: play Colpo"); return false; }
            z.tipo = "suona"; z.testo = Nome(v, a + 1, fine, nomi.suoni, "il suono"); return Ok();
        }
        if (w == "say") {
            if (a + 1 >= fine) { Errore("Cosa devo scrivere? Per esempio: say \"Ciao!\""); return false; }
            z.tipo = "messaggio";
            if (v[a + 1].tipo == 2) {
                if (!v[a + 1].chiuso) Errore("Manca la virgoletta \" alla fine del messaggio.", testoRiga + "\"");
                z.testo = v[a + 1].t;
                Avanzo(v, a + 2, fine, "say \"...\"");
            } else z.testo = testoRiga.substr(v[a + 1].inizio, v[fine - 1].fine - v[a + 1].inizio);
            return Ok();
        }
        if (w == "go") {
            int i = a + 1;
            if (i < fine && v[i].low == "to") i++;
            if (i < fine && v[i].low == "map") i++;
            if (i >= fine) { Errore("In quale mappa? Per esempio: go to map Grotta Blu"); return false; }
            z.tipo = "vai_mappa"; z.testo = Nome(v, i, fine, nomi.mappe, "la mappa"); return Ok();
        }
        if (w == "turn" && (w2 == "on" || w2 == "off")) {
            z.tipo = w2 == "on" ? "fx_accendi" : "fx_spegni";
            if (a + 2 < fine && !(a + 3 == fine && v[a + 2].low == "all")) z.testo = Nome(v, a + 2, fine, nomi.fx, "l'effetto");
            return Ok();
        }
        if (w == "game" && w2 == "over") { z.tipo = "game_over"; Avanzo(v, a + 2, fine, "game over"); return Ok(); }
        if (w == "lose") { z.tipo = "game_over"; Avanzo(v, a + 1, fine, "lose"); return Ok(); }
        if (w == "win") { z.tipo = "vittoria"; Avanzo(v, a + 1, fine, "win"); return Ok(); }
        if (w == "slow" && w2 == "motion") {
            z.tipo = "rallenta";
            if (a + 2 < fine) { if (!NumeroInFondo(v, a + 2, f, n) || f != a + 2) { Errore("Si scrive cosi': slow motion 2  (secondi)."); return false; } z.numero = n; }
            return Ok();
        }
        if (w == "set") {
            // set monete to 5
            int to = -1;
            for (int k = a + 1; k < fine; k++) if (v[k].low == "to") to = k;
            if (to < 0 || to == a + 1 || to + 2 != fine || v[to + 1].tipo != 1) { Errore("Si scrive cosi': set monete to 5"); return false; }
            z.tipo = "imposta"; z.testo = Variabile(v, a + 1, to); z.numero = v[to + 1].n; return Ok();
        }
        if (w == "spawn") {
            if (NumeroInFondo(v, a + 1, f, n)) z.numero = n; else z.numero = 1;
            if (a + 1 >= f) { Errore("Cosa devo creare? Per esempio: spawn Pipistrello 2"); return false; }
            z.tipo = "crea"; z.testo = Nome(v, a + 1, f, nomi.cose, "il personaggio o l'oggetto"); return Ok();
        }
        if (w == "remove") {
            z.tipo = "togli";
            int i = Bersaglio(v, a + 1, fine, b);
            if (i == a + 1 && i < fine) { z.bersaglio = Nome(v, a + 1, fine, nomi.cose, "il personaggio o l'oggetto"); return Ok(); }
            z.bersaglio = b; Avanzo(v, i, fine, "remove"); return Ok();
        }
        if (w == "animate") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (i >= fine) { Errore("Quale animazione? Per esempio: animate it attacco"); return false; }
            z.tipo = "anima"; z.bersaglio = b; z.testo = Resto(i); return Ok();
        }
        if (w == "speed" || w == "energy" || w == "trust" || w == "fear") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (i + 1 != fine || v[i].tipo != 1) {
                Errore(std::string("Si scrive cosi': ") + (w == "speed" ? "speed it 2  (2 = veloce il doppio)" : w == "energy" ? "energy it -1" : w == "trust" ? "trust it +0.3  (da -1 a 1)" : "fear it +0.3  (da 0 a 1)"));
                return false;
            }
            z.tipo = w == "speed" ? "velocita" : w == "energy" ? "energia" : w == "trust" ? "fiducia" : "minaccia";
            z.bersaglio = b; z.numero = v[i].n; return Ok();
        }
        if (w == "jump") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (i < fine) { if (i + 1 != fine || v[i].tipo != 1) { Errore("Si scrive cosi': jump it 300  (il numero e' la forza, facoltativo)."); return false; } z.numero = v[i].n; }
            z.tipo = "salta"; z.bersaglio = b; return Ok();
        }
        if (w == "shoot") {
            if (NumeroInFondo(v, a + 1, f, n)) z.numero = n; else z.numero = 1;
            z.tipo = "spara";
            if (a + 1 < f) z.testo = Nome(v, a + 1, f, nomi.proiettili, "il proiettile");
            return Ok();
        }
        if (w == "color") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (i + 1 != fine) { Errore("Si scrive cosi': color it red  (red, green, blue, yellow, white, black, orange, purple, pink, cyan, gray o #rrggbb)."); return false; }
            std::string c = Colore(v[i].low);
            if (c.empty()) { Errore("Non conosco il colore \"" + v[i].t + "\": usa red, green, blue, yellow, white, black, orange, purple, pink, cyan, gray o #rrggbb."); return false; }
            z.tipo = "colore"; z.bersaglio = b; z.testo = c; return Ok();
        }
        if (w == "open") {
            z.tipo = "apri";
            int i = a + 1;
            if (i < fine && v[i].low == "all") { Avanzo(v, i + 1 < fine && v[i + 1].low == "doors" ? i + 2 : i + 1, fine, "open all"); return Ok(); }
            if (i < fine) {
                std::vector<std::string> porte;
                for (auto& o : p.oggetti) if (o.funzione == FunzioneOggetto::Porta || o.funzione == FunzioneOggetto::Chiave || o.funzione == FunzioneOggetto::Interruttore) porte.push_back(o.nome);
                if (porte.empty()) porte = nomi.cose;
                z.testo = Nome(v, i, fine, porte, "la porta");
            }
            return Ok();
        }
        if (w == "shake" || w == "darkness" || w == "burn" || w == "melt") {
            z.tipo = w == "shake" ? "scuoti" : w == "darkness" ? "buio" : w == "burn" ? "brucia" : "scioglie";
            if (a + 1 < fine) { if (a + 2 != fine || v[a + 1].tipo != 1) { Errore("Si scrive cosi': " + w + (w == "darkness" ? " 0.6  (da 0 a 1)" : w == "shake" ? " 0.3  (la forza, facoltativa)" : " 3  (quante caselle)")); return false; } z.numero = v[a + 1].n; }
            else if (w == "darkness") { Errore("Quanto buio? Per esempio: darkness 0.6  (da 0 a 1)"); return false; }
            return Ok();
        }
        if (w == "push") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (NumeroInFondo(v, i, f, n)) z.numero = n;
            std::string d = i < f ? v[i].low : "away";
            static const std::map<std::string, std::string> versi = { { "left", "sinistra" }, { "right", "destra" }, { "up", "su" }, { "down", "giu" }, { "away", "via" }, { "back", "via" } };
            auto it = versi.find(d);
            if (it == versi.end() || (i < f && i + 1 != f)) { Errore("Si scrive cosi': push it right 300  (left, right, up, down o away; il numero e' la forza, facoltativo)."); return false; }
            z.tipo = "spingi_fx"; z.bersaglio = b; z.testo = it->second; return Ok();
        }
        if (w == "effect") {
            if (NumeroInFondo(v, a + 1, f, n)) z.numero = n;
            if (a + 1 >= f) { Errore("Quale effetto? Per esempio: effect explosion  (sparks, explosion, big explosion, smoke, stars, hearts, magic, fireworks, bubbles, dust, lightning, teleport, ring, gold rain)."); return false; }
            std::string e = EffettoSemplice(Min(Unisci(v, a + 1, f)));
            if (e.empty()) {
                Errore("Non conosco l'effetto \"" + Unisci(v, a + 1, f) + "\": usa sparks, explosion, big explosion, smoke, stars, hearts, magic, fireworks, bubbles, dust, lightning, teleport, ring o gold rain. Per gli effetti realistici usa fx (es. fx fuoco).");
                return false;
            }
            z.tipo = "effetto"; z.testo = e; return Ok();
        }
        if (w == "fx") {
            if (NumeroInFondo(v, a + 1, f, n)) z.numero = n;
            if (a + 1 >= f) { Errore("Quale effetto realistico? Per esempio: fx fuoco  oppure  fx pioggia:temporale 10"); return false; }
            std::string k = Min(testoRiga.substr(v[a + 1].inizio, v[f - 1].fine - v[a + 1].inizio));
            std::string chiave = k;
            for (auto& c : chiave) if (c == ' ') c = '_';
            int tipo = 0, var = 0;
            if (!EffettoDaTesto(k, tipo, var) && !EffettoDaTesto(chiave, tipo, var)) {
                std::string forse = Vicino(k, nomi.catalogoFx);
                Errore("Non conosco l'effetto realistico \"" + k + "\"." + (forse.empty() ? std::string(" Guarda i nomi nella sezione Effetti speciali.") : " Forse volevi \"" + forse + "\"?"),
                       forse.empty() ? "" : Sostituisci(v, a + 1, f, forse));
                return false;
            }
            z.tipo = "fx"; z.testo = k; return Ok();
        }
        if (w == "flash") {
            if (NumeroInFondo(v, a + 1, f, n)) z.numero = n;
            z.tipo = "lampo";
            if (a + 1 < f) {
                std::string c = Colore(Min(Unisci(v, a + 1, f)));
                if (c.empty()) { Errore("Si scrive cosi': flash white 0.3  (colore facoltativo, durata in secondi facoltativa)."); return false; }
                z.testo = c;
            }
            return Ok();
        }
        if (w == "light") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (NumeroInFondo(v, i, f, n)) z.numero = n;
            if (i + 1 != f) { Errore("Si scrive cosi': light it red 120  (on, off o un colore: red, green, blue, yellow, white, purple, cyan; poi il raggio, facoltativo)."); return false; }
            static const std::map<std::string, std::string> luci = { { "on", "" }, { "off", "spegni" }, { "red", "rossa" }, { "green", "verde" }, { "blue", "blu" },
                { "yellow", "gialla" }, { "white", "bianca" }, { "purple", "viola" }, { "cyan", "azzurra" } };
            auto it = luci.find(v[i].low);
            if (it == luci.end()) { Errore("La luce puo' essere on, off, red, green, blue, yellow, white, purple o cyan."); return false; }
            z.tipo = "luce"; z.bersaglio = b; z.testo = it->second; return Ok();
        }
        if (w == "freeze" || w == "slow" || w == "flee" || w == "scare") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (NumeroInFondo(v, i, f, n)) z.numero = n;
            if (i != f) { Errore("Si scrive cosi': " + w + " it for 3 seconds"); return false; }
            z.tipo = w == "freeze" ? "congela" : w == "slow" ? "frena" : "scappa"; z.bersaglio = b; return Ok();
        }
        if (w == "behave") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (NumeroInFondo(v, i, f, n)) z.numero = n;
            static const std::map<std::string, std::string> modi = { { "flee", "scappa" }, { "still", "fermo" }, { "patrol", "pattuglia" }, { "chase", "insegue" },
                { "fly", "vola" }, { "shoot", "spara" }, { "normal", "come prima" } };
            auto it = i + 1 == f ? modi.find(v[i].low) : modi.end();
            if (it == modi.end()) { Errore("Si scrive cosi': behave it chase for 5 seconds  (flee, still, patrol, chase, fly, shoot o normal)."); return false; }
            z.tipo = "comportamento"; z.bersaglio = b; z.testo = it->second; return Ok();
        }
        // fisica avanzata: launch it up 400, blast 500, gravity 0.3, break it
        if (w == "launch") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (NumeroInFondo(v, i, f, n)) z.numero = n;
            static const std::map<std::string, std::string> versi = { { "left", "sinistra" }, { "right", "destra" }, { "up", "su" }, { "down", "giu" }, { "away", "via" } };
            if (i < f) {
                auto it = versi.find(v[i].low);
                if (it == versi.end() || i + 1 != f) { Errore("Si scrive cosi': launch it up 400  (up, down, left, right o away; il numero e' la forza, facoltativo). Vale per gli oggetti con la fisica avanzata."); return false; }
                z.testo = it->second;
            }
            z.tipo = "fisica_spingi"; z.bersaglio = b; return Ok();
        }
        if (w == "blast") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (NumeroInFondo(v, i, f, n)) z.numero = n;
            if (i != f) { Errore("Si scrive cosi': blast 500  oppure  blast it 500  (un'onda d'urto che scaglia via gli oggetti con la fisica avanzata; il numero e' la forza)."); return false; }
            z.tipo = "fisica_esplosione"; z.bersaglio = b; return Ok();
        }
        if (w == "gravity") {
            if (a + 2 != fine || v[a + 1].tipo != 1) { Errore("Si scrive cosi': gravity 0.3  (1 normale, 0.3 come sulla Luna, 0 fluttuano, -1 cadono verso l'alto)."); return false; }
            z.tipo = "fisica_gravita"; z.numero = v[a + 1].n; return Ok();
        }
        if (w == "break") {
            int i = Bersaglio(v, a + 1, fine, b);
            if (i == a + 1 && i < fine) { z.bersaglio = Nome(v, a + 1, fine, nomi.cose, "l'oggetto"); z.tipo = "fisica_rompi"; return Ok(); }
            z.tipo = "fisica_rompi"; z.bersaglio = b; Avanzo(v, i, fine, "break"); return Ok();
        }
        // variabili: score +10, hearts -1, monete +1, monete = 0
        int op = -1;
        for (int k = a; k < fine; k++) if (v[k].tipo == 4) { op = k; break; }
        if (op > a && op + 2 == fine && v[op + 1].tipo == 1 && (v[op].t == "=" || v[op].t == "==")) {
            z.tipo = "imposta"; z.testo = Variabile(v, a, op); z.numero = v[op + 1].n; return Ok();
        }
        bool numeroDi = !E(Verbi(), w) || w == "score" || w == "points" || w == "hearts";
        if (fine - a >= 2 && v[fine - 1].tipo == 1 && (v[fine - 1].t[0] == '+' || v[fine - 1].t[0] == '-') && op < 0 && numeroDi) {
            std::string var = Variabile(v, a, fine - 1);
            z.numero = v[fine - 1].n;
            if (var == "punti") z.tipo = "punti";
            else if (var == "cuori") z.tipo = "cuori";
            else { z.tipo = "aumenta"; z.testo = var; }
            return Ok();
        }
        if (fine - a >= 2 && v[fine - 1].tipo == 1 && op < 0 && numeroDi) {
            Errore("Per cambiare un numero scrivi " + Unisci(v, a, fine - 1) + " +" + v[fine - 1].t + " (aggiunge) oppure " + Unisci(v, a, fine - 1) + " = " + v[fine - 1].t + " (imposta).",
                   Sostituisci(v, fine - 1, fine, "+" + v[fine - 1].t));
            return false;
        }
        static const std::vector<std::string> azioni = { "play", "music", "stop music", "say", "score", "hearts", "set", "go to map", "spawn", "remove", "animate",
            "speed", "jump", "shoot", "color", "open", "shake", "push", "win", "lose", "game over", "effect", "fx", "turn on", "turn off", "flash", "light",
            "darkness", "slow motion", "freeze", "slow", "flee", "behave", "burn", "melt", "energy", "trust", "fear" };
        std::string forse = Vicino(w, azioni);
        Errore("Non conosco l'azione \"" + v[a].t + "\"." + (forse.empty() ? std::string(" Premi Parole per vedere tutte le azioni.") : " Forse volevi \"" + forse + "\"?"),
               forse.empty() ? "" : Sostituisci(v, a, a + 1, forse));
        return false;
    }

    static std::string Colore(const std::string& c) {
        static const std::map<std::string, std::string> m = { { "red", "#ff4a3a" }, { "green", "#5cff7a" }, { "blue", "#4a7aff" }, { "yellow", "#ffd84a" },
            { "white", "#ffffff" }, { "black", "#101018" }, { "orange", "#ff9a3a" }, { "purple", "#c07aff" }, { "pink", "#ff7ab8" }, { "cyan", "#6ae8ff" },
            { "gray", "#9a9aa8" }, { "grey", "#9a9aa8" } };
        auto it = m.find(c);
        if (it != m.end()) return it->second;
        if (c.size() == 7 && c[0] == '#') { for (size_t i = 1; i < 7; i++) if (!std::isxdigit((unsigned char)c[i])) return ""; return c; }
        return "";
    }
    static std::string EffettoSemplice(const std::string& e) {
        static const std::map<std::string, std::string> m = { { "sparks", "scintille" }, { "explosion", "esplosione" }, { "big explosion", "grande esplosione" },
            { "smoke", "fumo" }, { "stars", "stelle" }, { "hearts", "cuori" }, { "magic", "magia" }, { "fireworks", "fuochi d'artificio" }, { "bubbles", "bolle" },
            { "dust", "polvere" }, { "lightning", "fulmine" }, { "teleport", "teletrasporto" }, { "ring", "anello di luce" }, { "ring of light", "anello di luce" },
            { "gold rain", "pioggia d'oro" } };
        auto it = m.find(e);
        if (it != m.end()) return it->second;
        for (auto& n : NomiEffettoSpeciale()) if (Ug(n, e)) return n;
        return "";
    }

    // Divide le azioni separate da virgole.
    void Azioni(const std::vector<Tok>& v, int a, int fine, Regola* r) {
        int i = a;
        while (i < fine) {
            int j = i;
            while (j < fine && !(v[j].tipo == 3 && v[j].t == ",")) j++;
            if (j > i) {
                if (r) Azione(v, i, j, *r);
            } else if (j < fine && i > a) Errore("Due virgole di fila: togline una.");
            i = j + 1;
        }
    }

    // Parole italiane: un errore che spiega e propone la riga corretta; restituisce le parole tradotte.
    void Italiano(std::vector<Tok>& v) {
        std::string nuova = testoRiga;
        std::vector<std::string> trovate;
        int spost = 0;
        for (auto& t : v) {
            if (t.tipo != 0) continue;
            auto it = Italiane().find(t.low);
            if (it == Italiane().end() || nomi.paroleNomi.count(t.low)) continue;
            trovate.push_back("\"" + t.t + "\" si scrive \"" + (it->second.empty() ? std::string("(niente)") : it->second) + "\"");
            nuova = nuova.substr(0, t.inizio + spost) + it->second + nuova.substr(t.fine + spost);
            spost += (int)it->second.size() - (t.fine - t.inizio);
        }
        if (trovate.empty()) return;
        std::string m = "Le parole delle Frasi sono in inglese: ";
        for (size_t i = 0; i < trovate.size(); i++) m += (i ? ", " : "") + trovate[i];
        // pulizia della riga proposta: spazi doppi, " :" -> ":"
        std::string c;
        for (char ch : nuova) { if (ch == ' ' && !c.empty() && c.back() == ' ') continue; c += ch; }
        size_t q;
        while ((q = c.find(" :")) != std::string::npos) c.erase(q, 1);
        Errore(m + ".", c);
        int x;
        v = Parole(c, x);   // si continua con la riga corretta, per trovare gli altri errori
        testoRiga = c;
    }

    void Traduci(const std::string& testo) {
        Regola cor;
        bool aperta = false, corValida = false;
        int rigaCor = 0;
        auto Chiudi = [&]() {
            if (!aperta) return;
            ris.frasiTotali++;
            if (corValida && cor.azioni.empty()) {
                int salva = riga;
                riga = rigaCor;
                Errore("Questa regola non fa niente: dopo i due punti scrivi almeno un'azione, per esempio: play Colpo");
                riga = salva;
                corValida = false;
            }
            if (corValida) { ris.regole.push_back(cor); ris.rigaRegola.push_back(rigaCor); }
            aperta = false;
        };
        size_t pos = 0;
        riga = 0;
        while (pos <= testo.size()) {
            size_t a = testo.find('\n', pos);
            if (a == std::string::npos) a = testo.size();
            testoRiga = testo.substr(pos, a - pos);
            if (!testoRiga.empty() && testoRiga.back() == '\r') testoRiga.pop_back();
            pos = a + 1;
            rigaGrave = false;
            int com;
            std::vector<Tok> v = Parole(testoRiga, com);
            if (!v.empty()) {
                Italiano(v);
                const std::string& k0 = v[0].low;
                if (k0 == "when" || k0 == "every" || k0 == "while") {
                    Chiudi();
                    aperta = true; rigaCor = riga;
                    cor = Regola();
                    cor.gruppo = "frasi";
                    cor.azioni.clear();
                    int due = -1;
                    for (int k = 0; k < (int)v.size(); k++) if (v[k].tipo == 3 && v[k].t == ":") { due = k; break; }
                    if (due < 0) {
                        Errore("Manca il \":\" alla fine: la frase che comincia con \"" + v[0].t + "\" finisce con i due punti.", testoRiga + ":");
                        due = (int)v.size();
                    }
                    bool ok = Intestazione(v, due, cor);
                    Azioni(v, due + 1, (int)v.size(), &cor);
                    corValida = ok && !rigaGrave;
                } else if (!aperta) {
                    Errore("Questa azione non appartiene a nessuna regola: prima scrivi una riga che comincia con \"when\", per esempio: when hero touches Cassa:");
                } else {
                    // altre azioni della regola aperta (si accetta anche una virgola o i due punti di troppo)
                    int i0 = 0;
                    if (v[0].tipo == 3) i0 = 1;
                    Azioni(v, i0, (int)v.size(), &cor);
                    if (rigaGrave) corValida = false;
                }
            }
            riga++;
            if (a >= testo.size()) break;
        }
        Chiudi();
        std::stable_sort(ris.errori.begin(), ris.errori.end(), [](const ErroreFrasi& x, const ErroreFrasi& y) { return x.riga < y.riga; });
    }
};

// --- Dalla regola alle Frasi ------------------------------------------------------------------

std::string Chi(const std::string& c) {
    if (Ug(c, "eroe")) return "hero";
    if (c == "nemici") return "an enemy";
    if (c == "personaggi") return "a character";
    if (c == "*" || Ug(c, "qualsiasi") || c.empty()) return "anything";
    if (Ug(c, "gioco")) return "game";
    if (c == "effetto") return "anything";
    return c;
}
std::string ConChi(const std::string& c) {
    if (c.empty()) return "anything";
    return Chi(c);
}
std::string Bers(const std::string& b) {
    if (b.empty()) return "it";
    if (b == "eroe") return "hero";
    if (b == "altro") return "other";
    if (b == "nemici") return "enemies";
    if (b == "personaggi") return "characters";
    return b;
}
std::string VarIn(const std::string& v) {
    std::string m = Min(v);
    if (m == "punti" || m == "punteggio") return "score";
    if (m == "cuori" || m == "energia") return "hearts";
    if (m == "tempo") return "time";
    return v;
}
std::string TastoIn(const std::string& t) {
    static const std::map<std::string, std::string> m = { { "SPAZIO", "SPACE" }, { "INVIO", "ENTER" }, { "SU", "UP" }, { "GIU", "DOWN" },
        { "SINISTRA", "LEFT" }, { "DESTRA", "RIGHT" } };
    auto it = m.find(t);
    return it == m.end() ? t : it->second;
}
std::string Confronto(const std::string& c) { return c == "==" ? "=" : c; }

std::string AzioneIn(const AzioneRegola& a) {
    const std::string& t = a.tipo;
    std::string b = Bers(a.bersaglio);
    auto ConB = [&](const std::string& verbo) { return verbo + (a.bersaglio.empty() ? std::string(" it") : " " + b); };
    if (t == "suona") return "play " + a.testo;
    if (t == "musica") return "music " + a.testo;
    if (t == "ferma_musica") return "stop music";
    if (t == "messaggio") return "say \"" + a.testo + "\"";
    if (t == "aumenta") return VarIn(a.testo) + " " + Segno(a.numero == 0 ? 1 : a.numero);
    if (t == "imposta") return VarIn(a.testo) + " = " + Num(a.numero);
    if (t == "punti") return "score " + Segno(a.numero);
    if (t == "cuori") return "hearts " + Segno(a.numero);
    if (t == "energia") return ConB("energy") + " " + Segno(a.numero);
    if (t == "vai_mappa") return "go to map " + a.testo;
    if (t == "crea") return "spawn " + a.testo + (a.numero > 1 ? " " + Num(a.numero) : "");
    if (t == "togli") return "remove " + b;
    if (t == "anima") return ConB("animate") + " " + a.testo;
    if (t == "velocita") return ConB("speed") + " " + Num(a.numero > 0 ? a.numero : 1);
    if (t == "salta") return (a.bersaglio.empty() ? std::string("jump") : "jump " + b) + (a.numero > 0 ? " " + Num(a.numero) : "");
    if (t == "spara") return "shoot" + (a.testo.empty() ? std::string() : " " + a.testo) + (a.numero > 1 ? " " + Num(a.numero) : "");
    if (t == "colore") {
        static const std::map<std::string, std::string> m = { { "#ff4a3a", "red" }, { "#5cff7a", "green" }, { "#4a7aff", "blue" }, { "#ffd84a", "yellow" },
            { "#ffffff", "white" }, { "#101018", "black" }, { "#ff9a3a", "orange" }, { "#c07aff", "purple" }, { "#ff7ab8", "pink" }, { "#6ae8ff", "cyan" }, { "#9a9aa8", "gray" } };
        auto it = m.find(Min(a.testo));
        return ConB("color") + " " + (it == m.end() ? a.testo : it->second);
    }
    if (t == "apri") return a.testo.empty() ? "open all doors" : "open " + a.testo;
    if (t == "scuoti") return "shake" + (a.numero > 0 ? " " + Num(a.numero) : "");
    if (t == "spingi") return "push hero away" + (a.numero > 0 ? " " + Num(a.numero) : "");
    if (t == "vittoria") return "win";
    if (t == "game_over") return "game over";
    if (t == "fiducia") return ConB("trust") + " " + Segno(a.numero);
    if (t == "minaccia") return ConB("fear") + " " + Segno(a.numero);
    if (t == "effetto") {
        static const std::map<std::string, std::string> m = { { "scintille", "sparks" }, { "esplosione", "explosion" }, { "grande esplosione", "big explosion" },
            { "fumo", "smoke" }, { "stelle", "stars" }, { "cuori", "hearts" }, { "magia", "magic" }, { "fuochi d'artificio", "fireworks" }, { "bolle", "bubbles" },
            { "polvere", "dust" }, { "fulmine", "lightning" }, { "teletrasporto", "teleport" }, { "anello di luce", "ring" }, { "pioggia d'oro", "gold rain" } };
        auto it = m.find(Min(a.testo));
        return "effect " + (it == m.end() ? std::string("sparks") : it->second) + (a.numero > 0 ? " " + Num(a.numero) : "");
    }
    if (t == "fx") return "fx " + a.testo + (a.numero > 0 ? " " + Num(a.numero) : "");
    if (t == "fx_accendi") return "turn on " + (a.testo.empty() ? std::string("all") : a.testo);
    if (t == "fx_spegni") return "turn off " + (a.testo.empty() ? std::string("all") : a.testo);
    if (t == "lampo") {
        static const std::map<std::string, std::string> m = { { "#ff4a3a", "red" }, { "#ffffff", "white" }, { "#ffd84a", "yellow" }, { "#4a7aff", "blue" } };
        auto it = m.find(Min(a.testo));
        std::string c = a.testo.empty() ? "" : " " + (it == m.end() ? a.testo : it->second);
        return "flash" + c + (a.numero > 0 ? " " + Num(a.numero) : "");
    }
    if (t == "luce") {
        static const std::map<std::string, std::string> m = { { "", "on" }, { "spegni", "off" }, { "rossa", "red" }, { "verde", "green" }, { "blu", "blue" },
            { "gialla", "yellow" }, { "bianca", "white" }, { "viola", "purple" }, { "azzurra", "cyan" } };
        auto it = m.find(Min(a.testo));
        return ConB("light") + " " + (it == m.end() ? std::string("on") : it->second) + (a.numero > 0 ? " " + Num(a.numero) : "");
    }
    if (t == "buio") return "darkness " + Num(a.numero);
    if (t == "rallenta") return "slow motion" + (a.numero > 0 ? " " + Num(a.numero) : "");
    if (t == "spingi_fx") {
        static const std::map<std::string, std::string> m = { { "sinistra", "left" }, { "destra", "right" }, { "su", "up" }, { "giu", "down" }, { "giu'", "down" }, { "via", "away" } };
        auto it = m.find(a.testo);
        return ConB("push") + " " + (it == m.end() ? std::string("away") : it->second) + (a.numero > 0 ? " " + Num(a.numero) : "");
    }
    if (t == "frena" || t == "congela" || t == "scappa")
        return ConB(t == "frena" ? "slow" : t == "congela" ? "freeze" : "flee") + (a.numero > 0 ? " for " + Num(a.numero) + " seconds" : "");
    if (t == "comportamento") {
        static const std::map<std::string, std::string> m = { { "scappa", "flee" }, { "fermo", "still" }, { "pattuglia", "patrol" }, { "insegue", "chase" },
            { "vola", "fly" }, { "spara", "shoot" }, { "come prima", "normal" } };
        auto it = m.find(a.testo);
        return ConB("behave") + " " + (it == m.end() ? std::string("normal") : it->second) + (a.numero > 0 ? " for " + Num(a.numero) + " seconds" : "");
    }
    if (t == "brucia") return "burn" + (a.numero > 0 ? " " + Num(a.numero) : "");
    if (t == "scioglie") return "melt" + (a.numero > 0 ? " " + Num(a.numero) : "");
    if (t == "musica_prima") return "music back";
    if (t == "smorza_musica") return "music volume " + Num(a.numero);
    if (t == "fisica_spingi") {
        static const std::map<std::string, std::string> m = { { "sinistra", "left" }, { "destra", "right" }, { "su", "up" }, { "giu", "down" }, { "giu'", "down" }, { "via", "away" } };
        auto it = m.find(a.testo);
        return ConB("launch") + (it == m.end() ? std::string() : " " + it->second) + (a.numero > 0 ? " " + Num(a.numero) : "");
    }
    if (t == "fisica_esplosione") return "blast" + (a.bersaglio.empty() ? std::string() : " " + b) + (a.numero > 0 ? " " + Num(a.numero) : "");
    if (t == "fisica_gravita") return "gravity " + Num(a.numero);
    if (t == "fisica_rompi") return ConB("break");
    return "# " + t;
}

} // namespace

RisultatoFrasi TraduciFrasi(const std::string& testo, const ProgettoGioco& p) {
    Traduttore t(p);
    t.Traduci(testo);
    return t.ris;
}

RisultatoFrasi CompilaFrasi(ProgettoGioco& p) {
    RisultatoFrasi r = TraduciFrasi(p.frasi, p);
    // le nuove regole prendono il posto delle vecchie del foglio (le altre restano dove sono)
    int dove = -1;
    std::vector<Regola> altre;
    for (auto& x : p.regole) {
        if (x.gruppo == "frasi") { if (dove < 0) dove = (int)altre.size(); continue; }
        altre.push_back(x);
    }
    if (dove < 0) dove = (int)altre.size();
    altre.insert(altre.begin() + dove, r.regole.begin(), r.regole.end());
    p.regole = altre;
    return r;
}

std::string RegolaInFrasi(const Regola& r) {
    std::string h;
    const std::string& e = r.evento;
    std::string se = r.variabile.empty() ? "" : " if " + VarIn(r.variabile) + " " + Confronto(r.confronto) + " " + Num(r.valore);
    if (e == "inizio") h = r.conChi.empty() ? "when game starts" : "when map " + r.conChi + " starts";
    else if (e == "tocca") h = "when " + Chi(r.chi) + " touches " + ConChi(r.conChi);
    else if (e == "raccoglie") h = "when " + Chi(r.chi) + " picks up " + ConChi(r.conChi);
    else if (e == "colpisce") h = "when " + Chi(r.chi) + " hits " + ConChi(r.conChi);
    else if (e == "sconfitto") h = "when " + Chi(r.chi) + " is defeated";
    else if (e == "energia") h = "when " + Chi(r.chi) + " has energy below " + (r.conChi.empty() ? std::string("1") : r.conChi);
    else if (e == "vicino") h = "when " + Chi(r.chi) + " is near " + ConChi(r.conChi);
    else if (e == "ferito") h = "when " + Chi(r.chi) + " is hurt";
    else if (e == "salta") h = "when " + Chi(r.chi) + " jumps";
    else if (e == "tasto") h = "when key " + TastoIn(r.conChi.empty() ? std::string("A") : r.conChi) + " is pressed";
    else if (e == "clic") h = "when mouse is clicked";
    else if (e == "joypad") h = "when button " + (r.conChi.empty() ? std::string("1") : r.conChi) + " is pressed";
    else if (e == "ogni") h = "every " + (r.conChi.empty() ? std::string("1") : r.conChi) + " seconds";
    else if (e == "variabile") { h = "when " + VarIn(r.variabile) + " " + Confronto(r.confronto) + " " + Num(r.valore); se.clear(); }
    else if (e == "diventa_amico") h = "when " + Chi(r.chi) + " becomes friend";
    else if (e == "chiama_aiuto") h = "when " + Chi(r.chi) + " calls for help";
    else if (e == "fugge") h = "when " + Chi(r.chi) + " flees";
    else if (e == "fx_dentro") h = "when " + Chi(r.chi) + " enters " + r.conChi;
    else if (e == "fx_esce") h = "when " + Chi(r.chi) + " leaves " + r.conChi;
    else if (e == "fx_acceso") h = "when " + r.conChi + " turns on";
    else if (e == "fx_spento") h = "when " + r.conChi + " turns off";
    else if (e == "fx_mentre") h = "while " + r.conChi + " is on";
    else if (e == "urta") h = "when " + Chi(r.chi) + " crashes" + (r.conChi.empty() ? std::string() : r.conChi == "terreno" ? std::string(" into the ground") : " into " + r.conChi);
    else if (e == "si_rompe") h = "when " + Chi(r.chi) + " breaks";
    else h = "when " + Chi(r.chi) + " " + e;
    std::string s = (r.attiva ? "" : "# (spenta) ") + h + se + ":\n";
    for (auto& a : r.azioni) s += std::string(r.attiva ? "" : "# ") + "    " + AzioneIn(a) + "\n";
    if (r.azioni.empty()) s += "    # (nessuna azione)\n";
    return s;
}

const std::vector<EsempioFrasi>& EsempiFrasi() {
    static const std::vector<EsempioFrasi> v = {
        { "La cassa fa rumore e da' punti", "# La cassa fa rumore e da' punti\nwhen hero touches Cassa:\n    play Colpo\n    score +10\n" },
        { "Cassa sopra l'interruttore apre la porta", "# Un oggetto che tocca un altro oggetto\nwhen Cassa touches Interruttore:\n    open Porta Rossa\n    play Clic\n    say \"Si e' aperto un passaggio!\"\n" },
        { "Porta che si apre con la chiave", "# Una condizione con \"if\"\nwhen hero touches Porta Blu if chiavi >= 1:\n    open Porta Blu, chiavi -1\n" },
        { "Raccogliere monete", "when hero picks up Moneta:\n    monete +1\n    play Moneta\nwhen monete >= 10:\n    say \"10 monete: la porta si apre!\"\n    open all doors\n" },
        { "Un nemico cade nella trappola", "# Un nemico che tocca un oggetto\nwhen an enemy touches Trappola:\n    remove it\n    effect explosion\n    score +50\n" },
        { "Spingere un masso", "when hero touches Masso:\n    push it right 300\n    shake 0.3\n" },
        { "Nemici che arrivano col tempo", "# Ogni 10 secondi, ma al massimo 5 pipistrelli\nevery 10 seconds if pipistrelli < 5:\n    spawn Pipistrello 2\n    pipistrelli +2\n" },
        { "Il fuoco spaventa i nemici", "# Serve un effetto posato chiamato Fuoco 1 (sezione Effetti speciali)\nwhen an enemy enters Fuoco 1:\n    flee it for 3 seconds\nwhen hero enters Fuoco 1:\n    hearts -1\n    push hero away\n" },
        { "Musica e buio a inizio mappa", "when map Grotta Blu starts:\n    music Tema della Grotta\n    darkness 0.6\n    say \"Che buio... accendi la lanterna con L\"\nwhen key L is pressed:\n    light hero yellow 140\n" },
        { "Il boss e la vittoria", "when Re Eclisse is defeated:\n    effect fireworks 2\n    flash white 0.4\n    win\nwhen hero has energy below 2:\n    say \"Attento! Ti resta un solo cuore\"\n" },
        { "Un amico che aiuta", "when Lupo becomes friend:\n    say \"Il lupo ora ti segue!\"\n    color it cyan\nwhen Lupo calls for help:\n    behave enemies flee for 4 seconds\n" },
        { "Fisica: vetro, massi e dinamite", "# Servono oggetti con la fisica avanzata (sezione Oggetti)\nwhen Lastra di vetro breaks:\n    score +50\nwhen Masso rotolante crashes into the ground:\n    shake 0.15\nwhen hero touches Leva della dinamite:\n    blast 520\n    say \"BOOM! La torre crolla\"\n" },
        { "Interruttore a tempo", "when hero touches Leva:\n    turn on Fuoco 1\n    play Clic\nevery 20 seconds:\n    turn off Fuoco 1\n" },
    };
    return v;
}

std::string GuidaFrasiPerIA() {
    return
        "FRASI - il mini linguaggio delle interazioni dello Studio. Parole chiave in INGLESE, nomi come nel gioco (anche con spazi), "
        "messaggi tra virgolette. Una regola: riga 'when ...:' (oppure 'every N seconds:' / 'while <effetto> is on:'), poi le azioni "
        "una per riga rientrate di 4 spazi (o sulla stessa riga dopo i due punti, separate da virgole). '# ...' = appunto. "
        "Condizione facoltativa prima dei due punti: 'if <variabile> <op> <numero>' (op: >= <= = != > <; una sola condizione). "
        "Variabili speciali: score, hearts, coins, gems, lives, time.\n"
        "INTESTAZIONI: when game starts | when map <Mappa> starts | when <chi> touches <altro> | when <chi> picks up <oggetto> | "
        "when <chi> hits <nemico> | when <chi> is defeated | when <chi> is hurt | when <chi> is near <altro> | when <chi> jumps | "
        "when <chi> has energy below N | when <chi> becomes friend | when <chi> calls for help | when <chi> flees | "
        "when <chi> enters <effetto> | when <chi> leaves <effetto> | when <effetto> turns on | when <effetto> turns off | "
        "when key <A-Z|0-9|SPACE|ENTER|UP|DOWN|LEFT|RIGHT|CTRL|SHIFT|TAB> is pressed | when mouse is clicked | when button N is pressed | "
        "when <variabile> >= N | every N seconds | while <effetto> is on | "
        "(fisica avanzata) when <oggetto> crashes [into the ground | into <oggetto>] | when <oggetto> breaks.\n"
        "<chi>/<altro>: hero, an enemy, a character, anything, oppure il nome di un personaggio o oggetto. Anche oggetto contro oggetto: "
        "'when Cassa touches Interruttore:'; nemico contro oggetto: 'when an enemy touches Trappola:'. <effetto> = effetto posato con un nome.\n"
        "AZIONI (<a chi> facoltativo: it = chi ha fatto scattare la regola o la cosa toccata dall'eroe; hero; other = l'altro del tocco; enemies; un nome): "
        "play <suono> | music <brano> | music back | music volume 0.5 | stop music | say \"testo\" | score +10 | hearts -1 | <variabile> +1 | "
        "<variabile> = 0 | set <variabile> to 5 | go to map <Mappa> | spawn <nome> [N] | remove [<a chi>] | animate [<a chi>] <animazione> | "
        "speed [<a chi>] 2 | jump [<a chi>] [forza] | shoot [<proiettile>] [N] | color [<a chi>] red|green|blue|yellow|white|black|orange|purple|pink|cyan|gray|#rrggbb | "
        "open <porta> | open all doors | shake [0.3] | push [<a chi>] left|right|up|down|away [forza] | win | game over | "
        "effect sparks|explosion|big explosion|smoke|stars|hearts|magic|fireworks|bubbles|dust|lightning|teleport|ring|gold rain [forza] | "
        "fx <effetto realistico, es. fuoco o pioggia:temporale> [secondi] | turn on <effetto>|all | turn off <effetto>|all | flash [colore] [secondi] | "
        "light [<a chi>] on|off|red|green|blue|yellow|white|purple|cyan [raggio] | darkness 0.6 | slow motion 2 | freeze [<a chi>] for 2 seconds | "
        "slow [<a chi>] for 2 seconds | flee [<a chi>] for 3 seconds | behave [<a chi>] flee|still|patrol|chase|fly|shoot|normal [for N seconds] | "
        "burn [N] | melt [N] | energy [<a chi>] -1 | trust [<a chi>] +0.3 | fear [<a chi>] +0.3 | "
        "(solo oggetti con la fisica avanzata) launch [<a chi>] [up|down|left|right|away] [forza] | blast [<a chi>] [forza] | "
        "gravity 0.3 (1 normale, 0 fluttuano, -1 al contrario) | break [<a chi>].\n"
        "Esempio:\n# la cassa sull'interruttore\nwhen Cassa touches Interruttore:\n    open Porta Rossa\n    play Clic\n    say \"Si e' aperto un passaggio!\"\n"
        "Per scrivere nel foglio delle Frasi usa l'azione {\"tipo\":\"frasi\",\"modo\":\"aggiungi\",\"testo\":\"...\"} (aggiunge in fondo) oppure "
        "{\"tipo\":\"frasi\",\"modo\":\"sostituisci\",\"testo\":\"...\"} (riscrive tutto il foglio, per correggere gli errori: tieni tutto il resto uguale, "
        "compresi gli appunti). Usa solo nomi che esistono nel gioco (o creali con le altre azioni). Spiega sempre in italiano semplice, mai in inglese.";
}

std::vector<PezzoFrasi> ColoraFrasi(const std::string& riga, const ProgettoGioco* p) {
    std::vector<PezzoFrasi> v;
    int com;
    std::vector<Tok> t = Parole(riga, com);
    static std::vector<std::string> nomi;
    static const ProgettoGioco* ultimo = nullptr;
    static size_t firma = 0;
    if (p) {
        size_t f = p->personaggi.size() * 131 + p->oggetti.size() * 17 + p->effetti.size() * 7 + p->brani.size() * 3 + p->mondo.mappe.size();
        if (p != ultimo || f != firma) {
            nomi.clear();
            Nomi n(*p);
            for (auto* el : { &n.cose, &n.fx, &n.suoni, &n.brani, &n.mappe, &n.variabili }) nomi.insert(nomi.end(), el->begin(), el->end());
            ultimo = p; firma = f;
        }
    }
    bool primaParolaAzione = true;
    for (size_t i = 0; i < t.size(); i++) {
        const Tok& k = t[i];
        ParolaFrasi tipo = ParolaFrasi::Normale;
        if (k.tipo == 1) tipo = ParolaFrasi::Numero;
        else if (k.tipo == 2) tipo = ParolaFrasi::Testo;
        else if (k.tipo == 3 || k.tipo == 4) tipo = ParolaFrasi::Simbolo;
        else {
            std::string n;
            int q = p ? Cerca(t, (int)i, (int)t.size(), nomi, n) : 0;
            if (q > 0 && !E(Chiavi(), k.low)) {
                v.push_back({ k.inizio, t[i + q - 1].fine, ParolaFrasi::Nome });
                i += q - 1;
                primaParolaAzione = false;
                continue;
            }
            if (k.low == "when" || k.low == "every" || k.low == "while" || k.low == "if") tipo = ParolaFrasi::Chiave;
            else if (primaParolaAzione && E(Verbi(), k.low)) tipo = ParolaFrasi::Azione;
            else if (E(Chiavi(), k.low)) tipo = ParolaFrasi::Chiave;
        }
        primaParolaAzione = k.tipo == 3;
        v.push_back({ k.inizio, k.fine, tipo });
    }
    if (com >= 0) v.push_back({ com, (int)riga.size(), ParolaFrasi::Commento });
    return v;
}

std::vector<std::string> ParoleDaCompletare(const ProgettoGioco& p) {
    std::vector<std::string> v;
    for (auto& w : { "when", "every", "while", "if", "seconds", "hero", "an enemy", "a character", "anything", "touches", "picks up", "hits",
                     "is defeated", "is hurt", "is near", "jumps", "enters", "leaves", "has energy below", "becomes friend", "calls for help",
                     "turns on", "turns off", "game starts", "map", "key", "is pressed", "mouse is clicked", "play", "music", "stop music",
                     "say", "score", "hearts", "set", "go to map", "spawn", "remove", "animate", "speed", "jump", "shoot", "color", "open",
                     "open all doors", "shake", "push", "win", "game over", "effect", "fx", "turn on", "turn off", "flash", "light", "darkness",
                     "slow motion", "freeze", "slow", "flee", "behave", "burn", "melt", "energy", "trust", "fear", "it", "other", "enemies",
                     "for", "left", "right", "away", "explosion", "sparks", "fireworks", "crashes", "crashes into the ground", "breaks",
                     "launch", "blast", "gravity", "break" })
        v.push_back(w);
    Nomi n(p);
    for (auto* el : { &n.cose, &n.fx, &n.suoni, &n.brani, &n.mappe, &n.variabili })
        for (auto& x : *el) if (!E(v, x)) v.push_back(x);
    return v;
}
