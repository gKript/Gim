# HANDOFF: come riprendere il lavoro su Gim

Scritto per una nuova sessione che non ha memoria del lavoro precedente. Aggiornare alla fine di ogni sessione.

## >>> 2026-12-07 notte (Ancarlo): liste, for e run nel GKS <<<

- Liste (`GIM_VALUE_LIST`, `[..]`, `$l[i]`, `len`, `push`, `$l...`), `for`, `run`; `$args` di gimshell ora è una lista.
- `gkmake` ok (build 126), `test/gim_gks_test.cc` verde, memoria ferma su 500 giri. Documentazione Doxygen non rigenerata. Non committato.
- Poi anche `elif`, `exec`/`capture()` con la classe nuova `gim_process_obj` (parte Linux mai compilata). Test verde; provato `gimshell` con `gkmake` e `git`.
- Rimandato: `case`/`when`.
- `gimshell`, solo negli script: `progress <totale> programma...` (riga che si riscrive) e `count programma...`. Usati da `scripts/sync.gks`. Non ancora nella documentazione Doxygen.
- Prossimo: file, cartelle e identity (`SYNC/GKS_PROGETTO.md`).
- Discusso e scritto in `SYNC/SYNC_PROGETTO.md`: `gim_sync` (lettore, worker, collettore). Nessun codice.

## >>> 2026-12-07 sera (Ancarlo): GKL, discussione <<<

- Solo documenti, nessun codice di Gim: sezioni 13 e 14 di `SYNC/GKL_PROGETTO.md` (hardware ricavato dal codice, eseguibile unico, catalogo chip) ed esempio `SYNC/esempi_gkl/attuatore_derivato.gkl`. Tutto "in discussione".
- Due difetti nuovi in fondo a `SYNC/TODO_GIM.md`: segfault di `gimshell` con script GDBS inesistente; limite di 19 parole per riga GDBS.
- Il catalogo 4620 e la correzione dei pin sono in PGX (`PGX\SYNC\HANDOFF.md`). Nessun commit.

## >>> 2026-12-07 (Ancarlo): segnali, GKS ed espressioni <<<

- `gkmake -g TARGET` vale anche per i progetti CMake (`cmake --build ... --target`). Provati `-g gkdp` (ok) e un target inesistente (esce con 1). In GimUI il target `gim` non c'è ancora: va aggiunto nel suo CMake.
- `gkmake -d`: i warning di Doxygen ora contano (codice 6, prima 0 e gkmakeUI scriveva "nessun warning"). Build 119 ok; **da provare** con una generazione vera (la fa l'utente). Aperti: circa 98 warning di Doxygen da guardare.
- Documentazione: la versione nelle pagine ora è `GIM_VERSION` di `gim_version.h` (variabile `GIM_DOC_VERSION` impostata da `make_doc_modern.bat` / `make_doc.sh`; con `doxygen` lanciato a mano resta vuota). Grafici `\dot` con sfondo trasparente. Tolta la riga "Impossibile trovare il file specificato." (copia di `*.gif` inesistenti). Anche `CMakeLists.txt` ora legge `GIM_VERSION` (3.0.1; Gim build 123 e GimUI 71 ok). `configure.ac` (build Linux) dice ancora 2.8-8. Grafici: il bianco era l'`iframe`, risolto in `gim_modern.css`.
- Committati e pushati: `gim_signal_obj` (`e5d980c`), commenti a fine riga nel parser (`da93281`).
- **Non committato:** `gim_expr_obj` (`gim_expr`), `gim_gks_obj` (`gim_gks`, GKript Script), `gimshell script.gks [argomenti]`, `test/gim_gks_test.cc`, `SYNC/GKS_PROGETTO.md`, `SYNC/GKL_PROGETTO.md`.
- Classi di Gim estese per GKS: `gim_string_obj::set_vformat/parse_int/parse_float`, `gim_list_obj::clear()` (lista vuota distrutta: MESSAGE, non più WARNING).
- Verificato: `gkmake` ok (build 106); verdi `gim_gks_test`, `gim_string_test` (115), `gim_list_test`, `gim_signal_test`.
- `gimshell script.gks` provato: ok. Pagine di documentazione scritte in `gim_expr.h`, `gim_gks.h`, `gim_string.h`, `gim_list.h`; la generazione (`gkmake -d`) la fa l'utente. Non provati da nessun test gli esempi con `function()` e `variables()`.
- Pagine `gimdoc_expr` e `gimdoc_gks` riscritte per esteso (2026-12-07): grafici Graphviz (`\dot`), tabelle, esempi. Ogni esempio è verificato in `test/gim_gks_test.cc` (verde). Agganciate all'indice nella voce nuova "Scripting" (`gim_doxygen.h`, pagina `gimdoc_scripting`) e alla pagina di gimshell. Documentazione da generare e guardare (la genera l'utente).
- Nei blocchi `/*! \page */` non usare commenti C: chiudono il blocco e la build si rompe.
- GimUI ricompilato con la libreria nuova (`gkmake` ok). gkmakeUI svuota l'output a ogni comando: chiave `[output] clear_on_command` (default YES) in `~/.gim/GkmakeUI/gkmakeui.conf` (spostato da `gKmake`, copiato al primo avvio; il vecchio è cancellato). Aggiunte sotto l'output le targhette con il conteggio di errori e warning dell'ultimo comando. Targhette non ancora provate a video. Il `fog` nel GKS è rimandato.
- `include/gim_version.h` portato dall'utente a 3.0-1 / Milestone 3.5; `CMakeLists.txt` dice ancora 2.9.2 (da decidere).
- Il controllo dei permessi di Claude Code (auto mode) ha bloccato più volte i comandi: build e test lanciati a mano dall'utente.

## >>> 2026-12-06 sera (Ancarlo): memory page <<<

