# VideoMix

Un mixeur vidéo pour deux à huit flux, disposé comme une table de mixage DJ : un fader par canal, un crossfader entre deux côtés et un Cue pour regarder le prochain clip avant qu'il ne parte en sortie.

Inputs règle le nombre de flux qu'il reçoit. Chaque canal a un fader, un sélecteur qui le place côté A, côté B ou sur Thru, et des boutons M et S. Les canaux côté A se mélangent en une image et ceux côté B en une autre, et le crossfader fond de A vers B. Les canaux Thru passent à côté du crossfader et rejoignent l'image à côté de lui, si bien que seul leur fader décide de ce qu'on en voit. Chaque fader apporte son canal dans l'image, et quand les faders ensemble dépassent une image pleine, les canaux se la partagent selon leurs faders : deux canaux à fond du même côté montrent chacun la moitié, et un canal Thru à fond à côté d'un fondu plein prend la moitié de l'image. En dessous d'une image pleine, un fader fond son canal vers le noir.

M retire un canal de la sortie Mix, et S n'y laisse passer que les canaux en solo, comme sur Mixer : un canal coupé reste coupé même en solo, Alt-clic sur un M ou un S les règle tous de la même façon, et Cmd-clic (Ctrl-clic) sur un S ne laisse passer que ce canal. Cue montre quand même un canal coupé, pour que tu le prépares avant de le faire revenir.

Chaque taille commence disposée pour mixer. Jusqu'à quatre entrées, le premier canal est sur A et le dernier sur B, ceux du milieu sur Thru (A B, A T B, A T T B) ; à partir de cinq, la moitié des canaux est de chaque côté, celui du milieu sur Thru quand leur nombre est impair, donc huit, c'est quatre sur A et quatre sur B. Le premier canal de chaque côté commence fader en haut et les autres en bas, pour que le crossfader marche tout de suite. Changer Inputs laisse à chaque canal son côté, son fader et ses boutons comme tu les avais réglés, ainsi que le crossfader et Curve ; un canal ajouté commence là où le place un mixer neuf de cette taille.

Cue, c'est le casque du VJ. Appuie dessus sur un canal et la seconde sortie, Cue, montre ce canal à pleine intensité quoi que disent son fader et le crossfader, pour trouver le bon moment d'un clip avant de le faire entrer. Avec plusieurs canaux en Cue, ils s'empilent dans l'ordre, et sans aucun, Cue montre la même image que Mix, la sortie principale. Branche Mix sur le VideoOut du projecteur et Cue sur un second VideoOut que tu gardes sur ton écran.

## Paramètres

**Inputs** Le nombre de flux, de 2 à 8. Les câbles restent sur leurs entrées quand tu changes le nombre ; un câble sur une entrée que la nouvelle taille n'a pas passe sur une entrée libre ou est retiré. Chaque canal garde son côté, son fader et ses boutons, et un canal ajouté commence là où le place un mixer neuf de cette taille.

**Level 1 to 8** Les faders des canaux : la part de l'image qu'apporte chaque canal.

**Side 1 to 8** A, B ou Thru (T là où les canaux sont étroits) : de quel côté du crossfader joue le canal, ou Thru pour passer par-dessus le crossfader.

**Cue 1 to 8** Envoie le canal sur la sortie Cue, avant son fader.

**Mute 1 to 8** Retire le canal de la sortie Mix. Cue le montre quand même.

**Solo 1 to 8** Tant qu'un canal est en solo, seuls les canaux en solo arrivent à la sortie Mix. Un canal coupé reste coupé même en solo.

**Fade** Le crossfader. 0 est entièrement le côté A, 1 entièrement le côté B, et entre les deux, c'est un fondu façonné par Curve. Un nouveau mixeur commence au milieu.

**Cut A, Cut B** Maintiens-en un pour amener le crossfader de son côté jusqu'à ce que tu le relâches, pour une coupe franche ; maintiens les deux pour rester au milieu.

**Curve** La loi du fondu, le même bouton rotatif que sur Crossfader. À 0, elle est linéaire, donc à mi-chemin les deux côtés sont à moitié de leur luminosité et l'image s'assombrit. Plus haut, chaque côté reste lumineux plus loin dans le fondu ; deux tiers donne la loi à puissance constante, et 1 la version dure.

## Recette

**Échange calé sur la mesure** Branche un VideoPlayer sur l'entrée 1, un CameraIn sur l'entrée 2 et la sortie sur un VideoOut. Règle Curve sur deux tiers et ajoute un LFO, puis fais un clic droit sur Fade, choisis Contrôler avec et sélectionne le LFO, et règle le LFO en synchro sur 8 temps avec une onde carrée pour que les flux s'échangent pile sur la mesure.

**Deux platines et un moniteur** Règle Inputs sur 4 et branche deux VideoPlayers sur les canaux 1 et 4, les platines sur A et B, et un troisième VideoPlayer avec un logo, ou un CameraIn, sur le canal 2 en Thru. Branche Mix sur le VideoOut du projecteur et Cue sur un VideoOut sur l'écran de ton portable. Mets en Cue la platine que tu veux ensuite, trouve son moment, puis bascule le crossfader de son côté, et monte le canal 2 quand tu veux le logo dans le mix.

## Organisms associés

Crossfader, Lumen, VideoPlayer, VideoOut
