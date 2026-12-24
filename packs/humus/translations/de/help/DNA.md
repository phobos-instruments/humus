# DNA

Ein generativer Sequencer, der ein Genom aus 1 bis 32 Basen als MIDI-Noten spielt.

Length Basen, anfangs sechzehn, jede A, C, G oder T, laufen mit Rate im Loop zum Transport, und jede Base spielt ihr Intervall über Root: das aus dem Voicing von Chord oder ein eigenes, das du auf den Basentasten unten im Editor einstellst. In jedem Takt gibt es mit Mutate eine Chance, dass eine Base umschlägt, sodass sich die Linie beim Spielen langsam entwickelt, während derselbe Seed immer denselben Start-Strang wachsen lässt. Der Streifen über den Basenzeilen zeigt den spielenden Schritt und die Pausen des aktuellen Durchlaufs; klick eine Zelle an, um diesen Schritt ganz stummzuschalten, zieh darüber, um mehrere zu erfassen, und klick mit rechts für den ganzen Strang. Verbinde den MIDI-Ausgang mit einem Acid, einem Mineral oder einem Substrate.

**Schritt-Wahrscheinlichkeit** Cmd-ziehe eine Zelle des Streifens nach oben oder unten (Strg-Ziehen unter Windows und Linux), um festzulegen, wie oft dieser Schritt spielt, von nie bis immer in 5-%-Schritten, zusätzlich zu Rest. Ein Schritt unter 100 % erscheint blasser und zeigt seine Wahrscheinlichkeit. Rechtsklicke eine Zelle für schnelle Wahrscheinlichkeiten, die Aktionen des Streifens und MIDI-Lernen für die Wahrscheinlichkeit dieses Schritts. Die Würfel gehören der Box: Ein Patch spielt bei jedem Abspielen und jedem Export dieselben Schritte.

## Parameter

**Root** Die Tonart, als MIDI-Note.

**Chord** Das Voicing, das die vier Basen annehmen: Minor, Major, Phrygian, Pentatonic, Dorian, Harmonic Minor, Whole Tone, Hirajoshi oder Harmonic (JI), die Reihe 4:5:6:7 in reiner Stimmung.

**Rate** Die Schrittlänge, von 1/64 bis 1/1, mit Triolen- und punktierten Werten dazwischen.

**Length** Wie viele Basen spielen, bevor der Strang von vorn beginnt, von 1 bis 32. Zwölf Sechzehnteltriolen füllen zwei Schläge; 5 oder 7 laufen gegen den Takt. Die ersten sechzehn Basen sind die, die ein Seed schon immer wachsen ließ, sodass ein Patch von vor Length klingt wie zuvor.

**Gate** Notenlänge als Bruchteil des Schritts.

**Rest** Wie viel des Strangs zu Pausen ausgedünnt wird. Die Pausen fallen nach Seed, und Rest aufzudrehen fügt derselben Linie immer nur Pausen hinzu.

**Mute** Die von Hand auf dem Streifen stummgeschalteten Schritte, ein Bit pro Schritt, bis 32. Ein stummgeschalteter Schritt erklingt nie, egal was Rest oder Mutate tun.

**Octaves** Bei 2 oder 3 springen manche Schritte für mehr Umfang eine Oktave nach oben. 1 lässt jede Base, wo sie ist.

**Mutate** Die Chance pro Takt, dass eine Base umschlägt. Null ist ein festes Riff; hoch ist rastlos.

**Velocity** Die Velocity jeder Note.

**Seed** Welcher Strang wächst. Derselbe Seed ergibt immer denselben Anfang.

**Base A** Das Intervall, das Base A über Root spielt, 0 bis 12 Halbtöne. -1 folgt dem Voicing von Chord.

**Base C** Dasselbe für Base C.

**Base G** Dasselbe für Base G.

**Base T** Dasselbe für Base T.

**SwingFollow** Mit Follow übernimmt das Pattern den Groove des Patches vom Transport statt vom Swing-Regler.

**Swing** Verzögert jeden zweiten Schritt in Richtung Triolengefühl. Wirkt nur, solange SwingFollow aus ist.

**SwingTriplets** Aus, wie voreingestellt, spielt Triolenschritte gerade, egal was Swing oder der Groove des Patches sagen. An, verzögert Swing jeden zweiten Triolenschritt so wie jedes zweite Sechzehntel.

**Chance_1 bis Chance_32** Wie oft jeder Schritt spielt, von 0 bis 100 %.

**Bank** Welcher der acht Stränge spielt, A bis H. Jede Bank behält ihre eigenen Seed, Mute, Basisintervalle und Schritt-Wahrscheinlichkeiten; Root, Chord, Rate und die Regler teilen sich alle Banken. Eine Bank, die du noch nicht benutzt hast, beginnt als Kopie der angezeigten.

## Rezept

**Acid im Wandel** Verbinde den MIDI-Ausgang mit einem Acid. Root 45, Chord Phrygian, Rate 1/16, Gate 0.5, Rest 0.3, Octaves 2, Mutate 0.2. Drück Wiedergabe und lass es ein paar Takte laufen; wenn ein Strang erscheint, der dir gefällt, setz Mutate auf null, um ihn zu behalten.

## Verwandte Organisms

Mineral, Substrate, Rhizome
