# VideoMix

Ein Videomixer für zwei bis acht Quellen, aufgebaut wie ein DJ-Mixer: ein Fader pro Kanal, ein Crossfader zwischen zwei Seiten und ein Cue, um den nächsten Clip anzusehen, bevor er rausgeht.

Inputs legt fest, wie viele Quellen es annimmt. Jeder Kanal hat einen Fader, einen Schalter, der ihn auf Seite A, Seite B oder Thru legt, und die Tasten M und S. Die Kanäle auf Seite A mischen sich zu einem Bild, die auf Seite B zu einem zweiten, und der Crossfader blendet von A nach B. Thru-Kanäle umgehen den Crossfader und kommen neben ihm ins Bild, sodass nur ihr eigener Fader bestimmt, wie viel man von ihnen sieht. Jeder Fader bringt seinen Kanal ins Bild, und wenn die Fader zusammen mehr als ein volles Bild ergeben, teilen sich die Kanäle es nach ihren Fadern: Zwei Kanäle mit vollem Fader auf einer Seite zeigen je die Hälfte, und ein Thru-Kanal mit vollem Fader neben einer vollen Überblendung nimmt das halbe Bild. Unter einem vollen Bild blendet ein Fader seinen Kanal nach Schwarz.

M nimmt einen Kanal vom Mix-Ausgang, und S lässt dort nur die Kanäle im Solo durch, wie bei Mixer: Ein stummer Kanal bleibt auch im Solo stumm, Alt-Klick auf ein M oder S stellt alle gleich, und Cmd-Klick (Strg-Klick) auf ein S lässt nur diesen Kanal durch. Cue zeigt einen stummen Kanal trotzdem, damit du ihn vorbereiten kannst, bevor du ihn zurückholst.

Jede Größe beginnt fertig zum Mischen aufgeteilt. Bis zu vier Eingängen liegt der erste Kanal auf A und der letzte auf B, die dazwischen auf Thru (A B, A T B, A T T B); ab fünf liegt die Hälfte der Kanäle auf jeder Seite, der mittlere auf Thru, wenn die Anzahl ungerade ist, also sind acht vier auf A und vier auf B. Der erste Kanal jeder Seite beginnt mit dem Fader oben, die übrigen unten, damit der Crossfader sofort funktioniert. Eine Änderung von Inputs lässt jedem Kanal seine Seite, seinen Fader und seine Tasten, wie du sie eingestellt hattest, und auch Crossfader und Curve; ein hinzugefügter Kanal beginnt dort, wo ein neuer Mixer dieser Größe ihn hat.

Cue ist der Kopfhörer des VJs. Drück es auf einem Kanal, und der zweite Ausgang, Cue, zeigt diesen Kanal in voller Stärke, egal was sein Fader und der Crossfader sagen, damit du in einem Clip die richtige Stelle findest, bevor du ihn reinholst. Sind mehrere Kanäle im Cue, liegen sie der Reihe nach übereinander, und ist keiner drin, zeigt Cue dasselbe Bild wie Mix, der Hauptausgang. Verbinde Mix mit dem VideoOut am Projektor und Cue mit einem zweiten VideoOut auf deinem eigenen Bildschirm.

## Parameter

**Inputs** Wie viele Quellen, von 2 bis 8. Kabel bleiben an ihren Eingängen, wenn du die Anzahl änderst; ein Kabel an einem Eingang, den die neue Größe nicht hat, wandert auf einen freien oder fällt weg. Jeder Kanal behält seine Seite, seinen Fader und seine Tasten, und ein hinzugefügter Kanal beginnt dort, wo ein neuer Mixer dieser Größe ihn hat.

**Level 1 to 8** Die Kanalfader: wie viel vom Bild jeder Kanal bringt.

**Side 1 to 8** A, B oder Thru (T, wo die Kanäle schmal sind): auf welcher Seite des Crossfaders der Kanal spielt, oder Thru, um am Crossfader vorbeizugehen.

**Cue 1 to 8** Schickt den Kanal vor seinem Fader auf den Cue-Ausgang.

**Mute 1 to 8** Nimmt den Kanal vom Mix-Ausgang. Cue zeigt ihn trotzdem.

**Solo 1 to 8** Solange ein Kanal im Solo ist, kommen nur die Kanäle im Solo am Mix-Ausgang an. Ein stummer Kanal bleibt auch im Solo stumm.

**Fade** Der Crossfader. 0 ist ganz Seite A, 1 ist ganz Seite B, und dazwischen liegt eine Überblendung, die Curve formt. Ein neuer Mixer beginnt in der Mitte.

**Cut A, Cut B** Halt einen gedrückt, damit der Crossfader bis zum Loslassen auf seine Seite springt, für einen harten Schnitt; halt beide, um in der Mitte zu bleiben.

**Curve** Der Überblendverlauf, derselbe Regler wie bei Crossfader. Bei 0 ist er linear, also stehen auf halbem Weg beide Seiten auf halber Helligkeit, und das Bild wird dunkler. Höhere Werte halten jede Seite länger hell; zwei Drittel ist die Equal-Power-Kurve, und 1 ist die harte Variante.

## Rezept

**Wechsel im Takt** Verbinde einen VideoPlayer mit Eingang 1, ein CameraIn mit Eingang 2 und den Ausgang mit einem VideoOut. Stell Curve auf zwei Drittel und füge einen LFO hinzu, dann rechtsklicke auf Fade, wähle Steuern mit und nimm den LFO, und stell den LFO auf Sync mit 8 Schlägen und Rechteckwelle, damit die Quellen mit dem Takt wechseln.

**Zwei Decks und ein Monitor** Stell Inputs auf 4 und verbinde zwei VideoPlayer mit den Kanälen 1 und 4, die Decks auf A und B, und einen dritten VideoPlayer mit einem Logo oder ein CameraIn mit Kanal 2 auf Thru. Verbinde Mix mit dem VideoOut am Projektor und Cue mit einem VideoOut auf dem Bildschirm deines Laptops. Hol das Deck, das du als Nächstes willst, ins Cue, such seine Stelle und schieb dann den Crossfader auf seine Seite; schieb Kanal 2 hoch, wenn das Logo mit ins Bild soll.

## Verwandte Organisms

Crossfader, Lumen, VideoPlayer, VideoOut
