"""Record the Shop Manual's pictures and clips by playing the real game under xvfb (cloud friendly).

Reads data/manual/shots.json:
  "setups": named save folders, each made by playing a click script on top of another setup
            ({"from": "mechanic", "clicks": "...", "type": "Fett", "frames": 600}); "fresh" is the empty start.
            "env": {NAME: value} on a shot sets test switches (GH_JOB_CAR=<folder>: a random customer with that vehicle, GH_TWIST: always an unexpected owner)
            "edit": {"set": {save key: value}, "car0": {first car key: value}, "done": N story jobs} changes
            the first mechanic's save before the clicks.
  "shots":  {"id", "setup", "clicks", "frames", optional "crop": [x, y, w, h] in 640x480 units,
             "settings": {"key": "value"} added to settings.ini (layout new + wide_screen unless "layout": "screens";
             New Design shots default to 1280x720, crop units are then 640 per window width, i.e. canvas x 0.75),
             "pointer": [x, y], "size": "WxH",
             "record": [from_ms, every_ms, count] for a clip, timed like the clicks' waits}.
Stills go to data/manual/pics/<id>.png (full screen = 480x360), clips to data/manual/clips/<id>/NNN.png
(full screen = 320x240). Pictures are cut to 256 colors to keep them small.

Usage: python3 -I tools/manual_shots.py --game BUILD/gearhead --pack ASSETS_OUT [--only id,id] [--keep DIR [--reuse]]
Needs xvfb-run, a Vulkan driver (mesa lavapipe works) and Pillow.
"""
import argparse, json, os, shutil, subprocess, sys, tempfile
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STILL_SCALE, CLIP_SCALE = 0.75, 0.5   # output pixels per 640x480 unit


def run_game(game, pack, userdir, home, args, frames, size, extra_env=None):
    cmd = ['xvfb-run', '-a', '-s', '-screen 0 %sx24' % size.replace('x', 'x'), game,
           '--assets', pack, '--userdir', userdir, '--size', size, '--window', '--frames', str(frames)] + args
    env = dict(os.environ, HOME=home)
    # a daytime clock (local noon) so clock secrets like Night Owl (2-5 AM) never pop up over a setup's clicks
    import datetime
    h = datetime.datetime.now(datetime.timezone.utc).hour
    env['TZ'] = 'NOON%+d' % (h - 12) if h != 12 else 'UTC'
    env.update({'GH_SEED': '1', 'GH_HOLIDAY': 'none'})  # the same rolls each run (no surprise offers popping up), no holiday dressing
    env.update(extra_env or {})  # a shot's "env": test switches (GH_JOB_CAR, GH_TWIST...)
    r = subprocess.run(cmd, cwd=os.path.dirname(pack.rstrip('/')) or '.', env=env,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=600)
    if r.returncode != 0 and 'closed normally' in r.stdout:  # a crash on the way out: the picture is already saved
        print('warning: the game crashed after closing (%d)' % r.returncode)
    elif r.returncode != 0:
        sys.exit('game failed (%d): %s\n%s' % (r.returncode, ' '.join(cmd), r.stdout[-2000:]))


def settings_add(userdir, extra):
    path = os.path.join(userdir, 'settings.ini')
    lines = open(path).read().splitlines() if os.path.exists(path) else []
    keys = {k for k in extra}
    lines = [l for l in lines if l.split('=', 1)[0].strip() not in keys]
    lines += ['%s=%s' % (k, v) for k, v in extra.items()]
    open(path, 'w').write('\n'.join(lines) + '\n')


