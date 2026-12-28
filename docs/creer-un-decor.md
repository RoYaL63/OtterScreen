# Créer un décor pour OtterScreen

[English version](create-a-scene.md)

Tout le monde peut proposer un décor. Ce guide dit ce qu'il faut fournir, ce que l'app en fait, les règles à respecter et comment se passe la relecture.

## Ce qu'est un décor

Un décor, ce sont **deux films du même endroit** : un de jour, un de nuit. Chacun tourne en boucle sur le bureau. Tu fournis ces deux fichiers, l'app fabrique le reste :

| À partir de tes deux films | À quoi ça sert |
|---|---|
| Un fondu de l'un à l'autre | L'aube et le crépuscule : le passage dure une heure |
| Une version allégée, 12 images par seconde | La lecture sur batterie |
| La première image de chaque film | Les trois modes « Image fixe » et la miniature du menu |

## L'esprit

- **Un endroit calme.** C'est un fond d'écran : on travaille par-dessus. Il doit reposer, pas attirer l'œil en permanence.
- **De petits événements espacés.** Une carpe qui affleure quatre secondes toutes les quarante, un papillon qui se pose : c'est ce qui donne envie de regarder de temps en temps. Les décors actuels en comptent cinq ou six par boucle.
- **Toujours un peu de vie.** Entre deux événements, quelque chose bouge doucement : de la vapeur, de l'eau, une lanterne.

## Les règles techniques

Le script de contrôle refuse une vidéo qui ne les respecte pas.

| Critère | Valeur |
|---|---|
| Fichiers | deux vidéos, jour et nuit, de même taille et de même durée |
| Codec | H.264 ou HEVC, en `yuv420p` |
| Cadence | 24 images par seconde |
| Largeur | de 1920 à 3840 px |
| Durée | de 20 à 90 s |
| Débit | 6 Mbit/s au plus |
| Boucle | la dernière image ressemble à la première (SSIM d'au moins 0,97) |

S'y ajoutent des règles que le script ne voit pas et que nous vérifions à l'œil :

- **Format panoramique**, proche de 2,4:1 (par exemple 3840 × 1600). Les décors actuels font 3440 × 1434 ou 1942 × 810.
- **Même cadrage le jour et la nuit.** Pendant le fondu, les deux films se superposent : tout ce qui ne bouge pas doit être au même endroit.
- **Pas de son.** La piste audio est retirée.
- **Pas de texte**, de logo ni de signature dans l'image.

## Le cadrage

L'image remplit l'écran sans se déformer. Elle est donc rognée, plus ou moins selon l'écran :

| Écran | Largeur visible de ton image |
|---|---|
| Ultra-large 21:9 | presque tout |
| 16:9 | environ les trois quarts |
| MacBook (16:10) | environ les deux tiers |

- Garde le sujet et les événements dans les **60 % du milieu**, en largeur.
- Ne mets rien d'important tout en haut (barre des menus, encoche) ni tout en bas (Dock).

## L'économie d'énergie

Un fond d'écran animé tourne des heures. Sur un MacBook Air M5, nous mesurons environ 0,4 W de plus qu'une image fixe sur batterie, et 0,7 W sur secteur. Pour que ton décor reste dans ce budget :

- **Des mouvements lents et localisés.** Une zone qui bouge coûte peu. Toute l'image qui bouge coûte cher.
- **À éviter :** le grain, le bruit, la pluie ou la neige sur toute l'image pendant toute la boucle, les mouvements de caméra, les scintillements rapides. Ils font monter le débit, donc le travail du Mac.
- **Vise 2 à 4 Mbit/s**, comme les décors actuels. Le maximum de 6 est une limite, pas une cible.
- **Vérifie ton film à 12 images par seconde**, la cadence sur batterie. Un événement de moins d'un quart de seconde y disparaît.

  ```bash
  ffmpeg -i jour.mp4 -vf fps=12 essai-12.mp4
  ```

L'app fait le reste : elle se met en pause quand des fenêtres cachent le bureau, en veille et en mode économie d'énergie.

## Les modes fixes

Beaucoup de gens choisissent une image fixe. C'est **la première image de chaque film** qui sert alors de fond d'écran, et de miniature dans le menu.

- Fais commencer la boucle à un moment calme, sans événement en cours.
- La première image doit être belle seule, de jour comme de nuit.

## Vérifier tes vidéos

Il faut [Python 3](https://www.python.org) et [ffmpeg](https://ffmpeg.org). Télécharge le fichier [`scripts/scene.py`](../scripts/scene.py) : il suffit, pas besoin du reste du dépôt.

```bash
python3 scene.py test jour.mp4 nuit.mp4
```

Le script affiche la taille, la durée, le débit et la qualité du raccord de boucle, puis la liste de ce qu'il faut corriger. Ses messages sont en français.

Regarde aussi chaque film en boucle et en plein écran, une minute au moins : c'est là qu'on voit un raccord qui saute ou un mouvement qui fatigue.

## Proposer ton décor

1. Mets tes deux vidéos en ligne, à une adresse que nous pouvons télécharger (un dossier partagé, par exemple).
2. Ouvre une [proposition de décor](https://github.com/RoYaL63/OtterScreen/issues/new?template=proposer-un-decor.yml) et remplis le formulaire : le titre, les liens, la liste des événements avec leurs temps, et le nom à créditer.
3. Nous répondons dans la proposition. Nous pouvons demander des changements, ou refuser en disant pourquoi.
4. Une fois accepté, le décor rejoint le catalogue et la page du projet, avec ton nom.

## Les conditions

En proposant un décor, tu confirmes que :

- **C'est ton travail**, ou tu as le droit de le partager. Si tu as utilisé un outil d'IA ou des éléments achetés, dis lesquels : leurs conditions doivent autoriser cette diffusion.
- **Il ne reprend rien de protégé** : ni marque, ni logo, ni personnage ou univers d'une œuvre existante, ni personne réelle reconnaissable.
- **Il convient à tout le monde** : pas de violence, de contenu sexuel, de haine, de message politique ni de publicité.
- **Tu restes l'auteur.** Tu autorises OtterScreen à distribuer ton décor gratuitement, dans l'app et sur sa page, et à en fabriquer les versions dérivées décrites plus haut. Ton nom est cité.
- **Tu peux le retirer.** Sur ta demande, nous l'enlevons du catalogue à la mise à jour suivante. Les copies déjà téléchargées restent sur les Mac de leurs utilisateurs.

La loutre n'est pas obligatoire.

## Ce que nous refusons

- Une vidéo que le script refuse. Les seuils ne se négocient pas : ils protègent la batterie de tout le monde.
- Un décor qui ne respecte pas les conditions ci-dessus.
- Un décor trop proche d'un décor déjà présent.
- Un décor agité, ou dont la boucle se remarque.
