// Sezione "Gioco arcade" dell'officina: l'editor dei nuovi tipi di gioco (Stellaria, Sciame di Orione,
// Polvere da Sparo, Querciaverde, Agente Lince, Gocciolo). Ogni gioco descrive le sue parti modificabili con uno schema
// (categorie, elenchi ed i loro campi); qui diventano elenchi, numeri, colori, scelte, brani ed effetti.
// A destra un'anteprima dal vivo del livello scelto; F5 prova il gioco da quel livello.
#include "officina.h"
#include "sistema.h"
#include "immagini.h"
#include <fstream>
#include <sstream>
static std::string LeggiTesto(const std::string& f) {
    std::ifstream in(f, std::ios::binary);
    if (!in) return "";
    std::stringstream ss; ss << in.rdbuf(); return ss.str();
}
#include "arcade.h"
#include "audio.h"
#include "ui.h"
#include <algorithm>
#include <cmath>

using nlohmann::json;

namespace {
// Il nome mostrato di un elemento di un elenco: il suo "nome", oppure "Ondata 3 - Nebulosa Rosa".
std::string NomeElemento(const json& schema, const json& dati, const json& cat, int i) {
    const json& lista = dati[cat["chiave"].get<std::string>()];
    const json& e = lista[i];
    if (e.contains("nome") && e["nome"].is_string() && !e["nome"].get<std::string>().empty()) return e["nome"].get<std::string>();
    std::string n = cat.value("elemento", std::string("Elemento")) + " " + std::to_string(i + 1);
    // il primo campo che rimanda a un altro elenco (es. il cielo dell'ondata) completa il nome
    for (auto& c : cat["campi"]) {
        if (c.value("tipo", "") != "rif") continue;
        std::string da = c.value("da", "");
        int k = e.value(c["chiave"].get<std::string>(), -1);
        if (dati.contains(da) && dati[da].is_array() && k >= 0 && k < (int)dati[da].size()) {
            const json& t = dati[da][k];
            if (t.contains("nome") && t["nome"].is_string()) n += " - " + t["nome"].get<std::string>();
        }
        break;
    }
    (void)schema;
    return n;
}
}

bool Officina::SezioneVisibile(int i) const {
    Sezione s = (Sezione)i;
    if (progetto.EArcade()) return s == Sezione::Home || s == Sezione::Arcade || s == Sezione::Audio || s == Sezione::Comandi ||
                                   s == Sezione::Personaggi || s == Sezione::Oggetti || s == Sezione::Animazioni || s == Sezione::Scenari || s == Sezione::Migliora;
    return true;   // la scheda Gioco arcade c'e' sempre: da li' si aprono i sei giochi arcade
}

void Officina::SincronizzaArcade() {
    if (!progetto.EArcade()) return;
    if (tipoSchemaArcade != progetto.arcade) {
        auto g = arcade::Crea(progetto.arcade);
        schemaArcade = g ? g->Schema() : json::array();
        predefinitiArcade = g ? g->Predefiniti() : json::object();
        tipoSchemaArcade = progetto.arcade;
        catArcade = selArcade = 0;
    }
    if (datiArcadeTesto != progetto.arcadeDati || datiArcade.is_null()) {
        json d = json::parse(progetto.arcadeDati.empty() ? std::string("{}") : progetto.arcadeDati, nullptr, false);
        datiArcade = arcade::Unisci(predefinitiArcade, d.is_object() ? d : json::object());
        datiArcadeTesto = progetto.arcadeDati;
    }
}

void Officina::ArcadeCambiato() {
    Ricorda();
    progetto.arcadeDati = datiArcade.dump();
    datiArcadeTesto = progetto.arcadeDati;
    modificato = true;
}

// --- La sezione -------------------------------------------------------------------------------------

