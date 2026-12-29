// MEZZI: automobili, carri armati, aerei, navi, astronavi e alberi scolpiti in 3D come i personaggi, fotografati una volta
// da qualunque punto di vista (di lato, dall'alto, di sbieco) e pronti come figure per i giochi della Sala.
#pragma once
#include "raylib.h"
#include "scultura.h"

namespace mezzi {
enum Mezzo { BERLINA, SPORTIVA, FURGONE, CAMION, TRATTORE, MOTO, MONOPOSTO, TAGLIAERBA,
             CARRO, SCAFO, TORRETTA, ELICOTTERO, MOTOSCAFO, CANNONIERA, ROVER,
             BIPLANO, CACCIA_ELICA, BIMOTORE, BOMBARDIERE, JET,
             NAVETTA, CACCIA_STELLARE, CUNEO, DISCO, RAZZO, STAZIONE, ANELLO, SONDA, CANNONE, INCROCIATORE,
             QUERCIA, PINO, PALMA, CESPUGLIO, ROCCE, SACCHI,
             SATELLITE, CRISTALLO, ASTEROIDE, MINA, CISTERNA, CASSA, FORTEZZA, ANTENNA, PORTELLO, GIRANDOLA, CAMMINATORE, SCIAME, PRISMA, CITTA, ROVINE,
             FENICE, FENICE_CORPO, ALA_FUOCO, APE, FARFALLA, COCCINELLA,
             CASAMATTA, FORTE, BARACCA, TEMPIO, FUSTO, OBELISCO,
             DIRIGIBILE, ROBOT, COLOSSO, RUOTA,
             TARTARUGA, TRONCO, NINFEA, LUCCIO, GIRINO, CASA, BICI, FARO, LAMPIONE, OMBRELLONE, SPILLATRICE, GRANITA, OSTACOLO, GRIFONE, MANO, GUFO, PETARDO,
             GRILLO, ZANZARA, CUORE, FUNGO, FIORE, PACCO, BARATTOLO, CAROTA, MELANZANA, ZUCCA, PEPERONE, BOCCONCINO, PORTALE, STELLA, FALCO, POMODORO, LUCCIOLA, MEZZI };      // FORTE e TEMPIO: fase 1 = porta aperta
struct Tinte { Color corpo{ 200, 40, 36, 255 }, ali{ 235, 235, 240, 255 }, vetro{ 60, 90, 120, 255 }; float fase = 0; Color altro{ 42, 138, 232, 255 }; };      // fase 0..1: ali che battono, varianti
const char* NomeMezzo(int m);
void Scolpisci(scu::Modello& M, int mezzo, Tinte t);
// Una figura larga l e alta a: il mezzo la riempie per la parte 'riempi'. giro: 0 = muso a destra, 90 = verso chi guarda,
// 180 = a sinistra, 270 = visto da dietro; inclina: 0 = di lato, 90 = dall'alto; rolla: gira la figura sul foglio.
Texture2D Quadro(int l, int a, int mezzo, Tinte t, float giro = 0, float inclina = 12, float riempi = 0.94f, float rolla = 0);
void Scolpisci2(scu::Modello& M, int mezzo, Tinte t);      // la seconda parte dell'elenco (mezzi2.cpp)
void Scolpisci3(scu::Modello& M, int mezzo, Tinte t);      // la terza (mezzi3.cpp)
void AlaDiPenne(scu::Modello& M, float lato, float fase, Color c, Color punta, float grande = 1);      // un'ala, lato +1 o -1
Image Ritratto(int mezzo, Tinte t, float giro, float inclina, int lato, float rolla = 0);      // solo l'immagine, ritagliata
}  // namespace mezzi
