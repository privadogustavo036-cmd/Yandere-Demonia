"""
Yandere Demonia — cena e personagens modelados no Blender via bpy.

Uso:
    blender --background --python blender/build_scene.py

Gera:
    blender/yandere-demonia.blend
    blender/models/yuna.glb, ren.glb, rival.glb
    art/blender.png (1280x720, Cycles CPU)

V2 (referencia do Gustavo): proporcoes anime-realistas (~7 cabecas, sem chibi),
uniforme sailor branco/marinho com laco vermelho para as garotas, patio de
pedra com fonte central, sakuras e sombras suaves. Malhas 3D de verdade
(primitivas suavizadas + subdivisao + malhas customizadas), nao SDF de shader.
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
    bsdf.inputs["Base Color"].default_value = (*(c ** 2.2 for c in color), 1.0)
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
NAVY      = mat("Marinho",     (0.05, 0.09, 0.30), 0.62)
BOW_RED   = mat("LacoVermelho",(0.78, 0.05, 0.14), 0.50)
BLOUSE    = mat("BlusaBranca", (0.98, 0.97, 0.99), 0.72)
SOCK      = mat("MeiaPreta",   (0.06, 0.06, 0.09), 0.80)
STONE     = mat("PedraPatio",  (0.78, 0.76, 0.74), 0.55)
STONE_D   = mat("PedraJunta",  (0.62, 0.60, 0.58), 0.70)
WATER     = mat("AguaFonte",   (0.35, 0.70, 0.95), 0.08, metallic=0.1,
                emission=(0.10, 0.30, 0.55), emission_strength=0.35, alpha=0.88)
HAIR_RIVAL2=mat("CabeloRosa",  (0.92, 0.55, 0.72), 0.50)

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
        segments=24, ring_count=16, radius=1.0, location=loc)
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
        vertices=16, radius=radius, depth=length, location=mid)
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
    seg = 96
    verts, faces = [], []
    for ri, (z, r) in enumerate(rings):
        for i in range(seg):
            a = 2 * math.pi * i / seg
            wobble = 1.0 + (0.028 * abs(math.sin(a * waves)) if ri >= 1 else 0.0)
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
    pts = [(0.08, 0.16, 1.30), (0.48, 0.24, 1.62), (0.88, 0.28, 1.80),
           (0.98, 0.28, 1.38), (0.74, 0.26, 1.30), (0.80, 0.26, 0.98),
           (0.52, 0.24, 1.04), (0.46, 0.22, 0.78), (0.22, 0.18, 0.94),
           (0.10, 0.16, 1.08)]
    verts = [(s * x * 0.78, y, 1.05 + (z - 1.05) * 0.82) for x, y, z in pts]
    faces = [tuple(range(len(verts)))]
    custom_mesh(name + "_membrana", verts, faces, material, parent,
                solidify=0.016)
    capsule(name + "_osso1", (s * 0.10, 0.16, 1.30), (s * 0.88, 0.28, 1.80),
            0.035, HORN, parent, radius_b=0.022)
    capsule(name + "_osso2", (s * 0.88, 0.28, 1.80), (s * 0.98, 0.28, 1.38),
            0.024, HORN, parent, radius_b=0.016)
    capsule(name + "_osso3", (s * 0.48, 0.24, 1.62), (s * 0.52, 0.24, 1.04),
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
    """Personagem anime-realista (~7 cabecas). Altura ~1.68m (garotas) /
    ~1.75m (Ren). Uniforme sailor da referencia: blusa branca, gola
    marinho, laco vermelho, saia plissada marinho, meias pretas 3/4."""
    root = bpy.data.objects.new(name, None)
    bpy.context.collection.objects.link(root)
    root.location = pos
    root["personagem"] = name
    H = 1.75 if male else 1.68          # altura total
    hip = 0.92 if male else 0.88
    shoulder = 1.42 if male else 1.36
    head_c = 1.62 if male else 1.56     # centro da cabeca
    head_r = (0.105, 0.100, 0.125)      # ~0.25m de altura de cabeca

    # ---- pernas proporcionais, meias 3/4, sapatos
    for side in (-1, 1):
        x = side * 0.075
        if male:
            capsule(f"{name}_perna{side}", (x, 0, hip), (x, 0, 0.10), 0.074,
                    PANTS, root, radius_b=0.046)
        else:
            capsule(f"{name}_perna{side}", (x, 0, hip), (x, 0, 0.09), 0.068,
                    SKIN, root, radius_b=0.040)
            capsule(f"{name}_meia{side}", (x, 0, 0.46), (x, 0, 0.09), 0.052,
                    SOCK, root, radius_b=0.041)
        ellipsoid(f"{name}_sapato{side}", (x, -0.045, 0.035),
                  (0.048, 0.105, 0.035), BLACK, root)

    if male:
        # Ren: camisa branca + jaqueta marinho aberta + cinto
        ellipsoid(f"{name}_camisa", (0, 0, 1.18), (0.150, 0.100, 0.26),
                   BLOUSE, root)
        for side in (-1, 1):
            ellipsoid(f"{name}_jaqueta{side}", (side * 0.135, 0.035, 1.18),
                      (0.070, 0.100, 0.27), NAVY, root)
        ellipsoid(f"{name}_cinto", (0, 0, 0.95), (0.16, 0.11, 0.035),
                   BLACK, root)
        ellipsoid(f"{name}_ombros", (0, 0, shoulder), (0.185, 0.105, 0.085),
                   NAVY, root)
    else:
        # saia plissada marinho + blusa branca + gola sailor + laco vermelho
        skirt(f"{name}_saia", (0, 0), 0.155, 0.275, 1.06, 0.79, NAVY, root,
              waves=18)
        ellipsoid(f"{name}_quadril", (0, 0, 0.94), (0.155, 0.11, 0.13),
                  NAVY, root)
        ellipsoid(f"{name}_blusa", (0, 0, 1.20), (0.165, 0.105, 0.20),
                  BLOUSE, root)
        ellipsoid(f"{name}_cintura", (0, 0, 1.05), (0.135, 0.095, 0.09),
                  BLOUSE, root)
        # gola sailor: aba atras + tiras em V na frente + listras brancas
        box(f"{name}_gola_costas", (0, 0.10, 1.34), (0.34, 0.16, 0.035),
            NAVY, root, bevel=0.012, rotation=(math.radians(14), 0, 0))
        for side in (-1, 1):
            capsule(f"{name}_gola_v{side}", (side * 0.15, -0.055, 1.40),
                    (0, -0.115, 1.24), 0.038, NAVY, root)
            capsule(f"{name}_gola_listra{side}", (side * 0.15, -0.075, 1.40),
                    (0, -0.135, 1.25), 0.011, WHITE, root)
        # laco vermelho: nos + abas + pontas
        sphere(f"{name}_laco_no", (0, -0.13, 1.24), 0.032, BOW_RED, root)
        for side in (-1, 1):
            ellipsoid(f"{name}_laco_aba{side}", (side * 0.075, -0.125, 1.25),
                      (0.070, 0.028, 0.045), BOW_RED, root)
            box(f"{name}_laco_ponta{side}", (side * 0.035, -0.12, 1.13),
                (0.045, 0.018, 0.13), BOW_RED, root, bevel=0.008,
                rotation=(0, side * math.radians(10), 0))

    # ---- bracos: manga curta branca (garotas) / manga longa marinho (Ren)
    for side in (-1, 1):
        sx = side * (0.205 if male else 0.185)
        elbow = (side * 0.235, -0.01, 1.10 if male else 1.06)
        wrist = (side * 0.215, -0.035, 0.86 if male else 0.83)
        capsule(f"{name}_manga{side}", (sx, 0, shoulder - 0.02), elbow,
                0.052, NAVY if male else BLOUSE, root, radius_b=0.044)
        if not male:  # punho marinho da manga curta
            capsule(f"{name}_punho{side}", elbow,
                    (elbow[0], elbow[1], elbow[2] - 0.055), 0.047, NAVY, root)
        capsule(f"{name}_braco{side}", (sx, 0, shoulder - 0.04), wrist,
                0.040, SKIN, root, radius_b=0.030)
        ellipsoid(f"{name}_mao{side}", (wrist[0], wrist[1], wrist[2] - 0.055),
                  (0.032, 0.020, 0.065), SKIN, root)

    # ---- pescoco e cabeca anime (menor, sem chibi)
    capsule(f"{name}_pescoco", (0, 0, shoulder), (0, 0, head_c - 0.10),
            0.042, SKIN, root)
    ellipsoid(f"{name}_cabeca", (0, 0, head_c), head_r, SKIN, root)
    ellipsoid(f"{name}_queixo", (0, -0.035, head_c - 0.085),
              (0.070, 0.070, 0.075), SKIN, root)
    for side in (-1, 1):
        ellipsoid(f"{name}_orelha{side}", (side * 0.103, 0.01, head_c),
                  (0.018, 0.028, 0.038), SKIN, root)

    # ---- cabelo liso: couro cabeludo, franja reta, laterais e costas
    ellipsoid(f"{name}_cabelo", (0, 0.028, head_c + 0.045),
              (0.118, 0.112, 0.135), hair_mat, root)
    # franja reta (referencia) com leve separacao central
    ellipsoid(f"{name}_franja", (0, -0.082, head_c + 0.068),
              (0.105, 0.038, 0.068), hair_mat, root)
    for i in range(-2, 3):
        ellipsoid(f"{name}_franja_ponta{i}",
                  (i * 0.042, -0.092, head_c + 0.028 - abs(i) * 0.008),
                  (0.026, 0.024, 0.038), hair_mat, root)
    if long_hair:
        # massa de cabelo atras ate os ombros/omoplatas
        back_bottom = 1.16 if demon else 1.24
        ellipsoid(f"{name}_cabelo_costas", (0, 0.085, (head_c + back_bottom) / 2),
                  (0.125, 0.055, (head_c - back_bottom) / 2 + 0.08),
                  hair_mat, root)
        for side in (-1, 1):
            tapered_strand(
                f"{name}_mecha{side}",
                [(side * 0.105, -0.01, head_c + 0.06),
                 (side * 0.125, -0.02, head_c - 0.16),
                 (side * 0.120, -0.015, back_bottom + 0.10),
                 (side * 0.115, -0.01, back_bottom)],
                0.042, 0.020, hair_mat, root)
            if demon:  # pontas rosa discretas
                sphere(f"{name}_ponta{side}", (side * 0.115, -0.01, back_bottom - 0.015),
                       0.026, HAIR_PINK, root)
            tapered_strand(
                f"{name}_mecha_rosto{side}",
                [(side * 0.095, -0.065, head_c + 0.05),
                 (side * 0.105, -0.07, head_c - 0.12),
                 (side * 0.10, -0.065, head_c - 0.24)],
                0.026, 0.013, hair_mat, root)
    else:
        # Ren: cabelo arrumado, franja lateral, sem espetos caricatura
        ellipsoid(f"{name}_cabelo_topo", (0.01, -0.01, head_c + 0.085),
                  (0.115, 0.105, 0.085), hair_mat, root)
        for i in range(-2, 3):
            ellipsoid(f"{name}_franja_lat{i}",
                      (i * 0.042 + 0.015, -0.085, head_c + 0.065 - abs(i) * 0.008),
                      (0.045, 0.028, 0.055), hair_mat, root)
        for side in (-1, 1):
            ellipsoid(f"{name}_costeleta{side}", (side * 0.105, -0.01, head_c - 0.03),
                      (0.022, 0.045, 0.07), hair_mat, root)

    # ---- rosto anime: olhos grandes mas proporcionais
    eye_z = head_c + 0.005
    for side in (-1, 1):
        ex = side * 0.043
        ellipsoid(f"{name}_olho{side}", (ex, -0.094, eye_z),
                  (0.021, 0.012, 0.034), EYE_WHITE, root)
        ellipsoid(f"{name}_iris{side}", (ex, -0.102, eye_z - 0.002),
                  (0.015, 0.009, 0.026), eye_mat, root)
        ellipsoid(f"{name}_pupila{side}", (ex, -0.108, eye_z - 0.002),
                  (0.007, 0.005, 0.014), BLACK, root)
        sphere(f"{name}_brilho{side}", (ex + 0.006, -0.110, eye_z + 0.013),
               0.006, EYE_WHITE, root, subdiv=0)
        capsule(f"{name}_cilio{side}", (ex + side * 0.022, -0.092, eye_z + 0.032),
                (ex - side * 0.020, -0.096, eye_z + 0.038), 0.005, BLACK, root)
        capsule(f"{name}_sobrancelha{side}",
                (ex + side * 0.024, -0.090, eye_z + 0.062),
                (ex - side * 0.022, -0.094, eye_z + 0.066), 0.004,
                hair_mat, root)
        ellipsoid(f"{name}_blush{side}", (side * 0.068, -0.082, eye_z - 0.045),
                  (0.026, 0.013, 0.016), BLUSH, root)
    sphere(f"{name}_nariz", (0, -0.103, eye_z - 0.038), 0.008, BLUSH, root,
           subdiv=0)
    ellipsoid(f"{name}_boca", (0, -0.098, eye_z - 0.072),
              (0.018, 0.009, 0.009), MOUTH, root)

    if demon:
        for side in (-1, 1):
            tapered_strand(
                f"{name}_chifre{side}",
                [(side * 0.070, 0.01, head_c + 0.11),
                 (side * 0.125, 0.035, head_c + 0.24),
                 (side * 0.155, 0.06, head_c + 0.37)],
                0.030, 0.007, HORN, root)
            wing(f"{name}_asa{side}", side, WING, root)
        tapered_strand(
            f"{name}_rabo",
            [(0.07, 0.10, 0.92), (0.34, 0.24, 0.78), (0.48, 0.22, 1.04)],
            0.020, 0.014, WING, root)
        heart(f"{name}_rabo_coracao", (0.50, 0.22, 1.12), 0.055, HEART, root)
        for i in range(5):
            a = i * 1.256
            heart(f"{name}_coracao{i}",
                  (math.cos(a) * 0.55, math.sin(a) * 0.28 - 0.05,
                   1.72 + math.sin(i * 1.7) * 0.09),
                  0.055, HEART, root, rotation_z=a * 0.3)
    return root

yuna  = build_character("Yuna",  (-0.85, 0.0, 0), HAIR_YUNA, NAVY,
                        EYE_RED, demon=True)
ren   = build_character("Ren",   ( 0.90, 0.30, 0), HAIR_REN, NAVY,
                        EYE_BLUE, male=True, long_hair=False)
rival = build_character("Rival", ( 2.05, 0.85, 0), HAIR_RIVAL, NAVY,
                        EYE_BROWN)
rival2 = build_character("Rival2", (-2.10, 0.90, 0), HAIR_RIVAL2, NAVY,
                         EYE_BROWN)

# ---------------------------------------------------------------- cenario
# Patio de pedra clara (referencia) com grama nas laterais
bpy.ops.mesh.primitive_plane_add(size=70, location=(0, 8, -0.02))
ground = bpy.context.active_object
ground.name = "Grama"
finish(ground, GRASS, smooth=False)
box("PatioPedra", (0, 1.2, 0.0), (11.5, 13.0, 0.04), STONE, bevel=0.01)
# juntas das placas de pedra
for i in range(-5, 6):
    box(f"JuntaX{i}", (i * 1.05, 1.2, 0.021), (0.025, 13.0, 0.004), STONE_D,
        bevel=0.0)
for j in range(-6, 8):
    box(f"JuntaY{j}", (0, j * 1.05, 0.021), (11.5, 0.025, 0.004), STONE_D,
        bevel=0.0)
# canteiros com arbustos floridos nas laterais
for side in (-1, 1):
    box(f"Canteiro{side}", (side * 4.6, 2.6, 0.14), (1.7, 4.6, 0.28),
        STONE_D, bevel=0.03)
    for i in range(7):
        bpy.ops.mesh.primitive_ico_sphere_add(
            subdivisions=2, radius=random.uniform(0.30, 0.44),
            location=(side * 4.6 + random.uniform(-0.4, 0.4),
                      0.8 + i * 0.62, 0.48))
        bush = bpy.context.active_object
        bush.name = f"Arbusto{side}_{i}"
        finish(bush, GRASS, subdiv=1)
        for k in range(5):
            sphere(f"Flor{side}_{i}_{k}",
                   (side * 4.6 + random.uniform(-0.55, 0.55),
                    0.8 + i * 0.62 + random.uniform(-0.3, 0.3),
                    random.uniform(0.55, 0.85)),
                   0.045, SAKURA if k % 2 else HEART, subdiv=0)

# fonte central atras dos personagens (referencia)
FOUNTAIN_Y = 3.1
bpy.ops.mesh.primitive_cylinder_add(
    vertices=36, radius=1.55, depth=0.42, location=(0, FOUNTAIN_Y, 0.21))
basin = bpy.context.active_object
basin.name = "FonteBacia"
finish(basin, STONE_D)
bpy.ops.mesh.primitive_torus_add(
    major_radius=1.55, minor_radius=0.09, major_segments=36, minor_segments=10,
    location=(0, FOUNTAIN_Y, 0.44))
rim = bpy.context.active_object
rim.name = "FonteBorda"
finish(rim, STONE)
bpy.ops.mesh.primitive_cylinder_add(
    vertices=36, radius=1.42, depth=0.05, location=(0, FOUNTAIN_Y, 0.40))
water = bpy.context.active_object
water.name = "FonteAgua"
finish(water, WATER)
capsule("FontePilar", (0, FOUNTAIN_Y, 0.40), (0, FOUNTAIN_Y, 1.25), 0.13,
        STONE)
bpy.ops.mesh.primitive_cylinder_add(
    vertices=28, radius=0.62, depth=0.16, location=(0, FOUNTAIN_Y, 1.28))
upper = bpy.context.active_object
upper.name = "FonteBaciaSuperior"
finish(upper, STONE)
bpy.ops.mesh.primitive_cylinder_add(
    vertices=28, radius=0.52, depth=0.04, location=(0, FOUNTAIN_Y, 1.37))
upper_water = bpy.context.active_object
upper_water.name = "FonteAguaSuperior"
finish(upper_water, WATER)
sphere("FonteTopo", (0, FOUNTAIN_Y, 1.55), 0.13, STONE)
for i in range(10):  # jatos de agua caindo
    a = i * 0.6283
    tapered_strand(
        f"FonteJato{i}",
        [(math.cos(a) * 0.18, FOUNTAIN_Y + math.sin(a) * 0.18, 1.52),
         (math.cos(a) * 0.55, FOUNTAIN_Y + math.sin(a) * 0.55, 1.34),
         (math.cos(a) * 0.78, FOUNTAIN_Y + math.sin(a) * 0.78, 0.95),
         (math.cos(a) * 0.85, FOUNTAIN_Y + math.sin(a) * 0.85, 0.45)],
        0.020, 0.012, WATER)

# academia ao fundo
box("Academia", (0, 9.2, 2.6), (16.0, 2.4, 5.2), WALL, bevel=0.04)
roof_verts = [(-8.5, 7.7, 5.2), (8.5, 7.7, 5.2), (8.5, 10.7, 5.2),
              (-8.5, 10.7, 5.2), (-8.5, 9.2, 6.5), (8.5, 9.2, 6.5)]
roof_faces = [(0, 1, 5, 4), (3, 2, 5, 4), (0, 4, 3), (1, 2, 5),
              (0, 3, 2, 1)]
custom_mesh("Telhado", roof_verts, roof_faces, ROOF, smooth=False)
box("Porta", (0, 7.95, 1.15), (1.7, 0.16, 2.3), DOOR, bevel=0.02)
box("Placa", (0, 7.92, 4.45), (3.8, 0.12, 0.65), SIGN, bevel=0.03)
heart("PlacaCoracao", (0, 7.82, 4.45), 0.24, HEART)
for row in range(3):
    for col in range(9):
        x = -6.4 + col * 1.6
        z = 1.35 + row * 1.45
        if row == 0 and col == 4:
            continue
        lit = (row * 9 + col) % 4 == 0
        box(f"Moldura_{row}_{col}", (x, 7.98, z), (1.06, 0.06, 0.98),
            WHITE, bevel=0.01)
        box(f"Janela_{row}_{col}", (x, 7.94, z), (0.94, 0.08, 0.86),
            WINDOW_LIT if lit else WINDOW_DARK, bevel=0.015)

# sakuras grandes dos lados (sombras de petalas no patio)
def sakura(name, x, y, scale=1.0):
    capsule(name + "_tronco", (x, y, 0), (x + 0.25 * scale, y, 2.9 * scale),
            0.24 * scale, WOOD, radius_b=0.16 * scale)
    for i, (dx, dy, dz) in enumerate([(-1.1, 0, 3.6), (1.1, 0.2, 3.7),
                                      (0, -0.6, 4.0), (-0.4, 0.7, 3.9)]):
        capsule(f"{name}_galho{i}", (x + 0.25 * scale, y, 2.7 * scale),
                (x + dx * scale, y + dy * scale, dz * scale),
                0.10 * scale, WOOD, radius_b=0.05 * scale)
    blobs = [(0, 0, 4.4, 1.9), (-1.35, 0.1, 3.8, 1.3), (1.35, -0.1, 3.9, 1.35),
             (-0.6, -0.8, 4.1, 1.15), (0.7, 0.7, 4.25, 1.15),
             (0, -0.2, 5.1, 1.25)]
    for i, (dx, dy, dz, r) in enumerate(blobs):
        bpy.ops.mesh.primitive_ico_sphere_add(
            subdivisions=3, radius=r * scale,
            location=(x + dx * scale, y + dy * scale, dz * scale))
        blob = bpy.context.active_object
        blob.name = f"{name}_copa{i}"
        for v in blob.data.vertices:
            n = v.co.normalized()
            v.co += n * random.uniform(-0.10, 0.10) * r * scale
        finish(blob, SAKURA if i % 2 == 0 else SAKURA2, subdiv=1)

sakura("SakuraEsq", -5.6, 2.4, 1.05)
sakura("SakuraDir", 5.6, 2.4, 1.05)
sakura("SakuraFundoEsq", -7.6, 6.4, 0.85)
sakura("SakuraFundoDir", 7.6, 6.4, 0.85)

# petalas caindo + petalas no chao (referencia)
for i in range(70):
    bpy.ops.mesh.primitive_plane_add(
        size=random.uniform(0.04, 0.09),
        location=(random.uniform(-6.5, 6.5), random.uniform(-3.5, 4.5),
                  random.uniform(0.3, 4.6)))
    petal = bpy.context.active_object
    petal.name = f"Petala{i}"
    petal.rotation_euler = (random.uniform(0, 3), random.uniform(0, 3),
                            random.uniform(0, 3))
    finish(petal, SAKURA2, smooth=False)
for i in range(90):
    bpy.ops.mesh.primitive_plane_add(
        size=random.uniform(0.04, 0.085),
        location=(random.uniform(-5.4, 5.4), random.uniform(-4.2, 4.6), 0.026))
    petal = bpy.context.active_object
    petal.name = f"PetalaChao{i}"
    petal.rotation_euler = (0, 0, random.uniform(0, 3.14))
    finish(petal, SAKURA if i % 3 else SAKURA2, smooth=False)

# ---------------------------------------------------------------- luz/camera
world = bpy.data.worlds.new("CeuManha")
bpy.context.scene.world = world
world.use_nodes = True
bg = world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.72, 0.82, 1.0, 1.0)
bg.inputs[1].default_value = 0.65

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

add_light("Sol", (-7, -3, 10), 3.8, (1.0, 0.88, 0.72),
          rotation=(math.radians(48), 0, math.radians(-42)))
add_light("Preenchimento", (4, -7, 5), 200, (0.75, 0.82, 1.0),
          type_="AREA", rotation=(math.radians(65), 0, math.radians(18)))
add_light("BrilhoRosa", (-3, 3, 3.5), 120, (1.0, 0.45, 0.65),
          type_="AREA", rotation=(math.radians(80), 0, math.radians(160)))

cam_data = bpy.data.cameras.new("Camera")
cam_data.lens = 42
cam = bpy.data.objects.new("Camera", cam_data)
bpy.context.collection.objects.link(cam)
cam.location = (0.25, -10.6, 2.15)
target = Vector((0, 0.9, 1.05))
cam.rotation_euler = (target - Vector(cam.location)).to_track_quat(
    "-Z", "Y").to_euler()
bpy.context.scene.camera = cam

# ---------------------------------------------------------------- render
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = 24
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 5
scene.render.threads_mode = "FIXED"
scene.render.threads = 3
scene.render.use_simplify = True
scene.render.simplify_subdivision_render = 1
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
if os.environ.get("SKIP_RENDER"):
    print("Cena salva (render pulado via SKIP_RENDER).")
else:
    print("Cena salva. Renderizando...")
    bpy.ops.render.render(write_still=True)
print("Render pronto:", scene.render.filepath)
print("Objetos na cena:", len(bpy.data.objects))
