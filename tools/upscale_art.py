#!/usr/bin/env python3
"""Upscale the game's art 4x with Real-ESRGAN (realesrgan-ncnn-vulkan) into the pack's hd/ folder.

Fett's chosen style (2026-12-11): model realesrgan-x4plus-anime ("B"). First full run: 994 images on Fett's
GTX 1650 in under 3 minutes (results kept as /mnt/project-files/upscaled-out-1.zip and -2.zip; `finish`
rebuilds hd/ from them after unzipping into <work>/out with the matching map.json).

    upscale_art.py prepare <pack> <work>              copy every image to <work>/in/NNNNN.png + map.json
    upscale_art.py run <work> <realesrgan binary> [model]   upscale <work>/in -> <work>/out (any GPU machine)
    upscale_art.py finish <pack> <work>               check sizes, write <pack>/hd/<same path>, update MANIFEST
    upscale_art.py mix <in> <anime out> <photo out> <dst>   blend "5" for grainy textures (see below)

Grainy textures (asphalt, dirt, concrete, fabric, tread, mesh: 46 images, the ones whose fine detail
dropped below 55% after upscaling) use blend "5", half style B, half
realesrgan-x4plus (photo model), plus the original's grain layered back on where the blend lost it.

prepare/finish need Pillow; run only needs the realesrgan binary, so it can happen on another computer
(copy <work>/in there, run the binary, bring <work>/out back).

The engine looks for hd/<path> beside each original. 2D art (gfx/) gets an alpha channel made from the
original's pure-black pixels (the game's see-through color), smoothed, so pointers and overlays keep
clean edges after upscaling. 3D textures stay opaque.
"""
import hashlib
import json
import os
import subprocess
import sys

from PIL import Image

MODEL = 'realesrgan-x4plus-anime'
SCALE = 4
IMAGE_EXT = ('.png', '.jpg', '.jpeg', '.bmp')


def wanted(rel):
    """Which pack images get upscaled copies."""
    r = rel.replace('\\', '/')
    if not r.lower().endswith(IMAGE_EXT) or r.startswith('hd/'):
        return False
    if r.startswith('gfx/Gfx24/'):
        return True
    if r.startswith(('cars/', 'decals/', 'jobs/', 'mechanics/')):
        return True
    if r.startswith('scenes/') and r.count('/') == 2:   # converted scene textures (they get blend "5")
        return True
    return False


def pack_images(pack):
    out = []
    for root, _, files in os.walk(pack):
        for f in files:
            rel = os.path.relpath(os.path.join(root, f), pack).replace(os.sep, '/')
            if wanted(rel):
                out.append(rel)
    return sorted(out)


def prepare(pack, work):
    os.makedirs(os.path.join(work, 'in'), exist_ok=True)
    mapping = {}
    for i, rel in enumerate(pack_images(pack)):
        name = f'{i:05d}.png'
        im = Image.open(os.path.join(pack, rel)).convert('RGB')
        im.save(os.path.join(work, 'in', name))
        mapping[name] = {'rel': rel, 'size': list(im.size)}
    with open(os.path.join(work, 'map.json'), 'w') as f:
        json.dump(mapping, f, indent=0)
    print(f'{len(mapping)} images ready in {work}/in')


def run(work, binary, model=MODEL):
    os.makedirs(os.path.join(work, 'out'), exist_ok=True)
    cmd = [binary, '-i', os.path.join(work, 'in'), '-o', os.path.join(work, 'out'), '-n', model,
           '-s', str(SCALE), '-f', 'png']
    print(' '.join(cmd))
    subprocess.run(cmd, check=True)


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


def finish(pack, work):
    mapping = json.load(open(os.path.join(work, 'map.json')))
    done, missing, bad = 0, [], []
    for name, info in sorted(mapping.items()):
        src = os.path.join(work, 'out', name)
        if not os.path.exists(src):
            missing.append(info['rel'])
            continue
        w, h = info['size']
        up = Image.open(src).convert('RGB')
        if up.size != (w * SCALE, h * SCALE):
            bad.append(f"{info['rel']}: {up.size} not {SCALE}x of {w}x{h}")
            continue
        rel = info['rel']
        if rel.startswith('gfx/'):
            orig = Image.open(os.path.join(pack, rel)).convert('RGB')
            mask = Image.new('L', (w, h))
            px = orig.load()
            m = mask.load()
            for y in range(h):
                for x in range(w):
                    m[x, y] = 0 if px[x, y] == (0, 0, 0) else 255
            alpha = mask.resize(up.size, Image.BILINEAR)
            up = up.convert('RGBA')
            up.putalpha(alpha)
        dst = os.path.join(pack, 'hd', rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        up.save(dst, format='PNG')   # same file name as the original (stb reads by content)
        done += 1
    # Refresh MANIFEST.txt (every file in the pack).
    files = sorted(os.path.relpath(os.path.join(r, f), pack).replace(os.sep, '/')
                   for r, _, fs in os.walk(pack) for f in fs if f != 'MANIFEST.txt')
    with open(os.path.join(pack, 'MANIFEST.txt'), 'w') as m:
        for f in files:
            m.write(f'{sha256(os.path.join(pack, f))}  {f}\n')
    print(f'{done} upscaled images written to {pack}/hd, {len(missing)} missing, {len(bad)} bad sizes')
    for b in bad[:20]:
        print('  bad:', b)
    for x in missing[:20]:
        print('  missing:', x)
    return 0 if not missing and not bad else 1


def mix(src_dir, anime_dir, photo_dir, dst_dir):
    import numpy as np
    from PIL import ImageFilter
    os.makedirs(dst_dir, exist_ok=True)
    n = 0
    for name in sorted(os.listdir(photo_dir)):
        o = Image.open(os.path.join(src_dir, name)).convert('RGB')
        w, h = o.size[0] * SCALE, o.size[1] * SCALE
        an = np.asarray(Image.open(os.path.join(anime_dir, name)).convert('RGB'), dtype=np.float32)
        ph = np.asarray(Image.open(os.path.join(photo_dir, name)).convert('RGB'), dtype=np.float32)
        base = 0.5 * an + 0.5 * ph
        of = np.asarray(o, dtype=np.float32)
        ob = np.asarray(o.filter(ImageFilter.GaussianBlur(1.2)), dtype=np.float32)
        grain = Image.fromarray(np.clip(of - ob + 128, 0, 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
        g = np.asarray(grain, dtype=np.float32) - 128
        pb = np.asarray(Image.fromarray(base.astype(np.uint8)).filter(ImageFilter.GaussianBlur(4.8)), dtype=np.float32)
        have = np.abs(base - pb).mean()
        want = np.abs(g).mean() + 1e-3
        amount = float(np.clip(1.0 - have / (want * 2.0), 0.35, 1.0))
        Image.fromarray(np.clip(base + amount * g, 0, 255).astype(np.uint8)).save(os.path.join(dst_dir, name))
        n += 1
    print(f'{n} blended into {dst_dir}')


if __name__ == '__main__':
    a = sys.argv[1:]
    if len(a) >= 3 and a[0] == 'prepare':
        prepare(a[1], a[2])
    elif len(a) >= 3 and a[0] == 'run':
        run(a[1], a[2], *(a[3:4]))
    elif len(a) >= 5 and a[0] == 'mix':
        mix(a[1], a[2], a[3], a[4])
    elif len(a) >= 3 and a[0] == 'finish':
        sys.exit(finish(a[1], a[2]))
    else:
        sys.exit(__doc__)
