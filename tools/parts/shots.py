"""Real-engine screenshots of every part of a car's kit, fitted, plus a picture sheet.

Usage: python3 -I tools/parts/shots.py <assets with the kit> <car> <out dir> [--game build/gearhead] [--only id,id]
  <assets with the kit>: an asset pack whose parts/cars/<car>/ holds the kit (build_assets copies data/parts there;
  for a quick look make a folder of symlinks to assets/out plus parts -> data/parts).
  Needs xvfb-run and the game built. Each shot runs the game in the free workshop (--screen workshop --car <car>)
  with --parts (fit the part, take off what covers it), --look (camera on the part) and a tab click, then crops
  the 3D view. The camera spot comes from the part's mesh box and side; a car's spec can override it with
  SHOTS = {id: {'look': (x, y, z, dist), 'camera': 'dx,dy,0', 'tab': 0-3, 'parts': '-113,+70'}}.
  Writes <out>/<id>.png, <out>/catalog.png, <out>/original.png and the sheet <out>/<car>-parts.png."""
import argparse, importlib.util, json, os, shutil, signal, subprocess, sys, tempfile, time
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from carmesh import CarMesh   # noqa: E402

TABS = {0: None, 1: '185,61', 2: '280,61', 3: '417,61'}   # COMPLETE, ENGINE, BODY, RUNNING GEAR (640x480)
YAW = {'rear': -60, 'right': 97, 'front': 254, 'left': 411}  # --camera dx for each side (157 px per quarter turn)
VIEW = (10, 165, 770, 685)                                 # the 3D view in a 1280x960 frame


def run_game(game, assets, userdir, args, out_png, size=(1280, 960)):
    """Runs the game until it saved its screenshot, then stops it (some drivers hang on exit)."""
    tmp = tempfile.mkdtemp(prefix='ghshot-')
    bmp = os.path.join(tmp, 's.bmp'); log = os.path.join(tmp, 'log')
    cmd = ['xvfb-run', '-a', '-s', f'-screen 0 {size[0]}x{size[1]}x24', game, '--assets', assets, '--userdir', userdir,
           '--size', f'{size[0]}x{size[1]}', '--frames', '40', '--screenshot', bmp] + args
    with open(log, 'w') as lf:
        p = subprocess.Popen(cmd, stdout=lf, stderr=subprocess.STDOUT, start_new_session=True)
    for _ in range(600):
        if p.poll() is not None: break
        if os.path.exists(log) and '\nsaved ' in '\n' + open(log, errors='replace').read(): time.sleep(1.0); break
        time.sleep(0.5)
    try: os.killpg(p.pid, signal.SIGKILL)
    except ProcessLookupError: pass
    ok = os.path.exists(bmp)
    if ok: Image.open(bmp).save(out_png)
    shutil.rmtree(tmp, ignore_errors=True)
    return ok


def plan(assets, car, spec_shots):
    kit = json.load(open(os.path.join(assets, 'parts', 'cars', car, 'parts.json')))
    km = CarMesh(os.path.join(assets, 'parts', 'cars', car, 'parts.gltf'))
    remodel = os.path.join(assets, 'remodel', 'cars', car, car + '.gltf')
    base = CarMesh(remodel if os.path.exists(remodel) else os.path.join(assets, 'cars', car, car + '.gltf'))
    allp = np.concatenate([base.nodes[n].reshape(-1, 3) for n in base.nodes if n != 'model'])
    clo, chi = allp.min(0), allp.max(0); cc = (clo + chi) / 2
    official = json.load(open(os.path.join(assets, 'cars', car, 'car.json')))
    names = {}
    for p in official['parts']:
        r = {e['tag']: e['value'] for e in p['record']}
        names[r[300]] = r[301]
    shots = []
    for p in kit['parts']:
        r = {}
        for e in p['record']: r.setdefault(e['tag'], []).append(e['value'])
        pid, name, custom, region, mesh = r[300][0], r[301][0], r[302][0], r[303][0], r[304][0]
        T = km.nodes.get(mesh, base.nodes.get(mesh))
        P = T.reshape(-1, 3); lo, hi = P.min(0), P.max(0); ctr = (lo + hi) / 2
        rad = float(np.linalg.norm(hi - lo)) / 2
        rel = (ctr - cc) / (chi - clo)
        remove = r.get(308, [{}])[0]; remove = remove.get('ints', []) if isinstance(remove, dict) else []
        side = 'left' if rel[2] < -0.18 else 'right' if rel[2] > 0.18 else 'front' if rel[0] < -0.2 else 'rear' if rel[0] > 0.2 else 'left'
        if rad > 0.35 * float(np.linalg.norm(chi - clo)): side = 'left' if side in ('left', 'right') else side   # car-wide parts
        doors = [i for i in remove if 'Door' in names.get(i, '')]
        hidden = not custom or region != 2
        tab = region if (region in (1, 3) and hidden) else 0
        dy = 70 if region == 1 else (-10 if region == 3 else 35)
        dist = float(np.clip(rad * 2.6, 55 if region != 2 else 75, 200))
        take_off = list(remove)
        if doors: side = 'left'
        if mesh.startswith('$') and region == 2 and any(names.get(i, '').startswith(('Left Door', 'Right Door')) for i in remove):
            take_off += [i for i, n in names.items() if n.startswith('Cab Roof')]
        turn = {'left': 35, 'right': -35}.get(side, 0)    # a three-quarter view from behind the part
        args = {'look': tuple(np.round(ctr, 1)) + (round(dist, 1),), 'camera': f'{YAW[side] + turn},{dy},0',
                'tab': tab, 'parts': ','.join([f'+{pid}'] + [f'-{i}' for i in take_off])}
        args.update(spec_shots.get(pid, {}))
        shots.append(dict(id=pid, name=name, custom=bool(custom), region=region,
                          cost=(r[305][0], r[306][0]), bolts=len(r.get(313, [])), args=args))
    return shots


