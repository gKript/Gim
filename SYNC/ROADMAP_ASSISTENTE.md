# Roadmap: eseguibile di conversazione (bozza, 2026-11-30)

Stato: pianificazione. Nessun codice scritto per questa parte.
Riferimenti: `SYNC/ASSISTENTE_CONTRATTO.md` (contratto di I/O, salvataggio nel DB), `SYNC/TODO_GIM.md` (voci del database).

Scritto per: chi implementa e chi decide le priorità.

## Obiettivo finale

Un eseguibile che riceve messaggi (argomenti, stdin, pipe), risponde su stdout, scrive gli errori su stderr, salva la conversazione in un database PERMANENT di Gim, ed esce.

## Fase 0: prerequisiti nel database (core di Gim) — FATTA 2026-11-30

Serve prima di tutto il resto, perché il salvataggio della conversazione passa dal DB.

Fatto:
- Modalità differita: `set_deferred()`, `is_deferred()`, `flush()`. Una tabella PERMANENT modificata viene scritta alla chiamata a `flush()`, a `set_deferred( __GIM_NO )`, o alla distruzione del database. Il flag per tabella è `dirty`.
- Insert, update e delete passano tutti da `save_table()`: scrivono subito se non sei in modalità differita.
- Import CSV in modalità differita tramite una guardia RAII: una sola scrittura alla fine, in ogni uscita (anche con errore).
- Non fatto: `insert_records` (inserimento a blocchi). La modalità differita ne copre lo scopo.

