# Lumen

Ein Shader-Compositor, der das Audio malt, das er hört, und Videoebenen darunter stapelt.

Schick Audio in seine zwei Eingänge, und die Szene zeichnet dazu; verbinde seinen Videoausgang mit einem VideoOut, um sie zu sehen, so wie ein Synth ein SoundOut braucht, um gehört zu werden. Scene nimmt eine Fragment-Shader-Datei und lädt sie neu, sobald sich die Datei auf der Festplatte ändert; bleibt es leer, läuft die eingebaute Szene. Shader lesen das Audio als Pegel, Bänder, Schlag, Tempo, eine Wellenform-Textur und eine Spektrum-Textur, und die eigenen Regler der Szene erscheinen unter Lumens oberer Reihe, jede Gruppe der Szene in ihrem eigenen Rahmen nebeneinander, mit Pfeilen am rechten Rand zum Umblättern, wenn nicht alle hineinpassen, und jeder Regler mit seinem eigenen Namen: die Regler eines Szenenordners, die Eingänge einer ISF-Datei und die Uniforms, die ein einfacher Shader für sich selbst erklärt. Eine Szene kann auch die Videoebenen unter ihr und ihren eigenen letzten Frame lesen und so als Feedback-Effekt arbeiten: Die mitgelieferte Szene hallucination träumt über alles, was du hineinschickst. Die vier Videoeingänge nehmen Ebenen von VideoPlayer, VideoPad, CameraIn oder VideoTrack, von unten nach oben gestapelt, und die Szene schwebt mit SceneOpacity und SceneBlend darüber. Deckkraft und Blendmodus jeder Ebene liegen beim Organism, das sie speist.

## Parameter

**Scene** Die Shader-Datei, die laufen soll: .frag, .fs, .glsl oder .fsh. Bleibt es leer, läuft die eingebaute Szene, deren acht Regler, rings, waves, petals, spin, zoom, hue, colour und flash, in einer Reihe stehen, und Änderungen an der Datei werden während der Wiedergabe neu geladen. Szenen können in der älteren oder der neueren Shading-Sprache geschrieben sein, mit switch, Ganzzahlrechnung, texelFetch und textureSize. Eine Szene kann auch ein Ordner mit main.glsl sein, mit einer scene.json für ihre Regler, Durchgänge, Bilder und Übergänge; eine #include-Zeile findet ihre Datei neben der Szene oder in einem lib-Ordner in jedem Ordner darüber, und Übergänge bewegen sich alle vier Takte, die gestuften zu ihrem nächsten Wert, die weichen gleitend zu einer neuen Stelle. Eine script.js neben main.glsl läuft in jedem Bild: Sie liest die Regler und den Klang beim Namen und setzt die Werte der Szene, und bleibt sie an einem Fehler stehen, nennt eine Karte die Szene und den Fehler, während der Shader weiterzeichnet. Ein Szenenordner, der auf ein Bild zeichnet, zeichnet auf das, was über die Videoeingänge unter Lumen liegt, alle zusammen, wie sie sich stapeln, und ein leerer Eingang zählt als kein Bild. Eine Szene, die sich nicht übersetzen lässt, zeichnet nichts, und eine Karte nennt sie mit dem ersten Fehler; Kopieren auf der Karte nimmt das ganze Protokoll mit.

**Brightness** Der Gesamtausgangspegel der Szene.

**Speed** Wie schnell die eigene Uhr der Szene läuft. 0 friert sie ein; 2 läuft doppelt so schnell.

**Knob1** bis **Knob4** Werte, die eine für Humus geschriebene Szene beim Namen liest, und dann unter ihren Reglern zu sehen. Ein Patch, der gespeichert wurde, bevor Szenen eigene Regler hatten, behält die ersten vier Werte seiner Szene auf diesen Knöpfen, bis Lumens Regler gezeigt werden.

**Control1** bis **Control32** Die eigenen Regler der Szene, in der Reihenfolge, in der die Szene sie aufführt: ein Fader, Schalter, Taster oder Menü belegt einen, ein Pad zwei und eine Farbe drei, und ein Regler nach dem zweiunddreißigsten behält seinen Startwert. Eine Szene zu wählen setzt sie auf die Startwerte der Szene. Jeder Knopf zeigt den Wert, den die Szene liest, zwischen dem niedrigsten und dem höchsten, den die Szene ihm gibt, und lässt sich zuweisen, anlernen und automatisieren wie jeder andere. Random würfelt sie alle außer den Tastern, die bleiben, wo sie sind.

**SceneOpacity** Wie stark die Szene über den Videoebenen darunter zu sehen ist.

**SceneBlend** Over legt die Szene über die Videoebenen. Add addiert sie zu ihnen, sodass die dunklen Teile der Szene verschwinden und die hellen leuchten.

## Rezept

**Audioreaktives Overlay** Schick die Master-Summe in beide Audioeingänge und einen VideoPlayer in den ersten Videoeingang. Lass Scene leer, stell SceneBlend auf Add und SceneOpacity auf 0.5 und leg dann einen Follower vom Kick auf Brightness, damit die Szene mit jedem Schlag aufblitzt. Verbinde den Ausgang mit einem VideoOut und öffne es über das Menü Videoausgänge.

## Verwandte Organisms

VideoPlayer, VideoMix, VideoOut
