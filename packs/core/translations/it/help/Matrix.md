# Matrix

Una matrice di commutazione che manda qualsiasi suo ingresso a qualsiasi sua uscita, con un fade a ogni commutazione.

Usala per cambiare il percorso dei segnali dal vivo senza ricablare la patch. Inputs e Outputs in cima al pannello decidono quanti ingressi e quante uscite ha, da 1 a 16 ciascuno, e cambiarli tiene ogni cella che ci sta ancora; le patch che usano 4x4Matrix, 8x8Matrix o 16x16Matrix si aprono in lei così com'erano. Ogni cella unisce un ingresso a un'uscita. Più ingressi commutati sulla stessa uscita vengono mixati, e un ingresso può alimentare più uscite insieme. Quando attivi una cella la connessione entra in fade nell'arco di FadeTime, e quando la disattivi esce in fade, così la commutazione non fa mai clic. Collega lettori o synth agli ingressi, ed effetti o un Mixer alle uscite.

## Parametri

**FadeTime** Tempo in millisecondi del fade con cui una connessione entra o esce dopo che la sua cella cambia. Tienilo corto per commutare in modo pulito, o allungalo per fondere un percorso nel successivo.

**Gate_1_1** Unisce l'ingresso 1 all'uscita 1 finché è attivo, e così via per ogni coppia di ingresso e uscita fino alla dimensione della matrice. Mappa le celle su note MIDI o sul Metapad per cambiare i percorsi dal vivo.

## Ricetta

**Selettore di effetti** Collega una sorgente all'ingresso 1 e tre effetti diversi alle uscite da 1 a 3, poi questi effetti a un Mixer. Imposta FadeTime a 300 e attiva Gate_1_1. Attivando Gate_1_2 e disattivando Gate_1_1, la sorgente passa in crossfade dal primo effetto al secondo.

## Organism correlati

Mixer, Bus, Crossfader
