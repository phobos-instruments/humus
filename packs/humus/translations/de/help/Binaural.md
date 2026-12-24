# Binaural

Lässt jeden Klang zwischen deinen Ohren schweben.

Jedes Ohr bekommt seine eigene Frequenzverschiebung: Das linke wird um den halben Spread gesenkt und das rechte um den halben angehoben, sodass jeder Teilton des Klangs von einem Ohr zum anderen genau Spread Hertz auseinanderliegt. Im Kopfhörer hören beide Ohren einen einzigen Klang, der in diesem Tempo schwebt, kreist oder flattert, ob Sinus, Pad oder ganzer Mix. Es addiert zu allem dieselbe Zahl Hertz, statt die Tonhöhe zu ändern, also wird nichts in Körner zerlegt oder gedehnt, und der Klang bleibt sauber.

Zu Mono gemischt, mit dem Mono-Knopf oder über Lautsprecher, die beide Ohren verschmelzen, wird die Schwebung zu einem Wabern der Lautstärke im selben Tempo. Am deutlichsten wirkt es auf Töne unter etwa 1000 Hz; auf hellem oder rauschendem Material ist es eher ein Wirbel als eine Schwebung. Jedes Ohr verschiebt sich um den halben Spread, was auf einem hohen Ton nichts ausmacht, auf tiefem Bass aber bei großem Spread als Verstimmung zu hören sein kann.

## Parameter

**Spread** Wie viele Hertz die beiden Ohren auseinanderliegen. Positiv hebt das rechte Ohr, negativ das linke, und der Wirbel dreht sich andersherum; 0 lässt den Klang durch. Unter etwa 2 Hz wandert das Bild langsam; von etwa 4 bis 30 Hz schwebt es. Doppelklick auf den Fader, um einen genauen Wert einzutippen.

**Range** Wie fein die Schritte des Faders sind und wie weit er zu jeder Seite von 0 reicht: Hundertstel Hertz bis 1 Hz, Zehntel bis 10 Hz, ganze Hertz bis 100 Hz oder Zehnerschritte bis 1000 Hz. Wählst du einen anderen Bereich, bleibt der Fader, wo er ist, und Spread skaliert mit, also werden 6 Hz einen Bereich höher zu 60 Hz. Ab etwa 40 Hz hören die beiden Ohren auf zu schweben und werden zu zwei verschiedenen Klängen, von einer breiten Verstimmung bis zu einer metallischen Spaltung. Spread geht nie über den gewählten Bereich hinaus.

**Mono** Mischt beide Ohren nach der Verschiebung zusammen. Aus behält jedes Ohr seine eigene Frequenz, für den Kopfhörer; an bekommen beide Ohren die Mischung, und der Klang wabert Spread-mal pro Sekunde bis zur Stille, auch über Lautsprecher.

## Rezept

**Schwebender Sinus** Verbinde einen TestGen mit Binaural bei Spread 6, hör im Kopfhörer, und ein stehender Ton schwebt sechsmal pro Sekunde. Zieh Spread auf 0.3 für eine langsame Drehung.

**Kreisendes Pad** Verbinde ein gehaltenes Rhizome-Pad bei Spread 1.5, und der Akkord wandert um deinen Kopf, ohne seine Stimmung zu ändern.

**Wabern über Lautsprecher** Schalte Mono an bei Spread 4, und ein gehaltener Ton wabert viermal pro Sekunde aus jedem Lautsprecher.