void Officina::Arcade(Rectangle r, float dt) {
    float s = Ui::S();
    if (!progetto.EArcade() || sceltaArcade) { SceltaArcade(r); return; }
    SincronizzaArcade();
    if (!schemaArcade.is_array() || schemaArcade.empty()) return;
    catArcade = std::max(0, std::min(catArcade, (int)schemaArcade.size() - 1));
    const json cat = schemaArcade[catArcade];
    const std::string chiave = cat["chiave"];
    bool lista = cat.value("lista", false);

    // --- colonna delle categorie ---
    Rectangle rc = { r.x, r.y, 210 * s, r.height };
    DrawRectangleRec(rc, Hex(0x0b0e26));
    Ui::Testo(arcade::TitoloDi(progetto.arcade), rc.x + 12 * s, rc.y + 12 * s, Ui::Accento(), Ui::TP());
    float y = rc.y + 44 * s;
    for (int i = 0; i < (int)schemaArcade.size(); i++) {
        const json& c = schemaArcade[i];
        std::string t = c["nome"];
        if (c.value("lista", false)) {
            std::string k = c["chiave"];
            if (datiArcade.contains(k) && datiArcade[k].is_array()) t += "  (" + std::to_string(datiArcade[k].size()) + ")";
        }
        if (Ui::Pulsante({ rc.x + 8 * s, y, rc.width - 16 * s, 40 * s }, t, i == catArcade) && i != catArcade) {
            catArcade = i; selArcade = 0; scorriCampiArcade = 0; scorriLista = 0;
        }
        y += 46 * s;
    }
    float hGuida = Ui::TestoACapo("Le modifiche si vedono subito nell'anteprima. F5 prova il gioco dal livello scelto; Crea .exe fa il gioco completo.",
                   rc.x + 12 * s, y + 10 * s, rc.width - 24 * s, Ui::TestoSpento(), Ui::TP());
    if (Ui::Pulsante({ rc.x + 8 * s, y + 20 * s + hGuida, rc.width - 16 * s, 36 * s }, "Come si usa?", true)) guidaArcade = true;
    if (Ui::Pulsante({ rc.x + 8 * s, y + 62 * s + hGuida, rc.width - 16 * s, 36 * s }, "Altri giochi arcade")) sceltaArcade = true;

    // --- elenco degli elementi ---
    float x0 = rc.x + rc.width;
    json* elem = &datiArcade[chiave];
    if (lista) {
        if (!datiArcade[chiave].is_array()) datiArcade[chiave] = json::array();
        json& arr = datiArcade[chiave];
        std::vector<std::string> nomi;
        for (int i = 0; i < (int)arr.size(); i++) nomi.push_back(NomeElemento(schemaArcade, datiArcade, cat, i));
        Rectangle rl = { x0, r.y, 270 * s, r.height };
        int mn = cat.value("min", 0), mx = cat.value("max", 999);
        bool modificabile = mn != mx;
        int az = Elenco(rl, cat["nome"].get<std::string>(), nomi, selArcade, [&](int i, Rectangle ic) {
            const json& e = arr[i];
            Color c = Hex(0x6a7aff);
            for (const char* k : { "chiaro", "alto", "colore", "luce" }) if (e.contains(k)) { c = arcade::ColoreDi(e, k, c); break; }
            DrawRectangleRec(ic, ConAlfa(c, 0.85f));
            Ui::TestoCentrato(std::to_string(i + 1), ic, Hex(0x101428), Ui::T());
        }, modificabile);
        if (az == 1 && (int)arr.size() < mx) {
            json nuovo = arr.empty() ? json::object() : arr[std::min(selArcade, (int)arr.size() - 1)];
            if (nuovo.contains("nome")) nuovo["nome"] = nuovo["nome"].get<std::string>() + " nuovo";
            arr.insert(arr.begin() + std::min((int)arr.size(), selArcade + 1), nuovo);
            selArcade++;
            ArcadeCambiato();
            Avvisa(cat.value("elemento", std::string("Elemento")) + " aggiunto dopo quello scelto: cambialo come vuoi");
        } else if (az == 2 && !arr.empty() && (int)arr.size() < mx) {
            arr.insert(arr.begin() + selArcade + 1, arr[selArcade]);
            selArcade++;
            ArcadeCambiato();
        } else if (az == 3 && (int)arr.size() > mn) {
            arr.erase(arr.begin() + selArcade);
            selArcade = std::max(0, selArcade - 1);
            ArcadeCambiato();
        } else if ((az == 1 || az == 2) && (int)arr.size() >= mx) Avvisa("Al massimo " + std::to_string(mx));
        else if (az == 3) Avvisa("Ne servono almeno " + std::to_string(mn));
        if (arr.empty()) return;
        selArcade = std::max(0, std::min(selArcade, (int)arr.size() - 1));
        elem = &arr[selArcade];
        x0 += rl.width;
    }

    // --- campi dell'elemento ---
    Rectangle rp = { x0, r.y, r.x + r.width - x0, r.height };
    float pad = 18 * s;
    std::string titolo = lista ? NomeElemento(schemaArcade, datiArcade, cat, selArcade) : cat["nome"].get<std::string>();
    Titolo({ rp.x + pad, rp.y + 12 * s, 0, 0 }, titolo);
    float hAiuto = Ui::TestoACapo(cat.value("aiuto", std::string("")), rp.x + pad, rp.y + 46 * s, rp.width - 2 * pad, Ui::TestoSpento(), Ui::TP());
    float top = rp.y + 54 * s + hAiuto;

    // anteprima dal vivo a destra (se c'e' spazio)
    bool conAnteprima = rp.width > 760 * s;
    float wa = conAnteprima ? std::min(rp.width * 0.46f, 640 * s) : 0;
    Rectangle ra = { rp.x + rp.width - wa - pad, top, wa, wa * 9 / 16 };
    Rectangle rf = { rp.x + pad, top, rp.width - 2 * pad - (conAnteprima ? wa + pad : 0), rp.y + rp.height - top - 10 * s };

    // campi (scorrono)
    const json& campi = cat["campi"];
    float hc = 36 * s, gap = 8 * s;
    float totale = campi.size() * (hc + gap);
    auto DueRighe = [](const json& c) { std::string t = c.value("tipo", ""); return t == "brano" || t == "grafica" || t == "sfondo"; };
    for (auto& c : campi) if (DueRighe(c)) totale += hc + gap;   // riga in piu' per Ascolta e Carica
    if (Ui::MouseSu(rf)) scorriCampiArcade -= GetMouseWheelMove() * 60 * s;
    scorriCampiArcade = Limita(scorriCampiArcade, 0, std::max(0.0f, totale - rf.height));
    Ui::Ritaglia((int)rf.x, (int)rf.y, (int)rf.width, (int)rf.height);
    float yy = rf.y - scorriCampiArcade;
    bool cambiato = false;
    std::string idBase = chiave + ":" + std::to_string(selArcade) + ":";
    for (auto& c : campi) {
        Rectangle f = { rf.x, yy, rf.width, hc };
        yy += hc + gap;
        if (DueRighe(c)) yy += hc + gap;
        if (f.y + f.height < rf.y || f.y > rf.y + rf.height) continue;
        std::string k = c["chiave"], nome = c.value("nome", k), tipo = c.value("tipo", "numero");
        json& v = (*elem)[k];
        std::string id = idBase + k;
        float etW = std::min(f.width * 0.45f, 300 * s);
        if (tipo == "numero") {
            float x = v.is_number() ? v.get<float>() : (float)c.value("min", 0.0);
            float passo = (float)c.value("passo", 1.0);
            if (Ui::Numero(id, f, nome, x, (float)c.value("min", 0.0), (float)c.value("max", 100.0), passo, c.value("formato", std::string("%.0f")).c_str())) {
                if (passo >= 1 && std::fabs(passo - std::round(passo)) < 1e-6f) v = (int)std::lround(x); else v = std::round(x * 1000) / 1000;
                cambiato = true;
            }
        } else if (tipo == "testo") {
            Ui::Testo(nome, f.x, f.y + (hc - Ui::TP()) / 2, Ui::TestoChiaro(), Ui::TP());
            std::string t = v.is_string() ? v.get<std::string>() : "";
            if (Ui::Campo(id, { f.x + etW, f.y, f.width - etW, hc }, t, 80)) { v = t; cambiato = true; }
        } else if (tipo == "colore") {
            Color col = arcade::ColoreDi(*elem, k.c_str(), GRAY);
            if (Ui::Colore(id, f, nome, col)) { v = arcade::Esa(col); cambiato = true; }
        } else if (tipo == "vero") {
            bool b = v.is_boolean() ? v.get<bool>() : false;
            if (Ui::Interruttore(f, nome, b)) { v = b; cambiato = true; }
        } else if (tipo == "scelta") {
            std::vector<std::string> voci;
            for (auto& x : c["voci"]) voci.push_back(x);
            int i = v.is_number() ? v.get<int>() : 0;
            i = std::max(0, std::min(i, (int)voci.size() - 1));
            if (Ui::Scelta(f, nome, i, voci)) { v = i; cambiato = true; }
        } else if (tipo == "rif") {
            std::string da = c.value("da", "");
            bool vuoto = c.contains("vuoto");
            std::vector<std::string> voci;
            if (vuoto) voci.push_back(c["vuoto"]);
            const json* cd = nullptr;
            for (auto& cc : schemaArcade) if (cc["chiave"] == da) cd = &cc;
            if (cd && datiArcade[da].is_array()) for (int i = 0; i < (int)datiArcade[da].size(); i++) voci.push_back(NomeElemento(schemaArcade, datiArcade, *cd, i));
            int i = (v.is_number() ? v.get<int>() : 0) + (vuoto ? 1 : 0);
            i = std::max(0, std::min(i, (int)voci.size() - 1));
            if (!voci.empty() && Ui::Scelta(f, nome, i, voci)) { v = i - (vuoto ? 1 : 0); cambiato = true; }
        } else if (tipo == "brano" || tipo == "effetto") {
            std::vector<std::string> voci = { tipo == "brano" ? "(nessuna)" : "(predefinito)" };
            if (tipo == "brano") for (auto& b : progetto.brani) voci.push_back(b.nome);
            else for (auto& e : progetto.effetti) voci.push_back(e.nome);
            std::string attuale = v.is_string() ? v.get<std::string>() : "";
            int i = 0;
            for (int q = 1; q < (int)voci.size(); q++) if (voci[q] == attuale) i = q;
            Rectangle fs = f;
            if (tipo == "effetto") fs.width -= 90 * s;
            if (Ui::Scelta(fs, nome, i, voci)) { v = i == 0 ? std::string("") : voci[i]; cambiato = true; }
            if (tipo == "brano") {
                // Ascolta il brano scelto; "Carica..." prende un MP3/WAV/OGG/MIDI dal computer e lo mette qui.
                const Brano* bs = i > 0 ? progetto.TrovaBrano(voci[i]) : nullptr;
                bool suona = bs && suonaBrano && branoArcadeInAscolto == bs->nome;
                Ui::Aiuto("Ascolta la musica scelta (premi ancora per fermarla).");
                float le2 = f.width * 0.45f, bw2 = (f.width - le2 - 8 * s) / 2;
                Rectangle b1 = { f.x + le2, f.y + hc + gap, bw2, hc }, b2 = { f.x + le2 + bw2 + 8 * s, f.y + hc + gap, bw2, hc };
                if (Ui::Pulsante(b1, suona ? "Ferma" : "Ascolta", suona, bs != nullptr)) {
                    if (suona) { gAudio.FermaBranoPersonale(); suonaBrano = false; branoArcadeInAscolto.clear(); }
                    else if (bs) { gAudio.SuonaBrano(*bs); suonaBrano = true; branoArcadeInAscolto = bs->nome; }
                }
                Ui::Aiuto("Carica una musica tua (MP3, WAV, OGG, MIDI) e la usa qui.");
                if (Ui::Pulsante(b2, bw2 > 160 * s ? "Carica MP3/MIDI..." : "Carica...")) {
                    std::vector<std::string> est = { ".mp3", ".wav", ".ogg", ".mid", ".midi", ".flac", ".xm", ".mod", ".qoa" };
                    auto files = ScegliFile("Scegli la musica (MP3, WAV, OGG, MIDI)", "Musica", est, false);
                    if (!files.empty()) {
                        std::string n = ImportaBrano(files[0]);
                        if (!n.empty()) { v = n; cambiato = true; }
                    }
                }
            }
            if (tipo == "effetto" && Ui::Pulsante({ f.x + f.width - 84 * s, f.y, 84 * s, hc }, "Ascolta")) {
                if (i > 0) { if (const EffettoSuono* e = progetto.TrovaEffetto(voci[i])) gAudio.SuonaEffetto(*e); }
                else arcade::Suona(k);
            }
        }
        else if (tipo == "grafica") {
            // Il disegno di questo elemento: quello del gioco, oppure un personaggio/oggetto tuo (con le sue animazioni).
            std::vector<std::string> voci = { "(disegno del gioco)" };
            for (auto& p : progetto.personaggi) voci.push_back(p.nome);
            for (auto& o : progetto.oggetti) voci.push_back(o.nome);
            std::string attuale = v.is_string() ? v.get<std::string>() : "";
            int i = 0;
            for (int q = 1; q < (int)voci.size(); q++) if (voci[q] == attuale) i = q;
            float le2 = f.width * 0.45f, bw2 = (f.width - le2 - 8 * s) / 2;
            Ui::Aiuto("Scegli come si vede: il disegno del gioco oppure un tuo personaggio o oggetto (con le sue animazioni).");
            if (Ui::Scelta(f, nome, i, voci)) { v = i == 0 ? std::string("") : voci[i]; cambiato = true; }
            // miniatura animata
            const Disegno* dm = nullptr;
            if (i > 0) { if (auto* p = progetto.Personaggio(voci[i])) dm = &p->disegno; else if (auto* o = progetto.Oggetto(voci[i])) dm = &o->disegno; }
            Rectangle mini = { f.x, f.y + hc + gap, std::min(le2 - 12 * s, 3 * hc), hc };
            if (dm) {
                Rectangle q = { mini.x, mini.y, mini.height, mini.height };
                DrawRectangleRec(q, Hex(0x2a2e50));
                int an = dm->TrovaAnimazione("fermo");
                dm->DisegnaIn(q, an < 0 ? 0 : an, (float)GetTime());
            }
            Rectangle b1 = { f.x + le2, f.y + hc + gap, bw2, hc }, b2 = { f.x + le2 + bw2 + 8 * s, f.y + hc + gap, bw2, hc };
            Ui::Aiuto("Carica una o piu' immagini tue (PNG, JPG, BMP, GIF, fogli di sprite): diventano il disegno animato di questo elemento.");
            if (Ui::Pulsante(b1, bw2 > 170 * s ? "Carica immagini..." : "Immagini...", true)) {
                auto files = ScegliFile("Scegli le immagini (PNG, JPG, BMP, GIF)", "Immagini", { ".png", ".jpg", ".jpeg", ".bmp", ".gif", ".tga", ".qoi" }, true);
                if (!files.empty()) {
                    Ricorda();
                    std::string n = i > 0 ? voci[i] : std::string("");
                    if (n.empty()) {
                        // Un personaggio nuovo con il nome dell'elemento ("Scarabeo", "Boss 1"...).
                        std::string base = lista ? NomeElemento(schemaArcade, datiArcade, cat, selArcade) : std::string(GetFileNameWithoutExt(files[0].c_str()));
                        PersonaggioDef p;
                        p.nome = progetto.NomeLibero(base);
                        p.autore = "immagini";
                        bool pixel = progetto.arcade == "polvere";
                        if (pixel) p.disegno.Nuovo(32, 32, 1); else { p.disegno.Nuovo(64, 64, 1); p.disegno.liscio = true; }
                        progetto.personaggi.push_back(p);
                        n = p.nome;
                        v = n; cambiato = true;
                    }
                    Disegno* d = nullptr; std::string id;
                    if (auto* p = progetto.Personaggio(n)) { d = &p->disegno; id = "p:" + n; }
                    else if (auto* o = progetto.Oggetto(n)) { d = &o->disegno; id = "o:" + n; }
                    if (d) {
                        editorDisegno.Apri(d, id);
                        int an = d->TrovaAnimazione("fermo");
                        editorDisegno.ScegliAnimazione(an < 0 ? 0 : an);
                        editorDisegno.PreparaImport(files);
                        if (!editorDisegno.ImportAperto()) Avvisa("Non riesco ad aprire " + std::string(GetFileName(files[0].c_str())));
                    }
                    modificato = true;
                }
            }
            Ui::Aiuto("Apre lo studio Animazioni con questo disegno: fotogrammi, velocita', corsa, sparo, colpito...");
            if (Ui::Pulsante(b2, "Animazioni", false, i > 0)) {
                int np = (int)progetto.personaggi.size();
                for (int q = 0; q < np; q++) if (progetto.personaggi[q].nome == voci[i]) animElem = q;
                for (int q = 0; q < (int)progetto.oggetti.size(); q++) if (progetto.oggetti[q].nome == voci[i]) animElem = np + q;
                animAnim = 0; animFot = 0;
                Vai(Sezione::Animazioni);
            }
        } else if (tipo == "sfondo") {
            // Lo sfondo: quello disegnato dal gioco oppure uno scenario tuo (anche da un'immagine).
            std::vector<std::string> voci = { "(sfondo del gioco)" };
            for (int q = 0; q < amb::LUOGHI; q++) voci.push_back(std::string("Paesaggio 3D: ") + amb::NomeLuogo(q));
            for (auto& sc : progetto.scenari) voci.push_back(sc.nome);
            auto Valore = [&](int q) { return q == 0 ? std::string("") : q <= amb::LUOGHI ? std::string("luogo:") + amb::NomeLuogo(q - 1) : voci[q]; };
            std::string attuale = v.is_string() ? v.get<std::string>() : "";
            int i = 0;
            for (int q = 1; q < (int)voci.size(); q++) if (Valore(q) == attuale) i = q;
            float le2 = f.width * 0.45f, bw2 = (f.width - le2 - 8 * s) / 2;
            Ui::Aiuto("Scegli lo sfondo: quello del gioco, un paesaggio in 3D, un tuo scenario (sezione Scenari) o un'immagine caricata.");
            if (Ui::Scelta(f, nome, i, voci)) { v = Valore(i); cambiato = true; }
            Rectangle b1 = { f.x + le2, f.y + hc + gap, bw2, hc }, b2 = { f.x + le2 + bw2 + 8 * s, f.y + hc + gap, bw2, hc };
            Ui::Aiuto("Carica un'immagine tua (PNG, JPG, BMP): diventa lo sfondo di questo livello.");
            if (Ui::Pulsante(b1, bw2 > 170 * s ? "Carica immagine..." : "Immagine...", true)) {
                auto files = ScegliFile("Scegli l'immagine dello sfondo (PNG, JPG, BMP)", "Immagini", { ".png", ".jpg", ".jpeg", ".bmp", ".gif", ".tga", ".qoi" }, false);
                if (!files.empty()) {
                    std::string dati = LeggiTesto(files[0]), file = GetFileName(files[0].c_str());
                    if (dati.empty()) Avvisa("Non riesco a leggere " + file);
                    else {
                        Ricorda();
                        AggiungiFileImmagine(file, dati);
                        bool c = false;
                        for (auto& im : progetto.immagini) if (im.first == file) { im.second = dati; c = true; }
                        if (!c) progetto.immagini.push_back({ file, dati });
                        Texture2D t = Immagine(file);
                        Scenario sc;
                        sc.nome = progetto.NomeLibero(GetFileNameWithoutExt(files[0].c_str()));
                        sc.autore = "immagine";
                        sc.sfondoGenerato = false;
                        sc.cicloGiorno = false;
                        sc.ora = 0.5f;
                        sc.cieloPersonale = true; sc.cieloAlto = Hex(0x000000); sc.cieloBasso = Hex(0x000000);
                        StratoSfondo st;
                        st.nome = sc.nome; st.tipo = "immagine"; st.immagine = file;
                        st.altezza = 1; st.parallasseX = 0; st.parallasseY = 0;   // immagine ferma (si cambia in Scenari)
                        st.scala = t.id ? (float)VH / t.height : 1;
                        if (t.id && t.width * st.scala < VW) st.scala = (float)VW / t.width;   // copre tutto lo schermo
                        sc.strati.push_back(st);
                        progetto.scenari.push_back(sc);
                        v = sc.nome; cambiato = true; modificato = true;
                        Avvisa("Nuovo sfondo dall'immagine " + file);
                    }
                }
            }
            Ui::Aiuto("Apre lo scenario nella sezione Scenari per cambiarlo (strati, cielo, colori).");
            if (Ui::Pulsante(b2, "Modifica", false, i > 0)) {
                for (int q = 0; q < (int)progetto.scenari.size(); q++) if (progetto.scenari[q].nome == voci[i]) selScenario = q;
                schedaScenari = 0;
                Vai(Sezione::Scenari);
            }
        }
    }
    Ui::FineRitaglio();
    if (cambiato) ArcadeCambiato();

    // --- anteprima dal vivo ---
    if (conAnteprima) {
        AnteprimaArcade(ra, dt, lista && catArcade == 0 ? selArcade : 0);
        float by = ra.y + ra.height + 12 * s, bw = (ra.width - 10 * s) / 2;
        if (Ui::Pulsante({ ra.x, by, bw, 42 * s }, catArcade == 0 && lista ? "Prova da qui  F5" : "Prova il gioco  F5", true)) AvviaProvaArcade(catArcade == 0 && lista ? selArcade : 0);
        if (Ui::Pulsante({ ra.x + bw + 10 * s, by, bw, 42 * s }, "Crea .exe")) CreaEseguibile();
        by += 52 * s;
        if (Ui::Pulsante({ ra.x, by, bw, 36 * s }, "Valori predefiniti")) AzioneArcade("a:predefinito");
        if (Ui::Pulsante({ ra.x + bw + 10 * s, by, bw, 36 * s }, "Tutto come all'inizio")) AzioneArcade("a:tutto");
        by += 46 * s;
        Ui::TestoACapo("Anteprima: il pilota automatico gioca " + std::string(lista && catArcade == 0 ? "il livello scelto" : "il primo livello") +
                       " con i tuoi dati. La musica si scrive nella sezione Audio e si sceglie qui.", ra.x, by, ra.width, Ui::TestoSpento(), Ui::TP());
    }
}

