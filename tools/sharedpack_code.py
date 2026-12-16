"""Fingerprint of the gh_remodel code the vehicle steps can reach, from its compiled object files.

tools/sharedpack.py matches cached vehicle entries on this instead of a hand-kept list of source files, so an edit
that doesn't change any machine code the remodel tool can run (a comment, a UI-only struct field in a shared header,
a new UI function, a Manual page) never forces a vehicles rebuild, and an edit that does is always caught.

How: every object file linked into gh_remodel is read (ELF symbols + relocations). Starting at main(), it follows
every reference (calls, data, vtables, jump tables, strings, float constants) to the functions and data that can be
reached; a file's static initializer counts once any global it sets up is reached. The fingerprint is a hash of
those pieces' bytes and of what each reference points to (by symbol name, never by address), so code that moves
because something unrelated grew or shrank doesn't count. Paths of the checkout are masked (clones live in
different folders). Debug info is ignored. Anything it can't pin down to one piece falls back to the whole section
(safe: may rebuild more, never less).

Also returns the source files behind the reached code (the .cpp files and the headers they include, from ninja's
deps): sharedpack's --nearest uses them to tell a branch's own changes from main's.

Usage: python3 -I tools/sharedpack_code.py <build dir> [--why]   (prints the fingerprint; --why lists reached files)
Needs pyelftools (pip install pyelftools).
"""
import hashlib, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FORMAT = 1   # bump when the hashing changes (it changes every fingerprint)


def objects_of(build, target='gh_remodel'):
    """Object files linked into target, in link order (ninja -t query lists the link step's inputs)."""
    r = subprocess.run(['ninja', '-C', build, '-t', 'query', target], capture_output=True, text=True, check=True)
    objs, inputs = [], False
    for line in r.stdout.splitlines():
        s = line.strip()
        if s == 'input: CXX_EXECUTABLE_LINKER__gh_remodel_RelWithDebInfo' or s.startswith('input: CXX_EXECUTABLE_LINKER'):
            inputs = True
            continue
        if s.startswith('outputs:') or s.startswith('input:') and inputs:
            inputs = False
        if inputs and s.endswith('.o') and not s.startswith('||'):
            objs.append(s)
    if not objs:
        sys.exit(f'sharedpack_code: no object files for {target} in {build}')
    return objs


def source_dir(build):
    """The checkout this build dir compiles (it may be another clone than this one)."""
    try:
        for line in open(os.path.join(build, 'CMakeCache.txt')):
            if line.startswith('CMAKE_HOME_DIRECTORY:'):
                return os.path.normpath(line.split('=', 1)[1].strip())
    except OSError:
        pass
    return ROOT


def up_to_date(build, target='gh_remodel'):
    r = subprocess.run(['ninja', '-C', build, '-n', target], capture_output=True, text=True)
    # CMake's glob check ("Re-checking globbed directories") always shows up; only compiling or linking counts
    return r.returncode == 0 and not any(w in r.stdout for w in ('Building ', 'Linking ', 'Generating '))


PCREL = {2, 4, 9, 41, 42, 19, 22, 23, 24, 26}   # x86-64 PC32 PLT32 GOTPCREL GOTPCRELX REX_GOTPCRELX TLS*: target ~ A+4


def _elf():
    try:
        from elftools.elf.elffile import ELFFile
    except ImportError:   # first run in a fresh container
        subprocess.run([sys.executable, '-m', 'pip', 'install', '-q', 'pyelftools'], check=True)
        from elftools.elf.elffile import ELFFile
    return ELFFile


class Obj:
    def __init__(self, path, rel, masks):
        ELFFile = _elf()
        self.rel = rel
        f = open(path, 'rb')
        elf = ELFFile(f)
        self.secs = []
        for s in elf.iter_sections():
            self.secs.append(s)
        self.sec_names = [s.name for s in self.secs]
        self.symtab = elf.get_section_by_name('.symtab')
        self.syms = list(self.symtab.iter_symbols())
        self.masks = masks
        self._data = {}
        # sized symbols per section, for "which piece covers this offset"
        self.by_sec = {}
        for i, s in enumerate(self.syms):
            sh = s['st_shndx']
            if isinstance(sh, int) and s['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT', 'STT_TLS') and s['st_size'] > 0:
                self.by_sec.setdefault(sh, []).append((s['st_value'], s['st_value'] + s['st_size'], i))
        for v in self.by_sec.values():
            v.sort()
        # relocations per target section: sorted (offset, type, symidx, addend)
        self.relocs = {}
        for s in self.secs:
            if s['sh_type'] in ('SHT_RELA', 'SHT_REL') and not s.name.startswith(('.rela.debug', '.rel.debug', '.rela.eh_frame')):
                tgt = s['sh_info']
                lst = [(r['r_offset'], r['r_info_type'], r['r_info_sym'], r['r_addend'] if s['sh_type'] == 'SHT_RELA' else 0)
                       for r in s.iter_relocations()]
                lst.sort()
                self.relocs[tgt] = lst
        self.f = f

    def data(self, shndx):
        if shndx not in self._data:
            s = self.secs[shndx]
            d = b'' if s['sh_type'] == 'SHT_NOBITS' else s.data()
            for m in self.masks:
                d = d.replace(m, b'<ROOT>'.ljust(len(m), b'_')) if m in d else d
            self._data[shndx] = d
        return self._data[shndx]

    def covering(self, shndx, off):
        import bisect
        lst = self.by_sec.get(shndx, [])
        i = bisect.bisect_right(lst, (off, float('inf'), 0)) - 1
        while i >= 0 and lst[i][0] <= off:
            if off < lst[i][1]:
                return lst[i][2]
            i -= 1
        return None

    def relocs_in(self, shndx, lo, hi):
        import bisect
        lst = self.relocs.get(shndx, [])
        i = bisect.bisect_left(lst, (lo,))
        out = []
        while i < len(lst) and lst[i][0] < hi:
            out.append(lst[i])
            i += 1
        return out


