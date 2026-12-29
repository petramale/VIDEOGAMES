// Aiuti comuni ai giochi visti dall'alto della Sala giochi: soldati, carri, alberi ed edifici scolpiti in 3D e guardati
// a tre quarti (la testa verso l'alto dello schermo), in tutte le direzioni; prato, sentieri, fiumi, mare, nuvole e ombre.
// Gioco originale di Mario Petramale - Elvantis.
#pragma once
#include "sala_spazio.h"
#include "mezzi.h"

namespace arcade {
namespace sala {

const float VISTA = 48;      // di quanto si guarda dall'alto, in gradi (0 = di lato, 90 = a piombo)

// Una figura che si puo' voltare: 'dir' direzioni per 'pose' pose. L'angolo e' quello dello schermo in radianti
// (0 = destra, PI/2 = giu'), l'unita' e' in pixel per unita' del modello; (x, y) e' il punto a terra.
struct Girevole {
    std::vector<Texture2D> v;
    int dir = 1, pose = 1; float mezzo = 1, alto = 0;      // meta' riquadro e altezza (in unita') del centro sopra al punto a terra
    std::string firma;      // com'e' fatta: se non cambia non si rifa'
    void Butta();
    bool Uguale(const std::string& f) { if (f == firma && !v.empty()) return true; firma = f; return false; }
    void Scolpito(const std::function<void(scu::Modello&)>& f, int direzioni, float mezzo, float yC, int lato = 256, float inclina = VISTA);
    void Mezzo(int mezzo, mezzi::Tinte t, int direzioni, float meta, float yC, int lato = 256, float inclina = VISTA);
    void Gente(const Persona& p, int pose = 6, int lato = 176);      // una persona che corre in 8 direzioni; l'ultima posa e' ferma
    void Disegna(float x, float y, float unita, float ang, float fase = 0, Color tinta = WHITE, float rot = 0) const;
    bool Pronta() const { return !v.empty(); }
};
// Un soldato pronto: divisa, elmetto o capelli, fascia, arma.
Persona Soldato(const std::string& divisa, const std::string& elmetto, const std::string& pelle, const std::string& arma, const std::string& fascia = "", bool capelli = false, bool donna = false);
// Il carro armato intero: scafo, torretta voltata per conto suo, ombra. 'lungo' = pixel dallo scafo.
struct Corazzato {
    Girevole scafo, torre;
    void Crea(Color corpo);
    void Disegna(float x, float y, float h, float th, float lungo = 150, float rinculo = 0) const;
};
void OmbraATerra(float x, float y, float rx, float ry, float forza = 0.42f);      // macchia morbida
// Il suolo visto dall'alto su tutto lo schermo sotto al cruscotto: materia, chiazze larghe, ciuffi, fiori e sassolini sparsi.
void Suolo(int materia, Color tinta, float ox, float oy, float scala = 1, unsigned seme = 1, float vita = 1);
// Un nastro di materia che segue x(y) (sentiero, strada, fiume) da y0 a y1 in coordinate dello schermo, coi bordi sfumati.
void Nastro(int materia, Color tinta, const std::function<float(float)>& x, float mezza, float y0, float y1, float oy, float sfuma = 46, float scala = 1, float scorre = 0);
void AcquaAlta(Rectangle r, float ox, float oy, float t, Color tinta, float scala = 1, float alfa = 1);       // mare, fiume visti dall'alto
void FiumeAlto(float y, float mezza, float oy, float t, Color acqua, Color riva, unsigned seme);               // fiume da un lato all'altro dello schermo
Texture2D Isola(unsigned seme, Color prato);                                                                   // isola con spiaggia, 512 x 420
void Nuvola(float x, float y, float larga, unsigned seme, float alfa = 1, Color c = WHITE);                    // una nube soffice
void Pallottola(Vector2 q, Vector2 v, Color c);                                                                 // scia luminosa di un colpo
void Granata(Vector2 terra, float alto, float gira);                                                            // bomba a mano in volo con la sua ombra

}  // namespace sala
}  // namespace arcade
