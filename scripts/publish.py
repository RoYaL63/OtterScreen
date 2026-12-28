#!/usr/bin/env python3
"""Prépare les décors pour les apps qui les téléchargent (OtterIsland).

  python3 scripts/publish.py
      Fabrique build/decors/ : une archive et une miniature par décor, et catalog.json.

  python3 scripts/publish.py --upload
      Les joint ensuite à la version « decors » du dépôt (il faut gh, connecté).

Les archives sont reproductibles : tant que Media/ ne change pas, ni les fichiers
ni la révision d'un décor ne changent, et aucune app ne signale de mise à jour.
"""
import hashlib
import json
import shutil
import subprocess
import sys
import zipfile

from scene import FILES, MEDIA, ROOT, SUMS, Problem, catalog, check

OUT = ROOT / "build" / "decors"
RELEASE = "decors"


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def archive(scene_id, target):
    # Date et droits fixes, aucune compression (les vidéos le sont déjà).
    with zipfile.ZipFile(target, "w", zipfile.ZIP_STORED) as bundle:
        for name in FILES:
            info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
            info.external_attr = 0o644 << 16
            with (MEDIA / scene_id / name).open("rb") as source, bundle.open(info, "w") as entry:
                shutil.copyfileobj(source, entry, 1 << 20)


def build():
    check()
    sums = dict(reversed(line.split("  ", 1)) for line in SUMS.read_text().splitlines())
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    scenes = []
    for scene in catalog():
        scene_id = scene["id"]
        # La révision ne dépend que du contenu des médias.
        content = "".join(f"{sums[f'{scene_id}/{name}']}  {name}\n" for name in FILES)
        target = OUT / f"{scene_id}.zip"
        archive(scene_id, target)
        shutil.copyfile(MEDIA / scene_id / "thumb.png", OUT / f"{scene_id}.png")
        scenes.append({
            "id": scene_id,
            "title": scene["title"],
            "revision": hashlib.sha256(content.encode()).hexdigest()[:16],
            "archive": target.name,
            "sha256": sha256(target),
            "bytes": target.stat().st_size,
            "thumbnail": f"{scene_id}.png",
        })
    (OUT / "catalog.json").write_text(json.dumps({"scenes": scenes}, ensure_ascii=False, indent=2) + "\n")
    total = sum(s["bytes"] for s in scenes) / 1e6
    print(f"Prêt : {len(scenes)} décors, {total:.0f} Mo dans {OUT.relative_to(ROOT)}/")


def gh(*args, quiet=False):
    return subprocess.run(["gh", *args], cwd=ROOT, capture_output=quiet, text=True)


def upload():
    if gh("release", "view", RELEASE, quiet=True).returncode != 0:
        notes = "Décors d'OtterScreen, téléchargés par les apps. Mis à jour par scripts/publish.py."
        if gh("release", "create", RELEASE, "--title", "Décors", "--notes", notes, "--latest=false").returncode != 0:
            raise Problem("impossible de créer la version « decors »")
    # Le catalogue en dernier : il ne doit jamais annoncer une archive absente.
    files = sorted(p for p in OUT.iterdir() if p.name != "catalog.json") + [OUT / "catalog.json"]
    for path in files:
        if gh("release", "upload", RELEASE, str(path), "--clobber").returncode != 0:
            raise Problem(f"envoi interrompu à {path.name} : relancer la commande")
    print("Publié : les apps verront les changements à leur prochaine vérification.")


if __name__ == "__main__":
    try:
        if sys.argv[1:] not in ([], ["--upload"]):
            sys.exit(__doc__)
        build()
        if sys.argv[1:] == ["--upload"]:
            upload()
    except Problem as error:
        sys.exit(f"ERREUR : {error}")
