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
