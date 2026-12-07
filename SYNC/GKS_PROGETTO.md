# GKS - GKript Script: documento di progetto

Prima stesura: 2026-12-07. Fase: **primo pezzo scritto**: compila, `test/gim_gks_test.cc` verde (2026-12-07); `gimshell script.gks` provato con un ciclo, un argomento e `help`. Documentazione: pagine `gimdoc_gks` e `gimdoc_expr` negli header.

Scritto il 2026-12-07: `gim_expr_obj` (espressioni: interi a 64 bit e decimali, testi, confronti, logica, `min max abs round int len str num`), `gim_gks_obj` (`let`, `if`/`else`/`end`, `while`, `echo`, `log`, `exit`, `try`, comandi registrabili), `gimshell script.gks [argomenti]` (`$1`, `$2`, `$args`) con i comandi della shell. Test: `test/gim_gks_test.cc`. Mancano: `for`, `run`, comandi su file e pacchetti, risultato di `select` nello script.

Il GKS è lo script sul PC per pilotare Gim. Il linguaggio per il PIC è il GKL (`GKL_PROGETTO.md`).
Base proposta: `gim_shell`, che ha già la tabella dei comandi, il lettore di righe e i comandi sul database.

## Regole (proposte)

- Una riga è un comando, come in shell. Quello che si scrive al prompt si incolla in uno script.
- `#` inizia un commento.
- `$nome` è il valore di una variabile; le virgolette tengono insieme gli spazi.
- Se un comando fallisce, lo script si ferma. `try` davanti al comando lo lascia proseguire; l'esito è in `$status`.

## Sottoinsieme 1: il minimo utile

### Linguaggio

| Comando | Cosa fa | Stato |
|---|---|---|
| `let n = <espressione>` | assegna una variabile (interi e stringhe) | nuovo |
| `if <cond>` / `else` / `end` | scelta | nuovo |
| `while <cond>` / `end` | ciclo | nuovo |
| `for x in <elenco>` / `end` | ciclo su file o record | nuovo |
| `try <comando>` | non fermarsi se fallisce | nuovo |
| `echo <testo>` | scrive a schermo | nuovo |
| `log [warning] <testo>` | scrive nel log di Gim | nuovo |
| `run <file.gks>` | esegue un altro script | nuovo |
| `exit [codice]` | esce | c'è, senza codice |
| `help`, `version` | aiuto e versione | ci sono |

### File

| Comando | Cosa fa | Stato |
|---|---|---|
| `ls <cartella> [filtro]` | elenco dei file, usabile in `for` | nuovo |
| `exists <percorso>` | condizione | nuovo |
| `copy`, `move`, `del` | operazioni sui file | nuovo |
| `mkdir <cartella>` | crea una cartella | nuovo |
| `md5 <file>` | impronta del file | nuovo |

### Pacchetti

| Comando | Cosa fa | Stato |
|---|---|---|
| `pack <pacco> <file...> [fog]` | crea un pacchetto (`fog` = cifrato) | nuovo |
| `unpack <pacco> [cartella]` | estrae | nuovo |
| `packlist <pacco>` | elenca il contenuto | nuovo |

### Database (già in gimshell)

`db create | list | use`, `dblist`, `table list | show`, `insert`, `select`, `update`, `delete`.
Da aggiungere: poter usare in uno script il risultato di `select` (in `for` e per contare).

### Password o chiave (deciso il 2026-12-07)

Entrambe, scelte da un parametro. Con la chiave è trasparente: cifra senza interazione. La sintassi qui sotto è proposta.

```
pack backup.gkp documenti fog                    # chiede la password a video
pack backup.gkp documenti fog key                # usa la chiave personale di Gim, nessuna domanda
pack backup.gkp documenti fog key=backup.gkk     # usa un file chiave indicato
```

- `unpack` e `packlist` accettano gli stessi parametri.
- Senza chiave e senza nessuno al video, il comando fallisce: non resta in attesa.

**Le chiavi sono da rifare:** vale il piano in `CRITTOGRAFIA_PIANO.md` e `FORMATO_FILE.md`, non la chiave `.gkk` di oggi. Per il GKS significa:

