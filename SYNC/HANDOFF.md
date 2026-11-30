# HANDOFF: come riprendere il lavoro su Gim

Scritto per una nuova sessione che non ha memoria del lavoro precedente. Aggiornare alla fine di ogni sessione.

## >>> RIPRENDERE DA QUI (segnalibro 2026-11-30, sera, Ancarlo) <<<

- **In corso in background**: addestramento GRU, `scripts\train_gru.py --n 1000 --epochs 3`. Log: `Pool\gru_1000\log.txt`, errori: `Pool\gru_1000\err.txt`. Pesi: `Pool\gru_1000\epoch_1.npz` (ed epoch_2, epoch_3 a fine corsa). Riavviato il 2026-11-30 sera con PowerShell `Start-Process` (pid 16024): la prima corsa, lanciata dalla shell, era morta a 500/950 conversazioni, senza salvare nulla. Se il processo non c'è più, controllare `err.txt` e il log: l'ultima riga indica dove si è fermato.
- **Formato dei pesi FATTO** (2026-11-30, 13:06): `scripts\export_gru.py` scrive `Pool\gru_1000\epoch_3.gkgr` (5,7 MB, magic GKGR, V=7000 D=64 H=128, SHA-256 in coda) e lo rilegge: identico all'npz. Specifica: `SYNC\FORMATO_PESI_GRU.md`. Il lettore C++ non c'è ancora.
- **Da fare in tempi morti**: più epoche e più conversazioni (il campione completo pulito conta 20.852 conversazioni).
- **Addestramento FINITO** (13:01): perdita sulle 50 conversazioni di controllo 8,85 (caso) → 5,69 (epoca 1) → 5,35 (epoca 2) → **5,16** (epoca 3). Ancora in calo, ma sempre più lento; perdita di addestramento 5,05, quindi nessun sovra-adattamento. Pesi finali: `Pool\gru_1000\epoch_3.npz`. Prossimo: decidere se proseguire (più epoche, più conversazioni) o passare al formato dei pesi per il C++.
- **Fatto oggi**: fase 0 (DB differito), fase 1 (tokenizzatore C++ = Python), fase 2 (`gim_assistant`, scheletro con eco), fase 3 (contesto 2000 byte in `assistente.conf`), fase 4 parziale (GRU in numpy, `scripts\gru_lm.py`, self test OK; addestramento avviato).
- **Dati**: `Pool\italian_pulito_3000.jsonl` (campione pulito), `Pool\vocab_7000.txt`. Il file completo `Pool\italian_conversations_xxl.jsonl` è intatto.
- **Decisioni**: addestramento in Python (offline), risposta in C++ (`gim_assistant`). Contesto in memoria (non dal DB). Limite in byte, da convertire in token quando c'è il modello.
- **Prossimi passi**: 1) quando l'addestramento finisce, guardare la perdita sulle 50 conversazioni di controllo; 2) definire il formato dei pesi (file `.npz` ora, da convertire in un formato leggibile dal C++); 3) il C++ che carica i pesi e calcola la risposta, dentro `gim_assistant`.
- **Non committato** nulla di questa sessione.

Stato al 2026-11-29.

## 1. Partenza (sempre)

1. Dalla cartella `E:\GitHub Asy\Gim`, lanciare `scripts\inizio_sessione.ps1`: dà branch, modifiche, voci aperte e strumenti.
2. Leggere `CLAUDE.md`: regole di progetto. Vale sopra a tutto questo file.
3. Leggere `SYNC\TODO_GIM.md`: le voci aperte, con lo stato di ogni voce.

## 2. Regole da non dimenticare

- Usare le classi e i tool di Gim prima di altre scelte. Build con **`gkmake`** dal PATH, mai da `build_e\gkmake.exe` (si blocca da solo).
- Documentazione: `gkmake -d` (usa `make_doc.bat` che delega a `make_doc_modern.bat`: card e grafici). Richiede doxygen e Graphviz.
- Non committare né fare push senza richiesta esplicita.
- I file di configurazione (`gim.conf`, `.gkmake_conf`) non si modificano a mano.
- Nuovi `.cc`/`.h`: aggiungerli anche alle liste di `Makefile.am`.
- Ogni correzione con un test; il log non deve mostrare errori di memoria.
- Skill `/gestione-advisor`: l'advisor solo per pianificazione, stalli (2 tentativi con esito verificato) e validazione; max 1 per fase.

## 3q. Backup su chiavetta (2026-11-30, sera)

