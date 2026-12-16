"""Holiday bolt-ons for every shipped bike (holiday picks, the bikes' share of the cars' P1-P6): cheap add-ons the
catalog sells all year, placed from the bike's own handlebars, headlight and rear fender (on off-road rides: roll cage,
whip flag, seat, engine shroud, hood, grille or front panel) so they sit right on any ride.

  Reindeer Antlers (Christmas)      two felt antlers on the bar clamp (or roll cage, light bar, seat back)
  Parade Streamers (July 4)         red, white and blue streamers from both grip ends (or the whip flag, cage)
  Fender Pumpkin (Halloween)        a jack-o'-lantern strapped on the rear fender (or the back of the seat)
  Bunny Ears (Easter)               a pair of ears clipped over the headlight (or grille, nose)

A part whose spot the bike lacks (no headlight...) is left out. Called by ship_bikes after bikeart.dress_bike, before
the parts library pass and the bolt standard (which keeps the bolt counts in range)."""
import math

from parts import part_of, piece_box, BODY, PLAIN  # noqa: F401

BROWN = (0.42, 0.27, 0.14)
NOSE_RED = (0.85, 0.06, 0.06)
PUMPKIN = (0.92, 0.45, 0.06)
STEM = (0.25, 0.40, 0.12)
FACE = (0.10, 0.06, 0.03)
RED = (0.72, 0.08, 0.12)
WHITE = (0.94, 0.94, 0.92)
BLUE = (0.10, 0.16, 0.45)
BUNNY = (0.96, 0.95, 0.93)
BUNNY_PINK = (0.96, 0.66, 0.74)

PARTS = ["Reindeer Antlers", "Parade Streamers", "Fender Pumpkin", "Bunny Ears"]
PRICES = {"Reindeer Antlers": (2, 14), "Parade Streamers": (2, 12), "Fender Pumpkin": (2, 14), "Bunny Ears": (2, 12)}
BOLTS = {"Reindeer Antlers": 2, "Parade Streamers": 2, "Fender Pumpkin": 2, "Bunny Ears": 2}
# where each part may clip on, first found wins: bikes and ATVs use the first, UTVs, karts and buggies the later ones
HOSTS = {
    "Reindeer Antlers": ["Handlebars", "Roll Cage", "Light Bar", "Seat"],
    "Parade Streamers": ["Handlebars", "Whip Flag", "Roll Cage"],
    "Fender Pumpkin": ["Rear Fender", "Engine Shroud", "Seat", "Hood", "Front Panel"],
    "Bunny Ears": ["Headlight", "Headlights", "Grille", "Front Panel"],
}


def _has(m, part):
    return any(part_of(p) == part for p in m.pieces)


def box(m, part, has=None):
    """Box round a part's pieces (only those whose name has `has`, if any match). Shell pieces are measured from their
    sections (part_box sees only their pos/size, and some shells keep pos 0 with the sections in place)."""
    ps = [p for p in m.pieces if part_of(p) == part and not p.get("_dress")]
    if has and any(has in p["name"] for p in ps):
        ps = [p for p in ps if has in p["name"]]
    lo, hi = [1e9] * 3, [-1e9] * 3
    for p in ps:
        if p["shape"] == "Shell" and p.get("sections"):
            x0, y0, z0 = p["pos"]
            secs = p["sections"]
            zw = max(max(s[3], s[4]) for s in secs)  # half widths
            a = (x0 + min(s[0] for s in secs), y0 + min(s[1] for s in secs), z0 - zw)
            b = (x0 + max(s[0] for s in secs), y0 + max(s[2] for s in secs), z0 + zw)
        else:
            a, b = piece_box(p)
        lo = [min(u, v) for u, v in zip(lo, a)]
        hi = [max(u, v) for u, v in zip(hi, b)]
    if lo[0] > hi[0]:
        raise KeyError(part)
    return lo, hi


