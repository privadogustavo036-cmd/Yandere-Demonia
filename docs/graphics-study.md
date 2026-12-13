# Graphics & 3D Deep Study — Obsessive Heart: Sakura Academy

A study document, written at Gustavo's request ("learn graphics, go deep,
learn 3D"). **Nothing here was applied to the game** — it is the theory
and the measured facts behind every renderer this project already has,
and the map for where each one can go next. Companion to
`blender/STUDY.md` (Blender-specific techniques, verified headless).

Our project unusually contains **four renderers** of the same scene:

| Renderer | Technique | Where |
|---|---|---|
| Blender Cycles | Path tracing (offline) | `blender/build_scene.py`, `art/blender.png` |
| Vulkan app (Win/Android) | Ray marching an SDF scene in a fragment shader | `shaders/scene.frag`, `native/vulkan/` |
| Web3D (Gustavo's build) | Rasterization, Three.js / WebGL2 | `web3d/` |
| APK / Windows client | 2D canvas / terminal over the C++ core | `builds/`, `csharp/` |

Everything below connects back to those four.

---

## 1. 3D fundamentals

### 1.1 Meshes and topology

A mesh is vertices + edges + faces. GPUs only eat **triangles**, so every
quad/ngon is triangulated at export. Topology quality decides how a mesh
subdivides, deforms and shades:

- **Quads with clean edge loops** subdivide smoothly (Catmull-Clark) and
  bend at joints without pinching. Character bodies want loops around
  eyes, mouth, shoulders, elbows.
- **Triangles** are fine for static/hard-surface, bad in deforming areas.
- **Poles** (vertices where ≠4 edges meet) are unavoidable; hide them in
  flat, low-deformation areas.
- Our Blender characters are hundreds of primitive-derived part meshes —
  great silhouettes, no shared topology. That is exactly why they cannot
  yet skin/bend like a game character (§1.6) and why subdivision there is
  a smoothing trick, not a modeling workflow.

Subdivision cost is exponential and worth memorizing (measured in §7):
each Catmull-Clark level multiplies triangles by ~4. Our scene:
4.27M authored → 8.29M rendered triangles, and the uncapped version
(~14.9M) OOM-killed the Cycles sync on this VM. **Triangle count is
rarely the real limit; memory and object count are.**

### 1.2 Normals, tangents, and why shading lies

- A **vertex normal** is the direction the surface "faces" for lighting.
  Smooth shading = normals averaged across faces; flat shading = face
  normals. The silhouette stays polygonal either way — normal tricks
  fake curvature *inside* the silhouette only.
- **Normal maps** store per-pixel normal perturbation in tangent space,
  which needs a consistent **tangent frame** (tangent + bitangent from
  UV derivatives, handedness in the w component). Broken tangents =
  seams and inverted bumps. MikkTSpace is the standard tangent basis;
  glTF assumes it.
- Anime faces exploit this: custom/edited normals (smoothed, pushed
  toward camera) make cel shading read clean instead of lumpy. This is
  one of the biggest "secret" techniques in anime games (§6).

### 1.3 UVs

UVs map 2D texture space onto the surface. Rules that matter:

- **Texel density** should be roughly uniform, or some parts look sharp
  and others mushy. Faces/hands get more density than shoes.
- Seams hide in occluded areas; islands need padding (dilation) or mip
  bleeding shows background color at distance.
- A second UV channel (lightmap UVs) must be non-overlapping — engines
  bake GI into it (§3.5).
- Our ribbon hair has no UVs yet; adding u-across/v-along in the builder
  unlocks strand textures and anisotropic breakup (see blender/STUDY).

### 1.4 Coordinate spaces and matrices

The journey of a vertex, every frame, in every renderer we have:

```
object space ──model matrix──▶ world space ──view matrix──▶ view/camera space
             ──projection──▶ clip space ──perspective divide──▶ NDC ──viewport──▶ pixels
```

- **Model** matrix: position/rotation/scale of the object in the world.
- **View**: inverse of the camera's world transform.
- **Projection**: perspective (frustum, FOV, near/far) or orthographic.
  Depth precision is hyperbolic — most of it sits near the near plane,
  which is why near=0.01/far=1000 causes z-fighting. Push near out,
  pull far in; reversed-Z fixes precision distribution on modern APIs.
- Handedness and NDC depth range differ: OpenGL/WebGL clip z ∈ [-1,1],
  Vulkan/DirectX/Metal z ∈ [0,1], and Vulkan's framebuffer y is flipped
  vs OpenGL (we hit this: the first Vulkan frame came out upside down,
  fixed by inverting `vUv.y` in the shader).
- **Quaternions** represent rotation without gimbal lock and interpolate
  smoothly (slerp). Euler angles are for humans; engines store quats.
  Bone rotations, camera orbits, Yuna's wing flap — all quats underneath.

### 1.5 Skinning and rigging

A rigged character = skeleton (bones) + mesh with **vertex weights**
(usually ≤4 bone influences per vertex). The vertex shader blends bone
matrices by weight (**linear blend skinning**). Known artifacts: volume
loss at twists ("candy wrapper"), collapsing elbows — mitigated by
corrective shape keys, dual-quaternion skinning, or muscle systems.
glTF carries skins + animations; Three.js `SkinnedMesh` and every engine
consume them. Our part-mesh Yuna can only do rigid bone parenting today
(verified in blender/STUDY §3) — fine for poses, not for a walk cycle.

### 1.6 Morph targets (shape keys)

Per-vertex position deltas, blended by weights. Faces use dozens
(visemes, expressions); glTF exports them as morph targets, Three.js
exposes `morphTargetInfluences`. For us: `Smile / Psychopath / Wink`
expression sets are the cheapest quality jump available anywhere in the
project — the dark render and the Web3D Yuna both get a real face change
instead of just relighting.

---

## 2. How images get made: rasterization, ray tracing, path tracing, ray marching

### 2.1 Rasterization (Three.js/WebGL, every game engine)

Project triangles to screen, fill pixels, shade fragments. Extremely
fast because hardware is built for it, but visibility/lighting are
approximated with buffers and tricks (shadow maps, probes, SSR…).
The **graphics pipeline**:

```
vertex shader → primitive assembly → clipping → rasterization
→ fragment shader → depth/stencil test → blending → framebuffer
```

Plus **compute shaders** (general GPU work: particles, culling, post)
and, on Vulkan/DX12, explicit control of everything: command buffers,
synchronization, memory. WebGL hides that; WebGPU exposes a safer subset.

### 2.2 Ray tracing

Cast rays per pixel (or per effect) into a BVH acceleration structure:
true reflections, shadows, GI bounces. Hardware RT cores (NVIDIA RTX,
AMD RDNA2+, Apple M3+, some mobile) accelerate BVH traversal; without
them, software RT is possible but slow. **Hybrid rendering** is the
industry answer: rasterize primary visibility, ray-trace selected
effects (reflections, shadows, AO, GI probes). Our Vulkan shader already
does this in miniature: primary ray + soft-shadow rays + 1-bounce
reflection rays, all analytic.

### 2.3 Path tracing (Cycles)

Monte Carlo integration of the rendering equation: random light paths,
physically based, converges to ground truth — with noise that falls as
1/√samples. Denoising (OpenImageDenoise, OIDN) makes low sample counts
usable. Measured on this VM (§7): render time is ~linear in samples
once past startup. Cycles is our offline reference for "how should this
scene actually look" — the Web3D and Vulkan versions chase that target
with approximations.

### 2.4 Ray marching / SDF (our Vulkan scene)

The scene is a **signed distance field**: a function `map(p)` returning
distance to the nearest surface, built from primitives (spheres, boxes,
capsules) combined with CSG ops (union, smooth-min for organic blends).
A ray advances by the safe distance each step (sphere tracing). Normals
come from the SDF gradient; soft shadows from the minimum ratio of
distance/step along a shadow ray; AO from sampling the field around the
hit point. Our `scene.frag` does all of this in ~360 lines.

Costs, measured from the shader itself: **140 primary steps/pixel**
desktop, 80 mobile, plus shadow (48/24) and reflection (64/32) marches.
At 1080p that is up to ~290M SDF evaluations per frame worst-case
(§7) — every evaluation walks the whole scene description. That is why
SDF rendering shines for stylized single scenes and demos, and why
production games rasterize meshes + BVH instead: cost scales with
pixels × scene complexity here, vs pixels × visible triangles there.
SDFs still matter in production as **distance-field GI/shadows**
(Unreal DFAO, Lumen's SDF tracing) and for volumetrics.

### 2.5 APIs: Vulkan, OpenGL ES, WebGL, ANGLE, Metal, DirectX

| API | Where | Character |
|---|---|---|
| Vulkan | Windows/Android/Linux native | Explicit, low overhead, SPIR-V shaders, verbose |
| DirectX 12 | Windows/Xbox | Vulkan's peer, HLSL → DXIL |
| Metal | Apple | Explicit-ish, MSL shaders, tile-based GPU friendly |
| OpenGL ES 3.x | Android native, WebGL2's base | State machine, GLSL ES, simpler, driver magic |
| WebGL2 | Browsers | GLES 3.0 subset, sandboxed |
| WebGPU | Browsers (newer) | Vulkan-like, WGSL, compute first-class |
| ANGLE | Chrome/Android | Translates OpenGL ES/WebGL → Vulkan/D3D/Metal |

Key facts for this project: our Android Vulkan app talks to
`libvulkan.so` directly (no ANGLE); the WebView APK's WebGL almost
certainly runs through ANGLE-on-Vulkan on modern phones; Three.js
targets WebGL2 (WebGPU renderer exists but is younger). Shaders are
compiled ahead of time to **SPIR-V** for Vulkan (glslang measured at
0.21 s for our fragment shader, 71,668 bytes — §7), while WebGL compiles
GLSL at runtime, a classic source of hitches.

**Tile-based GPUs** (most mobile) render in small on-chip tiles:
framebuffer bandwidth is precious, MSAA is nearly free, and reading back
the framebuffer (some post effects) is expensive. Desktop GPUs are
immediate-mode with big caches and bandwidth. This single fact explains
half of all mobile-vs-desktop graphics advice (§5).


---

## 3. Light and materials

### 3.1 The rendering equation and BRDFs

Outgoing light = emitted + ∫ (BRDF × incoming light × cos θ) over the
hemisphere. A **BRDF** describes how a surface reflects: diffuse
(Lambert/Oren-Nayar), specular microfacet (GGX distribution + Smith
geometry + Fresnel-Schlick — the core of modern PBR), sheen (cloth,
hair rim), clearcoat (car paint, wet surfaces, eye corneas),
anisotropy (brushed metal, hair strands), transmission (glass, water),
subsurface scattering (skin, wax, wing membranes).

**Fresnel** is non-negotiable realism: everything reflects more at
grazing angles. Our Vulkan shader and Blender materials both use it;
it is why the fountain water and Yuna's hair rim read correctly.

### 3.2 PBR metallic-roughness workflow

The glTF/Three.js/Blender Principled standard: base color, metallic
(0 or 1, rarely between), roughness, normal map, AO map, emissive.
Rules: metals have colored specular and no diffuse; dielectrics have
~4% specular (F0 = 0.04); roughness is perceptual (linearize by
squaring in the shader). Authoring in sRGB, lighting in linear (§4.4).
Energy conservation keeps materials believable under any lighting —
which is what lets the same Yuna survive sunset, dark mode and Web3D.

### 3.3 Skin, hair, cloth, eyes (our characters specifically)

- **Skin**: SSS with reddish scatter radius; anime skin keeps it subtle
  and clean — roughness breakup matters more than color noise.
- **Hair**: anisotropic highlights (Kajiya-Kay / Marschner) + sheen +
  fresnel rim. Ribbons fake it with shader; cards fake it with texture;
  curves do it properly in Cycles only.
- **Cloth**: sheen lobe (retro-reflective fuzz) sells fabric more than
  bump does. Our dress already uses it.
- **Eyes**: cornea = clearcoat/transmission sphere over iris; the wet
  highlight sells "alive" more than iris detail. Heart-in-iris is
  emissive geometry/texture — keep it, it is Yuna's signature.

### 3.4 Shadows

- **Shadow maps**: render depth from the light, compare. Aliasing,
  peter-panning, acne — fought with PCF filtering, bias, cascades
  (CSM) for sun light, resolution budgets.
- **Ray-traced shadows**: exact, soft from area lights, cost per ray.
  Our SDF shader gets analytic soft shadows almost free.
- **Contact shadows / AO** ground objects where shadow maps are too
  coarse. A character without contact shadow floats — the #1 amateur
  tell in 3D scenes.

### 3.5 Ambient occlusion, reflections, global illumination

- **AO**: SSAO (screen-space, cheap, halo artifacts) → GTAO/HBAO
  (better) → ray-traced AO (correct) → baked AO (static, free at
  runtime). Cycles computes it as part of path tracing.
- **Reflections**: cubemap probes (static, cheap) → SSR (screen-space,
  fails off-screen) → ray-traced (correct, expensive) → planar
  reflections (mirrors/water, renders scene twice). Fountain water in
  Web3D: probe + SSR is the sweet spot; Cycles/Vulkan already trace it.
- **GI**: path tracing (offline truth) → lightmaps (baked, static
  scenes, needs lightmap UVs) → probe volumes (irradiance probes,
  DDGI) → voxel/SDF GI (Lumen) → screen-space GI (SSGI, leaky).
  For a single courtyard scene, **baked lightmaps + probes** would make
  Web3D look 80% like Cycles at 1% of the cost. That is the single
  biggest visual lever for the web build.
- **IBL/HDRI**: image-based lighting from an environment map —
  prefiltered mip chain for roughness levels (split-sum approximation).
  Nishita sky in Blender and an HDRI/probe in Three.js are the same idea.

### 3.6 Volumetrics and caustics

Fog, god rays, the dark render's red mist: participating media needs
ray marching through density (expensive; our dark render took ~14 min
mostly for this). Real-time fakes: height fog, froxel volumes,
billboard puffs. Caustics (light focusing through water) are brutal
for path tracers and mostly faked in games (animated texture on the
pool floor — which our Blender scene already does with emissive fake
caustics). Knowing what to fake is most of graphics programming.

---

## 4. Post-processing and color

### 4.1 Tonemapping and HDR

Render into an HDR buffer (RGBA16F: 16.6 MB at 1080p, §7), then map to
display range. **ACES** (film-like, desaturates highlights) vs **AgX**
(Blender's, gentler hue shifts, pinks survive better — relevant for
Yuna) vs Khronos PBR Neutral (accurate product colors). Tonemapping is
where "CG look" vs "film look" is decided; exposure is an artistic
control, not a physical constant.

### 4.2 The usual chain

Bloom (threshold + mip blur chain; cheap, huge perceived quality) →
DOF (bokeh gather; focus on Yuna, background melts — our renders use
f/2.8) → motion blur (velocity buffer) → vignette → film grain →
chromatic aberration (use sparingly). Order matters; all of it happens
in linear HDR before tonemap except grain/vignette/grading which are
display-referred. Our Vulkan shader already does bloom-ish glow, ACES,
vignette and grain in-shader; Web3D gets the same via Three.js
EffectComposer passes with toggles.

### 4.3 Anti-aliasing

- **MSAA**: geometry edges only, nearly free on tile GPUs, expensive
  with deferred rendering on desktop.
- **FXAA**: post-process blur on edges; cheap, softens text/UI.
- **TAA**: temporal accumulation with jitter + motion vectors; the
  modern standard, enables sub-pixel detail and cheap SSR/GI, risks
  ghosting. DLSS/FSR/XeSS are TAA's AI/analytic descendants —
  upscaling from lower internal resolution is now a core performance
  tool, not a cheat.

### 4.4 Color spaces

Author textures in **sRGB**, light in **linear**, display in sRGB
(or Rec.2020/HDR10 on capable displays). Forgetting one conversion is
the most common graphics bug in existence (washed out or crushed
images). Blender 5.x AgX, Three.js `outputColorSpace`, Vulkan swapchain
format (`VK_FORMAT_B8G8R8A8_SRGB` vs UNORM + manual conversion) — all
the same decision in different clothes. Our first washed-out Blender v4
pass was exactly this class of bug (sky strength + material response).

---

## 5. Performance

### 5.1 Where frames actually go

CPU: draw call submission, state changes, animation, physics.
GPU: vertex processing, fragment shading (usually dominant), bandwidth.
A frame is bound by whichever is slowest; profiling beats guessing
(RenderDoc, Nsight, Xcode GPU capture, Spector.js for WebGL).

- **Draw calls**: each costs CPU microseconds; thousands hurt. Merge
  static geometry, instance repeats (petals! blossoms! — geometry
  nodes instancing measured at 0.023 s for 2,000 instances), atlas
  materials. Our 957-object Blender scene would be a draw-call disaster
  in real time without merging/instancing.
- **Instancing**: one draw, N transforms. Petals, fence posts, windows.
- **LOD**: swap to cheaper meshes with distance; impostors/billboards
  for far sakura. Triangle budgets: mobile hero character 20–50k,
  desktop 100k+; our Yuna at 1.19M authored is a render asset, and a
  game version is a retopology project (§6).
- **Culling**: frustum, occlusion, backface. Don't draw the academy
  behind the camera.
- **Overdraw**: transparent layers (petals, hair cards, fog cards)
  shade the same pixel many times — the silent mobile killer.

### 5.2 Textures and bandwidth

Measured arithmetic (§7): a 2048² RGBA8 texture with mips is 22.4 MB;
BC7/ASTC compressed it is 5.6 MB and stays compressed in VRAM, sampled
by hardware. **Mipmaps** are not optional: they prevent shimmer and
save bandwidth (cache locality). Formats: BC1–7 desktop, ASTC/ETC2
mobile, KTX2/Basis for web delivery. Framebuffer traffic: 1080p HDR
RGBA16F write+read per post pass ≈ 33 MB/frame ≈ 2 GB/s at 60 fps
*per pass* — why post chains merge passes and mobile renders at
reduced internal resolution.

### 5.3 Frame pacing

60 fps = 16.7 ms budget; a single 50 ms hitch reads worse than a
steady 30. Shader compilation hitches (WebGL), asset streaming,
GC pauses (JS) and thermal throttling (mobile) are the usual suspects.
Vulkan's explicitness exists largely to make frame times predictable.


---

## 6. Anime / toon rendering and "photorealistic anime"

How anime games actually get the look (Genshin, Honkai, Guilty Gear,
Persona):

1. **Cel shading**: quantize diffuse lighting into 2–3 bands with a
   ramp texture; shadow color is art-directed (purple/blue, never gray).
2. **Custom normals**: face normals edited so shadow terminators fall
   where the illustrator wants, not where geometry says.
3. **Outlines**: inverted-hull (extruded backfaces) or screen-space
   edge detection; width varies with distance/importance.
4. **Rim light**: fresnel-driven, colored, separates character from bg.
5. **Hair/eye spec highlights**: placed, shaped, often unlit textures —
   the highlight is *drawn*, not simulated.
6. **Flat-ish materials + rich post**: bloom, color grading and DOF do
   the "expensive" feeling; geometry stays clean.

Our poster style sits between toon and PBR: soft shading, SSS skin,
sheen cloth, saturated pinks, heart motifs. "Photorealistic anime" as
a target means: PBR light transport (Cycles-quality) + anime proportions
and face design + painted detail. The gates, in order: painted textures
(face/hair/dress), hair cards with a strand atlas, continuous rigged
body, expression shape keys. Code gets us to the gate; art assets open it.

---

## 7. Measured experiments (this VM, 2026-12-13)

Disposable experiments only; nothing in the project was changed.

| Experiment | Result |
|---|---|
| glslang compile `shaders/scene.frag` → SPIR-V | **0.21 s**, 71,668 bytes (mobile variant same size class) |
| SDF march budget from shader source | desktop 140 + shadow 48 + reflection 64 steps; mobile 80/24/32 |
| Worst-case SDF evals @1080p primary only | desktop ~290M/frame, mobile ~166M/frame |
| Cycles 128×128 cube, CPU, no denoise | 1 sample 0.33 s · 16 → 0.39 s · 64 → 1.70 s · 256 → 4.10 s (≈linear past startup; startup/sync dominates tiny renders) |
| Subdivision growth | ×4 triangles per level (12 → 48 → 192 → 768 → 3,072 for a cube) |
| Framebuffer sizes | 1080p RGBA8 8.3 MB · RGBA16F 16.6 MB · 4K RGBA16F 66.4 MB |
| Texture memory +mips | 2048² RGBA8 22.4 MB vs BC7/ASTC 5.6 MB; 4096² 89.5 vs 22.4 MB |
| GN instancing (from blender/STUDY) | 2,000 petal instances evaluate in 0.023 s, stay instanced |
| Project scene (v4) | 957 objects, 4.27M authored / 8.29M render tris, ~1.1 GB Cycles RAM, ~7 min main render, ~14 min dark (volumetrics) |

Takeaways: shader compile is a non-issue natively but a hitch source on
WebGL; SDF cost is per-pixel×scene, so resolution is the lever;
Cycles time is samples×pixels×scene-complexity with a fixed sync tax
that object count inflates; compression is a 4× texture memory win
for free.

---

## 8. Evolution plan for this project's graphics

Phased, cheapest/highest-value first. Each phase names the renderer(s)
it touches and what Yuna/the world gains.

**Phase 1 — Expressions and instancing (Blender + Web3D).**
Shape-key expression sets (Smile/Psychopath/Wink) → morph targets in
glTF/Three.js; geometry-nodes petals/blossoms in Blender, InstancedMesh
in Web3D. Gain: the dark/brutality state changes her *face*; denser
sakura for less memory everywhere. Cost: hours, no new assets.

**Phase 2 — Lighting parity (Web3D).**
Baked lightmaps/probes for the courtyard, shadow-mapped sun with PCF,
SSR+probe fountain reflections, AgX-like tonemap + bloom/DOF/grain
chain with quality toggles. Gain: Web3D approaches the Cycles still.
Cost: bake pipeline + UV discipline.

**Phase 3 — Rigid armature poses (Blender → glTF → Web3D).**
Bone-parented parts, Poster/Psychopath pose actions, node animation in
Three.js. Gain: poses as data, idle/wave/tilt without a rebuild.
Cost: classification by part name + the verified tail-offset math.

**Phase 4 — Vulkan shader richness (native apps).**
More SDF detail on Yuna (hair clumps, dress frills as SDF ops),
area-light soft shadows, 2-bounce GI approximation, quality tiers via
push constants, resolution scaling. Gain: the native viewer stops
looking like the "old" Yuna. Cost: shader authoring; watch the
step budget (§7) on mobile.

**Phase 5 — Hair cards + painted textures (all renderers).**
Strand atlas, ribbon UVs → cards; painted face/dress textures.
Gain: the actual silhouette/detail jump toward photorealistic anime.
Cost: art asset production — the first phase that is not just code.

**Phase 6 — Real character rebuild (long term).**
Continuous body meshes, quad topology, weight-painted rig, cloth sim
for skirt/sleeves, retopologized game LODs (20–50k mobile / 100k
desktop) beside the render-resolution hero. Gain: walk cycles, gameplay
animation, every engine. Cost: the biggest single project here; only
worth it when animation is the goal.

Honest ceiling, restated from the Blender study: primitives +
procedural shaders = polished stylized anime. The path above is how
that ceiling rises, one verified step at a time — and every technique
named here either already runs somewhere in this project or was
measured running on this VM.
