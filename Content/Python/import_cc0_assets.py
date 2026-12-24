"""Import CC0 2K textures and CC0 prop GLBs into the Unreal project (UE 5.9 headless).

Run (full offscreen editor; script quits the editor when done):
  UnrealEditor.exe D:/gamm/FPSGame.uproject -ExecutePythonScript=D:/gamm/Content/Python/import_cc0_assets.py -RenderOffScreen -unattended -nosplash -nopause

Inputs (produced by Tools/fetch_cc0_assets.py):
  AssetsGenerated/Ship/Textures/T_CC0_<Role>_{BC,N,ORM}.png
  AssetsGenerated/Props/<polyhaven_id>.glb

Outputs:
  /Game/Ship/Textures/T_CC0_*                         (BC sRGB, N normal map, ORM masks)
  /Game/Ship/Props/<id>/...                           (Interchange glTF import, complex-as-simple collision)
  %TEMP%/opencode/cc0_import_summary.json             (mesh names, bounds, material slots -> used by scene builder)
"""
import json
import os
import time
import traceback

import unreal

ROOT = "D:/gamm"
TEX_SRC = os.path.join(ROOT, "AssetsGenerated", "Ship", "Textures")
PROP_SRC = os.path.join(ROOT, "AssetsGenerated", "Props")
TEX_DEST = "/Game/Ship/Textures"
PROP_DEST = "/Game/Ship/Props"
SUMMARY = os.path.join(os.environ.get("TEMP", "C:/Users/inos8/AppData/Local/Temp"), "opencode", "cc0_import_summary.json")

DO_TEXTURES = True
DO_PROPS = True

eal = unreal.EditorAssetLibrary


def log(msg):
    unreal.log(f"[CC0Import] {msg}")


def set_prop(obj, prop, value):
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as e:  # noqa: BLE001
        log(f"  set {prop}={value!r} failed: {e}")
        return False


