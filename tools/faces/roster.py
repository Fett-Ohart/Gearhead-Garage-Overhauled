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
import staff_people  # noqa: F401  registers the crew, managers, drivers, rival, yard man, farm / off-road roles
import more_people  # noqa: F401  registers Fett's 2026-12-14 picks: car culture, jobs, teens, impersonator, over-90s, new hair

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
OFFROAD = {"hunter", "offroader", "rancher", "farmer", "fisher", "ranger", "cowboy", "worker", "contractor", "hippie", "surfer"}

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
    out += staff_batch(names)
    out += balance_batch(names)
    out += brown_batch(names, {e['id'] for e in out})
    out += more_batch(names)
    out += holiday_cast(names)
    return out

# The holiday arcs' own people (story/holidays.json): story kind, so they only come for their own jobs.
# (id, preset, name, sex, age, roles, vehicles)
HOLIDAY_CAST = [("count_vladimir", "count_vladimir", "Count Vladimir", "m", "senior", ["count", "halloween"], ["car"]),
                ("easter_bunny", "easter_bunny", "The Easter Bunny", "m", "adult", ["easter_bunny", "easter"], ["car", "offroad"]),
                ("mayor_hollis", "mayor_hollis", "Mayor Hollis", "m", "senior", ["mayor", "july4"], ["car"]),
                ("tammy_brooks", "band_kid", "Tammy Brooks", "f", "teen", ["drum_major", "july4"], ["car"]),
                ("seamus", "seamus", "Seamus O'Riley", "m", "senior", ["leprechaun", "stpatrick"], ["car"]),
                # drawn from a seed (ordinary folks): Thanksgiving's family, Valentine's couple, Mother's/Father's Day
                ("gloria_henderson", 151003, "Gloria Henderson", "f", "adult", ["family", "thanksgiving"], ["car"]),
                ("danny_reyes", 152011, "Danny Reyes", "m", "young", ["groom", "valentine"], ["car"]),
                ("rosa_kim", 152041, "Rosa Kim", "f", "young", ["bride", "valentine"], ["car"]),
                ("walt_jensen", 153001, "Walt Jensen", "m", "senior", ["grandpa", "fathersday"], ["car"]),
                ("june_alvarez", 153019, "June Alvarez", "f", "senior", ["grandma", "mothersday"], ["car"])]
HOLIDAY_LOOK = {  # their 3D look (auction crowd, lot), where the portrait's recipe doesn't say it
    "count_vladimir": dict(hair="slick", hair_colour="#141218", top="suit", top_colour="#14121a", legs_colour="#14121a"),
    "easter_bunny": dict(top="hoodie", top_colour="#fbfaf6", legs_colour="#fbfaf6", hat="beanie", hat_colour="#fbfaf6"),
    "mayor_hollis": dict(hair="short", hair_colour="#c8c4bc", top="suit", top_colour="#3a3a46", legs_colour="#3a3a46",
                         beard="moustache", beard_colour="#c8c4bc", build="heavy"),
    "tammy_brooks": dict(top="blazer", top_colour="#c8282a", legs_colour="#1a1a1a", hat="cap", hat_colour="#c8282a"),
    "seamus": dict(top="vest", top_colour="#1f7a3a", legs_colour="#1f5a2a", hat="cap", hat_colour="#1f7a3a",
                   beard="full", beard_colour="#c85a28", hair_colour="#c85a28")}
def holiday_cast(names):
    r = random.Random(1031); out = []
    for pid, preset, name, sex, age, rls, veh in HOLIDAY_CAST:
        names.used.add(name)
        if isinstance(preset, int):
            pt = {"seed": preset, "sex": sex, "age": age}
            e = entry(pid, gen.random_person(preset, sex=sex, age=age), name, "story", rls[0], pt, r)
        else:
            e = entry(pid, preset_person(preset, sex, age), name, "story", rls[0], {"preset": preset}, r)
        e["roles"] = list(rls); e["vehicles"] = list(veh)
        e.update(HOLIDAY_LOOK.get(pid, {}))
        out.append(e)
    return out

