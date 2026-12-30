// SCULTURA: i personaggi realistici dello Studio.
//
// Un personaggio non e' piu' una figurina disegnata: e' un corpo scolpito in 3D dal codice.
//  1. Si modella con forme morbide che si fondono tra loro (muscoli, ossa, pelle), ognuna legata a un osso.
//  2. La forma diventa una pelle di triangoli (metodo delle "surface nets") con i pesi per ogni osso.
//  3. A ogni fotogramma lo scheletro prende una posa e la scheda grafica piega la pelle.
//  4. Uno shader fa squame, pelliccia, cuoio, metallo, corno, occhi lucidi, con luce, ombra e riflessi.
// Le animazioni quindi sono continue: nessun numero fisso di fotogrammi, il corpo si gira davvero.
//
// Assi del personaggio: +X avanti, +Y in alto, +Z verso chi guarda. I piedi stanno a y = 0.
#pragma once
#include "raylib.h"
#include "raymath.h"
#include <functional>
#include <memory>
#include <string>
#include <deque>
#include <vector>

namespace scu {

enum Materia { SQUAME, PELLE, PELO, CORNO, METALLO, STOFFA, OCCHIO, MEMBRANA, UMIDO, GUSCIO, LUCE, SPETTRO, CUOIO };

constexpr int MAX_OSSA = 40;

struct Osso { int padre; Vector3 pos; };   // posizione a riposo, nel mondo del personaggio

// La posa: per ogni osso una rotazione (gradi, attorno a z = avanti/indietro, x = di lato, y = su se stesso),
// uno spostamento e una scala.
struct Posa {
    std::vector<Vector3> rot, sposta, scala;
    void Azzera(int n) { rot.assign(n, { 0, 0, 0 }); sposta.assign(n, { 0, 0, 0 }); scala.assign(n, { 1, 1, 1 }); }
};

// Una pelle: le forme dello stesso materiale che si fondono.
class Pelle {
public:
    Materia materia = PELLE;
    float ruvido = 0.5f, dettaglio = 1;     // lucentezza (0 specchio, 1 opaco), grandezza delle squame/pelo
    float passo = 0.03f;                    // finezza della pelle (piu' piccolo = piu' triangoli)
    Vector3 occhioC{ 0, 0, 0 }; float occhioR = 0; Color iride{ 230, 160, 40, 255 }; bool fessura = true;   // solo OCCHIO
    // forme
    Pelle& Palla(int osso, Vector3 c, float r, Color col, float k = 0.06f);
    Pelle& Uovo(int osso, Vector3 c, Vector3 semi, Color col, float k = 0.06f, Vector3 rotGradi = { 0, 0, 0 });
    Pelle& Arto(int osso, Vector3 a, Vector3 b, float ra, float rb, Color col, float k = 0.05f);
    Pelle& Cassa(int osso, Vector3 c, Vector3 semi, float tondo, Color col, float k = 0.02f, Vector3 rotGradi = { 0, 0, 0 });
    // cilindro lungo y: raggio in basso 'giu', in alto 'su' (cappelli, manici, barattoli)
    Pelle& Cilindro(int osso, Vector3 c, float giu, float su, float mezzo, float tondo, Color col, float k = 0.01f, Vector3 rotGradi = { 0, 0, 0 });
    Pelle& Togli(Vector3 c, Vector3 semi, float k = 0.02f, Vector3 rotGradi = { 0, 0, 0 });    // scava un uovo
    // colora ogni punto della pelle (macchie, pancia chiara, strisce)
    std::function<Color(Vector3 p, Vector3 n, Color base)> dipingi;
    // spine, aculei e ciuffi: 'quanti' coni sparsi dove 'dove' dice di si' (0..1), lunghezza e raggio, piegati verso 'verso'
    // radice con alfa 0 = il colore della pelle in quel punto
    struct Aculei { int quanti; float lungo, raggio; Vector3 verso; float piega; Color radice, punta; std::function<float(Vector3 p, Vector3 n)> dove; bool soloAculei = false; };
    std::vector<Aculei> aculei;
    // membrane (ali): file di punti da un dito all'altro; ogni punto ha il suo osso
    struct Vela { std::vector<std::vector<Vector3>> dita; std::vector<std::vector<int>> ossa; Color col, vena; float incavo; };
    std::vector<Vela> vele;

    float Distanza(Vector3 p) const;
    Vector3 Normale(Vector3 p) const;
    void Costruisci() { Calcola(); Invia(); }
    void Calcola();     // solo conti: si puo' fare in un altro filo (std::thread)
    void Invia();       // porta la forma nella scheda grafica (solo dal filo principale)                 // crea i triangoli e li manda alla scheda grafica
    void Libera();
    void DaSolo() { conForme = false; }   // solo aculei/vele, senza la pelle delle forme