| Nel GKS | Nel piano | Disponibile dopo |
|---|---|---|
| `fog` (password a video) | modo A: PBKDF2 + ChaCha20-Poly1305 | passo 5 |
| `fog key`, `fog key=<contatto>` | modo B: X25519; `key` da solo = cifrare per se stessi | passo 6 |

**Deciso il 2026-12-07:** il `fog` si fa in un secondo tempo; la prima versione del GKS lavora con i pacchetti in chiaro. I comandi sui pacchetti in chiaro non aspettano la cifratura nuova. Il cifrario attuale di `gim_gkp_cryptography` non va usato per dati nuovi. Obiettivo del piano: impedire la lettura occasionale, non proteggere dati sensibili.

## Più avanti

Seriale (`open`, `send`, `receive`), configurazioni `.conf`, tempo e attese (`date`, `sleep`), segnali (`on stop`), funzioni, programmi esterni, argomenti dello script.

## Classi di Gim da usare

Da verificare nel sorgente prima di scrivere codice: `gim_file_obj`, `gim_directory_obj`, `gim_list_obj`, `gim_gkfp` / `gim_gkdp`, `gim_md5_obj`, `gim_error_obj`, `gim_db_obj`, `gim_prsr_obj`.
Oggi non risulta in Gim un modo per avviare programmi esterni, né un'attesa in millisecondi.

## Liste, `for` e `run` (deciso e scritto il 2026-12-07)

Compilato con `gkmake`, `test/gim_gks_test.cc` verde, provato `gimshell` con `$args`. Prossimo: comandi su file e cartelle, poi identity (vedi sotto).

```
let files = ["a.txt", "b.txt"]
let files = push($files, "c.txt")
let n = len($files)
let primo = $files[1]

for f in $files
  echo $f
end

take $files...       # tre parole
run altro.gks
```

- Indici da 1. La lista è un valore: `let b = $a` fa una copia.
- Elementi di qualsiasi tipo, anche liste. Massimo 16 livelli e 10000 elementi.
- In una riga `$files` è una parola sola (elementi separati da uno spazio); `$files...`, da solo e fuori dalle virgolette, si apre in una parola per elemento. Lista vuota: nessuna parola. Su una variabile che non è una lista i puntini restano testo.
- `$files[1]` in una riga di comando è un errore: si passa da `let`.
- Una lista non è un numero né un testo: calcoli, confronti e condizioni la rifiutano.
- `for x in <espressione>` / `end`: l'espressione deve essere una lista, copiata all'inizio del ciclo.
- `run <file.gks>`: stesse variabili, comandi e funzioni. `exit` nel figlio chiude solo il figlio. Percorso relativo alla cartella corrente. Massimo 16 `run` uno dentro l'altro.
- `$args` diventa la lista degli argomenti (prima era il loro numero: ora `len($args)`).

## File, cartelle, identity (deciso il 2026-12-07, da scrivere)

- Azioni = comandi (`copy`, `move`, `del`, `mkdir`); domande = funzioni (`ls()` torna una lista, `exists()`, `size()`).
- Stanno in un pacchetto a parte dall'interprete, che il programma attiva se vuole.
- Da aggiungere in Gim: `copy` nel gestore dei file, creazione di cartelle in `gim_directory_obj`, `os()` in `gim_identity_obj`.
- Prima di `ls`: `p_make` non libera l'array di `scandir`, e copia nomi in buffer fissi senza controllare sempre la lunghezza.
- Identity: `user()`, `host()`, `home()`, `os()`, `arch()`, `cpus()`. Da verificare i campi su Windows.

## `exec`, `capture()`, `elif` (scritto il 2026-12-07)

- Classe nuova `gim_process_obj`: nessuna shell, stderr unito a stdout, riga per riga, `Ctrl+C` chiude il programma e i suoi figli.
- Nel GKS è spento finché il programma ospite non chiama `add_process()`; `gimshell` lo chiama. `$exit` = codice, -1 se non parte.
- Su Windows `.bat`/`.cmd` rifiutati. La parte Linux (`posix_spawnp`) è scritta ma **mai compilata**.
- `case`/`when`: rimandato.

## Domande aperte

- Chiuse dal codice: stile shell, stop al primo errore, classe `gim_gks_obj` separata da `gimshell`.
- Modo B: dove sta la chiave privata, visto che si lavora su più PC?
