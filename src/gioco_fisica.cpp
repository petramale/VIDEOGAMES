// Fisica avanzata nei giochi: gli oggetti della libreria con la fisica accesa diventano corpi rigidi
// (fisica2d.h). Cadono, rotolano, rimbalzano, si impilano, si spingono, si rompono e crollano.
// L'eroe li spinge (piu' pesano, piu' fatica), ci sale sopra e li fa inclinare con il suo peso;
// i personaggi ci sbattono contro; un masso che arriva veloce fa male (se ha un danno); i colpi li
// spostano e rompono quelli fragili; le esplosioni li scagliano. La Logica ha gli eventi "urta" e
// "si rompe" e le azioni lancia, onda d'urto, gravita' e rompi.
#include "gioco.h"
#include "audio.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {
inline bool UgualeF(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++) if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
    return true;
}
}

bool Gioco::OggettoFisico(const Entita& e) const {
    if (e.personaggio || e.def < 0 || e.def >= (int)lib.oggetti.size()) return false;
    const OggettoDef& d = lib.oggetti[e.def];
    if (!d.fisica.attiva) return false;
    return d.funzione != FunzioneOggetto::PiattaformaMobile && d.funzione != FunzioneOggetto::Porta && d.funzione != FunzioneOggetto::Proiettile;
}

int Gioco::CorpiFisici() const {
    int n = 0;
    for (auto& c : mondoFisico.corpi) if (c.attivo && !c.detrito && c.tipo == fis::TipoCorpo::Dinamico) n++;
    return n;
}

// La forma di ogni oggetto della libreria: il riquadro pieno del disegno (pixel non trasparenti).
void Gioco::PreparaFisica() {
    formeFisiche.assign(lib.oggetti.size(), FormaFisica());
    coloriFisici.assign(lib.oggetti.size(), {});
    fisicaPresente = false;
    for (size_t i = 0; i < lib.oggetti.size(); i++) {
        const OggettoDef& o = lib.oggetti[i];
        if (!o.fisica.attiva) continue;
        fisicaPresente = true;
        FormaFisicaDisegno f = FormaFisicaDi(o);
        formeFisiche[i] = { f.hw, f.hh, f.r, f.cx, f.cy };
        coloriFisici[i] = f.colori;
    }
}

// Il terreno della mappa come rettangoli: le caselle solide vicine si uniscono (righe intere, poi colonne),
// cosi' i corpi scivolano senza inciampare nelle giunture. Le piattaforme '-' si attraversano da sotto.
void Gioco::CostruisciTerreno() {
    struct Pezzo { int x0, x1, y0, y1; bool unaVia; bool finito; };
    std::vector<Pezzo> pezzi;
    int W = livello.Larghezza(), H = livello.Altezza();
    std::vector<int> aperti;
    for (int y = 0; y < H; y++) {
        std::vector<int> nuoviAperti;
        int x = 0;
        while (x < W) {
            bool sol = livello.Solido(x, y), pia = !sol && livello.Piattaforma(x, y);
            if (!sol && !pia) { x++; continue; }
            int x0 = x;
            while (x < W && (sol ? livello.Solido(x, y) : (!livello.Solido(x, y) && livello.Piattaforma(x, y)))) x++;
            int x1 = x - 1;
            bool unito = false;
            if (sol)
                for (int k : aperti)
                    if (!pezzi[k].unaVia && pezzi[k].x0 == x0 && pezzi[k].x1 == x1 && pezzi[k].y1 == y - 1) { pezzi[k].y1 = y; nuoviAperti.push_back(k); unito = true; break; }
            if (!unito) { pezzi.push_back({ x0, x1, y, y, pia, false }); nuoviAperti.push_back((int)pezzi.size() - 1); }
        }
        aperti = nuoviAperti;
    }
    std::vector<Rectangle> r;
    std::vector<char> u;
    for (auto& p : pezzi) {
        r.push_back({ (float)p.x0 * TILE, (float)p.y0 * TILE, (float)(p.x1 - p.x0 + 1) * TILE, p.unaVia ? 6.0f : (float)(p.y1 - p.y0 + 1) * TILE });
        u.push_back(p.unaVia ? 1 : 0);
    }
    // ai lati della mappa c'e' il muro (come per l'eroe); dall'alto anche sopra e sotto
    float alto = (float)H * TILE;
    r.push_back({ -64, -alto * 3, 64, alto * 4 + 64 }); u.push_back(0);
    r.push_back({ (float)W * TILE, -alto * 3, 64, alto * 4 + 64 }); u.push_back(0);
    if (livello.BordiChiusi()) {
        r.push_back({ -64, -64, W * (float)TILE + 128, 64 }); u.push_back(0);
        r.push_back({ -64, alto, W * (float)TILE + 128, 64 }); u.push_back(0);
    }
    mondoFisico.ImpostaTerreno(r, u);
    firmaTerreno = FirmaTerreno();
}