def fingerprint(build, why=False):
    """Returns (fingerprint 'c:<sha1>', sorted repo-relative source files behind the reached code)."""
    build = os.path.abspath(build)
    objs = objects_of(build)
    src = source_dir(build)
    masks = sorted({os.path.realpath(ROOT).encode(), ROOT.encode(), build.encode(), src.encode()}, key=len, reverse=True)
    O = [Obj(os.path.join(build, p), p, masks) for p in objs]

    # global definitions: first in link order wins (what the linker does for COMDAT / weak)
    glob = {}
    for oi, o in enumerate(O):
        for si, s in enumerate(o.syms):
            if s['st_info']['bind'] in ('STB_GLOBAL', 'STB_WEAK') and s['st_shndx'] not in ('SHN_UNDEF',) and s.name:
                if s['st_info']['bind'] == 'STB_GLOBAL' or s.name not in glob:
                    if s.name not in glob or glob[s.name][2] == 'STB_WEAK' and s['st_info']['bind'] == 'STB_GLOBAL':
                        glob[s.name] = (oi, si, s['st_info']['bind'])

    # local names need a stable key: name + its rank among same-named locals of that object (by section, offset)
    local_key = {}
    for oi, o in enumerate(O):
        seen = {}
        order = sorted((i for i, s in enumerate(o.syms) if s['st_info']['bind'] == 'STB_LOCAL' and s.name
                        and s['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT', 'STT_TLS')),
                       key=lambda i: (o.sec_names[o.syms[i]['st_shndx']] if isinstance(o.syms[i]['st_shndx'], int) else '', o.syms[i]['st_value']))
        for i in order:
            n = o.syms[i].name
            k = seen.get(n, 0)
            seen[n] = k + 1
            local_key[(oi, i)] = f'{o.rel}:{n}#{k}'

    def sym_node(oi, si):
        """A symbol reference -> ('sym', oi, si) of its definition, ('ext', name) or a section piece."""
        s = O[oi].syms[si]
        if s['st_info']['bind'] in ('STB_GLOBAL', 'STB_WEAK') and s.name:
            if s.name in glob:
                d = glob[s.name]
                return ('sym', d[0], d[1])
            return ('ext', s.name)
        return ('sym', oi, si)

    def ref_target(oi, typ, si, addend):
        """What a relocation points at: list of nodes (more than one when it can't be pinned down)."""
        o = O[oi]
        s = o.syms[si]
        t = s['st_info']['type']
        if t in ('STT_FUNC', 'STT_OBJECT', 'STT_TLS', 'STT_NOTYPE') and (s.name or t != 'STT_NOTYPE'):
            if s['st_shndx'] == 'SHN_UNDEF' or s['st_info']['bind'] != 'STB_LOCAL' or s['st_size'] > 0:
                return [sym_node(oi, si)]
        sh = s['st_shndx']
        if not isinstance(sh, int):
            return [('ext', s.name or f'?{sh}')]
        base = s['st_value']
        cands = [base + addend + 4, base + addend] if typ in PCREL else [base + addend]
        sec = o.secs[sh]
        flags = sec['sh_flags']
        out = []
        for off in cands:
            c = o.covering(sh, off)
            if c is not None:
                out.append(('sym', oi, c))
            elif flags & 0x10 and flags & 0x20:   # SHF_MERGE|SHF_STRINGS: the literal starting there
                d = o.data(sh)
                if 0 <= off <= len(d) and (off == 0 or d[off - 1:off] == b'\0'):
                    out.append(('str', oi, sh, off))
            elif flags & 0x10 and sec['sh_entsize']:   # merged constants (.rodata.cst8 ...)
                e = sec['sh_entsize']
                if 0 <= off < sec['sh_size']:
                    out.append(('cst', oi, sh, off - off % e, e))
            if out:
                break
        return out or [('sec', oi, sh)]

    def key_of(n):
        if n[0] == 'ext':
            return 'ext:' + n[1]
        if n[0] == 'sym':
            s = O[n[1]].syms[n[2]]
            return ('g:' + s.name) if s['st_info']['bind'] != 'STB_LOCAL' else 'l:' + local_key.get((n[1], n[2]), f'{O[n[1]].rel}:?{n[2]}')
        if n[0] == 'sec':
            return f'sec:{O[n[1]].rel}:{O[n[1]].sec_names[n[2]]}'
        return f'{n[0]}:' + hashlib.sha1(repr(content(n)[0]).encode()).hexdigest()   # strings/constants: by value

    def content(n):
        """(bytes, [(offset, type, addend, [target nodes])]) of a node."""
        if n[0] == 'ext':
            return b'', []
        o = O[n[1]]
        if n[0] == 'str':
            d = o.data(n[2])
            end = d.find(b'\0', n[3])
            return d[n[3]:end if end >= 0 else len(d)], []
        if n[0] == 'cst':
            return o.data(n[2])[n[3]:n[3] + n[4]], []
        if n[0] == 'sec':
            sh, lo, hi = n[2], 0, o.secs[n[2]]['sh_size']
        else:
            s = o.syms[n[2]]
            sh, lo, hi = s['st_shndx'], s['st_value'], s['st_value'] + s['st_size']
            if not isinstance(sh, int):
                return b'', []
        d = o.data(sh)
        body = d[lo:hi] if d else f'nobits {hi - lo}'.encode()
        refs = [(off - lo, typ, add, ref_target(n[1], typ, si, add)) for off, typ, si, add in o.relocs_in(sh, lo, hi)]
        return body, refs

    # init functions per object (.init_array entries) and the globals they set up
    inits = []
    for oi, o in enumerate(O):
        for sh, name in enumerate(o.sec_names):
            if name.startswith('.init_array') or name.startswith('.ctors'):
                for off, typ, si, add in o.relocs_in(sh, 0, 1 << 40):
                    for t in ref_target(oi, typ, si, add):
                        inits.append((oi, t))

    def local_closure_data(oi, start):
        """Data pieces an init function writes: objects referenced by it or by local functions it calls (same file)."""
        seen, stack, data = set(), [start], set()
        while stack:
            n = stack.pop()
            if n in seen or n[0] != 'sym':
                continue
            seen.add(n)
            s = O[n[1]].syms[n[2]]
            if s['st_info']['type'] == 'STT_OBJECT':
                data.add(n)
                continue
            if n[1] != oi:
                continue
            for _, _, _, ts in content(n)[1]:
                stack.extend(ts)
        return data

    init_data = [(oi, t, local_closure_data(oi, t)) for oi, t in inits]

    reached = {}
    stack = []

    def add(n):
        if n not in reached:
            reached[n] = None
            stack.append(n)

    if 'main' not in glob:
        sys.exit('sharedpack_code: no main() in gh_remodel objects')
    add(('sym', glob['main'][0], glob['main'][1]))
    pending = list(init_data)
    while True:
        while stack:
            n = stack.pop()
            for _, _, _, ts in content(n)[1]:
                for t in ts:
                    add(t)
        more = [x for x in pending if x[2] & reached.keys()]
        if not more:
            break
        pending = [x for x in pending if not (x[2] & reached.keys())]
        for _, t, _ in more:
            add(t)

    h = hashlib.sha1(f'format {FORMAT}\n'.encode())
    h.update(subprocess.run(['c++', '--version'], capture_output=True, text=True).stdout.split('\n')[0].encode())
    lines = []
    for n in reached:
        if n[0] == 'ext':
            lines.append((key_of(n), ''))
            continue
        body, refs = content(n)
        rh = hashlib.sha1(body)
        for off, typ, add_, ts in refs:
            rh.update(f'|{off},{typ},{add_},{",".join(sorted(key_of(t) for t in ts))}'.encode())
        lines.append((key_of(n), rh.hexdigest()))
    for k, v in sorted(set(lines)):
        h.update(f'{k} {v}\n'.encode())

    # source files behind it: the reached objects' .cpp files and every header they include (ninja deps)
    used = sorted({n[1] for n in reached if n[0] != 'ext'})
    files = set()
    for oi in used:
        r = subprocess.run(['ninja', '-C', build, '-t', 'deps', objs[oi]], capture_output=True, text=True)
        for x in r.stdout.split():
            x = os.path.normpath(os.path.join(build, x))
            if x.startswith(src + '/'):
                files.add(os.path.relpath(x, src))
    if why:
        for oi in used:
            print(f'  {objs[oi]}: {sum(1 for n in reached if n[0] == "sym" and n[1] == oi)} pieces', file=sys.stderr)
    return 'c:' + h.hexdigest(), sorted(files)


if __name__ == '__main__':
    import time
    t = time.time()
    fp, files = fingerprint(sys.argv[1], why='--why' in sys.argv)
    print(fp)
    print(f'{len(files)} source files behind it, {time.time() - t:.1f} s', file=sys.stderr)
