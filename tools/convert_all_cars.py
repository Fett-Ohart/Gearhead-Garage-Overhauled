"""Convert every .car in a folder (plus extra files) into assets. Usage: python3 -I convert_all_cars.py <out_dir> <car files or folders...>"""
import json, os, sys, traceback
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from convert_car import convert
out = sys.argv[1]; srcs = []
for a in sys.argv[2:]:
    if os.path.isdir(a):
        srcs += [os.path.join(a, f) for f in sorted(os.listdir(a)) if os.path.isfile(os.path.join(a, f))
                 and open(os.path.join(a, f), 'rb').read(4) == b'\x01\x00\x00\x80']
    else:
        srcs.append(a)
# Cars Fett chose to leave out (data/cars_removed.txt, data/cars_unofficial.txt): one file name per line;
# "# " starts a comment line, and " # ..." after a name is a comment (some car names have a # in them).
import re
skip = set()
for name in ('cars_removed.txt', 'cars_unofficial.txt'):
    skip_list = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', name)
    if not os.path.exists(skip_list): continue
    for l in open(skip_list, encoding='utf-8'):
        l = l.rstrip('\n')
        if l.startswith('# ') or l.strip() in ('', '#'): continue
        skip.add(re.sub(r'\s+#(\s.*)?$', '', l).strip().lower())
srcs = [s for s in srcs if os.path.basename(s).lower() not in skip]
report = []
for s in srcs:
    base = os.path.splitext(os.path.basename(s))[0]
    try:
        name, nt, nm, nmesh, np_ = convert(s, os.path.join(out, base))
        report.append({'file': os.path.basename(s), 'name': name, 'textures': nt, 'materials': nm, 'meshes': nmesh, 'parts': np_})
    except Exception as ex:
        report.append({'file': os.path.basename(s), 'error': f'{type(ex).__name__}: {ex}'})
json.dump(report, open(os.path.join(out, 'report.json'), 'w'), indent=1)
# A short list of every car (folder, name, CD_ID, minimum skill) so the game needn't open each car.json.
index = []
for r in report:
    if 'error' in r: continue
    folder = os.path.splitext(r['file'])[0]
    j = json.load(open(os.path.join(out, folder, 'car.json')))
    index.append({'folder': folder, 'name': j['name'], 'id': j.get('id', -1), 'min_skill': j.get('min_skill', 0)})
if os.path.exists(os.path.join(out, 'index.json')) and len(srcs) < 2:
    pass  # a single-car run doesn't replace the full list
else:
    json.dump(index, open(os.path.join(out, 'index.json'), 'w'), indent=1)
ok = sum('error' not in r for r in report)
print(f'{ok} of {len(report)} cars converted')
for r in report:
    if 'error' in r: print('FAILED', r['file'], r['error'])
