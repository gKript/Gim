# GKL - GKript Language: documento di progetto

Prima stesura: 2026-12-07. Fase: **idea**, nessun codice nuovo. La sintassi e le scelte tecniche sono **proposte** da discutere, non decisioni.

**Nomi (deciso il 2026-12-07):** **GKS** è lo script sul PC per pilotare Gim (obiettivo 1); **GKL** resta il linguaggio per il PIC (obiettivo 2).

## 1. Da dove si parte

Nel repository c'è uno scheletro del 2003-2008 (`include/gim_gkl*.h`, `src/gim_gkl*.cc`, circa 430 righe):

- `gim_gkl_obj`: classe vuota;
- quattro comandi (`DEFINE`, `NEW`, `LET`, `ECHO`), con la tabella delle proprietà commentata;
- variabili int, float e char, variabili o costanti; `add()` e `get()` dichiarate e non scritte;
- nessun lettore e nessun interprete.

I file sono compilati da CMake ma non fanno niente.

**Entry (deciso):** il GKL si implementa obbligatoriamente con l'entry Arduino-like di PicGIMX (`pgx_entry.h`: `setup()` e `loop()`, il `main()` sta in `pgx_entry.c`). Il compilatore del PIC non genera mai un `main()`.

## 2. Obiettivi

1. **Script per pilotare Gim** sul PC (GKP, database, file, seriale) senza compilare. È l'idea originale.
2. **Programmare il PIC** con lo stesso linguaggio. È l'estensione che interessa.

## 3. Architettura proposta

```
        sorgente .gkl
              |
     compilatore (sul PC)
              |
           bytecode
         /           \
  interprete PC     interprete PIC
  gkp, db, file     pin, ADC, timer, UART
```

Un solo linguaggio e un solo compilatore; cambiano le funzioni disponibili sul bersaglio. L'interprete va scritto **una volta sola in C semplice**, compilato sia per il PC sia per il PIC.

### Alternativa: tradurre in C

GKL -> file `.c` -> XC8 -> programmatore.

| | Traduttore in C | Macchina virtuale (proposta) |
|---|---|---|
| Velocità sul PIC | come C a mano | indicativamente decine di volte più lenta |
| Spazio | nessun interprete | l'interprete occupa flash e RAM |
| Cambiare il programma | ricompilare e riprogrammare | si manda il bytecode via seriale |
| Interrupt | veri | differiti (sezione 6) |
| Provare sul PC | solo con un simulatore del chip | con lo stesso interprete |

## 4. Paletti per il bersaglio PIC

Riferimento: PIC18F4620 (64 KB di flash, circa 4 KB di RAM).

- solo interi;
- niente stringhe libere e niente allocazione durante l'esecuzione (le stringhe costanti per i comandi seriali sono ammesse);
- numero di variabili e dimensione degli array fissi, noti alla compilazione.

Sul PC possono esserci estensioni (stringhe, float), che il compilatore rifiuta quando il bersaglio è il PIC.

## 5. Esempio: serra con interrupt

Sintassi inventata. Controllo di una ventola con contagiri, pulsante di emergenza e comandi da seriale.

```
# ---- hardware
pin ventola     = B3  pwm
pin allarme     = B4  out
pin emergenza   = B0  in  pullup
pin giri        = A4  in
analog temp     = AN0

const LIMITE = 30
const GIRI_MIN = 5                      # giri al secondo

var impulsi = 0
var rpm = 0
var soglia = LIMITE
var campioni[8]
var i = 0
var stato = AUTO                        # AUTO, MANUALE, BLOCCO

# ---- interrupt: corti, solo il necessario
on rise giri
    impulsi = impulsi + 1
end

on fall emergenza urgent                # vedi sezione 6
    pwm(ventola, 0)
    set(allarme, on)
    stato = BLOCCO
end

on uart line cmd
    if cmd.word == "SOGLIA" then soglia = clamp(cmd.arg, 15, 60)
    if cmd.word == "AUTO"   then stato = AUTO : set(allarme, off)    # esce anche dal blocco
    if cmd.word == "MAN" and stato != BLOCCO then stato = MANUALE : pwm(ventola, cmd.arg)
    if cmd.word == "STATO"  then send("T=", media(), " RPM=", rpm)
end

# ---- compiti periodici
every 100ms
    campioni[i] = read(temp) * 500 / 1023      # gradi
    i = (i + 1) % 8
end

every 1s
    atomic                              # nessun interrupt in mezzo
        rpm = impulsi * 30              # 2 impulsi per giro
        impulsi = 0
    end
    if stato == AUTO then regola()
    if pwm_of(ventola) > 0 and rpm < GIRI_MIN * 60 then
        set(allarme, on)
        send("ERRORE ventola ferma")
    end
end

# ---- funzioni
func media()
    var s = 0
    for k = 0 to 7
        s = s + campioni[k]
    end
    return s / 8
end

func regola()
    var d = media() - soglia
    pwm(ventola, clamp(d * 20, 0, 100))
end
```

