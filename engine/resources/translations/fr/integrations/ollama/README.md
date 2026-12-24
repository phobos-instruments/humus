# LLM

Répond dans l'Assistant IA, écrit des presets à partir de mots et crée les
recettes du Sample Lab, avec un serveur de modèles que tu fais tourner, sur
cet ordinateur ou sur un autre de ton réseau : Ollama, ou un autre serveur qui
parle le format de chat courant, comme LM Studio, llama.cpp, vLLM ou Jan. Il
est fourni avec Humus et activé dès le départ.

## Obtenir un serveur de modèles

- **Ollama** : installe-le depuis [sa page](https://ollama.com/download), puis
  télécharge un modèle qui sait utiliser des outils, ce dont l'Assistant IA a
  besoin :

  ```
  ollama pull <model>
  ```

  La bibliothèque de modèles d'Ollama marque ceux qui savent utiliser des
  outils.
- **Un autre serveur** : installe-le comme l'explique sa page, charge un
  modèle qui sait utiliser des outils et lance son serveur.

## La configurer dans Humus

1. Ouvre **Réglages ▸ Intégrations** et appuie sur la roue dentée de la carte
   **LLM**.
2. Choisis le **Serveur** : **Ollama**, ou un autre serveur.
3. Vérifie son **Adresse** : `http://localhost:11434` pour Ollama, et pour un
   autre serveur une adresse qui finit par `/v1`, comme
   `http://localhost:1234/v1`. Appuie sur **Tester** à côté : il dit si le
   serveur répond et remplit la liste **Modèle**.
4. Ouvre l'Assistant IA (**Contrôle ▸ IA générative ▸ Assistant...**) et
   choisis un modèle sous **Répondu par**, en haut. Aucun modèle n'est choisi
   à ta place, et la liste grise un modèle qui ne sait pas utiliser d'outils.

## L'utiliser

Demande à l'Assistant IA avec tes propres mots. Le même choix écrit un preset
depuis **Générer avec l'IA** dans le menu d'une bande de presets, et crée les
recettes intégrées du Sample Lab.

- **Réfléchir avant de répondre** (Ollama seulement) fait réfléchir le modèle
  avant chaque réponse : les patchs sont meilleurs, et les réponses arrivent
  plusieurs fois plus lentement. Un modèle qui ne sait pas réfléchir l'ignore.
- **Longueur du contexte** est la part d'une conversation que le modèle
  garde, en tokens. L'assistant en utilise environ 8000 pour ses instructions
  et la liste des organismes, donc 16384 laisse de la place pour travailler.
  Plus prend plus de mémoire. Un autre serveur garde la longueur avec laquelle
  il a été lancé, alors mets ici le même nombre.

Tes mots vont seulement au serveur à l'adresse que tu as mise.

## Quand ça ne marche pas

- **Le point à côté de Répondu par est ambre** : le bandeau en dessous dit
  pourquoi, avec le bouton qui règle le problème : le serveur est éteint,
  n'a pas le modèle ou ne répond pas.
- **Modèle reste vide après Tester** : le serveur n'a pas encore de modèle.
  Télécharges-en ou charges-en un, puis appuie sur **Recharger** à côté de
  **Modèle**.
- **L'assistant construit mal les patchs** : coche **Réfléchir avant de
  répondre**, ou choisis un modèle plus grand.
- **Une longue conversation oublie son début** : augmente **Longueur du
  contexte**.
