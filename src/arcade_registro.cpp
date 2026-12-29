// Elenco dei giochi arcade e riga di comando per crearli e provarli:
//   StudioVideogiochi --crea-arcade nome Gioco.exe [base.exe]    crea l'eseguibile del gioco
//   StudioVideogiochi --foto-arcade nome cartella [secondi [foto [seme [tappa [dati.json]]]]]   foto di controllo (pilota automatico)
//   StudioVideogiochi --prova-arcade nome [secondi [tappa [dati.json]]]   prova veloce: partita automatica + salvataggio
#include "arcade.h"
#include "immagini.h"
#include "pacchetto.h"
#include "audio.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include "json.hpp"

namespace arcade {

std::unique_ptr<GiocoArcade> CreaStellaria();
std::unique_ptr<GiocoArcade> CreaSciame();
std::unique_ptr<GiocoArcade> CreaPolvere();
std::unique_ptr<GiocoArcade> CreaQuerciaverde();
std::unique_ptr<GiocoArcade> CreaLince();
std::unique_ptr<GiocoArcade> CreaPiramide();
std::unique_ptr<GiocoArcade> CreaFrutteto();
#define SALA_GIOCO(f) std::unique_ptr<GiocoArcade> f();
#define SALA_INFO(nome, titolo, tipo, desc, cat, f)
#include "sala_elenco.h"
#undef SALA_INFO
#undef SALA_GIOCO

// L'elenco di tutti i giochi arcade: i sette giochi di Elvantis e i giochi della Sala (sala_elenco.h).
const std::vector<InfoArcade>& Elenco() {
    static std::vector<InfoArcade> e;
    if (!e.empty()) return e;
    e.push_back({ "stellaria", "Stellaria: l'Invasione dei Prismi", "Sparatutto a ondate", "Il cannone in basso, gli alieni a ondate, barriere e bonus: 30 ondate in 6 cieli.", 0, CreaStellaria });
    e.push_back({ "sciame", "Sciame di Orione", "Sparatutto a formazioni", "Insetti che scendono in picchiata, boss, armi bonus: 15 livelli in 5 settori.", 0, CreaSciame });
    e.push_back({ "polvere", "Polvere da Sparo: Commando del West", "Corri e spara (run-and-gun)", "Un eroe che corre e salta, banditi, boss e ostaggi: 10 missioni in pixel art.", 0, CreaPolvere });
    e.push_back({ "querciaverde", "Il Regno di Querciaverde", "Avventura isometrica", "Scene dipinte, missioni, raccolta, mercato, combattimenti: 12 capitoli.", 0, CreaQuerciaverde });
    e.push_back({ "lince", "Agente Lince: la Torre di Cobalto", "Infiltrazione a stanze", "Un'agente acrobatica, stanze e ascensori, robot di guardia, mobili da perquisire, codice e tempo limite.", 0, CreaLince });
    e.push_back({ "piramide", "Barrito e la Piramide degli Elementi", "Salti sulla piramide", "Salti in diagonale su una piramide che cambia colore, un mastino a molla che ti insegue; fuoco, ghiaccio, fulmini e terremoto.", 0, CreaPiramide });
    e.push_back({ "frutteto", "Nocciola e il Frutteto Sotterraneo", "Scava e raccogli", "Gallerie da scavare, frutti da raccogliere, pesi che cadono sui nemici, un seme che rimbalza: 24 livelli in 4 mondi.", 0, CreaFrutteto });
#define SALA_GIOCO(f)
#define SALA_INFO(nome, titolo, tipo, desc, cat, f) e.push_back({ nome, titolo, tipo, desc, cat, f });
#include "sala_elenco.h"
#undef SALA_INFO
#undef SALA_GIOCO
    return e;
}
const char* NomeCategoria(int k) {
    static const char* n[] = { "Giochi di Elvantis", "Labirinti e inseguimenti", "Piattaforme e scalate", "Sparatutto spaziali", "Guerra e azione", "Corse, sport e varie" };
    return k >= 0 && k < 6 ? n[k] : "";
}
int Categorie() { return 6; }
int IndiceDi(const std::string& nome) {
    const auto& e = Elenco();
    for (size_t i = 0; i < e.size(); i++) if (e[i].nome == nome) return (int)i;
    return -1;
}

std::unique_ptr<GiocoArcade> Crea(const std::string& nome) {
    for (auto& i : Elenco()) if (i.nome == nome) return i.crea();
    return nullptr;
}
const std::vector<std::string>& Nomi() {
    static std::vector<std::string> n;
    if (n.empty()) for (auto& i : Elenco()) n.push_back(i.nome);
    return n;
}
std::string TitoloDi(const std::string& nome) {
    for (auto& i : Elenco()) if (i.nome == nome) return i.titolo;
    return nome;
}

ProgettoGioco ProgettoArcade(const std::string& nome) {
    ProgettoGioco p = NuovoProgetto(Genere::Sparatutto, nome == "polvere" ? StileGrafico::PixelFine : StileGrafico::Disegnato, TitoloDi(nome));
    p.personaggi.clear(); p.oggetti.clear(); p.scenari.clear(); p.caselle.clear(); p.regole.clear(); p.variabili.clear(); p.effetti.clear();
    p.eroe.clear(); p.eroe2.clear();
    for (auto& m : p.mondo.mappe) { m.brano.clear(); m.scenarioLibreria.clear(); }
    p.arcade = nome;
    auto g = Crea(nome);
    if (g) { p.arcadeDati = g->Predefiniti().dump(); p.brani = g->BraniPredefiniti(); }
    return p;
}

// Un gioco arcade NUOVO, da riempire: tutto il materiale del tipo di gioco (nemici, armi, colori, musiche),
// ma un solo livello (la prima lista dello schema: ondate, livelli, missioni, capitoli). Altri livelli
// si aggiungono con "+ Nuovo" nella scheda Gioco arcade.
nlohmann::json DatiNuovoArcade(const std::string& nome) {
    auto g = Crea(nome);
    if (!g) return nlohmann::json::object();
    nlohmann::json d = g->Predefiniti(), schema = g->Schema();
    for (auto& c : schema) {
        if (!c.value("lista", false)) continue;
        std::string k = c["chiave"];
        int mn = c.value("min", 0), mx = c.value("max", 0);
        if (mn == mx && mx > 0) break;   // un elenco di lunghezza fissa: si lascia com'e'
        if (d.contains(k) && d[k].is_array() && d[k].size() > 1) {
            size_t tieni = (size_t)std::max(1, mn);
            nlohmann::json corto = nlohmann::json::array();
            for (size_t i = 0; i < tieni && i < d[k].size(); i++) corto.push_back(d[k][i]);
            d[k] = corto;
        }
        break;
    }
    return d;
}

ProgettoGioco ProgettoArcadeNuovo(const std::string& nome, const std::string& titolo) {
    ProgettoGioco p = ProgettoArcade(nome);
    if (!titolo.empty()) p.mondo.titolo = titolo;
    p.arcadeDati = DatiNuovoArcade(nome).dump();
    return p;
}

}  // namespace arcade

