"""Turn a painted-kit recipe into the 3D body fields of data/people/people.json (src/people.h PersonLook),
so a person's 3D body wears the same hat, hair, clothes and colors as their portrait."""
SKIN_INDEX = {"pale": 0, "light": 1, "tan": 2, "olive": 2, "brown": 3, "dark": 4, "deep": 5}

def _name(fn):
    q = getattr(fn, "__qualname__", "")
    return q.split(".")[0]

def _colours(fn):
    out = []
    for c in (getattr(fn, "__closure__", None) or ()):
        v = c.cell_contents
        if isinstance(v, str) and v.startswith("#") and len(v) == 7:
            out.append(v)
    return out

HAT = {"ball_cap": "cap", "cowboy_hat": "cowboy", "flat_cap": "flatcap", "knit_hat": "beanie", "straw_hat": "sunhat",
       "bandana": "bandana", "bandana_grey": "bandana", "police_cap": "police", "ranger_hat": "ranger", "hard_hat": "hardhat",
       "sailor_cap": "beanie", "race_helmet": "cap", "santa_hat": "beanie", "elf_hat": "beanie"}
HAT_COL = {"straw_hat": "#d8c088", "bandana": "#c8282a", "bandana_grey": "#6a6a72", "police_cap": "#24305e",
           "ranger_hat": "#a8885a", "santa_hat": "#c8282a", "sailor_cap": "#f4f4f8", "chef_hat": "#f8f8f4"}
HAIR = {"short_hair": "short", "slick_hair": "slick", "comb_over": "combover", "bob_front": "bob", "bob_back": "bob",
        "ponytail_front": "ponytail", "ponytail_back": "ponytail", "braid_back": "long", "granny_hair": "bun",
        "curly_hair": "curly", "mohawk": "mohawk", "afro_front": "curly", "afro_back": "curly", "flat_top": "short",
        "side_buns": "bun", "long_back": "long", "wild_sides": "combover"}
HAIR_RANK = ["long", "ponytail", "bob", "bun", "mohawk", "curly", "slick", "combover", "short"]

def person_look(rec):
    """rec: generated person dict (name, sex, age, recipe). Returns the 3D fields only."""
    P = rec["recipe"]; items = list(P.get("back", [])) + list(P.get("front", []))
    hat, hatcol, hairs = "none", None, []
    for it in items:
        n = _name(it)
        if n in HAT and hat == "none":
            hat = HAT[n]; cs = _colours(it); hatcol = HAT_COL.get(n) or (cs[0] if cs else "#8a2a20")
        elif n in HAIR:
            hairs.append(HAIR[n])
    hair = "bald"
    for h in HAIR_RANK:
        if h in hairs: hair = h; break
    if hair == "bald" and hat != "none" and P.get("haircol") and not P.get("old"): hair = "short"
    if P.get("outfit") == "leather" or P.get("vest"): top = "vest" if P.get("vest") else "racing"
    else: top = None
    if P.get("suit"): top = "suit"
    elif P.get("coverall"): top = "coverall"
    elif P.get("plaid"): top = "flannel"
    elif P.get("outfit") == "hoodie": top = "hoodie"
    elif P.get("outfit") in ("labcoat", "chef", "scrubs", "clerical"): top = "uniform"
    elif P.get("jacketstripe"): top = "racing"
    elif P.get("patch"): top = "uniform"
    elif top is None: top = "blouse" if rec["sex"] == "f" and P.get("collar") else "tshirt"
    topcol = {"labcoat": "#f4f4f0", "chef": "#f8f8f4", "leather": "#1c1a1e"}.get(P.get("outfit")) or P.get("suit") or P.get("vest") or P.get("shirt", "#3a5070")
    if P.get("stache") and P.get("goatee"): beard = "goatee"
    elif P.get("beard"): beard = "full"
    elif P.get("stache"): beard = "moustache"
    elif P.get("goatee"): beard = "goatee"
    elif P.get("stubble"): beard = "stubble"
    else: beard = "none"
    bc = P.get("stache") or P.get("goatee") or P.get("beard") or P.get("stubble")
    glasses = "shades" if P.get("shades") or P.get("mask") == "shades" else ("round" if P.get("glasses") else "none")
    er = P.get("earring")
    earrings = "none" if not er else ("gold" if er in ("#e0b84a", "#d8c060", "#d8c060") else ("pearl" if er in ("#f4f2ec", "#e9e6f5") else "silver"))
    build = "heavy" if P.get("fat") else ("slim" if P.get("young") or rec["sex"] == "f" and P.get("hrx", 100) < 100 else "average")
    out = dict(sex=rec["sex"], age=rec["age"], build=build, skin=SKIN_INDEX.get(P.get("skin"), 1), hair=hair,
               hair_colour=P.get("haircol", "#4a3020"), hat=hat, top=top, top_colour=topcol,
               legs_colour={"suit": topcol, "coverall": topcol}.get(top, "#2c3a52"),
               glasses=glasses, beard=beard, earrings=earrings)
    if hatcol: out["hat_colour"] = hatcol
    if bc and isinstance(bc, str): out["beard_colour"] = bc
    return out
