# LLMs

Antwortet im KI-Assistenten, schreibt Presets aus Worten und macht die Rezepte
des Sample-Labs, mit einem Modellserver, den du selbst betreibst, auf diesem
Computer oder einem anderen in deinem Netz: Ollama oder ein anderer Server,
der das gängige Chat-Format spricht, etwa LM Studio, llama.cpp, vLLM oder Jan.
Er gehört zu Humus und ist von Anfang an eingeschaltet.

## Einen Modellserver holen

- **Ollama**: installiere es von [seiner Seite](https://ollama.com/download)
  und lade dann ein Modell, das Werkzeuge benutzen kann, was der
  KI-Assistent braucht:

  ```
  ollama pull <model>
  ```

  Die Modellbibliothek von Ollama markiert die Modelle, die Werkzeuge
  benutzen können.
- **Ein anderer Server**: installiere ihn so, wie seine Seite es beschreibt,
  lade ein Modell, das Werkzeuge benutzen kann, und starte seinen Server.

## In Humus einrichten

1. Öffne **Einstellungen ▸ Integrationen** und drück das Zahnrad auf der
   Karte **LLMs**.
2. Wähle den **Server**: **Ollama** oder einen anderen Server.
3. Prüfe seine **Adresse**: `http://localhost:11434` für Ollama, und für einen
   anderen Server eine, die auf `/v1` endet, etwa `http://localhost:1234/v1`.
   Drück daneben **Testen**: es sagt, ob der Server antwortet, und füllt die
   Liste **Modell**.
4. Öffne den KI-Assistenten (**Steuerung ▸ Generative KI ▸ Assistent...**)
   und wähle oben unter **Beantwortet von** ein Modell. Es wird kein Modell
   für dich gewählt, und die Liste graut ein Modell aus, das keine Werkzeuge
   benutzen kann.

## Benutzen

Bitte den KI-Assistenten in deinen eigenen Worten. Dieselbe Wahl schreibt ein
Preset über **Mit KI erzeugen** im Menü einer Preset-Leiste und macht die
eingebauten Rezepte des Sample-Labs.

- **Vor dem Antworten nachdenken** (nur Ollama) lässt das Modell vor jeder
  Antwort nachdenken: Patches werden besser, und Antworten kommen um ein
  Vielfaches langsamer. Ein Modell, das nicht nachdenken kann, übergeht es.
- **Kontextlänge** ist, wie viel von einem Gespräch das Modell behält, in
  Tokens. Der Assistent braucht etwa 8000 für seine Anweisungen und die Liste
  der Organismen, also lässt 16384 Raum zum Arbeiten. Mehr braucht mehr
  Speicher. Ein anderer Server behält die Länge, mit der er gestartet wurde,
  also stell hier dieselbe Zahl ein.

Deine Worte gehen nur an den Server unter der Adresse, die du eingestellt
hast.

## Wenn es nicht klappt

- **Der Punkt neben Beantwortet von ist bernsteinfarben**: das Banner darunter
  sagt warum, mit dem Knopf, der es behebt: der Server ist aus, hat das
  Modell nicht oder antwortet nicht.
- **Modell bleibt nach Testen leer**: der Server hat noch kein Modell. Lade
  eines, dann drück **Neu laden** neben **Modell**.
- **Der Assistent baut Patches schlecht**: kreuz **Vor dem Antworten
  nachdenken** an oder wähl ein größeres Modell.
- **Ein langes Gespräch vergisst, wie es anfing**: erhöh die **Kontextlänge**.
