/* Lecteur de la page. Mêmes règles que l'app : fondu d'une heure à l'aube et au
   crépuscule, une seule ambiance lue hors fondu, pause quand on ne la voit pas. */
(() => {
  const scenes = JSON.parse(document.getElementById("data").textContent);
  const player = document.getElementById("player");
  const $ = (s, root = player) => root.querySelector(s);
  const zoom = $(".zoom"), seek = $(".seek"), marks = $(".marks"), caption = $(".caption"), toggle = $(".toggle");
  const hour = $("#hour"), clock = $("#clock"), time = $(".film .time");
  const videos = { day: $("[data-phase=day]"), night: $("[data-phase=night]") };
  const DAWN = 7, DUSK = 19; // heures de repli de l'app
  const clockFormat = new Intl.DateTimeFormat(document.documentElement.lang + "-u-nu-latn", { hour: "numeric", minute: "2-digit", timeZone: "UTC" });

  let id = Object.keys(scenes)[0];
  let wanted = !matchMedia("(prefers-reduced-motion: reduce)").matches;
  let visible = false, focus = null, position = 0;

  const clamp = (x) => Math.min(1, Math.max(0, x));
  const night = () => { const h = +hour.value; return h < 13 ? 1 - clamp(h - DAWN) : clamp(h - DUSK); };
  const phase = () => (night() >= 0.5 ? "night" : "day");
  const front = () => videos[phase()];
  const stamp = (s) => Math.floor(s / 60) + ":" + String(Math.floor(s % 60)).padStart(2, "0");
  const cues = () => scenes[id].cues.filter((c) => c.when === "both" || c.when === phase());

  // Charge et lit seulement ce qui se voit.
  function refresh() {
    const mix = night();
    videos.night.style.opacity = mix;
    for (const [name, video] of Object.entries(videos)) {
      const shown = name === "night" ? mix > 0 : mix < 1;
      if (shown && visible && (wanted || focus)) {
        const url = player.dataset.media + id + "-" + name + ".mp4";
        if (video.getAttribute("src") !== url) {
          video.src = url;
          video.currentTime = position;
        } else if (Math.abs(video.currentTime - position) > 0.4) {
          video.currentTime = position;
        }
      }
      if (shown && visible && wanted) video.play().catch(() => {});
      else video.pause();
    }
    player.classList.toggle("playing", wanted);
    toggle.setAttribute("aria-label", wanted ? player.dataset.pause : player.dataset.play);
  }

  function drawMarks() {
    const loop = scenes[id].loop;
    seek.max = loop;
    marks.replaceChildren(...cues().map((c) => {
      const mark = document.createElement("i");
      mark.style.left = (c.from / loop) * 100 + "%";
      mark.style.width = ((c.to - c.from) / loop) * 100 + "%";
      return mark;
    }));
  }

  function setHour() {
    const before = document.documentElement.dataset.sky;
    document.documentElement.dataset.sky = phase();
    const h = Math.min(+hour.value, 23.99);
    clock.value = clockFormat.format(Date.UTC(2026, 0, 1, Math.floor(h), Math.floor((h % 1) * 60)));
    hour.setAttribute("aria-valuetext", clock.value);
    if (before !== phase() || !marks.children.length) drawMarks();
    refresh();
  }

  function setScene(next) {
    id = next;
    position = 0;
    release();
    for (const [name, video] of Object.entries(videos)) {
      video.pause();
      video.removeAttribute("src");
      video.poster = player.dataset.media + id + "-" + name + ".jpg";
      video.load();
    }
    $(`[name=scene][value=${id}]`).checked = true;
    drawMarks();
    show();
    refresh();
  }

  function release() { focus = null; zoom.style.transform = ""; }

  function show() {
    seek.value = position;
    seek.setAttribute("aria-valuetext", stamp(position));
    time.value = stamp(position);
    // La plus récente l'emporte : un éclair passe devant l'oiseau posé.
    const now = focus || cues().filter((c) => position >= c.from && position <= c.to).pop();
    const text = now ? now.text : "";
    if (caption.textContent !== text) caption.textContent = text;
  }

  function goTo(cue) {
    if (cue.when !== "both" && cue.when !== phase()) hour.value = cue.when === "night" ? 22 : 13;
    focus = cue;
    position = Math.max(0, cue.from - 0.3);
    // Amène le point visé au centre, sans jamais découvrir le bord de l'image.
    zoom.style.transformOrigin = cue.at.map((p) => 100 * clamp((cue.zoom * p - 50) / (cue.zoom - 1) / 100) + "%").join(" ");
    zoom.style.transform = `scale(${cue.zoom})`;
    // Sans animation, on montre le milieu du moment plutôt que son début.
    if (!wanted) position = Math.min((cue.from + cue.to) / 2, cue.from + 3);
    visible = true;
    setHour();
    show();
  }

  for (const video of Object.values(videos)) {
    video.addEventListener("timeupdate", () => {
      if (video !== front() || video.seeking || video.paused) return;
      position = video.currentTime;
      if (focus && (position > Math.min(focus.to, focus.from + 9) + 0.4 || position < focus.from - 1)) release();
      show();
    });
  }
  toggle.addEventListener("click", () => { wanted = !wanted; refresh(); });
  seek.addEventListener("input", () => { release(); position = +seek.value; visible = true; refresh(); if (!wanted && front().getAttribute("src")) front().currentTime = position; show(); });
  hour.addEventListener("input", setHour);
  player.addEventListener("change", (e) => { if (e.target.name === "scene") setScene(e.target.value); });
  document.querySelectorAll("[data-cue]").forEach((button) => button.addEventListener("click", () => {
    if (id !== button.dataset.scene) setScene(button.dataset.scene);
    player.scrollIntoView({ block: "start" });
    goTo(scenes[id].cues[button.dataset.cue]);
  }));

  document.querySelectorAll("[data-lang]").forEach((a) => a.addEventListener("click", () => {
    try { localStorage.lang = a.dataset.lang; } catch {}
  }));
  document.querySelectorAll("[data-copy]").forEach((button) => button.addEventListener("click", async () => {
    const label = button.textContent;
    await navigator.clipboard.writeText(button.previousElementSibling.textContent);
    button.textContent = button.dataset.done;
    setTimeout(() => { button.textContent = label; }, 1600);
  }));
  const menu = document.querySelector(".langs");
  document.addEventListener("click", (e) => { if (!menu.contains(e.target)) menu.open = false; });
  document.addEventListener("keydown", (e) => { if (e.key === "Escape") menu.open = false; });

  const now = new Date();
  hour.value = now.getHours() + now.getMinutes() / 60;
  drawMarks();
  setHour();
  new IntersectionObserver(([entry]) => { visible = entry.isIntersecting; refresh(); }, { threshold: 0.15 }).observe($(".stage"));
  document.addEventListener("visibilitychange", () => { visible = !document.hidden; refresh(); });
})();
