# Reconstruire les films

Depuis la racine du dépôt, avec clang++ et ffmpeg, exécuter les commandes suivantes. Chaque script écrit dans build/render.

```sh
bash Art/river/render.sh
for phase in Day Night; do
  for id in rooftop library refuge; do
    bash Art/rooftop/render.sh "$id" "$phase"
  done
  bash Art/sanctuary/render.sh sanctuary "$phase" 1
  bash Art/sanctuary/render.sh space "$phase" 3
  bash Art/sanctuary/render.sh coast "$phase" 5
  bash Art/sanctuary/render.sh desert "$phase" 6
done
```

Les sources de la rivière intègrent déjà les retouches de la tête. Les PNG day et night contiennent la gravure. Les décors du second groupe partagent le rendu des lumières dans Art/sanctuary/light.h.

Pour chaque paire, utiliser ensuite scripts/scene.py add avec l’identifiant et le titre de scenes.json. Actualiser les aperçus avec scripts/site-media.sh.

## Mouvement dans les huit décors

Les rendus utilisent les fonctions de `Art/sanctuary/motion.h`. Garder la caméra et les pixels du décor stables. Animer les volutes et les reflets par superposition et faire varier la luminosité de l’aurore dans son masque.

- Pour une pose ou un départ, préparer le geste, tracer un arc et décaler les extrémités des ailes ou la queue par rapport au corps. Utiliser `motion::ease` pour rejoindre une position de repos.
- Pour un contact, utiliser `motion::spring` avec le temps écoulé depuis l’impact. Régler la fréquence et l’amortissement selon le poids apparent. Limiter la compression au sujet en contact.
- Pour le vent, transmettre à `motion::wind` le temps en secondes divisé par la durée de la boucle, une graine stable et un nombre entier de cellules. Partager une composante du vent entre les sujets proches et ajouter une variation individuelle. Décaler le temps pour faire suivre une extrémité souple.
- Vérifier les poses, les sorties de champ et le raccord aux deux cadences de 24 et 12 images par seconde. Les battements doivent rester lisibles en mode éco.
