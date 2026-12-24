r"""Fetch CC0 PBR textures (Poly Haven + AmbientCG) and prop models (Poly Haven).

Outputs
-------
AssetsGenerated/Ship/Textures/T_CC0_<Role>_{BC,N,ORM}.png   2K PBR maps (sRGB / DX normal / AO-Rough-Metal)
AssetsGenerated/Props/<polyhaven_id>.glb                     self-contained glTF binaries (2K textures embedded)
AssetsGenerated/cc0_manifest.json                            machine-readable index (sources, URLs, licenses)
AssetsGenerated/Ship/Textures/README_CC0.md                  human-readable credits / license record
AssetsGenerated/Props/README_CC0.md                          human-readable credits / license record

Both Poly Haven (https://polyhaven.com) and AmbientCG (https://ambientcg.com) publish all assets
under CC0 1.0 Universal (public domain). Only the public JSON APIs are used:
  https://api.polyhaven.com/files/<id>
  https://ambientcg.com/api/v2/full_json?type=Material&id=<id>&include=downloadData

Run with system Python (needs Pillow + numpy):
  python Tools/fetch_cc0_assets.py                 # textures + props
  python Tools/fetch_cc0_assets.py --only textures
  python Tools/fetch_cc0_assets.py --only props --force

Downloads are cached in %TEMP%/opencode/cc0_cache so repeated runs are cheap.
Poly Haven ships models as .gltf + external .bin/.jpg; pack_gltf_to_glb() embeds them into one .glb.
"""
import argparse
import base64
import io
import json
import os
import shutil
import struct
import sys
import time
import urllib.parse
import urllib.request
import zipfile

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEX_OUT = os.path.join(ROOT, "AssetsGenerated", "Ship", "Textures")
PROP_OUT = os.path.join(ROOT, "AssetsGenerated", "Props")
MANIFEST_PATH = os.path.join(ROOT, "AssetsGenerated", "cc0_manifest.json")
CACHE = os.path.join(os.environ.get("TEMP", os.path.dirname(ROOT)), "opencode", "cc0_cache")
UA = "SaltAndOak-asset-fetch/1.0 (Unreal project tooling; CC0 assets)"

SIZE = 2048

# role -> (source, asset id, human title)
TEXTURE_SETS = [
    ("DeckPlanks", "polyhaven", "weathered_brown_planks", "Weathered Brown Planks (deck oak)"),
    ("DarkWood", "polyhaven", "medieval_wood", "Medieval Wood (tarred hull / hold timber)"),
    ("IronRust", "ambientcg", "Metal064", "Metal 064 (rusted iron fittings)"),
    ("Canvas", "ambientcg", "Fabric030", "Fabric 030 (sail / tarpaulin canvas)"),
    ("Sand", "ambientcg", "Ground054", "Ground 054 (beach sand / seabed)"),
    ("Stone", "ambientcg", "Rock058", "Rock 058 (ballast stone / rock faces)"),
]

PROP_IDS = [
    "wooden_barrels_01", "wine_barrel_01",
    "wooden_crate_01", "wooden_crate_02", "CheeseBox_01",
    "wooden_lantern_01", "brass_diya_lantern",
    "rock_07", "rock_09", "rock_face_01",
    "brass_pan_01", "brass_pot_01", "wooden_spoon", "wooden_bucket_01", "ceramic_pot",
    "treasure_chest",
]


def log(msg):
    print(msg, flush=True)


def http_get(url, dest=None, retries=4, timeout=180):
    """GET url -> bytes (or write to dest). Retries on transient network errors."""
    last = None
    for attempt in range(retries):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": UA})
            with urllib.request.urlopen(req, timeout=timeout) as r:
                if dest is None:
                    return r.read()
                tmp = dest + ".part"
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                with open(tmp, "wb") as f:
                    shutil.copyfileobj(r, f, 1024 * 1024)
                os.replace(tmp, dest)
                return dest
        except Exception as e:  # noqa: BLE001
            last = e
            wait = 2 + attempt * 3
            log(f"    retry {attempt + 1}/{retries} after {wait}s: {e}")
            time.sleep(wait)
    raise RuntimeError(f"download failed: {url}: {last}")


