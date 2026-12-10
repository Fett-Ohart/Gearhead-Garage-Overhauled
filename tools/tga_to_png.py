"""Convert every .tga under a folder to .png in a mirror folder. Usage: python3 -I tga_to_png.py <in_dir> <out_dir>"""
import os, sys
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
n = 0
for root, _, files in os.walk(src):
    for f in files:
        if f.lower().endswith('.tga'):
            out = os.path.join(dst, os.path.relpath(root, src), f[:-4] + '.png')
            os.makedirs(os.path.dirname(out), exist_ok=True)
            Image.open(os.path.join(root, f)).save(out)
            n += 1
print(f'{n} images converted')
