// Prova automatica della fisica avanzata (senza finestra visibile):
//   StudioVideogiochi.exe --prova-fisica [cartella per le foto]
// 1. il motore da solo: pile, piramidi, rimbalzi, attrito, esplosioni;
// 2. il gioco d'esempio "Torri in Bilico": tutto fermo all'inizio, l'eroe spinge il cassone, il masso
//    travolge gli slime, la leva fa crollare la torre, salvataggio e ripristino identici.
#include "gioco.h"
#include "esempio_fisica.h"
#include <cstdio>

namespace {

int problemi = 0;
void Esito(bool ok, const char* cosa, const std::string& dettagli = "") {
    std::printf("  [%s] %s %s\n", ok ? "ok" : "NO", cosa, dettagli.c_str());
    if (!ok) problemi++;
}

void ProvaMotore() {
    std::printf("Motore:\n");
    fis::Mondo m;
    m.ImpostaTerreno({ { 0, 200, 900, 16 } }, { 0 });
    for (int i = 0; i < 10; i++) { fis::Corpo c; c.hw = c.hh = 8; c.p = { 100 + (i % 2) * 0.5f, 192 - i * 16.0f }; c.ImpostaPeso(10); m.Aggiungi(c); }
    for (int r = 0; r < 6; r++)
        for (int k = 0; k < 6 - r; k++) { fis::Corpo c; c.hw = c.hh = 8; c.p = { 300 + k * 16.5f + r * 8.25f, 192 - r * 16.0f }; c.ImpostaPeso(10); m.Aggiungi(c); }
    fis::Corpo palla; palla.forma = fis::Forma::Palla; palla.r = 8; palla.p = { 600, 50 }; palla.elasticita = 0.8f; palla.ImpostaPeso(2);
    int ip = m.Aggiungi(palla);
    fis::Corpo scivola; scivola.hw = 10; scivola.hh = 8; scivola.p = { 700, 192 }; scivola.v = { 300, 0 }; scivola.attrito = 0.4f; scivola.ImpostaPeso(20);
    int is = m.Aggiungi(scivola);
    float apice = 1e9f; bool salita = false, primoApice = false; float altezzaRimbalzo = 0;
    for (int f = 0; f < 600; f++) {
        m.Passo(1 / 60.0f);
        float vy = m.corpi[ip].v.y;
        if (vy < 0) { salita = true; apice = std::min(apice, m.corpi[ip].p.y); }
        if (salita && vy > 0 && !primoApice) { primoApice = true; altezzaRimbalzo = 192 - apice; }
    }
    Esito(std::fabs(m.corpi[9].p.y - 48) < 2 && std::fabs(m.corpi[9].p.x - 100) < 2, "pila di 10 casse in piedi", TextFormat("(cima a %.1f,%.1f)", m.corpi[9].p.x, m.corpi[9].p.y));
    Esito(std::fabs(m.corpi[30].p.y - 112) < 2, "piramide di 21 casse in piedi", TextFormat("(cima a y %.1f)", m.corpi[30].p.y));
    float atteso = 142 * 0.64f;
    Esito(std::fabs(altezzaRimbalzo - atteso) < atteso * 0.2f, "rimbalzo della palla (elasticita' 0.8)", TextFormat("(risale di %.0f, atteso circa %.0f)", altezzaRimbalzo, atteso));
    float corsa = m.corpi[is].p.x - 700, attesa = 300 * 300 / (2 * std::sqrt(0.4f * 0.7f) * 900);   // attrito fra i due: media geometrica
    Esito(std::fabs(m.corpi[is].v.x) < 1 && std::fabs(corsa - attesa) < attesa * 0.35f, "cassa che scivola e si ferma per l'attrito", TextFormat("(%.0f px, atteso circa %.0f)", corsa, attesa));
    int dormono = 0;
    for (auto& c : m.corpi) if (!c.sveglio) dormono++;
    Esito(dormono >= 30, "i corpi fermi si addormentano", TextFormat("(%d di %d)", dormono, (int)m.corpi.size()));
    m.Esplosione({ 100, 195 }, 140, 600);
    for (int f = 0; f < 300; f++) m.Passo(1 / 60.0f);
    int bassi = 0;
    for (int i = 0; i < 10; i++) if (m.corpi[i].p.y > 192 - 2 * 16) bassi++;
    Esito(bassi >= 6, "l'esplosione fa crollare la pila", TextFormat("(%d casse su 10 a terra)", bassi));
}

int Conta(const Gioco& g, const char* nome) {
    int n = 0;
    for (auto& p : g.Presenti()) if (p.nome == nome) n++;
    return n;
}

Vector2 Dove(const Gioco& g, const char* nome, int quale = 0) {
    for (auto& p : g.Presenti()) if (p.nome == nome && quale-- == 0) return p.pos;
    return { -1, -1 };
}

void Foto(Gioco& g, const std::string& cartella, const char* nome) {
    if (cartella.empty()) return;
    RenderTexture2D rt{};
    g.DisegnaHD(rt, 3);
    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    ImageResize(&img, 1280, 720);
    ExportImage(img, (cartella + "/" + nome + ".png").c_str());
    UnloadImage(img);
    UnloadRenderTexture(rt);
}

void Passi(Gioco& g, int n, Comandi c = Comandi()) { for (int i = 0; i < n; i++) g.Aggiorna(1 / 60.0f, c); }

void ProvaGioco(const std::string& cartella) {
    std::printf("Gioco d'esempio \"Torri in Bilico\":\n");
    ProgettoGioco p = CreaTorriInBilico(StileGrafico::Disegnato);
    std::string errore;
    ProgettoGioco q;
    Esito(q.DaJson(p.Json(), errore) && q.oggetti.size() == p.oggetti.size(), "si salva e si riapre (file .gioco)", errore);
    Gioco g;
    if (!g.CaricaProgetto(q, errore)) { Esito(false, "carica", errore); return; }
    int corpi = g.CorpiFisici();
    Esito(corpi >= 30, "oggetti fisici nella mappa", TextFormat("(%d)", corpi));
    std::vector<Gioco::Presente> prima = g.Presenti();
    g.eroe.pos = { 3 * 16.0f, 17 * 16.0f };
    Passi(g, 180);
    // all'inizio non deve crollare niente (a parte l'altalena, che pende dal lato del sasso)
    float maxMosso = 0; std::string chi;
    std::vector<Gioco::Presente> dopo = g.Presenti();
    for (size_t i = 0; i < prima.size() && i < dopo.size(); i++) {   // stesso ordine: nessuno e' sparito
        const auto& a = prima[i];
        if (!a.libreria || a.personaggio || a.nome != dopo[i].nome || a.nome == "Sasso" || a.nome == "Trave" || a.nome == "Pallone" || a.nome == "Palla di gomma") continue;
        float d = std::fabs(dopo[i].pos.x - a.pos.x) + std::fabs(dopo[i].pos.y - a.pos.y);
        if (d > maxMosso) { maxMosso = d; chi = a.nome; }
    }
    Esito(maxMosso < 3, "all'inizio torri e pile restano ferme", TextFormat("(il piu' mosso: %s, %.1f px)", chi.c_str(), maxMosso));
    Esito(Conta(g, "Lastra di vetro") == 2 && Conta(g, "Mattone") == 5, "la torre e' intera");
    g.mostraHud = true;
    Foto(g, cartella, "1-inizio");
    // il cassone: l'eroe lo spinge contro la sporgenza
    Vector2 c0 = Dove(g, "Cassone");
    g.eroe.pos = { c0.x - 22, c0.y }; g.eroe.vel = { 0, 0 };
    Comandi destra; destra.asse = 1;
    Passi(g, 150, destra);
    Vector2 c1 = Dove(g, "Cassone");
    Esito(c1.x > c0.x + 40, "l'eroe spinge il cassone", TextFormat("(da %.0f a %.0f)", c0.x, c1.x));
    Foto(g, cartella, "2-cassone");
    // sale sul cassone e poi sulla sporgenza: un pilota che va a destra e salta appena tocca terra
    for (int i = 0; i < 240 && g.eroe.pos.y > 13 * 16 + 1; i++) {
        Comandi salta = destra;
        salta.salto = true;
        salta.saltoPremuto = g.eroe.aTerra;
        g.Aggiorna(1 / 60.0f, salta);
    }
    Passi(g, 20, destra);
    Esito(g.eroe.pos.y <= 13 * 16 + 1, "dal cassone si sale sulla sporgenza", TextFormat("(piedi a y %.0f, sporgenza a %d)", g.eroe.pos.y, 13 * 16));
    // il masso: spinto giu' dal colle travolge gli slime
    int slimePrima = Conta(g, "Slime");
    Vector2 m0 = Dove(g, "Masso rotolante");
    g.eroe.pos = { m0.x - 24, 12 * 16.0f }; g.eroe.vel = { 0, 0 };
    g.eroe.lampeggio = 3;   // la prova guarda il masso, non i colpi
    Passi(g, 90, destra);
    Passi(g, 200);
    Vector2 m1 = Dove(g, "Masso rotolante");
    Esito(m1.x > m0.x + 60 && m1.y > m0.y + 20, "il masso rotola giu' dal colle", TextFormat("(da %.0f,%.0f a %.0f,%.0f)", m0.x, m0.y, m1.x, m1.y));
    Esito(Conta(g, "Slime") < slimePrima, "il masso schiaccia gli slime", TextFormat("(slime: %d -> %d)", slimePrima, Conta(g, "Slime")));
    Foto(g, cartella, "3-masso");
    // la leva della dinamite: la torre crolla, i vetri si rompono
    Vector2 leva = Dove(g, "Leva della dinamite");
    Vector2 mattone0 = Dove(g, "Mattone", 4);
    g.eroe.pos = { leva.x - 30, leva.y }; g.eroe.vel = { 0, 0 };
    g.eroe.lampeggio = 3;
    Passi(g, 25, destra);
    Passi(g, 12);
    Foto(g, cartella, "4-esplosione");
    Passi(g, 100);
    Vector2 mattone1 = Dove(g, "Mattone", 4);
    int vetri = Conta(g, "Lastra di vetro");
    Esito(vetri < 2 || std::fabs(mattone1.y - mattone0.y) > 20, "la leva fa crollare la torre",
          TextFormat("(vetri interi %d, mattone in cima da y %.0f a %.0f)", vetri, mattone0.y, mattone1.y));
    Foto(g, cartella, "5-crollo");
    // salvataggio a meta' crollo: il ripristino rimette tutto com'era
    Passi(g, 5);
    std::string stato = g.StatoJson(), avviso;
    Gioco h;
    bool ok = h.Ripristina(q, stato, errore, avviso);
    Esito(ok && h.CorpiFisici() == g.CorpiFisici(), "salvataggio e ripristino della fisica", TextFormat("(%d corpi -> %d) %s", g.CorpiFisici(), h.CorpiFisici(), avviso.c_str()));
    if (ok) {
        float diff = 0;
        auto a = g.Presenti(), b = h.Presenti();
        for (size_t i = 0; i < a.size() && i < b.size(); i++) diff = std::max(diff, std::fabs(a[i].pos.x - b[i].pos.x) + std::fabs(a[i].pos.y - b[i].pos.y));
        Esito(diff < 0.05f, "posizioni identiche dopo il ripristino", TextFormat("(scarto %.3f px)", diff));
    }
    // le anfore: buttate giu' dalla mensola si rompono e lasciano monete
    int anforePrima = Conta(g, "Anfora");
    Vector2 an = Dove(g, "Anfora");
    g.eroe.pos = { an.x - 14, 13 * 16.0f }; g.eroe.vel = { 0, 0 };
    Passi(g, 120, destra);
    Passi(g, 60);
    Esito(Conta(g, "Anfora") < anforePrima, "le anfore cadono e si rompono", TextFormat("(anfore: %d -> %d)", anforePrima, Conta(g, "Anfora")));
    Foto(g, cartella, "6-anfore");
    // tutto il resto: la piramide di casse
    Vector2 b0 = Dove(g, "Barile rotolante");
    g.eroe.pos = { 99 * 16.0f - 40, 17 * 16.0f }; g.eroe.vel = { 0, 0 };
    Passi(g, 120, destra);
    Vector2 b1 = Dove(g, "Barile rotolante");
    Esito(std::fabs(b1.x - b0.x) + std::fabs(b1.y - b0.y) > 10, "la piramide di casse crolla spingendola", TextFormat("(barile da %.0f,%.0f a %.0f,%.0f)", b0.x, b0.y, b1.x, b1.y));
    Foto(g, cartella, "7-piramide");
    // per finire: 60 secondi di gioco con un pilota a caso, senza numeri strani
    Comandi c;
    bool sano = true;
    for (int i = 0; i < 3600; i++) {
        if (i % 40 == 0) { c.asse = (float)GetRandomValue(-1, 1); c.salto = GetRandomValue(0, 3) == 0; }
        c.saltoPremuto = c.salto && i % 40 == 1;
        g.Aggiorna(1 / 60.0f, c);
        for (auto& c2 : g.MondoFisico().corpi) if (c2.attivo && (!std::isfinite(c2.p.x) || !std::isfinite(c2.p.y) || !std::isfinite(c2.a))) sano = false;
        if (g.finito) break;
    }
    Esito(sano, "un minuto di gioco a caso senza errori numerici");
}

}  // namespace

