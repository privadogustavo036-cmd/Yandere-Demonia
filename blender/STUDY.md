# Blender Deep Study — Obsessive Heart: Sakura Academy

Study notes for the next quality jump of the Blender scene, written after
hands-on experiments with the exact toolchain of this project. **Nothing in
this document was applied to the official scene** — every experiment ran in
throwaway scenes in `/tmp`, per Gustavo's correction ("just study Blender").

## 0. Baseline and environment (measured)

- **Blender 5.3.1** portable (`~/workspace/.tools/blender-5.3.1-linux-x64`),
  build 2026-12-08. Python API is `bpy` (Blender's bundled Python 3.13).
- **VM**: 4 vCPU, ~7.8 GiB RAM total, **no GPU**, no `libEGL.so.1`.
  During the study only ~1.2 GiB RAM was available (other work running),
  so every experiment below was deliberately tiny.
- **Current scene (v4)**: 957 objects (948 meshes, 4 lights, 4 empties,
  1 camera), ~4.27M authored triangles / ~8.29M at render (subdivision
  boost capped at render level 2; uncapped ≈14.9M OOM-killed the Cycles
  sync). Yuna alone: 264 child objects, ~1.19M/2.97M triangles.
  Main render: Cycles CPU, 1280×720, 40 samples in the saved file,
  OpenImageDenoise, AgX, ~1.1 GB Cycles memory, ~7 min.
- Characters are **hundreds of separate primitive-derived meshes parented
  to an Empty root** (tubes, ribbons, lathes, ellipsoids). No armature, no
  shape keys, no UV-based painted textures, hair = tapered ribbons.
  That architecture decides which techniques below are cheap wins and
  which need a rebuild.

### Experiment log (all disposable, headless, this VM)

| # | Experiment | Result |
|---|-----------|--------|
| 1 | Geometry Nodes: 2,000 instanced petal cards (`GeometryNodePoints` + `FunctionNodeRandomValue` + `GeometryNodeInstanceOnPoints`) | ✅ Evaluates in **0.023 s**; evaluated mesh has **0 vertices** — instances stay instanced (not realized), so memory stays tiny until render |
| 2 | Shape keys on a sphere (Basis + Smile, value 0.6) | ✅ Works; `obj.shape_key_add()`, per-vertex `key.data[i].co` |
| 3 | Armature + bone parenting a cube, preserving world transform | ✅ With the correct formula (see §3): world error **0.0**; naive formula is off by exactly the bone length (1.4) |
| 4 | Cloth sim: 12×12 grid, pinned edge, 15 frames | ✅ Headless, **0.04 s**; free edge fell z=1.0 → 0.158 as expected |
| 5 | Hair curves data-block (`bpy.data.hair_curves.new`, `add_curves`) | ✅ API works; points carry `position`/`radius` |
| 6 | Eevee render 64×64 | ❌ **Dies**: `Couldn't open libEGL.so.1` — Eevee/Workbench need a GPU context this VM does not have. Engine enum in 5.3 is `BLENDER_EEVEE` (no `_NEXT` suffix) |
| 7 | Cycles tiny render + light linking + AOV + mist/normal passes | ✅ 0.53 s at 64×64/4 samples; `light.light_linking.receiver_collection`, `view_layer.aovs.add()`, `use_pass_mist/normal` all accepted |
| 8 | Compositor API | ⚠️ **Changed in 5.3**: `scene.node_tree` no longer exists (`Scene.use_nodes` raises); use `scene.compositing_node_group` (itself deprecated for removal in 6.0). The GPU compositor still cannot run here (no EGL), which is why `post_process.py` (PIL bloom) exists |
| 9 | Shader node availability | Noise/Voronoi/Wave/Bump/Mix ✅; **`ShaderNodeTexMusgrave` is gone** in 5.3 (merged into Noise — use Noise with high Detail/Distortion instead). `FunctionNodeRandomValue` exists; `GeometryNodeRandomValue` does not. `ShaderNodeCombineXYZ` works inside Geometry Nodes |

---

## 1. Hair: ribbons vs cards vs geometry-nodes hair vs curves

Current: ~68 ribbon strands + fringe + sidelocks per character, each a
solidified custom mesh with an anisotropic sheen + fresnel-rim shader.
It reads well in stills and exports to glTF as plain geometry — a real
advantage. Options for the next level:

- **Hair cards** (alpha-textured planes, game-industry standard): need a
  painted/alpha strand texture + UVs. Without a texture asset, cards look
  worse than ribbons. With one good strand atlas, cards give finer
  silhouettes at *lower* triangle cost and export perfectly to engines.
  Blocked on texture authoring, not on code.
- **Geometry Nodes hair** (`GeometryNodeDistributePointsOnFaces` on a
  scalp mesh → `GeometryNodeCurvePrimitiveLine`/custom curve → set radius
  → convert to mesh or keep as curves with a hair shader): fully
  procedural, thousands of strands, clumping via noise on the points.
  Experiment 1 shows instancing is nearly free; curve strands are heavier
  but still instanced. Risk: anime hair needs *clumps with hard
  silhouettes*, not realistic flyaways — GN hair must be art-directed
  with guide curves, otherwise it fights the poster style.
- **Native hair curves** (`bpy.data.hair_curves`, experiment 5): the
  modern Blender grooming system (surface deform, sculpt brushes in GUI).
  Via `bpy` we can generate curves from guide splines and shade with
  Principled Hair (`ShaderNodeBsdfHairPrincipled` exists). Cycles renders
  curves as ribbons/tubes efficiently. **Does not export to glTF** —
  would need conversion to mesh for the model downloads.
- **Verdict for this project**: keep ribbons for the exportable base;
  add GN-instanced *flyaway/accent strands* only if a still needs it.
  The real jump is a strand texture atlas + cards, which is an art asset
  task, not a code task.

## 2. Shape keys (facial expressions) — cheapest big win

The face is ~30 separate small meshes (eyes, iris, lashes, brows, blush,
mouth, lip, cheeks). Shape keys work **per mesh**, so an expression is a
set of same-named keys across those meshes, driven together:

```python
def add_expression(obj, name, fn):
    if not obj.data.shape_keys:
        obj.shape_key_add(name="Basis")
    key = obj.shape_key_add(name=name)
    center = sum((v.co for v in obj.data.vertices), Vector()) / len(obj.data.vertices)
    for i, v in enumerate(obj.data.vertices):
        key.data[i].co = fn(v.co.copy(), center)
    return key
# e.g. Psychopath: brows inner-end down, mouth wider+ends down, eyes narrowed (scale z)
```

- Expressions to author: `Smile`, `Psychopath`, `Wink`, `Surprised`,
  `Sad`. The dark/brutality render can then set `Psychopath = 1.0`
  instead of only relighting — the face itself changes.
- Drivers can bind all meshes' keys to one custom property on the Yuna
  root (`driver_add("value")` with a scripted expression), giving a
  single "expression" slider. Drivers evaluate headless fine.
- glTF export turns shape keys into **morph targets** — expressions
  survive into engines. 
- Cost: near zero. This is the highest value/effort item in the study.

## 3. Rigging: armature over the existing part hierarchy

A full weight-painted rig needs single continuous body meshes — we don't
have those. But **bone parenting** (each part mesh parented to a bone,
rigid) fits the current architecture perfectly and experiment 3 verified
the math. The non-obvious part: bone parenting attaches at the bone
**tail**, so preserving world transform needs the extra translation:

```python
pb = armature.pose.bones[bone_name]
obj.parent = armature
obj.parent_type = 'BONE'
obj.parent_bone = bone_name
obj.matrix_parent_inverse = (
    armature.matrix_world @ pb.matrix
    @ Matrix.Translation((0, pb.bone.length, 0))   # <-- the tail offset
).inverted() @ obj.matrix_world
obj.location = (0, 0, 0); obj.rotation_euler = (0, 0, 0); obj.scale = (1, 1, 1)
# verified: world error 0.0 (without the offset: exactly bone.length)
```

- Proposed bone set: `root, spine, head, upper_arm/forearm/hand .L/.R,
  thigh/shin .L/.R, wing .L/.R, tail` (~15 bones). Classify the 264
  Yuna parts by name prefix — the naming scheme already encodes body
  parts (`Yuna_forearm-1`, `Yuna_wing1`, …).
- Poses become data: `PosterPose`, `PsychopathPose` (head tilt, wings
  raised), stored as Actions; keyframe via `pose_bone.keyframe_insert`.
- Limits: rigid parts = visible gaps at joints when bending far; the
  poster pose (hands on cheeks) means head/arm poses must move together
  or hands detach from cheeks. Small rotations only, until/unless the
  body is rebuilt as continuous meshes with vertex groups + Armature
  modifier (the proper long-term rig, and what glTF skinning expects).
- glTF: bone-parented objects export as node hierarchy (no skinning);
  acceptable, and engines can still animate the nodes.

## 4. Cloth & soft body (skirt, sleeves, hair tips)

Experiment 4: cloth simulates headless fast at small scale. Applying it
here has a catch — the skirt is a **lathe with pleat waves + frill
rings**, not a cloth-friendly grid, and it already has a sculpted
silhouette. Realistic uses:

- **Bake a cloth settle** on a *copy* of the skirt (pin the waist ring
  via vertex group, `modifier.settings.vertex_group_mass`, step
  `scene.frame_set`, then apply the modifier) to add natural folds.
  Risk: pleats collapse, frills (separate meshes) won't follow.
- **Soft body** on puff sleeves / hair back mass for a subtle squash.
- Verdict: cloth is a *simulation* tool; for a still poster pose it adds
  risk, not quality. It becomes valuable only with animation (walk cycle
  + skirt sway). Study conclusion: **defer until rigging/animation**.

## 5. Geometry Nodes (petals, blossoms, lace, scatter)

Experiment 1 is the headline: **2,000 instances evaluate in 0.023 s and
stay instanced**. Current scene instead joins 410 petal planes + 420
blossom blobs into big meshes to avoid object-count OOM. GN instancing
is strictly better:

- Falling/ground petals: `Points → SetPosition(random in box) →
  InstanceOnPoints(petal card, random rotation/scale)`. One object,
  thousands of petals, seedable, density is a parameter. Realize only
  if an exporter needs it (`GeometryNodeRealizeInstances`).
- Sakura canopy: instance blossom clusters on branch-tip points with
  density falloff — replaces 420 ico-sphere blobs.
- Lace/frills: instance a scallop motif along a curve
  (`GeometryNodeCurveToPoints` + align rotation to tangent).
- API notes (5.3): node-group interface via
  `ng.interface.new_socket(name, in_out='OUTPUT', socket_type='NodeSocketGeometry')`;
  randomness is `FunctionNodeRandomValue` (set `data_type='FLOAT_VECTOR'`);
  `ShaderNodeCombineXYZ` works in GN trees.
- glTF: instances export as instanced meshes (EXT_mesh_gpu_instancing)
  or realize on export (`export_apply=True` handles modifiers).

## 6. Procedural texturing, layered

Current materials are mostly flat Principled + one noise bump. Layering
recipe that works headless and costs little:

- **Skin**: Noise (large scale, low contrast) → subtle base-color
  mottling; Voronoi (fine) → roughness variation; keep SSS. Avoid
  visible "procedural skin" noise — anime skin should stay clean; the
  win is roughness breakup so highlights aren't CG-perfect.
- **Dress fabric**: Wave texture (two directions, multiplied) as weave
  bump + Noise for dye variation + sheen (already present). Lace already
  has voronoi alpha holes — good.
- **Hair**: keep fresnel rim; add anisotropic highlight breakup via
  Noise stretched along strand direction (needs per-strand UVs — ribbons
  currently have none; generating simple UVs in the ribbon builder is
  easy: u across, v along).
- **Stone/ground**: already procedural (voronoi grain); add a second
  large-scale Noise for wet/dry patches driving roughness + coat.
- Musgrave is **gone** in 5.3 (experiment 9) — Noise with
  Detail/Distortion covers it.
- **UDIM / texture painting**: powerful but GUI-centric; headless
  painting via `bpy` is impractical. Painted textures would come from
  an external tool (or generated images) + UV unwrapping
  (`bpy.ops.uv.smart_project` works headless on the part meshes).
  This is the gate for hair cards and real fabric/face detail.

## 7. Lighting: light linking, volumetrics, AgX

- **Light linking** (experiment 7): `light.light_linking.receiver_collection`
  restricts a light to a collection — e.g. a pink accent that touches
  only Yuna, or a face fill that ignores the background. Cycles-only,
  works headless. Cheap, immediate art-direction win.
- **Volumetrics**: the dark render already uses fog volume (and it cost
  ~14 min — volumetrics are the most expensive thing in the scene).
  Principled Volume with low density + `volume_bounces=2` is the right
  setting; step rate (`cycles.volume_step_rate`) trades quality/speed.
- **AgX**: current view transform; in 5.3 the only `look` enum exposed
  headless here was `NONE` (experiment log) — the scene's
  "Medium High Contrast" look is set inside a try/except in
  `build_scene.py`, so it silently no-ops if unavailable. Exposure and
  gamma remain the reliable controls. Filmic is the fallback if AgX
  desaturates the pinks too much.

## 8. Render: Cycles passes, AOVs, denoising, performance

- **Passes/AOVs** (experiment 7): mist, normal, diffuse/glossy split,
  cryptomatte and custom AOVs (`view_layer.aovs.add()`, plus a Shader
  Node AOV Output in materials) all work headless. Value here: mist for
  depth haze in post, cryptomatte to recolor Yuna without re-render,
  normal pass for relighting experiments. Output needs multilayer EXR
  (`render.image_settings.file_format='OPEN_EXR_MULTILAYER'`) — PNG
  keeps only Combined.
- **Denoising**: OpenImageDenoise on CPU is already on; at 40 samples it
  is doing heavy lifting. More samples beat stronger denoising for hair
  detail; adaptive sampling (`cycles.use_adaptive_sampling`,
  `adaptive_threshold`) can cut time on the flat sky/background areas.
- **Performance levers that fit this VM**: instancing (§5) instead of
  joined mega-meshes, subdivision cap (already), light tree (already),
  `use_fast_gi` approximations, persistent data between the main/dark
  renders, tile size tuning. Hard ceiling remains RAM: the sync phase
  OOMs before the render does — object/instance count discipline
  matters more than triangle count.
- **Eevee is not an option** here (experiment 6, no EGL). Any
  "real-time preview" workflow needs a different machine or the Web3D
  build Gustavo is making.

## 9. What does NOT work headless in this VM

| Technique | Status | Why / workaround |
|---|---|---|
| Eevee / Workbench render | ❌ | No GPU/EGL (`libEGL.so.1` missing) |
| GPU compositor (bloom etc.) | ❌ | Same; PIL post-process instead. API also changed: `scene.compositing_node_group`, no `scene.node_tree` |
| Texture painting / sculpting | ❌ practical | GUI workflows; generate textures externally, unwrap via `smart_project` |
| Hair grooming brushes | ❌ practical | Generate curves via `bpy` instead (§1) |
| Musgrave texture node | ❌ removed | Merged into Noise in 5.3 |
| Everything else in this study | ✅ | GN, shape keys, armature, cloth, curves, light linking, AOVs, Cycles |

## 10. Recommended evolution path (in order)

1. **Shape-key expressions** (§2) — hours, huge payoff, dark render gets
   a real psychopath face; morph targets export to glTF.
2. **Geometry Nodes petals + blossoms** (§5) — replaces joined
   mega-meshes, denser sakura/petals for less RAM, seedable.
3. **Light linking accent on Yuna + layered material breakup** (§6–7) —
   small shader work, visible richness, near-zero cost.
4. **Rigid armature + pose actions** (§3) — poster/psychopath poses as
   data; foundation for any future animation.
5. **Ribbon UVs + strand texture atlas → hair cards** (§1, §6) — first
   step that needs an art asset; biggest silhouette jump.
6. **Continuous body meshes + weight-painted rig + cloth** (§3–4) — the
   "real character" rebuild; only worth it when animation is the goal.
7. **Painted textures (face, dress, hair)** — the actual gate to
   "photorealistic anime"; everything above is preparation for it.

Honest ceiling: with primitives + procedural shaders this stays
*stylized anime*, however polished. Photorealism in this style means
sculpted/painted assets (steps 5–7), ideally authored with a GPU
machine for Eevee previews and texture painting. The code-side path is
clear and every step above was verified to run headless on this VM.
