# Otterwise Live

Fond d'écran animé pour macOS, avec quatre décors qui suivent le jour et la nuit. L'app vit dans la barre des menus.

## Commandes

```bash
sh scripts/build.sh     # compile et signe build/OtterwiseLive.app
sh scripts/test.sh      # tests unitaires + vérification du bundle
sh scripts/install.sh   # remplace l'app installée, avec retour arrière
```

Il faut macOS 14 ou plus et les outils en ligne de commande d'Apple. Xcode n'est pas nécessaire.

## Organisation

| Dossier | Contenu |
|---|---|
| `Sources/OtterwiseCore` | Logique sans interface : soleil, modes, couverture des écrans, fréquence de localisation |
| `Sources/OtterwiseLive` | L'app : lecture vidéo, fenêtres, menu, localisation |
| `Tests` | Tests de `OtterwiseCore` |
| `Media` | Vidéos et images, **hors de git** |

## Médias

`Media/` (environ 230 Mo) n'est pas versionné : un clone seul ne suffit donc pas pour compiler l'app. `MEDIA.sha256` décrit les fichiers attendus. Pour chaque décor (préfixe vide, `Refuge`, `Library`, `Roof`) :

- `Day.mp4`, `Night.mp4` : 24 images/s, sur secteur ;
- `DayEco.mp4`, `NightEco.mp4` : 12 images/s, sur batterie ;
- `Day.png`, `Night.png` : première image de la vidéo ;
- `Thumb.png` : miniature du menu.

Pour essayer un autre jeu : `MEDIA=/chemin/vers/dossier sh scripts/build.sh`. Pour l'adopter, le copier dans `Media/` puis :

```bash
(cd Media && shasum -a 256 *.mp4 *.png > ../MEDIA.sha256)
```

## Énergie

- La vidéo est en pause quand aucun écran ne laisse voir le bureau, en veille et en mode économie d'énergie. Elle reprend au même endroit.
- Une vidéo n'est décodée qu'une fois, quel que soit le nombre d'écrans.
- Seule l'ambiance visible (jour ou nuit) est chargée, sauf pendant les fondus.