BALANCE_SKINS = ["brown", "dark", "deep", "brown", "pale", "olive", "brown", "dark", "tan", "deep"]
def balance_batch(names):
    """Fill the thin spots of the roster (Fett 2026-12-14 balance check): teen boys, the mid-brown skin tone,
    heavier builds, farmers. Its own random stream, last in the file."""
    r = random.Random(2027); out = []; k = 0
    def add(pid, kind, seed, sex, age, role=None, heavy=False):
        nonlocal k
        skin = BALANCE_SKINS[k % len(BALANCE_SKINS)]; k += 1
        pt = {"seed": seed, "sex": sex, "age": age, "skin": skin}
        if role: pt.update(role=role, forced=True)
        if heavy: pt["heavy"] = True
        e0 = {"portrait": pt, "sex": sex, "age": age}
        p = recipe_of(e0)
        out.append(entry(pid, p, names.fix(p["name"], p["sex"], p["age"], r), kind, role, pt, r))
    n = 314
    for i in range(15):
        add(f"oneoff_{n:03d}", "oneoff", 410000 + i * 7, "m", "teen"); n += 1
    for i in range(5):
        add(f"oneoff_{n:03d}", "oneoff", 411000 + i * 7, "f", "teen"); n += 1
    for i, (sex, age) in enumerate((("m", "adult"), ("f", "adult"), ("m", "senior"), ("m", "young"), ("f", "senior"), ("m", "adult"),
                                    ("f", "young"), ("m", "senior"), ("m", "adult"), ("f", "adult"), ("m", "young"), ("f", "senior"))):
        add(f"oneoff_{n:03d}", "oneoff", 412000 + i * 7, sex, age, heavy=i % 2 == 0); n += 1
    for i, (sex, age) in enumerate((("m", "adult"), ("f", "senior"), ("m", "young"), ("f", "adult"))):
        add(f"farmer_{5 + i}", "variant", 413000 + i * 7919, sex, age, role="farmer", heavy=i == 0)
    for i, (sex, age) in enumerate((("m", "teen"), ("f", "young"), ("m", "young"), ("f", "teen"))):
        add(f"offroader_{4 + i}", "variant", 414000 + i * 7919, sex, age, role="offroader")
    return out

def brown_batch(names, taken):
    """The mid-brown skin tone (3D palette index 3) was the thinnest after batch 2 (12 people): 40 more, all ages,
    men and women, one-offs and new versions of common roles. Own random stream, last in the file."""
    r = random.Random(2028); out = []
    def add(pid, kind, seed, sex, age, role=None, heavy=False):
        pt = {"seed": seed, "sex": sex, "age": age, "skin": "brown"}
        if role: pt.update(role=role, forced=True)
        if heavy: pt["heavy"] = True
        p = recipe_of({"portrait": pt, "sex": sex, "age": age})
        out.append(entry(pid, p, names.fix(p["name"], p["sex"], p["age"], r), kind, role, pt, r))
        taken.add(pid)
    mix = [("m", "teen"), ("f", "teen"), ("m", "young"), ("f", "young"), ("m", "adult"), ("f", "adult"), ("m", "senior"), ("f", "senior")]
    n = 346
    for i in range(28):
        sex, age = mix[i % len(mix)]
        add(f"oneoff_{n:03d}", "oneoff", 420000 + i * 7, sex, age, heavy=i % 5 == 2); n += 1
    for i, (role, sex, age) in enumerate((("cop", "f", "adult"), ("nurse", "m", "young"), ("trucker", "m", "senior"),
                                          ("teacher", "f", "adult"), ("mechanic", "m", "young"), ("soccer_mom", "f", "adult"),
                                          ("biker", "m", "adult"), ("granny", "f", "senior"), ("college_kid", "f", "young"),
                                          ("rancher", "m", "adult"), ("pastor", "m", "senior"), ("skater", "m", "teen"))):
        k = 2
        while f"{role}_{k}" in taken: k += 1
        add(f"{role}_{k}", "variant", 421000 + i * 7919, sex, age, role=role)
    return out

