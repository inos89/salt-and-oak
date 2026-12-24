import math
import bpy
from mathutils import Vector

# V3 (по концепт-листу галеона): двухъярусная корма с галереей окон и фонарями,
# бикхед носа, длинные валы обшивки, пробоина со щепками, марсы-лесенки (ratlines),
# расщеплённые топы мачт, кнехты (bitts). База - blender_galleon_v2.py.
# V2 (по референс-листу галеона): шире транцевый кормовый срез, бушприт с реями и
# обрывками парусов, возвышения носа/кормы, релинги, пушки у портов, палубная
# мебель (люки, шпиль, штурвал, лестницы, бочки в трюме, обломки досок), материалы.
# Базовая геометрия/параметры - как в blender_galleon_blockout.py (v1).

# ================= НАСТРОЙКИ ГАЛЕОНА (в метрах) =================
LENGTH = 36.0          # Длина по ватерлинии
BEAM = 9.6             # Максимальная ширина
DECK_HEIGHT = 2.55     # Высота между палубами (с запасом под балки и качку)
NUM_DECKS = 3          # 3 палубы
PORTS_PER_SIDE = 9     # Всего 18 портов (9 левый + 9 правый)
PORT_SIZE = (0.95, 0.90)  # (ширина, высота) пушечного порта
HULL_THICKNESS = 0.35

# ================= ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ =================
def get_or_create_collection(name, parent=None):
    if name in bpy.data.collections:
        return bpy.data.collections[name]
    col = bpy.data.collections.new(name)
    if parent is None:
        bpy.context.scene.collection.children.link(col)
    else:
        parent.children.link(col)
    return col

def link_obj(obj, col):
    for c in list(obj.users_collection):
        c.objects.unlink(obj)
    col.objects.link(obj)

def hull_half_width(t):
    """t в [-1, 1]: -1 корма, 0 мидель, +1 нос"""
    if t >= 0:
        profile = math.cos((t ** 1.35) * (math.pi / 2.0))
        taper = 1.0 - 0.35 * (t ** 2.2)
    else:
        at = abs(t)
        # V2: корма не точка, а плоский транец (~55% ширины), как на референсе.
        profile = math.cos((at ** 1.2) * (math.pi / 2.0) * 0.62)
        taper = 1.0 - 0.18 * (at ** 1.8)
    return max(0.35, (BEAM * 0.5) * profile * taper)

def hull_ring_x(t, frac):
    """V2.1: форштевень уходит вперёд кверху, транец - назад (наклонный профиль по референсу)."""
    bow_rake = 1.3 * max(0.0, (t - 0.75) / 0.25)
    stern_rake = -0.9 * max(0.0, (-t - 0.80) / 0.20)
    return t * (LENGTH * 0.5) + (bow_rake + stern_rake) * (frac ** 2)

def hull_surface_y(t, z):
    """Ширина борта на высоте z (та же интерполяция колец, что в build_hull_sides)."""
    hw = hull_half_width(t)
    z_top_t = DECK_HEIGHT * 1.85 + 1.4 * t * t
    z_bot_t = -DECK_HEIGHT * 1.35 + 2.4 * (abs(t) ** 3)
    frac_c = max(0.0, min(1.0, (z - z_bot_t) / max(0.001, z_top_t - z_bot_t)))
    return hw * (0.42 + 0.74 * (frac_c ** 1.15))

def deck_sheer_z(t, deck_idx):
    """Подъём палубы к носу и корме (седловатость)"""
    base_z = (deck_idx - 1) * DECK_HEIGHT
    sheer = 0.9 * (t ** 2)
    if t > 0.65:
        sheer += 1.2 * ((t - 0.65) / 0.35)
    if t < -0.65:
        sheer += 1.6 * ((-t - 0.65) / 0.35)
    return base_z + sheer

def clear_previous_blockout():
    for name in ("Galleon_Blockout", "Scale_Ref"):
        if name in bpy.data.collections:
            col = bpy.data.collections[name]
            for obj in list(col.objects):
                bpy.data.objects.remove(obj, do_unlink=True)
            bpy.data.collections.remove(col)

# ================= ПОСТРОЕНИЕ =================
def build_decks(col):
    segs = 36
    for d in range(NUM_DECKS):
        mesh = bpy.data.meshes.new(f"Deck_{d+1}")
        obj = bpy.data.objects.new(f"Deck_{d+1}", mesh)
        link_obj(obj, col)

        verts = []
        faces = []
        for i in range(segs + 1):
            t = -1.0 + 2.0 * (i / segs)
            x = t * (LENGTH * 0.5)
            hw = hull_half_width(t) * 0.96
            z = deck_sheer_z(t, d)
            verts.append((x, -hw, z))
            verts.append((x, hw, z))

        for i in range(segs):
            a = i * 2
            b = a + 1
            c = a + 2
            d_v = a + 3
            faces.append((a, c, d_v, b))

        mesh.from_pydata(verts, [], faces)
        mesh.update()

        # Толщина настила через Solidify
        mod = obj.modifiers.new(name="Solidify", type="SOLIDIFY")
        mod.thickness = 0.18

