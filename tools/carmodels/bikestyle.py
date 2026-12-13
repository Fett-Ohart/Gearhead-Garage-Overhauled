"""Style pass for the shipped bikes, so they sit with the Enhanced official cars: duller chrome, softer blacks,
chunkier tubes, fewer and thicker spokes and cooling fins, and car-style detail textures (Model Creator finishes
5-9: Metal on chrome, Cast on engine metal, Vinyl on seats, Gauge on dials, Rubber on tyres). Applied to every bike
model before MAKE CAR; src/modeler.cpp bike_style() does the same to the Model Creator's bike ready parts."""
from parts import WHITE, PLAIN, LIGHT, GLASSF, ENGINE

METAL, CAST, VINYL, GAUGE, RUBBER = 5, 6, 7, 8, 9

CHROME_TO = (0.66, 0.66, 0.69)   # the cars' chrome reads as light grey, not white
BLACK_TO = (0.17, 0.17, 0.18)    # the cars never use near-black on big parts
METAL_SCALE = 0.9                # alloy and silver a touch darker


def _grey(c, tol=0.05):
    return max(c) - min(c) <= tol


def style(m):
    keep = []
    fins = {}
    for p in m.pieces:
        c = tuple(p["color"])
        if not p.get("paint") and p.get("finish") not in (LIGHT, GLASSF) and not p.get("picture"):  # (pictured pieces keep white)
            if _grey(c) and min(c) >= 0.8 and c != tuple(WHITE):
                p["color"] = list(CHROME_TO)
            elif _grey(c) and max(c) < 0.12 and p.get("tyre", 0) != 1:
                p["color"] = list(BLACK_TO)
            elif _grey(c) and 0.6 <= min(c) < 0.8:
                p["color"] = [round(v * METAL_SCALE, 3) for v in c]
        c = tuple(p["color"])
        if p.get("finish", PLAIN) == PLAIN and not p.get("paint") and not p.get("picture"):
            nm = p["name"]
            if p.get("tyre", 0) == 1:
                p["finish"] = RUBBER
            elif any(w in nm for w in ("Speedometer", "Tachometer", "Gauge", "Clock")):
                p["finish"] = GAUGE
                p["color"] = [0.92, 0.92, 0.9]
            elif "Seat" in nm and max(c) < 0.6 and not p.get("shape") == "Tube":
                p["finish"] = VINYL
            elif _grey(c) and min(c) >= 0.6:
                p["finish"] = METAL
            elif p.get("region") == ENGINE and _grey(c) and 0.25 <= min(c) < 0.6:
                p["finish"] = CAST
        if "thick" in p and not p.pop("keep_thick", False):  # (keep_thick: belts and straps stay thin)
            p["thick"] = round(max(p["thick"] * 1.25, 2.2), 2)
        if p.get("shape") == "Wheel" and p.get("spokes", 0) > 8:
            p["spokes"] = max(12, (p["spokes"] // 2) // 4 * 4)
        if " Fin " in p["name"]:  # every other cooling fin, twice as thick
            base = p["name"].rsplit(" Fin ", 1)[0]
            k = fins.get(base, 0)
            fins[base] = k + 1
            if k % 2:
                continue
            p["size"][1] = round(p["size"][1] * 2, 2)
        keep.append(p)
    m.pieces = keep
    return m
