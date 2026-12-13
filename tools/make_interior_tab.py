"""Workshop INTERIOR tab (Enhanced: campers and RVs) made from the game's own tab art: the plate is the empty
Running Gear plate from the screen's base picture, cut down to size, and the letters are cut out of the COMPLETE,
ENGINE, BODY and RUNNING GEAR tabs of the up and down pictures, so it matches them exactly.
Writes <pack>/gfx/Gfx24/interior_{bg,up,dn}.png (120 x 33, drawn at 515, 45) and the same at 4x in <pack>/hd/gfx/Gfx24/ when the
pack has hd art. Usage: python3 -I make_interior_tab.py <pack>"""
import os
import sys

from PIL import Image

TABS = {"complete": (3, 124), "engine": (139, 229), "body": (244, 315), "gear": (330, 504)}
Y0, Y1 = 45, 78          # the tab row, frame lines included
W = 120                  # the new plate's width (it sits at x 515..635)
# letter -> its columns in the 640 x 480 pictures (picked by eye from the down picture)
SRC = {"I": (189, 196), "N": (158, 172), "T": (96, 109), "E": (146, 158), "R": (336, 350), "O": (265, 280)}


def letters(dn, tab, k):
    """Column runs of dark letter pixels inside one tab of the down picture (letters are near black there)."""
    x0, x1 = TABS[tab]
    cols = []
    for x in range(x0 * k + 6 * k, x1 * k - 6 * k):
        dark = sum(1 for y in range((Y0 + 8) * k, (Y1 - 7) * k) if sum(dn.getpixel((x, y))[:3]) < 150)
        cols.append(dark > k)
    runs, start = [], None
    for i, d in enumerate(cols + [False]):
        if d and start is None:
            start = i
        elif not d and start is not None:
            if i - start >= 2 * k:
                runs.append((x0 * k + 6 * k + start, x0 * k + 6 * k + i))
            start = None
    merged = []
    for r in runs:  # letters split by a thin gap (the stencil cuts) join back up
        if merged and r[0] - merged[-1][1] <= k:
            merged[-1] = (merged[-1][0], r[1])
        else:
            merged.append(r)
    return merged


def build(pack, k, sub):
    d = os.path.join(pack, sub, "gfx/Gfx24") if sub else os.path.join(pack, "gfx/Gfx24")
    bg, up, dn = (Image.open(os.path.join(d, n)).convert("RGBA") for n in ("workshop.png", "workshopup.png", "workshopdn.png"))
    gx0, gx1 = TABS["gear"]
    edge = 14
    out = {}
    for name, src in (("bg", bg), ("up", up), ("dn", dn)):
        plate = Image.new("RGBA", (W * k, (Y1 - Y0) * k))
        left = bg.crop((gx0 * k, Y0 * k, (gx0 + edge) * k, Y1 * k))      # empty plate: same in every state
        mid = bg.crop(((gx0 + edge) * k, Y0 * k, (gx0 + W - edge) * k, Y1 * k))
        right = bg.crop(((gx1 - edge) * k, Y0 * k, gx1 * k, Y1 * k))
        plate.paste(left, (0, 0)); plate.paste(mid, (edge * k, 0)); plate.paste(right, ((W - edge) * k, 0))
        if name != "bg":
            glyphs = []
            for ch in "INTERIOR":
                a, b = SRC[ch]
                glyphs.append(src.crop((a * k, (Y0 + 7) * k, b * k, (Y1 - 7) * k)))
            gap = 0
            total = sum(g.width for g in glyphs) + gap * (len(glyphs) - 1)
            x = (W * k - total) // 2
            for g in glyphs:
                plate.paste(g, (x, 7 * k))
                x += g.width + gap
        out[name] = plate
    for name, im in out.items():
        im.save(os.path.join(d, f"interior_{name}.png"))
    return out


def main(pack):
    build(pack, 1, "")
    made = "1x"
    if os.path.exists(os.path.join(pack, "hd/gfx/Gfx24/workshopup.png")):
        build(pack, 4, "hd")
        made += " + hd"
    return f"interior tab ({made})"


if __name__ == "__main__":
    print(main(sys.argv[1]))
