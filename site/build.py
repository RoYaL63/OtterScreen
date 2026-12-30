#!/usr/bin/env python3
"""Construit la page publique, une version par langue.

  python3 site/build.py            écrit build/site
  python3 site/build.py --serve    écrit puis sert la page sur http://localhost:8765/OtterScreen/

Contenu : lang/<code>.json (textes), scenes.json (animations et horaires),
template.html, style.css, script.js. Aucune dépendance.
"""
import html, json, pathlib, plistlib, re, shutil, sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
OUT = ROOT / "build" / "site"
BASE = "https://royal63.github.io/OtterScreen/"
REPO = "https://github.com/RoYaL63/OtterScreen"
ISLAND = "https://github.com/RoYaL63/OtterIsland/releases/latest/download/OtterIsland.dmg"
DOWNLOAD_MB = 225  # taille du .dmg, à mettre à jour avec scripts/dmg.sh

# Code du dossier -> balise de langue. L'anglais est à la racine.
LANGS = {"en": "en", "fr": "fr", "es": "es", "pt": "pt-BR", "de": "de", "it": "it",
         "nl": "nl", "ja": "ja", "zh": "zh-Hans", "ar": "ar"}
RTL = {"ar"}
COMMA = {"fr", "es", "pt", "de", "it", "nl"}  # langues qui écrivent 0,4 et non 0.4

# Liens d'ambassadeur et de parrainage : (nom, adresse, clé du texte).
LINKS = [
    (None, "https://ressources.cube.fr/l/j4nb7bn", "l_community"),
    ("École Cube", "https://ressources.cube.fr/l/myd27c7", "l_ecole"),
    ("Lovable", "https://lovable.dev/invite/265ZPB4", "l_lovable"),
    ("Dreamflow", "https://dreamflow.app/?grsf=augustin-0dlzrd", "l_dreamflow"),
    ("Hostinger", "https://hostinger.fr?REFERRALCODE=5QYMAILLEWXJ", "l_hostinger"),
    ("Wispr Flow", "https://wisprflow.ai/r?AUGUSTIN29", "l_wispr"),
    ("Comet", "https://www.perplexity.ai/browser/invite-ga", "l_comet"),
    ("Proton", "https://pr.tn/ref/6YCJEFG7", "l_proton"),
]
# Les libellés du menu de l'app, dans l'ordre de m1 à m6.
MENU = ["Animation adaptative", "Animation de jour", "Animation de nuit",
        "Image fixe automatique", "Image fixe de jour", "Image fixe de nuit"]

esc = html.escape


def clock(seconds):
    s = round(seconds)
    return f"{s // 60}:{s % 60:02d}"


def typography(code, text):
    """Espaces insécables : ponctuation française, et nombres avec leur unité."""
    if code == "fr":
        text = re.sub(r" (?=[:;?!»%])|(?<=«) ", "\u00a0", text)
    return re.sub(r"(?<=\d) (?=(?:h|%|MB|Mo|W|Mbit|Uhr|uur)\b|%)", "\u00a0", text)


def load():
    scenes = json.loads((HERE / "scenes.json").read_text())
    app = {s["id"] for s in json.loads((ROOT / "scenes.json").read_text())["scenes"]}
    if set(scenes) - app:
        sys.exit(f"décor absent de l'app : {', '.join(set(scenes) - app)}")
    if app - set(scenes):
        print(f"À faire : la page ne montre pas encore {', '.join(app - set(scenes))}", file=sys.stderr)
    texts = {code: {k: typography(code, v) for k, v in json.loads((HERE / "lang" / f"{code}.json").read_text()).items()}
             for code in LANGS}
    for code, t in texts.items():
        gap = set(texts["en"]) ^ set(t)
        if gap:
            sys.exit(f"lang/{code}.json : clés en trop ou manquantes : {', '.join(sorted(gap))}")
    for id, scene in scenes.items():
        for key in [id, f"{id}_always"] + [c["text"] for c in scene["cues"]]:
            if key not in texts["en"]:
                sys.exit(f"texte manquant pour le décor {id} : {key}")
        for phase in ("day", "night"):
            for ext in ("mp4", "jpg"):
                if not (HERE / "media" / f"{id}-{phase}.{ext}").exists():
                    sys.exit(f"média manquant : site/media/{id}-{phase}.{ext}")
    return scenes, texts


def credit(scene, t):
    """Auteur d'un décor proposé par un créateur : "author" et "link" dans site/scenes.json."""
    if "author" not in scene:
        return ""
    name = esc(scene["author"])
    if scene.get("link"):
        name = f'<a href="{esc(scene["link"])}" rel="noopener">{name}</a>'
    return " · " + esc(t["by"]).format(name=name)