uint32_t Gioco::FirmaTerreno() const {
    uint32_t h = 2166136261u;
    int W = livello.Larghezza(), H = livello.Altezza();
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            char c = livello.Cella(x, y);
            unsigned char v = (c == '#' || c == '=') ? 1 : c == '-' ? 2 : 0;
            h = (h ^ v) * 16777619u;
        }
    return h ^ (uint32_t)W * 31u ^ (uint32_t)H;
}

// Un corpo per l'entita' i (oggetto fisico = dinamico; solido della libreria = cinematico).
int Gioco::CorpoPer(int i) {
    Entita& e = entita[i];
    if (e.personaggio) return -1;
    const OggettoDef& d = lib.oggetti[e.def];
    fis::Corpo c;
    c.id = i;
    if (OggettoFisico(e)) {
        const FisicaOggetto& f = d.fisica;
        const FormaFisica& ff = formeFisiche[e.def];
        c.forma = f.forma == 1 ? fis::Forma::Palla : fis::Forma::Scatola;
        c.hw = ff.hw; c.hh = ff.hh; c.r = ff.r;
        c.p = { e.pos.x + ff.cx, e.pos.y + ff.cy };
        c.v = e.vel;
        c.a = e.ang; c.w = e.angVel;
        c.attrito = f.attrito; c.elasticita = f.elasticita; c.rotolamento = f.rotolamento; c.ruota = f.ruota;
        c.ImpostaPeso(f.peso);
    } else {
        bool solido = d.solido || d.funzione == FunzioneOggetto::PiattaformaMobile;
        if (!solido) return -1;
        Rectangle b = BoxEntita(e);
        c.tipo = fis::TipoCorpo::Cinematico;
        c.hw = b.width / 2; c.hh = b.height / 2;
        c.p = { b.x + c.hw, b.y + c.hh };
        c.attrito = 0.7f; c.elasticita = 0.1f;
        c.ImpostaPeso(1);
    }
    e.corpo = mondoFisico.Aggiungi(c);
    return e.corpo;
}

void Gioco::RicostruisciFisica() {
    mondoFisico.Svuota();
    for (auto& e : entita) e.corpo = -1;
    gravitaFisica = 1;
    if (!conLibreria || !fisicaPresente) return;
    CostruisciTerreno();
    // posto in anticipo: i corpi non devono mai cambiare indirizzo mentre si usano (entita' create dalle regole, frammenti)
    mondoFisico.corpi.reserve(entita.size() + 700);
    for (size_t i = 0; i < entita.size(); i++)
        if (entita[i].attivo && !entita[i].personaggio && !entita[i].rotto) CorpoPer((int)i);
    if (std::getenv("FISICA_TRACCIA"))
        for (size_t k = 0; k < mondoFisico.corpi.size(); k++) {
            const fis::Corpo& c = mondoFisico.corpi[k];
            Rectangle b = c.Box();
            std::printf("corpo %d %s: %.1f,%.1f - %.1f,%.1f\n", (int)k, c.id >= 0 ? entita[c.id].nome.c_str() : "?", b.x, b.y, b.x + b.width, b.y + b.height);
        }
}

