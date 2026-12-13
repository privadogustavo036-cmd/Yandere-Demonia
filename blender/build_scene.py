"""
Yandere Demonia — cena e personagens modelados no Blender via bpy.

Uso:
    blender --background --python blender/build_scene.py

Gera:
    blender/yandere-demonia.blend
    blender/models/yuna.glb, ren.glb, rival.glb
    art/blender.png (1280x720, Cycles CPU)

Os personagens sao malhas 3D de verdade (primitivas suavizadas + subdivisao
+ malhas customizadas para saia, asas, telhado e coracoes), nao SDF de shader.
Convencao: Z para cima, personagem olhando para -Y (camera em Y negativo).
"""
import bpy
import math
import os
import random
from mathutils import Vector

random.seed(42)
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BLENDER_DIR = os.path.join(ROOT, "blender")
MODELS_DIR = os.path.join(BLENDER_DIR, "models")
ART_DIR = os.path.join(ROOT, "art")
os.makedirs(MODELS_DIR, exist_ok=True)
os.makedirs(ART_DIR, exist_ok=True)

# ---------------------------------------------------------------- limpeza
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete()
for block in (bpy.data.meshes, bpy.data.curves, bpy.data.materials,
              bpy.data.cameras, bpy.data.lights):
    for item in list(block):
        if item.users == 0:
            block.remove(item)

# ---------------------------------------------------------------- materiais
MATS = {}

def mat(name, color, roughness=0.62, metallic=0.0, emission=None,
        emission_strength=0.0, alpha=1.0, subsurface=0.0):
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Alpha"].default_value = alpha
    if subsurface and "Subsurface Weight" in bsdf.inputs:
        bsdf.inputs["Subsurface Weight"].default_value = subsurface
        if "Subsurface Radius" in bsdf.inputs:
            bsdf.inputs["Subsurface Radius"].default_value = (0.35, 0.12, 0.08)
    if emission is not None:
        for key in ("Emission Color", "Emission"):
            if key in bsdf.inputs:
                bsdf.inputs[key].default_value = (*emission, 1.0)
                break
        if "Emission Strength" in bsdf.inputs:
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    if alpha < 1.0:
        try:
            m.surface_render_method = "BLENDED"
        except Exception:
            pass
    MATS[name] = m
    return m

SKIN      = mat("Pele",        (1.00, 0.80, 0.70), 0.55, subsurface=0.35)
WHITE     = mat("Branco",      (0.97, 0.95, 0.98), 0.65)
BLACK     = mat("Preto",       (0.05, 0.04, 0.08), 0.50)
EYE_WHITE = mat("OlhoBranco",  (1.00, 1.00, 1.00), 0.18)
BLUSH     = mat("Blush",       (1.00, 0.55, 0.62), 0.85, alpha=0.75)
MOUTH     = mat("Boca",        (0.72, 0.16, 0.30), 0.45)
HAIR_YUNA = mat("CabeloYuna",  (0.07, 0.05, 0.12), 0.42)
HAIR_PINK = mat("PontasRosa",  (0.95, 0.35, 0.62), 0.50,
                emission=(0.45, 0.03, 0.16), emission_strength=0.35)
DRESS_YUNA= mat("VestidoYuna", (0.62, 0.04, 0.22), 0.52)
WING      = mat("Asas",        (0.16, 0.05, 0.30), 0.48)
HORN      = mat("Chifres",     (0.45, 0.05, 0.18), 0.35)
EYE_RED   = mat("OlhoVermelho",(0.85, 0.04, 0.16), 0.15,
                emission=(0.65, 0.01, 0.06), emission_strength=0.8)
HEART     = mat("Coracao",     (0.92, 0.08, 0.34), 0.35,
                emission=(0.55, 0.02, 0.14), emission_strength=0.7)