def blocks(code, t, scenes, up):
    icon = {"day": '<svg class="i"><use href="#sun"/></svg>', "night": '<svg class="i"><use href="#moon"/></svg>'}
    icon["both"] = icon["day"] + icon["night"]
    picker, details = [], []
    for n, (id, scene) in enumerate(scenes.items()):
        picker.append(
            f'<label class="pick"><input type="radio" name="scene" value="{id}"{" checked" if n == 0 else ""}>'
            f'<span class="split" aria-hidden="true"><img src="{up}media/{id}-day.jpg" alt="" width="1280" height="534">'
            f'<img src="{up}media/{id}-night.jpg" alt="" width="1280" height="534"></span><span>{esc(t[id])}</span></label>')
        rows = "".join(
            f'<li><button type="button" data-scene="{id}" data-cue="{i}">'
            f'<span class="time" dir="ltr">{clock(c["from"])}–{clock(c["to"])}</span>'
            f'<span class="what">{esc(t[c["text"]])}</span>'
            f'<span class="when">{icon[c["when"]]}<span class="sr">{esc(t[c["when"]])}</span></span></button></li>'
            for i, c in enumerate(scene["cues"]))
        details.append(
            f'<article class="scene" id="{id}"><div class="split"><img src="{up}media/{id}-day.jpg" alt="" width="1280" height="534" loading="lazy">'
            f'<img src="{up}media/{id}-night.jpg" alt="" width="1280" height="534" loading="lazy"></div>'
            f'<div><h3>{esc(t[id])}</h3><p class="soft">{esc(t["loop"].format(n=scene["loop"]))}{credit(scene, t)}</p>'
            f'<p><strong>{esc(t["always"])}.</strong> {esc(t[id + "_always"])}</p></div>'
            f'<ul class="cues">{rows}</ul></article>')
    modes = "".join(
        f'<tr><td>{esc(t[f"m{i}"])}</td><td lang="fr" dir="ltr">{esc(name)}</td></tr>' for i, name in enumerate(MENU, 1))
    power = "".join(f'<tr><th scope="row">{esc(t[f"p{i}"])}</th><td>{esc(t[f"p{i}v"])}</td></tr>' for i in range(1, 5))
    steps = {
        1: f'<a class="btn" href="{REPO}/releases/latest/download/OtterScreen.dmg">{esc(t["download"])}</a>',
        3: f'<p class="soft">{esc(t["terminal"])}</p><div class="code" dir="ltr"><code>xattr -dr com.apple.quarantine /Applications/OtterScreen.app</code>'
           f'<button type="button" data-copy data-done="{esc(t["copied"])}">{esc(t["copy"])}</button></div>',
    }
    install = "".join(
        f'<li><h3>{esc(t[f"i{i}"])}</h3><p>'
        + esc(t[f"i{i}p"]).replace("{path}", f'<strong>{esc(t["mac_path"])}</strong>').replace("{open}", f'<strong>{esc(t["mac_open"])}</strong>')
        + f'</p>{steps.get(i, "")}</li>' for i in range(1, 5))
    faq = "".join(f'<details><summary>{esc(t[f"q{i}"])}</summary><p>{esc(t[f"a{i}"])}</p></details>' for i in range(1, 5))
    links = "".join(
        f'<li><a href="{esc(url)}" rel="sponsored noopener">{esc(name or t["community"])}</a><span>{esc(t[key])}</span></li>'
        for name, url, key in LINKS)
    # Consommation : la partie grise est le Mac lui-même, la partie ambre ce que l'animation ajoute.
    power_data = json.loads((HERE / "power.json").read_text())
    still, top = power_data["still"], power_data["full"]
    if (power_data["eco"] - still) / power_data["battery_wh"] >= 0.01:
        sys.exit("power.json : l'animation dépasse 1 % de batterie par heure, les textes energy_p1 sont à revoir")
    def w(x):
        text = f"{x:.1f}".replace(".", "," if code in COMMA else ".")
        return esc(t["watts"].format(x=text)).replace(" ", "\u00a0")
    bars = "".join(
        f'<li><span><strong>{esc(t[name])}</strong><small>{esc(t[sub])}</small></span>'
        f'<span class="val"><strong>{w(power_data[key])}</strong>' + (f'<small>+{w(power_data[key] - still)}</small>' if key != "still" else "")
        + f'</span><span class="bar"><i style="width:{still / top:.1%}"></i><i class="extra" style="width:{(power_data[key] - still) / top:.1%}"></i></span></li>'
        for key, name, sub in (("still", "e_still", "e_still_s"), ("eco", "e_eco", "e_eco_s"), ("full", "e_full", "p1v")))
    energy = {"BARS": bars, "energy_p1": esc(t["energy_p1"]).format(eco=w(power_data["eco"] - still)),
              "energy_method": esc(t["energy_method"]).format(n=power_data["rounds"])}
    return energy | {"PICKER": "".join(picker), "SCENES": "".join(details), "MODES": modes, "POWER": power,
            "INSTALL": install, "FAQ": faq, "LINKS": links}