def cached_download(url, cache_dir, name=None):
    os.makedirs(cache_dir, exist_ok=True)
    fname = name or urllib.parse.unquote(os.path.basename(urllib.parse.urlparse(url).path))
    dest = os.path.join(cache_dir, fname)
    if not os.path.exists(dest) or os.path.getsize(dest) == 0:
        log(f"    GET {url}")
        http_get(url, dest)
    else:
        log(f"    cached {fname} ({os.path.getsize(dest) // 1024} KB)")
    return dest


def api_json(url):
    raw = http_get(url, timeout=60)
    return json.loads(raw.decode("utf-8"))


def fit_2k(img):
    img = img.convert("RGB")
    if img.size != (SIZE, SIZE):
        img = img.resize((SIZE, SIZE), Image.Resampling.LANCZOS)
    return img


def save_rgb(img, path):
    img = fit_2k(img)
    img.save(path, "PNG", optimize=False, compress_level=6)


def stats(arr):
    return f"mean=({arr[..., 0].mean():.0f},{arr[..., 1].mean():.0f},{arr[..., 2].mean():.0f})"


# --------------------------------------------------------------------------- Poly Haven textures
def ph_texture_file(files, keys, res="2k"):
    """Pick the first available key/format from a Poly Haven files dict."""
    for k in keys:
        node = files.get(k)
        if not node or res not in node:
            continue
        for fmt in ("jpg", "png"):
            if fmt in node[res] and "url" in node[res][fmt]:
                return node[res][fmt]
    return None


def fetch_polyhaven_texture(role, asset_id):
    files = api_json(f"https://api.polyhaven.com/files/{asset_id}")
    cdir = os.path.join(CACHE, "ph_tex", asset_id)
    bc = ph_texture_file(files, ("Diffuse", "diff", "albedo", "col", "Color"))
    nrm = ph_texture_file(files, ("nor_dx",))
    arm = ph_texture_file(files, ("arm",))
    if not (bc and nrm and arm):
        raise RuntimeError(f"{asset_id}: missing maps (bc={bool(bc)} n={bool(nrm)} arm={bool(arm)})")
    urls = {"BC": bc["url"], "N": nrm["url"], "ORM": arm["url"]}
    log(f"  {asset_id}: BC={os.path.basename(bc['url'])} N={os.path.basename(nrm['url'])} ORM={os.path.basename(arm['url'])}")
    imgs = {}
    for key, url in urls.items():
        path = cached_download(url, cdir)
        imgs[key] = fit_2k(Image.open(path))
    base = f"T_CC0_{role}"
    save_rgb(imgs["BC"], os.path.join(TEX_OUT, base + "_BC.png"))
    save_rgb(imgs["N"], os.path.join(TEX_OUT, base + "_N.png"))
    save_rgb(imgs["ORM"], os.path.join(TEX_OUT, base + "_ORM.png"))
    arr = np.asarray(fit_2k(imgs["ORM"]))
    log(f"    -> {base}_*.png  ORM {stats(arr)}")
    return {
        "role": role, "base_name": base, "source": "Poly Haven", "asset_id": asset_id,
        "license": "CC0 1.0", "page": f"https://polyhaven.com/a/{asset_id}",
        "api": f"https://api.polyhaven.com/files/{asset_id}",
        "maps": {"BC": urls["BC"], "N": urls["N"], "ORM": urls["ORM"]},
        "note": "ORM = Poly Haven arm (R=AO, G=Roughness, B=Metallic); N = nor_dx (DirectX, UE convention)",
    }


