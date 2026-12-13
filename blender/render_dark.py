"""
Dark 'brutality' variant render for Obsessive Heart: Sakura Academy.

Opens the saved scene, restyles light/materials into the psychopath tone
(red/purple night, fog, glowing eyes and hearts) and renders
art/blender-dark.png WITHOUT saving over the main .blend.

    blender --background blender/yandere-demonia.blend \
        --python blender/render_dark.py

Knobs: SAMPLES, THREADS, OUTPUT.
"""
import bpy
import math
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
scene = bpy.context.scene


def set_emission(mat_name, color, strength):
    m = bpy.data.materials.get(mat_name)
    if not m or not m.use_nodes:
        return
    for node in m.node_tree.nodes:
        if node.type == "BSDF_PRINCIPLED":
            if "Emission Color" in node.inputs:
                node.inputs["Emission Color"].default_value = (*color, 1.0)
            if "Emission Strength" in node.inputs:
                node.inputs["Emission Strength"].default_value = strength


# ---- world: blood-purple night gradient, sky contribution killed
world = scene.world
if world and world.use_nodes:
    for node in world.node_tree.nodes:
        if node.type == "BACKGROUND":
            node.inputs[1].default_value = 0.30
        if node.type == "VALTORGB":
            ramp = node.color_ramp
            ramp.elements[0].color = (0.30, 0.02, 0.10, 1.0)
            ramp.elements[1].color = (0.05, 0.01, 0.14, 1.0)
            if len(ramp.elements) > 2:
                ramp.elements[2].color = (0.55, 0.05, 0.16, 1.0)
        if node.type == "MIX_RGB":
            node.inputs["Fac"].default_value = 0.0  # gradient only

# ---- lights: dim red sun, magenta rim, cold purple fill, red eye glow
for obj in bpy.data.objects:
    if obj.type != "LIGHT":
        continue
    d = obj.data
    if obj.name == "SunsetSun":
        d.energy = 0.85
        d.color = (1.0, 0.16, 0.22)
    elif obj.name == "PinkRim":
        d.energy = 650
        d.color = (1.0, 0.10, 0.42)
    elif obj.name == "FaceFill":
        d.energy = 55
        d.color = (0.72, 0.55, 1.0)
    elif obj.name == "CoolFill":
        d.energy = 30
        d.color = (0.35, 0.30, 0.85)

glow_data = bpy.data.lights.new("EyeGlow", "POINT")
glow_data.energy = 14
glow_data.color = (1.0, 0.08, 0.30)
glow_data.shadow_soft_size = 0.25
glow = bpy.data.objects.new("EyeGlow", glow_data)
bpy.context.collection.objects.link(glow)
glow.location = (-0.62, -1.55, 1.60)  # just in front of Yuna's face

back_data = bpy.data.lights.new("BloodBack", "POINT")
back_data.energy = 220
back_data.color = (0.85, 0.04, 0.20)
back_data.shadow_soft_size = 1.2
back = bpy.data.objects.new("BloodBack", back_data)
bpy.context.collection.objects.link(back)
back.location = (0.6, 5.5, 3.2)

# ---- glowing eyes / hearts / horns / windows
set_emission("IrisRed", (1.0, 0.05, 0.22), 3.4)
set_emission("Heart", (1.0, 0.04, 0.24), 2.6)
set_emission("HeartSoft", (1.0, 0.20, 0.42), 1.8)
set_emission("HornsPink", (0.95, 0.05, 0.30), 1.5)
set_emission("HairPinkTips", (0.90, 0.05, 0.30), 1.2)
set_emission("WindowLit", (1.0, 0.22, 0.18), 1.6)
set_emission("Sparkle", (1.0, 0.25, 0.45), 3.0)

# ---- fog volume over the courtyard
bpy.ops.mesh.primitive_cube_add(location=(0, 2.0, 2.2))
fog = bpy.context.active_object
fog.name = "DarkFog"
fog.dimensions = (17.0, 17.0, 5.2)
fog_mat = bpy.data.materials.new("DarkFogVolume")
fog_mat.use_nodes = True
nt = fog_mat.node_tree
nt.nodes.clear()
out = nt.nodes.new("ShaderNodeOutputMaterial")
vol = nt.nodes.new("ShaderNodeVolumePrincipled")
vol.inputs["Color"].default_value = (0.36, 0.10, 0.30, 1.0)
vol.inputs["Density"].default_value = 0.020
vol.inputs["Anisotropy"].default_value = 0.55
if "Emission Color" in vol.inputs:
    vol.inputs["Emission Color"].default_value = (0.30, 0.02, 0.10, 1.0)
    vol.inputs["Emission Strength"].default_value = 0.06
nt.links.new(vol.outputs["Volume"], out.inputs["Volume"])
fog.data.materials.append(fog_mat)

# cap render subdivision at level 2 (RAM, see build_scene.py)
for _obj in bpy.data.objects:
    for _mod in _obj.modifiers:
        if _mod.type == "SUBSURF":
            _mod.render_levels = min(_mod.render_levels, 2)

# ---- render settings (same framing as the main render)
scene.cycles.samples = int(os.environ.get("SAMPLES", "40"))
scene.cycles.volume_bounces = 3
scene.render.threads_mode = "FIXED"
scene.render.threads = int(os.environ.get("THREADS", "3"))
scene.render.resolution_x = 1280
scene.render.resolution_y = 720
scene.render.resolution_percentage = 100
scene.render.filepath = os.environ.get(
    "OUTPUT", os.path.join(ROOT, "art", "blender-dark.png"))
try:
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "High Contrast"
    scene.view_settings.exposure = -0.25
except Exception:
    pass
print("Rendering dark variant ->", scene.render.filepath)
bpy.ops.render.render(write_still=True)
print("Dark render done (scene NOT saved).")
