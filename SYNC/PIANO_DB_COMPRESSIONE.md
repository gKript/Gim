# Piano: DB compressi (bzip2) con copia di lavoro decompressa

Stato: PIANO, nessun codice ancora scritto. Data: 2026-11-30.

## Decisioni prese

1. **Compressore: bzip2**, portato dentro Gim (una sola implementazione per Windows e Linux, nessuna libreria di sistema).
   - Licenza bzip2 (stile BSD, nel testo dei sorgenti): compatibile con la GPL v3 di Gim. Mantenere le note di copyright nei file portati.
   - Il formato `.bz2` è standard: un DB compresso si apre con `bunzip2` su qualsiasi sistema.
   - NON si usa il codice LZH di `pool\` (licenza "solo uso non commerciale": incompatibile con la GPL v3; stato globale; malloc diretti).
2. **Copia decompressa nella cartella d'ambiente del programma** (`env_data->home`, in `.gim`), NON nella cartella del DB sulla chiavetta. Il testo in chiaro resta sul PC.

## Classe

- Nome: `gim_bz2_obj` (include `include/gim_bz2.h`, sorgenti in `src/`), con:
  - `compress_file( src , dst )` e `decompress_file( src , dst )`, con `gim_error` per ogni errore;
  - memoria con `gim_memory`, file con `gim_file_obj` / `gim_file_manager_obj`, niente `fopen` né `malloc` diretti;
  - nessuno stato statico condiviso: un oggetto per operazione, così più DB si possono aprire insieme.
- Il codice bzip2 portato va lasciato il più vicino possibile all'originale; le modifiche solo per le allocazioni e i log, con commento.

## Flusso del DB

- **Apertura**
  - se esiste `<file>.bz2` ma non la copia di lavoro: decomprimere nella cartella di lavoro;
  - se esistono entrambi (copia di lavoro lasciata da un crash): vedi "Crash" sotto;
  - se il DB non è compresso (prima versione): aprire come oggi, e comprimere alla chiusura.
- **Chiusura**
  - comprimere in `<file>.bz2.tmp`, verificare decompressione (confronto con la copia di lavoro);
  - rinominare `.tmp` su `.bz2` solo a compressione riuscita; poi cancellare la copia di lavoro.
  - la vecchia `.bz2` resta finché la nuova non è pronta: un blocco della corrente non perde il DB.

## Crash e più PC (decisione da confermare nei test)

- Una copia di lavoro presente all'apertura significa che la sessione precedente non è finita bene.
- Serve un marcatore nella cartella di lavoro: l'hash della `.bz2` da cui è stata decompressa.
  - se la `.bz2` è uguale a quell'hash: la copia di lavoro ha le modifiche più recenti → si usa lei, si logga un WARNING, si ricomprime alla chiusura;
  - se la `.bz2` è cambiata (un altro PC l'ha scritta): NON sovrascrivere nulla, si logga CRITICAL e l'apertura fallisce con un messaggio chiaro. Nessun dato viene perso in silenzio.
- Due PC con lo stesso DB aperto contemporaneamente: NON gestito in questa prima versione. Da decidere: lock file, oppure divieto dichiarato. (Oggi il DB non è pensato per due PC insieme.)

## Cose da sistemare insieme (regole di Gim)

- `gim_db.cc` oggi usa `mkdir`, `stat` e `system("rm -rf ...")`. Nel lavoro di questo piano si passa a `gim_directory` e `gim_file`, anche per la cancellazione della cartella di lavoro.

## Test previsti

1. Roundtrip: un DB di esempio compresso e decompresso dà file identici byte per byte; `bunzip2` su Linux (o su Windows con un `bunzip2` installato) legge il `.bz2`.
2. Apertura/chiusura di un DB di esempio con inserimenti, update, delete: il contenuto dopo la riapertura è quello atteso.
3. Crash simulato: copia di lavoro lasciata, `.bz2` invariata → si riprende lo stato più recente.
4. Conflitto simulato: `.bz2` cambiata sotto una copia di lavoro → apertura rifiutata, nessun file sovrascritto.
5. Interruzione durante la chiusura (file `.tmp` lasciato): la `.bz2` precedente resta integra.
6. Log senza errori di memoria (`test/gim_alloc_count.cc`).
7. Build con `gkmake` (non `make` né `cmake` a mano).

## Passi, in ordine

1. Portare bzip2 in `src/` e `include/`, con test di roundtrip (sezione 1). Aggiornare `CMakeLists.txt` e `Makefile.am`.
2. Classe `gim_bz2_obj` con i suoi test.
3. Integrazione in `gim_db` (apertura, chiusura, marcatore, rimozione con `gim_directory`).
4. Test di crash e conflitto.
5. Aggiornare `SYNC/HANDOFF.md` e `SYNC/TODO_GIM.md`.

Nessun commit senza richiesta esplicita.