**Attenzione:** `read(temp) * 500` arriva a 511500 e non sta in 16 bit. La dimensione degli interi, o dei risultati intermedi, va decisa (sezione 9).

## 6. Interrupt nella macchina virtuale

Un blocco `on ...` non è un interrupt vero. L'interrupt vero è in C, dentro l'interprete: segna l'evento, e lo script lo esegue dopo l'istruzione in corso. È la stessa idea di `gim_signal_obj`.

- **Ritardo:** da decine di microsecondi in su (stima, da misurare). Adatto a pulsanti e seriale.
- **Conteggi veloci:** oltre qualche migliaio di impulsi al secondo (stima) l'interprete non sta dietro. Meglio un contatore hardware, per esempio `counter giri = T0`.
- **`urgent`:** l'azione sui pin va applicata dall'interrupt C, quindi lì sono ammesse solo scritture di pin. Il resto del blocco (`stato = BLOCCO`) viene eseguito subito dopo.
- Una sicurezza vera non va affidata allo script.

## 7. Simulatore sul PC

Stesso interprete, con pin, ADC e timer finti e **tempo virtuale**. Simula lo script, non il chip. Uno scenario fa da test automatico:

```
at 0s      temp = 22
at 10s     temp = 35
expect     pwm(ventola) > 0      within 2s
at 20s     press emergenza
expect     allarme == on         within 1ms
expect     pwm(ventola) == 0
at 30s     uart "SOGLIA 40"
```

Nello scenario `temp` è in gradi: il simulatore deve convertirli nel valore dell'ADC.

| Il simulatore trova | Non trova |
|---|---|
| errori di logica, stati, soglie | tempi e velocità reali del PIC |
| comandi seriali sbagliati | disturbi, rimbalzi (salvo scriverli nello scenario) |
| overflow e indici fuori limite, se usa le dimensioni del PIC | registri configurati male, errori nel C di PicGIMX |

Idee collegate: un pannello in GimUI (LED, pulsanti, cursori) e il PIC finto su una porta seriale virtuale. Per simulare il chip esistono gpsim e PICSimLab.

## 8. Fasi proposte

1. Linguaggio e compilatore sul PC.
2. Interprete con hardware finto (il simulatore) e con le funzioni di Gim.
3. Lo stesso interprete sul PIC, con PicGIMX.
4. Invio del bytecode via seriale. Serve il protocollo lato PC (SSP/GCP), che negli appunti risulta ancora da scrivere.

## 9. Domande aperte

- Per cosa deve servire per primo lo script sul PC? Servono 3 o 4 esempi veri.
- Sintassi: `on` / `every` / `end` o qualcosa di più vicino al C?
- Interi a 16 o 32 bit?
- Macchina virtuale, traduttore in C, o entrambi?
- Quanta flash e RAM può prendersi l'interprete?
- Dove tiene il bytecode il PIC (flash o EEPROM da 1 KB)?
- Che fine fa lo scheletro attuale: si riscrive da zero?
- Perché non incorporare un linguaggio esistente (Lua) per la parte PC? Il motivo per GKL è avere un solo linguaggio anche sul PIC, dove Lua non ci sta.

## 10. Seconda sintassi: esempio attuatore (2026-12-07)

Esempio in `SYNC\esempi_gkl\attuatore_controller.gkl`: un attuatore con macchina a stati (INIT, IDLE, OPENING, CLOSING, FAULT...), pin logici mappati su porte fisiche, interrupt dichiarati, eventi con coda, timer con durata in `MS`, import di `PICGIM.*`. È una sintassi diversa da quella della sezione 5. Differenze da decidere:

- **Struttura.** Qui: `PROGRAM`, `DEVICE`, `CLOCK`, `IMPORT`, `PIN ... AS INPUT/OUTPUT`, `MAP ... TO RC0`, `CONFIG ... ACTIVE LOW`. Nella sezione 5: `pin ventola = B3 pwm`. Il collegamento pin-porta è in due passi nell'esempio, in uno solo nella sezione 5.
- **Macchina a stati esplicita.** `STATE`, `ON ENTER`, `ON EXIT`, `GOTO`, `FROM ANY STATE`. La sezione 5 usa blocchi `on ... end` senza stati. Per un attuatore la forma a stati è più leggibile e più facile da verificare nel simulatore (sezione 7).
- **Interrupt dichiarati.** `INTERRUPT ON pin FALLING` con `FAST OFF` sui pin. La sezione 6 prevede interrupt differiti dalla macchina virtuale. Qui serve decidere: `FAST OFF` è una scrittura di pin in C, quindi entra nei casi ammessi per `urgent`?
- **Coda di eventi.** `EVENT QUEUE SIZE 16` e `OVERFLOW = FAULT`. Non c'è nella sezione 6: la coda va dimensionata sul PIC (sezione 4: niente allocazione a runtime, quindi dimensione fissa).
- **Tipi e unità.** `U8`, `U32` espliciti, costanti con unità (`5000 MS`). Risponde in parte alla domanda aperta sugli interi (sezione 9): qui i tipi sono dichiarati, non dedotti.
- **Sicurezza.** Nell'esempio il freno d'emergenza è un interrupt (`FAST OFF`), ma la logica di stato sta nello script. La sezione 6 dice che la sicurezza vera non va affidata allo script: il `FAST OFF` in C è la parte che la garantisce, e va tenuta distinta.
- **Dubbi nel sorgente.** `ON OpenRequest` in IDLE non fa niente se il finecorsa è già attivo, e non dà segnale: si decide se è voluto. Gli stati OPENED e CLOSED eseguono `CALL StopMotor()` in `ON ENTER`, ma l'uscita da IDLE no: ok se IDLE si ferma già da sé, da verificare.

Domanda per l'utente: la sintassi della sezione 5 o quella dell'esempio? Oppure una terza?

## 11. Regole di sicurezza per gli eventi (proposta, 2026-12-07)

Le regole nascono dalla revisione dell'attuatore. Principio: la sicurezza la garantiscono il compilatore e il runtime, non la disciplina del programmatore.

1. **Parte immediata e parte differita.** In un `on ... urgent` sono ammesse solo operazioni sui pin: `set` e `lock`. Ogni altra istruzione (variabili, timer, chiamate di funzione, `unlock`) è un errore di compilazione. Il resto si scrive in un evento differito con `raise EVENTO` e `on EVENTO`.
2. **`lock(pin, ..., CAUSA)` è un'operazione atomica del runtime.** Spegne il pin e lo blocca nello stesso istante: non serve un `set(pin, off)` prima, e non esiste un intervallo tra spegnimento e blocco.
3. **Cause del blocco.** Ogni pin d'uscita ha un byte di cause (al massimo 8, costanti del programma). Il pin si accende solo quando il byte vale zero. `unlock(pin, ..., CAUSA)` toglie solo quella causa, ed è ammesso solo nel codice differito. **`unlock` non accende mai il pin**: sbloccare non è comandare. `locked(pin)` dice se il pin ha almeno una causa attiva. `set(pin, on)` restituisce `yes` se ha scritto e `no` se il runtime l'ha rifiutato: lo script decide sul risultato della scrittura, non su un `locked()` letto prima (tra i due potrebbe arrivare un `urgent`). La causa è un parametro di `lock`, non un'istruzione nuova.
3b. **Sezioni critiche del runtime.** `set(pin, on)`, `lock` e `unlock`, quando li esegue la VM, girano a interrupt disabilitati:
   - `set(pin, on)`: controllo del byte delle cause e scrittura del pin insieme. Senza, un `lock` dell'interrupt tra il controllo e la scrittura verrebbe annullato e il pin si riaccenderebbe.
   - `unlock`: il bit si toglie con lettura-modifica-scrittura del byte delle cause. Senza sezione critica, un `lock` dell'interrupt con un'altra causa, fatto in mezzo, andrebbe perso.
   - `lock` dal codice differito (per esempio un timeout): stessa ragione.
   - La sezione critica maschera almeno il livello di priorità su cui girano i gestori `urgent` (il PIC18 ha due livelli).
   - Le scritture sui pin si fanno su `LAT` con istruzioni a singolo bit (`BSF`/`BCF`), oppure in sezione critica. Una lettura-modifica-scrittura di tutta la porta, interrotta da un `urgent` che spegne un altro pin della stessa porta, lo riaccenderebbe.
   - Le sezioni critiche sono di poche istruzioni: il ritardo che aggiungono all'interrupt va misurato sul PIC.