# --------------------------------------------------------------------------- AmbientCG textures
def fetch_ambientcg_texture(role, asset_id):
    data = api_json(f"https://ambientcg.com/api/v2/full_json?type=Material&id={asset_id}&include=downloadData")
    found = data.get("foundAssets") or []
    if not found:
        raise RuntimeError(f"{asset_id}: not found on AmbientCG")
    asset = found[0]
    dl = None
    for folder in (asset.get("downloadFolders") or {}).values():
        for cat in (folder.get("downloadFiletypeCategories") or {}).values():
            for d in cat.get("downloads") or []:
                if d.get("attribute") == "2K-JPG":
                    dl = d
                    break
    if not dl:
        raise RuntimeError(f"{asset_id}: no 2K-JPG archive in downloadData")
    url = dl.get("fullDownloadPath") or dl.get("downloadLink")
    cdir = os.path.join(CACHE, "acg_tex", asset_id)
    zpath = cached_download(url, cdir, f"{asset_id}_2K-JPG.zip")
    log(f"  {asset_id}: {os.path.basename(zpath)} ({os.path.getsize(zpath) // 1048576} MB)")
    need = {}
    with zipfile.ZipFile(zpath) as z:
        names = z.namelist()
        for suffix in ("_Color", "_NormalDX", "_Roughness", "_AmbientOcclusion", "_Metalness"):
            hit = None
            for nm in names:
                stem, ext = os.path.splitext(os.path.basename(nm))
                if stem.endswith(suffix) and ext.lower() in (".jpg", ".jpeg", ".png"):
                    hit = nm
                    break
            if hit:
                need[suffix] = hit
        if "_Color" not in need or "_NormalDX" not in need or "_Roughness" not in need:
            raise RuntimeError(f"{asset_id}: unexpected archive contents: {names[:12]}")
        loaded = {}
        for suffix, nm in need.items():
            with z.open(nm) as fh:
                loaded[suffix] = fit_2k(Image.open(io.BytesIO(fh.read())))
    bc = loaded["_Color"]
    nrm = loaded["_NormalDX"]
    rough = np.asarray(loaded["_Roughness"])[..., 0]
    ao = np.asarray(loaded["_AmbientOcclusion"])[..., 0] if "_AmbientOcclusion" in loaded else np.full_like(rough, 255)
    metal = np.asarray(loaded["_Metalness"])[..., 0] if "_Metalness" in loaded else np.zeros_like(rough)
    orm = Image.fromarray(np.stack([ao, rough, metal], axis=-1).astype(np.uint8), "RGB")
    base = f"T_CC0_{role}"
    save_rgb(bc, os.path.join(TEX_OUT, base + "_BC.png"))
    save_rgb(nrm, os.path.join(TEX_OUT, base + "_N.png"))
    save_rgb(orm, os.path.join(TEX_OUT, base + "_ORM.png"))
    log(f"    -> {base}_*.png  sources={','.join(sorted(need))}  ORM {stats(np.asarray(orm))}")
    return {
        "role": role, "base_name": base, "source": "AmbientCG", "asset_id": asset_id,
        "license": "CC0 1.0", "page": f"https://ambientcg.com/view?id={asset_id}",
        "api": f"https://ambientcg.com/api/v2/full_json?type=Material&id={asset_id}&include=downloadData",
        "archive": url,
        "maps": {"BC": need["_Color"], "N": need["_NormalDX"], "ORM": "packed from " + ", ".join(sorted(need))},
        "note": "ORM packed R=AO, G=Roughness, B=Metallic" + ("" if "_Metalness" in need else " (no Metalness map -> 0)"),
    }


# --------------------------------------------------------------------------- Poly Haven models -> GLB
def pack_gltf_to_glb(gltf_path, out_glb):
    """Embed an external-resource .gltf (+.bin, texture images) into a single GLB 2.0 file."""
    base_dir = os.path.dirname(gltf_path)
    with open(gltf_path, "r", encoding="utf-8") as f:
        g = json.load(f)

    blob = bytearray()

    def append(data, align=4):
        while len(blob) % align:
            blob.append(0)
        off = len(blob)
        blob.extend(data)
        return off, len(data)

    # 1) merge all buffers into one binary chunk, remembering each old buffer's base offset
    starts = []
    for buf in g.get("buffers", []):
        uri = buf.get("uri", "")
        if uri.startswith("data:"):
            data = base64.b64decode(uri.split(",", 1)[1])
        else:
            with open(os.path.join(base_dir, urllib.parse.unquote(uri)), "rb") as f:
                data = f.read()
        off, ln = append(data, 4)
        starts.append(off)
        buf.pop("uri", None)
        buf["byteLength"] = ln
    if not starts:
        raise RuntimeError("gltf has no buffers")

    for bv in g.get("bufferViews", []):
        old_buf = bv.get("buffer", 0)
        bv["byteOffset"] = starts[old_buf] + bv.get("byteOffset", 0)
        bv["buffer"] = 0

    # 2) embed images as bufferViews
    bvs = g.setdefault("bufferViews", [])
    for img in g.get("images", []):
        uri = img.get("uri")
        if not uri:
            continue
        if uri.startswith("data:"):
            mime = uri.split(";", 1)[0].split(":", 1)[1]
            data = base64.b64decode(uri.split(",", 1)[1])
        else:
            path = os.path.join(base_dir, urllib.parse.unquote(uri))
            ext = os.path.splitext(path)[1].lower()
            mime = {".jpg": "image/jpeg", ".jpeg": "image/jpeg", ".png": "image/png", ".webp": "image/webp"}.get(ext, "application/octet-stream")
            with open(path, "rb") as f:
                data = f.read()
        off, ln = append(data, 4)
        bvs.append({"buffer": 0, "byteOffset": off, "byteLength": ln})
        img.pop("uri", None)
        img["bufferView"] = len(bvs) - 1
        img["mimeType"] = mime

    while len(blob) % 4:
        blob.append(0)
    if "buffers" in g:
        g["buffers"] = [{"byteLength": len(blob)}]

    json_bytes = json.dumps(g, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    while len(json_bytes) % 4:
        json_bytes += b" "
    total = 12 + 8 + len(json_bytes) + 8 + len(blob)
    os.makedirs(os.path.dirname(out_glb), exist_ok=True)
    with open(out_glb, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, total))
        f.write(struct.pack("<I4s", len(json_bytes), b"JSON"))
        f.write(json_bytes)
        f.write(struct.pack("<I4s", len(blob), b"BIN\x00"))
        f.write(blob)
    return g, len(json_bytes), len(blob)