// Il gioco che si muove da solo nel riquadro, rifatto quando cambiano i dati o il livello scelto.
void Officina::AnteprimaArcade(Rectangle ra, float dt, int tappa) {
    DrawRectangleRec({ ra.x - 3, ra.y - 3, ra.width + 6, ra.height + 6 }, Ui::Bordo());
    if (tAnteprimaArcade > 0) tAnteprimaArcade -= dt;
    bool rifai = !anteprimaArcade || tappa != tappaAnteprima || (datiAnteprima != progetto.arcadeDati && tAnteprimaArcade <= 0);
    if (rifai) {
        if (!anteprimaArcade || anteprimaArcade->Nome() != progetto.arcade) {
            delete anteprimaArcade;
            anteprimaArcade = arcade::Crea(progetto.arcade).release();
        }
        if (!anteprimaArcade) return;
        arcade::gSilenzio = true;
        json d = json::parse(progetto.arcadeDati.empty() ? std::string("{}") : progetto.arcadeDati, nullptr, false);
        anteprimaArcade->Configura(d.is_object() ? d : json::object(), &progetto);
        anteprimaArcade->Prepara();
        anteprimaArcade->Nuova(777, 0);
        anteprimaArcade->IniziaDa(tappa);
        arcade::gSilenzio = false;
        datiAnteprima = progetto.arcadeDati;
        tappaAnteprima = tappa;
        tAnteprimaArcade = 0.6f;   // non si rifa' a ogni tasto premuto
        if (rtArcade.id == 0 || rtArcade.texture.width != anteprimaArcade->L()) {
            if (rtArcade.id) UnloadRenderTexture(rtArcade);
            rtArcade = LoadRenderTexture(anteprimaArcade->L(), anteprimaArcade->A());
        }
        SetTextureFilter(rtArcade.texture, anteprimaArcade->PixelArt() ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR);
    }
    if (!anteprimaArcade) return;
    arcade::gSilenzio = true;
    anteprimaArcade->Aggiorna(std::min(dt, 1 / 30.0f), anteprimaArcade->Automatico());
    anteprimaArcade->AggiornaEffettiArcade(std::min(dt, 1 / 30.0f), false);
    if (anteprimaArcade->finito) { anteprimaArcade->Nuova(778, 0); anteprimaArcade->IniziaDa(tappa); }
    arcade::gSilenzio = false;
    BeginTextureMode(rtArcade);
    ClearBackground(BLACK);
    anteprimaArcade->Disegna();
    anteprimaArcade->DisegnaEffettiArcade(rtArcade);
    EndTextureMode();
    DrawTexturePro(rtArcade.texture, { 0, 0, (float)rtArcade.texture.width, -(float)rtArcade.texture.height }, ra, { 0, 0 }, 0, WHITE);
}

