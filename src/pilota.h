// Il pilota automatico: gioca da solo ai giochi a mappe (piattaforme, mondo aperto, sparatutto, carri,
// avventura, labirinti, rompicapo con la soluzione). Lo usano il collaudo dei 50 giochi (collaudo.cpp)
// e la sezione Prova e migliora (migliora.cpp), dove fa da "robot collaudatore".
#pragma once
#include "gioco.h"
#include "progetto_gioco.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <queue>
#include <set>
#include <string>
#include <vector>

enum class CatGioco { Platform, OpenWorld, Aereo, Carro, Avventura, Labirinto, Puzzle, Arcade };

// La categoria che serve al pilota, ricavata dal genere del gioco (e dalla vista della prima mappa).
inline CatGioco CategoriaPilota(const ProgettoGioco& p) {
    if (p.EArcade()) return CatGioco::Arcade;
    switch (p.mondo.genere) {
        case Genere::Platform: return CatGioco::Platform;
        case Genere::OpenWorld: return CatGioco::OpenWorld;
        case Genere::Avventura: return CatGioco::Avventura;
        case Genere::Labirinto: return CatGioco::Labirinto;
        case Genere::Puzzle: return CatGioco::Puzzle;
        case Genere::Sparatutto: {
            int mi = std::max(0, std::min(p.mondo.mappaIniziale, (int)p.mondo.mappe.size() - 1));
            bool alto = !p.mondo.mappe.empty() && p.mondo.mappe[(size_t)mi].vista == Vista::Alto;
            return alto ? CatGioco::Carro : CatGioco::Aereo;
        }
        default: return CatGioco::Platform;
    }
}


// Percorso (in caselle) per le mappe viste dall'alto, evitando muri, siepi e spine.
inline std::vector<std::pair<int, int>> Percorso(const Mondo& w, int mappa, int sx, int sy, int tx, int ty, const std::set<std::pair<int, int>>& bloccate) {
    const Mappa& m = w.mappe[mappa];
    auto Libera = [&](int x, int y) {
        char ch = m.Casella(x, y);
        return x >= 0 && y >= 0 && x < m.larghezza && y < m.altezza && ch != '#' && ch != '=' && ch != '^' && !bloccate.count({ x, y });
    };
    std::vector<int> da((size_t)m.larghezza * m.altezza, -1);
    std::queue<std::pair<int, int>> q;
    if (!Libera(sx, sy)) { /* parte comunque */ }
    q.push({ sx, sy }); da[(size_t)sy * m.larghezza + sx] = sy * m.larghezza + sx;
    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        if (x == tx && y == ty) break;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx < 0 || ny < 0 || nx >= m.larghezza || ny >= m.altezza) continue;
            if (da[(size_t)ny * m.larghezza + nx] >= 0) continue;
            if (!Libera(nx, ny) && !(nx == tx && ny == ty)) continue;
            da[(size_t)ny * m.larghezza + nx] = y * m.larghezza + x;
            q.push({ nx, ny });
        }
    }
    std::vector<std::pair<int, int>> p;
    if (tx < 0 || ty < 0 || tx >= m.larghezza || ty >= m.altezza || da[(size_t)ty * m.larghezza + tx] < 0) return p;
    int k = ty * m.larghezza + tx;
    while (k != sy * m.larghezza + sx) { p.push_back({ k % m.larghezza, k / m.larghezza }); k = da[(size_t)k]; }
    std::reverse(p.begin(), p.end());
    return p;
}

struct Risultato {
    bool vinto = false, gameOver = false;
    float secondi = 0;
    int mappeViste = 1, punti = 0;
    std::string dove;
};

// Obiettivi di una mappa vista dall'alto: cosa raccogliere prima dell'uscita.
struct Obiettivi {
    std::vector<std::pair<int, int>> prima;   // chiavi, gemme
    std::pair<int, int> uscita{ -1, -1 };
};

