# gim_sync - sincronizzazione di cartelle: documento di progetto

Prima stesura: 2026-12-07, dalla discussione dopo la prova di `scripts/sync.gks`. Fase: **solo idea, nessun codice**.

## Obiettivo

Sincronizzare una sorgente verso una destinazione con le classi di Gim, senza `robocopy`:
cancellare ciò che non c'è più, copiare solo il nuovo o il cambiato, lasciare stare l'identico.
È anche un collaudo generale di Gim: file, cartelle, memoria, code, thread, hash.

Nasce come classe (`gim_sync_obj`), usabile da GKS, GimUI e da chi linka libgim:

```
sync $1 $2              # specchio
sync $1 $2 threads 4
sync $1 $2 prova        # elenca e non tocca niente
sync $1 $2 zip          # più avanti: compresso
sync $1 $2 zip fog      # più avanti: compresso e cifrato
```

## Struttura: catena di montaggio

```
                  ┌─► worker 1 (comprimi, cifra) ─┐
lettore ─► coda ──┼─► worker 2                    ─┼─► coda ─► collettore (scrive)
                  └─► worker N                    ─┘
```

- Un solo lettore e un solo collettore: sui dischi lenti leggere o scrivere in più punti rallenta.
- I worker fanno solo CPU: tanti quanti i core. Nella copia semplice non ce ne sono: restano lettore e collettore.
- Coda unica di lavoro (`gim_queue_obj`), non liste divise in parti uguali: ognuno prende il prossimo quando è libero.
- File piccoli interi; file grossi a blocchi numerati, rimessi in ordine dal collettore.
- Prima, in fila: scansione, cancellazioni, creazione delle cartelle. Poi le copie.
- Il collettore è l'unico che scrive l'indice.

## Memoria

- Le code hanno un tetto proprio (proposta: blocchi da 4 MB, 64 in volo = 256 MB). Coda piena: chi produce aspetta.
- Il limite di `gim_memory` fa da rete di sicurezza, ma oggi `Alloc` oltre il limite è `FATAL` (chiude il programma):
  il lettore deve chiedere **prima** se c'è posto (proposta: `reserve(size)` che aspetta).
- I contatori di `gim_memory` (`allocated`, `allocated_peek`) sono `int`: oltre 2 GB vanno in overflow. Da portare a 64 bit.

## Schermo

Disegna un solo thread, gli altri aggiornano il proprio stato. Una riga e una barra per worker, più il totale
di ciò che è **davvero salvato**:

```
T1 [##############......]  71%  Gim\src\gim_gks.cc
T2 [#########...........]  46%  PGX\...\pgx_adc.h
totale [############........]  63%
```

## Tipo di supporto

- Numero di thread di partenza dal bus: NVMe 8, SATA 4, USB 2 (valori a occhio, da misurare). Comanda il più lento.
- `threads N` vince sempre. Più avanti: autoregolazione misurando i MB/s.
- Su USB spesso non si sa se è un disco che gira o un SSD (visto su Ancarlo: disco esterno "Fixed", chiavetta
  "Removable", supporto non specificato per entrambi). Su Linux: `/sys/block`.

## Confronto dei file

- Nuovo o cambiato: dimensione e data; MD5 solo per il dubbio.
- File system diversi (NTFS verso exFAT) salvano le date con precisione diversa: confrontare con una tolleranza.
- `copy` deve conservare la data di modifica.
- Con compressione o cifratura la destinazione non si può confrontare direttamente: serve un indice con nome,
  dimensione, data e hash originali (cifrato, se si vogliono nascondere i nomi).

## Cosa manca in Gim

- [ ] `stat` nel gestore dei file (esiste, tipo, dimensione a 64 bit, data). Oggi `get_stat()` torna `NULL`, `length()` torna `int`.
- [ ] `copy` a blocchi, con un passaggio "trasforma" in mezzo, che conserva la data.
- [ ] `mkdir` / creazione di cartelle.
- [ ] `gim_directory_obj`: perdita dell'array di `scandir`, nomi in buffer fissi.
- [ ] `gim_queue_obj`: verificare se ha un tetto; se no, aggiungerlo.
- [ ] `gim_memory`: contatori a 64 bit, richiesta di spazio senza `FATAL`.
- [ ] Tipo di supporto di un percorso.
- [ ] Verificare nel sorgente la sicurezza tra thread di tutto ciò che gira in parallelo.
- [ ] Compressione: nessuna classe (vedi `PIANO_DB_COMPRESSIONE.md`; per il sync valutare anche LZ4 o zstd).
- [ ] Cifratura nuova (`CRITTOGRAFIA_PIANO.md`): ordine obbligato comprimi, poi cifra.

## Tappe

1. I mattoni: `stat`, `copy`, cartelle, `gim_directory`.
2. `sync` con un thread solo, finché dà lo stesso risultato di `robocopy`.
3. Coda, thread e barre.
4. Tipo di supporto e autoregolazione.
5. Compressione e cifratura.

## Collaudo

Stesse cartelle con `scripts/sync.gks` (robocopy) e con `gim_sync`: stesso elenco di file e stessi hash.
Riferimento reale: `E:\GitHub Asy`, 14907 file da fare al primo giro (2026-12-07).

## Collegato al GKS

- Le liste del GKS hanno un limite scelto di 10000 elementi (non è di `gim_list`): non basta per `ls` su cartelle
  grandi. Da misurare tempi su 1000, 10000 e 100000 elementi prima di scrivere `ls`.
- Idea separata: `parallel N x in lista` nel GKS, un interprete per thread, variabili non condivise.
