#include "claude_progetto.h"
#include "frasi.h"
#include "arcade.h"
#include "audio.h"
#include "claude.h"
#include "claude_mondo.h"
#include "progetto_json.h"
#include "raccolte.h"
#include "sfondo.h"
#include <algorithm>

using nlohmann::json;

namespace {

const char* CARATTERI = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

int Distanza(Color a, Color b) { return std::abs(a.r - b.r) + std::abs(a.g - b.g) + std::abs(a.b - b.b) + std::abs(a.a - b.a); }


std::string Testo(const json& a, const char* k) {
    return a.contains(k) && a[k].is_string() ? a[k].get<std::string>() : std::string();
}

bool Uguale(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++) if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
    return true;
}

template <typename T>
T* Trova(std::vector<T>& v, const std::string& nome) {
    for (auto& x : v) if (Uguale(x.nome, nome)) return &x;
    return nullptr;
}

// Un elemento nuovo o modificato: si parte dal JSON di quello che c'e' e si applicano i campi mandati.
// Un disegno nuovo sostituisce del tutto quello vecchio.
json Unisci(json base, const json& nuovo) {
    if (nuovo.contains("disegno")) base.erase("disegno");
    base.merge_patch(nuovo);
    return base;
}

void SistemaStile(Disegno& d, const ProgettoGioco& p) {
    if (p.stile == StileGrafico::Disegnato && !d.liscio && d.densita <= 2.01f && d.w <= 96 && d.h <= 96) DisegnoInHD(d);
}

void AggiungiRaccolta(ProgettoGioco& p, const Raccolta& r) {
    for (auto& x : r.personaggi) if (!p.Personaggio(x.nome)) p.personaggi.push_back(x);
    for (auto& x : r.oggetti) if (!p.Oggetto(x.nome)) p.oggetti.push_back(x);
    for (auto& x : r.scenari) if (!p.TrovaScenario(x.nome)) p.scenari.push_back(x);
    for (auto& x : r.caselle) if (!p.Casella(x.carattere)) p.caselle.push_back(x);
    for (auto& x : r.brani) if (!p.TrovaBrano(x.nome)) p.brani.push_back(x);
    for (auto& x : r.effetti) if (!p.TrovaEffetto(x.nome)) p.effetti.push_back(x);
}

} // namespace

// --- Disegni in righe e in HD ---------------------------------------------------------------

std::string DisegnoInRighe(const Disegno& d, int maxLato) {
    int passo = std::max(1, (std::max(d.w, d.h) + maxLato - 1) / maxLato);
    std::vector<Color> tav;
    auto Carattere = [&](Color c) -> char {
        if (c.a < 100) return '.';
        c.a = 255;
        int migliore = -1, dist = 1 << 30;
        for (size_t i = 0; i < tav.size(); i++) { int dd = Distanza(tav[i], c); if (dd < dist) { dist = dd; migliore = (int)i; } }
        if ((dist > 20 || migliore < 0) && tav.size() < 62) { tav.push_back(c); return CARATTERI[tav.size() - 1]; }
        return CARATTERI[migliore];
    };
    json anims = json::array();
    for (auto& a : d.animazioni) {
        json fots = json::array();
        for (size_t k = 0; k < a.fotogrammi.size() && k < 8; k++) {
            const Fotogramma& f = a.fotogrammi[k];
            json righe = json::array();
            for (int y = 0; y < f.h; y += passo) {
                std::string r;
                for (int x = 0; x < f.w; x += passo) r += Carattere(f.Prendi(x, y));
                righe.push_back(r);
            }
            fots.push_back(righe);
        }
        anims.push_back({ { "nome", a.nome }, { "fps", a.fps }, { "fotogrammi", fots } });
    }
    json pal = json::object();
    for (size_t i = 0; i < tav.size(); i++) pal[std::string(1, CARATTERI[i])] = ColoreInTesto(tav[i]);
    json j = { { "palette", pal }, { "animazioni", anims } };
    if (passo > 1) j["nota"] = "disegno ridotto di " + std::to_string(passo) + " volte per mostrarlo (nell'officina e' piu' grande)";
    return j.dump();
}

void DisegnoInHD(Disegno& d) {
    auto Uguali = [](Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; };
    for (auto& a : d.animazioni)
        for (auto& f : a.fotogrammi) {
            Fotogramma g;
            g.Nuovo(f.w * 2, f.h * 2);
            for (int y = 0; y < f.h; y++)
                for (int x = 0; x < f.w; x++) {
                    Color P = f.Prendi(x, y), A = f.Prendi(x, y - 1), B = f.Prendi(x + 1, y), C = f.Prendi(x - 1, y), D = f.Prendi(x, y + 1);
                    Color e1 = P, e2 = P, e3 = P, e4 = P;
                    if (Uguali(C, A) && !Uguali(C, D) && !Uguali(A, B)) e1 = A;
                    if (Uguali(A, B) && !Uguali(A, C) && !Uguali(B, D)) e2 = B;
                    if (Uguali(D, C) && !Uguali(D, B) && !Uguali(C, A)) e3 = C;
                    if (Uguali(B, D) && !Uguali(B, A) && !Uguali(D, C)) e4 = D;
                    g.Metti(x * 2, y * 2, e1); g.Metti(x * 2 + 1, y * 2, e2); g.Metti(x * 2, y * 2 + 1, e3); g.Metti(x * 2 + 1, y * 2 + 1, e4);
                }
            f = g;
        }
    d.w *= 2; d.h *= 2;
    d.densita *= 2;
    d.liscio = true;
    d.Invalida();
}

// --- Istruzioni per Claude ------------------------------------------------------------------------

