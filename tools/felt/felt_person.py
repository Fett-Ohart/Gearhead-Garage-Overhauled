# Felt customer faces: builds one person's felt bust from their recipe (data/people/people.json) as a glTF rig
# the game poses live (src/feltface.*). Everyone shares the same rig parts and names; the recipe picks the face
# shape (sex, age, build), skin, hair, hat, top, glasses, beard and earrings.
# usage: python3 felt_person.py <people.json> <id> <out.gltf> [S=8]
import bpy, math, sys, os, json, hashlib
import numpy as np
from mathutils import Vector, Matrix
from skimage.measure import marching_cubes

PEOPLE, PID, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
S = float(sys.argv[4]) if len(sys.argv) > 4 else 8.0
P = next(p for p in json.load(open(PEOPLE)) if p["id"] == PID)
# story costumes and looks the crowd recipe can't say (keyed by the painted portrait's preset / role)
SPECIAL = (P.get("portrait") or {}).get("preset") or (P.get("portrait") or {}).get("role") or ""
OVR = {"santa": dict(hair="bald", beard="full", beard_colour="#f4f1ea", hair_colour="#f4f1ea", hat="santa", hat_colour="#c8282a", top="santa"),
       "mrs_claus": dict(hair_colour="#f0ece4", top="santa"),
       "jingles": dict(hat="elf"), "elf": dict(hat="elf"),
       "easter_bunny": dict(hat="bunny", hair="none", top="fur", top_colour="#8e99ab"),
       "count_vladimir": dict(top="cape", hair="widow", hair_colour="#141216"),
       "band_kid": dict(hat="shako", hair="ponytail", hair_colour="#2a1a12"),
       "mayor_hollis": dict(top="mayor")}
for k, v in OVR.get(SPECIAL, {}).items(): P[k] = v
ELF = SPECIAL in ("jingles", "elf")
R = np.random.default_rng(int(hashlib.md5(PID.encode()).hexdigest()[:8], 16))  # small per-person quirks
def rnd(a, b): return float(R.uniform(a, b))

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene

# ---------- materials (felt unless tagged) ----------
def lin(col): return (*[pow(int(col[i:i + 2], 16) / 255, 2.2) for i in (1, 3, 5)], 1)
def hexmix(a, b, t):
    ca = [int(a[i:i + 2], 16) for i in (1, 3, 5)]; cb = [int(b[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{int(round(x + (y - x) * t)):02x}" for x, y in zip(ca, cb))
_mats = {}
def mat(name, col, kind="felt"):
    key = (name, col, kind)
    if key in _mats: return _mats[key]
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = lin(col)
    m["gh_material"] = kind; _mats[key] = m; return m

SKINS = ["#f2c9ab", "#e3ab85", "#cf9468", "#b07446", "#8a5634", "#633a22"]
skin = SKINS[int(P.get("skin", 1)) % len(SKINS)]
if SPECIAL == "easter_bunny": skin = "#8e99ab"  # gray-blue fur: a rugged, cool bunny of our own
age, sex, build = P.get("age", "adult"), P.get("sex", "m"), P.get("build", "average")
F = sex == "f"; OLD = age == "senior"; TEEN = age == "teen"; YOUNG = age == "young"
HEAVY = build == "heavy"; SLIM = build == "slim"
hair_col = P.get("hair_colour", "#4a2f1c")
if OLD and SPECIAL not in ("count_vladimir",): hair_col = hexmix(hair_col, "#d9d6d0", 0.7)  # seniors go gray
SKIN = mat("skin", skin)
LIP = mat("lip", "#9a8a90") if SPECIAL == "easter_bunny" else mat("lip", hexmix(skin, "#b0405a" if F else "#9a4a44", 0.55 if F else 0.4))
HAIR = mat("hair", hair_col)
BROW = mat("brow", "#3e4656") if SPECIAL == "easter_bunny" else mat("brow", hexmix(hair_col, "#2a1a10", 0.25) if not OLD else hexmix(hair_col, "#9a948c", 0.2))
CREASE = mat("crease", hexmix(skin, "#6a3a24", 0.35))
BLK = mat("blk", "#101010", "plastic"); WHT = mat("wht", "#f1ece4", "plastic")
IRIS = mat("iris", "#5fa83a", "plastic") if SPECIAL == "easter_bunny" else mat("iris", ["#4f6a3a", "#3a5a7a", "#5a3a22", "#3a2a1a", "#6a7a8a"][int(R.integers(5))], "plastic")
MOUTHIN = mat("mi", "#3a1414", "plastic"); TEETH = mat("teeth", "#efe9dc", "plastic")
WATER = mat("water", "#bfe6ff", "plastic"); PUFF = mat("puff", "#e8e4dc")

# ---------- SDF meshes ----------
def _ell(Pp, c, r, rot=None):
    q = Pp - np.array(c)
    if rot is not None:
        ax, a = rot; ca, sa = math.cos(a), math.sin(a)
        i, j = {"x": (1, 2), "y": (0, 2), "z": (0, 1)}[ax]
        qi, qj = q[..., i] * ca - q[..., j] * sa, q[..., i] * sa + q[..., j] * ca
        q = q.copy(); q[..., i] = qi; q[..., j] = qj
    r = np.array(r, float); k0 = np.linalg.norm(q / r, axis=-1); k1 = np.linalg.norm(q / (r * r), axis=-1)
    return k0 * (k0 - 1) / np.maximum(k1, 1e-9)
def _smin(a, b, k):
    h = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1); return b * (1 - h) + a * h - k * h * (1 - h)
def _smax(a, b, k): return -_smin(-a, -b, k)
def meta(name, elems, m, res=0.02, k=0.12, cut=None):
    """elems: (center, radii[, rot[, negative[, k]]]) -> smooth-union SDF mesh. cut: (axis, value, keep '>'|'<')"""
    lo = np.min([np.array(e[0]) - max(e[1]) - 0.2 for e in elems], 0); hi = np.max([np.array(e[0]) + max(e[1]) + 0.2 for e in elems], 0)
    axes = [np.arange(lo[i], hi[i], res) for i in range(3)]
    Pp = np.stack(np.meshgrid(*axes, indexing="ij"), -1)
    d = None
    for e in elems:
        c, r = e[0], e[1]; rot = e[2] if len(e) > 2 else None; neg = e[3] if len(e) > 3 else False; kk = e[4] if len(e) > 4 else k
        f = _ell(Pp, c, r, rot)
        d = f if d is None else (_smax(d, -f, kk) if neg else _smin(d, f, kk))
    if cut:
        ax, v, keep = cut; i = "xyz".index(ax); plane = (v - Pp[..., i]) if keep == ">" else (Pp[..., i] - v)
        d = _smax(d, plane, 0.03)
    if d.min() >= 0: return None
    v, f, _, _ = marching_cubes(d, 0.0, spacing=(res, res, res))
    v = v + lo
    me = bpy.data.meshes.new(name); me.from_pydata(v.tolist(), [], f[:, ::-1].tolist()); me.update()
    o = bpy.data.objects.new(name, me); sc.collection.objects.link(o); me.materials.append(m)
    for p in me.polygons: p.use_smooth = True
    sm = o.modifiers.new("s", "SMOOTH"); sm.iterations = 4; sm.factor = 0.5
    return o
def chain_seg(pts, k, size):
    out = [(tuple(pts[k]), size)]
    for j in (k - 1, k + 1):
        if 0 <= j < len(pts):
            m = tuple((a + b) / 2 for a, b in zip(pts[k], pts[j])); out.append((m, tuple(v * 0.92 for v in size)))
    return out
def cyl(name, loc, r, d, m, rot=(0, 0, 0), scale=None, verts=48, bev=0.3):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=d, location=loc, rotation=rot); o = bpy.context.object
    o.name = name
    if scale: o.scale = scale
    b = o.modifiers.new("b", "BEVEL"); b.width = min(r, d) * bev; b.segments = 4
    o.data.materials.append(m); bpy.ops.object.shade_smooth(); return o
def ball(name, loc, r, m, scale=(1, 1, 1)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=10, radius=r, location=loc); o = bpy.context.object
    o.name = name; o.scale = scale; o.data.materials.append(m); bpy.ops.object.shade_smooth(); return o

# ---------- head shape from sex / age / build ----------
hw = 1.0 * (0.94 if F else 1.0) * (1.08 if HEAVY else 0.95 if SLIM else 1.0) * (0.95 if TEEN else 1.0)  # face width
jaw = (0.5 if F else 0.66) * (1.15 if HEAVY else 0.92 if SLIM else 1.0) * (0.85 if TEEN else 1.0)
jy = (-0.85 if not F else -0.8) - (0.06 if OLD else 0) - (0.08 if HEAVY else 0)  # jaw height
chin = (0.26 if F else 0.32) * (0.9 if TEEN else 1.0)
nose = (0.85 if F else 1.0) * (1.2 if OLD else 0.85 if TEEN else 1.0) * rnd(0.9, 1.12)
ear = 1.0 * (1.15 if OLD else 1.0)
ch = 0.0
head = [((0, 0.1, 0.3), (0.95 * hw, 0.98, 1.0)),                                     # cranium
        ((0, -0.15, -0.35), (0.86 * hw, 0.8, 0.8)),                                   # face
        ((0, -0.42, jy), (jaw * hw, 0.5, 0.42)),                                      # jaw
        ((0, -0.62, jy - 0.13), (chin, 0.3, 0.26)),                                   # chin
        ((-0.42 * hw, -0.68, -0.22 - (0.05 if OLD else 0)), (0.3 * hw, 0.26, 0.24)),
        ((0.42 * hw, -0.68, -0.22 - (0.05 if OLD else 0)), (0.3 * hw, 0.26, 0.24)),   # cheeks
        ((0, -0.8, 0.32), ((0.68 if F else 0.72) * hw, 0.2, 0.14 if F else 0.15)),    # brow ridge
        ((0, -0.95, -0.02), (0.1 * nose, 0.2, 0.32), ("x", 0.3)),                     # nose bridge
        ((0, -1.06 - 0.04 * nose, -0.24), (0.16 * nose, 0.15 * nose, 0.15 * nose), None, False, 0.06),
        ((-0.1 * nose, -1.0, -0.27), (0.09 * nose, 0.08, 0.08), None, False, 0.05), ((0.1 * nose, -1.0, -0.27), (0.09 * nose, 0.08, 0.08), None, False, 0.05),
        *([] if SPECIAL == "easter_bunny" else [((-0.95 * hw, 0.05, -0.05), (0.1, 0.26 * ear, 0.34 * ear), None, False, 0.05), ((0.95 * hw, 0.05, -0.05), (0.1, 0.26 * ear, 0.34 * ear), None, False, 0.05)]),
        ((0, 0.05, -1.4), ((0.46 if F else 0.52) * (1.15 if HEAVY else 0.9 if SLIM else 1.0), 0.5, 0.6)),   # neck
        ((-0.37, -0.95, 0.08), (0.22, 0.14, 0.17), None, True, 0.08), ((0.37, -0.95, 0.08), (0.22, 0.14, 0.17), None, True, 0.08)]
if HEAVY: head += [((0, -0.45, jy - 0.28), (0.5, 0.42, 0.22))]   # double chin
if ELF: head += [((sx * 1.08 * hw, 0.12, 0.32), (0.07, 0.12, 0.3), ("y", -sx * 0.6), False, 0.06) for sx in (-1, 1)]  # pointy elf ears

if SPECIAL == "easter_bunny":  # an animal head, not a man in fur: long muzzle, strong brow, no human nose or ears
    head = [((0, 0.1, 0.2), (0.92, 0.95, 0.92)),                       # skull
            ((0, -0.55, -0.35), (0.62, 0.6, 0.55)),                    # face
            ((0, -0.95, -0.42), (0.38, 0.4, 0.3)),                     # muzzle reaching forward
            ((0, -0.8, 0.3), (0.7, 0.22, 0.15)),                       # heavy brow
            ((0, 0.05, -1.25), (0.5, 0.48, 0.55)),                     # neck
            ((-0.37, -0.95, 0.1), (0.2, 0.12, 0.15), None, True, 0.08), ((0.37, -0.95, 0.1), (0.2, 0.12, 0.15), None, True, 0.08)]
HEAD = meta("head_head", head, SKIN, 0.025, k=0.18)
dg = bpy.context.evaluated_depsgraph_get(); HE = HEAD.evaluated_get(dg)
def surf(x, z, out=0.0):
    ok, loc, nor, _ = HE.ray_cast(Vector((x, -4, z)), Vector((0, 1, 0)))
    return (Vector(loc) + Vector(nor) * out) if ok else Vector((x, -0.9, z)), Vector(nor) if ok else Vector((0, -1, 0))

# ---------- eyes, lids, lashes ----------
eye_r = 0.17 * (1.06 if TEEN else 1.0)
BUNNY = SPECIAL == "easter_bunny"
for sx in (-1, 1):
    x = sx * 0.37; side = "l" if sx < 0 else "r"
    ball(f"eye_{side}", (x, -0.74, 0.08), eye_r, WHT)
    o = ball(f"iris_{side}", (x + 0.01, -0.872, 0.075), 0.1, IRIS, (1, 0.45, 1))
    ball(f"pupil_{side}", (x + 0.01, -0.912, 0.075), 0.05, BLK)
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32, ring_count=16, radius=0.2, location=(x, -0.74, 0.08)); l = bpy.context.object; l.name = f"lid_{side}"
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="DESELECT"); bpy.ops.object.mode_set(mode="OBJECT")
    for v in l.data.vertices: v.select = v.co.z < -0.01
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.delete(type="VERT"); bpy.ops.object.mode_set(mode="OBJECT")
    l.rotation_euler = (-math.radians((0.5 - 0.32) * 150), 0, 0); l.data.materials.append(SKIN); bpy.ops.object.shade_smooth()
    meta(f"lash_{side}", [((x + dx, -0.935 + 0.25 * dx * dx, 0.03 - 0.9 * dx * dx), (0.03, 0.02, 0.014)) for dx in (-0.14, -0.09, -0.045, 0, 0.045, 0.09, 0.14)], BLK if F else BROW, 0.008, k=0.03)
    if F:  # lashes flick out at the outer corner
        meta(f"head_flick_{side}", [((x + sx * 0.17, -0.86, 0.12), (0.05, 0.015, 0.014), ("y", -sx * 0.5))], BLK, 0.008, k=0.02)
    # brow: 5 segments, thinner and arched for women, bushier for older men
    bt = (0.035 if F else 0.05) * (1.25 if OLD and not F else 1.0) * (1.6 if SPECIAL == 'easter_bunny' else 1.0)
    pts = []
    for k in range(5):
        u = k / 4
        bx = x - sx * 0.2 + sx * u * 0.4
        bz = 0.4 + (0.06 if F else 0.035) * (1 - ((u - 0.5) / 0.55) ** 2)
        pts.append(tuple(surf(bx, bz, 0.035)[0]))
    for k in range(5): meta(f"brow_{side}{k}", chain_seg(pts, k, (0.08, bt, 0.055)), BROW, 0.012, k=0.06)
