"""Parts library: detailed parts in the Enhanced kit style for the Model Creator vehicles (cars, and later bikes,
rigs, campers, RVs). The builders replace a model's plain stand-in pieces (a box for the engine block, a cylinder
for the starter) with real shapes, fitted to the same spot and size, so the part, its tab, its rules and the job
stay the same while it looks like the parts of the official kits (tools/parts/kitparts.py).

How it fits in: kit.finish_car calls detail(m, g) after the body work and before the rules. Each part is written
as Model Creator "Mesh" pieces (one per material, all sharing the part's center so spinning parts turn as one),
with the part's own pictures embedded in the model (m.pictures) and uvs of their own. Engine looks follow
m.engine (four_modern, v6_modern, v8_modern, diesel_modern, hybrid...): STYLE below.

Bolts: each builder also says where the part's real bolts go (m.lib_bolts[part]); kit.bolts_for uses those,
spaced so the counts follow the bolt standard (data/parts/bolt_standard.json).

Car space as in parts.py: x along the car (front +x in the Model Creator), y up, z sideways."""
import io, math, os, sys, tempfile
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'parts'))
from kitlib import box, rbox, cyl, lathe, torus, tube, smooth_normals, box_uv, clean, rot as krot, xf  # noqa: E402
import textures  # noqa: E402

# ---------------------------------------------------------------- engine looks

# per engine type: layout (vee or inline), cylinders, block/head metal, cover color and look
STYLE = {
    "v8_modern": dict(layout="vee", cyl=8, block="iron", head="alu", cover=(0.08, 0.08, 0.09), coils=True, badge=(0.75, 0.10, 0.08)),
    "v6_modern": dict(layout="vee", cyl=6, block="alu", head="alu", cover=(0.10, 0.10, 0.11), coils=True, badge=(0.70, 0.72, 0.74)),
    "four_modern": dict(layout="inline", cyl=4, block="alu", head="alu", cover=(0.09, 0.09, 0.10), coils=True, badge=(0.80, 0.12, 0.10)),
    "hybrid": dict(layout="inline", cyl=4, block="alu", head="alu", cover=(0.12, 0.12, 0.13), coils=True, badge=(0.10, 0.45, 0.85), hv=True),
    "diesel_modern": dict(layout="inline", cyl=6, block="iron_dark", head="iron_dark", cover=(0.09, 0.09, 0.10), coils=False, diesel=True,
                          badge=(0.85, 0.85, 0.85)),
    "v8_classic": dict(layout="vee", cyl=8, block="orange", head="orange", cover=(0.80, 0.80, 0.82), coils=False, chrome_cover=True),
    "v8_oldtruck": dict(layout="vee", cyl=8, block="blue", head="blue", cover=(0.13, 0.25, 0.55), coils=False),
    "six_oldcar": dict(layout="inline", cyl=6, block="green", head="green", cover=(0.40, 0.48, 0.36), coils=False),
    "four_small": dict(layout="inline", cyl=4, block="alu", head="alu", cover=(0.12, 0.12, 0.13), coils=False),
}
STYLE["flat4_vw"] = STYLE["four_small"]


def style_of(m):
    return STYLE.get(getattr(m, "engine", "") or "", STYLE["v8_modern"])


# ---------------------------------------------------------------- materials (color + optional picture)

METALS = {"iron": (0.36, 0.36, 0.35), "iron_dark": (0.22, 0.23, 0.25), "alu": (0.70, 0.71, 0.72), "orange": (0.85, 0.36, 0.10),
          "blue": (0.15, 0.30, 0.62), "green": (0.42, 0.52, 0.38)}
_PICS = None


def pictures():
    """name -> PNG bytes of the library's own pictures (drawn once, by tools/parts/textures.py)."""
    global _PICS
    if _PICS is None:
        d = tempfile.mkdtemp(prefix="partlib-")
        _PICS = {}
        for key, fn in (("lib_iron", textures.cast_iron), ("lib_chrome", textures.chrome), ("lib_radcore", textures.radiator_core),
                        ("lib_battery", textures.battery_label), ("lib_alucore", textures.alu_core)):
            name = fn(d)
            _PICS[key] = open(os.path.join(d, name), "rb").read()
    return _PICS


class Mat:
    def __init__(self, color, picture="", uv=0.08, finish=0, material=""):
        self.color, self.picture, self.uv, self.finish = tuple(color), picture, uv, finish
        self.material = material


def material_of(mat):
    """What the Enhanced renderer should light this as (Model Creator piece "material", MAKE CAR writes it on the
    glTF as extras gh_material): chrome, bare metal, rubber, plastic, painted metal or plain."""
    if getattr(mat, "material", ""):
        return mat.material
    if mat.picture == "lib_chrome":
        return "chrome"
    if mat.picture in ("lib_iron", "lib_radcore"):
        return "metal"
    if mat.picture == "lib_battery":
        return "plastic"
    f = getattr(mat, "finish", 0)
    if f in (5, 6):
        return "metal"
    if f == 7:
        return "plastic"
    if f == 9:
        return "rubber"
    r, g, b = mat.color
    hi, lo = max(r, g, b), min(r, g, b)
    if hi - lo > 0.18:
        return "paint"       # colored engine parts, calipers, wires: painted or coated
    if hi >= 0.45:
        return "metal"       # unpainted grays: aluminum, steel
    if hi <= 0.12:
        return "rubber"      # near black: hoses, belts, boots
    return "plastic"         # dark grays: housings, covers


def metal(key):
    """Engine metal: cast iron wears the iron picture (shaded by the color), the rest are plain colors."""
    c = METALS[key]
    if key.startswith("iron"):
        return Mat(tuple(min(1.0, v / 0.36) for v in c), "lib_iron", 0.06)
    return Mat(c)


IRON = metal("iron")
ALU = Mat(METALS["alu"])
STEEL = Mat((0.58, 0.59, 0.61))
CHROME = Mat((1, 1, 1), "lib_chrome", 0.05)
DARK = Mat((0.17, 0.18, 0.19))
BLACK = Mat((0.06, 0.06, 0.07), material="plastic")
RUBBER = Mat((0.10, 0.10, 0.10), material="rubber")
REDCABLE = Mat((0.62, 0.09, 0.07))
COPPER = Mat((0.72, 0.42, 0.22))
BRASS = Mat((0.78, 0.62, 0.28))
ORANGE_HV = Mat((0.95, 0.45, 0.05))
WHITE = Mat((0.86, 0.86, 0.84))
YELLOW = Mat((0.92, 0.72, 0.10))

# ---------------------------------------------------------------- small shape helpers


def prism_x(poly_zy, x0, x1):
    """A convex cross-section (z, y points, counter-clockwise seen from +x) pushed along x from x0 to x1."""
    P = [np.array([(x0, y, z) for z, y in poly_zy]), np.array([(x1, y, z) for z, y in poly_zy])]
    n = len(poly_zy)
    T = []
    for i in range(n):
        j = (i + 1) % n
        a, b, c, d = P[0][i], P[0][j], P[1][j], P[1][i]
        T += [(a, c, b), (a, d, c)]
    for i in range(1, n - 1):
        T.append((P[1][0], P[1][i + 1], P[1][i]))
        T.append((P[0][0], P[0][i], P[0][i + 1]))
    return clean(np.array(T))


def bevel_poly(pts, r, steps=2):
    """Rounds the corners of a convex polygon by about r."""
    out = []
    n = len(pts)
    for i in range(n):
        p0, p1, p2 = np.array(pts[i - 1], float), np.array(pts[i], float), np.array(pts[(i + 1) % n], float)
        a, b = p0 - p1, p2 - p1
        la, lb = np.linalg.norm(a), np.linalg.norm(b)
        k = min(r, la * 0.45, lb * 0.45)
        s, e = p1 + a / la * k, p1 + b / lb * k
        for t in np.linspace(0, 1, steps + 2):
            q = (1 - t) ** 2 * s + 2 * (1 - t) * t * p1 + t ** 2 * e
            out.append(tuple(q))
    return out


def bolt_heads(pts, axis, r=0.55, h=0.5, mat=None):
    """Little hex-ish bolt heads standing out along axis at each point (looks only)."""
    return [(cyl(p, axis, r, h, segs=6), mat or STEEL) for p in pts]


def ribbed_cyl(base, axis, r, length, ribs, depth=0.35, segs=22):
    """A cylinder with fins round it (alternator case)."""
    prof = [(0, 0), (r * 0.9, 0)]
    n = max(2, ribs)
    for k in range(n):
        h0 = length * (0.08 + 0.84 * k / n)
        h1 = h0 + length * 0.84 / n * 0.5
        prof += [(r - depth, h0), (r, h0 + 0.05), (r, h1), (r - depth, h1 + 0.05)]
    prof += [(r * 0.9, length), (0, length)]
    return lathe(prof, base, axis, segs)


# ---------------------------------------------------------------- engine parts (each returns [(tris, Mat)], bolts)


