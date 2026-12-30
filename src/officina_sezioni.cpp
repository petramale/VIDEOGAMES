// Le sezioni dell'officina: Mondi, Personaggi, Oggetti, Scenari (con le caselle).
#include "ambiente.h"
#include "officina.h"
#include "audio.h"
#include "claude_progetto.h"
#include "raccolte.h"
#include "ui.h"
#include <algorithm>

namespace {

// Colonna di proprieta' che scorre: dà i rettangoli delle righe e dice se sono visibili.
struct Colonna {
    Rectangle area;
    float y, s, scorri;
    Colonna(Rectangle a, float sc, float scorrimento) : area(a), y(a.y - scorrimento), s(sc), scorri(scorrimento) {}
    Rectangle Riga(float h) { Rectangle r = { area.x, y, area.width, h * s }; y += h * s + 6 * s; return r; }
    bool Vede(Rectangle r) const { return r.y >= area.y - 1 && r.y + r.height <= area.y + area.height + 1; }
    void Spazio(float h) { y += h * s; }
    void Sezione(const std::string& t) {
        y += 6 * s;
        Rectangle r = { area.x, y, area.width, 20 * s };
        if (Vede(r)) { Ui::Testo(t, area.x, y, Ui::Accento(), Ui::TP()); DrawLineEx({ area.x, y + 19 * s }, { area.x + area.width, y + 19 * s }, 1, Ui::Bordo()); }
        y += 26 * s;
    }
    float Altezza() const { return y + scorri - area.y; }
};

std::vector<std::string> Con(const std::vector<std::string>& v, const std::string& primo) {
    std::vector<std::string> r{ primo };
    r.insert(r.end(), v.begin(), v.end());
    return r;
}

int Indice(const std::vector<std::string>& v, const std::string& x) {
    for (int i = 0; i < (int)v.size(); i++) if (v[i] == x) return i;
    return 0;
}

const char* CARATTERI_CASELLE = "#=-^.";
const char* NOMI_CASELLE[] = { "Terra con erba", "Pietra / muro", "Piattaforma", "Spine", "Bersaglio" };

} // namespace

// --- Elementi comuni --------------------------------------------------------------------------------

void Officina::Titolo(Rectangle r, const std::string& t, const std::string& sotto) {
    float s = Ui::S();
    Ui::TestoForte(t, r.x, r.y, WHITE, (int)(22 * s));
    if (!sotto.empty()) Ui::Testo(sotto, r.x + Ui::LarghezzaForte(t, (int)(22 * s)) + 14 * s, r.y + 6 * s, Ui::TestoSpento(), Ui::TP());
}

float Officina::Riga(Rectangle area, float& y, float h) const {
    y += h > 0 ? h : 34 * Ui::S();
    return area.x;
}

int Officina::Elenco(Rectangle r, const std::string& titolo, std::vector<std::string> nomi, int& scelto,
                     const std::function<void(int, Rectangle)>& icona, bool puoNuovo) {
    float s = Ui::S();
    DrawRectangleRec(r, Ui::Pannello());
    DrawLineEx({ r.x + r.width, r.y }, { r.x + r.width, r.y + r.height }, 1, Ui::Bordo());
    float pad = 8 * s;
    Ui::Testo(titolo, r.x + pad, r.y + pad, Ui::Accento(), Ui::TP());
    Ui::Testo(std::to_string(nomi.size()), r.x + r.width - pad - Ui::Larghezza(std::to_string(nomi.size()), Ui::TP()), r.y + pad, Ui::TestoSpento(), Ui::TP());
    float hb = 30 * s;
    Rectangle lista = { r.x, r.y + pad + 24 * s, r.width, r.height - (pad + 24 * s) - (puoNuovo ? hb + 2 * pad : pad) };
    float h = 56 * s;
    if (Ui::MouseSu(lista)) scorriLista -= GetMouseWheelMove() * 60 * s;
    scorriLista = Limita(scorriLista, 0, std::max(0.0f, nomi.size() * (h + 4 * s) - lista.height));
    scelto = (int)Limita((float)scelto, 0, std::max(0.0f, (float)nomi.size() - 1));
    Ui::Ritaglia((int)lista.x, (int)lista.y, (int)lista.width, (int)lista.height);
    for (int i = 0; i < (int)nomi.size(); i++) {
        Rectangle b = { r.x + pad, lista.y + i * (h + 4 * s) - scorriLista, r.width - 2 * pad, h };
        if (b.y + b.height < lista.y || b.y > lista.y + lista.height) continue;
        bool sel = i == scelto, sopra = Ui::MouseSu(b) && CheckCollisionPointRec(GetMousePosition(), lista);
        DrawRectangleRounded(b, 0.15f, 6, sel ? Ui::Selezione() : sopra ? Hex(0x252b5c) : Hex(0x10132c));
        if (sel) DrawRectangleRoundedLinesEx(b, 0.15f, 6, 2, Ui::Accento());
        Rectangle ic = { b.x + 4 * s, b.y + 4 * s, h - 8 * s, h - 8 * s };
        DrawRectangleRec(ic, Hex(0x2a2e50));
        if (icona) icona(i, ic);
        {   // ogni riga su una sola linea, accorciata con "..." se non ci sta: niente testo sovrapposto
            float lw = b.width - ic.width - 20 * s, ty = b.y + 8 * s;
            std::string resto = nomi[i];
            while (true) {
                size_t a = resto.find('\n');
                std::string riga = resto.substr(0, a);
                if (Ui::Larghezza(riga, Ui::TP()) > lw) {
                    while (!riga.empty() && Ui::Larghezza(riga + "...", Ui::TP()) > lw) {
                        riga.pop_back();
                        while (!riga.empty() && ((unsigned char)riga.back() & 0xC0) == 0x80) riga.pop_back();
                        if (!riga.empty() && ((unsigned char)riga.back() & 0xC0) == 0xC0) riga.pop_back();
                    }
                    riga += "...";
                }
                Ui::Testo(riga, ic.x + ic.width + 8 * s, ty, sel ? WHITE : Ui::TestoChiaro(), Ui::TP());
                ty += Ui::TP() * 1.25f;
                if (a == std::string::npos || ty > b.y + b.height - Ui::TP()) break;
                resto = resto.substr(a + 1);
            }
        }
        if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !sel) { scelto = i; scorriProprieta = 0; gAudio.Suona(Effetto::Menu, 0.3f); }
    }
    Ui::FineRitaglio();
    if (!puoNuovo) return 0;
    float bw = (r.width - 4 * pad) / 3, y = r.y + r.height - hb - pad;
    if (Ui::Pulsante({ r.x + pad, y, bw, hb }, "+ Nuovo", true)) return 1;
    if (Ui::Pulsante({ r.x + 2 * pad + bw, y, bw, hb }, "Duplica", false, !nomi.empty())) return 2;
    if (Ui::Pulsante({ r.x + 3 * pad + 2 * bw, y, bw, hb }, "Elimina", false, !nomi.empty())) return 3;
    return 0;
}

// Quando un elemento cambia nome, si aggiornano tutti i riferimenti nel gioco.
static void RinominaOvunque(ProgettoGioco& p, const std::string& vecchio, const std::string& nuovo) {
    if (vecchio == nuovo) return;
    for (auto& m : p.mondo.mappe) {
        for (auto& o : m.oggetti) if (o.tipo == vecchio) o.tipo = nuovo;
        if (m.scenarioLibreria == vecchio) m.scenarioLibreria = nuovo;
        if (m.brano == vecchio) m.brano = nuovo;
    }
    if (p.eroe == vecchio) p.eroe = nuovo;
    for (auto& x : p.personaggi) {
        if (x.comportamento.proiettile == vecchio) x.comportamento.proiettile = nuovo;
        for (auto& sn : x.suoni) if (sn.second == vecchio) sn.second = nuovo;
    }
    for (auto& o : p.oggetti) {
        if (o.richiede == vecchio) o.richiede = nuovo;
        if (o.suono == vecchio) o.suono = nuovo;
    }
    for (auto& r : p.regole) {
        if (r.chi == vecchio) r.chi = nuovo;
        if (r.conChi == vecchio) r.conChi = nuovo;
        for (auto& a : r.azioni) if (a.testo == vecchio) a.testo = nuovo;
    }
    for (auto& e : p.suoniEventi) if (e.second == vecchio) e.second = nuovo;
}

// --- Mondi ------------------------------------------------------------------------------------------