class Pilota {
public:
    Pilota(const ProgettoGioco& p, CatGioco cat) : p(p), cat(cat) {}
    // invincibile: il collaudatore non muore (prova che ogni livello si puo' finire)
    Risultato Gioca(Gioco& g, float secondiMax, bool invincibile, const std::vector<std::vector<int>>* soluzioni = nullptr,
                    std::function<void(Gioco&, int)> aMeta = nullptr) {
        Risultato r;
        int mappa = g.MappaAttuale();
        std::set<int> viste = { mappa };
        int passi = (int)(secondiMax * 60);
        mossaSok = 0; tMossa = 0; ultimoX = g.eroe.pos.x; ultimoY = g.eroe.pos.y; fermoDa = 0; tSalto = 0; deviazione = 0;
        for (int f = 0; f < passi; f++) {
            if (invincibile) { g.energia = g.energiaMax; g.vite = 3; g.eroe.lampeggio = 1; }
            Comandi c = Decidi(g, soluzioni);
            g.Aggiorna(1 / 60.0f, c);
            if (std::getenv("COLLAUDO_TRACCIA") && invincibile && f % 30 == 0)
                std::printf("   t=%5.1f mappa %d pos %.1f,%.1f vel %.1f,%.1f com %.2f,%.2f meta %d,%d perc %d\n", f / 60.0f, g.MappaAttuale(), g.eroe.pos.x, g.eroe.pos.y,
                            g.eroe.vel.x, g.eroe.vel.y, c.asse, c.asseY, meta.first, meta.second, (int)percorso.size());
            if (aMeta && f == passi / 6) aMeta(g, f);
            if (g.MappaAttuale() != mappa) { mappa = g.MappaAttuale(); viste.insert(mappa); mossaSok = 0; percorso.clear(); fermoDa = 0; }
            if (g.VittoriaFinale()) { r.vinto = true; r.secondi = f / 60.0f; break; }
            if (g.finito) { r.gameOver = true; r.secondi = f / 60.0f; break; }
            r.secondi = f / 60.0f;
            if (!std::isfinite(g.eroe.pos.x) || !std::isfinite(g.eroe.pos.y)) { r.dove = "posizione dell'eroe non valida"; break; }
        }
        r.mappeViste = (int)viste.size();
        r.punti = g.punteggio;
        if (!r.vinto) {
            const Mappa& mp = g.MondoAttuale().mappe[g.MappaAttuale()];
            r.dove = TextFormat("fermo nella mappa \"%s\" a x=%d y=%d (caselle) %s", mp.nome.c_str(), (int)(g.eroe.pos.x / TILE), (int)(g.eroe.pos.y / TILE), r.dove.c_str());
            if (std::getenv("COLLAUDO_DETTAGLI")) {
                int cx = (int)(g.eroe.pos.x / TILE), cy = (int)((g.eroe.pos.y - 3) / TILE);
                for (int y = std::max(0, cy - 8); y < std::min(mp.altezza, cy + 6); y++) {
                    std::string riga;
                    for (int x = std::max(0, cx - 14); x < std::min(mp.larghezza, cx + 15); x++) {
                        char ch = mp.Casella(x, y);
                        for (auto& om : mp.oggetti) if ((int)(om.x / TILE) == x && (int)((om.y - 1) / TILE) == y) ch = (char)std::toupper((unsigned char)om.tipo[0]) == ch ? ch : (char)om.tipo[0];
                        riga += (x == cx && y == cy) ? '@' : (ch == ' ' ? '.' : ch);
                    }
                    r.dove += "\n         " + riga;
                }
                r.dove += TextFormat("\n         gemme rimaste %d, energia %d, vite %d, inventario %d, pos %.1f,%.1f vel %.1f,%.1f aTerra %d percorso %d meta %d,%d",
                    g.GemmeRimaste(), g.energia, g.vite, (int)g.inventario.size(), g.eroe.pos.x, g.eroe.pos.y, g.eroe.vel.x, g.eroe.vel.y, (int)g.eroe.aTerra, (int)percorso.size(), meta.first, meta.second);
                for (auto& o : g.Presenti()) if (std::fabs(o.pos.x - g.eroe.pos.x) < 80 && std::fabs(o.pos.y - g.eroe.pos.y) < 80)
                    r.dove += TextFormat("\n           %s a %.0f,%.0f", o.nome.c_str(), o.pos.x, o.pos.y);
            }
        }
        return r;
    }

    // Passo per passo (sezione Prova e migliora): prima Ricomincia, poi un Comandi per fotogramma.
    void Ricomincia(Gioco& g) { mossaSok = 0; tMossa = 0; ultimoX = g.eroe.pos.x; ultimoY = g.eroe.pos.y; fermoDa = 0; tSalto = 0; deviazione = 0; percorso.clear(); mappaPercorso = -1; }
    Comandi Comanda(Gioco& g) { return Decidi(g, nullptr); }

private:
    const ProgettoGioco& p;
    CatGioco cat;
    size_t mossaSok = 0;
    float tMossa = 0, ultimoX = 0, ultimoY = 0, fermoDa = 0, deviazione = 0;
    int tSalto = 0, mappaPercorso = -1;
    std::vector<std::pair<int, int>> percorso;
    std::pair<int, int> meta{ -1, -1 };

    bool Arrivo(const std::string& tipo) const {
        if (OggettoDelMotore(tipo)) { std::string t = Minuscole(tipo); return t == "bandiera"; }
        if (const OggettoDef* d = p.Oggetto(tipo)) return d->funzione == FunzioneOggetto::Arrivo;
        return false;
    }

