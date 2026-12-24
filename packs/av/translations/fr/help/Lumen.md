# Lumen

Un compositeur de shaders qui peint l'audio qu'il entend et empile des calques vidéo en dessous.

Relie de l'audio à ses deux entrées et la scène se dessine au rythme de ce son ; relie sa sortie vidéo à un VideoOut pour la voir, comme un synthé a besoin d'un SoundOut pour être entendu. Scene prend un fichier de fragment shader et le recharge dès que le fichier change sur le disque ; vide, c'est la scène intégrée qui tourne. Les shaders lisent l'audio sous forme de niveau, de bandes, de temps, de tempo, d'une texture de forme d'onde et d'une texture de spectre, et les contrôles propres à la scène s'affichent sous la rangée du haut de Lumen, chaque groupe de la scène dans son propre cadre, côte à côte, avec des flèches au bord droit pour tourner la page quand ils ne tiennent pas tous, et chaque contrôle sous son propre nom : les contrôles d'un dossier de scène, les entrées d'un fichier ISF et les uniforms qu'un shader simple déclare pour lui-même. Une scène peut aussi lire les calques vidéo situés sous elle et sa propre image précédente, et servir ainsi d'effet de réinjection : la scène hallucination fournie rêve par-dessus tout ce que tu y branches. Les quatre entrées vidéo prennent des calques VideoPlayer, VideoPad, CameraIn ou VideoTrack, empilés de bas en haut, avec la scène qui flotte par-dessus selon SceneOpacity et SceneBlend. L'opacité et le mode de fusion de chaque calque se règlent sur l'organism qui l'alimente.

## Paramètres

**Scene** Le fichier de shader à exécuter : .frag, .fs, .glsl ou .fsh. Vide, c'est la scène intégrée qui tourne, avec ses huit contrôles, rings, waves, petals, spin, zoom, hue, colour et flash, sur une seule rangée, et les modifications du fichier se rechargent pendant la lecture. Les scènes peuvent être écrites dans l'ancien langage de shading ou dans le nouveau, avec switch, les calculs sur les entiers, texelFetch et textureSize. Une scène peut aussi être un dossier contenant main.glsl, avec un scene.json pour ses contrôles, ses passes, ses images et ses transitions ; une ligne #include trouve son fichier à côté de la scène ou dans un dossier lib de n'importe quel dossier au-dessus, et les transitions bougent toutes les quatre mesures, celles par paliers vers leur valeur suivante et les douces en glissant vers un nouvel endroit. Un script.js à côté de main.glsl tourne à chaque image : il lit les contrôles et le son par leur nom et règle les valeurs de la scène, et s'il s'arrête sur une erreur une carte nomme la scène et l'erreur pendant que le shader continue de dessiner. Un dossier de scène qui dessine sur une image dessine sur ce qui est empilé sous Lumen par ses entrées vidéo, toutes ensemble comme elles s'empilent, et une entrée vide compte comme aucune image. Une scène qui ne compile pas ne dessine rien, et une carte la nomme avec la première erreur ; Copier sur la carte emporte le journal complet.

**Brightness** Le niveau de sortie global de la scène.

**Speed** La vitesse de l'horloge propre à la scène. 0 la fige ; 2 la fait tourner deux fois plus vite.

**Knob1** à **Knob4** Des valeurs qu'une scène écrite pour Humus lit par leur nom, affichées parmi ses contrôles quand elle le fait. Un patch enregistré avant que les scènes aient leurs propres contrôles garde les quatre premières valeurs de sa scène sur ces potentiomètres jusqu'à ce que les contrôles de Lumen soient affichés.

**Control1** à **Control32** Les contrôles propres à la scène, dans l'ordre où la scène les liste : un fader, un interrupteur, un bouton ou un menu en prend un, un pad deux et une couleur trois, et un contrôle au-delà du trente-deuxième garde sa valeur de départ. Choisir une scène les remet aux valeurs de départ de la scène. Chaque potentiomètre montre la valeur que lit la scène, entre la plus basse et la plus haute que la scène lui donne, et se mappe, s'apprend et s'automatise comme n'importe quel autre. Random les tire tous au sort sauf les boutons à presser, qui restent où ils sont.

**SceneOpacity** À quel point la scène se voit par-dessus les calques vidéo situés en dessous.

**SceneBlend** Over pose la scène au-dessus des calques vidéo. Add l'additionne avec eux, si bien que les parties sombres de la scène disparaissent et que les parties claires brillent.

## Recette

**Surimpression réactive à l'audio** Relie le mix master aux deux entrées audio et un VideoPlayer à la première entrée vidéo. Laisse Scene vide, règle SceneBlend sur Add et SceneOpacity sur 0.5, puis envoie un Follower placé sur la grosse caisse vers Brightness pour que la scène clignote sur le temps. Relie la sortie à un VideoOut et ouvre-le depuis le menu Sorties vidéo.

## Organisms associés

VideoPlayer, VideoMix, VideoOut