void Officina::AzioneArcade(const std::string& c) {
    if (!progetto.EArcade()) return;
    SincronizzaArcade();
    if (c == "a:prova") AvviaProvaArcade(catArcade == 0 ? selArcade : 0);
    else if (c == "a:tutto") {
        datiArcade = predefinitiArcade;
        ArcadeCambiato();
        Avvisa("Tutti i dati del gioco sono tornati come all'inizio (Ctrl+Z per annullare)");
    } else if (c == "a:predefinito") {
        const json& cat = schemaArcade[catArcade];
        std::string k = cat["chiave"];
        if (!predefinitiArcade.contains(k)) return;
        if (cat.value("lista", false)) {
            if (predefinitiArcade[k].is_array() && selArcade < (int)predefinitiArcade[k].size() && selArcade < (int)datiArcade[k].size())
                datiArcade[k][selArcade] = predefinitiArcade[k][selArcade];
            else return;
        } else datiArcade[k] = predefinitiArcade[k];
        ArcadeCambiato();
        Avvisa("Valori predefiniti rimessi (Ctrl+Z per annullare)");
    }
}

// --- Prova (F5) ---------------------------------------------------------------------------------------

void Officina::AvviaProvaArcade(int tappa) {
    delete provaArcade;
    provaArcade = arcade::Crea(progetto.arcade).release();
    if (!provaArcade) { Avvisa("Tipo di gioco sconosciuto: " + progetto.arcade); return; }
    json d = json::parse(progetto.arcadeDati.empty() ? std::string("{}") : progetto.arcadeDati, nullptr, false);
    provaArcade->Configura(d.is_object() ? d : json::object(), &progetto);
    provaArcade->Prepara();
    uint64_t seme = Mescola64((uint64_t)GetRandomValue(1, 1 << 30) * 2654435761ull ^ (uint64_t)(GetTime() * 1000));
    provaArcade->Nuova(seme ? seme : 1, 0);
    provaArcade->IniziaDa(tappa);
    tappaProvaArcade = tappa;
    if (rtArcade.id == 0 || rtArcade.texture.width != provaArcade->L()) {
        if (rtArcade.id) UnloadRenderTexture(rtArcade);
        rtArcade = LoadRenderTexture(provaArcade->L(), provaArcade->A());
    }
    SetTextureFilter(rtArcade.texture, provaArcade->PixelArt() ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR);
    tProva = 0;
    Ui::TogliFuoco();
    gAudio.Suona(Effetto::Conferma);
}