def build():
    scenes, texts = load()
    version = plistlib.loads((ROOT / "Support" / "Info.plist").read_bytes())["CFBundleShortVersionString"]
    template = (HERE / "template.html").read_text()
    if OUT.exists():
        shutil.rmtree(OUT)
    OUT.mkdir(parents=True)
    for folder in ("media", "assets"):
        shutil.copytree(HERE / folder, OUT / folder)
    for name in ("style.css", "script.js"):
        shutil.copy(HERE / name, OUT / name)
    url = lambda code: BASE + ("" if code == "en" else f"{code}/")
    alternates = "\n  ".join(f'<link rel="alternate" hreflang="{tag}" href="{url(code)}">' for code, tag in LANGS.items())
    alternates += f'\n  <link rel="alternate" hreflang="x-default" href="{url("en")}">'
    for code, tag in LANGS.items():
        t, up = texts[code], "" if code == "en" else "../"
        data = {id: {"loop": s["loop"], "name": t[id], "cues": [{**c, "text": t[c["text"]]} for c in s["cues"]]} for id, s in scenes.items()}
        values = {k: esc(v) for k, v in t.items()}
        values["requires"] = esc(t["requires"].format(mb=DOWNLOAD_MB))
        values |= blocks(code, t, scenes, up)
        values |= {
            "LANG": tag, "DIR": "rtl" if code in RTL else "ltr", "UP": up, "URL": url(code), "BASE": BASE, "REPO": REPO,
            "ISLAND": ISLAND, "GUIDE": f"{REPO}/blob/main/docs/" + ("creer-un-decor.md" if code == "fr" else "create-a-scene.md"), "VERSION": version, "ALTERNATES": alternates, "FIRST": next(iter(scenes)),
            "LANGS": "".join(
                f'<li><a href="{up}{"" if c == "en" else c + "/"}{"" if up or c != "en" else "./"}" lang="{g}" hreflang="{g}" data-lang="{c}"'
                f'{" aria-current=true" if c == code else ""}>{esc(texts[c]["name"])}</a></li>' for c, g in LANGS.items()),
            # À la racine seulement : la langue déjà choisie, sinon celle du navigateur.
            "REDIRECT": "" if up else
                "try{var l=localStorage.lang||navigator.languages.map(function(x){return x.slice(0,2)}).find(function(x){return %s.includes(x)});"
                "if(l&&l!=='en'&&%s.includes(l))location.replace(l+'/'+location.hash)}catch(e){}" % ((json.dumps(list(LANGS)),) * 2),
            "DATA": json.dumps(data, ensure_ascii=False).replace("</", "<\\/"),
        }
        page = re.sub(r"\{\{(\w+)\}\}", lambda m: values[m[1]], template)
        target = OUT / ("" if code == "en" else code)
        target.mkdir(exist_ok=True)
        (target / "index.html").write_text(page)
    (OUT / "sitemap.xml").write_text(
        '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">'
        + "".join(f"<url><loc>{url(c)}</loc></url>" for c in LANGS) + "</urlset>\n")
    print(f"OK : {OUT.relative_to(ROOT)}, {len(LANGS)} langues, version {version}")


def serve():
    """http.server ignore les requêtes partielles, sans lesquelles une vidéo ne peut pas sauter à un instant."""
    import functools, http.server, io, os
    prefix = "/OtterScreen/"

    class Handler(http.server.SimpleHTTPRequestHandler):
        def translate_path(self, path):
            return super().translate_path(path[len(prefix) - 1:] if path.startswith(prefix) else "/introuvable")

        def send_head(self):
            wanted = re.fullmatch(r"bytes=(\d+)-(\d*)", self.headers.get("Range", ""))
            path = self.translate_path(self.path)
            if not wanted or not os.path.isfile(path):
                return super().send_head()
            size = os.path.getsize(path)
            start, end = int(wanted[1]), min(int(wanted[2] or size - 1), size - 1)
            with open(path, "rb") as f:
                f.seek(start)
                body = f.read(end - start + 1)
            self.send_response(206)
            self.send_header("Content-Type", self.guess_type(path))
            self.send_header("Content-Range", f"bytes {start}-{end}/{size}")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            return io.BytesIO(body)

        def end_headers(self):
            self.send_header("Accept-Ranges", "bytes")
            self.send_header("Cache-Control", "no-store")
            super().end_headers()

        def log_message(self, *args):
            pass

    print("http://localhost:8765" + prefix, flush=True)
    http.server.ThreadingHTTPServer(("127.0.0.1", 8765), functools.partial(Handler, directory=str(OUT))).serve_forever()


build()
if "--serve" in sys.argv:
    serve()