// Gli effetti speciali realistici (sezione Effetti speciali): catalogo e azioni.
static std::string PromptEffettiSpeciali() {
    std::string cat;
    const char* forme[] = { "zona", "punto", "scena", "colpo" };
    for (int i = 0; i < NumeroEffetti(); i++) {
        const InfoFx& f = InfoEffetto(i);
        cat += std::string("  ") + f.chiave + " (" + f.nome + ", " + forme[(int)f.forma] + "): " + f.descrizione;
        if (!f.varianti.empty()) {
            cat += " Varianti:";
            for (size_t k = 0; k < f.varianti.size(); k++) cat += std::string(k ? " |" : " ") + f.varianti[k];
            cat += ".";
        }
        cat += "\n";
    }
    return "EFFETTI SPECIALI REALISTICI (sezione Effetti speciali)\n"
        "Ogni mappa ha un elenco \"effetti\" (lo vedi nel mondo): effetti realistici con particelle, luci, suoni e shader. Catalogo (chiave, forma):\n" + cat +
        "Forme: zona = occupa il riquadro x,y,w,h (pixel della mappa, 16 per casella); punto = nasce alla base del riquadro (in basso al centro); "
        "scena = copre tutta la mappa (il riquadro non conta); colpo = istantaneo, dura qualche secondo (con \"ogni\" > 0 riparte da solo ogni tot secondi, "
        "altrimenti parte solo dalla Logica).\n"
        "- {\"tipo\":\"effettoSpeciale\",\"mappa\":N,\"effetto\":{\"effetto\":\"lava\",\"nome\":\"Lago di fuoco\",\"cx\":20,\"cy\":12,\"w\":192,\"h\":30,"
        "\"variante\":\"colata\",\"attivo\":true,\"intensita\":1,\"dimensione\":1,\"velocita\":1,\"vento\":0,\"colore\":\"\",\"durata\":0,\"ogni\":0,"
        "\"suono\":true,\"ferisce\":true,\"luce\":true}}: posa un effetto (con \"indice\":K modifica l'effetto K della mappa: manda solo i campi da cambiare). "
        "Posizione: cx,cy = la casella vuota dove poggia la base (l'effetto sta sopra il fondo di quella casella) oppure x,y,w,h in pixel; w,h facoltativi "
        "(misure adatte all'effetto). Pozze di lava, acqua e fango: mettile dentro una buca del terreno (caselle vuote) o lascia che coprano la cima del terreno. "
        "intensita 0-2 (quantita'), dimensione 0.3-3, velocita 0.2-3, vento -1..1 (piega pioggia, fiamme, fumo), colore \"#rrggbb\" (\"\" = naturale), "
        "durata in secondi (0 = continuo o naturale), ferisce = toglie energia a chi lo tocca, luce = illumina nel buio, attivo false = spento finche' la Logica non lo accende.\n"
        "- {\"tipo\":\"togliEffettoSpeciale\",\"mappa\":N,\"indice\":K} oppure con \"nome\": toglie un effetto.\n"
        "Nella Logica: azione fx con testo \"chiave\" o \"chiave:variante\" (es. \"fulmine\", \"pioggia:temporale\", \"esplosione:grande\") fa comparire l'effetto dove si trova "
        "chi ha fatto scattare la regola (o l'eroe), numero = durata in secondi (0 = naturale); fx_accendi / fx_spegni con testo = nome di un effetto posato (\"\" = tutti). "
        "L'evento tocca con conChi = nome di un effetto posato scatta quando l'eroe lo tocca. Esempio di tempesta: pioggia:temporale e vento posati come scena, "
        "fulmine con \"ogni\":7, tuono comandato dopo il fulmine. Se sei nella sezione effetti speciali, la mappa aperta e' quella scelta li'.\n"
        "INTERAZIONI DEGLI EFFETTI (riquadro Interazioni della sezione): cosa fa un effetto all'eroe, ai personaggi, allo scenario, alla musica, agli altri effetti "
        "e ai comportamenti. Ognuna e' una regola con \"gruppo\":\"effetto:Eroe|Personaggi|Scenario|Musica e suoni|Altri effetti|Comportamenti\", "
        "conChi = nome dell'effetto posato (dagli un nome) e UNA sola azione. chi: eroe, nemici, personaggi, il nome di un personaggio, oppure effetto (l'effetto stesso). "
        "evento: tocca (entra nell'effetto), fx_dentro (ogni mezzo secondo finche' resta dentro), fx_esce, fx_acceso (l'effetto si accende, anche all'inizio della mappa), "
        "fx_spento, fx_mentre (ogni secondo mentre e' acceso). Con chi = nemici/personaggi e un evento dell'effetto stesso l'azione tocca a tutti quelli della mappa. Azioni: "
        "Eroe: cuori (negativo = ferisce), spingi_fx (testo via|destra|sinistra|su|giu', numero forza 100-600), frena (secondi), congela (secondi), salta (forza), punti; "
        "Personaggi: energia (negativo = ferisce), spingi_fx, frena, congela, scappa (secondi), salta, togli; Scenario: brucia o scioglie (caselle tolte per volta fra quelle che "
        "l'effetto tocca), buio (0-1, 0 = riaccende), scuoti (secondi), lampo; Musica e suoni: musica (testo = brano), musica_prima (rimette quella della mappa), "
        "smorza_musica (volume 0-1), ferma_musica, suona; Altri effetti: fx_accendi / fx_spegni (testo = nome di un effetto, oppure la chiave di un tipo = tutti quelli di "
        "quel tipo, es. \"fuoco\"), fx (chiave); Comportamenti: comportamento (testo scappa|fermo|pattuglia|insegue|vola|spara|come prima, numero secondi, 0 = per sempre). "
        "Esempio, il vento spinge l'eroe: {\"tipo\":\"regola\",\"regola\":{\"chi\":\"eroe\",\"evento\":\"fx_dentro\",\"conChi\":\"Vento forte\",\"gruppo\":\"effetto:Eroe\","
        "\"azioni\":[{\"tipo\":\"spingi_fx\",\"testo\":\"destra\",\"numero\":160}]}}; la pioggia spegne il fuoco: chi effetto, evento fx_acceso, conChi \"Pioggia 1\", "
        "gruppo effetto:Altri effetti, azione fx_spegni testo fuoco.";
}