def build_hull_sides(col):
    """Строит борта сегментами, чтобы легко резать/менять модули"""
    segs = 36
    base_z = -DECK_HEIGHT * 1.35
    top_z = DECK_HEIGHT * 1.85

    for side, sign in (("Port", -1.0), ("Starboard", 1.0)):
        mesh = bpy.data.meshes.new(f"Hull_{side}")
        obj = bpy.data.objects.new(f"Hull_{side}", mesh)
        link_obj(obj, col)

        verts = []
        faces = []
        rings = 5

        for i in range(segs + 1):
            t = -1.0 + 2.0 * (i / segs)
            x = t * (LENGTH * 0.5)
            hw = hull_half_width(t)
            z_top = top_z + 1.4 * (t ** 2)

            for r in range(rings):
                frac = r / (rings - 1)
                # V2.1: дно приподнимается к носу/корме (киль по референсу), борт
                # сужается книзу (скула), а не плоская вертикальная плита.
                z_bot = base_z + 2.4 * (abs(t) ** 3)
                z = z_bot + frac * (z_top - z_bot)
                width_factor = 0.42 + (1.16 - 0.42) * (frac ** 1.15)
                y = sign * hw * width_factor
                verts.append((hull_ring_x(t, frac), y, z))

        for i in range(segs):
            for r in range(rings - 1):
                v0 = i * rings + r
                v1 = i * rings + (r + 1)
                v2 = (i + 1) * rings + (r + 1)
                v3 = (i + 1) * rings + r
                if sign > 0:
                    faces.append((v0, v1, v2, v3))
                else:
                    faces.append((v0, v3, v2, v1))

        mesh.from_pydata(verts, [], faces)
        mesh.update()

        mod = obj.modifiers.new(name="Solidify", type="SOLIDIFY")
        mod.thickness = HULL_THICKNESS
        mod.offset = 0.0

def build_cannon_ports(col):
    """Маркеры/булевы заготовки для 18 портов (9 на борт)"""
    pw, ph = PORT_SIZE
    # Распределяем: 6 на средней палубе (deck_idx=1), 3 на верхней (deck_idx=2)
    deck_assignments = [1]*6 + [2]*3
    t_positions = [
        -0.55, -0.38, -0.20, 0.0, 0.18, 0.36,   # Средняя палуба
        -0.45, -0.10, 0.25                      # Верхняя палуба
    ]

    for side, sign in (("Port", -1.0), ("Starboard", 1.0)):
        for idx in range(PORTS_PER_SIDE):
            t = t_positions[idx]
            d_idx = deck_assignments[idx]
            x = t * (LENGTH * 0.5)
            hw = hull_half_width(t) * 1.12
            z = deck_sheer_z(t, d_idx) + ph * 0.65

            bpy.ops.mesh.primitive_cube_add(size=1.0, location=(x, sign * hw, z))
            cutter = bpy.context.active_object
            cutter.name = f"CannonPort_{side}_{idx+1:02d}"
            cutter.scale = (pw, 1.4, ph)
            cutter.display_type = "WIRE"
            link_obj(cutter, col)

def build_broken_masts(col):
    """Обломки мачт для композиции после абордажа"""
    masts = [
        ("ForeMast_Broken",  LENGTH * 0.28, 13.5, 0.36, (0.04, -0.06, 0.0)),
        ("MainMast_Broken",  -LENGTH * 0.04, 18.0, 0.46, (-0.03, 0.04, 0.0)),
        ("MizzenMast_Stub",  -LENGTH * 0.34, 7.5,  0.30, (0.02, 0.08, 0.0)),
    ]
    z_base = deck_sheer_z(0.0, 2)
    for name, x, height, radius, rot in masts:
        bpy.ops.mesh.primitive_cylinder_add(
            vertices=16, radius=radius, depth=height,
            location=(x, 0.0, z_base + height * 0.45)
        )
        m = bpy.context.active_object
        m.name = name
        m.rotation_euler = rot
        link_obj(m, col)

def build_scale_reference(col):
    """Референс роста человека (1.8 м) на верхней палубе"""
    z = deck_sheer_z(0.0, 2)
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=12, radius=0.25, depth=1.8, location=(0.0, 0.0, z + 0.9)
    )
    ref = bpy.context.active_object
    ref.name = "Human_180cm_Ref"
    link_obj(ref, col)

# ================= V2: МАТЕРИАЛЫ, ДЕТАЛИ ПО РЕФЕРЕНСУ =================
def get_mat(name, rgb, roughness=0.85, metallic=0.0, emission=None):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*rgb, 1.0)
    m.diffuse_color = (*rgb, 1.0)  # Workbench/FBX превью берут diffuse, не Principled
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    if emission:
        for key in ("Emission Color", "Emission"):
            if key in bsdf.inputs:
                bsdf.inputs[key].default_value = (*emission, 1.0)
                break
        if "Emission Strength" in bsdf.inputs:
            bsdf.inputs["Emission Strength"].default_value = 2.0
    return m

def _finish(obj, name, mat, col, rot_deg=(0, 0, 0)):
    obj.name = name
    obj.rotation_euler = tuple(math.radians(a) for a in rot_deg)
    if mat and getattr(obj, "data", None) and hasattr(obj.data, "materials"):
        obj.data.materials.append(mat)
    if col:
        link_obj(obj, col)
    return obj