int ProvaFisicaDaRigaDiComando(int argc, char** argv) {
    std::string cartella = argc > 2 ? argv[2] : "";
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "prova fisica");
    if (!cartella.empty()) MakeDirectory(cartella.c_str());
    ProvaMotore();
    ProvaGioco(cartella);
    CloseWindow();
    std::printf(problemi ? "Problemi: %d\n" : "Tutto bene.\n", problemi);
    return problemi ? 1 : 0;
}

// Crea l'eseguibile di "Torri in Bilico": --crea-torri Gioco.exe [base.exe|- [TorriInBilico.gioco [pixel]]]
#include "pacchetto.h"
#include <fstream>
#include <sstream>
int CreaTorriDaRigaDiComando(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "Uso: --crea-torri Gioco.exe [base.exe|- [progetto.gioco [pixel]]]\n"); return 1; }
    ProgettoGioco p = CreaTorriInBilico(argc > 5 && std::string(argv[5]) == "pixel" ? StileGrafico::PixelFine : StileGrafico::Disegnato);
    if (argc > 4) { std::ofstream f(argv[4], std::ios::binary); f << p.Json(); }
    DatiGioco d{ p.mondo.titolo, p.Json(true), {} };
    std::string dati = SerializzaGioco(d), errore;
    bool ok;
    if (argc > 3 && std::string(argv[3]) != "-") {
        std::ifstream f(argv[3], std::ios::binary);
        if (!f) { std::fprintf(stderr, "Non leggo %s\n", argv[3]); return 1; }
        std::stringstream ss; ss << f.rdbuf();
        ok = CreaEseguibileDa(ss.str(), argv[2], dati, errore);
    } else ok = CreaEseguibile(argv[2], dati, errore);
    if (!ok) { std::fprintf(stderr, "%s\n", errore.c_str()); return 1; }
    std::printf("creato %s (%s)\n", argv[2], d.titolo.c_str());
    return 0;
}
