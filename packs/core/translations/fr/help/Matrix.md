# Matrix

Une matrice de commutation qui envoie n'importe laquelle de ses entrées vers n'importe laquelle de ses sorties, avec un fondu à chaque commutation.

Utilise-la pour réacheminer des signaux en direct sans recâbler le patch. Inputs et Outputs, en haut de son panneau, fixent son nombre d'entrées et de sorties, de 1 à 16 chacun, et les changer garde chaque case qui tient encore ; les patchs qui utilisent 4x4Matrix, 8x8Matrix ou 16x16Matrix s'y ouvrent tels qu'ils étaient. Chaque case relie une entrée à une sortie. Plusieurs entrées commutées sur une même sortie sont mélangées, et une entrée peut alimenter plusieurs sorties à la fois. Activer une case fait apparaître la connexion en fondu sur la durée de FadeTime, et la désactiver la fait disparaître en fondu : la commutation ne claque donc jamais. Câble des lecteurs ou des synthés sur les entrées, et des effets ou un Mixer sur les sorties.

## Paramètres

**FadeTime** Durée en millisecondes du fondu d'entrée ou de sortie d'une connexion après le changement de sa case. Garde-la courte pour commuter proprement, ou allonge-la pour passer en douceur d'un routage au suivant.

**Gate_1_1** Relie l'entrée 1 à la sortie 1 tant qu'il est activé, et ainsi de suite pour chaque paire entrée-sortie jusqu'à la taille de la matrice. Assigne les cases à des notes MIDI ou au Metapad pour changer de routage en live.

## Recette

**Sélecteur d'effets** Câble une source sur l'entrée 1 et trois effets différents sur les sorties 1 à 3, puis ces effets vers un Mixer. Règle FadeTime sur 300 et active Gate_1_1. Activer Gate_1_2 et désactiver Gate_1_1 fait passer la source du premier effet au second en fondu enchaîné.

## Organisms associés

Mixer, Bus, Crossfader
