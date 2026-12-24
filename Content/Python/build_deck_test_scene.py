r"""Deck test scene: /Game/Maps/DeckTestLevel with ShipDeckModule + DeckHatch + cannon.

Run after import_ship_assets.py (needs /Game/Ship/Textures and /Game/Ship/Meshes):
  UnrealEditor-Cmd <uproject> -run=PythonScript -script=build_deck_test_scene.py

Creates materials M_DeckPlanksGemini / M_DeckGrateGemini from the Gemini-generated
textures, spawns the deck module (floor top at Z=0), a hatch interactable, the
SM_Cannon_18pdr meshes assembled at one spot, crates, PlayerStart, lights.
Sets WorldSettings default game mode to FPSGameMode and saves the level.
"""
import unreal

LEVEL_PATH = "/Game/Maps/DeckTestLevel"
MAT_DIR = "/Game/Ship/Materials"
TEX_DIR = "/Game/Ship/Textures"


def set_mask(e, r, g, b, a=False):
    for prop, val in (("r", r), ("g", g), ("b", b), ("a", a)):
        e.set_editor_property(prop, bool(val))


def make_textured_material(name, base_name, tiling_u, tiling_v):
    path = f"{MAT_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(f"could not create material {name}")
    E = unreal.MaterialEditingLibrary

    def expr(cls, x, y):
        return E.create_material_expression(mat, cls, x, y)

    texcoord = expr(unreal.MaterialExpressionTextureCoordinate, -700, 0)
    for prop, val in (("u_tiling", tiling_u), ("v_tiling", tiling_v)):
        try:
            texcoord.set_editor_property(prop, float(val))
        except Exception as e:
            unreal.log_warning(f"[DeckTest] texcoord {prop}: {e}")

    def sample(tex_name, x, y, sampler=None):
        s = expr(unreal.MaterialExpressionTextureSampleParameter2D, x, y)
        s.set_editor_property("parameter_name", tex_name)
        tex = unreal.load_asset(f"{TEX_DIR}/{tex_name}")
        if tex:
            s.set_editor_property("texture", tex)
        if sampler:
            try:
                s.set_editor_property("sampler_type", sampler)
            except Exception as e:
                unreal.log_warning(f"[DeckTest] sampler {tex_name}: {e}")
        E.connect_material_expressions(texcoord, "", s, "UVs")
        return s

    s_bc = sample(f"{base_name}_BC", -500, -200)
    E.connect_material_property(s_bc, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    s_orm = sample(f"{base_name}_ORM", -500, 60)
    for chan, prop, pname in (("r", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION, "AO"),
                              ("g", unreal.MaterialProperty.MP_ROUGHNESS, "Rough"),
                              ("b", unreal.MaterialProperty.MP_METALLIC, "Metal")):
        m = expr(unreal.MaterialExpressionComponentMask, -260, 40 + len(pname) * 40)
        set_mask(m, chan == "r", chan == "g", chan == "b")
        E.connect_material_expressions(s_orm, "", m, "")
        E.connect_material_property(m, "", prop)
    s_n = sample(f"{base_name}_N", -500, 320, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    E.connect_material_property(s_n, "RGB", unreal.MaterialProperty.MP_NORMAL)
    E.layout_material_expressions(mat)
    try:
        E.recompile_material(mat)
    except Exception as e:
        unreal.log_warning(f"[DeckTest] recompile {name} skipped (headless): {e}")
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log(f"[DeckTest] material {name} built")
    return mat


def make_water_material():
    path = f"{MAT_DIR}/M_HoldWater"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset("M_HoldWater", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    E = unreal.MaterialEditingLibrary
    try:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    except Exception as e:
        unreal.log_warning(f"[DeckTest] water blend mode: {e}")
    color = E.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, 0)
    try:
        color.set_editor_property("constant", unreal.LinearColor(0.04, 0.14, 0.16, 1.0))
    except Exception as e:
        unreal.log_warning(f"[DeckTest] water color: {e}")
    E.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    opacity = E.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 160)
    try:
        opacity.set_editor_property("r", 0.72)
    except Exception as e:
        unreal.log_warning(f"[DeckTest] water opacity: {e}")
    E.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    E.layout_material_expressions(mat)
    try:
        E.recompile_material(mat)
    except Exception as e:
        unreal.log_warning(f"[DeckTest] water recompile skipped (headless): {e}")
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def make_plain_material(name, rgb):
    path = f"{MAT_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    E = unreal.MaterialEditingLibrary
    color = E.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, 0)
    try:
        color.set_editor_property("constant", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    except Exception as e:
        unreal.log_warning(f"[DeckTest] plain color {name}: {e}")
    E.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    E.layout_material_expressions(mat)
    try:
        E.recompile_material(mat)
    except Exception as e:
        unreal.log_warning(f"[DeckTest] plain recompile {name} skipped (headless): {e}")
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def make_terrain_material():
    """Seabed / island ground: noise-blended wet sand and dark rock, matte."""
    name = "M_Seabed"
    path = f"{MAT_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    E = unreal.MaterialEditingLibrary
    try:
        noise = E.create_material_expression(mat, unreal.MaterialExpressionNoise, -820, -40)
        for prop, val in (("scale", 0.0006), ("levels", 3), ("output_min", 0.0), ("output_max", 1.0), ("level_scale", 2.0)):
            try:
                noise.set_editor_property(prop, val)
            except Exception as e:
                unreal.log_warning(f"[DeckTest] seabed noise {prop}: {e}")
        sand = E.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -820, -280)
        sand.set_editor_property("constant", unreal.LinearColor(0.34, 0.28, 0.19, 1.0))
        rock = E.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -820, 160)
        rock.set_editor_property("constant", unreal.LinearColor(0.075, 0.07, 0.062, 1.0))
        lerp = E.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -480, -40)
        E.connect_material_expressions(rock, "", lerp, "A")
        E.connect_material_expressions(sand, "", lerp, "B")
        E.connect_material_expressions(noise, "", lerp, "Alpha")
        E.connect_material_property(lerp, "", unreal.MaterialProperty.MP_BASE_COLOR)
        rough = E.create_material_expression(mat, unreal.MaterialExpressionConstant, -480, 140)
        rough.set_editor_property("r", 0.86)
        E.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
        spec = E.create_material_expression(mat, unreal.MaterialExpressionConstant, -480, 240)
        spec.set_editor_property("r", 0.25)
        E.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)
    except Exception as e:
        unreal.log_warning(f"[DeckTest] seabed material graph fallback: {e}")
        color = E.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, 0)
        color.set_editor_property("constant", unreal.LinearColor(0.2, 0.17, 0.12, 1.0))
        E.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    E.layout_material_expressions(mat)
    try:
        E.recompile_material(mat)
    except Exception as e:
        unreal.log_warning(f"[DeckTest] recompile {name} skipped: {e}")
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log(f"[DeckTest] material {name} built")
    return mat


