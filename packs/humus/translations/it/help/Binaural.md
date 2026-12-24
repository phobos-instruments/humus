# Binaural

Fa battere qualsiasi suono tra le tue orecchie.

Ogni orecchio riceve il suo spostamento di frequenza: il sinistro viene abbassato di metà dello Spread e il destro alzato di metà, così ogni parziale del suono è esattamente Spread hertz più in là da un orecchio all'altro. In cuffia le due orecchie sentono un solo suono che batte, gira o vibra a quella velocità, uguale per una sinusoide, un pad o un mix intero. Aggiunge lo stesso numero di hertz a tutto invece di cambiare il pitch, così niente viene tagliato in grani o stirato, e il suono resta pulito.

Mescolato in mono, con il pulsante Mono o da casse che fondono le due orecchie, il battimento diventa un'ondulazione del volume alla stessa velocità. L'effetto è più chiaro sui toni sotto i 1000 Hz circa; su materiale brillante o rumoroso è più un vortice che un battimento. Ogni orecchio si sposta di metà dello Spread, cosa che su una nota acuta non si sente ma sui bassi profondi può sentirsi come una stonatura quando lo Spread è ampio.

## Parametri

**Spread** Di quanti hertz sono distanti le due orecchie. Positivo alza l'orecchio destro, negativo alza il sinistro, e il vortice gira nell'altro verso; 0 lascia passare il suono. Sotto i 2 Hz circa l'immagine si sposta lentamente; da circa 4 a 30 Hz batte. Fai doppio clic sul fader per scrivere un valore esatto.

**Range** Quanto sono fini i passi del fader e quanto arriva da ciascun lato dello 0: centesimi di hertz fino a 1 Hz, decimi fino a 10 Hz, hertz interi fino a 100 Hz, o decine fino a 1000 Hz. Se scegli un altro range il fader resta dov'è e Spread si scala con lui, così 6 Hz diventano 60 Hz un range più su. Oltre i 40 Hz circa le due orecchie smettono di battere e diventano due suoni diversi, da un'ampia stonatura a una divisione metallica. Spread non va mai oltre il range che scegli.

**Mono** Mescola le due orecchie dopo lo spostamento. Spento, ogni orecchio tiene la sua frequenza, per la cuffia; acceso, entrambe le orecchie ricevono il mix e il suono ondeggia fino al silenzio Spread volte al secondo, anche dalle casse.

## Ricetta

**Sinusoide che batte** Collega un TestGen a Binaural con Spread 6, ascolta in cuffia, e un tono fisso batte sei volte al secondo. Abbassa Spread a 0.3 per una rotazione lenta.

**Pad che gira** Collega un pad sostenuto di Rhizome con Spread 1.5, e l'accordo ti gira intorno alla testa senza cambiare intonazione.

**Ondulazione dalle casse** Accendi Mono con Spread 4, e una nota tenuta ondeggia quattro volte al secondo da qualsiasi cassa.