void Gioco::RompiEntita(int i) {
    if (i < 0 || i >= (int)entita.size()) return;
    Entita& e = entita[i];
    if (!e.attivo || e.corpo < 0 || e.corpo >= (int)mondoFisico.corpi.size()) return;
    const OggettoDef& d = lib.oggetti[e.def];
    fis::Corpo copia = mondoFisico.corpi[e.corpo];
    mondoFisico.Togli(e.corpo);
    mondoFisico.Frammenti(copia, coloriFisici[e.def], d.fisica.frammenti);
    e.attivo = false;
    e.corpo = -1;
    Rectangle b = copia.Box();
    Vector2 c = { b.x + b.width / 2, b.y + b.height / 2 };
    particelle.Polvere({ c.x, b.y + b.height }, 10);
    Color col = coloriFisici[e.def].empty() ? Hex(0xc8a070) : coloriFisici[e.def][0];
    particelle.Emetti(c, 12, col, 110, 0.6f, 260, 2, true);
    if (!d.fisica.suonoUrto.empty() && lib.TrovaEffetto(d.fisica.suonoUrto)) SuonaLibreria(d.fisica.suonoUrto);
    else gAudio.Suona(Effetto::Esplosione, 0.45f);
    scossa = std::max(scossa, std::min(0.3f, copia.m / 300.0f + 0.05f));
    if (d.indole.attiva && d.indole.ricarica > 0) e.tRicarica = d.indole.ricarica;
    Evento("si_rompe", e.nome, "", i);
}

