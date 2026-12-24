# Beispiel (JavaScript)

Die Beispiel-Integration in JavaScript, für Node.js. Sie macht einen Testton
für einen Sound-Slot, beschreibt eine Box und passt das Tempo an eine Länge
an. Kopier sie, um deine eigene anzufangen; `main.js` erklärt sich Zeile für
Zeile. Dieselbe in Python ist die Integration **Beispiel**.

## Was du brauchst

Node.js 18 oder neuer, von [nodejs.org](https://nodejs.org/).

## In Humus einrichten

1. Öffne **Einstellungen ▸ Integrationen**, wähle **Aus Datei
   installieren...** und such die `.zip`-Datei dieser Integration aus. Lies,
   was das Fenster sagt, und drück **Installieren**.
2. Drück den Schalter rechts auf ihrer Karte, um sie einzuschalten. Ihre Karte
   findet Node.js, oder sie fragt, wo es liegt: drück das Zahnrad und wähle es
   unter **Node.js**.

## Benutzen

- Klick mit rechts auf einen Sound-Slot und wähle **Beispiel (JavaScript) ▸
  Testton machen...**, wähle eine Note, eine Länge und eine Form, und der Ton
  landet im Slot. Der Pegel des Tons steht unter **Testton** in
  **Einstellungen ▸ Audio**, und in ihrem Zahnrad.
- Klick mit rechts auf eine Box und wähle **Beispiel (JavaScript) ▸ Diese Box
  beschreiben**: sie sagt, was die Box ist und wie viele Regler sie hat.
- Klick mit rechts auf die Arbeitsfläche und wähle **Beispiel (JavaScript) ▸
  Tempo an eine Länge anpassen...**: das Tempo ändert sich so, dass eine Zahl
  von Takten eine Zahl von Sekunden dauert.

## Deine eigene daraus schreiben

[Eine eigene schreiben](https://humus.art/docs/guide/integrations#write-your-own)
im Handbuch sagt, was in der `integration.json` einer Integration steht und
wie Humus mit ihrem Programm spricht. `humus-integration.js` ist die kleine
Bibliothek, die dieses Gespräch für dich führt.

Aus einem Build der Humus-Quellen sagt `hum integration check <folder>`, was in
einem Ordner nicht stimmt, und `hum integration run <folder> <command>` führt
einen ihrer Befehle auf einem Wegwerf-Patch aus, ohne deine eigenen
Einstellungen oder Patches anzufassen:

```
hum integration run integrations/sample-node make-tone --input '{"note": "C4"}'
```

Gib deiner Integration eine `README.md` wie diese: Humus zeigt sie über den
Knopf **Liesmich** in ihrem Installationsfenster und in ihrem **i**.
