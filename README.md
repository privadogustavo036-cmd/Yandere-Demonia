# Obsessive Heart: Sakura Academy

A playable prototype in **C++20 + C#/.NET 10**, built for Gustavo.
(Formerly *Coração Obsessivo: Academia Sakura* / *Yandere Demônia* — the
repository migrated to English in v0.5.0.)

You play **Yuna**, an adult anime demon girl (21) infiltrating a university
academy. She is obsessed with **Ren** (22), but first she must complete the
Day 1-3 missions: collect 5 heart fragments, watch Ren without being seen,
deal with her rivals, hide from Teacher Kaede, give Ren a gift, and confess
under the sakura before the obsession spirals out of control.

## Downloads

Native only — **Windows, Linux, and Android** (the web/WebView version
was removed in v0.6.0):

- **Windows**: `YandereDemonia-Windows.zip` from **Releases**, extract,
  open `YandereDemonia.exe` (self-contained, no .NET install needed).
- **Linux**: `ObsessiveHeart-Linux.tar.gz`, extract, run
  `./YandereDemonia` (x86_64, self-contained).
- **Android**: `ObsessiveHeart-Android.apk` (Android 8.0+, arm64) — a
  pure native NativeActivity + Vulkan game with the full C++ core inside.
- Plus native Vulkan scene apps for Windows and Linux.

Details and SHA-256 hashes live in `dist/README-DOWNLOADS.md`; build
scripts are in `builds/`.

## How to play

```bash
./build.sh
./run.sh
```

Controls:

- `WASD` or arrow keys — move
- `E` — interact, hide in a locker, talk/gift/confess next to Ren,
  scare a rival up close
- `Q` — demon dash (last direction, with cooldown)
- `X` — banish a rival standing next to Yuna
- `1`-`6` — use a backpack item
- `P`/`F2` — render a screenshot to `art/`
- `H` help, `Space` pause, `R` restart, `Esc` quit

Legend: `Y` Yuna, `R` Ren, `r` rivals, `T` teacher, `H` heart, `L` locker,
`S` sakura, `K` locker key, `P` sleep potion, `A` anonymous letter,
`G` gift, `C` camera, `M` demon amulet.

## Missions (v0.4.0)

8 missions across 3 days, identical in the C++ core on Windows, Linux,
and Android: first fragments, watching Ren, marked territory, hiding in
a locker, almost there, a quiet gift, the last fragment, and the confession
under the sakura. The confession only unlocks on the last mission.

## Inventory, elimination, relationships (v0.5.0)

- **Backpack**: 6 items lying around the academy — Locker Key, Sleep
  Potion, Anonymous Letter, Gift for Ren, Camera, Demon Amulet.
  Consumables are spent on use; the key, camera, and amulet are permanent
  (the key calms Yuna while hidden, the amulet makes banishing cheaper and
  the dash recharge faster, the camera photographs Ren or gathers evidence
  on rivals).
- **Eliminating rivals** (fictional and non-graphic): scare them off with
  `E`, **banish** them to the demon realm with `X` (high sanity cost),
  put them to **sleep** with the potion, or get them **expelled** with the
  anonymous letter (low suspicion). If Teacher Kaede witnesses it,
  suspicion spikes and her relationship drops.
- **Relationships**: Ren, each rival, and Teacher Kaede have meters from
  -100 to 100 that react to your actions. The confession requires Ren at
  50+ (watching him, the gift, talking, and photos all help); 90+ unlocks
  the special ending.

## Blender + Canva

- `blender/` — characters modeled in **Blender 5.3** via a reproducible
  script (`build_scene.py`), the scene in `yandere-demonia.blend`, exported
  models in `blender/models/*.glb` (Yuna, Ren, rival), and a render in
  `art/blender.png`. Downloadable pack in the Release:
  `YandereDemonia-Modelos3D.zip`.
- `art/canva-poster.png` — the official poster made in **Canva** from the
  Vulkan screenshot.

## Architecture

- `native/` — C++20 core: academy map, AI/patrols, missions, inventory,
  elimination, relationships, obsession/suspicion/sanity, win/lose, and a
  960x540 software renderer that draws the anime scene (academy, sakuras,
  horns, wings, HUD).
- `csharp/` — C# client that calls the C++ core via P/Invoke and presents
  the game in the terminal.
- `native/vulkan/` — native Vulkan apps: Windows (Win32) and Linux (XCB)
  scene renderers, and the Android NativeActivity game (core + Vulkan
  HUD/map rendering, touch controls).
- `builds/` — reproducible native build scripts for Windows, Linux, and
  Android.
- `tests/` — automated core tests.
- `docs/design.md` — full-game vision and the road to realistic 3D graphics.

## Vulkan renderer

Gustavo asked for the "Vulkan 1.8 graphics API". A loving correction:
**Vulkan 1.8 does not exist** — the latest API version is **1.4**
(specification 1.4.371 as of Dec/2026). So the game got a real
**Vulkan 1.4** renderer:

- `native/vulkan/vulkan_renderer.cpp` — Vulkan instance/device/pipeline,
  offscreen rendering, and frame readback.
- `shaders/scene.vert` + `shaders/scene.frag` — a raymarched 3D scene
  (SDF) in GLSL compiled to SPIR-V: academy with lit windows, sakuras, and
  detailed anime 3D characters (anime proportions, bangs and hair strands,
  big shiny eyes, frilled skirt, curved horns, layered bat wings, and a
  little heart-tipped tail).
- **Ultra mode**: ray-traced soft shadows, ray-traced reflections on the
  wet courtyard and glass, ambient occlusion, approximate GI with a pink
  sakura bounce, PBR-ish materials with Fresnel, FBM clouds, bloom, ACES
  tonemapping, vignette, film grain, and 2x supersampling (renders
  2560x1440, delivers 1280x720).
- Frame verified on the Mesa Lavapipe software driver (`llvmpipe`,
  Vulkan 1.4.318), since this VM has no GPU. On a real GPU it runs the
  same, only fast.

```bash
./build-vulkan.sh
./build/game/yandere_vulkan art/vulkan.ppm shaders 1280 720 1.25
```

## About "realistic graphics"

Honestly: it is **not** photorealistic yet — it is stylized anime 3D
rendered through Vulkan, with real light and shadow. Photorealism needs
high-quality models/textures, PBR, ray tracing, and a GPU — the road is in
`docs/design.md`, and **Angius** is the bet for running heavy engines in
the future.
