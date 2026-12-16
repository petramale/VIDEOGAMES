// Sensazioni di gioco: come "si sente" il gioco quando si salta, si atterra, si colpisce e si viene colpiti.
// Sono manopole del progetto (sezione "Prova e migliora" > Sensazioni) che il motore usa in ogni partita:
//   salto      tempo di grazia dopo il bordo, memoria del tasto, caduta piu' pesante, salto corto lasciando il tasto
//   colpi      fermo-immagine all'impatto, contraccolpo, tremolio dello schermo, lampo bianco sul colpito
//   movimento  schiaccia e allunga (eroe e nemici), polvere all'atterraggio, scia nella corsa
// Un gioco salvato prima di questa versione non ha il campo "sensazioni": valgono i valori di serie,
// che riproducono il comportamento di prima (piu' un fermo-immagine e uno schiaccia-allunga leggeri).
#pragma once
#include <string>
#include <vector>

struct Sensazioni {
    // Salto
    float tempoGrazia = 0.10f;      // secondi in cui si puo' ancora saltare dopo aver lasciato il bordo
    float memoriaTasto = 0.12f;     // secondi in cui un salto premuto troppo presto viene ricordato
    float cadutaPesante = 1.0f;     // la gravita' in discesa e' moltiplicata per questo (1 = come in salita)
    float saltoCorto = 0.5f;        // lasciando il tasto la spinta verso l'alto si riduce a questa parte
    // Colpi
    float fermoColpo = 0.05f;       // fermo-immagine quando un colpo va a segno (secondi, 0 = niente)
    float contraccolpo = 1.0f;      // quanto vengono spinti indietro eroe e nemici colpiti
    float tremolio = 1.0f;          // forza del tremolio dello schermo (0 = spento)
    bool lampoColpo = true;         // il nemico colpito diventa bianco per un attimo
    // Movimento
    float schiaccia = 0.5f;         // schiaccia e allunga: 0 rigido, 1 molto elastico
    float polvere = 1.0f;           // polvere all'atterraggio e nei passi (0 niente, 2 tanta)
    bool scia = false;              // scia dietro l'eroe quando corre veloce
    bool nemiciElastici = true;     // anche i nemici si schiacciano quando vengono colpiti

    bool operator==(const Sensazioni& o) const;
    bool operator!=(const Sensazioni& o) const { return !(*this == o); }
    void Limita();                  // riporta ogni valore nel suo intervallo
};

// Modelli pronti (sezione Sensazioni, e per Claude): "Classico" sono i valori di serie.
struct ModelloSensazioni { const char* nome; const char* descrizione; Sensazioni s; };
const std::vector<ModelloSensazioni>& ModelliSensazioni();

// JSON (nel .gioco, per Claude e per il diario delle prove). DaJson cambia solo i campi presenti.
std::string SensazioniInJson(const Sensazioni& s);
bool SensazioniDaJson(const std::string& testo, Sensazioni& s, std::string& errore);
// Descrizione breve delle differenze rispetto a un'altra impostazione ("salto: caduta piu' pesante (1.4)").
std::string DifferenzeSensazioni(const Sensazioni& prima, const Sensazioni& dopo);