def validate_glb(path):
    with open(path, "rb") as f:
        head = f.read(12)
        magic, ver, total = struct.unpack("<4sII", head)
        if magic != b"glTF" or ver != 2 or total != os.path.getsize(path):
            raise RuntimeError(f"{path}: bad GLB header")
        jlen, jtype = struct.unpack("<I4s", f.read(8))
        g = json.loads(f.read(jlen).decode("utf-8"))
        blen, btype = struct.unpack("<I4s", f.read(8))
        if jtype != b"JSON" or btype != b"BIN\x00":
            raise RuntimeError(f"{path}: bad chunk types")
        if blen != g["buffers"][0]["byteLength"]:
            raise RuntimeError(f"{path}: BIN length mismatch")
        if not f.read(blen) and blen:
            raise RuntimeError(f"{path}: truncated BIN")
        for img in g.get("images", []):
            if "uri" in img or img.get("bufferView", 0) >= len(g["bufferViews"]):
                raise RuntimeError(f"{path}: image left external")
    return g


def fetch_polyhaven_model(asset_id):
    files = api_json(f"https://api.polyhaven.com/files/{asset_id}")
    gltf_root = files.get("gltf") or {}
    res = "2k" if "2k" in gltf_root else ("1k" if "1k" in gltf_root else None)
    if not res:
        raise RuntimeError(f"{asset_id}: no gltf 2k/1k download")
    entry = gltf_root[res]["gltf"]
    cdir = os.path.join(CACHE, "ph_models", asset_id)
    gltf_path = cached_download(entry["url"], cdir, f"{asset_id}.gltf")
    includes = entry.get("include") or {}
    for rel, meta in includes.items():
        if not isinstance(meta, dict) or "url" not in meta:
            continue
        # 'rel' matches the URI layout inside the .gltf (bin + textures/...)
        cached_download(meta["url"], cdir, rel)
    out = os.path.join(PROP_OUT, f"{asset_id}.glb")
    g, jlen, blen = pack_gltf_to_glb(gltf_path, out)
    validate_glb(out)
    meshes = len(g.get("meshes", []))
    prims = sum(len(m.get("primitives", [])) for m in g.get("meshes", []))
    imgs = len(g.get("images", []))
    log(f"  {asset_id}: res={res} meshes={meshes} primitives={prims} images={imgs} -> {os.path.basename(out)} ({os.path.getsize(out) // 1024} KB)")
    return {
        "id": asset_id, "file": f"AssetsGenerated/Props/{asset_id}.glb", "res": res,
        "license": "CC0 1.0", "page": f"https://polyhaven.com/a/{asset_id}",
        "api": f"https://api.polyhaven.com/files/{asset_id}", "source_gltf": entry["url"],
        "bytes": os.path.getsize(out), "meshes": meshes, "images": imgs,
    }


