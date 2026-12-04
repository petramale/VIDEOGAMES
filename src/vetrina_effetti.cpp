// Vetrina degli effetti speciali: gira delle scene dimostrative con i giochi di piattaforme e salva
// i fotogrammi (PNG) e il suono (WAV) per l'anteprima video. Riga di comando:
//   --vetrina-effetti cartella_uscita cartella_dei_giochi [scena]
// cartella_dei_giochi contiene Lumina.gioco, NoraEBullone.gioco, Nilo.gioco.
#include "gioco.h"
#include "audio.h"
#include "effetti.h"
#include <cstdio>
#include <functional>

namespace {

struct Scena {
    const char* nome;
    const char* gioco;
    int mappa;
    float secondi;
    float eroeX;
    std::function<void(Mappa&)> prepara;                         // caselle ed effetti posati
    std::function<void(Gioco&, float t, Comandi&)> regia;        // cosa succede durante la scena
};

EffettoMappa E(Fx tipo, Rectangle z, int variante = 0, const char* nome = "") {
    EffettoMappa e;
    e.tipo = (int)tipo; e.zona = z; e.nome = nome;
    e.p = ParamPredefiniti((int)tipo);
    e.p.variante = variante;
    return e;
}

// Una mappa semplice: terreno pieno in basso (righe 13-14), il resto vuoto.
void Pianura(Mappa& m, int larghezza = 70) {
    m.larghezza = larghezza; m.altezza = 15;
    m.caselle.assign(15, std::string(larghezza, ' '));
    for (int x = 0; x < larghezza; x++) { m.caselle[13][x] = '#'; m.caselle[14][x] = '#'; }
    m.oggetti.clear();
    m.testi.clear();
    m.effetti.clear();
    m.telecamera.modo = ModoTelecamera::Segui;
}
void Buca(Mappa& m, int x0, int x1) { for (int x = x0; x <= x1; x++) m.caselle[13][x] = ' '; }
void Blocco(Mappa& m, int x0, int x1, int y0, int y1, char c = '#') { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) m.caselle[y][x] = c; }
void Fx1(Gioco& g, const char* testo, Vector2 p, float durata = 0) { g.AvviaEffetto(testo, p, durata); }