def save_pic(src, dst, crop, scale, unit):
    im = Image.open(src).convert('RGB')
    x, y, w, h = crop
    im = im.crop((round(x * unit), round(y * unit), round((x + w) * unit), round((y + h) * unit)))
    im = im.resize((max(1, round(w * scale)), max(1, round(h * scale))), Image.LANCZOS)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    im.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).save(dst, optimize=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--game', required=True)
    ap.add_argument('--pack', required=True)
    ap.add_argument('--shots', default=os.path.join(ROOT, 'data/manual/shots.json'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'data/manual'))
    ap.add_argument('--only', default='')
    ap.add_argument('--keep', default='')
    ap.add_argument('--reuse', action='store_true')
    a = ap.parse_args()
    game, pack = os.path.abspath(a.game), os.path.abspath(a.pack)
    spec = json.load(open(a.shots))
    only = set(filter(None, a.only.split(',')))
    work = a.keep or tempfile.mkdtemp(prefix='ghshots')
    home = os.path.join(work, 'home')
    os.makedirs(home, exist_ok=True)
    made = {}

    def setup(name):
        if name in made:
            return made[name]
        d = os.path.join(work, 'setup-' + name)
        if a.reuse and os.path.isdir(d):  # --keep DIR --reuse: setups made by an earlier run
            made[name] = d
            return d
        shutil.rmtree(d, ignore_errors=True)
        if name == 'fresh':
            os.makedirs(d)
            settings_add(d, {'game_chosen': '1', 'layout': 'screens'})  # setups click through Enhanced Screens; shots switch to the New Design
        else:
            s = spec['setups'][name]
            shutil.copytree(setup(s.get('from', 'fresh')), d)
            settings_add(d, s.get('settings', {}))
            if 'edit' in s:  # change the first mechanic's save by hand (story progress, cash, the car on a job)
                path = os.path.join(d, 'mechanics', '0.json')
                m = json.load(open(path))
                for k, v in s['edit'].get('set', {}).items():
                    m[k] = v
                for k, v in s['edit'].get('car0', {}).items():
                    m['cars'][0][k] = v
                if 'done' in s['edit']:  # story jobs 0..N-1 finished
                    for i in range(s['edit']['done']):
                        m['completed_jobs'][i] = 1
                json.dump(m, open(path, 'w'))
            if s.get('clicks'):
                args = ['--clicks', s['clicks']] + (['--type', s['type']] if s.get('type') else [])
                run_game(game, pack, d, home, args, s.get('frames', 600), '1280x960')
        made[name] = d
        return d

    count = 0
    for shot in spec['shots']:
        if only and shot['id'] not in only:
            continue
        d = os.path.join(work, 'shot-' + shot['id'])
        shutil.rmtree(d, ignore_errors=True)
        shutil.copytree(setup(shot.get('setup', 'fresh')), d)
        # shots are taken in the New Design (the default layout) unless they set "layout": "screens"
        nd = shot.get('settings', {}).get('layout', 'new') == 'new'
        settings_add(d, dict({'layout': 'new', 'wide_screen': '1'} if nd else {}, **shot.get('settings', {})))
        size = shot.get('size', '1280x720' if nd else '1280x960')
        unit = int(size.split('x')[0]) / 640.0
        crop = shot.get('crop', [0, 0, 640, int(size.split('x')[1]) / unit])
        args = ['--clicks', shot.get('clicks', '10,10')]
        if shot.get('pointer'):
            args += ['--pointer', '%d,%d' % tuple(shot['pointer'])]
        if shot.get('type'):
            args += ['--type', shot['type']]
        if 'record' in shot:
            f, e, n = shot['record']
            frames_dir = os.path.join(d, 'frames')
            run_game(game, pack, d, home, args + ['--record', '%s:%d:%d:%d' % (frames_dir, f, e, n)],
                     shot.get('frames', 100000), size, shot.get('env'))  # the game stops by itself after the last frame
            dst = os.path.join(a.out, 'clips', shot['id'])
            shutil.rmtree(dst, ignore_errors=True)
            got = sorted(x for x in os.listdir(frames_dir) if x.endswith('.bmp'))
            for x in got:
                save_pic(os.path.join(frames_dir, x), os.path.join(dst, x[:-4] + '.png'), crop, CLIP_SCALE, unit)
            print('clip %s: %d frames' % (shot['id'], len(got)))
        else:
            pic = os.path.join(d, 'shot.png')
            run_game(game, pack, d, home, args + ['--screenshot', pic], shot.get('frames', 300), size, shot.get('env'))
            save_pic(pic, os.path.join(a.out, 'pics', shot['id'] + '.png'), crop, STILL_SCALE, unit)
            print('still %s' % shot['id'])
        count += 1
    if not a.keep:
        shutil.rmtree(work, ignore_errors=True)
    print('%d shots recorded' % count)


if __name__ == '__main__':
    main()