def build_seabed_landscape():
    """Real UE Landscape (ALandscape) under the sea, so the Water plugin gets terrain depth:
    4 x 4 km seabed - shallow shelf around the ship, deep basin, reef shoals and a rocky island
    ~360 m ahead of the bow rising ~12 m above the waterline.

    Heights are precomputed by Tools/gen_seabed_heightmap.py (system Python + numpy) into
    Content/Python/Data/seabed_heightmap.f64 (raw little-endian float64, row-major, cm) because
    Unreal's commandlet Python has no numpy. Layout here must match that generator:
    16 components x 1 section x 63 quads = 1009 verts per axis, quad 400 cm, Z scale 10 cm.
    """
    import array
    import os

    lss = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    if not lss:
        unreal.log_warning("[DeckTest] terrain skipped: LandscapeEditorSubsystem unavailable")
        return None

    comps, sections, quads, quad_size = 16, 1, 63, 400.0
    resolution = comps * sections * quads + 1          # 1009 vertices per axis
    side = comps * quads * quad_size                   # 403,200 cm = 4.03 km (covers the 4 km ocean)
    z_center, z_scale = -1000.0, 10.0                  # representable Z: z_center +/- 256 * z_scale
    sea_z = -570.0
    need = resolution * resolution

    data_path = os.path.join(unreal.Paths.project_content_dir(), "Python", "Data", "seabed_heightmap.f64")
    if not os.path.isfile(data_path):
        unreal.log_warning(f"[DeckTest] terrain skipped: {data_path} missing (run Tools/gen_seabed_heightmap.py)")
        return None
    heights = array.array("d")
    with open(data_path, "rb") as f:
        heights.fromfile(f, need)
    if len(heights) != need:
        unreal.log_warning(f"[DeckTest] terrain skipped: heightmap has {len(heights)} values, need {need}")
        return None
    hmin, hmax = min(heights), max(heights)

    try:
        mat = make_terrain_material()
    except Exception as e:
        unreal.log_warning(f"[DeckTest] seabed material failed: {e}")
        mat = None

    land = lss.create_landscape(unreal.Vector(0.0, 0.0, z_center), unreal.Rotator(0.0, 0.0, 0.0),
                                unreal.Vector(quad_size, quad_size, z_scale), unreal.IntPoint(comps, comps),
                                sections, quads, mat, 2)
    if not land:
        unreal.log_warning("[DeckTest] create_landscape returned None")
        return None
    try:
        land.set_actor_label("Landscape_Seabed")
    except Exception:
        pass
    lss.set_heightmap_data(land, "Layer", heights.tolist())
    res = lss.get_landscape_resolution(land)
    unreal.log(f"[DeckTest] seabed landscape built: {side / 100:.0f}x{side / 100:.0f} m, {res.x}x{res.y} verts, "
               f"Z [{hmin:.0f} .. {hmax:.0f}] cm, sea at {sea_z:.0f}")
    return land


