"""
Obsessive Heart: Sakura Academy -- Blender scene and characters (v4).

Build:
    blender --background --python blender/build_scene.py

Outputs:
    blender/yandere-demonia.blend
    blender/models/yuna.glb, ren.glb, rival.glb
    art/blender.png (1280x720, Cycles CPU)

V4 pushes realism as far as this machine allows on top of the v3 poster
style: denser hair/geometry, render-time extra subdivision on Yuna,
refined PBR (SSS skin, anisotropic sheen hair, cornea eye shells,
procedural lace alpha, woven fabric bump, procedural stone color/bump/
roughness, transmissive water with fake caustics), Nishita sky blended
with the sunset gradient, closer poster camera, deeper Cycles bounces
with caustics. A dark 'brutality' variant render is produced afterwards
by render_dark.py; bloom/vignette are applied by post_process.py because
the Blender 5.3 GPU compositor cannot run headless in this VM (no EGL).

V3/V4 follow the approved Canva poster: Yuna in the foreground, very anime --
long black hair built from many tapered ribbon strands with a pink fresnel
rim, big red eyes with a tiny heart in each iris, blush, curved pink horns,
detailed bat wings, pink dress with puff sleeves and layered frills, hands
pressed to her cheeks. Ren and the rivals share the same detailed anime
style (sailor uniforms) with less geometry. Sunset-pink lighting, fountain,
sakura trees, falling petals, floating hearts and depth of field.

Techniques: custom tube/ribbon/lathe meshes, subdivision surface, bevels,
Principled BSDF with subsurface skin, fabric/hair sheen, fresnel hair rim,
procedural bump, gradient sunset world, DOF. Convention: Z up, characters
face -Y (camera at negative Y). All characters are adults.
"""
import bpy
import math
import os
import random
import re
from mathutils import Vector

random.seed(20261213)
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BLENDER_DIR = os.path.join(ROOT, "blender")
MODELS_DIR = os.path.join(BLENDER_DIR, "models")
ART_DIR = os.path.join(ROOT, "art")
os.makedirs(MODELS_DIR, exist_ok=True)
os.makedirs(ART_DIR, exist_ok=True)

# ------------------------------------------------------------------ cleanup
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete()
for block in (bpy.data.meshes, bpy.data.curves, bpy.data.materials,
              bpy.data.cameras, bpy.data.lights):
    for item in list(block):
        if item.users == 0:
            block.remove(item)

# ------------------------------------------------------------------ materials
MATS = {}


def _set(bsdf, names, value):
    for n in names:
        if n in bsdf.inputs:
            bsdf.inputs[n].default_value = value
            return


def mat(name, color, roughness=0.6, metallic=0.0, emission=None,
        emission_strength=0.0, alpha=1.0, subsurface=0.0, sheen=0.0,
        sheen_color=None, coat=0.0, transmission=0.0, bump=0.0,
        bump_scale=18.0, anisotropic=0.0, specular=0.5, ior=1.45,
        diffuse_roughness=0.0):
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (*(c ** 2.2 for c in color), 1.0)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Alpha"].default_value = alpha
    _set(bsdf, ["Specular IOR Level"], specular)
    _set(bsdf, ["IOR"], ior)
    if diffuse_roughness:
        _set(bsdf, ["Diffuse Roughness"], diffuse_roughness)
    if anisotropic:
        _set(bsdf, ["Anisotropic"], anisotropic)
    if subsurface:
        _set(bsdf, ["Subsurface Weight"], subsurface)
        _set(bsdf, ["Subsurface Radius"], (0.62, 0.24, 0.14))
        _set(bsdf, ["Subsurface Scale"], 0.012)
        _set(bsdf, ["Subsurface IOR"], 1.38)
        _set(bsdf, ["Subsurface Anisotropy"], 0.35)
    if sheen:
        _set(bsdf, ["Sheen Weight"], sheen)
        if sheen_color:
            _set(bsdf, ["Sheen Color", "Sheen Tint"],
                 (*(c ** 2.2 for c in sheen_color), 1.0))
        _set(bsdf, ["Sheen Roughness"], 0.35)
    if coat:
        _set(bsdf, ["Coat Weight"], coat)
        _set(bsdf, ["Coat Roughness"], 0.18)
    if transmission:
        _set(bsdf, ["Transmission Weight"], transmission)
        _set(bsdf, ["IOR"], ior)
    if emission is not None:
        _set(bsdf, ["Emission Color", "Emission"],
             (*(c ** 2.2 for c in emission), 1.0))
        _set(bsdf, ["Emission Strength"], emission_strength)
    if bump:
        tex = nt.nodes.new("ShaderNodeTexCoord")
        noise = nt.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = bump_scale
        noise.inputs["Detail"].default_value = 6.0
        noise.inputs["Roughness"].default_value = 0.72
        bump_node = nt.nodes.new("ShaderNodeBump")
        bump_node.inputs["Strength"].default_value = bump
        bump_node.inputs["Distance"].default_value = 0.012
        nt.links.new(tex.outputs["Object"], noise.inputs["Vector"])
        nt.links.new(noise.outputs["Fac"], bump_node.inputs["Height"])
        nt.links.new(bump_node.outputs["Normal"], bsdf.inputs["Normal"])
    if alpha < 1.0:
        try:
            m.surface_render_method = "BLENDED"
        except Exception:
            pass
    MATS[name] = m
    return m


def hair_material(name, base, rim):
    """Anime hair: dark base + pink fresnel rim light baked into the shader,
    plus sheen -- the glossy poster look."""
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Roughness"].default_value = 0.52
    _set(bsdf, ["Sheen Weight"], 1.0)
    _set(bsdf, ["Sheen Color", "Sheen Tint"],
         (*(c ** 2.2 for c in rim), 1.0))
    _set(bsdf, ["Sheen Roughness"], 0.24)
    _set(bsdf, ["Anisotropic"], 0.30)
    _set(bsdf, ["Specular IOR Level"], 0.40)
    _set(bsdf, ["Coat Weight"], 0.35)
    _set(bsdf, ["Coat Roughness"], 0.22)
    fres = nt.nodes.new("ShaderNodeFresnel")
    fres.inputs["IOR"].default_value = 1.55
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.18
    ramp.color_ramp.elements[0].color = (0, 0, 0, 1)
    ramp.color_ramp.elements[1].position = 0.92
    ramp.color_ramp.elements[1].color = (1, 1, 1, 1)
    mix = nt.nodes.new("ShaderNodeMixRGB")
    mix.inputs[1].default_value = (*(c ** 2.2 for c in base), 1.0)
    mix.inputs[2].default_value = (*(c ** 2.2 for c in rim), 1.0)
    nt.links.new(fres.outputs["Fac"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], mix.inputs["Fac"])
    nt.links.new(mix.outputs["Color"], bsdf.inputs["Base Color"])
    MATS[name] = m
    return m


def iris_material(name, deep, bright):
    """Layered anime iris: radial gradient from bright top to deep bottom,
    clearcoat gloss and a soft emissive glow."""
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Roughness"].default_value = 0.08
    _set(bsdf, ["Coat Weight"], 1.0)
    _set(bsdf, ["Coat Roughness"], 0.05)
    _set(bsdf, ["Emission Color", "Emission"],
         (*(c ** 2.2 for c in bright), 1.0))
    _set(bsdf, ["Emission Strength"], 0.55)
    tex = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.15
    ramp.color_ramp.elements[0].color = (*(c ** 2.2 for c in deep), 1.0)
    ramp.color_ramp.elements[1].position = 0.85
    ramp.color_ramp.elements[1].color = (*(c ** 2.2 for c in bright), 1.0)
    nt.links.new(tex.outputs["Object"], sep.inputs["Vector"])
    nt.links.new(sep.outputs["Z"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])
    MATS[name] = m
    return m


def lace_material(name="Lace"):
    """Lace with procedural alpha holes (voronoi cells punched out of a
    sheen fabric) instead of a plain translucent white."""
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (1.0, 0.82, 0.90, 1.0)
    bsdf.inputs["Roughness"].default_value = 0.72
    _set(bsdf, ["Sheen Weight"], 1.0)
    _set(bsdf, ["Sheen Color", "Sheen Tint"], (1.0, 0.45, 0.65, 1.0))
    _set(bsdf, ["Sheen Roughness"], 0.3)
    tex = nt.nodes.new("ShaderNodeTexCoord")
    vor = nt.nodes.new("ShaderNodeTexVoronoi")
    vor.feature = "DISTANCE_TO_EDGE"
    vor.inputs["Scale"].default_value = 95.0
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.015
    ramp.color_ramp.elements[0].color = (0, 0, 0, 1)      # hole
    ramp.color_ramp.elements[1].position = 0.075
    ramp.color_ramp.elements[1].color = (1, 1, 1, 1)      # thread
    bump_node = nt.nodes.new("ShaderNodeBump")
    bump_node.inputs["Strength"].default_value = 0.5
    bump_node.inputs["Distance"].default_value = 0.004
    nt.links.new(tex.outputs["Object"], vor.inputs["Vector"])
    nt.links.new(vor.outputs["Distance"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], bsdf.inputs["Alpha"])
    nt.links.new(vor.outputs["Distance"], bump_node.inputs["Height"])
    nt.links.new(bump_node.outputs["Normal"], bsdf.inputs["Normal"])
    try:
        m.surface_render_method = "BLENDED"
    except Exception:
        pass
    MATS[name] = m
    return m