# --------------------------------------------------------------------------- READMEs
def write_readmes(manifest):
    tex_lines = [
        "# CC0 2K PBR texture sets (Poly Haven + AmbientCG)",
        "",
        "All sets are CC0 1.0 Universal (public domain). Maps are 2048x2048 PNG, regenerated by",
        "`Tools/fetch_cc0_assets.py` from the official public APIs:",
        "- Poly Haven: https://api.polyhaven.com/files/<id> (`Diffuse`, `nor_dx`, `arm`)",
        "- AmbientCG: https://ambientcg.com/api/v2/full_json?type=Material&id=<id>&include=downloadData (`2K-JPG` archive)",
        "",
        "Naming matches `make_textured_material(name, base_name, ...)` in `Content/Python/build_deck_test_scene.py`:",
        "`<base_name>_BC` = base color (sRGB), `_N` = DirectX tangent normal, `_ORM` = R Ambient Occlusion,",
        "G Roughness, B Metallic (linear).",
        "",
        "| Role | Base name | Source | Asset | License | Page |",
        "|------|-----------|--------|-------|---------|------|",
    ]
    for t in manifest.get("textures", []):
        tex_lines.append(f"| {t['role']} | `{t['base_name']}` | {t['source']} | `{t['asset_id']}` | {t['license']} | {t['page']} |")
    tex_lines += ["", "See `AssetsGenerated/cc0_manifest.json` for exact map URLs and packing notes.", ""]
    with open(os.path.join(TEX_OUT, "README_CC0.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(tex_lines))

    prop_lines = [
        "# CC0 prop models (Poly Haven -> GLB)",
        "",
        "All models are CC0 1.0 Universal, downloaded through https://api.polyhaven.com/files/<id> at 2K",
        "and packed into self-contained `.glb` files (binary buffer + embedded JPEG/PNG textures) by",
        "`Tools/fetch_cc0_assets.py`. Imported into Unreal as `/Game/Ship/Props/<id>` via Interchange.",
        "",
        "| Prop | File | Source | License | Page |",
        "|------|------|--------|---------|------|",
    ]
    for p in manifest.get("props", []):
        prop_lines.append(f"| `{p['id']}` | `{p['file']}` | Poly Haven ({p['res']} glTF -> GLB) | {p['license']} | {p['page']} |")
    prop_lines += ["", "See `AssetsGenerated/cc0_manifest.json` for source URLs and byte sizes.", ""]
    with open(os.path.join(PROP_OUT, "README_CC0.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(prop_lines))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", choices=("textures", "props"), default=None)
    ap.add_argument("--force", action="store_true", help="accepted for symmetry; downloads overwrite outputs")
    args = ap.parse_args()
    os.makedirs(TEX_OUT, exist_ok=True)
    os.makedirs(PROP_OUT, exist_ok=True)
    os.makedirs(CACHE, exist_ok=True)

    manifest = {"license": "CC0 1.0 Universal", "textures": [], "props": []}
    if os.path.exists(MANIFEST_PATH):
        try:
            with open(MANIFEST_PATH, "r", encoding="utf-8") as f:
                manifest = json.load(f)
        except Exception:
            pass

    if args.only in (None, "textures"):
        log("== textures ==")
        textures = []
        for role, source, asset_id, title in TEXTURE_SETS:
            try:
                log(f"- {role}: {source} {asset_id} ({title})")
                if source == "polyhaven":
                    rec = fetch_polyhaven_texture(role, asset_id)
                else:
                    rec = fetch_ambientcg_texture(role, asset_id)
                rec["title"] = title
                textures.append(rec)
            except Exception as e:  # noqa: BLE001
                log(f"  !! FAILED {role} ({source} {asset_id}): {type(e).__name__}: {e}")
        manifest["textures"] = textures

    if args.only in (None, "props"):
        log("== props ==")
        props = []
        for asset_id in PROP_IDS:
            try:
                log(f"- prop {asset_id}")
                props.append(fetch_polyhaven_model(asset_id))
            except Exception as e:  # noqa: BLE001
                log(f"  !! FAILED prop {asset_id}: {type(e).__name__}: {e}")
        manifest["props"] = props

    with open(MANIFEST_PATH, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
    write_readmes(manifest)
    log(f"manifest: {MANIFEST_PATH}  textures={len(manifest.get('textures', []))} props={len(manifest.get('props', []))}")


if __name__ == "__main__":
    main()