def box_obj(name, loc, dims, rot_deg=(0, 0, 0), mat=None, col=None):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
    o = bpy.context.active_object
    o.scale = dims
    return _finish(o, name, mat, col, rot_deg)

def cyl_obj(name, loc, radius, depth, rot_deg=(0, 0, 0), mat=None, col=None, vertices=14):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth, location=loc)
    return _finish(bpy.context.active_object, name, mat, col, rot_deg)

def cone_obj(name, loc, r1, r2, depth, rot_deg=(0, 0, 0), mat=None, col=None, vertices=14):
    bpy.ops.mesh.primitive_cone_add(vertices=vertices, radius1=r1, radius2=r2, depth=depth, location=loc)
    return _finish(bpy.context.active_object, name, mat, col, rot_deg)

def beam_between(name, p1, p2, radius, mat, col, vertices=8):
    a, b = Vector(p1), Vector(p2)
    d = b - a
    o = cyl_obj(name, (a + b) / 2, radius, d.length, mat=mat, col=col, vertices=vertices)
    o.rotation_euler = d.to_track_quat("Z", "Y").to_euler()
    return o

def deck_z_at_x(x, deck_idx):
    return deck_sheer_z(max(-1.0, min(1.0, x / (LENGTH * 0.5))), deck_idx)

def build_bowsprit(col):
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    ang = math.radians(22)
    direction = Vector((math.cos(ang), 0, math.sin(ang)))
    start = Vector((LENGTH * 0.48, 0, deck_z_at_x(LENGTH * 0.48, 2) - 0.3))
    center = start + direction * 5.6
    cone_obj("Bowsprit", tuple(center), 0.22, 0.07, 13.0,
             rot_deg=(0, 68, 0), mat=wood_dark, col=col)
    return start + direction * 12.0

def deck_strip(name, t0, t1, deck_idx, z_off, width_scale, mat, col):
    segs = 14
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    link_obj(obj, col)
    verts, faces = [], []
    for i in range(segs + 1):
        t = t0 + (t1 - t0) * (i / segs)
        x = t * (LENGTH * 0.5)
        hw = hull_half_width(t) * width_scale
        z = deck_sheer_z(t, deck_idx) + z_off
        verts.append((x, -hw, z)); verts.append((x, hw, z))
    for i in range(segs):
        a = i * 2
        faces.append((a, a + 2, a + 3, a + 1))
    mesh.from_pydata(verts, [], faces); mesh.update()
    mod = obj.modifiers.new(name="Solidify", type="SOLIDIFY"); mod.thickness = 0.18
    if mat:
        mesh.materials.append(mat)
    return obj

def build_raised_decks(col):
    hull_mat = get_mat("Wood_Hull", (0.36, 0.25, 0.16))
    # Кормовая надстройка (quarterdeck) и носовой полубак по референсу.
    deck_strip("Sterncastle_Deck", -1.0, -0.60, 2, 1.25, 0.97, hull_mat, col)
    box_obj("Sterncastle_Front", (-0.60 * LENGTH / 2, 0, deck_z_at_x(-0.60 * LENGTH / 2, 2) + 0.55),
            (0.25, 2 * hull_half_width(-0.60) * 0.97, 1.35), mat=hull_mat, col=col)
    deck_strip("Forecastle_Deck", 0.66, 1.0, 2, 0.85, 0.97, hull_mat, col)
    box_obj("Forecastle_Front", (0.66 * LENGTH / 2, 0, deck_z_at_x(0.66 * LENGTH / 2, 2) + 0.35),
            (0.25, 2 * hull_half_width(0.66) * 0.97, 0.95), mat=hull_mat, col=col)

def build_railings(col):
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    top_base = DECK_HEIGHT * 1.85
    for side, sign in (("Port", -1.0), ("Starboard", 1.0)):
        pts = []
        for i in range(37):
            t = -1.0 + 2.0 * (i / 36)
            x = hull_ring_x(t, 1.0)
            y = sign * hull_half_width(t) * 1.16
            z = top_base + 1.4 * (t ** 2)
            pts.append((x, y, z))
        tops = []
        for i in range(0, 37, 3):
            x, y, z = pts[i]
            cyl_obj(f"RailPost_{side}_{i}", (x, y, z + 0.25), 0.045, 0.5, mat=wood_dark, col=col, vertices=6)
            tops.append((x, y, z + 0.5))
        for i in range(len(tops) - 1):
            beam_between(f"CapRail_{side}_{i}", tops[i], tops[i + 1], 0.06, wood_dark, col)

