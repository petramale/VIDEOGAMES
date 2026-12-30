// AMBIENTE: gli scenari realistici dei giochi.
//
//  Fondale  - un paesaggio in 3D calcolato dalla scheda grafica (raggi che attraversano colline, rocce, alberi, acqua,
//             grotte, sale di pietra) con ombre, riflessi, nebbia e nuvole. Si calcola una volta sola, quando comincia
//             il livello, insieme alla distanza di ogni punto; poi a ogni fotogramma si aggiungono parallasse,
//             acqua che si muove, foschia, raggi di luce e pulviscolo.
//  Terreno  - le piattaforme e i muri di una griglia fatti di materia vera: pietra col muschio, tronchi, roccia, corallo,
//             mattoni, metallo coi bulloni, marmo, terra, ghiaccio, pietra da castello. Bordi irregolari, rilievo, ombre.
//  Bolle    - bolle di sapone con i colori dell'iride, riflessi e forma elastica.
//  Morbide  - macchie di luce, fumo, schizzi e scintille dai bordi sfumati (per le particelle).
#pragma once
#include "raylib.h"
#include "scultura.h"
#include <vector>

namespace amb {

enum Luogo { STAGNO, CASCATA, GROTTA, MARE, MULINI, FONDERIA, ISOLE, GIARDINO, GHIACCIO, CASTELLO, CITTA, CIMITERO, SPIAGGIA, PORTO, PAGODA, CANYON, FRONTIERA, MONTAGNE, LUOGHI };
const char* NomeLuogo(int l);
enum Roba { R_MUSCHIO, R_TRONCO, R_ROCCIA, R_CORALLO, R_MATTONI, R_METALLO, R_MARMO, R_TERRA, R_GHIACCIO, R_CASTELLO, ROBE };

const char* NomeRoba(int r);
// Le luci adatte ai personaggi in quel luogo (per Palco::luci).
scu::Luci LuciDi(int luogo);

class Fondale {
public:
    ~Fondale() { Libera(); }
    // Calcola il paesaggio (una volta per livello). 'seme' cambia colline, alberi, nuvole.
    // Prima esce una versione leggera, poi Affina() (una volta a fotogramma) la rifa' in alta definizione un pezzo alla volta.
    void Prepara(int luogo, float seme);
    void Affina();
    // occhio: dove guarda la telecamera (-1..1, per la parallasse); velo: quanto si attenua per far risaltare il gioco (0..1)
    void Disegna(float tempo, Vector2 occhio, float velo = 0.25f, Color tinta = WHITE) const;
    void Libera();
    bool Pronto() const { return tela.id != 0; }
    int luogo = -1; float seme = -1;
private:
    void Pronta();
    RenderTexture2D tela{}, fine{}; float fatto = 1, pezzo = 0.004f;
};
void CalcolaSubito(int larghezza);   // per foto e filmati: tutto subito, largo cosi' (0 = normale)

class Terreno {
public:
    ~Terreno() { Libera(); }
    // celle: l x a, 0 = vuoto, altrimenti pieno (2 = piattaforma, 1 = muro); 'cella' = lato in pixel; origine in pixel.
    void Prepara(const std::vector<unsigned char>& celle, int l, int a, float cella, Vector2 origine, int roba, float seme, Color tinta, int L = 1920, int A = 1080);
    void Disegna(Color tinta = WHITE) const;         // terreno (con la sua ombra gia' sotto)
    void Ombra(Vector2 sposta, float forza) const;
    void Libera();
    float forza = 0.35f;          // quanto conta la tinta (0..1)
    int manto = 0;                // la copertura: 0 quella della materia, 1 erba, 2 sabbia, 3 neve, 4 senza erba
private:
    RenderTexture2D tela{}; Texture2D mappa{};
};

// Un cubo di pietra scolpito visto dall'alto di tre quarti (la piramide): la faccia di sopra e' smaltata col colore dato.
// 'usura' cambia crepe e scheggiature, 'luce' accende lo smalto. Il centro della faccia di sopra sta a (0.5, 0.2835) del lato.
class Cubo {
public:
    ~Cubo() { Libera(); }
    void Prepara(int roba, Color sopra, Color lati, float usura, float luce = 0, int lato = 384);
    void Disegna(Vector2 centroSopra, float larghezza, Color tinta = WHITE, float rot = 0) const;   // larghezza = del rombo di sopra
    void Libera();
    bool Pronto() const { return tela.id != 0; }
private:
    RenderTexture2D tela{};
};
// Le bolle si disegnano insieme: Inizia, tante Bolla, Fine.
void IniziaBolle(float tempo);
// c centro, r raggio, forma = schiacciamento (1,1 = tonda), gradi = direzione dello schiacciamento, tinta, riempi = quanto e' colorata dentro
void Bolla(Vector2 c, float r, Vector2 forma, float gradi, Color tinta, float riempi, float fase);
void FineBolle();

// macchie morbide: tipo 0 luce tonda, 1 fumo, 2 goccia lucida, 3 anello, 4 scintilla a stella
void Macchia(int tipo, Vector2 c, float r, Color col, float gradi = 0, float allunga = 1);
void ChiudiAmbiente();

}  // namespace amb
