// Un foglio di testo su piu' righe per scrivere le Frasi: numeri di riga, parole colorate, segni sulle
// righe con un errore, selezione col mouse e con Maiuscolo, copia/taglia/incolla, annulla (Ctrl+Z),
// rientro automatico dopo i due punti e completamento delle parole con Tab.
#pragma once
#include "comune.h"
#include <functional>
#include <string>
#include <vector>

struct PezzoColorato { int inizio, fine; Color colore; };

class EditorTesto {
public:
    std::string id = "foglio";
    // segni: per ogni riga 0 niente, 1 avviso, 2 errore. completa: parole e nomi da proporre.
    // Restituisce true se il testo e' cambiato in questo fotogramma.
    bool Disegna(Rectangle r, const std::function<std::vector<PezzoColorato>(const std::string&)>& colora,
                 const std::vector<int>& segni, const std::vector<std::string>& completa);
    void Imposta(const std::string& testo);       // testo nuovo (tiene, se puo', la riga del cursore)
    std::string Testo() const;
    void Inserisci(const std::string& t);         // al cursore (al posto della selezione)
    void SostituisciRiga(int riga, const std::string& t);
    void Aggiungi(const std::string& t);          // in fondo, dopo una riga vuota; il cursore va li'
    void VaiA(int riga, int colonna = 0);
    int Riga() const { return cr; }
    int RigaSottoMouse() const { return rigaMouse; }
    bool HaFuoco() const;
    void Fuoco();
    float tFermo = 0;                             // secondi dall'ultima modifica

private:
    std::vector<std::string> righe{ "" };
    int cr = 0, cc = 0;                           // cursore: riga e colonna (in byte, sempre all'inizio di una lettera)
    int ar = 0, ac = 0;                           // ancora della selezione
    bool sel = false, trascina = false;
    float scorriY = 0, scorriX = 0, lampeggio = 0;
    bool seguiCursore = false;
    int rigaMouse = -1;
    struct Stato { std::vector<std::string> righe; int cr, cc; };
    std::vector<Stato> indietro, avanti;
    double ultimoRicordo = -10;
    // completamento
    std::vector<std::string> proposte;
    int propostaScelta = 0;
    bool propostePosso = true;

    void Ricorda(bool forza = false);
    void TogliSelezione();
    std::string Selezione() const;
    void Ordina(int& r0, int& c0, int& r1, int& c1) const;
    void Muovi(int dr, int dc, bool shift, bool parola);
    int Prima(int r, int c) const;                // colonna della lettera prima
    int Dopo(int r, int c) const;
    std::string ParolaPrima() const;              // la parola che si sta scrivendo (per il completamento)
    int ColonnaDaX(int riga, float x, int dim) const;
};