def engine_block(lo, hi, st):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1 = lo[0], hi[0]
    y0, y1 = lo[1], hi[1]
    zc, w = (lo[2] + hi[2]) / 2, (hi[2] - lo[2]) / 2
    H = y1 - y0
    mat = metal(st["block"])
    P = []
    ypan = y0 + H * 0.22   # oil pan top
    ycr = y0 + H * 0.55    # crankcase top / bank start
    if st["layout"] == "vee":
        sec = bevel_poly([(zc - w * 0.62, ypan), (zc + w * 0.62, ypan), (zc + w * 0.80, ycr), (zc + w * 0.98, y1 - H * 0.04),
                          (zc + w * 0.40, y1), (zc - w * 0.40, y1), (zc - w * 0.98, y1 - H * 0.04), (zc - w * 0.80, ycr)], H * 0.05)
    else:
        sec = bevel_poly([(zc - w * 0.62, ypan), (zc + w * 0.62, ypan), (zc + w * 0.72, ycr), (zc + w * 0.58, y1),
                          (zc - w * 0.58, y1), (zc - w * 0.72, ycr)], H * 0.05)
    L = x1 - x0
    bx0, bx1 = x0 + L * 0.10, x1 - L * 0.08
    P.append((prism_x(sec, bx0, bx1), mat))
    # oil pan with its flange and a sump
    P.append((rbox((bx0 + 0.5, ypan - 0.8, zc - w * 0.66), (bx1 - 0.5, ypan + 0.2, zc + w * 0.66), 0.3), DARK))
    P.append((rbox((bx0 + 1.0, y0 + H * 0.06, zc - w * 0.56), (bx1 - 1.0, ypan - 0.6, zc + w * 0.56), H * 0.05), BLACK))
    P.append((rbox((bx0 + L * 0.05, y0, zc - w * 0.42), (bx0 + L * 0.42, y0 + H * 0.10, zc + w * 0.42), H * 0.04), BLACK))
    P += [(cyl((bx0 + L * 0.2, y0 + 0.2, zc), (0, -1, 0), 0.9, 0.6, segs=6), STEEL)]   # drain plug
    # timing cover and balancer at the front (+x), bell housing at the back
    P.append((rbox((bx1, ypan, zc - w * 0.55), (bx1 + L * 0.05, y1 - H * 0.12, zc + w * 0.55), H * 0.06), mat if st["block"] != "iron" else ALU))
    P.append((cyl((bx1 + L * 0.05, ypan + H * 0.08, zc), (1, 0, 0), H * 0.16, L * 0.04, fillet=0.4, segs=24), DARK))
    P.append((cyl((bx1 + L * 0.09, ypan + H * 0.08, zc), (1, 0, 0), H * 0.12, L * 0.012, segs=24), STEEL))
    rb = min(w * 0.80, (y1 - ypan) * 0.55)   # bell housing: a short cone with a flange ring and ribs
    yb = ypan + H * 0.30
    bell = mat if st["block"] != "iron" else ALU
    P.append((lathe([(0, 0), (rb * 0.55, 0), (rb * 0.62, L * 0.02), (rb * 0.96, L * 0.075), (rb, L * 0.085), (rb * 0.9, L * 0.09), (0, L * 0.09)],
                    (bx0, yb, zc), (-1, 0, 0), 28), bell))
    for a in (0.5, 1.6, 2.6, 3.7, 4.7, 5.8):
        P.append((cyl((bx0 - L * 0.085, yb + rb * 0.97 * math.cos(a), zc + rb * 0.97 * math.sin(a)), (-1, 0, 0), rb * 0.06, L * 0.012, segs=6), STEEL))
    # freeze plugs and mount ears down each side
    for s in (-1, 1):
        zs = zc + s * w * (0.77 if st["layout"] == "vee" else 0.70)
        for k in range(3):
            xk = bx0 + (bx1 - bx0) * (0.2 + 0.3 * k)
            P.append((cyl((xk, ypan + H * 0.20, zs), (0, 0, s), H * 0.05, 0.3, segs=12), BRASS))
        P.append((rbox((bx0 + L * 0.40, ypan + H * 0.05, min(zs, zs + s * w * 0.16)),
                       (bx0 + L * 0.55, ypan + H * 0.22, max(zs, zs + s * w * 0.16)), 0.4), RUBBER))
    # oil filter and dipstick on the right side
    zf = zc - w * 0.80
    P.append((cyl((bx0 + L * 0.62, ypan + H * 0.10, zf), (0, 0, -1), H * 0.10, w * 0.22, fillet=0.4, segs=18),
              Mat((0.10, 0.25, 0.70)) if st.get("diesel") else Mat((0.90, 0.40, 0.08))))
    P.append((tube([(bx0 + L * 0.30, ypan + H * 0.10, zc - w * 0.70), (bx0 + L * 0.27, y1 + H * 0.05, zc - w * 0.92)], 0.25, segs=6), STEEL))
    P.append((cyl((bx0 + L * 0.27, y1 + H * 0.05, zc - w * 0.92), (0, 1, 0), 0.8, 0.5, segs=10), YELLOW))
    bolts = [(bx1 + L * 0.13 - L * 0.04, ypan + H * 0.08, zc)]  # balancer bolt
    for s in (-1, 1):
        zs = zc + s * w * (0.77 if st["layout"] == "vee" else 0.70)
        bolts += [(bx0 + L * 0.44, ypan + H * 0.14, zs + s * w * 0.16), (bx0 + L * 0.51, ypan + H * 0.14, zs + s * w * 0.16)]
    bolts += [(bx0 - L * 0.097, yb + rb * 0.97 * math.cos(a), zc + rb * 0.97 * math.sin(a)) for a in (0.5, 2.6, 3.7, 5.8)]
    return P, bolts


def valve_cover(lo, hi, st, ncyl, side=0, filler=False):
    """Head casting with its cover on top; side -1/1 tilts a vee bank's cover outward a little."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    H, W, L = y1 - y0, z1 - z0, x1 - x0
    zc = (z0 + z1) / 2
    P = []
    yh = y0 + H * 0.45
    P.append((rbox((x0, y0, z0), (x1, yh, z1), H * 0.08), metal(st["head"])))
    cov = Mat((0.85, 0.86, 0.88), "lib_chrome", 0.05) if st.get("chrome_cover") else Mat(st["cover"])
    P.append((rbox((x0 + L * 0.02, yh - 0.2, z0 + W * 0.04), (x1 - L * 0.02, yh + 0.5, z1 - W * 0.04), 0.25), DARK))  # gasket rail
    P.append((rbox((x0 + L * 0.04, yh + 0.4, z0 + W * 0.08), (x1 - L * 0.04, y1, z1 - W * 0.08), min(H, W) * 0.22), cov))
    # bolt heads round the cover's rail
    pts = [(x0 + L * f, yh + 0.5, z) for f in (0.12, 0.38, 0.62, 0.88) for z in (z0 + W * 0.06, z1 - W * 0.06)]
    P += bolt_heads(pts, (0, 1, 0), r=0.45, h=0.4)
    if st.get("coils"):
        for k in range(ncyl):
            xk = x0 + L * (k + 0.5) / ncyl
            P.append((rbox((xk - L * 0.035, y1 - 0.1, zc - W * 0.16), (xk + L * 0.035, y1 + H * 0.35, zc + W * 0.16), 0.5), BLACK))
            P.append((rbox((xk - L * 0.02, y1 + H * 0.30, zc + W * 0.10), (xk + L * 0.02, y1 + H * 0.45, zc + W * 0.26), 0.3), Mat((0.25, 0.25, 0.27))))
    elif st.get("diesel"):
        for k in range(ncyl):
            xk = x0 + L * (k + 0.5) / ncyl
            P.append((cyl((xk, y1 - 0.2, zc), (0, 1, 0), min(L / ncyl, W) * 0.12, H * 0.25, segs=10), STEEL))
        P.append((tube([(x0 + L * 0.05, y1 + H * 0.18, zc + W * 0.18), (x1 - L * 0.05, y1 + H * 0.18, zc + W * 0.18)], 0.35, segs=6), STEEL))
    else:
        for k in range(3):   # ribs along a classic stamped cover
            zk = z0 + W * (0.3 + 0.2 * k)
            P.append((rbox((x0 + L * 0.12, y1 - 0.2, zk - 0.3), (x1 - L * 0.12, y1 + 0.5, zk + 0.3), 0.25), cov))
    # badge plate along the cover
    P.append((rbox((x0 + L * 0.30, y1 - 0.05, zc - W * 0.06 + (W * 0.28 if st.get("coils") else 0)),
                   (x0 + L * 0.70, y1 + 0.25, zc + W * 0.06 + (W * 0.28 if st.get("coils") else 0)), 0.1), Mat(st.get("badge", (0.7, 0.7, 0.7)))))
    if filler:
        xf_ = x0 + L * 0.16
        zf = zc - W * 0.28 if st.get("coils") else zc
        P.append((cyl((xf_, y1 - 0.2, zf), (0, 1, 0), min(L, W) * 0.11, H * 0.30, fillet=0.3, segs=16), YELLOW if st.get("coils") else BLACK))
    bolts = [(x0 + L * f, yh + 0.5, z) for f in (0.12, 0.88) for z in (z0 + W * 0.06, z1 - W * 0.06)]
    return P, bolts


def intake_manifold(lo, hi, st, ncyl, head_z):
    """Inline engines: runners from the head's side down to a plenum along the side, throttle body at the front."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    H, L = y1 - y0, x1 - x0
    out = z0 if z0 < head_z else z1
    inn = z1 if z0 < head_z else z0
    s = 1 if out > inn else -1
    mat = Mat((0.12, 0.12, 0.13)) if st.get("coils") else metal(st["head"])
    P = []
    yp = y0 + H * 0.35
    P.append((rbox((x0 + L * 0.06, y0, min(out, out - s * (z1 - z0) * 0.45)), (x1 - L * 0.06, yp + H * 0.10, max(out, out - s * (z1 - z0) * 0.45)), H * 0.12), mat))
    for k in range(ncyl):
        xk = x0 + L * (k + 0.5) / ncyl
        pts = [(xk, y1 - H * 0.12, inn), (xk, y1, inn + s * (z1 - z0) * 0.25), (xk, yp + H * 0.3, out - s * (z1 - z0) * 0.25), (xk, yp, out - s * (z1 - z0) * 0.15)]
        P.append((tube(pts, min(L / ncyl * 0.28, H * 0.16), segs=10), mat))
    P.append((cyl((x1 - L * 0.06, yp, out - s * (z1 - z0) * 0.22), (1, 0, 0), H * 0.20, L * 0.08, fillet=0.3, segs=18), ALU))
    if st.get("hv"):
        P.append((tube([(x0, y0 + H * 0.2, out), (x1, y0 + H * 0.25, out)], 0.6, segs=8), ORANGE_HV))
    bolts = [(x0 + L * (k + 0.5) / ncyl, y1 - H * 0.14, inn + s * 0.4) for k in range(ncyl)]
    return P, bolts


