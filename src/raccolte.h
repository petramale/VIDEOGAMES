// Le librerie dello Studio (le "raccolte"): personaggi, oggetti, caselle, scenari, musiche ed effetti
// da aggiungere al gioco con un clic. Stanno FUORI dal programma, in file .libreria nella cartella
// "Librerie" accanto all'exe: per averne una nuova basta metterci il file, senza ricompilare.
// I giochi creati non le usano: hanno gia' dentro tutto quello che serve.
//
// Un file .libreria e' un JSON:
//   { "formato": "studio-videogiochi/libreria-1", "nome", "descrizione", "autore",
//     "personaggi": [...], "oggetti": [...], "caselle": [...], "scenari": [...], "brani": [...], "effetti": [...],
//     "pixel": { gli stessi elenchi, solo quelli che cambiano nei giochi in pixel art (facoltativo) } }
// Ogni elemento e' scritto come nel file .gioco (progetto_json.h), con le immagini PNG in base64.
#pragma once
#include "progetto_gioco.h"

struct Raccolta {
    std::string nome, descrizione, autore;
    std::vector<PersonaggioDef> personaggi;
    std::vector<OggettoDef> oggetti;
    std::vector<Scenario> scenari;
    std::vector<CasellaDef> caselle;
    std::vector<Brano> brani;
    std::vector<EffettoSuono> effetti;
    int Totale() const { return (int)(personaggi.size() + oggetti.size() + scenari.size() + caselle.size() + brani.size() + effetti.size()); }
};

#define ESTENSIONE_LIBRERIA ".libreria"

struct InfoLibreria { std::string nome, descrizione, autore, file, errore; };   // errore: perche' non si legge (tutta o in parte)

std::string CartellaLibrerie();
void UsaCartellaLibrerie(const std::string& cartella);   // al posto di quella accanto all'exe (per le prove)
void RicaricaLibrerie();                       // rilegge la cartella; i riferimenti di CreaRaccolta non valgono piu'

int NumeroRaccolte();
const InfoLibreria& InfoRaccolta(int i);
const char* NomeRaccolta(int i);
const char* DescrizioneRaccolta(int i);
int IndiceRaccolta(const std::string& nome);   // -1 se non c'e'
// Letta dal file la prima volta che serve, poi tenuta in memoria. Vuota se l'indice non esiste.
const Raccolta& CreaRaccolta(int i, StileGrafico stile);

// Scrive un file .libreria. 'pixel' e' la versione per i giochi in pixel art (nullptr se non c'e').
bool SalvaLibreria(const std::string& file, const Raccolta& r, const Raccolta* pixel, std::string& errore);
// Aggiunge elementi alla libreria con quel nome (la crea se manca); quelli con lo stesso nome si sostituiscono.
bool AggiungiAllaLibreria(const std::string& nome, const Raccolta& elementi, StileGrafico stile, std::string& errore);
bool AggiungiAllaLibreria(const std::string& nome, const PersonaggioDef& p, std::string& errore);
// Copia un file .libreria nella cartella; se c'e' gia' una libreria con quel nome la aggiorna (la vecchia resta in .bak).
bool InstallaLibreria(const std::string& file, std::string& nome, std::string& errore);

// Un brano composto automaticamente (usato dalle raccolte e da "Nuovo brano" con uno stile).
//   stile: 0 allegro, 1 epico, 2 calmo, 3 misterioso, 4 spaziale, 5 battaglia
Brano ComponiBrano(const std::string& nome, int seme, int stile, int battute = 8);
const std::vector<std::string>& StiliBrano();
// Effetti sonori pronti.
std::vector<EffettoSuono> EffettiArcade();
std::vector<EffettoSuono> EffettiSpeciali();
EffettoSuono EffettoCasuale(int seme);