if OLD:  # crow's feet and under-eye lines, plus forehead lines (fixed)
    lines = []
    for sx in (-1, 1):
        for j in range(3): lines.append((tuple(surf(sx * (0.62 + 0.02 * j), 0.12 - 0.08 * j, 0.0)[0]), (0.07, 0.015, 0.012), ("y", sx * (0.35 - 0.3 * j))))
        lines.append((tuple(surf(sx * 0.37, -0.12, 0.0)[0]), (0.12, 0.015, 0.012)))
    for j in range(2): lines.append((tuple(surf(0, 0.62 + 0.08 * j, 0.0)[0]), (0.32, 0.016, 0.012)))
    meta("head_wrinkles", lines, CREASE, 0.008, k=0.02)

# ---------- mouth ----------
lw = (1.08 if F else 1.0) * 1.3
up = [((x * lw, -0.9 + 0.25 * x * x, -0.6 + (0.006 if F else 0)), (0.085, 0.055, 0.036 * (1.25 if F else 1.0))) for x in (-0.18, -0.09, 0, 0.09, 0.18)]
lo = [((x * lw, -0.88 + 0.25 * x * x, -0.70), (0.085, 0.06, 0.042 * (1.3 if F else 1.0))) for x in (-0.12, -0.04, 0.04, 0.12)]
for k, e in enumerate(up): meta(f"lipu{k}", chain_seg([q[0] for q in up], k, e[1]), LIP, 0.01, k=0.05)
for k, e in enumerate(lo): meta(f"lipd{k}", chain_seg([q[0] for q in lo], k, e[1]), LIP, 0.01, k=0.05)
o = ball("mouth_in", (0, -0.88, -0.655), 0.15, MOUTHIN, (1.2, 0.5, 0.35))
bpy.ops.mesh.primitive_cube_add(size=0.1, location=(0, -0.93, -0.6)); tt = bpy.context.object; tt.name = "teeth"; tt.scale = (2.6, 0.3, 0.4); tt.data.materials.append(TEETH)

# ---------- beard ----------
beard = P.get("beard", "none"); BEARD = mat("beard", hexmix(P.get("beard_colour", hair_col), "#d9d6d0", 0.7) if OLD and "beard_colour" not in P else P.get("beard_colour", hair_col))
stache = [((sx * 0.17, -1.02, -0.42), (0.2, 0.08, 0.075), ("y", sx * 0.3)) for sx in (-1, 1)] + [((0, -1.06, -0.38), (0.08, 0.06, 0.06))]
if beard in ("moustache", "goatee", "full"): meta("head_stache", stache, BEARD, 0.014, k=0.05)
if beard == "goatee": meta("head_goatee", [((0, -0.86, jy - 0.08), (0.16, 0.12, 0.2)), ((0, -0.9, -0.82), (0.08, 0.06, 0.06))], BEARD, 0.014, k=0.06)
if beard == "full":
    meta("head_beard", [((0, -0.5, jy - 0.05), (jaw * hw + 0.12, 0.55, 0.42)), ((0, -0.78, jy - 0.15), (0.34, 0.25, 0.3)),
                        ((-0.6 * hw, -0.45, -0.55), (0.22, 0.3, 0.4)), ((0.6 * hw, -0.45, -0.55), (0.22, 0.3, 0.4)),
                        ((0, -0.95, -0.62), (0.3, 0.3, 0.12), None, True, 0.05)], BEARD, 0.025, k=0.12, cut=("z", -0.4, "<"))
if beard == "stubble":  # cartoon stubble: a sprinkle of tiny dark dots over the jaw and upper lip
    pts = []
    for _ in range(90):
        x, z = rnd(-0.6, 0.6) * hw, rnd(-1.02, -0.5)
        if abs(x) < 0.3 and z > -0.75 and not (-0.5 > z > -0.56): continue  # keep the mouth clear (upper lip row stays)
        if (x / (0.62 * hw)) ** 2 + ((z + 0.75) / 0.32) ** 2 > 1.15: continue
        pts.append((tuple(surf(x, z, 0.004)[0]), (0.014, 0.014, 0.014)))
    if pts: meta("head_stubble", pts, mat("stubble", hexmix(P.get("beard_colour", hair_col), "#000000", 0.2)), 0.006, k=0.002)

