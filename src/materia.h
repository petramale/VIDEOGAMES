// MATERIA: legno, pietra, terra, sabbia, metallo, mattoni... per piattaforme, travi, pavimenti e muri dei giochi della Sala.
//
// Ogni materia e' un quadro di 512x512 che si ripete senza giunte, calcolato la prima volta che serve: ha rilievo, usura e
// ombre gia' dentro ed e' chiaro e quasi neutro, cosi' prende il colore scelto da chi crea il gioco (la 'tinta').
#pragma once
#include "raylib.h"

namespace materia {

enum Tipo { ASSI, TRONCHI, PIETRA, ROCCIA, TERRA, SABBIA, METALLO, MATTONI, CEMENTO, PIASTRELLE, LASTRICO, FOGLIE, GHIACCIO, PRATO, ONDE, ASFALTO, TIPI };
enum Orlo { ERBA, FRANGIA_SABBIA, NEVE, MUSCHIO, ORLI };

const Texture2D& Di(int tipo);
const Color* Punti(int tipo);      // lo stesso quadro come 512 x 512 punti, per chi compone immagini

// Un rettangolo di materia. 'mondo' = quanto e' scorsa la scena (cosi' la materia si muove col terreno); 'scala' ingrandisce
// il disegno; 'smusso' = larghezza dei bordi illuminati (0 = nessun bordo); 'fondo' scurisce verso il basso (0..1).
void Lastra(int tipo, Rectangle r, Color tinta, Vector2 mondo = { 0, 0 }, float scala = 1, float smusso = 4, float fondo = 0);
// Una striscia fra a e b (il bordo di sopra), spessa 'alta' verso il basso: per travi e terreni in pendenza.
void Striscia(int tipo, Vector2 a, Vector2 b, float alta, Color tinta, float scala = 1, float inizio = 0);
// Un'asta tonda (pali, corde, tubi, pioli): piu' chiara da una parte, scura dall'altra.
void Asta(Vector2 a, Vector2 b, float spessore, Color c);
// Una scala a pioli, dal piede (basso) alla cima.
void Scala(float x, float alto, float basso, float larga, Color c);
// Ciuffi d'erba, sabbia, neve o muschio sul bordo di un terreno alto 'y'.
void Ciglio(int orlo, float x0, float x1, float y, float mondoX, Color tinta, float alto = 34);
// Ombra morbida sotto a una piattaforma (o a una persona).
void Ombra(Rectangle r, float forza = 0.45f, float sfuma = 26);
// Acqua dal livello y fino a 'fondo': onde, trasparenza, riflessi e luccichii.
void Acqua(float x0, float x1, float y, float fondo, float tempo, float mondoX = 0, Color tinta = { 40, 112, 168, 255 });
// Una bandiera di stoffa che sventola, dal piede dell'asta (x, y).
void Bandiera(float x, float y, float alta, Color stoffa, float tempo);
// Una trave d'acciaio a traliccio.
void Traliccio(Vector2 a, Vector2 b, float alta, Color c, float passo = 52);

void Chiudi();
}