void Officina::Mondi(Rectangle r, float dt) {
    editorMondo.area = r;
    editorMondo.Frame(dt);
    if (editorMondo.Modificato()) modificato = true;
    if (!editorMondo.richiestaChat.empty()) { std::string t = editorMondo.richiestaChat; editorMondo.richiestaChat.clear(); chatAperta = true; InviaChat(t); }
}

// --- Azioni dai menu delle sezioni ---------------------------------------------------------------------

void Officina::AzioneSezione(const std::string& c) {
    auto MettiInMappa = [&](const std::string& nome) {
        SincronizzaMondo();
        int mi = std::min(editorMondo.MappaAperta(), (int)progetto.mondo.mappe.size() - 1);
        if (mi < 0) return;
        Ricorda();
        Mappa& m = progetto.mondo.mappe[mi];
        OggettoMappa o;
        o.tipo = nome;
        o.x = m.partenza.x + 3 * TILE;
        o.y = m.partenza.y;
        m.oggetti.push_back(o);
        MondoCambiato();
        Avvisa(nome + " messo nella mappa \"" + m.nome + "\" vicino alla partenza: spostalo nella sezione Mondi");
    };
    if (c == "p:nuovo" || c == "p:duplica" || c == "p:elimina") {
        Ricorda();
        if (c == "p:nuovo") {
            PersonaggioDef p;
            p.nome = progetto.NomeLibero("Personaggio");
            bool hd = progetto.stile == StileGrafico::Disegnato;
            p.disegno.Nuovo(hd ? 64 : 32, hd ? 64 : 32, hd ? 4.0f : 2.0f);
            p.disegno.liscio = hd;
            p.disegno.animazioni[0].nome = "fermo";
            progetto.personaggi.push_back(p);
            selPersonaggio = (int)progetto.personaggi.size() - 1;
            Avvisa("Nuovo personaggio: disegnalo o chiedi all'IA di farlo!");
        } else if (selPersonaggio < (int)progetto.personaggi.size()) {
            if (c == "p:duplica") {
                PersonaggioDef p = progetto.personaggi[selPersonaggio];
                p.nome = progetto.NomeLibero(p.nome);
                progetto.personaggi.push_back(p);
                selPersonaggio = (int)progetto.personaggi.size() - 1;
            } else {
                std::string n = progetto.personaggi[selPersonaggio].nome;
                progetto.personaggi.erase(progetto.personaggi.begin() + selPersonaggio);
                for (auto& m : progetto.mondo.mappe) m.oggetti.erase(std::remove_if(m.oggetti.begin(), m.oggetti.end(), [&](const OggettoMappa& o) { return o.tipo == n; }), m.oggetti.end());
                if (progetto.eroe == n) progetto.eroe.clear();
                selPersonaggio = std::max(0, selPersonaggio - 1);
                MondoCambiato();
                Avvisa(n + " eliminato (anche dalle mappe)");
            }
        }
        editorDisegno.Chiudi();
        LibreriaCambiata();
    } else if (c == "p:eroe" && selPersonaggio < (int)progetto.personaggi.size()) {
        Ricorda();
        progetto.eroe = progetto.personaggi[selPersonaggio].nome;
        progetto.personaggi[selPersonaggio].comportamento.tipo = TipoComportamento::Giocatore;
        LibreriaCambiata();
        Avvisa(progetto.eroe + " ora e' l'eroe del gioco");
    } else if (c == "p:mappa" && selPersonaggio < (int)progetto.personaggi.size()) {
        MettiInMappa(progetto.personaggi[selPersonaggio].nome);
    } else if (c == "o:nuovo" || c == "o:duplica" || c == "o:elimina") {
        Ricorda();
        if (c == "o:nuovo") {
            OggettoDef o;
            o.nome = progetto.NomeLibero("Oggetto");
            bool hd = progetto.stile == StileGrafico::Disegnato;
            o.disegno.Nuovo(hd ? 64 : 32, hd ? 64 : 32, hd ? 4.0f : 2.0f);
            o.disegno.liscio = hd;
            o.disegno.animazioni[0].nome = "fermo";
            progetto.oggetti.push_back(o);
            selOggetto = (int)progetto.oggetti.size() - 1;
        } else if (selOggetto < (int)progetto.oggetti.size()) {
            if (c == "o:duplica") {
                OggettoDef o = progetto.oggetti[selOggetto];
                o.nome = progetto.NomeLibero(o.nome);
                progetto.oggetti.push_back(o);
                selOggetto = (int)progetto.oggetti.size() - 1;
            } else {
                std::string n = progetto.oggetti[selOggetto].nome;
                progetto.oggetti.erase(progetto.oggetti.begin() + selOggetto);
                for (auto& m : progetto.mondo.mappe) m.oggetti.erase(std::remove_if(m.oggetti.begin(), m.oggetti.end(), [&](const OggettoMappa& o) { return o.tipo == n; }), m.oggetti.end());
                selOggetto = std::max(0, selOggetto - 1);
                MondoCambiato();
            }
        }
        editorDisegno.Chiudi();
        LibreriaCambiata();
    } else if (c == "o:mappa" && selOggetto < (int)progetto.oggetti.size()) {
        MettiInMappa(progetto.oggetti[selOggetto].nome);
    } else if (c == "s:nuovo" || c == "s:duplica" || c == "s:elimina") {
        SincronizzaMondo();
        Ricorda();
        schedaScenari = 0;
        if (c == "s:nuovo") {
            Scenario sc;
            sc.nome = progetto.NomeLibero("Scenario");
            sc.autore = "";
            progetto.scenari.push_back(sc);
            selScenario = (int)progetto.scenari.size() - 1;
        } else if (selScenario < (int)progetto.scenari.size()) {
            if (c == "s:duplica") {
                Scenario sc = progetto.scenari[selScenario];
                sc.nome = progetto.NomeLibero(sc.nome);
                progetto.scenari.push_back(sc);
                selScenario = (int)progetto.scenari.size() - 1;
            } else {
                std::string n = progetto.scenari[selScenario].nome;
                progetto.scenari.erase(progetto.scenari.begin() + selScenario);
                for (auto& m : progetto.mondo.mappe) if (m.scenarioLibreria == n) m.scenarioLibreria.clear();
                selScenario = std::max(0, selScenario - 1);
                MondoCambiato();
            }
        }
        // Uno scenario nuovo si usa subito nella mappa aperta: prima restava quello vecchio e
        // la prova mostrava sempre lo sfondo di prima. Si cambia con "Usa nella mappa aperta"
        // o con la scelta "Scenario" nelle proprieta' della mappa.
        if (c != "s:elimina" && selScenario < (int)progetto.scenari.size() && !progetto.mondo.mappe.empty()) {
            int mi = std::max(0, std::min(editorMondo.MappaAperta(), (int)progetto.mondo.mappe.size() - 1));
            progetto.mondo.mappe[mi].scenarioLibreria = progetto.scenari[selScenario].nome;
            MondoCambiato();
            Avvisa("La mappa \"" + progetto.mondo.mappe[mi].nome + "\" ora usa " + progetto.scenari[selScenario].nome + ": premi F5 per provarlo");
        }
    } else if (c == "s:usa" && selScenario < (int)progetto.scenari.size()) {
        SincronizzaMondo();
        Ricorda();
        int mi = std::min(editorMondo.MappaAperta(), (int)progetto.mondo.mappe.size() - 1);
        progetto.mondo.mappe[mi].scenarioLibreria = progetto.scenari[selScenario].nome;
        MondoCambiato();
        Avvisa("La mappa \"" + progetto.mondo.mappe[mi].nome + "\" ora usa lo scenario " + progetto.scenari[selScenario].nome);
    } else if (c == "s:strato" && selScenario < (int)progetto.scenari.size()) {
        Ricorda();
        StratoSfondo st;
        st.nome = "Strato";
        progetto.scenari[selScenario].strati.push_back(st);
        stratoScelto = (int)progetto.scenari[selScenario].strati.size() - 1;
    } else if (c == "c:apri") {
        schedaScenari = 1;
    } else if (c == "c:nuova" || c == "c:elimina") {
        schedaScenari = 1;
        char car = CARATTERI_CASELLE[std::min(selCasella, 4)];
        Ricorda();
        if (c == "c:elimina") {
            progetto.caselle.erase(std::remove_if(progetto.caselle.begin(), progetto.caselle.end(), [&](const CasellaDef& d) { return d.carattere == car; }), progetto.caselle.end());
            Avvisa("La casella torna al disegno del motore");
        } else if (!progetto.Casella(car)) {
            CasellaDef d;
            d.carattere = car;
            d.nome = NOMI_CASELLE[std::min(selCasella, 4)];
            bool hd = progetto.stile == StileGrafico::Disegnato;
            d.disegno.Nuovo(hd ? 64 : 32, hd ? 64 : 32, hd ? 4.0f : 2.0f);
            d.disegno.liscio = hd;
            d.disegno.animazioni[0].nome = "superficie";
            Animazione interno = d.disegno.animazioni[0];
            interno.nome = "interno";
            d.disegno.animazioni.push_back(interno);
            progetto.caselle.push_back(d);
        }
        editorDisegno.Chiudi();
        LibreriaCambiata();
    } else {
        // Musica ed effetti (officina_audio.cpp); regole, librerie e comandi (officina_logica.cpp).
        if (c.rfind("fx:", 0) == 0) AzioneEffetti(c);
        else if (c.rfind("pm:", 0) == 0) AzioneMigliora(c);
        else if (!c.empty() && (c[0] == 'b' || c[0] == 'e')) AzioneAudio(c);
        else if (c.rfind("m:", 0) == 0) AzioneComportamenti(c);
        else AzioneLogica(c);
    }
}