HAIR_REN  = mat("CabeloRen",   (0.13, 0.11, 0.20), 0.48)
JACKET    = mat("JaquetaRen",  (0.13, 0.22, 0.55), 0.68)
PANTS     = mat("CalcaRen",    (0.10, 0.13, 0.28), 0.75)
EYE_BLUE  = mat("OlhoAzul",    (0.10, 0.28, 0.75), 0.15)
HAIR_RIVAL= mat("CabeloRival", (0.48, 0.27, 0.13), 0.50)
DRESS_RIVAL=mat("VestidoRival",(0.28, 0.46, 0.82), 0.60)
EYE_BROWN = mat("OlhoCastanho",(0.38, 0.20, 0.08), 0.15)
GRASS     = mat("Grama",       (0.16, 0.42, 0.18), 0.95)
PATH      = mat("Caminho",     (0.72, 0.62, 0.52), 0.38)
WALL      = mat("Parede",      (0.90, 0.80, 0.68), 0.85)
ROOF      = mat("Telhado",     (0.42, 0.12, 0.24), 0.65)
WOOD      = mat("Madeira",     (0.36, 0.20, 0.13), 0.90)
DOOR      = mat("Porta",       (0.30, 0.14, 0.10), 0.80)
WINDOW_LIT= mat("JanelaAcesa", (1.00, 0.78, 0.42), 0.25,
                emission=(1.00, 0.62, 0.28), emission_strength=1.6)
WINDOW_DARK=mat("JanelaEscura",(0.20, 0.38, 0.62), 0.15, metallic=0.35)
SAKURA    = mat("Sakura",      (1.00, 0.66, 0.80), 0.92)
SAKURA2   = mat("SakuraClara", (1.00, 0.78, 0.88), 0.92)
SIGN      = mat("Placa",       (0.20, 0.07, 0.34), 0.50)

# ---------------------------------------------------------------- primitivas
def finish(obj, material, parent=None, smooth=True, subdiv=0, bevel=0.0):
    if material:
        obj.data.materials.append(material)
    if smooth and obj.type == "MESH":
        for poly in obj.data.polygons:
            poly.use_smooth = True
    if bevel > 0:
        mod = obj.modifiers.new("Bevel", "BEVEL")
        mod.width = bevel
        mod.segments = 3
    if subdiv > 0:
        mod = obj.modifiers.new("Subdivisao", "SUBSURF")
        mod.levels = subdiv
        mod.render_levels = subdiv
    if parent:
        obj.parent = parent
    return obj