EXTRA_ONEOFFS = 13
def staff_batch(names):
    """The second batch (Fett 2026-12-14, 75 faces): shop staff (kind crew: never random customers), the rival and the
    yard man (story), farm and off-road customers, and more one-offs. Its own random stream, last in the file, so
    nobody above changes."""
    r = random.Random(2026); out = []
    def add(pid, role, kind, seed, roles_=None, name=None, title=None, sex=None, age=None):
        p = gen.random_person(seed, sex=sex, age=age, role=role)
        nm = name or names.fix(p["name"], p["sex"], p["age"], r, title=title)
        if name: names.used.add(name)
        pt = {"role": role, "seed": seed} if role else {"seed": seed, "sex": p["sex"], "age": p["age"]}
        if role and (sex or age): pt.update(forced=True, sex=p["sex"], age=p["age"])
        e = entry(pid, p, nm, kind, role, pt, r)
        if roles_ is not None: e["roles"] = roles_
        if kind in ("crew", "story"): e["vehicles"] = ["car"]
        out.append(e)
    n = 0
    for i in range(30):
        rookie = i < 18
        add(f"crew_{i + 1:03d}", "crew_rookie" if rookie else "crew_seasoned", "crew", 300000 + i * 7919,
            ["crew", "rookie" if rookie else "seasoned"])
    for k, pid in enumerate(("hire_stray_teen", "hire_old_timer", "hire_second_chance", "hire_prodigy", "hire_comeback")):
        add(pid, pid, "crew", 310000 + k * 7919, ["crew", "rare", pid])
    for i in range(6):
        add(f"mgr_{i + 1:03d}", "manager", "crew", 320000 + i * 7919, ["manager"])
    for i in range(6):
        add(f"drv_{i + 1:03d}", "driver", "crew", 330000 + i * 7919, ["driver"])
    add("drv_007", "driver", "crew", 330000 + 6 * 7919, ["driver"], age="young")
    add("drv_008", "driver", "crew", 330000 + 7 * 7919, ["driver"], age="senior")
    add("dsp_001", "dispatcher", "crew", 335000, ["dispatcher"], sex="m")
    add("dsp_002", "dispatcher", "crew", 335000 + 7919, ["dispatcher"], sex="f")
    add("insp_001", "inspector", "unique", 336000, ["inspector"])
    add("rival", "rival", "story", 340001, ["rival"], name="Vince Darrow")
    add("yardman", "yardman", "story", 340002, ["yardman"])
    for pid, role, kind, seed in (("farmer_2", "farmer", "variant", 350000), ("farmer_3", "farmer", "variant", 357919),
                                  ("farmer_4", "farmer", "variant", 365838), ("hunter", "hunter", "regular", 370000),
                                  ("hunter_2", "hunter", "variant", 377919), ("offroader", "offroader", "regular", 380000),
                                  ("offroader_2", "offroader", "variant", 387919), ("offroader_3", "offroader", "variant", 395838)):
        add(pid, role, kind, seed)
    for i in range(EXTRA_ONEOFFS):
        add(f"oneoff_{301 + i:03d}", None, "oneoff", 400000 + i * 7)
    return out

def recipe_of(e):
    """The painted-kit person for a people.json entry (None when it has no portrait)."""
    pt = e.get("portrait") or {}
    if "preset" in pt: return preset_person(pt["preset"], e.get("sex", "m"), e.get("age", "adult"))
    if "seed" in pt:
        role = pt.get("role")
        forced = pt.get("forced", not role)  # role people pick their own sex/age unless the roster set them
        p = gen.random_person(pt["seed"], sex=pt.get("sex") if forced else None, age=pt.get("age") if forced else None, role=role)
        P = p["recipe"]
        if "skin" in pt: P["skin"] = pt["skin"]  # balance batch: a set skin tone
        if "shirt" in pt: P["shirt"] = pt["shirt"]  # twins: same face, own shirt
        if pt.get("heavy") and not P.get("fat"): P.update(fat=True, hrx=P["hrx"] + 12, jaw=-0.1, neck=P.get("neck", 50) + 10)
        return p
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

