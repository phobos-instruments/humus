# Esempio (JavaScript)

L'integrazione d'esempio scritta in JavaScript, per Node.js. Crea un tono di
prova per uno slot audio, descrive un box e adatta il tempo a una durata.
Copiala per cominciare la tua; `main.js` si spiega riga per riga. La stessa in
Python è l'integrazione **Esempio**.

## Cosa ti serve

Node.js 18 o successivo, da [nodejs.org](https://nodejs.org/).

## Configurala in Humus

1. Apri **Impostazioni ▸ Integrazioni**, scegli **Installa da file...** e
   seleziona lo `.zip` di questa integrazione. Leggi cosa dice la finestra e
   premi **Installa**.
2. Premi l'interruttore a destra della sua scheda per attivarla. La sua scheda
   trova Node.js, oppure chiede dov'è: premi l'ingranaggio e sceglilo in
   **Node.js**.

## Usala

- Fai clic destro su uno slot audio e scegli **Esempio (JavaScript) ▸ Crea un
  tono di prova...**, scegli una nota, una durata e una forma, e il tono arriva
  nello slot. Il livello del tono è in **Tono di prova** in **Impostazioni ▸
  Audio**, e nel suo ingranaggio.
- Fai clic destro su un box e scegli **Esempio (JavaScript) ▸ Descrivi questo
  box**: dice cos'è il box e quanti controlli ha.
- Fai clic destro sul canvas e scegli **Esempio (JavaScript) ▸ Adatta il tempo
  a una durata...**: il tempo cambia perché un certo numero di battute duri un
  certo numero di secondi.

## Scrivine una tua partendo da qui

[Scrivine una tua](https://humus.art/docs/guide/integrations#write-your-own),
nella guida, dice cosa contiene l'`integration.json` di un'integrazione e come
Humus parla al suo programma. `humus-integration.js` è la piccola libreria che
parla quella conversazione al posto tuo.

Da una build dei sorgenti di Humus, `hum integration check <folder>` dice cosa
non va in una cartella, e `hum integration run <folder> <command>` esegue uno
dei suoi comandi su una patch usa e getta, senza toccare le tue impostazioni o
le tue patch:

```
hum integration run integrations/sample-node make-tone --input '{"note": "C4"}'
```

Dai alla tua integrazione un `README.md` come questo: Humus lo mostra dal
pulsante **Leggimi** della sua finestra di installazione e della sua **i**.