# ---------- hair ----------
hair, hat = P.get("hair", "short"), P.get("hat", "none")
under_hat = hat != "none"
# more variety for bare heads: each crowd style opens into a few looks, picked per person
if not under_hat:
    dark = int(P.get("skin", 1)) >= 3
    VAR = {"short": (["pixie", "short", "sidepart", "afro"] if F else ["short", "spiky", "sidepart", "quiff", "buzz", "messy", "mullet"] + (["afro"] if dark else [])),
           "slick": ["slick", "pompadour", "sidepart"], "bob": ["bob", "bob_bangs", "bob_wavy"],
           "long": ["long", "long_wavy", "braids"] + (["pigtails"] if TEEN or YOUNG else []),
           "ponytail": ["ponytail", "high_pony"] + (["pigtails"] if TEEN or YOUNG else []),
           "bun": ["bun", "topknot"], "curly": ["curly", "afro"]}
    if hair in VAR and not SPECIAL: hair = VAR[hair][int(R.integers(len(VAR[hair])))]
sides = [((sx * 0.88 * hw, 0.25, 0.45), (0.14, 0.55, 0.42)) for sx in (-1, 1)] + [((0, 0.72, 0.4), (0.85 * hw, 0.33, 0.62))]
top = [((0, 0.15, 0.7), (0.99 * hw, 0.96, 0.68))]
fringe = [((0, -0.55, 0.92), (0.7 * hw, 0.35, 0.2))]
el = []
if hair == "short": el = sides + ([] if under_hat else top + [((0, -0.4, 0.95), (0.65 * hw, 0.3, 0.18))])
elif hair == "slick": el = sides + ([] if under_hat else [((0, 0.18, 0.7), (0.99 * hw, 0.95, 0.66)), ((-0.2, -0.55, 1.05), (0.45, 0.25, 0.1), ("y", 0.25))])
elif hair == "combover": el = [s for s in sides] + ([] if under_hat else [((x, -0.1 + 0.2 * j, 1.22 - 0.02 * j), (0.5, 0.05, 0.04), ("z", 0.15)) for j, x in enumerate((-0.25, 0.0, 0.25))])
elif hair == "bald": el = [((sx * 0.9 * hw, 0.3, 0.05), (0.12, 0.45, 0.28)) for sx in (-1, 1)] + [((0, 0.75, 0.1), (0.75, 0.25, 0.32))] if (OLD or sex == "m") else []
elif hair == "widow":  # slicked back with a sharp widow's peak
    el = sides + [((0, 0.2, 0.7), (0.99 * hw, 0.95, 0.66)), ((0, -0.66, 0.72), (0.13, 0.25, 0.26), ("x", 0.5))]
elif hair == "curly":
    el = [((x, y, z), (0.22, 0.22, 0.22)) for x in np.linspace(-0.85, 0.85, 6) for y in (-0.35, 0.1, 0.55) for z in (0.75, 1.05)
          if (x * x / 0.85 + (z - 0.6) ** 2) < 1.1 and not (under_hat and z > 0.8)] + sides
elif hair == "mohawk": el = sides[:0] + ([] if under_hat else [((0, -0.4 + 0.25 * j, 1.25 + 0.1 * math.sin(j)), (0.09, 0.14, 0.3), ("x", -0.4 + 0.2 * j)) for j in range(6)])
elif hair == "bob":
    el = sides + [((sx * 0.92 * hw, 0.05, -0.15), (0.2, 0.6, 0.55)) for sx in (-1, 1)] + [((0, 0.7, -0.1), (0.9 * hw, 0.4, 0.75))]
    if not under_hat: el += top + fringe
elif hair == "ponytail":
    el = sides + [((0.55, 0.95, -0.15), (0.2, 0.22, 0.5), ("x", 0.4)), ((0.85, 0.9, -0.75), (0.18, 0.2, 0.5), ("y", -0.35)),
                  ((1.0, 0.6, -1.25), (0.14, 0.16, 0.32), ("y", -0.5))]
    if not under_hat: el += top + [((-0.25, -0.5, 0.98), (0.5 * hw, 0.28, 0.16), ("y", 0.35)), ((0.35, -0.55, 0.92), (0.32, 0.22, 0.13), ("y", -0.5))]
elif hair == "bun":
    el = sides + ([] if under_hat else top + [((0, 0.55, 1.35), (0.32, 0.32, 0.3))] + [((0, -0.45, 0.95), (0.62 * hw, 0.3, 0.18))])
elif hair == "long":
    el = sides + [((sx * 0.95 * hw, 0.3, -0.5), (0.25, 0.55, 0.95)) for sx in (-1, 1)] + [((0, 0.75, -0.55), (0.95 * hw, 0.35, 1.1))]
    if not under_hat: el += top + fringe
