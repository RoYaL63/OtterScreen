# OtterScreen

[![Licence MIT](https://img.shields.io/badge/licence-MIT-blue)](LICENSE)

Fond d'écran animé pour macOS, avec huit décors qui suivent le jour et la nuit. L'app vit dans la barre des menus.

OtterScreen est gratuit et open source. Le code de l'app et les scripts de rendu des [huit décors](Art/) sont disponibles sous [licence MIT](LICENSE). Pour créer un décor et le proposer au catalogue, consulte le [guide de création](docs/creer-un-decor.md).

La version à télécharger fonctionne sur les Mac avec puce Apple (M1 ou plus récente) sous macOS 14 ou plus récent.

**Panorama entier** conserve toute la largeur du décor. Sur un portable, des illustrations prolongent la scène au-dessus et au-dessous de la vidéo. Sur un écran ultra-large, le moteur ajuste la part visible de ces illustrations. **Remplir l’écran** agrandit la vidéo et peut rogner les côtés.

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
| `Sources/OtterScreenKit` | Le moteur : lecture vidéo, fenêtres, localisation, décors téléchargés. Aucun menu |
| `Sources/OtterScreen` | L'app : une icône de barre des menus posée sur le moteur |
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

Tout le monde peut proposer un décor : le guide des créateurs est dans [docs/creer-un-decor.md](docs/creer-un-decor.md) ([English](docs/create-a-scene.md)). Il donne les règles, les conditions et la façon de vérifier ses vidéos sans cloner le dépôt :

```bash
python3 scripts/scene.py test jour.mp4 nuit.mp4
```

Les propositions arrivent par le formulaire « Proposer un décor » des tickets GitHub.

`Media/` (environ 240 Mo) n'est pas versionné : un clone seul ne suffit donc pas pour compiler l'app. `MEDIA.sha256` décrit les fichiers attendus et `python3 scripts/scene.py check` les vérifie.

## Dans une autre app

Le moteur est un paquet Swift : le produit `OtterScreenKit` s'ajoute à une app, qui pilote alors les fonds d'écran elle-même, sans cette icône de barre des menus. C'est ce que fait [OtterIsland](https://github.com/RoYaL63/OtterIsland) avec son onglet OtterScreen.

```swift
.package(url: "https://github.com/RoYaL63/OtterScreen", branch: "main")
```

- `ScreenEngine` affiche un décor sur chaque écran et expose son état ; l'app hôte fournit l'interface.
- `SceneLibrary` télécharge les décors à la demande : une app hôte ne les embarque pas.

**Un seul moteur à la fois.** Si cette app et une app hôte sont installées sur le même Mac, une seule affiche le fond : deux vidéos l'une sur l'autre ne serviraient à rien et consommeraient le double. Le dernier moteur lancé l'emporte, l'autre s'arrête de lui-même (`EngineHost`, `ScreenEngine.onDisplaced`). Concrètement :

- au lancement, si une autre app gère déjà le fond, OtterScreen demande qui doit le gérer : « Laisser … » (OtterScreen se ferme et ne s'ouvre plus à la connexion) ou « Gérer ici » ;
- dans OtterIsland, l'onglet indique « Géré par l'app OtterScreen » et propose « Gérer ici ».

Les décors téléchargeables sont les fichiers joints à la version `decors` de ce dépôt : `catalog.json`, plus une archive et une miniature par décor. Après avoir ajouté ou refait un décor :

```bash
python3 scripts/publish.py            # fabrique build/decors/, pour vérifier
python3 scripts/publish.py --upload   # publie : les apps signalent la mise à jour
```

Chaque décor porte une révision calculée sur ses médias. Tant que `Media/` ne change pas, relancer la commande ne change rien et aucune app ne signale de mise à jour.

## Énergie

- La vidéo est en pause quand aucun écran ne laisse voir le bureau, en veille et en mode économie d'énergie. Elle reprend au même endroit.
- Une vidéo n'est décodée qu'une fois, quel que soit le nombre d'écrans.
- Seule l'ambiance visible (jour ou nuit) est chargée, sauf pendant les fondus.
- Un seul moteur tourne par Mac, même si OtterIsland est installée aussi (voir « Dans une autre app »).

Mesuré le 28 décembre 2026 sur un MacBook Air M5 avec un second écran, pour tout le Mac : 6,0 W avec une image fixe, 6,4 W avec l'animation à 12 images par seconde (batterie) et 6,7 W à 24 images par seconde (secteur). Ces chiffres sont affichés sur la page depuis `site/power.json`. Pour les refaire après un changement de lecture ou de format :

```bash
sh scripts/power.sh     # 8 minutes, sans toucher au Mac
```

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
