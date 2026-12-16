// Fisica avanzata: il gioco d'esempio "Torri in Bilico" e la raccolta "Fisica e crolli" da aggiungere a un gioco.
#pragma once
#include "progetto_gioco.h"

ProgettoGioco CreaTorriInBilico(StileGrafico stile = StileGrafico::Disegnato);
// Aggiunge al gioco gli oggetti, lo scenario e il brano della raccolta "Fisica e crolli" (quelli che mancano).
void AggiungiFisicaAlProgetto(ProgettoGioco& p);
