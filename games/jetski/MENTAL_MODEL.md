# Jetski on PSP

The title, countdown, race, pause and results are states in `main.c`. Each
vblank advances one tick and reads the PSP pad. All arithmetic in the game
is integer. The standalone Allegrex target has no C library dependency.

## Track coordinates

The checked-in `courses.h` builds without any other checkout. To update it,
place [more-cartwheel-examples](https://github.com/monteslu/more-cartwheel-examples) beside
this repo, rebuild its cart course headers and run `node courses.mjs` here. The
converter stores the same 256 points and tangent directions per track,
distances along the course and required buoy sides. It narrows lateral
offsets for the shorter steering range. No generated terrain textures,
models or game data files need to accompany the ELF.

The path wraps, race distance does not. A signed lateral coordinate
measures rightward displacement in centimetres. A tangent of (1024, 0)
points along positive world X. The camera follows the tangent. Momentum
and curvature move the rider across it. Throttle, braking and boost set
forward speed. The rider can steer less aggressively while airborne.
Buoy crossings test the segment swept during a tick. Reserve builds on
clean gates and jumps. AI opponents run independent pace and lane cycles.

## Presentation

`ge.h` contains the PSP graphics command list setup and bitmap type,
adapted from romdev's racing example. `water.h` samples the same swell as
the physics on a perspective grid and submits one triangle strip per
row pair. Shading combines slope, reflections and projected ripples.
A local 512 × 512 ripple texture follows the water in world coordinates.
The GE filters it over the near surface. A second pass uses a 32-metre
wind field with ABGR4444 texels. The build bakes this field into 512 KiB
to avoid spending the first menu frames generating noise. The two layers
drift in opposite directions. The fine pass reuses the first pass's
vertex positions, fades with distance and ends after row 16. The far surface uses vertex colors
to keep the detail from shimmering. The build generates a 2048 × 128 panorama per
course as four RGB565 texture pages. Camera heading selects the visible
columns. The water samples that same panorama at displaced angles to
approximate reflections. Shorelines use eight RGBA5551 cutouts per course
with varying scale and orientation. Rippling strips mirror them below the
waterline. Edit `tools/horizons.mjs` and `tools/banks.mjs` to regenerate
the images during the next build. The assembler embeds the generated binary
data from `src/`.

`harbor.h` places the bridge in the local track tangent frame. Each
4.64-metre road panel projects separately to keep nearby geometry
within GE coordinate limits. The boats bob with the sampled swell beyond
the steering boundary. They and the bridge are scenery only.

`hull.h` builds close craft and pilots from 3D panels. Each craft uses
the local tangent and the wave heights across its beam and along the hull
to roll and pitch. In the air the launch velocity controls pitch. The pilot
leans into a turn and crouches while accelerating and landing. The GE draws
the panels in depth buckets. Distant riders switch to a simplified silhouette
at 27 metres. `riders.h` projects recent positions onto the water for the wake,
leaving gaps when the craft is airborne.

`display.h` draws the
480 by 272 overlay. The framebuffer stride is 512 pixels.

`tests/jetski-psp.mjs` in the repository root uses romdev to play the ELF or PBP
in PPSSPP. Capture the menu, steering and an entire lap after changing
the simulation. A fixed-address ELF running in PPSSPP does not establish
retail firmware compatibility or frame rate on a physical PSP.
