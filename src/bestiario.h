// BESTIARIO: le creature realistiche dei giochi (draghi, rospi, pipistrelli, scarabei, ricci, goblin, spettri...).
// Ogni creatura e' un Modello di scultura.h piu' un "corpo vivo" (Vivo) che la anima da solo: gli si dice dove si trova,
// quanto corre, se e' in aria, che cosa sta facendo; lui muove zampe, schiena, coda, ali, testa, occhi e respiro.
#pragma once
#include "scultura.h"
#include <memory>

namespace bestie {

// Una molla smorzata: tutto cio' che segue con un po' di ritardo (coda, testa, ali, schiacciamenti).
struct Molla {
    float x = 0, v = 0;
    void Segui(float meta, float dt, float k, float c) { int n = 1 + (int)(dt * 240); float h = dt / n; for (int i = 0; i < n; i++) { v += ((meta - x) * k - v * c) * h; x += v * h; } }
};

enum Azione { FERMO, ATTACCO, CARICA, COLPITO, FESTA, STORDITO, PRESO, SPAVENTO, RUGGITO, SALE, SEDUTO };

struct Moto {
    Vector2 pos{ 0, 0 };        // piedi, in pixel dello schermo
    Vector2 vel{ 0, 0 };        // pixel al secondo
    bool aTerra = true;
    int verso = 1;              // 1 destra, -1 sinistra
    Azione azione = FERMO;
    float tAzione = 0;          // secondi da quando e' cominciata
    Vector2 bersaglio{ 0, 0 };  // che cosa guarda (pixel)
    bool haBersaglio = false;
    float ira = 0;              // 0..1
    float mira = 999;           // persone: dove puntano le braccia (gradi, 0 = avanti, 90 = in alto); 999 = niente
    bool dueMani = false;       // la sinistra regge la canna
    float rinculo = 0;          // 0..1: il colpo appena partito
};

class Vivo {
public:
    virtual ~Vivo() {}
    float scala = 100;          // pixel per unita' del modello
    void Aggiorna(float dt, const Moto& m);          // avanza l'animazione
    scu::Attore Attore() const;                      // pronto per il Palco
    void Riparti() { nuovo = true; }
    float Fase() const { return passo; }
    bool PassoOra() const { return toccato; }        // un piede ha toccato terra in questo istante (polvere, suono)
    void Colpo(float forza) { schiaccio.v -= forza; }
protected:
    virtual void Anima(float dt) = 0;                // scrive 'posa'
    virtual const scu::Modello& Mod() const = 0;
    virtual void Riquadro(scu::Attore& a) const = 0; // centro e mezzo riquadro
    scu::Posa posa;
    Moto m;
    bool nuovo = true, toccato = false, eraATerra = true;
    float t = 0, passo = 0, corsa = 0, giro = 25, aria = 0, tBatti = 2, chiusi = 0, tAria = 0;
    float lunghezzaPasso = 0.9f;                     // unita' percorse in un ciclo di passi
    Molla schiaccio, piega, testaX, testaY, salita, giraM;
    float rolla = 0;
    unsigned seme = 777;
    float Caso(float a, float b) { seme = seme * 1664525u + 1013904223u; return a + (b - a) * ((seme >> 8) / 16777216.0f); }
    Vector2 sguardo{ 0, 0 };
    float pupilla = 0.35f;
};

struct ColoriDrago { Color dorso{ 158, 40, 18, 255 }, fianco{ 208, 84, 32, 255 }, pancia{ 240, 206, 150, 255 }, macchie{ 96, 24, 14, 255 }, corna{ 214, 190, 148, 255 }, vela{ 214, 104, 44, 255 }, iride{ 250, 190, 40, 255 }; };
std::unique_ptr<Vivo> CreaDrago(const ColoriDrago& c, float scala, int corporatura = 0);     // 0 cucciolo, 1 adulto
std::unique_ptr<Vivo> CreaRospo(Color dorso, Color pancia, float scala);
std::unique_ptr<Vivo> CreaRaganella(Color dorso, Color fianco, Color dita, float scala);
std::unique_ptr<Vivo> CreaVolpe(Color manto, float scala);
std::unique_ptr<Vivo> CreaBarrito(Color manto, Color tromba, Color zampe, float scala);     // testa su due zampe, occhi grandi, naso a tromba
std::unique_ptr<Vivo> CreaMollosso(Color ferro, Color ottone, float scala);     // il mastino di ferro sulla molla
// Le persone: corporatura vera (circa sette teste e mezza), abiti a strati. L'altezza e' 1 unita'.
struct Aspetto {
    Color pelle{ 222, 170, 134, 255 }, capelli{ 104, 48, 24, 255 }, iride{ 70, 130, 90, 255 };
    Color camicia{ 206, 192, 160, 255 }, giacca{ 112, 64, 34, 255 }, pantaloni{ 92, 84, 62, 255 }, stivali{ 66, 42, 28, 255 }, sciarpa{ 176, 36, 30, 255 };
    bool donna = true, conGiacca = true, conSciarpa = true, conBorsa = true;
    // il corredo dei mestieri (vuoto = niente)
    std::string cappello;       // carta, minatore, coloniale, cavaliere, cappuccio, mago, giullare, lavoro, cilindro, cuoco, fascia, elmetto, visiera, basco, bandana, berretto, postino, gnomo, corona, pilota, cowboy, bombetta, sombrero
    std::string oggetto;        // rullo, zappa, lanterna, spada, arco, ampolla, chiave, scopino, spargifarina, pala, lancia, ascia, fucile, blaster, coltello, granita, spruzzino, martello, lettera, bastone, pistola, mitra, lanciafiamme, razzi, dinamite, piccone, falce, canna, secchio
    Color coloreCappello{ 242, 193, 46, 255 }, pennacchio{ 216, 52, 42, 255 }, guanti{ 90, 70, 50, 255 }, cintura{ 90, 60, 34, 255 }, scudo{ 200, 52, 42, 255 };
    bool conGuanti = false, conCintura = false, conScudo = false, conSalopette = false, gambeNude = false, bracciaNude = false, baffi = false, sporco = false, macchie = false;
    bool conMantello = false, barba = false, conVeste = false, scheletro = false, bende = false;      // mantello sulle spalle, barba piena, veste lunga fino ai piedi (monaci, maghi, dame), ossa animate, bende da mummia
    Color mantello{ 122, 74, 34, 255 }, lama{ 206, 212, 222, 255 };      // lama = il metallo della spada
    int taglio = -1;            // capelli: 0 corti, 1 coda, 2 lunghi, 3 spettinati, 4 niente (-1 = secondo 'donna')
    std::string Firma() const;
};
std::unique_ptr<Vivo> CreaUmano(const Aspetto& a, float scala);
void PreparaUmano(const Aspetto& a);      // comincia a scolpirlo in un altro filo: quando si crea davvero e' (quasi) pronto
std::unique_ptr<Vivo> CreaPipistrello(Color pelo, Color ali, float scala);
std::unique_ptr<Vivo> CreaScarabeo(Color guscio, float scala);
std::unique_ptr<Vivo> CreaRiccio(Color aculei, float scala);
std::unique_ptr<Vivo> CreaGoblin(Color pelle, Color cuoio, float scala);
std::unique_ptr<Vivo> CreaSpettro(Color manto, float scala);
// Animali: ORSO si alza sulle zampe di dietro per ruggire e colpire. 'segno' = strisce, calze, maschera (secondo l'animale).
enum Animale { ORSO, CANE, TOPO, GATTO, LUPO, CINGHIALE, PANTERA, ANIMALI };
std::unique_ptr<Vivo> CreaAnimale(int quale, Color manto, Color segno, float scala);
std::unique_ptr<Vivo> CreaUccello(Color piume, Color ali, Color becco, float scala);   // corvo, gabbiano, aquila
std::unique_ptr<Vivo> CreaRagno(Color corpo, Color segno, float scala);
std::unique_ptr<Vivo> CreaFoca(Color pelo, Color sciarpa, float statura);
std::unique_ptr<Vivo> CreaSerpente(Color dorso, Color pancia, Color segno, float scala);
void Congeda();      // libera i modelli condivisi (alla chiusura)

}  // namespace bestie
