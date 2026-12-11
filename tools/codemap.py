"""Map the original game's functions to its source files.

Usage: python3 -I codemap.py <ghg_unpacked.exe> <ghg_decompiled.c> <out.json>

The original was built with MSVC, which places each .cpp file's functions together, in order. Functions
that mention a source file name (its assert/debug messages do) are anchors; a run of unknown functions
between two anchors of the same file belongs to that file too.
"""
import json, re, struct, sys, collections


def pe_reader(path):
    exe = open(path, 'rb').read()
    pe = struct.unpack_from('<I', exe, 0x3c)[0]
    nsec = struct.unpack_from('<H', exe, pe + 6)[0]
    opt = struct.unpack_from('<H', exe, pe + 20)[0]
    base = struct.unpack_from('<I', exe, pe + 24 + 28)[0]
    secs = []
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        vs, va, rs, ra = struct.unpack_from('<IIII', exe, o + 8)
        secs.append((va, max(vs, rs), ra))

    def cstr(addr):
        rva = addr - base
        for va, size, ra in secs:
            if va <= rva < va + size:
                off = ra + rva - va
                end = exe.find(b'\0', off)
                return exe[off:end].decode('latin1') if end > off else ''
        return ''
    return cstr


def main(exe_path, c_path, out_path):
    cstr = pe_reader(exe_path)
    src = open(c_path, encoding='latin1').read()
    heads = list(re.finditer(r'// ==== (\S+) @ ([0-9a-f]{8}) ====', src))
    funcs = []
    for i, m in enumerate(heads):
        body = src[m.end():heads[i + 1].start() if i + 1 < len(heads) else len(src)]
        files = set()
        for s in re.findall(r's_E__Projects_GearheadGarage_Src_\w*?_([0-9a-f]{8})\b', body):
            path = cstr(int(s, 16))
            if 'Src\\' in path:
                files.add(path.split('Src\\', 1)[1].replace('\\', '/'))
        calls = sorted(set(re.findall(r'\b(?:thunk_)?FUN_([0-9a-f]{8})\b', body)))
        funcs.append({'name': m.group(1), 'addr': m.group(2), 'thunk': m.group(1).startswith('thunk_'),
                      'files': sorted(files), 'calls': calls})
    real = sorted((f for f in funcs if not f['thunk']), key=lambda f: f['addr'])
    # Anchors: exactly one file named.
    for f in real:
        f['file'] = f['files'][0] if len(f['files']) == 1 else None
        f['how'] = 'named' if f['file'] else None
    # Fill gaps between two anchors of the same file.
    last = None
    for i, f in enumerate(real):
        if f['file']:
            if last is not None and real[last]['file'] == f['file']:
                for g in real[last + 1:i]:
                    if not g['file']:
                        g['file'], g['how'] = f['file'], 'between'
            last = i
    # Everything else: the stretch between the nearest named functions before and after it.
    prev = None
    for i, f in enumerate(real):
        if f['file']:
            prev = f['file']
            continue
        nxt = next((g['file'] for g in real[i + 1:] if g['file']), None)
        f['near'] = f'{prev or "start"} .. {nxt or "end"}'
    segs = collections.Counter(f['near'] for f in real if not f['file'])
    counts = collections.Counter(f['file'] for f in real if f['file'])
    json.dump({'functions': [{k: f.get(k) for k in ('name', 'addr', 'file', 'how', 'near', 'calls')} for f in real],
               'files': dict(sorted(counts.items())), 'stretches': dict(segs.most_common())},
              open(out_path, 'w'), indent=0)
    known = sum(1 for f in real if f['file'])
    print(f'{len(real)} functions, {known} placed in {len(counts)} source files')
    for k, v in sorted(counts.items()):
        lo = min(f['addr'] for f in real if f['file'] == k)
        hi = max(f['addr'] for f in real if f['file'] == k)
        print(f'  {v:4d}  {lo}-{hi}  {k}')
    print('unplaced stretches (between named files):')
    for k, v in segs.most_common():
        print(f'  {v:4d}  {k}')


if __name__ == '__main__':
    main(*sys.argv[1:4])
