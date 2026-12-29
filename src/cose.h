// COSE: gli oggetti realistici dei giochi (frutta, gemme, pietre, ampolle), scolpiti in 3D come i personaggi e poi fotografati
// una volta sola in una figura pronta da disegnare, girare e far rotolare.
#pragma once
#include "raylib.h"
#include <functional>
#include "scultura.h"

namespace cose {
enum Cosa { CILIEGIE, BANANA, ANGURIA, MELA, UVA, ARANCIA, PERA, FRAGOLA, GEMMA_ROSSA, GEMMA_BLU, GEMMA_VERDE, PIETRA, AMPOLLA_ROSSA, AMPOLLA_BLU, AMPOLLA_ORO,
            QUADRO, STATUA, VASO, OROLOGIO, SCRIGNO, CORONA, CHIAVE, COSCIOTTO, UOVO, BIDONE, CHIAVE_INGLESE, TUBO, LAPIDE, PIGNA, CAMPANA,
            ASCIA, LANCIA, PUGNALE, TORCIA, ELMO, SACCO, MONETA, RAVANELLO, TAZZA, GELATO, PASTICCINO, TOTEM, SOFFIETTO, PIATTO,
            PANE_SOPRA, LATTUGA, FORMAGGIO, POMODORO, PROSCIUTTO, PANE_SOTTO, COSE };
const char* NomeCosa(int c);
// la figura della cosa (quadrata, centrata). Si crea alla prima richiesta e resta in memoria.
const Texture2D& Figura(int cosa);
// la disegna centrata in p, grande 'lato' pixel
void Disegna(int cosa, Vector2 p, float lato, float gradi = 0, Color tinta = WHITE);
// fotografa un modello qualsiasi (per le cose proprie di un gioco)
Texture2D Fotografa(const std::function<void(scu::Modello&)>& scolpisci, float mezzo, float giro = 25, float inclina = 14, int lato = 256);
// la stessa cosa come immagine ritagliata (yCentro = altezza del modello a meta' della foto)
Image Ritratto(const std::function<void(scu::Modello&)>& scolpisci, float mezzo, float giro, float inclina, int lato, float rolla = 0, float yCentro = 0);
void Chiudi();
}  // namespace cose
