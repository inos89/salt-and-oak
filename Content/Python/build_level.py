r"""Build a greybox test level in Unreal Editor Python.

Run in the editor: Tools -> Execute Python Script -> pick this file,
or from the Output Log Python console: exec(open(r"<path>\Content\Python\build_level.py").read())

Idempotent-ish: creates /Game/Maps/TestLevel and spawns labelled actors.
It does NOT delete the old level contents if you re-run inside the same level;
open a fresh TestLevel map before re-running.
"""
import unreal

LEVEL_PATH = "/Game/Maps/TestLevel"
LEVEL_NAME = "TestLevel"

def spawn(cls, label, loc, rot=None, scale=None):
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    rot = rot or unreal.Rotator(0, 0, 0)
    actor = sub.spawn_actor_from_class(cls, unreal.Vector(*loc), rot)
    if actor:
        actor.set_actor_label(label)
        if scale:
            actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor

def cube(label, loc, scale, rot=None):
    a = spawn(unreal.StaticMeshActor, label, loc, rot, scale)
    mesh = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
    comp = a.get_component_by_class(unreal.StaticMeshComponent)
    if comp and mesh:
        comp.set_static_mesh(mesh)
        comp.set_mobility(unreal.ComponentMobility.STATIC)
    return a

def main():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL_PATH):
        # Rebuild in place: load the existing map and clear its actors (except WorldSettings).
        if not unreal.EditorLevelLibrary.load_level(LEVEL_PATH):
            raise RuntimeError(f"failed to load existing level {LEVEL_PATH}")
        actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        for a in unreal.EditorLevelLibrary.get_all_level_actors():
            if not isinstance(a, unreal.WorldSettings):
                actor_sub.destroy_actor(a)
    else:
        les.new_level(LEVEL_PATH)

    # Floor 40m x 40m, walls, crates/cover.
    cube("Floor", (0, 0, -50), (40, 40, 1))
    cube("Wall_North", (0, 2000, 250), (40, 1, 6))
    cube("Wall_South", (0, -2000, 250), (40, 1, 6))
    cube("Wall_East", (2000, 0, 250), (1, 40, 6))
    cube("Wall_West", (-2000, 0, 250), (1, 40, 6))
    cube("Pillar_1", (-600, 600, 300), (2, 2, 7))
    cube("Pillar_2", (600, 600, 300), (2, 2, 7))
    cube("Pillar_3", (-600, -600, 300), (2, 2, 7))
    cube("Pillar_4", (600, -600, 300), (2, 2, 7))
    cube("Cover_A", (0, 0, 60), (4, 1, 1.2))
    cube("Cover_B", (-900, 0, 60), (1, 4, 1.2))
    cube("Crate_1", (1000, 800, 80), (1.6, 1.6, 1.6))
    cube("Crate_2", (1000, 800, 240), (1.6, 1.6, 1.6))
    cube("Crate_3", (-1000, -900, 80), (1.6, 1.6, 1.6))
    cube("Ramp", (1400, -1200, 120), (6, 2, 0.4), unreal.Rotator(0, 0, 25))

    # Player start + enemy spawns (GameMode finds all TargetPoints).
    spawn(unreal.PlayerStart, "PlayerStart_Main", (0, -1500, 100))
    for i, (x, y) in enumerate([(0, 1500), (1500, 1500), (-1500, 1500), (1500, -1500), (-1500, -1500)]):
        tp = spawn(unreal.TargetPoint, f"EnemySpawn_{i}", (x, y, 100))
        if tp:
            tp.tags = [unreal.Name("EnemySpawn")]

    # Lights: sun-ish directional + a few points.
    spawn(unreal.DirectionalLight, "Sun", (0, 0, 2000), unreal.Rotator(-50, 30, 0))
    spawn(unreal.SkyAtmosphere, "SkyAtmosphere", (0, 0, 0))
    spawn(unreal.SkyLight, "SkyLight", (0, 0, 500))
    for i, loc in enumerate([(0, 0, 600), (-1000, 1000, 500), (1000, -1000, 500)]):
        pl = spawn(unreal.PointLight, f"PointLight_{i}", loc)
        comp = pl.get_component_by_class(unreal.PointLightComponent) if pl else None
        if comp:
            comp.set_intensity(8000.0)
            comp.set_light_color(unreal.LinearColor(1.0, 0.7, 0.35, 1.0))

    try:
        world = unreal.EditorLevelLibrary.get_editor_world()
        ws = world.get_actor_by_class(unreal.WorldSettings) if hasattr(world, "get_actor_by_class") else None
        gm = unreal.load_class(None, "/Script/FPSGame.FPSGameMode")
        if ws and gm:
            ws.set_editor_property("default_game_mode", gm)
            unreal.log("Set WorldSettings default_game_mode = FPSGameMode")
    except Exception as e:
        unreal.log_warning(f"Could not set game mode in world settings ({e}); set it manually: World Settings -> GameMode Override")

    les.save_current_level()
    unreal.log(f"FPSGame level built: {LEVEL_PATH}. Press Play.")

if __name__ == "__main__":
    main()
