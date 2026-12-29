// I giochi della Sala giochi (50 giochi arcade originali nei generi delle sale giochi 1980-1986).
// Ogni gioco: SALA_GIOCO(funzione che lo crea) e SALA_INFO(nome, titolo, tipo, descrizione, categoria, funzione).
// Categorie: 1 Labirinti e inseguimenti, 2 Piattaforme e scalate, 3 Sparatutto spaziali, 4 Guerra e azione, 5 Corse, sport e varie.
// (Questo file si include piu' volte: niente #pragma once.)

SALA_GIOCO(CreaBocconcino)
SALA_INFO("bocconcino", "Bocconcino nel Giardino dei Semi", "Labirinto: mangia i semi",
          "Una castagna golosa mangia i semi fra le siepi; quattro spiritelli del vento la inseguono, le bacche d'oro li fanno scappare.", 1, CreaBocconcino)

SALA_GIOCO(CreaLumilla)
SALA_INFO("lumilla", "Lumilla e i Quartieri della Notte", "Labirinto: accendi i lumini",
          "Una lucciola accende i lumini di quattro quartieri al buio: ogni lumino acceso fa luce. Falene che inseguono, lanterne magiche, frutti che girano.", 1, CreaLumilla)

SALA_GIOCO(CreaTappo)
SALA_INFO("tappo", "Tappo Rally", "Labirinto: rally con il radar",
          "Una macchinina guidata da un tappo di sughero raccoglie le bandierine in una grande citta' con il radar. Inseguitori, massi, nuvole di fumo e benzina.", 1, CreaTappo)

SALA_GIOCO(CreaPennello)
SALA_INFO("pennello", "Il Pennello di Tinta", "Labirinto: dipingi i riquadri",
          "Tinto l'imbianchino ridipinge il graticcio di un vecchio palazzo: ogni riquadro chiuso si riempie di colore. Barattoli dispettosi, pochi salti, i quattro angoli per lavarli via.", 1, CreaPennello)

SALA_GIOCO(CreaGrillo)
SALA_INFO("grillo", "Grillo Ventaglio e i Cancelletti Rotanti", "Labirinto: cancelletti girevoli",
          "Un grillo con le ali a ventaglio raccoglie il polline e gira i cancelletti per chiudere la strada agli insetti. Cuori blu, lettere F-I-O-R-E, funghetti velenosi, ortaggio che congela.", 1, CreaGrillo)

SALA_GIOCO(CreaZappetta)
SALA_INFO("zappetta", "Zappetta e il Sottosuolo Gommoso", "Labirinto: scava le gallerie",
          "Una piccola minatrice scava gallerie nel giardino e gonfia di schiuma i Goblin e i Draghetti di fuoco. Massi che cadono, mostri fantasma che passano nella terra, ortaggi bonus.", 1, CreaZappetta)

SALA_GIOCO(CreaFoca)
SALA_INFO("foca", "Foca Brezza e i Blocchi di Ghiaccio", "Labirinto: spingi il ghiaccio",
          "Una foca con la sciarpa spinge i blocchi di ghiaccio per schiacciare i draghetti di ghiaccio. Uova nascoste nei blocchi, muretto da scuotere, tre cristalli da mettere in fila.", 1, CreaFoca)

SALA_GIOCO(CreaSepolcro)
SALA_INFO("sepolcro", "Il Sepolcro di Sabbiadoro", "Labirinto: la tomba a scorrimento",
          "Sabina l'esploratrice attraversa una lunga tomba che scorre: chiave d'oro, porta d'uscita, tesori. La lanterna spara solo di lato, il lampo fa sparire le creature, l'olio finisce.", 1, CreaSepolcro)

SALA_GIOCO(CreaRicciolo)
SALA_INFO("ricciolo", "Ricciolo il Riccio Guardiano", "Labirinto: museo coi trampolini",
          "Un riccio guardiano recupera gli oggetti rubati dalle Volpi Ladre in un museo a piani: trampolini che si consumano, porte da spalancare sulle volpi, porte magiche con l'onda di luce.", 1, CreaRicciolo)

SALA_GIOCO(CreaRocca)
SALA_INFO("rocca", "Quattro Lame per Rocca Buia", "Labirinto: sotterranei dei quattro eroi",
          "Cavaliera, Cacciatore, Alchimista o Giullare nei sotterranei di Rocca Buia: covi che sfornano mostri, salute che cala, cibo, chiavi, porte, pozioni e la botola per scendere.", 1, CreaRocca)