def top_at(m, part, x, y):
    """The top of a part's shell at x (its sections' top line, between sections), or y if the part has no shell."""
    best = None
    for p in m.pieces:
        if part_of(p) != part or p["shape"] != "Shell" or not p.get("sections"):
            continue
        secs = sorted(p["sections"], key=lambda q: q[0])
        px, py = p["pos"][0], p["pos"][1]
        for a, b in zip(secs, secs[1:]):
            if px + a[0] <= x <= px + b[0]:
                t = (x - px - a[0]) / max(b[0] - a[0], 1e-6)
                h = py + a[2] + (b[2] - a[2]) * t
                best = h if best is None else max(best, h)
    return y if best is None else best


def host(m, name):
    for h in HOSTS[name]:
        if _has(m, h):
            m._holiday_on = getattr(m, "_holiday_on", {})
            m._holiday_on[name] = h
            return h
    return None


def antlers(m):
    on = host(m, "Reindeer Antlers")
    if not on:
        return None
    lo, hi = box(m, on, "Front Bar" if on == "Roll Cage" else None)
    x, y, s, w = (lo[0] + hi[0]) / 2, hi[1], 1.0, 4.0
    if on in ("Roll Cage", "Light Bar"):  # on the front cross bar of the cage roof, or the light bar
        s, w = 1.5, 8.0
    elif on in ("Seat", "Seats"):  # on the seat back
        x = lo[0] + (hi[0] - lo[0]) * 0.15
    for side, z in (("Left", 1), ("Right", -1)):
        base = (x, y, z * w)
        m.tube(f"{side} Bar Antler", [base, (x - 1 * s, y + 8 * s, z * (w + 2 * s)), (x - 3 * s, y + 15 * s, z * (w + 4 * s))],
               0.9 * s, BROWN, region=BODY, part="Reindeer Antlers")
        m.tube(f"{side} Bar Antler Tine", [(x - 1 * s, y + 9 * s, z * (w + 2.2 * s)), (x + 3 * s, y + 13 * s, z * (w + 3 * s))],
               0.7 * s, BROWN, region=BODY, part="Reindeer Antlers")
    m.add("Bar Antler Clamp", "Box", (x, y + 0.5, 0), (3, 1.4, 2 * w + 1), (0.2, 0.2, 0.22), region=BODY, edge=0.3,
          part="Reindeer Antlers")
    return "Reindeer Antlers"


def streamers(m):
    on = host(m, "Parade Streamers")
    if not on:
        return None
    lo, hi = box(m, on, {"Whip Flag": "Pole", "Roll Cage": "Rear Bar"}.get(on))
    if on == "Whip Flag":  # one bunch just under the flag
        ends = [("Left", (lo[0] + hi[0]) / 2, hi[1] - (hi[1] - lo[1]) * 0.3, (lo[2] + hi[2]) / 2)]
    elif on == "Roll Cage":  # from both back corners of the cage roof
        ends = [("Left", (lo[0] + hi[0]) / 2, hi[1], hi[2] - 1.5), ("Right", (lo[0] + hi[0]) / 2, hi[1], lo[2] + 1.5)]
    else:  # the grip ends: the bar's outer ends, a little in from the tip
        y = (lo[1] + hi[1]) / 2 + (hi[1] - lo[1]) * 0.25
        ends = [("Left", (lo[0] + hi[0]) / 2, y, hi[2]), ("Right", (lo[0] + hi[0]) / 2, y, lo[2])]
    for side, x, y, z in ends:
        for k, col in enumerate((RED, WHITE, BLUE)):
            dz = (k - 1) * 0.5
            pts = [(x, y, z + dz)]
            for i in range(1, 6):  # trailing back and down in a lazy wave
                t = i / 5
                pts.append((x - 13 * t, y - 7 * t - 1.2 * math.sin(t * 6 + k), z + dz + 0.8 * math.sin(t * 5 + k)))
            m.tube(f"{side} Streamer {k + 1}", pts, 0.35, col, region=BODY, part="Parade Streamers")
        m.add(f"{side} Streamer Cap", "Round", (x, y, z), (2.2, 2.2, 1.6), (0.15, 0.15, 0.17), region=BODY, rot=(90, 0, 0),
              smooth=True, part="Parade Streamers")
    return "Parade Streamers"


