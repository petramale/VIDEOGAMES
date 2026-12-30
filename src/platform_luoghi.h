// I 18 luoghi dei tre giochi di piattaforme: paesaggio in 3D, arredi, materia del terreno, pedane.
// Li usano la libreria 28 (strumenti/personaggi_piattaforme.h) e i giochi (platform_veste.cpp).
#pragma once
#include "ambiente.h"
#include "progetto_gioco.h"
#include <vector>

namespace piatt {
struct LuogoPiattaforme {
    const char* nome; int paesaggio; unsigned tinta;                  // amb::Luogo e tinta della luce
    int suolo, blocchi, piattaforme; unsigned tSuolo, tBlocchi; float forza;      // amb::Roba
    const char* lontani; float passoLontani, scalaLontani;            // file di oggetti dietro al gioco
    const char* vicini; float passoVicini, scalaVicini;               // oggetti posati sul terreno della mappa
    float buio; bool acqua; unsigned tArredi; int pedana;             // pedana: 0 legno, 1 pietra, 2 metallo, 3 ghiaccio, 4 nuvola
    int manto;                                                       // TerrenoVero::manto
};
inline const std::vector<LuogoPiattaforme>& LuoghiPiattaforme() {
    using namespace amb;
    static const std::vector<LuogoPiattaforme> v = {
        { "Bosco delle Lucciole", GIARDINO, 0xd8e4ff, R_MUSCHIO, R_ROCCIA, R_TRONCO, 0x5a7a4a, 0x7a7a88, 0.30f, "Quercia antica|Albero del bosco|Abete scuro", 105, 1.0f, "Cespuglio selvatico|Funghi del bosco|Ceppo|Fiori di campo", 86, 1.0f, 0.52f, false, 0x667194, 0, 0 },
        { "Miniere di Cristallo", GROTTA, 0xffffff, R_ROCCIA, R_ROCCIA, R_TRONCO, 0x6a5a8a, 0x8a7ab8, 0.40f, "Stalagmite|Cristalli viola|Stalagmite|Ingresso della miniera", 120, 1.3f, "Cristalli azzurri|Cristalli viola|Carretto|Masso", 104, 1.0f, 0.60f, false, 0x716a94, 1, 4 },
        { "Citta' dei Tetti", CITTA, 0xe0e0f4, R_MATTONI, R_MATTONI, R_METALLO, 0x8a5a4a, 0x7a6a78, 0.35f, "Casa di tegole|Casa di tegole|Cisterna", 128, 1.0f, "Lampione acceso|Barili|Casse", 116, 1.0f, 0.25f, false, 0x716d82, 2, 0 },
        { "Ghiacciaio dell'Aurora", GHIACCIO, 0xffffff, R_GHIACCIO, R_GHIACCIO, R_TRONCO, 0xc8e4f4, 0x9ac8e8, 0.25f, "Abete innevato|Abete innevato|Masso innevato", 92, 1.0f, "Blocco di ghiaccio|Masso innevato|Abete innevato", 118, 0.8f, 0.30f, false, 0x8e9cad, 3, 3 },
        { "Fonderia dei Vapori", FONDERIA, 0xffffff, R_METALLO, R_METALLO, R_METALLO, 0x8a6a54, 0xa8744a, 0.35f, "Cisterna|Cisterna|Fusti", 134, 1.2f, "Fusti|Barili|Casse", 108, 1.0f, 0.40f, false, 0x7c665a, 2, 0 },
        { "Torre dell'Eclissi", CASTELLO, 0xb8a0e0, R_CASTELLO, R_CASTELLO, R_MARMO, 0x6a5a8a, 0x7a5aa0, 0.45f, "Torrione|Colonne viola|Statua oscura", 124, 1.0f, "Rovi|Statua oscura|Cristalli viola", 112, 0.9f, 0.42f, false, 0x5a4e76, 1, 4 },
        { "Preistoria", CASCATA, 0xffffff, R_TERRA, R_ROCCIA, R_TRONCO, 0x8a6a40, 0x8a8468, 0.25f, "Palma alta|Rupe|Palma alta", 100, 1.05f, "Canneto|Masso|Cespuglio selvatico|Funghi del bosco", 92, 1.0f, 0, false, 0x949f8e, 1, 1 },
        { "Antico Egitto", CANYON, 0xffeac0, R_MARMO, R_MATTONI, R_MARMO, 0xe0bc78, 0xd8a860, 0.45f, "Obelisco|Tempio|Palma alta|Colonne d'oro", 128, 1.1f, "Colonne d'oro|Statua antica|Cactus|Masso", 118, 0.8f, 0, false, 0xb1a282, 1, 2 },
        { "Medioevo", MULINI, 0xe8ecf4, R_MUSCHIO, R_CASTELLO, R_TRONCO, 0x6a7a48, 0x8a8a90, 0.25f, "Casa di paglia|Torre di guardia|Albero del bosco", 124, 1.0f, "Staccionata|Covoni|Tenda da campo|Carretto", 104, 1.0f, 0, false, 0x94999f, 0, 0 },
        { "Caraibi", SPIAGGIA, 0xffffff, R_TERRA, R_TRONCO, R_TRONCO, 0xe0c080, 0xa8784a, 0.45f, "Palma alta|Palma alta|Barca in secca", 98, 1.05f, "Conchiglie|Forziere|Barili|Barca in secca", 104, 1.0f, 0, false, 0xabb1b4, 0, 2 },
        { "Far West", FRONTIERA, 0xffffff, R_TERRA, R_TRONCO, R_TRONCO, 0xc07a48, 0x9a6a40, 0.40f, "Casa di frontiera|Rupe|Casa di frontiera|Cactus", 122, 1.1f, "Cactus|Staccionata|Barili|Carretto", 98, 1.0f, 0, false, 0xb19f8e, 0, 2 },
        { "Anno 3000", CITTA, 0x9ab4ff, R_METALLO, R_METALLO, R_METALLO, 0x5a6a98, 0x4a7ab8, 0.45f, "Antenna|Cisterna|Antenna", 122, 1.3f, "Satellite a terra|Fusti|Lampione acceso", 116, 0.9f, 0.28f, false, 0x5a6a99, 2, 0 },
        { "Isole del Vento", ISOLE, 0xffffff, R_MUSCHIO, R_ROCCIA, R_TRONCO, 0x7aa850, 0xa8a090, 0.25f, "Melo|Albero del bosco|Melo", 118, 1.0f, "Fiori di campo|Girandola|Cespuglio selvatico", 92, 0.9f, 0, false, 0xa5aeb4, 4, 0 },
        { "Giardino dei Giganti", STAGNO, 0xffffff, R_MUSCHIO, R_TRONCO, R_TRONCO, 0x6a9a40, 0x9a7a48, 0.25f, "Fungo gigante|Fiore gigante|Fiore gigante|Fungo azzurro", 88, 1.4f, "Pomodoro gigante|Fungo azzurro|Fiori di campo|Canneto", 92, 1.0f, 0, false, 0xa5ae9f, 0, 0 },
        { "Abissi di Corallo", MARE, 0xffffff, R_CORALLO, R_CORALLO, R_ROCCIA, 0xc87a80, 0xd89a70, 0.30f, "Alghe|Corallo rosso|Alghe|Rupe", 84, 1.2f, "Corallo arancio|Spugne di mare|Spugne gialle|Conchiglie|Corallo rosso", 70, 1.0f, 0, true, 0x668ea5, 1, 0 },
        { "Fabbrica dei Giocattoli", MULINI, 0xffe8f4, R_MATTONI, R_METALLO, R_METALLO, 0xd86a60, 0x4a8ad0, 0.60f, "Pacco azzurro|Girandola|Pacco dono", 98, 1.3f, "Pacco dono|Automobilina|Trattorino|Pacco azzurro", 88, 1.0f, 0, false, 0xb4a8ae, 2, 4 },
        { "Cuore del Vulcano", FONDERIA, 0xffb090, R_CASTELLO, R_CASTELLO, R_METALLO, 0x6a3a30, 0x7a4238, 0.55f, "Rupe nera|Cristalli di fuoco|Rupe nera", 116, 1.2f, "Masso vulcanico|Cristalli di fuoco|Rupe nera", 98, 0.8f, 0.30f, false, 0x824e41, 1, 4 },
        { "Castello Sottosopra", CASTELLO, 0xd0c0ff, R_CASTELLO, R_MARMO, R_MARMO, 0x7a6aa0, 0xa088c0, 0.45f, "Torrione|Colonne viola|Statua antica", 122, 1.0f, "Statua oscura|Lampione acceso|Cristalli azzurri|Colonne spezzate", 112, 0.8f, 0.30f, false, 0x71668e, 1, 4 },
    };
    return v;
}
// Lo scenario dello Studio per il luogo k: paesaggio in 3D, arredi lontani, terreno.
inline Scenario ScenarioDi(int k) {
    const LuogoPiattaforme& l = LuoghiPiattaforme()[k]; auto C = [](unsigned v) { return Color{ (unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v, 255 }; };
    Scenario s; s.nome = l.nome; s.autore = "Giochi di piattaforme"; s.cicloGiorno = false; s.sfondoGenerato = false; s.ora = 0.4f; s.buio = l.buio; s.acqua = l.acqua; s.cieloPersonale = true;
    StratoSfondo p; p.nome = "Paesaggio"; p.tipo = "paesaggio"; p.immagine = amb::NomeLuogo(l.paesaggio); p.colore = C(l.tinta); p.seme = 3 + k; p.parallasseX = 0.05f; p.parallasseY = 0.12f; s.strati.push_back(p);
    StratoSfondo a; a.nome = "Arredi lontani"; a.tipo = "arredi"; a.immagine = l.lontani; a.ampiezza = l.passoLontani; a.scala = l.scalaLontani; a.seme = 11 + k; a.colore = C(l.tArredi); a.parallasseX = 0.45f; a.parallasseY = 0.45f; a.altezza = 1.0f; s.strati.push_back(a);
    s.terreno.suolo = l.suolo; s.terreno.blocchi = l.blocchi; s.terreno.piattaforme = l.piattaforme; s.terreno.tSuolo = C(l.tSuolo); s.terreno.tBlocchi = C(l.tBlocchi); s.terreno.forza = l.forza; s.terreno.manto = l.manto;
    return s;
}
inline const char* NomePedana(int i) { static const char* n[] = { "Pedana di legno", "Pedana di pietra", "Pedana di metallo", "Pedana di ghiaccio", "Pedana di nuvola" }; return n[i < 0 || i > 4 ? 0 : i]; }
}  // namespace piatt
