# OtterScreen

Fond d'écran animé pour macOS, avec quatre décors qui suivent le jour et la nuit. L'app vit dans la barre des menus.

Présentation et téléchargement : https://royal63.github.io/OtterScreen/

## Commandes

```bash
sh scripts/build.sh     # compile et signe build/OtterScreen.app
sh scripts/test.sh      # tests unitaires + vérification du bundle
sh scripts/install.sh   # remplace l'app installée, avec retour arrière
sh scripts/dmg.sh       # fabrique build/OtterScreen.dmg, le fichier à télécharger
```

Il faut macOS 14 ou plus et les outils en ligne de commande d'Apple. Xcode n'est pas nécessaire.

## Organisation

| Dossier | Contenu |
|---|---|
| `Sources/OtterScreenCore` | Logique sans interface : soleil, modes, couverture des écrans, fréquence de localisation |
| `Sources/OtterScreen` | L'app : lecture vidéo, fenêtres, menu, localisation |
| `Tests` | Tests de `OtterScreenCore` |
| `Art` | Sources des rendus |
| `Media` | Vidéos et images, un dossier par décor, **hors de git** |
| `site` | Page de présentation, en dix langues |
| `scenes.json` | Liste des décors, dans l'ordre du menu |

## Décors

Ajouter ou remplacer un décor se fait sans toucher au code :

```bash
python3 scripts/scene.py add volcan "Volcan endormi" jour.mp4 nuit.mp4
```

Il faut `ffmpeg`. Les contraintes et la marche à suivre sont dans [AGENTS.md](AGENTS.md).

`Media/` (environ 240 Mo) n'est pas versionné : un clone seul ne suffit donc pas pour compiler l'app. `MEDIA.sha256` décrit les fichiers attendus et `python3 scripts/scene.py check` les vérifie.

## Énergie

- La vidéo est en pause quand aucun écran ne laisse voir le bureau, en veille et en mode économie d'énergie. Elle reprend au même endroit.
- Une vidéo n'est décodée qu'une fois, quel que soit le nombre d'écrans.
- Seule l'ambiance visible (jour ou nuit) est chargée, sauf pendant les fondus.

## Page de présentation

```bash
python3 site/build.py --serve   # http://localhost:8765/OtterScreen/
```

Les textes sont dans `site/lang/`, un fichier par langue avec les mêmes clés. Les moments de chaque décor (début, fin, endroit du zoom) sont dans `site/scenes.json`. Un push sur `main` met la page en ligne.

## Publier une version

1. Augmenter la version dans `Support/Info.plist`.
2. Lancer `sh scripts/dmg.sh` et reporter la taille affichée dans `DOWNLOAD_MB` (`site/build.py`).
3. Fusionner dans `main`, puis publier le fichier : `gh release create v1.2 build/OtterScreen.dmg`.

Le `.dmg` se fabrique sur un Mac qui a `Media/`. Son nom ne doit pas changer : le bouton de la page pointe vers `OtterScreen.dmg` de la dernière version.
