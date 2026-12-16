// Prova e migliora: il robot collaudatore gioca il gioco piu' volte, misura dove si muore, quanto dura ogni
// mappa, dove si resta bloccati e quali oggetti nessuno prende; poi propone ritocchi concreti (da accettare
// o rifiutare uno per uno, tutti annullabili). I ritocchi vengono da regole dello Studio (funzionano anche
// senza IA) e, se si vuole, dall'IA scelta (Claude o una IA gratuita), che riceve i numeri delle prove.
// Ogni prova finisce nel diario del progetto.
#pragma once
#include "gioco.h"
#include "progetto_gioco.h"
#include "controllo_livello.h"
#include <memory>
#include <string>
#include <vector>

class Pilota;
class RobotSalti;

// I tre giocatori simulati: l'esperto non sbaglia, il medio a volte reagisce in ritardo, il principiante spesso.
enum class Bravura { Esperto, Medio, Principiante };
const char* NomeBravura(Bravura b);

struct StatMappa {
    std::string nome;
    int ingressi = 0, superate = 0;          // quante volte ci si e' entrati e quante si e' finita
    int morti = 0, colpi = 0, blocchi = 0;
    int cadute = 0;                          // morti per caduta nel vuoto
    float secondi = 0;                       // tempo totale passato nella mappa
    int daPrendere = 0, presi = 0;           // monete, gemme e oggetti da raccogliere
    std::vector<Vector2> puntiMorte, puntiBlocco, puntiColpo;
    bool robotInDifficolta = false;          // si cade vicino a una piattaforma mobile (il robot non le sa usare)
    float TempoMedio() const { return ingressi ? secondi / ingressi : 0; }
};

struct EsitoProva {
    int giri = 0, vittorie = 0;
    int vittoriePer[3] = { 0, 0, 0 }, giriPer[3] = { 0, 0, 0 };
    float secondiGioco = 0;
    std::vector<StatMappa> mappe;
    std::vector<EsitoControllo> controllo;   // controllo dei livelli fatto prima delle prove
    std::vector<std::string> note;
    bool arcade = false;
};

struct Proposta {
    std::string titolo, perche;
    std::string azioni;                      // JSON {"risposta":"...","azioni":[...]} per ApplicaRispostaProgetto ("" = solo da guardare)
    int mappa = -1, cx = -1, cy = -1;         // "Mostra": dove guardare nell'editor dei mondi
    bool daIA = false;
    int stato = 0;                           // 0 da decidere, 1 applicata, 2 scartata
};

class ProvaEMigliora {
public:
    ProvaEMigliora();
    ~ProvaEMigliora();
    // giri: quante partite gioca il robot (3 rapido, 8 normale, 16 approfondito); minuti: tempo massimo (reale).
    void Avvia(const ProgettoGioco& p, int giri, float minuti, uint64_t seme = 1);
    // Gioca per circa 'millisecondi' di calcolo; false quando ha finito (o e' stata fermata).
    bool Avanza(float millisecondi);
    void Ferma();
    bool InCorso() const { return inCorso; }
    bool Finita() const { return finita; }
    float Avanzamento() const;               // 0..1
    std::string Stato() const;               // "giro 3 di 8 (medio) - mappa 2 \"La vetta\""
    // La partita del robot da mostrare (nullptr finche' la partita nuova non ha fatto almeno un passo).
    Gioco* GiocoAttuale() { return fotogramma > 0 ? g.get() : nullptr; }
    const EsitoProva& Esito() const { return esito; }

    // Le proposte dello Studio (regole sui numeri delle prove e sul controllo dei livelli).
    std::vector<Proposta> ProposteDelloStudio(const ProgettoGioco& p) const;
    // Il testo per l'IA: i numeri delle prove, il controllo dei livelli e il formato della risposta.
    std::string RichiestaPerIA(const ProgettoGioco& p) const;
    static std::string PromptIA();           // aggiunta al prompt dello Studio
    // Dalla risposta dell'IA alle proposte (ognuna con le sue azioni).
    static std::vector<Proposta> ProposteDallIA(const std::string& risposta, std::string& messaggio);
    // Una voce del diario (JSON) con i numeri di questa prova.
    std::string VoceDiario(const std::string& impegno) const;
    std::string Riassunto() const;

private:
    ProgettoGioco progetto;
    std::unique_ptr<Gioco> g;
    std::unique_ptr<Pilota> pilota;
    std::unique_ptr<RobotSalti> robot;
    EsitoProva esito;
    bool inCorso = false, finita = false;
    int giriTot = 0, giro = 0, fotogramma = 0, mappaPrima = -1, vitePrima = 0, energiaPrima = 0;
    float tempoMax = 0, tempoUsato = 0, tMappa = 0, tFermo = 0, tSenzaProgressi = 0, secondiGiro = 0;
    Vector2 ultimaPos{ 0, 0 }, controlloPos{ 0, 0 };
    uint64_t seme = 1, rumore = 1;
    Comandi ultimiComandi;
    int presentiIngresso = 0, presentiOra = 0;
    Bravura BravuraGiro(int i) const { return i % 3 == 0 ? Bravura::Esperto : i % 3 == 1 ? Bravura::Medio : Bravura::Principiante; }
    void IniziaGiro();
    void FineGiro(bool vinto);
    void EntraMappa(int m);
    void EsceMappa(bool superata);
    int DaPrendere() const;
};

// Riga di comando: StudioVideogiochi --prova-e-migliora file.gioco [giri]
int ProvaEMiglioraDaRigaDiComando(int argc, char** argv);
