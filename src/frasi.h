// Frasi: il mini linguaggio per scrivere le interazioni del gioco.
// Le parole del linguaggio sono in inglese (when, if, every, touches, play, open...), i nomi sono
// quelli che dai tu nello Studio (Cassa, Porta Rossa, Fuoco 1...) e gli errori si spiegano in italiano.
//
//   # appunto
//   when hero touches Cassa:
//       play Colpo
//       score +10
//   when Cassa touches Interruttore: open Porta Rossa, say "Si e' aperto un passaggio!"
//
// Ogni frase "when ...:" diventa una Regola della Logica (gruppo "frasi"): funziona nella prova F5
// e negli .exe creati, esattamente come le regole fatte con i menu.
#pragma once
#include "progetto_gioco.h"
#include <string>
#include <vector>

struct ErroreFrasi {
    int riga = 0;                  // da 0
    bool grave = true;             // true = errore (la regola non vale), false = avviso (la regola vale lo stesso)
    std::string messaggio;         // in italiano, detto semplice
    std::string correzione;        // la riga intera corretta ("" = nessuna proposta)
};

struct RisultatoFrasi {
    std::vector<Regola> regole;          // solo quelle senza errori gravi
    std::vector<int> rigaRegola;         // riga del "when" di ogni regola
    std::vector<ErroreFrasi> errori;
    int frasiTotali = 0;                 // regole scritte (anche quelle con errori)
    int Gravi() const { int n = 0; for (auto& e : errori) n += e.grave ? 1 : 0; return n; }
};

// Traduce il testo nelle regole. I nomi del progetto servono per riconoscere i nomi con gli spazi
// e per avvisare quando un nome non esiste ("Forse volevi Cassa?").
RisultatoFrasi TraduciFrasi(const std::string& testo, const ProgettoGioco& p);
// Riscrive p.regole: toglie le regole del gruppo "frasi" e mette quelle tradotte da p.frasi (senza errori),
// nella stessa posizione delle vecchie. Restituisce il risultato della traduzione.
RisultatoFrasi CompilaFrasi(ProgettoGioco& p);
// Una regola (anche fatta con i menu) scritta in Frasi.
std::string RegolaInFrasi(const Regola& r);

// Esempi pronti (pulsante Esempi).
struct EsempioFrasi { const char* titolo; const char* testo; };
const std::vector<EsempioFrasi>& EsempiFrasi();
// La grammatica per l'IA (va nello stato quando sei nella Logica).
std::string GuidaFrasiPerIA();

// Colori della sintassi: per ogni pezzo della riga l'inizio (in byte) e il tipo.
enum class ParolaFrasi { Normale, Chiave, Azione, Numero, Testo, Commento, Simbolo, Nome };
struct PezzoFrasi { int inizio, fine; ParolaFrasi tipo; };
std::vector<PezzoFrasi> ColoraFrasi(const std::string& riga, const ProgettoGioco* p = nullptr);
// Parole e nomi da proporre mentre si scrive (completamento con Tab).
std::vector<std::string> ParoleDaCompletare(const ProgettoGioco& p);
