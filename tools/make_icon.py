"""Make the 256x256 desktop icon (the Impact Wrench pointer on an orange tile) from the asset pack.
Usage: python3 -I tools/make_icon.py <asset pack> <out.png>   (also writes <out>.ico for Windows)"""
import sys
from PIL import Image, ImageDraw

pack, out = sys.argv[1], sys.argv[2]
w = Image.open(f"{pack}/hd/gfx/Gfx24/pointers/wrench.png").convert("RGBA")
w.putdata([(r, g, b, 0 if min(r, g, b) > 240 else a) for r, g, b, a in w.get_flattened_data()]
          if hasattr(w, "get_flattened_data") else
          [(r, g, b, 0 if min(r, g, b) > 240 else a) for r, g, b, a in w.getdata()])
icon = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
ImageDraw.Draw(icon).rounded_rectangle((8, 8, 248, 248), 40, fill=(201, 140, 32, 255),
                                       outline=(60, 40, 10, 255), width=6)
icon.alpha_composite(w.resize((200, 200), Image.LANCZOS), (36, 28))
icon.save(out)
if out.endswith(".png"):  # the Windows program icon beside it, all the usual sizes
    icon.save(out[:-4] + ".ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