def ellipsoid(name, loc, scale, material, parent=None, subdiv=1):
    bpy.ops.mesh.primitive_uv_sphere_add(
        segments=32, ring_count=20, radius=1.0, location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = scale
    return finish(obj, material, parent, subdiv=subdiv)

def sphere(name, loc, radius, material, parent=None, subdiv=1):
    return ellipsoid(name, loc, (radius, radius, radius), material, parent, subdiv)

def box(name, loc, scale, material, parent=None, bevel=0.02, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.dimensions = scale
    obj.rotation_euler = rotation
    return finish(obj, material, parent, smooth=False, bevel=bevel)

def cone(name, loc, radius1, radius2, depth, material, parent=None,
         rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cone_add(
        vertices=24, radius1=radius1, radius2=radius2, depth=depth,
        location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.rotation_euler = rotation
    return finish(obj, material, parent, subdiv=1)

def capsule(name, a, b, radius, material, parent=None, radius_b=None):
    """Capsula entre dois pontos: cilindro + esferas nas pontas (grupo)."""
    a, b = Vector(a), Vector(b)
    mid = (a + b) / 2
    direction = b - a
    length = direction.length
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=20, radius=radius, depth=length, location=mid)
    cyl = bpy.context.active_object
    cyl.name = name
    cyl.rotation_mode = "QUATERNION"
    cyl.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(
        direction.normalized())
    finish(cyl, material, parent, subdiv=1)
    sphere(name + "_a", tuple(a), radius, material, parent)
    sphere(name + "_b", tuple(b), radius_b if radius_b else radius,
           material, parent)
    return cyl

def tapered_strand(name, points, r0, r1, material, parent=None):
    """Mecha/rabo/chifre curvo: esferas decrescentes ao longo de uma curva."""
    pts = [Vector(p) for p in points]
    # Catmull-Rom simples
    samples = []
    ext = [pts[0]] + pts + [pts[-1]]
    for i in range(len(ext) - 3):
        for t in [j / 6 for j in range(6)]:
            p = 0.5 * ((2 * ext[i + 1]) +
                       (-ext[i] + ext[i + 2]) * t +
                       (2 * ext[i] - 5 * ext[i + 1] + 4 * ext[i + 2] - ext[i + 3]) * t * t +
                       (-ext[i] + 3 * ext[i + 1] - 3 * ext[i + 2] + ext[i + 3]) * t * t * t)
            samples.append(p)
    samples.append(pts[-1])
    n = len(samples)
    for i, p in enumerate(samples):
        r = r0 + (r1 - r0) * (i / max(n - 1, 1))
        sphere(f"{name}_{i}", tuple(p), r, material, parent, subdiv=0)

def custom_mesh(name, verts, faces, material, parent=None, loc=(0, 0, 0),
                smooth=True, solidify=0.0, subdiv=0):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.location = loc
    if solidify > 0:
        mod = obj.modifiers.new("Espessura", "SOLIDIFY")
        mod.thickness = solidify
    return finish(obj, material, parent, smooth=smooth, subdiv=subdiv)

def skirt(name, center, top_r, bottom_r, top_z, bottom_z, material,
          parent=None, waves=10):
    """Saia por revolucao com bainha ondulada (babado)."""
    rings = [(top_z, top_r), ((top_z + bottom_z) / 2, (top_r + bottom_r) / 2 + 0.03),
             (bottom_z + 0.05, bottom_r), (bottom_z, bottom_r + 0.045)]
    seg = 48
    verts, faces = [], []
    for ri, (z, r) in enumerate(rings):
        for i in range(seg):
            a = 2 * math.pi * i / seg
            wobble = 1.0 + (0.055 * math.sin(a * waves) if ri >= 2 else 0.0)
            zz = z + (0.028 * math.cos(a * waves) if ri == len(rings) - 1 else 0.0)
            verts.append((center[0] + math.cos(a) * r * wobble,
                          center[1] + math.sin(a) * r * wobble, zz))
    for ri in range(len(rings) - 1):
        for i in range(seg):
            a = ri * seg + i
            b = ri * seg + (i + 1) % seg
            faces.append((a, b, b + seg, a + seg))
    return custom_mesh(name, verts, faces, material, parent, solidify=0.012)

def wing(name, side, material, parent=None):
    """Asa de morcego: membrana recortada + ossos."""
    s = side
    pts = [(0.10, 0.22, 1.42), (0.62, 0.30, 1.78), (1.12, 0.34, 1.98),
           (1.24, 0.34, 1.52), (0.94, 0.32, 1.42), (1.02, 0.32, 1.08),
           (0.66, 0.30, 1.14), (0.58, 0.28, 0.84), (0.28, 0.24, 1.02),
           (0.12, 0.22, 1.18)]
    verts = [(s * x, y, z) for x, y, z in pts]
    faces = [tuple(range(len(verts)))]
    custom_mesh(name + "_membrana", verts, faces, material, parent,
                solidify=0.016)
    capsule(name + "_osso1", (s * 0.12, 0.22, 1.42), (s * 1.12, 0.34, 1.98),
            0.035, HORN, parent, radius_b=0.022)
    capsule(name + "_osso2", (s * 1.12, 0.34, 1.98), (s * 1.24, 0.34, 1.52),
            0.024, HORN, parent, radius_b=0.016)
    capsule(name + "_osso3", (s * 0.62, 0.30, 1.78), (s * 0.66, 0.30, 1.14),
            0.020, HORN, parent, radius_b=0.012)

def heart(name, loc, size, material, parent=None, rotation_z=0.0):
    """Coracao extrudado a partir de poligono 2D (plano XZ)."""
    pts = []
    for i in range(28):
        t = 2 * math.pi * i / 28
        x = 16 * math.sin(t) ** 3
        z = (13 * math.cos(t) - 5 * math.cos(2 * t)
             - 2 * math.cos(3 * t) - math.cos(4 * t))
        pts.append((x * size / 16, 0, z * size / 16))
    obj = custom_mesh(name, pts, [tuple(range(len(pts)))], material, parent,
                      loc=loc, solidify=size * 0.55, subdiv=1)
    obj.rotation_euler = (0, 0, rotation_z)
    return obj

# ---------------------------------------------------------------- personagens
def build_character(name, pos, hair_mat, dress_mat, eye_mat, *,
                    demon=False, male=False, long_hair=True):
    root = bpy.data.objects.new(name, None)
    bpy.context.collection.objects.link(root)
    root.location = pos
    root["personagem"] = name

    # pernas, meias, sapatos
    for side in (-1, 1):
        x = side * 0.15
        leg_mat = PANTS if male else SKIN
        capsule(f"{name}_perna{side}", (x, 0, 0.62), (x, 0, 0.12), 0.085,
                leg_mat, root)
        if not male:
            capsule(f"{name}_meia{side}", (x, 0, 0.34), (x, 0, 0.12), 0.093,
                    WHITE, root)
        ellipsoid(f"{name}_sapato{side}", (x, -0.07, 0.055),
                  (0.10, 0.19, 0.055), BLACK, root)

    if male:
        ellipsoid(f"{name}_camisa", (0, 0, 1.04), (0.33, 0.23, 0.45),
                   WHITE, root)
        for side in (-1, 1):
            ellipsoid(f"{name}_jaqueta{side}", (side * 0.27, 0.04, 1.05),
                      (0.17, 0.24, 0.45), JACKET, root)
        ellipsoid(f"{name}_cinto", (0, 0, 0.66), (0.30, 0.22, 0.07),
                   BLACK, root)
    else:
        skirt(f"{name}_saia", (0, 0), 0.24, 0.47, 1.04, 0.54, dress_mat, root)
        skirt(f"{name}_babado", (0, 0), 0.44, 0.50, 0.60, 0.50, WHITE, root,
              waves=12)
        ellipsoid(f"{name}_torso", (0, 0, 1.18), (0.27, 0.21, 0.35),
                  dress_mat, root)
        ellipsoid(f"{name}_gola", (0, -0.03, 1.44), (0.24, 0.20, 0.12),
                  WHITE, root)
        heart(f"{name}_laco", (0, -0.25, 1.34), 0.085, HEART, root)

    # bracos dobrados
    for side in (-1, 1):
        capsule(f"{name}_manga{side}", (side * 0.28, 0, 1.36),
                (side * 0.46, -0.04, 1.04), 0.10,
                JACKET if male else dress_mat, root)
        capsule(f"{name}_braco{side}", (side * 0.46, -0.04, 1.04),
                (side * 0.38, -0.15, 0.76), 0.068, SKIN, root)
        sphere(f"{name}_mao{side}", (side * 0.38, -0.16, 0.72), 0.075,
               SKIN, root)

    # pescoco e cabeca anime
    capsule(f"{name}_pescoco", (0, 0, 1.44), (0, 0, 1.62), 0.09, SKIN, root)
    ellipsoid(f"{name}_cabeca", (0, 0, 1.88), (0.33, 0.31, 0.39), SKIN, root)
    ellipsoid(f"{name}_queixo", (0, -0.09, 1.64), (0.20, 0.20, 0.20),
              SKIN, root)
    for side in (-1, 1):  # orelhas
        ellipsoid(f"{name}_orelha{side}", (side * 0.32, 0.02, 1.86),
                  (0.05, 0.07, 0.09), SKIN, root)

    # cabelo: volume, franja em mechas, laterais
    ellipsoid(f"{name}_cabelo", (0, 0.10, 2.00), (0.37, 0.34, 0.42),
              hair_mat, root)
    for i in range(-2, 3):
        ellipsoid(f"{name}_franja{i}", (i * 0.13, -0.24, 2.10 - abs(i) * 0.035),
                  (0.105, 0.10, 0.18), hair_mat, root)
    if long_hair:
        ellipsoid(f"{name}_cabelo_costas", (0, 0.24, 1.45),
                  (0.36, 0.16, 0.62), hair_mat, root)
        for side in (-1, 1):
            tapered_strand(
                f"{name}_mecha{side}",
                [(side * 0.33, -0.02, 1.98), (side * 0.42, -0.04, 1.45),
                 (side * 0.40, -0.02, 1.00), (side * 0.36, 0.0, 0.70)],
                0.115, 0.055, hair_mat, root)
            sphere(f"{name}_ponta{side}", (side * 0.36, 0.0, 0.66), 0.085,
                   HAIR_PINK if demon else hair_mat, root)
            tapered_strand(
                f"{name}_mecha_rosto{side}",
                [(side * 0.27, -0.20, 1.90), (side * 0.31, -0.22, 1.62),
                 (side * 0.30, -0.20, 1.40)],
                0.062, 0.035, hair_mat, root)
    else:  # espetos do Ren
        for i in range(-2, 3):
            cone(f"{name}_espeto{i}", (i * 0.13, 0.0, 2.32), 0.09, 0.01,
                 0.28, hair_mat, root, rotation=(0, -i * 0.20, 0))

    # rosto: olhos grandes anime, cilios, blush, boca
    for side in (-1, 1):
        ellipsoid(f"{name}_olho{side}", (side * 0.125, -0.285, 1.90),
                  (0.058, 0.035, 0.098), EYE_WHITE, root)
        ellipsoid(f"{name}_iris{side}", (side * 0.125, -0.305, 1.895),
                  (0.040, 0.025, 0.072), eye_mat, root)
        ellipsoid(f"{name}_pupila{side}", (side * 0.125, -0.322, 1.895),
                  (0.020, 0.014, 0.040), BLACK, root)
        sphere(f"{name}_brilho{side}", (side * 0.11, -0.328, 1.935), 0.018,
               EYE_WHITE, root, subdiv=0)
        capsule(f"{name}_cilio{side}", (side * 0.19, -0.27, 2.00),
                (side * 0.07, -0.285, 2.03), 0.015, BLACK, root)
        ellipsoid(f"{name}_blush{side}", (side * 0.20, -0.24, 1.78),
                  (0.078, 0.04, 0.045), BLUSH, root)
    sphere(f"{name}_nariz", (0, -0.315, 1.80), 0.022, BLUSH, root, subdiv=0)
    ellipsoid(f"{name}_boca", (0, -0.30, 1.70), (0.048, 0.025, 0.024),
              MOUTH, root)

    if demon:
        for side in (-1, 1):
            tapered_strand(
                f"{name}_chifre{side}",
                [(side * 0.20, 0.0, 2.20), (side * 0.34, 0.04, 2.44),
                 (side * 0.43, 0.10, 2.68)],
                0.078, 0.018, HORN, root)
            wing(f"{name}_asa{side}", side, WING, root)
        tapered_strand(
            f"{name}_rabo",
            [(0.16, 0.20, 0.74), (0.62, 0.38, 0.62), (0.86, 0.36, 1.02)],
            0.042, 0.030, WING, root)
        heart(f"{name}_rabo_coracao", (0.88, 0.36, 1.12), 0.11, HEART, root)
        for i in range(5):  # coracoes orbitando
            a = i * 1.256
            heart(f"{name}_coracao{i}",
                  (math.cos(a) * 0.95, math.sin(a) * 0.45 - 0.1,
                   1.95 + math.sin(i * 1.7) * 0.16),
                  0.11, HEART, root, rotation_z=a * 0.3)
    return root

yuna  = build_character("Yuna",  (-1.55, 0.0, 0), HAIR_YUNA, DRESS_YUNA,
                        EYE_RED, demon=True)
ren   = build_character("Ren",   ( 1.45, 0.25, 0), HAIR_REN, JACKET,
                        EYE_BLUE, male=True, long_hair=False)
rival = build_character("Rival", ( 3.05, 0.85, 0), HAIR_RIVAL, DRESS_RIVAL,
                        EYE_BROWN)
rival2 = build_character("Rival2", (-3.15, 0.95, 0), HAIR_PINK, DRESS_RIVAL,
                         EYE_BROWN)

# ---------------------------------------------------------------- cenario
bpy.ops.mesh.primitive_plane_add(size=60, location=(0, 4, 0))
ground = bpy.context.active_object
ground.name = "Chao"
finish(ground, GRASS, smooth=False)
box("Caminho", (0, -0.5, 0.015), (3.1, 13.5, 0.03), PATH, bevel=0.01)

# academia
box("Academia", (0, 6.2, 2.2), (12.8, 2.2, 4.4), WALL, bevel=0.04)
roof_verts = [(-6.9, 4.75, 4.4), (6.9, 4.75, 4.4), (6.9, 7.65, 4.4),
              (-6.9, 7.65, 4.4), (-6.9, 6.2, 5.55), (6.9, 6.2, 5.55)]
roof_faces = [(0, 1, 5, 4), (3, 2, 5, 4), (0, 4, 3), (1, 2, 5),
              (0, 3, 2, 1)]
custom_mesh("Telhado", roof_verts, roof_faces, ROOF, smooth=False)
box("Porta", (0, 5.05, 1.05), (1.5, 0.16, 2.1), DOOR, bevel=0.02)
box("Placa", (0, 5.02, 3.95), (3.4, 0.12, 0.6), SIGN, bevel=0.03)
heart("PlacaCoracao", (0, 4.92, 3.95), 0.22, HEART)
for i in range(-2, 3):
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=24, radius=0.13, depth=3.6, location=(i * 2.6, 4.95, 1.8))
    coluna = bpy.context.active_object
    coluna.name = f"Coluna{i}"
    finish(coluna, WHITE)
    sphere(f"ColunaTopo{i}", (i * 2.6, 4.95, 3.62), 0.17, WHITE)
    sphere(f"ColunaBase{i}", (i * 2.6, 4.95, 0.08), 0.17, WHITE)
for row in range(3):
    for col in range(8):
        x = -5.45 + col * 1.56
        z = 1.15 + row * 1.28
        if row == 0 and col in (3, 4):
            continue
        lit = (row * 8 + col) % 3 != 0
        box(f"Janela_{row}_{col}", (x, 4.99, z), (0.92, 0.08, 0.82),
            WINDOW_LIT if lit else WINDOW_DARK, bevel=0.015)
        box(f"Moldura_{row}_{col}", (x, 5.05, z), (1.04, 0.05, 0.94),
            WHITE, bevel=0.01)

# sakuras
def sakura(name, x, y):
    capsule(name + "_tronco", (x, y, 0), (x + 0.15, y, 2.5), 0.21, WOOD,
            radius_b=0.15)
    for i, (dx, dy, dz) in enumerate([(-0.8, 0, 3.0), (0.8, 0.2, 3.1),
                                      (0, -0.4, 3.3)]):
        capsule(f"{name}_galho{i}", (x + 0.15, y, 2.3),
                (x + dx, y + dy, dz), 0.09, WOOD, radius_b=0.05)
    blobs = [(0, 0, 3.65, 1.5), (-1.0, 0.1, 3.1, 1.0), (1.0, -0.1, 3.2, 1.05),
             (-0.45, -0.55, 3.35, 0.9), (0.55, 0.5, 3.45, 0.9)]
    for i, (dx, dy, dz, r) in enumerate(blobs):
        bpy.ops.mesh.primitive_ico_sphere_add(
            subdivisions=3, radius=r, location=(x + dx, y + dy, dz))
        blob = bpy.context.active_object
        blob.name = f"{name}_copa{i}"
        for v in blob.data.vertices:  # irregularidade organica
            n = v.co.normalized()
            v.co += n * random.uniform(-0.10, 0.10) * r
        finish(blob, SAKURA if i % 2 == 0 else SAKURA2, subdiv=1)

sakura("SakuraEsq", -5.7, 2.6)
sakura("SakuraDir", 5.7, 2.6)

# petalas flutuando
for i in range(46):
    bpy.ops.mesh.primitive_plane_add(
        size=random.uniform(0.05, 0.11),
        location=(random.uniform(-6.5, 6.5), random.uniform(-3.5, 3.5),
                  random.uniform(0.3, 4.2)))
    petal = bpy.context.active_object
    petal.name = f"Petala{i}"
    petal.rotation_euler = (random.uniform(0, 3), random.uniform(0, 3),
                            random.uniform(0, 3))
    finish(petal, SAKURA2, smooth=False)

# ---------------------------------------------------------------- luz/camera
world = bpy.data.worlds.new("CeuPorDoSol")
bpy.context.scene.world = world
world.use_nodes = True
bg = world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.98, 0.58, 0.48, 1.0)
bg.inputs[1].default_value = 0.55

def add_light(name, loc, energy, color, type_="SUN", rotation=(0, 0, 0),
              size=4.0):
    data = bpy.data.lights.new(name, type_)
    data.energy = energy
    data.color = color
    if type_ == "SUN":
        data.angle = 0.06
    if type_ == "AREA":
        data.shape = "DISK"
        data.size = size
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    obj.location = loc
    obj.rotation_euler = rotation
    return obj

add_light("Sol", (-6, -2, 9), 3.4, (1.0, 0.72, 0.52),
          rotation=(math.radians(52), 0, math.radians(-38)))
add_light("Preenchimento", (4, -7, 5), 260, (0.75, 0.82, 1.0),
          type_="AREA", rotation=(math.radians(65), 0, math.radians(18)))
add_light("BrilhoRosa", (-3, 3, 3.5), 120, (1.0, 0.45, 0.65),
          type_="AREA", rotation=(math.radians(80), 0, math.radians(160)))

cam_data = bpy.data.cameras.new("Camera")
cam_data.lens = 40
cam = bpy.data.objects.new("Camera", cam_data)
bpy.context.collection.objects.link(cam)
cam.location = (0.35, -10.8, 2.7)
target = Vector((0, 0.6, 1.45))
cam.rotation_euler = (target - Vector(cam.location)).to_track_quat(
    "-Z", "Y").to_euler()
bpy.context.scene.camera = cam

# ---------------------------------------------------------------- render
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = 32
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 6
scene.render.resolution_x = 1280
scene.render.resolution_y = 720
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.render.filepath = os.path.join(ART_DIR, "blender.png")
try:
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "Medium High Contrast"
except Exception:
    pass

# ---------------------------------------------------------------- export GLB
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

export_glb(yuna, "yuna.glb")
export_glb(ren, "ren.glb")
export_glb(rival, "rival.glb")

bpy.ops.wm.save_as_mainfile(
    filepath=os.path.join(BLENDER_DIR, "yandere-demonia.blend"))
print("Cena salva. Renderizando...")
bpy.ops.render.render(write_still=True)
print("Render pronto:", scene.render.filepath)
print("Objetos na cena:", len(bpy.data.objects))
