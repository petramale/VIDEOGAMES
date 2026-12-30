// LA SALA GIOCHI: il motore comune dei 50 giochi arcade ispirati ai generi delle sale giochi 1980-1986.
// Gioco originale di Mario Petramale - Elvantis: nomi, personaggi, grafica, livelli e musica sono nuovi.
//
// Ogni gioco della Sala e' un GiocoArcade (come Stellaria o Barrito) e ha:
//  - la stessa ossatura: pronti -> gioco -> vita persa / livello finito -> fine, con punti, vite, vita extra,
//    record, scritte, scosse, particelle e il "regista" (IA adattiva);
//  - i dati modificabili nello Studio: Livelli (nome, sfondo, musica, effetti, velocita' + i campi del gioco),
//    le categorie proprie (nemici, armi...), l'Eroe e le regole, gli Effetti sonori;
//  - il salvataggio a ogni livello (seme + stato del caso: ogni partita e' diversa ma si ricarica identica);
//  - la grafica disegnata HD con il "kit a fumetto" (contorno scuro, sfumature, lucidi), come le tavole approvate.
#pragma once
#include "arcade.h"
#include "flusso.h"
#include "ambiente.h"
#include "materia.h"
#include "cose.h"
#include "json.hpp"
#include <string>
#include <utility>
#include <vector>