def shot_args(car, a):
    out = ['--screen', 'workshop', '--car', car, '--paint', '3', '--look', ','.join(str(v) for v in a['look']),
           '--camera', a['camera'], '--parts', a['parts']]
    if TABS.get(a['tab']): out += ['--clicks', TABS[a['tab']]]
    return out


def sheet(car, shots, out_dir, title):
    tw, th = 380, 260
    cols = 4
    extra = [('catalog', 'Catalog page (Engine tab)'), ('enhanced', 'Enhanced: stock kit parts on'), ('original', 'Original switch: no new parts')]
    tiles = [(f'{s["id"]}.png', f'{s["id"]} {s["name"]}{" (upgrade)" if s["custom"] else ""}',
              f'${s["cost"][0]:.0f}-{s["cost"][1]:.0f}  {s["bolts"]} bolts') for s in shots]
    tiles += [(f'{n}.png', t, '') for n, t in extra if os.path.exists(os.path.join(out_dir, f'{n}.png'))]
    rows = (len(tiles) + cols - 1) // cols
    W = Image.new('RGB', (cols * tw + (cols + 1) * 8, 60 + rows * (th + 44)), (24, 24, 26))
    d = ImageDraw.Draw(W)
    try:
        big = ImageFont.truetype('DejaVuSans-Bold.ttf', 26); small = ImageFont.truetype('DejaVuSans.ttf', 15)
        bold = ImageFont.truetype('DejaVuSans-Bold.ttf', 15)
    except OSError:
        big = small = bold = ImageFont.load_default()
    d.text((10, 14), title, fill=(240, 200, 60), font=big)
    for i, (f, cap, sub) in enumerate(tiles):
        x = 8 + (i % cols) * (tw + 8); y = 60 + (i // cols) * (th + 44)
        p = os.path.join(out_dir, f)
        if os.path.exists(p):
            W.paste(Image.open(p).convert('RGB').resize((tw, th), Image.LANCZOS), (x, y))
        d.text((x + 2, y + th + 3), cap, fill=(235, 235, 235), font=bold)
        d.text((x + 2, y + th + 22), sub, fill=(170, 170, 170), font=small)
    path = os.path.join(out_dir, f'{car}-parts.png')
    W.save(path)
    return path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('assets'); ap.add_argument('car'); ap.add_argument('out')
    ap.add_argument('--game', default=os.path.join(HERE, '..', '..', 'build', 'gearhead'))
    ap.add_argument('--only', default='')
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--title', default='')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    spec_shots = {}
    sp = os.path.join(HERE, f'spec_{a.car}.py')
    if os.path.exists(sp):
        spec = importlib.util.spec_from_file_location('spec', sp); mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
        spec_shots = getattr(mod, 'SHOTS', {})
    shots = plan(a.assets, a.car, spec_shots)
    only = {int(v) for v in a.only.split(',') if v}
    ud = tempfile.mkdtemp(prefix='ghud-')
    ud_orig = tempfile.mkdtemp(prefix='ghud-')
    open(os.path.join(ud_orig, 'settings.ini'), 'w').write('original_game = true\n')
    jobs = []
    for s in shots:
        if only and s['id'] not in only: continue
        jobs.append((shot_args(a.car, s['args']), os.path.join(a.out, f'{s["id"]}.png'), ud))
    if not only:
        jobs.append((['--screen', 'workshop', '--car', a.car, '--paint', '3', '--clicks', '185,61;577,293'], os.path.join(a.out, 'catalog_full.png'), ud))
        jobs.append((['--screen', 'workshop', '--car', a.car, '--paint', '3', '--camera', '-30,25,0', '--look', '0,0,0,330'],
                     os.path.join(a.out, 'original.png'), ud_orig))
        jobs.append((['--screen', 'workshop', '--car', a.car, '--paint', '3', '--camera', '-30,25,0', '--look', '0,0,0,330'],
                     os.path.join(a.out, 'enhanced.png'), ud))
    from concurrent.futures import ThreadPoolExecutor
    def one(j):
        args, png, userdir = j
        full = png[:-4] + '_full.png' if not png.endswith('_full.png') else png
        ok = run_game(os.path.abspath(a.game), os.path.abspath(a.assets), userdir, args, full)
        if ok and not png.endswith('_full.png'):
            Image.open(full).crop(VIEW).save(png); os.remove(full)
        print(('ok  ' if ok else 'FAIL') + ' ' + os.path.basename(png), flush=True)
    with ThreadPoolExecutor(a.jobs) as ex: list(ex.map(one, jobs))
    cat = os.path.join(a.out, 'catalog_full.png')
    if os.path.exists(cat):
        Image.open(cat).save(os.path.join(a.out, 'catalog.png')); os.remove(cat)
    path = sheet(a.car, shots, a.out, a.title or f'{a.car}: new parts (Enhanced), real-engine shots')
    json.dump(shots, open(os.path.join(a.out, 'shots.json'), 'w'), indent=1)
    print('sheet', path)


if __name__ == '__main__':
    main()
