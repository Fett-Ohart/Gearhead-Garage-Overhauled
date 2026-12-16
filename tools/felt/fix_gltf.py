# Blender glTF -> what the game's loader reads: node "matrix" (not TRS), sRGB base colors. Keeps indices.
import json, sys
for path in sys.argv[1:]:
    g = json.load(open(path))
    def srgb(c): return 12.92 * c if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055
    for mt in g.get("materials", []):
        p = mt.get("pbrMetallicRoughness", {})
        if "baseColorFactor" in p: p["baseColorFactor"] = [srgb(c) for c in p["baseColorFactor"][:3]] + [p["baseColorFactor"][3]]
    for n in g["nodes"]:
        t = n.pop("translation", None); r = n.pop("rotation", None); s = n.pop("scale", None)
        if r or s: raise SystemExit("rotation/scale left on " + n.get("name", ""))
        if t: n["matrix"] = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, t[0], t[1], t[2], 1]
    json.dump(g, open(path, "w"))
