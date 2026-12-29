// L'officina: il nuovo studio a risoluzione piena.
//   in alto    il menu di sistema "Gioco" (nuovo, apri, salva gioco, prova, crea .exe, stile...)
//              e i menu della sezione aperta; a destra lo stato di Claude e l'audio
//   sotto      le schede delle sezioni: Mondi, Personaggi, Oggetti, Scenari, Audio, Logica, Librerie, Comandi,
//              Comportamenti (la mente delle creature e la varieta' della partita)
//   al centro  la sezione (ognuna e' un vero editor: crea, modifica, salva, usa)
//   a destra   la chat con Claude, presente in ogni sezione: sa dove sei e cosa hai aperto
// Il gioco intero (mondo + libreria + regole) e' un solo file .gioco nella cartella "giochi".
#pragma once
#include "fisica2d.h"
#include "comune.h"
#include "claude.h"
#include "finestra_ia.h"
#include "editor_disegno.h"
#include "editor_mondo.h"
#include "editor_testo.h"
#include "frasi.h"
#include "gioco.h"
#include "progetto_gioco.h"
#include "raccolte.h"
#include "sfondo.h"
#include "json.hpp"
#include "migliora.h"
#include <functional>
#include <string>
#include <vector>

enum class Sezione { Home, Mondi, Personaggi, Oggetti, Scenari, Audio, Logica, Librerie, Comandi, Comportamenti, Arcade, Animazioni, Effetti, Migliora, Totale };
// L'ordine delle schede nella barra in alto (Animazioni sta accanto a Personaggi e Oggetti,
// Effetti speciali accanto a Scenari).
const int ORDINE_SEZIONI[] = { 0, 1, 2, 3, 11, 4, 12, 5, 6, 7, 8, 9, 10, 13 };

namespace arcade { class GiocoArcade; }

class Officina {
public:
    void Avvia();
    void Frame(float dt);                 // fra BeginDrawing ed EndDrawing
    bool esci = false;
    Rectangle PostoAudio() const { return postoAudio; }
    bool Provando() const { return provando || provaArcade || editorMondo.Provando(); }
    // Per le prove automatiche: apre un gioco, sceglie la sezione.
    bool ApriFile(const std::string& percorso);
    void Vai(Sezione s);
    void NuovoGioco(Genere g, StileGrafico stile, const std::string& titolo);
    ProgettoGioco& Progetto() { return progetto; }
    // Alla chiusura della finestra: salva il lavoro non salvato (un file nuovo non sovrascrive altri giochi).
    // La musica suona nello studio solo se accesa (F7) o quando serve: prova del gioco, ascolto nella sezione Audio.
    bool AscoltaMusica() const { return (sezione == Sezione::Audio || sezione == Sezione::Arcade) && suonaBrano; }
    std::string fileOpzioni;              // dove ricordare le opzioni audio dello studio
    // Giro di prova delle schermate (--giro-foto): prepara il passo i; false quando sono finiti.
    bool PassoGiro(int i, std::string& nome);   // officina_giro.cpp
    void SalvaPrimaDiUscire() { if (modificato || editorMondo.Modificato()) Salva(percorso.empty()); }

private:
    // --- Il gioco aperto ---
    ProgettoGioco progetto;
    std::string percorso;                 // file .gioco ("" = mai salvato)
    bool modificato = false;
    std::vector<ProgettoGioco> annulla, ripeti;
    void Ricorda();                       // prima di una modifica alla libreria
    void Annulla();
    void Ripeti();
    void Modificato() { modificato = true; }
    void Salva(bool conNome);
    void CreaEseguibile();
    void SincronizzaMondo();              // dall'editor dei mondi al progetto
    void MondoCambiato();                 // dal progetto all'editor dei mondi
    void LibreriaCambiata();
    std::vector<std::string> recenti;
    void CaricaRecenti();
    void AggiungiRecente(const std::string& p);

