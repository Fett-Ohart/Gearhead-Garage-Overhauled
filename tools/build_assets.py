"""Rebuild the whole asset pack from the clean game copy and the official update files, in one command.

Usage: python3 -I tools/build_assets.py [--zip /mnt/project-files/gearhead.zip] [--out assets/out]

Steps: unzip the game into a temp folder (the zip is only read), unpack ghg.exe, unpack the update
files, then convert graphics, cars, decals, jobs, mechanics, sounds and scenes. Finishes with
MANIFEST.txt (sha256 of every output file) and a summary of counts.
"""
import argparse, hashlib, json, os, shutil, subprocess, sys, tempfile, time, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def run(tool, *args):
    r = subprocess.run([sys.executable, '-I', os.path.join(HERE, tool), *args], capture_output=True, text=True)
    if r.returncode:
        sys.exit(f'FAILED {tool} {args}\n{r.stdout}\n{r.stderr}')
    return r.stdout.strip()


def run_cached(name, tool, *args):
    """A slow step that tools/sharedpack.py may reuse from the shared cache (GH_STEP_CACHE=1, set by sharedpack get)."""
    if os.environ.get('GH_STEP_CACHE') != '1':
        return run(tool, *args)
    sys.path.insert(0, HERE)
    import sharedpack
    return sharedpack.cached_step(name, [sys.executable, '-I', os.path.join(HERE, tool), *args], args[0]).strip()


def step(msg):
    print(f'[{time.strftime("%H:%M:%S")}] {msg}', flush=True)


