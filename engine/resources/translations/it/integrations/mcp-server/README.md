# Server MCP

Permette a un client IA su questo computer di cambiare la patch aperta mentre
suona. Chiediglielo con parole tue e aggiunge box, cavi, note e mix in Humus
mentre ascolti. È incluso in Humus, quindi in Humus non c'è niente da
installare.

## Procurati un client IA

Va bene qualsiasi client IA che parli MCP e sappia raggiungere un server dal
suo indirizzo, che giri in un terminale, in un'app o in un editor di codice.
Installalo come spiega la sua pagina. Un client che sa solo avviare da sé un
programma non si collega ancora a Humus.

## Configurala in Humus

1. Apri **Impostazioni ▸ Integrazioni**. Il **Server MCP** è integrato ed è
   il primo dell'elenco.
2. Premi l'interruttore a destra della sua scheda per attivarlo. La riga sotto
   dice **In ascolto su** e l'indirizzo, che è `http://127.0.0.1:9178/mcp` a
   meno che tu non cambi la sua **Porta**.
3. Premi **Copia indirizzo** e aggiungi l'indirizzo al tuo client, dove
   aggiunge un server MCP dal suo indirizzo. La pagina
   [Client IA](https://humus.art/docs/guide/mcp) della guida ha il comando per
   i client che conosce.

## Usala

Chiedi al client con parole tue: "aggiungi un basso e mettilo nel mixer",
"scrivi otto battute che stiano sulla batteria", "metti in muto il pad, solo
il basso". Lo fa in Humus mentre la musica suona. Ogni richiesta che cambia la
patch è un passo di **Modifica ▸ Annulla**, per quanto tocchi, e anche il
client può chiedere a Humus di annullare.

Il server risponde solo ai programmi su questo computer, mai alla rete, e una
pagina web non può raggiungerlo. Humus non manda niente da nessuna parte: il
tuo client parla al suo modello come fa sempre. Il plugin di Humus dentro
altri software musicali non ha un server MCP.

## Quando non funziona

- **Non in ascolto: la porta è usata da un'altra app**: premi l'ingranaggio
  della sua scheda e scegli un'altra **Porta**. Il server si sposta lì, e il
  tuo client ha bisogno del nuovo indirizzo.
- **Il client non riesce a collegarsi**: controlla che il server sia attivo e
  che l'indirizzo nel client sia quello dato da **Copia indirizzo**, `/mcp`
  compreso.