- `gim_memory_page_obj` implementato (`include/gim_memory.h`, `src/gim_memory.cc`), classe generica; `gim_memory` non la usa ancora.
- Chiavi nuove in `[memory]`: `page_size_kb` (default 1024) e `page_small_max` (default 1024), aggiunte da `gim_environment.cc` anche ai `gim.conf` esistenti. Provato: cambiandole cambia la page, senza chiavi valgono i default.
- `test/gim_memory_page_test.cc` verde; `test/gim_memory_bench.cc` (64 B, alloca+libera: page 38 ns, malloc 31, gim_memory 475). Il nodo `_gim_gkp_flist` è di 1472 B: per metterlo in page serve `page_small_max` 2048.
- Dopo le modifiche: `gkmake` ok, test standalone di libreria e `run_db_records.ps1` verdi. Non rilanciati: assistant, gru, tokenizer, `gim_assistant_e2e.ps1`, giro gkfp.
- Dimenticanze: `report_live()`/`report_leaks()` nella page; `gim_memory` e page registrano file e riga di ogni `Alloc` (`gim_where`, `__builtin_FILE/LINE`), scritti nel resoconto quando non c'è un codice chiamante. Cambia la firma delle `Alloc`: chi linka libgim (GimUI, PicGim PC) va ricompilato, non ancora provato.
- gkmakeUI (GimUI): le righe con `!`, `warning:` ed `error:` sono evidenziate nel log (`GimUILog` colora per tipo). GimUI ricompilato con la libreria nuova; non provato a video.
- Ancarlo: cache di `build_e` rigenerata (copiava i tool in `build-mingw`, ora in `.gimin`; tipo di build da vuoto a `Release`). `gkmake -q` senza problemi.
- GimUI: tasto Clear nell'intestazione di Output; splash di gkmakeUI centrato (solo Windows) e con dissolvenza di 700 ms (`gimui_splash_present`/`gimui_splash_fade_out` in `gimui_style`). Verificato a video su Ancarlo. GimUI non è sotto git.
- Discusso, non ancora scritto: chiave `[memory] use_page` (default OFF) per far usare la page a `gim_memory`, con `Check`/`Lock`/`Unlock`/`Relloc`/`Duplicate` che la seguono.
- Prossimi passi: voci `gim_memory_page_obj` in `SYNC/TODO_GIM.md`. Nessun commit.

## >>> 2026-12-06 (Ancarlo, modalità full): test standalone, getopt, gim_file, gkfp threaded <<<

**Stato:** tutto il lavoro di oggi è NELLE MODIFICHE NON COMMITTATE del branch `windows-port`. Niente commit né push (solo su richiesta esplicita).

**Build:** `gkmake` esce con 0 (ultima build dopo le modifiche a `gim_file`, `gim_getopt` e `gim_alloc_count`). `gkmake -d` esce con 0 ma dà 102 warning di Doxygen, non 76. Il tema è RIMANDATO: la documentazione verrà rifatta in profondità, e i warning si sistemano con quel lavoro.

**Correzioni nella libreria (con test):**
- `gim_getopt` (`src/gim_getopt.cc`, `include/gim_getopt.h`):
  - `scanopt()` azzera `optind` all'inizio: prima un secondo oggetto (o una seconda chiamata) non trovava più opzioni.
  - Senza `:` iniziale, un valore mancante dà `__GIM_OPT_NOT_OK` (prima `status` restava non inizializzato).
  - Ogni `scanopt()` svuota prima le liste (decisione dell'utente: le liste descrivono solo l'ultima chiamata). Il metodo privato `clear_lists()` libera anche gli argomenti copiati con `strdup`, che prima non venivano mai liberati; il distruttore libera anche i due oggetti lista.
- `gim_file` (`src/gim_file.cc`):
  - Il manager rifiuta `flush()` e `close()` con handler NULL (prima andava in segfault).
  - `gim_file_obj::close()`: azzera `handler` e `f_buffer`; una seconda chiusura esce con WARNING (prima leggeva memoria liberata).
  - Dopo la chiusura, `name()`, `size()` (entrambe le forme), `type()`, `load()`, `load_gch()`, `flush()`, `put()`, `unload()`, `fp()`, `fd()`, `fm()`, `buffer()` danno risposta vuota (NULL, 0, -1 o `__GIM_NOT_OK`) con WARNING, senza dereferenziare il puntatore. `check()` e `get_handler()` non dereferenziano e sono invariati.
- `gim_alloc_count` (`test/gim_alloc_count.cc`): NON intercetta più `operator new`/`delete`. libstdc++ chiama `malloc`/`free` internamente, e il wrap contava ogni `new` due volte. Ora intercetta solo `malloc`, `calloc`, `realloc`, `free`, `strdup`. Verificato: `new`/`delete` a coppie dà 0, `new` senza `delete` dà +1000.
  - Di conseguenza i quattro `--wrap` di `new`/`delete` sono stati tolti dalle righe di compilazione di `gim_prsr_get_test`, `gim_prsr_read_test`, `gim_prsr_write_test` e `gim_db_printable_test`. Tutti e quattro ALL OK con il helper corretto.

