# Create a scene for OtterScreen

[Version française](creer-un-decor.md)

Anyone can propose a scene. This guide covers what to provide, what the app does with it, the rules, and how review works.

## What a scene is

A scene is **two films of the same place**: one by day, one by night. Each loops on the desktop. You provide those two files and the app makes the rest:

| From your two films | What it is for |
|---|---|
| A cross-fade from one to the other | Dawn and dusk: the change takes one hour |
| A lighter version at 12 frames per second | Playback on battery |
| The first frame of each film | The three still-image modes and the menu thumbnail |

## The spirit

- **A calm place.** It is a wallpaper: people work on top of it. It should rest the eye, not pull at it all day.
- **Small events, spaced out.** A koi surfacing for four seconds every forty, a butterfly landing: these make people glance at it now and then. Current scenes have five or six per loop.
- **Always a little life.** Between events, something moves gently: steam, water, a lantern.

## Technical rules

The check script rejects a video that breaks any of these.

| Criterion | Value |
|---|---|
| Files | two videos, day and night, same size and same length |
| Codec | H.264 or HEVC, in `yuv420p` |
| Frame rate | 24 frames per second |
| Width | 1920 to 3840 px |
| Length | 20 to 90 s |
| Bitrate | 6 Mbit/s at most |
| Loop | the last frame looks like the first (SSIM of at least 0.97) |

Some rules the script cannot see. We check them by eye:

- **Panoramic format**, close to 2.4:1 (3840 × 1600, for example). Current scenes are 3440 × 1434 or 1942 × 810.
- **Same framing by day and by night.** During the cross-fade the two films overlap, so everything that stays still must sit in the same place.
- **No sound.** The audio track is removed.
- **No text**, logo or signature in the picture.

## Framing

The picture fills the screen without distortion, so it gets cropped, more or less depending on the display:

| Display | Visible width of your picture |
|---|---|
| Ultrawide 21:9 | almost all of it |
| 16:9 | about three quarters |
| MacBook (16:10) | about two thirds |

- Keep the subject and the events within the **middle 60%** of the width.
- Put nothing important at the very top (menu bar, notch) or the very bottom (Dock).

## Saving energy

An animated wallpaper runs for hours. On a MacBook Air M5 we measure about 0.4 W more than a still image on battery, and 0.7 W plugged in. To keep your scene within that budget:

- **Slow, local motion.** One moving area costs little. The whole picture moving costs a lot.
- **Avoid** grain, noise, rain or snow over the whole picture for the whole loop, camera moves and fast flicker. They raise the bitrate, and with it the work the Mac does.
- **Aim for 2 to 4 Mbit/s**, like the current scenes. The maximum of 6 is a limit, not a target.
- **Check your film at 12 frames per second**, the rate used on battery. An event shorter than a quarter of a second disappears.

  ```bash
  ffmpeg -i day.mp4 -vf fps=12 test-12.mp4
  ```

The app does the rest: it pauses when windows cover the desktop, during sleep and in Low Power Mode.

## Still modes

Many people choose a still image. **The first frame of each film** then becomes the wallpaper, and the thumbnail in the menu.

- Start the loop at a calm moment, with no event under way.
- The first frame must look good on its own, by day and by night.

## Check your videos

You need [Python 3](https://www.python.org) and [ffmpeg](https://ffmpeg.org). Download the file [`scripts/scene.py`](../scripts/scene.py): it is enough on its own, you do not need the rest of the repository.

```bash
python3 scene.py test day.mp4 night.mp4
```

The script prints the size, length, bitrate and loop quality, then the list of what to fix. Its messages are in French: `largeur` is width, `durée` is length, `débit` is bitrate, `images/s` is frames per second, and `la boucle saute` means the loop jumps.

Also watch each film on a loop, full screen, for at least a minute. That is where a jumping loop or a tiring motion shows.

## Propose your scene

1. Put your two videos online at an address we can download from (a shared folder, for example).
2. Open a [scene proposal](https://github.com/RoYaL63/OtterScreen/issues/new?template=proposer-un-decor.yml) and fill in the form: the title, the links, the list of events with their times, and the name to credit.
3. We answer in the proposal. We may ask for changes, or decline and say why.
4. Once accepted, the scene joins the catalogue and the project page, with your name.

## Conditions

By proposing a scene, you confirm that:

- **It is your work**, or you have the right to share it. If you used an AI tool or purchased assets, say which: their terms must allow this distribution.
- **It contains nothing protected**: no brand, logo, character or world from an existing work, and no recognisable real person.
- **It suits everyone**: no violence, sexual content, hate, political message or advertising.
- **You remain the author.** You allow OtterScreen to distribute your scene free of charge, in the app and on its page, and to make the derived versions described above. Your name is credited.
- **You can withdraw it.** At your request we remove it from the catalogue at the next update. Copies already downloaded stay on their users' Macs.

The otter is optional.

## What we decline

- A video the script rejects. The thresholds are not negotiable: they protect everyone's battery.
- A scene that breaks the conditions above.
- A scene too close to one already available.
- A restless scene, or one whose loop shows.
