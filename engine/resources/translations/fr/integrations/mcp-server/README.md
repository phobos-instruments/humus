# Serveur MCP

Permet à un client IA sur cet ordinateur de modifier le patch ouvert pendant
qu'il joue. Demande-lui avec tes propres mots et il ajoute des boîtes, des
câbles, des notes et des mixages dans Humus pendant que tu écoutes. Il est
fourni avec Humus, donc il n'y a rien à installer dans Humus.

## Obtenir un client IA

N'importe quel client IA qui parle MCP et sait joindre un serveur par son
adresse convient, qu'il tourne dans un terminal, dans une application ou dans
un éditeur de code. Installe-le comme l'explique sa page. Un client qui sait
seulement lancer un programme lui-même ne se connecte pas encore à Humus.

## La configurer dans Humus

1. Ouvre **Réglages ▸ Intégrations**. Le **Serveur MCP** est intégré et listé
   en premier.
2. Appuie sur l'interrupteur à droite de sa carte pour l'activer. La ligne en
   dessous dit **À l'écoute sur** et l'adresse, qui est
   `http://127.0.0.1:9178/mcp` sauf si tu changes son **Port**.
3. Appuie sur **Copier l'adresse** et ajoute l'adresse à ton client, là où il
   ajoute un serveur MCP par son adresse. La page
   [Clients IA](https://humus.art/docs/guide/mcp) du guide donne la commande
   pour les clients qu'elle connaît.

## L'utiliser

Demande au client avec tes propres mots : « ajoute une basse et mets-la dans
la console », « écris huit mesures qui collent à la batterie », « coupe le
pad, mets la basse en solo ». Il le fait dans Humus pendant que la musique
joue. Chaque demande qui modifie le patch est un pas de **Édition ▸
Annuler**, quoi qu'elle ait touché, et le client peut aussi demander à Humus
d'annuler.

Le serveur ne répond qu'aux programmes de cet ordinateur, jamais au réseau, et
une page web ne peut pas le joindre. Humus n'envoie rien nulle part : ton
client parle à son propre modèle comme il le fait toujours. Le plug-in Humus
dans un autre logiciel de musique n'a pas de serveur MCP.

## Quand ça ne marche pas

- **Pas à l'écoute : le port est utilisé par une autre app** : appuie sur la
  roue dentée de sa carte et choisis un autre **Port**. Le serveur s'y
  déplace, et ton client a besoin de la nouvelle adresse.
- **Le client n'arrive pas à se connecter** : vérifie que le serveur est
  activé, et que l'adresse dans le client est celle que **Copier l'adresse** a
  donnée, `/mcp` compris.