Test:
- `test/gim_db_deferred_test.cc`: 16 controlli, ALL OK. Il contenuto su disco dopo flush, dopo distruzione e dopo import è identico (stesso SHA-256 dell'export) a quello della modalità immediata.
- `run_db_records.ps1` ALL OK; `gim_db_printable_test` ALL OK.

Misura (1000 inserimenti, PERMANENT): immediata 7,4 s, differita 3,1 s. Il guadagno è 2,4×, ma 3 s restano: il collo di bottiglia rimasto non è più la scrittura su disco. Ipotesi da verificare: la scrittura di `gim_prsr_obj` (un blocco per record, `AddKey` in lista lineare). Da misurare prima di toccarlo.

## Fase 1: tokenizzatore — FATTA 2026-11-30

Fatto:
- `gim_tokenizer_obj` (`include/gim_tokenizer.h`, `src/gim_tokenizer.cc`): classe di Gim, usa `gim_string_obj`. Aggiunta a `CMakeLists.txt`, `src/Makefile.am` e `include/Makefile.am`.
- Lettere accentate: `gim_string::lower()` ora le cambia (vedi TODO, voce del 2026-11-30). Il tokenizzatore usa `gim_string`, non `gim_lexical::str_down()`.
- Python 3.14 usato dal percorso completo (`C:\Users\asynt\AppData\Local\Programs\Python\Python314\python.exe`), perché il PATH delle sessioni aperte non lo ha.

Verifica (`test/gim_tokenizer_test.cc`, confronto con l'output di `estrai_parole()`):
- casi scritti a mano (elisioni, apostrofi doppi, accenti maiuscoli, numeri, punteggiatura, simboli): identici.
- `SYNC/*.md` concatenati, 138 KB di italiano, 21.076 parole: identici riga per riga.

Ancora da fare in questa fase: nulla. Il confronto con il tuo `corpus.txt` (quando c'è) è un controllo in più.

Nota: lo script Python va letto in UTF-8 (`sys.stdin.reconfigure(encoding="utf-8")`), altrimenti su Windows le lettere accentate in ingresso si perdono.

Dettaglio di implementazione (vecchio testo della fase):

- Porting in C++ di `estrai_parole` (lo script Python del vocabolario). Stessi passi: minuscolo, separazione dell'elisione, caratteri ammessi, filtro sui soli apostrofi.
- Test di confronto: stesso file di prova, stessa lista di token, sia in Python sia in C++.
- Usa le classi di Gim per il testo (verificare prima `gim_lexical` e `gim_string`).

Uscita: un programma che trasforma una riga in token, uguale allo script.

## Fase 2: scheletro dell'eseguibile (modello finto) — FATTA 2026-11-30

Fatto (`gim_assistant/`, strumento in `CMakeLists.txt` con `gim_tool`):
- `main.cc`: messaggi da argomenti, da stdin con `-`, da stdin quando non ci sono argomenti; risposte su stdout una per riga; errori su stderr; codici di uscita 0 / 1 / 2. Modello finto: "eco: <messaggio>".
- `escape.h`: codifica del testo (`\\`, `\n`, `\t`, `\r`, `\xHH`, UTF-8 valido tenuto così com'è) e divisione in parti da al massimo 255 caratteri senza spezzare un'escape.
- `win_args.cc`: su Windows gli argomenti arrivano in cp1252, non in UTF-8: `é` diventava `E9`. Il file legge di nuovo la riga di comando in UTF-16 e la converte. Separato dagli altri file perché `windows.h` definisce `interface` e `DELETE`, che collidono con Gim.
- Salvataggio nel DB PERMANENT `assistente`, tabella `messaggi` (chiave, sessione, turno, ruolo, parte, testo), in modalità differita: una sola scrittura alla fine.

Scelte dichiarate (cambiano il contratto di `ASSISTENTE_CONTRATTO.md`):
- stdin si legge con `-` oppure quando non ci sono argomenti. Con argomenti e senza `-` non si legge: da terminale non si bloccherebbe.
- Un messaggio vuoto non viene risposto (exit 1). Una riga vuota di stdin viene saltata.
- Il byte NUL non è gestibile: `gim_string_obj` è una stringa C. Argomenti e `fgets` non lo contengono comunque.

Test:
- `test/gim_assistant_test.cc`: 25 controlli unitari (ogni byte, UTF-8, andata e ritorno, parti da 255). `db` stampa le righe della tabella.
- `test/gim_assistant_e2e.ps1`: 13 controlli end-to-end (argomenti, stdin, pipe, messaggio lungo, input assente, messaggio vuoto, -h). ALL OK.

Da fare / noto:
- Al primo avvio il log di Gim scrive su stderr un CRITICAL "I cannot found the DB file" prima di creare il database. Non è un errore del programma, ma è rumoroso: da sistemare controllando prima l'esistenza.

Dettaglio di implementazione (vecchio testo della fase):

Serve a provare il contratto prima di avere un modello vero.

- Argomenti, stdin e pipe; stdout per le risposte, stderr per gli errori; codici di uscita.
- Escape `\`, `\n`, `\t`, `\xHH` in scrittura e lettura (test di andata e ritorno su tutti i controlli).
- Salvataggio di ogni turno nella tabella `messaggi` (PERMANENT), con pezzi da al massimo 255 caratteri.
- Risposta fittizia (per esempio un'eco), al posto del modello.
- Test end-to-end con script: più messaggi da argomenti, da stdin, da pipe; la conversazione è nel DB dopo l'esecuzione; un messaggio troppo lungo dà errore su stderr.

Uscita: l'eseguibile funziona end-to-end con risposte finte, e il DB contiene la conversazione.

## Fase 3: contesto e limite — FATTA 2026-11-30

Fatto:
- Limite in byte, 2000 di default, in `~\.gim\assistente\assistente.conf`, sezione `[CONTEXT]`, chiave `limit`. Il file viene creato al primo avvio con le API di Gim (`gim_prsr_obj`, `SetLex(__LEX_A)`).
- Contesto in memoria (`gim_assistant/context.h`): righe `U:` e `M:` codificate come nel DB. Un turno è una coppia U+M. Prima di rispondere si liberano i turni più vecchi se il messaggio non entra, con un avviso su stderr per ogni turno. Se il messaggio da solo supera il limite: non risposto, uscita 1. Se la risposta non entra, non viene conservata, insieme al suo messaggio.
- Il DB conserva tutti i turni: il limite riguarda solo il contesto in memoria.

Scelta dichiarata: il contesto è in memoria, non ricostruito dal DB con una `select`, perché il codice C++ non ha ancora un'API di select. La ricostruzione dal DB resta nella fase 5, con le sessioni riprendibili.

Test:
- `test/gim_assistant_test.cc`, sezione 6: 8 controlli (coppie, scarto del più vecchio, turno corrente protetto, drop dell'ultima riga). Totale 33 controlli unitari, ALL OK.
- `test/gim_assistant_e2e.ps1`: controlli 8 e 9 (20 messaggi da 150 caratteri: 14 avvisi, uscita 0; messaggio da 2100 caratteri: uscita 1). ALL OK.

Da fare: il modello vero dovrà convertire il limite in token; per ora il limite è in byte.

Dettaglio di implementazione (vecchio testo della fase):

- Limite di token da fissare (decisione aperta).
- Ricostruzione del contesto dal DB: `select` sulla sessione, turni in ordine.
- Scarto dei turni più vecchi, con avviso su stderr.
- Test: il contesto rispetta il limite; l'avviso compare solo quando si scarta; un messaggio da solo sopra il limite dà errore.

Uscita: la conversazione resta entro il limite senza perdere i turni recenti.

## Fase 4: modello vero

Qui si decide cosa fa il modello. Bloccata da decisioni che non abbiamo ancora preso:

1. **Compito del modello** (predire il testo successivo? rispondere? completare?).
2. **Corpus** in italiano: non esiste nel progetto. Senza corpus non si addestra niente.
3. **Forma della rete** (GRU, MLP, Transformer ridotto) e **tipo dei numeri** (float32 o int8).
4. **Stato interno o rilettura** del contesto (il punto che ci lega allo scarto della Fase 3).
5. **Formato dei pesi** e come l'eseguibile li carica (`gim_file_obj`).
6. **Decodifica**: top-k, temperatura, condizione di stop, mascheramento dei token speciali.

Il trainer `gim_ai_train` è per i sensori del PIC: non si riusa.

Uscita: risposte del modello vero, con il limite di memoria dichiarato.

## Fase 5: idee da valutare dopo

- Limite del contesto dinamico (dipende dalla lunghezza dei messaggi o dal tempo di risposta).
- Sessioni riprendibili dal DB con un identificatore da riga di comando.
- Messaggistica con il PIC: solo se e quando serve, con perimetro da definire.

## Decisioni aperte, in ordine di blocco

| # | Decisione | Blocca |
|---|---|---|
| 1 | Limite del contesto in token | Fase 3 |
| 2 | Confermare l'escape proposto | Fase 2 |
| 3 | Corpus italiano: esiste, dove, quanto è grande | Fase 4 |
| 4 | Compito del modello | Fase 4 |
| 5 | Stato interno o rilettura | Fase 4 |
| 6 | Forma della rete e tipo dei numeri | Fase 4 |

## Regole da rispettare in tutte le fasi

- Classi di Gim per file, memoria, log, opzioni, stringhe.
- Ogni correzione in Gim con un test.
- Nuovi `.cc`/`.h` anche in `Makefile.am` e `CMakeLists.txt`.
- Build solo con `gkmake`; test standalone compilati con `g++` come scritto nei loro commenti.
- Nessun commit senza richiesta esplicita.