// L'eroe (chi = -1) o un personaggio (chi = indice) contro i corpi: si sale sopra, si spinge, si viene schiacciati.
void Gioco::RettangoloControCorpi(Vector2& pos, Vector2& vel, float w, float h, bool& aTerra, float massa, int chi, float dt) {
    if (mondoFisico.corpi.empty()) return;
    int dannoRinviato = 0;
    for (size_t k = 0; k < mondoFisico.corpi.size(); k++) {
        fis::Corpo& b = mondoFisico.corpi[k];
        if (!b.attivo || b.detrito || b.tipo != fis::TipoCorpo::Dinamico) continue;
        if (chi >= 0 && b.id == chi) continue;
        Rectangle r = { pos.x - w / 2, pos.y - h, w, h };
        if (!CheckCollisionRecs(r, b.Box())) continue;
        Vector2 n, punto;
        float prof;
        if (!fis::RettangoloCorpo(r, b, n, prof, punto)) continue;
        int ent = b.id;
        const FisicaOggetto* fo = (ent >= 0 && ent < (int)entita.size()) ? &lib.oggetti[entita[ent].def].fisica : nullptr;
        Vector2 rb = { punto.x - b.p.x, punto.y - b.p.y };
        Vector2 vp = { b.v.x - b.w * rb.y, b.v.y + b.w * rb.x };   // velocita' del corpo nel punto di contatto
        // un corpo pesante che arriva veloce fa male (non quando ci si sta sopra)
        float verso = (vp.x - vel.x) * n.x + (vp.y - vel.y) * n.y;
        if (fo && fo->danno > 0 && verso > 170 && b.m >= 3 && n.y > -0.55f) {
            if (chi < 0) {
                if (eroe.lampeggio <= 0 && !vinto && !finito) {
                    energia -= fo->danno - 1;
                    Ferisci(n.x < 0 ? -170.0f : 170.0f);
                }
            } else dannoRinviato = std::max(dannoRinviato, fo->danno);   // dopo il giro: le regole possono creare entita'
        }
        if (n.y < -0.55f) {
            // sopra il corpo: ci si appoggia e lo si spinge giu' con il proprio peso (altalene, ponti che cedono)
            float dy = std::min(prof / -n.y, prof * 2 + 1);
            pos.y -= dy;
            if (vel.y > 0) {
                if (vel.y > 120) mondoFisico.Impulso((int)k, { 0, massa * vel.y * 0.35f }, punto);
                vel.y = 0;
            }
            aTerra = true;
            mondoFisico.Impulso((int)k, { 0, massa * fisica.gravita * dt * 0.8f }, punto);
            pos.x += vp.x * dt;   // trascinati da chi si muove
            if (chi < 0) appoggioCorpo = (int)k;
        } else if (n.y > 0.55f) {
            // il corpo e' sopra la testa: se si e' a terra lo si regge, altrimenti si batte la testa
            if (aTerra || vel.y >= 0) {
                b.p.y -= prof * n.y;
                if (b.v.y > vel.y) b.v.y = vel.y;
                mondoFisico.Sveglia((int)k);
            } else {
                pos.y += std::min(prof / n.y, prof * 2 + 1);
                mondoFisico.Impulso((int)k, { 0, massa * vel.y * 0.5f }, punto);
                vel.y = 0;
            }
        } else {
            // di lato: si spinge. Urto anelastico fra chi spinge e il corpo (il peso conta).
            pos.x += n.x * prof;
            pos.y += n.y * prof;
            float vh = vel.x * n.x + vel.y * n.y, vb = vp.x * n.x + vp.y * n.y;
            if (vh < vb) {
                float comune = (massa * vh + b.m * vb) / (massa + b.m);
                mondoFisico.Impulso((int)k, { n.x * b.m * (comune - vb), n.y * b.m * (comune - vb) }, punto);
                vel.x += n.x * (comune - vh);
                vel.y += n.y * (comune - vh);
            }
        }
    }
    // un personaggio schiacciato o travolto (pos e vel puntano alla sua entita': non si usano piu')
    if (dannoRinviato > 0 && chi >= 0 && chi < (int)entita.size() && entita[chi].attivo && entita[chi].morte <= 0) {
        int primaEnergia = entita[chi].energia;
        DannoFraCreature(chi, dannoRinviato);
        if (chi < (int)entita.size() && entita[chi].energia <= 0 && primaEnergia > 0 && entita[chi].personaggio) {
            const PersonaggioDef& p = lib.personaggi[entita[chi].def];
            punteggio += (int)(p.comportamento.punti * entita[chi].puntiMolt * puntiPartitaMolt);
        }
    }
}

bool Gioco::ProiettileSuCorpo(Proiettile& p) {
    for (size_t k = 0; k < mondoFisico.corpi.size(); k++) {
        fis::Corpo& b = mondoFisico.corpi[k];
        if (!b.attivo || b.detrito || b.tipo != fis::TipoCorpo::Dinamico) continue;
        if (!fis::PuntoDentro(b, p.pos)) continue;
        float massaColpo = 2.0f * std::max(1, p.danno);
        Vector2 J = { p.vel.x * massaColpo, p.vel.y * massaColpo * 0.5f - 60 * massaColpo };
        mondoFisico.Impulso((int)k, J, p.pos);
        particelle.Emetti(p.pos, 5, p.colore, 50, 0.25f, 0, 1.5f, true);
        p.vita = 0;
        int ent = b.id;
        if (ent >= 0 && ent < (int)entita.size()) {
            const FisicaOggetto& f = lib.oggetti[entita[ent].def].fisica;
            float dv = std::sqrt(J.x * J.x + J.y * J.y) * b.invM * 3;
            if (f.resistenza > 0 && dv > f.resistenza) RompiEntita(ent);
            else gAudio.Suona(Effetto::Passo, 0.5f);
        }
        return true;
    }
    return false;
}

