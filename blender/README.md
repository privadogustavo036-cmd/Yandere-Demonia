# Obsessive Heart: Sakura Academy — Blender (v3, poster style)

Characters and scenery modeled as **real 3D meshes** in Blender, generated
by a reproducible Python script (`bpy`).

V3 follows the approved Canva poster (`../art/canva-poster.png`): maximum
effort on the protagonist, everyone else in the same detailed anime style.

## Yuna (protagonist, foreground)

- **Hair**: dozens of tapered ribbon strands in three layers plus a layered
  pointed fringe and face-framing side locks; dark base with a pink fresnel
  rim, sheen and clearcoat baked into the shader; pink strand tips.
- **Face**: layered anime eyes (sclera, gradient iris, dark rim, pupil,
  double highlights and a tiny heart inside each iris), thick lash lines
  with wings and individual spikes, lower lashes, brows, blush patches with
  hatch strokes, small nose and smiling mouth. Skin uses subsurface
  scattering.
- **Demon traits**: curved segmented pink horns with ring ridges, bat wings
  with scalloped membrane, finger bones and claws, heart-tipped tail.
- **Poster dress**: pink bodice with lace neckline, heart buttons and
  choker, big puff sleeves with gather rings and lace cuffs, three-tier
  pleated skirt with layered lace frills, waist and back bows, frill socks
  and Mary-Jane shoes with heart buckles.
- **Pose**: static poster pose, hands pressed to her cheeks with curled
  fingers (no rig yet).
- Two rings of orbiting hearts.

## Ren and rivals

Same detailed anime style with less geometry: sailor uniforms (white
blouse, navy collar with stripes, red bow, pleated skirt with hem frill) for
the rivals, open navy jacket for Ren, layered ribbon hair, gradient irises
and blush.

## Scenery and rendering

- Courtyard with stone joints and a wet-sheen glow strip, central fountain
  with water jets, school building with lit windows, sakura trees built
  from hundreds of blossom clusters, foreground framing branches, falling
  and ground petals, floating hearts and sparkles.
- Sunset gradient sky, warm low sun, pink rim light, soft face fill,
  depth of field focused on Yuna.
- Cycles CPU render, 1280×720, denoising. Scene statistics from the build:
  ~1,545 objects, ~3.0M triangles total, ~874k on Yuna alone.

## Files

- `yandere-demonia.blend` — full scene (cast, fountain, courtyard, school,
  sakuras, camera).
- `models/yuna.glb`, `models/ren.glb`, `models/rival.glb` — characters
  exported as binary glTF, ready for engines. Note: Yuna's GLB keeps the
  poster pose (hands on cheeks) and the orbiting hearts.
- `build_scene.py` — reproducible script that builds everything from scratch.
- `../art/blender.png` — final 1280×720 render.

## Open and render

```bash
blender blender/yandere-demonia.blend
```

Rebuild everything from scratch (headless), from the project root:

```bash
blender --background --python blender/build_scene.py
```

On low-RAM machines, build without rendering and render the `.blend`
afterwards:

```bash
SKIP_RENDER=1 blender --background --python blender/build_scene.py
blender --background blender/yandere-demonia.blend \
  --python-expr "import bpy; s=bpy.context.scene; s.cycles.samples=28; s.render.threads_mode='FIXED'; s.render.threads=3; s.render.filepath='$PWD/art/blender.png'" \
  --render-frame 1
mv art/blender.png0001.png art/blender.png
```

Environment knobs: `SKIP_RENDER`, `SAMPLES`, `THREADS`, `RES_PERCENT`,
`OUTPUT`.

## Techniques

- Custom tube meshes along Catmull-Rom curves (arms, horns, branches,
  lashes, tail), flat tapered ribbons (hair strands), lathe profiles with
  scalloped waves (skirts, frills, bodices, fountain), extruded hearts.
- Subdivision surface and bevels throughout; high-segment primitives.
- Principled BSDF with subsurface skin, fabric/hair sheen, clearcoat,
  procedural noise bump, fresnel hair rim, gradient irises, transmissive
  fountain water.

## Honest limitations

Still stylized anime, not photorealistic and not a professional final model:
no rig or animation, no hand-painted textures, hair is ribbons rather than
individual strands/cards, faces are simple sculpted primitives, and the
scenery is low-detail behind the depth of field. It is a real, exportable
3D base in the poster's style, ready to evolve.
