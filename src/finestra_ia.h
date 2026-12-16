// Finestra "Intelligenza artificiale": si sceglie quale IA aiuta nello studio.
// Claude (a pagamento), IA gratuite sul tuo computer (Ollama, LM Studio, Jan, llama.cpp...)
// e IA su internet con piano gratuito (Gemini, Groq, OpenRouter, Mistral).
#pragma once
#include "comune.h"
#include "claude.h"
#include <string>
#include <vector>

class FinestraIA {
public:
    void Apri(const ConfigClaude& attuale);
    // Disegna dentro r. 'occupato' = una richiesta all'IA e' gia' in corso (non si puo' cercare i modelli).
    // Restituisce true quando l'utente sceglie "Usa questa IA": cfg e' aggiornata e salvata, avviso dice cosa e' successo.
    bool Disegna(Rectangle r, ConfigClaude& cfg, bool occupato, std::string& avviso);
private:
    ConfigClaude bozza;
    std::vector<std::string> modelli;
    std::string esito;             // risultato di "Trova modelli"
    bool esitoBuono = false;
    bool cerca = false;            // richiesta dei modelli in corso
    float scorriDx = 0, scorriSx = 0, tCerca = 0;
    void Scegli(int fornitore);
};