top_hi = [((0, 0.15, 0.7), (0.99 * hw, 0.96, 0.68))]
if hair == "spiky": el = sides + top_hi + [((x, y, 1.3), (0.12, 0.12, 0.28), ("x", -0.5 * y) if abs(y) > 0.1 else ("y", x)) for x in (-0.45, 0, 0.45) for y in (-0.4, 0.1, 0.55)]
elif hair == "sidepart": el = sides + top_hi + [((-0.35, -0.4, 1.12), (0.55, 0.35, 0.16), ("y", 0.3)), ((0.4, -0.35, 1.05), (0.45, 0.3, 0.14), ("y", -0.4))]
elif hair == "quiff": el = sides + top_hi + [((0.05, -0.55, 1.18), (0.5, 0.3, 0.28), ("x", -0.5))]
elif hair == "pompadour": el = sides + top_hi + [((0, -0.45, 1.3), (0.62, 0.42, 0.36), ("x", -0.35)), ((0, 0.2, 1.22), (0.8, 0.6, 0.3))]
elif hair == "buzz": el = [((0, 0.15, 0.64), (0.985 * hw, 0.975, 0.67))] + sides
elif hair == "messy": el = sides + top_hi + [((rnd(-0.6, 0.6), rnd(-0.6, 0.6), rnd(1.1, 1.3)), (0.2, 0.18, 0.15), ("y", rnd(-1, 1))) for _ in range(9)]
elif hair == "mullet": el = sides + top_hi + [((0, 0.8, -0.6), (0.7 * hw, 0.3, 0.75)), ((0, -0.45, 1.0), (0.6, 0.28, 0.15))]
elif hair == "pixie": el = sides + top_hi + [((-0.3, -0.55, 0.98), (0.55, 0.25, 0.16), ("y", 0.45)), ((0.5, -0.4, 0.95), (0.25, 0.25, 0.2))]
elif hair == "afro": el = [((x, y, z), (0.3, 0.3, 0.3)) for x in (-0.75, -0.25, 0.25, 0.75) for y in (-0.3, 0.2, 0.7) for z in (0.75, 1.2)] + [((sx * 1.0, 0.2, 0.4), (0.3, 0.5, 0.45)) for sx in (-1, 1)]
elif hair == "bob_bangs": el = sides + [((sx * 0.92 * hw, 0.05, -0.15), (0.2, 0.6, 0.55)) for sx in (-1, 1)] + [((0, 0.7, -0.1), (0.9 * hw, 0.4, 0.75))] + top_hi + [((0, -0.62, 0.72), (0.72 * hw, 0.22, 0.22))]
elif hair == "bob_wavy": el = sides + top_hi + [((sx * (0.95 + 0.06 * (j % 2)) * hw, 0.05, 0.2 - 0.3 * j), (0.22, 0.55, 0.2)) for sx in (-1, 1) for j in range(4)] + [((0, 0.7, -0.1), (0.9 * hw, 0.4, 0.75))] + fringe
elif hair == "long_wavy": el = sides + top_hi + fringe + [((sx * (0.98 + 0.08 * (j % 2)) * hw, 0.3, 0.1 - 0.35 * j), (0.27, 0.55, 0.24)) for sx in (-1, 1) for j in range(5)] + [((0, 0.75, -0.55), (0.95 * hw, 0.35, 1.1))]
elif hair == "braids": el = sides + top_hi + [((sx * 0.95 * hw, 0.35 - 0.05 * j, -0.2 - 0.25 * j), (0.13, 0.13, 0.15)) for sx in (-1, 1) for j in range(7)] + [((0, -0.5, 0.95), (0.6, 0.25, 0.15))]
elif hair == "pigtails": el = sides + top_hi + fringe + [((sx * (1.1 + 0.1 * j), 0.3, 0.3 - 0.3 * j), (0.2, 0.2, 0.25)) for sx in (-1, 1) for j in range(3)]
elif hair == "high_pony": el = sides + top_hi + [((0, 0.6, 1.3), (0.2, 0.2, 0.2)), ((0, 1.0, 1.0), (0.2, 0.22, 0.45), ("x", 0.8)), ((0.3, 1.15, 0.3), (0.17, 0.2, 0.5), ("y", -0.3))] + [((-0.25, -0.5, 0.98), (0.5 * hw, 0.28, 0.16), ("y", 0.35))]
elif hair == "topknot": el = sides + top_hi + [((0, 0.0, 1.55), (0.28, 0.28, 0.26))] + [((0, -0.45, 0.95), (0.62 * hw, 0.3, 0.18))]
if el and not under_hat and hair not in ("bald", "mohawk", "combover"): el = el + top_hi  # never a bare scalp spot on top
if el: meta("head_hair", el, HAIR, 0.03, k=0.12)

# ---------- hat (cap_* parts pop off when shocked) ----------
hc = P.get("hat_colour", "#6a4a2a")
H = mat("hatc", hc); HD = mat("hatd", hexmix(hc, "#000000", 0.35))
if hat == "police":
    cyl("cap_crown", (0, 0.1, 1.15), 1.12, 0.5, mat("hatc", "#25356a")); cyl("cap_band", (0, 0.08, 0.9), 1.08, 0.16, mat("hatd", "#151c38"))
    cyl("cap_bill", (0, -0.95, 0.83), 0.72, 0.06, BLK, rot=(math.radians(-16), 0, 0), scale=(1.3, 0.62, 1))
    cyl("cap_badge", (0, -1.02, 1.13), 0.17, 0.05, mat("gold", "#d9a53a", "metal"), rot=(math.radians(90), 0, 0), verts=6, bev=0.15)
elif hat == "cap":
    meta("cap_crown", [((0, 0.1, 0.85), (1.02 * hw, 1.02, 0.72))], H, 0.03, cut=("z", 0.72, ">"))
    cyl("cap_bill", (0, -1.05, 0.78), 0.7, 0.05, HD, rot=(math.radians(-8), 0, 0), scale=(1.15, 0.75, 1))
    ball("cap_button", (0, 0.1, 1.56), 0.07, HD)
elif hat == "beanie":
    meta("cap_crown", [((0, 0.1, 0.8), (1.03 * hw, 1.03, 0.85))], H, 0.03, cut=("z", 0.62, ">"))
    cyl("cap_band", (0, 0.1, 0.72), 1.06 * hw, 0.26, HD, scale=(1, 1.0, 1))
elif hat == "cowboy":
    meta("cap_crown", [((0, 0.1, 1.1), (0.82, 0.86, 0.6)), ((0, 0.1, 1.62), (0.2, 0.7, 0.12), None, True, 0.12)], H, 0.03, cut=("z", 0.8, ">"))
    meta("cap_brim", [((0, 0.1, 0.85), (1.75, 1.6, 0.05)), ((sx * 1.6, 0.1, 1.05), (0.25, 1.2, 0.18)) ] if False else
         [((0, 0.1, 0.85), (1.75, 1.55, 0.05))] + [((sx * 1.55, 0.1, 1.02), (0.22, 1.1, 0.06), ("y", sx * 0.6)) for sx in (-1, 1)], H, 0.025, k=0.15)
    cyl("cap_band", (0, 0.1, 0.92), 0.85, 0.12, HD)
elif hat == "sunhat":
    meta("cap_crown", [((0, 0.1, 1.0), (0.9, 0.92, 0.55))], H, 0.03, cut=("z", 0.75, ">"))
    meta("cap_brim", [((0, 0.1, 0.8), (1.95, 1.85, 0.045)), ((0, 0.1, 0.78), (1.2, 1.15, 0.07))], H, 0.025, k=0.3)
    cyl("cap_band", (0, 0.1, 0.86), 0.92, 0.14, mat("ribbon", hexmix(hc, "#c04060", 0.6)))
elif hat == "flatcap":
    meta("cap_crown", [((0, -0.05, 1.0), (1.05 * hw, 1.1, 0.4)), ((0, -0.6, 0.95), (0.9, 0.5, 0.25))], H, 0.03, cut=("z", 0.78, ">"))
    cyl("cap_bill", (0, -1.0, 0.8), 0.6, 0.05, HD, rot=(math.radians(-14), 0, 0), scale=(1.2, 0.55, 1))
elif hat == "bandana":
    meta("cap_crown", [((0, 0.1, 0.72), (1.0 * hw, 1.0, 0.75))], H, 0.03, cut=("z", 0.6, ">"))
    meta("cap_knot", [((0, 1.0, 0.65), (0.18, 0.14, 0.14)), ((-0.12, 1.15, 0.45), (0.08, 0.06, 0.25), ("y", 0.3)), ((0.12, 1.15, 0.45), (0.08, 0.06, 0.25), ("y", -0.3))], HD, 0.02)
