# Matrix

Eine Schaltmatrix, die jeden ihrer Eingänge an jeden ihrer Ausgänge leitet, mit einer Blende bei jedem Umschalten.

Damit leitest du Signale live um, ohne das Patch neu zu verkabeln. Inputs und Outputs oben im Panel legen fest, wie viele Eingänge und Ausgänge sie hat, je 1 bis 16, und eine Änderung behält jede Zelle, die noch hineinpasst; Patches mit 4x4Matrix, 8x8Matrix oder 16x16Matrix öffnen sich darin unverändert. Jede Zelle verbindet einen Eingang mit einem Ausgang. Mehrere Eingänge, die auf einen Ausgang geschaltet sind, werden gemischt, und ein Eingang kann mehrere Ausgänge gleichzeitig speisen. Schaltest du eine Zelle an, wird die Verbindung über FadeTime eingeblendet, schaltest du sie aus, wird sie ausgeblendet, sodass Umschalten nie klickt. Verbinde Player oder Synths mit den Eingängen und Effekte oder einen Mixer mit den Ausgängen.

## Parameter

**FadeTime** Zeit in Millisekunden, in der eine Verbindung ein- oder ausgeblendet wird, nachdem sich ihre Zelle geändert hat. Halte sie kurz, um sauber umzuschalten, oder verlängere sie, um von einer Route zur nächsten überzublenden.

**Gate_1_1** Verbindet Eingang 1 mit Ausgang 1, solange es an ist, und so weiter für jedes Paar aus Eingang und Ausgang bis zur Größe der Matrix. Weise Zellen MIDI-Noten oder dem Metapad zu, um Routen in der Performance umzuschalten.

## Rezept

**Effektwähler** Verbinde eine Quelle mit Eingang 1 und drei verschiedene Effekte mit den Ausgängen 1 bis 3, dann diese Effekte mit einem Mixer. Stell FadeTime auf 300 und schalte Gate_1_1 an. Schaltest du Gate_1_2 an und Gate_1_1 aus, blendet die Quelle vom ersten Effekt zum zweiten über.

## Verwandte Organisms

Mixer, Bus, Crossfader