// ---------------- Categoria 2: Piattaforme e scalate ----------------
SALA_GIOCO(CreaCantiere)
SALA_INFO("cantiere", "Scalata al Cantiere Ventoso", "Piattaforme: travi e scale",
          "Rita la carpentiera sale l'impalcatura per salvare Micio: l'orso Brontolo fa rotolare i tubi giu' per le travi. Salti, scale, chiave inglese a tempo, scintille dal bidone.", 2, CreaCantiere)

SALA_GIOCO(CreaLiana)
SALA_INFO("liana", "Liana della Giungla", "Piattaforme: liane e frutti",
          "Una ragazza della giungla si arrampica sulle liane per liberare la mamma chiusa in gabbia dal corvo Gracchio. Due liane insieme per salire svelti, ragni, uccelli in picchiata e frutti da far cadere sui nemici.", 2, CreaLiana)

SALA_GIOCO(CreaSpazzacamini)
SALA_INFO("spazzacamini", "Due Spazzacamini", "Piattaforme: rovescia e calcia",
          "Tizzo e Cenere puliscono i comignoli di una vecchia fabbrica: colpi da sotto i piani per rovesciare topi di fuliggine, ragni di carbone e scarafaggi, poi un calcio per buttarli giu'. Soffietto, monete e fiammelle.", 2, CreaSpazzacamini)

SALA_GIOCO(CreaPepita)
SALA_INFO("pepita", "Chef Pepita e la Torre del Tramezzino", "Piattaforme: componi i tramezzini",
          "La cuoca Pepita cammina sugli strati (pane, lattuga, formaggio, pomodoro, prosciutto) e li fa cadere fino ai piatti. Topi, scarafaggi e ragni la inseguono: una spolverata di farina li stordisce, uno strato che cade li schiaccia.", 2, CreaPepita)

SALA_GIOCO(CreaFiammiferino)
SALA_INFO("fiammiferino", "Fiammiferino e le Micce", "Piattaforme: salti e planate",
          "Nella notte della festa Fiammiferino salta altissimo, plana col mantello e spegne i petardi: quello con la miccia accesa va preso per primo, in ordine valgono un premio grande. Gufetti di latta, pipistrelli, trottole e la Stella blu.", 2, CreaFiammiferino)

SALA_GIOCO(CreaMarmotta)
SALA_INFO("marmotta", "Mamma Marta sulla Rupe", "Piattaforme: pugni e scale",
          "Mamma Marta coi guantoni sale la rupe per riprendere il piccolo Pallino: le gazze tirano pigne alte e basse, il Gazzone le lascia cadere dall'alto. Salti, ti abbassi, dai pugni; bacche e campanella.", 2, CreaMarmotta)

SALA_GIOCO(CreaScavatesori)
SALA_INFO("scavatesori", "Scavatesori", "Piattaforme: monete e buche",
          "Ugo lo scavatesori raccoglie le monete del Barone Taccagno nelle gallerie: corre, sale le scale, si appende alle corde e scava buche nei mattoni dove cadono gli sgherri. Prese tutte le monete appare la scala d'oro.", 2, CreaScavatesori)

SALA_GIOCO(CreaSchiuma)
SALA_INFO("schiuma", "Gemelli Schiuma", "Piattaforme: draghetti e bolle",
          "I draghetti gemelli Favilla e Brezza soffiano bolle: chiudono dentro le creature e, scoppiando, le fanno diventare frutta che cade e rotola. Cento livelli in dieci mondi, un mostro ogni dieci livelli, creature che inseguono, aggirano, schivano e liberano i compagni, bolle di fulmine, fuoco e acqua.", 2, CreaSchiuma)

SALA_GIOCO(CreaCavaliere)
SALA_INFO("cavaliere", "Il Cavaliere di Latta e la Notte delle Streghe", "Piattaforme: cavaliere a scorrimento",
          "Ser Stagno corre nella notte lanciando lance, pugnali, torce e asce contro zombi, corvi, rospi sputafuoco, fantasmi e il Ghignetto. Al primo colpo perde l'armatura e resta in mutande. In fondo a ogni livello un guardiano custodisce la chiave.", 2, CreaCavaliere)

