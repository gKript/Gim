# Eseguibile di conversazione: contratto di I/O (bozza)

Stato: BOZZA, decisioni parziali. Nessun codice scritto. Riferimento: punto 1 della tabella del motore (interfaccia), vedi `SYNC/FORMATO_FILE.md` per il formato cifrato, che NON è collegato a questo.

Scritto per: chi implementerà l'eseguibile e chi lo userà da script.

## Cosa fa

Riceve uno o più messaggi di testo, risponde a ciascuno e termina. Niente stato dopo l'uscita: la conversazione vive solo durante l'esecuzione.

## Ingresso

- Messaggi come argomenti: uno per argomento.
- Messaggi da stdin o da pipe: una riga per messaggio.
- Possono convivere: prima gli argomenti, poi le righe di stdin.
- Se non c'è né argomento né stdin, errore su stderr.

## Uscita

- Ogni risposta su stdout, una per riga (le risposte multi-riga vanno scritte come `\n` escapato, da decidere).
- Errori e avvisi su stderr. Nulla di diagnostico su stdout.
- Codice di uscita: `0` tutto bene; diverso da zero se un messaggio non è stato trattato.

## Contesto

- Il contesto di ogni messaggio è la storia della conversazione fino a quel punto, più il nuovo messaggio.
- Dopo ogni risposta, risposta e domanda successiva si aggiungono alla storia.
- La storia è limitata a un numero massimo di token (valore da fissare).
- Quando il limite viene superato, si scartano i turni più vecchi e si stampa un avviso su stderr.
- Se un solo messaggio supera da solo il limite, è un errore su stderr per quel messaggio.

## Rappresentazione della conversazione (da discutere)

Opzione preferita: stato interno della rete tra un turno e l'altro.
- Pro: costo per messaggio costante, indipendente dalla lunghezza della storia.
- Contro: uno scarto dei turni vecchi non può togliere le informazioni già assorbite dallo stato. Serve ricostruire lo stato rileggendo i turni che restano, a ogni scarto.

Alternativa: rileggere tutta la storia a ogni turno.
- Pro: semplice; lo scarto è una semplice cancellazione.
- Contro: il costo cresce con la storia.

Da decidere insieme alla scelta sul limite: lo scarto e lo stato interno si influenzano a vicenda.

## Salvataggio della conversazione nel DB di Gim (decisioni del 2026-11-30)

- **Tipo di database: PERMANENT.** La conversazione deve sopravvivere all'esecuzione.
- **Tabella `messaggi`**, una riga per pezzo di messaggio. Campi: `chiave` (STRING, KEY, `sessione:turno:parte`), `sessione`, `turno` (INT), `parte` (INT), `ruolo` (STRING), `testo` (STRING, al massimo 255 caratteri).
- **Escape** (decisione mia, da confermare in fase di test): il testo è scritto con caratteri stampabili soltanto.
  - `\` diventa `\\`;
  - a capo diventa `\n`;
  - tabulazione diventa `\t`;
  - gli altri caratteri di controllo sono scritti come `\xHH`.
  - La lettura inverte la conversione. Il test deve dimostrare che la conversione è reversibile su tutti i caratteri di controllo.
- **Lunghezza**: il testo escapato viene spezzato in pezzi di al massimo 255 caratteri, senza spezzare una sequenza di escape a metà.

## Prestazioni del PERMANENT (da fare prima della messaggistica)

Oggi ogni `insert_record` su un database PERMANENT riscrive la tabella dei dati e la sua struttura (`src/gim_db.cc`, riga ~103). Per una conversazione lunga il costo cresce in modo quadratico.

Proposta: salvataggio differito.
- l'insert marca la tabella come "sporca" e non scrive;
- la scrittura avviene in `flush()` esplicito, alla chiusura del database (distruttore) e alla fine di un inserimento a blocchi;
- un inserimento a blocchi (`insert_records`) scrive una volta sola per tutto il blocco;
- l'import CSV usa lo stesso meccanismo (il problema segnato nell'HANDOFF).

Da verificare con un test: il contenuto su disco dopo `flush()` è identico a quello della versione attuale; un crash prima del `flush()` perde solo le righe non ancora scritte, e questo va documentato.

## Idea da approfondire più avanti

Il limite del contesto potrebbe essere dinamico (per esempio dipendere dalla lunghezza dell'ultimo messaggio o dal tempo di risposta). Non ancora valutato.

## Esempi d'uso

```
eseguibile "ciao" "come stai?"
echo -e "ciao\ncome stai?" | eseguibile
cat domande.txt | eseguibile > risposte.txt
```