def air_cleaner(lo, hi, st):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    H, L, W = y1 - y0, x1 - x0, z1 - z0
    xc, zc = (x0 + x1) / 2, (z0 + z1) / 2
    P = []
    if st.get("chrome_cover") or not st.get("coils") and not st.get("diesel"):
        r = min(L, W) / 2
        P.append((lathe([(0, 0), (r * 0.98, 0), (r, H * 0.15), (r * 0.98, H * 0.25)], (xc, y0, zc), (0, 1, 0), 32), CHROME))
        P.append((lathe([(r * 0.93, H * 0.22), (r * 0.93, H * 0.78)], (xc, y0, zc), (0, 1, 0), 32), Mat((0.82, 0.78, 0.65))))   # paper element
        P.append((lathe([(r * 0.98, H * 0.75), (r, H * 0.85), (r * 0.6, H), (0, H)], (xc, y0, zc), (0, 1, 0), 32), CHROME))
        P.append((cyl((xc, y1, zc), (0, 1, 0), r * 0.12, H * 0.25, segs=8), CHROME))   # wing nut
        P.append((rbox((xc - r * 0.28, y1 + H * 0.05, zc - 0.25), (xc + r * 0.28, y1 + H * 0.22, zc + 0.25), 0.2), CHROME))
        return P, [(xc, y1 + H * 0.12, zc)]
    # modern air box: lower case, lid with clips and ribs, a snorkel forward and a rubber duct to the throttle
    yl = y0 + H * 0.45
    case = BLACK
    P.append((rbox((x0 + L * 0.05, y0, z0 + W * 0.20), (x1 - L * 0.20, yl, z1 - W * 0.05), H * 0.15), case))
    P.append((rbox((x0 + L * 0.03, yl - 0.2, z0 + W * 0.18), (x1 - L * 0.18, y1, z1 - W * 0.03), H * 0.22), Mat((0.13, 0.13, 0.14))))
    for k in range(4):
        zk = z0 + W * (0.32 + 0.16 * k)
        P.append((rbox((x0 + L * 0.12, y1 - 0.1, zk - 0.25), (x1 - L * 0.28, y1 + 0.4, zk + 0.25), 0.2), Mat((0.13, 0.13, 0.14))))
    for xk in (x0 + L * 0.2, x1 - L * 0.35):
        for zk in (z0 + W * 0.18, z1 - W * 0.03):
            P.append((rbox((xk - 0.6, yl - 1.0, zk - 0.3), (xk + 0.6, yl + 1.0, zk + 0.3), 0.2), STEEL))   # clips
    P.append((tube([(x1 - L * 0.22, y0 + H * 0.3, zc + W * 0.2), (x1, y0 + H * 0.3, zc + W * 0.3)], H * 0.2, segs=14), case))   # snorkel
    # flexible duct (ribbed) back to the engine's middle
    pts = [(x0 + L * 0.10, y0 + H * 0.45, z0 + W * 0.20), (x0, y0 + H * 0.4, z0 + W * 0.05), (x0 - L * 0.05, y0 + H * 0.35, z0)]
    P.append((tube(pts, H * 0.22, segs=14), RUBBER))
    for t in (0.25, 0.5, 0.75):
        c = np.array(pts[0]) * (1 - t) + np.array(pts[-1]) * t
        P.append((torus(tuple(c), (np.array(pts[-1]) - np.array(pts[0])), H * 0.22, 0.25, segs=16, rsegs=6), RUBBER))
    return P, [(x0 + L * 0.2, yl + 1.0, z1 - W * 0.03), (x1 - L * 0.35, yl + 1.0, z0 + W * 0.18)]


def fan_local(R, depth, blades=7):
    """A cooling fan round the local z axis (the piece turns it to face along the car): hub, clutch and twisted
    blades. Returns [(tris, Mat)] in the piece's own space."""
    P = []
    P.append((cyl((0, 0, -depth * 0.5), (0, 0, 1), R * 0.22, depth, fillet=0.3, segs=20), DARK))
    P.append((lathe([(0, 0), (R * 0.20, 0), (R * 0.22, depth * 0.3), (R * 0.16, depth * 0.9), (0, depth * 0.9)], (0, 0, depth * 0.5), (0, 0, 1), 20),
              Mat((0.55, 0.50, 0.40))))   # viscous clutch
    for b in range(blades):
        a = 2 * math.pi * b / blades
        ca, sa = math.cos(a), math.sin(a)
        Tb = rbox((R * 0.20, -R * 0.11, -depth * 0.08), (R * 0.97, R * 0.11, depth * 0.08), min(R * 0.08, depth * 0.07))
        Tb = xf(Tb, krot('x', 0.45))                      # pitch
        Tb = xf(Tb, np.array([[ca, -sa, 0], [sa, ca, 0], [0, 0, 1]]))
        P.append((Tb, Mat((0.10, 0.10, 0.11))))
    return P


def starter(lo, hi, st):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1 = lo[0], hi[0]
    yc, zc = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    r = min(hi[1] - lo[1], hi[2] - lo[2]) / 2
    L = x1 - x0
    P = [(cyl((x0 + L * 0.30, yc, zc), (1, 0, 0), r * 0.92, L * 0.62, fillet=r * 0.15, segs=22), DARK),
         (cyl((x0 + L * 0.06, yc, zc), (1, 0, 0), r * 0.75, L * 0.24, segs=20), ALU),                     # nose
         (cyl((x0, yc, zc), (1, 0, 0), r * 0.40, L * 0.08, segs=14), STEEL),                               # pinion end
         (rbox((x0 + L * 0.20, yc - r * 0.95, zc - r * 0.95), (x0 + L * 0.30, yc + r * 0.95, zc + r * 0.95), r * 0.2), ALU),   # flange
         (cyl((x0 + L * 0.34, yc + r * 0.95, zc), (1, 0, 0), r * 0.45, L * 0.45, fillet=r * 0.1, segs=18), STEEL),   # solenoid
         (cyl((x0 + L * 0.80, yc + r * 0.95, zc), (1, 0, 0), r * 0.20, L * 0.06, segs=10), COPPER)]
    P += [(tube([(x0 + L * 0.86, yc + r * 0.95, zc), (x0 + L * 0.95, yc + r * 1.4, zc + r * 0.3), (x1, yc + r * 1.6, zc + r * 0.6)], r * 0.14, segs=8), REDCABLE)]
    for b in (x0 + L * 0.40, x0 + L * 0.82):   # through-bolts
        P.append((cyl((b, yc - r * 0.92, zc), (0, -1, 0), r * 0.10, r * 0.12, segs=6), STEEL))
    bolts = [(x0 + L * 0.25, yc + r * 0.75, zc + r * 0.75), (x0 + L * 0.25, yc - r * 0.75, zc - r * 0.75)]
    return P, bolts


def alternator(lo, hi, st):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1 = lo[0], hi[0]
    yc, zc = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    r = min(hi[1] - lo[1], hi[2] - lo[2]) / 2
    L = x1 - x0
    P = [(ribbed_cyl((x0, yc, zc), (1, 0, 0), r * 0.92, L * 0.70, 5), ALU),
         (lathe([(0, 0), (r * 0.6, 0), (r * 0.6, L * 0.05), (r * 0.4, L * 0.06), (r * 0.4, L * 0.12), (0, L * 0.12)], (x0 + L * 0.70, yc, zc), (1, 0, 0), 20), DARK),
         (cyl((x0 + L * 0.82, yc, zc), (1, 0, 0), r * 0.55, L * 0.14, segs=20), STEEL)]        # pulley
    for k in range(8):   # cooling fan slots on the front face
        a = 2 * math.pi * k / 8
        P.append((rbox((x0 + L * 0.69, yc + r * 0.55 * math.cos(a) - 0.2, zc + r * 0.55 * math.sin(a) - 0.2),
                       (x0 + L * 0.72, yc + r * 0.55 * math.cos(a) + 0.2, zc + r * 0.55 * math.sin(a) + 0.2), 0.1), BLACK))
    for s in (-1, 1):   # mounting ears
        P.append((rbox((x0 + L * 0.15, min(yc + s * r * 0.80, yc + s * r * 1.12), zc - r * 0.18),
                       (x0 + L * 0.30, max(yc + s * r * 0.80, yc + s * r * 1.12), zc + r * 0.18), 0.3), ALU))
    P.append((cyl((x0 + L * 0.02, yc + r * 0.3, zc), (-1, 0, 0), r * 0.12, L * 0.08, segs=8), COPPER))
    P.append((rbox((x0 - L * 0.02, yc - r * 0.5, zc - r * 0.3), (x0 + L * 0.04, yc - r * 0.1, zc + r * 0.3), 0.2), BLACK))
    bolts = [(x0 + L * 0.22, yc + r * 1.12, zc), (x0 + L * 0.22, yc - r * 1.12, zc)]
    return P, bolts