- `Pool\backup_ancarlo\assistente_gim\`: copia di `~\.gim\assistente` (database dell'assistente e `assistente.conf`). Gli originali restano sul PC, dove li usa il programma.
- `Pool\backup_ancarlo\memoria_claude\`: copia della memoria di Claude di questo PC (progetto Gim).
- Non copiati: Python e numpy (installati in `C:\Users\asynt\AppData`: da installare sull'altro PC), `~\.gim\gKmake\build.conf` (registrazione di gkmake per questo PC: su un altro PC si rifà con `gkmake -K`).
- Su un altro PC: `gim_assistant --model ... --vocab ... --save-config` riscrive `assistente.conf` con i percorsi di quel PC.

## 3p. Nuovi dataset e vocabolario v2 (2026-11-30, sera)

- `Pool\train.jsonl` (41.873 coppie, formato `messages`, fonte alpaca-cleaned-italian): senza artefatti → `Pool\train_pulito.jsonl` (41.592).
- `Pool\pippa*.jsonl` (tre file, circa 800 MB): gioco di ruolo IN INGLESE (≈60.000 parole inglesi contro 354 italiane nel campione). ESCLUSI da vocabolario e addestramento.
- Costruito con `scripts` (script inline, nessun file nuovo): `Pool\addestramento_v2.jsonl` (44.592 conversazioni, formato `messages`, senza artefatti né duplicati; = `italian_pulito_3000` + `train_pulito`) e `Pool\vocab_v2_7000.txt` / `.csv` (copertura 89,11% delle 7,69 milioni di occorrenze).
- I file vocab_7000 e il modello `gru_1000` restano intatti: il modello nuovo va addestrato da zero con il vocabolario v2.
- `scripts\train_gru.py`: ora accetta sia `conversation` sia `messages`.
- Tempo stimato: circa 3 ore per epoca con 7,7 milioni di parole (il campione precedente era 2,4 milioni, circa 1 ora).
- NON committato.

## 3o. Parametri in assistente.conf (2026-11-30, sera)

- `gim_assistant/settings.h`: sezioni `[ MODEL ] file/vocab`, `[ SAMPLING ] temperature/top_k/max_words`, `[ CONTEXT ] limit`, in `~\.gim\assistente\assistente.conf`. Creato con i default al primo avvio; letto ad ogni avvio; valori fuori range = default con avviso.
- Riga di comando: `--model`, `--vocab`, `--temperature`, `--top-k`, `--max-words`, `--limit` sovrascrivono il file per la singola run. `--save-config` scrive i valori (con le API di Gim: `gim_prsr_obj`).
- Uso: `gim_assistant --model E:/.../epoch_3.gkgr --vocab E:/.../vocab_7000.txt --temperature 0.5 --save-config` una volta; poi `gim_assistant "domanda"` usa il file. `--model none` = eco.
- Bug trovato e corretto: valore e nome di un'opzione leggevano lo stesso buffer (`arg`).
- Test: `gim_assistant_e2e.ps1` parte impostando `model = none` (eco), e ha i controlli 10 (temperatura fuori range) e 11 (sovrascrittura dalla riga di comando). ALL OK. Effetto collaterale: il test lascia il modello a none.
- Costanti di campionamento in `reply_model.h` ora sono campi (`temperature`, `top_k`, `max_words`).
- NON committato.

## 3n. Fase 4: lettore GRU in C++ e risposte dalla rete (2026-11-30, sera)

- `gim_assistant/gru_model.h/.cc` (classe `gru_model_obj`): carica il `.gkgr` con `gim_file_obj`, verifica magic, versione, dimensioni e SHA-256 (`gim_sha256_obj`), copia i 12 tensori in memoria di Gim. Calcolo in C++ puro (nessuna classe di Gim per l'algebra). Rifiuta file danneggiato (CRITICAL).
- Verifica: `test/gim_gru_test.cc` su `epoch_3.gkgr`: logit C++ = Python a 4 decimali; sequenza 2 37 512 9 1: stesso argmax (1, 6,6619). File con un byte cambiato: rifiutato.
- `gim_assistant/reply_model.h`: vocabolario, `rm_feed_message` (<BOS> parole <EOS>), ricostruzione dello stato dal contesto ancora presente (`assist_context::for_each_line`), campionamento (temperatura 0,8, top-20, fino a 40 parole, seme fisso).
- `gim_assistant`: opzioni `--model FILE.gkgr --vocab FILE.txt`. Senza opzioni resta l'eco (i test e2e restano verdi: 17 controlli).
- Scoperta: `memory::default_lock = LOCKED` (gim.conf): le allocazioni di `Alloc` sono bloccate e `Free` le rifiuta con CRITICAL. Si usa `Unlock_and_free`.
- Qualità: le risposte sono frasi in italiano in parte sensate, ma confuse, senza punteggiatura, in minuscolo (coerenti con la perdita 5,16). Non è ancora un assistente.
- Da fare: più epoche e più conversazioni (tempi morti); conversione del vocabolario in controllo SHA; eventuale campionamento più stretto.
- NON committato.

## 3m. gim_string: to_int e to_float (2026-11-30)

- `to_int()` e `to_float()` ora leggono solo il testo intero: segno, cifre, e per `to_float` un punto. Altrimenti 0 (`12abc`, `0x10`, `inf`, `nan`, `1e3`, `3,5`). Scritte a mano: niente `strtoll`/`strtod`, quindi niente dipendenza dalla lingua del sistema. Overflow di `to_int` = 0.
- Cambio di comportamento: `"  12abc"` dava 12, ora 0. Nessun altro codice di Gim usa queste funzioni.
- Test: `test/gim_string_test.cc`, 115 controlli, ALL OK.
- Nota non fatta: `set_float()` scrive con `%g`, che dipende dalla lingua. Oggi non c'è `setlocale`, quindi non si vede.

## 3l. Fase 4 dell'assistente (2026-11-30): la rete GRU (numpy)

- `scripts/gru_lm.py`: GRU in numpy, float64. Calcolo in avanti, retropropagazione nel tempo a mano, generazione (temperatura, top-k, stop su EOS), `--selftest`.
- Self test: gradienti contro differenze finite, errore assoluto 2,2e-9 (soglia 1e-6); modellino piccolo: perdita 27,3 → 1,55. ALL OK.
- Nota: l'errore relativo sui gradienti piccoli è rumore delle differenze finite (circa 1e-5): il criterio è quello assoluto.
- Da misurare: la velocità con la dimensione vera (V=7000, D=64, H=128, circa 1,4 milioni di parametri). Con un ciclo per token e uno strato di uscita grande, l'addestramento in numpy può essere lento: da valutare prima di scegliere campione e numero di epoche.
- Dati: `Pool\italian_pulito_3000.jsonl` (3000 conversazioni), `Pool\vocab_7000.txt`. Il file completo `Pool\italian_conversations_xxl.jsonl` non è stato pulito del tutto (artefatti: vedi il filtro).
- Da fare: formato dei pesi, addestramento sul campione, carico e calcolo in C++ (`gim_assistant`).
- Decisione (utente, 2026-11-30): addestramento in Python (offline), risposta in C++ (gim_assistant). Da confermare nel TODO quando si scrive il C++.
- `scripts/train_gru.py`: addestramento (Adam, parole come nel vocabolario, <BOS>/<EOS> per messaggio, 50 conversazioni tenute fuori per la perdita di controllo). Prova con 60 conversazioni: OK.
- AVVIATO 2026-11-30 (in background): `train_gru.py --n 1000 --epochs 3`. Output: `Pool\gru_1000\` (log.txt, epoch_1.npz, epoch_2.npz, epoch_3.npz). Stima circa un'ora per epoca.
- NON committato.

## 3k. Fase 3 dell'assistente (2026-11-30): contesto e limite

- `gim_assistant/context.h` (classe `assist_context`): righe U/M in memoria, scarto del turno più vecchio, turno corrente protetto. `main.cc`: limite da `~\.gim\assistente\assistente.conf` (sezione CONTEXT, chiave limit, default 2000 byte), creato al primo avvio con `gim_prsr_obj` e `SetLex(__LEX_A)`.
- Test: `test/gim_assistant_test.cc` sezione 6 (33 controlli unitari in totale, ALL OK); `test/gim_assistant_e2e.ps1` controlli 8 e 9 (17 controlli, ALL OK).
- Scoperta: `gim_prsr_obj::Write()` non scrive le sezioni se `Lex` non è impostato con `SetLex()`. Il file risultava con solo il titolo. Ora si imposta sempre.
- Scelta: contesto in memoria, non dal DB (manca un'API di select in C++): da rivedere nella fase 5.
- NON committato.

## 3j. Fase 2 dell'assistente (2026-11-30): scheletro dell'eseguibile

- `gim_assistant/` (strumento `gim_assistant`, in `CMakeLists.txt`): `main.cc`, `escape.h` (codifica e parti), `win_args.cc` (argomenti UTF-8 su Windows).
- Test: `test/gim_assistant_test.cc` (25 controlli, ALL OK; `db` stampa le righe), `test/gim_assistant_e2e.ps1` (13 controlli, ALL OK).
- Trovati e corretti durante la fase: risposta codificata due volte; argomenti in cp1252 su Windows; `windows.h` rompe `gim.h` (`interface`, `DELETE`); `gim_string` senza `gim_obj` (memoria non inizializzata nel test); C1 U+0080..U+009F non esclusa in `escape.h`.
- Scelte dichiarate in `SYNC/ROADMAP_ASSISTENTE.md` (stdin con `-`; messaggio vuoto = exit 1; NUL non ammesso).
- Da fare: il CRITICAL "I cannot found the DB file" al primo avvio è rumoroso (controllare prima l'esistenza).
- NON committato.

## 3i. Fase 1 dell'assistente (2026-11-30): tokenizzatore e accenti

- `gim_string_obj::upper()` e `lower()`: lettere latine accentate in UTF-8 (U+00C0..U+00FE, esclusi × ÷ ß). Test `test/gim_string_test.cc`: 94 controlli ALL OK. Documentazione in `gim_string.h` aggiornata.
- `gim_tokenizer_obj` (`include/gim_tokenizer.h`, `src/gim_tokenizer.cc`): nuova classe, regole di `estrai_parole()`. Aggiunta a `CMakeLists.txt`, `src/Makefile.am`, `include/Makefile.am`.
- Test: `test/gim_tokenizer_test.cc` (driver stdin/stdout). Confronto con Python 3.14 (percorso completo, il PATH delle sessioni aperte non lo ha): casi a mano identici; 138 KB di `SYNC/*.md` (21.076 parole) identici.
- Da fare: `gim_lexical::str_up()` e `str_down()` restano byte per byte (vedi TODO, voce "Lettere accentate").
- NON committato.

## 3h. Rimozione di cartelle e correzioni di gim_directory / gim_file (2026-11-30, Ancarlo)

- `gim_directory_obj::remove_tree( dir )`: nuovo. Rimuove ricorsivamente file, link (senza seguirli) e sottocartelle, poi la cartella con `rmdir` (macro `rmdir` per Windows in `gim_platform.h`). Cartella mancante = OK. Test `test/gim_directory_remove_test.cc` (11 controlli, ALL OK).
- `gim_directory_obj::items()`: era dichiarato in `gim_directory.h` ma MAI definito (non era usato). Definito: ultimo id + 1.
- `gim_directory_obj::p_make`: due bug corretti. (a) `if ( n )` con `scandir` che fallisce (-1) entrava nel ciclo e crashava: ora `n > 0`. (b) `endlist` NULL dereferenziato per cartelle vuote o mancanti: ora controllato. (c) il percorso non aveva `/` finale: "dir" e "dir/" davano nomi sbagliati; ora normalizzato.
- `gim_file_manager_obj::DELETE`: ignorava il risultato di `remove()` e ritornava OK. Ora ritorna `__GIM_NOT_OK` e logga CRITICAL. Documentazione in `gim_file.h` aggiornata.
- Da fare, NON corretto: `p_make` non libera `eps` (array di `scandir`): perdita a ogni lettura di cartella. Va fatto con `free` degli elementi e dell'array (chiamata di sistema, da motivare nel commento).
- Verifiche: `gkmake` pulita; tutti i 16 test `.cc` verdi; `run_db_records.ps1` ALL OK.

## 3g. Fase 0 dell'assistente (2026-11-30, Ancarlo): modalità differita del DB

- `gim_db`: modalità differita per i PERMANENT. `set_deferred()`, `is_deferred()`, `flush()`; flag `dirty` in `_gim_db_table` (`include/gim_db_structures.h`). Insert, update e delete passano da `save_table()`. Il distruttore chiama `save_dirty()`. `import_csv` usa una guardia RAII in modalità differita.
- Test nuovo: `test/gim_db_deferred_test.cc` (16 controlli, ALL OK). Compilato a mano; `run_db_records.ps1` ora pulisce `~\.gim\dbdeferred`.
- Verifiche: `gkmake` pulita; `run_db_records.ps1` ALL OK; `gim_db_printable_test`, `gim_list_test`, `gim_kvalue_delsection_test` ALL OK.
- Misura 1000 inserimenti PERMANENT: immediata 7,4 s, differita 3,1 s. Resta da capire il costo rimanente (ipotesi: `gim_prsr_obj`, ricerca lineare).
- NON committato. Specifica e roadmap: `SYNC\ASSISTENTE_CONTRATTO.md`, `SYNC\ROADMAP_ASSISTENTE.md`.

## 3f. Chiusura del 2026-11-29 sera (Ancarlo): fix finiti, tutti i test verdi

- `test\gim_lexical_case_test.cc`: aggiornato alla nuova `str_up`/`str_down` (slot per thread di 512 byte). Tolti i `free` sui risultati; un caso da 511 caratteri e uno da 1000 (tagliato a 511, CRITICAL atteso). Il test ora crea `gim_obj`: senza, `str_down` andava in crash su `gim_error->set` (visto con gdb). 12/12.
- `include\gim_lexical.h`: il `\return` di `str_up`/`str_down` diceva "(allocated)": ora spiega lo slot, cioè 16 chiamate, massimo 511 caratteri, da non liberare.
- `gim_db`, limite dei valori allineato al parser: `import_csv` usa `GIM_PRSR_VALUE_MAX` (255) invece di 63. In `gim_db.h` sono documentati il limite di 255 e la regola dei caratteri stampabili (vicino a `insert_record` e in "Warnings and limits"). I nomi restano a 63.
- `test\gim_db_printable_test.cc`, sezione 7: import di valori da 200 e 255 accettato e salvato intero (verificato con export); 256 rifiutato. Con il vecchio limite il 200 sarebbe stato rifiutato, quindi il test distingue. 28 controlli, tutti ok.
- `gkmake` dopo le modifiche: nessun errore. `run_db_records.ps1`: ALL OK. Tutti i 14 test `.cc` verdi su `build_e\libgim.a`.
- **Crash senza `gim_obj`: CORRETTO.** `gim_error` non è più NULL: punta a `gim_error_fallback` (oggetto statico in `src\gim_error.cc`), anche dopo il rilascio di `gim_obj` (`src\gim.cc`). Il log controlla `gim_log` e `internal_gim` prima di usarli (`log_ready()`, `gim_error_exit()`): senza di loro, niente scrittura e uscita diretta. Test nuovo `test\gim_error_fallback_test.cc` (ALL OK). Tutti gli altri test ricompilati e verdi, `run_db_records.ps1` ALL OK.
- Resta del punto 4 della lista 3d: controllo dei caratteri sui NOMI; FLOAT nell'INSERT di script; distruttore di `gim_prsr_obj`; altre cose minori.

## 3e. Ripresa del 2026-11-29 pomeriggio (Ancarlo), interrotta

- Il gkmake di Ancarlo (`build-mingw\gkmake.exe`, del 27) NON ha il difetto dei `free`: funziona. `gkmake` in Gim: build completa senza errori, tutti gli eseguibili in `build_e` delle 15:04 (`gimshell` compreso).
- Test compilati contro `build_e\libgim.a` e lanciati: verdi `checksum` (14), `file_load`, `gkdp_buffer`, `kvalue_delsection`, `list`, `prsr_get`, `prsr_long`, `prsr_read`, `prsr_write`, `queue`, `time` (18), `db_printable`, `string` (89).
  - `prsr_read` e `db_printable` vanno compilati SENZA `-static`, come scritto nel loro commento: con `-static` il contatore delle allocazioni dà valori negativi (falso fallimento). Su Ancarlo serve `C:\msys64\ucrt64\bin` nel PATH per lanciarli.
  - `gim_string_test`: era sbagliato il test, non la libreria (`erase(0,9)` invece di `erase(0,8)`, riga ~179). Corretto: 89/89.
- **Da fare subito:** `test\gim_lexical_case_test.cc` esce con 127 senza output. Quasi certamente è lo stesso difetto di gkmake: il test fa `free()` sui risultati di `str_down`/`str_up`, che ora sono slot della libreria. Va aggiornato il test (togliere i `free` di `up`/`down` e il commento "Both functions return a strdup() copy"). Non ancora fatto né provato.
- Poi: `test\db_records\run_db_records.ps1` (il `gimshell` nuovo c'è), il punto 3 della lista qui sotto (regola dei caratteri stampabili e 63/255 in `gim_db`). I passi di Proxima (copia di `gkmake_new.exe`, riparazione di `build.conf`) si fanno solo su Proxima.

## 3d. INTERRUZIONE del 2026-11-29 (Proxima): leggere per prima

**Lo stato delle cose, in ordine di urgenza**

1. **Il gkmake installato (`C:\Users\Danilo\.gim\bin\gkmake.exe`, delle 11:22) è ROTTO**: esce con 127 su `gkmake -q` e su ogni build (senza stampare niente). Causa trovata con gdb: tre `free()` in `gkmake/main.cc` sul risultato di `Lexical.str_down`, che ora restituisce uno slot della libreria (non più un `strdup`): `free` su memoria non dell'heap. I `free` sono stati tolti dal sorgente.
   - Il gkmake corretto è già costruito: `build-proxima\gkmake_new.exe` (11:39, `-q` esce con 0 e "No problems found"). La copia sull'installato è stata **negata dal controllo dei permessi**: va fatta a mano. Da PowerShell: `Copy-Item "I:\GitHub Asy\Gim\build-proxima\gkmake_new.exe" "$env:USERPROFILE\.gim\bin\gkmake.exe" -Force` (prima conviene tenere una copia dell'attuale).
   - Poi lanciare `gkmake` dalla cartella Gim: ricostruisce tutto in modo normale (vedi punto 3).
2. **Il `build.conf` reale è danneggiato**: `C:\Users\Danilo\.gim\gKmake\build.conf` ha `gimui::project_dir = I:/GitHubAsy/GimUI` e `picgimx::project_dir = I:/GitHubAsy/PGX` (senza lo spazio di "GitHub Asy"). Lo ha riscritto alle 11:22 un build fatto con il tokenizzatore difettoso (bug mio, già corretto). Non l'ho toccato a mano. Si ripara da solo: `save_project_path()` riscrive `project_dir` a ogni build, quindi basta fare una build con il gkmake corretto in `I:\GitHub Asy\PGX` (PicGIMX) e in `I:\GitHub Asy\GimUI`. Verificare dopo con `type %USERPROFILE%\.gim\gKmake\build.conf`.
3. **Il build di `build-proxima` è stato aggiornato A MANO** (non con gkmake, su richiesta dell'utente: gkmake era fuori uso): con `g++` e `ar` sono stati ricompilati e messi in `libgim.a` gli oggetti di `gim_lexical.cc`, `gim_error.cc`, `gim_db.cc`, `gim_list.cc` (stessi flag di `build.ninja`: `-O3 -DNDEBUG -std=gnu++14 -w`). Gli altri eseguibili in `build-proxima` (`gimshell`, `gimstat`, `gkdp`, `gkfp`, `gimaitrain`) sono VECCHI (oggetti e `gim_db.h` inline non aggiornati): serve un build completo con gkmake. Anche `build-proxima\stage\gim\gim_db.h` è stato copiato a mano.
4. Variabili di PGX: `XC8` e `DFP` stanno nella sezione `PICGIMX` del `build.conf` (`gkmake -V`), a posto. Il Makefile di PGX (radice) usa `BUILD_DIR`, output in `build_gkmake`.

**Sorgenti cambiati in questa sessione (tutti non committati)**
- `src/gim_kvalue.cc`: nessuna `strdup` nei nomi (buffer locali), `Get*` senza allocazioni, `gim_section_key` thread_local, limiti 63/63/255.
- `src/gim_lexical.cc`: `char_filter` in place, tokenizzatore con buffer locale, niente copie di riga/token, `str_up`/`str_down` con 16 slot per thread (risultato valido per 16 chiamate; NON si libera). `tokenizer_failed` fa fallire `Read()` per valori oltre 255.
- `src/gim_error.cc`: `char_filter` non alloca più (perdeva 1 allocazione per ogni `gim_error->set(funzione, messaggio)`, in tutta la libreria).
- `src/gim_list.cc`: `destroy_list()` azzera `startlist`/`endlist`/`currentlist`/`savelist`/`item_counter` (prima una seconda chiamata liberava due volte).
- `src/gim_db.cc` e `include/gim_db.h`: l'INSERT degli script libera `Trec` e i suoi valori; il distruttore elimina le liste `ins`/`cnd` di ogni riga; controllo dei caratteri non stampabili (`db_not_printable`: ASCII da spazio a `~` più UTF-8 valido, rifiuta controlli, DEL, C1, sequenze non valide) in `db_normalise` (insert, update, import) e nell'INSERT degli script.
- `gkmake/main.cc`: `-V NOME=valore`, `BUILD_DIR` passato a make, clean con il comando `-m`, tolti i `free` dei risultati di `str_down`. Attenzione: questo file non va scritto con comandi che contengono `\n` o `\\0` (diventano a capo/NUL).

**Test (tutti compilati con g++, vedi il commento in testa a ciascuno; con il contatore esatto di allocazioni `test/gim_alloc_count.cc` e le opzioni `-Wl,--wrap=...`)**: `gim_prsr_get_test`, `gim_prsr_write_test`, `gim_prsr_read_test`, `gim_prsr_long_test`, `gim_db_printable_test` (24 controlli), più i vecchi `gim_kvalue_delsection_test`, `gim_list_test`, `gim_queue_test`, `gim_gkdp_buffer_test`, `gim_time_test`: tutti verdi sull'ultima libreria. Non girati: `test\db_records\run_db_records.ps1` (cerca `build_e\gimshell.exe`; serve gimshell ricostruito) e i test di GimUI.

**Da fare, in ordine**
1. Copiare `gkmake_new.exe` come gkmake installato (punto 1), poi `gkmake` in Gim (build completo), poi build in PGX e in GimUI (ripara `build.conf`).
2. Rilanciare tutti i test e `run_db_records.ps1` (con `gimshell` nuovo).
3. Documentare nel `gim_db.h` la regola dei caratteri stampabili (accanto alla regola dei 63 caratteri), e allineare "63 caratteri" nel database al limite del parser (255): `gim_db.h` righe ~93 e ~679, `gim_db.cc` `import_csv`.
4. Non fatto: controllo dei caratteri sui NOMI di database, tabella e campo; nell'INSERT di script il tipo FLOAT non scrive niente (`case GIM_DB_TYPE_FLOAT` vuoto, difetto già presente); `gim_prsr_obj` senza distruttore (`delete` senza `Down()` perde i nodi; gkmake fa `delete bc` nei suoi salvataggi); `gim_error` tiene i messaggi in memoria senza limite finché il log non è aperto su file (documentato); restano +2 allocazioni costanti per ogni creazione e distruzione di database (non per record).
5. Backup dei file prima delle modifiche: in `F:\WindowsTemp\` (`*.before_*`); possono sparire al riavvio, la storia vera è in git (nulla è stato committato).

## 3c. Lavoro del 2026-11-29 (Proxima): gkmake vede i warning di stderr, solo gkmake per build

- **Fix in `gkmake/main.cc`, `run_build`:** il comando va a `popen` con `2>&1`, così i warning di XC8 (su stderr) vengono contati e gkmake esce con 6. Modifica fatta a byte: il file ha NUL, Edit e Write lo rifiutano. Il file resta con fine riga LF.
- **Test (tutti fatti con il gkmake ricostruito da gkmake):** build di PGX con warning: rc 6 (192 righe `warning:`); stessa build con `-p`: rc 6 e `GKM_PHASE build` / `GKM_PHASE done` (nessun `GKM_PROGRESS`: `make` non stampa i `[n/m]`, è atteso); compilatore inesistente: rc 1. Non provato: Ctrl+C con `interrupted by user` (codice 5) dopo la modifica.
- **Regola:** solo `gkmake` per compilare, costruire, testare e impacchettare (`Gim\CLAUDE.md`, regola 3). Il hook `scripts/controllo_regole.py` (ora identico in Gim e GimUI, md5 `e787f13a...`) blocca anche `make`, `mingw32-make` e `xc8-cc` lanciati a mano. Eccezione lasciata: i test standalone si compilano con `g++` come scritto nei loro commenti.
- **PicGIMX (PGX):** si costruisce con `gkmake` dalla cartella `PGX\build_gkmake` (Makefile scritto per gkmake). Servono due variabili d'ambiente per PC: `XC8` (xc8-cc) e `DFP` (la cartella `xc8` del pack PIC18Fxxxx_DFP). Il percorso `PGX\PicGIMX.X\nbproject\Makefile-default.mk` non esiste ancora: la strada MPLAB X non è usata.

### 3c-bis. Limiti del parser key/value (gim_prsr_obj): valori fino a 255 caratteri

- **Cosa è cambiato:** valore 255 caratteri (era 63), chiave 63 (la struct aveva `key[32]` ma i controlli accettavano fino a 63: sforamento di buffer), sezione 63. Costanti `GIM_PRSR_SECTION_MAX`, `GIM_PRSR_KEY_MAX`, `GIM_PRSR_VALUE_MAX` in `include/gim_prsr.h`; i controlli di `AddSection`, `AddKey`, `ChangeKey` in `src/gim_kvalue.cc` le usano (anche il controllo della chiave in `ChangeKey`, che era ancora a 32).
- **Lettore (`src/gim_lexical.cc`), difetti trovati e corretti:** `Tok[20][64]` ora `[256]`; il tokenizzatore tagliava in silenzio i valori a 63 caratteri, ora un valore o una chiave oltre 255 dà errore e `scan()` fa fallire `Read()`; la lunghezza della riga era in una variabile a 8 bit (`_gim_Uint8 l`), quindi una riga oltre 255 caratteri veniva letta a pezzi: ora `size_t`; i `sprintf` su `message[256]` e `tmp_error[512]` ora `snprintf` (con valori lunghi andavano fuori dallo stack: segfault). `extern Tok` in `include/gim_lexical.h` allineato.
- **Test:** `test/gim_prsr_long_test.cc` (14 controlli, tutti ok): 63/64 per sezione e chiave, 255/256 per valore, andata e ritorno di 255, chiave da 40 e valore da 200 letti da file, valore da 300 in un file rifiutato. `test/gim_kvalue_delsection_test.cc`: 32 ok. Build di PGX con gkmake: codice 6 come prima. Compilato e lanciato con `g++` come dice il commento del test.
- **Documentazione/messaggi:** tabella dei limiti in `include/gim_kvalue.h` (era anche sbagliata sulla chiave: 31); messaggi di gkmake (`-m`, `-K`, `project_dir`) ora dicono 255/256.
- **Da fare / non verificato:**
  - `gim_db`: documenta e importa ancora "al massimo 63" (`include/gim_db.h` righe 93 e 679, `src/gim_db.cc` riga 2280 in `import_csv`); `insert_record` ora accetta fino a 255. Da decidere se allineare. Lo script `test\db_records\run_db_records.ps1` non è stato lanciato (cerca `build_e\gimshell.exe`, costruito sull'altro PC).
  - La passata `syntax_a/b/c` non segnala il tokenizzatore in errore su righe lunghe (l'errore arriva da `scan()`); le chiamate di caricamento `scan_a/b/c` ignorano ancora il valore di ritorno.
  - `gim_prsr_obj::GetKeySTR` fa due `strdup` senza `free` (perdita per chiamata) e va in segfault se il parser non ha letto niente (`prsr_obj` NULL, controllato dopo l'uso).
  - `List()` di `gim_kvalue.cc` usa un buffer fisso di 10240 byte con `sprintf` su sé stesso: con molti valori da 255 può sforare.
  - Tre `sprintf` restano in `gim_lexical.cc` (funzione di codifica dei caratteri, ~righe 961-966), fuori dal percorso di lettura.
  - Il hook `scripts/controllo_regole.py` divide il comando anche sui `|` dentro le virgolette: `grep 'a\|make b'` viene letto come comando `make` (falso positivo).
  - Le variabili `XC8` e `DFP` per PGX sono ancora solo per sessione (`setx` bloccato dai permessi); la sezione `PICGIMX` nel `build.conf` letta da gkmake non è ancora scritta (ora il valore da 255 la permette, il percorso lungo del DFP è 64 caratteri).

### 3c-ter. gkmake: clean con il comando -m, e progresso per il Makefile di PGX

- **`gkmake -c` con Makefile:** prima lanciava `make clean` scritto nel codice, su questo PC `make` non esiste e il fallimento era ignorato (il build risultava riuscito). Ora `gk_clean` (`gkmake/main.cc`) usa il comando salvato con `-m` (`mingw32-make`), carica `build.conf` prima (`-c` viene prima delle altre opzioni), e se il clean fallisce stampa l'errore ed esce con 1. Provato: `-c` su PGX pulisce e ricostruisce con 6; con `make` mancante esce con 1.
- **PGX:** il Makefile sta nella radice di `PGX` (non più in `build_gkmake`), compila un file per volta con `[n/8] compile ...` e linka con `[8/8] link`: `gkmake -p` dà `GKM_PROGRESS build 1 8` ... `8 8`. Il clean cancella `PicGIMX.hex` e `*.p1`.
- **Variabili per progetto, `gkmake -V NOME=valore`:** salva nella sezione del progetto di `~/.gim/gKmake/build.conf` la chiave `env_<nome>` (es. `picgimx::env_xc8`); a ogni build `apply_build_env()` (`gkmake/main.cc`) imposta con `putenv` tutte le chiavi `env_*` della sezione, in maiuscolo, per il comando di build. Valore fino a 255 caratteri. Nessun codice specifico per PicGIMX: vale per qualunque progetto. Provato: salvati `XC8` e `DFP` su PGX, poi `gkmake -c` con le due variabili vuote nella shell: build riuscita, uscita 6. Il messaggio stampa il nome della chiave in minuscolo (`xc8`), ma la variabile impostata è `XC8`.
- **Non fatto:** il controllo `GKMAKE_NEEDS` nel Makefile (gkmake dice quali chiavi mancano e esce con 4); `-K` e `-V` fanno ancora partire la build subito dopo il salvataggio; il doppio `8 8` nel log di `-p` non è spiegato.
- **Attenzione, per chi modifica `gkmake/main.cc` da questa sessione:** il file contiene sequenze come `'\0'` e `\n` dentro le stringhe, e un comando con `\n` o `\\0` arriva a Python già trasformato (a capo veri, byte NUL). Per scrivere un backslash usare `chr(92)` oppure segnaposto sostituiti dopo; dopo ogni modifica controllare con `grep -c` che non ci siano byte NUL (`python3 -c ...count(bytes([0]))`).

### 3c-quater. gim_prsr_obj: Get* senza allocazioni

- **`src/gim_kvalue.cc`:** `GetKeySTR`, `GetKeyFLAG`, `GetKeyINT`, `GetKeyFLT`, `GetHowManyKey`, `GetKeyName` non allocano più: i nomi si copiano in buffer locali, e `GetKeyINT`/`FLT`/`FLAG` non fanno più `strdup(NULL)` (che poteva andare in crash). `gim_section_key()` ha il buffer `thread_local`. Test: `test/gim_prsr_get_test.cc` (+ `test/gim_prsr_get_mem.cc` per la memoria del processo): 50000 giri di tutte le `Get*` sullo stesso file, crescita 0 KB; valori controllati. Nota: il test non ha ancora girato contro il codice vecchio, quindi non è provato che avrebbe visto la perdita.
- **Non fatto:**
  - `gim_prsr_obj` non ha distruttore: `delete` senza `Down()` perde tutti i nodi (gkmake fa `delete bc` in `save_project_path`, `save_make_command`, `save_build_dir`, `save_build_env`: perde memoria a ogni salvataggio).
  - `AddSection`/`AddKey`/`ChangeKey`/`DelKey`/`Rename` fanno ancora `strdup` non liberati.
  - La lettura del lessico (`gim_lexical.cc`): `get_line` e il tokenizzatore fanno `strdup` per riga senza `free`.
  - Il test dei limiti (`test/gim_prsr_long_test.cc`) risulta modificato sul disco da un'altra sessione: l'ho eseguito, passa (ALL OK).

## 3b. Lavoro del 2026-11-28 e 2026-11-29 (Proxima)

**Regole e controlli** (`scripts/controllo_regole.py`, identico in Gim e GimUI)
- Tre hook: prima di ogni comando Bash blocca `ninja` e `cmake --build`; dopo ogni modifica di file segnala output diretto, libreria standard senza motivo scritto e file mancanti in `Makefile.am`; a ogni messaggio ripresenta le regole d'oro e quelle di Haiku, lette dai `CLAUDE.md`.
- Regola sul comando di build: solo `gkmake` (nel PATH risolve a `.gimin`); mai un `gkmake.exe` dentro una cartella di build.

**gkmake**
- Codici di uscita: 0 ok, 1 configurazione/compilazione/link/installazione falliti, 2 documentazione fallita (non provato), 5 interrotto (ninja scrive "interrupted by user"), 6 build con avvisi. Anche 3 (nessun progetto) e 4 (strumento mancante, cmake o doxygen) sono fatti e provati. Elencati in `gkmake -h`.
- `-p`: righe `GKM_PHASE` e `GKM_PROGRESS build <n> <m>` sullo stdout, per una GUI. Provato su build di compilazione; `install` e `doc` non ancora.
- `build.conf`: ogni build scrive la chiave `project_dir` nella sezione del progetto (non fatale se il percorso e' troppo lungo).

**Librerie**
- `gim_queue_obj` (`include/gim_queue.h`, `src/gim_queue.cc`): coda thread-safe di puntatori, appoggiata a `gim_list_obj`; mutex e condition variable sono `std::mutex` per eccezione motivata. Test: `test/gim_queue_test.cc` (11 controlli).
- `gim_gkdp_obj::open_buffer(buffer)`: apre un GKDP da memoria, solo in lettura; il buffer deve restare vivo fino a `close()`. Intestazione corrotta = CRITICAL (non FATAL). Test: `test/gim_gkdp_buffer_test.cc` (6 controlli). Documentato in `gim.h`.
- `gim_time`: il test (`test/gim_time_test.cc`) passa 18/18 su Proxima.

**Non fatto / da decidere**
- gkmake: il codice 2 (documentazione) non e' ancora provato su un progetto con Doxygen; le fasi `install` e `doc` del protocollo `-p`.
- `open()` da file usa ancora FATAL per l'intestazione corrotta: allinearlo a CRITICAL?
- `gim_mutex` come classe di Gim (sostituirebbe le due eccezioni std).
- `gim_list_obj::del_item`: log a ogni rimozione e rinumerazione O(n).
- GimUI: manca l'hook SessionStart (script di riepilogo non ancora scritto).
- PicGim: git rifiuta il repo per proprieta' della cartella (`dubious ownership`): le modifiche a SYNC non sono committate.
- Nulla e' committato in Gim da `634eef6`: vedere `git status`.

## 3a. Lavoro del 2026-11-27 (Ancarlo)

**Script di avvio** (`scripts\inizio_sessione.ps1`, non in git)
- Primo passo: riconosce il PC da `$env:COMPUTERNAME` (confronto senza maiuscole). Tabella `$pcProfiles`: `ANCARLO` e `PROXIMA` = `full`. Un PC non in elenco (es. portatile di lavoro) va in `readonly`: niente git né controllo degli strumenti, solo memorie e data di HANDOFF.
- In `full`: `git fetch` (limite 30 s), commit avanti/indietro rispetto a origin, working tree, voci del TODO, strumenti.
- In entrambi i modi legge tutte le memorie di Claude: tutti i progetti in `~\.claude\projects\*\memory` e le `.claude\memory` del disco condiviso. Opzioni: `-Mode`, `-NoFetch`, `-NoMemory`.
- Provato su Ancarlo e con nomi simulati. NON ancora lanciato su Proxima. Mai provati: il timeout del fetch e la lettura di memorie dal disco condiviso (oggi non ce ne sono).

**Test rieseguiti: tutti verdi**
- `test\db_records\run_db_records.ps1`: ALL OK.
- `test\gim_list_test.cc` e `test\gim_kvalue_delsection_test.cc`: ALL OK (0 failures). Prima non compilavano: dei commenti `/* */` dentro i blocchi Doxygen `/*! \page` di `include\gim_list.h` (righe ~220, ~226) e `include\gim_string.h` (righe ~294-295) chiudevano il blocco in anticipo. Corretti con `//`. Solo commenti, nessun codice cambiato.
- Build `gkmake` (#1678) completata senza errori dopo la correzione.

**Cifratura: formato del file**
- Nuovo `SYNC\FORMATO_FILE.md` (passo 0 di `SYNC\CRITTOGRAFIA_PIANO.md`): lavora su buffer, solo modo A (password), modo B riservato e rifiutato. Intestazione di 109 byte, magic `GKRT`, byte `version`, tutta l'intestazione autenticata. Nessun codice scritto.
- Decisioni dell'utente: l'API lavora su buffer, non su file. `gim_gkdp_obj` non è un passaggio obbligatorio. PicGIM: nessuna cifratura sulla seriale K22-K50 (stessa scheda). Al massimo, in futuro, un sistema di messaggistica, con perimetro da definire.
- Discussa e non ancora scritta nella specifica: la sezione "Versioni". `reserved` e i bit di `flags` non usati valgono 0 e vengono rifiutati se diversi. Una versione nuova solo quando cambia il layout. Lo scrittore produce solo l'ultima versione, il lettore le legge tutte. Un file di test per ogni versione, conservato nel repo.
- Restano aperti: il minimo di iterazioni PBKDF2 (da misurare su Ancarlo), la dimensione massima del payload, e la scelta tra classe nuova o modifica di `gim_gkp_cryptography` (proposta: classe nuova).
- `crypt::iterations` (2 in `gim.conf`, 5 forzato in `gkdp.cc` riga ~144) NON va usato per PBKDF2.

**Scoperte nel codice**
- `compatibility.conf`: ci sono riferimenti (nome del file, oggetto `gim_compatibility`, sezione in `gim.conf` con `enable = NO`) dal primo commit, ma il file non è gestito e non c'è un meccanismo di compatibilità. L'antenata CNC 0.3-3 (`gKript.org\old\0.9-dev-x\documentations\cnc\0.3-3\cnc_kernel.h`) aveva `cnc_compatibility_list_struct`, cioè funzioni vecchie riattivabili per aprire file vecchi.
- Unico controllo di compatibilità attivo: `gim_db.cc` righe ~270-279 (nome dell'applicazione e versione major/minor del DB).
- `gim_private_key_obj::grant()` (esporta la chiave in formato GKP per darla ad altri) e `acquire()` (importa in `OtherKeys`): solo dichiarati con `\todo`, mai implementati. Una chiamata fallirebbe al link. Idea da mettere nel piano, modo B: `grant` esporta la chiave PUBBLICA X25519 con il blocco di alias, `acquire` la salva nella rubrica dopo la conferma dell'impronta.
- La "chiave privata" attuale è una stringa da Mersenne Twister e dati di alias, non una coppia di chiavi.
- `gim_gkp_header`: niente versione del formato, struct scritta grezza (`sizeof`), solo hash MD5 dell'intestazione.

**Cartelle in `~\.gim`** (discussione, nulla spostato)
- Le cartelle dei test (`cryptcheck`, `ListTest`, `DelSectionTest`, `speed`, `gkdp_api_test`…) andrebbero pulite dai test stessi.
- `PrivateKey` e `OtherKeys` NON vanno sul disco condiviso (la privata finirebbe su ogni PC). Il percorso è in `gim_environment.cc` righe ~101-102.

**Altro**
- `E:\GitHub Asy\CLAUDE.md`: aggiunta la sezione "Se sei Haiku: regole per le risposte".

## 3. Stato del 2026-11-26

- Branch `windows-port`, ultimo commit `986b582`. Tutto il lavoro di oggi è **non committato** (63 file circa).
- Build: `gkmake` riuscita (contatore 1443 e oltre). Toolchain MSYS2 UCRT64 con doxygen e Graphviz installati.

**Database (`gim_db`), voce #1 e #2 del TODO**
- `update_record`, `delete_record`, `drop_table`: API, shell (`update`, `delete`, `table drop`) e GDBS (`UPDATE`, `DELETE`, `DROP TABLE`). GDBS solo uguaglianza.
- `export_csv` / `import_csv`: shell `table export` e `table import`. Formato del trainer, impronta SHA-256 sul file. La KEY è opzionale; se c'è, i valori devono essere nuovi. APERTI: comandi GDBS per CSV.
- Test: `test\db_records\run_db_records.ps1` (28 controlli, tutti verdi). Rimuove da sola le proprie cartelle di test.

**Altre correzioni di oggi**
- `gim_list`: `del_item` non rinumerava gli indici (duplicati dopo add). Corretto, test in `test\gim_list_test.cc`. Documentata la proprietà dei membri in `destroy_list`.
- `gim_kvalue`: `Read` accetta un file con solo il titolo (tabella svuotata); `GetHowManySection` torna 0 senza sezioni; `ChangeKey(float)`. Test `test\gim_kvalue_delsection_test.cc` (32 controlli).
- Documentazione: `gkmake -d` genera la versione con card; Doxyfile con `DISABLE_INDEX = YES`, `FULL_SIDEBAR = NO` (testata a tutta larghezza); CSS sidebar in `gim_modern.css`.

## 4. Problemi aperti noti

- gkmake esce con 0 anche quando link o doxygen falliscono.
- `gim_list`: `seek` dichiarato `_gim_flag` ma ritorna `NULL`; `destroy_list` non azzera lo stato (oggi non raggiungibile).
- Il messaggio CRITICAL "gim_list_obj::rewind(): The list is empty" compare a ogni avvio di gkmake (ora WARNING, ma il log su file di gkmake è disattivato).
- `gim_memory_obj::Memory_update`: graffe mancanti nell'`if`, il messaggio "setted" viene sempre stampato.
- Il database accetta valori che il trainer scarta (range 0..65535 di `ch0`).
- Il database `prova` nella home di Gim è sparito durante i test, causa non spiegata.
- Import CSV con database PERMANENT lento: ogni riga riscrive il file (serve l'inserimento a blocchi).

## 5. Issue su GitHub (gKript/Gim, aperti, 2020)

- #7 gkmake: disinstallare un progetto.
- #6 gkmake: file come template (variabili sostituite).
- #4 `gim_ascii_buffer`: due metodi da completare. Da verificare sul codice locale: è la classe che il futuro parser JSON potrebbe usare.

## 6. Decisioni in attesa (dell'utente)

- Conferma del push di `f4494e9` e di tutto il lavoro di oggi (per ora nulla è committato).
- Spostare `SYNC\NOTE_GIMUI_SECURITY.md` fuori da `SYNC`.
- Questione della chiave privata (sale o chiave pubblica).
- Formati di compressione per la nuova classe.
- Classe JSON: tre decisioni (chiavi duplicate, numeri come testo o tipizzati, oggetti annidati nel database).
- Range del trainer: il database deve rifiutare i valori fuori range, o basta il trainer?

## 7. Prossimo passo

Cifratura: aggiungere la sezione "Versioni" a `SYNC\FORMATO_FILE.md`, poi il passo 1 del piano (casualità del sistema). Prima, una decisione dell'utente: classe nuova o modifica di `gim_gkp_cryptography`. Su Proxima: lanciare lo script di avvio e verificare il modo `full`.

Database (in attesa): voce successiva del TODO sul database: inserimento a blocchi e salvataggio differito (il CSV su database PERMANENT riscrive il file a ogni riga). Poi i comandi GDBS per CSV.