void Gioco::AggiornaFisica(float dt) {
    if (!conLibreria || !fisicaPresente || mondoFisico.corpi.empty()) return;
    if (FirmaTerreno() != firmaTerreno) CostruisciTerreno();   // caselle bruciate, sciolte, scavate...
    bool lato = Laterale();
    float g = (acqua ? 0.3f : 1.0f) * fisica.gravita * gravitaFisica;
    mondoFisico.gravita = lato ? Vector2{ 0, g } : Vector2{ 0, 0 };
    mondoFisico.attritoPavimento = lato ? (acqua ? 1.5f : 0.0f) : 3.0f;
    // i solidi della libreria (porte, piattaforme, casse "vecchie") seguono le loro entita'
    for (size_t i = 0; i < entita.size(); i++) {
        Entita& e = entita[i];
        if (e.corpo < 0 || e.corpo >= (int)mondoFisico.corpi.size()) continue;
        fis::Corpo& c = mondoFisico.corpi[e.corpo];
        if (c.tipo != fis::TipoCorpo::Cinematico) continue;
        const OggettoDef& d = lib.oggetti[e.def];
        bool solido = e.attivo && !e.rotto && e.morte <= 0 &&
                      ((d.solido && !(d.funzione == FunzioneOggetto::Porta && e.aperta)) || d.funzione == FunzioneOggetto::PiattaformaMobile);
        if (c.attivo && !solido) {
            Rectangle b = c.Box();
            c.attivo = false;
            mondoFisico.SvegliaZona({ b.x - 4, b.y - 64, b.width + 8, b.height + 68 });
        } else if (!c.attivo && solido) c.attivo = true;
        Rectangle b = BoxEntita(e);
        c.p = { b.x + b.width / 2, b.y + b.height / 2 };
        c.v = e.vel;
    }
    mondoFisico.Passo(dt);
    float fondo = livello.Altezza() * (float)TILE + 200;
    for (size_t i = 0; i < entita.size(); i++) {
        if (entita[i].corpo < 0) {   // creato da una regola o tornato dopo la ricarica: riceve il suo corpo
            if (!entita[i].attivo || entita[i].rotto || !OggettoFisico(entita[i]) || CorpoPer((int)i) < 0) continue;
        }
        Entita& e = entita[i];
        if (e.corpo >= (int)mondoFisico.corpi.size()) continue;
        fis::Corpo& c = mondoFisico.corpi[e.corpo];
        if (c.tipo != fis::TipoCorpo::Dinamico) continue;
        if (!e.attivo) {   // raccolto, tolto da una regola...
            if (c.attivo) mondoFisico.Togli(e.corpo);
            continue;
        }
        if (!c.attivo) {   // tornato (oggetti che si ricaricano)
            c.attivo = true; c.sveglio = true;
            const FormaFisica& ff = formeFisiche[e.def];
            c.p = { e.pos.x + ff.cx, e.pos.y + ff.cy }; c.v = { 0, 0 }; c.a = 0; c.w = 0;
        }
        const FormaFisica& ff = formeFisiche[e.def];
        e.pos = { c.p.x - ff.cx, c.p.y - ff.cy };
        e.vel = c.v;
        e.ang = c.a; e.angVel = c.w;
        if (e.tUrto > 0) e.tUrto -= dt;
        if (c.p.y > fondo) { e.attivo = false; mondoFisico.Togli(e.corpo); continue; }
        // urti: suono, polvere, eventi, rotture
        const FisicaOggetto& f = lib.oggetti[e.def].fisica;
        if (c.urto > 110 && e.tUrto <= 0) {
            e.tUrto = 0.22f;
            float forza = Limita(c.urto / 500.0f, 0.15f, 1.0f);
            if (!f.suonoUrto.empty() && lib.TrovaEffetto(f.suonoUrto)) SuonaLibreria(f.suonoUrto, forza);
            else gAudio.Suona(c.m >= 40 && c.urto > 260 ? Effetto::Colpo : Effetto::Passo, forza * (c.m >= 40 ? 0.9f : 0.6f));
            if (c.urtoCon == -2 || c.m >= 10) particelle.Polvere(c.urtoPunto, c.m >= 40 ? 8 : 3);
            if (c.m >= 80 && c.urto > 220) scossa = std::max(scossa, std::min(0.35f, c.m / 900.0f + c.urto / 3000.0f));
            std::string conChi = "terreno";
            if (c.urtoCon >= 0 && c.urtoCon < (int)mondoFisico.corpi.size()) {
                int altro = mondoFisico.corpi[c.urtoCon].id;
                conChi = altro >= 0 && altro < (int)entita.size() ? entita[altro].nome : "";
            }
            if (f.resistenza > 0 && c.urto > f.resistenza) {
                if (std::getenv("FISICA_TRACCIA")) std::printf("rotto %s urto %.0f con %d a t=%.2f p=%.1f,%.1f\n", e.nome.c_str(), c.urto, c.urtoCon, tempo, c.p.x, c.p.y);
                RompiEntita((int)i);
                continue;
            }
            Evento("urta", e.nome, conChi, (int)i);
            if (i >= entita.size()) break;
        }
    }
}