namespace bestie { class Vivo; }
namespace arcade {
namespace sala {

using nlohmann::json;
using arte::K;

constexpr float TAU = 6.2831853f;
constexpr float PI_F = 3.14159265f;
constexpr float HUD = 92;     // altezza della barra in alto (punti, vite, livello)

// ===================== Kit di disegno a fumetto =====================
// Tutti disegnano con contorno 'ol' spesso 'lw' e riempimento sfumato (chiaro in alto a sinistra).
extern std::string OL;     // colore del contorno (marrone scurissimo)
extern float LW;           // spessore del contorno
void Ovale(K& c, float x, float y, float rx, float ry, const std::string& col, float rot = 0, bool contorno = true);
void Tondo(K& c, float x, float y, float r, const std::string& col, bool contorno = true);
void Rett(K& c, float x, float y, float w, float h, float r, const std::string& col, bool contorno = true);
void Poli(K& c, std::initializer_list<float> p, const std::string& col, bool contorno = true);
void Arto(K& c, float x1, float y1, float x2, float y2, float w, const std::string& col);
void Arto3(K& c, float x1, float y1, float x2, float y2, float x3, float y3, float w, const std::string& col);
void Linea(K& c, float x1, float y1, float x2, float y2, float w, const std::string& col);
void Curva(K& c, float x1, float y1, float cx, float cy, float x2, float y2, float w, const std::string& col);
// occhi grandi con iride, pupilla e due lucidi; lx/ly = dove guardano (-1..1); chiusi = 0..1
void Occhi(K& c, float x, float y, float dist, float r, float lx, float ly, const std::string& iride = "#3a7ad8", float chiusi = 0);
void Sopracciglia(K& c, float x, float y, float dist, float w, float inclinazione, const std::string& col);
// tipo: 0 sorriso, 1 bocca aperta, 2 arrabbiato, 3 "o" di sorpresa, 4 denti stretti
void Bocca(K& c, float x, float y, float w, int tipo);
void Guance(K& c, float x, float y, float dist, float r = 14);
void Lucido(K& c, float x, float y, float rx, float ry, float rot = -0.6f, float a = 0.55f);
void Alone(K& c, float x, float y, float r, const std::string& col, float a = 0.6f);
// mattoncino del labirinto, siepe, ecc. (riempimento con bordo e luce in alto)
void Blocco(K& c, float x, float y, float w, float h, const std::string& col, float r = 8);

// Un personaggio umano "a fumetto" (testa grande, stile delle tavole approvate), visto di tre quarti verso destra.
// Si disegna in una tela 256x256 con i piedi in basso al centro (128, 248).
struct Persona {
    std::string pelle = "#f5c49c", capelli = "#5a3010", occhi = "#3a7ad8";
    int stileCapelli = 0;          // 0 corti, 1 coda, 2 lunghi, 3 spettinati, 4 niente
    std::string maglia = "#3a7ad8", pantaloni = "#3b3f58", scarpe = "#6a3a1a", guanti;   // guanti vuoto = mani nude
    std::string salopette, cintura, sciarpa, gilet;   // facoltativi
    std::string cappello;          // "", carta, minatore, coloniale, cavaliere, cappuccio, mago, giullare, lavoro, cilindro, cuoco,
                                   // fascia, elmetto, visiera, basco, bandana, berretto, postino, gnomo, corona, pilota, cowboy, bombetta, sombrero
    std::string coloreCappello = "#f2c12e", pennacchio = "#d8342a";
    std::string oggetto;           // rullo, zappa, lanterna, spada, arco, ampolla, chiave, scopino, spargifarina, pala, lancia,
                                   // ascia, fucile, blaster, coltello, granita, spruzzino, martello, lettera, bastone, pistola, mitra, lanciafiamme, razzi, dinamite
    std::string scudo;             // colore dello scudo (vuoto = niente)
    bool baffi = false, ciglia = false, fuliggine = false, macchie = false, gambeNude = false, braccia_nude = false;
    float grosso = 1;              // corporatura
};
// anim: 0 fermo, 1 corsa (f = fase 0..1), 2 salto, 3 colpito, 4 festa, 5 sale (scala), 6 attacco, 7 seduto
void DipingiPersona(K& c, const Persona& p, int anim, float f);
std::unique_ptr<bestie::Vivo> PosaPersona(const Persona& p, int anim, float f);      // la persona viva in quella posa (bestiario.h)

// Le bestie e i mostri in 3D dei giochi della Sala (gli stessi della libreria "Personaggi realistici").
enum Specie { B_ORSO, B_CANE, B_TOPO, B_GATTO, B_LUPO, B_CINGHIALE, B_PANTERA, B_CORVO, B_RAGNO, B_SERPENTE, B_RANA, B_ROSPO, B_PIPISTRELLO,
              B_SCARABEO, B_RICCIO, B_GOBLIN, B_SPETTRO, B_DRAGO, B_VOLPE, B_FOCA, SPECIE };
// anim come per le persone (0 fermo, 1 corsa o volo, 2 salto, 3 colpito, 4 festa, 6 attacco) e in piu' 8 stordito, 9 ruggito, 10 spavento.
// Riempie la tela di lato 'lato' con i piedi in basso (chi vola sta al centro). f = fase 0..1.
void DipingiBestia(K& c, int specie, Color a, Color b, int anim, float f, float lato = 256);
std::unique_ptr<bestie::Vivo> PosaBestia(int specie, Color a, Color b, int anim, float f);      // la bestia viva in quella posa
// Le pose di un'animazione, pronte da disegnare: n immagini di 256 x 256.
// un colore scritto "#rrggbb"
inline Color HexS(const std::string& s) { unsigned v = 0; if (s.size() > 1) sscanf(s.c_str() + 1, "%x", &v); return Color{ (unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v, 255 }; }
struct Moviola {
    std::vector<Texture2D> v;
    void Crea(int n, const std::function<void(K&, float)>& f);
    void Bestia(int specie, Color a, Color b, int anim, int n = 8);
    void Gente(const Persona& p, int anim, int n = 8);
    Texture2D A(float t, float alSecondo = 10) const;      // la posa al tempo t
};

// Un'immagine disegnata col Pennello in una texture (sprite) di l x a pixel.
Texture2D Dipinto(int l, int a, const std::function<void(K&)>& f);
void Libera(Texture2D& t);
// Il buio intorno a una luce: chiaro fino a r0, poi sempre piu' scuro fino a r1 (forza 0..1); la luce scalda un poco il centro.
void Buio(Vector2 luce, float r0, float r1, float forza, Color calore = { 255, 190, 110, 40 });
// Un fuoco vero, che arde: 'base' e' il punto da cui nasce, fuso = sfasamento (fuochi vicini non si muovono uguali).
void Fiammata(Vector2 base, float larga, float alta, float tempo, float forza = 1, float fuso = 0, bool fumo = true);

// ===================== Musica e suoni comuni =====================
// Brano veloce: melodia, accompagnamento, basso e batteria (note come nei brani dello Studio).
Brano Componi(const std::string& nome, float bpm, int battute, const char* melodia, const char* accordi, const char* basso,
             const char* batteria, int strumMelodia = 3, int strumAccordi = 1);
void CreaSuoniComuni();   // sa_pronti, sa_vita, sa_morte, sa_livello, sa_punti, sa_fine, sa_clic

// ===================== Il labirinto a caselle (usato da molti giochi) =====================
struct Griglia {
    int L = 0, A = 0;
    std::vector<unsigned char> c;           // 0 libero, 1 muro, altri valori = uso del gioco
    bool avvolgi = false;                   // tunnel: uscendo da un lato si rientra dall'altro
    void Crea(int l, int a, unsigned char v = 0) { L = l; A = a; c.assign((size_t)l * a, v); }
    bool Dentro(int x, int y) const { return x >= 0 && y >= 0 && x < L && y < A; }
    unsigned char& At(int x, int y) { return c[(size_t)y * L + x]; }
    unsigned char Get(int x, int y, unsigned char fuori = 1) const;
    bool Muro(int x, int y) const { return Get(x, y) == 1; }
    // distanza a passi da ogni casella fino a (tx, ty) (-1 = irraggiungibile); 'passa' dice se una casella si attraversa
    std::vector<int> Distanze(int tx, int ty, const std::function<bool(int, int)>& passa) const;
};
// Un labirinto a corridoi larghi una casella, simmetrico, con anelli (niente vicoli ciechi), la casetta
// dei nemici al centro (3 = dentro la casetta, 4 = porta) e il tunnel ai lati. Dimensioni dispari.
struct OpzioniLabirinto { int L = 31, A = 23; bool casa = true, tunnel = true; float anelli = 0.12f; };
void GeneraLabirinto(Griglia& g, Caso& r, const OpzioniLabirinto& o);
// Disegna i muri del labirinto in una texture grande quanto la griglia (cella pixel per casella).
// stile: 0 siepe, 1 mattoni, 2 neon, 3 pietra, 4 ghiaccio, 5 legno
Texture2D DipingiMuri(const Griglia& g, int cella, int stile, const std::string& muro, const std::string& pavimento, unsigned seme);

// direzioni: 0 destra, 1 giu', 2 sinistra, 3 su (-1 ferma)
extern const int DX[4], DY[4];
int Opposta(int d);
int DirDaPad(const Pad& p, int attuale);   // la direzione chiesta dal giocatore (-1 = nessuna)

// Chi si muove da casella a casella (eroe e nemici dei labirinti): sta sempre su una casella o fra due vicine.
struct Mobile {
    int x = 0, y = 0;          // casella di partenza
    int d = -1;                // direzione in corso
    float t = 0;               // 0..1 avanzamento verso la casella vicina
    int voluta = -1;           // direzione prenotata (svolta al prossimo incrocio)
    float vel = 6;             // caselle al secondo
    Vector2 Pos(float cella, Vector2 origine) const;     // centro in pixel
    int Cx() const { return t < 0.5f || d < 0 ? x : x + DX[d]; }
    int Cy() const { return t < 0.5f || d < 0 ? y : y + DY[d]; }
};

// Avanza un Mobile lungo i corridoi: a ogni casella chiede a 'scegli' la direzione (-1 = continua);
// 'libero(x, y)' dice se la casella si attraversa. Se davanti c'e' un muro si ferma.
template <class Libero, class Scegli>
void AvanzaMobile(const Griglia& g, Mobile& m, float dt, Libero libero, Scegli scegli) {
    if (m.d < 0) { int d = scegli(m); if (d < 0 || !libero(m.x + DX[d], m.y + DY[d])) return; m.d = d; m.t = 0; }
    m.t += m.vel * dt;
    int guard = 0;
    while (m.t >= 1 && guard++ < 4) {
        m.x += DX[m.d]; m.y += DY[m.d]; m.t -= 1;
        if (g.avvolgi) m.x = ((m.x % g.L) + g.L) % g.L;
        int d = scegli(m);
        if (d >= 0 && libero(m.x + DX[d], m.y + DY[d])) m.d = d;
        else if (!libero(m.x + DX[m.d], m.y + DY[m.d])) { m.t = 0; m.d = -1; return; }
    }
}
// La direzione verso la casella (tx, ty) seguendo i corridoi (prima mossa del percorso piu' corto), -1 se non c'e'.
int VersoCasella(const Griglia& g, int x, int y, int tx, int ty, const std::function<bool(int, int)>& passa, int vietata = -1);

// ===================== Il gioco della Sala =====================
struct TestoVolante { Vector2 p; std::string t; float vita; Color c; float dim; };

class Sala : public GiocoArcade {
public:
    // ---- da scrivere in ogni gioco ----
    virtual std::string NomeEroe() const = 0;
    virtual const char* Missione() const = 0;
    virtual json GeneralePredefinito() const = 0;      // campi propri dell'eroe e delle regole
    virtual json CampiGenerale() const = 0;            // il loro schema
    virtual json LivelliPredefiniti() const = 0;       // l'elenco dei livelli d'esempio
    virtual json CampiLivello() const = 0;             // schema dei campi propri dei livelli
    virtual void AltreCategorie(json& schema, json& predefiniti) const { (void)schema; (void)predefiniti; }
    virtual std::vector<std::pair<std::string, std::string>> NomiSuoni() const = 0;   // suoni propri
    virtual void CreaSuoni() = 0;
    virtual std::vector<Brano> Brani() const = 0;     // il primo e' la musica del menu
    virtual void PreparaGrafica() = 0;                // texture del gioco (eroe, nemici, oggetti)
    virtual void IniziaLivello() = 0;                 // costruisce il livello 'livello'
    virtual void Rinasci() = 0;                       // dopo una vita persa: eroe al via, nemici a casa
    virtual void Gioca(float dt, const Pad& p) = 0;   // il gioco vero e proprio (fase GIOCA)
    virtual void Anima(float dt) { (void)dt; }        // animazioni fuori dal gioco (pronti, festa, vita persa)
    virtual void Scena() = 0;                         // disegna sfondo, mondo, eroe e nemici
    virtual Pad Pilota() = 0;                         // pilota automatico (vetrina dei menu e prove)
    virtual void DisegnaVita(float x, float y, float s) = 0;   // icona delle vite nella barra
    virtual void HudExtra() {}                        // altre informazioni nella barra (benzina, chiavi...)
    virtual void StatoExtra(json& j) const { (void)j; }
    virtual void RipristinaExtra(const json& j) { (void)j; }
    virtual float DurataMorte() const { return 1.8f; }
    virtual float DurataFesta() const { return 2.4f; }

    // ---- fatto dalla Sala ----
    const json& Gen() const { return cfg["generale"]; }
    int NLivelli() const { return cfg.contains("livelli") && cfg["livelli"].is_array() && !cfg["livelli"].empty() ? (int)cfg["livelli"].size() : 1; }
    const json& LivJ(int k) const;
    const json& Liv() const { return LivJ(livello); }
    const json& Elem(const char* categoria, int k) const;
    std::string NomeLivello(int k) const { return TestoDi(LivJ(k), "nome", "Livello " + std::to_string(k + 1)); }
    float Velocita() const { return NumDi(Liv(), "velocita", 1.0f) * (0.85f + 0.15f * regista.sfida); }

    json Predefiniti() const override;
    json Schema() const override;
    std::vector<Brano> BraniPredefiniti() const override { return Brani(); }
    Brano MusicaMenu() const override;
    int Tappe() const override { return NLivelli(); }
    void IniziaDa(int tappa) override;
    std::string Tappa() const override { return "Livello " + std::to_string(livello + 1) + " - " + NomeLivello(livello); }
    const char* ChiaveEffetti() const override { return "livelli"; }
    int IndiceEffetti() const override { return livello; }

    void Prepara() override;
    void Nuova(uint64_t seme, int giocatore) override;
    void Aggiorna(float dt, const Pad& p) override;
    void Disegna() override;
    Pad Automatico() override;
    std::string Stato() const override;
    bool Ripristina(const std::string& json, std::string& errore) override;

    // ---- aiuti per i giochi ----
    void Punti(int n, Vector2 dove, Color col = Hex(0xffe066), float dim = 40);   // somma i punti e li mostra
    void Scritta2(const std::string& t, Vector2 dove, Color col, float dim = 38, float vita = 1.2f);
    void Perdi();                       // l'eroe e' stato preso: vita persa
    void Completa();                    // livello finito: bonus e festa
    void Scuoti(float s = 0.4f) { scossa = std::max(scossa, s); }
    void Musica();                      // la musica del livello
    float FaseT() const { return tFase; }
    bool InGioco() const { return fase == GIOCA; }
    bool InFesta() const { return fase == FESTA; }
    bool InMorte() const { return fase == MORTE; }
    bool InPronti() const { return fase == ENTRA; }
    // disegna la grafica propria scelta nello Studio (campo "grafica" dell'eroe) se c'e'
    bool EroeProprio(Vector2 centro, float altezza, const std::string& anim, bool specchia = false);
    // Lo sfondo del livello: quello caricato da chi crea il gioco, oppure il luogo in 3D (campo "luogo" del livello, o quello scelto
    // dal gioco con LuogoSala). Falso = lo disegna il gioco.
    bool SfondoProprio();
    virtual int LuogoSala() const { return -1; }       // un amb::Luogo
    virtual float OcchioSala() const { return 0; }     // -1..1, per la parallasse nei giochi che scorrono
    virtual float VeloSala() const { return 0.30f; }

    amb::Fondale fondaleSala;
    Caso caso;
    uint64_t seme = 1;
    Regista regista;
    int livello = 0, vite = 3, prossimaVita = 20000, record = 0;
    enum Fase { ENTRA, GIOCA, MORTE, FESTA, FINE };
    Fase fase = ENTRA;
    float tFase = 0, scossa = 0, tGioco = 0;
    int bonusLivello = 0;
    Particelle part;
    std::vector<TestoVolante> testi;

private:
    void LeggiRecord();
    void ScriviRecord();
    void Avvia();   // IniziaLivello + musica + fase ENTRA
};

// Aiuto per gli schemi
json N(const char* k, const char* n, double mi, double ma, double passo, const char* f = "%.0f");
json Cn(const char* k, const char* n);
json Tx(const char* k, const char* n);
json Sc(const char* k, const char* n, std::initializer_list<const char*> voci);
json Br(const char* k, const char* n);
json Gr();
json Sf();
json Categoria(const char* chiave, const char* nome, bool lista, const char* aiuto, json campi, int min = 0, int max = 0, const char* elemento = "");

}  // namespace sala
}  // namespace arcade
