#!/usr/bin/env python3
"""Install the new customer faces (data/faces/*-s.jpg / *-h.jpg, 201x201, made for the rebuild in the game's
style) into an asset pack: jobs/random/ plus a 4x copy in hd/jobs/random/ like the upscaled art, and the
Enhanced-only random customers in data/faces/comments_extra.txt as jobs/random/comments_extra.txt.
Usage: python3 -I tools/install_faces.py <pack>"""
import pathlib, shutil, sys
from PIL import Image

pack = pathlib.Path(sys.argv[1])
src = pathlib.Path(__file__).resolve().parent.parent / 'data' / 'faces'
out, hd = pack / 'jobs' / 'random', pack / 'hd' / 'jobs' / 'random'
out.mkdir(parents=True, exist_ok=True)
hd.mkdir(parents=True, exist_ok=True)
n = 0
for f in sorted(src.glob('*.jpg')):
    im = Image.open(f).convert('RGB')
    if im.size != (201, 201):
        im = im.resize((201, 201), Image.LANCZOS)
    im.save(out / f.name, quality=95)
    im.resize((804, 804), Image.LANCZOS).save(hd / f.name, quality=95)
    n += 1
for name in ('comments_extra.txt', 'comments_bike.txt', 'comments_rig.txt', 'comments_camper.txt', 'comments_tractor.txt', 'comments_trailer.txt'):  # added customers; bike/rig/camper lines
    extra = src / name
    if extra.exists():
        shutil.copyfile(extra, out / name)
print(f'{n} face pictures')