void Gioco::AzioneFisica(const AzioneRegola& a, const std::vector<int>& bersagli) {
    const std::string& t = a.tipo;
    if (t == "fisica_gravita") { gravitaFisica = Limita(a.numero, -3, 3); for (size_t k = 0; k < mondoFisico.corpi.size(); k++) mondoFisico.Sveglia((int)k); return; }
    if (t == "fisica_esplosione") {
        float forza = a.numero > 0 ? a.numero : 420;
        Vector2 c = { eroe.pos.x, eroe.pos.y - 12 };
        if (!bersagli.empty()) { Rectangle b = BoxEntita(entita[bersagli[0]]); c = { b.x + b.width / 2, b.y + b.height / 2 }; }
        mondoFisico.Esplosione(c, 90 + forza * 0.15f, forza);
        particelle.Esplosione(c, Hex(0xffb040));
        lampiLuce.push_back({ c, 160, 0.4f, 0.4f, Hex(0xffc060) });
        gAudio.Suona(Effetto::Esplosione, 0.8f);
        scossa = std::max(scossa, 0.35f);
        return;
    }
    for (int b : bersagli) {
        if (b < 0 || b >= (int)entita.size()) continue;
        Entita& e = entita[b];
        if (e.corpo < 0 || e.corpo >= (int)mondoFisico.corpi.size()) continue;
        fis::Corpo& c = mondoFisico.corpi[e.corpo];
        if (c.tipo != fis::TipoCorpo::Dinamico || !c.attivo) continue;
        if (t == "fisica_rompi") { RompiEntita(b); continue; }
        if (t == "fisica_spingi") {
            float f = a.numero > 0 ? a.numero : 260;
            Vector2 v = { 0, -f };
            if (UgualeF(a.testo, "destra")) v = { f, -f * 0.25f };
            else if (UgualeF(a.testo, "sinistra")) v = { -f, -f * 0.25f };
            else if (UgualeF(a.testo, "giu")) v = { 0, f };
            else if (UgualeF(a.testo, "via")) v = { (c.p.x >= eroe.pos.x ? 1.0f : -1.0f) * f, -f * 0.4f };
            if (!Laterale() && UgualeF(a.testo, "su")) v = { 0, -f };
            c.v = { c.v.x + v.x, c.v.y + v.y };
            if (c.ruota) c.w += (v.x >= 0 ? 1 : -1) * f * 0.01f;
            mondoFisico.Sveglia(e.corpo);
        }
    }
}

void Gioco::DisegnaDetriti(float cx, float cy) const {
    for (const auto& c : mondoFisico.corpi) {
        if (!c.attivo || !c.detrito) continue;
        float x = c.p.x - cx, y = c.p.y - cy;
        if (x < -20 || x > VW + 20 || y < -20 || y > VH + 20) continue;
        Color col = ConAlfa(c.colore, std::min(1.0f, c.vita / 0.6f));
        DrawRectanglePro({ x, y, c.hw * 2, c.hh * 2 }, { c.hw, c.hh }, c.a * RAD2DEG, col);
    }
}
