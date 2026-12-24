import math
import bpy
from mathutils import Vector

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
        profile = math.cos((at ** 1.2) * (math.pi / 2.0))
        taper = 1.0 - 0.22 * (at ** 1.8)
    return max(0.35, (BEAM * 0.5) * profile * taper)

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
                z = base_z + frac * (z_top - base_z)
                # Развал борта наружу кверху
                flare = 1.0 + 0.16 * frac
                y = sign * hw * flare
                verts.append((x, y, z))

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

def main():
    clear_previous_blockout()
    col_ship = get_or_create_collection("Galleon_Blockout")
    col_ref = get_or_create_collection("Scale_Ref")

    build_decks(col_ship)
    build_hull_sides(col_ship)
    build_cannon_ports(col_ship)
    build_broken_masts(col_ship)
    build_scale_reference(col_ref)

    bpy.context.view_layer.update()
    print("Готово: блокаут галеона построен.")

main()