def import_textures(summary):
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    files = sorted(f for f in os.listdir(TEX_SRC) if f.startswith("T_CC0_") and f.endswith(".png"))
    log(f"textures to import: {len(files)}")
    done = []
    for fname in files:
        stem = os.path.splitext(fname)[0]
        try:
            task = unreal.AssetImportTask()
            task.filename = os.path.join(TEX_SRC, fname)
            task.destination_path = TEX_DEST
            task.destination_name = stem
            task.replace_existing = True
            task.automated = True
            task.save = True
            tools.import_asset_tasks([task])
            tex = unreal.load_asset(f"{TEX_DEST}/{stem}")
            if not tex:
                log(f"  ERROR no asset after import: {stem}")
                continue
            is_bc = stem.endswith("_BC")
            set_prop(tex, "srgb", bool(is_bc))
            if stem.endswith("_N"):
                set_prop(tex, "compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                set_prop(tex, "flip_green_channel", False)  # sources are DirectX-convention normal maps
            elif stem.endswith("_ORM"):
                if not set_prop(tex, "compression_settings", unreal.TextureCompressionSettings.TC_MASKS):
                    set_prop(tex, "compression_settings", unreal.TextureCompressionSettings.TC_BC7)
            else:
                set_prop(tex, "compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
            eal.save_loaded_asset(tex)
            done.append(stem)
            log(f"  texture {stem}: srgb={is_bc}")
        except Exception as e:  # noqa: BLE001
            log(f"  ERROR texture {fname}: {type(e).__name__}: {e}")
    summary["textures"] = done


def mesh_slot_info(mesh):
    slots = []
    try:
        sms = mesh.get_editor_property("static_materials")
        for sm in sms:
            mi = sm.get_editor_property("material_interface")
            slots.append({
                "slot": str(sm.get_editor_property("material_slot_name")),
                "imported_slot": str(sm.get_editor_property("imported_material_slot_name")),
                "material": mi.get_path_name() if mi else None,
            })
    except Exception as e:  # noqa: BLE001
        slots.append({"error": str(e)})
    return slots


def import_props(summary):
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    files = sorted(f for f in os.listdir(PROP_SRC) if f.lower().endswith(".glb"))
    log(f"prop glbs to import: {len(files)}")
    imported = {}
    for fname in files:
        stem = os.path.splitext(fname)[0]
        try:
            task = unreal.AssetImportTask()
            task.filename = os.path.join(PROP_SRC, fname)
            task.destination_path = PROP_DEST
            task.destination_name = stem
            task.replace_existing = True
            task.automated = True
            task.save = True
            tools.import_asset_tasks([task])
            paths = list(task.get_editor_property("imported_object_paths") or [])
            imported[stem] = [str(p) for p in paths]
            log(f"  {stem}: imported_object_paths={len(paths)} first={[str(p) for p in paths[:4]]}")
        except Exception as e:  # noqa: BLE001
            log(f"  ERROR import {fname}: {type(e).__name__}: {e}")
            imported[stem] = [f"ERROR {e}"]

    # Everything that landed under /Game/Ship/Props (folder layout is chosen by Interchange).
    all_paths = list(eal.list_assets(PROP_DEST, recursive=True, include_folder=False))
    by_type = {}
    for p in all_paths:
        ext = p.rsplit(".", 1)[-1] if "." in p else "?"
        by_type.setdefault(ext, []).append(p)
    log(f"assets under {PROP_DEST}: total={len(all_paths)} types=" + ", ".join(f"{k}:{len(v)}" for k, v in sorted(by_type.items())))
    summary["prop_import_paths"] = imported
    summary["prop_assets_by_type"] = by_type

    # Collision: complex-as-simple triangles for every prop mesh, drop any auto convex hulls.
    sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    flag = unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
    meshes = []
    ok = bad = removed = 0
    for p in by_type.get("StaticMesh", []):
        try:
            m = eal.load_asset(p)
            if not m or not isinstance(m, unreal.StaticMesh):
                bad += 1
                continue
            # warm up collision/path data before editing (headless quirk)
            try:
                sub.get_convex_collision_count(m)
            except Exception:
                pass
            n = sub.get_simple_collision_count(m)
            if n and n > 0:
                if sub.remove_collisions(m):
                    removed += n
            sub.set_collision_complexity(m, flag)
            eal.save_asset(p, only_if_is_dirty=False)
            ok += 1
            b = m.get_bounds()
            org = b.get_editor_property("origin")
            ext = b.get_editor_property("box_extent")
            info = {
                "path": p,
                "name": m.get_name(),
                "origin": [round(org.x, 2), round(org.y, 2), round(org.z, 2)],
                "extent": [round(ext.x, 2), round(ext.y, 2), round(ext.z, 2)],
                "slots": mesh_slot_info(m),
            }
            try:
                info["tris"] = int(m.get_num_triangles(0))
            except Exception:
                pass
            meshes.append(info)
        except Exception as e:  # noqa: BLE001
            bad += 1
            log(f"  ERROR mesh fix {p}: {type(e).__name__}: {e}")
    log(f"collision fix done: ok={ok} bad={bad} hull_shapes_removed={removed}")
    summary["prop_meshes"] = meshes

    # Material/texture folder overview for auditing imported prop materials.
    for k in ("Material", "MaterialInstanceConstant", "Texture2D"):
        for p in by_type.get(k, [])[:12]:
            log(f"  {k}: {p}")


def main():
    summary = {}
    t0 = time.time()
    if DO_TEXTURES:
        try:
            import_textures(summary)
        except Exception:
            log("textures stage failed:\n" + traceback.format_exc())
    if DO_PROPS:
        try:
            import_props(summary)
        except Exception:
            log("props stage failed:\n" + traceback.format_exc())
    try:
        os.makedirs(os.path.dirname(SUMMARY), exist_ok=True)
        with open(SUMMARY, "w", encoding="utf-8") as f:
            json.dump(summary, f, indent=2)
        log(f"summary written: {SUMMARY} ({time.time() - t0:.1f}s)")
    except Exception as e:  # noqa: BLE001
        log(f"summary write failed: {e}")


try:
    main()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

try:
    unreal.SystemLibrary.quit_editor()
    log("quit_editor requested")
except Exception as e:  # noqa: BLE001
    log(f"quit failed: {e}")
