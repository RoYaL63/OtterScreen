#!/usr/bin/env python3
"""Gère les décors d'OtterScreen.

  python3 scripts/scene.py add <id> "<Titre>" <jour.mp4> <nuit.mp4>
      Contrôle les deux vidéos, fabrique les versions éco, les images fixes et
      la miniature, puis ajoute le décor (ou le remplace si l'id existe déjà).
  python3 scripts/scene.py check
      Vérifie que scenes.json, Media/ et MEDIA.sha256 concordent.
  python3 scripts/scene.py test <jour.mp4> <nuit.mp4>
      Contrôle deux vidéos sans rien ajouter, pour préparer une proposition de
      décor. Ce fichier et ffmpeg suffisent : pas besoin du reste du dépôt.
"""
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MEDIA = ROOT / "Media"
CATALOG = ROOT / "scenes.json"
SUMS = ROOT / "MEDIA.sha256"
FILES = ["day.mp4", "night.mp4", "day-eco.mp4", "night-eco.mp4", "day.png", "night.png", "thumb.png"]

# Budget d'énergie et de qualité. À ne pas relever sans mesurer la consommation.
FPS = 24
WIDTH = (1920, 3840)
SECONDS = (20, 90)
MAX_MBPS = 6.0
MIN_LOOP_SSIM = 0.97  # ressemblance entre la dernière et la première image


class Problem(Exception):
    pass


def run(*args):
    done = subprocess.run([str(a) for a in args], capture_output=True, text=True)
    if done.returncode:
        raise Problem(f"{args[0]} a échoué : {done.stderr.strip()[-400:]}")
    return done.stdout + done.stderr


def ffmpeg(*args):
    return run("ffmpeg", "-y", "-hide_banner", *args)


def probe(path):
    data = json.loads(subprocess.run(
        ["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
         "stream=codec_name,pix_fmt,width,height,avg_frame_rate:format=duration,bit_rate", "-of", "json", str(path)],
        capture_output=True, text=True).stdout or "{}")
    if not data.get("streams"):
        raise Problem(f"{path} n'est pas une vidéo lisible")
    stream, fmt = data["streams"][0], data["format"]
    top, bottom = map(int, stream["avg_frame_rate"].split("/"))
    return {"codec": stream["codec_name"], "pixels": stream["pix_fmt"], "size": (stream["width"], stream["height"]),
            "fps": top / bottom if bottom else 0, "seconds": float(fmt["duration"]), "mbps": int(fmt["bit_rate"]) / 1e6}


def master_problems(path):
    v = probe(path)
    out = []
    if v["codec"] not in ("h264", "hevc"):
        out.append(f"codec {v['codec']} : il faut h264 ou hevc (décodage matériel)")
    if v["pixels"] != "yuv420p":
        out.append(f"format {v['pixels']} : il faut yuv420p")
    if abs(v["fps"] - FPS) > 0.01:
        out.append(f"{v['fps']:.2f} images/s : il en faut {FPS}")
    if not WIDTH[0] <= v["size"][0] <= WIDTH[1]:
        out.append(f"largeur {v['size'][0]} : entre {WIDTH[0]} et {WIDTH[1]}")
    if not SECONDS[0] <= v["seconds"] <= SECONDS[1]:
        out.append(f"durée {v['seconds']:.1f} s : entre {SECONDS[0]} et {SECONDS[1]}")
    if v["mbps"] > MAX_MBPS:
        out.append(f"débit {v['mbps']:.1f} Mbit/s : maximum {MAX_MBPS}")
    return v, [f"{Path(path).name} : {p}" for p in out]


def loop_similarity(path, tmp):
    first, tail = tmp / "first.png", tmp / "tail"
    tail.mkdir()
    ffmpeg("-i", path, "-frames:v", 1, "-vf", "scale=960:-2", first)
    ffmpeg("-sseof", -0.5, "-i", path, "-vf", "scale=960:-2", "-fps_mode", "passthrough", tail / "%03d.png")
    last = sorted(tail.iterdir())[-1]
    return float(re.findall(r"All:([0-9.]+)", ffmpeg("-i", last, "-i", first, "-lavfi", "ssim", "-f", "null", "-"))[-1])


def make_phase(source, phase, out):
    """Copie la vidéo sans le son et en tire la version éco et l'image fixe."""
    master = out / f"{phase}.mp4"
    ffmpeg("-i", source, "-map", "0:v:0", "-c", "copy", "-movflags", "+faststart", master)
    ffmpeg("-i", master, "-frames:v", 1, out / f"{phase}.png")
    ffmpeg("-i", master, "-vf", "fps=12,scale=1440:-2:flags=lanczos", "-c:v", "libx264", "-preset", "veryfast",
           "-crf", 16, "-pix_fmt", "yuv420p", "-movflags", "+faststart", out / f"{phase}-eco.mp4")


