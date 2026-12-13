#!/usr/bin/env python3
"""Writes the customers into data/people/people.json (Enhanced painted portraits + matching 3D bodies).

Every entry gets: id, name, sex, age, kind (story | regular | variant | oneoff), roles[], vehicles[],
the 3D body fields (look3d.py) and "portrait" (how tools/faces/make_faces.py redraws the face):
  {"preset": "<cast.CH name>"} for the hand-made designs, or {"role": "<role>", "seed": N} for generated ones.
Entries that are not customers (the auctioneers...) are kept as they are.

  python3 tools/faces/roster.py [people.json]
"""
import json, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen, roles, look3d, cast
import holiday  # noqa: F401  registers Santa, Mrs. Claus, Jingles and the elf role

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ONEOFFS = 300
NORTH_POLE_ELVES = ["Twinkle Frost", "Pepper Mintz", "Sprocket Hollyberry", "Buttons McTinsel"]
VERSIONS_ORIGINAL = 3   # each original face role: its regular + 2 more versions
VERSIONS_NEW = 2        # each new role: its regular + 1 more version
# The hand-made designs (rounds 1-4, Fett approved): (id, preset, name, sex, age, kind, role)
PRESETS = [
    ("old_hank", "farmer", "Old Hank", "m", "senior", "story", "farmer"),
    ("mrs_pickett", "grandma", "Mrs. Pickett", "f", "senior", "story", "grandma"),
    ("cop", "cop", None, "m", "adult", "regular", "cop"),
    ("granny", "granny", None, "f", "senior", "regular", "granny"),
    ("cowboy", "cowboy", None, "m", "adult", "regular", "cowboy"),
    ("biker", "biker", None, "m", "adult", "regular", "biker"),
    ("biker_2", "biker2", None, "m", "adult", "variant", "biker"),
    ("fatboy", "fatboy", None, "m", "young", "regular", "fatboy"),
    ("burgle", "burglar_b", None, "m", "adult", "regular", "burgle"),
    ("burgle_2", "burglar_a", None, "m", "adult", "variant", "burgle"),
    ("mechanic", "mechanic_a", None, "m", "adult", "regular", "mechanic"),
    ("mechanic_2", "mechanic_b", None, "f", "adult", "variant", "mechanic"),
    ("mechanic_3", "mechanic_c", None, "m", "senior", "variant", "mechanic"),
    ("racer", "racer", None, "m", "young", "regular", "racer"),
    ("businessman", "businessman", None, "m", "adult", "regular", "businessman"),
    ("scooter", "scooter", None, "f", "young", "regular", "scooter"),
    ("rancher", "rancher", None, "f", "senior", "regular", "rancher"),
    ("ranger", "ranger", None, "m", "adult", "regular", "ranger"),
]
# Original face ids that are names: the regular keeps that first name.
FIRST = {"annie": "Annie", "biff": "Biff", "jack": "Jack", "joe": "Joe", "julie": "Julie", "mort": "Mort",
         "pat": "Pat", "raul": "Raul", "frizz": "Frizz", "foxy": "Roxanne", "fonz": "Vinnie", "leia": "Lena"}
LASTNAME = {"sneed": "Sneed"}
TITLE = {"drcranky": "Dr.", "professor": "Dr.", "dentist": "Dr.", "pastor": "Pastor", "sheriff": "Sheriff",
         "deputy": "Deputy", "mayor": "Mayor", "colonel": "Colonel"}
BIKE = {"biker", "sport_rider", "courier", "scooter", "raul", "fonz"}
OFFROAD = {"rancher", "farmer", "fisher", "ranger", "cowboy", "worker", "contractor", "hippie", "surfer"}

RIG = {"trucker", "cowboy", "rancher", "worker", "contractor", "farmer", "mechanic", "jack", "joe", "meat", "mort",
       "damage", "biker", "sheriff", "fireman", "cigar"}
CAMPER = {"granny", "granny2", "hippie", "fisher", "surfer", "newlywed", "pastor", "teacher", "professor", "librarian",
          "bowler", "soccer_mom", "sailor", "frizz", "annie", "julie", "ranger", "colonel", "bach", "musician", "collector",
          "nurse", "mailman"}


def big_vehicles(e):
    """Semis ("rig") and campers/RVs ("camper"): by role, and for one-offs by a fixed roll from the id, so adding
    these never moves the other random picks (semis/campers/RVs thread)."""
    import zlib
    role = (e.get("roles") or [None])[0]
    roll = zlib.crc32(e["id"].encode()) % 100
    v = e["vehicles"]
    if e.get("age") == "teen" or not v:
        return
    if role in RIG or (role is None and e.get("age") in ("adult", "young") and roll < 10):
        v.append("rig")
    if role in CAMPER or (role is None and (roll >= 60 if e.get("age") == "senior" else 88 <= roll)):
        v.append("camper")


def vehicles(role, r):
    v = ["car"]
    if role in BIKE: v = ["bike", "car"] if r.random() < 0.5 else ["bike"]
    elif role in OFFROAD: v = ["car", "offroad"]
    elif role is None:
        x = r.random(); v = ["car", "bike"] if x < 0.15 else (["car", "offroad"] if x < 0.3 else ["car"])
    return v

class Names:
    def __init__(s): s.used = set()
    def fix(s, name, sex, age, r, first=None, last=None, title=None):
        f, l = name.split(" ", 1)
        if first: f = first
        if last: l = last
        for _ in range(200):
            full = (title + " " + l) if title else f"{f} {l}"
            if full not in s.used: s.used.add(full); return full
            l = r.choice(gen.LAST)
            if not first and r.random() < 0.5: f = r.choice((gen.F_FIRST if sex == "f" else gen.M_FIRST)[age])
        raise RuntimeError("out of names")