    // --- Struttura ---
    Sezione sezione = Sezione::Home;
    float tempo = 0;
    std::string avviso;
    float tAvviso = 0;
    void Avvisa(const std::string& m) { avviso = m; tAvviso = 4.5f; }
    Rectangle rBarra{}, rSchede{}, rCorpo{}, rChat{};
    Rectangle postoAudio{ 0, 0, 0, 0 };
    bool chatAperta = true;
    int menuAperto = -1;
    float xMenu[16] = {};
    int finestra = 0;                     // 0 nessuna, 1 nuovo gioco, 2 apri, 3 aiuto, 4 salva con nome, 5 stile, 6 intelligenza artificiale, 7 salva in una libreria, 8 mancano le librerie
    void Layout();
    void BarraMenu();
    void MenuTendina();
    void Schede();
    void Finestre();
    void Scorciatoie();
    struct VoceO { std::string testo, tasto, codice; bool spunta = false, attiva = true; };
    struct MenuO { std::string titolo; std::vector<VoceO> voci; };
    std::vector<MenuO> Menu() const;      // "Gioco" (menu di sistema), i menu della sezione, "Aiuto"
    void Azione(const std::string& codice);
    void AzioneSezione(const std::string& codice);   // officina_sezioni.cpp
    void AzioneAudio(const std::string& codice);     // officina_audio.cpp
    void AzioneLogica(const std::string& codice);    // officina_logica.cpp
    void AzioneComportamenti(const std::string& codice);   // officina_comportamenti.cpp
    void FileTrascinati();

    // --- Home ---
    Sfondo sfondoHome;
    int genereNuovo = 0, stileNuovo = 0, arcadeNuovo = 0, arcadeEsempio = 0, catArcadeNuovo = 0;
    float scorriArcadeNuovo = 0, scorriSceltaArcade = 0;
    bool fisicaNuovo = false;
    float yPannelloFisica = 0;   // dove inizia il riquadro FISICA AVANZATA (per il giro delle foto)   // "Con la fisica avanzata" nel Nuovo gioco   // genereNuovo == Genere::Totale: gioco arcade
    std::string titoloNuovo = "Il mio gioco";
    std::vector<std::string> elencoGiochi;
    float scorriElenco = 0;
    void Home(Rectangle r);
    void ApriElenco();

    // --- Prova (F5) ---
    bool provando = false;
    float tProva = 0;
    Gioco prova;
    RenderTexture2D rtProva{};
    void AvviaProva();
    void FrameProva(float dt);

    // --- Sezioni ---
    EditorMondo editorMondo;
    EditorDisegno editorDisegno;
    int selPersonaggio = 0, selOggetto = 0, selScenario = 0, selCasella = 0, selBrano = 0, selEffetto = 0, selRegola = 0;
    int schedaScenari = 0, schedaAudio = 0;
    float scorriLista = 0, scorriProprieta = 0, scorriRegole = 0;
    std::string bozzaNome;
    void Mondi(Rectangle r, float dt);
    void Personaggi(Rectangle r, float dt);
    void Oggetti(Rectangle r, float dt);
    // Oggetti > Fisica avanzata > Banco di prova (officina_fisica.cpp)
    bool bancoFisica = false;
    int bancoScena = 0, bancoPresa = -1;
    fis::Mondo bancoMondo;
    FormaFisicaDisegno bancoForma;
    std::string bancoFirma;
    void PreparaBanco(const OggettoDef& o);
    void BancoFisica(Rectangle r, float dt, OggettoDef& o);
    void Scenari(Rectangle r, float dt);
    void Audio(Rectangle r, float dt);
    void Logica(Rectangle r, float dt);
    void Librerie(Rectangle r, float dt);
    void Comandi(Rectangle r, float dt);
    void Comportamenti(Rectangle r, float dt);
    // Elenco di elementi con icona, a sinistra delle sezioni. Restituisce l'azione: 0 niente, 1 nuovo, 2 duplica, 3 elimina.
    int Elenco(Rectangle r, const std::string& titolo, std::vector<std::string> nomi, int& scelto,
               const std::function<void(int, Rectangle)>& icona, bool puoNuovo = true);
    void Titolo(Rectangle r, const std::string& t, const std::string& sotto = "");
    float Riga(Rectangle area, float& y, float h = 0) const;   // restituisce la x e avanza y