    Comandi Decidi(Gioco& g, const std::vector<std::vector<int>>* soluzioni) {
        Comandi c;
        const Mondo& w = g.MondoAttuale();
        int mi = g.MappaAttuale();
        const Mappa& mp = w.mappe[mi];
        if (g.vinto) return c;
        if (cat == CatGioco::Puzzle && soluzioni && mi < (int)soluzioni->size()) {
            // esegue la soluzione: una mossa alla volta, aspettando che l'eroe arrivi nella casella
            const auto& sol = (*soluzioni)[mi];
            tMossa -= 1 / 60.0f;
            if (mossaSok < sol.size() && tMossa <= 0) {
                int d = sol[mossaSok];
                c.asse = d == 0 ? 1.0f : d == 1 ? -1.0f : 0.0f;
                c.asseY = d == 2 ? 1.0f : d == 3 ? -1.0f : 0.0f;
                mossaSok++; tMossa = 0.24f;
            }
            return c;
        }
        if (cat == CatGioco::Aereo) {
            // vola schivando le rocce: sceglie la riga piu' libera davanti, sempre col fuoco
            c.salto = true; c.saltoPremuto = true;
            float migliore = -1e9f; int rigaMig = (int)(g.eroe.pos.y / TILE);
            for (int ry = 2; ry < mp.altezza - 1; ry++) {
                float val = -std::fabs(ry * TILE + 8 - g.eroe.pos.y) * 0.02f;
                for (int k = 0; k < 8; k++) { char ch = mp.Casella((int)(g.eroe.pos.x / TILE) + k, ry); if (ch == '#' || ch == '=' || ch == '^') val -= 10 - k; }
                if (val > migliore) { migliore = val; rigaMig = ry; }
            }
            float ty = rigaMig * TILE + 12.0f;
            c.asseY = std::fabs(ty - g.eroe.pos.y) < 3 ? 0.0f : (ty > g.eroe.pos.y ? 1.0f : -1.0f);
            c.asse = g.eroe.pos.x < g.CameraX() + 120 ? 0.6f : (g.eroe.pos.x > g.CameraX() + 200 ? -0.6f : 0.0f);
            return c;
        }
        if (mp.vista == Vista::Laterale && cat != CatGioco::Labirinto && cat != CatGioco::Puzzle) {
            // piattaforme: corre verso destra e salta muri, buchi, spine e nemici
            c.asse = 1;
            int tx = (int)((g.eroe.pos.x + 10) / TILE), ty = (int)((g.eroe.pos.y - 4) / TILE);
            auto S = [&](int x, int y) { char ch = mp.Casella(x, y); return ch == '#' || ch == '='; };
            bool muro = S(tx, ty) || S(tx, ty - 1);
            int tf = (int)((g.eroe.pos.x + 14) / TILE), tg = (int)((g.eroe.pos.y + 4) / TILE);
            bool buco = true;
            for (int k = 0; k < 4; k++) { char ch = mp.Casella(tf, tg + k); if (ch == '#' || ch == '=' || ch == '-') { buco = false; break; } }
            bool spine = mp.Casella(tf, tg) == '^' || mp.Casella(tf + 1, tg) == '^' || mp.Casella(tf, tg - 1) == '^' || mp.Casella(tf + 1, tg - 1) == '^';
            for (auto& om : mp.oggetti)
                if (Arrivo(om.tipo) && om.x > g.eroe.pos.x - 40 && om.x - g.eroe.pos.x < 40) { muro = buco = spine = false; fermoDa = 0; }
            tSalto--;
            if (g.eroe.aTerra && (muro || buco || spine || fermoDa > 0.3f) && tSalto <= 0) { c.salto = c.saltoPremuto = true; tSalto = 14; }
            else if (!g.eroe.aTerra && g.eroe.vel.y > 20 && (buco || muro || spine) && tSalto <= 0) { c.salto = c.saltoPremuto = true; tSalto = 30; }
            else c.salto = tSalto > 0;
            if (std::fabs(g.eroe.pos.x - ultimoX) < 0.2f) fermoDa += 1 / 60.0f; else fermoDa = 0;
            if (fermoDa > 2.5f) { c.asse = -1; if (fermoDa > 3.2f) fermoDa = 0; }   // prova a prendere la rincorsa
            ultimoX = g.eroe.pos.x;
            return c;
        }
        // dall'alto: va verso l'obiettivo piu' vicino seguendo il percorso piu' breve
        int hx = (int)(g.eroe.pos.x / TILE), hy = (int)((g.eroe.pos.y - 3) / TILE);
        if (percorso.empty() || mappaPercorso != mi || (int)(g.tempo * 60) % 30 == 0) {
            percorso.clear(); mappaPercorso = mi;
            auto obiettivi = Bersagli(g, mp);
            std::set<std::pair<int, int>> chiuse = PorteChiuse(g, mp);
            size_t migliore = 1u << 30;
            for (auto& o : obiettivi) {
                auto pp = Percorso(w, mi, hx, hy, o.first, o.second, chiuse);
                if (o.first == hx && o.second == hy) pp = { o };   // gia' nella casella: va al centro
                if (!pp.empty() && pp.size() < migliore) { migliore = pp.size(); percorso = pp; meta = o; }
            }
        }
        // spara sempre (carri armati e chi ha un'arma)
        c.saltoPremuto = (int)(g.tempo * 60) % 14 == 0;
        if (percorso.empty()) {
            c.asse = std::sin(g.tempo * 0.7f); c.asseY = std::cos(g.tempo * 0.9f);
            return c;
        }
        // prossima casella del percorso
        while (percorso.size() > 1 && percorso.front().first == hx && percorso.front().second == hy) percorso.erase(percorso.begin());
        if (percorso.empty()) return c;
        float px = percorso.front().first * TILE + TILE / 2.0f, py = percorso.front().second * TILE + TILE - 3.0f;
        float dx = px - g.eroe.pos.x, dy = py - g.eroe.pos.y;
        c.asse = std::fabs(dx) < 1.5f ? 0.0f : Limita(dx / 6, -1, 1);
        c.asseY = std::fabs(dy) < 1.5f ? 0.0f : Limita(dy / 6, -1, 1);
        float mosso = std::fabs(g.eroe.pos.x - ultimoX) + std::fabs(g.eroe.pos.y - ultimoY);
        fermoDa = mosso < 0.15f ? fermoDa + 1 / 60.0f : 0;
        ultimoX = g.eroe.pos.x; ultimoY = g.eroe.pos.y;
        if (fermoDa > 0.6f) {   // incastrato in un angolo: scarta di lato
            deviazione = 0.4f; fermoDa = 0;
        }
        if (deviazione > 0) { deviazione -= 1 / 60.0f; std::swap(c.asse, c.asseY); c.asse = -c.asse; }
        return c;
    }

