# OtterScreen : guide pour les agents

## Qui fait quoi

- **Codex : décors et animations.** Tout ce qui se voit dans les vidéos.
- **Claude : structure et optimisation.** Le code Swift, les scripts, l'énergie, la mémoire, les versions.

| Codex peut modifier | Codex ne modifie pas |
|---|---|
| `Art/` (sources des rendus) | `Sources/`, `Tests/`, `Package.swift` |
| `Media/` et `scenes.json`, via `scripts/scene.py` | `scripts/`, `Support/`, ce fichier |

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
