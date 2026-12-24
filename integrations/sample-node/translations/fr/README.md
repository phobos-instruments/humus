# Exemple (JavaScript)

L'intégration d'exemple écrite en JavaScript, pour Node.js. Elle crée un son
de test pour un emplacement de son, décrit une boîte et ajuste le tempo à une
durée. Copie-la pour commencer la tienne ; `main.js` s'explique ligne par
ligne. La même en Python est l'intégration **Exemple**.

## Ce qu'il te faut

Node.js 18 ou plus récent, sur [nodejs.org](https://nodejs.org/).

## La configurer dans Humus

1. Ouvre **Réglages ▸ Intégrations**, choisis **Installer depuis un
   fichier...** et sélectionne le `.zip` de cette intégration. Lis ce que dit
   la fenêtre et appuie sur **Installer**.
2. Appuie sur l'interrupteur à droite de sa carte pour l'activer. Sa carte
   trouve Node.js, ou demande où il se trouve : appuie sur la roue dentée et
   choisis-le dans **Node.js**.

## L'utiliser

- Fais un clic droit sur un emplacement de son et choisis **Exemple
  (JavaScript) ▸ Créer un son de test...**, choisis une note, une durée et une
  forme, et le son arrive dans l'emplacement. Le niveau du son est dans
  **Son de test** de **Réglages ▸ Audio**, et dans sa roue dentée.
- Fais un clic droit sur une boîte et choisis **Exemple (JavaScript) ▸ Décrire
  cette boîte** : elle dit ce qu'est la boîte et combien de contrôles elle a.
- Fais un clic droit sur le canevas et choisis **Exemple (JavaScript) ▸
  Ajuster le tempo à une durée...** : le tempo change pour qu'un nombre de
  mesures dure un nombre de secondes.

## Écrire la tienne à partir d'elle

[Écrire la tienne](https://humus.art/docs/guide/integrations#write-your-own),
dans le guide, dit ce que contient l'`integration.json` d'une intégration et
comment Humus parle à son programme. `humus-integration.js` est la petite
bibliothèque qui tient cette conversation pour toi.

Depuis une compilation des sources de Humus, `hum integration check <folder>`
dit ce qui ne va pas dans un dossier, et `hum integration run <folder>
<command>` lance une de ses commandes sur un patch jetable, sans toucher à tes
propres réglages ni à tes patchs :

```
hum integration run integrations/sample-node make-tone --input '{"note": "C4"}'
```

Donne à ton intégration un `README.md` comme celui-ci : Humus l'affiche depuis
le bouton **Lisez-moi** de sa fenêtre d'installation et de son **i**.