def build_cannons(col):
    iron = get_mat("Iron_Barrel", (0.07, 0.07, 0.08), roughness=0.45, metallic=0.85)
    carriage_mat = get_mat("Wood_Carriage", (0.42, 0.22, 0.12))
    deck_assignments = [1] * 6 + [2] * 3
    t_positions = [-0.55, -0.38, -0.20, 0.0, 0.18, 0.36, -0.45, -0.10, 0.25]
    pw, ph = PORT_SIZE
    for side, sign in (("Port", -1.0), ("Starboard", 1.0)):
        for idx in range(PORTS_PER_SIDE):
            t = t_positions[idx]; d_idx = deck_assignments[idx]
            x = t * LENGTH * 0.5
            hw = hull_half_width(t)
            deck_z = deck_sheer_z(t, d_idx)
            rot_x = -90 if sign > 0 else 90
            tag = f"Cannon_{side}_{idx+1:02d}"
            # Ширина борта именно на высоте палубы (с учётом скулы V2.1):
            # каретка целиком внутри, снаружи только ствол.
            surface_y = hull_surface_y(t, deck_z + ph * 0.65)
            cone_obj(tag + "_Barrel", (x, sign * (surface_y - 1.10), deck_z + ph * 0.65),
                     0.17, 0.11, 3.1, rot_deg=(rot_x, 0, 0), mat=iron, col=col)
            box_obj(tag + "_Carriage", (x, sign * (surface_y - 1.05), deck_z + 0.42),
                    (0.85, 1.7, 0.5), mat=carriage_mat, col=col)
            for wi, (dx, dy) in enumerate([(-0.5, -0.62), (0.5, -0.62), (-0.5, 0.62), (0.5, 0.62)]):
                cyl_obj(f"{tag}_Wheel{wi+1}", (x + dx, sign * (surface_y - 1.05) + dy, deck_z + 0.26),
                        0.26, 0.12, rot_deg=(0, 90, 0), mat=carriage_mat, col=col, vertices=10)

def build_port_plates(col):
    """Тёмные плиты портов с красными крышками на поверхности борта (как на референсе).
    Настоящие отверстия не режем: маркеры CannonPort_* в .blend - заготовка под boolean."""
    dark = get_mat("Port_Dark", (0.05, 0.04, 0.04), roughness=0.9)
    lid_mat = get_mat("Port_Lid_Red", (0.38, 0.09, 0.07), roughness=0.85)
    deck_assignments = [1] * 6 + [2] * 3
    t_positions = [-0.55, -0.38, -0.20, 0.0, 0.18, 0.36, -0.45, -0.10, 0.25]
    pw, ph = PORT_SIZE
    for side, sign in (("Port", -1.0), ("Starboard", 1.0)):
        for idx in range(PORTS_PER_SIDE):
            t = t_positions[idx]; d_idx = deck_assignments[idx]
            x = t * LENGTH * 0.5
            zc = deck_sheer_z(t, d_idx) + ph * 0.65
            sy = hull_surface_y(t, zc)
            # Наклон плиты по развалу борта: касательная поверхности в точке порта.
            slope = (hull_surface_y(t, zc + 0.45) - hull_surface_y(t, zc - 0.45)) / 0.9
            tilt = -sign * math.degrees(math.atan(slope))
            tag = f"PortPlate_{side}_{idx+1:02d}"
            box_obj(tag, (x, sign * (sy + 0.28), zc), (pw, 0.20, ph),
                    rot_deg=(tilt, 0, 0), mat=dark, col=col)
            # Крышка - выше по касательной поверхности и наружу по её нормали.
            d_lid = ph * 0.5 + 0.16
            lid_y = sign * (sy + 0.28) + sign * slope * d_lid + sign * 0.10
            lid_z = zc + d_lid - sign * slope * 0.10
            box_obj(tag + "_Lid", (x, lid_y, lid_z),
                    (pw, 0.16, 0.34), rot_deg=(tilt, 0, 0), mat=lid_mat, col=col)

def torn_sail(name, cx, z_top, width, height, mat, col, yaw_deg=18):
    cols_n, rows_n = 6, 3
    jag = [0.0, 0.55, -0.35, 0.85, 0.1, -0.55, 0.0]
    yaw = math.radians(yaw_deg)  # реи на референсе набросаны под углом, парус виден сбоку
    verts, faces = [], []
    for r in range(rows_n + 1):
        fr = r / rows_n
        for c in range(cols_n + 1):
            fc = c / cols_n
            ly = (fc - 0.5) * width
            y = math.cos(yaw) * ly
            z = z_top - fr * height + (jag[c] * 0.45 if r == rows_n else 0.0)
            x = cx + 0.35 * math.sin(math.pi * fc) * fr + math.sin(yaw) * ly
            verts.append((x, y, z))
    for r in range(rows_n):
        for c in range(cols_n):
            a = r * (cols_n + 1) + c
            faces.append((a, a + cols_n + 1, a + cols_n + 2, a + 1))
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    link_obj(obj, col)
    mesh.from_pydata(verts, [], faces); mesh.update()
    mod = obj.modifiers.new(name="Solidify", type="SOLIDIFY"); mod.thickness = 0.03
    mesh.materials.append(mat)
    return obj

