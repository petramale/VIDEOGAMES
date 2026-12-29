// Controllo dei livelli: trova i problemi di una mappa prima ancora di giocarla.
//   - Vista laterale: simula i salti VERI dell'eroe (la stessa fisica del motore: gravita', salto, corsa,
//     doppio salto, salto corto, caduta pesante, molle) da ogni punto in cui si puo' stare in piedi, e
//     scopre dove si arriva. Vista dall'alto: percorso a quattro direzioni fra muri e porte.
//   - Con le chiavi: apre le porte man mano che le chiavi diventano raggiungibili.
//   - Segnala: uscita irraggiungibile, chiave chiusa dietro la porta che apre, chiave che non esiste,
//     punti in cui si resta intrappolati, oggetti da raccogliere irraggiungibili, piattaforme dove non
//     si arriva, oggetti dentro i muri, partenza nel muro o nel vuoto, porte verso mappe che non esistono.
// Lo usano l'editor dei mondi ("Mostra i salti", "Controlla il livello"), la sezione Prova e migliora
// e Claude (che riceve l'elenco dei problemi per spiegarli e proporre come correggerli).
#pragma once
#include "comune.h"
#include "mondo.h"
#include <string>
#include <vector>

struct ProgettoGioco;

struct ProblemaLivello {
    int gravita = 2;                // 3 grave (il livello non si finisce), 2 attenzione, 1 consiglio
    std::string titolo;             // una riga: "La chiave d'oro e' dietro la porta che apre"
    std::string spiegazione;        // perche' e' un problema
    std::string consiglio;          // come correggerlo
    int mappa = 0, cx = 0, cy = 0;  // dove (casella)
};

struct EsitoControllo {
    int mappa = 0;
    bool salti = false;             // vista laterale con la simulazione dei salti
    std::vector<ProblemaLivello> problemi;
    // Per l'editor: per ogni casella 0 niente, 1 ci si arriva (in piedi o dall'alto),
    // 2 appoggio dove non si arriva, 3 si resta intrappolati, 4 attraversata in salto
    int w = 0, h = 0;
    std::vector<unsigned char> celle;
    int appoggiRaggiunti = 0, appoggiTotali = 0;
    unsigned char Cella(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h ? celle[(size_t)y * w + x] : 0; }
    int Gravi() const { int n = 0; for (auto& p : problemi) n += p.gravita >= 3; return n; }
};

// Controlla una mappa (lib puo' essere nullptr: solo oggetti del motore).
EsitoControllo ControllaMappa(const ProgettoGioco* lib, const Mondo& m, int mappa);
// Tutte le mappe del mondo (le chiavi possono stare in un'altra mappa: lo controlla qui).
std::vector<EsitoControllo> ControllaMondo(const ProgettoGioco* lib, const Mondo& m);

// I salti possibili partendo in piedi dalla casella (cx, cy) (la casella vuota sopra il terreno).
struct ArcoSalto {
    std::vector<Vector2> punti;     // piedi dell'eroe, pixel della mappa
    int esito = 0;                  // 0 atterra, 1 cade nel vuoto, 2 finisce sulle spine
    int arrivoX = -1, arrivoY = -1; // casella dove atterra
    bool doppio = false;            // usa il doppio salto
};
std::vector<ArcoSalto> ArchiDiSalto(const ProgettoGioco* lib, const Mondo& m, int mappa, int cx, int cy);
// La casella (cx, cy) e' un appoggio (vuota con il terreno sotto)?
bool AppoggioLivello(const Mondo& m, int mappa, int cx, int cy);
// Quanto in alto e quanto lontano salta l'eroe (in caselle), per l'editor e per Claude.
void MisureSalto(const ProgettoGioco* lib, const Mondo& m, float& altezzaCaselle, float& lunghezzaCaselle);

// --- Navigatore per il robot collaudatore (sezione Prova e migliora) ---------------------------------
// Una mossa: camminare fino alla casella accanto, oppure portarsi a 'partenzaX' (fermi) e saltare
// tenendo il salto per 'tieniSalto' fotogrammi e la direzione 'dir' da 'dirDa' in poi (eventuale doppio salto).
struct MossaSalto {
    bool cammina = false;
    float partenzaX = 0;
    int dir = 0, tieniSalto = 999, dirDa = 0;
    bool doppio = false;
    bool molla = false;          // parte da una molla (basta starci sopra)
    int daX = 0, daY = 0, aX = 0, aY = 0;   // da quale appoggio a quale
};
// Il percorso di salti piu' breve dall'appoggio (sx, sy) fino a toccare una delle caselle obiettivo.
// 'aperte': i nomi delle porte gia' apribili (chiavi in tasca). false se non c'e' strada.
bool PianoDiSalti(const ProgettoGioco* lib, const Mondo& m, int mappa, int sx, int sy, const std::vector<std::pair<int, int>>& obiettivi,
                  const std::vector<std::string>& chiavi, std::vector<MossaSalto>& piano);
// La casella d'appoggio dei piedi dell'eroe (false se non e' su un appoggio).
bool AppoggioDeiPiedi(const Mondo& m, int mappa, Vector2 piedi, int& cx, int& cy);
// La mappa si gioca con i salti (vista laterale, non sparatutto, non rompicapo, non sott'acqua)?
bool MappaConSalti(const ProgettoGioco* lib, const Mondo& m, int mappa);

// Testo per Claude (e per il diario): i problemi trovati, mappa per mappa.
std::string ProblemiInTesto(const std::vector<EsitoControllo>& esiti, const Mondo& m, int massimo = 40);