elif hat == "hardhat":
    Y = mat("hatc", hc if "hat_colour" in P else "#e8b820")
    meta("cap_crown", [((0, 0.1, 0.95), (1.05 * hw, 1.08, 0.75)), ((0, 0.1, 1.55), (0.12, 0.9, 0.08))], Y, 0.03, cut=("z", 0.8, ">"))
    cyl("cap_brim", (0, 0.0, 0.82), 1.22, 0.05, Y, scale=(1, 1.15, 1))
elif hat == "ranger":
    meta("cap_crown", [((0, 0.1, 1.15), (0.8, 0.82, 0.55)), ((0, -0.5, 1.6), (0.25, 0.25, 0.3), None, True, 0.1), ((0, 0.7, 1.6), (0.25, 0.25, 0.3), None, True, 0.1)], H, 0.03, cut=("z", 0.85, ">"))
    cyl("cap_brim", (0, 0.1, 0.88), 1.65, 0.05, H)
    cyl("cap_band", (0, 0.1, 0.96), 0.83, 0.1, HD)

elif hat == "santa":
    RED = mat("hatc", "#c8282a"); FUR = mat("fur", "#f6f3ee")
    meta("cap_crown", [((0, 0.15, 1.0), (1.0 * hw, 1.0, 0.6)), ((0.3, 0.6, 1.6), (0.45, 0.45, 0.5)), ((0.9, 0.9, 1.6), (0.22, 0.22, 0.35), ("y", -0.8))], RED, 0.03, k=0.3, cut=("z", 0.78, ">"))
    bpy.ops.mesh.primitive_torus_add(major_radius=1.0 * hw, minor_radius=0.16, location=(0, 0.1, 0.8)); t = bpy.context.object; t.name = "cap_fur"; t.scale = (1, 1.02, 1); t.data.materials.append(FUR); bpy.ops.object.shade_smooth()
    ball("cap_pom", (1.15, 0.95, 1.35), 0.22, FUR)
elif hat == "elf":
    EC = mat("hatc", P.get("hat_colour", "#2a8a3a"))
    meta("cap_crown", [((0, 0.1, 0.95), (0.98 * hw, 0.98, 0.5))] + [((0.12 * j, 0.15 + 0.08 * j, 1.25 + 0.3 * j), (0.5 - 0.09 * j,) * 2 + (0.3,)) for j in range(5)], EC, 0.03, k=0.2, cut=("z", 0.78, ">"))
    bpy.ops.mesh.primitive_torus_add(major_radius=0.98 * hw, minor_radius=0.1, location=(0, 0.1, 0.8)); t = bpy.context.object; t.name = "cap_band"; t.data.materials.append(mat("hatd", "#c8282a" if P.get("hat_colour", "") != "#c8282a" else "#2a8a3a")); bpy.ops.object.shade_smooth()
    ball("cap_bell", (0.62, 0.55, 2.55), 0.12, mat("gold", "#d9a53a", "metal"))
elif hat == "bunny":
    FURL = mat("furl", "#dfe2e8"); PK = mat("pink", "#c98a8e"); TIP = mat("tip", "#3e4656"); FUR = mat("skin", skin)
    for sx in (-1, 1):  # tall upright ears, dark tips, dusky inside
        meta(f"cap_ear{sx}", [((sx * 0.38, 0.15, 1.85), (0.24, 0.12, 0.95), ("y", sx * 0.18))], FUR, 0.03)
        meta(f"cap_eartip{sx}", [((sx * 0.5, 0.15, 2.62), (0.15, 0.1, 0.28), ("y", sx * 0.18))], TIP, 0.02)
        meta(f"cap_earin{sx}", [((sx * 0.39, 0.02, 1.8), (0.13, 0.03, 0.7), ("y", sx * 0.18))], PK, 0.02)
        # fluffy cheek tufts sweeping out and back
        meta(f"head_tuft{sx}", [((sx * (0.62 + 0.13 * j), -0.45 + 0.12 * j, -0.62 - 0.1 * j), (0.17 - 0.035 * j, 0.13, 0.1), ("y", sx * 0.5)) for j in range(3)], mat("tuft", "#c4cad4"), 0.02, k=0.08)
    meta("head_muzzle", [((sx * 0.17, -1.12, -0.5), (0.2, 0.17, 0.16)) for sx in (-1, 1)] + [((0, -1.0, -0.72), (0.18, 0.15, 0.12))], FURL, 0.015, k=0.06)
    meta("head_bunnynose", [((0, -1.28, -0.33), (0.1, 0.07, 0.065)), ((0, -1.26, -0.38), (0.05, 0.05, 0.05))], PK, 0.01, k=0.03)
    ball("head_bunnytail", (0, 1.0, -0.2), 0.01, FURL)
    for sx in (-1, 1):
        for j in range(3): cyl(f"head_whisker{sx}{j}", (sx * 0.55, -1.16, -0.44 - 0.05 * j), 0.007, 0.5, mat("whisk", "#2e3440"), rot=(0, math.radians(90 + sx * (8 - 8 * j)), 0), verts=6, bev=0.1)
elif hat == "shako":  # marching band hat with a plume
    meta("cap_crown", [((0, 0.1, 1.25), (0.88, 0.9, 0.75))], H, 0.03, cut=("z", 0.78, ">"))
    cyl("cap_bill", (0, -0.95, 0.82), 0.6, 0.05, BLK, rot=(math.radians(-10), 0, 0), scale=(1.2, 0.6, 1))
    meta("cap_plume", [((0, -0.4, 2.0 + 0.15 * j), (0.12 - 0.015 * j, 0.12, 0.2)) for j in range(4)], mat("plume", "#f4f1ea"), 0.02, k=0.1)
    cyl("cap_badge", (0, -0.86, 1.3), 0.15, 0.04, mat("gold", "#d9a53a", "metal"), rot=(math.radians(90), 0, 0), verts=24, bev=0.15)

# ---------- glasses / earrings ----------
gl = P.get("glasses", "none")
if gl in ("round", "shades"):
    FR = mat("frame", "#2a2420" if gl == "shades" or R.random() < 0.6 else "#b89a5a", "plastic" if gl == "shades" else "metal")
    for sx in (-1, 1):
        bpy.ops.mesh.primitive_torus_add(major_radius=0.22, minor_radius=0.022, location=(sx * 0.38, -1.0, 0.08), rotation=(math.radians(90), 0, 0))
        t = bpy.context.object; t.name = f"head_glass{sx}"; t.data.materials.append(FR); bpy.ops.object.shade_smooth()
        if gl == "shades": ball(f"head_lens{sx}", (sx * 0.38, -1.0, 0.08), 0.215, mat("lens", "#151515", "plastic"), (1, 0.12, 1))
        cyl(f"head_arm{sx}", (sx * 0.8 * hw, -0.45, 0.12), 0.02, 1.1, FR, rot=(math.radians(90), 0, 0), verts=8, bev=0.1)
    cyl("head_bridge", (0, -1.04, 0.14), 0.02, 0.3, FR, rot=(0, math.radians(90), 0), verts=8, bev=0.1)