def stone_material(name, base, dark, rough=0.46):
    """Courtyard stone: procedural color mottling + voronoi grain bump +
    roughness variation, so big slabs stop looking like flat plastic."""
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Roughness"].default_value = rough
    _set(bsdf, ["Specular IOR Level"], 0.55)
    tex = nt.nodes.new("ShaderNodeTexCoord")
    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 7.0
    noise.inputs["Detail"].default_value = 7.0
    noise.inputs["Roughness"].default_value = 0.75
    mix = nt.nodes.new("ShaderNodeMixRGB")
    mix.inputs[1].default_value = (*(c ** 2.2 for c in dark), 1.0)
    mix.inputs[2].default_value = (*(c ** 2.2 for c in base), 1.0)
    vor = nt.nodes.new("ShaderNodeTexVoronoi")
    vor.feature = "DISTANCE_TO_EDGE"
    vor.inputs["Scale"].default_value = 34.0
    bump_node = nt.nodes.new("ShaderNodeBump")
    bump_node.inputs["Strength"].default_value = 0.65
    bump_node.inputs["Distance"].default_value = 0.02
    rough_ramp = nt.nodes.new("ShaderNodeValToRGB")
    rough_ramp.color_ramp.elements[0].color = (0.28, 0.28, 0.28, 1)
    rough_ramp.color_ramp.elements[1].color = (0.72, 0.72, 0.72, 1)
    nt.links.new(tex.outputs["Object"], noise.inputs["Vector"])
    nt.links.new(tex.outputs["Object"], vor.inputs["Vector"])
    nt.links.new(noise.outputs["Fac"], mix.inputs["Fac"])
    nt.links.new(mix.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(vor.outputs["Distance"], bump_node.inputs["Height"])
    nt.links.new(bump_node.outputs["Normal"], bsdf.inputs["Normal"])
    nt.links.new(noise.outputs["Fac"], rough_ramp.inputs["Fac"])
    nt.links.new(rough_ramp.outputs["Color"], bsdf.inputs["Roughness"])
    MATS[name] = m
    return m


def caustics_material(name="FakeCaustics"):
    """Emissive voronoi web used on the fountain basin floor -- fake
    caustics that read as light dancing through the water."""
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (0.10, 0.28, 0.55, 1.0)
    bsdf.inputs["Roughness"].default_value = 0.35
    tex = nt.nodes.new("ShaderNodeTexCoord")
    vor = nt.nodes.new("ShaderNodeTexVoronoi")
    vor.feature = "DISTANCE_TO_EDGE"
    vor.inputs["Scale"].default_value = 9.0
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.0
    ramp.color_ramp.elements[0].color = (0.75, 0.92, 1.0, 1.0)
    ramp.color_ramp.elements[1].position = 0.16
    ramp.color_ramp.elements[1].color = (0.0, 0.05, 0.16, 1.0)
    nt.links.new(tex.outputs["Object"], vor.inputs["Vector"])
    nt.links.new(vor.outputs["Distance"], ramp.inputs["Fac"])
    _set(bsdf, ["Emission Strength"], 1.15)
    nt.links.new(ramp.outputs["Color"],
                 bsdf.inputs["Emission Color"])
    MATS[name] = m
    return m


SKIN = mat("Skin", (1.00, 0.81, 0.72), 0.44, subsurface=0.65, coat=0.15,
           specular=0.42, diffuse_roughness=0.25)
SKIN_SHADOW = mat("SkinShadow", (0.96, 0.72, 0.63), 0.50, subsurface=0.65)
WHITE = mat("White", (0.98, 0.96, 0.99), 0.6, sheen=0.5,
            sheen_color=(1.0, 0.85, 0.92))
LACE = lace_material()
BLACK = mat("Black", (0.05, 0.04, 0.08), 0.45)
EYE_WHITE = mat("EyeWhite", (1.0, 1.0, 1.0), 0.16, coat=1.0,
                subsurface=0.35)
CORNEA = mat("Cornea", (1.0, 1.0, 1.0), 0.03, transmission=1.0, ior=1.38,
             specular=1.0, alpha=0.28)
GOLD = mat("GoldTrim", (1.0, 0.72, 0.28), 0.24, metallic=1.0)
BLUSH = mat("Blush", (1.00, 0.48, 0.58), 0.9, alpha=0.55)
MOUTH = mat("Mouth", (0.78, 0.20, 0.36), 0.35, coat=0.6)
HAIR_YUNA = hair_material("HairYuna", (0.10, 0.055, 0.18), (1.0, 0.28, 0.64))
HAIR_TIP = mat("HairPinkTips", (0.96, 0.30, 0.60), 0.42,
               emission=(0.55, 0.03, 0.20), emission_strength=0.45,
               sheen=1.0, sheen_color=(1.0, 0.5, 0.8))
DRESS = mat("DressPink", (0.96, 0.40, 0.59), 0.52, sheen=1.0,
            sheen_color=(1.0, 0.65, 0.85), bump=0.38, bump_scale=140.0,
            anisotropic=0.35, diffuse_roughness=0.35)
DRESS_DEEP = mat("DressDeepPink", (0.88, 0.28, 0.50), 0.52, sheen=1.0,
                 sheen_color=(1.0, 0.55, 0.80))
WING = mat("WingMembrane", (0.25, 0.05, 0.40), 0.42, sheen=1.0,
           sheen_color=(0.95, 0.30, 0.70), subsurface=0.22,
           bump=0.30, bump_scale=26.0)
WING_BONE = mat("WingBone", (0.38, 0.07, 0.30), 0.38, coat=0.5)
HORN = mat("HornsPink", (0.97, 0.30, 0.56), 0.30, coat=0.8,
           emission=(0.60, 0.04, 0.24), emission_strength=0.35)
EYE_RED = iris_material("IrisRed", (0.45, 0.01, 0.10), (1.0, 0.25, 0.48))
EYE_BLUE = iris_material("IrisBlue", (0.03, 0.10, 0.45), (0.35, 0.60, 1.0))
EYE_BROWN = iris_material("IrisBrown", (0.22, 0.09, 0.02), (0.85, 0.48, 0.18))
EYE_GREEN = iris_material("IrisGreen", (0.02, 0.28, 0.16), (0.35, 0.95, 0.60))
HEART = mat("Heart", (0.96, 0.16, 0.42), 0.28, coat=0.8,
            emission=(0.75, 0.05, 0.28), emission_strength=1.1)
HEART_SOFT = mat("HeartSoft", (1.0, 0.55, 0.72), 0.4,
                 emission=(0.85, 0.25, 0.45), emission_strength=0.8)
HAIR_REN = hair_material("HairRen", (0.08, 0.07, 0.14), (0.45, 0.42, 0.85))
HAIR_BROWN = hair_material("HairBrown", (0.30, 0.16, 0.07), (0.95, 0.55, 0.30))
HAIR_PINK = hair_material("HairPink", (0.85, 0.42, 0.62), (1.0, 0.75, 0.92))
HAIR_BLONDE = hair_material("HairBlonde", (0.80, 0.58, 0.28), (1.0, 0.85, 0.55))
NAVY = mat("Navy", (0.06, 0.10, 0.32), 0.6, sheen=0.6,
           sheen_color=(0.45, 0.55, 1.0))
BLOUSE = mat("BlouseWhite", (0.98, 0.97, 0.99), 0.7, sheen=0.6,
             sheen_color=(1.0, 0.88, 0.94), bump=0.12, bump_scale=50.0)
BOW_RED = mat("BowRed", (0.82, 0.06, 0.16), 0.48, sheen=0.9,
              sheen_color=(1.0, 0.45, 0.55))
SOCK = mat("SocksBlack", (0.06, 0.06, 0.10), 0.8)
SHOE = mat("Shoes", (0.10, 0.05, 0.10), 0.24, coat=1.0, specular=0.8)
GRASS = mat("Grass", (0.20, 0.44, 0.20), 0.95, bump=0.4, bump_scale=30.0)
STONE = stone_material("CourtyardStone", (0.86, 0.78, 0.73),
                       (0.58, 0.50, 0.48))
STONE_D = stone_material("StoneJoint", (0.66, 0.60, 0.58),
                         (0.42, 0.38, 0.38), rough=0.62)
WALL = mat("SchoolWall", (0.93, 0.82, 0.70), 0.85, bump=0.18, bump_scale=14.0)
ROOF = mat("Roof", (0.45, 0.14, 0.28), 0.62)
WOOD = mat("Wood", (0.34, 0.19, 0.12), 0.9, bump=0.5, bump_scale=9.0)
DOOR = mat("Door", (0.32, 0.15, 0.11), 0.8)
WINDOW_LIT = mat("WindowLit", (1.0, 0.78, 0.42), 0.22,
                 emission=(1.0, 0.60, 0.26), emission_strength=2.0)
WINDOW_DARK = mat("WindowDark", (0.24, 0.36, 0.60), 0.06, metallic=0.55,
                  coat=1.0, transmission=0.25, ior=1.52)
SAKURA = mat("Sakura", (1.0, 0.62, 0.78), 0.9, sheen=0.7,
             sheen_color=(1.0, 0.8, 0.92))
SAKURA2 = mat("SakuraLight", (1.0, 0.78, 0.88), 0.9, sheen=0.7,
              sheen_color=(1.0, 0.9, 0.97))
SAKURA_DEEP = mat("SakuraDeep", (0.96, 0.42, 0.66), 0.9)
PETAL = mat("Petal", (1.0, 0.70, 0.84), 0.85, alpha=0.95)
SIGN = mat("Sign", (0.22, 0.08, 0.38), 0.5)
WATER = mat("FountainWater", (0.55, 0.78, 0.98), 0.035,
            transmission=0.92, ior=1.333, specular=1.0,
            emission=(0.25, 0.45, 0.75), emission_strength=0.12,
            bump=0.22, bump_scale=16.0)
CAUSTICS = caustics_material()

# ------------------------------------------------------------------ geometry
def finish(obj, material, parent=None, smooth=True, subdiv=0, bevel=0.0):
    if material and obj.type == "MESH":
        obj.data.materials.append(material)
    if smooth and obj.type == "MESH":
        for poly in obj.data.polygons:
            poly.use_smooth = True
    if bevel > 0:
        mod = obj.modifiers.new("Bevel", "BEVEL")
        mod.width = bevel
        mod.segments = 3
        mod.limit_method = "ANGLE"
    if subdiv > 0:
        mod = obj.modifiers.new("Subdivision", "SUBSURF")
        mod.levels = subdiv
        # v4: every character gets one extra subdivision level at render only
        # (viewport/export stay at the authored level so GLBs stay sane)
        root = parent
        while root is not None and root.parent is not None:
            root = root.parent
        # (capped at render level 2: full boost = ~14.9M tris OOM-killed
        # the render sync in this VM; capped ~= 8.2M and fits)
        boost = 1 if (subdiv == 1 and root is not None and root.name in
                      ("Yuna", "Ren", "Rival", "Rival2")) else 0
        mod.render_levels = subdiv + boost
    if parent:
        obj.parent = parent
    return obj


def ellipsoid(name, loc, scale, material, parent=None, subdiv=1,
              segments=40, rings=28, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_uv_sphere_add(
        segments=segments, ring_count=rings, radius=1.0, location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = scale
    obj.rotation_euler = rotation
    return finish(obj, material, parent, subdiv=subdiv)


def sphere(name, loc, radius, material, parent=None, subdiv=1):
    return ellipsoid(name, loc, (radius, radius, radius), material, parent,
                     subdiv)


def box(name, loc, scale, material, parent=None, bevel=0.02,
        rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.dimensions = scale
    obj.rotation_euler = rotation
    return finish(obj, material, parent, smooth=False, bevel=bevel)


def torus(name, loc, major, minor, material, parent=None,
          rotation=(0, 0, 0), scale=(1, 1, 1)):
    bpy.ops.mesh.primitive_torus_add(
        major_radius=major, minor_radius=minor, major_segments=64,
        minor_segments=16, location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.rotation_euler = rotation
    obj.scale = scale
    return finish(obj, material, parent, subdiv=1)


def custom_mesh(name, verts, faces, material, parent=None, loc=(0, 0, 0),
                smooth=True, solidify=0.0, subdiv=0, bevel=0.0):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.location = loc
    if solidify > 0:
        mod = obj.modifiers.new("Thickness", "SOLIDIFY")
        mod.thickness = solidify
        mod.offset = 0.0
    return finish(obj, material, parent, smooth=smooth, subdiv=subdiv,
                  bevel=bevel)


def catmull(points, samples_per_seg=7):
    pts = [Vector(p) for p in points]
    ext = [pts[0]] + pts + [pts[-1]]
    out = []
    for i in range(len(ext) - 3):
        for j in range(samples_per_seg):
            t = j / samples_per_seg
            p = 0.5 * ((2 * ext[i + 1])
                       + (-ext[i] + ext[i + 2]) * t
                       + (2 * ext[i] - 5 * ext[i + 1] + 4 * ext[i + 2]
                          - ext[i + 3]) * t * t
                       + (-ext[i] + 3 * ext[i + 1] - 3 * ext[i + 2]
                          + ext[i + 3]) * t * t * t)
            out.append(p)
    out.append(pts[-1])
    return out


def tube(name, points, r0, r1, material, parent=None, radial=14,
         samples_per_seg=8, cap=True, bulge=0.0):
    """Smooth tapered tube along a Catmull-Rom curve (hair strands, horns,
    arms, branches, lashes...). Optional mid bulge for organic shapes."""
    pts = catmull(points, samples_per_seg)
    n = len(pts)
    verts, faces = [], []
    for i, p in enumerate(pts):
        t = i / max(n - 1, 1)
        r = r0 + (r1 - r0) * t
        if bulge:
            r *= 1.0 + bulge * math.sin(math.pi * t)
        tangent = (pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)])
        if tangent.length == 0:
            tangent = Vector((0, 0, 1))
        tangent.normalize()
        ref = Vector((0, 1, 0))
        if abs(tangent.dot(ref)) > 0.9:
            ref = Vector((1, 0, 0))
        side = tangent.cross(ref).normalized()
        up = side.cross(tangent).normalized()
        for j in range(radial):
            a = 2 * math.pi * j / radial
            verts.append(tuple(p + (side * math.cos(a)
                                    + up * math.sin(a)) * r))
    for i in range(n - 1):
        for j in range(radial):
            a = i * radial + j
            b = i * radial + (j + 1) % radial
            faces.append((a, b, b + radial, a + radial))
    if cap:
        start = len(verts)
        verts.append(tuple(pts[0]))
        end = len(verts)
        verts.append(tuple(pts[-1]))
        for j in range(radial):
            faces.append((start, (j + 1) % radial, j))
            base = (n - 1) * radial
            faces.append((end, base + j, base + (j + 1) % radial))
    return custom_mesh(name, verts, faces, material, parent, subdiv=1)


def ribbon(name, points, w0, w1, material, parent=None, thickness=0.007,
           samples_per_seg=8, twist=0.0):
    """Flat tapered hair ribbon facing the camera (-Y), with a pointed tip.
    Layered ribbons are what makes the poster hair read as anime strands."""
    pts = catmull(points, samples_per_seg)
    n = len(pts)
    verts, faces = [], []
    for i, p in enumerate(pts):
        t = i / max(n - 1, 1)
        w = (w0 + (w1 - w0) * t) * 0.5
        if t > 0.82:  # sharpen the tip
            w *= max(0.12, 1.0 - (t - 0.82) / 0.18 * 0.88)
        tangent = (pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)])
        tangent.z = tangent.z
        side = Vector((tangent.z, 0, -tangent.x))
        if side.length == 0:
            side = Vector((1, 0, 0))
        side.normalize()
        if twist:
            ang = twist * t
            side = Vector((side.x * math.cos(ang), math.sin(ang) * 0.7,
                           side.z * math.cos(ang)))
        # slight dome across the ribbon so light rolls over it
        verts.append(tuple(p - side * w))
        verts.append(tuple(p + Vector((0, -thickness * 1.6, 0))))
        verts.append(tuple(p + side * w))
    for i in range(n - 1):
        for j in range(2):
            a = i * 3 + j
            faces.append((a, a + 1, a + 4, a + 3))
    return custom_mesh(name, verts, faces, material, parent,
                       solidify=thickness, subdiv=1)


def lathe(name, center, profile, material, parent=None, segments=96,
          wave_count=0, wave_amp=0.0, wave_z=0.0, ellipse_y=0.82):
    """Surface of revolution from (z, radius) profile points, with optional
    scalloped waves -- skirts, frills, bodices, fountain tiers."""
    verts, faces = [], []
    for ri, (z, r) in enumerate(profile):
        edge = ri / max(len(profile) - 1, 1)
        for i in range(segments):
            a = 2 * math.pi * i / segments
            wob = 1.0 + wave_amp * edge * math.sin(a * wave_count)
            zz = z + wave_z * edge * math.cos(a * wave_count)
            verts.append((center[0] + math.cos(a) * r * wob,
                          center[1] + math.sin(a) * r * wob * ellipse_y, zz))
    for ri in range(len(profile) - 1):
        for i in range(segments):
            a = ri * segments + i
            b = ri * segments + (i + 1) % segments
            faces.append((a, b, b + segments, a + segments))
    return custom_mesh(name, verts, faces, material, parent, solidify=0.010,
                       subdiv=1)


def frill_ring(name, center, z, radius, material, parent=None,
               scallops=22, drop=0.055, ellipse_y=0.82):
    """Layered lace frill: two wavy lathe bands."""
    lathe(name + "_a", center,
          [(z, radius * 0.92), (z - drop * 0.55, radius),
           (z - drop, radius * 1.05)],
          material, parent, segments=120, wave_count=scallops,
          wave_amp=0.045, wave_z=0.016, ellipse_y=ellipse_y)
    lathe(name + "_b", center,
          [(z - drop * 0.4, radius * 0.97), (z - drop * 1.15, radius * 1.08)],
          material, parent, segments=120, wave_count=scallops,
          wave_amp=0.055, wave_z=0.020, ellipse_y=ellipse_y)


def heart(name, loc, size, material, parent=None, rotation=(0, 0, 0),
          depth=0.5):
    """Extruded heart from the classic parametric curve, beveled."""
    pts = []
    for i in range(48):
        t = 2 * math.pi * i / 48
        x = 16 * math.sin(t) ** 3
        z = (13 * math.cos(t) - 5 * math.cos(2 * t)
             - 2 * math.cos(3 * t) - math.cos(4 * t))
        pts.append((x * size / 16, 0, z * size / 16))
    obj = custom_mesh(name, pts, [tuple(range(len(pts)))], material, parent,
                      loc=loc, solidify=size * depth, subdiv=1,
                      bevel=size * 0.16)
    obj.rotation_euler = rotation
    return obj


def bow(name, loc, size, material, parent=None, tilt=0.0):
    sphere(name + "_knot", loc, size * 0.34, material, parent)
    for side in (-1, 1):
        ellipsoid(name + f"_loop{side}",
                  (loc[0] + side * size * 0.85, loc[1], loc[2] + size * 0.12),
                  (size * 0.85, size * 0.30, size * 0.52), material, parent,
                  rotation=(0, side * 0.35, side * (0.30 + tilt)))
        tube(name + f"_tail{side}",
             [(loc[0] + side * size * 0.25, loc[1] + 0.005, loc[2] - size * 0.2),
              (loc[0] + side * size * 0.55, loc[1], loc[2] - size * 1.1),
              (loc[0] + side * size * 0.42, loc[1], loc[2] - size * 1.9)],
             size * 0.30, size * 0.20, material, parent, radial=8)


def wing(name, side, material, bone_material, parent=None, scale=1.0,
         origin=(0.10, 0.13, 1.34)):
    """Detailed bat wing: scalloped membrane with finger bones and claw."""
    s = side
    ox, oy, oz = origin
    outline = [(0.00, 0.02), (0.30, 0.30), (0.62, 0.48), (0.86, 0.52),
               (0.80, 0.18), (0.62, 0.24), (0.66, -0.10), (0.46, -0.02),
               (0.44, -0.34), (0.26, -0.18), (0.16, -0.42), (0.04, -0.20)]
    verts = [(ox + s * x * scale, oy + 0.05 * abs(x), oz + z * scale)
             for x, z in outline]
    custom_mesh(name + "_membrane", verts, [tuple(range(len(verts)))],
                material, parent, solidify=0.008, subdiv=1)
    # arm + finger bones radiating to the scallop points
    tube(name + "_arm",
         [(ox, oy, oz), (ox + s * 0.34 * scale, oy + 0.03, oz + 0.34 * scale),
          (ox + s * 0.64 * scale, oy + 0.05, oz + 0.50 * scale),
          (ox + s * 0.86 * scale, oy + 0.06, oz + 0.52 * scale)],
         0.030 * scale, 0.010 * scale, bone_material, parent, radial=10)
    for i, (tx, tz) in enumerate([(0.80, 0.18), (0.66, -0.10),
                                  (0.44, -0.34), (0.16, -0.42)]):
        tube(name + f"_finger{i}",
             [(ox + s * 0.30 * scale, oy + 0.02, oz + 0.28 * scale),
              (ox + s * (0.30 + tx) / 2 * scale, oy + 0.04,
               oz + (0.28 + tz) / 2 * scale),
              (ox + s * tx * scale, oy + 0.05, oz + tz * scale)],
             0.013 * scale, 0.006 * scale, bone_material, parent, radial=8)
    tube(name + "_claw",
         [(ox + s * 0.60 * scale, oy + 0.04, oz + 0.50 * scale),
          (ox + s * 0.66 * scale, oy + 0.02, oz + 0.62 * scale),
          (ox + s * 0.72 * scale, oy + 0.05, oz + 0.66 * scale)],
         0.014 * scale, 0.004 * scale, bone_material, parent, radial=8)

# ------------------------------------------------------------------ face/hair
def build_face(name, root, head_c, eye_mat, hair_mat, *, detail=2,
               heart_iris=False, blush_strength=1.0, smile=1.0):
    """Detailed anime face: layered eyes (sclera, gradient iris, pupil,
    highlights, optional heart in the iris), thick upper lashes with a wing,
    lower lashes, brows, blush with hatch lines, small nose and mouth."""
    eye_z = head_c + 0.012
    for side in (-1, 1):
        ex = side * 0.047
        ellipsoid(f"{name}_eye{side}", (ex, -0.096, eye_z),
                  (0.0235, 0.013, 0.037), EYE_WHITE, root)
        ellipsoid(f"{name}_iris{side}", (ex, -0.105, eye_z - 0.003),
                  (0.0165, 0.0095, 0.029), eye_mat, root)
        ellipsoid(f"{name}_iris_rim{side}", (ex, -0.103, eye_z + 0.020),
                  (0.0165, 0.008, 0.012), BLACK, root)
        ellipsoid(f"{name}_pupil{side}", (ex, -0.112, eye_z - 0.003),
                  (0.0075, 0.005, 0.016), BLACK, root)
        if heart_iris:
            heart(f"{name}_iris_heart{side}", (ex, -0.117, eye_z - 0.004),
                  0.0105, HEART_SOFT, root, depth=0.35)
        sphere(f"{name}_highlight{side}", (ex + 0.007, -0.114, eye_z + 0.015),
               0.0068, EYE_WHITE, root, subdiv=0)
        sphere(f"{name}_highlight2{side}", (ex - 0.006, -0.113, eye_z - 0.016),
               0.0038, EYE_WHITE, root, subdiv=0)
        # refractive cornea dome over the whole eye (v4 realism)
        ellipsoid(f"{name}_cornea{side}", (ex, -0.104, eye_z),
                  (0.0255, 0.016, 0.039), CORNEA, root, subdiv=2)
        # thick upper lash line sweeping into a wing
        tube(f"{name}_lash{side}",
             [(ex - side * 0.024, -0.100, eye_z + 0.030),
              (ex - side * 0.006, -0.107, eye_z + 0.040),
              (ex + side * 0.016, -0.104, eye_z + 0.036),
              (ex + side * 0.034, -0.096, eye_z + 0.044)],
             0.0042, 0.0022, BLACK, root, radial=8, samples_per_seg=5)
        if detail >= 2:
            for k in range(3):  # individual lash spikes
                lx = ex + side * (0.010 + k * 0.009)
                tube(f"{name}_lash_spike{side}_{k}",
                     [(lx, -0.104, eye_z + 0.036),
                      (lx + side * 0.008, -0.102, eye_z + 0.052)],
                     0.0024, 0.0008, BLACK, root, radial=6,
                     samples_per_seg=2)
            tube(f"{name}_lower_lash{side}",
                 [(ex - side * 0.018, -0.100, eye_z - 0.032),
                  (ex, -0.104, eye_z - 0.038),
                  (ex + side * 0.020, -0.098, eye_z - 0.028)],
                 0.0022, 0.0014, BLACK, root, radial=6, samples_per_seg=5)
        tube(f"{name}_brow{side}",
             [(ex - side * 0.026, -0.096, eye_z + 0.066),
              (ex, -0.101, eye_z + 0.074),
              (ex + side * 0.028, -0.094, eye_z + 0.064)],
             0.0032, 0.0020, hair_mat, root, radial=6, samples_per_seg=5)
        # blush: soft patch + hatch strokes (poster style)
        ellipsoid(f"{name}_blush{side}", (side * 0.072, -0.086, eye_z - 0.048),
                  (0.030 * blush_strength, 0.014, 0.018), BLUSH, root)
        if detail >= 2:
            for k in range(3):
                tube(f"{name}_blush_line{side}_{k}",
                     [(side * (0.052 + k * 0.013), -0.098,
                       eye_z - 0.040 - k * 0.004),
                      (side * (0.060 + k * 0.013), -0.096,
                       eye_z - 0.056 - k * 0.004)],
                     0.0016, 0.0012, BLUSH, root, radial=5,
                     samples_per_seg=2)
    sphere(f"{name}_nose", (0, -0.106, eye_z - 0.042), 0.0075, SKIN_SHADOW,
           root, subdiv=0)
    # small smiling mouth as a curved tube + lower lip
    tube(f"{name}_mouth",
         [(-0.020, -0.100, eye_z - 0.074),
          (-0.008, -0.105, eye_z - 0.082 - 0.004 * smile),
          (0.008, -0.105, eye_z - 0.082 - 0.004 * smile),
          (0.020, -0.100, eye_z - 0.074)],
         0.0030, 0.0030, MOUTH, root, radial=7, samples_per_seg=5)
    ellipsoid(f"{name}_lip", (0, -0.101, eye_z - 0.088),
              (0.013, 0.006, 0.005), BLUSH, root)


def build_hair(name, root, head_c, hair_mat, *, length=0.62, detail=2,
               tip_mat=None, fringe="straight", volume=1.0):
    """Layered anime hair: scalp shell, back mass, dozens of tapered ribbon
    strands in three layers, pointed layered fringe and face-framing locks."""
    # scalp + back mass
    ellipsoid(f"{name}_scalp", (0, 0.030, head_c + 0.050),
              (0.122 * volume, 0.114, 0.140), hair_mat, root, subdiv=2)
    back_bottom = head_c - length
    ellipsoid(f"{name}_hair_back", (0, 0.088, (head_c + back_bottom) / 2 + 0.04),
              (0.132 * volume, 0.062, length / 2 + 0.10), hair_mat, root,
              subdiv=2)
    # ahoge cowlick
    tube(f"{name}_ahoge",
         [(0.01, 0.0, head_c + 0.175), (0.05, -0.02, head_c + 0.26),
          (0.11, -0.01, head_c + 0.24)],
         0.008, 0.003, hair_mat, root, radial=8)

    layers = 4 if detail >= 2 else 2
    per_layer = 17 if detail >= 2 else 11
    for layer in range(layers):
        y_off = 0.055 - layer * 0.045          # back -> front layers
        width = 0.052 - layer * 0.006
        for i in range(per_layer):
            f = i / (per_layer - 1)            # 0..1 across the head
            ang = math.radians(-78 + f * 156)  # around the back/sides
            sx = math.sin(ang) * 0.118 * volume
            sy = math.cos(ang) * 0.075 + y_off
            sway = math.sin(i * 2.7 + layer) * 0.018
            strand_len = length * (0.92 + 0.14 * math.sin(i * 1.9 + layer * 2))
            top_z = head_c + 0.13 - abs(f - 0.5) * 0.10
            pts = [(sx * 0.82, sy - 0.01, top_z),
                   (sx * 1.06, sy, top_z - strand_len * 0.34),
                   (sx * 1.10 + sway, sy + 0.012, top_z - strand_len * 0.68),
                   (sx * 1.02 + sway * 1.6, sy + 0.02, top_z - strand_len)]
            ribbon(f"{name}_strand{layer}_{i}", pts, width, width * 0.55,
                   hair_mat, root, thickness=0.008,
                   twist=math.sin(i * 3.1) * 0.35)
            if tip_mat and layer == layers - 1 and i % 2 == 0:
                tip = pts[-1]
                ribbon(f"{name}_tip{layer}_{i}",
                       [(tip[0], tip[1] - 0.004, tip[2] + 0.10),
                        (tip[0] + sway * 0.4, tip[1] - 0.004, tip[2] + 0.02),
                        (tip[0] + sway * 0.6, tip[1] - 0.004, tip[2] - 0.045)],
                       width * 0.62, width * 0.30, tip_mat, root,
                       thickness=0.007)

    # layered pointed fringe
    fringe_count = 13 if detail >= 2 else 9
    for i in range(fringe_count):
        f = i / (fringe_count - 1)
        x = -0.098 + f * 0.196
        drop = 0.088 + 0.038 * math.sin(f * math.pi) \
            - (0.028 if i % 2 else 0.0)
        if fringe == "side":
            drop += (f - 0.5) * 0.07
        ribbon(f"{name}_fringe{i}",
               [(x * 0.8, -0.062, head_c + 0.150),
                (x, -0.096, head_c + 0.150 - drop * 0.55),
                (x * 1.02, -0.100, head_c + 0.150 - drop)],
               0.040, 0.026, hair_mat, root, thickness=0.008)
    # face-framing side locks (hime cut feel)
    for side in (-1, 1):
        for k in range(4 if detail >= 2 else 2):
            x = side * (0.100 + k * 0.015)
            ribbon(f"{name}_sidelock{side}_{k}",
                   [(x * 0.9, -0.045 - k * 0.012, head_c + 0.10),
                    (x, -0.062 - k * 0.010, head_c - 0.14),
                    (x * 0.98, -0.058 - k * 0.010, head_c - length * 0.62),
                    (x * 0.94, -0.052 - k * 0.010, head_c - length * 0.88)],
                   0.038 - k * 0.006, 0.020, hair_mat, root, thickness=0.008)


def build_head(name, root, head_c, hair_mat, eye_mat, *, detail=2,
               heart_iris=False, hair_length=0.62, tip_mat=None,
               fringe="straight", volume=1.0):
    tube(f"{name}_neck", [(0, 0, head_c - 0.24), (0, -0.005, head_c - 0.08)],
         0.043, 0.040, SKIN, root, radial=16)
    # anime head: cranium + tapered jaw + soft cheeks
    ellipsoid(f"{name}_head", (0, 0, head_c), (0.117, 0.104, 0.138),
              SKIN, root, subdiv=2, segments=40, rings=30)
    ellipsoid(f"{name}_jaw", (0, -0.028, head_c - 0.092),
              (0.078, 0.078, 0.082), SKIN, root, subdiv=2)
    ellipsoid(f"{name}_chin", (0, -0.052, head_c - 0.138),
              (0.038, 0.042, 0.038), SKIN, root, subdiv=2)
    for side in (-1, 1):
        ellipsoid(f"{name}_cheek{side}", (side * 0.072, -0.055, head_c - 0.055),
                  (0.045, 0.045, 0.055), SKIN, root, subdiv=2)
        ellipsoid(f"{name}_ear{side}", (side * 0.112, 0.012, head_c - 0.01),
                  (0.016, 0.028, 0.040), SKIN, root)
    build_face(name, root, head_c, eye_mat, hair_mat, detail=detail,
               heart_iris=heart_iris)
    build_hair(name, root, head_c, hair_mat, length=hair_length,
               detail=detail, tip_mat=tip_mat, fringe=fringe, volume=volume)

# ------------------------------------------------------------------ Yuna (poster)
def build_yuna(pos):
    """The protagonist, maximum detail, straight from the poster: pink dress
    with puff sleeves and layered frills, hands pressed to her cheeks,
    segmented pink horns, bat wings, heart tail, orbiting hearts."""
    name = "Yuna"
    root = bpy.data.objects.new(name, None)
    bpy.context.collection.objects.link(root)
    root.location = pos
    head_c = 1.57

    # legs: skin thighs, white frill socks, pink Mary-Jane shoes
    for side in (-1, 1):
        x = side * 0.078
        tube(f"{name}_leg{side}",
             [(x, 0, 0.94), (x * 1.05, -0.005, 0.55), (x, 0, 0.14)],
             0.072, 0.038, SKIN, root, radial=18, bulge=0.10)
        tube(f"{name}_sock{side}",
             [(x, 0, 0.34), (x, 0, 0.13)], 0.047, 0.040, LACE, root,
             radial=16)
        frill_ring(f"{name}_sock_frill{side}", (x, 0), 0.36, 0.052, LACE,
                   root, scallops=14, drop=0.04, ellipse_y=1.0)
        ellipsoid(f"{name}_shoe{side}", (x, -0.052, 0.040),
                  (0.050, 0.108, 0.040), DRESS_DEEP, root, subdiv=2)
        torus(f"{name}_shoe_strap{side}", (x, -0.030, 0.078), 0.046, 0.009,
              DRESS_DEEP, root, rotation=(math.radians(78), 0, 0),
              scale=(1, 1, 0.8))
        heart(f"{name}_shoe_heart{side}", (x, -0.085, 0.085), 0.020,
              HEART, root)

    # voluminous layered skirt: three pleated tiers + lace frills
    lathe(f"{name}_skirt_main", (0, 0),
          [(1.08, 0.150), (0.98, 0.235), (0.86, 0.315), (0.74, 0.375)],
          DRESS, root, segments=120, wave_count=24, wave_amp=0.035,
          wave_z=0.012)
    lathe(f"{name}_skirt_mid", (0, 0),
          [(0.96, 0.225), (0.84, 0.310), (0.72, 0.385)],
          DRESS_DEEP, root, segments=120, wave_count=24, wave_amp=0.04,
          wave_z=0.014)
    frill_ring(f"{name}_skirt_frill1", (0, 0), 0.76, 0.385, LACE, root,
               scallops=28, drop=0.070)
    frill_ring(f"{name}_skirt_frill2", (0, 0), 0.68, 0.405, DRESS, root,
               scallops=28, drop=0.065)
    frill_ring(f"{name}_skirt_frill3", (0, 0), 0.615, 0.415, LACE, root,
               scallops=30, drop=0.060)
    ellipsoid(f"{name}_hips", (0, 0, 0.98), (0.158, 0.112, 0.125),
              DRESS, root, subdiv=2)

    # bodice with sweetheart neckline, lace trim, buttons and big back bow
    lathe(f"{name}_bodice", (0, 0),
          [(1.02, 0.148), (1.14, 0.138), (1.26, 0.158), (1.36, 0.172),
           (1.42, 0.150)],
          DRESS, root, segments=96, ellipse_y=0.74)
    ellipsoid(f"{name}_chest", (0, -0.020, 1.345), (0.158, 0.098, 0.095),
              DRESS, root, subdiv=2)
    frill_ring(f"{name}_neckline_frill", (0, -0.005), 1.435, 0.150, LACE,
               root, scallops=20, drop=0.045, ellipse_y=0.72)
    torus(f"{name}_waist_ribbon", (0, 0, 1.065), 0.152, 0.026, DRESS_DEEP,
          root, scale=(1, 0.78, 0.75))
    bow(f"{name}_waist_bow", (0, -0.135, 1.07), 0.075, DRESS_DEEP, root)
    bow(f"{name}_back_bow", (0, 0.150, 1.10), 0.120, DRESS_DEEP, root)
    for i in range(3):
        torus(f"{name}_button_ring{i}", (0, -0.126 + i * 0.006, 1.30 - i * 0.085),
              0.015, 0.004, GOLD, root, rotation=(math.radians(90), 0, 0))
        sphere(f"{name}_button{i}", (0, -0.128 + i * 0.006, 1.30 - i * 0.085),
               0.014, HEART, root)
    heart(f"{name}_choker_heart", (0, -0.082, 1.462), 0.026, HEART, root)
    torus(f"{name}_choker", (0, 0, 1.462), 0.058, 0.011, DRESS_DEEP, root,
          scale=(1, 0.9, 0.7))

    # arms bent, hands pressed to cheeks (poster pose)
    for side in (-1, 1):
        shoulder = (side * 0.185, 0, 1.385)
        elbow = (side * 0.345, -0.075, 1.045)
        wrist = (side * 0.165, -0.150, 1.375)
        # puff sleeve: big gathered balloon + lace cuff
        ellipsoid(f"{name}_puff_sleeve{side}",
                  (side * 0.270, -0.030, 1.240), (0.118, 0.105, 0.145),
                  DRESS, root, subdiv=2, rotation=(0, side * 0.5, 0))
        for k in range(3):
            torus(f"{name}_sleeve_gather{side}_{k}",
                  (side * (0.225 + k * 0.045), -0.045 - k * 0.012,
                   1.315 - k * 0.075),
                  0.098 - k * 0.012, 0.012, DRESS_DEEP, root,
                  rotation=(math.radians(18), side * math.radians(52), 0),
                  scale=(1, 1, 0.85))
        frill_ring(f"{name}_cuff{side}", (elbow[0], elbow[1]), elbow[2] + 0.035,
                   0.068, LACE, root, scallops=14, drop=0.045, ellipse_y=1.0)
        tube(f"{name}_upper_arm{side}", [shoulder, elbow], 0.048, 0.040,
             SKIN, root, radial=16)
        tube(f"{name}_forearm{side}",
             [elbow, (side * 0.300, -0.130, 1.210), wrist],
             0.040, 0.030, SKIN, root, radial=16, bulge=0.08)
        # palm flattened on the cheek + curled fingers
        ellipsoid(f"{name}_hand{side}", (side * 0.132, -0.104, 1.442),
                  (0.038, 0.020, 0.062), SKIN, root, subdiv=2,
                  rotation=(0.25, side * -0.35, side * 0.15))
        for f in range(4):
            fx = side * (0.110 + f * 0.016)
            tube(f"{name}_finger{side}_{f}",
                 [(fx, -0.114, 1.472),
                  (fx + side * 0.004, -0.108, 1.518 - f * 0.006),
                  (fx + side * 0.010, -0.096, 1.538 - f * 0.010)],
                 0.0095, 0.0075, SKIN, root, radial=10, samples_per_seg=4)
        tube(f"{name}_thumb{side}",
             [(side * 0.100, -0.116, 1.415), (side * 0.084, -0.114, 1.452)],
             0.010, 0.008, SKIN, root, radial=10, samples_per_seg=3)

    build_head(name, root, head_c, HAIR_YUNA, EYE_RED, detail=2,
               heart_iris=True, hair_length=0.78, tip_mat=HAIR_TIP,
               volume=1.06)

    # segmented curved pink horns with ring ridges
    for side in (-1, 1):
        pts = [(side * 0.072, 0.015, head_c + 0.115),
               (side * 0.118, 0.030, head_c + 0.225),
               (side * 0.138, 0.052, head_c + 0.345),
               (side * 0.128, 0.075, head_c + 0.445)]
        tube(f"{name}_horn{side}", pts, 0.034, 0.006, HORN, root, radial=16,
             samples_per_seg=9)
        curve = catmull(pts, 9)
        for k in range(2, len(curve) - 3, 4):
            p = curve[k]
            r = 0.034 + (0.006 - 0.034) * (k / len(curve))
            torus(f"{name}_horn_ring{side}_{k}", tuple(p), r * 1.02, 0.0045,
                  DRESS_DEEP, root,
                  rotation=(math.radians(24), side * math.radians(18), 0))
        wing(f"{name}_wing{side}", side, WING, WING_BONE, root, scale=0.88)

    # heart-tipped demon tail curling around the skirt
    tube(f"{name}_tail",
         [(0.06, 0.11, 0.96), (0.38, 0.20, 0.82), (0.52, 0.05, 0.98),
          (0.50, -0.12, 1.16)],
         0.019, 0.013, WING_BONE, root, radial=12)
    heart(f"{name}_tail_heart", (0.50, -0.14, 1.24), 0.058, HEART, root,
          rotation=(0, 0, -0.3))

    # orbiting hearts, two rings
    for i in range(7):
        a = i * (2 * math.pi / 7)
        heart(f"{name}_orbit_heart{i}",
              (math.cos(a) * 0.58, math.sin(a) * 0.30 - 0.06,
               1.86 + math.sin(i * 1.7) * 0.10),
              0.052, HEART if i % 2 else HEART_SOFT, root,
              rotation=(0.2, a * 0.4, a * 0.3))
    for i in range(5):
        a = i * (2 * math.pi / 5) + 0.5
        heart(f"{name}_orbit_heart_small{i}",
              (math.cos(a) * 0.46, math.sin(a) * 0.24 - 0.04,
               1.30 + math.cos(i * 2.1) * 0.08),
              0.034, HEART_SOFT, root, rotation=(0, a * 0.5, 0.2))
    return root


# ------------------------------------------------------------------ others
def build_sailor_girl(name, pos, hair_mat, eye_mat, *, hair_length=0.55,
                      fringe="straight", bow_mat=BOW_RED):
    root = bpy.data.objects.new(name, None)
    bpy.context.collection.objects.link(root)
    root.location = pos
    head_c = 1.56
    for side in (-1, 1):
        x = side * 0.075
        tube(f"{name}_leg{side}", [(x, 0, 0.92), (x, 0, 0.12)],
             0.068, 0.038, SKIN, root, radial=16, bulge=0.08)
        tube(f"{name}_sock{side}", [(x, 0, 0.47), (x, 0, 0.12)],
             0.052, 0.040, SOCK, root, radial=14)
        ellipsoid(f"{name}_shoe{side}", (x, -0.048, 0.038),
                  (0.048, 0.104, 0.038), SHOE, root, subdiv=2)
    # pleated navy skirt, two tiers
    lathe(f"{name}_skirt", (0, 0),
          [(1.07, 0.152), (0.95, 0.225), (0.82, 0.295), (0.76, 0.325)],
          NAVY, root, segments=108, wave_count=22, wave_amp=0.04,
          wave_z=0.012)
    frill_ring(f"{name}_skirt_hem", (0, 0), 0.78, 0.325, WHITE, root,
               scallops=24, drop=0.045)
    ellipsoid(f"{name}_hips", (0, 0, 0.96), (0.152, 0.110, 0.120),
              NAVY, root, subdiv=2)
    lathe(f"{name}_blouse", (0, 0),
          [(1.03, 0.146), (1.16, 0.140), (1.28, 0.160), (1.38, 0.166),
           (1.43, 0.145)],
          BLOUSE, root, segments=84, ellipse_y=0.74)
    ellipsoid(f"{name}_chest", (0, -0.018, 1.335), (0.152, 0.094, 0.090),
              BLOUSE, root, subdiv=2)
    # sailor collar: back flap + V strips + white stripes
    box(f"{name}_collar_back", (0, 0.105, 1.355), (0.35, 0.17, 0.032),
        NAVY, root, bevel=0.014, rotation=(math.radians(14), 0, 0))
    box(f"{name}_collar_stripe", (0, 0.115, 1.315), (0.35, 0.17, 0.012),
        WHITE, root, bevel=0.006, rotation=(math.radians(14), 0, 0))
    for side in (-1, 1):
        tube(f"{name}_collar_v{side}",
             [(side * 0.155, -0.052, 1.415), (side * 0.070, -0.098, 1.325),
              (0, -0.118, 1.255)],
             0.040, 0.036, NAVY, root, radial=12)
        tube(f"{name}_collar_v_stripe{side}",
             [(side * 0.155, -0.082, 1.405), (side * 0.070, -0.126, 1.320),
              (0, -0.144, 1.252)],
             0.010, 0.010, WHITE, root, radial=8)
    bow(f"{name}_bow", (0, -0.138, 1.245), 0.062, bow_mat, root)
    # arms: puff short sleeves, one hand waving / holding skirt
    for side in (-1, 1):
        shoulder = (side * 0.180, 0, 1.375)
        elbow = (side * 0.245, -0.020, 1.075)
        wrist = (side * 0.225, -0.055, 0.845)
        ellipsoid(f"{name}_sleeve{side}", (side * 0.215, -0.008, 1.250),
                  (0.082, 0.075, 0.105), BLOUSE, root, subdiv=2,
                  rotation=(0, side * 0.45, 0))
        frill_ring(f"{name}_cuff{side}", (elbow[0], elbow[1]), elbow[2] + 0.03,
                   0.056, NAVY, root, scallops=14, drop=0.04, ellipse_y=1.0)
        tube(f"{name}_arm{side}", [shoulder, elbow, wrist], 0.044, 0.029,
             SKIN, root, radial=14)
        ellipsoid(f"{name}_hand{side}", (wrist[0], wrist[1], wrist[2] - 0.055),
                  (0.032, 0.020, 0.062), SKIN, root, subdiv=2)
    build_head(name, root, head_c, hair_mat, eye_mat, detail=2,
               hair_length=hair_length, fringe=fringe)
    return root


def build_ren(pos):
    name = "Ren"
    root = bpy.data.objects.new(name, None)
    bpy.context.collection.objects.link(root)
    root.location = pos
    head_c = 1.63
    for side in (-1, 1):
        x = side * 0.082
        tube(f"{name}_leg{side}", [(x, 0, 0.96), (x, 0, 0.12)],
             0.076, 0.046, NAVY, root, radial=16, bulge=0.06)
        ellipsoid(f"{name}_shoe{side}", (x, -0.052, 0.040),
                  (0.052, 0.112, 0.040), SHOE, root, subdiv=2)
    lathe(f"{name}_shirt", (0, 0),
          [(0.98, 0.158), (1.14, 0.150), (1.30, 0.168), (1.44, 0.172),
           (1.50, 0.150)],
          BLOUSE, root, segments=84, ellipse_y=0.74)
    ellipsoid(f"{name}_shoulders", (0, 0, 1.455), (0.190, 0.108, 0.088),
              NAVY, root, subdiv=2)
    for side in (-1, 1):  # open jacket panels + lapels
        ellipsoid(f"{name}_jacket{side}", (side * 0.138, 0.030, 1.22),
                  (0.072, 0.102, 0.275), NAVY, root, subdiv=2)
        tube(f"{name}_lapel{side}",
             [(side * 0.085, -0.085, 1.475), (side * 0.120, -0.095, 1.30),
              (side * 0.115, -0.085, 1.10)],
             0.034, 0.028, NAVY, root, radial=10)
    torus(f"{name}_belt", (0, 0, 0.985), 0.160, 0.024, BLACK, root,
          scale=(1, 0.78, 0.8))
    box(f"{name}_buckle", (0, -0.128, 0.985), (0.055, 0.018, 0.038),
        GOLD, root, bevel=0.006)
    bow(f"{name}_ribbon", (0, -0.122, 1.435), 0.045, BOW_RED, root)
    for side in (-1, 1):
        shoulder = (side * 0.200, 0, 1.44)
        elbow = (side * 0.252, -0.015, 1.14)
        wrist = (side * 0.232, -0.045, 0.895)
        tube(f"{name}_sleeve{side}", [shoulder, elbow], 0.058, 0.047,
             NAVY, root, radial=14)
        tube(f"{name}_arm{side}", [elbow, wrist], 0.041, 0.030,
             SKIN, root, radial=14)
        ellipsoid(f"{name}_hand{side}", (wrist[0], wrist[1], wrist[2] - 0.058),
                  (0.034, 0.021, 0.066), SKIN, root, subdiv=2)
    # shorter layered hair, side fringe
    tube(f"{name}_neck", [(0, 0, head_c - 0.24), (0, -0.005, head_c - 0.08)],
         0.045, 0.042, SKIN, root, radial=16)
    ellipsoid(f"{name}_head", (0, 0, head_c), (0.114, 0.102, 0.136),
              SKIN, root, subdiv=2, segments=40, rings=30)
    ellipsoid(f"{name}_jaw", (0, -0.026, head_c - 0.090),
              (0.076, 0.076, 0.080), SKIN, root, subdiv=2)
    for side in (-1, 1):
        ellipsoid(f"{name}_ear{side}", (side * 0.109, 0.012, head_c - 0.01),
                  (0.016, 0.028, 0.040), SKIN, root)
    build_face(name, root, head_c, EYE_BLUE, HAIR_REN, detail=2,
               blush_strength=0.7, smile=0.8)
    build_hair(name, root, head_c, HAIR_REN, length=0.20, detail=2,
               fringe="side", volume=1.02)
    heart(f"{name}_heart", (0.30, -0.16, 1.78), 0.040, HEART_SOFT, root,
          rotation=(0, 0, 0.25))
    return root

# ------------------------------------------------------------------ cast
yuna = build_yuna((-0.62, -1.05, 0))
ren = build_ren((1.05, 0.95, 0))
rival = build_sailor_girl("Rival", (1.72, 1.75, 0), HAIR_BROWN, EYE_BROWN,
                          hair_length=0.58)
rival2 = build_sailor_girl("Rival2", (-1.62, 2.15, 0), HAIR_PINK, EYE_GREEN,
                           hair_length=0.66, fringe="side",
                           bow_mat=DRESS_DEEP)

# ------------------------------------------------------------------ scenery
bpy.ops.mesh.primitive_plane_add(size=80, location=(0, 10, -0.03))
ground = bpy.context.active_object
ground.name = "Grass"
finish(ground, GRASS, smooth=False)
box("Courtyard", (0, 1.6, 0.0), (12.5, 14.5, 0.045), STONE, bevel=0.01)
for i in range(-6, 7):
    box(f"JointX{i}", (i * 1.05, 1.6, 0.024), (0.028, 14.5, 0.005), STONE_D,
        bevel=0.0)
for j in range(-7, 9):
    box(f"JointY{j}", (0, j * 1.05, 0.024), (12.5, 0.028, 0.005), STONE_D,
        bevel=0.0)
# wet-sheen reflection strip down the courtyard (poster ground glow)
box("CourtyardGlow", (0.3, 0.8, 0.026), (3.4, 11.0, 0.004),
    mat("WetStone", (0.86, 0.66, 0.68), 0.16, coat=1.0), bevel=0.0)

for side in (-1, 1):
    box(f"Planter{side}", (side * 4.9, 3.0, 0.15), (1.8, 5.0, 0.30),
        STONE_D, bevel=0.03)
    for i in range(8):
        bpy.ops.mesh.primitive_ico_sphere_add(
            subdivisions=2, radius=random.uniform(0.32, 0.46),
            location=(side * 4.9 + random.uniform(-0.42, 0.42),
                      1.0 + i * 0.60, 0.52))
        bush = bpy.context.active_object
        bush.name = f"Bush{side}_{i}"
        finish(bush, GRASS, subdiv=1)
        for k in range(6):
            sphere(f"BushFlower{side}_{i}_{k}",
                   (side * 4.9 + random.uniform(-0.58, 0.58),
                    1.0 + i * 0.60 + random.uniform(-0.32, 0.32),
                    random.uniform(0.58, 0.90)),
                   0.048, SAKURA if k % 2 else HEART_SOFT, subdiv=0)

# fountain behind the cast
FY = 3.55
lathe("FountainBasin", (0.55, FY),
      [(0.02, 1.62), (0.30, 1.66), (0.46, 1.58), (0.52, 1.66)],
      STONE_D, segments=72, ellipse_y=1.0)
torus("FountainRim", (0.55, FY, 0.52), 1.60, 0.085, STONE)
bpy.ops.mesh.primitive_cylinder_add(
    vertices=48, radius=1.48, depth=0.05, location=(0.55, FY, 0.46))
finish(bpy.context.active_object, WATER)
bpy.context.active_object.name = "FountainWater"
bpy.ops.mesh.primitive_cylinder_add(
    vertices=48, radius=1.44, depth=0.03, location=(0.55, FY, 0.40))
finish(bpy.context.active_object, CAUSTICS)
bpy.context.active_object.name = "FountainCaustics"
tube("FountainPillar", [(0.55, FY, 0.42), (0.55, FY, 1.30)], 0.15, 0.11,
     STONE, radial=20)
lathe("FountainUpperBasin", (0.55, FY),
      [(1.24, 0.30), (1.34, 0.62), (1.42, 0.68)], STONE, segments=56,
      ellipse_y=1.0)
bpy.ops.mesh.primitive_cylinder_add(
    vertices=40, radius=0.55, depth=0.04, location=(0.55, FY, 1.42))
finish(bpy.context.active_object, WATER)
bpy.context.active_object.name = "FountainUpperWater"
sphere("FountainTop", (0.55, FY, 1.62), 0.135, STONE, subdiv=2)
heart("FountainHeart", (0.55, FY - 0.10, 1.86), 0.13, HEART)
for i in range(14):
    a = i * (2 * math.pi / 14)
    tube(f"FountainJet{i}",
         [(0.55 + math.cos(a) * 0.16, FY + math.sin(a) * 0.16, 1.60),
          (0.55 + math.cos(a) * 0.55, FY + math.sin(a) * 0.55, 1.42),
          (0.55 + math.cos(a) * 0.82, FY + math.sin(a) * 0.82, 0.98),
          (0.55 + math.cos(a) * 0.90, FY + math.sin(a) * 0.90, 0.50)],
         0.020, 0.011, WATER, radial=8)

# school building, sunset-lit windows
box("School", (0, 10.2, 2.7), (17.0, 2.6, 5.4), WALL, bevel=0.04)
roof_verts = [(-9.0, 8.6, 5.4), (9.0, 8.6, 5.4), (9.0, 11.8, 5.4),
              (-9.0, 11.8, 5.4), (-9.0, 10.2, 6.8), (9.0, 10.2, 6.8)]
roof_faces = [(0, 1, 5, 4), (3, 2, 5, 4), (0, 4, 3), (1, 2, 5), (0, 3, 2, 1)]
custom_mesh("SchoolRoof", roof_verts, roof_faces, ROOF, smooth=False)
box("SchoolDoor", (0.55, 8.85, 1.20), (1.8, 0.18, 2.4), DOOR, bevel=0.02)
box("SchoolSign", (0.55, 8.82, 4.62), (4.2, 0.14, 0.70), SIGN, bevel=0.03)
heart("SchoolSignHeart", (0.55, 8.70, 4.62), 0.26, HEART)
for row in range(3):
    for col in range(9):
        x = -6.4 + col * 1.6
        z = 1.45 + row * 1.50
        if row == 0 and col == 4:
            continue
        lit = (row * 9 + col) % 3 != 0
        box(f"WindowFrame_{row}_{col}", (x, 8.88, z), (1.10, 0.07, 1.02),
            WHITE, bevel=0.01)
        box(f"Window_{row}_{col}", (x, 8.84, z), (0.98, 0.09, 0.90),
            WINDOW_LIT if lit else WINDOW_DARK, bevel=0.015)
        box(f"WindowBarV_{row}_{col}", (x, 8.80, z), (0.045, 0.05, 0.90),
            WHITE, bevel=0.0)
        box(f"WindowBarH_{row}_{col}", (x, 8.80, z), (0.98, 0.05, 0.045),
            WHITE, bevel=0.0)


def sakura(name, x, y, scale=1.0, blossoms=90):
    """Sakura tree: gnarled trunk, branches, and a canopy of many small
    blossom clusters instead of a few big blobs."""
    tube(name + "_trunk",
         [(x, y, -0.05), (x + 0.18 * scale, y, 1.5 * scale),
          (x + 0.30 * scale, y, 2.9 * scale)],
         0.27 * scale, 0.15 * scale, WOOD, radial=14)
    tips = []
    for i, (dx, dy, dz) in enumerate([(-1.5, 0.1, 3.9), (1.5, 0.2, 4.0),
                                      (-0.7, -0.8, 4.4), (0.8, -0.7, 4.5),
                                      (0.1, 0.6, 4.9), (-1.1, 0.7, 4.4),
                                      (1.2, 0.8, 4.6)]):
        tip = (x + dx * scale, y + dy * scale, dz * scale)
        tips.append(tip)
        tube(f"{name}_branch{i}",
             [(x + 0.28 * scale, y, 2.7 * scale),
              (x + dx * 0.55 * scale, y + dy * 0.5 * scale,
               (2.7 + dz) / 2 * scale),
              tip],
             0.10 * scale, 0.035 * scale, WOOD, radial=10)
    canopy_mats = [SAKURA, SAKURA2, SAKURA_DEEP, SAKURA2]
    for i in range(blossoms):
        cx, cy, cz = random.choice(tips)
        r = random.uniform(0.20, 0.42) * scale
        bpy.ops.mesh.primitive_ico_sphere_add(
            subdivisions=2, radius=r,
            location=(cx + random.gauss(0, 0.55 * scale),
                      cy + random.gauss(0, 0.42 * scale),
                      cz + random.gauss(0, 0.38 * scale)))
        blob = bpy.context.active_object
        blob.name = f"{name}_blossom{i}"
        blob.scale = (1.0, 0.85, 0.72)
        for v in blob.data.vertices:
            v.co += v.co.normalized() * random.uniform(-0.05, 0.05) * scale
        finish(blob, random.choice(canopy_mats), subdiv=1)


sakura("SakuraLeft", -4.9, 1.9, 1.12, blossoms=150)
sakura("SakuraRight", 5.1, 2.0, 1.12, blossoms=150)
sakura("SakuraBackLeft", -7.4, 6.6, 0.9, blossoms=60)
sakura("SakuraBackRight", 7.6, 6.6, 0.9, blossoms=60)
# foreground framing branches with blossoms (poster corners)
for side in (-1, 1):
    tube(f"FrameBranch{side}",
         [(side * 3.6, -2.6, 3.6), (side * 2.5, -2.4, 3.25),
          (side * 1.6, -2.3, 3.05)],
         0.075, 0.032, WOOD, radial=10)
    for i in range(26):
        t = random.random()
        bpy.ops.mesh.primitive_ico_sphere_add(
            subdivisions=2, radius=random.uniform(0.13, 0.26),
            location=(side * (3.5 - t * 1.9) + random.gauss(0, 0.22),
                      -2.55 + random.gauss(0, 0.18),
                      3.55 - t * 0.5 + random.gauss(0, 0.20)))
        blob = bpy.context.active_object
        blob.name = f"FrameBlossom{side}_{i}"
        blob.scale = (1.0, 0.8, 0.7)
        finish(blob, random.choice([SAKURA, SAKURA2, SAKURA_DEEP]), subdiv=1)

# falling petals, ground petals, floating hearts, sparkles
for i in range(190):
    bpy.ops.mesh.primitive_plane_add(
        size=random.uniform(0.045, 0.10),
        location=(random.uniform(-6.5, 6.5), random.uniform(-3.6, 5.0),
                  random.uniform(0.25, 4.4)))
    petal = bpy.context.active_object
    petal.name = f"Petal{i}"
    petal.rotation_euler = (random.uniform(0, 3), random.uniform(0, 3),
                            random.uniform(0, 3))
    petal.scale = (1.0, 0.62, 1.0)
    finish(petal, PETAL if i % 3 else SAKURA2, smooth=False)
for i in range(220):
    bpy.ops.mesh.primitive_plane_add(
        size=random.uniform(0.045, 0.095),
        location=(random.uniform(-5.8, 5.8), random.uniform(-4.4, 5.2),
                  0.030))
    petal = bpy.context.active_object
    petal.name = f"GroundPetal{i}"
    petal.rotation_euler = (0, 0, random.uniform(0, 3.14))
    petal.scale = (1.0, 0.62, 1.0)
    finish(petal, SAKURA if i % 3 else SAKURA2, smooth=False)
for i in range(10):
    heart(f"FloatingHeart{i}",
          (random.uniform(-3.6, 3.8), random.uniform(-1.6, 2.6),
           random.uniform(1.5, 3.1)),
          random.uniform(0.05, 0.11), HEART if i % 2 else HEART_SOFT,
          rotation=(random.uniform(-0.3, 0.3), random.uniform(-0.5, 0.5),
                    random.uniform(-0.4, 0.4)))
SPARKLE = mat("Sparkle", (1.0, 0.85, 0.92), 0.3,
              emission=(1.0, 0.65, 0.85), emission_strength=2.2)
for i in range(46):
    sphere(f"Sparkle{i}",
           (random.uniform(-4.2, 4.2), random.uniform(-2.4, 3.2),
            random.uniform(0.5, 3.4)),
           random.uniform(0.008, 0.020), SPARKLE, subdiv=0)

# Join the many small scenery meshes into a few big ones: with ~2000
# separate objects the Cycles sync phase OOM-killed this VM; joined
# (~950 objects) the same geometry renders fine. Characters untouched.
for _gname, _pat in (("JoinedBlossoms", r"(blossom|Blossom)"),
                     ("JoinedPetals", r"Petal"),
                     ("JoinedSparkles", r"Sparkle"),
                     ("JoinedBushes", r"Bush"),
                     ("JoinedJoints", r"Joint")):
    _objs = [o for o in bpy.data.objects
             if o.type == "MESH" and o.parent is None
             and re.search(_pat, o.name)]
    if len(_objs) < 2:
        continue
    bpy.ops.object.select_all(action="DESELECT")
    for _o in _objs:
        _o.select_set(True)
    bpy.context.view_layer.objects.active = _objs[0]
    bpy.ops.object.convert(target="MESH")  # bake modifiers before joining
    bpy.ops.object.join()
    bpy.context.active_object.name = _gname
    print(f"Joined {len(_objs)} objects into {_gname}")

# ------------------------------------------------------------------ light/camera
world = bpy.data.worlds.new("SunsetSky")
bpy.context.scene.world = world
world.use_nodes = True
wnt = world.node_tree
bg = wnt.nodes["Background"]
bg.inputs[1].default_value = 0.30
wtex = wnt.nodes.new("ShaderNodeTexCoord")
wsep = wnt.nodes.new("ShaderNodeSeparateXYZ")
wramp = wnt.nodes.new("ShaderNodeValToRGB")
wramp.color_ramp.elements[0].position = 0.42
wramp.color_ramp.elements[0].color = (0.98, 0.42, 0.55, 1.0)   # horizon pink
wramp.color_ramp.elements[1].position = 0.72
wramp.color_ramp.elements[1].color = (0.30, 0.16, 0.52, 1.0)   # violet sky
mid = wramp.color_ramp.elements.new(0.55)
mid.color = (1.0, 0.62, 0.48, 1.0)                              # sunset orange
wnt.links.new(wtex.outputs["Generated"], wsep.inputs["Vector"])
wnt.links.new(wsep.outputs["Z"], wramp.inputs["Fac"])
# v4: real Nishita sky (low sun) tinted into the poster sunset gradient
sky = wnt.nodes.new("ShaderNodeTexSky")
sky.sky_type = "MULTIPLE_SCATTERING"
sky.sun_elevation = math.radians(7.5)
sky.sun_rotation = math.radians(215)
sky.altitude = 120.0
sky.air_density = 1.6
sky.aerosol_density = 2.2
sky.ozone_density = 1.4
sky.sun_intensity = 1.15
sky_mix = wnt.nodes.new("ShaderNodeMixRGB")
sky_mix.blend_type = "MULTIPLY"
sky_mix.inputs["Fac"].default_value = 0.55
sky_mix.inputs[2].default_value = (1.35, 0.62, 0.72, 1.0)
wnt.links.new(sky.outputs["Color"], sky_mix.inputs[1])
world_mix = wnt.nodes.new("ShaderNodeMixRGB")
world_mix.inputs["Fac"].default_value = 0.25
wnt.links.new(wramp.outputs["Color"], world_mix.inputs[1])
wnt.links.new(sky_mix.outputs["Color"], world_mix.inputs[2])
wnt.links.new(world_mix.outputs["Color"], bg.inputs[0])


def add_light(name, loc, energy, color, type_="SUN", rotation=(0, 0, 0),
              size=4.0):
    data = bpy.data.lights.new(name, type_)
    data.energy = energy
    data.color = color
    if type_ == "SUN":
        data.angle = 0.075
    if type_ == "AREA":
        data.shape = "DISK"
        data.size = size
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    obj.location = loc
    obj.rotation_euler = rotation
    return obj


# low warm sun from back-right, pink rim, soft frontal fill for Yuna's face
add_light("SunsetSun", (8, 7, 6), 3.6, (1.0, 0.62, 0.45),
          rotation=(math.radians(58), 0, math.radians(128)))
add_light("PinkRim", (-4.5, 2.5, 3.6), 380, (1.0, 0.38, 0.62),
          type_="AREA", rotation=(math.radians(78), 0, math.radians(150)),
          size=5.0)
add_light("FaceFill", (-1.6, -5.5, 2.6), 90, (1.0, 0.82, 0.82),
          type_="AREA", rotation=(math.radians(72), 0, math.radians(-12)),
          size=4.0)
add_light("CoolFill", (5, -6, 4), 90, (0.72, 0.78, 1.0),
          type_="AREA", rotation=(math.radians(66), 0, math.radians(24)),
          size=5.0)

cam_data = bpy.data.cameras.new("Camera")
cam_data.lens = 54
cam = bpy.data.objects.new("Camera", cam_data)
bpy.context.collection.objects.link(cam)
cam.location = (-0.16, -4.42, 1.66)
target = Vector((-0.10, 0.4, 1.20))
cam.rotation_euler = (target - Vector(cam.location)).to_track_quat(
    "-Z", "Y").to_euler()
bpy.context.scene.camera = cam
# depth of field focused on Yuna's face
cam_data.dof.use_dof = True
cam_data.dof.focus_distance = (Vector((-0.62, -1.15, 1.57))
                               - Vector(cam.location)).length
cam_data.dof.aperture_fstop = 2.8

# ------------------------------------------------------------------ render setup
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = int(os.environ.get("SAMPLES", "40"))
scene.cycles.use_denoising = True
scene.cycles.denoiser = "OPENIMAGEDENOISE"
scene.cycles.max_bounces = 12
scene.cycles.diffuse_bounces = 6
scene.cycles.glossy_bounces = 8
scene.cycles.transmission_bounces = 10
scene.cycles.transparent_max_bounces = 12
scene.cycles.volume_bounces = 2
scene.cycles.caustics_reflective = True
scene.cycles.caustics_refractive = True
scene.cycles.blur_glossy = 0.6
scene.cycles.sample_clamp_indirect = 12.0
scene.cycles.use_light_tree = True
scene.render.threads_mode = "FIXED"
scene.render.threads = int(os.environ.get("THREADS", "3"))
scene.render.resolution_x = 1280
scene.render.resolution_y = 720
scene.render.resolution_percentage = int(os.environ.get("RES_PERCENT", "100"))
scene.render.image_settings.file_format = "PNG"
scene.render.filepath = os.environ.get(
    "OUTPUT", os.path.join(ART_DIR, "blender.png"))
scene.render.film_transparent = False
try:
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "Medium High Contrast"
    scene.view_settings.exposure = -0.35
except Exception:
    pass

# ------------------------------------------------------------------ export/stats
def export_glb(root, filename):
    bpy.ops.object.select_all(action="DESELECT")
    root.select_set(True)
    for child in root.children_recursive:
        child.select_set(True)
    bpy.context.view_layer.objects.active = root
    original = tuple(root.location)
    root.location = (0, 0, 0)
    bpy.ops.export_scene.gltf(
        filepath=os.path.join(MODELS_DIR, filename),
        export_format="GLB", use_selection=True, export_apply=True)
    root.location = original


# GLB export uses authored subdivision (render boost would bloat files)
_boosted = []
for _obj in bpy.data.objects:
    for _mod in _obj.modifiers:
        if _mod.type == "SUBSURF" and _mod.render_levels > _mod.levels:
            _boosted.append((_mod, _mod.render_levels))
            _mod.render_levels = _mod.levels
export_glb(yuna, "yuna.glb")
export_glb(ren, "ren.glb")
export_glb(rival, "rival.glb")
for _mod, _rl in _boosted:
    _mod.render_levels = _rl

# Memory-safe triangle estimate: base-mesh triangles scaled by each
# object's subdivision levels (evaluating every mesh OOM-killed the build).
def _est_tris(obj, render=False):
    mesh = obj.data
    tris = sum(max(len(poly.vertices) - 2, 0) for poly in mesh.polygons)
    for mod in obj.modifiers:
        if mod.type == "SUBSURF":
            levels = mod.render_levels if render else mod.levels
            tris *= 4 ** levels
        elif mod.type == "SOLIDIFY":
            tris *= 2
    return tris


char_roots = {"Yuna": yuna, "Ren": ren, "Rival": rival, "Rival2": rival2}
char_names = {name: {o.name for o in root.children_recursive}
              for name, root in char_roots.items()}
total_tris = sum(_est_tris(o) for o in bpy.data.objects if o.type == "MESH")
render_tris = sum(_est_tris(o, render=True)
                  for o in bpy.data.objects if o.type == "MESH")
char_tris = {name: sum(_est_tris(o) for o in bpy.data.objects
                       if o.type == "MESH" and o.name in names)
             for name, names in char_names.items()}
char_render = {name: sum(_est_tris(o, render=True) for o in bpy.data.objects
                         if o.type == "MESH" and o.name in names)
               for name, names in char_names.items()}
print(f"STATS objects={len(bpy.data.objects)} total_tris_est={total_tris} "
      f"render_tris_est={render_tris} " +
      " ".join(f"{n}={char_tris[n]}/{char_render[n]}" for n in char_roots))

bpy.ops.wm.save_as_mainfile(
    filepath=os.path.join(BLENDER_DIR, "yandere-demonia.blend"))
if os.environ.get("SKIP_RENDER"):
    print("Scene saved (render skipped via SKIP_RENDER).")
else:
    print("Scene saved. Rendering...")
    bpy.ops.render.render(write_still=True)
print("Render target:", scene.render.filepath)
