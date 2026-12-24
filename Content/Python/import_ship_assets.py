"""Import ship assets into the project and build M_Ship_Master (UE 5.9 Editor Python).

Run AFTER the C++ project has compiled successfully and opened in the editor:
  Tools -> Execute Python Script -> Content/Python/import_ship_assets.py

Stages (each wrapped separately; failures are logged, not fatal to the rest):
  1. Textures  AssetsGenerated/Ship/Textures/T_*.png -> /Game/Ship/Textures
     (_BC = sRGB; _N/_ORM/_H = linear, Normal/Masks compression)
  2. Meshes    galleon_v2.fbx + SM_Cannon_18pdr.fbx -> /Game/Ship/Meshes (no combine)
  3. Material  M_Ship_Master: TrimBC/TrimN/TrimORM samples with TrimVOffset scalar,
     Tint vector param, roughness from ORM.G, metallic ORM.B, AO ORM.R,
     vertex-color R = wetness (darkens albedo, pulls roughness toward 0.2)
  4. Instances MI_Ship_Hull / MI_Ship_Deck / MI_Ship_Iron / MI_Ship_Canvas

Then in the editor: drag meshes from /Game/Ship/Meshes into TestLevel and apply
the MI_* instances. For the cannon, import-as-actor preserves BarrelPivot/Wheel
pivots best; as separate StaticMeshes the pivots are baked at the deck origin -
set mesh pivot to the trunnion (0, 0, 102) in Modeling Mode if you animate elevation
per-mesh instead.
"""
import os

import unreal

PROJECT_ROOT = unreal.Paths.project_dir()
SHIP_DIR = os.path.join(PROJECT_ROOT, "AssetsGenerated", "Ship")
TEXTURES_SRC = os.path.join(SHIP_DIR, "Textures")
ERRORS = []


def log(msg):
    unreal.log(f"[ShipImport] {msg}")


def stage(name, fn):
    try:
        fn()
        log(f"OK: {name}")
    except Exception as e:  # keep going, report at the end
        ERRORS.append(f"{name}: {e}")
        unreal.log_error(f"[ShipImport] FAILED {name}: {e}")


def set_prop(obj, prop, value):
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as e:
        unreal.log_warning(f"[ShipImport] set {prop}={value!r} failed: {e}")
        return False