SALA_GIOCO(CreaCiottolo)
SALA_INFO("ciottolo", "Ciottolo dell'Isola", "Piattaforme: corsa sull'isola",
          "Ciottolo, ragazzo dell'eta' della pietra, corre sull'isola per riportare a casa Perla: l'energia cala sempre e si mangia la frutta. Dalle uova escono l'ascia di pietra, lo skateboard, la fatina o il fungo amaro. Sassi, falo', animali e il Grande Orso.", 2, CreaCiottolo)

SALA_GIOCO(CreaGuardiano)
SALA_INFO("guardiano", "Guardiano delle Colonie", "Sparatutto: difendi il pianeta",
          "La navetta Sentinella vola sopra un pianeta che gira su se stesso: i Rapitori portano via i coloni e in alto diventano Mutanti. Raggio laser, radar, bombe a tutto schermo e salto nell'iperspazio.", 3, CreaGuardiano)

SALA_GIOCO(CreaBrace)
SALA_INFO("brace", "Ali di Brace", "Sparatutto: uccelli di fuoco",
          "Lo Scudo Celeste difende la Luna Bianca dalle ondate di Scintille e di Fenici, che perdono le ali a pezzi e le fanno ricrescere. Alla fine scende la Nave Madre: buca il nastro e lo scafo e colpisci il Re Brace. Lo scudo protegge, ma ferma la nave.", 3, CreaBrace)

SALA_GIOCO(CreaCupole)
SALA_INFO("cupole", "Cupole di Vetro", "Sparatutto: difendi le citta'",
          "Sei citta' sotto cupole di vetro e tre batterie di razzi: col mirino si fa esplodere il cielo e le esplosioni vanno a catena. Meteore che si dividono, Bombardieri e Sciami furbi che schivano.", 3, CreaCupole)

SALA_GIOCO(CreaRovo)
SALA_INFO("rovo", "Il Bruco di Rovo", "Sparatutto: il bruco nell'orto",
          "Lo gnomo Spruzzino difende l'orto dal Bruco di Rovo, che scende fra i funghi e si spezza in due a ogni colpo. Ragnetti che mangiano i funghi, lo Scarabeo che li semina e il Rospo Velenoso che li avvelena. Si gioca col mouse.", 3, CreaRovo)

SALA_GIOCO(CreaPozzo)
SALA_INFO("pozzo", "Il Pozzo dei Cristalli", "Sparatutto: il pozzo al neon",
          "L'Artiglio di Luce gira sul bordo di pozzi di cristallo dalle forme diverse e spara giu' per le corsie: Pinze che saltano di corsia, Cisterne che si aprono, Punte che lasciano spine, Pulsar e Frizzi. Alla fine ci si tuffa nel pozzo.", 3, CreaPozzo)

SALA_GIOCO(CreaIncursione)
SALA_INFO("incursione", "Incursione Carburante", "Sparatutto: incursione a sezioni",
          "Il jet Rondone vola sopra montagne, grotte, citta' e labirinti: spara davanti, sgancia bombe e fa benzina colpendo i serbatoi. Razzi che partono da terra, dischi volanti, meteore e in fondo la base del Barone Bullone.", 3, CreaIncursione)

SALA_GIOCO(CreaNebbia)
SALA_INFO("nebbia", "Stazioni di Nebbia", "Sparatutto: le stazioni a sei cannoni",
          "La Stella Bianca vola in otto direzioni in uno spazio che si avvolge e spara davanti e dietro: le stazioni hanno sei cannoni e un nucleo che si apre. Radar, asteroidi, mine, Caccia, Siluri e la Spia che fa scattare l'allarme rosso.", 3, CreaNebbia)

SALA_GIOCO(CreaObliqua)
SALA_INFO("obliqua", "Fortezza Obliqua", "Sparatutto: la fortezza vista di sbieco",
          "Il caccia Cuneo vola dentro una fortezza vista di sbieco, con l'altimetro e l'ombra per capire la quota: varchi nei muri, muretti, barriere elettriche, cannoni, razzi, serbatoi e antenne. Fra le fortezze la battaglia nello spazio, in fondo il Colosso.", 3, CreaObliqua)

SALA_GIOCO(CreaSpirale)
SALA_INFO("spirale", "Spirale verso il Sole", "Sparatutto: la spirale orbitale",
          "La nave Girasole gira attorno allo schermo e spara verso il centro, da dove entrano a spirale le squadriglie dello Sciame Freddo. Satelliti per il colpo doppio, balzi di pianeta in pianeta fino al Sole.", 3, CreaSpirale)