def water_pump(lo, hi, st):
    """Pump body on the block's front face (lo.x side), a snout forward to a pulley, an outlet neck and hose stub."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    yc, zc = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    r = min(hi[1] - lo[1], hi[2] - lo[2]) / 2
    L = max(hi[0] - lo[0], r * 1.2)
    x0 = hi[0] - L
    mat = metal(st["block"]) if st["block"] != "iron" else ALU
    P = [(rbox((x0, yc - r * 0.80, zc - r * 0.80), (x0 + L * 0.18, yc + r * 0.80, zc + r * 0.80), r * 0.35), mat),          # flange plate
         (lathe([(r * 0.70, 0), (r * 0.62, L * 0.30), (r * 0.30, L * 0.55), (r * 0.22, L * 0.78), (0, L * 0.78)], (x0 + L * 0.22, yc, zc), (1, 0, 0), 22), mat),
         (cyl((x0 + L * 0.72, yc, zc), (1, 0, 0), r * 0.55, L * 0.10, fillet=0.15, segs=22), STEEL),                      # pulley hub
         (lathe([(r * 0.30, 0), (r * 0.58, 0), (r * 0.58, L * 0.04), (r * 0.50, L * 0.08), (r * 0.58, L * 0.12), (r * 0.58, L * 0.16), (r * 0.30, L * 0.16)],
                (x0 + L * 0.82, yc, zc), (1, 0, 0), 22), STEEL),                                                         # grooved pulley
         (cyl((x0 + L * 0.25, yc + r * 0.5, zc + r * 0.55), (0.3, 0.6, 1), r * 0.20, r * 0.8, segs=10), mat),                # outlet neck
         (tube([(x0 + L * 0.3, yc + r * 0.9, zc + r * 1.2), (x0 + L * 0.4, yc + r * 1.3, zc + r * 1.6)], r * 0.18, segs=8), RUBBER)]
    pts = [(x0 + L * 0.22, yc + r * 0.78 * math.cos(a), zc + r * 0.78 * math.sin(a)) for a in (0.6, 2.2, 3.8, 5.4)]
    P += bolt_heads(pts, (1, 0, 0), r=max(0.4, r * 0.08), h=0.35)
    return P, [tuple(np.array(p) + (0.35, 0, 0)) for p in pts]


def radiator(lo, hi, st):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    H, W, L = y1 - y0, z1 - z0, max(x1 - x0, 2)
    core = Mat((1, 1, 1), "lib_radcore", 0.0)
    P = []
    yt0, yt1 = y0 + H * 0.10, y1 - H * 0.10
    Tc = box((x0, yt0, z0 + W * 0.02), (x1, yt1, z1 - W * 0.02))
    P.append((Tc, core))
    tank = Mat((0.12, 0.12, 0.13)) if st.get("coils") or st.get("diesel") else Mat((0.62, 0.42, 0.20))
    P.append((rbox((x0 - 0.5, yt1, z0), (x1 + 0.5, y1, z1), min(H * 0.04, L * 0.3)), tank))
    P.append((rbox((x0 - 0.5, y0, z0), (x1 + 0.5, yt0, z1), min(H * 0.04, L * 0.3)), tank))
    for z in (z0 - 0.4, z1 - 1.2):
        P.append((rbox((x0 - 0.3, y0, z), (x1 + 0.3, y1, z + 1.6), 0.3), DARK))
    P.append((cyl((x0 + L * 0.5, y1, z0 + W * 0.78), (0, 1, 0), H * 0.05, H * 0.04, fillet=0.3, segs=14), STEEL))
    P.append((tube([(x0, y1 - H * 0.06, z0 + W * 0.3), (x0 - L * 1.2, y1 - H * 0.04, z0 + W * 0.32)], H * 0.045, segs=10), RUBBER))
    P.append((tube([(x0, y0 + H * 0.06, z0 + W * 0.7), (x0 - L * 1.2, y0 + H * 0.05, z0 + W * 0.66)], H * 0.045, segs=10), RUBBER))
    bolts = [(x1 - 0.2, y1 + 0.1, z0 + 0.4), (x1 - 0.2, y1 + 0.1, z1 - 0.4)]
    return P, bolts


def core_uv(P, N, lo, hi):
    """The radiator core picture over the core's front face (tubes across, fins down)."""
    return np.column_stack([(P[:, 2] - lo[2]) / 6.0, (P[:, 1] - lo[1]) / 6.0])


def battery(lo, hi, st):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    H = y1 - y0
    label = Mat((1, 1, 1), "lib_battery", 0.0)
    P = [(rbox((x0 - 0.6, y0 - 0.8, z0 - 0.6), (x1 + 0.6, y0, z1 + 0.6), 0.3), DARK),
         (rbox((x0, y0, z0), (x1, y1 - H * 0.08, z1), 0.6), label),
         (rbox((x0 + 0.4, y1 - H * 0.10, z0 + 0.4), (x1 - 0.4, y1, z1 - 0.4), 0.4), BLACK)]
    zm, xm = (z0 + z1) / 2, (x0 + x1) / 2
    for x, mm in ((x0 + (x1 - x0) * 0.22, REDCABLE), (x1 - (x1 - x0) * 0.22, BLACK)):
        P.append((cyl((x, y1, zm), (0, 1, 0), 0.9, 1.0, fillet=0.2, segs=12), Mat((0.55, 0.55, 0.50))))
        P.append((tube([(x, y1 + 1.0, zm), (x, y1 + 2.0, zm + 1.5), (x, y1 + 1.0, z1 + 2)], 0.6, segs=8), mm))
    P.append((rbox((xm - 1.0, y1, z0 - 1.0), (xm + 1.0, y1 + 0.8, z1 + 1.0), 0.3), DARK))   # hold-down
    bolts = [(xm, y1 + 0.8, z0 - 0.8), (xm, y1 + 0.8, z1 + 0.8)]
    return P, bolts


def batt_uv(P, N, lo, hi):
    ax = np.argmax(np.abs(N), axis=1)
    U = np.zeros((len(P), 2))
    side = ax != 1
    U[side, 0] = np.where(ax[side] == 0, (P[side, 2] - lo[2]) / max(hi[2] - lo[2], 1e-3), (P[side, 0] - lo[0]) / max(hi[0] - lo[0], 1e-3))
    U[side, 1] = 1 - (P[side, 1] - lo[1]) / max(hi[1] - lo[1], 1e-3)
    U[~side] = 0.02
    return U


def exhaust_manifold(lo, hi, st, ncyl_bank, side):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    H, L, W = y1 - y0, x1 - x0, z1 - z0
    inner = z0 if side > 0 else z1   # side +1: left bank (z +)
    outer = z1 if side > 0 else z0
    mat = metal("iron")
    P = []
    ylog = y0 + H * 0.35
    r = min(H * 0.28, W * 0.40)
    P.append((tube([(x0 + L * 0.05, ylog, (inner + outer) / 2), (x1 - L * 0.10, ylog - H * 0.1, (inner + outer) / 2)], r, segs=12), mat))
    for k in range(ncyl_bank):
        xk = x0 + L * (k + 0.5) / ncyl_bank
        P.append((tube([(xk, y1, inner), (xk, y1 - H * 0.2, (inner + outer) / 2), (xk, ylog, (inner + outer) / 2)], r * 0.75, segs=10), mat))
        P.append((rbox((xk - L * 0.06, y1 - H * 0.15, min(inner, inner + side * 0.6)), (xk + L * 0.06, y1 + H * 0.05, max(inner, inner + side * 0.6)), 0.2), mat))
    P.append((cyl((x0 + L * 0.02, ylog, (inner + outer) / 2), (-1, -0.3, 0), r * 1.15, L * 0.06, segs=14), mat))   # outlet flange
    if st.get("coils") or st.get("diesel"):   # a heat shield over the modern ones
        P.append((rbox((x0 + L * 0.10, ylog + r * 0.7, min(inner, outer) + 0.2), (x1 - L * 0.15, ylog + r * 1.05, max(inner, outer) - 0.2), 0.3),
                  Mat((0.52, 0.52, 0.54))))
    bolts = [(x0 + L * (k + 0.5) / ncyl_bank, y1 + H * 0.05, inner + side * 0.6) for k in range(ncyl_bank)]
    return P, bolts