    // Scenari
    Sfondo anteprimaScenario;
    Livello terrenoScenario;
    float camScenario = 0, oraAnteprima = 0;
    int stratoScelto = 0;
    // Audio
    int tracciaScelta = 0, strumentoNota = 0;
    float scorriNoteX = 0, scorriNoteY = 0, zoomNote = 1;
    bool suonaBrano = false;
    float tBrano = 0;
    bool trascinaNota = false;
    int notaPresa = -1;
    float lunghezzaNota = 2;
    void PianoRoll(Rectangle r, Brano& b);
    void EditorEffetto(Rectangle r, EffettoSuono& e);
    void SuoniEventi(Rectangle r);
    // Logica
    std::string bozzaVariabile;
    // Logica > Scrivi con le Frasi (officina_frasi.cpp): il mini linguaggio delle interazioni
    int schedaLogica = 0;                 // 0 regole con i menu, 1 foglio delle Frasi
    EditorTesto foglio;
    RisultatoFrasi esitoFrasi;
    std::string frasiFoglio, firmaAutoIA, bozzaFrasiIA;
    bool frasiRicordato = false, iaFrasiAuto = true, vediRegoleMenu = false;
    float scorriAiutiFrasi = 0, scorriErroriFrasi = 0, tEsitoFrasi = 0;
    void ScriviFrasi(Rectangle r, float dt);
    void FrasiCambiate();
    void ApriFoglioFrasi(int riga = -1);
    int RigaFrasiDellaRegola(int indice);
    void SpostaRegoleNelFoglio();
    // Librerie
    int categoriaLib = 0, raccoltaScelta = 0;
    float scorriLib = 0, scorriRaccolte = 0, scorriSceltaLib = 0;
    Raccolta daSalvare;                   // l'elemento da mettere in una libreria (finestra 7)
    bool salvaTuttoLib = false;
    std::string nomeLibreria = "Le mie creazioni";
    void ScegliLibrerie();                // carica file .libreria scelti dal disco
    void CaricaLibrerie(const std::vector<std::string>& file);
    void ApriSalvaLibreria(int categoria, int indice);   // -1 = tutto il gioco
    void FinestraSalvaLibreria(Rectangle r);
    // Comandi
    int rigaComando = 0, colonnaComando = 0;
    bool attesaComando = false;
    float tAttesa = 0;

    // Comportamenti
    int selProfilo = 0, schedaComp = 0, selOggettoInd = 0, modelloScelto = 0;
    float scorriComp = 0, scorriSim = 0;
    Contesto simContesto = [] { Contesto c; c.vede = 1; c.distanza = 0.6f; return c; }();
    float simMinaccia = 0.4f, simPaura = 0.1f, simFiducia = 0;
    bool simAbitante = false;

