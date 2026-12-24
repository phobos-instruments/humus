# MCP-Server

Lässt einen KI-Client auf diesem Computer den offenen Patch ändern, während er
spielt. Bitte ihn in deinen eigenen Worten, und er fügt in Humus Boxen, Kabel,
Noten und Mischungen hinzu, während du zuhörst. Er gehört zu Humus, daher gibt
es in Humus nichts zu installieren.

## Einen KI-Client holen

Jeder KI-Client, der MCP spricht und einen Server über seine Adresse erreichen
kann, passt, ob er in einem Terminal, in einer App oder in einem Code-Editor
läuft. Installiere ihn so, wie seine Seite es beschreibt. Ein Client, der nur
selbst ein Programm starten kann, verbindet sich noch nicht mit Humus.

## In Humus einrichten

1. Öffne **Einstellungen ▸ Integrationen**. Der **MCP-Server** ist eingebaut
   und steht an erster Stelle.
2. Drück den Schalter rechts auf seiner Karte, um ihn einzuschalten. Die Zeile
   darunter zeigt **Hört auf** und die Adresse, die
   `http://127.0.0.1:9178/mcp` ist, solange du seinen **Port** nicht änderst.
3. Drück **Adresse kopieren** und trag die Adresse in deinem Client dort ein,
   wo er einen MCP-Server über seine Adresse hinzufügt. Die Seite
   [KI-Clients](https://humus.art/docs/guide/mcp) im Handbuch hat den Befehl
   für die Clients, die sie kennt.

## Benutzen

Bitte den Client in deinen eigenen Worten: „füg einen Bass hinzu und leg ihn
ins Mischpult“, „schreib acht Takte, die zum Schlagzeug passen“, „schalte das
Pad stumm, den Bass solo“. Er tut es in Humus, während die Musik spielt. Jede
Bitte, die den Patch ändert, ist ein Schritt von **Bearbeiten ▸ Widerrufen**,
egal wie viel sie berührt hat, und der Client kann Humus auch um Widerrufen
bitten.

Der Server antwortet nur Programmen auf diesem Computer, nie dem Netz, und
eine Webseite kann ihn nicht erreichen. Humus schickt nichts irgendwohin: dein
Client spricht mit seinem eigenen Modell wie immer. Das Humus-Plugin in
anderer Musiksoftware hat keinen MCP-Server.

## Wenn es nicht klappt

- **Hört nicht: der Port wird von einer anderen App benutzt**: drück das
  Zahnrad auf seiner Karte und wähle einen anderen **Port**. Der Server zieht
  dorthin um, und dein Client braucht die neue Adresse.
- **Der Client kann sich nicht verbinden**: prüfe, ob der Server eingeschaltet
  ist und ob die Adresse im Client die ist, die **Adresse kopieren** gegeben
  hat, `/mcp` eingeschlossen.