// "Luce ed effetti" di un personaggio o di un oggetto: la sua luce nel buio (come la lanterna dell'eroe),
// l'alone colorato e la scia di particelle. Con una piccola anteprima che tremola come nel gioco.
bool PannelloLuce(Colonna& col, LuceDef& L, const std::string& id, bool eroe, float tempo) {
    float s = col.s;
    bool cambiato = false;
    col.Sezione("LUCE ED EFFETTI");
    Rectangle q = col.Riga(30);
    std::vector<std::string> modi{ eroe ? "Automatica (lanterna al buio)" : "Automatica", "Luce propria", "Nessuna luce" };
    if (col.Vede(q) && Ui::Scelta(q, "Luce", L.modo, modi)) cambiato = true;
    if (L.modo == 1) {
        auto Num = [&](const char* suf, const char* et, float& v, float lo, float hi, float passo, const char* f) {
            Rectangle rr = col.Riga(28);
            if (col.Vede(rr) && Ui::Numero(id + suf, rr, et, v, lo, hi, passo, f)) cambiato = true;
        };
        q = col.Riga(28);
        if (col.Vede(q) && Ui::Colore(id + "_lc", q, "Colore della luce", L.colore)) cambiato = true;
        Num("_lr", "Raggio (pixel)", L.raggio, 10, 600, 10, "%.0f");
        Num("_li", "Intensita'", L.intensita, 0.1f, 2, 0.1f, "%.1f");
        Num("_lt", "Tremolio (fiamma)", L.tremolio, 0, 2, 0.1f, "%.1f");
        Num("_lp", "Pulsazione", L.pulsazione, 0, 2, 0.1f, "%.1f");
        Num("_la", "Alone colorato", L.alone, 0, 1, 0.05f, "%.2f");
        Num("_lh", "Altezza della luce", L.alto, -40, 80, 2, "%.0f");
        // anteprima: un angolo buio con la luce accesa
        q = col.Riga(90);
        if (col.Vede(q)) {
            DrawRectangleRec(q, Hex(0x05040f));
            float k = 1 + L.tremolio * (0.10f * std::sin(tempo * 9) + 0.06f * std::sin(tempo * 23) + 0.04f * std::sin(tempo * 41));
            k *= 1 + L.pulsazione * 0.3f * std::sin(tempo * 3);
            float r = std::min(q.height * 0.48f, L.raggio * 0.3f * s) * k;
            Vector2 c = { q.x + q.width / 2, q.y + q.height / 2 };
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient((int)c.x, (int)c.y, r, ConAlfa(Mescola(L.colore, BLACK, 0.4f), std::min(1.0f, 0.55f * L.intensita)), ConAlfa(L.colore, 0));
            DrawCircleGradient((int)c.x, (int)c.y, r * 0.75f, ConAlfa(L.colore, 0.45f * L.alone + 0.1f), ConAlfa(L.colore, 0));
            DrawCircleGradient((int)c.x, (int)c.y, r * 0.22f, ConAlfa(Mescola(L.colore, WHITE, 0.5f), 0.8f), ConAlfa(L.colore, 0));
            EndBlendMode();
            DrawRectangleLinesEx(q, 1, Ui::Bordo());
            Ui::Testo("anteprima al buio", q.x + 6 * s, q.y + 4 * s, Ui::TestoSpento(), (int)(12 * s));
        }
    }
    q = col.Riga(30);
    if (col.Vede(q) && Ui::Scelta(q, "Scia", L.scia, NomiScia())) cambiato = true;
    if (L.scia > 0) {
        q = col.Riga(28);
        if (col.Vede(q) && Ui::Colore(id + "_sc", q, "Colore della scia", L.coloreScia)) cambiato = true;
    }
    q = col.Riga(60);
    if (col.Vede(q))
        Ui::TestoACapo("La luce si vede negli scenari bui (Scenari > Buio). L'alone colora l'aria anche di giorno. "
                       "In Logica: \"accendi/spegni la luce\", \"effetto speciale\", \"lampo\".", q.x, q.y, q.width, Ui::TestoSpento(), (int)(13 * s));
    return cambiato;
}

// --- Personaggi ------------------------------------------------------------------------------------

