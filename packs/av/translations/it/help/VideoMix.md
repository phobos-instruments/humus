# VideoMix

Un mixer video da due a otto flussi, disposto come un mixer da DJ: un fader per canale, un crossfader tra due lati e un Cue per guardare la prossima clip prima che vada in uscita.

Inputs decide quanti flussi riceve. Ogni canale ha un fader, un selettore che lo mette sul lato A, sul lato B o su Thru, e i pulsanti M e S. I canali sul lato A si mescolano in un'immagine e quelli sul lato B in un'altra, e il crossfader dissolve da A a B. I canali Thru saltano il crossfader e si uniscono all'immagine accanto a lui, quindi solo il loro fader decide quanto si vedono. Ogni fader porta il suo canale nell'immagine, e quando i fader insieme fanno più di un'immagine piena i canali se la dividono secondo i loro fader: due canali al massimo sullo stesso lato mostrano metà ciascuno, e un canale Thru al massimo accanto a un crossfade pieno prende metà del fotogramma. Sotto un'immagine piena, un fader sfuma il suo canale verso il nero.

M toglie un canale dall'uscita Mix, e S fa passare lì solo i canali in solo, come su Mixer: un canale in mute resta fuori anche se è in solo, Alt-clic su una M o una S le imposta tutte allo stesso modo, e Cmd-clic (Ctrl-clic) su una S fa passare solo quel canale. Cue mostra comunque un canale in mute, così puoi prepararlo prima di riportarlo dentro.

Ogni dimensione parte già disposta per mixare. Fino a quattro ingressi il primo canale è su A e l'ultimo su B, con quelli in mezzo su Thru (A B, A T B, A T T B); da cinque in su metà dei canali sta su ciascun lato, con quello centrale su Thru quando sono dispari, quindi otto sono quattro su A e quattro su B. Il primo canale di ogni lato parte con il fader alzato e gli altri abbassati, così il crossfader funziona subito. Cambiare Inputs lascia a ogni canale il suo lato, il suo fader e i suoi pulsanti come li avevi messi, e anche il crossfader e Curve; un canale aggiunto parte dove lo mette un mixer nuovo di quella dimensione.

Cue sono le cuffie del VJ. Premilo su un canale e la seconda uscita, Cue, mostra quel canale a piena intensità qualunque cosa dicano il suo fader e il crossfader, così trovi il momento giusto in una clip prima di farla entrare. Con più canali in Cue si impilano in ordine, e senza nessuno Cue mostra la stessa immagine di Mix, l'uscita principale. Collega Mix al VideoOut del proiettore e Cue a un secondo VideoOut che tieni sul tuo schermo.

## Parametri

**Inputs** Quanti flussi, da 2 a 8. I cavi restano sui loro ingressi quando cambi il numero; un cavo su un ingresso che la nuova dimensione non ha passa a uno libero o viene tolto. Ogni canale tiene il suo lato, il suo fader e i suoi pulsanti, e un canale aggiunto parte dove lo mette un mixer nuovo di quella dimensione.

**Level 1 to 8** I fader dei canali: quanta parte dell'immagine porta ogni canale.

**Side 1 to 8** A, B o Thru (T dove i canali sono stretti): su quale lato del crossfader suona il canale, oppure Thru per passare sopra il crossfader.

**Cue 1 to 8** Manda il canale all'uscita Cue, prima del suo fader.

**Mute 1 to 8** Toglie il canale dall'uscita Mix. Cue lo mostra comunque.

**Solo 1 to 8** Finché un canale è in solo, all'uscita Mix arrivano solo i canali in solo. Un canale in mute resta fuori anche se è in solo.

**Fade** Il crossfader. 0 è tutto il lato A, 1 è tutto il lato B, e in mezzo c'è una dissolvenza modellata da Curve. Un mixer nuovo parte a metà.

**Cut A, Cut B** Tienine premuto uno per portare il crossfader sul suo lato finché non lo lasci, per uno stacco netto; tienili premuti entrambi per stare a metà.

**Curve** La curva della dissolvenza, la stessa manopola di Crossfader. A 0 è lineare, quindi a metà strada entrambi i lati sono a metà luminosità e il fotogramma si scurisce. Più alta tiene luminoso ciascun lato più a lungo durante il fade; due terzi è la curva a potenza costante, e 1 è la versione più netta.

## Ricetta

**Scambio a tempo di battuta** Collega un VideoPlayer all'ingresso 1, un CameraIn all'ingresso 2 e l'uscita a un VideoOut. Imposta Curve a due terzi e aggiungi un LFO, poi fai clic destro su Fade, scegli Controlla con e l'LFO, e sincronizza l'LFO su 8 beat con un'onda quadra, così i flussi si scambiano sulla battuta.

**Due deck e un monitor** Imposta Inputs a 4 e collega due VideoPlayer ai canali 1 e 4, i deck su A e B, e un terzo VideoPlayer con un logo, o un CameraIn, al canale 2 su Thru. Collega Mix al VideoOut del proiettore e Cue a un VideoOut sullo schermo del portatile. Metti in Cue il deck che vuoi dopo, trova il suo momento, poi sposta il crossfader dal suo lato, e alza il canale 2 quando vuoi il logo nel mix.

## Organism correlati

Crossfader, Lumen, VideoPlayer, VideoOut
