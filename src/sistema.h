// Funzioni che parlano direttamente con il sistema operativo.
// Stanno in un file separato perche' windows.h e raylib.h usano gli stessi nomi
// (Rectangle, DrawText, CloseWindow...) e non possono essere inclusi insieme.
#pragma once
#include <string>
#include <vector>

std::string PercorsoEseguibile();
std::string CartellaEseguibile();
std::string LeggiVariabileAmbiente(const char* nome);

// Richiesta HTTPS POST in un thread separato, per non bloccare la finestra.
// Stato: 0 nessuna richiesta, 1 in corso, 2 completata, 3 errore.
void HttpAvviaPost(const std::string& host, const std::string& percorso,
                   const std::string& intestazioni, const std::string& corpo);
// Come sopra ma con indirizzo completo (http:// o https://, porta facoltativa) e metodo GET o POST:
// serve per le IA locali (Ollama su http://localhost:11434...) e per gli altri fornitori.
void HttpAvvia(const std::string& metodo, const std::string& url,
               const std::string& intestazioni, const std::string& corpo);
// Divide "https://host:porta/percorso" nelle sue parti; false se l'indirizzo non si capisce.
bool DividiUrl(const std::string& url, bool& sicuro, std::string& host, int& porta, std::string& percorso);
int HttpStato();
void Dormi(int millisecondi);   // pausa senza finestra (per le prove da riga di comando)
std::string HttpRisposta();   // corpo della risposta, oppure descrizione dell'errore

// Su Linux un file deve essere marcato come eseguibile; su Windows non serve.
void RendiEseguibile(const std::string& percorso);

// La finestra "Apri" del sistema: restituisce i file scelti (vuoto se si annulla).
// 'estensioni' come { ".png", ".bmp" }. Su Linux usa zenity, se c'e'.
std::vector<std::string> ScegliFile(const std::string& titolo, const std::string& descrizione,
                                    const std::vector<std::string>& estensioni, bool multipli);
