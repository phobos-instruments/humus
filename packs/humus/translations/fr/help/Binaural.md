# Binaural

Fait battre n'importe quel son entre tes oreilles.

Chaque oreille reçoit son propre décalage de fréquence : la gauche est abaissée de la moitié du Spread et la droite élevée d'autant, si bien que chaque partiel du son est exactement à Spread hertz d'une oreille à l'autre. Au casque, les deux oreilles entendent un seul son qui bat, tourne ou frémit à ce rythme, pareil pour une sinusoïde, un pad ou un mix entier. Il ajoute le même nombre de hertz à tout au lieu de changer la hauteur, donc rien n'est découpé en grains ni étiré, et le son reste propre.

Mélangé en mono, avec le bouton Mono ou par des enceintes qui fondent les deux oreilles, le battement devient une ondulation du volume au même rythme. L'effet est le plus net sur les sons sous 1000 Hz environ ; sur une matière brillante ou bruitée, c'est plus un tourbillon qu'un battement. Chaque oreille bouge de la moitié du Spread, ce qui ne s'entend pas sur une note aiguë mais peut s'entendre comme un désaccord sur une basse profonde quand le Spread est large.

## Paramètres

**Spread** De combien de hertz les deux oreilles sont écartées. Positif élève l'oreille droite, négatif élève la gauche, ce qui fait tourner le tourbillon dans l'autre sens ; 0 laisse passer le son. Sous 2 Hz environ, l'image dérive lentement ; de 4 à 30 Hz environ, elle bat. Double-clique sur le fader pour taper une valeur exacte.

**Range** La finesse des pas du fader et jusqu'où il va de chaque côté de 0 : des centièmes de hertz jusqu'à 1 Hz, des dixièmes jusqu'à 10 Hz, des hertz entiers jusqu'à 100 Hz, ou des dizaines jusqu'à 1000 Hz. Choisir une autre plage laisse le fader à sa place et Spread suit l'échelle, donc 6 Hz deviennent 60 Hz une plage plus haut. Au-delà de 40 Hz environ, les deux oreilles cessent de battre et deviennent deux sons différents, d'un large désaccord à une séparation métallique. Spread ne dépasse jamais la plage choisie.

**Mono** Mélange les deux oreilles après le décalage. Éteint, chaque oreille garde sa fréquence, pour le casque ; allumé, les deux oreilles reçoivent le mélange et le son ondule jusqu'au silence Spread fois par seconde, sur des enceintes aussi.

## Recette

**Sinusoïde qui bat** Relie un TestGen à Binaural avec Spread 6, écoute au casque, et un son tenu bat six fois par seconde. Descends Spread à 0.3 pour une rotation lente.

**Pad qui tourne** Relie un pad tenu de Rhizome avec Spread 1.5, et l'accord tourne autour de ta tête sans changer de justesse.

**Ondulation sur enceintes** Allume Mono avec Spread 4, et une note tenue ondule quatre fois par seconde sur n'importe quelle enceinte.
