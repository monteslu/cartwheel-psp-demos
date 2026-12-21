# Jetski for PSP

A single-player arcade adaptation of [Jetski](https://github.com/monteslu/more-cartwheel-examples/tree/main/games/jetski). Pick a rider
and race five opponents through Crater Atoll, Cold Sound, Red Reach, Iron
Quay or Gale Bank. The camera follows the course. Steer across the channel
to take the shortest clean line through the buoys.

![Six-rider start at Crater Atoll](race.png)
![Approaching the first jump in the lagoon](ramp.png)
![Banking into a turn](lean.png)
![Airborne over the lagoon](jump.png)

## Course previews

| Crater Atoll | Cold Sound |
| --- | --- |
| ![Volcano and palms](title.png) | ![Snowy ridges](cold-sound.png) |
| **Red Reach** | **Iron Quay** |
| ![Canyon](red-reach.png) | ![Waterfront at sunset](iron-quay.png) |
| **Gale Bank** | **Wide camera at Crater Atoll** |
| ![Storm clouds](gale-bank.png) | ![Wide chase view](wide.png) |

## Play

Open [Jetski.pbp](https://github.com/monteslu/cartwheel-psp-demos/releases/download/v0.3.0/Jetski.pbp) in PPSSPP. For a homebrew-capable PSP, extract the [memory-stick ZIP](https://github.com/monteslu/cartwheel-psp-demos/releases/download/v0.3.0/jetski-psp-0.3.0.zip) at the root of the card. Check for `PSP/GAME/Jetski/EBOOT.PBP`. Testing so far is in PPSSPP.

Pick a course with left or right, a rider with
up or down, water conditions with R and one or three laps with L.
Press Cross to launch. Hold it through the countdown to accelerate.

| While racing | Action |
| --- | --- |
| D-pad left / right | Steer, or trim a jump in the air |
| Cross | Throttle |
| Down | Brake |
| Circle with Cross | Spend boost |
| L | Switch between chase and wide views |
| Start | Pause |
| Cross / Circle when paused | Resume / return to course select |
| Cross / Circle after finishing | Retry / return to course select |

Keep red buoys on your right and yellow ones on your left. The arrows
point toward the passing side. A missed buoy costs speed. Pass cleanly
and hit jumps to refill the turquoise boost meter. The gold line at
the bottom tracks progress across the race.

## Build and verify

Run `node tools/build.mjs jetski` from the repository root with romdev running.
This generates the scenery first. To repeat the romdev build directly after that step, use the following operation. Supply the absolute path to
this directory, including its headers, and an absolute output path.

```js
build({platform:"psp", path:"/absolute/path/to/games/jetski",
       output:"rom", outputPath:"/absolute/path/to/games/jetski/jetski.elf"})
```

Use `node tools/package.mjs` to wrap the ELF and title screenshot in a PBP.
For emulator tests, run these commands from the repository root. Omit the
last argument to the capture command to test the ELF directly.

```sh
for test in full crossing race outside; do
  node tests/jetski-psp.mjs "$test" "$test" dist/Jetski.pbp &&
    node tests/jetski-psp-review.mjs "$test" "$test" || exit 1
done
```

The first test covers five previews, a ramp, audio and camera controls. The
crossing test captures the bridge approach every five frames. The last two check winning and losing a lap and retrying. The tests save captures under `out/jetski-psp/`. See the
[implementation notes](MENTAL_MODEL.md) and [troubleshooting](TROUBLESHOOTING.md).

## Scope

The PBP embeds the same PSP homebrew ELF provided separately for developers. It uses a dedicated fixed-point
simulation, PSP graphics lists and PCM sound. The track geometry, buoy order,
ramps and rider names come from the original game. It includes the circuit
race only. Free roam, stunt mode, split screen, career progression, rider-eye
view and save data remain in the Cartwheel version.

Derived from romdev's [PSP racing starter](https://github.com/monteslu/romdev/tree/main/packages/romdevtools/scripts/psp).
