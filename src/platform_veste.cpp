// La veste in 3D dei tre giochi di piattaforme: personaggi, oggetti, scenografie e luoghi della libreria "Giochi di piattaforme"
// (risorse/librerie/28-GiochiDiPiattaforme.libreria) al posto dei disegni fatti col Pennello. Comportamenti, livelli, musiche
// ed effetti restano gli stessi. Senza la libreria i giochi nascono con i disegni di prima.
// Gioco originale di Mario Petramale - Elvantis.
#include "platform_tre.h"
#include "platform_luoghi.h"
#include "raccolte.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace piatt {
namespace {

std::vector<std::string> Nomi(const std::string& s) { std::vector<std::string> v; std::string n; for (char c : s + "|") if (c == '|') { if (!n.empty()) v.push_back(n); n.clear(); } else n += c; return v; }

// Posa gli arredi sul terreno: solo dove il suolo e' piano, lontano da porte, molle, spine e nemici.
void Arreda(ProgettoGioco& p, Mappa& m, const LuogoPiattaforme& l, unsigned seme) {
    const auto nomi = Nomi(l.vicini); std::vector<const OggettoDef*> d; for (auto& n : nomi) if (const OggettoDef* o = p.Oggetto(n)) d.push_back(o);
    if (d.empty()) return;
    auto Caso = [&]() { seme = seme * 1664525u + 1013904223u; return ((seme >> 8) & 0xFFFF) / 65536.0f; };
    auto Pieno = [&](int x, int y) { char c = m.Casella(x, y); return c == '#' || c == '='; };
    std::vector<OggettoMappa> nuovi; float ultimo = -1000; int prima = -1;
    for (float x = 40; x < m.larghezza * TILE - 40; x += 8) {
        if (x - ultimo < l.passoVicini * (0.7f + 0.8f * Caso())) continue;
        int k = (int)(Caso() * d.size()) % (int)d.size(); if (k == prima) k = (k + 1) % (int)d.size();
        const float mezza = d[k]->disegno.LarghezzaMondo() / 2, alta = d[k]->disegno.AltezzaMondo(); const int cx = (int)(x / TILE);
        int suolo = -1; for (int y = 1; y < m.altezza; y++) if (Pieno(cx, y) && !Pieno(cx, y - 1)) { suolo = y; if (y >= m.altezza - 6) break; }
        if (suolo < 0) continue;
        bool bene = true; const int x0 = (int)((x - mezza + 3) / TILE), x1 = (int)((x + mezza - 3) / TILE), su = std::max(1, (int)std::ceil(alta / TILE) - 1);
        for (int i = x0; i <= x1 && bene; i++) { if (!Pieno(i, suolo) || m.Casella(i, suolo - 1) == '^') bene = false; for (int j = 1; j <= su && bene; j++) if (suolo - j >= 0 && m.Casella(i, suolo - j) != ' ' && m.Casella(i, suolo - j) != '.') bene = false; }
        for (auto& o : m.oggetti) if (bene && std::fabs(o.y - suolo * TILE) < 40 && std::fabs(o.x - x) < mezza + 12) { const OggettoDef* q = p.Oggetto(o.tipo); if (q && q->funzione != FunzioneOggetto::Raccogli) bene = false; }
        if (!bene) continue;
        OggettoMappa o; o.tipo = d[k]->nome; o.x = x; o.y = (float)(suolo * TILE + 1); nuovi.push_back(o); ultimo = x; prima = k;
    }
    m.oggetti.insert(m.oggetti.begin(), nuovi.begin(), nuovi.end());
}

}  // namespace

bool Vesti3D(ProgettoGioco& p) {
    const int i = IndiceRaccolta("Giochi di piattaforme"); if (i < 0) return false;
    const Raccolta& r = CreaRaccolta(i, StileGrafico::Disegnato); if (r.personaggi.empty()) return false;
    auto Trova = [&](const std::string& n) -> const OggettoDef* { for (auto& o : r.oggetti) if (o.nome == n) return &o; return nullptr; };
    p.stile = StileGrafico::Disegnato;
    for (auto& g : p.personaggi) for (auto& x : r.personaggi) if (x.nome == g.nome) g.disegno = x.disegno;
    for (auto& o : p.oggetti) if (const OggettoDef* x = Trova(o.nome)) o.disegno = x->disegno;
    for (auto& c : p.caselle) for (auto& x : r.caselle) if (c.carattere == x.carattere) c.disegno = x.disegno;
    std::set<std::string> arredi;
    for (auto& l : LuoghiPiattaforme()) for (auto& s : p.scenari) {
        if (s.nome != l.nome) continue;
        { const int pioggia = s.pioggia; const Color a = s.cieloAlto, b = s.cieloBasso; s = ScenarioDi((int)(&l - &LuoghiPiattaforme()[0])); s.pioggia = pioggia; s.cieloAlto = a; s.cieloBasso = b; }
        if (OggettoDef* o = p.Oggetto(std::string("Piattaforma ") + l.nome)) if (const OggettoDef* x = Trova(NomePedana(l.pedana))) o->disegno = x->disegno;
        for (const char* e : { l.lontani, l.vicini }) for (auto& n : Nomi(e)) arredi.insert(n);
    }
    for (auto& n : arredi) if (!p.Oggetto(n)) if (const OggettoDef* x = Trova(n)) p.oggetti.push_back(*x);
    unsigned seme = 4711; for (auto& m : p.mondo.mappe) for (auto& l : LuoghiPiattaforme()) if (m.scenarioLibreria == l.nome) Arreda(p, m, l, seme += 977);
    // i paesaggi in 3D hanno gia' il loro cielo: nuvole, temporali e fondali sommersi piu' leggeri, cosi' si vede tutto
    for (auto& m : p.mondo.mappe) for (auto& e : m.effetti) {
        if (e.tipo == (int)Fx::Nuvole) e.p.intensita *= 0.35f;
        if (e.tipo == (int)Fx::Pioggia && e.p.variante == 2) e.p.variante = 1;
        if (e.tipo == (int)Fx::Subacqueo) { e.p.variante = 0; e.p.intensita *= 0.55f; }
    }
    // le immagini dei vecchi paesaggi non servono piu'
    std::set<std::string> usate; for (auto& s : p.scenari) for (auto& t : s.strati) usate.insert(t.immagine); for (auto& m : p.mondo.mappe) { for (auto& t : m.strati) usate.insert(t.immagine); for (auto& d : m.decorazioni) usate.insert(d.immagine); }
    p.immagini.erase(std::remove_if(p.immagini.begin(), p.immagini.end(), [&](const std::pair<std::string, std::string>& x) { return !usate.count(x.first); }), p.immagini.end());
    return true;
}

}  // namespace piatt
