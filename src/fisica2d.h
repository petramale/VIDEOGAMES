// Fisica avanzata: un piccolo motore a corpi rigidi in 2D, scritto da zero per lo Studio.
// Scatole e palle che cadono, rotolano, rimbalzano, scivolano, si impilano e crollano, con peso,
// attrito ed elasticita'. Il terreno della mappa (le caselle solide) diventa un insieme di
// rettangoli fissi; porte chiuse e piattaforme mobili sono corpi "cinematici" che spingono gli altri.
//
// Come funziona, in breve (impulsi sequenziali):
//  1. la gravita' cambia le velocita';
//  2. si cercano i contatti (scatola-scatola con gli assi separatori e il ritaglio dei lati,
//     palla-scatola, palla-palla), fino a due punti per coppia;
//  3. per alcune iterazioni si applicano impulsi nei punti di contatto: quello normale impedisce
//     di compenetrarsi (e fa rimbalzare), quello tangente e' l'attrito; gli impulsi del passo
//     precedente ripartono subito ("partenza a caldo"): per questo le pile restano ferme;
//  4. si spostano i corpi. Chi sta fermo per un po' si addormenta e non consuma piu' nulla.
// Unita': pixel del mondo, secondi, peso in "chili" (l'eroe pesa 60).
#pragma once
#include "comune.h"
#include <vector>
#include <map>
#include <cstdint>

namespace fis {

enum class Forma { Scatola = 0, Palla = 1 };
enum class TipoCorpo { Dinamico = 0, Cinematico = 1 };

struct Corpo {
    Forma forma = Forma::Scatola;
    TipoCorpo tipo = TipoCorpo::Dinamico;
    float hw = 8, hh = 8;          // meta' larghezza e meta' altezza (scatola)
    float r = 8;                   // raggio (palla)
    Vector2 p{ 0, 0 }, v{ 0, 0 };  // centro e velocita'
    float a = 0, w = 0;            // angolo (radianti) e velocita' angolare
    float m = 1, invM = 1, invI = 0;
    float attrito = 0.5f, elasticita = 0.2f;
    float rotolamento = 0.0f;      // resistenza al rotolamento (palle): 0 rotola per sempre
    bool ruota = true;             // false: resta sempre dritto (casse "da magazzino")
    bool attivo = true;
    bool sveglio = true;
    bool detrito = false;          // pezzo di un oggetto rotto: non urta gli altri detriti ne' l'eroe
    float vita = 0;                // detriti: secondi che restano
    Color colore = WHITE;          // detriti: colore
    int id = -1;                   // dato del gioco (indice dell'entita')
    float tSonno = 0;
    Vector2 p0{ 0, 0 }; float a0 = 0;   // posizione all'inizio del sottopasso (correzione delle compenetrazioni)
    // Risultati dell'ultimo passo (per rotture, suoni, eventi "urta")
    float urto = 0;                // velocita' d'urto piu' forte nell'ultimo passo (pixel/s)
    int urtoCon = -1;              // -2 terreno, altrimenti indice del corpo
    Vector2 urtoPunto{ 0, 0 };
    bool appoggiato = false;       // ha un contatto con qualcosa sotto
    void ImpostaPeso(float peso);  // calcola massa e inerzia dalla forma
    Rectangle Box() const;         // riquadro che lo contiene (allineato agli assi)
    int Vertici(Vector2* out, Vector2* normali) const;   // scatola: 4 vertici e 4 normali nel mondo
};

// Un contatto fra due forme (normale da A verso B).
struct Collisione {
    Vector2 n{ 0, 0 };
    int punti = 0;
    Vector2 p[2];
    float sep[2] = { 0, 0 };       // negativo = si compenetrano
    int chiave[2] = { 0, 0 };      // per riconoscere lo stesso punto al passo dopo
};
bool Collidi(const Corpo& A, const Corpo& B, Collisione& c);
// Un rettangolo (eroe, personaggi) contro un corpo: normale dal corpo verso il rettangolo e profondita'.
bool RettangoloCorpo(Rectangle r, const Corpo& b, Vector2& n, float& prof, Vector2& punto);
bool PuntoDentro(const Corpo& b, Vector2 p);

class Mondo {
public:
    Vector2 gravita{ 0, 900 };
    float attritoPavimento = 0;    // visuale dall'alto: i corpi strisciano sul pavimento e si fermano
    int iterazioni = 10;
    int sottoPassi = 2;
    std::vector<Corpo> corpi;

    void Svuota();
    // Terreno: rettangoli fissi (caselle unite). unaVia[i] = piattaforma attraversabile da sotto.
    void ImpostaTerreno(const std::vector<Rectangle>& r, const std::vector<char>& unaVia);
    const std::vector<Rectangle>& Terreno() const { return terreno; }
    int Aggiungi(const Corpo& c);
    void Passo(float dt);
    void Sveglia(int i);
    void SvegliaZona(Rectangle r);
    void Togli(int i);                                        // diventa inattivo (e sveglia chi ci stava sopra)
    void Impulso(int i, Vector2 imp, Vector2 punto);
    void Esplosione(Vector2 centro, float raggio, float forza);   // forza = velocita' data a un corpo vicino da 1 kg
    // Frammenti di un corpo rotto: piccoli pezzi che volano e svaniscono.
    void Frammenti(const Corpo& c, const std::vector<Color>& colori, int quanti);
    int Detriti() const;

private:
    struct PuntoC {
        Vector2 rA{ 0, 0 }, rB{ 0, 0 };
        float sep = 0, Pn = 0, Pt = 0, massaN = 0, massaT = 0, bias = 0, rimbalzo = 0;
        int chiave = 0;
    };
    struct Contatto {
        int a = -1, b = -1;       // b >= BASE_TERRENO: rettangolo del terreno
        Vector2 n{ 0, 0 };
        int punti = 0;
        PuntoC pt[2];
        float attrito = 0.5f, elasticita = 0;
        bool visto = false;
    };
    static constexpr int BASE_TERRENO = 1 << 20;
    std::vector<Rectangle> terreno;
    std::vector<char> terrenoUnaVia;
    std::vector<Corpo> fissi;      // i rettangoli del terreno come corpi immobili
    std::map<uint64_t, Contatto> contatti;
    // griglia per trovare in fretta i pezzi di terreno vicini
    float cella = 128;
    std::map<std::pair<int, int>, std::vector<int>> griglia;
    Corpo& Prendi(int k) { return k >= BASE_TERRENO ? fissi[k - BASE_TERRENO] : corpi[k]; }
    void TrovaContatti();
    void Contatta(int a, int b);
    void SottoPasso(float dt);
};

}  // namespace fis