def plug_wires(m, st, wire_pieces, head_boxes):
    """The ignition (or diesel injection) wiring over the heads: coil harness on coil-on-plug engines, steel
    injector lines on diesels, classic plug wires with boots and a loom otherwise."""
    P, bolts = [], []
    for lo, hi in head_boxes:
        lo, hi = np.asarray(lo, float), np.asarray(hi, float)
        x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
        H, W, L = y1 - y0, z1 - z0, x1 - x0
        zc = (z0 + z1) / 2
        n = st["cyl"] // (2 if st["layout"] == "vee" else 1)
        xs = [x0 + L * (k + 0.5) / n for k in range(n)]
        if st.get("coils"):   # a loom along the coil plugs, a drop to each
            yl, zl = y1 + H * 0.40, zc + W * 0.30
            P.append((tube([(x0 - 1.0, yl - H * 0.2, zl)] + [(x, yl, zl) for x in (x0 + L * 0.05, x1 - L * 0.05)] + [(x1 + 2.0, yl - H * 0.3, zl - W * 0.2)], 0.95, segs=10),
                      Mat((0.14, 0.14, 0.15))))
            for x in xs:
                P.append((tube([(x, yl, zl), (x, y1 + H * 0.42, zc + W * 0.20)], 0.45, segs=6), BLACK))
                P.append((rbox((x - 0.9, y1 + H * 0.36, zc + W * 0.14), (x + 0.9, y1 + H * 0.50, zc + W * 0.27), 0.25), Mat((0.55, 0.55, 0.57))))   # plug-in connector
            for f in (0.25, 0.75):
                P.append((rbox((x0 + L * f - 1.0, yl - 1.3, zl - 1.0), (x0 + L * f + 1.0, yl + 1.3, zl + 1.0), 0.3), Mat((0.30, 0.30, 0.32))))
                bolts.append((x0 + L * f, yl + 0.9, zl))
        elif st.get("diesel"):   # injector lines from a rail on the side to each injector
            yr, zr = y0 + H * 0.6, z1 + 1.5
            P.append((tube([(x0, yr, zr), (x1, yr, zr)], 0.6, segs=8), STEEL))
            for x in xs:
                P.append((tube([(x, yr, zr), (x, y1 + H * 0.1, zr - 0.5), (x, y1 + H * 0.2, zc)], 0.3, segs=6), STEEL))
            bolts += [(x0 + L * 0.2, yr, zr + 0.6), (x0 + L * 0.8, yr, zr + 0.6)]
        else:   # plug wires down the outside of the head with boots, in a loom
            out = z1 if zc >= 0 else z0
            s = 1 if zc >= 0 else -1
            yl = y1 + 1.0
            for x in xs:
                P.append((tube([(x, y0 + H * 0.3, out + s * 0.8), (x, y1 - H * 0.2, out + s * 1.6), (x, yl, out + s * 0.6)], 0.42, segs=8), Mat((0.15, 0.30, 0.85))))
                P.append((cyl((x, y0 + H * 0.3, out + s * 0.8), (0, 0, -s), 0.75, 1.4, fillet=0.2, segs=10), Mat((0.85, 0.30, 0.10))))
            P.append((tube([(x0, yl, out + s * 0.6), (x1 + 3, yl + 2, out * 0.5)], 0.65, segs=8), Mat((0.15, 0.30, 0.85))))
            for f in (0.3, 0.7):
                P.append((rbox((x0 + L * f - 0.5, yl - 0.9, out + s * 0.6 - 0.9), (x0 + L * f + 0.5, yl + 0.9, out + s * 0.6 + 0.9), 0.3), BLACK))
                bolts.append((x0 + L * f, yl + 0.9, out + s * 0.6))
    return P, bolts


# ---------------------------------------------------------------- writing parts into the model


def _mesh_piece(name, part, region, special, sub, center, ext, rot=(0, 0, 0), node=None, uvfn=None, lo=None, hi=None):
    T, mat = sub
    T = np.asarray(T, float).reshape(-1, 3, 3)
    N = smooth_normals(T, 50.0)
    P = T.reshape(-1, 3)
    if uvfn is not None:
        U = uvfn(P, N, lo, hi)
    else:
        U = box_uv(P, N, mat.uv or 0.08)
    L = P - np.asarray(center)
    piece = {"name": name, "shape": "Original", "region": region, "pos": [round(float(v), 3) for v in center],
             "rot": list(rot), "size": [round(max(float(v), 0.02), 3) for v in ext], "color": [round(float(c), 4) for c in mat.color],
             "paint": False, "finish": getattr(mat, "finish", 0), "special": special, "part": part,
             "mesh": {"pos": [round(float(v), 3) for v in L.ravel()], "normal": [round(float(v), 4) for v in N.ravel()],
                      "uv": [round(float(v), 4) for v in U.ravel()]},
             "base": [round(max(float(v), 0.02), 3) for v in ext], "pivot": [0, 0, 0], "axis": [0, 0, 1], "texture": -1,
             "hidden": False, "spare": False, "detail": 0, "_lib": True, "material": material_of(mat)}
    piece["node"] = node
    if mat.picture:
        piece["picture"] = mat.picture
        piece["uv"] = 0
    return piece


def put_part(m, part, region, special, subs, rot=(0, 0, 0), uvfns=None, keep_names=()):
    """Replaces the part's stand-in pieces with the built ones. subs: [(tris, Mat)] in car space (or in the
    piece's own space when rot is given: they are placed round the stand-in's center). Pieces named in keep_names
    stay (sockets other parts measure from)."""
    old = [p for p in m.pieces if (p.get("part") or p["name"]) == part and p["name"] not in keep_names]
    if not old:
        return False
    node = {1: "#", 2: "$", 3: "^"}[region] + part
    allT = np.concatenate([np.asarray(t, float).reshape(-1, 3) for t, _ in subs])
    lo, hi = allT.min(0), allT.max(0)
    if rot != (0, 0, 0):   # own space: center on the stand-in's center
        c0 = np.array(old[0]["pos"], float)
        center, ext = c0, hi - lo
        off = -(lo + hi) / 2
        subs = [(np.asarray(t, float) + off, mt) for t, mt in subs]
        lo, hi = lo + off, hi + off
    else:
        center, ext = (lo + hi) / 2, hi - lo
    for p in old:
        m.pieces.remove(p)
    # group by material so each Mesh piece is one color/picture
    groups = {}
    for t, mt in subs:
        groups.setdefault((mt.color, mt.picture, mt.uv, getattr(mt, "finish", 0)), []).append((t, mt))
    for k, (key, lst) in enumerate(groups.items()):
        T = np.concatenate([np.asarray(t, float).reshape(-1, 3, 3) for t, _ in lst])
        uvfn = (uvfns or {}).get(key[1])
        if rot != (0, 0, 0):
            T = T + center   # pieces store car-space minus centre; own-space parts are already centred
        m.pieces.append(_mesh_piece(f"{part} {k + 1}", part, region, special, (T, lst[0][1]), center, ext, rot, node, uvfn, lo, hi))
    pics = pictures()
    if not hasattr(m, "pictures") or m.pictures is None:
        m.pictures = {}
    for key in groups:
        if key[1]:
            m.pictures[key[1]] = pics[key[1]]
    return True


def piece_world_box(p):
    sys.path.insert(0, HERE)
    from parts import piece_box
    lo, hi = piece_box(p)
    return np.array(lo, float), np.array(hi, float)


def part_world_box(m, part):
    ps = [p for p in m.pieces if (p.get("part") or p["name"]) == part]
    if not ps:
        return None
    boxes = [piece_world_box(p) for p in ps]
    return np.min([b[0] for b in boxes], 0), np.max([b[1] for b in boxes], 0)


def _piece(m, name):
    for p in m.pieces:
        if p["name"] == name:
            return p
    return None


