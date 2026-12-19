// BOCCONCINO NEL GIARDINO DEI SEMI - labirinto da mangiare (genere dei labirinti con inseguitori, 1980).
// Gioco originale di Mario Petramale - Elvantis.
//
// Bocconcino, una castagna golosa, mangia i semi d'oro fra le siepi del Giardino. Quattro spiritelli del
// vento lo inseguono, ognuno a modo suo (Raffica insegue, Brezza lo anticipa, Mulinello lo accerchia,
// Zefiro e' timido). Le bacche d'oro fanno scappare gli spiritelli: per qualche secondo si possono acchiappare
// e tornano alla casetta come occhietti. A volte spunta un frutto da prendere al volo.
// Ogni partita ha giardini nuovi (labirinti generati dal seme), oppure quelli fissati nello Studio.
#include "sala_bocconcino.h"

namespace arcade {
namespace sala {
std::unique_ptr<GiocoArcade> CreaBocconcino() { return std::unique_ptr<GiocoArcade>(new Bocconcino()); }
}  // namespace sala
std::unique_ptr<GiocoArcade> CreaBocconcino() { return sala::CreaBocconcino(); }
}  // namespace arcade