def build_yards_sails_rigging(col, bowsprit_tip):
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    cloth = get_mat("Cloth_Sail", (0.72, 0.66, 0.55), roughness=1.0)
    rope = get_mat("Rope_Dark", (0.12, 0.10, 0.08), roughness=1.0)
    z2 = deck_sheer_z(0.0, 2)
    fore_top = (LENGTH * 0.28, 0, z2 + 13.5 * 0.95)
    main_top = (-LENGTH * 0.04, 0, z2 + 18.0 * 0.95)
    miz_top = (-LENGTH * 0.34, 0, z2 + 7.5 * 0.95)
    # Сломанные реи (две неравные половины на каждой мачте).
    beam_between("ForeYard_L", (10.2, -3.6, 11.6), (10.5, 0, 13.0), 0.09, wood_dark, col)
    beam_between("ForeYard_R", (10.5, 0, 13.0), (11.2, 2.7, 14.3), 0.09, wood_dark, col)
    beam_between("MainYard_L", (-2.2, -4.2, 15.9), (-1.6, 0, 17.4), 0.10, wood_dark, col)
    beam_between("MainYard_R", (-1.6, 0, 17.4), (-0.8, 3.4, 18.6), 0.10, wood_dark, col)
    beam_between("MizzenYard_Broken", (-12.4, -1.8, 9.2), (-11.6, 1.4, 10.6), 0.08, wood_dark, col)
    torn_sail("ForeSail_Torn", 10.55, 12.9, 5.5, 3.0, cloth, col)
    torn_sail("MainSail_Torn", -1.6, 17.2, 7.0, 3.8, cloth, col)
    # Стоячий такелаж: штаги между мачтами, бушпритом, носом и кормой.
    beam_between("Stay_Bowsprit_Fore", tuple(bowsprit_tip), fore_top, 0.025, rope, col, vertices=6)
    beam_between("Stay_Fore_Main", fore_top, main_top, 0.025, rope, col, vertices=6)
    beam_between("Stay_Main_Mizzen", main_top, miz_top, 0.025, rope, col, vertices=6)
    beam_between("Backstay_Main_Stern", main_top, (-17.2, 1.8, 6.2), 0.025, rope, col, vertices=6)
    beam_between("Stay_Fore_Bow", fore_top, (16.8, -1.6, 6.0), 0.025, rope, col, vertices=6)
    for sgn, sname in ((-1, "Port"), (1, "Starboard")):
        beam_between(f"Shroud_Fore_{sname}", fore_top, (9.2, sgn * 4.4, deck_z_at_x(9.2, 2) + 1.6), 0.022, rope, col, vertices=6)
        beam_between(f"Shroud_Main_{sname}", main_top, (-2.6, sgn * 4.9, deck_z_at_x(-2.6, 2) + 1.6), 0.022, rope, col, vertices=6)

def ladder(name, x, z_bottom, z_top, col):
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    h = z_top - z_bottom
    for sgn in (-1, 1):
        box_obj(f"{name}_Rail{sgn}", (x, sgn * 0.28, z_bottom + h / 2), (0.07, 0.07, h), mat=wood_dark, col=col)
    z = z_bottom + 0.25
    i = 0
    while z < z_top:
        box_obj(f"{name}_Rung{i}", (x, 0, z), (0.05, 0.62, 0.05), mat=wood_dark, col=col)
        z += 0.34; i += 1

def build_deck_furniture(col):
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    wood_deck = get_mat("Wood_Deck", (0.52, 0.38, 0.24))
    iron = get_mat("Iron_Barrel", (0.07, 0.07, 0.08), roughness=0.45, metallic=0.85)
    # Люки с решётками на верхней палубе.
    for hi, hx in enumerate((-4.5, 0.5, 5.5)):
        hz = deck_z_at_x(hx, 2)
        box_obj(f"Hatch_{hi+1}", (hx, 0, hz + 0.16), (2.4, 1.9, 0.32), mat=wood_dark, col=col)
        for si in range(4):
            box_obj(f"Hatch_{hi+1}_Slat{si}", (hx - 0.75 + si * 0.5, 0, hz + 0.36), (0.18, 1.7, 0.06), mat=wood_deck, col=col)
    # Шпиль (capstan) и штурвал перед кормовой надстройкой.
    cyl_obj("Capstan", (3.0, 0, deck_z_at_x(3.0, 2) + 0.55), 0.45, 1.1, mat=wood_dark, col=col)
    cyl_obj("Capstan_Top", (3.0, 0, deck_z_at_x(3.0, 2) + 1.18), 0.62, 0.18, mat=wood_dark, col=col)
    wx = -10.6; wz = deck_z_at_x(wx, 2)
    box_obj("Wheel_Pedestal", (wx, 0, wz + 0.55), (0.5, 0.7, 1.1), mat=wood_dark, col=col)
    bpy.ops.mesh.primitive_torus_add(major_radius=0.55, minor_radius=0.07, major_segments=18, minor_segments=8,
                                     location=(wx, 0, wz + 1.45))
    _finish(bpy.context.active_object, "Ship_Wheel", wood_dark, col, rot_deg=(0, 90, 0))
    box_obj("Companionway", (-8.6, 0, deck_z_at_x(-8.6, 2) + 0.35), (1.6, 1.2, 0.7), mat=wood_dark, col=col)
    # Лестницы между средней и верхней палубами (как на разрезе референса).
    ladder("Ladder_Mid_A", -5.5, deck_z_at_x(-5.5, 1) + 0.1, deck_z_at_x(-5.5, 2) - 0.1, col)
    ladder("Ladder_Mid_B", 6.5, deck_z_at_x(6.5, 1) + 0.1, deck_z_at_x(6.5, 2) - 0.1, col)
    # Обломки досок на верхней палубе после абордажа.
    debris = [(-1.5, -0.8, 25), (0.8, 0.9, -40), (2.2, -1.4, 70), (-3.0, 1.2, 10),
              (4.2, 1.6, -75), (-0.4, 0.2, 130), (1.4, -0.3, -15), (5.8, -0.9, 45)]
    for i, (dx, dy, rz) in enumerate(debris):
        box_obj(f"Debris_Plank_{i+1}", (dx, dy, deck_z_at_x(dx, 2) + 0.09), (2.0, 0.28, 0.07),
                rot_deg=(0, 0, rz), mat=wood_deck, col=col)
    # Трюм: бочки с обручами и ящики на нижней палубе.
    bi = 0
    for bx in (-6.0, -4.8, -3.6, 3.6, 4.8, 6.0):
        for by in (-1.8, 1.8):
            bz = deck_z_at_x(bx, 0)
            cyl_obj(f"Barrel_{bi}", (bx, by, bz + 0.48), 0.34, 0.95, mat=wood_dark, col=col, vertices=12)
            for bo, bz_off in enumerate((-0.28, 0.28)):
                bpy.ops.mesh.primitive_torus_add(major_radius=0.345, minor_radius=0.03, major_segments=14,
                                                 minor_segments=6, location=(bx, by, bz + 0.48 + bz_off))
                _finish(bpy.context.active_object, f"Barrel_{bi}_Band{bo}", iron, col)
            bi += 1
    for ci, (cx, cy) in enumerate([(-1.5, -2.0), (-1.5, 2.0), (1.5, 0.0)]):
        box_obj(f"Hold_Crate_{ci+1}", (cx, cy, deck_z_at_x(cx, 0) + 0.45), (0.9, 0.9, 0.9), mat=wood_deck, col=col)