def preset_person(preset, sex, age):
    return dict(name="", sex=sex, age=age, role=None, recipe=dict(cast.CH[preset]))

def entry(pid, person, name, kind, role, portrait, r):
    e = dict(id=pid, name=name, sex=person["sex"], age=person["age"], kind=kind,
             roles=[role] if role else [], vehicles=vehicles(role, r))
    big_vehicles(e)
    e.update(look3d.person_look(person))
    e["portrait"] = portrait
    return e

def make():
    names = Names(); out = []; r = random.Random(1999)
    taken = set()
    for pid, preset, name, sex, age, kind, role in PRESETS:
        p = preset_person(preset, sex, age)
        if not name:
            g = gen.random_person(sum(map(ord, pid)) * 977, sex=sex, age=age)
            name = names.fix(g["name"], sex, age, r, title=TITLE.get(role))
        else: names.used.add(name)
        out.append(entry(pid, p, name, kind, role, {"preset": preset}, r)); taken.add(pid)
    for group, n in ((roles.ORIGINAL_ROLES, VERSIONS_ORIGINAL), (roles.NEW_ROLES, VERSIONS_NEW)):
        for role in group:
            have = sum(1 for e in out if role in e["roles"])
            for v in range(n - have if have else n):
                pid = role if v == 0 and role not in taken else f"{role}_{have + v + 1}"
                seed = sum(map(ord, role)) * 131 + (have + v) * 7919
                p = gen.random_person(seed, role=role)
                reg = pid == role
                first = FIRST.get(role) if reg else None
                if first and ((first in gen.F_FIRST[p["age"]] + ["Annie", "Julie", "Frizz", "Roxanne", "Lena"]) != (p["sex"] == "f")) and first != "Pat":
                    first = None   # the version drawn is the other sex: keep its own name
                name = names.fix(p["name"], p["sex"], p["age"], r, first=first,
                                 last=LASTNAME.get(role) if reg else None, title=TITLE.get(role))
                out.append(entry(pid, p, name, "regular" if reg else "variant", role, {"role": role, "seed": seed}, r))
                taken.add(pid)
    # the Enhanced teen customer (part 10.7) and the cowpoke, redrawn in the new style
    for pid, seed, kw, role in (("teen", 551, dict(age="teen", sex="m"), None), ("cowpoke", 8804, {}, "cowboy")):
        p = gen.random_person(seed, role=role, **kw)
        out.append(entry(pid, p, names.fix(p["name"], p["sex"], p["age"], r), "regular", role,
                         {"role": role, "seed": seed} if role else {"seed": seed, "sex": p["sex"], "age": p["age"]}, r))
    # The North Pole (December Sleigh jobs, story jobs 130-132): story kind, so they never bring anything else
    for pid, preset, name, sex, age, role in (("santa", "santa", "Santa Claus", "m", "senior", "santa"),
                                              ("mrs_claus", "mrs_claus", "Mrs. Claus", "f", "senior", "mrs_claus"),
                                              ("jingles", "jingles", "Jingles", "m", "young", "elf")):
        names.used.add(name)
        e = entry(pid, preset_person(preset, sex, age), name, "story", role, {"preset": preset}, r)
        e["roles"] = [role, "north_pole"]; e["vehicles"] = ["car"]
        out.append(e)
    for i, name in enumerate(NORTH_POLE_ELVES):
        seed = 5000 + (i + 2) * 7919
        p = gen.random_person(seed, role="elf")
        e = entry(f"elf_{i + 2}", p, name, "story", "elf", {"role": "elf", "seed": seed}, r)
        e["roles"] = ["elf", "north_pole"]; e["vehicles"] = ["car"]; names.used.add(name)
        out.append(e)
    for i in range(ONEOFFS):
        seed = 100000 + i * 7
        p = gen.random_person(seed)
        out.append(entry(f"oneoff_{i + 1:03d}", p, names.fix(p["name"], p["sex"], p["age"], r), "oneoff", None, {"seed": seed}, r))
    # Weather Wally (Groundhog Day visitor): story kind, comes only on his day. Last, so nobody else's roll changes.
    e = entry("weather_wally", preset_person("weather_wally", "m", "adult"), "Weather Wally", "story", "weatherman",
              {"preset": "weather_wally"}, r)
    e["vehicles"] = ["car"]
    out.append(e)
    return out

def recipe_of(e):
    """The painted-kit person for a people.json entry (None when it has no portrait)."""
    pt = e.get("portrait") or {}
    if "preset" in pt: return preset_person(pt["preset"], e.get("sex", "m"), e.get("age", "adult"))
    if "seed" in pt:
        role = pt.get("role")
        return gen.random_person(pt["seed"], sex=None if role else pt.get("sex"), age=None if role else pt.get("age"), role=role)
    return None

def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "data", "people", "people.json")
    keep = [e for e in json.load(open(path)) if "portrait" not in e]
    new = make()
    ids = [e["id"] for e in keep + new]
    assert len(ids) == len(set(ids)), "duplicate ids"
    with open(path, "w") as o:
        json.dump(keep + new, o, indent=1); o.write("\n")
    kinds = {}
    for e in new: kinds[e["kind"]] = kinds.get(e["kind"], 0) + 1
    print(f"{len(new)} customers {kinds} + {len(keep)} others -> {path}")

if __name__ == "__main__":
    main()