    struct Prim { int osso, tipo; Vector3 a, b; float r1, r2, k; Color col; bool togli; Vector3 x, y, z; };
    std::vector<Prim> forme;
    std::vector<Mesh> mesh;
    int triangoli = 0;
private:
    bool conForme = true;
    void Pesi(Vector3 p, int ossa[3], float pesi[3]) const;
    Color Colore(Vector3 p) const;
    struct Dati { std::vector<float> v, n, t, w; std::vector<unsigned char> c; std::vector<unsigned short> i; };
    void Carica(Dati& d);
    int Vertice(Dati& d, Vector3 p, Vector3 n, Color c, const int o[3], const float w[3]) const;
};

class Modello {
public:
    std::vector<Osso> ossa;
    std::deque<Pelle> pelli;
    int Osso_(int padre, Vector3 pos) { ossa.push_back({ padre, pos }); return (int)ossa.size() - 1; }
    Pelle& Nuova(Materia m, float passo, float ruvido = 0.5f, float dettaglio = 1) {
        pelli.push_back(Pelle{}); Pelle& p = pelli.back(); p.materia = m; p.passo = passo; p.ruvido = ruvido; p.dettaglio = dettaglio; return p;
    }
    // un occhio per lato (z e -z); 'osso' = la testa
    void Occhi(int osso, Vector3 c, float r, Color iride, bool fessura);
    void Costruisci() { Calcola(); Invia(); }
    void Calcola() { for (auto& p : pelli) p.Calcola(); }
    void Invia() { for (auto& p : pelli) p.Invia(); pronto = true; }
    void Libera() { for (auto& p : pelli) p.Libera(); pelli.clear(); ossa.clear(); pronto = false; }
    // matrici mondo delle ossa per una posa
    void Matrici(const Posa& p, std::vector<Matrix>& out) const;
    Vector3 PuntoOsso(const std::vector<Matrix>& m, int osso) const;   // dove sta l'articolazione dopo la posa
    int Triangoli() const { int n = 0; for (auto& p : pelli) n += p.triangoli; return n; }
    bool pronto = false;
};

// Le luci della scena: ogni mondo ha le sue.
struct Luci {
    Vector3 dir{ -0.45f, 0.75f, 0.55f };   // da dove arriva la luce principale
    Color chiave{ 255, 244, 224, 255 }; float forza = 1.15f;
    Color cielo{ 130, 160, 210, 255 }, terra{ 70, 60, 55, 255 };      // luce diffusa dall'alto e dal basso
    Color contro{ 190, 220, 255, 255 }; float forzaContro = 0.7f;     // controluce sul bordo
};

struct Attore {
    const Modello* modello = nullptr;
    Posa posa;
    float giro = 25;           // gradi: 0 = verso destra, 90 = verso chi guarda, 180 = verso sinistra
    float rolla = 0;           // rotazione sul piano dello schermo (gradi)
    float inclina = 9;         // si guarda un po' dall'alto
    Vector2 schiaccia{ 1, 1 };
    float unita = 100;         // pixel per unita' del modello
    Vector2 centro{ 0, 0.55f };   // punto del modello (x, y) al centro del riquadro
    float mezzo = 1.1f;        // meta' riquadro, in unita' del modello
    Color tinta{ 255, 255, 255, 255 }; float mischia = 0;   // mischia la tinta (rosso per la rabbia, bianco per il colpo)
    float bagliore = 0;        // luce propria
    Vector2 sguardo{ 0, 0 };   // dove guardano gli occhi (-1..1)
    float pupilla = 0.5f;      // 0 fessura .. 1 tonda
};

// Il palco: disegna gli attori in 3D su una tela nascosta al doppio della risoluzione, poi li si posa nella scena 2D.
class Palco {
public:
    ~Palco();
    Luci luci;
    void Inizia();                              // svuota l'elenco
    int Aggiungi(const Attore& a);              // restituisce il numero dell'attore
    void Recita(float tempo);                   // disegna tutti (si puo' chiamare dentro BeginTextureMode del gioco)
    void Posa_(int i, Vector2 dove, float alfa = 1, float scala = 1, float rot = 0) const;   // il 'centro' dell'attore va in 'dove'
    void Ombra(int i, Vector2 dove, float alfa) const;   // la sagoma scura (ombra sullo sfondo)
    Image Foto(int i) const;                    // la figura dell'attore come immagine (colori non premoltiplicati), dopo Recita
    std::vector<Image> FotoTutte() const;       // le foto di tutti gli attori, leggendo la scheda grafica una volta sola
    int Quanti() const { return (int)attori.size(); }
private:
    std::vector<Attore> attori;
    std::vector<Rectangle> celle;
    RenderTexture2D tela{};
    int lato = 0;
};
void ChiudiScultura();   // libera gli shader

// Aiuti per le pose: gamba a due ossa (coscia, stinco) che porta la caviglia nel punto voluto (piano x-y).
// Restituisce le rotazioni attorno a z (gradi) di coscia e stinco rispetto alla posa a riposo.
void Gamba(Vector2 anca, Vector2 ginocchioRiposo, Vector2 cavigliaRiposo, Vector2 meta, float verso, float& rotCoscia, float& rotStinco);

}  // namespace scu
