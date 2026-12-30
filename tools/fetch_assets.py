"""Downloads the CC0 scans used by CARILLON from polyhaven.com and packs them for the game.

    python tools/fetch_assets.py [cache folder]

Needs Python 3.9+, numpy and Pillow. The results are already in assets/textures and assets/models;
run this only to rebuild them. Every file is CC0 (public domain): https://polyhaven.com/license

Surfaces:  <name>_a.png = colour + roughness,  <name>_n.png = normal x, normal y, height, occlusion
Models:    <name>.cmdl  = triangles;  textures as above, with metalness in place of height
"""
import concurrent.futures as cf, json, os, struct, sys, urllib.request
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")
CACHE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "..", "build", "asset_cache")
UA = {"User-Agent": "asset-fetch/1.0"}

# game material: (Poly Haven id, mean colour to match, how far to pull the hue towards it 0..1, contrast)
SURFACES = {
    "concrete": ("concrete_wall_006", (128, 126, 121), 0.8, 1.0),
    "panel": ("concrete_slab_wall_02", (118, 120, 120), 0.8, 1.0),
    "brick": ("red_brick_03", (92, 62, 50), 0.35, 1.0),
    "asphalt": ("asphalt_02", (62, 62, 65), 0.8, 1.0),
    "metal": ("metal_plate_02", (146, 148, 152), 1.0, 0.75),
    "rust": ("rusty_metal_04", (104, 82, 66), 0.5, 1.0),
    "wood": ("weathered_brown_planks", (112, 86, 62), 0.6, 1.0),
    "ground": ("forrest_ground_01", (70, 66, 44), 0.5, 1.0),
    "snow": ("snow_02", (214, 220, 230), 1.0, 1.0),
    "rock": ("rock_face_03", (92, 90, 86), 0.9, 1.0),
    "tile": ("long_white_tiles", (190, 194, 190), 0.8, 1.0),
    "plaster": ("peeling_painted_wall", (156, 150, 138), 1.0, 1.0),
    "cloth": ("denim_fabric_04", (186, 184, 180), 1.0, 1.0),
    "paving": ("pavement_03", (104, 102, 98), 0.8, 1.0),
    "marble": ("marble_01", (168, 166, 166), 0.9, 1.1),
    "walnut": ("walnut_veneer", (170, 146, 128), 0.6, 1.15),
    "leather": ("brown_leather", (180, 176, 172), 1.0, 1.0),
    "bark": ("pine_bark", (120, 108, 98), 0.6, 1.0),
    "hessian": ("hessian_230", (170, 162, 146), 0.8, 1.0),
}
MODELS = {  # id: texture resolution
    "service_pistol": "2k", "bolt_action_rifle_7_62": "2k", "rock_07": "2k", "rock_09": "2k", "concrete_road_barrier": "2k", "Barrel_01": "2k", "barrel_03": "1k",
    "wooden_crate_01": "2k", "old_military_crate": "1k", "ammo_box": "1k", "metal_jerrycan_green": "1k", "covered_car": "2k", "old_tyre": "1k", "trashbag": "1k",
    "metal_trash_can": "1k", "utility_box_01": "1k", "portable_generator": "1k", "tree_stump_01": "1k", "cardboard_box_01": "1k", "exterior_aircon_unit": "1k",
    "fern_02": "1k", "dry_branches_medium_01": "1k", "vintage_radio_transceiver": "1k",
}

def get(url, path):
    if not os.path.exists(path):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        data = urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=90).read()
        with open(path + ".part", "wb") as f: f.write(data)
        os.replace(path + ".part", path)
    return path
def files(i): return json.load(open(get("https://api.polyhaven.com/files/" + i, os.path.join(CACHE, i, "files.json")), encoding="utf8"))
def img(path, mode, size=None):
    im = Image.open(path)
    if im.mode in ("I", "I;16"): im = Image.fromarray((np.asarray(im, np.float32) / 257).astype(np.uint8))
    im = im.convert(mode)
    if size and im.size != size: im = im.resize(size, Image.LANCZOS)
    return np.asarray(im, np.float32)
def save(name, rgb, a):
    out = np.dstack([rgb, a]); Image.fromarray(np.clip(out + 0.5, 0, 255).astype(np.uint8), "RGBA").save(name, compress_level=6)

def surface(item):
    name, (pid, mean, pull, contrast) = item
    f = files(pid); d = os.path.join(CACHE, pid)
    def tex(key): return get(f[key]["2k"]["jpg"]["url"], os.path.join(d, key + ".jpg")) if key in f else None
    col = img(tex("Diffuse"), "RGB"); size = (col.shape[1], col.shape[0])
    lum = col.mean(axis=2, keepdims=True); mean = np.array(mean, np.float32)
    grey = lum / max(lum.mean(), 1) * mean                      # hue of the target, detail of the scan
    own = col * (mean.mean() / max(col.mean(), 1))              # hue of the scan, brightness of the target
    c = own * (1 - pull) + grey * pull
    # Even out large brightness differences so that repeats are hard to see.
    low = np.asarray(Image.fromarray(np.clip(c.mean(axis=2), 0, 255).astype(np.uint8)).resize((8, 8), Image.BOX).resize(size, Image.BICUBIC), np.float32)[..., None]
    c = c * (1 - 0.55 + 0.55 * low.mean() / np.maximum(low, 20)); c = (c - c.mean((0, 1))) * contrast + c.mean((0, 1))
    if "arm" in f: arm = img(tex("arm"), "RGB", size); ao, rough = arm[..., 0], arm[..., 1]
    else: rough = img(tex("Rough"), "L", size); ao = img(tex("AO"), "L", size) if "AO" in f else np.full(rough.shape, 255.0)
    n = img(tex("nor_gl"), "RGB", size); h = img(tex("Displacement"), "L", size)
    lo, hi = np.percentile(h, 1), np.percentile(h, 99); h = (h - lo) / max(hi - lo, 1) * 255
    os.makedirs(ROOT + "/textures", exist_ok=True)
    save(f"{ROOT}/textures/{name}_a.png", c, rough)
    save(f"{ROOT}/textures/{name}_n.png", np.dstack([n[..., 0], 255 - n[..., 1], h]), ao)   # v runs down the image here
    return f"surface {name}: {pid}, mean {c.mean((0,1)).round()} rough {rough.mean():.0f}"

