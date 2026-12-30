// Categoria 1: sfondi e scenari.
// Paesaggio a parallasse generato al volo: cielo che cambia con l'ora del giorno,
// sole e luna, stelle, montagne a strati con prospettiva atmosferica, nuvole,
// foresta e lucciole. Nessuna immagine esterna: tutto e' disegnato dal codice.
#pragma once
#include "comune.h"
#include "mondo.h"

struct TemaSfondo {
    const char* nome;
    unsigned int montagne[4]; // dal piu' lontano al piu' vicino
    unsigned int alberi;
    float seme;
};

struct ProgettoGioco;
struct Disegno;
// I paesaggi in 3D (ambiente.h) per gli strati di tipo "paesaggio"
const std::vector<std::string>& NomiPaesaggi();
int LuogoPaesaggio(const std::string& nome);

class Sfondo {
public:
    float ora = 0.35f;        // 0 = mezzanotte, 0.25 = alba, 0.5 = mezzogiorno, 0.75 = tramonto
    int tema = 0;             // indice in Temi()
    static const std::vector<TemaSfondo>& Temi();

    void Aggiorna(float dt) { tempo += dt; }
    // dy: di quanto la telecamera e' salita rispetto al fondo della mappa (gli strati scendono).
    void Disegna(float camX, float dy = 0) const;
    void DisegnaPrimoPiano(float camX, float dy = 0) const;

    // Scenario personalizzato (nuovo formato): cielo, strati, oppure solo quello generato.
    bool generato = true;
    bool cieloPersonale = false;
    Color cieloAlto = Hex(0x3f8ff0), cieloBasso = Hex(0xb9e3ff);
    std::vector<StratoSfondo> strati;
    Color ColoreOrizzonte() const;
    // gli oggetti "decorazione" del gioco, per gli strati di tipo "arredi" (nomi separati da |)
    std::vector<std::pair<std::string, const Disegno*>> arredi;
    void ColleghiArredi(const ProgettoGioco& p);
    float larga = 4000;       // larghezza della mappa, per la profondita' dei paesaggi
    float Notte() const;      // 0 di giorno, 1 a notte fonda

private:
    float tempo = 0;
    void Cielo(Color& alto, Color& basso) const;
    void Montagne(float camX, int strato, Color colore, float fattore, float base, float ampiezza, float scala) const;
    void Nuvole(float camX) const;
    void Foresta(float camX, Color colore, float dy = 0) const;
    void DisegnaStrato(const StratoSfondo& s, float camX, float dy) const;
    void Astri() const;
};
