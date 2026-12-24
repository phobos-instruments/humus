# Lumen

Un compositor a shader che dipinge l'audio che sente e impila sotto di sé dei layer video.

Collega l'audio ai suoi due ingressi e la scena si disegna seguendolo; collega la sua uscita video a un VideoOut per vederla, così come un synth ha bisogno di un SoundOut per farsi sentire. Scene prende un file di fragment shader e lo ricarica ogni volta che il file cambia sul disco; se è vuoto, gira la scena integrata. Gli shader leggono l'audio come livello, bande, beat, tempo, una texture della forma d'onda e una texture dello spettro, e i controlli propri della scena compaiono sotto la riga in alto di Lumen, ogni gruppo della scena nella sua cornice, uno accanto all'altro, con delle frecce sul bordo destro per voltare pagina quando non entrano tutti, e ogni controllo con il suo nome: i controlli di una cartella di scena, gli ingressi di un file ISF e gli uniform che uno shader semplice dichiara per conto suo. Una scena può anche leggere i layer video sotto di lei e il suo ultimo fotogramma, quindi può fare da effetto feedback: la scena hallucination inclusa sogna sopra qualsiasi cosa colleghi. I quattro ingressi video accettano layer da VideoPlayer, VideoPad, CameraIn o VideoTrack, impilati dal basso verso l'alto, con la scena che galleggia sopra di loro secondo SceneOpacity e SceneBlend. L'opacità e la fusione di ogni layer stanno sull'organism che lo alimenta.

## Parametri

**Scene** Il file shader da eseguire: .frag, .fs, .glsl o .fsh. Se è vuoto gira la scena integrata, con i suoi otto controlli, rings, waves, petals, spin, zoom, hue, colour e flash, su una sola riga, e le modifiche al file si ricaricano mentre suona. Le scene si possono scrivere nel linguaggio di shading più vecchio o in quello più nuovo, con switch, calcoli sugli interi, texelFetch e textureSize. Una scena può anche essere una cartella con main.glsl, e uno scene.json per i suoi controlli, passaggi, immagini e transizioni; una riga #include trova il suo file accanto alla scena o in una cartella lib in qualsiasi cartella sopra di essa, e le transizioni si muovono ogni quattro battute, quelle a scatti al valore successivo e quelle morbide scivolando verso un nuovo punto. Uno script.js accanto a main.glsl gira a ogni fotogramma: legge i controlli e il suono per nome e imposta i valori della scena, e se si ferma per un errore una scheda nomina la scena e l'errore mentre lo shader continua a disegnare. Una cartella di scena che disegna su un'immagine disegna su ciò che sta sotto Lumen attraverso i suoi ingressi video, tutti insieme come si impilano, e un ingresso vuoto vale come nessuna immagine. Una scena che non compila non disegna nulla, e una scheda la nomina con il primo errore; Copia sulla scheda porta con sé il log completo.

**Brightness** Il livello d'uscita complessivo della scena.

**Speed** Quanto velocemente corre l'orologio della scena. 0 lo congela; 2 va a velocità doppia.

**Knob1** a **Knob4** Valori che una scena scritta per Humus legge per nome, mostrati tra i suoi controlli quando lo fa. Una patch salvata prima che le scene avessero controlli propri tiene i primi quattro valori della sua scena su queste manopole finché i controlli di Lumen non vengono mostrati.

**Control1** a **Control32** I controlli propri della scena, nell'ordine in cui la scena li elenca: un fader, un interruttore, un pulsante o un menu ne prende uno, un pad due e un colore tre, e un controllo oltre il trentaduesimo tiene il suo valore iniziale. Scegliere una scena li porta ai valori iniziali della scena. Ogni manopola mostra il valore che legge la scena, tra il più basso e il più alto che la scena le dà, e si mappa, si impara e si automatizza come qualsiasi altra. Random li tira a sorte tutti tranne i pulsanti da premere, che restano dove sono.

**SceneOpacity** Quanto si vede la scena sopra i layer video sottostanti.

**SceneBlend** Over posa la scena sopra i layer video. Add la somma a loro, così le parti scure della scena spariscono e quelle chiare brillano.

## Ricetta

**Overlay reattivo all'audio** Collega il mix master a entrambi gli ingressi audio e un VideoPlayer al primo ingresso video. Lascia Scene vuoto, imposta SceneBlend su Add e SceneOpacity a 0.5, poi manda un Follower dalla cassa su Brightness così la scena lampeggia a tempo. Collega l'uscita a un VideoOut e aprilo dal menu Uscite video.

## Organism correlati

VideoPlayer, VideoMix, VideoOut
