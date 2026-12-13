# Obsessive Heart: Sakura Academy — Blender (v4, realism push)

Characters and scenery modeled as **real 3D meshes** in Blender, generated
by a reproducible Python script (`bpy`). V4 pushes realism as far as this
machine allows on top of the v3 poster style — and this time **every**
character got the total upgrade, not just Yuna.

## What changed in v4

- **All characters at full detail**: Ren and both rivals now use the same
  detail level as Yuna — 4-layer ribbon hair (17 strands per layer),
  layered pointed fringe, face-framing locks, full face detail (lash
  spikes, lower lashes, blush hatching), refractive **cornea domes** over
  the eyes, gold trim (belt buckle, dress button rings).
- **Geometry**: denser tubes/ribbons/lathes everywhere, more sakura
  blossoms and petals. Every character also gets **one extra subdivision
  level at render time** (capped at render level 2 — the uncapped version
  was ~14.9M triangles and OOM-killed the render sync in this VM).
- **Materials (PBR)**: refined SSS skin, anisotropic sheen hair with
  fresnel pink rim, woven-fabric bump on the dress, **procedural lace
  alpha** (voronoi holes), procedural stone (color mottling + voronoi
  grain bump + roughness variation), transmissive fountain water
  (IOR 1.333) with a fake-caustics emissive floor, metallic gold,
  transmissive dark windows, SSS wing membrane.
- **Light**: real **Nishita sky** (low sun) blended into the poster sunset
  gradient, warmer/stronger sun with softer shadows, pink rim, face fill,
  depth of field at f/2.8, camera closer to Yuna like the poster.
- **Cycles**: 12 max bounces, transmission/glossy depth, reflective and
  refractive caustics, light tree, indirect clamp, OpenImageDenoise.
- **Dark variant**: `render_dark.py` restyles the saved scene into the
  brutality/psychopath tone — red/purple night, fog volume, glowing eyes
  and hearts — and renders `../art/blender-dark.png` without touching the
  main `.blend`.
- **Bloom/vignette**: Blender 5.3's compositor is GPU-only and cannot run
  headless in this VM (no libEGL), so `post_process.py` applies a
  bright-pass bloom + vignette + saturation lift with PIL instead.
  Raw renders are kept as `*.raw.png`.

## Measured statistics (build log)

- **957 objects** (small scenery meshes are joined into 5 big ones —
  with ~2,021 separate objects the Cycles sync phase OOM-killed the VM;
  same geometry, joined, renders fine).
- **~4.27M authored triangles, ~8.29M at render time** (estimate from
  base meshes × subdivision levels).
  - Yuna: ~1.19M authored / ~2.97M render
  - Ren: ~0.70M / ~1.41M
  - Each rival: ~0.86M / ~1.62M
- Cycles peak memory during the main render: **~1.1 GB** reported by
  Cycles; main render 1280×720, 36 samples, ~7m16s on this VM.
- GLBs (authored subdivision, engine-ready): `yuna.glb` 26 MB,
  `ren.glb` 16 MB, `rival.glb` 19 MB. Yuna's GLB keeps the poster pose
  (hands on cheeks) and the orbiting hearts.

## Files

- `yandere-demonia.blend` — full scene (cast, fountain, courtyard, school,
  sakuras, camera).
- `models/yuna.glb`, `models/ren.glb`, `models/rival.glb` — characters
  exported as binary glTF.
- `build_scene.py` — reproducible script that builds everything from scratch.
- `render_dark.py` — dark brutality-tone render from the saved scene.
- `post_process.py` — bloom/vignette pass for both renders.
- `../art/blender.png` — main 1280×720 render.
- `../art/blender-dark.png` — dark variant render.

## Open and render

```bash
blender blender/yandere-demonia.blend
```

Rebuild everything from scratch (headless), from the project root:

```bash
SKIP_RENDER=1 blender --background --python blender/build_scene.py
blender --background blender/yandere-demonia.blend \
  --python-expr "import bpy; s=bpy.context.scene; s.cycles.samples=36; s.render.threads_mode='FIXED'; s.render.threads=3; s.render.filepath='$PWD/art/blender'" \
  --render-frame 1
mv art/blender0001.png art/blender.png
blender --background blender/yandere-demonia.blend --python blender/render_dark.py
python3 blender/post_process.py art/blender.png art/blender-dark.png
```

Environment knobs: `SKIP_RENDER`, `SAMPLES`, `THREADS`, `RES_PERCENT`,
`OUTPUT` (dark render: `SAMPLES`, `THREADS`, `OUTPUT`).

## Honest limitations

Still stylized anime, not photorealistic: no rig or animation, no
hand-painted textures, hair is ribbons rather than strands/cards, faces
are simple sculpted primitives, scenery is low-detail behind the depth
of field, and the render subdivision cap is a RAM compromise. It is a
real, exportable 3D base in the poster's style, pushed as far as this
machine allows.