**Test (compilati con `g++` come da commento in fondo a ogni file, linkati a `build_e\libgim.a`, log in `build_e\tests\`):**
- Verdi, con i numeri: `gim_string_test` 115 ok; `gim_time_test` 18 ok; `gim_checksum_test` 14 ok; `gim_list_test`, `gim_kvalue_delsection_test`, `gim_error_fallback_test`, `gim_lexical_case_test`, `gim_queue_test`, `gim_directory_remove_test`, `gim_db_deferred_test`, `gim_db_gdbs_buffer_test` (8), `gim_db_script_types_test`, `gim_assistant_test`, `gim_gkdp_buffer_test`, `gim_prsr_get/read/write/long_test`, `gim_db_printable_test` (ora compila e passa); `gim_gru_test` su `Pool\gru_1000\epoch_3.gkgr` (argmax 1, 6,6619; file con un byte cambiato rifiutato); `gim_assistant_bpe_test` su `Pool\gru_v3\v3a\vocab_8000.txt` ALL OK; `gim_assistant_tr_test` su `Pool\gru_v3\t1\epoch_12.gktr` (differenza massima 5,34·10⁻⁵, non 3·10⁻⁵ come nel checklist); `gim_assistant_reply_test` su `v3a\epoch_12.gkgr` (due run identiche).
- Nuovi o estesi, verdi: `gim_getopt_test` (`test/gim_getopt_test.cc`, nuovo, 38 controlli: valido, valore mancante, sconosciuta, con e senza `:`, `search()`, due `scanopt()`, nessuna perdita su 2000 giri). `gim_file_load_test` (39 controlli: aggiunti `type()`, unload+load, close doppio, accessori dopo chiusura, flush con buffer e handler NULL). `gim_gkdp_attach_test` 25 ok (lanciato dalla sua cartella). `gim_tokenizer` (vedi sotto).
- Script: `test\db_records\run_db_records.ps1` ALL OK; `test\gim_assistant_e2e.ps1` ALL OK (il numero dei 17 controlli non è stato contato).
- Confronti con Python:
  - GRU: i primi 5 logit e l'argmax su `epoch_3.npz`, sequenza `2 37 512 9 1`, coincidono con `gru_lm.step()` a 4 decimali.
  - Tokenizer: il driver C++ e `estrai_parole()` di `scripts/train_gru.py` danno lo stesso output su tutti i 13 `SYNC/*.md` (27.861 parole, 1.737 righe); la sola differenza è il ritorno a capo (`\r\n` di Windows). Il conteggio non torna con il documento che parla di 21.076 parole e 138 KB: oggi i file pesano 185 KB.
- gkfp con `[thread] gim_gkfp` YES e NO, pacchetti cifrati (password): il log dà "thread permitted" e "thread disabled". Estratti: 16 file, hash SHA-256 uguali all'originale in entrambi i casi. Dati: i 13 `SYNC/*.md`, un file casuale da 5 MB, un file piccolo in una sottocartella, un file vuoto. Il pacchetto senza password non usa i worker, quindi non prova il ramo parallelo. Chiave impostata con l'API di Gim (programma di servizio nella scratchpad, non nel repo) e rimessa a YES a fine prova. Limite: non c'era un checksum del build precedente, quindi il confronto è con l'originale.
- Verifica dei warning Doxygen: i due su `gim_gkp_cryptography.h` (righe 62 e 93) NON vengono dalle modifiche di oggi. Il file non risulta modificato rispetto a HEAD (commit `53c9930`). La differenza 102 contro 76 non è spiegata da questo file. RIMANDATO con la documentazione (vedi sezione 7).

**Config di questo PC:** `C:\Users\asynt\.gim\Gkfp\gim.conf` ora ha la sezione `[thread]`, con `gim_gkfp = YES` (il default). Il file è di questo PC, non va nel repo.

**Placeholder:** nei commenti di compilazione di `gim_file_load_test.cc` e `gim_lexical_case_test.cc` `build-<host>` è diventato `build_e` (la cartella di build di Ancarlo).

**Cose ancora aperte:** le voci di `gim_file` e i commenti `build-proxima` in 9 test (sezione 4); la documentazione Doxygen, rimandata (sezione 7).

## >>> 2026-12-05: Fase 1 della roadmap (WePIC_presentazione_v3.pptx) <<<

- **Test di tempo e checksum eseguiti su Ancarlo** (compilati con `g++ -I build_e/stage`, linkati a `build_e/libgim.a`): `gim_time_test` 18 ok, 0 falliti; `gim_checksum_test` 14 ok, 0 falliti. Nel log ci sono messaggi CRITICAL: sono attesi, il test apre di proposito un file inesistente.
- **Non ancora fatto (Fase 1):** commit di Gim (solo su richiesta esplicita); Builder GTK uguale all'HTML (`GimUI\proto_chip.html` contro la versione GTK).

## >>> 2026-12-01 sera: voci nuove dalla sessione coordinatore (radice GitHub Asy) <<<

- **Nessun codice di Gim è stato scritto in questa parte della sessione.** Sono state aggiunte voci a `SYNC\TODO_GIM.md` (in fondo): classe USB (`gim_usb_obj`, con prova dell'ICD dell'utente), passo `program` di gkmake con `ipecmd`, modalità watch (`gkmake -w`, con notifiche del sistema e ritardo anti-rimbalzo), integrazione con VS Code (`tasks.json`, poi estensione). Tutto da fare su Proxima, con compilatore e ICD collegato.
- **Regola per la programmazione del chip:** ogni scrittura sul PIC richiede conferma esplicita, mai in automatico dalla build.
- **Divisione dei compiti:** gkmake costruisce e lancia strumenti esterni. Le cose complesse (USB, dialogo con il programmatore) stanno in Gim o in GimUI.
- **PGX (PicGIMX)** ha due moduli nuovi, scritti e non compilati: `pgx_reset_manager` e `pgx_wdt` (stato in `PGX\SYNC\STATO_RESET_MANAGER.md` e `STATO_WDT.md`). Un'eventuale EEPROM esterna per il contatore dei reset e per le impostazioni passerebbe da un driver separato, non ancora scritto.
- **Il Builder grafico** (prototipo `GimUI\proto_chip.html`) dovrà scrivere `pgx_config.h` nel formato descritto in `PGX\PicGIMX_Sources\PicGIMX\include\pgx_config.h`.

## >>> SEGNALIBRO 2026-12-01: cifratura, gim_time, gim_checksum, tutto da provare <<<

- **Lista completa da provare:** `SYNC\DA_TESTARE.md`. Niente di quello che segue è compilato né eseguito (PC senza compilatore; la chiavetta `E:` blocca doxygen e gkmake: su Proxima o Ancarlo).
- **Non committato** (sessione del 2026-12-01): `gim_time` (`get_usec_buf`, `process_buf`, `date_buf`, `process_sec`/`process_msec` corretti, `date()` con `localtime_r`/`localtime_s`); `gim_checksum` (`md5_buf` ... `sha512_file_buf`, `chsum`/`chsum8` tolte: nessun chiamante); `gim_gkfp_file_data.cc` (5 chiamate `md5_buf`, con buffer per chiamata); pagine di documentazione di `gim_getopt`, `gim_time`, `gim_checksum`, `gim_gkp_cryptography` (commenti); banner GPL v3 su circa 130 file e blocco `\file` sui `.cc` di `src`; template di `gkmake/gkm_header.cc`.
- **DA CONTROLLARE PER PRIMO:** `test\gim_time_test.cc` e `test\gim_checksum_test.cc`. Il segnalibro del 2026-11-29 cita test con questi nomi (time 18 controlli, checksum 14, verdi). Nel 2026-12-01 li ho scritti con lo strumento di scrittura, che non ha segnalato sovrascrittura, ma non posso verificare su questo PC (git non c'è). Su Ancarlo: `git status` e `git show HEAD:test/gim_time_test.cc`. Se la versione committata è diversa, ripristinare quella e mettere le nuove con altro nome.
- **Regole da sistemare:** `gim_time.cc` e `gim_checksum.cc` usano `memcpy` e `strftime` senza un commento che ne motivi l'uso (regola 3 di `Gim\CLAUDE.md`). I build di doxygen li ho lanciati direttamente con `make_doc_modern.bat`, non con `gkmake -d`.
- **Cifratura:** `SYNC\CRITTOGRAFIA_PIANO.md` contiene le decisioni del 2026-11-27 (ChaCha20-Poly1305, PBKDF2, modo A/B, firma Ed25519 senza chiave allegata). `SYNC\FORMATO_FILE.md` è ancora la versione precedente: da allineare prima del passo 0.

## >>> SEGNALIBRO 2026-11-30 (sera tardi): dataset, licenze, corpus DC <<<

- **PIANO DB COMPRESSI (da fare, nessun codice ancora):** `SYNC\PIANO_DB_COMPRESSIONE.md`. Decisioni: compressore bzip2 portato in Gim (licenza compatibile GPL v3; il codice LZH in `pool\` NON si usa: uso solo non commerciale); DB in chiaro nella cartella d'ambiente `~\.gim\<applicazione>\<DB>\` (radice configurabile con la chiave `home` di `gim.conf`); compressione alla chiusura con file `.tmp` e rinomina; crash e conflitto tra PC: il piano prevede rifiuto senza sovrascrivere. Primo passo: portare bzip2 con test di roundtrip.

- **Corpus pulito (invariato):** `Pool\corpus_v3\corpus_v3.jsonl`, 37.652 dialoghi. Il modello di riferimento resta v3a/t1.
- **Corpus sperimentale separato:** `scripts\corpus_dc.py` → `Pool\corpus_dc\corpus_dc.jsonl`, 77.652 dialoghi = 37.652 del v3 + 40.000 da due-chiacchiere (1.000 per argomento, 40 argomenti). Ordine: due-chiacchiere in testa, poi il v3 senza gli ultimi 500, poi gli ultimi 500: la validazione è identica al v3. Rapporto: `Pool\corpus_dc\rapporto.txt`. Vocabolario NON rifatto: si usa `Pool\corpus_v3\spm_it_8000.model`, così l'unica differenza è il dato. Da fare: aggiungere a `train_v3.py` l'opzione per scegliere il corpus (oggi il percorso è fisso al v3).
- **Dataset `DeepMount00/due-chiacchiere`** scaricato in `Pool\due-chiacchiere\` (79 file jsonl, 4,48 GB, 395.000 record, 40 argomenti). **Licenza NON dichiarata** (né nei metadati né nel README; accesso gated). Uso ammesso solo per test interni, nulla in uscita. Da chiedere all'autore: licenza esplicita. In attesa.
- **Dubbio da verificare:** alcune etichette di argomento non corrispondono al contenuto (es. un dialogo "Diritto" parla di restauro di affreschi).
- **Vocabolario:** resta 8.000. Passare a 16.000 da valutare con più dati, misurando in bit per carattere (la perdita per token non è confrontabile tra vocabolari diversi).
- **Licenze verificate via API pubblica Hugging Face** (`huggingface.co/api/datasets/<id>`, 2026-11-30):
  - `cohere` aya_collection_language_split: apache-2.0 (raccolta di fonti: va letta la scheda per il pezzo italiano).
  - `HuggingFaceH4/ultrachat_200k`: mit (in inglese; gli output possono avere termini del fornitore del modello).
  - `cosimoiaia/Loquace-102k`: cc-by-nc-2.0 (non commerciale: escluso se si vuole distribuire).
  - `ReDiX/QA-ita-200k`: tag generico `cc`, da leggere sulla scheda. Domande su contesto, non conversazioni.
  - `crux82/squad_it`: `unknown`. Domande su contesto, non conversazioni.
  - `DeepMount00/CulturaViva-ITA`: nessuna licenza nei metadati; gated automatico.
  - `giux78/100k-sft-ready-ultrafeedback-ita`: nessuna licenza nei metadati.
- **Download HF:** `hf` (huggingface_hub 2.5.0) in `C:\Users\Danilo\venv_gru\Scripts\hf.exe`; login fatto sul PC (token non in nessun file del progetto). Per i dataset gated: accettare le condizioni dalla pagina web prima del download.

## >>> SESSIONE PROXIMA 2026-11-30: modello v3 (BPE, PyTorch GPU) in gim_assistant <<<

- **Hardware e ambiente:** Proxima, RTX 5070 (12 GB). Ambiente Python 3.11 fuori dalla chiavetta: `C:\Users\Danilo\venv_gru` (torch 2.11+cu128, numpy, sentencepiece). Per torch serve `VCRUNTIME` dal Python 3.11 nel PATH della sessione (`C:\Users\Danilo\AppData\Local\Python\pythoncore-3.11-64`) e i pacchetti `nvidia-*` (installati).
- **Corpus v3** (`scripts/corpus_v3.py`, `Pool\corpus_v3\`): 37.652 dialoghi italiani puliti e bilanciati (conversazione e generale 25,6%, lingua e stem 12,8% ciascuno, poi vita, società, creatività). Ultimo ottimo rapporto in `Pool\corpus_v3\rapporto.txt`. Pippa (inglese) esclusa.
- **Vocabolario a sotto-parole** (`scripts/vocab_v3.py`, SentencePiece BPE 8000, byte fallback): `Pool\corpus_v3\spm_it_8000.model`. Le ultime 500 conversazioni sono il set di controllo (fuori dal vocabolario).
- **Addestramento** (`scripts/train_v3.py`, GRU con le equazioni di `FORMATO_PESI_GRU.md`, D=192, H=512, 6,7 M parametri): run `v3a`, 12 epoche, batch 256, circa 2 min per epoca. Perdita sul controllo 4,84 (ep. 1) → 3,54 (ep. 11, minimo). Checkpoint `Pool\gru_v3\v3a\epoch_1..12.pt` (80 MB l'uno). Log in `Pool\gru_v3\v3a\log.txt`. Perdite NON confrontabili con il vecchio modello (vocabolario diverso).
- **Esportazione** (`scripts/export_v3.py`): `Pool\gru_v3\v3a\epoch_12.gkgr` (27 MB, rilettura verificata) e `vocab_8000.txt` (id TAB score TAB pezzo).
- **C++** (`gim_assistant/bpe.h`): codificatore BPE che dà gli stessi id di SentencePiece. `test/gim_assistant_bpe_test.cc` con 133 casi (vettori in `test/gim_assistant_bpe_vectors.txt`): ALL OK. `gim_assistant/reply_model.h` ora usa i pezzi (il vecchio vocabolario a parole è sparito); `main.cc`: header standard prima di quelli di Gim (macro `min`).
- **Test end-to-end** `test/gim_assistant_reply_test.cc` (g++, senza gkmake): carica il .gkgr e il vocabolario, legge un messaggio, genera una risposta: ALL OK, riproducibile con lo stesso seme. La risposta è in italiano ma continua il testo, non risponde alle domande (è un modello linguistico, non un assistente).
- **TRANSFORMER affiancato al GRU (2026-11-30, su richiesta: "affiancalo, teniamo il GRU")**:
  - Python: `scripts/train_tr.py` (decoder causale, D=256, 6 livelli, 4 teste, FF=1024, maxlen 256, 8,9 M parametri; stessi dati e stessa maschera "solo risposte" di `train_v3.py`). Run `t1`: 12 epoche da zero in ~1 min l'una. Perdita sulle risposte del controllo: 6,33 (ep. 1) → **3,88** (ep. 12), ancora in discesa ma piatta. Il GRU, sullo stesso controllo e misura, era 3,57: **il Transformer piccolo non batte ancora il GRU** a questa taglia.
  - Esportazione: `scripts/export_tr.py <run dir> <epoca>` → `epoch_N.gktr` (formato in testa allo script, letto e verificato) e `epoch_N_ref.txt` (riferimento per il test). Il vocabolario NON viene scritto da questo script: usare `Pool\gru_v3\v3a\vocab_8000.txt` (stesso modello SentencePiece).
  - C++: `gim_assistant/lm.h` (interfaccia comune `lm_base`), `gim_assistant/lm.cc` (`lm_create_for`: GKGR → GRU, GKTR → Transformer, dal file), `gim_assistant/transformer_model.h/.cc` (cache delle chiavi e dei valori, un token per passo; finestra scorrevole oltre 256 token: si tengono i 128 più recenti e si ricostruisce la cache; NON verificata da test). `gru_model` ora deriva da `lm_base`; `reply_model` usa `lm_base *`. `CMakeLists.txt`: `gim_assistant` con i due file nuovi.
  - Test: `test/gim_assistant_tr_test.cc` (g++, standalone): il C++ dà i punteggi di Python con differenza massima 3·10⁻⁵ (ALL OK).
  - Build con gkmake (ora funzionante): ok, `gim_assistant` nuovo. Il GRU riproduce la risposta di prima.
  - Uso: `gim_assistant --model ...\epoch_12.gktr --vocab ...\v3a\vocab_8000.txt "domanda"` (la configurazione salvata resta sul GRU finché non si cambia con `--save-config`).
- **Campionamento (2026-11-30):** 3 temperature × 2 top-k × 5 domande su v3a: differenze trascurabili nelle ripetizioni (0–7%). Non risolve il problema.
- **Fine-tuning sulle sole risposte, run `v4a`** (`train_v3.py --answers-only --init ...epoch_12.pt --lr 1e-3`, 6 epoche): perdita sulle risposte del controllo 3,568 (partenza) → 3,532 (epoca 1, il minimo) → 3,549 (epoca 6). Sull'addestramento scende a 2,88: comincia il sovra-adattamento. Il guadagno è ~1%. Risposte ancora non pertinenti. Il formato da solo non basta: il limite è la capacità del modello (6,7 M parametri, GRU) e i dati.
- **Prossimo passo da decidere:** più capacità (modello più largo, più dati dal dataset v2) oppure un Transformer piccolo (il lettore C++ va riscritto).
- **Build MANUALE di gim_assistant (2026-11-30, autorizzata dall'utente per questa volta, NON gkmake):** libreria compilata da tutti i 53 sorgenti di `CMakeLists.txt` con i flag di `build.ninja` (`-O3 -DNDEBUG -std=gnu++14 -w`), archivio e `gim_assistant.exe` in `%TEMP%\...\scratchpad\manual_build\` e `assist_build\` (cartella di prova, fuori dal progetto). Nessun file di `build-proxima` o di `.gim\bin` toccato. Provato: le risposte coincidono con il test standalone.
- **DA FARE (richiede gkmake funzionante su Proxima):** 1) installare il gkmake corretto (`build-proxima\gkmake_new.exe`, vedi sezione 3d più sotto); 2) `gkmake` per compilare `gim_assistant` con il nuovo `reply_model.h`; 3) provare `gim_assistant --model ...epoch_12.gkgr --vocab ...vocab_8000.txt "ciao"`. Con il `--max-words` (ora conta i pezzi) da rivedere.
- Non committato.

## >>> RIPRENDERE DA QUI (segnalibro 2026-11-30, sera, Ancarlo) <<<

- **COMMIT `bd12adf`** (2026-11-30, branch windows-port, su richiesta): contiene tutto il lavoro di oggi (assistente, GRU, DB differito, gim_string, gim_directory, gim_file, gim_error, test). Pushato su origin/windows-port (634eef6..bd12adf, 2026-11-30, su richiesta).
- **Restano non committati di proposito**: `build_e/` (build), file di prova (`(null)asynt.gkk`, `doc.gkp`, `full2.txt`, `test/pdf/`, `test/testpdf*.gkp`, `test/random_2gb_mt.bin` da 2 GB), `.gkmake_conf` e `include/gim_gkmake.h` (contatori di gkmake), `.claude/CLAUDE.md`, `SYNC/COMM_CONTRACT.md`, `SYNC/SYNC_LOG.md`, `SYNC/check_sync.ps1` (non modificati da questa sessione: da decidere da chi li usa).
- Le sezioni più sotto che dicono "NON committato" sono superate: vale il commit `bd12adf`.

- **In corso in background**: addestramento GRU, `scripts\train_gru.py --n 1000 --epochs 3`. Log: `Pool\gru_1000\log.txt`, errori: `Pool\gru_1000\err.txt`. Pesi: `Pool\gru_1000\epoch_1.npz` (ed epoch_2, epoch_3 a fine corsa). Riavviato il 2026-11-30 sera con PowerShell `Start-Process` (pid 16024): la prima corsa, lanciata dalla shell, era morta a 500/950 conversazioni, senza salvare nulla. Se il processo non c'è più, controllare `err.txt` e il log: l'ultima riga indica dove si è fermato.
- **Formato dei pesi FATTO** (2026-11-30, 13:06): `scripts\export_gru.py` scrive `Pool\gru_1000\epoch_3.gkgr` (5,7 MB, magic GKGR, V=7000 D=64 H=128, SHA-256 in coda) e lo rilegge: identico all'npz. Specifica: `SYNC\FORMATO_PESI_GRU.md`. Il lettore C++ non c'è ancora.
- **Da fare in tempi morti**: più epoche e più conversazioni (il campione completo pulito conta 20.852 conversazioni).
- **Addestramento FINITO** (13:01): perdita sulle 50 conversazioni di controllo 8,85 (caso) → 5,69 (epoca 1) → 5,35 (epoca 2) → **5,16** (epoca 3). Ancora in calo, ma sempre più lento; perdita di addestramento 5,05, quindi nessun sovra-adattamento. Pesi finali: `Pool\gru_1000\epoch_3.npz`. Prossimo: decidere se proseguire (più epoche, più conversazioni) o passare al formato dei pesi per il C++.
- **Fatto oggi**: fase 0 (DB differito), fase 1 (tokenizzatore C++ = Python), fase 2 (`gim_assistant`, scheletro con eco), fase 3 (contesto 2000 byte in `assistente.conf`), fase 4 parziale (GRU in numpy, `scripts\gru_lm.py`, self test OK; addestramento avviato).
- **Dati**: `Pool\italian_pulito_3000.jsonl` (campione pulito), `Pool\vocab_7000.txt`. Il file completo `Pool\italian_conversations_xxl.jsonl` è intatto.
- **Decisioni**: addestramento in Python (offline), risposta in C++ (`gim_assistant`). Contesto in memoria (non dal DB). Limite in byte, da convertire in token quando c'è il modello.
- **Prossimi passi**: 1) quando l'addestramento finisce, guardare la perdita sulle 50 conversazioni di controllo; 2) definire il formato dei pesi (file `.npz` ora, da convertire in un formato leggibile dal C++); 3) il C++ che carica i pesi e calcola la risposta, dentro `gim_assistant`.
- **Non committato** nulla di questa sessione.

Stato al 2026-12-06.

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

## 3v. Database da script GDBS in memoria (2026-12-04)

- Nuovo `gim_db_obj::init_from_gdbs_buffer(buffer, size)`: come `init_from_gdbs()` ma lo script viene letto da un buffer (per esempio un file dentro un GKDP, con `take()`). Il buffer non deve finire con zero e il chiamante lo tiene vivo per tutta la chiamata. Implementazione: `gdbs_mem` nel lettore (`gdbs_getline`, `gdbs_open`, `gdbs_close`), stessa esecuzione del ramo file.
- Test: `test/gim_db_gdbs_buffer_test.cc` (8 controlli, ALL OK): stesso script da GKDP e da file → stesso export; buffer con record errato → ERROR; ultima riga senza a capo → eseguita; buffer NULL → ERROR.
- Regressione: `gim_db_script_types_test`, `gim_db_deferred_test`, `run_db_records.ps1`: ALL OK.
- NON compila: `test/gim_db_printable_test.cc` (cerca `alloc_live`, che non esiste in libgim). Già così prima di questa modifica.
- NON committato.

## 3u. GKDP: aggiornare un file, attaccare e staccare il pacchetto dall'eseguibile (2026-12-04)

- Nuovi metodi di `gim_gkdp_obj` (`include/gim.h`, `src/gim.cc`), documentati nella pagina della classe e nei singoli metodi:
  - `update(file, nome, dati, size)`: sostituisce un elemento, o lo aggiunge se manca. Ricostruisce il pacchetto in `file.tmp` e poi lo sposta sull'originale (in caso di errore l'originale resta). Pacchetto cifrato: `set_password()` prima.
  - `attach(exe, gkdp)` (statico): accoda il pacchetto all'eseguibile + coda di 24 byte (`GKDPTAIL`, dimensione 64 bit, versione). Rifiuta un exe che ha già un pacchetto e un file che non è GKDP. WARNING nel log e nella documentazione: la firma digitale dell'eseguibile si perde.
  - `detach(exe, gkdp_out)` (statico): ridà all'exe i suoi byte (via `exe.tmp` + move), e se `gkdp_out` non è NULL salva il pacchetto.
  - `open_attached(exe)`: apre in sola lettura il pacchetto attaccato (copia in memoria liberata da `close()`).
  - Per modificare un pacchetto attaccato: detach → update → attach (scelta dell'utente: niente "update_attached"). Un programma non può modificare il proprio exe mentre gira (Windows lo blocca).
- `gim_file_manager_obj::move(from, to)`: nuovo, rinomina un file (sostituisce la destinazione). Usa `rename()` della libreria C, motivato nel codice.
- Difetti trovati e CORRETTI:
  - `add(nome, dati, size)` non aggiornava `header.members`: un pacchetto fatto con `set_manual()`/`add()` veniva scritto con 0 elementi e non si rileggeva nulla.
  - `flush()` (manager e `gim_file_obj`) rifiutava i file aperti in `__GIM_APPEND`.
  - `open_fd` in `__GIM_APPEND` apriva senza `O_WRONLY` (quindi in sola lettura): ogni scrittura falliva.
  - `take()` senza pacchetto aperto andava in crash (`startlist` NULL).
- Test: `test/gim_gkdp_attach_test.cc` (25 controlli: update in chiaro e cifrato, aggiunta di un elemento, attach/open_attached/detach con exe identico byte per byte, rifiuti, detach→update→attach). Provato anche su un eseguibile VERO: dopo l'attacco parte e legge il proprio pacchetto. Regressione: `gim_gkdp_buffer_test`, `gim_file_load_test`, test del DB, `run_db_records.ps1`, `gim_assistant_e2e.ps1`: tutti ALL OK.
- Nota: `set_manual()` e `add()` sono PRIVATI in `gim_gkdp_obj`. La specifica di PGX (`SPEC_PGIM_CONFIG.md`) li usa come pubblici: oggi non compila. `update()` copre l'uso "aggiungere un file a un pacchetto".
- NON committato.

## 3t. Script GDBS senza UNPIN TABLE: errore chiaro e caricamento più veloce (2026-12-03)

- Segnalazione (sessione PGX): caricando `PGX Builder\Gtk\pgx_chip.gdbs` si avevano 37 avvisi "Key already exists" e `select` in timeout. CAUSA: lo script non ha nessun `UNPIN TABLE` (il vecchio `pgx_builder.gdbs` ne ha uno per tabella). `PIN TABLE` su una tabella già agganciata dava solo un WARNING: i campi delle tabelle 2-4 finivano nella struttura della prima (27 campi) e tutti gli `INSERT` venivano scartati: 0 record caricati. Con `UNPIN` dopo ogni tabella: 4 tabelle, 1719 record (11+201+393+1114), 0 avvisi.
- `src/gim_db.cc`: `PIN TABLE` con una tabella già agganciata ora è CRITICAL e FERMA lo script (`return __GIM_ERROR`) con il messaggio "line N: PIN TABLE [x] but the table [y] is still pinned: UNPIN TABLE is missing"; un `INSERT` con una tabella agganciata è un errore (`result = __GIM_ERROR`), non più un avviso.
- `init_from_gdbs` esegue lo script in modalità differita e l'`INSERT` usa `save_table`: una scrittura alla fine, non per record. 1719 record: da 9,0 s a 3,8 s. Resta lento (3,8 s): il costo restante è la ricerca lineare di `gim_prsr_obj::AddKey`/`AddSection` (vedi misura della fase 0).
- Test: `test/gim_db_script_types_test.cc`, sezioni 3 (due tabelle con UNPIN: campi e record per tabella) e 4 (senza UNPIN: lo script fallisce e la prima tabella conserva il suo campo). 11 controlli, ALL OK; `run_db_records.ps1`, `gim_db_printable_test`, `gim_db_deferred_test` ALL OK.
- FATTO in PGX (sessione PGX, 2026-12-03): `estrai_dfp.py` scrive `UNPIN TABLE;` dopo ogni tabella (un primo tentativo scriveva `UNPIN <tabella>;`, che è un errore di sintassi: la forma è solo `UNPIN TABLE;`). `pgx_chip` ricaricato pulito in `~\.gim\GimShell`: 11 + 201 + 393 + 1114 record, nessun avviso. Non committato in PGX.
- Nota: il `libgim.a` in `build-mingw` è vecchio (11-26) e non è usato; il `gimshell` nel PATH è la copia della build in `build_e`.
- Non indagato: il timeout del `select` della sessione PGX (il database era sbagliato). Il `select` è comunque una scansione lineare che rilegge ogni chiave come testo (già nel TODO): da misurare su 1114 record con il database giusto.
- NON committato.

## 3s. INSERT di script: FLOAT e BOOL (2026-12-03)

- `src/gim_db.cc`: l'`INSERT` dello script ora controlla e scrive i valori con `db_script_value` → `db_normalise`, la stessa regola di `insert_record`. FLOAT non si perde più (il caso era vuoto). BOOL scrive YES/NO (prima TRUE/FALSE, e non inizializzato per un testo diverso); `true`/`false` sono accettati. Un valore non valido rifiuta il record e fa fallire lo script (le righe seguenti proseguono). Incluso `gim_string.h` in `gim_db.cc`.
- Test: `test/gim_db_script_types_test.cc` (6 controlli: script e API esportano lo stesso testo; valori errati rifiutati, valido salvato). `run_db_records.ps1` ALL OK, `gim_db_printable_test` ALL OK, `gim_db_deferred_test` ALL OK.
- I test del DB ora puliscono all'inizio SOLO le cartelle dei propri database (non la cartella dell'applicazione: cancellarla impedisce di scrivere i database su disco). Difetto trovato e NON corretto: un database già presente fa fallire le `ADD FIELD` e un `INSERT` successivo va in crash (vedi TODO_GIM, "Un database lasciato in un disco").
- NON committato.

## 3r. gkmake -g TARGET (2026-12-03)

- `gkmake -g <target>` lancia `make <target> BUILD_DIR=...` per questa sola build (non salvato). Senza `-g`: il target di default, come prima. Opzione in `gkmake/main.cc` (`make_target`, `scanopt` con `g:`) e in `gkmake/gkm_header.cc` (help).
- Provato su un progetto di prova con `all` e `check-x`: il default esegue `all`, `-g check-x` esegue solo `check-x`, il run successivo torna a `all`.
- DA FARE in PGX (altro progetto): il target `check-wdt` non esiste nel Makefile di PGX (ci sono solo `all` e `clean`).
- NON committato.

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
- Doxygen, RIMANDATO: `gkmake -d` dà 102 warning contro i 76 attesi. La documentazione verrà rifatta in profondità, e i warning si sistemano con quel lavoro. Due sono su `include/gim_gkp_cryptography.h` (riga 62: blocco `\fn password(...)` che non corrisponde a nessun membro, la funzione reale è `simple_password`; riga 93: parametri di `apply_stream` non documentati), già presenti in HEAD (`53c9930`).
- `gim_getopt`:
  - il costruttore imposta la globale `opterr = 0` (cambia `getopt()` per tutto il programma);
  - `--nome` (opzioni lunghe) non è gestito;
  - le macro `GIM_GETOPT_OK` e `GIM_GETOPT_ERROR` non fanno `rewind()`;
  - su Windows `getopt` è quella di `gim_platform_win32.cc`: il comportamento sugli errori non è stato confrontato con quello POSIX.
- `gim_file` (voci in `SYNC\TODO_GIM.md`, sezione gim_file 2026-11-27):
  - `gim_file_manager_obj::close(const char *)`: nessun test (il test chiude sempre per handler);
  - `open_fd()` con `__GIM_WRITE`/`__GIM_APPEND` e `O_CREAT`: nessun test che verifichi la creazione del file;
  - `open_fm()` su file vuoto: il costruttore lo segnala come "File not found";
  - `gim_file_obj::name( const char * )`: dichiarato in `include/gim_file.h` (riga 325), NON definito: verificato il 2026-12-06 con una ricerca in `src/` e `include/`. L'unica `name` definita è `name( void )`.
- Commenti di compilazione con `build-proxima`: sistemati solo in due test (`gim_file_load_test` e `gim_lexical_case_test`, dove c'era `build-<host>`, ora `build_e`). Restano in 9 test: `gim_assistant_reply_test`, `gim_assistant_tr_test`, `gim_db_printable_test`, `gim_gkdp_buffer_test`, `gim_prsr_get_test`, `gim_prsr_long_test`, `gim_prsr_read_test`, `gim_prsr_write_test`, `gim_queue_test`. Sono solo commenti: i comandi reali su Ancarlo usano `build_e`.
- Tokenizer: manca il file `casi.txt` con il riferimento Python per `test/gim_tokenizer_test.cc`. Il confronto di oggi è stato fatto con `estrai_parole()` su `SYNC\*.md`, non con casi a mano.
- Conteggio parole di `SYNC\*.md`: oggi 27.861 parole, 185 KB, 13 file; il documento `ROADMAP_ASSISTENTE.md` dice 21.076 parole e 138 KB. Da riallineare.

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

1. **Commit:** solo se l'utente lo chiede. Tutto il lavoro del 2026-12-06 è nelle modifiche non committate (vedi la sezione di oggi in testa).
2. **Doxygen (rimandato):** la documentazione verrà rifatta in profondità. I 102 warning e i due su `gim_gkp_cryptography.h` (righe 62 e 93) si sistemano con quel lavoro, non prima.
3. **Proxima:** rifare la stessa lista di test. Le modifiche di oggi (`gim_getopt`, `gim_file`, `gim_alloc_count`, `gim_file_load_test`, `gim_getopt_test`) sono verificate solo su Ancarlo.
4. **Voci del TODO ancora aperte** su `gim_file` (vedi la sezione 4).

Cifratura (in attesa, dalla sessione precedente): aggiungere la sezione "Versioni" a `SYNC\FORMATO_FILE.md`, poi il passo 1 del piano (casualità del sistema). Prima, una decisione dell'utente: classe nuova o modifica di `gim_gkp_cryptography`. Su Proxima: lanciare lo script di avvio e verificare il modo `full`.

Database (in attesa): voce successiva del TODO sul database: inserimento a blocchi e salvataggio differito (il CSV su database PERMANENT riscrive il file a ogni riga). Poi i comandi GDBS per CSV.

## 2026-12-06 sera: gim_signal_obj

- Nuova classe `gim_signal_obj`, oggetto `gim->signals` (`trap_stop`, `trap`, `stop_requested`, `dispatch`, `finished`, `release`). Test `test/gim_signal_test.cc`: 19 controlli verdi su Ancarlo.
- Gestore di default (`sig_trap`): non registra più `SIGKILL`, registra `SIGFPE` e `SIGILL`, rimette subito l'azione di default.
- gkmakeUI usa `gim->signals`; provati avvio e chiusura dalla finestra. E' un programma GUI: Ctrl+C non la raggiunge, quindi lo stop da segnale è provato solo dal test.
- gkmakeUI ricorda il tema (`gkmakeui.conf`, `ui_style` / `theme`).
- Nessun commit.

## 2026-12-06 notte: auto_dispatch

- `gim->signals->auto_dispatch( __GIM_YES )`: un thread dorme fino al segnale e chiama le funzioni. Lo permette `gim.conf` (`system::sig_auto_dispatch`, default OFF, e `thread::gim_signal`), lo avvia solo il codice.
- Test `test/gim_signal_test.cc`: 28 controlli verdi, tre giri. Provato solo su Windows.
- Discusso, non scritto: `gim_timer_obj`, `signals->wait(ms)`, `untrap(sig)`, `trap_raw()`.
- Il riferimento "Nessun commit" sopra è superato: lavoro committato in locale su `windows-port`, senza push.

## 2026-12-06 notte: commenti in linea nel parser

- Corretti due difetti del lessico: un `#` a fine riga faceva perdere la chiave; un `[` in un commento faceva leggere un file Lex B come Lex A. Test `test/gim_prsr_inline_comment_test.cc`.
- `gim.conf`: commento in linea su `system::sig_auto_dispatch`.
- I programmi linkati con la libgim vecchia non leggono i commenti in linea: ricompilarli.
- Commit e push su `windows-port`.