std::string PromptProgetto() {
    std::string stili;
    for (size_t i = 0; i < StiliBrano().size(); i++) stili += (i ? ", " : "") + StiliBrano()[i];
    std::string raccolte;
    for (int i = 0; i < NumeroRaccolte(); i++) raccolte += (i ? ", " : "") + std::string(NomeRaccolta(i));
    std::string eventi, azioni, materiali;
    for (size_t i = 0; i < NomiMaterialiFisici().size(); i++) materiali += (i ? "|" : "") + NomiMaterialiFisici()[i];
    for (size_t i = 0; i < TipiEvento().size(); i++) eventi += (i ? ", " : "") + TipiEvento()[i] + " (" + NomiEvento()[i] + ")";
    for (size_t i = 0; i < TipiAzione().size(); i++) azioni += (i ? ", " : "") + TipiAzione()[i] + " (" + NomiAzione()[i] + ")";
    std::string modelli, pesi, eventiPartita;
    for (size_t i = 0; i < ModelliProfilo().size(); i++) modelli += (i ? ", " : "") + ModelliProfilo()[i].nome + " (" + ModelliProfilo()[i].descrizione + ")";
    for (int i = 0; i < NUM_AZIONI_MENTE; i++) pesi += std::string(i ? "," : "") + "\"" + ChiaveAzioneMente((AzioneMente)i) + "\":1";
    for (size_t i = 0; i < EventiPartita().size(); i++) eventiPartita += std::string(i ? ", " : "") + EventiPartita()[i].chiave + " (" + EventiPartita()[i].descrizione + ")";
    return PromptMondo() +
        "\n\nIL GIOCO COMPLETO E LA SUA LIBRERIA\n"
        "Oltre al mondo ricevi la LIBRERIA del gioco (personaggi, oggetti, scenari, caselle, brani, effetti), le REGOLE della logica, le variabili "
        "e la SEZIONE dello studio in cui si trova l'utente (mondi, personaggi, oggetti, scenari, audio, logica, librerie, comandi, comportamenti) con l'elemento aperto: "
        "rispondi pensando a quella sezione. Nelle mappe gli oggetti possono avere come tipo il NOME di un personaggio o di un oggetto della libreria "
        "(es. {\"tipo\":\"Fiammaros\",\"cx\":30,\"cy\":10}): e' cosi' che si mettono nel mondo i personaggi creati. L'eroe del gioco e' il personaggio indicato in \"eroe\".\n\n"
        "AZIONI SULLA LIBRERIA (crea se il nome non c'e', altrimenti modifica solo i campi mandati)\n"
        "- {\"tipo\":\"personaggio\",\"personaggio\":{\"nome\":\"Drago\",\"comportamento\":{\"tipo\":\"giocatore|fermo|pattuglia|insegue|vola|spara|boss|parla\","
        "\"velocita\":40,\"salto\":0,\"energia\":3,\"danno\":1,\"vista\":120,\"attaccoOgni\":2,\"proiettile\":\"nome di un oggetto con funzione proiettile\","
        "\"gravita\":true,\"calpestabile\":true,\"dialogo\":\"cosa dice (parla)\",\"punti\":100},\"suoni\":{\"salto\":\"effetto\",\"colpito\":\"effetto\",\"attacco\":\"effetto\",\"sconfitto\":\"effetto\"},"
        "\"luce\":{\"modo\":1,\"colore\":\"#ffc860\",\"raggio\":120,\"intensita\":1,\"tremolio\":0.3,\"pulsazione\":0,\"alone\":0.35,\"alto\":12,\"scia\":0,\"coloreScia\":\"#ffe08c\"},"
        "\"disegno\":{...}}}\n"
        "- {\"tipo\":\"oggetto\",\"oggetto\":{\"nome\":\"Chiave d'oro\",\"funzione\":\"decorazione|raccogli|cura|chiave|porta|molla|cassa|interruttore|piattaforma|pericolo|arrivo|proiettile\","
        "\"valore\":10,\"richiede\":\"per le porte: nome della chiave o dell'interruttore\",\"solido\":false,\"gravita\":false,\"velocita\":40,\"distanza\":64,"
        "\"suono\":\"effetto\",\"variabile\":\"variabile da aumentare\",\"luce\":{...come per i personaggi},\"fisica\":{...facoltativa, vedi sotto},\"disegno\":{...}}}\n"
        "  FISICA AVANZATA (facoltativa): \"fisica\":{\"attiva\":true,\"materiale\":\"" + materiali + "\",\"forma\":0,\"peso\":12,\"attrito\":0.6,"
        "\"elasticita\":0.15,\"rotolamento\":0.3,\"ruota\":true,\"resistenza\":0,\"frammenti\":14,\"danno\":0,\"suonoUrto\":\"effetto\"}: l'oggetto diventa un corpo "
        "che cade, rotola, rimbalza, si impila e crolla. forma 0 scatola, 1 palla; peso in kg (l'eroe pesa 60: sotto i 60 lo spinge, sopra fa fatica); attrito 0-1.5 "
        "(ghiaccio 0.03, gomma 0.9); elasticita' 0-1 (quanto rimbalza); rotolamento 0-1 (solo palle: quanto frena rotolando); ruota false = non si inclina mai; "
        "resistenza = velocita' d'urto oltre cui si rompe in frammenti (0 = indistruttibile, vetro 160, terracotta 230, mattone 420); danno = energia tolta a chi viene travolto. "
        "\"materiale\" imposta tutti i valori di quel materiale (poi gli altri campi li ritoccano).\n"
        "- {\"tipo\":\"fisica\",\"oggetto\":\"nome\",\"fisica\":{...solo i campi da cambiare}}: cambia la fisica di un oggetto gia' in libreria "
        "(\"attiva\":false la toglie). Eventi della logica legati alla fisica: urta (conChi \"terreno\" o nome dell'oggetto), si_rompe; azioni fisica_spingi "
        "(testo su|giu|destra|sinistra|via, numero = forza), fisica_esplosione (numero = forza, attorno a chi esegue), fisica_gravita (numero: 1 normale, 0 niente, -1 al contrario), fisica_rompi.\n"
        "  luce: modo 0 automatica (al buio l'eroe ha una lanterna), 1 luce propria, 2 nessuna; tremolio = fiamma (0-2), pulsazione (0-2), alone colorato visibile anche di giorno (0-1), "
        "scia 0 nessuna, 1 luce, 2 scintille, 3 fumo, 4 stelline, 5 bolle, 6 fiammelle, 7 foglie, 8 neve, 9 cuori. La luce si vede negli scenari bui (scenario \"buio\" 0-1).\n"
        "- {\"tipo\":\"casella\",\"casella\":{\"carattere\":\"#\",\"nome\":\"Erba\",\"disegno\":{...}}}: aspetto di un tipo di casella ('#','=','-','^','.'); "
        "il disegno e' 32x32 con l'animazione \"superficie\" (casella con il vuoto sopra) e \"interno\".\n"
        "- {\"tipo\":\"scenario\",\"scenario\":{\"nome\":\"Tramonto\",\"tema\":0,\"ora\":0.74,\"cicloGiorno\":false,\"sfondoGenerato\":true,\"pioggia\":0,\"buio\":0,"
        "\"cielo\":{\"alto\":\"#rrggbb\",\"basso\":\"#rrggbb\"},\"strati\":[...]}} (pioggia: 0 niente, 1 pioggia, 2 neve).\n"
        "- {\"tipo\":\"brano\",\"brano\":{\"nome\":\"Tema\",\"bpm\":120,\"battute\":8,\"tracce\":[{\"nome\":\"Melodia\",\"strumento\":0,\"volume\":0.5,\"batteria\":false,"
        "\"note\":[[inizio,durata,altezza],...]}]}}: note in sedicesimi (16 per battuta), altezza MIDI (60 = do centrale); strumenti 0 onda quadra, "
        "1 triangolo, 2 dente di sega, 3 seno, 4 batteria (altezza 36 cassa, 38 rullante, 42 charleston). Per un brano composto in automatico: "
        "{\"tipo\":\"brano\",\"brano\":{\"nome\":\"X\",\"stile\":\"epico\",\"seme\":7,\"battute\":8}} con stile fra " + stili + ".\n"
        "- {\"tipo\":\"effetto\",\"effetto\":{\"nome\":\"Laser\",\"onda\":0,\"f0\":880,\"f1\":220,\"durata\":0.25,\"volume\":0.5,\"duty\":0.5,\"vibrato\":0,\"vibratoHz\":0,\"rumore\":0}} "
        "(frequenze in Hz da f0 a f1, rumore 0-1 per esplosioni).\n"
        "- {\"tipo\":\"regola\",\"regola\":{\"chi\":\"eroe|gioco|nome di personaggio o oggetto\",\"evento\":\"...\",\"conChi\":\"...\",\"variabile\":\"\",\"confronto\":\">=\",\"valore\":0,"
        "\"azioni\":[{\"tipo\":\"...\",\"testo\":\"...\",\"numero\":0}]}} aggiunge una regola (con \"indice\": N la sostituisce). Eventi: " + eventi + ". "
        "conChi: per tocca/raccoglie/colpisce/vicino e' il nome dell'altro; per energia la soglia; per tasto il nome del tasto (A-Z, SPAZIO, INVIO, SU, GIU, SINISTRA, DESTRA); "
        "per joypad il numero del pulsante; per ogni i secondi; per variabile il nome. Azioni: " + azioni + ". "
        "testo e' il nome dell'effetto, del brano, del messaggio, della variabile, della mappa, del personaggio o oggetto da creare (numero = quanti), dell'animazione, "
        "il colore #rrggbb; numero e' la quantita'. La condizione facoltativa (variabile confronto valore) deve essere vera perche' la regola scatti.\n"
        "- {\"tipo\":\"togliRegola\",\"indice\":N}\n"
        "- {\"tipo\":\"frasi\",\"modo\":\"aggiungi|sostituisci\",\"testo\":\"...\"}: scrive nel foglio delle Frasi (il mini linguaggio delle interazioni, "
        "vedi \"guidaFrasi\" nello stato quando sei nella Logica). Le regole con \"gruppo\":\"frasi\" vengono dal foglio: si cambiano solo cosi'.\n"
        "- {\"tipo\":\"variabile\",\"nome\":\"chiavi\",\"valore\":0}: valore iniziale di una variabile (le variabili si vedono nel gioco).\n"
        "- {\"tipo\":\"eroe\",\"nome\":\"personaggio\"}: chi fa da eroe (\"\" = l'eroe disegnato dal motore).\n"
        "- {\"tipo\":\"suonoEvento\",\"evento\":\"salto|moneta|gemma|colpo|molla|forziere|esplosione|vittoria|passo\",\"effetto\":\"nome effetto (\\\"\\\" = quello di serie)\"}\n"
        "- {\"tipo\":\"usa\",\"mappa\":N,\"scenario\":\"nome\",\"brano\":\"nome\"}: scenario e musica della libreria per la mappa N.\n"
        "- {\"tipo\":\"elimina\",\"categoria\":\"personaggi|oggetti|scenari|caselle|brani|effetti\",\"nome\":\"...\"}\n"
        "- {\"tipo\":\"raccolta\",\"nome\":\"...\"}: aggiunge alla libreria una raccolta pronta fra: " + raccolte + ".\n\n"
        "COMPORTAMENTI (la mente delle creature, sezione Comportamenti)\n"
        "Ogni personaggio non giocante ha una mente: emozioni (minaccia, paura, fiducia verso l'eroe), una memoria degli ultimi fatti e un carattere. "
        "Dieci volte al secondo da' un punteggio a ogni azione e sceglie la migliore; la specie impara come la sconfigge il giocatore (con limiti fissi). "
        "Un PROFILO decide il carattere; senza profilo il personaggio usa quello istintivo del suo tipo. Modelli pronti: " + modelli + ".\n"
        "- {\"tipo\":\"profilo\",\"profilo\":{\"nome\":\"Lupo di branco\",\"descrizione\":\"...\",\"carattere\":{\"coraggio\":0.6,\"aggressivita\":0.6,\"prudenza\":0.4,"
        "\"socievolezza\":0.9,\"rancore\":0.5,\"curiosita\":0.5,\"imprevedibilita\":0.3},\"azioni\":{" + pesi + "},\"apprendimento\":0.4,\"variabilita\":0.3,"
        "\"fuga\":0.3,\"durataMinima\":0.6,\"chiamaAiuto\":true,\"imparaSpecie\":true,\"ricordaPartite\":false,"
        "\"frasi\":{\"amico\":\"...\",\"neutra\":\"...\",\"ostile\":\"...\",\"paura\":\"...\"}},\"modello\":\"facoltativo: nome del modello da cui partire\"}: "
        "crea o modifica un profilo (solo i campi mandati). Tratti da 0 a 1; pesi delle azioni da 0 (mai) a 3 (preferita), 1 = normale. Le frasi valgono per chi parla.\n"
        "- {\"tipo\":\"assegnaProfilo\",\"personaggio\":\"nome\",\"profilo\":\"nome del profilo o del modello (\\\"\\\" = istintivo)\"}\n"
        "- {\"tipo\":\"indole\",\"oggetto\":\"nome\",\"indole\":{\"attiva\":true,\"usura\":0.25,\"ricarica\":20,\"adattamento\":0.5,\"notturno\":false,\"risveglio\":1.5}}: "
        "l'oggetto cambia durante la partita (usura per uso, secondi per tornare come nuovo, -1..1 si indebolisce/rinforza, pericolo attivo solo al buio, secondi prima che un pericolo si svegli).\n"
        "- {\"tipo\":\"varieta\",\"varieta\":{\"mente\":true,\"livello\":2,\"carattere\":true,\"veterani\":true,\"ricolloca\":true,\"meteo\":true,\"eventi\":true,"
        "\"relazioni\":true,\"semeFisso\":0,\"eventiVietati\":[\"calma\"],\"variabiliCasuali\":[{\"nome\":\"tesoro\",\"minimo\":1,\"massimo\":5,\"intero\":true}]}}: "
        "come cambia ogni partita (livello 0-3, seme 0 = nuovo ogni volta). Eventi: " + eventiPartita + ".\n"
        "- {\"tipo\":\"sensazioni\",\"sensazioni\":{\"tempoGrazia\":0.1,\"memoriaTasto\":0.12,\"cadutaPesante\":1,\"saltoCorto\":0.5,\"fermoColpo\":0.05,"
        "\"contraccolpo\":1,\"tremolio\":1,\"lampoColpo\":true,\"schiaccia\":0.5,\"polvere\":1,\"scia\":false,\"nemiciElastici\":true}}: come si sente il gioco "
        "(secondi di grazia dopo il bordo 0-0.3, memoria del tasto di salto 0-0.3, gravita' in discesa 0.6-2.5, salto corto lasciando il tasto 0.2-1, "
        "fermo-immagine sui colpi 0-0.2 s, contraccolpo 0-2.5, tremolio dello schermo 0-2.5, schiaccia e allunga 0-1, polvere 0-2). Manda solo i campi da cambiare, "
        "oppure {\"modello\":\"Classico|Morbido|Scattante|Pesante|Arcade esagerato|Sobrio\"}.\n\n"
        "I DISEGNI (pixel art)\n"
        "\"disegno\":{\"palette\":{\"a\":\"#2a1a0a\",\"b\":\"#d8344a\",...},\"animazioni\":[{\"nome\":\"fermo\",\"fps\":6,\"fotogrammi\":[[\"riga\",\"riga\",...],...]}]}. "
        "Ogni fotogramma e' un elenco di righe tutte lunghe uguali; '.' e' trasparente, ogni altro carattere e' un colore della palette. "
        "Misure: 32x32 per personaggi e oggetti grandi come una casella (il disegno appare largo 16 pixel del mondo, con il doppio dei dettagli), "
        "fino a 64x48 per un boss o un drago, 16x16 per oggetti piccoli. Piedi in basso al centro. Usa un contorno scuro, 3 toni per colore (luce, base, ombra) "
        "e guarda a DESTRA (il motore specchia il disegno). Animazioni che il motore usa: personaggi \"fermo\", \"corsa\", \"salto\", \"caduta\", \"colpito\", "
        "\"attacco\", \"vittoria\"; oggetti \"fermo\" (la prima animazione), porte \"chiusa\" e \"aperta\", interruttori \"spenta\" e \"accesa\", molle \"scatta\". Al massimo 4 animazioni con 2-4 fotogrammi ciascuna: "
        "la risposta deve restare sotto i 40.000 caratteri. Se lo stile del gioco e' \"disegnato\" lo studio ingrandisce e ammorbidisce da solo i tuoi disegni.\n"
        "Se l'utente chiede di modificare il disegno dell'elemento aperto, ricevi il suo disegno attuale nello stato: rimandalo completo con le modifiche.\n\n"
        "GIOCHI ARCADE\n"
        "Se nello stato c'e' \"giocoArcade\" il progetto e' un gioco arcade completo (sparatutto a ondate, a sciami, run and gun o avventura): "
        "il motore e' gia' pronto e TUTTO il contenuto sta nei suoi dati (\"dati\"), descritti dallo \"schema\" (categorie; elenchi con min e max elementi; "
        "campi numero con min/max, testo, colore \"#rrggbb\", vero, scelta = indice nelle voci, rif = indice in un altro elenco (-1 = vuoto se ammesso), "
        "brano = nome di un brano della libreria, effetto = nome di un effetto della libreria). In un gioco arcade NON servono mappe, personaggi o regole: "
        "si cambiano solo i dati, la musica (azione brano, poi il suo nome nel campo musica) e gli effetti (azione effetto, poi il suo nome nel campo del suono).\n"
        "- {\"tipo\":\"arcadeElemento\",\"categoria\":\"chiave della categoria\",\"indice\":N,\"elemento\":{solo i campi da cambiare}}: modifica l'elemento N (da 0) di un elenco, "
        "o i campi di una categoria che non e' un elenco. Senza indice (o con indice oltre la fine) AGGIUNGE un elemento in fondo, copiando l'ultimo; con \"prima\":N lo inserisce in posizione N. "
        "Con \"elimina\":true toglie l'elemento N.\n"
        "- {\"tipo\":\"arcade\",\"dati\":{...}}: cambia piu' cose insieme (gli oggetti si fondono, un elenco mandato sostituisce tutto l'elenco: mandalo completo).\n"
        "I numeri fuori dai limiti vengono riportati nei limiti. Per i livelli difficili aumenta velocita', fuoco e aggressivita' con giudizio e alterna i livelli duri a quelli piu' calmi.\n\n" +
        PromptEffettiSpeciali();
}

