# AGENTS.md

## Project

Pocket DiT: Landscape Sampler is an Arduino/PlatformIO firmware demo for:

- M5Stack StickS3
- M5Stack Cardputer ADV

It is a procedural pixel-art landscape generator that pretends to be a tiny diffusion sampler. It does not run a neural network and must not depend on external image files, network resources, or storage.

## Build

Use PlatformIO:

```bash
pio run -e m5stick_s3
pio run -e cardputer_adv
```

Upload:

```bash
pio run -e m5stick_s3 -t upload
pio run -e cardputer_adv -t upload
```

## Main Files

- `src/main.cpp`: Arduino setup/loop, scene generation, fake denoising animation.
- `src/device.cpp`: M5 device init, input, display output, scaling, RGB565 display conversion.
- `src/scene.h` / `src/scene.cpp`: tokens, palettes, compatibility rules, `buildScene(seed)`.
- `src/renderer.h` / `src/renderer.cpp`: low-res framebuffer rendering and denoising frames.
- `src/rng.h` / `src/rng.cpp`: deterministic seeded RNG.
- `src/config.h`: render resolution, animation config, display conversion flags, token debug switches.

## Device Notes

Keep device-specific code isolated in:

- `initDevice()`
- `anyButtonPressed()`
- `presentBuffer()`

StickS3 uses landscape rotation in `initDevice()`.

The renderer internally uses standard RGB565. Display output may need byte/channel conversion. Current defaults:

```cpp
#define POCKET_DIT_PUSH_BYTE_SWAP 1
#define POCKET_DIT_PUSH_RB_SWAP 0
```

If yellow/orange appears blue/purple, check these flags before changing palettes.

## Art Direction

Default style is Y2K high-saturation digital fantasy pixel art, not muted natural landscape art.

Large-area colors should lean toward:

- deep blue
- indigo
- violet
- cyan
- aqua
- sunset orange

Avoid large areas of:

- olive green
- muddy yellow-green
- dirty grass green
- dull brown
- beige landscape realism

Palette fields are semantic and must not be used interchangeably. For example:

- Sun: `sunCore`, `sunGlow`
- Moon: `moonCore`, `moonGlow`
- Sky: `skyTop`, `skyBottom`, optional `neonAccent` for aurora accents
- Mountains: `mountainLight`, `mountainDark`, `snow`
- Forest: `forestNear`, `forestFar`, `fog`, optional `neonAccent`
- Water: `water`, `waterLight`
- Clouds: `cloudBase`, `cloudHighlight`
- Rocks/cliffs: `rock`, `cliffLight`, `cliffDark`

Do not use random palette fields for unrelated objects.

## Scene System

Scene generation is not fixed scene presets and not free random pixels. It is:

```text
seed -> layout prior -> compatible tokens -> shared layout parameters -> renderer
```

Current layout priors:

- `PRIOR_ALPINE_PEAKS`
- `PRIOR_FOREST_CORRIDOR`
- `PRIOR_DIAGONAL_COAST`
- `PRIOR_CANYON_VALLEY`
- `PRIOR_LAKE_BASIN`
- `PRIOR_AURORA_ICEFIELD`
- `PRIOR_MESA_MONUMENT`
- `PRIOR_ISLAND_LAGOON`
- `PRIOR_NIGHT_CITY_COAST`
- `PRIOR_DUNE_RUINS`

When adding a prior, provide compatible sky/main/mid/foreground/detail token pools in `buildScene()`.

## Renderer Rules

Prefer simple, readable landscapes over visual clutter.

Each draw function should draw one recognizable semantic class:

- sky
- mountain / peak / ridge
- tree / trunk / root
- river / creek / lake / ocean
- coast / beach / cliff
- rock / snow / cloud / fog / star / sun / moon
- landmark
- sparse pixel grain

Do not add abstract blobs, random decorative marks, unlabeled shapes, random dot clusters, or isolated horizontal/diagonal lines. If an element cannot be clearly named, delete or rewrite it.

All details must be region-bound:

- stars only in sky
- clouds only in sky
- wave lines only on water
- snow highlights only on snow/ice/mountain snow
- tree trunks only in forest compositions
- landmarks only anchored to ground/coast/foreground regions
- pixel grain only as rare 1px brightness changes

Light shafts were intentionally removed because they read as ambiguous without enough context. Do not reintroduce them unless they are visually tied to cloud geometry.

## Landmarks

Landmark detail tokens:

- `DETAIL_LANDMARK_EIFFEL`
- `DETAIL_LANDMARK_PYRAMID`
- `DETAIL_LANDMARK_SPHINX`
- `DETAIL_LANDMARK_GREAT_WALL`

Only one landmark should appear in a scene. Landmarks must be anchored to the ground/coast/foreground and drawn as recognizable silhouettes or block forms, not random decorations.

## Denoising Animation

Fake denoising must be target-image plus Gaussian noise, not patch/block noise.

Current schedule:

```text
255 -> 225 -> 175 -> 95 -> 0
```

The first frame should be pure Gaussian noise. The final frame must exactly copy the target framebuffer.

## Debug Switches

`src/config.h` contains per-token renderer switches. Set a token switch to `0` to isolate visual issues.

Use these switches when a token produces unclear objects instead of guessing from the full composite image.

## Development Constraints

- Keep memory static; avoid dynamic allocation.
- Keep framebuffer low resolution and scale with nearest neighbor.
- Preserve deterministic seeded generation. Rendering should depend on `Scene.seed` and local `Rng`, not global `random()`.
- Avoid external files, images, fonts, and network resources.
- Prefer clear shape language over more details.