void Officina::FrameProvaArcade(float dt) {
    tProva += dt;
    float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
    int dim = std::max(12, (int)(sh / 60));
    float hb = dim * 1.7f;
    int L = provaArcade->L(), A = provaArcade->A();
    float s = std::min(sw / L, (sh - hb) / A);
    Rectangle area = { (sw - L * s) / 2, (sh - hb - A * s) / 2, L * s, A * s };
    if (tProva > 0.2f && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_F5))) {
        delete provaArcade;
        provaArcade = nullptr;
        MotoreEffetti::Silenzio();
        arcade::FermaMusica();
        gAudio.ScegliBrano(0);
        tappaAnteprima = -1;   // l'anteprima riparte (le texture potrebbero essere state ridipinte)
        return;
    }
    if (IsKeyPressed(KEY_R) || (provaArcade->finito && IsKeyPressed(KEY_ENTER))) {
        provaArcade->Nuova((uint64_t)GetRandomValue(1, 1 << 30), 0);
        provaArcade->IniziaDa(tappaProvaArcade);
    }
    if (IsKeyPressed(KEY_PAGE_DOWN)) { tappaProvaArcade = std::min(provaArcade->Tappe() - 1, tappaProvaArcade + 1); provaArcade->IniziaDa(tappaProvaArcade); }
    if (IsKeyPressed(KEY_PAGE_UP)) { tappaProvaArcade = std::max(0, tappaProvaArcade - 1); provaArcade->IniziaDa(tappaProvaArcade); }
    provaArcade->Aggiorna(std::min(dt, 1 / 20.0f), arcade::LeggiPad(area, L, A));
    provaArcade->AggiornaEffettiArcade(std::min(dt, 1 / 20.0f), true);
    BeginTextureMode(rtArcade);
    ClearBackground(BLACK);
    provaArcade->Disegna();
    provaArcade->DisegnaEffettiArcade(rtArcade);
    EndTextureMode();
    ClearBackground(BLACK);
    DrawTexturePro(rtArcade.texture, { 0, 0, (float)L, -(float)A }, area, { 0, 0 }, 0, WHITE);
    DrawRectangle(0, (int)(sh - hb), (int)sw, (int)hb, Hex(0x0b0e22, 230));
    std::string t = "PROVA  " + provaArcade->Tappa() + "    Esc o F5: torna allo studio   R: ricomincia   Pag Su / Pag Giu: livello precedente / successivo   F7 musica   F6 effetti";
    DrawText(t.c_str(), 12, (int)(sh - dim * 1.35f), dim, Hex(0xc8d0f0));
    postoAudio = { sw - hb - 4, sh - hb + 2, hb - 4, hb - 4 };
}

