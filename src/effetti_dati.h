// Effetti speciali realistici: i dati (catalogo dei 30 effetti, parametri, effetti posati nelle mappe).
// Il motore che li anima e li disegna sta in effetti.h; qui solo cio' che si salva nel .gioco.
#pragma once
#include "comune.h"
#include <string>
#include <vector>

// I 30 effetti, in 6 famiglie. L'ordine e' quello del catalogo dello Studio: non cambiarlo
// (nei file si salva la chiave, non il numero, ma il numero serve per i menu).
enum class Fx {
    // Fuoco e calore
    Fuoco, Esplosione, Lava, Calore, Scintille,
    // Acqua
    Pioggia, Acqua, Cascata, Subacqueo, Neve,
    // Aria e cielo
    Vento, Fulmine, Lampo, Tuono, Nebbia, Nuvole, Tornado,
    // Terra
    Terremoto, Sabbia, Frana, Fango,
    // Magia ed energia
    Incantesimo, Ghiaccio, Elettricita, Gas, Portale,
    // Atmosfera
    Cielo, Natura, Fumo, Raggi,
    Totale
};

// Come si comporta un effetto quando lo si posa o lo si comanda.
enum class FormaFx {
    Zona,       // occupa un riquadro della mappa (lava, acqua, nebbia, fango...)
    Punto,      // nasce in un punto e resta (fuoco, cascata dall'alto, portale, tornado...)
    Scena,      // copre tutto lo schermo (pioggia, neve, vento, nuvole, cielo...)
    Colpo       // istantaneo: dura qualche secondo e finisce (esplosione, fulmine, tuono, terremoto...)
};

struct InfoFx {
    const char* chiave;            // nel file: "fuoco", "lava"...
    const char* nome;              // nel menu
    int famiglia;                  // indice in FamiglieEffetti()
    FormaFx forma;
    const char* descrizione;       // una riga per l'aiuto e per Claude
    std::vector<const char*> varianti;   // es. pioggia: "pioggerella", "pioggia", "temporale"
    Color colore;                  // colore naturale
    float durata;                  // per i Colpi: secondi (0 = continuo)
    const char* suono;             // descrizione del suono abbinato ("" = muto)
};

const InfoFx& InfoEffetto(int tipo);
inline const InfoFx& InfoEffetto(Fx f) { return InfoEffetto((int)f); }
constexpr int NumeroEffetti() { return (int)Fx::Totale; }
const std::vector<std::string>& FamiglieEffetti();
int EffettoDaChiave(const std::string& chiave);   // -1 se sconosciuta
std::vector<std::string> NomiEffetti();           // nomi per i menu, nell'ordine del catalogo

// Le manopole di ogni effetto (uguali per tutti: ognuno usa quelle che gli servono).
struct ParamFx {
    float intensita = 1;           // 0..2: quantita' (gocce, fiamme, densita' della nebbia...)
    float dimensione = 1;          // 0.3..3: grandezza delle fiamme, delle onde, del fulmine...
    float velocita = 1;            // 0.2..3: quanto e' rapido (scorrere della lava, del vento...)
    float vento = 0;               // -1..1: verso e forza del vento proprio (pioggia obliqua, fiamme piegate)
    Color colore{ 0, 0, 0, 0 };    // alfa 0 = colore naturale dell'effetto
    int variante = 0;              // vedi InfoFx::varianti
    float durata = 0;              // secondi: 0 = predefinita (continua per zone e scene)
    float ogni = 0;                // fulmini, tuoni, frane, eruzioni: ogni quanti secondi a caso (0 = solo se comandati)
    bool suono = true;             // suono abbinato
    bool ferisce = false;          // lava, fuoco, elettricita', gas: toccarli toglie energia all'eroe
    bool luce = true;              // illumina intorno (fuoco, lava, fulmini, magia...) anche nel buio
};

// Un effetto posato in una mappa (sezione Effetti speciali, o editor dei mondi).
struct EffettoMappa {
    std::string nome;              // per la Logica: "accendi l'effetto <nome>"
    int tipo = 0;                  // Fx
    Rectangle zona{ 0, 0, 64, 48 };    // pixel della mappa (per Punto: x,y = base, w,h = ingombro)
    bool attivo = true;            // gia' acceso quando si entra nella mappa
    ParamFx p;
};

ParamFx ParamPredefiniti(int tipo);
// Grandezza (pixel della mappa) di un effetto appena posato: la base sta nel punto scelto.
Vector2 GrandezzaEffetto(int tipo);
// "fulmine", "pioggia:temporale", "fuoco:2", "Nebbia"...: tipo e variante (-1 = quella predefinita).
bool EffettoDaTesto(const std::string& testo, int& tipo, int& variante);
// JSON (testo) di un effetto, usato da mondo.cpp e da Claude.
std::string EffettoMappaInJson(const EffettoMappa& e);
bool EffettoMappaDaJson(const std::string& testo, EffettoMappa& e, std::string& errore);