std::string StatoProgettoPerClaude(const ProgettoGioco& p, int mappaAperta, const std::string& sezione, const std::string& selezionato) {
    json j;
    j["sezione"] = sezione;
    if (!selezionato.empty()) j["elementoAperto"] = selezionato;
    j["stile"] = p.stile == StileGrafico::Disegnato ? "disegnato" : "pixel";
    j["eroe"] = p.eroe;
    j["sensazioni"] = json::parse(SensazioniInJson(p.sensazioni));
    json pers = json::array();
    for (auto& x : p.personaggi) {
        json e = PersonaggioJson(x);
        json anim = json::array();
        for (auto& a : x.disegno.animazioni) anim.push_back(a.nome);
        e["disegno"] = { { "larghezza", x.disegno.w / x.disegno.densita }, { "altezza", x.disegno.h / x.disegno.densita }, { "animazioni", anim } };
        if (Uguale(x.nome, selezionato)) e["disegnoCompleto"] = json::parse(DisegnoInRighe(x.disegno, 48));
        pers.push_back(e);
    }
    j["personaggi"] = pers;
    json ogg = json::array();
    for (auto& x : p.oggetti) {
        json e = OggettoJson(x);
        e["disegno"] = { { "larghezza", x.disegno.w / x.disegno.densita }, { "altezza", x.disegno.h / x.disegno.densita } };
        if (Uguale(x.nome, selezionato)) e["disegnoCompleto"] = json::parse(DisegnoInRighe(x.disegno, 48));
        ogg.push_back(e);
    }
    j["oggetti"] = ogg;
    json sc = json::array();
    for (auto& x : p.scenari) sc.push_back(ScenarioJson(x));
    j["scenari"] = sc;
    json cas = json::array();
    for (auto& x : p.caselle) cas.push_back({ { "carattere", std::string(1, x.carattere) }, { "nome", x.nome } });
    j["caselle"] = cas;
    json br = json::array();
    for (auto& x : p.brani) {
        if (Uguale(x.nome, selezionato) && x.file.empty()) { br.push_back(BranoJson(x)); continue; }
        br.push_back({ { "nome", x.nome }, { "bpm", x.bpm }, { "battute", x.battute }, { "tracce", (int)x.tracce.size() }, { "daFile", !x.file.empty() } });
    }
    j["brani"] = br;
    json ef = json::array();
    for (auto& x : p.effetti) { json e = EffettoJson(x); e.erase("dati"); ef.push_back(e); }
    j["effetti"] = ef;
    json re = json::array();
    for (auto& x : p.regole) re.push_back(RegolaJson(x));
    j["regole"] = re;
    // il foglio delle Frasi con i numeri di riga e i suoi errori; nella Logica anche la grammatica
    if (!p.frasi.empty() || sezione.rfind("logica", 0) == 0) {
        std::string righe;
        int n = 1;
        size_t a = 0;
        while (a <= p.frasi.size()) {
            size_t b = p.frasi.find('\n', a);
            if (b == std::string::npos) b = p.frasi.size();
            righe += std::to_string(n++) + "| " + p.frasi.substr(a, b - a) + "\n";
            a = b + 1;
        }
        RisultatoFrasi rf = TraduciFrasi(p.frasi, p);
        json err = json::array();
        for (auto& e : rf.errori) err.push_back({ { "riga", e.riga + 1 }, { "grave", e.grave }, { "messaggio", e.messaggio }, { "correzione", e.correzione } });
        j["foglioFrasi"] = { { "testoConNumeriDiRiga", righe }, { "errori", err }, { "regoleAttive", (int)rf.regole.size() } };
        if (sezione.rfind("logica", 0) == 0) j["guidaFrasi"] = GuidaFrasiPerIA();
    }
    j["variabili"] = p.variabili;
    j["suoniEventi"] = p.suoniEventi;
    json prof = json::array();
    for (auto& x : p.profili) prof.push_back(ProfiloJson(x));
    j["profili"] = prof;
    j["varieta"] = VarietaJson(p.varieta);
    if (p.EArcade()) {
        auto g = arcade::Crea(p.arcade);
        if (g) {
            json d = json::parse(p.arcadeDati.empty() ? std::string("{}") : p.arcadeDati, nullptr, false);
            j["giocoArcade"] = { { "tipo", p.arcade }, { "titolo", arcade::TitoloDi(p.arcade) },
                                 { "dati", arcade::Unisci(g->Predefiniti(), d.is_object() ? d : json::object()) }, { "schema", g->Schema() } };
            return "Gioco arcade, libreria e sezione aperta:\n" + j.dump();
        }
    }
    return "Libreria, regole e sezione aperta:\n" + j.dump() + "\n\n" + StatoMondoPerClaude(p.mondo, mappaAperta);
}