def build_stern_details(col):
    wood_hull = get_mat("Wood_Hull", (0.36, 0.25, 0.16))
    glass = get_mat("Glass_Warm", (0.35, 0.22, 0.06), roughness=0.3, metallic=0.1,
                    emission=(1.0, 0.62, 0.2))
    lantern_mat = get_mat("Lantern_Glow", (0.9, 0.55, 0.15), roughness=0.4, emission=(1.0, 0.6, 0.15))
    hw_stern = hull_half_width(-1.0)
    box_obj("Transom", (-LENGTH / 2 - 0.35, 0, deck_z_at_x(-LENGTH / 2, 2) - 0.7),
            (0.3, 2 * hw_stern * 0.98, 3.6), rot_deg=(0, -8, 0), mat=wood_hull, col=col)
    for wi, wy in enumerate((-1.6, -0.8, 0.0, 0.8, 1.6)):
        box_obj(f"SternWindow_{wi+1}", (-LENGTH / 2 - 0.52, wy, deck_z_at_x(-LENGTH / 2, 2) - 0.1),
                (0.1, 0.55, 0.75), mat=glass, col=col)
    cyl_obj("Stern_Lantern", (-LENGTH / 2 - 0.75, 0, deck_z_at_x(-LENGTH / 2, 2) + 1.9),
            0.18, 0.4, mat=lantern_mat, col=col, vertices=8)

# ================= V3: ДЕТАЛИ ПО КОНЦЕПТ-ЛИСТУ =================
def _frac_at(t, z):
    z_top = DECK_HEIGHT * 1.85 + 1.4 * t * t
    z_bot = -DECK_HEIGHT * 1.35 + 2.4 * (abs(t) ** 3)
    return max(0.0, min(1.0, (z - z_bot) / max(0.001, z_top - z_bot)))

def _surface_point(t, z, sign, out=0.05):
    return (hull_ring_x(t, _frac_at(t, z)), sign * (hull_surface_y(t, z) + out), z)

def build_wales(col):
    """Тёмные продольные валы (rubbing strakes) по борту, как на концепте."""
    dark = get_mat("Wood_Tarred", (0.16, 0.12, 0.09))
    for side, sign in (("Port", -1.0), ("Starboard", 1.0)):
        for deck_idx, z_off, rad, tag in ((1, 1.25, 0.11, "Main"), (2, 0.45, 0.10, "Upper"), (0, -0.55, 0.12, "Lower")):
            pts = []
            for i in range(0, 37, 3):
                t = -1.0 + 2.0 * (i / 36)
                z = deck_sheer_z(t, deck_idx) + z_off
                pts.append(_surface_point(t, z, sign))
            for i in range(len(pts) - 1):
                beam_between(f"Wale_{tag}_{side}_{i}", pts[i], pts[i + 1], rad, dark, col, vertices=8)

