# Formato dei pesi della GRU (file .gkgr) — bozza 2026-11-30

Stato: formato definito e prodotto (`scripts/export_gru.py`), letto e verificato in Python. Il lettore C++ (`gim_assistant`) non c'è ancora.
Scritto per: chi scrive il lettore C++ e chi produce i pesi.

## Perché un formato proprio

Il file `.npz` è un formato di numpy: il C++ di Gim non lo legge. Il `.gkgr` è semplice (interi e numeri in virgola mobile in ordine fisso) e si legge con `gim_file_obj`.

## Struttura

Tutti gli interi sono little-endian senza segno. Tutti i reali sono float32 little-endian.

| Parte | Dimensione | Contenuto |
|---|---|---|
| `magic` | 4 byte | `GKGR` (47 4B 47 52) |
| `version` | uint32 | `1` |
| `V` | uint32 | dimensione del vocabolario (righe di `E` e `Wo`) |
| `D` | uint32 | dimensione dell'embedding (colonne di `E`, `Wz`, `Wr`, `Wh`) |
| `H` | uint32 | dimensione dello stato nascosto |
| tensori | vedi sotto | 12 tensori, nell'ordine indicato |
| `trailer` | 32 byte | SHA-256 di tutto ciò che sta prima |

Ogni tensore: `rows` (uint32), `cols` (uint32), poi `rows * cols` float32, riga per riga. Un vettore (bias) ha `cols = 1`.

## Ordine dei tensori

| # | nome | forma | uso |
|---|---|---|---|
| 1 | `E` | V × D | embedding di ogni parola |
| 2 | `Wz` | H × D | porta di aggiornamento, ingresso |
| 3 | `Uz` | H × H | porta di aggiornamento, stato |
| 4 | `bz` | H | porta di aggiornamento, bias |
| 5 | `Wr` | H × D | porta di reset, ingresso |
| 6 | `Ur` | H × H | porta di reset, stato |
| 7 | `br` | H | porta di reset, bias |
| 8 | `Wh` | H × D | candidato, ingresso |
| 9 | `Uh` | H × H | candidato, stato |
| 10 | `bh` | H | candidato, bias |
| 11 | `Wo` | V × H | uscita: punteggi delle parole |
| 12 | `bo` | V | uscita, bias |

## Calcolo di un passo (per il lettore C++)

Con `x = E[parola]` e `h` lo stato precedente (zeri all'inizio):

- `z = sigmoide(Wz·x + Uz·h + bz)`
- `r = sigmoide(Wr·x + Ur·h + br)`
- `hc = tanh(Wh·x + Uh·(r ⊙ h) + bh)`
- `h' = (1 − z) ⊙ h + z ⊙ hc`
- `punteggi = Wo·h' + bo`, poi softmax per le probabilità.

`⊙` è il prodotto elemento per elemento.

## Verifica

- `export_gru.py` rilegge il file con lo stesso algoritmo del C++ (magic, versione, dimensioni, SHA-256) e confronta ogni tensore con l'npz: identici.
- Il lettore C++ dovrà: controllare magic e versione, leggere le dimensioni, leggere i tensori nell'ordine, controllare che la posizione finale coincida con la fine meno 32 byte, e confrontare il SHA-256 con `gim_sha256_obj`.

## Da decidere più avanti

- Il vocabolario non è dentro il file: va caricato da `vocab_7000.txt`. Conviene aggiungere anche un suo SHA-256, per essere sicuri che sia quello giusto (vedi la fase 5).
- La versione 2 servirà se cambia la struttura (per esempio un altro tipo di rete), non per cambiare i pesi.

## Riferimenti

- `scripts/export_gru.py`: scrive e rilegge il file.
- `scripts/gru_lm.py`: la rete.
- `scripts/train_gru.py`: l'addestramento.