def ensure_clean_level():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL_PATH):
        if not unreal.EditorLevelLibrary.load_level(LEVEL_PATH):
            raise RuntimeError(f"failed to load {LEVEL_PATH}")
        # Landscapes have dedicated deletion (components / edit layers / proxies).
        try:
            lss = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
            if lss:
                for old_land in lss.get_landscapes():
                    lss.delete_landscape(old_land)
        except Exception as e:
            unreal.log_warning(f"[DeckTest] landscape cleanup: {e}")
        sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        for a in unreal.EditorLevelLibrary.get_all_level_actors():
            if not isinstance(a, unreal.WorldSettings):
                sub.destroy_actor(a)
    else:
        les.new_level(LEVEL_PATH)


def spawn(cls, label, loc, rot=None):
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = sub.spawn_actor_from_class(cls, unreal.Vector(*loc), rot or unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    return actor


def find_comp(actor, comp_name):
    for c in actor.get_components_by_class(unreal.StaticMeshComponent):
        if c.get_name() == comp_name:
            return c
    return None


def main():
    ensure_clean_level()

    deck_mat = make_textured_material("M_DeckPlanksGemini", "T_Ship_DeckPlanks_Gemini", 6, 4)
    grate_mat = make_textured_material("M_DeckGrateGemini", "T_Ship_DeckGrate", 2, 2)
    baku_mats = {
        "hull": make_textured_material("M_HullTarredOakGemini", "T_Ship_HullTarredOak", 1, 1),
        "hold": make_textured_material("M_HoldDampOakGemini", "T_Ship_HoldDampOak", 2, 2),
        "burnt": make_textured_material("M_WoodBurntGemini", "T_Ship_WoodBurntDamaged", 1, 1),
        "iron": make_textured_material("M_CannonIronGemini", "T_Ship_CannonIron", 2, 1),
        "sail": make_textured_material("M_SailclothTornGemini", "T_Ship_SailclothTorn", 2, 2),
        "deckplanar": make_textured_material("M_BakuDeckGemini", "T_Ship_DeckPlanks_Gemini", 1, 1),
        "wood_dark": make_textured_material("M_WoodTarredGemini", "T_Ship_WoodTarred", 2, 2),
        "wood_light": make_textured_material("M_WoodWeatheredGemini", "T_Ship_WoodWeathered", 2, 2),
        "iron_rusty": make_textured_material("M_IronRustyGemini", "T_Ship_IronRusty", 1, 1),
        "canvas": make_textured_material("M_CanvasGemini", "T_Ship_Canvas", 2, 2),
    }
    hull_inst = unreal.load_asset(f"{MAT_DIR}/MI_Ship_Hull")
    iron_inst = unreal.load_asset(f"{MAT_DIR}/MI_Ship_Iron")

    # The real galleon deck (Deck_Weather from galleon_v2, top at world Z=0) is the walking
    # surface: the old 20x12 m ShipDeckModule stand-in floor is no longer spawned. Station
    # anchors below are in the same frame as before (weather deck top Z=0, X forward to the bow,
    # ship at (0,0,-570)). Ship-local layout (UE cm): quarterdeck front x=-1330, main companionway
    # x 478..742 (y +-110), forecastle front x=1460, real hold floor Z=-535, gun deck Z=-265,
    # quarter/forecastle decks Z=+250, poop Z=+495.

    # Hatch interactable on the weather deck (starboard side, between the lifeboat and the lazaret).
    hatch_cls = unreal.load_class(None, "/Script/FPSGame.DeckHatch")
    hatch = spawn(hatch_cls, "DeckHatch_Test", (-640, -435, 0))
    if hull_inst:
        hatch.set_editor_property("wood_material", hull_inst)
    hatch.set_editor_property("grate_material", grate_mat)
    lid = find_comp(hatch, "LidMesh")
    if lid:
        lid.set_material(0, grate_mat)

    # Flood prototype (Salt & Oak stage 1): trough + breach repair chain + hand pump.
    water_mat = make_water_material()

    # Real UE Landscape under the sea, created before the Water plugin actors so they pick up the
    # terrain depth on spawn: seabed shelf/basin, reef shoals and a rocky island ahead of the bow.
    seabed = build_seabed_landscape()
    if seabed:
        unreal.log(f"[DeckTest] terrain placed: {seabed.get_name()}")

    # Sea around the galleon: built-in Water plugin (AWaterZone + AWaterBodyOcean) at the ship's
    # waterline (weather deck Z=0, sea at Z=-570). The ocean renders the surface, waves and the
    # underwater post process; the gameplay swim column below follows its surface height.
    # The water fills the whole world of the slice: 4 x 4 km of open sea around the ship.
    sea_extent = 400000.0
    water_zone_cls = unreal.load_class(None, "/Script/Water.WaterZone")
    ocean_cls = unreal.load_class(None, "/Script/Water.WaterBodyOcean")
    ocean_mat = unreal.load_asset("/Water/Materials/WaterSurface/Water_Material_Ocean")
    underwater_mat = unreal.load_asset("/Water/Materials/PostProcessing/MI_UnderWater_PostProcess_Volume_Custom")
    if not underwater_mat:
        unreal.log_warning("[DeckTest] underwater post process material asset not found")
    wzone = spawn(water_zone_cls, "WaterZone_Sea", (0, 0, -570)) if water_zone_cls else None
    if wzone:
        wzone.set_editor_property("zone_extent", unreal.Vector2D(sea_extent, sea_extent))
        try:
            wzone.set_editor_property("render_target_resolution", unreal.IntPoint(1024, 1024))
        except Exception as e:
            unreal.log_warning(f"[DeckTest] water zone resolution: {e}")
    ocean = spawn(ocean_cls, "WaterBodyOcean_Sea", (0, 0, -570)) if ocean_cls else None
    if ocean:
        ocean_comp = ocean.get_component_by_class(unreal.WaterBodyOceanComponent)
        if ocean_comp:
            for prop, val in (("ocean_extents", unreal.Vector2D(sea_extent, sea_extent)),
                              ("water_material", ocean_mat),
                              ("underwater_post_process_material", underwater_mat),
                              ("collision_extents", unreal.Vector(sea_extent, sea_extent, 1000.0))):
                try:
                    ocean_comp.set_editor_property(prop, val)
                except Exception as e:
                    unreal.log_warning(f"[DeckTest] ocean {prop}: {e}")
        # Ocean waves (GerstnerWaves_Ocean) cannot be assigned from Python (class-typed property);
        # ASwimZone::BeginPlay assigns them at runtime.
        unreal.log(f"[DeckTest] built-in water placed (WaterZone + WaterBodyOcean, surface Z=-570, {sea_extent / 100:.0f}x{sea_extent / 100:.0f} m)")
    else:
        unreal.log_warning("[DeckTest] Water plugin classes not found - is the Water plugin enabled?")

    # Gameplay swim column: surface height comes from the ocean above; entering the column
    # switches the pawn to CharacterMovement swimming.
    swim_cls = unreal.load_class(None, "/Script/FPSGame.SwimZone")
    sea = spawn(swim_cls, "SwimZone_Sea", (0, 0, -570))
    sea.set_editor_property("half_extent", unreal.Vector2D(sea_extent * 0.5, sea_extent * 0.5))
    sea.set_editor_property("depth", 4000.0)
    sea.set_editor_property("fluid_friction", 0.3)
    sea.set_editor_property("terminal_velocity", 600.0)
    if ocean:
        sea.set_editor_property("water_body_actor", ocean)
    unreal.log("[DeckTest] swim column placed (follows WaterBodyOcean surface)")

    # Hold flooding prototype trough along the starboard (-Y) waist: 8.0 x 3.6 m, x 40..840,
    # y -590..-230, leaving the centre lane (y -230..+71) clear between it and the lazaret wall.
    flood_cls = unreal.load_class(None, "/Script/FPSGame.HoldFloodSystem")
    flood = spawn(flood_cls, "HoldFloodSystem_Test", (440, -410, 0))
    flood.set_editor_property("water_material", water_mat)
    flood.set_editor_property("storm_intensity", 0.6)
    wcomp = find_comp(flood, "WaterPlane")
    if wcomp:
        wcomp.set_material(0, water_mat)
    breach_cls = unreal.load_class(None, "/Script/FPSGame.BreachRepairPoint")
    breach = spawn(breach_cls, "BreachRepair_Test", (440, -230, 0))
    breach.set_editor_property("flood_system", flood)
    breach.set_editor_property("damaged_wood_material", baku_mats["burnt"])
    breach.set_editor_property("wood_material", baku_mats["deckplanar"])
    pump_cls = unreal.load_class(None, "/Script/FPSGame.HandPump")
    pump = spawn(pump_cls, "HandPump_Test", (290, -340, 0))
    pump.set_editor_property("flood_system", flood)
    if hull_inst:
        pump.set_editor_property("wood_material", hull_inst)
    unreal.log("[DeckTest] flood prototype placed (V=450 start, breach+pump, starboard waist x40..840 y-590..-230)")

    # Lazaret corner (Salt & Oak intro scene): partition walls, jammed door, Henrik, props.
    skin_mat = make_plain_material("M_HenrikSkin", (0.55, 0.38, 0.26))
    coat_mat = make_plain_material("M_HenrikCoat", (0.05, 0.06, 0.09))
    bandage_clean = make_plain_material("M_BandageClean", (0.75, 0.72, 0.64))
    bandage_wet = make_plain_material("M_BandageWet", (0.35, 0.22, 0.16))
    rope_mat = make_plain_material("M_RopeHemp", (0.42, 0.33, 0.2))
    cube_mesh = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
    cyl_mesh = unreal.load_object(None, "/Engine/BasicShapes/Cylinder.Cylinder")

    def box_actor(label, loc, scale, mat, rot=None):
        a = spawn(unreal.StaticMeshActor, label, loc, rot)
        a.set_actor_scale3d(unreal.Vector(*scale))
        comp = a.get_component_by_class(unreal.StaticMeshComponent)
        comp.set_static_mesh(cube_mesh)
        if mat:
            comp.set_material(0, mat)
        return a

    # Lazaret alcove on the port (+Y) waist of the new deck: x -262..+95, y 80..430, open to the
    # east, door in the south wall (gap x -132..-47). The v2 lifeboat sits on the old spot, so the
    # intro corner moved +3.6 m forward; entrance now faces the centre lane.
    box_actor("Lazaret_WallBack", (-260, 255, 110), (0.18, 3.6, 2.2), hull_inst)
    box_actor("Lazaret_WallNorth", (-85, 430, 110), (3.6, 0.18, 2.2), hull_inst)
    box_actor("Lazaret_WallFrontW", (-197, 80, 110), (1.3, 0.18, 2.2), hull_inst)
    box_actor("Lazaret_WallFrontE", (18, 80, 110), (1.3, 0.18, 2.2), hull_inst)
    box_actor("Lazaret_Bunk", (-215, 190, 28), (0.9, 2.0, 0.55), hull_inst)
    chart_rot = unreal.Rotator(0, 0, 0)
    try:
        chart_rot.yaw = 20.0
    except Exception:
        pass
    box_actor("Lazaret_Chart", (-70, 280, 4), (1.5, 1.1, 0.06), baku_mats["sail"], chart_rot)
    box_actor("Lazaret_ToolCrate", (-210, 388, 25), (0.7, 0.5, 0.5), hull_inst)
    bucket = spawn(unreal.StaticMeshActor, "Lazaret_Bucket", (65, 170, 20))
    bucket.set_actor_scale3d(unreal.Vector(0.5, 0.5, 0.4))
    bcomp = bucket.get_component_by_class(unreal.StaticMeshComponent)
    bcomp.set_static_mesh(cyl_mesh)
    if hull_inst:
        bcomp.set_material(0, hull_inst)

    door_cls = unreal.load_class(None, "/Script/FPSGame.LazaretDoor")
    laz_door = spawn(door_cls, "LazaretDoor_Test", (-45, 80, 0))
    laz_door.set_editor_property("wood_material", hull_inst)
    if iron_inst:
        laz_door.set_editor_property("iron_material", iron_inst)

    henrik_cls = unreal.load_class(None, "/Script/FPSGame.NavigatorHenrik")
    henrik = spawn(henrik_cls, "Henrik_Test", (-205, 325, 0))
    try:
        hr = unreal.Rotator(0, 0, 0)
        hr.yaw = -65.0
        henrik.set_actor_rotation(hr, False)
    except Exception as e:
        unreal.log_warning(f"[DeckTest] henrik rotation: {e}")
    henrik.set_editor_property("skin_material", skin_mat)
    henrik.set_editor_property("coat_material", coat_mat)
    henrik.set_editor_property("bandage_clean_material", bandage_clean)
    henrik.set_editor_property("bandage_wet_material", bandage_wet)
    if iron_inst:
        henrik.set_editor_property("iron_material", iron_inst)
    unreal.log("[DeckTest] lazaret corner placed (door + Henrik)")

    # Survival stations: water barrel + bedroll (diegetic needs, no HUD numbers).
    barrel_cls = unreal.load_class(None, "/Script/FPSGame.WaterBarrel")
    barrel = spawn(barrel_cls, "WaterBarrel_Test", (-640, -40, 0))
    if hull_inst:
        barrel.set_editor_property("wood_material", hull_inst)
    barrel.set_editor_property("water_material", water_mat)
    bedroll_cls = unreal.load_class(None, "/Script/FPSGame.BedRoll")
    bedroll = spawn(bedroll_cls, "BedRoll_Test", (-30, 155, 0))
    bedroll.set_editor_property("cloth_material", baku_mats["sail"])
    unreal.log("[DeckTest] survival stations placed (barrel + bedroll)")

    # Galley prep mini-game (cutting board on the forecastle galley table, deck Z=+250).
    prep_table_cls = unreal.load_class(None, "/Script/FPSGame.GalleyPrepTable")
    if prep_table_cls:
        prep_table = spawn(prep_table_cls, "GalleyPrepTable_Test", (1660, 330, 250))
        prep_table.set_editor_property("required_cut_work", 10.0)
        unreal.log("[DeckTest] galley prep table placed (1660, 330, 250)")
    else:
        unreal.log_warning("[DeckTest] GalleyPrepTable class not found (C++ not built?)")

    # Boarding rope ladder over the starboard rail: a swimmer who fell overboard climbs back aboard.
    # Hangs from the starboard (-Y) rail at x=950, where the rail top is 225 cm above the weather
    # deck. Actor sits at the rail top; the board point (capsule centre) lands 140 cm inboard on the
    # open forward waist (trough ends at x=840).
    ladder_cls = unreal.load_class(None, "/Script/FPSGame.BoardingLadder")
    ladder = spawn(ladder_cls, "BoardingLadder_Starboard", (950, -694, 225))
    ladder.set_editor_property("ladder_length", 1000.0)
    ladder.set_editor_property("rung_spacing", 36.0)
    ladder.set_editor_property("ladder_width", 58.0)
    ladder.set_editor_property("climb_seconds", 1.3)
    ladder.set_editor_property("board_offset", unreal.Vector(0.0, 140.0, -113.0))
    ladder.set_editor_property("rope_material", rope_mat)
    if hull_inst:
        ladder.set_editor_property("wood_material", hull_inst)
    unreal.log("[DeckTest] boarding ladder placed (starboard rail, hangs into the sea)")

    # Storm finale hooks (Docs/StormFinale_RU.md, StormEndings_RU.md).
    # Scripted "old seam" breach stays hidden until the onset phase opens it (+18/min).
    storm_breach = spawn(breach_cls, "StormBreach_OldSeam", (690, -234, 0))
    storm_breach.set_editor_property("flood_system", flood)
    storm_breach.set_editor_property("damaged_wood_material", baku_mats["burnt"])
    storm_breach.set_editor_property("wood_material", baku_mats["deckplanar"])
    storm_breach.set_editor_property("leak_rate_open", 18.0)
    # UE Python strips the leading "b" of bool properties: bStartsSealed -> starts_sealed.
    storm_breach.set_editor_property("starts_sealed", True)

    # Emergency braces: rigging shroud (3 holds: reef sail, wet-rope shroud, iron staple)
    # and lazaret oak shore (2 holds: oak beam, wedged post).
    brace_cls = unreal.load_class(None, "/Script/FPSGame.ShipBracePoint")
    # Rigging brace in the centre lane just ahead of the trough's north wall, abeam the mainmast.
    brace_rig = spawn(brace_cls, "ShipBrace_Rigging", (-45, -120, 0))
    brace_rig.set_editor_property("brace_kind", 0)
    if hull_inst:
        brace_rig.set_editor_property("wood_material", hull_inst)
    brace_rig.set_editor_property("rope_material", rope_mat)
    brace_laz = spawn(brace_cls, "ShipBrace_Lazaret", (30, 100, 0))
    brace_laz.set_editor_property("brace_kind", 1)
    if hull_inst:
        brace_laz.set_editor_property("wood_material", hull_inst)
    brace_laz.set_editor_property("rope_material", rope_mat)
    unreal.log("[DeckTest] storm finale hooks placed (old seam breach + rigging/lazaret braces)")

    # Interactive cannon on the port side (ACannonActor: loading chain + recoil).
    # Old static SM_Cannon_* meshes in /Game/Ship/Meshes are no longer spawned here.
    all_mesh_paths = unreal.EditorAssetLibrary.list_assets("/Game/Ship/Meshes", recursive=False)
    cannon_cls = unreal.load_class(None, "/Script/FPSGame.CannonActor")
    cannon_rot = unreal.Rotator(0, 0, 0)
    # Stern-chaser moved off the port quarter stair approach, into the starboard aft corner.
    try:
        cannon_rot.yaw = 0.0
    except Exception:
        pass
    cannon = spawn(cannon_cls, "CannonActor_Test", (-1500, -520, 0), cannon_rot)
    if hull_inst:
        cannon.set_editor_property("wood_material", hull_inst)
    if iron_inst:
        cannon.set_editor_property("iron_material", iron_inst)
    unreal.log("[DeckTest] interactive cannon placed")

    # Whole galleon under the deck module. Prefer the Baku GLB ship (weather deck at Blender
    # z=+570cm -> UE offset -570); fall back to the Blender FBX ship (offset -255).
    deck_inst = unreal.load_asset(f"{MAT_DIR}/MI_Ship_Deck")
    canvas_inst = unreal.load_asset(f"{MAT_DIR}/MI_Ship_Canvas")
    baku_paths = unreal.EditorAssetLibrary.list_assets("/Game/Ship/BakuMeshes/galleon_v2/StaticMeshes", recursive=False)
    ship_root_cls = unreal.load_class(None, "/Script/FPSGame.ShipRoot")
    ship_root = spawn(ship_root_cls, "ShipRoot_Test", (0, 0, -570)) if ship_root_cls else None
    if ship_root:
        flood.set_editor_property("ship_root_ref", ship_root)

    # Storm director: compressed timing (20 s calm + 45 s onset + 75 s peak + 45 s exit).
    storm_cls = unreal.load_class(None, "/Script/FPSGame.StormDirector")
    storm = spawn(storm_cls, "StormDirector_Test", (0, 0, 0))
    for prop, val in (("flood_system", flood), ("ship_root_ref", ship_root), ("storm_breach", storm_breach),
                      ("cannon", cannon), ("henrik", henrik), ("rigging_brace", brace_rig),
                      ("lazaret_brace", brace_laz)):
        try:
            storm.set_editor_property(prop, val)
        except Exception as e:
            unreal.log_warning(f"[DeckTest] storm ref {prop}: {e}")
    storm.set_editor_property("start_delay", 20.0)
    storm.set_editor_property("onset_duration", 45.0)
    storm.set_editor_property("peak_duration", 75.0)
    storm.set_editor_property("exit_duration", 45.0)
    unreal.log("[DeckTest] storm director placed (calm 20s -> onset 45s -> peak 75s -> exit 45s)")
    # Materials of the Baku v2 ship: Interchange gave every mesh the 15 flat default materials
    # (one slot per Blender material name). Map each slot by its current material name onto the
    # project PBR materials; only GlassWarm / LanternGlow keep their glowing Interchange defaults.
    stone_mat = unreal.load_asset(f"{MAT_DIR}/M_Seabed")
    slot_mat_map = {
        "HullTarredOak": baku_mats["hull"],
        "DeckOak": baku_mats["deckplanar"],
        "WoodDark": baku_mats["wood_dark"],
        "WoodLight": baku_mats["wood_light"],
        "IronDark": baku_mats["iron_rusty"] or iron_inst,
        "BronzeBarrel": baku_mats["iron"],
        "SailCanvas": baku_mats["canvas"] or baku_mats["sail"],
        "Rope": rope_mat,
        "Brick": baku_mats["burnt"] or stone_mat,
        "BallastStone": stone_mat or baku_mats["hold"],
        "Straw": baku_mats["wood_light"] or baku_mats["canvas"],
        "DamageBlack": baku_mats["burnt"],
        "PortLidRed": baku_mats["burnt"],
    }
    ship_count = 0
    if baku_paths:
        for p in baku_paths:
            mesh = unreal.load_asset(p)
            if not mesh or not isinstance(mesh, unreal.StaticMesh):
                continue
            a = spawn(unreal.StaticMeshActor, f"ShipBaku_{mesh.get_name()}", (0, 0, -570))
            comp = a.get_component_by_class(unreal.StaticMeshComponent)
            comp.set_static_mesh(mesh)
            comp.set_mobility(unreal.ComponentMobility.MOVABLE)
            n = mesh.get_name()

            # 1) map every material slot by the slot material's name
            num_slots = comp.get_num_materials()
            mapped_any = False
            for slot_idx in range(num_slots):
                cur_mat = comp.get_material(slot_idx)
                cur_name = cur_mat.get_name() if cur_mat else ""
                matched = None
                for slot_key, target_mat in slot_mat_map.items():
                    if target_mat and (cur_name == slot_key or cur_name.startswith(slot_key + "_")):
                        matched = target_mat
                        break
                if matched:
                    comp.set_material(slot_idx, matched)
                    mapped_any = True

            # 2) named override for key surfaces, only when the slot mapping found nothing
            named_mat = None
            if n == "Hull":
                named_mat = baku_mats["hull"]
            elif n.startswith("Deck_Hold"):
                named_mat = baku_mats["hold"]
            elif n.startswith("Deck_"):
                named_mat = baku_mats["deckplanar"]
            elif n.startswith("Damage_"):
                named_mat = baku_mats["burnt"]
            elif "Sail" in n:
                named_mat = baku_mats["sail"]
            elif "Cannon" in n and "Barrel" in n:
                named_mat = baku_mats["iron"]
            elif n.startswith(("Hold", "SlavePen", "Lager")) or "Crate" in n or "Bale" in n or "Ballast" in n:
                named_mat = baku_mats["hold"]
            if named_mat and not mapped_any:
                comp.set_material(0, named_mat)

            if ship_root:
                try:
                    a.attach_to_actor(ship_root, "", unreal.AttachmentRule.KEEP_WORLD,
                                      unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
                except Exception as e:
                    unreal.log_warning(f"[DeckTest] attach {mesh.get_name()}: {e}")
            ship_count += 1
        unreal.log(f"[DeckTest] Baku ship meshes spawned: {ship_count}")
    else:
        for p in all_mesh_paths:
            if "SM_Cannon_" in p:
                continue
            mesh = unreal.load_asset(p)
            if not mesh or not isinstance(mesh, unreal.StaticMesh):
                continue
            a = spawn(unreal.StaticMeshActor, f"Ship_{mesh.get_name()}", (0, 0, -255))
            comp = a.get_component_by_class(unreal.StaticMeshComponent)
            comp.set_static_mesh(mesh)
            comp.set_mobility(unreal.ComponentMobility.MOVABLE)
            n = mesh.get_name()
            if "Sail" in n and canvas_inst:
                comp.set_material(0, canvas_inst)
            elif n.startswith("Deck_") and deck_inst:
                comp.set_material(0, deck_inst)
            elif hull_inst:
                comp.set_material(0, hull_inst)
            ship_count += 1
    unreal.log(f"[DeckTest] ship meshes spawned: {ship_count}")

    # Crates stack in the lazaret's north-east corner (Crate_0/1 stack, Crate_2 beside it).
    cube = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
    for i, (loc, s) in enumerate([((25, 390, 45), 0.9), ((25, 390, 135), 0.9), ((-105, 395, 45), 0.9)]):
        a = spawn(unreal.StaticMeshActor, f"Crate_{i}", loc)
        a.set_actor_scale3d(unreal.Vector(s, s, s))
        comp = a.get_component_by_class(unreal.StaticMeshComponent)
        comp.set_static_mesh(cube)
        if hull_inst:
            comp.set_material(0, hull_inst)

    # Player start on the aft weather deck facing forward: lazaret to the right, trough to the left.
    rot = unreal.Rotator(0, 0, 0)
    try:
        rot.yaw = 15.0
    except Exception:
        pass
    spawn(unreal.PlayerStart, "PlayerStart_Deck", (-1010, -200, 110), rot)
    spawn(unreal.DirectionalLight, "Sun", (0, 0, 2000), unreal.Rotator(0, 0, 0))
    sun = unreal.EditorLevelLibrary.get_all_level_actors()
    for a in sun:
        if a.get_actor_label() == "Sun":
            r = unreal.Rotator(0, 0, 0)
            try:
                r.pitch = -50.0; r.yaw = 30.0
            except Exception:
                pass
            a.set_actor_rotation(r, False)
    spawn(unreal.SkyAtmosphere, "SkyAtmosphere", (0, 0, 0))
    spawn(unreal.SkyLight, "SkyLight", (0, 0, 500))
    try:
        gm = unreal.load_class(None, "/Script/FPSGame.FPSGameMode")
        world = unreal.EditorLevelLibrary.get_editor_world()
        ws_found = unreal.GameplayStatics.get_actor_of_class(world, unreal.WorldSettings)
        if ws_found and gm:
            ws_found.set_editor_property("default_game_mode", gm)
            actual = ws_found.get_editor_property("default_game_mode")
            unreal.log(f"[DeckTest] WorldSettings game mode set: {actual}")
        else:
            # Fallback: Config/DefaultEngine.ini [/Script/EngineSettings.GameMapsSettings] GlobalDefaultGameMode.
            unreal.log(f"[DeckTest] WorldSettings not reachable (ws={ws_found}); GlobalDefaultGameMode from config is used")
    except Exception as e:
        unreal.log_warning(f"[DeckTest] game mode set failed: {e}")

    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
    count = len(unreal.EditorLevelLibrary.get_all_level_actors())
    unreal.log(f"[DeckTest] DECK_TEST_OK actors={count} level={LEVEL_PATH}")
    # Runs inside the full (offscreen) editor via -ExecutePythonScript: close it when done.
    try:
        unreal.SystemLibrary.quit_editor()
        unreal.log("[DeckTest] quit_editor requested")
    except Exception as e:
        unreal.log_warning(f"[DeckTest] quit_editor failed: {e}")


main()