def sha256(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--zip', default='/mnt/project-files/gearhead.zip')
    ap.add_argument('--sounds', default='/mnt/project-files/gearhead-sounds-ai.zip',
                    help='improved sounds zip (part 5.8); skipped if missing')
    ap.add_argument('--gh-remodel', default='',
                    help='gh_remodel binary: builds the Enhanced look of the official cars (remodel/cars); skipped if not given')
    ap.add_argument('--out', default=os.path.join(ROOT, 'assets', 'out'))
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    if os.path.exists(out):
        shutil.rmtree(out)
    os.makedirs(out)
    tmp = tempfile.mkdtemp(prefix='ghg-build-')
    try:
        step('unzip game copy')
        with zipfile.ZipFile(a.zip) as z:
            z.extractall(tmp)
        game = os.path.join(tmp, 'gearhead')
        data = os.path.join(game, 'Data')

        step('unpack ghg.exe (ASPack, by emulation)')
        run('unaspack.py', os.path.join(game, 'ghg.exe'), os.path.join(tmp, 'ghg.pkl'))
        exe = os.path.join(tmp, 'ghg_unpacked.exe')
        run('rebuild.py', os.path.join(tmp, 'ghg.pkl'), exe)

        step('unpack official updates')
        upd = os.path.join(ROOT, 'reference', 'updates')
        for name in ('Patch3', 'PatchD3D', 'Santa'):
            run('unpack_zip_upd.py', os.path.join(upd, name + '.upd'), os.path.join(out, 'updates', name))
        for name in ('Patch1', 'WinXP', 'Patch2'):
            run('unpack_installer_upd.py', os.path.join(upd, name + '.upd'), os.path.join(out, 'updates', name))

        step('graphics')
        for name in ('Gfx24', 'Gfx8'):
            t = os.path.join(tmp, 'tga', name)
            run('unpack_gfxdat.py', exe, os.path.join(data, name + '.dat'), t)
            run('tga_to_png.py', t, os.path.join(out, 'gfx', name))
        shutil.copy(os.path.join(data, 'Pal.bmp'), os.path.join(out, 'gfx', 'Pal.bmp'))

        step('cars (slowest step)')
        print('  ' + run('convert_all_cars.py', os.path.join(out, 'cars'), os.path.join(data, 'Cars'),
                         os.path.join(out, 'updates', 'Santa', 'files', 'santa.car')))

        step('decals, jobs, mechanics')
        for sub, ext, dst in (('Decals', '.dpk', 'decals'), ('Jobs', '.jpk', 'jobs')):
            d = os.path.join(data, sub)
            for f in sorted(os.listdir(d)):
                if f.lower().endswith(ext):
                    run('convert_tagged.py', os.path.join(d, f), os.path.join(out, dst, f[:-4]))
        run('convert_tagged.py', os.path.join(data, 'Mechanics', '0.mek'), os.path.join(out, 'mechanics'))
        run('unpack_gfxdat.py', exe, os.path.join(data, 'Jobs', 'random.dat'), os.path.join(out, 'jobs', 'random'))

        step('sounds and scenes')
        for name in ('Sound16', 'Sound8'):
            run('unpack_gfxdat.py', exe, os.path.join(data, name + '.dat'), os.path.join(out, 'sound', name))
        run('unpack_gfxdat.py', exe, os.path.join(data, 'Scenes.dat'), os.path.join(out, 'scenes'))
        for f in sorted(os.listdir(os.path.join(out, 'scenes'))):
            if f.lower().endswith('.3ds'):
                run('convert_3ds.py', os.path.join(out, 'scenes', f), os.path.join(out, 'scenes', f[:-4].lower()))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    step('screen layouts')
    os.makedirs(os.path.join(out, 'ui'), exist_ok=True)
    shutil.copy(os.path.join(ROOT, 'data', 'ui', 'screens.json'), os.path.join(out, 'ui', 'screens.json'))
    # Enhanced New Design (src/ndkit.h): its icons (tools/newdesign/make_icons.py) and typefaces (OFL, tools/skins/fonts)
    nd = os.path.join(out, 'ui', 'nd')
    shutil.rmtree(nd, ignore_errors=True)
    shutil.copytree(os.path.join(ROOT, 'data', 'ui', 'nd'), nd)
    os.makedirs(os.path.join(nd, 'fonts'), exist_ok=True)
    for f in ('BlackOpsOne-Regular.ttf', 'Oswald.ttf', 'Caveat.ttf', 'SpecialElite-Regular.ttf',
              'ArchitectsDaughter-Regular.ttf', 'PermanentMarker-Regular.ttf'):
        shutil.copy(os.path.join(ROOT, 'tools', 'skins', 'fonts', f), os.path.join(nd, 'fonts', f))

    step('extra decals')
    run('make_decals.py', out)
    step('achievement badges')
    run('make_badges.py', out)
    step('finale keepsakes')  # the regulars' gifts for the bay photo wall (recap.h)
    run('make_keepsakes.py', out)
    step('new customer faces')
    run('install_faces.py', out)
    step('painted customer portraits')  # Enhanced: every person in data/people/people.json, all moods (tools/faces, cached)
    print('  ' + run(os.path.join('faces', 'make_faces.py'), out).splitlines()[-1])
    step('felt customer faces')  # Overhauled: each person as a live felt bust (tools/felt, Blender bpy, cached)
    print('  ' + run(os.path.join('felt', 'make_felt.py'), out).splitlines()[-1])
    step('extra dialog buttons')  # CASH / TRADE / KEEP for trades, before the UI styles draw theirs
    run('make_dialog_buttons.py', out)
    step('UI styles')   # Enhanced Settings "UI Style" (tools/skins); run it again after upscale_art.py for crisper art
    print('  ' + run_cached('skins', os.path.join('skins', 'make_skins.py'), out).replace('\n', ', '))

    step('improved sounds')
    if os.path.exists(a.sounds):
        print("  " + run("import_sounds.py", a.sounds, out).splitlines()[-1])
    else:
        print('  no improved sounds zip, skipped')

    step('sound refresh')   # Enhanced engine starts, variety takes, new-feature and ambience sounds (tools/sound/)
    snd = os.path.join(ROOT, 'data', 'sound')
    n = 0
    for r, _, fs in os.walk(snd):
        for f in fs:
            if f.endswith('.wav'):
                dst = os.path.join(out, 'hd', 'sound', os.path.relpath(os.path.join(r, f), snd))
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                shutil.copy(os.path.join(r, f), dst)
                n += 1
    print(f'  {n} sounds')

    step('story')
    os.makedirs(os.path.join(out, 'story'), exist_ok=True)
    shutil.copy(os.path.join(ROOT, 'data', 'story', 'chapter2.json'), os.path.join(out, 'story', 'chapter2.json'))
    shutil.copy(os.path.join(ROOT, 'data', 'story', 'chapter3.json'), os.path.join(out, 'story', 'chapter3.json'))
    shutil.copy(os.path.join(ROOT, 'data', 'story', 'chapter4.json'), os.path.join(out, 'story', 'chapter4.json'))
    shutil.copy(os.path.join(ROOT, 'data', 'story', 'chapter5.json'), os.path.join(out, 'story', 'chapter5.json'))
    shutil.copy(os.path.join(ROOT, 'data', 'story', 'farm.json'), os.path.join(out, 'story', 'farm.json'))  # tractor specials
    shutil.copy(os.path.join(ROOT, 'data', 'story', 'holidays.json'), os.path.join(out, 'story', 'holidays.json'))  # holiday arcs

    step('customer talk')  # Enhanced: data/talk/*.txt (src/talk.cpp): mood lines, events, who says what
    tdir = os.path.join(out, 'talk')
    os.makedirs(tdir, exist_ok=True)
    for f in sorted(os.listdir(os.path.join(ROOT, 'data', 'talk'))):
        if f.endswith('.txt'):
            shutil.copy(os.path.join(ROOT, 'data', 'talk', f), os.path.join(tdir, f))

    step('people')  # Enhanced: named characters' recipes, one per portrait and 3D body (src/people.h)
    os.makedirs(os.path.join(out, 'people'), exist_ok=True)
    shutil.copy(os.path.join(ROOT, 'data', 'people', 'people.json'), os.path.join(out, 'people', 'people.json'))
    shutil.copy(os.path.join(ROOT, 'data', 'people', 'customers.json'), os.path.join(out, 'people', 'customers.json'))  # the customer pictures' recipes (lot buyers)

    step('interior tab')  # Enhanced: the Workshop's INTERIOR tab for campers and RVs, cut from the game's own tab art
    print('  ' + run('make_interior_tab.py', out))

    step('shop manual')   # Enhanced in-game guide: art from the game's own plate and fonts, data/manual pages
    print('  ' + run('make_manual_art.py', out))

    step('vehicle types')  # Enhanced: data/kinds/*.json (src/kinds.cpp) + index.json
    kdir = os.path.join(out, 'kinds')
    os.makedirs(kdir, exist_ok=True)
    kinds = []
    for f in sorted(os.listdir(os.path.join(ROOT, 'data', 'kinds'))):
        if f.endswith('.json'):
            shutil.copy(os.path.join(ROOT, 'data', 'kinds', f), os.path.join(kdir, f))
            if not f.endswith('.model.json'):
                kinds.append(f[:-5])
    with open(os.path.join(kdir, 'index.json'), 'w') as o:
        json.dump(kinds, o)
    print('  ' + run(os.path.join('skins', 'make_kind_tabs.py'), out))  # renamed workshop tabs (data/kinds "tabs")
    step('ready-made props')  # Enhanced: farm implements (tools/carmodels/tractor_props.py), opened from the Model Creator
    os.makedirs(os.path.join(out, 'props'), exist_ok=True)
    for f in sorted(os.listdir(os.path.join(ROOT, 'data', 'props'))):
        if f.endswith('.json'):
            shutil.copy(os.path.join(ROOT, 'data', 'props', f), os.path.join(out, 'props', f))
    step('performance figures')  # Enhanced: each vehicle's own hp and star starts (tools/perf/make_vehicle_perf.py)
    os.makedirs(os.path.join(out, 'perf'), exist_ok=True)
    shutil.copy(os.path.join(ROOT, 'data', 'perf', 'vehicles.json'), os.path.join(out, 'perf', 'vehicles.json'))
    step('parts kits')   # Enhanced new parts per official car (tools/parts/make_kit.py writes data/parts/cars/<car>/)
    kits = os.path.join(ROOT, 'data', 'parts', 'cars')
    if os.path.isdir(kits):
        shutil.copytree(kits, os.path.join(out, 'parts', 'cars'))
        print('  ' + ', '.join(sorted(os.listdir(kits))))
    lib = os.path.join(ROOT, 'data', 'parts', 'library')   # the official parts library (tools/parts/make_library.py)
    if os.path.isdir(lib):
        shutil.copytree(lib, os.path.join(out, 'parts', 'library'))
        print(f'  library: {len([d for d in os.listdir(lib) if os.path.isdir(os.path.join(lib, d))])} parts')
    skip = os.path.join(ROOT, 'data', 'parts', 'kit_skip.json')   # standard parts a vehicle can't have (tools/kitcheck.py)
    if os.path.exists(skip):
        shutil.copy(skip, os.path.join(out, 'parts', 'kit_skip.json'))

    step('Enhanced look of the official cars')
    if a.gh_remodel:
        subprocess.run(['sh', os.path.join(ROOT, 'tools', 'remodel', 'remodel_all.sh'), out, a.gh_remodel], check=True)
    else:
        print('  no --gh-remodel given, skipped (tools/remodel/remodel_all.sh adds it later)')

    step('motorcycles')  # Enhanced only: the shipped bikes (tools/carmodels/bikes_batch*.py) made with MAKE CAR, ids 500-599
    if a.gh_remodel:
        subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'carmodels', 'ship_bikes.py'), out, a.gh_remodel], check=True)
    else:
        print('  no --gh-remodel given, skipped (tools/carmodels/ship_bikes.py adds them later)')

    step('new cars')  # Enhanced only: the 79 shipped 2002-2010 cars (tools/carmodels/cars_*.py) made with MAKE CAR, ids 200-299
    if a.gh_remodel:
        subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'carmodels', 'ship_cars.py'), out, a.gh_remodel], check=True)
    else:
        print('  no --gh-remodel given, skipped (tools/carmodels/ship_cars.py adds them later)')

    step('holiday vehicles')  # Enhanced only: tools/carmodels/cars_holiday.py (the Coachman hearse...), ids 400-419, in season
    if a.gh_remodel:
        subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'carmodels', 'ship_holiday.py'), out, a.gh_remodel], check=True)
    else:
        print('  no --gh-remodel given, skipped (tools/carmodels/ship_holiday.py adds them later)')

    step('semis, campers, RVs')  # Enhanced only: tools/carmodels/rigs_*.py made with MAKE CAR, ids 750-899
    if a.gh_remodel:
        subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'carmodels', 'ship_rigs.py'), out, a.gh_remodel], check=True)
    else:
        print('  no --gh-remodel given, skipped (tools/carmodels/ship_rigs.py adds them later)')

    step('off-road')  # Enhanced only: tools/carmodels/offroad_batch*.py made with MAKE CAR (quads, side-by-sides, karts, minibikes, buggies)
    if a.gh_remodel:
        subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'carmodels', 'ship_offroad.py'), out, a.gh_remodel], check=True)
    else:
        print('  no --gh-remodel given, skipped (tools/carmodels/ship_offroad.py adds them later)')

    step('tractors')  # Enhanced only: tools/carmodels/tractor_lineup.py made with MAKE CAR, ids 950-999
    if a.gh_remodel:
        subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'carmodels', 'ship_tractors.py'), out, a.gh_remodel], check=True)
    else:
        print('  no --gh-remodel given, skipped (tools/carmodels/ship_tractors.py adds them later)')

    step('class accessories')  # Enhanced: the library's class accessories (tools/parts/make_accessories.py, ids 1200-1299)
    if a.gh_remodel:           # fitted into the kit of every shipped vehicle whose class they suit
        subprocess.run([a.gh_remodel, 'accessories', out], check=True)
    else:
        print('  no --gh-remodel given, skipped (gh_remodel accessories <assets> adds them later)')

    step('manifest')
    files = sorted(os.path.relpath(os.path.join(r, f), out) for r, _, fs in os.walk(out) for f in fs)
    with open(os.path.join(out, 'MANIFEST.txt'), 'w') as m:
        for f in files:
            m.write(f'{sha256(os.path.join(out, f))}  {f}\n')
    counts = {}
    for f in files:
        top = f.split(os.sep)[0]
        counts[top] = counts.get(top, 0) + 1
    cars = json.load(open(os.path.join(out, 'cars', 'report.json')))
    errs = [c for c in cars if 'error' in c]
    print(json.dumps({'files': len(files), 'by_folder': counts, 'cars': len(cars), 'car_errors': len(errs)}, indent=1))
    if errs:
        sys.exit(1)
    step('done')


if __name__ == '__main__':
    main()
