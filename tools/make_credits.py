#!/usr/bin/env python3
"""Writes the Shop Manual's Credits and Licenses page (gap check P6) into data/manual/manual.json.

Run after adding a sound to data/sound/SOURCES.md or a font to tools/skins/fonts:
    python3 -I tools/make_credits.py .
tests/test_credits.inc fails the build when a sound author or a font is missing from the page.
"""
import json, re, sys
from pathlib import Path

root = Path(sys.argv[1] if len(sys.argv) > 1 else '.')


def sound_authors(md):
    """Authors from every table in SOURCES.md (the column headed Author), first-seen order kept, then sorted."""
    out, col = [], None
    for line in md.splitlines():
        if not line.startswith('|'):
            col = None
            continue
        cells = [c.strip() for c in line.strip().strip('|').split('|')]
        if 'Author' in cells:
            col = cells.index('Author')
            continue
        if col is None or set(line) <= set('|- '):
            continue
        if col < len(cells) and cells[col] and cells[col] not in out:
            out.append(cells[col])
    return sorted(out, key=str.lower)


def font_name(stem):
    stem = re.sub(r'-(Regular|Bold)$', '', stem)
    return re.sub(r'(?<=[a-z0-9])(?=[A-Z])', ' ', stem)


def chunks(names, n):
    return [', '.join(names[i:i + n]) + '.' for i in range(0, len(names), n)]


BUDGET = 520  # about what a Manual page holds: characters plus 40 per line (tests check the real layout)


def weight(lines):
    return sum(len(x) + 40 for x in lines)


def pages(root):
    authors = sound_authors((root / 'data/sound/SOURCES.md').read_text(encoding='utf-8'))
    fonts = sorted(font_name(p.stem) for p in (root / 'tools/skins/fonts').glob('*.ttf'))
    basics = ['Gearhead Garage: Overhauled is a fan rebuild for personal use, made from the 1999 game\'s own files. '
              'The original team is on the Credits screen at sign-in.']
    lines = [
        'Engine: SDL3 (zlib License), nlohmann/json (MIT License), stb_image (public domain).',
        'Upscaled art: Real-ESRGAN (BSD 3-Clause License).',
        'New vehicles, parts, faces, people, decals, paint and story were made for this rebuild.',
        'Lettering in the UI styles, Google Fonts under the SIL Open Font License 1.1: ' + ', '.join(fonts) + '.',
        'Sounds: CC0 recordings from Freesound, free to use with no credit needed. Thank you to:',
    ] + chunks(authors, 6) + ['Every recording is listed with its link in data/sound/SOURCES.md.']
    out, cur, first = [], [], True
    for line in lines:
        room = BUDGET - (weight(basics) if first else 0)
        if cur and weight(cur + [line]) > room:
            out.append(cur); cur = []; first = False
        cur.append(line)
    if cur: out.append(cur)
    result = []
    for i, depth in enumerate(out):
        pid = 'credits' if i == 0 else f'credits_{i + 1}'
        nxt = [f'credits_{i + 2}'] if i + 1 < len(out) else []
        result.append({
            'id': pid, 'tab': 'start', 'section': 'Credits',
            'title': 'Credits and Licenses' if i == 0 else f'Credits and Licenses, page {i + 1}',
            'basics': basics if i == 0 else ['More of the people and tools behind the rebuild.'],
            'depth': depth, 'see': nxt or ['welcome'],
        })
    return result


def main():
    path = root / 'data/manual/manual.json'
    raw = path.read_text(encoding='utf-8')
    d = json.loads(raw)
    ps = pages(root)
    kept = [x for x in d['pages'] if not str(x.get('id', '')).startswith('credits')]
    d['pages'] = kept + ps
    for t in d['tabs']:
        if t['id'] == 'start' and 'Credits' not in t['sections']:
            t['sections'].append('Credits')
    indent = 1 if '\n "' in raw[:200] else 2 if '\n  "' in raw[:200] else None
    path.write_text(json.dumps(d, indent=indent, ensure_ascii=False) + '\n', encoding='utf-8')
    print(f'credits: {len(ps)} pages')


if __name__ == '__main__':
    main()