// --- La scelta del gioco arcade (quando il gioco aperto e' a mappe) ---------------------------------

void Officina::SceltaArcade(Rectangle r) {
    float s = Ui::S();
    float x = r.x + 40 * s, y = r.y + 26 * s, w = std::min(r.width - 80 * s, 1300 * s);
    Ui::TestoForte("Giochi arcade", x, y, Ui::Accento(), (int)(30 * s));
    if (progetto.EArcade() && Ui::Pulsante({ x + w - 300 * s, y, 300 * s, 40 * s }, "Torna a " + arcade::TitoloDi(progetto.arcade), true)) sceltaArcade = false;
    y += 52 * s;
    Ui::Aiuto("Crea un gioco arcade tuo: scegli il tipo (sparatutto, corri e spara, avventura) e il titolo.");
    if (Ui::Pulsante({ x, y, 420 * s, 56 * s }, "+  Crea un gioco arcade nuovo", true)) {
        genereNuovo = (int)Genere::Totale; arcadeEsempio = 0; titoloNuovo = "Il mio gioco arcade"; finestra = 1;
    }
    y += 70 * s;
    y += Ui::TestoACapo("Oppure parti da un esempio completo e cambialo come vuoi: livelli, nemici, boss, colori, "
                        "velocita', musica ed effetti sonori. I giochi sono divisi per categorie.",
                        x, y, w, Ui::TestoChiaro(), Ui::T()) + 14 * s;
    const auto& el = arcade::Elenco();
    const int nc = std::min(arcade::Categorie(), 6);
    float tw = (w - (nc - 1) * 8 * s) / nc;
    for (int k = 0; k < nc; k++) {
        int n = 0;
        for (auto& g : el) if (g.categoria == k) n++;
        std::string et = std::string(arcade::NomeCategoria(k)) + " (" + std::to_string(n) + ")";
        if (Ui::Pulsante({ x + k * (tw + 8 * s), y, tw, 40 * s }, et, catArcadeNuovo == k)) { catArcadeNuovo = k; scorriSceltaArcade = 0; }
    }
    y += 54 * s;
    std::vector<int> qui;
    for (int i = 0; i < (int)el.size(); i++) if (el[i].categoria == catArcadeNuovo) qui.push_back(i);
    float cw = (w - 12 * s) / 2, ch = 104 * s;
    for (int i : qui) ch = std::max(ch, 54 * s + Ui::TestoACapo(el[i].desc, 0, 0, cw - 236 * s, WHITE, Ui::TP(), false));
    int righe = ((int)qui.size() + 1) / 2;
    float tot = righe * (ch + 12 * s);
    Rectangle lista = { x, y, w + 14 * s, std::max(120 * s, r.y + r.height - 190 * s - y) };
    if (Ui::MouseSu(lista)) scorriSceltaArcade -= GetMouseWheelMove() * 70 * s;
    scorriSceltaArcade = std::max(0.0f, std::min(scorriSceltaArcade, std::max(0.0f, tot - lista.height)));
    if (qui.empty()) Ui::TestoACapo("I giochi di questa categoria arrivano con le prossime consegne.", x, y + 10 * s, w, Ui::TestoSpento(), Ui::T());
    bool dentro = CheckCollisionPointRec(GetMousePosition(), lista);
    Ui::Ritaglia((int)lista.x, (int)lista.y, (int)lista.width, (int)lista.height);
    for (int j = 0; j < (int)qui.size(); j++) {
        int i = qui[j];
        Rectangle c = { x + (j % 2) * (cw + 12 * s), y + (j / 2) * (ch + 12 * s) - scorriSceltaArcade, cw, ch };
        if (c.y + c.height < lista.y || c.y > lista.y + lista.height) continue;
        bool sopra = dentro && Ui::MouseSu(c);
        DrawRectangleRounded(c, 0.1f, 8, sopra ? Hex(0x1f2556) : Ui::Pannello());
        DrawRectangleRoundedLinesEx(c, 0.1f, 8, sopra ? 2.0f : 1.0f, sopra ? Ui::Accento() : Ui::Bordo());
        Ui::TestoForte(el[i].titolo, c.x + 16 * s, c.y + 14 * s, WHITE, Ui::T());
        Ui::TestoACapo(el[i].tipo + ". " + el[i].desc, c.x + 16 * s, c.y + 44 * s, c.width - 220 * s, Ui::TestoSpento(), Ui::TP());
        if (Ui::Pulsante({ c.x + c.width - 190 * s, c.y + c.height - 56 * s, 174 * s, 40 * s }, "Apri e modifica", true) && dentro) {
            Ui::FineRitaglio();
            sceltaArcade = false;
            ApriArcade(el[i].nome);
            guidaArcade = true;
            return;
        }
    }
    Ui::FineRitaglio();
    if (tot > lista.height) {
        float hb = lista.height * lista.height / tot, yb = lista.y + (lista.height - hb) * scorriSceltaArcade / (tot - lista.height);
        DrawRectangleRounded({ lista.x + lista.width - 6 * s, yb, 5 * s, hb }, 1, 4, Ui::Accento());
    }
    y = lista.y + lista.height + 16 * s;
    Ui::Testo("Come si fa, in 4 passi", x, y, Ui::Accento(), Ui::T());
    y += 30 * s;
    const char* passi[] = {
        "1.  Premi \"Crea un gioco arcade nuovo\", scrivi il titolo, scegli il tipo e premi \"Crea il gioco\" (o \"Apri e modifica\" su un esempio).",
        "2.  A sinistra scegli cosa cambiare (Livelli/Ondate, Nemici, Boss...); al centro + Nuovo aggiunge un livello; a destra cambi numeri, colori, la Grafica (immagini tue) e lo Sfondo.",
        "3.  Premi F5 per giocare e provare subito. Ctrl+S salva il gioco (un file .gioco) per riaprirlo dopo.",
        "4.  Premi \"Crea .exe\" in alto a destra: nasce il gioco da dare agli amici. Musica ed effetti si cambiano nella scheda Audio." };
    for (auto p : passi) y += Ui::TestoACapo(p, x + 10 * s, y, w - 10 * s, Ui::TestoChiaro(), Ui::TP()) + 4 * s;
}