using namespace arcade;

static bool LeggiFile(const std::string& f, std::string& s) {
    std::ifstream in(f, std::ios::binary); if (!in) return false;
    std::stringstream ss; ss << in.rdbuf(); s = ss.str(); return true;
}
// dati di prova facoltativi (per esempio missioni corte per arrivare subito ai boss)
static nlohmann::json DatiProva(int argc, char** argv, int i) {
    std::string t;
    if (argc > i && LeggiFile(argv[i], t)) { auto j = nlohmann::json::parse(t, nullptr, false); if (j.is_object()) return j; }
    return nlohmann::json::object();
}

int CreaArcadeDaRigaDiComando(int argc, char** argv) {
    if (argc < 4) { std::fprintf(stderr, "Uso: --crea-arcade nome Gioco.exe [base.exe [progetto.gioco]]\n"); return 1; }
    std::string nome = argv[2];
    bool noto = false;
    for (auto& n : Nomi()) noto |= n == nome;
    if (!noto) { std::fprintf(stderr, "Gioco sconosciuto: %s\n", nome.c_str()); return 1; }
    // Il gioco e' un progetto .gioco come quelli dello Studio (accanto all'exe si salva anche il .gioco).
    ProgettoGioco p = ProgettoArcade(nome);
    std::string testo = p.Json();
    if (argc > 5) { std::ofstream f(argv[5], std::ios::binary); f << testo; }
    DatiGioco d{ TitoloDi(nome), p.Json(true), {} };
    std::string dati = SerializzaGioco(d), errore;
    bool ok;
    if (argc > 4 && std::string(argv[4]) != "-") {
        std::string base;
        if (!LeggiFile(argv[4], base)) { std::fprintf(stderr, "Non leggo %s\n", argv[4]); return 1; }
        ok = CreaEseguibileDa(base, argv[3], dati, errore);
    } else ok = CreaEseguibile(argv[3], dati, errore);
    if (!ok) { std::fprintf(stderr, "%s\n", errore.c_str()); return 1; }
    std::printf("creato %s (%s)\n", argv[3], d.titolo.c_str());
    return 0;
}