def build_poops_and_gallery(col):
    hull_mat = get_mat("Wood_Hull", (0.36, 0.25, 0.16))
    glass = get_mat("Glass_Warm", (0.35, 0.22, 0.06), roughness=0.3, metallic=0.1, emission=(1.0, 0.62, 0.2))
    lantern_mat = get_mat("Lantern_Glow", (0.9, 0.55, 0.15), roughness=0.4, emission=(1.0, 0.6, 0.15))
    # Второй ярус кормы (poop deck) над sterncastle.
    deck_strip("Poop_Deck", -1.0, -0.76, 2, 2.35, 0.92, hull_mat, col)
    bx = -0.76 * LENGTH / 2
    box_obj("Poop_Front", (bx, 0, deck_z_at_x(bx, 2) + 1.8), (0.25, 2 * hull_half_width(-0.76) * 0.92, 1.25), mat=hull_mat, col=col)
    # Галерея окон по транцу (верхний ряд, с арочными верхами).
    wz = deck_z_at_x(-LENGTH / 2, 2) + 1.55
    for wi, wy in enumerate((-1.8, -1.08, -0.36, 0.36, 1.08, 1.8)):
        box_obj(f"SternGalleryWindow_{wi+1}", (-LENGTH / 2 - 0.95, wy, wz), (0.12, 0.5, 0.8), mat=glass, col=col)
        cyl_obj(f"SternGalleryArch_{wi+1}", (-LENGTH / 2 - 0.95, wy, wz + 0.4), 0.25, 0.12, rot_deg=(0, 90, 0), mat=glass, col=col, vertices=12)
    # Боковые окна галереи вдоль кормовой надстройки.
    for side, sign in (("Port", -1.0), ("Starboard", 1.0)):
        for wi, t in enumerate((-0.92, -0.82, -0.72)):
            z = deck_sheer_z(t, 2) + 1.55
            slope = (hull_surface_y(t, z + 0.4) - hull_surface_y(t, z - 0.4)) / 0.8
            tilt = -sign * math.degrees(math.atan(slope))
            p = _surface_point(t, z, sign, out=0.07)
            box_obj(f"SternSideWindow_{side}_{wi+1}", p, (0.55, 0.1, 0.7), rot_deg=(tilt, 0, 0), mat=glass, col=col)
    # Кормовые фонари по углам транца.
    lz = deck_z_at_x(-LENGTH / 2, 2) + 2.9
    for wi, wy in enumerate((-1.9, 1.9)):
        cyl_obj(f"SternLantern_{wi+1}", (-LENGTH / 2 - 0.9, wy, lz), 0.17, 0.38, mat=lantern_mat, col=col, vertices=8)
        cone_obj(f"SternLanternCap_{wi+1}", (-LENGTH / 2 - 0.9, wy, lz + 0.32), 0.24, 0.10, 0.28, mat=hull_mat, col=col, vertices=8)

def build_beakhead(col):
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    bz = deck_z_at_x(LENGTH * 0.47, 2) + 0.35
    box_obj("Beakhead_Platform", (LENGTH / 2 + 0.7, 0, bz), (2.8, 1.5, 0.18), rot_deg=(0, -12, 0), mat=wood_dark, col=col)
    cyl_obj("Beakhead_Rail_L", (LENGTH / 2 + 0.7, -0.7, bz + 0.55), 0.04, 2.6, rot_deg=(0, 78, 0), mat=wood_dark, col=col, vertices=8)
    cyl_obj("Beakhead_Rail_R", (LENGTH / 2 + 0.7, 0.7, bz + 0.55), 0.04, 2.6, rot_deg=(0, 78, 0), mat=wood_dark, col=col, vertices=8)
    bpy.ops.mesh.primitive_torus_add(major_radius=0.45, minor_radius=0.09, major_segments=18, minor_segments=8,
                                     location=(LENGTH / 2 + 1.5, 0, bz + 0.75))
    _finish(bpy.context.active_object, "Figurehead_Scroll", wood_dark, col, rot_deg=(0, 90, 0))

def build_ratlines(col):
    """Ванты с марсами: пары тросов от мачты к бортам + горизонтальные ступени."""
    rope = get_mat("Rope_Dark", (0.12, 0.10, 0.08), roughness=1.0)
    z2 = deck_sheer_z(0.0, 2)
    masts = [(LENGTH * 0.28, 13.5, "Fore"), (-LENGTH * 0.04, 18.0, "Main")]
    for mx, mh, mname in masts:
        top_z = z2 + mh * 0.95
        attach = (mx, 0.0, z2 + mh * 0.62)
        for side, sign in (("Port", -1.0), ("Starboard", 1.0)):
            rails = []
            for off in (1.7, -1.7):
                ax = mx + off
                rails.append((ax, sign * hull_half_width(ax / (LENGTH * 0.5)) * 1.05, deck_z_at_x(ax, 2) + 1.8))
            for ri, rp in enumerate(rails):
                beam_between(f"Shroud_{mname}_{side}_{ri}", attach, rp, 0.03, rope, col, vertices=6)
            for k in range(1, 10):
                f = k / 10.0
                pa = tuple(rails[0][j] + (attach[j] - rails[0][j]) * f for j in range(3))
                pb = tuple(rails[1][j] + (attach[j] - rails[1][j]) * f for j in range(3))
                beam_between(f"Ratline_{mname}_{side}_{k}", pa, pb, 0.018, rope, col, vertices=6)

