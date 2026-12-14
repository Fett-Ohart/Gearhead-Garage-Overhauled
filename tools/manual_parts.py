"""Shop Manual L2: the turning picture of every Parts Glossary part.

Plays the real game (under xvfb in the cloud) with --part-sheets, which draws each glossary part alone on the Workshop gray, turning once over gh::kGlossaryFrames frames, from the first official vehicle that has it.
The strips are then made small (64 px frames, 64 colors) and written to data/manual/parts/<slug>.png; the game's
Manual shows them beside the glossary rows. Run again after vehicles or parts change:

  xvfb-run -a -s "-screen 0 1280x960x24" python3 -I tools/manual_parts.py --game <build>/gearhead --pack assets/out
"""
import argparse, os, shutil, subprocess, sys, tempfile
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FRAME = 64


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--game', required=True)
    ap.add_argument('--pack', required=True)
    ap.add_argument('--out', default=os.path.join(ROOT, 'data/manual/parts'))
    a = ap.parse_args()
    work = tempfile.mkdtemp(prefix='ghparts-')
    try:
        env = dict(os.environ, HOME=os.path.join(work, 'home'))
        r = subprocess.run([os.path.abspath(a.game), '--userdir', os.path.join(work, 'ud'), '--assets', os.path.abspath(a.pack),
                            '--part-sheets', os.path.join(work, 'raw')], env=env, capture_output=True, text=True, timeout=1800)
        print(r.stdout.strip().splitlines()[-1] if r.stdout.strip() else r.stderr[-400:])
        raw = os.path.join(work, 'raw')
        if not os.path.isdir(raw):
            sys.exit('no pictures made')
        os.makedirs(a.out, exist_ok=True)
        keep = set()
        for f in sorted(os.listdir(raw)):
            im = Image.open(os.path.join(raw, f)).convert('RGB')
            n = max(1, im.width // im.height)
            im = im.resize((FRAME * n, FRAME), Image.LANCZOS)
            im.quantize(64, method=Image.MEDIANCUT, dither=Image.NONE).save(os.path.join(a.out, f), optimize=True)
            keep.add(f)
        gone = [f for f in os.listdir(a.out) if f not in keep]
        for f in gone:  # parts no longer in the glossary
            os.remove(os.path.join(a.out, f))
        print('%d strips in %s, %d old ones removed' % (len(keep), a.out, len(gone)))
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    main()