    // --- Gioco arcade (nuovi tipi di gioco: officina_arcade.cpp) ---
    bool guidaArcade = true, sceltaArcade = false;   // la guida "come si usa" alla prima apertura di un gioco arcade
    int catArcade = 0, selArcade = 0, tappaAnteprima = -1, tappaProvaArcade = 0;
    float scorriCampiArcade = 0, tAnteprimaArcade = 0;
    nlohmann::json datiArcade, schemaArcade, predefinitiArcade;
    std::string datiArcadeTesto, tipoSchemaArcade, datiAnteprima;
    arcade::GiocoArcade* provaArcade = nullptr;      // la prova F5
    arcade::GiocoArcade* anteprimaArcade = nullptr;  // l'anteprima dal vivo nella sezione
    RenderTexture2D rtArcade{};
    bool SezioneVisibile(int i) const;
    void Arcade(Rectangle r, float dt);
    void AnteprimaArcade(Rectangle r, float dt, int tappa);
    void SincronizzaArcade();
    void ArcadeCambiato();
    void AzioneArcade(const std::string& codice);
    void AvviaProvaArcade(int tappa);
    void FrameProvaArcade(float dt);
    void ApriArcade(const std::string& nome, const std::string& titoloNuovo = "", bool vuoto = false);
    void SceltaArcade(Rectangle r);
    // Sezione Animazioni (officina_animazioni.cpp): lo studio delle animazioni di personaggi e oggetti.
    void Animazioni(Rectangle r, float dt);
    int animElem = 0, animAnim = 0, animFot = 0, animTrascina = -1;
    float tAnimStudio = 0, scorriAnimStudio = 0, scorriFotStudio = 0;
    bool animPausa = false, animTrascinaAppoggio = false;
    Vector2 animTrascinaDa{ 0, 0 }, animAppoggioDa{ 0, 0 };
    // Sezione Effetti speciali (officina_effetti.cpp): catalogo, anteprima dal vivo, manopole, posa nella mappa.
    void SezioneEffetti(Rectangle r, float dt);
    void AzioneEffetti(const std::string& codice);
    void PreparaAnteprimaFx();
    void ChiudiAnteprimaFx();
    std::string ChiaveAnteprimaFx() const;
    int MappaPerClaude() const { return sezione == Sezione::Effetti && fxMappa >= 0 ? fxMappa : editorMondo.MappaAperta(); }
    int fxCatalogo = 0, fxMappa = -1, fxScelto = -1, fxTrascina = 0, fxIdProva = -1, fxTipoProva = -1;
    float scorriCatalogoFx = 0, tFxColpo = 0, fxPiantaX = 0;
    double fxUltimoClic = 0;
    Vector2 fxFuoco{ 0, 0 }, fxPresoDa{ 0, 0 }, fxPuntoClic{ 0, 0 };
    Rectangle fxZonaDa{ 0, 0, 0, 0 };
    int fxCentrato = -2;
    bool fxDaVista = false;
    Vector2 fxPuntoPosa{ -1, -1 };
    bool fxRicordato = false, fxMondoDaPassare = false, fxSuono = true;
    ParamFx fxProva;
    std::string fxFirma, fxChiaveAnteprima;
    Gioco* giocoFx = nullptr;
    RenderTexture2D rtFx{};
    // Sezione Prova e migliora (officina_migliora.cpp): sensazioni, controllo dei livelli, prova automatica, diario.
    void ProvaEMiglioraSez(Rectangle r, float dt);
    void SchedaSensazioni(Rectangle r, float dt);
    void SchedaControllo(Rectangle r);
    void SchedaProva(Rectangle r);
    void SchedaDiario(Rectangle r);
    void AzioneMigliora(const std::string& codice);
    void PreparaAnteprimaSens();
    void ScegliMappaSens();
    void ChiudiAnteprimaSens();
    void AvviaProvaMigliora();
    void FermaProvaMigliora();
    void EntraMigliora();
    void EsceMigliora();
    void ApplicaProposta(Proposta& p);
    void ChiediRitocchiIA();
    void ControllaChatMigliora();
    void AggiornaMigliora();
    void AzzeraMigliora();                        // un altro gioco aperto: via la prova, le proposte e l'anteprima
    int schedaMigliora = 0, impegnoProva = 0, sensMappa = -1, mappaControllo = -1;
    float minutiProva = 5, scorriMigliora = 0, scorriProposte = 0, tSens = 0, tChatMigliora = 0;
    double tRicordaSens = -10;
    bool sensRobot = true, controlloFatto = false, diarioScritto = false, copiaFatta = false, chatMiglioraAttesa = false;
    ProgettoGioco sensProgetto;                   // copia per l'anteprima delle sensazioni (il robot ne tiene un riferimento)
    Gioco* giocoSens = nullptr;
    Pilota* pilotaSens = nullptr;
    RenderTexture2D rtSens{}, rtMigliora{};
    ProvaEMigliora* migliora = nullptr;           // il robot collaudatore (continua anche nelle altre schede della sezione)
    std::vector<Proposta> proposte;
    std::vector<EsitoControllo> controlloMondo;
    ChatClaude chatMigliora;                      // richiesta separata all'IA per altri ritocchi
    std::string messaggioIA;
    void GuidaArcade();
    bool GuidaArcadeAperta() const { return guidaArcade && !sceltaArcade && sezione == Sezione::Arcade && progetto.EArcade() && finestra == 0; }

    // --- Claude ---
    ChatClaude chat;
    ConfigClaude cfg;
    FinestraIA finestraIA;                // menu Gioco > Intelligenza artificiale
    void ApriFinestraIA() { finestraIA.Apri(cfg); finestra = 6; }
    bool chatInAttesa = false;
    float tChat = 0, scorriChat = 0;
    std::string bozzaChat, bozzaChiave;
    void PannelloChat(Rectangle r);
    void InviaChat(const std::string& testo);
    void ControllaChat();
    std::string NomeSezione() const;
    std::string ElementoAperto() const;
    std::vector<std::string> SuggerimentiClaude() const;

    // Importazioni
    void ImportaFile(const std::string& file);
    std::string branoArcadeInAscolto;
    std::string ImportaBrano(const std::string& file);   // musica da file: nome del brano nuovo, "" se non riesce
    void CaricaMusica();                                  // finestra per scegliere MP3/WAV/OGG/MIDI
    bool ImportaElemento(const std::string& testo, std::string& messaggio);
    std::string ElementoJson() const;   // l'elemento aperto, da esportare
};