def build_splintered_mast_tops(col):
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    z2 = deck_sheer_z(0.0, 2)
    spikes = [(0.30, 0.0, 0.75, 0, -24), (-0.25, 0.15, 0.6, 12, 20), (0.10, -0.30, 0.85, -24, -8),
              (-0.15, -0.20, 0.55, -16, 14), (0.20, 0.25, 0.7, 20, -16)]
    for mx, mh, mname in [(LENGTH * 0.28, 13.5, "Fore"), (-LENGTH * 0.04, 18.0, "Main")]:
        top = (mx, 0.0, z2 + mh * 0.95)
        for si, (dx, dy, dz, rx, ry) in enumerate(spikes):
            depth = dz * 2.2
            cone_obj(f"MastSplinter_{mname}_{si}", (top[0] + dx, top[1] + dy, top[2] + dz * 0.7),
                     0.055, 0.012, depth, rot_deg=(rx, ry, 0), mat=wood_dark, col=col, vertices=8)

def build_hull_damage(col):
    """Пробоина в борту по правому борту у миделя: тёмная вмятина + щепки + трещины-валы."""
    black = get_mat("Damage_Black", (0.03, 0.025, 0.02), roughness=1.0)
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    t = 0.10
    zc = deck_sheer_z(t, 1) + 0.55
    x = t * LENGTH * 0.5
    slope = (hull_surface_y(t, zc + 0.45) - hull_surface_y(t, zc - 0.45)) / 0.9
    tilt = -math.degrees(math.atan(slope))  # starboard sign=+1
    p = _surface_point(t, zc, 1.0, out=0.03)
    box_obj("HullDamage_Hole", p, (2.1, 0.16, 1.15), rot_deg=(tilt, 0, 0), mat=black, col=col)
    splinters = [(0.7, 0.5, 10, 35), (-0.8, 0.45, -15, -30), (0.2, 0.75, 55, 10), (-0.4, -0.5, 80, -20),
                 (0.9, -0.35, -45, 25), (-1.0, -0.1, 5, -40), (0.0, 0.65, 120, 45)]
    for si, (dx, dz, rz, ry) in enumerate(splinters):
        box_obj(f"HullDamage_Splinter_{si}", (p[0] + dx, p[1] + 0.22, p[2] + dz),
                (1.25, 0.09, 0.16), rot_deg=(tilt, ry, rz), mat=wood_dark, col=col)
    # Трещины-валы над и под пробоиной вдоль борта.
    for tag, dz in (("CrackTop", 0.95), ("CrackBottom", -0.85)):
        pts = []
        for tt in (t - 0.14, t - 0.05, t + 0.05, t + 0.15):
            pts.append(_surface_point(tt, deck_sheer_z(tt, 1) + 0.55 + dz, 1.0, out=0.06))
        for i in range(len(pts) - 1):
            beam_between(f"HullDamage_{tag}_{i}", pts[i], pts[i + 1], 0.045, black, col, vertices=6)

def build_bitts(col):
    wood_dark = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    for bi, bx in enumerate((-3.6, 2.6)):
        bz = deck_z_at_x(bx, 2)
        for sgn in (-1, 1):
            box_obj(f"Bitt_Post_{bi}_{sgn}", (bx, sgn * 0.85, bz + 0.5), (0.2, 0.2, 1.0), mat=wood_dark, col=col)
        box_obj(f"Bitt_Bar_{bi}", (bx, 0, bz + 0.92), (0.16, 1.9, 0.14), mat=wood_dark, col=col)

def main():
    clear_previous_blockout()
    col_ship = get_or_create_collection("Galleon_Blockout")
    col_ref = get_or_create_collection("Scale_Ref")

    build_decks(col_ship)
    build_hull_sides(col_ship)
    build_cannon_ports(col_ship)
    build_broken_masts(col_ship)
    build_scale_reference(col_ref)

    # V2-детали по референсу + материалы базовой геометрии.
    bowsprit_tip = build_bowsprit(col_ship)
    build_raised_decks(col_ship)
    build_railings(col_ship)
    build_cannons(col_ship)
    build_port_plates(col_ship)
    build_yards_sails_rigging(col_ship, bowsprit_tip)
    build_deck_furniture(col_ship)
    build_stern_details(col_ship)
    # V3 additions by concept sheet
    build_wales(col_ship)
    build_poops_and_gallery(col_ship)
    build_beakhead(col_ship)
    build_ratlines(col_ship)
    build_splintered_mast_tops(col_ship)
    build_hull_damage(col_ship)
    build_bitts(col_ship)
    deck_mat = get_mat("Wood_Deck", (0.52, 0.38, 0.24))
    hull_mat = get_mat("Wood_Hull", (0.36, 0.25, 0.16))
    dark_mat = get_mat("Wood_Dark", (0.25, 0.17, 0.11))
    for obj in col_ship.objects:
        if obj.name.startswith("Deck_") and hasattr(obj.data, "materials"):
            obj.data.materials.append(deck_mat)
        elif obj.name.startswith("Hull_") and hasattr(obj.data, "materials"):
            obj.data.materials.append(hull_mat)
        elif "Mast" in obj.name and hasattr(obj.data, "materials"):
            obj.data.materials.append(dark_mat)

    bpy.context.view_layer.update()
    print("Готово: блокаут галеона v2 построен.")

main()
