# DNA

Un sequencer generativo che suona un genoma da 1 a 32 basi come note MIDI.

Length basi, sedici all'inizio, ognuna A, C, G o T, girano in loop a Rate rispetto al transport, e ogni base suona il suo intervallo sopra Root: quello del voicing di Chord, o uno tuo, impostato sui tasti delle basi in fondo all'editor. A ogni battuta c'è una probabilità Mutate che una base muti, così la linea si evolve piano mentre suona, mentre lo stesso Seed fa crescere sempre lo stesso strand di partenza. La striscia sopra le righe delle basi mostra lo step in riproduzione e le pause del giro attuale; clicca una cella per silenziare del tutto quello step, trascina per coprirne diversi, fai clic destro per tutto lo strand. Collega l'uscita MIDI a un Acid, a un Mineral o a un Substrate.

**Probabilità dello step** Cmd-trascina una cella della striscia su o giù (Ctrl-trascina su Windows e Linux) per decidere quanto spesso suona quello step, da mai a sempre, a scatti del 5%, oltre a Rest. Uno step sotto il 100% appare più sbiadito e mostra la sua probabilità. Fai clic destro su una cella per le probabilità rapide, le azioni della striscia e l'apprendimento MIDI della probabilità di quello step. I dadi sono del box: una patch suona gli stessi step a ogni riproduzione e a ogni export.

## Parametri

**Root** La tonica, come nota MIDI.

**Chord** Il voicing che prendono le quattro basi: Minor, Major, Phrygian, Pentatonic, Dorian, Harmonic Minor, Whole Tone, Hirajoshi o Harmonic (JI), la serie 4:5:6:7 in intonazione naturale.

**Rate** La lunghezza dello step, da 1/64 fino a 1/1, con valori in terzina e puntati nel mezzo.

**Length** Quante basi suonano prima che lo strand torni all'inizio, da 1 a 32. Dodici sedicesimi in terzina riempiono due beat; 5 o 7 girano contro la battuta. Le prime sedici basi sono quelle che un Seed ha sempre fatto crescere, così una patch fatta prima di Length suona come prima.

**Gate** Lunghezza della nota come frazione dello step.

**Rest** Quanto dello strand viene diradato in pause. Le pause cadono secondo Seed, e alzare Rest aggiunge sempre e solo pause alla stessa linea.

**Mute** Gli step silenziati a mano sulla striscia, un bit per step, fino a 32. Uno step silenziato non suona mai, qualunque cosa facciano Rest o Mutate.

**Octaves** Con 2 o 3, alcuni step saltano di un'ottava in su per allargare l'estensione. 1 lascia ogni base al suo posto.

**Mutate** La probabilità per battuta che una base muti. Zero è un riff fisso; alto è irrequieto.

**Velocity** La velocity di ogni nota.

**Seed** Quale strand cresce. Lo stesso Seed dà sempre lo stesso inizio.

**Base A** L'intervallo che la base A suona sopra Root, da 0 a 12 semitoni. -1 segue il voicing di Chord.

**Base C** Lo stesso per la base C.

**Base G** Lo stesso per la base G.

**Base T** Lo stesso per la base T.

**SwingFollow** Follow fa prendere al pattern il groove della patch dal transport invece che dalla manopola Swing.

**Swing** Ritarda ogni secondo step verso un andamento terzinato. Conta solo quando SwingFollow è disattivato.

**SwingTriplets** Spento, come di partenza, suona dritti gli step in terzina qualunque cosa dicano Swing o il groove della patch. Acceso, lo swing ritarda ogni secondo step in terzina come fa con ogni secondo sedicesimo.

**Chance_1 a Chance_32** Quanto spesso suona ogni step, da 0 a 100%.

**Bank** Quale degli otto filamenti suona, da A a H. Ogni banco tiene i suoi Seed, Mute, intervalli delle basi e probabilità degli step; Root, Chord, Rate e le manopole sono condivisi. Un banco che non hai ancora usato parte come copia di quello mostrato.

## Ricetta

**Acid in evoluzione** Collega l'uscita MIDI a un Acid. Root 45, Chord Phrygian, Rate 1/16, Gate 0.5, Rest 0.3, Octaves 2, Mutate 0.2. Premi Riproduci e lascialo andare per qualche battuta; quando compare uno strand che ti piace, porta Mutate a zero per tenerlo.

## Organism correlati

Mineral, Substrate, Rhizome