// Gioca da solo con il pilota automatico e fotografa lo schermo a intervalli regolari.
int FotoArcadeDaRigaDiComando(int argc, char** argv) {
    if (argc < 4) return 1;
    auto g = Crea(argv[2]);
    if (!g) return 1;
    // argv[8]: dati JSON oppure un progetto .gioco (con grafica, sfondi e musica propri)
    static ProgettoGioco pg;
    std::string tg, errg;
    bool conProgetto = argc > 8 && LeggiFile(argv[8], tg) && pg.DaJson(tg, errg) && pg.EArcade();
    int tappa = argc > 7 ? std::atoi(argv[7]) : 0;
    float secondi = argc > 4 ? (float)std::atof(argv[4]) : 60;
    int foto = argc > 5 ? std::atoi(argv[5]) : 6;
    uint64_t seme = argc > 6 ? std::strtoull(argv[6], nullptr, 10) : 777;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(640, 360, "foto");
    if (conProgetto) {
        for (auto& im : pg.immagini) AggiungiFileImmagine(im.first, im.second);
        g->Configura(nlohmann::json::parse(pg.arcadeDati.empty() ? std::string("{}") : pg.arcadeDati, nullptr, false), &pg);
    } else g->Configura(DatiProva(argc, argv, 8), nullptr);
    g->Prepara();
    g->Nuova(seme, 0);
    if (tappa > 0) g->IniziaDa(tappa);
    MakeDirectory(argv[3]);
    RenderTexture2D rt = LoadRenderTexture(g->L(), g->A());
    int passi = (int)(secondi * 60), ogni = std::max(1, passi / foto), n = 0;
    for (int i = 1; i <= passi && !g->finito; i++) {
        g->Aggiorna(1 / 60.0f, g->Automatico());
        g->AggiornaEffettiArcade(1 / 60.0f, false);
        if (i % ogni == 0 || i == passi) {
            BeginTextureMode(rt);
            ClearBackground(BLACK);
            g->Disegna();
            g->DisegnaEffettiArcade(rt);
            EndTextureMode();
            Image img = LoadImageFromTexture(rt.texture);
            ImageFlipVertical(&img);
            char nome[512]; std::snprintf(nome, sizeof nome, "%s/%s_%02d.png", argv[3], argv[2], n++);
            ExportImage(img, nome);
            UnloadImage(img);
            std::printf("%s  t=%.0fs  %s  punti %d\n", nome, i / 60.0f, g->Tappa().c_str(), g->punteggio);
        }
    }
    UnloadRenderTexture(rt);
    CloseWindow();
    return 0;
}

// Partita automatica veloce: controlla che non si blocchi e che il salvataggio si ricarichi uguale.
int ProvaArcadeDaRigaDiComando(int argc, char** argv) {
    if (argc < 3) return 1;
    auto g = Crea(argv[2]);
    if (!g) return 1;
    nlohmann::json dati = argc > 5 && std::string(argv[5]) == "nuovo" ? DatiNuovoArcade(argv[2]) : DatiProva(argc, argv, 5);
    int tappa = argc > 4 ? std::atoi(argv[4]) : 0;
    g->Configura(dati, nullptr);
    float secondi = argc > 3 ? (float)std::atof(argv[3]) : 300;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 200, "prova");
    g->Prepara();
    int problemi = 0;
    for (uint64_t seme = 1; seme <= 3; seme++) {
        g->Nuova(seme * 1000003, 0);
        if (tappa > 0) g->IniziaDa(tappa);
        int pc = g->puntiDiControllo, tappe = 0;
        int passi = (int)(secondi * 60);
        int i = 0;
        for (; i < passi && !g->finito; i++) {
            g->Aggiorna(1 / 60.0f, g->Automatico());
            if (g->puntiDiControllo != pc) {
                pc = g->puntiDiControllo; tappe++;
                // salva e ricarica in un'altra istanza: lo stato deve tornare identico
                std::string s = g->Stato(), errore;
                auto h = Crea(argv[2]);
                h->Configura(dati, nullptr);
                if (!h->Ripristina(s, errore)) { std::printf("  ripristino fallito: %s\n", errore.c_str()); problemi++; }
                else if (h->Stato() != s) {
                    auto a = nlohmann::json::parse(s), b = nlohmann::json::parse(h->Stato());
                    std::string diff;
                    for (auto it = a.begin(); it != a.end(); ++it) if (!b.contains(it.key()) || b[it.key()] != it.value()) diff += " " + it.key() + "=" + it.value().dump().substr(0, 80) + "/" + (b.contains(it.key()) ? b[it.key()].dump().substr(0, 80) : "?");
                    std::printf("  salvataggio diverso dopo il ripristino (%s):%s\n", g->Tappa().c_str(), diff.c_str());
                    problemi++;
                }
            }
        }
        std::printf("seme %llu: %.0f s, %s, punti %d, tappe %d%s\n", (unsigned long long)seme, i / 60.0f, g->Tappa().c_str(), g->punteggio, tappe,
                    g->finito ? (g->vinto ? " VINTO" : " finito") : "");
    }
    CloseWindow();
    std::printf("problemi: %d\n", problemi);
    return problemi ? 1 : 0;
}
