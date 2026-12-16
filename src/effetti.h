// Motore degli effetti speciali realistici: particelle con texture morbide, shader (lava, acqua,
// nebbia, cascate, distorsione del calore, onde d'urto, colore della scena), luci dinamiche,
// scossa dello schermo e suoni sintetizzati abbinati (tuono, pioggia, vento, fuoco...).
//
// Si usa cosi' (vedi Gioco):
//   fx.Imposta(mappa.effetti)                 all'ingresso nella mappa
//   fx.Avvia(Fx::Fulmine, pos, param)         comandato dalla Logica
//   fx.Aggiorna(dt, vista)                    ogni fotogramma
//   fx.DisegnaDietro / DisegnaDavanti         dentro la telecamera del mondo (coordinate della mappa)
//   fx.Post(rt, ...)                          ripassa l'immagine finita (acqua, calore, onde d'urto, colore)
#pragma once
#include "effetti_dati.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct VistaFx {
    float cx = 0, cy = 0;          // angolo in alto a sinistra della telecamera (pixel della mappa)
    float zoom = 1;
    Vector2 eroe{ 0, 0 };          // piedi dell'eroe
    Vector2 eroeVel{ 0, 0 };
    bool eroeATerra = false;
    float larghezzaMappa = 0, altezzaMappa = 0;
    // Primo punto solido sotto (x, y) in pixel della mappa; un numero enorme se non c'e'.
    std::function<float(float x, float y)> terreno;
    std::function<bool(float x, float y)> solido;   // c'e' terreno pieno proprio in (x, y)?
};

struct LuceFx { Vector2 pos; float raggio; Color colore; float forza; };

class MotoreEffetti {
public:
    MotoreEffetti();
    ~MotoreEffetti();
    MotoreEffetti(const MotoreEffetti&);
    MotoreEffetti& operator=(const MotoreEffetti&);

    // Gli effetti posati nella mappa (si ricomincia da capo).
    void Imposta(const std::vector<EffettoMappa>& lista);
    // Come Imposta, ma se gli effetti sono gli stessi (stesso numero e tipo) cambia solo zone e
    // manopole senza farli ripartire: serve all'anteprima mentre si trascinano i cursori.
    void Ritocca(const std::vector<EffettoMappa>& lista);
    // Cambia zona e manopole di un effetto comandato (anteprima del catalogo).
    void Ritocca(int id, const ParamFx& p, Rectangle zona);
    bool Esiste(int id) const;
    // Un effetto comandato (dalla Logica, da Claude, dall'anteprima). Restituisce il suo numero.
    // durata 0 = quella del catalogo per i Colpi, per sempre per gli altri.
    int Avvia(int tipo, Vector2 pos, const ParamFx& p, float durata = 0, Vector2 dim = { 0, 0 });
    // Accende o spegne gli effetti posati con quel nome (anche "tutti"); se nessuno ha quel nome, quelli di quel
    // tipo ("fuoco", "nebbia"...).
    void Accendi(const std::string& nome, bool acceso);
    void Ferma(int id);
    void Svuota();
    bool Vuoto() const;

    void Aggiorna(float dt, const VistaFx& v);
    // La telecamera con cui si disegna questo fotogramma (con la scossa): serve al ripasso dello schermo.
    void Camera(float cx, float cy, float zoom) const;
    void DisegnaDietro() const;    // lava, cascate, acqua (fondo), raggi, crepe: dietro ai personaggi
    void DisegnaDavanti() const;   // fuoco, fumo, pioggia, fulmini, nebbia: davanti
    void DisegnaSchermo() const;   // coordinate dello schermo virtuale (VW x VH): veli, lampi
    // Ripassa l'immagine finita con gli shader di schermo. rt e' la texture del gioco (VW*scala x VH*scala).
    bool ServePost() const;
    void Post(RenderTexture2D& rt) const;

    void Luci(std::vector<LuceFx>& out) const;
    float Scossa() const { return scossa; }           // 0..1: quanto trema lo schermo
    float Lampo() const { return lampo; }             // 0..1: luce del lampo (toglie il buio)
    Color ColoreLampo() const { return coloreLampo; }
    // L'eroe sta toccando un effetto che ferisce (lava, fuoco, elettricita', gas)?
    bool Ferisce(Rectangle box) const;
    // Il ghiaccio "congela" rende calpestabile la lava o l'acqua che copre.
    bool Calpestabile(float x, float y) const;
    // Il vento di tutta la scena (pixel al secondo): per chi vuole piegare erba, bandiere, proiettili...
    float VentoScena() const { return ventoScena; }
    // Gli effetti accesi che hanno un nome, con la loro zona (per gli eventi "tocca", "resta dentro", "esce" della Logica).
    // Con la grandezza della mappa ci sono anche gli effetti di scena (la zona e' tutta la mappa).
    void ZoneConNome(std::vector<std::pair<std::string, Rectangle>>& out, float larghezza = 0, float altezza = 0) const;

    bool audio = true;             // suoni abbinati (spento nelle anteprime mute)
    float volume = 1;
    static void Chiudi();
    // Zittisce i suoni continui (pioggia, vento, fuoco...) quando il gioco si ferma o si esce dalla prova.
    static void Silenzio();          // libera texture, shader e audio condivisi (alla chiusura)
    // Per i video dell'anteprima: l'audio si mescola senza scheda audio, 'campioni' alla volta.
    static void MixOffline(std::vector<float>& out, int campioni);
    static void ModoOffline(bool si);

    struct Stato;                  // dettagli in effetti.cpp
private:
    std::unique_ptr<Stato> s;
    float scossa = 0, lampo = 0, ventoScena = 0;
    Color coloreLampo = WHITE;
};