std::vector<Scena> Scene() {
    std::vector<Scena> v;
    // 1. Temporale sul vulcano
    v.push_back({ "vulcano", "Nilo.gioco", 16, 8.0f, 318,
        [](Mappa& m) {
            Pianura(m);
            Buca(m, 22, 33);
            Blocco(m, 16, 19, 10, 10, '=');
            Blocco(m, 36, 38, 10, 10, '=');
            m.effetti.push_back(E(Fx::Lava, { 352, 210, 192, 30 }, 2));
            m.effetti.back().p.ferisce = false;
            m.effetti.push_back(E(Fx::Fuoco, { 290, 144, 12, 16 }, 1));
            m.effetti.push_back(E(Fx::Fuoco, { 586, 144, 12, 16 }, 1));
            m.effetti.push_back(E(Fx::Fuoco, { 196, 192, 30, 16 }, 0));
            m.effetti.push_back(E(Fx::Pioggia, { 0, 0, 10, 10 }, 2));
            m.effetti.back().p.vento = 0.35f;
            m.effetti.push_back(E(Fx::Vento, { 0, 0, 10, 10 }, 0));
            m.effetti.push_back(E(Fx::Fumo, { 600, 192, 20, 16 }, 2));
        },
        [](Gioco& g, float t, Comandi& c) {
            static int fatto = 0;
            if (t < 0.05f) fatto = 0;
            if (fatto == 0 && t > 1.4f) { Fx1(g, "fulmine", { 580, 208 }); fatto = 1; }
            if (fatto == 1 && t > 4.6f) { Fx1(g, "fulmine", { 200, 208 }); fatto = 2; }
            if (fatto == 2 && t > 6.3f) { Fx1(g, "esplosione:grande", { 450, 205 }); fatto = 3; }
            c.asse = 0;
        } });
    v.push_back({ "prova", "Lumina.gioco", 0, 3.0f, 300,
        [](Mappa& m) {
            Pianura(m);
            Buca(m, 20, 33);
            m.effetti.push_back(E(Fx::Lava, { 320, 210, 224, 30 }, 0));
            m.effetti.push_back(E(Fx::Fuoco, { 180, 192, 30, 16 }, 0));
            m.effetti.push_back(E(Fx::Fuoco, { 250, 160, 12, 16 }, 1));
        },
        [](Gioco&, float, Comandi& c) { c.asse = 0; } });
    // 2. Bosco di notte: falo', lucciole, nebbia di palude, lampo
    v.push_back({ "bosco", "Lumina.gioco", 0, 6.0f, 230,
        [](Mappa& m) {
            Pianura(m);
            m.effetti.push_back(E(Fx::Fuoco, { 300, 192, 26, 16 }, 0));
            m.effetti.push_back(E(Fx::Natura, { 0, 60, 900, 150 }, 0));
            m.effetti.push_back(E(Fx::Nebbia, { -100, 120, 1100, 100 }, 2));
            m.effetti.push_back(E(Fx::Fumo, { 470, 208, 12, 10 }, 1));
            m.effetti.push_back(E(Fx::Cielo, { 0, 0, 10, 10 }, 3));
            m.effetti.push_back(E(Fx::Scintille, { 300, 170, 20, 20 }, 2));
        },
        [](Gioco& g, float t, Comandi& c) {
            static int fatto = 0;
            if (t < 0.05f) fatto = 0;
            if (fatto == 0 && t > 3.6f) { Fx1(g, "lampo", { 0, 0 }); Fx1(g, "tuono:lontano", { 0, 0 }); fatto = 1; }
            c.asse = 0;
        } });
    // 3. Lago con cascata, riflessi, tuffo dell'eroe, raggi di luce
    v.push_back({ "lago", "Nilo.gioco", 0, 7.0f, 400,
        [](Mappa& m) {
            Pianura(m);
            Blocco(m, 0, 69, 12, 12);
            Blocco(m, 0, 10, 7, 14);
            for (int y = 12; y <= 13; y++) for (int x = 11; x <= 23; x++) m.caselle[y][x] = ' ';
            m.effetti.push_back(E(Fx::Cascata, { 176, 112, 40, 100 }, 0));
            m.effetti.push_back(E(Fx::Acqua, { 176, 198, 208, 42 }, 0));
            m.effetti.push_back(E(Fx::Raggi, { 220, 0, 420, 190 }, 1));
            m.effetti.push_back(E(Fx::Vento, { 0, 0, 10, 10 }, 0));
            m.effetti.push_back(E(Fx::Natura, { 200, 0, 500, 200 }, 2));
        },
        [](Gioco& g, float t, Comandi& c) {
            c.asse = 0;
            if (t > 1.6f && t < 2.15f) c.asse = -1;
            if (t > 1.7f && t < 1.9f) { c.salto = true; c.saltoPremuto = t < 1.75f; }
            (void)g;
        } });
    // 4. Ghiacciaio: bufera di neve e ghiaccio che congela
    v.push_back({ "ghiaccio", "Lumina.gioco", 12, 6.0f, 250,
        [](Mappa& m) {
            Pianura(m);
            Buca(m, 18, 30);
            m.effetti.push_back(E(Fx::Acqua, { 288, 206, 208, 34 }, 0));
            m.effetti.push_back(E(Fx::Neve, { 0, 0, 10, 10 }, 1));
            EffettoMappa g = E(Fx::Ghiaccio, { 288, 204, 208, 36 }, 2, "gelo");
            g.attivo = false;
            m.effetti.push_back(g);
        },
        [](Gioco& g, float t, Comandi& c) {
            static int fatto = 0;
            if (t < 0.05f) fatto = 0;
            if (fatto == 0 && t > 1.0f) { g.fx.Accendi("gelo", true); fatto = 1; }
            c.asse = 0;
        } });
    // 5. Deserto: tempesta di sabbia, mulinello, terremoto con crepe e frana
    v.push_back({ "deserto", "NoraEBullone.gioco", 4, 7.0f, 260,
        [](Mappa& m) {
            Pianura(m);
            m.effetti.push_back(E(Fx::Sabbia, { 0, 0, 10, 10 }, 1));
            m.effetti.back().p.intensita = 0.75f;
            m.effetti.push_back(E(Fx::Tornado, { 330, 60, 100, 150 }, 0));
            m.effetti.back().p.dimensione = 0.9f;
        },
        [](Gioco& g, float t, Comandi& c) {
            static int fatto = 0;
            if (t < 0.05f) fatto = 0;
            if (fatto == 0 && t > 3.2f) { Fx1(g, "terremoto:terremoto forte", { 260, 208 }, 3.5f); fatto = 1; }
            if (fatto == 1 && t > 3.9f) { g.fx.Avvia((int)Fx::Frana, { 140, 100 }, ParamPredefiniti((int)Fx::Frana), 3, { 120, 60 }); fatto = 2; }
            c.asse = 0;
        } });
    // 6. Torre magica: portale, cerchio di rune, archi elettrici, campo di forza, acido, esplosione
    v.push_back({ "magia", "Lumina.gioco", 20, 7.0f, 290,
        [](Mappa& m) {
            Pianura(m);
            Buca(m, 34, 40);
            m.effetti.push_back(E(Fx::Portale, { 150, 150, 40, 40 }, 0));
            m.effetti.push_back(E(Fx::Incantesimo, { 270, 160, 40, 48 }, 1));
            m.effetti.push_back(E(Fx::Elettricita, { 340, 120, 90, 60 }, 0));
            m.effetti.push_back(E(Fx::Elettricita, { 444, 140, 60, 68 }, 1));
            m.effetti.push_back(E(Fx::Gas, { 544, 150, 112, 90 }, 2));
            m.effetti.push_back(E(Fx::Incantesimo, { 215, 100, 20, 20 }, 0));
            m.effetti.back().p.colore = Hex(0x6ad8ff);
        },
        [](Gioco& g, float t, Comandi& c) {
            static int fatto = 0;
            if (t < 0.05f) fatto = 0;
            if (fatto == 0 && t > 4.4f) { Fx1(g, "esplosione", { 380, 190 }); fatto = 1; }
            c.asse = 0;
        } });
    // 7. Tramonto sul mare mosso con ombre di nuvole
    v.push_back({ "tramonto", "NoraEBullone.gioco", 12, 5.0f, 200,
        [](Mappa& m) {
            Pianura(m);
            Buca(m, 14, 60);
            m.effetti.push_back(E(Fx::Acqua, { 224, 192, 752, 48 }, 2));
            m.effetti.push_back(E(Fx::Cielo, { 0, 0, 10, 10 }, 2));
            m.effetti.push_back(E(Fx::Nuvole, { 0, 0, 10, 10 }, 0));
            m.effetti.push_back(E(Fx::Vento, { 0, 0, 10, 10 }, 0));
        },
        [](Gioco&, float, Comandi& c) { c.asse = 0; } });
    return v;
}