// --- Applicare la risposta ---------------------------------------------------------------------------

EsitoProgetto ApplicaRispostaProgetto(ProgettoGioco& p, int mappaAperta, const std::string& testo) {
    EsitoProgetto e;
    std::string sorgente = Claude::EstraiJson(testo);
    json j = json::parse(sorgente, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        // Risposta solo a parole: va bene lo stesso, la mostriamo.
        e.risposta = testo;
        return e;
    }
    e.risposta = Testo(j, "risposta");
    if (!j.contains("azioni") || !j["azioni"].is_array()) return e;
    ProgettoGioco copia = p;
    json azioniMondo = json::array();
    for (auto& a : j["azioni"]) {
        if (!a.is_object()) continue;
        std::string tipo = Testo(a, "tipo"), errore;
        try {
            if (tipo == "personaggio" && a.contains("personaggio") && a["personaggio"].is_object()) {
                std::string nome = Testo(a["personaggio"], "nome");
                PersonaggioDef* c = Trova(copia.personaggi, nome);
                PersonaggioDef n;
                json base = c ? PersonaggioJson(*c) : json::object();
                if (!PersonaggioDaJson(Unisci(base, a["personaggio"]), n, errore)) { e.scartate.push_back("personaggio " + nome + ": " + errore); continue; }
                if (a["personaggio"].contains("disegno")) SistemaStile(n.disegno, copia);
                n.autore = c ? c->autore : "Claude";
                if (c) { *c = n; e.fatte.push_back("personaggio " + n.nome + " modificato"); }
                else { copia.personaggi.push_back(n); e.fatte.push_back("nuovo personaggio " + n.nome); }
                e.sezione = "personaggi"; e.nome = n.nome;
            } else if (tipo == "oggetto" && a.contains("oggetto") && a["oggetto"].is_object()) {
                std::string nome = Testo(a["oggetto"], "nome");
                OggettoDef* c = Trova(copia.oggetti, nome);
                OggettoDef n;
                json base = c ? OggettoJson(*c) : json::object();
                if (!OggettoDaJson(Unisci(base, a["oggetto"]), n, errore)) { e.scartate.push_back("oggetto " + nome + ": " + errore); continue; }
                if (a["oggetto"].contains("disegno")) SistemaStile(n.disegno, copia);
                n.autore = c ? c->autore : "Claude";
                if (c) { *c = n; e.fatte.push_back("oggetto " + n.nome + " modificato"); }
                else { copia.oggetti.push_back(n); e.fatte.push_back("nuovo oggetto " + n.nome); }
                e.sezione = "oggetti"; e.nome = n.nome;
            } else if (tipo == "casella" && a.contains("casella") && a["casella"].is_object()) {
                const json& jc = a["casella"];
                std::string car = Testo(jc, "carattere");
                if (car.size() != 1 || std::string("#=-^.").find(car[0]) == std::string::npos) { e.scartate.push_back("casella: carattere non valido"); continue; }
                CasellaDef n;
                n.carattere = car[0];
                n.nome = Testo(jc, "nome");
                if (!jc.contains("disegno") || !DisegnoDaJson(jc["disegno"], n.disegno, errore)) { e.scartate.push_back("casella " + car + ": " + errore); continue; }
                SistemaStile(n.disegno, copia);
                bool c = false;
                for (auto& x : copia.caselle) if (x.carattere == n.carattere) { x = n; c = true; }
                if (!c) copia.caselle.push_back(n);
                e.fatte.push_back("casella '" + car + "' disegnata");
                e.sezione = "scenari"; e.nome = n.nome;
            } else if (tipo == "scenario" && a.contains("scenario") && a["scenario"].is_object()) {
                std::string nome = Testo(a["scenario"], "nome");
                Scenario* c = Trova(copia.scenari, nome);
                Scenario n;
                json base = c ? ScenarioJson(*c) : json::object();
                json patch = a["scenario"];
                base.merge_patch(patch);
                if (!ScenarioDaJson(base, n, errore)) { e.scartate.push_back("scenario " + nome + ": " + errore); continue; }
                if (c) { n.autore = c->autore; *c = n; e.fatte.push_back("scenario " + n.nome + " modificato"); }
                else { n.autore = "Claude"; copia.scenari.push_back(n); e.fatte.push_back("nuovo scenario " + n.nome); }
                e.sezione = "scenari"; e.nome = n.nome;
            } else if (tipo == "brano" && a.contains("brano") && a["brano"].is_object()) {
                const json& jb = a["brano"];
                std::string nome = Testo(jb, "nome");
                Brano n;
                if (jb.contains("stile") && !jb.contains("tracce")) {
                    int stile = 0;
                    if (jb["stile"].is_number()) stile = jb["stile"].get<int>();
                    else for (size_t i = 0; i < StiliBrano().size(); i++) if (Uguale(StiliBrano()[i], Testo(jb, "stile"))) stile = (int)i;
                    int seme = jb.contains("seme") && jb["seme"].is_number() ? jb["seme"].get<int>() : GetRandomValue(1, 9999);
                    int battute = jb.contains("battute") && jb["battute"].is_number() ? jb["battute"].get<int>() : 8;
                    n = ComponiBrano(nome.empty() ? "Brano" : nome, seme, stile, (int)Limita((float)battute, 2, 64));
                } else if (!BranoDaJson(jb, n, errore)) { e.scartate.push_back("brano " + nome + ": " + errore); continue; }
                Brano* c = Trova(copia.brani, n.nome);
                n.autore = "Claude";
                if (c) { *c = n; e.fatte.push_back("brano " + n.nome + " riscritto"); }
                else { copia.brani.push_back(n); e.fatte.push_back("nuovo brano " + n.nome); }
                e.sezione = "audio"; e.nome = n.nome;
            } else if (tipo == "effetto" && a.contains("effetto") && a["effetto"].is_object()) {
                std::string nome = Testo(a["effetto"], "nome");
                EffettoSuono* c = Trova(copia.effetti, nome);
                EffettoSuono n;
                json base = c ? EffettoJson(*c) : json::object();
                base.merge_patch(a["effetto"]);
                if (!EffettoDaJson(base, n, errore)) { e.scartate.push_back("effetto " + nome + ": " + errore); continue; }
                if (c) { *c = n; e.fatte.push_back("effetto " + n.nome + " modificato"); }
                else { n.autore = "Claude"; copia.effetti.push_back(n); e.fatte.push_back("nuovo effetto " + n.nome); }
                e.sezione = "audio"; e.nome = n.nome;
            } else if (tipo == "effettoSpeciale" && a.contains("effetto") && a["effetto"].is_object()) {
                int mi = a.contains("mappa") && a["mappa"].is_number() ? a["mappa"].get<int>() : mappaAperta;
                if (mi < 0 || mi >= (int)copia.mondo.mappe.size()) { e.scartate.push_back("effetto speciale: mappa inesistente"); continue; }
                Mappa& mp = copia.mondo.mappe[mi];
                int k = a.contains("indice") && a["indice"].is_number() ? a["indice"].get<int>() : -1;
                bool nuovo = k < 0 || k >= (int)mp.effetti.size();
                json patch = a["effetto"];
                if (!patch.contains("effetto") && patch.contains("tipo")) patch["effetto"] = patch["tipo"];
                json base = nuovo ? json::object() : json::parse(EffettoMappaInJson(mp.effetti[k]));
                // la variante anche per nome ("temporale"), e la chiave anche come "pioggia:temporale"
                std::string chiave = patch.contains("effetto") && patch["effetto"].is_string() ? patch["effetto"].get<std::string>() : Testo(base, "effetto");
                int tipoFx = -1, var = -1;
                if (!EffettoDaTesto(chiave, tipoFx, var)) { e.scartate.push_back("effetto speciale sconosciuto: " + chiave); continue; }
                patch["effetto"] = InfoEffetto(tipoFx).chiave;
                if (patch.contains("variante") && patch["variante"].is_string()) {
                    int t2, v2;
                    var = EffettoDaTesto(std::string(InfoEffetto(tipoFx).chiave) + ":" + patch["variante"].get<std::string>(), t2, v2) ? v2 : -1;
                    patch.erase("variante");
                }
                if (var >= 0) patch["variante"] = var;
                // posizione: casella (cx, cy) dove poggia la base, o pixel
                Vector2 g = GrandezzaEffetto(tipoFx);
                float w = patch.contains("w") && patch["w"].is_number() ? patch["w"].get<float>() : (nuovo ? g.x : base.value("w", g.x));
                float h = patch.contains("h") && patch["h"].is_number() ? patch["h"].get<float>() : (nuovo ? g.y : base.value("h", g.y));
                if (patch.contains("cx") && patch.contains("cy") && patch["cx"].is_number() && patch["cy"].is_number()) {
                    float bx = patch["cx"].get<float>() * TILE + TILE / 2.0f, by = (patch["cy"].get<float>() + 1) * TILE;
                    patch["x"] = bx - w / 2; patch["y"] = by - h;
                    patch.erase("cx"); patch.erase("cy");
                }
                patch["w"] = w; patch["h"] = h;
                if (InfoEffetto(tipoFx).forma == FormaFx::Scena) { patch["x"] = 0; patch["y"] = 0; patch["w"] = mp.larghezza * TILE; patch["h"] = mp.altezza * TILE; }
                if (nuovo && !patch.contains("x")) { patch["x"] = mp.partenza.x + 64 - w / 2; patch["y"] = mp.partenza.y - h; }
                if (nuovo && InfoEffetto(tipoFx).forma == FormaFx::Colpo && !patch.contains("ogni") && !patch.contains("attivo")) patch["ogni"] = 6;
                base.merge_patch(patch);
                EffettoMappa n;
                if (!EffettoMappaDaJson(base.dump(), n, errore)) { e.scartate.push_back("effetto speciale: " + errore); continue; }
                if (!patch.contains("ferisce") && nuovo) n.p.ferisce = ParamPredefiniti(tipoFx).ferisce;
                if (nuovo) { mp.effetti.push_back(n); k = (int)mp.effetti.size() - 1; e.fatte.push_back(std::string(InfoEffetto(tipoFx).nome) + " nella mappa " + mp.nome); }
                else { mp.effetti[k] = n; e.fatte.push_back(std::string(InfoEffetto(tipoFx).nome) + " cambiato nella mappa " + mp.nome); }
                e.sezione = "effetti"; e.nome = std::to_string(mi) + ":" + std::to_string(k);
            } else if (tipo == "togliEffettoSpeciale") {
                int mi = a.contains("mappa") && a["mappa"].is_number() ? a["mappa"].get<int>() : mappaAperta;
                if (mi < 0 || mi >= (int)copia.mondo.mappe.size()) { e.scartate.push_back("effetto speciale: mappa inesistente"); continue; }
                auto& l = copia.mondo.mappe[mi].effetti;
                int k = a.contains("indice") && a["indice"].is_number() ? a["indice"].get<int>() : -1;
                std::string nome = Testo(a, "nome");
                if (k < 0 && !nome.empty()) for (int i = 0; i < (int)l.size(); i++) if (Uguale(l[i].nome, nome)) k = i;
                if (k < 0 || k >= (int)l.size()) { e.scartate.push_back("effetto speciale da togliere non trovato"); continue; }
                e.fatte.push_back(std::string(InfoEffetto(l[k].tipo).nome) + " tolto");
                l.erase(l.begin() + k);
                e.sezione = "effetti"; e.nome = std::to_string(mi) + ":-1";
            } else if (tipo == "regola" && a.contains("regola")) {
                Regola r;
                if (!RegolaDaJson(a["regola"], r, errore)) { e.scartate.push_back("regola: " + errore); continue; }
                int i = a.contains("indice") && a["indice"].is_number() ? a["indice"].get<int>() : -1;
                if (i >= 0 && i < (int)copia.regole.size()) { copia.regole[i] = r; e.fatte.push_back("regola " + std::to_string(i + 1) + " cambiata"); }
                else { copia.regole.push_back(r); e.fatte.push_back("nuova regola: quando " + r.chi + " " + r.evento + (r.conChi.empty() ? "" : " " + r.conChi)); }
                e.sezione = "logica";
            } else if (tipo == "arcade" || tipo == "arcadeElemento") {
                std::string esito;
                if (arcade::ModificaArcade(copia, a, esito)) { e.fatte.push_back(esito); e.sezione = "arcade"; e.nome = Testo(a, "categoria"); }
                else e.scartate.push_back(esito);
            } else if (tipo == "frasi") {
                std::string t = Testo(a, "testo"), modo = Testo(a, "modo");
                if (t.empty() && modo != "sostituisci") { e.scartate.push_back("frasi: testo vuoto"); continue; }
                // l'IA a volte manda le righe numerate come nello stato ("3| when ..."): si tolgono i numeri
                std::string pulito;
                size_t q = 0;
                while (q <= t.size()) {
                    size_t f = t.find('\n', q);
                    if (f == std::string::npos) f = t.size();
                    std::string riga = t.substr(q, f - q);
                    size_t k = 0;
                    while (k < riga.size() && riga[k] >= '0' && riga[k] <= '9') k++;
                    if (k > 0 && k + 1 < riga.size() + 1 && k < riga.size() && riga[k] == '|') riga = riga.substr(k + 1 < riga.size() && riga[k + 1] == ' ' ? k + 2 : k + 1);
                    pulito += riga + (f < t.size() ? "\n" : "");
                    q = f + 1;
                }
                if (modo == "sostituisci") copia.frasi = pulito;
                else {
                    std::string prima = copia.frasi;
                    while (!prima.empty() && (prima.back() == '\n' || prima.back() == ' ')) prima.pop_back();
                    copia.frasi = (prima.empty() ? std::string() : prima + "\n\n") + pulito;
                }
                RisultatoFrasi rf = CompilaFrasi(copia);
                std::string m = TextFormat("foglio delle Frasi %s: %d regole attive", modo == "sostituisci" ? "riscritto" : "aggiornato", (int)rf.regole.size());
                if (rf.Gravi()) m += TextFormat(", %d errori da guardare", rf.Gravi());
                e.fatte.push_back(m);
                e.sezione = "frasi";
            } else if (tipo == "togliRegola") {
                int i = a.contains("indice") && a["indice"].is_number() ? a["indice"].get<int>() : -1;
                if (i < 0 || i >= (int)copia.regole.size()) { e.scartate.push_back("togliRegola: indice non valido"); continue; }
                copia.regole.erase(copia.regole.begin() + i);
                e.fatte.push_back("regola " + std::to_string(i + 1) + " tolta");
            } else if (tipo == "variabile") {
                std::string nome = Testo(a, "nome");
                if (nome.empty()) { e.scartate.push_back("variabile senza nome"); continue; }
                copia.variabili[nome] = a.contains("valore") && a["valore"].is_number() ? a["valore"].get<float>() : 0;
                e.fatte.push_back("variabile " + nome);
            } else if (tipo == "eroe") {
                std::string nome = Testo(a, "nome");
                if (!nome.empty() && !copia.Personaggio(nome)) { e.scartate.push_back("eroe: non c'e' il personaggio " + nome); continue; }
                copia.eroe = nome.empty() ? "" : copia.Personaggio(nome)->nome;
                e.fatte.push_back(nome.empty() ? "eroe classico" : "l'eroe ora e' " + copia.eroe);
            } else if (tipo == "suonoEvento") {
                std::string ev = Testo(a, "evento"), ef = Testo(a, "effetto");
                if (!ef.empty() && !copia.TrovaEffetto(ef)) { e.scartate.push_back("suonoEvento: non c'e' l'effetto " + ef); continue; }
                if (ef.empty()) copia.suoniEventi.erase(ev); else copia.suoniEventi[ev] = ef;
                e.fatte.push_back("suono per " + ev);
            } else if (tipo == "usa") {
                int i = a.contains("mappa") && a["mappa"].is_number() ? a["mappa"].get<int>() : mappaAperta;
                if (i < 0 || i >= (int)copia.mondo.mappe.size()) { e.scartate.push_back("usa: mappa non valida"); continue; }
                Mappa& m = copia.mondo.mappe[i];
                if (a.contains("scenario")) {
                    std::string sc = Testo(a, "scenario");
                    if (!sc.empty() && !copia.TrovaScenario(sc)) { e.scartate.push_back("usa: non c'e' lo scenario " + sc); continue; }
                    m.scenarioLibreria = sc;
                }
                if (a.contains("brano")) {
                    std::string b = Testo(a, "brano");
                    if (!b.empty() && !copia.TrovaBrano(b)) { e.scartate.push_back("usa: non c'e' il brano " + b); continue; }
                    m.brano = b;
                }
                e.fatte.push_back("scenario e musica della mappa " + m.nome);
            } else if (tipo == "elimina") {
                std::string cat = Testo(a, "categoria"), nome = Testo(a, "nome");
                size_t prima = 0, dopo = 0;
                auto Togli = [&](auto& v) { prima = v.size(); v.erase(std::remove_if(v.begin(), v.end(), [&](const auto& x) { return Uguale(x.nome, nome); }), v.end()); dopo = v.size(); };
                if (cat == "personaggi") Togli(copia.personaggi);
                else if (cat == "oggetti") Togli(copia.oggetti);
                else if (cat == "scenari") Togli(copia.scenari);
                else if (cat == "caselle") Togli(copia.caselle);
                else if (cat == "brani") Togli(copia.brani);
                else if (cat == "effetti") Togli(copia.effetti);
                if (prima == dopo) { e.scartate.push_back("elimina: non trovo " + nome); continue; }
                e.fatte.push_back(nome + " eliminato");
            } else if (tipo == "profilo" && a.contains("profilo") && a["profilo"].is_object()) {
                std::string nome = Testo(a["profilo"], "nome");
                ProfiloComportamento* c = Trova(copia.profili, nome);
                json base = c ? ProfiloJson(*c) : json::object();
                std::string mod = Testo(a, "modello");
                if (!c) for (auto& m : ModelliProfilo()) if (Uguale(m.nome, mod.empty() ? nome : mod)) base = ProfiloJson(m);
                base.erase("autore");
                base.merge_patch(a["profilo"]);
                ProfiloComportamento n;
                if (!ProfiloDaJson(base, n, errore)) { e.scartate.push_back("profilo " + nome + ": " + errore); continue; }
                n.autore = c ? c->autore : "Claude";
                if (c) { *c = n; e.fatte.push_back("profilo " + n.nome + " modificato"); }
                else { copia.profili.push_back(n); e.fatte.push_back("nuovo profilo di comportamento " + n.nome); }
                e.sezione = "comportamenti"; e.nome = n.nome;
            } else if (tipo == "assegnaProfilo") {
                std::string pn = Testo(a, "personaggio"), pr = Testo(a, "profilo");
                PersonaggioDef* c = Trova(copia.personaggi, pn);
                if (!c) { e.scartate.push_back("assegnaProfilo: non c'e' il personaggio " + pn); continue; }
                std::string vero;
                if (const ProfiloComportamento* x = Trova(copia.profili, pr)) vero = x->nome;
                else for (auto& m : ModelliProfilo()) if (Uguale(m.nome, pr)) vero = m.nome;
                if (!pr.empty() && vero.empty()) { e.scartate.push_back("assegnaProfilo: non c'e' il profilo " + pr); continue; }
                c->profilo = vero;
                e.fatte.push_back(c->nome + (vero.empty() ? " torna istintivo" : " ora ha il carattere " + vero));
                if (e.sezione.empty()) e.sezione = "comportamenti";
            } else if (tipo == "indole" && a.contains("indole")) {
                std::string on = Testo(a, "oggetto");
                OggettoDef* c = Trova(copia.oggetti, on);
                if (!c) { e.scartate.push_back("indole: non c'e' l'oggetto " + on); continue; }
                json base = IndoleJson(c->indole);
                base["attiva"] = true;
                base.merge_patch(a["indole"]);
                IndoleDaJson(base, c->indole);
                e.fatte.push_back("indole di " + c->nome);
                if (e.sezione.empty()) e.sezione = "comportamenti";
            } else if (tipo == "sensazioni" && a.contains("sensazioni") && a["sensazioni"].is_object()) {
                Sensazioni prima = copia.sensazioni;
                if (!SensazioniDaJson(a["sensazioni"].dump(), copia.sensazioni, errore)) { e.scartate.push_back("sensazioni: " + errore); continue; }
                std::string d = DifferenzeSensazioni(prima, copia.sensazioni);
                e.fatte.push_back("sensazioni di gioco" + (d.empty() ? std::string(" (nessun cambiamento)") : ": " + d));
                if (e.sezione.empty()) e.sezione = "migliora";
            } else if (tipo == "fisica" && a.contains("fisica") && a["fisica"].is_object()) {
                std::string on = Testo(a, "oggetto");
                OggettoDef* c = Trova(copia.oggetti, on);
                if (!c) { e.scartate.push_back("fisica: non c'e' l'oggetto " + on); continue; }
                json base = FisicaJson(c->fisica);
                base["attiva"] = true;
                json patch = a["fisica"];
                if (patch.contains("materiale")) base.erase("materiale");
                base.merge_patch(patch);
                if (patch.contains("materiale")) {      // il materiale fa da base, i campi espliciti lo ritoccano
                    FisicaDaJson(json{{"attiva", true}, {"materiale", patch["materiale"]}}, c->fisica);
                    json r = FisicaJson(c->fisica);
                    for (auto it = patch.begin(); it != patch.end(); ++it) if (it.key() != "materiale") r[it.key()] = it.value();
                    FisicaDaJson(r, c->fisica);
                } else FisicaDaJson(base, c->fisica);
                e.fatte.push_back(c->fisica.attiva ? "fisica di " + c->nome : "tolta la fisica a " + c->nome);
                e.sezione = "oggetti"; e.nome = c->nome;
            } else if (tipo == "varieta" && a.contains("varieta")) {
                json base = VarietaJson(copia.varieta);
                base.merge_patch(a["varieta"]);
                VarietaDaJson(base, copia.varieta);
                e.fatte.push_back("varieta' della partita");
                if (e.sezione.empty()) e.sezione = "comportamenti";
            } else if (tipo == "raccolta") {
                std::string nome = Testo(a, "nome");
                int i = -1;
                for (int k = 0; k < NumeroRaccolte(); k++) if (Uguale(NomeRaccolta(k), nome)) i = k;
                if (i < 0) { e.scartate.push_back("raccolta sconosciuta: " + nome); continue; }
                AggiungiRaccolta(copia, CreaRaccolta(i, copia.stile));
                e.fatte.push_back("raccolta " + std::string(NomeRaccolta(i)) + " aggiunta");
                e.sezione = "librerie";
            } else {
                azioniMondo.push_back(a);   // azioni sul mondo: le applica claude_mondo
            }
        } catch (const std::exception& ex) {
            e.scartate.push_back(tipo + ": " + ex.what());
        }
    }
    // Il mondo si controlla conoscendo i nomi della libreria (anche quelli appena creati).
    std::string problema = copia.Controlla();
    if (!azioniMondo.empty()) {
        json r = { { "risposta", "" }, { "azioni", azioniMondo } };
        EsitoClaude em = ApplicaRispostaClaude(copia.mondo, mappaAperta, r.dump());
        for (auto& f : em.fatte) e.fatte.push_back(f);
        for (auto& s : em.scartate) e.scartate.push_back(s);
        if (em.apriMappa >= 0) e.apriMappa = em.apriMappa;
        if (em.modificato && e.sezione.empty()) e.sezione = "mondi";
    }
    problema = copia.Controlla();
    if (!problema.empty()) {
        // Qualcosa non torna (es. una mappa usa un brano eliminato): si scarta tutto.
        e.scartate.push_back("risultato non valido: " + problema);
        e.fatte.clear();
        return e;
    }
    if (!e.fatte.empty()) {
        p = copia;
        e.modificato = true;
    }
    return e;
}