def review(sources, tmp):
    """Contrôle les deux vidéos d'un décor et renvoie la liste des refus."""
    infos, problems = {}, []
    for phase, path in sources.items():
        infos[phase], found = master_problems(path)
        problems += found
    if infos["day"]["size"] != infos["night"]["size"]:
        problems.append("jour et nuit n'ont pas la même taille")
    if abs(infos["day"]["seconds"] - infos["night"]["seconds"]) > 0.05:
        problems.append("jour et nuit n'ont pas la même durée")
    for phase, path in sources.items():
        work = tmp / f"seam-{phase}"
        work.mkdir()
        score = loop_similarity(path, work)
        v = infos[phase]
        print(f"{phase} : {v['size'][0]}×{v['size'][1]}, {v['seconds']:.0f} s, {v['mbps']:.1f} Mbit/s, raccord de boucle {score:.3f}")
        if score < MIN_LOOP_SSIM:
            problems.append(f"{path.name} : la boucle saute (raccord {score:.3f}, minimum {MIN_LOOP_SSIM})")
    return problems


def test(day, night):
    with tempfile.TemporaryDirectory() as folder:
        problems = review({"day": Path(day), "night": Path(night)}, Path(folder))
    if problems:
        raise Problem("à corriger avant de proposer le décor\n  - " + "\n  - ".join(problems))
    print("Vidéos conformes : le décor peut être proposé.")


def add(scene_id, title, day, night):
    if not re.fullmatch(r"[a-z0-9]+(-[a-z0-9]+)*", scene_id):
        raise Problem("id : minuscules sans accent, chiffres et tirets seulement")
    if not title.strip():
        raise Problem("le titre est vide")
    sources = {"day": Path(day), "night": Path(night)}
    MEDIA.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=MEDIA, prefix=".ajout-") as folder:
        tmp = Path(folder)
        problems = review(sources, tmp)
        if problems:
            raise Problem("décor refusé, rien n'a été modifié\n  - " + "\n  - ".join(problems))

        out = tmp / "scene"
        out.mkdir()
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(lambda item: make_phase(item[1], item[0], out), sources.items()))
        crop = "scale=124:52:force_original_aspect_ratio=increase,crop=76:52"
        ffmpeg("-i", out / "day.png", "-i", out / "night.png", "-filter_complex",
               f"[0:v]{crop}[a];[1:v]{crop}[b];[a][b]hstack", "-frames:v", 1, out / "thumb.png")

        target = MEDIA / scene_id
        if target.exists():
            # Media/ n'est pas dans git : on garde toujours la version remplacée.
            backup = ROOT / "build/previous-media" / f"{scene_id}-{time.strftime('%Y%m%d-%H%M%S')}"
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(str(target), str(backup))
            print(f"Ancienne version gardée dans {backup.relative_to(ROOT)}")
        shutil.move(str(out), str(target))

    scenes = catalog()
    known = next((s for s in scenes if s["id"] == scene_id), None)
    if known:
        known["title"] = title
    else:
        scenes.append({"id": scene_id, "title": title})
    lines = ",\n".join("    " + json.dumps(s, ensure_ascii=False).replace("{", "{ ").replace("}", " }") for s in scenes)
    CATALOG.write_text('{\n  "scenes": [\n' + lines + "\n  ]\n}\n")
    SUMS.write_text("".join(f"{digest(p)}  {p.relative_to(MEDIA)}\n" for p in expected(scenes)))
    check()


def catalog():
    return json.loads(CATALOG.read_text())["scenes"]


def expected(scenes):
    return [MEDIA / s["id"] / f for s in scenes for f in FILES]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def check():
    scenes = catalog()
    problems = []
    paths = expected(scenes)
    sums = dict(reversed(line.split("  ", 1)) for line in SUMS.read_text().splitlines())
    for path in paths:
        name = str(path.relative_to(MEDIA))
        if not path.exists():
            problems.append(f"manquant : Media/{name}")
        elif sums.pop(name, None) != digest(path):
            problems.append(f"modifié sans passer par scene.py : Media/{name}")
        elif path.name in ("day.mp4", "night.mp4"):
            problems += [f"{path.parent.name}/{p}" for p in master_problems(path)[1]]
    problems += [f"en trop dans MEDIA.sha256 : {name}" for name in sums]
    ids = {s["id"] for s in scenes}
    problems += [f"dossier absent de scenes.json : Media/{d.name}" for d in MEDIA.iterdir()
                 if d.is_dir() and not d.name.startswith(".") and d.name not in ids]
    if problems:
        raise Problem("médias incohérents\n  - " + "\n  - ".join(problems))
    print(f"Médias OK : {len(scenes)} décors, {sum(p.stat().st_size for p in paths) / 1e6:.0f} Mo")


if __name__ == "__main__":
    try:
        if len(sys.argv) == 6 and sys.argv[1] == "add":
            add(*sys.argv[2:])
        elif sys.argv[1:] == ["check"]:
            check()
        elif len(sys.argv) == 4 and sys.argv[1] == "test":
            test(*sys.argv[2:])
        else:
            sys.exit(__doc__)
    except Problem as error:
        sys.exit(f"ERREUR : {error}")
