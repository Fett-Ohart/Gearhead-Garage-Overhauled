"""Puts the improved (AudioSR) sounds into an asset pack as hd/sound/Sound16/<same path>.wav.

usage: import_sounds.py <sounds zip> <pack> [variant]
The zip holds flat files <name>-5-ai.wav and <name>-6-clean+ai.wav (part 5.8 trial, made on Fett's laptop).
variant: 6-clean+ai (default, Fett's pick 2026-12-12) or 5-ai. Each file goes next to the original's path in
hd/, so the game finds it the same way as the upscaled art. Originals stay untouched for Original mode.
"""
import os
import sys
import zipfile


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    src, pack = sys.argv[1], sys.argv[2]
    variant = sys.argv[3] if len(sys.argv) > 3 else '6-clean+ai'
    base = os.path.join(pack, 'sound', 'Sound16')
    where = {}
    for root, _, files in os.walk(base):
        for f in files:
            if f.lower().endswith('.wav'):
                where[f[:-4]] = os.path.relpath(os.path.join(root, f), pack)
    z = zipfile.ZipFile(src)
    names = set(z.namelist())
    done = missing = 0
    for stem, rel in sorted(where.items()):
        n = '%s-%s.wav' % (stem, variant)
        if n not in names:
            print('no improved version of', rel)
            missing += 1
            continue
        dst = os.path.join(pack, 'hd', rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        with z.open(n) as a, open(dst, 'wb') as b:
            b.write(a.read())
        done += 1
    print('improved sounds: %d in, %d without' % (done, missing))
    return 0


if __name__ == '__main__':
    sys.exit(main())
