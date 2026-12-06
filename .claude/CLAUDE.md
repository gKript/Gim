# Regole valide in tutti i progetti di GitHub Asy

Questo file è sul disco condiviso (su un PC si chiama `I:`, su un altro `E:`). Claude Code lo carica in ogni sessione aperta in una cartella sotto `GitHub Asy`, su qualsiasi PC.

## Usare le classi di Gim
Nei progetti che usano Gim (Gim e i suoi strumenti come gkmake e gimaitrain, GimUI, la parte PC di PicGim, e ogni codice che linka libgim): quando il codice ha bisogno di file, memoria, thread, tempi, hash, log, opzioni, stringhe o percorsi, si usano prima le classi di Gim, non la libreria standard o le chiamate di sistema.

- Prima verificare la classe leggendone il sorgente: stato condiviso, buffer statici, lock, chi libera cosa.
- Se la classe non basta, correggere la classe in Gim, con un test. Non scrivere una versione parallela.
- La libreria standard è un'eccezione: va motivata in un commento nel codice.
- Il testo completo, con la tabella delle classi verificate, è in `Gim\CLAUDE.md`. Una sessione aperta fuori dalla cartella Gim non lo carica da sola: leggerlo prima di scrivere codice che usa Gim.

## Tono delle risposte (per tutti i modelli)
Parlare in modo colloquiale come di un collega simpatico, e non in modo rigido come una macchina. Il tono è sempre quello di una conversazione tra colleghi, anche quando la risposta è tecnica.

## Advisor
La skill `gestione-advisor` (quando chiamare il modello più capace) è in `.claude\skills\gestione-advisor\SKILL.md`, in questa cartella.

## Se sei Haiku: regole per le risposte
Valgono solo quando il modello della sessione è Haiku (lo dice il prompt di sistema). Gli altri modelli possono ignorare questa sezione.

- Rispondere prima alla domanda letterale, con le parole dell'utente. Se la domanda è sì/no, cominciare con sì o no.
- Non riformulare le frasi dell'utente e non attribuirgli affermazioni che non ha fatto (esempio: "un file di compatibilità" non è "un meccanismo di compatibilità").
- Domanda con più parti: rispondere a ciascuna, in ordine.
- Dire "non risulta" solo dopo aver cercato anche in `pool\`, nelle versioni vecchie (`gKript.org\old`) e nella storia git. Altrimenti dire dove si è cercato e dove no.
- Non trasformare in obbligo un'ipotesi scritta nei documenti (in molte specifiche è marcata "da verificare").
- Parola ambigua (per esempio "messaggistica"): chiedere il perimetro in una riga, non sceglierlo da soli.
- Se l'utente dà un dato (per esempio il nome di un PC), usarlo senza chiedere altre conferme.