er = P.get("earrings", "none")
if er != "none":
    E = mat("ear", {"gold": "#d9a53a", "silver": "#c8ccd0", "pearl": "#f2ece0"}[er], "plastic" if er == "pearl" else "metal")
    for sx in (-1, 1): ball(f"head_earring{sx}", (sx * 0.97 * hw, -0.02, -0.38 * ear), 0.06, E)

# ---------- top ----------
top_kind = P.get("top", "tshirt"); tc = P.get("top_colour", "#4a6a8a")
T = mat("top", tc); TD = mat("topd", hexmix(tc, "#000000", 0.3)); TL = mat("topl", hexmix(tc, "#ffffff", 0.35))
sw = (1.9 if not F else 1.65) * (1.18 if HEAVY else 0.9 if SLIM else 1.0) * (0.9 if TEEN else 1.0)
torso = [((0, 0.15, -2.45), (sw, 0.95, 0.85)), ((-sw * 0.66, 0.1, -2.0), (0.6, 0.6, 0.5)), ((sw * 0.66, 0.1, -2.0), (0.6, 0.6, 0.5))]
meta("body_shirt", torso, T, 0.045, k=0.4)
if top_kind in ("tshirt", "vest", "racing", "hoodie"):
    bpy.ops.mesh.primitive_torus_add(major_radius=0.5, minor_radius=0.06, location=(0, -0.05, -1.78), rotation=(math.radians(8), 0, 0))
    t = bpy.context.object; t.name = "body_neckband"; t.scale = (1.05, 0.85, 1); t.data.materials.append(TD); bpy.ops.object.shade_smooth()
if top_kind in ("flannel", "coverall", "uniform", "blouse"):
    meta("body_collar", [((sx * 0.28, -0.62, -1.78), (0.28, 0.06, 0.14), ("y", sx * 0.5)) for sx in (-1, 1)], TD if top_kind != "blouse" else TL, 0.02, k=0.04)
if top_kind == "flannel":  # plaid read as a few darker bands across the chest
    for j, z in enumerate((-2.0, -2.35)): meta(f"body_band{j}", [(tuple(v), (sw * 0.9, 0.02, 0.05)) for v in [(0, -0.84, z)]], TD, 0.02, cut=None)
    meta("body_placket", [((0, -0.86, -2.3), (0.05, 0.03, 0.5))], TD, 0.02)
if top_kind == "coverall":
    meta("body_zip", [((0, -0.86, -2.3), (0.035, 0.03, 0.55))], mat("zip", "#a0a0a0", "metal"), 0.015)
    meta("body_patch", [((-0.6, -0.8, -2.1), (0.22, 0.03, 0.12))], mat("patch", "#f0ece0"), 0.015)
if top_kind in ("suit", "blazer"):
    meta("body_shirtv", [((0, -0.82, -1.95), (0.26, 0.05, 0.3))], mat("shirtw", "#f0ece4"), 0.02)
    meta("body_lapels", [((sx * 0.3, -0.86, -2.1), (0.12, 0.04, 0.42), ("y", sx * 0.45)) for sx in (-1, 1)], TD, 0.02, k=0.04)
    if top_kind == "suit": meta("body_tie", [((0, -0.9, -1.9), (0.08, 0.05, 0.07)), ((0, -0.92, -2.25), (0.12, 0.05, 0.32))], mat("tie", "#8a2a2a" if R.random() < 0.5 else "#2a3a6a"), 0.02, k=0.06)
if top_kind == "uniform":
    meta("body_tie", [((0, -0.72, -1.9), (0.09, 0.06, 0.08)), ((0, -0.78, -2.3), (0.14, 0.06, 0.38))], TD, 0.02, k=0.06)
    cyl("body_badge", (0.85, -0.83, -2.0), 0.15, 0.05, mat("gold", "#d9a53a", "metal"), rot=(math.radians(78), 0, 0), verts=6, bev=0.15)
if top_kind == "racing":
    for sx in (-1, 1): meta(f"body_stripe{sx}", [((sx * sw * 0.55, -0.3, -1.95), (0.12, 0.7, 0.4), ("y", sx * 0.5))], TL, 0.03, k=0.05)
if top_kind == "vest":
    meta("body_vest", [((sx * sw * 0.45, -0.1, -2.35), (sw * 0.42, 0.95, 0.8)) for sx in (-1, 1)], mat("vest", hexmix(tc, "#3a2a1a", 0.6)), 0.045, k=0.1)
if top_kind == "hoodie":
    meta("body_hood", [((0, 0.65, -1.7), (0.85, 0.45, 0.4))], TD, 0.04, k=0.2)
    for sx in (-1, 1): cyl(f"body_string{sx}", (sx * 0.15, -0.88, -2.1), 0.025, 0.35, TL, verts=8, bev=0.1)
if top_kind == "blouse":
    for j in range(3): ball(f"body_button{j}", (0, -0.9, -1.95 - 0.18 * j), 0.035, TL)

if top_kind == "fur":
    meta("body_chest", [((0, -0.62, -2.25), (0.75, 0.3, 0.6))], mat("furl", "#dfe2e8"), 0.04, k=0.2)
    meta("body_strap", [((0.15, -0.88, -2.15), (0.95, 0.06, 0.11), ("y", -0.6))], mat("leather", "#6a4426"), 0.03, k=0.05)
    cyl("body_buckle", (0.35, -0.97, -2.0), 0.09, 0.04, mat("gold", "#b8a070", "metal"), rot=(math.radians(90), 0, 0), verts=16, bev=0.15)
if top_kind == "santa":
    FUR = mat("fur", "#f6f3ee")
    meta("body_furtrim", [((0, -0.2, -1.85), (0.75, 0.75, 0.16)), ((0, -0.86, -2.3), (0.12, 0.05, 0.6))], FUR, 0.03, k=0.08)
    if not F: meta("body_belt", [((0, -0.2, -3.0), (sw * 1.02, 1.0, 0.12))], BLK, 0.04)