MORE_KINDS = ["hot_rodder", "lowrider", "drag_racer", "derby_driver", "tow_driver", "repo_man", "car_salesman", "adjuster", "tuner_kid",
              "tradesman", "baker", "florist", "cab_driver", "bus_driver", "soldier", "teen_athlete", "band_kid", "prom_date", "student_driver"]
MORE_SKINS = ["brown", "light", "dark", "tan", "deep", "pale", "olive", "brown", "light", "dark"]
def more_batch(names):
    """Fett's picks of 2026-12-14 ("More kinds of people"): 19 new roles x 3, the Elvis-style impersonator (2), twins
    (3 pairs), people over 90 (4) and 30 one-offs with the new hair styles and small details. Own random stream, last."""
    r = random.Random(2029); out = []; k = 0
    def add(pid, kind, seed, role, sex=None, age=None, extra=None):
        nonlocal k
        pt = {"role": role, "seed": seed, "skin": MORE_SKINS[k % len(MORE_SKINS)]}; k += 1
        if sex or age:
            p0 = gen.random_person(seed, sex=sex, age=age, role=role); pt.update(forced=True, sex=p0["sex"], age=p0["age"])
        if extra: pt.update(extra)
        p = recipe_of({"portrait": pt})
        e = entry(pid, p, names.fix(p["name"], p["sex"], p["age"], r), kind, role, pt, r)
        out.append(e); return e
    for j, role in enumerate(MORE_KINDS):
        for v in range(3):
            add(role if v == 0 else f"{role}_{v + 1}", "regular" if v == 0 else "variant", 440000 + j * 1000 + v * 7919, role)
    add("impersonator", "variant", 460000, "impersonator", age="adult")
    add("impersonator_2", "variant", 467919, "impersonator", age="senior")
    for i, (sex, age) in enumerate((("m", "adult"), ("f", "young"), ("m", "teen"))):
        a = add(f"twin_a_{i + 1}", "variant", 470000 + i * 7919, "everyday", sex=sex, age=age, extra={"more": True})
        pt = dict(a["portrait"]); pt["shirt"] = ["#2ab8e8", "#e8402a", "#7ac83a"][i]
        last = a["name"].split(" ", 1)[1]
        p = recipe_of({"portrait": pt})
        firsts = [f for f in (gen.F_FIRST if p["sex"] == "f" else gen.M_FIRST)[p["age"]] if f + " " + last not in names.used]
        nm = r.choice(firsts) + " " + last; names.used.add(nm)  # same family name, own first name
        b = entry(f"twin_b_{i + 1}", p, nm, "variant", "everyday", pt, r)
        a["roles"] = ["twin"]; b["roles"] = ["twin"]; a["twin"] = b["id"]; b["twin"] = a["id"]
        b["vehicles"] = list(a["vehicles"]); out.append(b)
    for i, sex in enumerate("mfmf"):
        add(f"nonagenarian{'' if i == 0 else '_' + str(i + 1)}", "regular" if i == 0 else "variant", 480000 + i * 7919, "nonagenarian", sex=sex, age="senior")
    mix = [("m", "teen"), ("f", "teen"), ("m", "young"), ("f", "young"), ("m", "adult"), ("f", "adult"), ("m", "senior"), ("f", "senior")]
    for i in range(30):
        sex, age = mix[i % len(mix)]
        e = add(f"oneoff_{374 + i:03d}", "oneoff", 490000 + i * 7, "everyday", sex=sex, age=age)
        e["roles"] = []; e["vehicles"] = vehicles(None, r)
    return out

if __name__ == "__main__":
    main()
