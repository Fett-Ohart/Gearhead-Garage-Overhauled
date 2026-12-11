"""Pull every on-screen button out of the Ghidra export of ghg.exe.

The game builds its buttons in two ways (see docs/ui.md):
- hotspot buttons: a rectangle (FUN_0040e290 x1,y1,x2,y2) plus three full-screen images
  (FUN_00458301 ... UP, DN, base): the button shows that rectangle cut from the chosen image;
- image buttons: three small images (FUN_0045841e UP, DN, UP) placed at a point (FUN_0040ca20 x,y +
  FUN_00458291).
Output: JSON list of {function, member, kind, rect, images} in file order.
Usage: python3 -I extract_ui.py <ghg_decompiled.c> <out.json>
"""
import json, re, sys

src, out = sys.argv[1], sys.argv[2]
text = open(src, encoding='utf-8', errors='replace').read()
funcs = re.split(r'\n// ==== (\S+) @ ([0-9a-f]+) ====\n', text)
# funcs = [pre, name, addr, body, name, addr, body, ...]
STR = r's_([A-Za-z0-9_]+?)_([0-9a-f]{8})'


def fname(s):
    """s_Overlays_SignIn_OkUP_tga_004eb9c8 -> Overlays/SignIn/OkUP.tga (folder guess from underscores)."""
    m = re.fullmatch(STR, s)
    name = m.group(1)
    if name.endswith('_tga'):
        name = name[:-4].replace('_', '/') + '.tga'
    return name


def num(s):
    s = s.strip()
    return int(s, 16) if s.startswith('0x') else int(s)


buttons = []
for i in range(1, len(funcs), 3):
    name, addr, body = funcs[i], funcs[i + 1], funcs[i + 2]
    if 'FUN_00458301(' not in body and 'FUN_0045841e(' not in body:
        continue
    if name.startswith('FUN_00458301') or name.startswith('FUN_0045841e'):
        continue
    var = {}
    rect = None
    point = None
    pending = None  # image button waiting for its position
    for line in body.split(';'):
        line = ' '.join(line.split())
        m = re.search(r'(pcVar\d+) = (s_\w+)', line)
        if m:
            var[m.group(1)] = m.group(2)
            continue
        m = re.search(r'FUN_0040e290\([^,]+,(0x[0-9a-f]+|\d+),(0x[0-9a-f]+|\d+),(0x[0-9a-f]+|\d+),(0x[0-9a-f]+|\d+)\)', line.replace(' ', ''))
        if m:
            rect = [num(g) for g in m.groups()]
            continue
        m = re.search(r'FUN_00458301\(\(void \*\)\(([^)]*)\),.*?,(\w+),(\w+),(\w+)\)$', line)
        if m and rect:
            imgs = [fname(var.get(v, v)) if (var.get(v, v)).startswith('s_') else v for v in m.groups()[1:]]
            buttons.append({'function': name.replace('thunk_', ''), 'member': m.group(1).replace(' ', ''),
                            'kind': 'hotspot', 'rect': rect, 'images': imgs})
            rect = None
            continue
        m = re.search(r'FUN_0045841e\(\(void \*\)\(([^)]*)\),(s_\w+),\s*(s_\w+),\s*(s_\w+)\)', line)
        if m:
            pending = {'function': name.replace('thunk_', ''), 'member': m.group(1).replace(' ', ''),
                       'kind': 'image', 'images': [fname(s) for s in m.groups()[1:]]}
            continue
        m = re.search(r'FUN_0040ca20\([^,]+,(0x[0-9a-f]+|\d+),(0x[0-9a-f]+|\d+)\)', line.replace(' ', ''))
        if m:
            point = [num(g) for g in m.groups()]
            continue
        if 'FUN_00458291(' in line and pending and point:
            pending['pos'] = point
            buttons.append(pending)
            pending = point = None
    if pending:
        buttons.append(pending)

# one entry per (function, member, rect/pos): the export lists each function twice (thunk + body)
seen, uniq = set(), []
for b in buttons:
    k = (b['function'], b['member'], tuple(b.get('rect') or b.get('pos') or []), tuple(b['images']))
    if k not in seen:
        seen.add(k)
        uniq.append(b)
json.dump(uniq, open(out, 'w'), indent=1)
print(len(uniq), 'buttons from', len({b['function'] for b in uniq}), 'functions')
