# LLM

Risponde nell'Assistente IA, scrive preset dalle parole e crea le ricette del
Sample Lab, con un server di modelli che fai girare tu, su questo computer o
su un altro della tua rete: Ollama, o un altro server che parla il formato di
chat comune, come LM Studio, llama.cpp, vLLM o Jan. È incluso in Humus ed è
attivo da subito.

## Procurati un server di modelli

- **Ollama**: installalo dalla [sua pagina](https://ollama.com/download), poi
  scarica un modello che sappia usare gli strumenti, che all'Assistente IA
  servono:

  ```
  ollama pull <model>
  ```

  La libreria di modelli di Ollama segna quelli che sanno usare gli
  strumenti.
- **Un altro server**: installalo come spiega la sua pagina, carica un modello
  che sappia usare gli strumenti e avvia il suo server.

## Configurala in Humus

1. Apri **Impostazioni ▸ Integrazioni** e premi l'ingranaggio sulla scheda
   **LLM**.
2. Scegli il **Server**: **Ollama**, o un altro server.
3. Controlla il suo **Indirizzo**: `http://localhost:11434` per Ollama, e per
   un altro server uno che finisce in `/v1`, come `http://localhost:1234/v1`.
   Premi **Prova** lì accanto: dice se il server risponde e riempie l'elenco
   **Modello**.
4. Apri l'Assistente IA (**Controllo ▸ IA generativa ▸ Assistente...**) e
   scegli un modello in **Risponde**, in alto. Nessun modello è scelto per te,
   e l'elenco mostra in grigio un modello che non sa usare gli strumenti.

## Usala

Chiedi all'Assistente IA con parole tue. La stessa scelta scrive un preset da
**Genera con l'IA** nel menu di una striscia dei preset, e crea le ricette
incluse del Sample Lab.

- **Pensa prima di rispondere** (solo Ollama) fa ragionare il modello prima
  di ogni risposta: le patch vengono meglio, e le risposte arrivano molto più
  lente. Un modello che non sa pensare lo ignora.
- **Lunghezza del contesto** è quanta conversazione il modello tiene, in
  token. L'assistente ne usa circa 8000 per le sue istruzioni e l'elenco degli
  organismi, quindi 16384 lascia spazio per lavorare. Di più occupa più
  memoria. Un altro server tiene la lunghezza con cui è stato avviato, quindi
  metti qui lo stesso numero.

Le tue parole vanno solo al server all'indirizzo che hai messo.

## Quando non funziona

- **Il punto accanto a Risponde è ambra**: il riquadro sotto dice perché, con
  il pulsante che lo risolve: il server è spento, non ha il modello o non
  risponde.
- **Modello resta vuoto dopo Prova**: il server non ha ancora un modello.
  Scaricane o caricane uno, poi premi **Ricarica** accanto a **Modello**.
- **L'assistente costruisce male le patch**: spunta **Pensa prima di
  rispondere**, o scegli un modello più grande.
- **Una conversazione lunga dimentica come è iniziata**: alza **Lunghezza del
  contesto**.
