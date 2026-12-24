# VideoOut

La finestra o lo schermo da cui l'immagine esce dalla patch.

Il gemello video di SoundOut. Collega al suo ingresso un composito di Lumen, un VideoMix, un VideoFX o un semplice VideoPlayer, e apri la sua finestra con il pulsante schermo accanto al menu Screen, dal sottomenu Uscite video o con un clic destro sull'organism. Come finestra resta sospesa sopra il patcher mentre lavori; mandata a uno schermo, lì diventa senza bordi e a tutto schermo. Più organism VideoOut sono più uscite, così lo spettacolo può andare a un proiettore mentre un mix di anteprima resta sul tuo schermo. Fai clic destro sull'immagine stessa, nella sua finestra o a tutto schermo su un display, per avere Screen, Resolution e Scaling senza tornare alla patch.

## Parametri

**Screen** Dove va l'immagine. Window apre una finestra ridimensionabile che puoi spostare; Display 1, Display 2 o Display 3 occupa a tutto schermo quello schermo collegato, ed è l'impostazione per il proiettore.

**Fade** Il fader generale di tutta l'uscita. 0 è nero; pilotalo da un'automazione o da un controller per chiudere lo spettacolo in dissolvenza.

**Preview** Tiene viva la piccola anteprima nell'editor dell'organism mentre la finestra d'uscita è chiusa. Disattivalo per risparmiare lavoro grafico quando non ti serve.

Un'uscita impostata su uno schermo si riapre da sola quando carichi la patch, riempiendo quello schermo. La patch ricorda lo schermo dalla sua dimensione, così l'uscita lo ritrova anche quando gli schermi sono numerati in un altro modo, per esempio con un monitor collegato prima del proiettore. Se non è collegato nessuno schermo di quella dimensione, o se è lo schermo su cui sta Humus, l'uscita si apre in una finestra. Cambiare la risoluzione di uno schermo ne cambia la dimensione: dopo, scegli di nuovo il suo Screen. Una lasciata su Window non si riapre: nella patch non c'è niente che dica se la sua finestra era aperta, solo dove andrebbe.

**OnTop** Tiene la finestra d'uscita sopra le altre finestre, così se torni a cliccare nella patch l'immagine non finisce sotto. Attivo di default; un'uscita che riempie uno schermo resta in primo piano qualunque cosa dica questo parametro.

**Scaling** Come si posa sullo schermo un'immagine di forma diversa. Stretch la tira fino ai bordi dello schermo, così un vecchio film in 4:3 sembra largo e schiacciato; Fit la mostra tutta nella sua forma, con bande nere dove non arriva; Fill tiene la sua forma e copre tutto lo schermo, tagliando quello che avanza. Vale per ogni video che arriva a questa uscita, anche passando per Lumen, VideoMix e VideoFX; un'immagine disegnata da uno shader prende già la forma dello schermo.

**Resolution** Con quante righe viene disegnata l'immagine. Native, il valore iniziale, la disegna pixel per pixel alla dimensione della finestra o dello schermo su cui si trova, quindi una finestra che allarghi o un proiettore 4K danno un'immagine più fine e chiedono di più alla scheda grafica. 2160p, 1440p, 1080p, 720p e 540p tengono la forma di quella finestra o schermo e disegnano quel numero di righe, adattate allo spazio: una più bassa alleggerisce la scheda grafica quando una patch pesante scatta su uno schermo grande, una più alta disegna più dettaglio di quanto la finestra mostri. Tutto ciò che arriva a questa uscita viene disegnato a quella dimensione, shader ed effetti compresi.

## Ricetta

**Proiettore più anteprima** Collega l'uscita di Lumen a due organism VideoOut. Imposta uno su Display 2 per il proiettore e lascia l'altro su Window sul tuo schermo, con Preview attivo. Mappa il Fade dell'uscita del proiettore su un fader, così puoi portare la sala al nero senza toccare il mix.

## Organism correlati

Lumen, VideoMix, VideoPlayer