SALA_GIOCO(CreaPrismatica)
SALA_INFO("prismatica", "Rotta Prismatica", "Sparatutto: la barra dei potenziamenti",
          "La nave Prisma attraversa i mondi di cristallo: le capsule accendono la barra dei potenziamenti (Velocita', Missile, Doppio, Laser, Ombra, Scudo) e si sceglie quando prenderli. Montagne e giardini di cristallo, basi coi portelli e in fondo la Corazza col nucleo.", 3, CreaPrismatica)

SALA_GIOCO(CreaRadar)
SALA_INFO("radar", "Radar Verde: Duello di Carri", "Guerra: carri in prima persona",
          "Dalla feritoia del carro Smeraldo, in una pianura notturna di vulcani disegnata a linee luminose: radar, cubi e piramidi per ripararsi, carri Rospi e Calabroni, Saette a zig-zag e il Disco del mercante.", 4, CreaRadar)

SALA_GIOCO(CreaFante)
SALA_INFO("fante", "Fante e Cingolo", "Guerra: il soldato e i carri",
          "Il fante Tenace sale la valle verso il Fortino del Colonnello Gufo: spara, lancia bombe a mano oltre i sacchetti e sale sui carri Cingolo vuoti per schiacciare i soldati e spaccare casematte e Bisonti. Una bomba nella porta del fortino vince il livello.", 4, CreaFante)

SALA_GIOCO(CreaCieli)
SALA_INFO("cieli", "Cieli di Ieri", "Guerra: l'aereo del tempo",
          "La Lancetta resta al centro e il cielo con le nuvole gira tutto intorno: biplani di tela, caccia a elica, jet, missili, elicotteri, dischi volanti. Abbattuti abbastanza aerei arriva la Nave Madre dell'epoca: abbattila e si salta all'epoca dopo.", 4, CreaCieli)

SALA_GIOCO(CreaFreccia)
SALA_INFO("freccia", "Freccia d'Argento", "Guerra: due armi, aria e suolo",
          "Sparatutto verticale sopra boschi, fiumi, strade e disegni nella sabbia: il laser per chi vola e le bombe sul mirino per torrette, carri e cupole. Obelischi nascosti da scoprire e in fondo la Fortezza Ottagonale.", 4, CreaFreccia)

SALA_GIOCO(CreaRover)
SALA_INFO("rover", "Rover delle Dune Lunari", "Guerra: il rover lunare",
          "Il rover Ciottolino corre sulle dune di Selenella: salta i crateri, spacca i sassi col cannone davanti e abbatte con quello in alto i dischi che sganciano bombe (che aprono nuovi crateri). Il percorso e' segnato da lettere.", 4, CreaRover)

SALA_GIOCO(CreaArena)
SALA_INFO("arena", "Arena dei Mille Robot", "Guerra: muovi e spara in tutte le direzioni",
          "Nova affronta ondate di robot in un'arena chiusa: ci si muove con le frecce e si spara dove punta il mouse. Bulloni a scatti, Colossi indistruttibili, Piloni elettrici, Uova che sfornano Ronzini, e la famiglia Sereni da portare in salvo.", 4, CreaArena)

SALA_GIOCO(CreaGabbiani)
SALA_INFO("gabbiani", "Rotta dei Gabbiani", "Guerra: aerei a elica sull'oceano",
          "L'idrovolante Gabbiano vola verso nord sopra isole e flotte: squadriglie di Passeri, Rondini e Falchi, Bombardieri e navi cannoniere. Le squadriglie rosse lasciano premi, il giro della morte salva dai colpi e in fondo a ogni rotta c'e' l'Albatro a sei motori.", 4, CreaGabbiani)

SALA_GIOCO(CreaRoccia)
SALA_INFO("roccia", "Sergente Roccia", "Guerra: il commando solitario",
          "Il Sergente Roccia risale da solo il Canyon del Sole col mitra e le bombe a mano contate: soldati, lanciatori, trincee, baracche, moto, fiumi da passare sui ponti, prigionieri da liberare e in fondo la squadra che esce dal Cancello del Forte Scorpione.", 4, CreaRoccia)

