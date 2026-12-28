# OtterScreen : guide pour les agents

## Qui fait quoi

- **Codex : décors et animations.** Tout ce qui se voit dans les vidéos.
- **Claude : structure et optimisation.** Le code Swift, les scripts, l'énergie, la mémoire, les versions.

| Codex peut modifier | Codex ne modifie pas |
|---|---|
| `Art/` (sources des rendus) | `Sources/`, `Tests/`, `Package.swift` |
| `Media/` et `scenes.json`, via `scripts/scene.py` | `scripts/`, `Support/`, ce fichier |
| Dans `site/` : `scenes.json`, `media/`, et les textes des décors dans `lang/` | Le reste de `site/` |

Si une idée visuelle demande de changer l'app (nouveau mode, effet interactif, autre moment de la journée), ne pas contourner : décrire le besoin à l'utilisateur, qui le transmettra à Claude.

L'ancien dossier `../work` est une archive. Ne plus y fabriquer ni y installer l'app.

## Ajouter ou refaire un décor

1. Créer une branche `decor/<id>`.
2. Mettre les sources du rendu (code, scripts, images de base légères) dans `Art/<id>/`. Pas de binaires ni de fichiers `.rgb`.
3. Rendre deux vidéos, jour et nuit, **en dehors de `Media/`** (par exemple dans `build/render/`).
4. Lancer :

   ```bash
   python3 scripts/scene.py add <id> "<Titre>" jour.mp4 nuit.mp4
   ```

   Le script contrôle les vidéos, fabrique les versions éco, les images fixes et la miniature, et met à jour `scenes.json` et `MEDIA.sha256`. Avec un `id` existant, il remplace le décor et garde l'ancien dans `build/previous-media/`.
5. Vérifier, puis faire un commit :

   ```bash
   sh scripts/build.sh && sh scripts/test.sh <id>
   ```

Aucun code Swift n'est à écrire. L'ordre du menu est celui de `scenes.json`. L'`id` est enregistré dans les préférences : ne jamais renommer un `id` existant.

`sh scripts/install.sh` ferme et remplace l'app de l'utilisateur : seulement s'il le demande.

`python3 scripts/publish.py --upload` envoie les décors aux apps qui les téléchargent (OtterIsland) : seulement s'il le demande aussi. Sans `--upload`, la commande ne publie rien et sert à vérifier.

## Présenter le décor sur la page

La page n'affiche un décor que s'il est déclaré dans `site/scenes.json`. À faire pour un nouveau décor, et à revoir quand une animation change de moment :

1. `sh scripts/site-media.sh <id>` fabrique ses vidéos légères.
2. Dans `site/scenes.json`, indiquer la durée de la boucle et chaque moment : jour, nuit ou les deux, début et fin en secondes, endroit du zoom en pourcentage de l'image. Relever les temps sur la vidéo finale.
3. Ajouter les textes dans **tous** les fichiers de `site/lang/` : `<id>`, `<id>_always` et une clé par nouveau moment.
4. `python3 site/build.py` signale tout ce qui manque.

## Décor proposé par un créateur

Les propositions arrivent par le formulaire « Proposer un décor ». Les règles annoncées aux créateurs sont dans `docs/creer-un-decor.md` et `docs/create-a-scene.md` : les deux fichiers et le tableau ci-dessous doivent dire la même chose.

1. Télécharger les deux vidéos dans `build/proposition/`, jamais dans `Media/`.
2. `python3 scripts/scene.py test jour.mp4 nuit.mp4`, puis regarder chaque film en boucle, à 24 et à 12 images par seconde.
3. Vérifier les conditions du guide : droits, contenu, cadrage, première image.
4. Répondre dans la proposition. L'accord final revient à l'utilisateur.
5. Une fois accepté : `scene.py add`, puis « Présenter le décor sur la page », en ajoutant `"author"` et `"link"` au décor dans `site/scenes.json` pour citer le créateur.

## Contraintes des vidéos

Le script refuse une vidéo qui ne les respecte pas. Ne pas modifier les seuils pour faire passer un rendu.

| Critère | Valeur |
|---|---|
| Codec | H.264 ou HEVC, `yuv420p` |
| Cadence | 24 images/s |
| Largeur | 1920 à 3840 px, format proche de 2,4:1 |
| Durée | 20 à 90 s, identique pour le jour et la nuit |
| Débit | 6 Mbit/s maximum |
| Boucle | la dernière image doit ressembler à la première (SSIM ≥ 0,97) |

Conseils :

- Même cadrage le jour et la nuit : l'app fond l'une dans l'autre à l'aube et au crépuscule.
- La première image sert d'image fixe et de miniature : elle doit être belle seule.
- Des mouvements lents et localisés coûtent moins cher que du bruit ou du grain sur toute l'image.
- Pas de texte ni d'élément important tout en haut (barre des menus) ou tout en bas (Dock). Les bords peuvent être rognés selon l'écran.
