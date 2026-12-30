# Manuale d'uso - Studio Videogiochi

Studio Videogiochi di **Mario Petramale - Elvantis**. Questo manuale spiega come creare un gioco 2D
dall'inizio alla fine: dal primo disegno all'eseguibile da regalare o vendere.

> **Versione completa (16/12/2026)**: in un solo programma ci sono tutte le novità -
> il quinto gioco arcade *Agente Lince* (cap. 15), la **fisica avanzata** (cap. 5c),
> **Prova e migliora** con sensazioni, controllo dei livelli e robot collaudatore (cap. 7d)
> e le **Frasi**, il mini linguaggio delle interazioni (cap. 8b), che ora conosce anche le parole della fisica.

## 1. Primo avvio

1. Avvia `bin\StudioVideogiochi.exe` (non serve installare niente), oppure compila con Dev-C++ (vedi sotto).
2. Compare il logo Elvantis; quando in basso appare la scritta **"Premi un tasto o fai clic per continuare"**,
   premi un tasto qualsiasi o un pulsante del mouse e si apre l'**officina** sulla pagina **Home**.
   L'exe ha la sua **icona** (un joypad con le stelline, nei colori Elvantis): la vedi in Esplora risorse,
   sulla barra delle applicazioni e nella finestra. Se Windows mostra ancora quella vecchia, è solo la sua
   memoria delle icone: rinomina o sposta l'exe e torna normale.
3. Lo studio riapre l'ultimo gioco su cui hai lavorato; la prima volta ne crea uno nuovo ("Il mio gioco", platform, pixel art fine).

**Compilare con Dev-C++** (serve solo se vuoi modificare il codice; l'exe pronto c'è già):
1. Usa **Embarcadero Dev-C++ 6.3** (gratuito), che contiene il compilatore **TDM-GCC 9.2 a 64 bit**.
   Il vecchio Dev-C++ 5.11 ha TDM-GCC 4.9, che non capisce il C++17 usato dallo studio: con quello non compila.
2. Scompatta i sorgenti in una cartella **senza spazi né accenti** nel percorso, es. `C:\Studio\VIDEOGAMES`.
3. Apri il file `StudioVideogiochi.dev` (File → Apri progetto).
4. In alto, nella tendina del compilatore, scegli **TDM-GCC 9.2.0 64-bit Release**.
5. Menu **Esegui → Ricompila tutto** (Ctrl+F11). La prima volta ci vogliono alcuni minuti (compila anche raylib).
6. L'exe compare in `bin\StudioVideogiochi.exe`. Se compare un errore, copia le prime righe rosse della scheda
   *Compilatore* in basso e incollale a Claude.

Per farti aiutare da un'intelligenza artificiale: menu **Gioco → Intelligenza artificiale (IA)…** (oppure il
pulsante **IA** in cima alla chat). Puoi scegliere **Claude** (a pagamento, chiave API di Anthropic) oppure
**IA gratuite**: sul tuo computer senza internet (Ollama, LM Studio, Jan, llama.cpp…) o su internet con una
chiave gratuita (Google Gemini, Groq, OpenRouter, Mistral). Vedi il capitolo 12.
Le chiavi restano solo accanto allo studio (`claude_chiave.txt`, `ia_impostazioni.json`) e non finiscono mai dentro i giochi creati.

## 2. Com'è fatta l'officina