4. **Un evento accodato non dà diritti.** Discende dalle regole 2 e 3: un comando accodato prima di un blocco, eseguito dopo, trova il pin bloccato e non accende niente. Non serve riordinare la coda né contare sui controlli dello script.
5. **Un solo ingresso per le richieste di movimento.** Pulsanti, seriale e qualunque altra sorgente chiamano la stessa funzione (`richiedi_movimento()` nell'esempio), che decide la transizione: inversione con pausa se la direzione cambia, nessun effetto se il motore si muove già in quella direzione (altrimenti il timer di corsa ripartirebbe e il timeout non scatterebbe mai), nessun effetto durante l'inversione o in guasto. È una regola di funzionamento: se è scritta male, i blocchi tengono comunque. Il compilatore non la può imporre (GKL non ha funzioni private), quindi resta una convenzione da verificare nel simulatore.
6. **Un guasto si toglie solo con un ripristino esplicito.** Nessun comando (per esempio `STOP` da seriale) può cambiare lo stato di guasto. Il ripristino toglie solo le cause di guasto (emergenza, timeout), non i blocchi dei finecorsa.
7. **I finecorsa bloccano solo la loro direzione.** `lock` in `urgent` con la causa del finecorsa; la direzione opposta resta libera. Lo sblocco lo fa il finecorsa stesso quando torna inattivo (`on rise`), non un comando.
8. **Stato e blocchi sono letti dai pin all'avvio.** All'avvio non arrivano fronti: i finecorsa già attivi e l'emergenza già attiva si traducono in `lock` dentro `on start`.
8b. **Fronti elettrici.** `fall` e `rise` indicano il fronte elettrico del pin, indipendente da `low`: è quello che vede il PIC. `press` e `release` sono logici: con `low`, `press` è il fronte di discesa. Costo da sapere: se il cablaggio passa da attivo basso ad attivo alto, i `fall`/`rise` vanno cambiati a mano, i `press` no.
8c. **Guasti simultanei (regola applicativa).** Se due guasti arrivano in ordine qualunque, il codice di guasto non deve dipendere dall'ordine. Nell'esempio: priorità numerica, vince il più grave (`segnala_guasto()`). Le cause complete restano registrate nei blocchi del runtime.
9. **Misura del linguaggio.** Prima di aggiungere un costrutto, si prova a risolvere il problema con `urgent`, `lock`, `unlock`, `raise` e le funzioni normali. Il runtime per il PIC18F deve restare piccolo.
10. **Due livelli di garanzia.**
    - **Runtime, per costruzione:** atomicità di `set`/`lock`/`unlock`, blocchi con cause, interrupt differiti, impossibilità di accendere un'uscita bloccata, solo operazioni sui pin in `urgent` (controllata dal compilatore).
    - **Applicazione, con simulazione e test:** transizioni, timeout, sequenze operative, comandi ammessi. Il compilatore non verifica le transizioni: sarebbe un sistema di analisi formale, fuori misura per GKL. Gli scenari del simulatore (sezione 7) sono lo strumento per questo livello.

**Limite da dichiarare:** il lock è nel firmware. Un'emergenza vera (arresto di macchina) va fatta anche in hardware, togliendo l'alimentazione al motore; il firmware non sostituisce quel circuito.

Punti non ancora risolti dal linguaggio:
- la coda di eventi, la sua dimensione e il comportamento a coda piena (vedi sezione 10): con la regola 2, una coda piena non è più un problema di sicurezza, ma va comunque decisa;
- `raise`, `on EVENTO`, `lock`, `unlock`, `locked` non sono ancora nella sintassi della sezione 5;
- cosa fa il runtime su un `set(pin, on)` rifiutato: un evento di errore che lo script può gestire, un contatore, o entrambi.

## 12. Toolchain: gklc, Builder CLI, gkmake (2026-12-07)

Discusso con l'utente, nessuna decisione definitiva sui punti marcati "aperto". Dettagli lato PIC in `PGX\SYNC\GKL_INTERFACCIA_BUILDER.md`; dettagli lato build in `SYNC\GKL_GKMAKE.md`.

**Flusso proposto**
1. L'utente scrive solo `programma.gkl`: niente C, niente pin, niente Builder prima.
2. `gklc` (tool di Gim, in `gim_gklc/`) chiama il Builder CLI, che risponde su stdout con il `.h` completo: pin (`#define PIN_...`), `PGX_ENTRY_MODE` e il commento di formato `/* gkl:pin ... */`.
3. `gklc` salva il `.h` nel punto giusto (scrive solo se il contenuto è cambiato).
4. `gklc` genera da zero il file C del programma: `setup()` e `loop()` con il corpo tradotto. Non genera `main()` e non genera scheletri di entry: l'entry Arduino-like è già di PicGIMX (`pgx_entry.c`). Il file generato è marcato "non modificare" e viene sovrascritto a ogni compilazione.
5. `gklc` comunica a `gkmake` quali file aggiungere (vedi sotto).
6. `gkmake` compila e linka.

**Errori:** il Builder CLI e `gklc` scrivono gli errori su stderr, escono con codice diverso da zero e non scrivono nessun file.

**Pin:** stanno nel progetto del Builder (`led = RC0 out`), non nel `.gkl`. Il Builder non legge mai il `.gkl`: lo legge solo `gklc`.

**Aperto: filetto `.nomi`.** Opzionale: `gklc` scrive `programma.nomi` (nome e direzione) per far assegnare il pin al Builder. Non deciso.

**Aperto: come `gklc` dice a `gkmake` i file da compilare.** Ipotesi, da verificare con il modello di Gim: `gklc` scrive un frammento in stile autotools (per esempio `gkl_gen.am`) con i sorgenti generati, e `gkmake` lo include. Alternative scartate per ora: nome fisso (non regge con più programmi) e file lista letto da `gkmake`.

**Makefile:** è compito di `gkmake`, non di `gklc`. La lista dei sorgenti PIC non cambia: i moduli si accendono e spengono con i `#define` in `pgx_config.h`, quindi il Builder non deve fornire nessuna lista di file.

**Aperte dalla sezione 9:** traduttore in C prima della VM (proposta, non confermata); interi a 16 o 32 bit con risultati intermedi a 32 bit (proposta, non confermata); se il `.gkl` debba usare anch'esso `setup`/`loop` o la sintassi della sezione 5.

## 13. Ricavare l'hardware dal codice (in discussione, 2026-12-07)

**Domanda di Corrado (SkyMatrix):** invece di scrivere a mano gli `IMPORT` dei moduli e la configurazione dei pin, `gklc` non potrebbe ricavare moduli e pin dall'uso che ne fa il codice, e dire lui al Builder cosa attivare? In un linguaggio di alto livello è normale avere meno contatto con queste cose. Nessuna decisione: è la proposta su cui si sta ragionando.

**Proposta (asyntote):**
1. In testa al `.gkl` resta una parte di setup dell'hardware; `gklc` analizza il codice e ricava tutto il resto, che passa al Builder.
2. Un modulo si accende solo se il codice lo usa. Il reset manager solo se il codice legge il motivo del reset; il WDT solo se qualcuno lo resetta. Se alla fine serva una conferma dell'utente, si vedrà.
3. Quello che è scritto a mano fa override di quello che ricava `gklc`.
4. Dove vivono i pin (nel `.gkl` o nel progetto del Builder) è ancora da decidere: la sezione 12 diceva "nel Builder", questa proposta li mette in testa al `.gkl`.

**Cosa si ricava dal codice**
- Moduli: `read()` → ADC, `pwm()` → CCP, `on uart` / `send()` → USART, `every` / `timer` / `debounce` → timer, lettura del motivo del reset → reset manager, reset del WDT → WDT.
- Direzione dei pin (TRIS): scritto da qualche parte → uscita; solo letto → ingresso. Un pin che fa da ingresso e da uscita in momenti diversi (open drain, bus a un filo) va dichiarato, altrimenti è un errore.
- Pin delle periferiche: fissi sul chip (18F4620: TX = RC6, RX = RC7, CCP1 = RC2, AN0 = RA0). Sui chip con PPS (serie K) serve un default o una dichiarazione.
- Risorse fisse (sezione 4): numero di timer, cause di blocco, dimensione della coda degli eventi, RAM totale. `gklc` può dire "non ci sta" prima di XC8.

**Cosa si ricava solo in parte: i tipi.** Le costanti sì (`5000 ms` sta in 16 bit, `511500` no). Una variabile assegnata solo con costanti sì (`stato` 0..6 → 8 bit). Un contatore che cresce no: default (per esempio 16 bit), tipo esplicito dove serve, avviso di `gklc` sulle espressioni che possono traboccare (il caso `read(temp) * 500` della sezione 5).

**Cosa non si ricava mai** (la testa del file): processore, clock, velocità della seriale, pin fisico dei GPIO generici, proprietà elettriche (`low`, `pullup`, debounce). Sono fatti del circuito, non del codice.

**Override (punto 3):** un modulo, una direzione o un tipo scritti a mano vincono. Se contraddicono il codice (modulo dichiarato spento ma usato, pin dichiarato `in` ma scritto) è un errore di `gklc`, non una scelta silenziosa.

**Modulo spento non vuol dire solo `#define` a 0.** Il Builder deve sistemare anche i fuse collegati: WDT non usato → fuse `WDT = OFF` (acceso e mai resettato, il PIC si riavvia di continuo); PORTB usata come digitale → `PBADEN = OFF`. Sul 18F4620 sono già i default di `pgx_18f4620.h`, ma il Builder li rende modificabili.

**Prova su un caso vero:** `esempi_gkl\attuatore_derivato.gkl`, stesso programma di `attuatore_sezione5.gkl` con la testa ridotta e il resoconto di `gklc` scritto come commento. Cosa è emerso:
- La testa scende a `device`, `clock`, `uart <velocità>` e i pin con le sole proprietà elettriche.
- **RB3 non ha interrupt** sul 18F4620 (ci sono INT0/1/2 su RB0..RB2 e il cambio di stato su RB4..RB7). `btn_chiude` su RB3 con `on press` non si può fare a interrupt: `gklc` deve passare a polling (dal timer del debounce) o dare errore. Da decidere. Un `urgent` su un pin senza interrupt deve sempre essere un errore.
- **RB4..RB7 condividono un solo interrupt** e scattano su entrambi i fronti: il gestore C deve confrontare con lo stato precedente per capire quale pin e quale fronte. Nell'esempio emergenza (urgent) e reset stanno sullo stesso interrupt.
- **Pullup:** su PORTB è un solo bit per tutta la porta (RBPU); PORTA, C e D non hanno pullup interni. `pullup` su un pin fuori da PORTB è un errore di `gklc`. Due ingressi su PORTB, uno con pullup e uno senza, non si possono fare.
- RB5 è anche il pin PGM: usabile solo con `LVP = OFF` (default).
- Queste regole dipendono dal chip: `gklc` deve avere i dati di ogni chip (quali pin hanno interrupt, dove sono i pullup, i pin delle periferiche). Il posto naturale è il catalogo del Builder (`pgx_chip.gdbs`), da verificare se contiene già questi dati.

**Aperto**
- Pin nel `.gkl` o nel Builder (punto 4).
- Pin senza interrupt usato con `on press`: polling automatico o errore.
- Serve una conferma dell'utente sulla lista dei moduli, o basta il resoconto di `gklc`?
- Formato del resoconto che `gklc` passa al Builder.

## 14. Eseguibile unico e catalogo dei chip (in discussione, 2026-12-07)

Seguito della sezione 13. Nessuna decisione; la sezione 12 (gklc che chiama il Builder CLI) resta come alternativa.

- **Proposta (asyntote): gklc e Builder in un solo eseguibile.** Suggerimento di Claude: nucleo in una libreria (catalogo, analisi del .gkl, moduli/pin/fuse, scrittura di pgx_config.h), con sopra la riga di comando e la finestra GimUI. Spariscono il resoconto gklc -> Builder e la riga `/* gkl:pin */`.
- **Proposta (asyntote): un DB con le specifiche dei chip che ci servono, portato dietro dal programma.** Mezzi già in Gim: `gim_gkdp_obj::attach()` / `open_attached()` e `init_from_gdbs_buffer()`. Da misurare il tempo di caricamento (pgx_chip: 3,8 s).
- **Proposta (asyntote): ricavare i dati mancanti dai datasheet** in `PGX\MCU Datasheet\md`. Prova fatta sul solo 18F4620 (vedi HANDOFF di PGX).
- Aperto: dove vive l'eseguibile (Gim o PGX), il nome, se lo chiama gkmake.
