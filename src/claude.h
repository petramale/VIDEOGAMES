// Categoria 7: creare i contenuti con Claude.
// Lo studio manda a Claude la tua descrizione e chiede in risposta un JSON preciso
// (uno sprite in pixel art o un livello giocabile), che poi controlla e importa.
#pragma once
#include <string>
#include <vector>

enum class TipoRichiesta { Sprite, Livello };

// --- Le intelligenze artificiali che lo studio sa usare ---------------------------------------
// Oltre a Claude: IA gratuite che girano sul tuo computer (Ollama, LM Studio, Jan, llama.cpp...)
// e IA su internet con piano gratuito (Gemini, Groq, OpenRouter, Mistral). Tutte ricevono lo
// stesso prompt e rispondono con lo stesso JSON di azioni.
enum class ApiIA { Anthropic, OpenAI, Ollama };   // il "dialetto" del server

struct FornitoreIA {
    const char* id;          // nome nel file ia_impostazioni.json
    const char* nome;        // come compare nello studio
    const char* sigla;       // corta, per la barra in alto e il pannello chiuso
    const char* gruppo;      // "pagamento", "locale", "gratis"
    ApiIA api;
    const char* url;         // indirizzo di serie (si puo' cambiare)
    const char* modello;     // modello di serie (vuoto = da scegliere con "Trova modelli")
    bool serveChiave;
    bool modoJson;           // il server accetta response_format json_object
    const char* sito;        // dove si scarica il programma o si prende la chiave
    const char* guida;       // due righe su come si prepara
};
const std::vector<FornitoreIA>& FornitoriIA();
int IndiceFornitore(const std::string& id);   // -1 se non esiste

struct ConfigClaude {
    int fornitore = 0;                        // indice in FornitoriIA() (0 = Claude)
    std::string chiave;                       // chiave del fornitore scelto
    std::string modello = "claude-opus-5-5";  // modello del fornitore scelto
    std::string url;                          // indirizzo del fornitore scelto
    static ConfigClaude Carica();             // ia_impostazioni.json + claude_chiave.txt + claude_modello.txt
    // Legge le impostazioni salvate per un fornitore (senza cambiare quello in uso).
    static ConfigClaude Per(int fornitore);
    bool Salva(std::string& errore) const;    // ricorda la scelta (e la chiave di Claude in claude_chiave.txt)
    const FornitoreIA& F() const;
    bool Pronta() const;                      // ha tutto per partire (chiave se serve, modello, indirizzo)
    std::string CosaManca() const;            // frase per l'utente se non e' pronta
    std::string Nome() const;                 // "Claude", "Ollama (gemma3)"...
    std::string Sigla() const;
    bool Locale() const;
};

// Richiesta "elenco modelli" al fornitore (per il pulsante Trova modelli).
void AvviaElencoModelli(const ConfigClaude& cfg);
// Dalla risposta del server all'elenco dei nomi dei modelli; false con errore se non si capisce.
bool LeggiElencoModelli(const ConfigClaude& cfg, const std::string& corpo, std::vector<std::string>& modelli, std::string& errore);
// Invia una conversazione al fornitore scelto (system + messaggi user/assistant gia' pronti).
void InviaConversazione(const ConfigClaude& cfg, const std::string& sistema,
                        const std::vector<std::pair<bool, std::string>>& messaggi, const char* sforzo);

class Claude {
public:
    void Invia(const ConfigClaude& cfg, TipoRichiesta tipo, const std::string& descrizione);
    // 0 nessuna richiesta, 1 in attesa, 2 risposta pronta, 3 errore
    int Stato() const;
    // JSON del contenuto (sprite o livello) estratto dalla risposta, oppure messaggio di errore.
    std::string Risultato() const;
    std::string ultimoErrore;              // vuoto se la risposta e' un JSON valido

    static std::string PromptSistema(TipoRichiesta tipo);
    static std::string EstraiJson(const std::string& testo);
    // Dalla risposta HTTP completa al JSON prodotto da Claude. Controlla il motivo di fine
    // (troppo lunga, rifiutata...), toglie eventuali ``` e salva tutto in claude_ultima_risposta.txt.
    static bool EstraiRisposta(const std::string& corpoHttp, std::string& json, std::string& errore);
    // Converte il JSON di un livello ({"righe": [...]}) nel testo letto dal motore.
    static bool LivelloDaJson(const std::string& json, std::string& testo, std::string& nome, std::string& errore);

    static const char* EsempioSprite();
    static const char* EsempioLivello();
};

// Chat con Claude dentro l'editor: Claude legge lo stato del progetto aperto e
// risponde con un messaggio e un elenco di modifiche da applicare.
struct MessaggioChat {
    bool utente;
    std::string testo;       // cio' che si vede nella chat
    std::string grezzo;      // per Claude: richiesta con lo stato, oppure il JSON della risposta
};

class ChatClaude {
public:
    std::vector<MessaggioChat> storia;
    // prompt vuoto = quello del vecchio editor a caratteri.
    void Invia(const ConfigClaude& cfg, const std::string& richiesta, const std::string& statoProgettoJson, const std::string& prompt = "");
    int Stato() const;                    // come Claude::Stato
    std::string RispostaGrezza() const;   // testo della risposta (JSON) o errore
    std::string ErroreLeggibile() const;  // se Stato() == 3: cosa e' andato storto, detto semplice
    ConfigClaude usata;                   // l'IA a cui e' andata l'ultima richiesta
    static std::string PromptSistema();
};
