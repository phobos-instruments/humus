# Esempio

Una piccola integrazione da cui imparare, scritta in Python. Crea un tono di
prova per uno slot audio, descrive un box e adatta il tempo a una durata.
Copiala per cominciare la tua; `main.py` si spiega riga per riga.

## Cosa ti serve

Python 3, che c'è già sulla maggior parte dei computer. Se il tuo non ce l'ha,
prendilo da [python.org](https://www.python.org/downloads/).

## Configurala in Humus

1. Apri **Impostazioni ▸ Integrazioni**, scegli **Installa da file...** e
   seleziona lo `.zip` di questa integrazione. Leggi cosa dice la finestra e
   premi **Installa**.
2. Premi l'interruttore a destra della sua scheda per attivarla. La sua scheda
   trova Python, oppure dice **Scegli dov'è Python**.

## Usala

- Fai clic destro su uno slot audio e scegli **Esempio ▸ Crea un tono di
  prova...**, scegli una nota, una durata e una forma, e il tono arriva nello
  slot. Il livello del tono è in **Tono di prova** in **Impostazioni ▸ Audio**,
  e nel suo ingranaggio.
- Fai clic destro su un box e scegli **Esempio ▸ Descrivi questo box**: dice
  cos'è il box e quanti controlli ha.
- Fai clic destro sul canvas e scegli **Esempio ▸ Adatta il tempo a una
  durata...**: il tempo cambia perché un certo numero di battute duri un certo
  numero di secondi.

## Scrivine una tua partendo da qui

[Scrivine una tua](https://humus.art/docs/guide/integrations#write-your-own),
nella guida, dice cosa contiene l'`integration.json` di un'integrazione e come
Humus parla al suo programma. `humus_integration.py` è la piccola libreria che
parla quella conversazione al posto tuo.

Da una build dei sorgenti di Humus, `hum integration check <folder>` dice cosa
non va in una cartella, e `hum integration run <folder> <command>` esegue uno
dei suoi comandi su una patch usa e getta, senza toccare le tue impostazioni o
le tue patch:

```
hum integration run integrations/sample make-tone
```

Dai alla tua integrazione un `README.md` come questo: Humus lo mostra dal
pulsante **Leggimi** della sua finestra di installazione e della sua **i**.
