"""Which readable texts of the original exe our code lacks, per original source file.
Usage: python3 -I tools/text_gaps.py data/codemap.json . ghg_decompiled.c"""
import json, re, sys, os, glob
cm = json.load(open(sys.argv[1]))
src = sys.argv[2]
dec = open(sys.argv[3], encoding='latin1').read()
# function bodies
parts = re.split(r'^// ==== (\S+) @ ([0-9a-f]+) ====$', dec, flags=re.M)
bodies = {}
for i in range(1, len(parts), 3):
    name, addr, body = parts[i], parts[i+1], parts[i+2]
    if name.startswith('thunk_'): continue
    bodies[addr] = body
where = {}
for f in cm['functions']:
    where[f['addr']] = f['file'] or f['near'] or '?'
# our text corpus
corpus = ''
for pat in ['src/*.cpp', 'src/*.h', 'data/**/*.json', 'data/**/*.txt', 'tools/*.py']:
    for p in glob.glob(os.path.join(src, pat), recursive=True):
        try: corpus += open(p, encoding='utf-8', errors='replace').read().lower()
        except Exception: pass
# s_ symbols: decode the readable part from the symbol name is lossy; use symbol list from strings in exe instead
syms = set()
out = {}
for addr, body in bodies.items():
    for m in re.finditer(r'\bs_([A-Za-z0-9_]+)_([0-9a-f]{8})\b', body):
        word = m.group(1)
        if re.search(r'_(wav|tga|jpg|bmp|3ds|car|txt|dat|ini|vd|dll|cpp|h)$', word, re.I): continue
        if len(word) < 8: continue
        out.setdefault(where.get(addr, '?'), set()).add((word, m.group(2)))
for fileg in sorted(out):
    if 'start ..' in fileg or fileg.startswith('after'): pass
    miss = []
    for word, a in sorted(out[fileg]):
        words = [w for w in word.lower().split('_') if w]
        # consider found if the longest 3 words appear consecutively-ish in corpus
        probe = ' '.join(words[:4])
        if probe in corpus or word.lower() in corpus: continue
        alt = ''.join(words[:3])
        if alt in corpus.replace(' ', ''): continue
        miss.append(word)
    if miss:
        print('##', fileg, len(miss))
        for w in miss: print('   ', w)
