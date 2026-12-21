# Cartwheel PSP Demos

Play PSP homebrew adaptations of games from [Cartwheel Engine](https://github.com/monteslu/cartwheel-engine).
These are standalone MIPS executables built in C with [romdev](https://romdev.org).
Each game adapts its original assets and rules to the handheld.

## Jetski

[Download Jetski.pbp for PPSSPP](https://github.com/monteslu/cartwheel-psp-demos/releases/download/v0.3.0/Jetski.pbp) · [PSP memory stick ZIP](https://github.com/monteslu/cartwheel-psp-demos/releases/download/v0.3.0/jetski-psp-0.3.0.zip) · [Controls and source](games/jetski/) · [Release notes](CHANGELOG.md)

![Jetski racing toward the suspension bridge at Crater Atoll](games/jetski/race.png)

[See all five courses and both chase cameras](games/jetski/README.md#course-previews)

Open `Jetski.pbp` in [PPSSPP](https://www.ppsspp.org/). For Batocera,
place that file in `roms/psp/`. For a PSP with homebrew support, extract
the ZIP at the root of the memory stick. It contains the same file at
`PSP/GAME/Jetski/EBOOT.PBP`.

Pick one of five courses
with left and right. Hold Cross to launch and accelerate. Steer past the
buoys in the direction of the arrows. Spend boost with Circle and switch
the chase camera with L. Race one lap or three against five rivals.

This playable prototype has 3D hulls and riders up close, simplified distant
competitors, and a follow camera with assisted steering.

Tested using romdev's PPSSPP core at 480×272. Physical PSP hardware has
not been tested. The PSP build requires homebrew support.

## Build

Use Node.js 24 and a running romdev server with its PSP plugin. The server
needs access to the checkout. Set `ROMDEV_URL` if it is running elsewhere
than `http://127.0.0.1:7331`. Run these commands from the repository root.

```sh
node tools/build.mjs jetski
node tools/package.mjs
node tests/jetski-package.mjs
node tests/jetski-psp.mjs views full dist/Jetski.pbp
node tests/jetski-psp-review.mjs views full
```

The build writes `games/jetski/jetski.elf`. Packaging uses the `zip` command and writes both downloads under `dist/`. The package check uses `unzip`. The gameplay tests need a
graphics-capable romdev host. See the [game guide](games/jetski/README.md)
for complete race checks and [course conversion](games/jetski/MENTAL_MODEL.md).

## Credits

[MIT license](LICENSE). Jetski's course data and the romdev client come from
[more-cartwheel-examples](https://github.com/monteslu/more-cartwheel-examples).
The PSP setup and font are adapted from the romdev racing example.
The capture checks use [Cartwheel Engine's PNG tools](https://github.com/monteslu/cartwheel-engine/blob/main/tools/lib/png.mjs).