SALA_GIOCO(CreaIncursore)
SALA_INFO("incursore", "L'Incursore Silenzioso", "Guerra: il coltello e le armi raccolte",
          "Sparviero attraversa di notte la Base del Faro con il solo coltello: soldati, saltatori, tiratori, cani e mortai. Gli Ufficiali lasciano il Lanciafiamme, il Razzo o le Granate; si sale sulle passerelle con le scale e in fondo si batte la squadra del camion.", 4, CreaIncursore)

SALA_GIOCO(CreaGiungla)
SALA_INFO("giungla", "Due Cuori di Giungla", "Guerra: due soldati e i carri da guidare",
          "Ruggine e la compagna Corallo risalgono la Giungla dei Pappagalli: mitra, granate contate, fiumi da guadare, casematte e carri Cobra. I carri Tigre vuoti si guidano finche' c'e' benzina, e in fondo le guardie del Tempio del Generale Cobra.", 4, CreaGiungla)

SALA_GIOCO(CreaGuado)
SALA_INFO("guado", "Il Grande Guado di Ranocchio Lino", "Corse e varie: attraversa strada e fiume",
          "Ranocchio Lino porta i cinque girini a casa: attraversa la Strada dei Carretti fra furgoncini, trattori, biciclette e camion, poi il fiume saltando su tronchi, tartarughe che si tuffano e ninfee. Mosca d'oro, serpe sull'argine e luccio nelle tane.", 5, CreaGuado)
SALA_GIOCO(CreaFaro)
SALA_INFO("faro", "Curva del Faro", "Corse e varie: corsa in prospettiva",
          "Nina guida la Saetta sui circuiti in riva al mare, fra colline, canyon, citta' di notte e passi innevati: un giro di qualifica contro il tempo decide la partenza, poi la gara contro le monoposto rivali, con il tempo che si allunga a ogni giro.", 5, CreaFaro)
SALA_GIOCO(CreaOmbra)
SALA_INFO("ombra", "Auto Ombra", "Corse e varie: auto spia armata",
          "L'agente Vera guida l'Ombra su una lunga strada vista dall'alto: la banda del Ragno sperona, taglia e bombarda, i cittadini vanno rispettati. Il Furgone Arsenale da' olio, fumo e missili; sul fiume l'Ombra diventa un motoscafo.", 5, CreaOmbra)
SALA_GIOCO(CreaGrifoni)
SALA_INFO("grifoni", "La Giostra dei Grifoni", "Corse e varie: giostra di cavalieri volanti",
          "Dama Ginevra cavalca il grifone Ventoso sopra il lago di fuoco: nello scontro vince chi sta piu' in alto con la lancia. I cavalieri dei corvi battuti lasciano uova da prendere prima che si schiudano; attenti alla Mano del Lago e al Falco di Fuoco.", 5, CreaGrifoni)
SALA_GIOCO(CreaGranite)
SALA_INFO("granite", "Il Banco delle Granite", "Corse e varie: servi i clienti al bancone",
          "Tina ha un chiosco sulla spiaggia con quattro banconi: fa scivolare le granite verso i bagnanti assetati, che indietreggiano, bevono e rimandano il bicchiere vuoto da prendere al volo. Le mance fanno suonare la banda.", 5, CreaGranite)
SALA_GIOCO(CreaOlimpiadi)
SALA_INFO("olimpiadi", "Olimpiadi del Bosco", "Corse e varie: atletica a colpi di tasti",
          "Lampo la lepre sfida la volpe, il tasso, il cervo e il cinghiale nello stadio del bosco: 100 metri, salto in lungo, giavellotto, 110 ostacoli, martello e salto in alto. Si corre premendo i tasti a ritmo e si salta o lancia scegliendo l'angolo.", 5, CreaOlimpiadi)
SALA_GIOCO(CreaPagoda)
SALA_INFO("pagoda", "La Pagoda dei Cinque Piani", "Corse e varie: arti marziali a scorrimento",
          "Mei sale i cinque piani della Pagoda delle Nebbie a pugni e calci: scagnozzi che afferrano, lanciatori di coltelli, folletti, vasi con serpenti e draghetti, e in fondo a ogni piano un capo diverso fino al Maestro Ombra.", 5, CreaPagoda)
SALA_GIOCO(CreaPostino)
SALA_INFO("postino", "Postino in Bicicletta", "Corse e varie: consegne in bicicletta", "Pietro il postino porta la posta lungo una via vista di sbieco, fra cani, skate e automobili.", 5, CreaPostino)