    std::set<std::pair<int, int>> PorteChiuse(Gioco& g, const Mappa& mp) const {
        std::set<std::pair<int, int>> s;
        for (auto& om : mp.oggetti) {
            const OggettoDef* d = p.Oggetto(om.tipo);
            if (d && d->funzione == FunzioneOggetto::Porta && !d->richiede.empty() && g.inventario[d->richiede] <= 0)
                s.insert({ (int)(om.x / TILE), (int)((om.y - 1) / TILE) });
        }
        return s;
    }

    std::vector<std::pair<int, int>> Bersagli(Gioco& g, const Mappa& mp) {
        (void)mp;
        std::vector<std::pair<int, int>> chiavi, gemme, uscite, porteMappa;
        // quello che c'e' ancora nella mappa lo sa il gioco
        for (auto& o : g.Presenti()) {
            std::pair<int, int> cas = { (int)(o.pos.x / TILE), (int)((o.pos.y - 1) / TILE) };
            std::string t = Minuscole(o.nome);
            const OggettoDef* d = o.libreria && !o.personaggio ? p.Oggetto(o.nome) : nullptr;
            bool motore = !o.libreria;
            bool chiave = d && d->funzione == FunzioneOggetto::Chiave;
            bool gemma = (motore && t == "gemma") || (d && d->funzione == FunzioneOggetto::Raccogli && Minuscole(d->variabile) == "gemme");
            if (chiave) chiavi.push_back(cas);
            else if (gemma) gemme.push_back(cas);
            else if ((motore && t == "bandiera") || (d && d->funzione == FunzioneOggetto::Arrivo)) uscite.push_back(cas);
            else if (motore && t == "porta") {
                // le porte del motore: verso un'altra mappa o uscita (si guarda la mappa per sapere dove portano)
                bool versoMappa = false;
                for (auto& om : mp.oggetti) if (OggettoDelMotore(om.tipo) && Minuscole(om.tipo) == "porta" && (int)(om.x / TILE) == cas.first && om.mappa >= 0) versoMappa = true;
                (versoMappa ? porteMappa : uscite).push_back(cas);
            } else if (d && d->funzione == FunzioneOggetto::Porta) {
                for (auto& om : mp.oggetti) if (om.tipo == o.nome && om.mappa >= 0 && (int)(om.x / TILE) == cas.first) porteMappa.push_back(cas);
            }
        }
        if (!chiavi.empty()) return chiavi;
        if (!gemme.empty() && (cat == CatGioco::Labirinto || cat == CatGioco::Avventura || cat == CatGioco::OpenWorld)) return gemme;
        if (!porteMappa.empty() && uscite.empty()) return porteMappa;
        if (!uscite.empty()) return uscite;
        return porteMappa;
    }
    static std::string Minuscole(std::string s) { for (auto& ch : s) ch = (char)std::tolower((unsigned char)ch); return s; }
};