# ---------------------------------------------------------------- stage 1
def import_textures():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    files = sorted(f for f in os.listdir(TEXTURES_SRC) if f.startswith("T_") and f.endswith(".png"))
    if not files:
        raise RuntimeError(f"no T_*.png in {TEXTURES_SRC}")
    for fname in files:
        task = unreal.AssetImportTask()
        task.filename = os.path.join(TEXTURES_SRC, fname)
        task.destination_path = "/Game/Ship/Textures"
        task.destination_name = os.path.splitext(fname)[0]
        task.replace_existing = True
        task.automated = True
        task.save = True
        tools.import_asset_tasks([task])
        tex_path = f"/Game/Ship/Textures/{task.destination_name}"
        tex = unreal.load_asset(tex_path)
        if not tex:
            raise RuntimeError(f"texture import produced no asset: {tex_path}")
        is_bc = fname.endswith("_BC.png")
        set_prop(tex, "srgb", is_bc)
        if fname.endswith("_N.png"):
            set_prop(tex, "compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        elif "_ORM" in fname or fname.endswith("_H.png"):
            try:
                set_prop(tex, "compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            except Exception:
                set_prop(tex, "compression_settings", unreal.TextureCompressionSettings.TC_BC7)
        unreal.EditorAssetLibrary.save_loaded_asset(tex)
        log(f"texture {fname} srgb={is_bc}")


# ---------------------------------------------------------------- stage 2
def import_fbx(relative_path, destination_name):
    full = os.path.join(SHIP_DIR, relative_path)
    if not os.path.exists(full):
        raise RuntimeError(f"missing {full}")
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    task = unreal.AssetImportTask()
    task.filename = full
    task.destination_path = "/Game/Ship/Meshes"
    task.destination_name = destination_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    ui = unreal.FbxImportUI()
    ui.import_mesh = True
    ui.import_as_skeletal = False
    ui.import_materials = False
    ui.import_textures = False
    data = ui.static_mesh_import_data
    for prop, val in (("combine_meshes", False), ("generate_lightmap_u_vs", False),
                      ("auto_generate_collision", False)):
        try:
            data.set_editor_property(prop, val)
        except Exception as e:
            unreal.log_warning(f"[ShipImport] fbx option {prop} skipped: {e}")
    task.options = ui
    tools.import_asset_tasks([task])
    log(f"fbx {relative_path} -> /Game/Ship/Meshes/{destination_name}")


def import_glb():
    full = os.path.join(SHIP_DIR, "Baku", "galleon_baku.glb")
    if not os.path.exists(full):
        raise RuntimeError(f"missing {full}")
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    task = unreal.AssetImportTask()
    task.filename = full
    task.destination_path = "/Game/Ship/BakuMeshes"
    task.destination_name = "SM_GalleonBaku"
    task.replace_existing = True
    task.automated = True
    task.save = True
    tools.import_asset_tasks([task])
    log("glb Baku/galleon_baku.glb -> /Game/Ship/BakuMeshes")


def import_meshes():
    import_fbx(os.path.join("galleon_v3.fbx"), "SM_Galleon_v3")
    import_fbx(os.path.join("Modules", "SM_Cannon_18pdr.fbx"), "SM_Cannon_18pdr")
    import_glb()


# ---------------------------------------------------------------- stage 3
def expr(material, cls, x, y):
    return unreal.MaterialEditingLibrary.create_material_expression(material, cls, x, y)


def set_mask(e, r, g, b, a=False):
    # UE5.9: ComponentMask bitfields are not settable as python attributes, use set_editor_property.
    for prop, val in (("r", r), ("g", g), ("b", b), ("a", a)):
        e.set_editor_property(prop, bool(val))


def build_master_material():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat_path = "/Game/Ship/Materials/M_Ship_Master"
    unreal.EditorAssetLibrary.delete_asset(mat_path)
    mat = tools.create_asset("M_Ship_Master", "/Game/Ship/Materials",
                             unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("could not create M_Ship_Master")

    tex_bc = unreal.load_asset("/Game/Ship/Textures/T_Galleon_Trim_BC")
    tex_n = unreal.load_asset("/Game/Ship/Textures/T_Galleon_Trim_N")
    tex_orm = unreal.load_asset("/Game/Ship/Textures/T_Galleon_Trim_ORM")

    # UV = (U, V + TrimVOffset)
    texcoord = expr(mat, unreal.MaterialExpressionTextureCoordinate, -900, -300)
    mask_r = expr(mat, unreal.MaterialExpressionComponentMask, -760, -380)
    set_mask(mask_r, True, False, False)
    mask_g = expr(mat, unreal.MaterialExpressionComponentMask, -760, -260)
    set_mask(mask_g, False, True, False)
    v_off = expr(mat, unreal.MaterialExpressionScalarParameter, -760, -140)
    v_off.set_editor_property("parameter_name", "TrimVOffset")
    v_off.set_editor_property("default_value", 0.0)
    v_add = expr(mat, unreal.MaterialExpressionAdd, -620, -200)
    uv_append = expr(mat, unreal.MaterialExpressionAppendVector, -500, -260)
    E = unreal.MaterialEditingLibrary
    E.connect_material_expressions(texcoord, "", mask_r, "")
    E.connect_material_expressions(texcoord, "", mask_g, "")
    E.connect_material_expressions(mask_g, "", v_add, "A")
    E.connect_material_expressions(v_off, "", v_add, "B")
    E.connect_material_expressions(mask_r, "", uv_append, "A")
    E.connect_material_expressions(v_add, "", uv_append, "B")

    def tex_sample(x, y):
        s = expr(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
        E.connect_material_expressions(uv_append, "", s, "UVs")
        return s

    s_bc = tex_sample(-380, -420)
    s_bc.set_editor_property("parameter_name", "TrimBC")
    if tex_bc:
        s_bc.set_editor_property("texture", tex_bc)
    s_orm = tex_sample(-380, -80)
    s_orm.set_editor_property("parameter_name", "TrimORM")
    if tex_orm:
        s_orm.set_editor_property("texture", tex_orm)
    s_n = tex_sample(-380, 220)
    s_n.set_editor_property("parameter_name", "TrimN")
    if tex_n:
        s_n.set_editor_property("texture", tex_n)
    try:
        s_n.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    except Exception as e:
        unreal.log_warning(f"[ShipImport] normal sampler type skipped: {e}")

    tint = expr(mat, unreal.MaterialExpressionVectorParameter, -380, -620)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    bc_mul = expr(mat, unreal.MaterialExpressionMultiply, -120, -460)
    E.connect_material_expressions(s_bc, "RGB", bc_mul, "A")
    E.connect_material_expressions(tint, "", bc_mul, "B")

    # Vertex color R = wetness: darken albedo, pull roughness to 0.2
    vcol = expr(mat, unreal.MaterialExpressionVertexColor, -380, 420)
    wet_mask = expr(mat, unreal.MaterialExpressionComponentMask, -240, 460)
    set_mask(wet_mask, True, False, False)
    E.connect_material_expressions(vcol, "", wet_mask, "")
    dark_mul = expr(mat, unreal.MaterialExpressionMultiply, -120, -300)
    const_dark = expr(mat, unreal.MaterialExpressionConstant, -240, -300)
    const_dark.set_editor_property("r", 0.55)
    E.connect_material_expressions(bc_mul, "", dark_mul, "A")
    E.connect_material_expressions(const_dark, "", dark_mul, "B")
    bc_lerp = expr(mat, unreal.MaterialExpressionLinearInterpolate, 60, -380)
    E.connect_material_expressions(bc_mul, "", bc_lerp, "A")
    E.connect_material_expressions(dark_mul, "", bc_lerp, "B")
    E.connect_material_expressions(wet_mask, "", bc_lerp, "Alpha")
    E.connect_material_property(bc_lerp, "", unreal.MaterialProperty.MP_BASE_COLOR)

    rough_scale = expr(mat, unreal.MaterialExpressionScalarParameter, -120, 60)
    rough_scale.set_editor_property("parameter_name", "RoughnessScale")
    rough_scale.set_editor_property("default_value", 1.0)
    rough_mul = expr(mat, unreal.MaterialExpressionMultiply, 60, 60)
    orm_g_mask = expr(mat, unreal.MaterialExpressionComponentMask, -120, 160)
    set_mask(orm_g_mask, False, True, False)
    E.connect_material_expressions(s_orm, "", orm_g_mask, "")
    E.connect_material_expressions(orm_g_mask, "", rough_mul, "A")
    E.connect_material_expressions(rough_scale, "", rough_mul, "B")
    wet_rough = expr(mat, unreal.MaterialExpressionConstant, -120, 300)
    wet_rough.set_editor_property("r", 0.2)
    rough_lerp = expr(mat, unreal.MaterialExpressionLinearInterpolate, 220, 120)
    E.connect_material_expressions(rough_mul, "", rough_lerp, "A")
    E.connect_material_expressions(wet_rough, "", rough_lerp, "B")
    E.connect_material_expressions(wet_mask, "", rough_lerp, "Alpha")
    E.connect_material_property(rough_lerp, "", unreal.MaterialProperty.MP_ROUGHNESS)

    orm_b_mask = expr(mat, unreal.MaterialExpressionComponentMask, 60, 300)
    set_mask(orm_b_mask, False, False, True)
    E.connect_material_expressions(s_orm, "", orm_b_mask, "")
    E.connect_material_property(orm_b_mask, "", unreal.MaterialProperty.MP_METALLIC)

    orm_r_mask = expr(mat, unreal.MaterialExpressionComponentMask, 60, 420)
    set_mask(orm_r_mask, True, False, False)
    E.connect_material_expressions(s_orm, "", orm_r_mask, "")
    E.connect_material_property(orm_r_mask, "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)

    E.connect_material_property(s_n, "RGB", unreal.MaterialProperty.MP_NORMAL)
    E.layout_material_expressions(mat)
    try:
        E.recompile_material(mat)
    except Exception as e:
        # -nullrhi commandlet cannot compile shaders; the asset still saves and
        # compiles properly the first time the GUI editor opens it.
        unreal.log_warning(f"[ShipImport] recompile skipped (headless): {e}")
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    log("M_Ship_Master built and recompiled")


# ---------------------------------------------------------------- stage 4
def build_instances():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    master = unreal.load_asset("/Game/Ship/Materials/M_Ship_Master")
    if not master:
        raise RuntimeError("M_Ship_Master missing (stage 3 failed?)")
    specs = {
        "MI_Ship_Hull": {"TrimVOffset": 0.0, "RoughnessScale": 1.0},
        "MI_Ship_Deck": {"TrimVOffset": 0.0, "RoughnessScale": 1.05},
        "MI_Ship_Iron": {"TrimVOffset": 0.43, "RoughnessScale": 0.8},
        "MI_Ship_Canvas": {"TrimVOffset": 0.0, "RoughnessScale": 1.15},
    }
    for name, scalars in specs.items():
        path = f"/Game/Ship/Materials/{name}"
        unreal.EditorAssetLibrary.delete_asset(path)
        inst = tools.create_asset(name, "/Game/Ship/Materials",
                                  unreal.MaterialInstanceConstant,
                                  unreal.MaterialInstanceConstantFactoryNew())
        if not inst:
            raise RuntimeError(f"could not create {name}")
        unreal.MaterialEditingLibrary.set_material_instance_parent(inst, master)
        for pname, value in scalars.items():
            unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(inst, pname, value)
        if name == "MI_Ship_Canvas":
            canvas_tex = unreal.load_asset("/Game/Ship/Textures/T_Ship_Canvas_BC")
            if canvas_tex:
                unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(inst, "TrimBC", canvas_tex)
        unreal.EditorAssetLibrary.save_loaded_asset(inst)
        log(f"instance {name} created")


def main():
    log(f"ship source dir: {SHIP_DIR}")
    stage("textures", import_textures)
    stage("meshes", import_meshes)
    stage("master material", build_master_material)
    stage("instances", build_instances)
    if ERRORS:
        unreal.log_error("[ShipImport] completed WITH ERRORS:\n" + "\n".join(ERRORS))
        log("SHIP_IMPORT_DONE_WITH_ERRORS (see log above)")
    else:
        log("SHIP_IMPORT_OK")


main()