def detail_engine(m, g=None):
    """The engine bay of a car made by parts.Model.drivetrain, rebuilt with library parts in the car's engine look.
    Inline engines get one cylinder head and an intake manifold (instead of the two vee banks)."""
    st = style_of(m)
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    blk = part_world_box(m, "Engine Block")
    if blk is None or _piece(m, "Engine Block") is None or _piece(m, "Engine Block").get("shape") == "Original":
        return False
    lo, hi = blk
    ncyl = st["cyl"]
    # heads first (they need the block's top)
    lh, rh = part_world_box(m, "Left Cylinder Head"), part_world_box(m, "Right Cylinder Head")
    head_boxes = []
    if lh is not None and rh is not None:
        head_boxes = [lh, rh]
        if st["layout"] == "vee":
            for side, part, (a, b) in ((1, "Left Cylinder Head", lh), (-1, "Right Cylinder Head", rh)):
                P, bolts = valve_cover(a, b, st, ncyl // 2, side, filler=(side > 0))
                put_part(m, part, 1, 0, P)
                m.lib_bolts[part] = bolts
        else:
            # one head over the middle of the block, the intake down the right side
            zc = (lo[2] + hi[2]) / 2
            w = (hi[2] - lo[2]) * 0.30
            a = np.array([lh[0][0], min(lh[0][1], rh[0][1]), zc - w])
            b = np.array([lh[1][0], max(lh[1][1], rh[1][1]), zc + w])
            head_boxes = [(a, b)]
            P, bolts = valve_cover(a, b, st, ncyl, 0, filler=True)
            for p in [p for p in m.pieces if (p.get("part") or p["name"]) == "Left Cylinder Head"]:
                p["part"] = "Cylinder Head"
            put_part(m, "Cylinder Head", 1, 0, P)
            m.lib_bolts["Cylinder Head"] = bolts
            ia = np.array([rh[0][0], rh[0][1] - (rh[1][1] - rh[0][1]) * 1.2, rh[0][2]])
            ib = np.array([rh[1][0], rh[1][1], zc - w])
            P, bolts = intake_manifold(ia, ib, st, ncyl, zc)
            for p in [p for p in m.pieces if (p.get("part") or p["name"]) == "Right Cylinder Head"]:
                p["part"] = "Intake Manifold"
            put_part(m, "Intake Manifold", 1, 0, P)
            m.lib_bolts["Intake Manifold"] = bolts
    P, bolts = engine_block(lo, hi, st)
    put_part(m, "Engine Block", 1, 1, P)
    m.lib_bolts["Engine Block"] = bolts
    for part, fn in (("Starter", starter), ("Alternator", alternator), ("Water Pump", water_pump), ("Air Filter", air_cleaner)):
        bx = part_world_box(m, part)
        if bx is None:
            continue
        if part == "Starter":   # tuck it against the block's lower side, just ahead of the bell housing
            a, b = np.array(bx[0], float), np.array(bx[1], float)
            ext = b - a
            ln, r = max(ext[0], ext[1], ext[2]), sorted(ext)[1] / 2
            zm, hw = (lo[2] + hi[2]) / 2, (hi[2] - lo[2]) / 2
            sgn = 1 if (a[2] + b[2]) / 2 >= zm else -1
            zs = zm + sgn * (hw * 0.62 + r * 0.9)
            ys = lo[1] + (hi[1] - lo[1]) * 0.30
            xs = lo[0] + (hi[0] - lo[0]) * 0.13
            bx = (np.array([xs, ys - r, zs - r]), np.array([xs + ln, ys + r, zs + r]))
        P, bolts = fn(bx[0], bx[1], st)
        if part in ("Starter", "Alternator", "Water Pump"):  # a bracket to the block, so it hangs on something
            c = (bx[0] + bx[1]) / 2
            zm, hw = (lo[2] + hi[2]) / 2, (hi[2] - lo[2]) / 2
            zt = min(max(c[2], zm - hw * 0.45), zm + hw * 0.45)   # into the block's side, not just its box
            yt = min(max(c[1], lo[1] + (hi[1] - lo[1]) * 0.3), hi[1] - 1.0)
            if abs(zt - c[2]) > 0.5 or abs(yt - c[1]) > 0.5:
                P.append((tube([tuple(c), (c[0], yt, zt)], max(0.6, min(bx[1] - bx[0]) * 0.12), segs=8, smooth=False), ALU))
        put_part(m, part, 1, 2 if part == "Starter" else 0, P)
        m.lib_bolts[part] = bolts
    bx = part_world_box(m, "Radiator")
    if bx is not None:
        P, bolts = radiator(bx[0], bx[1], st)
        put_part(m, "Radiator", 1, 0, P, uvfns={"lib_radcore": core_uv})
        m.lib_bolts["Radiator"] = bolts
    bx = part_world_box(m, "Battery")
    if bx is not None:
        P, bolts = battery(bx[0], bx[1], st)
        put_part(m, "Battery", 1, 0, P, uvfns={"lib_battery": batt_uv})
        m.lib_bolts["Battery"] = bolts
    fan = _piece(m, "Fan")
    if fan is not None and fan.get("shape") != "Original":
        R = fan["size"][0] / 2
        put_part(m, "Fan", 1, 3, fan_local(R, max(3.0, fan["size"][2])), rot=tuple(fan["rot"]))
        m.lib_bolts["Fan"] = [tuple(np.array(fan["pos"]) + np.array([2.0, 1.2, 1.2])), tuple(np.array(fan["pos"]) + np.array([2.0, -1.2, -1.2]))]
    ex = [p for p in m.pieces if p.get("part") == "Exhaust Manifold"]
    if ex and all(p.get("shape") != "Original" for p in ex):
        subs, bolts = [], []
        per_bank = ncyl // 2 if st["layout"] == "vee" else ncyl
        sides = (("Left", 1), ("Right", -1)) if st["layout"] == "vee" else (("Left", 1),)
        for side, s in sides:
            p = _piece(m, f"{side} Exhaust Manifold")
            if p is None:
                continue
            a, b = piece_world_box(p)
            P, bb = exhaust_manifold(a, b, st, per_bank, s)
            subs += P
            bolts += bb
        if st["layout"] != "vee":
            r = _piece(m, "Right Exhaust Manifold")
            if r is not None:
                m.pieces.remove(r)
        put_part(m, "Exhaust Manifold", 1, 0, subs)
        m.lib_bolts["Exhaust Manifold"] = bolts
    wires = [p for p in m.pieces if p.get("part") == "Spark Plug Wires"]
    heads = head_boxes
    if wires and heads and all(p.get("shape") != "Original" for p in wires):
        P, bolts = plug_wires(m, st, wires, heads)
        put_part(m, "Spark Plug Wires", 1, 0, P)
        m.lib_bolts["Spark Plug Wires"] = bolts
    return True


# ---------------------------------------------------------------- running gear (batch 2)

def brake(disc, caliper):
    """Vented rotor with its hat, a caliper with two bolts and a hose stub, round the stand-in disc."""
    (dlo, dhi), (clo, chi) = disc, caliper
    c = (dlo + dhi) / 2
    R = min(dhi[0] - dlo[0], dhi[1] - dlo[1]) / 2
    t = max(dhi[2] - dlo[2], 1.6)
    out = 1 if c[2] > 0 else -1
    z0 = c[2] - t / 2
    P = [(lathe([(R * 0.42, 0), (R, 0), (R, t * 0.40), (R * 0.45, t * 0.40)], (c[0], c[1], z0), (0, 0, 1), 32), STEEL),
         (lathe([(R * 0.45, t * 0.60), (R, t * 0.60), (R, t), (R * 0.42, t)], (c[0], c[1], z0), (0, 0, 1), 32), STEEL),
         (lathe([(R * 0.50, t * 0.40), (R * 0.96, t * 0.40), (R * 0.96, t * 0.60), (R * 0.50, t * 0.60)], (c[0], c[1], z0), (0, 0, 1), 32), DARK),  # vanes
         (lathe([(0, 0), (R * 0.45, 0), (R * 0.45, t * 1.6), (R * 0.20, t * 1.9), (0, t * 1.9)], (c[0], c[1], z0 if out > 0 else z0 + t), (0, 0, out), 24), DARK)]
    for k in range(5):   # wheel studs
        a = 2 * math.pi * k / 5
        P.append((cyl((c[0] + R * 0.30 * math.cos(a), c[1] + R * 0.30 * math.sin(a), z0 + (t * 1.9 if out > 0 else t - t * 1.9)), (0, 0, out), R * 0.04, t * 0.8, segs=6), STEEL))
    cc = (clo + chi) / 2
    ext = chi - clo
    P.append((rbox(clo, chi, min(ext) * 0.25), Mat((0.74, 0.09, 0.07))))
    P.append((rbox((clo[0] - ext[0] * 0.1, clo[1] + ext[1] * 0.25, cc[2] - t * 0.8), (chi[0] + ext[0] * 0.1, chi[1] - ext[1] * 0.25, cc[2] + t * 0.8), 0.3), DARK))
    P.append((tube([(cc[0], chi[1], cc[2] - out * ext[2] * 0.3), (cc[0] + ext[0], chi[1] + ext[1] * 0.6, cc[2] - out * ext[2])], 0.5, segs=8), RUBBER))
    bolts = [(cc[0] - ext[0] * 0.3, clo[1] + ext[1] * 0.2, cc[2] - out * ext[2] * 0.55), (cc[0] - ext[0] * 0.3, chi[1] - ext[1] * 0.2, cc[2] - out * ext[2] * 0.55)]
    return P, bolts


def shock(lo, hi, coil=False):
    """A shock absorber standing in its box: body, dust boot, chrome rod and eye mounts."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    c = (lo + hi) / 2
    H = hi[1] - lo[1]
    r = min(hi[0] - lo[0], hi[2] - lo[2]) / 2
    P = [(cyl((c[0], lo[1] + H * 0.08, c[2]), (0, 1, 0), r, H * 0.50, fillet=r * 0.2, segs=14), Mat((0.85, 0.72, 0.10))),
         (cyl((c[0], lo[1] + H * 0.58, c[2]), (0, 1, 0), r * 0.35, H * 0.30, segs=10), CHROME),
         (lathe([(r * 0.5, 0), (r * 0.9, H * 0.04), (r * 0.6, H * 0.08), (r * 0.9, H * 0.12), (r * 0.5, H * 0.16)], (c[0], lo[1] + H * 0.70, c[2]), (0, 1, 0), 12), RUBBER),
         (torus((c[0], lo[1] + H * 0.05, c[2]), (0, 0, 1), r * 0.55, r * 0.22, segs=14, rsegs=6), STEEL),
         (torus((c[0], hi[1] - H * 0.05, c[2]), (0, 0, 1), r * 0.55, r * 0.22, segs=14, rsegs=6), STEEL)]
    bolts = [(c[0], lo[1] + H * 0.05, c[2] + r * 0.5), (c[0], hi[1] - H * 0.05, c[2] + r * 0.5)]
    return P, bolts


def driveshaft(lo, hi):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    yc, zc = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    r = min(hi[1] - lo[1], hi[2] - lo[2]) / 2
    x0, x1 = lo[0], hi[0]
    L = x1 - x0
    P = [(cyl((x0 + r * 2.4, yc, zc), (1, 0, 0), r, L - r * 4.8, segs=16), Mat((0.30, 0.31, 0.33)))]
    for xe, d in ((x0, 1), (x1, -1)):
        P.append((cyl((xe + d * r * 1.6, yc, zc), (d, 0, 0), r * 1.15, r * 0.8, fillet=0.2, segs=16), STEEL))   # weld yoke base
        for s in (-1, 1):   # yoke ears
            P.append((rbox((min(xe, xe + d * r * 1.6), yc + s * r * 0.55 - r * 0.25, zc - r * 0.9), (max(xe, xe + d * r * 1.6), yc + s * r * 0.55 + r * 0.25, zc + r * 0.9), 0.3), STEEL))
        P.append((cyl((xe + d * r * 0.8, yc, zc - r * 1.1), (0, 0, 1), r * 0.28, r * 2.2, segs=8), DARK))   # u-joint cross
        P.append((cyl((xe + d * r * 0.8, yc - r * 1.1, zc), (0, 1, 0), r * 0.28, r * 2.2, segs=8), DARK))
    P.append((cyl((x0 + L * 0.5 - r * 0.3, yc, zc), (1, 0, 0), r * 1.05, r * 0.6, segs=16), STEEL))   # balance weight band
    bolts = [(x0 + r * 0.4, yc + r * 1.1, zc), (x0 + r * 0.4, yc - r * 1.1, zc), (x1 - r * 0.4, yc + r * 1.1, zc), (x1 - r * 0.4, yc - r * 1.1, zc)]
    return P, bolts


def rear_axle(lo, hi):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    xc, yc = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
    r = min(hi[0] - lo[0], hi[1] - lo[1]) / 2
    z0, z1 = lo[2], hi[2]
    zc = (z0 + z1) / 2
    W = z1 - z0
    iron = metal("iron_dark")
    P = [(cyl((xc, yc, z0 + W * 0.03), (0, 0, 1), r * 0.70, W * 0.94, segs=16), iron)]
    P.append((lathe([(0, 0), (r * 1.7, r * 0.2), (r * 2.1, r * 1.2), (r * 2.0, r * 2.2), (r * 1.4, r * 2.8), (0, r * 3.0)], (xc + r * 1.4, yc, zc), (-1, 0, 0), 24), iron))  # pumpkin
    P.append((lathe([(0, 0), (r * 2.0, 0), (r * 2.05, r * 0.3), (r * 1.6, r * 0.7), (0, r * 0.75)], (xc - r * 1.5, yc, zc), (-1, 0, 0), 24), STEEL))  # cover
    P.append((cyl((xc + r * 1.4, yc, zc), (1, 0, 0), r * 0.8, r * 1.4, segs=16), iron))   # pinion snout
    P.append((cyl((xc + r * 2.8, yc, zc), (1, 0, 0), r * 0.9, r * 0.3, segs=16), STEEL))  # pinion flange
    for zz in (z0, z1):   # axle ends: brake backing flanges
        d = 1 if zz == z0 else -1
        P.append((cyl((xc, yc, zz), (0, 0, d), r * 1.6, r * 0.35, segs=20), STEEL))
    for k in range(10):   # cover bolts
        a = 2 * math.pi * k / 10
        P.append((cyl((xc - r * 2.2, yc + r * 1.7 * math.cos(a), zc + r * 1.7 * math.sin(a)), (-1, 0, 0), r * 0.12, r * 0.15, segs=6), STEEL))
    for s in (-1, 1):   # spring perches
        P.append((rbox((xc - r * 1.2, yc + r * 0.6, zc + s * W * 0.32 - r * 0.6), (xc + r * 1.2, yc + r * 1.0, zc + s * W * 0.32 + r * 0.6), 0.2), DARK))
    bolts = [(xc - r * 0.8, yc + r * 1.0, zc + s * W * 0.32 + t) for s in (-1, 1) for t in (-r * 0.4, r * 0.4)]
    return P, bolts


def exhaust_pipe(lo, hi, modern=True):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    yc, zc = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    r = min(hi[1] - lo[1], hi[2] - lo[2]) / 2
    x0, x1 = lo[0], hi[0]
    L = x1 - x0
    rust = Mat((0.42, 0.36, 0.30))
    P = [(cyl((x0, yc, zc), (1, 0, 0), r, L, segs=14), rust)]
    if modern and L > r * 12:   # catalytic converter near the front
        xa = x1 - L * 0.30
        P.append((lathe([(r, 0), (r * 2.0, r * 1.5), (r * 2.0, r * 6.5), (r, r * 8)], (xa, yc, zc), (1, 0, 0), 20), Mat((0.66, 0.66, 0.68))))
        P.append((rbox((xa + r * 1.6, yc + r * 1.9, zc - r * 1.6), (xa + r * 6.4, yc + r * 2.3, zc + r * 1.6), 0.3), Mat((0.80, 0.80, 0.82))))   # heat shield
    for xf_ in (x0 + r * 0.4, x1 - r * 0.4):   # flanges
        P.append((cyl((xf_ - r * 0.3, yc, zc), (1, 0, 0), r * 1.6, r * 0.6, segs=14), rust))
    for xh in (x0 + L * 0.25, x0 + L * 0.65):  # rubber hangers
        P.append((tube([(xh, yc + r, zc), (xh, yc + r * 2.6, zc)], r * 0.3, segs=6, smooth=False), RUBBER))
    bolts = [(x0 + r * 0.1, yc + r * 1.25, zc), (x0 + r * 0.1, yc - r * 1.25, zc), (x1 - r * 0.1, yc + r * 1.25, zc), (x1 - r * 0.1, yc - r * 1.25, zc)]
    return P, bolts


def muffler(body, tail):
    (lo, hi) = body
    yc, zc = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    r = min(hi[1] - lo[1], hi[2] - lo[2]) / 2
    x0, x1 = lo[0], hi[0]
    L = x1 - x0
    shell = lathe([(0, 0), (r * 0.9, 0), (r, r * 0.25), (r, L - r * 0.25), (r * 0.9, L), (0, L)], (x0, yc, zc), (1, 0, 0), 24)
    shell = shell.copy(); shell[..., 2] = zc + (shell[..., 2] - zc) * 1.35   # oval
    P = [(shell, Mat((0.55, 0.55, 0.57)))]
    for xs in (x0 + L * 0.06, x1 - L * 0.06):   # rolled seams
        P.append((torus((xs, yc, zc), (1, 0, 0), r * 0.98, 0.35, segs=24, rsegs=6), STEEL))
    P.append((cyl((x1, yc, zc), (1, 0, 0), r * 0.38, r * 0.9, segs=12), Mat((0.42, 0.36, 0.30))))   # inlet
    bolts = [(x1 + r * 0.7, yc + r * 0.45, zc), (x1 + r * 0.7, yc - r * 0.45, zc)]
    if tail is not None:
        tlo, thi = tail
        ty, tz = (tlo[1] + thi[1]) / 2, (tlo[2] + thi[2]) / 2
        tr = min(thi[1] - tlo[1], thi[2] - tlo[2]) / 2
        P.append((cyl((tlo[0] + tr * 3, ty, tz), (1, 0, 0), tr, thi[0] - tlo[0] - tr * 3, segs=12), Mat((0.42, 0.36, 0.30))))
        P.append((lathe([(tr * 1.05, 0), (tr * 1.35, 0), (tr * 1.35, tr * 3.2), (tr * 1.05, tr * 3.2)], (tlo[0], ty, tz), (1, 0, 0), 18), CHROME))   # chrome tip
    return P, bolts


def fuel_tank(lo, hi):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    ext = hi - lo
    P = [(rbox(lo, hi, min(ext) * 0.35, steps=3), Mat((0.25, 0.26, 0.28)))]
    for f in (0.25, 0.75):   # straps
        x = lo[0] + ext[0] * f
        P.append((rbox((x - 1.0, lo[1] - 0.4, lo[2] - 0.3), (x + 1.0, lo[1] + 0.2, hi[2] + 0.3), 0.2), STEEL))
        for zz in (lo[2] - 0.3, hi[2] + 0.3):
            P.append((rbox((x - 1.0, lo[1] - 0.4, zz - 0.3), (x + 1.0, hi[1] + 0.4, zz + 0.3), 0.2), STEEL))
    P.append((tube([(lo[0] + ext[0] * 0.5, hi[1], hi[2] - ext[2] * 0.15), (lo[0] + ext[0] * 0.4, hi[1] + ext[1] * 0.6, hi[2] + 2)], min(ext) * 0.12, segs=10), RUBBER))  # filler
    P.append((cyl((lo[0] + ext[0] * 0.35, hi[1] - 0.2, lo[2] + ext[2] * 0.4), (0, 1, 0), min(ext) * 0.25, 0.8, segs=16), STEEL))   # sender
    bolts = [(lo[0] + ext[0] * f, lo[1] - 0.4, zz) for f in (0.25, 0.75) for zz in (lo[2] - 0.3, hi[2] + 0.3)]
    return P, bolts


def fuel_pump(lo, hi):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    yc, zc = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    r = min(hi[1] - lo[1], hi[2] - lo[2]) / 2
    x0, x1 = lo[0], hi[0]
    L = x1 - x0
    P = [(cyl((x0 + L * 0.12, yc, zc), (1, 0, 0), r * 0.9, L * 0.76, fillet=r * 0.2, segs=16), Mat((0.62, 0.62, 0.65))),
         (cyl((x0, yc, zc), (1, 0, 0), r * 0.3, L * 0.14, segs=8), BRASS), (cyl((x1 - L * 0.12, yc, zc), (1, 0, 0), r * 0.3, L * 0.12, segs=8), BRASS),
         (rbox((x0 + L * 0.35, yc - r * 1.2, zc - r * 1.1), (x0 + L * 0.65, yc - r * 0.8, zc + r * 1.1), 0.2), STEEL),
         (rbox((x0 + L * 0.42, yc + r * 0.8, zc - r * 0.25), (x0 + L * 0.58, yc + r * 1.2, zc + r * 0.25), 0.2), BLACK)]
    return P, [(x0 + L * 0.4, yc - r * 1.2, zc + r * 0.9), (x0 + L * 0.6, yc - r * 1.2, zc - r * 0.9)]


def detail_running(m, g=None):
    """Running gear of a parts.Model car (drivetrain + kit pieces) rebuilt with library parts."""
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    done = []
    for side in ("Left", "Right"):
        for where in ("Front", "Rear"):
            part = f"{side} {where} Brake"
            d, c = _piece(m, part + " Disc"), _piece(m, part + " Caliper")
            if d is None or c is None or d.get("shape") == "Original":
                continue
            P, bolts = brake(piece_world_box(d), piece_world_box(c))
            put_part(m, part, 3, 0, P)
            m.lib_bolts[part] = bolts
            done.append(part)
    for part in ("Front Shocks", "Rear Shocks"):
        pcs = [p for p in m.pieces if p.get("part") == part and p.get("shape") != "Original"]
        if not pcs:
            continue
        subs, bolts = [], []
        for p in pcs:
            P, b = shock(*piece_world_box(p))
            subs += P
            bolts += b
        put_part(m, part, 3, 0, subs)
        m.lib_bolts[part] = bolts
        done.append(part)
    for part, fn in (("Driveshaft", driveshaft), ("Rear Axle", rear_axle), ("Exhaust Pipe", exhaust_pipe), ("Fuel Tank", fuel_tank), ("Fuel Pump", fuel_pump)):
        p = _piece(m, part)
        if p is None or p.get("shape") == "Original" or p.get("shape") not in ("Round", "Box"):
            continue
        P, bolts = fn(*piece_world_box(p))
        put_part(m, part, 3, 0, P)
        m.lib_bolts[part] = bolts
        done.append(part)
    mu = _piece(m, "Muffler")
    if mu is not None and mu.get("shape") == "Round":
        tp = _piece(m, "Tail Pipe")
        P, bolts = muffler(piece_world_box(mu), piece_world_box(tp) if tp is not None else None)
        put_part(m, "Muffler", 3, 0, P)
        m.lib_bolts["Muffler"] = bolts
        done.append("Muffler")
    return done


# ---------------------------------------------------------------- interior (batch 3)

def _lean(T, pivot, deg):
    """Leans triangles back about a z axis through pivot (seat backs)."""
    return xf(T, krot('z', math.radians(deg)), pivot=pivot)


def seat(cushion, back_h, color, racing=False, stripe=None, lean=10.0):
    """A seat on its cushion box: bolstered cushion, a leaning back with bolsters and a headrest on posts, rails."""
    lo, hi = np.asarray(cushion[0], float), np.asarray(cushion[1], float)
    ext = hi - lo
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    zc = (z0 + z1) / 2
    W, D = ext[2], ext[0]
    if max(color) < 0.14:   # near-black vinyl reads as a hole in the bin: lift it to a dark charcoal
        color = (0.27, 0.27, 0.29)
    cloth = Mat(color)
    dark = Mat(tuple(c * 0.72 for c in color))
    P = [(rbox((x0 + D * 0.02, y0 + ext[1] * 0.25, z0 + W * 0.16), (x1, y1, z1 - W * 0.16), ext[1] * 0.4, steps=2), cloth)]
    bol = 0.22 if racing else 0.14
    for s in (-1, 1):   # cushion bolsters
        za, zb = (z0, z0 + W * bol) if s < 0 else (z1 - W * bol, z1)
        P.append((rbox((x0, y0 + ext[1] * 0.2, za), (x1, y1 + ext[1] * (0.45 if racing else 0.2), zb), W * 0.06, steps=2), dark))
    P.append((rbox((x0 + D * 0.05, y0 - ext[1] * 0.2, z0 + W * 0.1), (x1 - D * 0.05, y0 + ext[1] * 0.3, z1 - W * 0.1), 0.4), BLACK))   # pan
    for zz in (z0 + W * 0.2, z1 - W * 0.2):   # rails
        P.append((rbox((x0 - D * 0.05, y0 - ext[1] * 0.6, zz - 0.6), (x1 + D * 0.15, y0 - ext[1] * 0.2, zz + 0.6), 0.2), STEEL))
    # back: built standing at the cushion's rear edge, then leaned back
    bx0, bx1 = x0 - D * 0.02, x0 + D * 0.24
    yb0, yb1 = y1 - ext[1] * 0.2, y1 + back_h
    B = [(rbox((bx0 + D * 0.03, yb0, z0 + W * 0.16), (bx1, yb1 - back_h * (0.05 if racing else 0.18), z1 - W * 0.16), D * 0.08, steps=2), cloth)]
    for s in (-1, 1):
        za, zb = (z0, z0 + W * bol) if s < 0 else (z1 - W * bol, z1)
        B.append((rbox((bx0, yb0, za), (bx1 + D * (0.14 if racing else 0.06), yb1 - back_h * (0.05 if racing else 0.25), zb), W * 0.06, steps=2), dark))
    if racing:   # harness slots and the stripe
        for zz in (zc - W * 0.15, zc + W * 0.15):
            B.append((rbox((bx1 - 0.1, yb1 - back_h * 0.22, zz - W * 0.05), (bx1 + 0.25, yb1 - back_h * 0.12, zz + W * 0.05), 0.15), BLACK))
        if stripe:
            B.append((rbox((bx1 - 0.05, yb0 + back_h * 0.1, zc - W * 0.06), (bx1 + 0.2, yb1 - back_h * 0.3, zc + W * 0.06), 0.1), Mat(stripe)))
    else:   # headrest on two posts
        hy0 = yb1 - back_h * 0.12
        for zz in (zc - W * 0.12, zc + W * 0.12):
            B.append((cyl((bx0 + D * 0.12, hy0 - back_h * 0.08, zz), (0, 1, 0), 0.45, back_h * 0.14, segs=8), STEEL))
        B.append((rbox((bx0 + D * 0.03, hy0, zc - W * 0.25), (bx1 + D * 0.02, yb1 + back_h * 0.06, zc + W * 0.25), D * 0.07, steps=2), cloth))
    P += [(_lean(T, (x0, y1, zc), lean), mt) for T, mt in B]
    bolts = [(x0 - D * 0.02, y0 - ext[1] * 0.2, zz) for zz in (z0 + W * 0.2, z1 - W * 0.2)] + [(x1 + D * 0.12, y0 - ext[1] * 0.2, zz) for zz in (z0 + W * 0.2, z1 - W * 0.2)]
    return P, bolts


def steering_wheel_local(R, airbag=True):
    """Steering wheel round the local z axis (the piece's rot turns it into place): rim, three spokes, hub/airbag, column stub."""
    r = max(R * 0.085, 0.8)
    P = [(torus((0, 0, 0), (0, 0, 1), R - r, r, segs=36, rsegs=10), Mat((0.08, 0.08, 0.09)))]
    for a in (math.pi / 2 + math.pi, math.pi / 2 + math.pi / 2 + 0.35, math.pi / 2 - math.pi / 2 - 0.35):
        e = np.array([math.cos(a), math.sin(a), 0]) * (R - r)
        P.append((tube([(0, 0, -0.2), tuple(e * 0.55 + np.array([0, 0, -0.4])), tuple(e)], r * 0.75, segs=8), Mat((0.12, 0.12, 0.13))))
    if airbag:
        P.append((rbox((-R * 0.32, -R * 0.26, -R * 0.12), (R * 0.32, R * 0.26, R * 0.10), R * 0.08, steps=2), Mat((0.10, 0.10, 0.11))))
        P.append((rbox((-R * 0.08, -R * 0.04, R * 0.08), (R * 0.08, R * 0.04, R * 0.13), 0.1), Mat((0.70, 0.70, 0.72))))
    else:
        P.append((cyl((0, 0, -R * 0.1), (0, 0, 1), R * 0.2, R * 0.2, fillet=0.3, segs=16), CHROME))
    P.append((cyl((0, 0, -R * 0.1), (0, 0, -1), R * 0.12, R * 0.45, segs=12), Mat((0.10, 0.10, 0.11))))
    return P


def detail_interior(m, g=None):
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    done = []
    for part, cushions, racing in (("Seats", ("Left Seat", "Right Seat"), False), ("Bucket Seats", ("Left Bucket Cushion", "Right Bucket Cushion"), True)):
        cs = [_piece(m, c) for c in cushions]
        if not all(cs) or any(c.get("shape") == "Original" for c in cs):
            continue
        backs = [_piece(m, c.replace("Cushion", "Back") if racing else c + " Back") for c in cushions]
        stripe = _piece(m, "Left Bucket Stripe")
        subs, bolts = [], []
        for c, b in zip(cs, backs):
            bh = (b["size"][1] if b else 30) * 0.95
            P, bb = seat(piece_world_box(c), bh, tuple(c["color"]), racing, tuple(stripe["color"]) if (racing and stripe) else None,
                         lean=(b["rot"][2] if b else 10.0))
            subs += P
            bolts += bb
        put_part(m, part, 2, 0, subs)
        m.lib_bolts[part] = bolts
        done.append(part)
    sw = _piece(m, "Steering Wheel")
    if sw is not None and sw.get("shape") == "Wheel":
        R = sw["size"][0] / 2
        put_part(m, "Steering Wheel", 2, 0, steering_wheel_local(R, airbag=True), rot=tuple(sw["rot"]))
        c = np.array(sw["pos"], float)
        m.lib_bolts["Steering Wheel"] = [tuple(c), tuple(c + np.array([0, 0.6, 0]))]
        done.append("Steering Wheel")
    return done


def refresh_swap_copies(m):
    """Upgrades that are a recolored copy of a stock part (tuner.SWAP_COPIES: cold air intake, cat-back exhaust,
    limited-slip axle, heavy-duty battery...) were copied before the library detailed the stock part: copy the
    detailed pieces again, in the upgrade's color where it has one, with the stock part's bolts."""
    import copy
    import tuner
    for stock, up, color, _, _ in tuner.SWAP_COPIES:
        src = [p for p in m.pieces if (p.get("part") or p["name"]) == stock]
        old = [p for p in m.pieces if (p.get("part") or p["name"]) == up]
        if not src or not old or not any(p.get("_lib") for p in src):
            continue
        keep = old[0]
        m.pieces = [p for p in m.pieces if (p.get("part") or p["name"]) != up]
        for p in src:
            q = copy.deepcopy(p)
            q["name"] = f"{up} {p['name']}" if p["name"] != stock else up
            q["part"] = up
            if q.get("node"):
                q["node"] = q["node"][0] + up
            if color is not None and not q.get("picture"):
                q["color"] = list(color)
                q["material"] = material_of(Mat(color))
            q["region"] = keep.get("region", q.get("region"))
            m.pieces.append(q)
        lb = getattr(m, "lib_bolts", {})
        if stock in lb:
            lb[up] = [list(b) for b in lb[stock]]
