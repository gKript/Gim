# GKL: cosa serve da gkmake

Data: 2026-12-07. Stato: **idea**, nessun codice. Il progetto GKL è in `SYNC\GKL_PROGETTO.md`, sezione 12.

## Il quadro
- `gklc` è un tool di Gim, accanto a gkmake. Non è ancora deciso se `gkmake` lo chiama da solo: per ora restano separati.
- `gklc` genera file C in una cartella del progetto. Il Makefile e la lista dei sorgenti sono compito di gkmake, non di `gklc`.
- Il progetto PIC ha una lista di sorgenti fissa (`PGX\Makefile`): i moduli si accendono con i `#define` in `pgx_config.h`, non cambiando la lista.

## Domanda per il modello di Gim
Come gkmake include i sorgenti generati da `gklc`, senza che `gklc` conosca il formato di gkmake?

Ipotesi da verificare (stile autotools):
- `gklc` scrive un frammento, per esempio `gkl_gen.am`, con solo le righe dei sorgenti generati;
- `gkmake` include il frammento nel progetto, così come include `Makefile.am` (regola: ogni nuovo `.cc`/`.h` va anche in `Makefile.am`).

Alternative scartate per ora:
- un nome fisso per il file generato (non regge con più programmi `.gkl`);
- un file lista che `gkmake` legge a parte (più vicino a un protocollo che a un formato di build).

## Da verificare nel codice di gkmake
- come gkmake legge oggi `Makefile.am` e `gim.conf` (il conf non va scritto a mano: si usa l'API di Gim);
- come si registra un progetto PIC (per ora `PGX\Makefile` a mano, con `gkmake -m mingw32-make`);
- se la build incrementale (`gim_gkmake.h` e i contatori) si comporta bene con file generati che cambiano ogni volta.
