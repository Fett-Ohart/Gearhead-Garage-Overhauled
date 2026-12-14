#!/usr/bin/env python3
# American spelling sweep (Fett, 2026-12-13: every word in the game is American English). american-spelling: skip-file
# Usage: python3 -I tools/american.py <repo>            lists British spellings left (whole words only)
#        python3 -I tools/american.py <repo> --apply    fixes them in place
# Whole words only: parts of identifiers and node names (^fltyre_whitewall, kTyre, hair_colour) are never touched.
# A line that already holds the American word next to the British one (an alias for old saves, like
# {"tyre", "tire"}) is left as it is, and so is a line marked "american-spelling: keep" (ids, node names). A file with the text "american-spelling: skip-file" is skipped.
# Word list: tools/american_words.json (British -> American, from the breame list, MIT; disc, gauge,
# fillet, aesthetic, dialogue kept since Americans use them too), plus UK car words: bonnet -> hood,
# windscreen -> windshield, silencer -> muffler, mudguard -> fender, number plate -> license plate,
# tail tidy -> fender eliminator, tarmac -> asphalt, towards -> toward.
# Not automatic (check by hand): "all round" -> "all around", "turns round" -> "turns around",
# tick/ticked -> check/checked, autumn -> fall, boot -> trunk (car), gearbox -> transmission.
import json, re, sys, os, collections
B = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'american_words.json')))
PHRASES = [('number plate','license plate'),('tail tidy','fender eliminator')]
def case(src, dst):
    if src.isupper() and len(src) > 1: return dst.upper()
    if src[0].isupper(): return dst[0].upper() + dst[1:]
    return dst
def title_phrase(src, dst):
    # word-by-word case
    sw, dw = src.split(' '), dst.split(' ')
    return ' '.join(case(sw[min(i, len(sw)-1)], d) for i, d in enumerate(dw))
WORD = re.compile(r'(?<![A-Za-z0-9_])[A-Za-z]+(?![A-Za-z0-9_])')
PH = [(re.compile(r'(?<![A-Za-z0-9_])' + a.replace(' ', r'\s') + r'(s|es)?(?![A-Za-z0-9_])', re.I), b) for a, b in PHRASES]
def fix(t, log):
    for rx, b in PH:
        def r(m):
            s = m.group(0); suf = m.group(1) or ''
            out = title_phrase(s[:len(s)-len(suf)], b) + ('s' if suf else '')
            log[(s, out)] += 1; return out
        t = rx.sub(r, t)
    def w(m):
        s = m.group(0); k = s.lower()
        if k in B:
            out = case(s, B[k]); log[(s, out)] += 1; return out
        return s
    return WORD.sub(w, t)
if __name__ == '__main__':
    root = sys.argv[1]; apply = '--apply' in sys.argv
    skip = ('.git', 'third_party', 'reference', 'assets/out', 'assets/', 'build')
    log = collections.Counter(); per = collections.Counter()
    for dp, dn, fn in os.walk(root):
        rel = os.path.relpath(dp, root)
        if any(rel == s.rstrip('/') or rel.startswith(s) for s in skip): continue
        for f in fn:
            if not f.endswith(('.cpp','.h','.inc','.py','.json','.txt','.md','.sh','.desktop','.csv','.cmake','.bat','.html','.glsl','.vert','.frag')) and f != 'CMakeLists.txt': continue
            p = os.path.join(dp, f)
            try: t = open(p, encoding='utf-8').read()
            except Exception as e: print('skip', p, e); continue
            if 'american-spelling: skip-file' in t or f == 'american_words.json': continue
            l2 = collections.Counter()
            lines = t.split('\n'); out = []
            for line in lines:
                l3 = collections.Counter(); nl = fix(line, l3)
                if nl != line and ('american-spelling: keep' in line or any(re.search(r'(?<![A-Za-z0-9_])' + re.escape(b.lower()) + r'(?![A-Za-z0-9_])', line.lower()) for (a, b) in l3)):  # an alias line: keeps both spellings
                    out.append(line); continue
                l2.update(l3); out.append(nl)
            n = '\n'.join(out)
            if n != t:
                per[os.path.relpath(p, root)] = sum(l2.values()); log.update(l2)
                if apply: open(p, 'w', encoding='utf-8').write(n)
    for k, c in log.most_common(): print(c, k)
    for p, c in sorted(per.items()): print(' ', p, c)
    print(len(per), 'files', sum(per.values()), 'changes')