// La guida che compare la prima volta che si apre un gioco arcade (e con "Come si usa?").
void Officina::GuidaArcade() {
    if (!GuidaArcadeAperta()) return;
    float s = Ui::S();
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    DrawRectangle(0, 0, (int)W, (int)H, Hex(0x000000, 140));
    Ui::ApriModale();
    float fw = std::min(W - 40 * s, 780 * s), fh = std::min(H - 40 * s, 460 * s);
    Rectangle f = { (W - fw) / 2, (H - fh) / 2, fw, fh };
    DrawRectangleRounded(f, 0.03f, 8, Ui::Pannello());
    DrawRectangleRoundedLinesEx(f, 0.03f, 8, 2, Ui::Accento());
    float x = f.x + 26 * s, y = f.y + 22 * s, w = fw - 52 * s;
    Ui::TestoForte("Come si modifica " + progetto.mondo.titolo, x, y, Ui::Accento(), (int)(24 * s));
    y += 48 * s;
    const char* passi[] = {
        "A sinistra ci sono le parti del gioco (livelli, nemici, boss, armi, colori...): cliccane una.",
        "Al centro scegli l'elemento da cambiare; con + Nuovo, Duplica ed Elimina aggiungi o togli livelli e nemici.",
        "A destra cambi i suoi valori: numeri, colori, scelte. I tuoi disegni: campo \"Grafica\" di eroe, nemici e boss (\"Carica immagini...\" PNG, JPG, BMP, GIF); "
        "il tuo paesaggio: campo \"Sfondo\" dei livelli/settori (\"Carica immagine...\"). L'anteprima mostra subito il risultato.",
        "F5 = gioca e prova. Ctrl+S = salva il gioco. \"Crea .exe\" in alto a destra = il gioco finito.",
        "La musica di ogni livello si sceglie nel campo \"Musica\" (con Ascolta e Carica MP3/MIDI); le musiche si caricano anche nella scheda Audio. Tasti e joypad: scheda Comandi. Puoi anche chiedere all'IA nella chat." };
    for (int i = 0; i < 5; i++) {
        DrawCircleV({ x + 14 * s, y + 11 * s }, 13 * s, Ui::Accento());
        Ui::TestoCentrato(std::to_string(i + 1), { x + 1 * s, y - 2 * s, 26 * s, 26 * s }, Hex(0x101428), Ui::TP());
        y += std::max(30 * s, Ui::TestoACapo(passi[i], x + 40 * s, y, w - 40 * s, Ui::TestoChiaro(), Ui::TP())) + 12 * s;
    }
    if (Ui::Pulsante({ f.x + f.width - 200 * s, f.y + f.height - 62 * s, 174 * s, 42 * s }, "Ho capito", true) ||
        (IsKeyPressed(KEY_ESCAPE) && !Ui::StaScrivendo()))
        guidaArcade = false;
    Ui::ChiudiModale();
}
