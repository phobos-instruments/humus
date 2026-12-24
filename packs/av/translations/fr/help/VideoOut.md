# VideoOut

La fenêtre ou l'écran par où l'image quitte le patch.

Le jumeau vidéo de SoundOut. Branche un composite de Lumen, un VideoMix, un VideoFX ou un simple VideoPlayer sur son entrée, et ouvre sa fenêtre avec le bouton écran à côté du menu Screen, depuis le sous-menu Sorties vidéo, ou par un clic droit sur l'organism. En fenêtre, elle flotte au-dessus du patcher pendant que tu travailles ; envoyée vers un écran, elle s'y affiche sans bordure et en plein écran. Plusieurs organisms VideoOut font plusieurs sorties : le spectacle peut partir vers un projecteur pendant qu'un mix de prévisualisation reste sur ton propre écran. Fais un clic droit sur l'image elle-même, dans sa fenêtre ou en plein écran sur un écran, pour avoir Screen, Resolution et Scaling sans revenir au patch.

## Paramètres

**Screen** Où va l'image. Window fait flotter une fenêtre redimensionnable que tu peux déplacer ; Display 1, Display 2 ou Display 3 occupe tout l'écran branché correspondant, et c'est le réglage pour un projecteur.

**Fade** Le fader maître de toute la sortie. 0, c'est le noir ; pilote-le par automation ou depuis un contrôleur pour faire disparaître le spectacle en fondu.

**Preview** Garde la petite prévisualisation de l'éditeur de l'organism active pendant que la fenêtre de sortie est fermée. Désactive-le pour épargner le travail graphique quand tu n'en as pas besoin.

Une sortie réglée sur un écran se rouvre d'elle-même au chargement du patch, en remplissant cet écran. Le patch retient l'écran par sa taille, donc la sortie le retrouve même quand les écrans sont numérotés autrement, par exemple avec un moniteur branché avant le projecteur. Quand aucun écran de cette taille n'est branché, ou que c'est l'écran où se trouve Humus, elle s'ouvre dans une fenêtre. Changer la résolution d'un écran change sa taille : choisis à nouveau son Screen ensuite. Une sortie laissée sur Window ne se rouvre pas : rien dans le patch ne dit si sa fenêtre était ouverte, seulement où elle irait.

**OnTop** Garde la fenêtre de sortie au-dessus des autres fenêtres, pour qu'un clic dans le patch n'enterre pas l'image. Activé par défaut ; une sortie qui remplit un écran reste au premier plan quel que soit ce réglage.

**Scaling** Comment une image d'une autre forme se pose sur l'écran. Stretch l'étire jusqu'aux bords de l'écran, si bien qu'un vieux film en 4:3 paraît large et écrasé ; Fit la montre en entier dans sa forme, avec des bandes noires là où elle n'arrive pas ; Fill garde sa forme et couvre tout l'écran, en coupant ce qui dépasse. Cela vaut pour chaque vidéo qui arrive à cette sortie, en passant aussi par Lumen, VideoMix et VideoFX ; une image dessinée par un shader prend déjà la forme de l'écran.

**Resolution** Avec combien de lignes l'image est dessinée. Native, la valeur de départ, la dessine pixel pour pixel à la taille de la fenêtre ou de l'écran où elle se trouve, donc une fenêtre que tu agrandis ou un projecteur 4K donnent une image plus fine et demandent plus à la carte graphique. 2160p, 1440p, 1080p, 720p et 540p gardent la forme de cette fenêtre ou de cet écran et dessinent ce nombre de lignes, ajustées à la place : une plus basse soulage la carte graphique quand un patch lourd saccade sur un grand écran, une plus haute dessine plus de détail que la fenêtre n'en montre. Tout ce qui arrive à cette sortie est dessiné à cette taille, shaders et effets compris.

## Recette

**Projecteur plus prévisualisation** Branche la sortie de Lumen sur deux organisms VideoOut. Règle l'un sur Display 2 pour le projecteur et laisse l'autre sur Window, sur ton propre écran, avec Preview activé. Assigne Fade de la sortie projecteur à un fader pour pouvoir plonger la salle dans le noir sans toucher au mix.

## Organisms associés

Lumen, VideoMix, VideoPlayer