void Officina::Personaggi(Rectangle r, float dt) {
    float s = Ui::S();
    Rectangle sx = { r.x, r.y, 250 * s, r.height };
    Rectangle dx = { r.x + r.width - 330 * s, r.y, 330 * s, r.height };
    Rectangle centro = { sx.x + sx.width, r.y, r.width - sx.width - dx.width, r.height };
    std::vector<std::string> nomi;
    for (auto& p : progetto.personaggi) nomi.push_back(p.nome + (p.nome == progetto.eroe ? "  (eroe)" : "") + "\n" + NomeComportamento(p.comportamento.tipo));
    int az = Elenco(sx, "PERSONAGGI DEL GIOCO", nomi, selPersonaggio, [&](int i, Rectangle q) {
        const Disegno& d = progetto.personaggi[i].disegno;
        d.DisegnaIn(q, std::max(0, d.TrovaAnimazione("fermo")), tempo);
    });
    if (az == 1) AzioneSezione("p:nuovo");
    if (az == 2) AzioneSezione("p:duplica");
    if (az == 3) AzioneSezione("p:elimina");
    if (progetto.personaggi.empty()) {
        Ui::TestoACapo("Nessun personaggio. Premi \"+ Nuovo\" per disegnarne uno, trascina qui un PNG, oppure chiedi all'IA: "
                       "\"disegna un drago verde che sputa fuoco\".", centro.x + 40 * s, centro.y + 60 * s, centro.width - 80 * s, Ui::TestoSpento(), Ui::T());
        return;
    }
    selPersonaggio = std::min(selPersonaggio, (int)progetto.personaggi.size() - 1);
    PersonaggioDef& p = progetto.personaggi[selPersonaggio];
    editorDisegno.Apri(&p.disegno, "p:" + p.nome);
    if (editorDisegno.Frame(centro, dt)) modificato = true;

    // Proprieta' e comportamento.
    DrawRectangleRec(dx, Ui::Pannello());
    DrawLineEx({ dx.x, dx.y }, { dx.x, dx.y + dx.height }, 1, Ui::Bordo());
    Rectangle area = { dx.x + 12 * s, dx.y + 10 * s, dx.width - 24 * s, dx.height - 20 * s };
    if (Ui::MouseSu(area)) scorriProprieta = std::max(0.0f, scorriProprieta - GetMouseWheelMove() * 50 * s);
    PersonaggioDef prima = p;
    bool cambiato = false;
    Colonna col(area, s, scorriProprieta);
    Ui::Ritaglia((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    col.Sezione("PERSONAGGIO");
    Rectangle q = col.Riga(30);
    std::string nome = p.nome;
    if (col.Vede(q) && Ui::Campo("p_nome", q, nome, 40) && !nome.empty() && nome != p.nome) {
        if (progetto.Personaggio(nome) || progetto.Oggetto(nome)) Avvisa("C'e' gia' un elemento chiamato " + nome);
        else { Ricorda(); RinominaOvunque(progetto, p.nome, nome); p.nome = nome; editorDisegno.Apri(&p.disegno, "p:" + p.nome); MondoCambiato(); LibreriaCambiata(); prima = p; }
    }
    q = col.Riga(30);
    if (col.Vede(q)) {
        float w2 = (q.width - 6 * s) / 2;
        if (Ui::Pulsante({ q.x, q.y, w2, q.height }, p.nome == progetto.eroe ? "E' l'eroe" : "Usa come eroe", p.nome == progetto.eroe)) AzioneSezione("p:eroe");
        if (Ui::Pulsante({ q.x + w2 + 6 * s, q.y, w2, q.height }, "Metti in mappa")) AzioneSezione("p:mappa");
    }
    if (!p.autore.empty()) { q = col.Riga(18); if (col.Vede(q)) Ui::Testo("Autore: " + p.autore, q.x, q.y, Ui::TestoSpento(), Ui::TP()); }
    col.Sezione("COMPORTAMENTO");
    Comportamento& c = p.comportamento;
    std::vector<std::string> tipi;
    for (int i = 0; i < (int)TipoComportamento::Totale; i++) tipi.push_back(NomeComportamento((TipoComportamento)i));
    int t = (int)c.tipo;
    q = col.Riga(30);
    if (col.Vede(q) && Ui::Scelta(q, "Tipo", t, tipi)) { c.tipo = (TipoComportamento)t; cambiato = true; }
    if (c.tipo != TipoComportamento::Giocatore && p.nome != progetto.eroe) {
        // La mente: un profilo della sezione Comportamenti o un modello pronto (vuoto = istintivo dal tipo).
        std::vector<std::string> prof{ "Istintivo (dal tipo)" };
        for (auto& x : progetto.profili) prof.push_back(x.nome);
        for (auto& x : ModelliProfilo()) if (!progetto.Profilo(x.nome) && x.nome != "Istintivo") prof.push_back(x.nome + " (modello)");
        int k = 0;
        for (int i = 1; i < (int)prof.size(); i++) if (prof[i] == p.profilo || prof[i] == p.profilo + " (modello)") k = i;
        q = col.Riga(30);
        if (col.Vede(q) && Ui::Scelta(q, "Carattere", k, prof)) {
            std::string n = k == 0 ? "" : prof[k];
            if (n.size() > 10 && n.compare(n.size() - 10, 10, " (modello)") == 0) n = n.substr(0, n.size() - 10);
            p.profilo = n;
            cambiato = true;
        }
        q = col.Riga(30);
        if (col.Vede(q) && Ui::Pulsante(q, "Modifica il carattere in Comportamenti")) {
            if (!p.profilo.empty() && !progetto.Profilo(p.profilo)) {
                // Un modello: se ne fa una copia nel gioco per poterlo cambiare.
                for (auto& x : ModelliProfilo()) if (x.nome == p.profilo) { Ricorda(); progetto.profili.push_back(x); progetto.profili.back().autore = ""; }
            }
            if (p.profilo.empty()) {
                Ricorda();
                ProfiloComportamento np = progetto.ProfiloDi(p);
                np.nome = "Carattere di " + p.nome;
                while (progetto.Profilo(np.nome)) np.nome += "+";
                np.autore = "";
                progetto.profili.push_back(np);
                p.profilo = np.nome;
            }
            for (int i = 0; i < (int)progetto.profili.size(); i++) if (progetto.profili[i].nome == p.profilo) selProfilo = i;
            schedaComp = 0;
            modificato = true;
            Vai(Sezione::Comportamenti);
        }
    }
    auto Num = [&](const char* id, const char* et, float& v, float lo, float hi, float passo, const char* f = "%.0f") {
        Rectangle rr = col.Riga(28);
        if (col.Vede(rr) && Ui::Numero(id, rr, et, v, lo, hi, passo, f)) cambiato = true;
    };
    auto NumI = [&](const char* id, const char* et, int& v, int lo, int hi) {
        Rectangle rr = col.Riga(28);
        if (col.Vede(rr) && Ui::NumeroIntero(id, rr, et, v, lo, hi)) cambiato = true;
    };
    auto Leva = [&](const char* et, bool& v) {
        Rectangle rr = col.Riga(28);
        if (col.Vede(rr) && Ui::Interruttore(rr, et, v)) cambiato = true;
    };
    Num("p_vel", "Velocita'", c.velocita, 0, 400, 10);
    Num("p_salto", "Salto", c.salto, 0, 600, 20);
    if (c.tipo == TipoComportamento::Giocatore) {
        Rectangle rr = col.Riga(28);
        if (col.Vede(rr) && Ui::NumeroIntero("p_aria", rr, "Salti in aria (gioco)", progetto.mondo.fisica.saltiInAria, 0, 3)) { cambiato = true; MondoCambiato(); }
    }
    NumI("p_en", "Energia (colpi)", c.energia, 1, 99);
    NumI("p_danno", "Danno (cuori)", c.danno, 0, 9);
    Num("p_vista", "Vista (pixel)", c.vista, 0, 600, 20);
    Num("p_att", "Attacco ogni (s)", c.attaccoOgni, 0.2f, 20, 0.2f, "%.1f");
    NumI("p_punti", "Punti", c.punti, 0, 99999);
    Leva("Gravita'", c.gravita);
    Leva("Si sconfigge saltandoci sopra", c.calpestabile);
    std::vector<std::string> proiettili;
    for (auto& o : progetto.oggetti) if (o.funzione == FunzioneOggetto::Proiettile) proiettili.push_back(o.nome);
    proiettili = Con(proiettili, "Palla di fuoco (motore)");
    int pi = c.proiettile.empty() ? 0 : Indice(proiettili, c.proiettile);
    q = col.Riga(30);
    if (col.Vede(q) && Ui::Scelta(q, "Proiettile", pi, proiettili)) { c.proiettile = pi == 0 ? "" : proiettili[pi]; cambiato = true; }
    if (c.tipo == TipoComportamento::Parla) {
        q = col.Riga(18);
        if (col.Vede(q)) Ui::Testo("Cosa dice:", q.x, q.y, Ui::TestoSpento(), Ui::TP());
        q = col.Riga(30);
        if (col.Vede(q) && Ui::Campo("p_dialogo", q, c.dialogo, 300)) cambiato = true;
    }
    col.Sezione("SUONI");
    std::vector<std::string> effetti;
    for (auto& e : progetto.effetti) effetti.push_back(e.nome);
    effetti = Con(effetti, "(nessuno)");
    const char* eventi[] = { "salto", "colpito", "attacco", "sconfitto" };
    for (auto ev : eventi) {
        int k = p.suoni.count(ev) ? Indice(effetti, p.suoni[ev]) : 0;
        q = col.Riga(28);
        if (col.Vede(q) && Ui::Scelta(q, ev, k, effetti)) {
            if (k == 0) p.suoni.erase(ev); else p.suoni[ev] = effetti[k];
            cambiato = true;
            if (k > 0) if (auto* e = progetto.TrovaEffetto(effetti[k])) gAudio.SuonaEffetto(*e);
        }
    }
    if (PannelloLuce(col, p.luce, "p", p.nome == progetto.eroe, tempo)) cambiato = true;
    col.Sezione("ANIMAZIONI USATE DAL MOTORE");
    q = col.Riga(84);
    if (col.Vede(q))
        Ui::TestoACapo("fermo, corsa, salto, caduta, colpito, attacco, sparo, vittoria. Se ne manca una si usa \"fermo\". "
                       "Il disegno guarda a destra: il motore lo specchia. \"Carica immagini...\" importa PNG, BMP, JPG, GIF.", q.x, q.y, q.width, Ui::TestoSpento(), (int)(13 * s));
    Ui::FineRitaglio();
    scorriProprieta = std::min(scorriProprieta, std::max(0.0f, col.Altezza() - area.height));
    if (cambiato) {
        ProgettoGioco vecchio = progetto;
        for (auto& x : vecchio.personaggi) if (x.nome == p.nome) x = prima;
        annulla.push_back(vecchio);
        if (annulla.size() > 30) annulla.erase(annulla.begin());
        ripeti.clear();
        modificato = true;
    }
}

// --- Oggetti --------------------------------------------------------------------------------------------

void Officina::Oggetti(Rectangle r, float dt) {
    float s = Ui::S();
    Rectangle sx = { r.x, r.y, 250 * s, r.height };
    Rectangle dx = { r.x + r.width - 330 * s, r.y, 330 * s, r.height };
    Rectangle centro = { sx.x + sx.width, r.y, r.width - sx.width - dx.width, r.height };
    std::vector<std::string> nomi;
    for (auto& o : progetto.oggetti) nomi.push_back(o.nome + "\n" + NomeFunzione(o.funzione));
    int az = Elenco(sx, "OGGETTI DEL GIOCO", nomi, selOggetto, [&](int i, Rectangle q) {
        const Disegno& d = progetto.oggetti[i].disegno;
        d.DisegnaIn(q, std::max(0, d.TrovaAnimazione("fermo")), tempo);
    });
    if (az == 1) AzioneSezione("o:nuovo");
    if (az == 2) AzioneSezione("o:duplica");
    if (az == 3) AzioneSezione("o:elimina");
    if (progetto.oggetti.empty()) {
        Ui::TestoACapo("Nessun oggetto. Premi \"+ Nuovo\" oppure chiedi all'IA: \"crea una chiave d'oro e una porta che si apre con quella chiave\".",
                       centro.x + 40 * s, centro.y + 60 * s, centro.width - 80 * s, Ui::TestoSpento(), Ui::T());
        return;
    }
    selOggetto = std::min(selOggetto, (int)progetto.oggetti.size() - 1);
    OggettoDef& o = progetto.oggetti[selOggetto];
    editorDisegno.Apri(&o.disegno, "o:" + o.nome);
    if (bancoFisica && o.fisica.attiva) BancoFisica(centro, dt, o);   // fisica avanzata: il banco di prova al posto del disegno
    else if (editorDisegno.Frame(centro, dt)) modificato = true;

    DrawRectangleRec(dx, Ui::Pannello());
    DrawLineEx({ dx.x, dx.y }, { dx.x, dx.y + dx.height }, 1, Ui::Bordo());
    Rectangle area = { dx.x + 12 * s, dx.y + 10 * s, dx.width - 24 * s, dx.height - 20 * s };
    if (Ui::MouseSu(area)) scorriProprieta = std::max(0.0f, scorriProprieta - GetMouseWheelMove() * 50 * s);
    OggettoDef prima = o;
    bool cambiato = false;
    Colonna col(area, s, scorriProprieta);
    Ui::Ritaglia((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    col.Sezione("OGGETTO");
    Rectangle q = col.Riga(30);
    std::string nome = o.nome;
    if (col.Vede(q) && Ui::Campo("o_nome", q, nome, 40) && !nome.empty() && nome != o.nome) {
        if (progetto.Personaggio(nome) || progetto.Oggetto(nome)) Avvisa("C'e' gia' un elemento chiamato " + nome);
        else { Ricorda(); RinominaOvunque(progetto, o.nome, nome); o.nome = nome; editorDisegno.Apri(&o.disegno, "o:" + o.nome); MondoCambiato(); LibreriaCambiata(); prima = o; }
    }
    q = col.Riga(30);
    if (col.Vede(q) && Ui::Pulsante(q, "Metti nella mappa aperta")) AzioneSezione("o:mappa");
    col.Sezione("FUNZIONE NEL GIOCO");
    std::vector<std::string> funz;
    for (int i = 0; i < (int)FunzioneOggetto::Totale; i++) funz.push_back(NomeFunzione((FunzioneOggetto)i));
    int f = (int)o.funzione;
    q = col.Riga(30);
    if (col.Vede(q) && Ui::Scelta(q, "Funzione", f, funz)) { o.funzione = (FunzioneOggetto)f; cambiato = true; }
    const char* spiega = "";
    const char* etValore = "Valore";
    switch (o.funzione) {
        case FunzioneOggetto::Decorazione: spiega = "Solo bello da vedere (se e' solido ci si cammina sopra)."; break;
        case FunzioneOggetto::Raccogli: spiega = "Si raccoglie toccandolo: da' punti e aumenta la variabile."; etValore = "Punti"; break;
        case FunzioneOggetto::Cura: spiega = "Si raccoglie: ridà cuori all'eroe."; etValore = "Cuori"; break;
        case FunzioneOggetto::Chiave: spiega = "Va nell'inventario: apre le porte che la richiedono."; etValore = "Punti"; break;
        case FunzioneOggetto::Porta: spiega = "Blocca il passaggio finche' l'eroe non ha la chiave (o l'interruttore e' acceso). Animazioni \"chiusa\" e \"aperta\"."; break;
        case FunzioneOggetto::Molla: spiega = "Fa rimbalzare in alto l'eroe."; etValore = "Spinta"; break;
        case FunzioneOggetto::Cassa: spiega = "Si spinge camminandoci contro."; break;
        case FunzioneOggetto::Interruttore: spiega = "Toccandolo si accende e apre le porte che lo richiedono (per nome). Animazioni \"spenta\" e \"accesa\"."; break;
        case FunzioneOggetto::PiattaformaMobile: spiega = "Si muove avanti e indietro e porta l'eroe."; break;
        case FunzioneOggetto::Pericolo: spiega = "Fa male a chi lo tocca."; etValore = "Danno"; break;
        case FunzioneOggetto::Arrivo: spiega = "Toccandolo si vince il livello."; etValore = "Punti"; break;
        case FunzioneOggetto::Proiettile: spiega = "Lanciato dai personaggi (o dall'eroe) che lo scelgono come proiettile."; etValore = "Danno"; break;
        case FunzioneOggetto::Controllo: spiega = "Toccandolo si accende: dopo una caduta l'eroe riparte da qui (animazione \"accesa\")."; etValore = "Punti"; break;
        default: break;
    }
    q = col.Riga(46);
    if (col.Vede(q)) Ui::TestoACapo(spiega, q.x, q.y, q.width, Ui::TestoSpento(), (int)(13 * s));
    q = col.Riga(28);
    if (col.Vede(q) && Ui::NumeroIntero("o_val", q, etValore, o.valore, -999, 99999)) cambiato = true;
    if (o.funzione == FunzioneOggetto::Porta) {
        std::vector<std::string> apre;
        for (auto& x : progetto.oggetti) if (x.funzione == FunzioneOggetto::Chiave || x.funzione == FunzioneOggetto::Interruttore) apre.push_back(x.nome);
        apre = Con(apre, "(sempre aperta)");
        int k = o.richiede.empty() ? 0 : Indice(apre, o.richiede);
        q = col.Riga(30);
        if (col.Vede(q) && Ui::Scelta(q, "Si apre con", k, apre)) { o.richiede = k == 0 ? "" : apre[k]; cambiato = true; }
    }
    auto Leva = [&](const char* et, bool& v) { Rectangle rr = col.Riga(28); if (col.Vede(rr) && Ui::Interruttore(rr, et, v)) cambiato = true; };
    Leva("Solido (ci si sale sopra)", o.solido);
    Leva("Cade (gravita')", o.gravita);
    if (o.funzione == FunzioneOggetto::PiattaformaMobile || o.funzione == FunzioneOggetto::Proiettile) {
        q = col.Riga(28);
        if (col.Vede(q) && Ui::Numero("o_vel", q, "Velocita'", o.velocita, 0, 600, 10)) cambiato = true;
    }
    if (o.funzione == FunzioneOggetto::PiattaformaMobile) {
        q = col.Riga(28);
        if (col.Vede(q) && Ui::Numero("o_dist", q, "Distanza", o.distanza, 0, 800, 16)) cambiato = true;
    }
    std::vector<std::string> effetti;
    for (auto& e : progetto.effetti) effetti.push_back(e.nome);
    effetti = Con(effetti, "(nessuno)");
    // --- Fisica avanzata: corpo rigido che rotola, rimbalza, si impila, si rompe ---
    yPannelloFisica = col.Altezza();
    col.Sezione("FISICA AVANZATA");
    {
        FisicaOggetto& F = o.fisica;
        Ui::Aiuto("Accesa: l'oggetto diventa un corpo rigido. Cade, rotola, rimbalza, scivola, si impila, si spinge e crolla, "
                  "con il suo peso, attrito ed elasticita'. Funziona insieme alla funzione scelta sopra.");
        bool prima = F.attiva;
        Leva("Fisica avanzata (rotola, rimbalza, crolla)", F.attiva);
        if (F.attiva && !prima && MaterialeSimile(F) < 0 && F.peso == FisicaOggetto().peso) ApplicaMateriale(F, 0);
        if (!F.attiva) bancoFisica = false;
        if (F.attiva) {
            std::vector<std::string> mat = NomiMaterialiFisici();
            mat.push_back("(personale)");
            int m = MaterialeSimile(F);
            if (m < 0) m = (int)mat.size() - 1;
            q = col.Riga(30);
            Ui::Aiuto("Sceglie insieme peso, attrito, elasticita' e resistenza tipici del materiale. Poi puoi ritoccarli uno per uno.");
            if (col.Vede(q) && Ui::Scelta(q, "Materiale", m, mat) && m < (int)NomiMaterialiFisici().size()) { ApplicaMateriale(F, m); cambiato = true; }
            int fo = F.forma;
            q = col.Riga(30);
            Ui::Aiuto("Scatola: casse, mattoni, travi (si impilano e si ribaltano). Palla: massi, palloni, barili (rotolano).");
            if (col.Vede(q) && Ui::Scelta(q, "Forma", fo, { "Scatola", "Palla" })) { F.forma = fo; cambiato = true; }
            q = col.Riga(28);
            Ui::Aiuto("In chili. L'eroe pesa 60: un oggetto piu' pesante si spinge a fatica e schiaccia chi ci finisce sotto.");
            if (col.Vede(q) && Ui::Numero("o_fpeso", q, "Peso (kg)", F.peso, 0.1f, 2000, F.peso < 10 ? 0.5f : 5)) cambiato = true;
            q = col.Riga(28);
            Ui::Aiuto("0 scivola come sul ghiaccio, 1 non scivola quasi per niente.");
            if (col.Vede(q) && Ui::Numero("o_fattr", q, "Attrito", F.attrito, 0, 1.5f, 0.05f, "%.2f")) cambiato = true;
            q = col.Riga(28);
            Ui::Aiuto("Quanto rimbalza: 0 per niente (sacco di sabbia), 0.9 come una palla di gomma.");
            if (col.Vede(q) && Ui::Numero("o_felas", q, "Elasticita'", F.elasticita, 0, 0.98f, 0.05f, "%.2f")) cambiato = true;
            if (F.forma == 1) {
                q = col.Riga(28);
                Ui::Aiuto("Quanto in fretta una palla smette di rotolare: 0 rotola per sempre, 1 si ferma presto.");
                if (col.Vede(q) && Ui::Numero("o_frot", q, "Frena il rotolamento", F.rotolamento, 0, 5, 0.05f, "%.2f")) cambiato = true;
            }
            Ui::Aiuto("Acceso: si inclina, si ribalta e rotola. Spento: resta sempre dritto (come una cassa su ruote).");
            Leva("Si inclina e si ribalta", F.ruota);
            q = col.Riga(28);
            Ui::Aiuto("Si rompe in pezzi se urta piu' forte di cosi' (velocita' in pixel al secondo). 0 = non si rompe mai. Vetro 160, terracotta 230, mattone 420.");
            if (col.Vede(q) && Ui::Numero("o_fres", q, "Si rompe oltre (0 = mai)", F.resistenza, 0, 2000, 10, "%.0f")) cambiato = true;
            if (F.resistenza > 0) {
                q = col.Riga(28);
                if (col.Vede(q) && Ui::NumeroIntero("o_fpezzi", q, "Pezzi quando si rompe", F.frammenti, 0, 40)) cambiato = true;
            }
            q = col.Riga(28);
            Ui::Aiuto("Cuori tolti a chi viene travolto o schiacciato quando l'oggetto arriva veloce (0 = innocuo). Vale per l'eroe e per i nemici.");
            if (col.Vede(q) && Ui::NumeroIntero("o_fdanno", q, "Danno se arriva veloce", F.danno, 0, 10)) cambiato = true;
            int ku = F.suonoUrto.empty() ? 0 : Indice(effetti, F.suonoUrto);
            q = col.Riga(28);
            Ui::Aiuto("Il suono quando urta forte o si rompe. \"(nessuno)\" usa i suoni del motore (tonfo, colpo, rottura).");
            if (col.Vede(q) && Ui::Scelta(q, "Suono dell'urto", ku, effetti)) {
                F.suonoUrto = ku == 0 ? "" : effetti[ku];
                cambiato = true;
                if (auto* e = progetto.TrovaEffetto(F.suonoUrto)) gAudio.SuonaEffetto(*e);
            }
            q = col.Riga(34);
            Ui::Aiuto("Un piccolo laboratorio al posto del disegno: pila, piramide, scivolo e crollo con questo oggetto. Si lancia con il mouse.");
            if (col.Vede(q) && Ui::Pulsante(q, bancoFisica ? "Torna al disegno" : "Banco di prova della fisica", true)) bancoFisica = !bancoFisica;
            q = col.Riga(40);
            if (col.Vede(q)) Ui::TestoACapo("Nella Logica: eventi \"urta forte\" e \"si rompe\", azioni lancia, onda d'urto, gravita' e rompi.",
                                            q.x, q.y, q.width, Ui::TestoSpento(), (int)(12 * s));
        }
    }
    col.Sezione("SUONO");
    int k = o.suono.empty() ? 0 : Indice(effetti, o.suono);
    q = col.Riga(28);
    if (col.Vede(q) && Ui::Scelta(q, "Suono", k, effetti)) {
        o.suono = k == 0 ? "" : effetti[k];
        cambiato = true;
        if (auto* e = progetto.TrovaEffetto(o.suono)) gAudio.SuonaEffetto(*e);
    }
    if (o.funzione == FunzioneOggetto::Raccogli) {
        q = col.Riga(18);
        if (col.Vede(q)) Ui::Testo("Variabile da aumentare (es. monete):", q.x, q.y, Ui::TestoSpento(), Ui::TP());
        q = col.Riga(28);
        if (col.Vede(q) && Ui::Campo("o_var", q, o.variabile, 30)) cambiato = true;
    }
    if (PannelloLuce(col, o.luce, "o", false, tempo)) cambiato = true;
    Ui::FineRitaglio();
    scorriProprieta = std::min(scorriProprieta, std::max(0.0f, col.Altezza() - area.height));
    if (cambiato) {
        ProgettoGioco vecchio = progetto;
        for (auto& x : vecchio.oggetti) if (x.nome == o.nome) x = prima;
        annulla.push_back(vecchio);
        if (annulla.size() > 30) annulla.erase(annulla.begin());
        ripeti.clear();
        modificato = true;
    }
}

// --- Scenari e caselle --------------------------------------------------------------------------------

void Officina::Scenari(Rectangle r, float dt) {
    float s = Ui::S();
    // Schede: scenari / caselle.
    Rectangle schede = { r.x, r.y, r.width, 40 * s };
    DrawRectangleRec(schede, Hex(0x0f1230));
    const char* nomiSchede[] = { "Scenari (sfondi)", "Caselle (blocchi del terreno)" };
    for (int i = 0; i < 2; i++)
        if (Ui::Pulsante({ r.x + 10 * s + i * 250 * s, r.y + 5 * s, 240 * s, 30 * s }, nomiSchede[i], schedaScenari == i)) { schedaScenari = i; scorriLista = 0; }
    r.y += schede.height; r.height -= schede.height;
    Rectangle sx = { r.x, r.y, 250 * s, r.height };
    Rectangle dx = { r.x + r.width - 340 * s, r.y, 340 * s, r.height };
    Rectangle centro = { sx.x + sx.width, r.y, r.width - sx.width - dx.width, r.height };

    if (schedaScenari == 1) {
        // Caselle: i cinque tipi; ognuno puo' avere il suo disegno (animazioni "superficie" e "interno").
        std::vector<std::string> nomi;
        for (int i = 0; i < 5; i++) {
            const CasellaDef* c = progetto.Casella(CARATTERI_CASELLE[i]);
            nomi.push_back(std::string("'") + CARATTERI_CASELLE[i] + "'  " + NOMI_CASELLE[i] + "\n" + (c ? "disegnata" : "disegno del motore"));
        }
        Elenco(sx, "CASELLE", nomi, selCasella, [&](int i, Rectangle q) {
            const CasellaDef* c = progetto.Casella(CARATTERI_CASELLE[i]);
            if (c) c->disegno.DisegnaIn(q, 0, tempo);
            else { Ui::TestoCentrato(std::string(1, CARATTERI_CASELLE[i]), q, Ui::TestoSpento(), Ui::T()); }
        }, false);
        char car = CARATTERI_CASELLE[std::min(selCasella, 4)];
        CasellaDef* c = nullptr;
        for (auto& x : progetto.caselle) if (x.carattere == car) c = &x;
        DrawRectangleRec(dx, Ui::Pannello());
        Rectangle area = { dx.x + 12 * s, dx.y + 10 * s, dx.width - 24 * s, dx.height - 20 * s };
        Colonna col(area, s, 0);
        col.Sezione("CASELLA '" + std::string(1, car) + "'");
        Rectangle q = col.Riga(80);
        Ui::TestoACapo("Ogni casella e' un quadrato di 16 pixel del mondo. Due animazioni: \"superficie\" (con il vuoto sopra, es. l'erba) "
                       "e \"interno\" (sotto un'altra casella uguale). Con piu' fotogrammi la casella e' animata (acqua, lava...).",
                       q.x, q.y, q.width, Ui::TestoSpento(), (int)(13 * s));
        if (!c) {
            q = col.Riga(36);
            if (Ui::Pulsante(q, "Disegna questa casella", true)) AzioneSezione("c:nuova");
            Ui::TestoACapo("Ora si usa il disegno del motore. Puoi anche chiedere all'IA: \"disegna le caselle di terra come mattoni di un castello\".",
                           centro.x + 40 * s, centro.y + 60 * s, centro.width - 80 * s, Ui::TestoSpento(), Ui::T());
            return;
        }
        q = col.Riga(30);
        std::string nome = c->nome;
        if (Ui::Campo("c_nome", q, nome, 40)) { Ricorda(); c->nome = nome; }
        q = col.Riga(36);
        if (Ui::Pulsante(q, "Torna al disegno del motore")) { AzioneSezione("c:elimina"); return; }
        // Anteprima: un pezzo di terreno fatto con questa casella.
        col.Sezione("ANTEPRIMA");
        q = col.Riga(150);
        DrawRectangleRec(q, Hex(0x6aa8e8));
        float lato = std::floor(q.width / 6);
        for (int y = 0; y < 3; y++)
            for (int x = 0; x < 6; x++) {
                if (y == 0 && (x == 0 || x == 5)) continue;
                int an = y == 0 || (y == 1 && (x == 0 || x == 5)) ? 0 : 1;
                an = std::min(an, (int)c->disegno.animazioni.size() - 1);
                c->disegno.DisegnaIn({ q.x + x * lato, q.y + q.height - (3 - y) * lato, lato, lato }, an, tempo);
            }
        editorDisegno.Apri(&c->disegno, std::string("c:") + car);
        if (editorDisegno.Frame(centro, dt)) { modificato = true; editorMondo.AggiornaVista(); }
        return;
    }

    // Scenari.
    std::vector<std::string> nomi;
    for (auto& sc : progetto.scenari) {
        int usato = 0;
        for (auto& m : progetto.mondo.mappe) usato += m.scenarioLibreria == sc.nome;
        nomi.push_back(sc.nome + "\n" + (usato ? TextFormat("usato in %d mappe", usato) : "non usato"));
    }
    int az = Elenco(sx, "SCENARI DEL GIOCO", nomi, selScenario, [&](int i, Rectangle q) {
        const Scenario& sc = progetto.scenari[i];
        Color a = sc.cieloPersonale ? sc.cieloAlto : Hex(0x3f8ff0), b = sc.cieloPersonale ? sc.cieloBasso : Hex(0xb9e3ff);
        DrawRectangleGradientV((int)q.x, (int)q.y, (int)q.width, (int)q.height, a, b);
        if (!sc.strati.empty()) DrawTriangle({ q.x, q.y + q.height }, { q.x + q.width, q.y + q.height }, { q.x + q.width * 0.5f, q.y + q.height * 0.35f }, sc.strati[0].colore);
    });
    if (az == 1) AzioneSezione("s:nuovo");
    if (az == 2) AzioneSezione("s:duplica");
    if (az == 3) AzioneSezione("s:elimina");
    if (progetto.scenari.empty()) {
        Ui::TestoACapo("Nessuno scenario: premi \"+ Nuovo\" o chiedi all'IA \"crea uno scenario di montagne innevate al tramonto\".",
                       centro.x + 40 * s, centro.y + 60 * s, centro.width - 80 * s, Ui::TestoSpento(), Ui::T());
        return;
    }
    selScenario = std::min(selScenario, (int)progetto.scenari.size() - 1);
    Scenario& sc = progetto.scenari[selScenario];

    // Anteprima grande, con un terreno d'esempio e la pioggia/neve.
    anteprimaScenario.tema = sc.tema;
    anteprimaScenario.ora = sc.ora;
    anteprimaScenario.generato = sc.sfondoGenerato;
    anteprimaScenario.cieloPersonale = sc.cieloPersonale;
    anteprimaScenario.cieloAlto = sc.cieloAlto;
    anteprimaScenario.cieloBasso = sc.cieloBasso;
    anteprimaScenario.strati = sc.strati;
    anteprimaScenario.Aggiorna(dt);
    oraAnteprima = sc.cicloGiorno ? std::fmod(oraAnteprima + dt * 0.02f, 1.0f) : 0;
    anteprimaScenario.ora = std::fmod(sc.ora + oraAnteprima, 1.0f);
    camScenario += dt * 40;
    float pw = centro.width - 30 * s, ph = pw * VH / VW;
    if (ph > centro.height * 0.62f) { ph = centro.height * 0.62f; pw = ph * VW / VH; }
    Rectangle prev = { centro.x + (centro.width - pw) / 2, centro.y + 14 * s, pw, ph };
    if (terrenoScenario.Larghezza() == 0) {
        Mappa m;
        m.Nuova(120, 17, Vista::Laterale);
        for (int x = 0; x < 120; x++) if ((x / 9) % 4 == 2) for (int y = 9; y < 10; y++) m.ImpostaCasella(x, y, '-');
        std::string e;
        terrenoScenario.DaMappa(m, e);
    }
    terrenoScenario.caselleLibreria.clear();
    terrenoScenario.caselleLibreria = progetto.CaselleScenario(sc.nome);
    terrenoScenario.terreno = sc.terreno; anteprimaScenario.ColleghiArredi(progetto); anteprimaScenario.larga = 120.0f * TILE;
    float salva = gScalaHD;
    gScalaHD = pw / VW;
    Ui::Ritaglia((int)prev.x, (int)prev.y, (int)prev.width, (int)prev.height);
    BeginMode2D(CameraHD({ prev.x / gScalaHD, prev.y / gScalaHD }, { 0, 0 }, 1));
    anteprimaScenario.Disegna(camScenario, 0);
    float cx = std::fmod(camScenario, 120.0f * TILE - VW);
    terrenoScenario.Disegna(cx, 17 * TILE - VH, tempo, anteprimaScenario.Notte() * 0.6f);
    anteprimaScenario.DisegnaPrimoPiano(camScenario, 0);
    if (sc.pioggia > 0) {
        for (int i = 0; i < 160; i++) {
            float x = std::fmod(Hash1(i) * VW + tempo * (sc.pioggia == 1 ? 60 : 12) + 1000, (float)VW);
            float y = std::fmod(Hash1(i + 500) * VH + tempo * (sc.pioggia == 1 ? 300 : 30) * (0.7f + Hash1(i + 9) * 0.6f), (float)VH);
            if (sc.pioggia == 1) DrawLineEx({ x, y }, { x - 1.5f, y + 6 }, 0.6f, Hex(0xb8d0ff, 150));
            else DrawCircleV({ x, y }, 0.8f + Hash1(i + 3), Hex(0xffffff, 220));
        }
    }
    EndMode2D();
    Ui::FineRitaglio();
    gScalaHD = salva;
    DrawRectangleLinesEx(prev, 1, Ui::Bordo());
    float y = prev.y + prev.height + 12 * s;
    std::string usate;
    for (auto& m : progetto.mondo.mappe) if (m.scenarioLibreria == sc.nome) usate += (usate.empty() ? "" : ", ") + m.nome;
    if (Ui::Pulsante({ prev.x + prev.width - 260 * s, y - 4 * s, 260 * s, 30 * s }, "Usa nella mappa aperta", true)) AzioneSezione("s:usa");
    float hU = Ui::TestoACapo(usate.empty() ? "Non e' usato da nessuna mappa." : "Usato nelle mappe: " + usate, prev.x, y, prev.width - 272 * s, Ui::TestoSpento(), Ui::TP());
    y += std::max(34 * s, hU + 10 * s);
    Ui::TestoACapo("Trascina qui un'immagine PNG o JPG: diventa uno strato dello scenario. Gli strati si muovono a velocita' diverse (parallasse) "
                   "mentre la telecamera scorre.", prev.x, y, prev.width, Ui::TestoSpento(), (int)(13 * s));

    // Proprieta'.
    DrawRectangleRec(dx, Ui::Pannello());
    DrawLineEx({ dx.x, dx.y }, { dx.x, dx.y + dx.height }, 1, Ui::Bordo());
    Rectangle area = { dx.x + 12 * s, dx.y + 10 * s, dx.width - 24 * s, dx.height - 20 * s };
    if (Ui::MouseSu(area)) scorriProprieta = std::max(0.0f, scorriProprieta - GetMouseWheelMove() * 50 * s);
    Scenario prima = sc;
    bool cambiato = false;
    Colonna col(area, s, scorriProprieta);
    Ui::Ritaglia((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    col.Sezione("SCENARIO");
    Rectangle q = col.Riga(30);
    std::string nome = sc.nome;
    if (col.Vede(q) && Ui::Campo("s_nome", q, nome, 40) && !nome.empty() && nome != sc.nome && !progetto.TrovaScenario(nome)) {
        Ricorda(); RinominaOvunque(progetto, sc.nome, nome); sc.nome = nome; MondoCambiato(); prima = sc;
    }
    std::vector<std::string> temi;
    for (auto& t : Sfondo::Temi()) temi.push_back(t.nome);
    q = col.Riga(28);
    if (col.Vede(q) && Ui::Scelta(q, "Tema", sc.tema, temi)) cambiato = true;
    q = col.Riga(28);
    if (col.Vede(q) && Ui::Numero("s_ora", q, "Ora del giorno", sc.ora, 0, 1, 0.05f, "%.2f")) cambiato = true;
    auto Leva = [&](const char* et, bool& v) { Rectangle rr = col.Riga(28); if (col.Vede(rr) && Ui::Interruttore(rr, et, v)) cambiato = true; };
    Leva("Ciclo giorno e notte", sc.cicloGiorno);
    Leva("Paesaggio generato", sc.sfondoGenerato);
    Leva("Cielo personalizzato", sc.cieloPersonale);
    if (sc.cieloPersonale) {
        q = col.Riga(28); if (col.Vede(q) && Ui::Colore("s_ca", q, "Cielo in alto", sc.cieloAlto)) cambiato = true;
        q = col.Riga(28); if (col.Vede(q) && Ui::Colore("s_cb", q, "Cielo in basso", sc.cieloBasso)) cambiato = true;
    }
    q = col.Riga(28);
    if (col.Vede(q) && Ui::Scelta(q, "Meteo", sc.pioggia, { "Sereno", "Pioggia", "Neve", "Lucciole", "Braci", "Polvere", "Bolle", "Foglie", "Polline", "Coriandoli", "Magia" })) cambiato = true;
    q = col.Riga(28); if (col.Vede(q) && Ui::Numero("s_buio", q, "Buio (0-1)", sc.buio, 0, 1, 0.05f, "%.2f")) cambiato = true;
    Leva("Sott'acqua (si nuota)", sc.acqua);
    {   // terreno in 3D
        static const std::vector<std::string> robe = [] { std::vector<std::string> v{ "Caselle disegnate" }; for (int i = 0; i < amb::ROBE; i++) v.push_back(amb::NomeRoba(i)); return v; }();
        auto Roba = [&](const char* et, int& r) { int k = r + 1; Rectangle rr = col.Riga(28); if (col.Vede(rr) && Ui::Scelta(rr, et, k, robe)) { r = k - 1; cambiato = true; } };
        Roba("Terreno (#)", sc.terreno.suolo); Roba("Blocchi (=)", sc.terreno.blocchi); Roba("Piattaforme (-)", sc.terreno.piattaforme);
        if (sc.terreno.Acceso()) {
            q = col.Riga(28); if (col.Vede(q) && Ui::Colore("s_ts", q, "Tinta terreno", sc.terreno.tSuolo)) cambiato = true;
            q = col.Riga(28); if (col.Vede(q) && Ui::Colore("s_tb", q, "Tinta blocchi", sc.terreno.tBlocchi)) cambiato = true;
            q = col.Riga(28); if (col.Vede(q) && Ui::Numero("s_tf", q, "Forza della tinta", sc.terreno.forza, 0, 1, 0.05f, "%.2f")) cambiato = true;
            q = col.Riga(28); if (col.Vede(q) && Ui::Scelta(q, "Copertura", sc.terreno.manto, { "Della materia", "Erba", "Sabbia", "Neve", "Senza erba" })) cambiato = true;
        }
    }
    col.Sezione("STRATI");
    for (int i = 0; i < (int)sc.strati.size(); i++) {
        q = col.Riga(28);
        if (!col.Vede(q)) continue;
        const StratoSfondo& st = sc.strati[i];
        DrawRectangleRec({ q.x, q.y + 4 * s, 20 * s, q.height - 8 * s }, st.colore);
        if (Ui::Pulsante({ q.x + 26 * s, q.y, q.width - 26 * s, q.height }, (st.nome.empty() ? st.tipo : st.nome) + "  (" + st.tipo + (st.primoPiano ? ", davanti" : "") + ")", i == stratoScelto))
            stratoScelto = i;
    }
    q = col.Riga(28);
    if (col.Vede(q)) {
        float w4 = (q.width - 18 * s) / 4;
        if (Ui::Pulsante({ q.x, q.y, w4, q.height }, "+ Strato")) AzioneSezione("s:strato");
        bool ok = stratoScelto >= 0 && stratoScelto < (int)sc.strati.size();
        if (Ui::Pulsante({ q.x + w4 + 6 * s, q.y, w4, q.height }, "Su", false, ok && stratoScelto > 0)) { Ricorda(); std::swap(sc.strati[stratoScelto], sc.strati[stratoScelto - 1]); stratoScelto--; }
        if (Ui::Pulsante({ q.x + 2 * (w4 + 6 * s), q.y, w4, q.height }, "Giu'", false, ok && stratoScelto + 1 < (int)sc.strati.size())) { Ricorda(); std::swap(sc.strati[stratoScelto], sc.strati[stratoScelto + 1]); stratoScelto++; }
        if (Ui::Pulsante({ q.x + 3 * (w4 + 6 * s), q.y, w4, q.height }, "Togli", false, ok)) { Ricorda(); sc.strati.erase(sc.strati.begin() + stratoScelto); stratoScelto = std::max(0, stratoScelto - 1); }
    }
    if (stratoScelto >= 0 && stratoScelto < (int)sc.strati.size()) {
        StratoSfondo& st = sc.strati[stratoScelto];
        col.Sezione("STRATO SCELTO");
        q = col.Riga(28); if (col.Vede(q) && Ui::Campo("st_nome", q, st.nome, 30)) cambiato = true;
        static const std::vector<std::string> tipi = { "montagne", "colline", "foresta", "nuvole", "stelle", "fascia", "immagine", "paesaggio", "arredi" };
        int t = Indice(tipi, st.tipo);
        q = col.Riga(28); if (col.Vede(q) && Ui::Scelta(q, "Tipo", t, tipi)) { st.tipo = tipi[t]; cambiato = true; }
        q = col.Riga(28); if (col.Vede(q) && Ui::Colore("st_col", q, "Colore", st.colore)) cambiato = true;
        auto Num = [&](const char* id, const char* et, float& v, float lo, float hi, float passo, const char* f) {
            Rectangle rr = col.Riga(28); if (col.Vede(rr) && Ui::Numero(id, rr, et, v, lo, hi, passo, f)) cambiato = true;
        };
        if (st.tipo == "paesaggio") { int lu = LuogoPaesaggio(st.immagine); q = col.Riga(28); if (col.Vede(q) && Ui::Scelta(q, "Paesaggio", lu, NomiPaesaggi())) { st.immagine = NomiPaesaggi()[lu]; cambiato = true; } }
        if (st.tipo == "arredi") { q = col.Riga(28); if (col.Vede(q) && Ui::Campo("st_arr", q, st.immagine, 200)) cambiato = true; Num("st_scala", "Scala", st.scala, 0.1f, 8, 0.1f, "%.1f"); }
        Num("st_px", "Parallasse X", st.parallasseX, 0, 1, 0.05f, "%.2f");
        Num("st_py", "Parallasse Y", st.parallasseY, 0, 1, 0.05f, "%.2f");
        Num("st_alt", "Altezza", st.altezza, 0, 1, 0.05f, "%.2f");
        Num("st_amp", "Ampiezza", st.ampiezza, 0, 200, 5, "%.0f");
        Num("st_seme", "Forma (seme)", st.seme, 0, 99, 1, "%.0f");
        Num("st_vento", "Vento", st.vento, -100, 100, 5, "%.0f");
        if (st.tipo == "immagine") {
            q = col.Riga(28); if (col.Vede(q) && Ui::Campo("st_img", q, st.immagine, 60)) cambiato = true;
            Num("st_scala", "Scala", st.scala, 0.1f, 8, 0.1f, "%.1f");
            Leva("Ripetuta", st.ripeti);
        }
        Leva("In primo piano", st.primoPiano);
    }
    Ui::FineRitaglio();
    scorriProprieta = std::min(scorriProprieta, std::max(0.0f, col.Altezza() - area.height));
    if (cambiato) {
        ProgettoGioco vecchio = progetto;
        vecchio.scenari[selScenario] = prima;
        annulla.push_back(vecchio);
        if (annulla.size() > 30) annulla.erase(annulla.begin());
        ripeti.clear();
        modificato = true;
    }
}