bool ScriviWav(const std::string& file, const std::vector<float>& campioni) {
    std::vector<short> pcm(campioni.size());
    for (size_t i = 0; i < campioni.size(); i++) pcm[i] = (short)(Limita(campioni[i], -1, 1) * 30000);
    Wave w{ (unsigned)pcm.size(), 44100, 16, 1, pcm.data() };
    return ExportWave(w, file.c_str());
}
}

int VetrinaEffettiDaRigaDiComando(int argc, char** argv) {
    if (argc < 4) return 1;
    std::string uscita = argv[2], giochi = argv[3];
    std::string sola = argc > 4 ? argv[4] : "";
    float scalaTempo = argc > 5 ? (float)std::atof(argv[5]) : 1.0f;   // < 1 per prove veloci
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "vetrina effetti");
    MotoreEffetti::ModoOffline(true);
    MakeDirectory(uscita.c_str());
    const int FPS = 30;
    for (const Scena& sc : Scene()) {
        if (!sola.empty() && sola != sc.nome) continue;
        if (sola.empty() && std::string(sc.nome) == "prova") continue;
        char* testo = LoadFileText((giochi + "/" + sc.gioco).c_str());
        if (!testo) { std::fprintf(stderr, "manca %s\n", sc.gioco); continue; }
        ProgettoGioco p; std::string errore;
        bool ok = p.DaJson(testo, errore);
        UnloadFileText(testo);
        if (!ok) { std::fprintf(stderr, "%s\n", errore.c_str()); continue; }
        p.regole.clear();   // niente messaggi di benvenuto o dialoghi: solo la scena
        Mappa& m = p.mondo.mappe[sc.mappa];
        sc.prepara(m);
        m.partenza = { sc.eroeX, 208 };
        p.mondo.mappaIniziale = sc.mappa;
        Gioco g;
        g.mostraHud = false;
        if (!g.CaricaProgetto(p, errore)) { std::fprintf(stderr, "%s\n", errore.c_str()); continue; }
        g.cicloGiorno = false;
        // la scena si assesta un attimo (telecamera, particelle gia' in aria)
        Comandi fermo;
        for (int i = 0; i < 45; i++) { g.energia = g.energiaMax; g.Aggiorna(1.0f / FPS, fermo); }
        std::vector<float> scarto;
        MotoreEffetti::MixOffline(scarto, 44100 * 45 / FPS);
        std::string cartella = uscita + "/" + sc.nome;
        MakeDirectory(cartella.c_str());
        RenderTexture2D rt{};
        std::vector<float> suono, pezzo;
        int n = (int)(sc.secondi * FPS * scalaTempo);
        for (int f = 0; f < n; f++) {
            float t = (float)f / FPS;
            Comandi c;
            sc.regia(g, t, c);
            g.energia = g.energiaMax; g.vite = 3; g.eroe.lampeggio = 0;
            g.Aggiorna(1.0f / FPS, c);
            MotoreEffetti::MixOffline(pezzo, 44100 / FPS);
            suono.insert(suono.end(), pezzo.begin(), pezzo.end());
            g.DisegnaHD(rt, 3);
            Image img = LoadImageFromTexture(rt.texture);
            ImageFlipVertical(&img);
            ImageResize(&img, 1280, 720);
            char nome[512];
            std::snprintf(nome, sizeof nome, "%s/f%04d.png", cartella.c_str(), f);
            ExportImage(img, nome);
            UnloadImage(img);
        }
        ScriviWav(cartella + "/suono.wav", suono);
        if (rt.id) UnloadRenderTexture(rt);
        std::printf("%s: %d fotogrammi\n", sc.nome, n);
        std::fflush(stdout);
    }
    MotoreEffetti::Chiudi();
    CloseWindow();
    return 0;
}