TYPES = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDTH = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}
def model(item):
    pid, res = item; g = files(pid)["gltf"][res]["gltf"]; d = os.path.join(CACHE, pid, res)
    path = get(g["url"], os.path.join(d, pid + ".gltf"))
    for rel, inc in g["include"].items(): get(inc["url"], os.path.join(d, rel))
    G = json.load(open(path, encoding="utf8")); bufs = [open(os.path.join(d, b["uri"]), "rb").read() for b in G["buffers"]]
    def acc(i):
        a = G["accessors"][i]; v = G["bufferViews"][a["bufferView"]]; t = np.dtype(TYPES[a["componentType"]]); w = WIDTH[a["type"]]
        off = v.get("byteOffset", 0) + a.get("byteOffset", 0); st = v.get("byteStride", 0) or t.itemsize * w
        raw = np.frombuffer(bufs[v["buffer"]], np.uint8); idx = off + np.arange(a["count"])[:, None] * st + np.arange(t.itemsize * w)[None]
        return raw[idx].tobytes() and np.frombuffer(raw[idx].tobytes(), t).reshape(a["count"], w)
    def local(n):
        if "matrix" in n: return np.array(n["matrix"], float).reshape(4, 4).T
        m = np.eye(4); x, y, z, w = n.get("rotation", [0, 0, 0, 1])
        m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) @ np.diag(n.get("scale", [1, 1, 1]))
        m[:3, 3] = n.get("translation", [0, 0, 0]); return m
    parts = []
    def walk(i, M):
        n = G["nodes"][i]; M = M @ local(n)
        if "mesh" in n:
            for p in G["meshes"][n["mesh"]]["primitives"]:
                at = p["attributes"]; pos = acc(at["POSITION"]).astype(float); nor = acc(at["NORMAL"]).astype(float); uv = acc(at["TEXCOORD_0"]).astype(np.float32)
                ix = acc(p["indices"]).reshape(-1).astype(np.int64); R = np.linalg.inv(M[:3, :3]).T
                pos = pos @ M[:3, :3].T + M[:3, 3]; nor = nor @ R.T; nor /= np.maximum(np.linalg.norm(nor, axis=1, keepdims=True), 1e-9)
                if np.linalg.det(M[:3, :3]) < 0: ix = ix.reshape(-1, 3)[:, ::-1].reshape(-1)
                parts.append((n.get("name", "part"), p.get("material", 0), np.hstack([pos, nor, uv]).astype(np.float32)[ix]))
        for c in n.get("children", []): walk(c, M)
    for r in G["scenes"][G.get("scene", 0)]["nodes"]: walk(r, np.eye(4))
    os.makedirs(ROOT + "/models", exist_ok=True); key = pid.lower(); mats = G["materials"]
    for k, m in enumerate(mats):
        pbr = m["pbrMetallicRoughness"]; uri = lambda t: os.path.join(d, G["images"][G["textures"][t["index"]]["source"]]["uri"])
        base = Image.open(uri(pbr["baseColorTexture"])); size = base.size; col = img(uri(pbr["baseColorTexture"]), "RGB")
        arm = img(uri(pbr["metallicRoughnessTexture"]), "RGB", size) if "metallicRoughnessTexture" in pbr else np.dstack([np.full(size[::-1], v, np.float32) for v in (255, 200, 0)])
        n = img(uri(m["normalTexture"]), "RGB", size) if "normalTexture" in m else np.dstack([np.full(size[::-1], v, np.float32) for v in (128, 128, 255)])
        cut = m.get("alphaMode", "OPAQUE") != "OPAQUE"; rough = arm[..., 1]
        if cut: # cut-out leaves: roughness 0 means "not there"
            al = img(uri(pbr["baseColorTexture"]), "RGBA")[..., 3]; rough = np.where(al > 110, np.maximum(rough, 60), 0)
        save(f"{ROOT}/models/{key}_{k}_a.png", col, rough); save(f"{ROOT}/models/{key}_{k}_n.png", np.dstack([n[..., 0], 255 - n[..., 1], arm[..., 2]]), arm[..., 0])
    with open(f"{ROOT}/models/{key}.cmdl", "wb") as f:
        f.write(b"CMDL" + struct.pack("<ii", len(mats), len(parts)))
        for nm, mt, v in parts: f.write(nm.encode()[:47].ljust(48, b"\0") + struct.pack("<ii", mt, len(v)) + v.tobytes())
    return f"model {key}: " + "; ".join(f"{nm}[{mt}] {len(v)//3} {v[:,:3].min(0).round(3)}..{v[:,:3].max(0).round(3)}" for nm, mt, v in parts)

if __name__ == "__main__":
    os.makedirs(CACHE, exist_ok=True); jobs = [(surface, i) for i in SURFACES.items()] + [(model, i) for i in MODELS.items()]; bad = 0
    with cf.ThreadPoolExecutor(6) as ex:
        fs = {ex.submit(fn, it): it[0] for fn, it in jobs}
        for f in cf.as_completed(fs):
            try: print(f.result(), flush=True)
            except Exception as e: bad += 1; print("FAILED", fs[f], repr(e), flush=True)
    sys.exit(1 if bad else 0)