if top_kind == "cape":  # high-collared cape for the Count
    CL = mat("cape", "#14121a"); RD = mat("capein", "#8a1420")
    meta("body_collarhigh", [((sx * 0.85, 0.2, -1.3), (0.12, 0.55, 0.75), ("y", sx * 0.5)) for sx in (-1, 1)], RD, 0.03, k=0.1)
    meta("body_capeback", [((0, 0.55, -1.3), (1.0, 0.12, 0.8))], CL, 0.03)
    meta("body_shirtv", [((0, -0.82, -1.95), (0.26, 0.05, 0.3))], mat("shirtw", "#f0ece4"), 0.02)
    ball("body_medal", (0, -0.9, -2.2), 0.12, mat("gold", "#d9a53a", "metal"), (1, 0.4, 1))
if top_kind == "mayor":
    meta("body_shirtv", [((0, -0.82, -1.95), (0.26, 0.05, 0.3))], mat("shirtw", "#f0ece4"), 0.02)
    meta("body_lapels", [((sx * 0.3, -0.86, -2.1), (0.12, 0.04, 0.42), ("y", sx * 0.45)) for sx in (-1, 1)], TD, 0.02, k=0.04)
    meta("body_sash", [((0.1, -0.85, -2.3), (0.9, 0.05, 0.14), ("y", 0.7))], mat("sash", "#c8282a"), 0.03, k=0.05)
    meta("body_tie", [((0, -0.9, -1.9), (0.08, 0.05, 0.07)), ((0, -0.92, -2.25), (0.12, 0.05, 0.32))], mat("tie", "#2a3a6a"), 0.02, k=0.06)
if SPECIAL == "count_vladimir":
    meta("head_fangs", [((sx * 0.06, -0.95, -0.66), (0.025, 0.02, 0.06)) for sx in (-1, 1)], TEETH, 0.006, k=0.01)

# ---------- mood extras (hidden until a mood shows them) ----------
for sx in (-1, 1):
    side = "l" if sx < 0 else "r"
    p, n = surf(sx * 0.46, -0.25, 0.005)
    o = ball(f"blush_{side}", tuple(p), 1, mat("blush", "#f08a98"), (0.15, 0.02, 0.09)); o.rotation_euler = n.to_track_quat("-Y", "Z").to_euler()
    pts = [tuple(surf(sx * (0.38 + 0.0125 * k), -0.04 - 0.05 * k, 0.02)[0]) for k in range(11)]
    meta(f"tear_{side}", [(q, (0.028, 0.028, 0.04)) for q in pts] + [(pts[-1], (0.045, 0.04, 0.06))], WATER, 0.008, k=0.05)
    p = surf(sx * 0.5, 0.0, 0.04)[0]
    arc = [((p.x + sx * 1.1 * t, p.y - 0.35 * t, p.z + 0.85 * t - 2.3 * t * t), (0.03 + 0.03 * min(1, t / 0.12),) * 3) for t in np.linspace(0, 0.6, 40)]
    meta(f"stream_{side}", arc, WATER, 0.008, k=0.03)
    for k in range(3): meta(f"drop_{side}{k}", [(tuple(p), (0.05, 0.045, 0.06)), ((p.x, p.y, p.z + 0.05), (0.025, 0.025, 0.035))], WATER, 0.008, k=0.04)
    for k in range(3):
        c = (sx * 1.12 * hw, 0.15, 0.05)
        meta(f"puff_{side}{k}", [(c, (0.12, 0.12, 0.11)), ((c[0] + sx * 0.08, c[1], c[2] + 0.07), (0.09, 0.09, 0.09)), ((c[0] - sx * 0.02, c[1] - 0.05, c[2] + 0.12), (0.08, 0.08, 0.08))], PUFF, 0.012, k=0.06)
p = surf(0.6, 0.42, 0.03)[0]
meta("sweat", [((p.x, p.y, p.z + 0.06), (0.03, 0.03, 0.04)), (tuple(p), (0.06, 0.05, 0.07))], WATER, 0.008, k=0.05)
p = surf(0.64, 0.36, 0.035)[0]
for k in range(4): meta(f"swd{k}", [(tuple(p), (0.035, 0.03, 0.045)), ((p.x, p.y, p.z + 0.04), (0.018, 0.018, 0.025))], WATER, 0.008, k=0.03)
meta("furrow", [(tuple(surf(sx * 0.06, z, 0.0)[0]), (0.012, 0.02, 0.05)) for sx in (-1, 1) for z in (0.33, 0.38)], CREASE, 0.006, k=0.03)
meta("fwr", [(tuple(surf(xx, 0.58 + j * 0.07 - 0.04 * xx * xx, 0.0)[0]), (0.05, 0.02, 0.01)) for j in (0, 1) for xx in (-0.24, -0.12, 0, 0.12, 0.24)], CREASE, 0.006, k=0.04)

# ---------- bake, slim down, export ----------
LIMIT = {"head_head": 4500, "body_shirt": 1200, "head_hair": 2000, "head_beard": 1400, "cap_crown": 1200, "cap_brim": 1000}
for o in list(sc.objects):
    if o.type != "MESH": bpy.data.objects.remove(o, do_unlink=True); continue
    bpy.context.view_layer.objects.active = o
    for o2 in sc.objects: o2.select_set(o2 == o)
    for md in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=md.name)
    nf = len(o.data.polygons); lim = LIMIT.get(o.name, 140 if o.name.startswith(("stream", "tear", "swd", "drop", "puff", "sweat", "blush")) else 220 if o.name.startswith(("brow", "lip", "lash", "furrow", "fwr", "head_flick")) else 320)
    if nf > lim:
        d = o.modifiers.new("d", "DECIMATE"); d.ratio = lim / nf; bpy.ops.object.modifier_apply(modifier="d")
for o in sc.objects: o.select_set(True)
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
for o in sc.objects:
    o.location = o.location * S; o.data.transform(Matrix.Scale(S, 4)); o.data.update()
for o in sc.objects:
    bpy.context.view_layer.objects.active = o
    for o2 in sc.objects: o2.select_set(o2 == o)
    if o.name[:4] in ("lid_", "eye_", "lash"):
        sx = -1 if o.name.endswith("l") else 1
        sc.cursor.location = Vector((sx * 0.37 * S, -0.74 * S, 0.08 * S)); bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    elif not o.name.startswith(("head_", "body_", "cap_")):
        bpy.ops.object.origin_set(type="ORIGIN_GEOMETRY", center="BOUNDS")
    else:
        sc.cursor.location = Vector((0, 0, 0)); bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
os.makedirs(os.path.dirname(os.path.abspath(OUT)), exist_ok=True)
bpy.ops.export_scene.gltf(filepath=OUT, export_format="GLTF_SEPARATE", export_extras=True, export_apply=True, export_yup=True, export_texcoords=False)
print("FELT", PID, len(sc.objects), sum(len(o.data.polygons) for o in sc.objects))