def pumpkin(m):
    on = host(m, "Fender Pumpkin")
    if not on:
        return None
    lo, hi = box(m, on)
    x = lo[0] + (hi[0] - lo[0]) * {"Rear Fender": 0.45, "Seat": 0.15}.get(on, 0.5)  # toward the back (front is +x)
    top = hi[1] if on in ("Rear Fender", "Seat") else top_at(m, on, x, hi[1])
    y = top + 3.6
    m.add("Fender Pumpkin Pad", "Round", (x, top + 0.3, 0), (5, 0.8, 5), (0.12, 0.10, 0.08), region=BODY, part="Fender Pumpkin")
    for i, (dx, w) in enumerate(((-2.0, 4.6), (2.0, 4.6), (0, 5.4))):  # three lobes, the faces on both sides
        m.add(f"Fender Pumpkin Lobe {i + 1}", "Ball", (x + dx, y, 0), (w, 6.2, 6.6), PUMPKIN, region=BODY, smooth=True,
              part="Fender Pumpkin")
    m.add("Fender Pumpkin Stem", "Round", (x, y + 3.6, 0), (1.1, 2.0, 1.1), STEM, region=BODY, part="Fender Pumpkin")
    for side, z in (("Left", 1), ("Right", -1)):  # a face on each side (you see a bike side on)
        zf = z * 3.25
        for e, dx in (("A", 1.2), ("B", -1.2)):
            m.add(f"{side} Pumpkin Eye {e}", "Box", (x + dx, y + 1.0, zf), (1.1, 1.1, 0.4), FACE, region=BODY, part="Fender Pumpkin")
        m.add(f"{side} Pumpkin Grin", "Box", (x, y - 1.3, zf), (3.2, 0.7, 0.4), FACE, region=BODY, part="Fender Pumpkin")
    return "Fender Pumpkin"


def bunny_ears(m):
    on = host(m, "Bunny Ears")
    if not on:
        return None
    lo, hi = box(m, on)
    x, y = (lo[0] + hi[0]) / 2, hi[1]
    if on in ("Grille", "Front Panel"):
        x = lo[0] + (hi[0] - lo[0]) * 0.6
        y = top_at(m, on, x, y)
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Headlight Ear", "Round", (x - 0.5, y + 5.5, z * 2.6), (1.6, 10, 2.8), BUNNY, region=BODY, smooth=True,
              rot=(z * 10, 0, -8), part="Bunny Ears")
        m.add(f"{side} Headlight Ear Pink", "Round", (x + 0.6, y + 5.5, z * 2.6), (0.6, 7.5, 1.6), BUNNY_PINK, region=BODY,
              smooth=True, rot=(z * 10, 0, -8), part="Bunny Ears")
    m.add("Headlight Ear Band", "Box", (x, y + 0.3, 0), (3, 0.8, 8), BUNNY, region=BODY, edge=0.2, part="Bunny Ears")
    return "Bunny Ears"


MAKERS = [antlers, streamers, pumpkin, bunny_ears]


def add_bike_holiday(m, skip=()):
    """Adds every holiday bolt-on this bike has a spot for, with its rules (custom, price, bolts, what it clips onto).
    skip: part names to leave out (the Easter buggy has its own Bunny Ears from the parts library). Returns the names added."""
    import bikekit
    added = []
    for fn, name in zip(MAKERS, PARTS):
        if name in skip:
            continue
        before = len(m.pieces)
        try:
            name = fn(m)
        except KeyError:
            name = None
        if not name:
            del m.pieces[before:]
            continue
        added.append(name)
    rules = getattr(m, "rules", None)
    if rules is None:
        rules = m.rules = {}
    for name in added:
        r = {"custom": True, "cost": list(PRICES[name]), "bolts": bikekit.bolt_spots(m, name, BOLTS[name])}
        on = m._holiday_on[name]
        if on in rules:
            r["attach"] = [on]
            rem = rules[on].setdefault("remove", [])  # off before the part it clips onto
            if name not in rem:
                rem.append(name)
        rules[name] = r
    return added