- **Barra dei menu**: il menu **Gioco** è sempre presente; accanto ci sono i menu della sezione aperta e **Aiuto**.
  In alto a destra lo stato dell'IA scelta (per esempio "Ollama (qwen3:4b) pronto"), la **nota** (musica dello studio, F7) e l'altoparlante (clic o F8 per spegnere tutto l'audio).

**Musica dello studio**: è spenta di serie. La nota in alto a destra, il tasto F7 o il menu Gioco → Musica dello studio
la accendono o la spengono. Gli effetti sonori restano attivi, e la musica suona comunque quando provi il gioco (F5)
o ascolti un brano nella sezione Audio. I giochi creati hanno la loro musica, regolabile dal menu Opzioni del gioco.
- **Schede delle sezioni**: Home, Mondi, Personaggi, Oggetti, Scenari, Audio, Logica, Librerie, Comandi, Comportamenti
  (anche con **Alt+1 … Alt+9**). A destra **Prova F5** e **Crea .exe**.
- **Chat dell'IA** a destra (F2 la apre o la chiude, F3 porta il cursore nella chat). In cima alla chat il nome
  dell'IA in uso e il pulsante **IA** per cambiarla.
- **Aiuto sui pulsanti**: fermati con il mouse su un pulsante, una scelta, un campo o una casella della tavolozza
  e dopo un attimo compare un riquadro che spiega a cosa serve. Vale in tutte le sezioni. Se il nome di una scelta
  è troppo lungo e si vede accorciato con "...", il riquadro lo mostra per intero.

### Il menu Gioco

| Voce | Tasto | Cosa fa |
| --- | --- | --- |
| Nuovo gioco | Ctrl+N | Sceglie genere (platform, open world, sparatutto, avventura, labirinto, puzzle), stile grafico e titolo |
| Apri | Ctrl+O | Apre un `.gioco` salvato o uno dei mondi d'esempio |
| Salva gioco | Ctrl+S | Salva in `giochi\<titolo>.gioco` |
| Salva con nome | Ctrl+Maiusc+S | Salva una copia con un nome nuovo |
| Prova il gioco | F5 | Gioca subito; Esc o F5 torna all'officina, R ricomincia, F1 mostra le collisioni, **F7 musica** e **F6 effetti sonori** si spengono separatamente (anche con i pulsanti in basso a destra) |
| Crea il gioco .exe | Ctrl+E | Crea l'eseguibile accanto allo studio |
| Stile grafico | | Passa da **pixel art fine** a **disegnato in alta definizione** (e viceversa) |
| Annulla / Ripeti | Ctrl+Z / Ctrl+Y | Vale anche per le modifiche fatte da Claude |
| Musica dello studio | F7 | Accende o spegne la musica di sottofondo dello studio (spenta di serie) |
| Intelligenza artificiale (IA)… | | Sceglie chi ti aiuta: Claude o un'IA gratuita, locale o su internet (capitolo 12) |
| Torna alla home, Esci | | |

Se chiudi la finestra senza salvare, lo studio salva da solo il lavoro (senza sovrascrivere altri giochi).

Puoi anche **trascinare file sulla finestra**: un `.gioco` o un `.json` si apre, un'immagine PNG/JPG diventa
fotogrammi del personaggio aperto (un foglio di sprite viene diviso da solo), uno strato dello scenario o un personaggio nuovo;
un WAV/OGG/MP3 diventa un brano o un effetto.

## 3. Mondi

L'editor delle mappe. Ogni mondo ha una o più **mappe** (schede in alto, `+` per aggiungerne una, clic destro per rinominarla).

- **Tavolozza a sinistra**: le caselle (terra, pietra, piattaforma, spine…), la **libreria del gioco** (i tuoi personaggi e oggetti) e gli oggetti classici.
- **Mappa al centro**: rotella e frecce scorrono, Ctrl+rotella fa lo zoom, tasto centrale o Spazio+trascina sposta la vista. Minimappa in basso a destra.
- **Strumenti in basso**: Pennello (B), Gomma (E), Riempi (F), Rettangolo (R), Seleziona (V), Contagocce (I); Griglia, Sfondo, Inquadratura.
- **Pannello a destra**: *Proprietà* (della mappa o dell'oggetto selezionato: misura, vista laterale o dall'alto, tema, ora del giorno, musica, telecamera, partenza dell'eroe), *Mondo* (titolo, genere, fisica), *Strati* (strati dello sfondo e decorazioni).
- Le **porte** si collegano scegliendo nelle Proprietà la mappa d'arrivo e poi il punto d'arrivo.

### Selezionare, cancellare, copiare

- **Un oggetto o un personaggio**: strumento **Seleziona (V)** e clic sull'oggetto. Si sposta trascinandolo,
  **Canc** (o Backspace) lo cancella, **Ctrl+C** e poi **Ctrl+V** lo duplicano. Le sue proprietà compaiono a destra.
- **Un gruppo di blocchi**: con **Seleziona (V)** clicca su un punto senza oggetti e **trascina**: compare un
  riquadro azzurro. Poi **Canc** cancella tutte le caselle e gli oggetti dentro il riquadro, **Ctrl+C** li copia
  e **Ctrl+V** li incolla dove c'è il mouse. Gli stessi comandi sono anche pulsanti nel pannello a destra
  ("Blocchi selezionati"). **Esc** toglie la selezione.
- **Cancellare a mano**: strumento **Gomma (E)** oppure il **tasto destro** sulla mappa con qualunque strumento.
- Attenzione: cliccando una casella o un oggetto della tavolozza lo strumento torna Pennello, per disegnare subito.
- Tutto si annulla con **Ctrl+Z**.

## 4. Personaggi

A sinistra l'elenco (Nuovo, Duplica, Elimina), al centro l'**editor di disegno**, a destra le proprietà.

**Strumenti di disegno**: Matita (P), Gomma (E), Secchio (F), Linea (L), Rettangolo (R), Ellisse (O), Contagocce (I), Sposta (M).
`[` e `]` cambiano la punta, X scambia i due colori, `,` e `.` sfogliano i fotogrammi.
Tasto sinistro = colore 1, destro = colore 2. Opzioni: forme piene, simmetria, cipolla (vedi il fotogramma precedente), griglia.

**Colori**: quadrato colore/luminosità, barra della tinta, codice esadecimale, opacità e tavolozza (colori base + colori già usati).

**Animazioni**: anteprima che si muove, velocità (fps), ciclo. Il motore usa questi nomi:
`fermo`, `corsa`, `salto`, `caduta`, `colpito`, `attacco`, `sparo` (l'eroe appena spara), `vittoria`. Se un'animazione manca usa `fermo`.
Le altre animazioni (con il nome che vuoi) si avviano dalla Logica con l'azione "cambia animazione".

**Gestore delle immagini** (pulsante **Carica immagini…** sotto l'elenco delle animazioni, oppure trascina i file
sull'editor): carica **PNG, BMP, JPG, GIF (anche animate), TGA, QOI**, uno o più file insieme.
- Più file (es. `corsa_01.png`, `corsa_02.png`…) diventano fotogrammi in ordine di nome.
- Un **foglio di sprite** si divide in **colonne × righe**: lo studio le indovina da solo guardando gli spazi vuoti
  fra i disegni, e puoi correggerle; la griglia gialla mostra il taglio. Le celle vuote si saltano.
- Una **GIF animata** dà tutti i suoi fotogrammi.
- **Animazione**: quella aperta, una di quelle del motore (fermo, corsa, salto, caduta, colpito, attacco, sparo,
  vittoria, aperta/chiusa, accesa/spenta) o una nuova con il nome che scrivi. "Aggiungi in coda" o "Sostituisci".
- **Misura**: allarga il disegno fino a 256 pixel, rimpicciolisci le immagini nel disegno, oppure porta il disegno
  alla misura delle immagini. **Allinea**: piedi in basso (per i personaggi), al centro, in alto a sinistra.
- **Sfondo trasparente**: BMP e JPG non hanno trasparenza; questa scelta toglie il colore dell'angolo in alto a sinistra.
- **Velocità (fps)** e anteprima animata prima di importare. Dopo l'importazione ogni fotogramma si ritocca
  con gli strumenti di disegno e si riordina con < e > nella striscia dei fotogrammi.

**Fotogrammi** (striscia in basso, su tutta la larghezza): in alto i pulsanti + Vuoto, + Copia, < > (sposta), Elimina
(su schermi piccoli diventano +, Copia, <, >, X); sotto la sequenza dei fotogrammi, che scorre con la rotella
o con la barra se è lunga. Il fotogramma scelto resta sempre in vista.

**Proprietà**: nome, **È l'eroe** (diventa il personaggio che guidi), **Metti in mappa**, comportamento
(Eroe, Fermo, Pattuglia, Insegue l'eroe, Vola, Torretta che spara, Boss, Parla), velocità, salto, energia, danno,
vista, cadenza d'attacco, punti, gravità, se si sconfigge saltandoci sopra, proiettile e suoni (salto, colpito, attacco, sconfitto),
**Luce ed effetti** (vedi il capitolo 7b).

Esempio con Claude: *"Disegna un drago verde che sputa fuoco, con animazioni di volo e attacco, come boss"*.
Il drago viene salvato nel gioco: lo usi nelle mappe, come eroe o come boss, e resta nel file `.gioco`.

## 5. Oggetti

Come i personaggi, ma con una **funzione**: Decorazione, Da raccogliere (punti), Cura, Chiave, Porta (si apre con…),
Molla, Cassa da spingere, Interruttore/leva, Piattaforma mobile, Pericolo, Arrivo (vittoria), Proiettile.
Nomi di animazione usati dal motore: porte `chiusa`/`aperta`, interruttori `spenta`/`accesa`, molle `scatta`, forzieri `chiuso`/`aperto`.
Anche gli oggetti hanno **Luce ed effetti** (una lanterna appesa, un cristallo che pulsa, una torcia: capitolo 7b)
e il **Gestore delle immagini** per caricare i loro disegni.

## 5b. Animazioni (lo studio di animazione)

Scheda **Animazioni** nella barra in alto (icona della pellicola, anche nella Home). Vale per **personaggi e oggetti**.

1. **A sinistra** scegli il personaggio o l'oggetto (sotto il nome: quante animazioni ha).
2. **A destra** l'elenco delle sue animazioni con la miniatura; **+ Nuova**, **Duplica**, **Elimina**.
3. **Carica immagini (PNG, JPG, BMP, GIF)…**: si apre il **Gestore delle immagini**. Puoi scegliere più file
   (un file = un fotogramma), un **foglio di sprite** (righe × colonne trovate da sole, puoi correggerle),
   o una **GIF animata** (ogni quadro diventa un fotogramma). Sfondo trasparente dal colore dell'angolo,
   misura, allineamento e velocità; **Importa** e i fotogrammi entrano nell'animazione scelta.
4. **Al centro** l'**anteprima che si muove** (Pausa / Riproduci) su un fondo a scacchi, con la linea del terreno
   e una **croce gialla** = il **punto d'appoggio** (i piedi). **Trascina il disegno** con il mouse per mettere i piedi
   sulla croce; oppure usa "Sposta a destra / Sposta in basso" e **Rimetti al centro**.
5. **In basso la striscia dei fotogrammi** (la timeline): clic per vederne uno, **trascinali per cambiare l'ordine**
   (una linea gialla mostra dove finiscono), **Duplica**, **Elimina**, **Inverti ordine**, **Specchia**, **+ immagini**.
6. **Si usa per**: a quale azione del gioco va l'animazione. Personaggi: fermo, corsa, salto, caduta, colpito,
   attacco, sparo, vittoria. Oggetti: fermo, aperta/chiusa (porte), accesa/spenta (interruttori), scatta (molle),
   aperto/chiuso (forzieri). Con "(nome mio)" la scegli tu e la avvii dalla Logica con "anima".
7. **Velocità (fps)** e **Si ripete (ciclo)**. **Ritocca i pixel** porta all'editor di disegno.

Claude è nella chat a destra: *"fai l'animazione di corsa con 6 fotogrammi"*.

## 5c. Fisica avanzata (oggetti che rotolano, rimbalzano, si impilano e crollano)

Ogni oggetto può diventare un **corpo rigido**: cade, scivola, rotola giù dai pendii, rimbalza, si impila,
si spinge, si ribalta, crolla e (se è fragile) si rompe in pezzi. Il motore fisico è scritto da zero in C++
dentro lo Studio (nessuna libreria in più) e funziona sia nella prova F5 sia negli .exe creati.

**Nella sezione Oggetti**, riquadro **FISICA AVANZATA** a destra:

| Voce | Cosa fa |
|---|---|
| Fisica avanzata | accende la fisica per quell'oggetto |
| Materiale | Legno, Pietra, Metallo, Gomma, Vetro, Ghiaccio, Terracotta, Pallone, Mattone: imposta tutti i valori sotto in un colpo |
| Forma | Scatola (casse, mattoni, travi) o Palla (massi, palloni, barili) |
| Peso (kg) | l'eroe pesa 60 kg: sotto i 60 lo spinge facilmente, sopra fa fatica; i pesi tengono giù le altalene |
| Attrito | 0 = scivola come sul ghiaccio, 1 e oltre = fa presa |
| Elasticità | 0 = si ferma di colpo, 1 = rimbalza quasi alla stessa altezza |
| Frena il rotolamento | solo per le palle: quanto presto smette di rotolare |
| Si inclina e si ribalta | spento = resta sempre dritto (comodo per le casse su cui salire) |
| Si rompe oltre | velocità d'urto oltre cui si rompe (0 = indistruttibile) |
| Pezzi quando si rompe | quanti frammenti volano via |
| Danno se arriva veloce | energia tolta a chi viene travolto (un masso che rotola schiaccia gli slime) |
| Suono dell'urto | effetto sonoro dei colpi forti |

Il pulsante **Banco di prova della fisica** mette al posto del disegno un piccolo laboratorio con quattro scene
(**Pila**, **Piramide**, **Scivolo**, **Crollo**): ogni manopola cambiata rifà la scena, così si vede subito
l'effetto. Clic = un'altra copia, trascina = lancia, tasto destro = esplosione. **Torna al disegno** per disegnare.

**Nel gioco**: l'eroe ci sale sopra, li spinge, ci salta da uno all'altro; i personaggi ci camminano sopra
e possono esserne travolti; i proiettili li spingono e rompono quelli fragili; le esplosioni (anche quelle
degli effetti speciali) li fanno volare. La posizione di ogni pezzo si salva con la partita.

**Nella Logica**: eventi **urta forte** (con chi: il terreno o un oggetto) e **si rompe**; azioni **lancia**
(su, destra, sinistra, via, con la forza), **onda d'urto** (forza), **gravità della fisica** (1 normale,
0 niente, -1 al contrario) e **rompi**.

**Con Claude o l'IA**: basta chiedere, per esempio "fai le casse di vetro che si rompono", "rendi il masso più
pesante e che rotoli di più", "aggiungi un pallone che rimbalza tanto".

**Per iniziare**: nel **Nuovo gioco** spunta **Con la fisica avanzata** (aggiunge la raccolta *Fisica e crolli*:
casse, cassone, masso, sasso, pallone, palla di gomma, mattone, blocco di pietra, lastra di vetro, travi, barile,
cubo di ghiaccio, anfora, leva della dinamite, scenario Cantiere e brano "Torri in bilico"), oppure aggiungi la
raccolta dalla sezione **Librerie**. In **Apri** c'è il gioco d'esempio **Torri in Bilico**: spingi il cassone
per salire, fai rotolare il masso sugli slime, tira la leva della dinamite e guarda la torre crollare,
rompi le anfore per le monete, abbatti la piramide di casse.

Prova automatica: `StudioVideogiochi.exe --prova-fisica [cartella foto]` (pile, piramidi, rimbalzi, attrito,
crolli, salvataggi e un minuto di gioco a caso).

## 6. Scenari

- Scheda **Scenari**: sfondi a strati (montagne, colline, foresta, nuvole, stelle, fasce, immagini importate) con parallasse,
  colori del cielo, ora del giorno, pioggia e neve. Anteprima in alta definizione con un terreno d'esempio.
- Ogni mappa usa **uno** scenario. Uno scenario nuovo (o duplicato) viene usato subito nella mappa aperta;
  per cambiare scenario a una mappa usa "Usa nella mappa aperta" oppure la scelta **Scenario** nelle Proprietà della mappa
  (sezione Mondi). Con "(sfondo della mappa)" la mappa torna al suo sfondo semplice.
- Scheda **Caselle**: disegni le caselle del terreno (solida, piattaforma, pericolo, decorazione…) con lo stesso editor di disegno.
- **Paesaggi in 3D**: uno strato di tipo **paesaggio** riempie lo sfondo con un luogo scolpito (bosco con cascata, canyon, spiaggia,
  città, castello, fonderia, fondo del mare...: si sceglie nel campo del nome); uno strato **arredi** ripete in lontananza gli oggetti
  di tipo Decorazione del gioco (nomi separati da `|`, per esempio `Palma alta|Rupe`).
- **Terreno in 3D**: per il terreno (#), i blocchi (=) e le piattaforme (-) scegli una materia (muschio, tronco, roccia, corallo, mattoni,
  metallo, marmo, terra, ghiaccio, castello), la tinta e la **Copertura** (erba, sabbia, neve, senza erba). Con "Caselle disegnate"
  restano le caselle della scheda Caselle.

## 7. Audio

- **Musica**: piano roll a più tracce (melodia, basso, arpeggio, batteria…), strumenti, tempo, ascolto dal vivo,
  "Componi" crea un brano in uno stile (Allegro, Epico, Calmo, Misterioso, Spaziale, Battaglia).
- **Carica musica (MP3, WAV, OGG, MIDI)**: il grande pulsante in cima alla scheda Musica (oppure trascina il file nella finestra).
  Puoi scegliere più file insieme. Ogni brano caricato compare nell'**elenco a sinistra** (sotto il nome c'è il tipo:
  "MP3 caricato", "da MIDI", "a note" e "in uso" se un livello lo usa): sceglilo e premi **Ascolta** / **Ferma**.
  Per un brano caricato, sotto c'è **In quali livelli suona**: accendi l'interruttore dei livelli che devono usarlo.
  Nei giochi arcade la musica di ogni livello/settore/missione, del boss e del menu si sceglie nella scheda
  **Gioco arcade**, nel campo **Musica**, con **Ascolta** e **Carica…** per prendere subito un MP3/WAV/OGG/MIDI tuo.
  - **MP3, OGG, WAV, FLAC, XM, MOD**: il file entra nel gioco così com'è e suona anche nell'eseguibile creato.
    Lo usi come musica di una mappa ("Usa nella mappa aperta") o dalla Logica ("metti la musica").
  - **MIDI (.mid)**: le note diventano un **brano a note** che vedi e modifichi nel rullo, nota per nota:
    fino a 6 tracce (la batteria del canale 10 e le 5 parti con più note), il tempo del file e
    ogni strumento General MIDI trasformato nell'onda più simile (pianoforte → triangolo, organo e ottoni → quadra,
    chitarre e archi → dente di sega, flauti e pad → seno). Puoi cambiare strumento, volume e note come in ogni brano.
- **Effetti**: sintetizzatore (onda, frequenze, durata, vibrato, rumore) con forma d'onda, **40 effetti pronti**
  (i 20 arcade e i 20 speciali: grande esplosione, tuono, vento, fulmine, teletrasporto, incantesimo, campanella, gong,
  fiamma accesa, lanterna, luce che si spegne, raggio laser, scudo, power-up, livello superato, allarme, cigolio,
  splash, bolle, battito del cuore), esporta in WAV. **Carica effetto…** importa WAV, OGG, MP3.
- **Suoni degli eventi**: quale effetto suona per salto, moneta, colpo…; e la musica di ogni mappa.

## 7b. Luci ed effetti speciali (l'effetto lanterna)

**Come funziona la lanterna di Lia** (Lumina): lo scenario della mappa è **buio** (Scenari → *Buio*, da 0 a 1).
Al buio il motore copre la scena con un velo scuro e apre dei "buchi" di luce morbida intorno a chi porta una luce:
l'eroe ha di serie una **lanterna** calda che tremola come una fiamma, i nemici hanno gli occhi che brillano,
monete, chiavi, punti di controllo accesi e proiettili fanno un po' di luce. La lanterna che si vede in mano a Lia
è disegnata nel suo sprite; la luce intorno la fa il motore.

**Luce ed effetti** (nelle proprietà di ogni personaggio e oggetto):
- **Luce**: *Automatica* (come sopra), *Luce propria* o *Nessuna luce*.
- Con la luce propria scegli **colore**, **raggio**, **intensità**, **tremolio** (fiamma che vibra: candele, torce,
  lanterne), **pulsazione** (respira lentamente: cristalli, magie), **alone colorato** (tinge l'aria intorno,
  si vede anche di giorno) e **altezza** della luce sopra i piedi. L'anteprima mostra la luce al buio.
- **Scia**: scia di luce, scintille, fumo, stelline, bolle, fiammelle, foglie, neve o cuori, con il suo colore:
  esce dietro a chi si muove (un razzo, una fata, un fantasma).

**Nella Logica** (azioni nuove):
- **effetto speciale**: scintille, esplosione, grande esplosione (con scossa e lampo), fumo, stelle, cuori, magia,
  fuochi d'artificio, bolle, polvere, fulmine, teletrasporto, anello di luce, pioggia d'oro; il numero è la grandezza.
  Esce su chi ha fatto scattare la regola (o su tutti quelli che si chiamano come "chi"), altrimenti sull'eroe.
- **lampo sullo schermo**: un colore che copre tutto per un attimo (il numero è la durata in secondi).
- **accendi/spegni la luce**: accende, spegne o colora (rossa, verde, blu, gialla, bianca, viola, azzurra)
  la luce dell'eroe o di chi fa scattare la regola; il numero è il raggio.
- **buio della mappa**: porta piano piano il buio al valore scelto (0 giorno pieno, 1 buio pesto).
- **rallentatore**: per qualche secondo tutto va al 40% della velocità.

Esempi: *quando l'eroe raccoglie la Lanterna → accendi la luce gialla 160*; *quando il Boss viene sconfitto →
effetto grande esplosione, lampo bianco 0.3, buio della mappa 0*; *quando l'eroe tocca l'Interruttore →
buio della mappa 0.9, suona "Tuono"*.

## 7c. Effetti speciali realistici (sezione Effetti speciali)

La scheda **Effetti speciali** (accanto a Scenari, icona della fiamma) contiene **30 effetti realistici** fatti con
particelle morbide, luci vere, distorsioni dell'aria e suoni abbinati:

| Famiglia | Effetti |
| --- | --- |
| Fuoco e calore | fuoco (falò, torcia, incendio, fiamma magica), esplosione, lava (lago, colata, eruzione), calore che fa tremare l'aria, scintille |
| Acqua | pioggia (pioggerella, pioggia, temporale), acqua con onde e riflessi, cascata, sott'acqua (bolle e luce che danza), neve e grandine |
| Aria e cielo | vento, fulmine, lampo, tuono, nebbia, nuvole e ombre, tornado |
| Terra | terremoto con crepe, sabbia e polvere, frana, fango con le impronte |
| Magia ed energia | incantesimo (aura, cerchio di rune), ghiaccio, elettricità e campo di forza, veleno/gas/acido, portale |
| Atmosfera | giorno, notte, alba e tramonto, lucciole/foglie/petali, fumo e vapore, raggi di luce |

**Come si usa** (in 4 passi):
1. In alto scegli la **mappa**. L'**anteprima** al centro è il tuo gioco vero, fermo su quella mappa, con gli effetti accesi
   e i loro suoni (pulsante *Suono* per zittirli).
2. A sinistra scegli un effetto nel **catalogo**: compare subito nell'anteprima, dove guarda la telecamera.
   A destra le **manopole**: tipo (es. pioggerella/pioggia/temporale), intensità, grandezza, velocità, vento,
   colore, durata, suono, *ferisce chi lo tocca*, *fa luce intorno*.
3. **Fai clic nell'anteprima, nel punto dove lo vuoi**: mentre muovi il mouse l'effetto ti segue e un riquadro
   tratteggiato mostra dove andrà; al clic l'effetto entra nella mappa e si salva con il gioco.
   (Va bene anche **Posa qui**, che lo mette al centro dell'anteprima.) Le pozze di lava, acqua e fango si scavano
   da sole nel terreno.
4. **Per spostarlo o allargarlo** resta tutto nell'anteprima: clic su un effetto posato per sceglierlo (bordo colorato),
   trascinalo per spostarlo, trascina il **quadratino giallo** nell'angolo per allargarlo. Clic fuori dagli effetti
   o **tasto destro** per tornare al catalogo. Anche la **pianta della mappa** in basso funziona: un clic sposta lo
   sguardo, la rotella scorre le mappe lunghe. *Canc* elimina l'effetto scelto, *Ctrl+D* lo duplica, *Ctrl+Z* annulla.

**Effetti che fanno male**: fuoco, lava, esplosione, elettricità e gas velenoso hanno già acceso *ferisce chi lo tocca*:
se l'eroe ci passa sopra perde energia (come con un nemico) e lampeggia. Toglilo se vuoi un fuoco solo decorativo
(es. una torcia sul muro). Anche gli effetti posati con la versione precedente dello studio diventano pericolosi
quando riapri il gioco. Gli effetti fatti comparire dalla Logica (azione *effetto realistico*) invece non feriscono:
sono solo spettacolo.

Le **forme**: *zona* (lava, acqua, nebbia, fango... occupa il riquadro), *punto* (fuoco, portale, tornado... nasce alla base),
*scena* (pioggia, neve, vento, nuvole, giorno/notte... copre tutta la mappa), *colpo* (fulmine, esplosione, tuono,
terremoto, frana: dura qualche secondo). Un colpo posato riparte da solo ogni tot secondi (*Da solo ogni*), oppure
solo quando lo comanda la Logica (0). **Fai partire** lo fa vedere e sentire subito.

**Interazioni: che cosa fa l'effetto agli altri.** Sotto le manopole di un effetto posato c'e' il riquadro
**INTERAZIONI**. Premi **+ Aggiungi un'interazione** e scegli con le frecce:

| Con chi | Cosa puo' succedere |
| --- | --- |
| **Eroe** | ferisce, cura, spinge, rallenta, congela, fa saltare, da' o toglie punti |
| **Personaggi** (i nemici, tutti, o uno per nome) | ferisce, spinge, rallenta, congela (diventano azzurri e non fanno male), fa scappare, fa saltare, li toglie di mezzo |
| **Scenario** | brucia o scioglie le caselle che l'effetto tocca, spegne o riaccende le luci, fa tremare lo schermo, lampo |
| **Musica e suoni** | cambia la musica, rimette quella della mappa, abbassa la musica, la ferma, suona un effetto sonoro |
| **Altri effetti** | accende o spegne un altro effetto (per nome, oppure "ogni fuoco", "ogni nebbia"...), ne fa comparire uno |
| **Comportamenti** | un personaggio diventa: scappa, sta fermo, pattuglia, insegue l'eroe, vola, spara, torna come prima (per tot secondi o per sempre) |

Poi **Chi** la fa scattare (l'eroe, i nemici, tutti i personaggi, un personaggio per nome, oppure *l'effetto stesso*) e
**Quando**: *entra nell'effetto*, *resta dentro* (ogni mezzo secondo), *esce dall'effetto*, *l'effetto si accende*
(anche all'inizio della mappa), *si spegne*, *mentre e' acceso* (ogni secondo). Dove serve c'e' un numero (quanto fa male,
quanto spinge, per quanti secondi) e una scelta (verso della spinta, brano, suono, effetto, comportamento).
L'interruttore *Attiva* la spegne senza toglierla, la **x** la toglie.

**Esempi pronti**: scegli un *Esempio* e premi **Aggiungi l'esempio**. Ogni effetto ha i suoi: il fuoco fa scappare i nemici,
brucia le caselle, accende il fumo; la pioggia spegne il fuoco; il vento spinge l'eroe; il tornado lancia in alto i nemici;
la neve e il ghiaccio congelano; il fango rallenta; nella nebbia cambia la musica e uscendo torna quella di prima;
il fulmine fa scappare tutti i nemici; l'incantesimo cura l'eroe...

Se l'effetto non ha un nome gliene viene dato uno ("Fuoco 1"). Ogni interazione e' anche una **regola della Logica**
(la vedi nella sezione Logica e la puoi cambiare anche li'). Duplicando l'effetto si duplicano le sue interazioni,
eliminandolo se ne vanno anche loro. Chiedendolo a Claude ("fai che il vento spinga l'eroe verso destra",
"quando l'eroe entra nella nebbia cambia la musica", "la pioggia spegne il fuoco") le crea lui.

**Con la Logica** (pulsanti nella sezione, o nella sezione Logica):
- azione **effetto realistico**: fa comparire un effetto dove si trova chi ha fatto scattare la regola (o l'eroe);
  il testo è la chiave con la variante, es. `fulmine`, `pioggia:temporale`, `esplosione:grande`; il numero è la durata.
- azioni **accendi / spegni l'effetto della mappa**: per gli effetti posati con un **nome** ("(tutti)" = tutti).
  Un effetto con *Acceso quando si entra* spento aspetta la regola.
- evento **tocca** con il nome di un effetto: scatta quando l'eroe lo tocca.
- *Accendilo col tasto E* / *Fallo partire col tasto F* e *Quando l'eroe lo tocca...* creano la regola già pronta.

**Esempio: temporale sul vulcano.** Mappa con una buca: *Lava* (colata) nella buca, *Fuoco* (torcia) sulle colonne,
*Pioggia* (temporale) con vento 0.35, *Vento* forte, *Fulmine* con *Da solo ogni* 7, *Fumo* sul cratere.
Poi una regola: *quando l'eroe tocca "Lago di fuoco" → effetto realistico esplosione:grande*.

**Con Claude**: "metti un temporale con fulmini in questa mappa", "fai una cascata vicino alla partenza",
"rendi la lava più veloce", "quando premo T arriva un terremoto". Nella sezione Effetti speciali Claude lavora sulla
mappa scelta lì.

**Nei giochi arcade** ogni ondata, livello, missione o località ha il campo **Effetti speciali**: pioggerella, pioggia,
temporale con fulmini, neve, bufera, grandine, nebbia, tempesta di sabbia, vento e foglie, lucciole nella notte,
petali, notte, tramonto, alba, raggi di luce, ombre di nuvole, cenere e braci, terremoti. Gli esempi ne usano già
alcuni (es. Stellaria ondata 7, Polvere da Sparo missione 4: temporale).

**Nei tre giochi di piattaforme** ogni mondo ha la sua atmosfera: lucciole nel Bosco, neve sul Ghiacciaio,
sott'acqua negli Abissi di Corallo, calore e cenere nel Cuore del Vulcano, sabbia in Egitto e nel Far West,
temporali con fulmini su alcuni guardiani.

## 7d. Prova e migliora (sensazioni, controllo dei livelli, robot collaudatore)

La scheda **Prova e migliora** (l'ultima in alto, icona della lente) aiuta a rendere il gioco più bello da giocare.
Ha quattro schede. Tutto quello che cambia si annulla con **Gioco → Annulla**.

### Sensazioni

Come "si sente" il gioco quando si salta, si atterra, si colpisce e si viene colpiti. A sinistra le manopole
(si trascina il pallino o si usa la rotella sopra la manopola), a destra l'**anteprima dal vivo**: il robot gioca
una mappa e si vede subito l'effetto. Spegni **Gioca il robot** e porta il mouse sull'anteprima per giocare tu.

| Manopola | Cosa fa |
|---|---|
| Tempo di grazia dal bordo | si può ancora saltare un attimo dopo aver lasciato il bordo |
| Memoria del tasto salto | un salto premuto appena prima di atterrare viene fatto lo stesso |
| Caduta più pesante | l'eroe scende più in fretta di come sale: salti più secchi |
| Salto corto lasciando il tasto | lasciando subito il tasto il salto si accorcia |
| Fermo-immagine sui colpi | il gioco si ferma un istante quando un colpo va a segno |
| Contraccolpo | quanto vengono spinti indietro eroe e nemici colpiti |
| Tremolio dello schermo | forza dello scossone (colpi, atterraggi pesanti, terremoti) |
| Lampo bianco | il nemico colpito diventa bianco per un attimo |
| Schiaccia e allunga | l'eroe si allunga nel salto e si schiaccia all'atterraggio |
| Polvere, scia | polvere nei passi e all'atterraggio, scia nella corsa |

I **modelli pronti** (Classico, Morbido, Scattante, Pesante, Arcade esagerato, Sobrio) cambiano tutte le manopole
insieme; **Valori di serie** torna al Classico. Le sensazioni sono salvate nel `.gioco` e valgono anche nell'exe.
Anche l'IA può sceglierle ("salti precisi e colpi che si sentono").

### Controlla i livelli

Lo Studio prova **tutti i salti possibili** da ogni appoggio, con la stessa fisica dell'eroe del gioco
(gravità, salto, velocità, doppio salto, molle), e segnala:

- piattaforme dove l'eroe non arriva mai;
- uscite (bandiera, porte) che non si raggiungono, mappe senza uscita;
- una chiave chiusa dietro la porta che apre (o una chiave che non c'è);
- monete, gemme e cuori irraggiungibili; buche da cui non si esce;
- porte verso mappe che non esistono, oggetti dentro i muri.

I problemi rossi sono **gravi** (il livello non si finisce), quelli arancioni da guardare, quelli gialli consigli.
**Mostra** apre la mappa nella sezione Mondi e porta la vista sul punto. **Chiedi all'IA** manda tutti i problemi
all'IA scelta, che li spiega e li corregge.

Anche nell'editor dei Mondi ci sono due pulsanti in alto a destra sulla mappa:
**Mostra i salti (J)** disegna, fermando il mouse su un appoggio, tutti i salti possibili da lì (verde atterra,
azzurro atterra con il doppio salto, rosso cade nel vuoto, arancio finisce sulle spine) e colora le caselle dove non si arriva;
**Controlla il livello (K)** apre l'elenco dei problemi della mappa, che si aggiorna da solo mentre la modifichi.

Con la **fisica avanzata** il controllo vede gli oggetti fisici fermi dove li hai posati e non sa usarli come
gradini (per esempio il cassone da spingere contro il muro in *Torri in Bilico*): se l'uscita non si raggiunge
con i soli salti, la segnala in arancione ("Forse non si arriva all'uscita") invece che in rosso. Anche il robot
collaudatore non spinge le casse: in quelle mappe si ferma e lo dice. Provale giocando (F5).

### Prova e migliora (il robot collaudatore)

1. Scegli l'**impegno**: Rapido (3 partite), Normale (8), Approfondito (16), e i minuti massimi.
2. Premi **Avvia la prova**. Il robot gioca come tre giocatori diversi, a turno: esperto, medio (a volte
   reagisce tardi) e principiante (sbaglia spesso). Si vede la partita dal vivo; puoi intanto lavorare in altre sezioni.
3. Alla fine c'è la tabella di ogni mappa (partite, finite, morti, cadute nel vuoto, colpi presi, blocchi, tempo medio)
   e l'elenco delle **proposte**: per esempio una lanterna (punto di controllo) prima del punto dove si muore,
   una piattaforma in una buca troppo larga, nemici un po' più lenti, un cuore in più, più tempo di grazia.
4. Per ogni proposta: **Applica**, **No, grazie** o **Mostra** (apre il punto nella mappa).
   Le proposte "Da guardare tu" sono avvisi senza modifica automatica.
5. **Chiedi all'IA altri ritocchi** manda i numeri della prova all'IA scelta (Claude o una IA gratuita):
   le sue proposte (segnate [IA]) si accettano o si scartano allo stesso modo.

Al primo ritocco applicato lo Studio salva accanto al gioco una copia **"(prima dei ritocchi).gioco"**.
Il robot non sa ancora usare le piattaforme mobili: dove cade vicino a una di esse lo dice, e conviene provare tu (F5).
Nei giochi arcade il robot gioca le tappe con il pilota automatico del gioco.

### Diario delle prove

Ogni prova lascia una pagina con data, impegno, partite vinte, i numeri delle mappe e i ritocchi accettati:
così si vede se il gioco migliora da una prova all'altra.

Da riga di comando: `StudioVideogiochi.exe --controlla-livelli gioco.gioco` stampa i problemi di tutte le mappe;
`StudioVideogiochi.exe --prova-e-migliora gioco.gioco 8` fa giocare il robot 8 partite e stampa numeri e proposte.

## 8. Logica

Le **regole** si leggono come frasi: **QUANDO** *chi* *evento* (con chi) **SE** *variabile confronto valore* **ALLORA** *azioni*.

Eventi: inizia la mappa, tocca, raccoglie, colpisce, viene sconfitto, ha energia sotto, si avvicina a, viene ferito,
salta, tasto premuto, clic del mouse, pulsante del joypad, ogni tot secondi, variabile cambia.

Azioni: suona l'effetto, metti/ferma la musica, mostra il messaggio, aumenta/imposta la variabile, dai punti, cuori,
energia, vai alla mappa, crea, togli di mezzo, cambia animazione, velocità, fai saltare, spara, colora, apri le porte,
scuoti lo schermo, spingi indietro l'eroe, vittoria, game over, effetto speciale, lampo sullo schermo,
accendi/spegni la luce, buio della mappa, rallentatore (capitolo 7b), effetto realistico,
accendi/spegni l'effetto della mappa (capitolo 7c), lancia, onda d'urto, gravità della fisica, rompi (capitolo 5c).
Eventi della fisica: urta forte e si rompe (capitolo 5c).

A destra le **variabili** del gioco con il loro valore iniziale.

In alto ci sono due schede: **Regole con i menu** (quello descritto qui sopra) e **Scrivi con le Frasi**
(il mini linguaggio del capitolo 8b). Le regole scritte con le Frasi compaiono anche nell'elenco, con **[Frasi]** davanti:
si leggono ma si cambiano nel foglio (il pulsante "Apri nel foglio delle Frasi" porta alla riga giusta).

### Esempio passo passo con i menu

"Quando l'eroe tocca la cassa, suona Colpo e dai 10 punti":

1. Scheda **Logica**, pulsante **+ Nuovo** (in basso a sinistra).
2. **QUANDO**: Chi = *eroe*, Evento = *tocca*; nella casella "Con chi / che cosa" scegli **Cassa**.
3. **SE**: lascia *(sempre)*.
4. **ALLORA**: prima riga *suona l'effetto* - **Colpo**; poi **+ Aggiungi un'azione**, *dai punti*, **10**.
5. **Prova (F5)** e fai camminare l'eroe contro la cassa.

Le **funzioni degli oggetti** (sezione Oggetti: cassa, interruttore, porta, molla, pericolo...) fanno gia' da sole il
comportamento di base; le **interazioni degli effetti speciali** (capitolo 7c) sono regole come queste, legate a un effetto posato.

## 8b. Le Frasi: scrivere le interazioni con un mini linguaggio

Quando le regole sono tante, o quando due **oggetti** devono interagire fra loro (la cassa spinta sopra l'interruttore,
il nemico che finisce nella trappola), e' piu' comodo **scriverle**. Le Frasi sono un piccolo linguaggio fatto apposta:
le **parole** sono in inglese (corte e sempre uguali), i **nomi** sono quelli che dai tu nello Studio, e gli **errori sono
spiegati in italiano**. Si apre con **Logica > Scrivi con le Frasi** (oppure menu **Frasi > Scrivi con le Frasi**).

```
# La cassa fa rumore e da' punti
when hero touches Cassa:
    play Colpo
    score +10

# Un oggetto che tocca un altro oggetto
when Cassa touches Interruttore:
    open Porta Rossa
    play Clic
    say "Si e' aperto un passaggio!"
```

### Le 5 regole di scrittura

1. Una regola comincia con **when** (quando), dice *chi fa cosa* e finisce con **:** (due punti).
2. Sotto, **una riga per ogni azione**, spostata a destra (il foglio lo fa da solo dopo i due punti).
   Si puo' anche scrivere tutto su una riga: `when hero touches Cassa: play Colpo, score +10`.
3. Prima dei due punti si puo' aggiungere una condizione con **if** (se): `when hero touches Porta Blu if chiavi >= 1:`.
4. I **nomi** (Cassa, Porta Rossa, Fuoco 1, Grotta Blu...) si scrivono come li hai chiamati, anche con gli spazi.
   Le scritte da mostrare vanno **tra virgolette**: `say "Ciao!"`.
5. **it** vuol dire "lui": chi ha fatto scattare la regola (o la cosa toccata dall'eroe). **other** e' l'altro del tocco.
   Una riga che comincia con **#** e' un appunto: il gioco la ignora.

Maiuscole e minuscole non contano (`WHEN Hero Touches` va bene lo stesso).

### Quando (gli inizi di regola)

| Scrivi | Significa |
| --- | --- |
| `when game starts:` | all'inizio del gioco (di ogni mappa) |
| `when map Grotta Blu starts:` | quando si entra in quella mappa |
| `when hero touches Cassa:` | l'eroe tocca la cassa (anche `touches an enemy`, `touches anything`) |
| `when Cassa touches Interruttore:` | **un oggetto tocca un altro oggetto** (o un personaggio) |
| `when an enemy touches Trappola:` | **un nemico qualsiasi** tocca un oggetto (`a character` = qualsiasi personaggio) |
| `when hero picks up Moneta:` | l'eroe raccoglie un oggetto |
| `when hero hits Drago:` | l'eroe colpisce un nemico |
| `when Drago is defeated:` | il nemico e' sconfitto |
| `when hero is hurt:` / `when hero jumps:` | l'eroe e' ferito / salta |
| `when hero is near Mercante:` | l'eroe si avvicina |
| `when hero has energy below 2:` | l'energia scende sotto 2 (scatta di nuovo dopo essere risalita) |
| `when Lupo becomes friend:` / `calls for help:` / `flees:` | la mente delle creature (capitolo 11) |
| `when an enemy enters Fuoco 1:` / `leaves Fuoco 1:` | entra / esce da un effetto speciale posato con quel nome |
| `when Fuoco 1 turns on:` / `turns off:` / `while Fuoco 1 is on:` | l'effetto si accende / si spegne / mentre e' acceso |
| `when key E is pressed:` | un tasto (A-Z, 0-9, SPACE, ENTER, UP, DOWN, LEFT, RIGHT, CTRL, SHIFT, TAB) |
| `when mouse is clicked:` / `when button 1 is pressed:` | clic del mouse / pulsante del joypad |
| `when monete >= 10:` | quando la variabile arriva a 10 |
| `every 5 seconds:` | ogni 5 secondi |
| `when Masso crashes:` / `crashes into the ground:` / `crashes into Cassa:` | **fisica avanzata**: l'oggetto urta forte (qualsiasi cosa / il terreno / quell'oggetto) |
| `when Lastra di vetro breaks:` | **fisica avanzata**: l'oggetto si rompe |

Condizione facoltativa: `if monete >= 10` (confronti: `>=` `<=` `=` `!=` `>` `<`). Variabili speciali: `score` (punti),
`hearts` (cuori), `coins`, `gems`, `lives`, `time`; le altre sono quelle della Logica (si creano anche da sole, partono da 0).

### Allora (le azioni)

| Scrivi | Fa |
| --- | --- |
| `play Colpo` | suona un effetto sonoro |
| `music Tema della Grotta` / `stop music` / `music back` / `music volume 0.4` | musica |
| `say "Ciao!"` | mostra un messaggio |
| `score +10` / `hearts -1` | punti / cuori dell'eroe |
| `monete +1` / `monete = 0` / `set monete to 5` | cambia una variabile |
| `open Porta Rossa` / `open all doors` | apre le porte |
| `remove it` / `remove Cassa` | toglie di mezzo |
| `spawn Pipistrello 2` | crea personaggi o oggetti |
| `push it right 300` | spinge (left, right, up, down, away; la forza e' facoltativa) - **anche gli oggetti** |
| `go to map Grotta Blu` | cambia mappa |
| `win` / `game over` | fine del gioco |
| `shake 0.3` / `flash white 0.3` / `slow motion 2` / `darkness 0.6` | schermo |
| `effect explosion` | effetto (sparks, explosion, big explosion, smoke, stars, hearts, magic, fireworks, bubbles, dust, lightning, teleport, ring, gold rain) |
| `fx fuoco` / `fx pioggia:temporale 10` | effetto realistico (capitolo 7c) |
| `turn on Fuoco 1` / `turn off all` | accende / spegne gli effetti posati |
| `light hero yellow 140` / `light it off` | luci (capitolo 7b) |
| `color it red` | colora (red, green, blue, yellow, white, black, orange, purple, pink, cyan, gray o #rrggbb) |
| `animate it attacco` / `speed it 2` / `jump it 300` / `shoot Palla di fuoco 3` | personaggi |
| `freeze it for 2 seconds` / `slow it for 2 seconds` / `flee it for 3 seconds` | gelo, rallenta, fa scappare |
| `behave it chase for 5 seconds` | comportamento (flee, still, patrol, chase, fly, shoot, normal) |
| `energy it -1` / `trust it +0.3` / `fear it +0.3` | energia, fiducia, paura (capitolo 11) |
| `burn 3` / `melt 3` | brucia / scioglie le caselle dell'effetto |
| `launch it up 400` | **fisica avanzata**: lancia l'oggetto (up, down, left, right, away; forza facoltativa) |
| `blast 500` / `blast it 500` | **fisica avanzata**: onda d'urto (attorno all'eroe o a chi ha fatto scattare la regola) |
| `gravity 0.3` | **fisica avanzata**: gravità degli oggetti fisici (1 normale, 0 fluttuano, -1 cadono in su) |
| `break it` / `break Anfora` | **fisica avanzata**: rompe l'oggetto in pezzi |

Esempio con la fisica (nel gioco *Torri in Bilico*):

```
when Lastra di vetro breaks:
    score +50
when Masso rotolante crashes into the ground:
    shake 0.15
when hero touches Leva della dinamite:
    blast 520
    say "BOOM! La torre crolla"
```

Quasi tutte le azioni sui personaggi accettano **a chi**: `it`, `hero`, `other`, `enemies`, oppure un nome
(`push hero away`, `color other red`, `remove Cassa`).

### Il foglio

- **Parole colorate**: azzurro = parole del linguaggio, verde = azioni, giallo = numeri, arancio = messaggi, grigio = appunti.
- Mentre scrivi compaiono le **proposte** (parole e nomi del tuo gioco): **Tab** le scrive, le frecce scelgono.
- **Errori** (pallino rosso): la regola non vale finche' non la correggi; le altre continuano a funzionare.
  **Avvisi** (pallino giallo): la regola vale, ma qualcosa non torna (per esempio un nome che non c'e' nel gioco).
  Sotto il foglio l'elenco spiega ogni errore in italiano; dove la correzione e' sicura c'e' il pulsante **Correggi**.
  Esempi: *"Riga 2: non conosco l'azione "plai". Forse volevi "play"?"*, *"Manca il ":" alla fine"*, *"Le parole delle Frasi
  sono in inglese: "quando" si scrive "when""*.
- **Esempi pronti** (12) e **Modelli** a destra: un clic li scrive nel foglio.
- **Regole dei menu**: mostra le regole fatte con i menu scritte come Frasi; **Sposta tutte nel foglio** le porta nel foglio
  (cosi' si cambiano scrivendo). Quelle degli effetti speciali restano nella loro sezione.
- Le regole valgono **subito**: **F5** prova il gioco anche mentre scrivi, **Ctrl+S** salva, **Ctrl+Z** annulla nel foglio
  (Gioco > Annulla riporta indietro tutto il foglio). Le Frasi si salvano nel file .gioco e funzionano negli .exe creati.

### L'IA accanto al foglio

L'IA scelta (Claude o una gratuita, capitolo 12) e' sempre a portata di mano:

- **Correggi gli errori**: corregge solo le righe sbagliate e spiega cosa non andava.
- **Spiega la regola qui**: spiega in italiano la regola dove sta il cursore.
- **Chiedi all'IA di scrivere**: scrivi in italiano cosa vuoi ("la leva accende il fuoco per 10 secondi") e l'IA lo
  aggiunge in fondo al foglio, con i nomi del tuo gioco.
- **Aiuto automatico sugli errori** (acceso di serie): se ti fermi qualche secondo su un errore, l'IA te lo spiega da sola
  nella chat e ti scrive la riga giusta, senza cambiare il foglio. Si spegne con l'interruttore.
- Nella chat a destra puoi chiedere qualsiasi cosa sul foglio; ogni modifica dell'IA si annulla con Gioco > Annulla.

## 9. Librerie

A sinistra la **libreria del gioco** (tutto quello che il gioco contiene, per categoria). A destra le **librerie pronte**:
aggiungi un singolo elemento con un clic o tutta la libreria con **Aggiungi tutto**.

La libreria **Personaggi realistici** contiene le creature e le persone scolpite in 3D dei nuovi giochi, con tutte le
animazioni: Favilla, Brezza, Barrito, Esploratrice, Volpe, Raganella, Rospo, Pipistrello, Scarabeo, Riccio, Goblin,
Spettro, Mollosso (il mastino a molla), Orso, Cane, Topo, Gatto, Lupo, Cinghiale, Pantera, Corvo, Ragno, Serpente,
Foca, Viverna e Re Cenere; in più frutta, gemme, ampolle, scrigni, corone, chiavi e altri oggetti veri.

**Persone realistiche** contiene 18 persone con tutte le animazioni: Muratrice, Minatore, Cavaliere, Arciera, Mago,
Spazzacamino, Cuoco, Postino, Velocista, Acrobata, Pilota, Astronauta, Soldato, Sentinella, Guerriero, Sgherro, Pirata, Regina.

**Mezzi e scenari** contiene animali e mezzi che si muovono (Cavaliere sul grifone, Gufo, Fenice, Ape, Farfalla, Tartaruga, Robot,
Elicottero, Carro armato, Disco volante...) e gli oggetti per costruire i luoghi: alberi, case, faro, lampioni, automobili,
camion, navette, casse, cristalli, ortaggi.

**Giochi di piattaforme** contiene tutto quello che si vede in Lumina, Nora e Bullone, Nilo: 96 personaggi con le animazioni (eroi,
nemici e 18 guardiani), circa 110 oggetti (porte, chiavi, molle, lanterne, pedane, alberi, rovine, giocattoli) e i 18 luoghi in 3D.

**Personaggi dei giochi arcade** contiene Nocciola con bruchi, ruspini e api, gli insetti di Orione, i robot di Agente Lince, i pistoleri,
i banditi e le macchine a vapore di Polvere da Sparo, l'eroe, la gente e i mostri di Querciaverde.

Le librerie pronte **non sono dentro il programma**: sono file `.libreria` nella cartella **Librerie** accanto a
`StudioVideogiochi.exe`. Di serie sono 29 e se ne possono aggiungere quante se ne vuole, senza ricompilare nulla.

- **Carica...**: scegli uno o più file `.libreria` dal disco (oppure trascinali sulla finestra). Lo Studio li copia nella
  cartella Librerie e da quel momento ci sono sempre. Se c'è già una libreria con lo stesso nome viene aggiornata;
  la versione di prima resta accanto come file `.bak`.
- **Salva il gioco...**: fa una libreria con tutti i personaggi, gli oggetti, gli scenari, le caselle, le musiche e gli effetti del gioco aperto
  (non le regole e le mappe).
- **In libreria...** (passando con il mouse su un elemento a sinistra) oppure **Salva in una libreria...** nei menu Personaggio, Oggetto,
  Scenario, Musica ed Effetti: mette quell'elemento in una libreria nuova o in una che c'è già.
- **Rileggi**: rilegge la cartella, se hai copiato o tolto dei file a mano. **Cartella**: la apre.

Quando sposti lo Studio, sposta insieme anche la cartella Librerie. Se manca, all'avvio lo Studio lo dice e la fa caricare.
I **giochi creati** invece restano un solo `.exe`: hanno già dentro tutto quello che usano.

## 10. Comandi

Per ogni azione (sinistra, destra, su, giù, salto, conferma, indietro, pausa) due tasti e un pulsante del joypad:
clic sulla casella e premi il nuovo tasto. Mouse sì/no, zona morta delle levette, **prova dal vivo**.
Le regole con evento "tasto premuto" o "pulsante del joypad" compaiono qui come comandi extra.
I comandi sono salvati in `comandi.cfg` e valgono anche per i giochi creati.

## 11. Comportamenti: la mente delle creature

La sezione **Comportamenti** (**Alt+9**) decide come pensano nemici, personaggi e oggetti. Non serve toccarla:
ogni personaggio ha già una mente **istintiva** ricavata dal suo tipo. Qui la rendi tua.

**Come pensa una creatura.** Dieci volte al secondo guarda cosa ha intorno (vede l'eroe? è ferita? ci sono compagni,
una cura, un proiettile in arrivo?), sente delle **emozioni** (minaccia, paura, fiducia verso l'eroe, stanchezza)
e ricorda gli **ultimi fatti** (dove ha visto l'eroe, chi l'ha colpita, chi l'ha risparmiata). Poi dà un punteggio a
13 azioni (pattuglia, insegui, attacca, aggira, cerca, fuggi, curati, chiama aiuto, schiva, guardia, riposa, amico,
rivale) e sceglie la migliore. Non cambia idea a scatti: resta sull'azione in corso per un attimo.
Le creature della **stessa specie imparano insieme** come le sconfiggi: se le schiacci saltando impareranno a
schivare i salti, se spari a tenersi a distanza. L'apprendimento ha un limite fisso: il gioco resta sempre vincibile,
e se l'eroe è in difficoltà le creature allentano un po' (*pietà*).

A sinistra ci sono i **profili** (+ Nuovo, Duplica, Elimina, oppure **Crea dal modello**: Istintivo, Lupo di branco,
Guardiano rancoroso, Codardo furbo, Cacciatore paziente, Abitante cordiale…). Al centro le schede:

| Scheda | Cosa si sceglie |
| --- | --- |
| **Carattere** | coraggio, aggressività, prudenza, socievolezza, rancore, curiosità, imprevedibilità (da 0 a 1); quanto impara, quanto cambia da una partita all'altra, sotto quale energia pensa a fuggire |
| **Azioni** | il peso di ogni azione: 0 = mai, 1 = normale, fino a 3 = la preferita |
| **Reazioni** | chiama aiuto, impara con la specie, **ricorda nella partita dopo**; le frasi degli abitanti secondo l'umore (amico, neutrale, ostile, impaurito) |
| **Chi lo usa** | clic su un personaggio per dargli il profilo; "Dallo a tutti i nemici" |
| **Oggetti** | l'**indole** degli oggetti: usura (una molla si rompe dopo qualche salto), ricarica (torna come nuova, anche monete e cure ricrescono), si rinforza o si indebolisce con l'uso, pericoli notturni o che si svegliano quando ti avvicini |
| **Partita unica** | come cambia ogni partita (vedi sotto) |

A destra il **simulatore**: cambi la situazione (distanza, energia, compagni, paura…) e vedi subito quale azione
sceglierebbe la creatura e con che punteggio, con gli stessi calcoli del gioco. **Prova con i pensieri** avvia il
gioco mostrando sopra ogni creatura cosa sta pensando (nella prova e nei giochi creati si accendono e spengono con **F9**).
Anche dalla sezione **Personaggi** puoi scegliere il **Carattere** di un personaggio e aprirlo qui.

Le regole della **Logica** conoscono la mente: eventi *diventa amico*, *chiama aiuto*, *fugge*; azioni *fiducia* e *minaccia*
(da -1 a 1) per cambiare l'umore di una creatura.

Esempi per Claude in questa sezione:
- *"Crea un profilo per lupi che cacciano in branco e dallo ai lupi"*
- *"Rendi il mercante diffidente: si fida solo se lo aiuti"*
- *"Fai che le molle si consumino dopo tre salti e tornino dopo 20 secondi"*

### Ogni partita è diversa

Ogni partita parte da un **seme** e da lì ricava tutto, sempre in modo coerente: le mappe restano quelle che hai
disegnato, cambia come le vivi. Nella scheda **Partita unica** scegli quanta varietà (spenta, leggera, media, forte) e cosa può cambiare:
carattere delle creature, **veterani** più forti o creature timide, monete e cure che si scambiano di posto,
ora del giorno e pioggia, specie **alleate o rivali** (si attaccano fra loro), fiducia iniziale degli abitanti, e un
**evento speciale** per partita: *Luna rossa*, *Nebbia*, *Giorno di festa*, *Stagione della caccia*, *Giornata calma*,
*Tesoro nascosto* (puoi vietare quelli che non vuoi). Le **variabili a caso** ricevono un valore fra minimo e massimo
a inizio partita e le regole le possono usare. Con un **seme fisso** ogni partita è identica (utile per provare un livello).

### Salvare e caricare nei giochi creati

I giochi creati salvano la partita **completa**: mappa ed eroe, energia, punti, inventario, variabili, porte aperte e oggetti
raccolti in ogni mappa, ogni creatura con le sue emozioni e i suoi ricordi, ciò che le specie hanno imparato, il seme
e l'evento della partita. Caricando, la partita riprende esattamente da dove era.

- Menu principale: **Continua** (il salvataggio più recente) e **Carica partita**.
- Pausa (**Esc**): **Salva partita** e **Carica partita**, con **tre spazi** che mostrano mappa, punti, tempo e data.
- **Salvataggio automatico** a ogni cambio di mappa, a ogni punto di controllo e quando chiudi la finestra.
- I file sono accanto all'exe (`<Gioco>.slot1.sav` … `slot3`, `<Gioco>.auto.sav`); se la cartella non è scrivibile,
  nella cartella dell'utente (`%APPDATA%\Elvantis`). Le specie che "ricordano nella partita dopo" usano `<Gioco>.memoria`.
- **Sicurezza**: ogni salvataggio ha un codice di controllo; si scrive prima un file temporaneo e il precedente resta come
  copia `.bak`. Un file rovinato o troncato non si carica e si usa la copia. Un salvataggio di una versione più nuova del
  gioco non si carica; uno vecchio viene aggiornato. Se hai cambiato il gioco dopo aver salvato, la partita si carica lo stesso
  e un avviso dice cosa è stato sistemato.

## 12. L'intelligenza artificiale in ogni sezione (Claude o IA gratuite)

### Scegliere l'IA

Menu **Gioco → Intelligenza artificiale (IA)…**, oppure il pulsante **IA** in cima alla chat. A sinistra l'elenco,
a destra come si prepara e tre campi: **Indirizzo**, **Chiave**, **Modello**. **Trova modelli** si collega e
mostra i modelli che puoi usare (serve anche per controllare che tutto funzioni); cliccane uno e premi **Usa questa IA**.
Il pallino verde nell'elenco indica l'IA in uso. La scelta resta nel file `ia_impostazioni.json` accanto allo studio.

| IA | Costo | Internet | Come si prepara |
| --- | --- | --- | --- |
| **Claude** (Anthropic) | a pagamento | sì | chiave API da console.anthropic.com (inizia con `sk-ant-`). È la più brava a creare giochi interi. |
| **Ollama** | gratis | no | installa Ollama da ollama.com; nel Prompt dei comandi: `ollama pull qwen3` (o `gemma3`, `llama3.2`, `mistral`). Indirizzo `http://localhost:11434` |
| **LM Studio** | gratis | no | installa da lmstudio.ai, scarica un modello, scheda *Developer* → **Start Server**. Indirizzo `http://localhost:1234/v1` |
| **Jan** | gratis | no | installa da jan.ai, scarica un modello, accendi il *Local API Server*. Indirizzo `http://localhost:1337/v1` |
| **Altro server locale** | gratis | no | llama.cpp (`llama-server -m modello.gguf --port 8080`), KoboldCpp, GPT4All... qualsiasi server "compatibile OpenAI". Indirizzo che finisce con `/v1` |
| **Google Gemini** | gratis con limiti | sì | chiave gratuita da aistudio.google.com/apikey |
| **Groq** | gratis con limiti | sì | chiave gratuita da console.groq.com/keys (modello di serie `llama-3.3-70b-versatile`) |
| **OpenRouter** | modelli gratuiti | sì | chiave da openrouter.ai/keys; `openrouter/free` sceglie da solo un modello gratuito, oppure uno che finisce con `:free` |
| **Mistral** | gratis con limiti | sì | piano "Experiment" su console.mistral.ai |
| **Personalizzato** | | | qualsiasi altro servizio compatibile OpenAI: indirizzo, chiave e modello |

Consigli per le IA sul tuo computer: con 8 GB di memoria scegli modelli piccoli (3-4 miliardi di parametri, per
esempio `qwen3:4b` o `gemma3:4b`); con 16 GB o una scheda video anche da 7-14 miliardi. Le IA piccole sbagliano
più spesso le richieste lunghe: chiedi una cosa alla volta ("aggiungi un drago come boss", poi "fallo sputare fuoco").
La prima risposta può essere lenta perché il modello si carica in memoria.

Se qualcosa non va, la chat lo dice in parole semplici: "il programma è acceso?" (Ollama o LM Studio spenti),
"non accetta la chiave", "limite gratuito finito per oggi" (aspetta o scegli un'altra IA), "modello non trovato"
(premi Trova modelli).

### Cosa sa fare

L'IA vede l'intero gioco, sa in quale sezione sei e cosa hai selezionato. Puoi chiedere di creare o cambiare
personaggi, oggetti, caselle, scenari, brani, effetti, regole, variabili, mappe, profili di comportamento, indole degli oggetti, varietà della partita; di scegliere l'eroe; di aggiungere una raccolta.
Ogni risposta viene **controllata** prima di entrare nel gioco: le parti sbagliate vengono scartate e mostrate,
il resto si applica e si annulla con Ctrl+Z. Dopo la risposta l'officina ti porta a ciò che è stato creato.

Esempi:
- *"Fammi un platform completo con un drago come boss finale"*
- *"Aggiungi piattaforme e 10 monete fino alla bandiera"*
- *"Quando l'eroe raccoglie 5 chiavi apri la porta del castello e suona una fanfara"*
- *"Componi una musica misteriosa per la grotta"*

## 13. Creare l'eseguibile

**Crea .exe** (o Ctrl+E) controlla il gioco e crea `<Titolo>.exe` accanto allo studio. Il gioco creato parte con:

1. intro con il logo Elvantis, "Mario Petramale presenta", il titolo e la musica;
2. "Premi un tasto o fai clic per continuare";
3. menu: **1 giocatore**, **2 giocatori (a turni)**, **Opzioni** (musica, effetti, audio, schermo intero), **Crediti**, **Esci**;
4. il gioco; **Esc** apre la pausa (Riprendi, Salva partita, Carica partita, Ricomincia, Musica, Effetti sonori, Menu principale).
   Nel menu c'è anche **Continua** quando esiste un salvataggio (vedi sezione 11).

Nel gioco creato musica ed effetti sonori si spengono **separatamente**: **F7** la musica, **F6** gli effetti, **F8** tutto
l'audio, oppure con i tre pulsanti in basso a destra, il menu Opzioni o la pausa. La scelta resta salvata accanto al gioco.

Con 2 giocatori ognuno gioca la sua partita e alla fine si confrontano i punti.
Quando si vince l'**ultimo livello**, dopo i fuochi d'artificio compare la schermata finale con i punti (un tasto, o da sola
dopo qualche secondo) e si torna al menu. Nei **rompicapo** e negli **sparatutto** (che si vincono senza bandiera) e quando
si sconfigge un boss in una mappa senza uscita, si passa da soli alla **mappa seguente** dell'elenco.
L'eseguibile è un solo file: si copia su qualsiasi PC Windows e funziona senza installare nulla.

**Licenza.** I giochi creati si possono regalare e vendere, a patto di non togliere l'intro Elvantis, i crediti
e gli avvisi delle licenze, e di non estrarre il motore o le risorse incluse. Nei **Crediti** del gioco il tasto
**L** mostra la licenza di Studio Videogiochi e quelle delle librerie open source. I disegni, le musiche e le
mappe che crei sono tuoi; immagini e suoni importati devono essere tuoi o usabili liberamente.
La licenza completa dello studio è in `LICENSE.txt`, gli avvisi delle librerie nella cartella `licenses`.

### Oggetti del motore e oggetti della libreria

Nella tavolozza dell'editor gli oggetti già pronti del motore hanno il nome in minuscolo (`moneta`, `slime`, `porta`,
`bandiera`...), quelli della libreria del gioco il loro nome (`Moneta`, `Porta`, `Chiave`, `Drago`...). Nel gioco ognuno
fa quello che dice la sua scheda: la **Porta** della raccolta Base resta chiusa finché l'eroe non ha la **Chiave**
(si apre toccandola da qualsiasi lato, anche nelle mappe viste dall'alto), mentre la `porta` del motore è l'uscita
del livello o il passaggio verso un'altra mappa. Nei **labirinti** contano come gemme sia la `gemma` del motore sia
gli oggetti della libreria da raccogliere con la variabile `gemme`; l'uscita si apre quando nella mappa non ne resta nessuna.

## 14. I tre grandi giochi di piattaforme

Nel menu **Gioco → Apri** ci sono tre giochi completi, in fondo all'elenco (**Grandi giochi di piattaforme**).
Si aprono come qualsiasi altro gioco: si provano con **F5**, si cambiano in tutte le sezioni, si salvano con
**Ctrl+S** e si trasformano in .exe con **Ctrl+E**. Ognuno ha 6 mondi con 3 livelli e un guardiano (24 mappe),
24 nemici e 6 guardiani scolpiti in 3D, paesaggi e terreno in 3D per ogni mondo, 8 musiche, effetti sonori propri e due eroi (il secondo è quello del giocatore 2).

| Gioco | Stile | Eroi | Mondi |
| --- | --- | --- | --- |
| **Lumina: le Lanterne del Mondo Spento** | 3D, notte e luci | Lia e la lucciola Pip | Bosco delle Lucciole, Miniere di Cristallo, Città dei Tetti, Ghiacciaio dell'Aurora, Fonderia dei Vapori, Torre dell'Eclissi |
| **Nora e Bullone: gli Ingranaggi del Tempo** | 3D, sei epoche | Nora e il robot Bullone | Preistoria, Antico Egitto, Medioevo, Caraibi, Far West, Anno 3000 |
| **Nilo e il Regno Capovolto** | 3D, mondi fantastici | Nilo e il pinguino Fiocco | Isole del Vento, Giardino dei Giganti, Abissi di Corallo, Fabbrica dei Giocattoli, Cuore del Vulcano, Castello Sottosopra |

Come si gioca: frecce o levetta per correre, **Spazio** salta (premuto di nuovo in aria fa il **doppio salto**),
**X** lancia (raggio di luce, chiave inglese, stelle...). Le **lanterne / i lampioni / le bandierine** sono punti di
controllo: toccati, da lì si riparte. Le **chiavi** aprono le porte chiuse; il cancello alla fine del livello del
guardiano si apre solo dopo averlo sconfitto. Le **molle** (fiori, funghi) fanno saltare altissimo.

Novità del motore usate da questi giochi, disponibili anche nei tuoi:
- **Buio** (Scenari → Buio, da 0 a 1): si vede solo intorno all'eroe, alle monete, alle lanterne e ai colpi. In *Lumina* ogni regno è al buio.
- **Sott'acqua** (Scenari → Sott'acqua): si nuota premendo più volte il salto, si affonda piano (*Abissi di Corallo*).
- **Doppio salto** (Personaggi → l'eroe → Salti in aria).
- **Punto di controllo** (Oggetti → funzione "Punto di controllo").
- **Caselle legate a uno scenario**: ogni mondo ha il suo terreno; nell'editor dei Mondi si vedono le caselle dello scenario della mappa.
- **Meteo** nuovi: lucciole, braci, polvere, bolle, foglie, polline, coriandoli, magia.
- **Secondo eroe** per il giocatore 2.

Gli stessi giochi si possono creare anche da riga di comando:
`StudioVideogiochi --crea-platform A|B|C file.gioco [Gioco.exe]` (A Lumina, B Nora e Bullone, C Nilo).
I tre giochi prendono personaggi e luoghi dalla libreria **28-GiochiDiPiattaforme**: serve la cartella Librerie accanto allo Studio.

## 15. I giochi arcade

### Creare un tuo gioco arcade (in 4 passi)

1. Premi **Giochi arcade** nella Home (o la scheda **Gioco arcade** in alto), poi **+ Crea un gioco arcade nuovo**.
   (È la stessa finestra di **Gioco → Nuovo gioco** con il genere **Arcade**.)
2. Scrivi il **titolo**, scegli il **tipo**: *Sparatutto a ondate*, *Sparatutto a formazioni*,
   *Corri e spara (run-and-gun)*, *Avventura isometrica*, *Infiltrazione a stanze*, *Salti sulla piramide* o *Scava e raccogli*; lascia "Gioco nuovo (1 livello da riempire)"
   e premi **Crea il gioco**. Nasce un gioco tuo con un livello già giocabile e tutto il materiale del tipo
   (nemici, boss, armi, sfondi, musiche, suoni).
3. Nella scheda **Gioco arcade**: a sinistra scegli la parte (Ondate/Livelli/Missioni, Nemici, Boss, Armi, Colori,
   Effetti sonori…), al centro l'elemento (**+ Nuovo** aggiunge un livello copiando l'ultimo, **Duplica**, **Elimina**),
   a destra i suoi valori (numeri con − e +, colori, scelte); l'anteprima cambia subito. Il pulsante
   **Come si usa?** riapre la guida.
4. **F5** per giocare, **Ctrl+S** per salvare il tuo gioco (file `.gioco`), **Crea .exe** per il gioco finito.
   Musica: il campo **Musica** di ogni livello (o settore/missione/località) con **Ascolta** e **Carica…** per un
   MP3/WAV/OGG/MIDI tuo; tutte le musiche e gli effetti anche nella scheda **Audio**. Puoi anche chiedere a Claude nella chat:
   *"aggiungi tre ondate sempre più difficili"*.

Con "Esempio completo da cambiare" (o "Apri e modifica" su un esempio) parti invece da uno dei sette giochi pronti.

### Mettere i tuoi personaggi, paesaggi, suoni e musiche

Tutto si fa nella scheda **Gioco arcade**, scegliendo a sinistra la parte e al centro l'elemento:

| Cosa | Dove | Campo |
|---|---|---|
| L'eroe / la navicella | **Eroi e regole** (o Caccia/Cannone e regole, Eroe e regole, Agente e regole, Barrito e regole, Nocciola e regole) | **Grafica** |
| I nemici | **Nemici** (Insetti, Alieni, Robot; in Barrito anche la creatura: 13 animali e mostri in 3D; in Nocciola bruchi, ruspini, Ape Regina e fuchi) | **Grafica** |
| I mobili da perquisire (Agente Lince) | **Mobili** | **Grafica** |
| I boss | **Boss** | **Grafica** |
| Le persone e le cose delle scene (avventura) | **Elementi delle scene** | **Grafica** |
| Il paesaggio | **Ambienti** / **Settori** / **Cieli** / **Località** | **Sfondo** |
| La musica | Missioni / Settori / Cieli / Capitoli / Boss | **Musica** (Ascolta, Carica…) |
| I suoni | **Effetti sonori** | ogni suono: Ascolta o un tuo effetto della scheda Audio |

- **Grafica → Carica immagini…**: scegli una o più immagini (PNG, JPG, BMP, GIF animata, foglio di sprite);
  si apre il Gestore delle immagini, premi **Importa**. Nasce un personaggio con il nome dell'elemento e il gioco
  lo disegna al posto del disegno originale (la miniatura compare sotto il nome del campo).
  **Animazioni** apre lo studio di animazione: il gioco usa da solo le animazioni `fermo`, `corsa`, `salto`,
  `sparo`/`attacco` e `colpito` quando ci sono. Puoi anche scegliere con **<** e **>** un personaggio o un
  oggetto disegnato da te nelle schede **Personaggi** e **Oggetti** (che nei giochi arcade sono visibili).
  "(disegno del gioco)" rimette il disegno originale.
- **Sfondo → Carica immagine…**: l'immagine diventa uno scenario e lo sfondo di quel livello. **Modifica** apre la
  scheda **Scenari** (strati, cielo, movimento). Puoi anche scegliere uno scenario disegnato da te.
- I colori, i numeri e i comportamenti restano validi: la grafica cambia solo l'aspetto.

### I sette esempi

Sono sette giochi completi, scritti per lo Studio e modificabili in ogni parte. Si aprono dalla scheda
**Gioco arcade** ("Apri e modifica") o da **Gioco → Apri** (elenco **Giochi arcade**). Hanno lo stesso flusso dei giochi creati: intro Elvantis, menu con 1 o 2 giocatori (a turni),
opzioni, crediti, salvataggi; si giocano con tastiera, mouse o joypad.

| Gioco | Genere | Contenuto |
| --- | --- | --- |
| **Stellaria: l'Invasione dei Prismi** | sparatutto a ondate, 3D | 30 ondate in 6 cieli, alieni di cristallo che lasciano la formazione e si lanciano sul cannone, disco bonus, potenziamenti, combo di colore |
| **Sciame di Orione** | sparatutto a formazioni, insetti in 3D | 15 livelli in 5 settori, insetti che entrano in volo e si tuffano, un boss ogni 3 livelli, armi bonus |
| **Polvere da Sparo: Commando del West** | run-and-gun, personaggi e macchine in 3D | 10 missioni con boss, due pistoleri (giocatore 2), ostaggi che danno armi, carro corazzato "Bisonte", dinamite |
| **Il Regno di Querciaverde** | avventura in scene 3D viste di tre quarti | 12 capitoli e 60 località, missioni "!", mercato, ricette, combattimenti, zaino, mappa |
| **Agente Lince: la Torre di Cobalto** | infiltrazione a stanze, 3D | 6 settori di una torre, stanze con ascensori, 5 robot di guardia, 10 mobili da perquisire, frammenti del codice da ricomporre a tempo |
| **Barrito e la Piramide degli Elementi** | salti su una piramide di pietra, personaggi e paesaggi in 3D | 24 livelli in 6 mondi (giardino, spiaggia, ghiaccio, fonderia, isole, castello), gradini che cambiano colore con 4 regole, 5 nemici, nuvolette di fuga, fuoco, ghiaccio, fulmine e terremoto |
| **Nocciola e il Frutteto Sotterraneo** | scava e raccogli, 3D | 24 livelli in 4 mondi (frutteto di primavera, vigna d'autunno, bosco dei funghi di notte, serra di cristallo), gallerie da scavare, pesi che cadono, bruchi e ruspini, seme rimbalzino, Ape Regina |

**Come si gioca a Querciaverde.** Tutto si fa con un clic: sugli alberi, le rocce, i campi e i pesci per
raccogliere (serve l'attrezzo giusto e costa energia), sulle persone con il **!** per avere una missione e con
il **?** per consegnarla, sui nemici per combattere (vinci se la tua **potenza**, data da arma e armatura, è almeno
quella scritta sopra di loro; perdi un po' di vita), sulle **frecce dorate** per cambiare località, sulla locanda
per riposare. Nei quattro angoli ci sono **Diario**, **Mappa** (viaggio rapido), **Lavori** (ricette) e **Zaino**;
nella barra in basso ritratto, oro, vita, energia, potenza, posti nello zaino e il cibo da usare al volo.
Un capitolo finisce quando tutte le sue missioni sono compiute. Si salva **in qualsiasi momento** dal menu di
pausa (Esc). Clic destro, **Z** o **B** chiudono le finestre; con il joypad la levetta muove il puntatore e
**X/Y** salta all'elemento successivo.

**Come si gioca ad Agente Lince.** L'intelligenza artificiale OBERON-9 sta per spegnere la città: l'agente
acrobatica Lince entra nella Torre di Cobalto. Ogni **settore** è una griglia di stanze (la mappa è in alto a destra:
le stanze visitate si accendono, il puntino giallo indica mobili ancora da perquisire, quello viola la Sala del Nucleo).
Le stanze hanno quattro piani collegati da **ascensori**: sulla piattaforma **Su/Giù** la muovono di un piano;
vicino al pozzo **Su/Giù** la chiamano al tuo piano. Gli ascensori che arrivano in cima o in fondo portano nella
stanza sopra o sotto; le **porte** verdi ai lati portano nelle stanze accanto. **Spazio** (o A, o clic) fa la
**capriola**: correndo è un salto lungo che supera robot e pozzi, da fermi un saltello. Tieni premuto **Su** davanti a
un mobile per **perquisirlo** (la barra si riempie; se ti interrompi riprendi da lì): dentro puoi trovare un
**frammento del codice**, un **cronometro** (secondi in più), un **impulso** (Z, X, B o clic destro: blocca i robot
della stanza per qualche secondo) o documenti segreti (punti). Se un robot ti tocca o una scarica ti colpisce perdi
secondi. I robot: **Ronzino** (pattuglia), **Vedetta** (sentinella che si gira e spara; il cono giallo è la sua
vista: salta la scarica), **Segugio** (corre verso di te se ti vede), **Grillo** (saltella), **Lucciola** (drone
che sale e scende: passaci sotto quando è alto o saltalo quando è basso). Con tutti i frammenti vai nella **Sala
del Nucleo** e premi **Su** alla console: per ricomporre il codice porta tutte le tacche in alto; ogni anello che
giri (Frecce per scegliere, Su/Spazio/clic per girare) fa girare anche quelli vicini. Il tempo che avanza diventa
bonus. Se il tempo finisce, la partita è persa. Si salva in automatico all'inizio di ogni settore e a ogni frammento.
Nello Studio si cambiano **Settori** (stanze in larghezza e altezza, frammenti, tempo, quali robot e quanti, mobili per
stanza, colori, musica, effetti; **Pianta fissa** 0 = le stanze cambiano a ogni partita, un numero = sempre la stessa
pianta), **Robot** (comportamento, velocità, vista), **Mobili** (forma, colore, secondi per perquisire), **Agente e
regole** (corsa, capriola, secondi persi, impulsi, cosa c'è nei mobili) ed **Effetti sonori**.

**Come si gioca a Barrito e la Piramide degli Elementi.** Barrito ha due zampe, una testa con due occhi grandi e il naso a
tromba. Deve riaccendere gli smalti delle piramidi: salta **in diagonale** da un gradino all'altro e ogni gradino su cui
atterra cambia colore; in alto, accanto a **COLORA**, vedi il colore di partenza e quello da raggiungere. Quando tutti i
gradini hanno il colore giusto il livello è finito (bonus, più un bonus per ogni nuvoletta non usata).
**Comandi:** con le frecce **Su** = in alto a destra, **Destra** = in basso a destra, **Giù** = in basso a sinistra,
**Sinistra** = in alto a sinistra; oppure **due frecce insieme** (o W/A/S/D), la **levetta del joypad in diagonale**,
o un **clic** dalla parte del cubo dove vuoi saltare. Se salti fuori dalla piramide cadi e perdi una vita.
**Le regole dei colori** (una per livello): *Un salto basta*; *Due salti* (prima il colore di mezzo, poi quello
giusto); *Avanti e indietro* (se ripassi su un cubo già fatto torna al colore di partenza); *Il colore torna indietro*
(due salti, ma ripassando torna al colore di mezzo).
**La dimostrazione.** Prima di ogni livello un riquadro mostra una piccola piramide: Barrito salta avanti e indietro
su due cubi e si vede, salto per salto, come cambiano i colori con la regola di quel livello ("colore di mezzo",
"colore giusto!", "attento: torna indietro!"). Dura 5 secondi; un tasto o un clic la salta. In **Barrito e regole**
il campo **Dimostrazione prima del livello** ne cambia la durata (0 = niente dimostrazione).
**I nemici:** la **Raganella** velenosa scende saltando dalla parte dove sei tu; il **Mollosso**, un mastino di ferro
montato su una molla, cade schiacciato, in fondo scatta e ti insegue (e cerca di arrivare dove stai per atterrare); lo
**Spettro** scolora i gradini già fatti e scappa quando ti avvicini: se lo prendi fai punti; lo **Scarabeo d'oro**, se lo
prendi, ferma tutti i nemici per qualche secondo; il **Ragno** sale dagli angoli in basso e si arrampica di lato verso di te.
**Gli elementi** arrivano nei livelli avanzati, su un gradino a caso, e valgono **per tutti, nemici compresi**. Il
gradino avvisa sempre un momento prima. Il **fuoco** (dal livello 13) brucia chi ci sta sopra; il **ghiaccio** (dal
livello 9) blocca il primo che ci passa; il **fulmine** (dal livello 17) blocca per 5 secondi chi sta sul gradino colpito;
il **terremoto** (dal livello 21) fa tremare un gradino solo e chi ci sta sopra salta su un gradino vicino. Un nemico
bloccato non fa male: saltagli addosso e lo butti giù dalla piramide.
**Le nuvolette** ai bordi: salta su una nuvoletta (fuori dal bordo, alla sua altezza) e ti riporta in cima; se il Mollosso
ti stava inseguendo salta dietro di te e cade giù (500 punti). Si salva in automatico all'inizio di ogni livello.
Nello Studio si cambiano **Livelli** (file di gradini da 3 a 9, regola dei colori, i tre colori, il colore della pietra,
il paesaggio in 3D, quante volte al minuto arrivano fuoco, ghiaccio, fulmine e terremoto, quante nuvolette, quanti nemici
di ogni tipo in campo insieme, secondi fra un arrivo e l'altro, velocità, bonus, musica, effetti speciali, sfondo tuo),
**Nemici** (creatura fra 13, colori, comportamento, velocità, punti, grafica tua), **Barrito e regole** (colori, durata del
salto, vite, vite extra, punti, secondi di blocco di ghiaccio e fulmine, scritte, musiche) ed
**Effetti sonori**. Con **Gioco nuovo (1 livello da riempire)** parti da una sola piramide e aggiungi i livelli con **+ Nuovo**.

**Come si gioca a Nocciola e il Frutteto Sotterraneo.** Nocciola, lo scoiattolo minatore con l'elmetto e la lampada,
scende sotto il frutteto: dove cammina **scava una galleria**. Il livello finisce quando ha raccolto **tutti i frutti**
sepolti oppure quando ha fermato **tutti i nemici** del livello (in alto vedi quanti frutti e quanti nemici mancano). Otto frutti presi uno dopo
l'altro senza fermarsi danno un bonus.
**Comandi:** frecce o W/A/S/D (o la levetta del joypad) per muoversi; tieni premuto il **clic sinistro** dalla parte
dove vuoi andare. **Spazio** (o A del joypad, Z, X o clic destro) lancia il **seme rimbalzino**: corre nelle gallerie,
cerca il nemico più vicino e lo ferma, poi ricresce in mano a Nocciola dopo qualche secondo (se non trova nessuno torna
indietro). **I pesi** (angurie, zucche, pigne giganti, palle di neve) traballano e **cadono** quando sotto si apre una
galleria: schiacciano i nemici (più ne prendono insieme, più punti) ma anche Nocciola; spinti di lato si spostano di una
casella. Un peso caduto si rompe e per qualche secondo si può raccogliere per altri punti.
**I nemici** escono dal **ceppo** in mezzo al campo: i **Bruchi Brontoloni** camminano solo nelle gallerie e ti
inseguono, ma se non ti raggiungono si arrabbiano e si mettono a scavare; i **Ruspini** (scarabei con la pala) scavano
dritti verso di te. Alcuni bruchi hanno un **fiore** in testa: fermarli dà un **petalo**; con 7 petali hai una vita in più.
A metà dei frutti sul ceppo compare il **barattolo di miele**: prendilo e arrivano l'**Ape Regina** e due **fuchi**, che
volano attraverso la terra: fermarli vale tanti punti. Si salva in automatico all'inizio di ogni livello.
Nello Studio si cambiano **Livelli** (paesaggio, frutto, peso, colori della terra e del cielo, buio, gruppi di frutti,
pesi, quanti bruchi e ruspini da fermare e quanti in campo insieme, ogni quanti secondi escono, velocità, bruchi col fiore,
miele, bonus, gallerie nuove ogni partita, musica, effetti speciali, sfondo tuo), **Nemici** (bruco, ruspino, Ape Regina,
fuco: colori, velocità, punti, pazienza prima di arrabbiarsi, grafica tua), **Nocciola e regole** (colori del pelo,
dell'elmetto e della sciarpa, velocità, vite, vite extra, punti, il seme rimbalzino, petali per una vita, scritte,
musiche) ed **Effetti sonori**. Con **Gioco nuovo (1 livello da riempire)** parti da un solo campo e aggiungi i livelli con **+ Nuovo**.

**Nemici che ragionano.** In Sciame, Nocciola, Agente Lince, Polvere da Sparo e Querciaverde c'è il campo **Astuzia** (nelle regole
generali del gioco): più è alto, più i nemici tagliano la strada, schivano i colpi, attaccano in coppia e si avvisano fra loro; a 0
fanno solo il loro giro. In Querciaverde i nemici ti vedono arrivare, ti inseguono e il combattimento è un duello a turni animato. In Stellaria
ogni ondata ha il campo **Alieni che si lanciano sul cannone** (0 = mai).

**Ogni partita è diversa.** Il seme della partita cambia le formazioni, i nemici, le capsule, i prezzi del
mercato e le borse di monete perse. Il **regista** (IA adattiva) osserva come giochi (precisione, vite perse,
tempo) e regola la sfida fra facile e difficile; in Querciaverde cambia quanta vita costano i combattimenti e i prezzi.

**Modificarli nello Studio.** La sezione **Gioco arcade** mostra le categorie del gioco aperto (per Querciaverde:
Capitoli, Località, Elementi delle scene, Missioni, Oggetti, Ricette, Nemici, Eroe e regole, Effetti sonori).
Ogni elemento si aggiunge, duplica, elimina e cambia; a destra l'**anteprima** mostra il pilota automatico che
gioca con i tuoi dati. **Prova da qui (F5)** parte dal livello/capitolo scelto, **Crea .exe** fa il gioco completo.
La musica dei giochi è nella sezione **Audio** (si riscrive nota per nota) e si sceglie nei campi "Musica";
gli effetti sonori si sostituiscono con quelli creati in Audio. Anche **Claude** può cambiare i dati
("aggiungi un capitolo nel deserto", "rendi i boss più forti").

Da riga di comando: `StudioVideogiochi --crea-arcade stellaria|sciame|polvere|querciaverde|lince|piramide|frutteto Gioco.exe [base.exe [progetto.gioco]]`;
`--prova-arcade nome secondi` fa giocare il pilota automatico e controlla i salvataggi.

### La Sala giochi: 50 giochi nei generi delle sale giochi 1980-1986

Nella scelta dei giochi arcade (scheda **Gioco arcade → Altri giochi arcade**, oppure **Gioco → Nuovo gioco → Arcade**)
i giochi sono divisi in schede: **Giochi di Elvantis** (i sei di prima), **Labirinti e inseguimenti**, **Piattaforme e
scalate**, **Sparatutto spaziali**, **Guerra e azione**, **Corse, sport e varie**. Sono giochi **originali** (nomi,
personaggi, livelli e musiche nuovi) nei generi più famosi delle sale giochi, disegnati in alta risoluzione.
Ognuno si apre, si cambia (livelli, nemici, colori, velocità, musiche, effetti, grafica e sfondi tuoi) e diventa un .exe,
e con **Gioco nuovo (1 livello da riempire)** ne fai uno tuo dello stesso tipo. Ogni gioco ha da 8 a 10 livelli, il regista
(IA adattiva), il salvataggio a ogni livello e partite sempre diverse.

**Comandi comuni:** frecce, WASD o levetta per muoversi; **Spazio / J / clic sinistro / A del joypad** = azione;
**Z / X / K / Ctrl / B del joypad** = azione speciale (dove c'è); **Esc / P / Start** = pausa.

**Categoria 1 – Labirinti e inseguimenti (10 giochi)**

| Gioco | Cosa fai | Azione / speciale |
|---|---|---|
| **Bocconcino nel Giardino dei Semi** | La castagna mangia tutti i semi fra le siepi; quattro spiritelli del vento la inseguono, le bacche d'oro li fanno scappare. | – |
| **Lumilla e i Quartieri della Notte** | La lucciola accende i lumini di quattro quartieri al buio; le falene la inseguono, le lanterne magiche le fanno scappare. | – |
| **Tappo Rally** | La macchinina raccoglie le bandierine in una città grande con il radar, prima che finisca la benzina; massi da evitare. | Azione = nuvola di fumo che ferma gli inseguitori |
| **Il Pennello di Tinta** | Tinto ridipinge il graticcio: ogni riquadro chiuso si riempie di colore. Dipingi i quattro angoli e i barattoli si lavano via. | Azione = salto sopra i barattoli (pochi per livello) |
| **Grillo Ventaglio e i Cancelletti Rotanti** | Raccogli il polline; spingendo i cancelletti li giri e chiudi la strada agli insetti. Cuori blu = punti doppi, tripli, ×5; lettere F-I-O-R-E = una vita; funghetti velenosi; l'ortaggio al centro congela gli insetti. | – |
| **Zappetta e il Sottosuolo Gommoso** | Scava gallerie e gonfia di schiuma Goblin e Draghetti di fuoco (quattro spruzzi). I massi cadono e schiacciano; i mostri diventano fantasmi e passano nella terra; ortaggio bonus dopo due massi. | Azione = schiuma (tenendola premuta giri senza muoverti) |
| **Foca Brezza e i Blocchi di Ghiaccio** | Spingi i blocchi: scivolano e schiacciano i draghetti di ghiaccio. Un blocco bloccato si rompe (con l'uovo dentro); spingendo il muro del bordo stordisci chi lo tocca; tre cristalli in fila = bonus. | Azione = spingi / rompi |
| **Il Sepolcro di Sabbiadoro** | Sabina attraversa una tomba lunga che scorre: chiave d'oro, porta in fondo, tesori, nidi di cobra, pipistrelli, scarabei e mummie. L'olio della lanterna finisce. | Azione = raggio a destra/sinistra; speciale = lampo che pulisce lo schermo |
| **Ricciolo il Riccio Guardiano** | Nel museo a piani recuperi gli oggetti rubati dalle Volpi Ladre, saltando sui tappeti elastici (si consumano). Le porte aperte stordiscono le volpi, le porte magiche le spazzano via; dopo 40 secondi arriva il Volpone. | Azione = apri/chiudi la porta |
| **Quattro Lame per Rocca Buia** | Sotterraneo visto dall'alto: distruggi i covi dei mostri, prendi chiavi per le porte, cibo per la salute (scende da sola), tesori, e scendi dalla botola. Quattro eroi: Cavaliera, Cacciatore, Alchimista, Giullare (in 2 giocatori uno diverso per giocatore). | Azione = colpo; speciale = pozione che colpisce tutti i mostri vicini |

Da riga di comando: `--crea-arcade bocconcino|lumilla|tappo|pennello|grillo|zappetta|foca|sepolcro|ricciolo|rocca Gioco.exe [base.exe]`.

**Categoria 2 – Piattaforme e scalate (10 giochi)**

| Gioco | Cosa fai | Azione / speciale |
|---|---|---|
| **Scalata al Cantiere Ventoso** | Rita la carpentiera sale le travi inclinate del cantiere e le scale fino a Micio; l'orso Brontolo fa rotolare i tubi, quelli che finiscono nel bidone diventano scintille. Il bonus scende col tempo. | Azione = salto; la chiave inglese spacca tubi e scintille per qualche secondo |
| **Liana della Giungla** | La ragazza della giungla sale e scende le liane (con due liane va più veloce) e cammina sui rami per arrivare alla chiave in alto; ragni e uccelli scendono lungo le liane, i frutti toccati cadono e li spazzano via. | Azione = salto di lato |
| **Due Spazzacamini** | Tizzo (e Cenere, giocatore 2) colpiscono il piano da sotto per rovesciare i nemici e poi li spingono giù; il soffietto al centro rovescia tutti; monete e fiammelle. | Azione = salto |
| **Chef Pepita e la Torre del Tramezzino** | La cuoca cammina sugli strati del tramezzino e li fa cadere fino ai piatti; topi, scarafaggi e ragni la inseguono. Uno strato che cade li schiaccia. | Azione = spolverata di farina che stordisce |
| **Fiammiferino e le Micce** | Salti altissimi e planate col mantello per spegnere i petardi: quello con la miccia accesa, preso in ordine, vale il doppio. Gufetti di latta, pipistrelli, trottole; la Stella blu trasforma i nemici in monete. | Azione = salto (tenuto = planata) |
| **Mamma Marta sulla Rupe** | La mamma coi guantoni sale i piani della rupe per riprendere il piccolo Pallino: le gazze tirano pigne alte e basse, il Gazzone le lascia cadere dall'alto. Bacche e campanella. | Azione = pugno; speciale (o Su) = salto; Giù = abbassati |
| **Scavatesori** | Ugo raccoglie le monete nelle gallerie del Barone Taccagno: corre sui mattoni, sale le scale, si appende alle corde. Prese tutte le monete appare la scala d'oro. | Azione = scava una buca davanti; speciale = scava dietro. Gli sgherri cadono nelle buche; se la buca si chiude tornano in cima |
| **Gemelli Schiuma** | I draghetti Favilla e Brezza (il gemello lo muove il computer; in due si gioca a turni) chiudono le creature nelle bolle e scoppiandole le trasformano in frutta che cade, rotola e rimbalza; più bolle insieme valgono il doppio, il quadruplo... Cento livelli in dieci mondi in 3D, un mostro ogni dieci livelli e Re Cenere al centesimo. Le creature vedono, sentono, inseguono, aggirano, schivano le bolle e liberano i compagni; ogni attacco si annuncia. Le bolle con fulmine, fuoco e acqua sono armi. Nello Studio si scelgono per ogni livello mondo, disegno delle piattaforme, creature, mostro e la sua energia, bolle magiche; in *Eroe e regole* ci sono i colori dei draghetti, il gemello e l'intelligenza delle creature. | Azione = bolla; speciale (o Su) = salto, tenuto per rimbalzare sulle bolle |
| **Il Cavaliere di Latta e la Notte delle Streghe** | Ser Stagno corre verso destra fra zombi, corvi, rospi sputafuoco, fantasmi e il Ghignetto; al primo colpo perde l'armatura e resta in mutande. Vasi con armi, armature e monete; bandiera a metà; un guardiano in fondo a ogni livello. 8 livelli. | Azione = lancia (o pugnale, torcia, ascia); speciale (o Su) = salto |
| **Ciottolo dell'Isola** | Il ragazzo dell'età della pietra corre sull'isola: l'energia cala sempre e si mangia la frutta. Nelle uova: ascia di pietra, skateboard, fatina... o il fungo amaro. Sassi, falò, ricci, rane, pipistrelli, serpenti e il Grande Orso. 8 livelli. | Azione = ascia; speciale (o Su) = salto |

Da riga di comando: `--crea-arcade cantiere|liana|spazzacamini|pepita|fiammiferino|marmotta|scavatesori|schiuma|cavaliere|ciottolo Gioco.exe [base.exe]`.

**Categoria 3 – Sparatutto spaziali (10 giochi)**

| Gioco | Cosa fai | Azione / speciale |
|---|---|---|
| **Guardiano delle Colonie** | La navetta vola sopra un pianeta che gira tutto intorno (radar nella barra in alto): difendi i coloni dai Rapitori, riprendi quelli che cadono e posali a terra. Se i coloni finiscono, i nemici diventano Mutanti. Bombardieri, Baccelli, Sciamini, Cacciatori. | Azione = laser; speciale = bomba a tutto schermo; C / Y = iperspazio |
| **Ali di Brace** | Lo Scudo Celeste spara alle Scintille e alle Fenici (le ali si spaccano e ricrescono, va colpito il corpo); in fondo la Nave Madre: buca il nastro e lo scafo e colpisci il Re Brace. | Azione = due colpi alla volta; speciale = scudo (la nave sta ferma) |
| **Cupole di Vetro** | Difendi sei città sotto le cupole dalle meteore che cadono e dai Bombardieri: il mirino si muove col mouse, tre batterie con i colpi contati, le esplosioni fanno catena. | Clic = batteria più vicina; Z/X = sinistra; C = destra |
| **Il Bruco di Rovo** | Lo gnomo Spruzzino difende l'orto dal bruco che scende fra i funghi; ogni pezzo colpito diventa un fungo. Ragnetto, Scarabeo e Rospo Velenoso. | Azione = spruzzo continuo |
| **Il Pozzo dei Cristalli** | Giri sul bordo di un pozzo a 16 corsie (8 forme) e spari giù: Pinze, Cisterne, Punte, Pulsar, Frizzi. Alla fine ti tuffi evitando le spine. | Azione = sparo; speciale = Lampo (2 per pozzo) |
| **Incursione Carburante** | Il jet Rondone attraversa sei sezioni (montagne, grotta dei dischi, meteore, città, labirinto, base): la benzina cala, si fa il pieno colpendo i serbatoi; in fondo bombarda la base. | Azione = sparo; speciale = bomba |
| **Stazioni di Nebbia** | La Stella Bianca vola in otto direzioni in uno spazio che si avvolge: distruggi le stazioni (sei cannoni o il nucleo aperto) guardando il radar. Asteroidi, mine, Caccia, Siluri; la Spia fa scattare l'allarme rosso. | Azione = spara davanti e dietro |
| **Fortezza Obliqua** | Il caccia Cuneo vola in una fortezza vista di sbieco: altimetro e ombra per la quota, varchi, muretti, barriere elettriche, cannoni, razzi, serbatoi; fra le fortezze la battaglia nello spazio, in fondo il Colosso. | Azione = sparo |
| **Spirale verso il Sole** | La nave Girasole gira attorno allo schermo e spara verso il centro; le squadriglie entrano a spirale. Il satellite di mezzo dà il colpo doppio; ogni ondata è un balzo verso il prossimo pianeta, fino al Sole. | Azione = sparo |
| **Rotta Prismatica** | La nave Prisma attraversa i mondi di cristallo: le capsule accendono la barra in basso (Velocità, Missile, Doppio, Laser, Ombra, Scudo). Montagne e giardini di cristalli, basi coi portelli, in fondo la Corazza: abbatti gli scudi e colpisci il nucleo. | Azione = sparo; speciale = prendi il potenziamento acceso |

Da riga di comando: `--crea-arcade guardiano|brace|cupole|rovo|pozzo|incursione|nebbia|obliqua|spirale|prismatica Gioco.exe [base.exe]`.

**Categoria 4 – Guerra e azione (10 giochi)**

| Gioco | Cosa fai | Azione / speciale |
|---|---|---|
| **Radar Verde: Duello di Carri** | Guidi un carro in un campo di battaglia in 3D fra vulcani e montagne: rocce e bunker per ripararsi, il radar mostra Rospi, Calabroni, Saette e il Disco. | Azione = cannone |
| **Fante e Cingolo** | Il fante Tenace sale la valle verso il Fortino: spara dove punta, lancia bombe a mano oltre i sacchetti e sale sui carri Cingolo vuoti (se prendono fuoco, scendi!). | Azione = sparo; speciale = bomba a mano; C / Y = sali o scendi dal carro |
| **Cieli di Ieri** | La Lancetta resta al centro e il cielo gira intorno: otto epoche (biplani, caccia a elica, jet, elicotteri, dischi volanti); abbattuti abbastanza aerei arriva la Nave Madre dell'epoca. | Azione = sparo |
| **Freccia d'Argento** | Sparatutto verticale con due armi: il laser per chi vola e le bombe sul mirino per torrette, carri e cupole. Obelischi nascosti e in fondo la Fortezza Ottagonale. | Azione = laser; speciale = bomba sul mirino |
| **Rover delle Dune Lunari** | Il rover Ciottolino corre sulle dune: salta i crateri, spacca i sassi col cannone davanti e abbatte col cannone in alto i dischi che sganciano bombe. Il percorso è segnato da lettere. | Azione = due cannoni; Su / speciale = salto; Destra / Sinistra = più veloce / più piano |
| **Arena dei Mille Robot** | Nova affronta ondate di robot in un'arena chiusa: Bulloni, Colossi indistruttibili, Piloni elettrici, Uova che sfornano Ronzini. Salva la famiglia Sereni: ogni persona vale di più. | Frecce = muovi; mouse = dove sparare; Z = tieni ferma la mira |
| **Rotta dei Gabbiani** | L'idrovolante Gabbiano vola sull'oceano: squadriglie di Passeri, Rondini e Falchi, Bombardieri e navi. Le squadriglie rosse lasciano premi; in fondo a ogni rotta l'Albatro a sei motori. | Azione = sparo; speciale = giro della morte |
| **Sergente Roccia** | Il Sergente risale da solo il Canyon del Sole: soldati, lanciatori, trincee, baracche, moto, fiumi da passare sui ponti, prigionieri da liberare e la squadra che esce dal Cancello. | Azione = mitra; speciale = bomba a mano (contate) |
| **L'Incursore Silenzioso** | Sparviero attraversa la Base del Faro col coltello: soldati, saltatori, tiratori, cani e mortai. Gli Ufficiali lasciano Lanciafiamme, Razzo o Granate; in fondo la squadra del camion. | Azione = coltello; speciale = arma raccolta; Su = salto o scala |
| **Due Cuori di Giungla** | Ruggine e la compagna Corallo (che spara da sola) risalgono la giungla: fiumi da guadare, casematte, carri Cobra. I carri Tigre vuoti si guidano finché c'è benzina. In fondo il Tempio di Cobra. | Azione = mitra; speciale = granata; C / Y = sali o scendi dal carro |

Da riga di comando: `--crea-arcade radar|fante|cieli|freccia|rover|arena|gabbiani|roccia|incursore|giungla Gioco.exe [base.exe]`.

### Il collaudo con 50 giochi

Lo studio contiene una prova automatica che crea **50 giochi completi** in 8 categorie (piattaforme, mondo aperto,
sparatutto aereo, carri armati, avventura, labirinti, rompicapo, arcade) usando gli stessi strumenti che usi tu:
Nuovo gioco, raccolte della libreria, i comandi di Claude, la Logica, gli effetti speciali e "Crea il gioco" per gli arcade.
Poi un pilota automatico gioca ogni gioco dall'inizio alla fine, salva e riapre la partita, e crea gli eseguibili:

```
StudioVideogiochi.exe --collaudo cartella                       i 50 giochi (.gioco ed .exe) e il rapporto.txt
StudioVideogiochi.exe --collaudo cartella - 12                  solo il gioco numero 12
```

I file `.gioco` si aprono nello studio (Gioco → Apri) per vederli e cambiarli.

## 16. Tasti utili

| Tasto | Dove | Cosa fa |
| --- | --- | --- |
| F1 | officina | aiuto |
| F2 / F3 | officina | apri-chiudi la chat / scrivi a Claude |
| F5 | ovunque | prova il gioco |
| F7 | officina | musica dello studio accesa/spenta (gli effetti restano) |
| F7 / F6 | prova del gioco e giochi creati | musica / effetti sonori del gioco, separati |
| F8 | ovunque | audio acceso/spento |
| F11 | ovunque | schermo intero |
| Alt+1…9 | officina | cambia sezione |
| F9 | prova del gioco e giochi creati | mostra/nasconde i pensieri delle creature |
| Ctrl+S, Ctrl+O, Ctrl+N, Ctrl+E | officina | salva, apri, nuovo, crea .exe |
| Ctrl+Z, Ctrl+Y | officina | annulla, ripeti |
| Canc / Backspace | Mondi | cancella l'oggetto o i blocchi selezionati |
| Ctrl+C, Ctrl+V | Mondi | copia e incolla l'oggetto o i blocchi selezionati |
| Esc | Mondi | toglie la selezione |
| Canc, Ctrl+D | Effetti speciali | elimina, duplica l'effetto scelto |

## 17. File e cartelle

| Percorso | Contenuto |
| --- | --- |
| `giochi\*.gioco` | i tuoi giochi (un file ciascuno, con immagini e suoni dentro) |
| `giochi_recenti.txt` | gli ultimi giochi aperti |
| `immagini\` | immagini importate nelle mappe |
| `claude_chiave.txt` | la chiave di Claude (non condividerla) |
| `ia_impostazioni.json` | l'IA scelta e le impostazioni (e le chiavi) delle IA gratuite (non condividerlo) |
| `comandi.cfg`, `studio.opzioni` | comandi e opzioni audio |
