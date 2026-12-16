"""One shared, prebuilt asset pack for every cloud thread: reuse it instead of building it again.

Usage (from your clone's root, after building gh_remodel for this checkout; needs strace + zstd):
  python3 -I tools/sharedpack.py get --gh-remodel <build>/gh_remodel [--out assets/out]
Then test as usual: GH_ASSETS=assets/out <build>/gh_tests. Run get again after merging main or changing pack inputs;
it only rebuilds what changed (and says "already up to date" when nothing did).

What it does:
  base      tools/build_assets.py, always run here (~75 s): its two slow steps come from shared caches,
            the painted faces (facecache.tar.*, content-addressed by make_faces.py) and the UI styles (step-skins).
  vehicles  one stage per vehicle type (veh-official = remodel_all.sh, veh-bikes, veh-cars, veh-holiday, veh-rigs,
            veh-offroad, veh-tractors = ship_<type>.py), each run on its own copy of the base pack (several at once)
            and cached on its own, so a change to one type rebuilds only that type; then veh-accessories
            (gh_remodel accessories) on the merged pack. cars/index.json and kinds/index.json rows are merged.
A cached step was recorded under strace: its entry lists every repo file, folder listing and pack file it read (with
hashes) and the files it wrote. It is reused only when all of those still match this checkout (uncommitted edits
too), so a change anywhere the step looks rebuilds it, and a change anywhere else doesn't. gh_remodel's own C++ is
matched by a fingerprint of its compiled code that main() can reach (tools/sharedpack_code.py): an edit that changes
no machine code the tool can run (comments, UI-only fields in shared headers, UI/Manual/game code) never rebuilds
vehicles. What had to be built is published.

Store: STORE (project folder), v<VERSION>/<stage>/<key>.tar.zst.NNN pieces (the folder takes files up to 500 MB)
+ <key>.deps.json written last with the tar's sha256, so a half-written entry is never used; no locks needed, two
threads building the same entry write the same thing. Only KEEP entries per stage are kept (the project folder has a
total size limit of about 10 GB): publishing prunes the older ones.

Other commands: status [--gh-remodel X] (entries and whether they match here), prune [--keep N];
get --no-publish (use the cache, upload nothing), get --rebuild (ignore the cache), get --jobs N (vehicle types
built at once, default: the core count), get --nearest (see find_nearest).
"""
import argparse, hashlib, json, os, random, re, shutil, string, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STORE = os.environ.get('GH_SHARED_PACK', '/mnt/project-files/gearhead-rebuild-builds/shared-pack')
ZIPS = ['/mnt/project-files/gearhead.zip', '/mnt/project-files/gearhead-sounds-ai.zip']
VERSION = 4   # bump when the entry format or the stage commands change
CHUNK = 400 * 1000 * 1000
CAP = int(2.8e9)   # the whole shared-pack folder (faces cache ~0.9 + main's skins and vehicles ~1.4 GB)
KEEP = 1   # entries kept per stage: the project folder has a total size limit (about 10 GB), keep one copy
IGNORE = re.compile(r'(^|/)(__pycache__|\.git)(/|$)|\.pyc$')


def log(msg):
    print(f'[sharedpack {time.strftime("%H:%M:%S")}] {msg}', flush=True)


def sha_file(p, algo='sha1'):
    h = hashlib.new(algo)
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


# ---------------------------------------------------------------- dependency records
# A dep is (root, relpath, state): root 'repo' | 'pack' | 'abs'; state is 'f:<sha1>', 'd:<sha1 of sorted names>' or '-'.

def state_of(path, quick=False, kind='read'):
    """kind 'read': file content / folder listing; 'stat': only whether it exists and is a file or folder."""
    try:
        if kind == 'stat':
            return 'e:d' if os.path.isdir(path) else 'e:f' if os.path.exists(path) else '-'
        if os.path.isdir(path):
            names = sorted(n for n in os.listdir(path) if not IGNORE.search(n))
            return 'd:' + hashlib.sha1('\n'.join(names).encode()).hexdigest()
        if os.path.isfile(path):
            if quick:   # big inputs outside the repo (the game zips): size + mtime
                st = os.stat(path)
                return f's:{st.st_size}:{int(st.st_mtime)}'
            return 'f:' + sha_file(path)
    except OSError:
        pass
    return '-'


def root_path(root, rel, pack):
    return {'repo': os.path.join(ROOT, rel), 'pack': os.path.join(pack, rel), 'abs': rel, 'calc': rel}[root]


def deps_match(deps, pack, memo):
    for root, rel, st in deps:
        kind = 'stat' if st.startswith('e:') else 'read'   # '-' (missing) reads the same either way
        k = (root, rel, kind)
        if k not in memo:
            memo[k] = base_input_hash() if root == 'calc' else code_state() if root == 'code' else \
                state_of(root_path(root, rel, pack), quick=root == 'abs', kind=kind)
        if memo[k] != st:
            return f'{root}:{rel}'
    return None


# The base stage isn't traced (its slow steps are, one by one, see cached_step): it matches on every repo file
# outside these, plus the game zips. It is cheap to rebuild once faces and UI styles come from their caches.
BASE_SKIP = ['tools/sharedpack.py', 'tools/sharedpack_code.py', 'tools/land_main.py', 'src', 'tests', 'docs', 'shaders', 'third_party', 'cmake', 'tools/carmodels', 'tools/remodel', 'assets',
             'CMakeLists.txt', '*.md', '.gitignore']


def base_input_hash():
    spec = ['.'] + [f':(exclude){p}' for p in BASE_SKIP]
    git = lambda *a: subprocess.run(['git', '-C', ROOT, *a], capture_output=True, text=True, check=True).stdout
    h = hashlib.sha1(git('ls-files', '-s', '--', *spec).encode())
    dirty = git('ls-files', '-m', '-o', '--exclude-standard', '--', *spec).split('\n')
    for f in sorted(set(x for x in dirty if x and not IGNORE.search(x))):
        h.update(f'{f} {state_of(os.path.join(ROOT, f))}\n'.encode())
    for z in ZIPS:
        h.update(f'{z} {state_of(z, quick=True)}\n'.encode())
    return 'h:' + h.hexdigest()


def base_deps():
    return [['calc', 'base-inputs', base_input_hash()]]


CODE = {}   # gh_remodel's code fingerprint (tools/sharedpack_code.py), worked out once per run


def code_state():
    """'c:<sha1>' of the gh_remodel code the vehicle steps can reach; 'unknown' when no build dir was given."""
    if 'fp' not in CODE:
        build = CODE.get('build')
        if not build:
            return 'unknown'
        sys.path.insert(0, HERE)
        import sharedpack_code
        if not sharedpack_code.up_to_date(build):
            sys.exit(f'{build}/gh_remodel is older than its sources: run ninja -C {build} gh_remodel first')
        t0 = time.time()
        CODE['fp'], CODE['files'] = sharedpack_code.fingerprint(build)
        log(f'gh_remodel code fingerprint {CODE["fp"][2:14]} ({len(CODE["files"])} source files behind it, {time.time() - t0:.0f} s)')
    return CODE['fp']


def code_deps():
    return [['code', 'gh_remodel', code_state()]]


# ---------------------------------------------------------------- tracing
OPEN_RE = re.compile(r'^(\d+)\s+(\w+)\((?:AT_FDCWD|\d+<[^>]*>|-?\d+), "((?:[^"\\]|\\.)*)"|^(\d+)\s+(\w+)\("((?:[^"\\]|\\.)*)"')


def traced_run(cmds, pack, env, stdout=None, both=False):
    """Runs each command under strace; returns {absolute path: 'read' | 'stat'} for everything they looked at."""
    seen = {}   # path -> 'read' (opened) or 'stat' (only looked up)
    for cmd in cmds:
        with tempfile.NamedTemporaryFile(prefix='ghpack-trace-', delete=False) as t:
            tpath = t.name
        log('run ' + ' '.join(os.path.basename(c) if c.startswith('/') else c for c in cmd))
        so = open(stdout, 'a' if both else 'w') if stdout else None
        r = subprocess.run(['strace', '-f', '-qq', '-e', 'trace=%file', '-e', 'signal=none', '-s', '4096', '-o', tpath, *cmd],
                           cwd=ROOT, env=env, stdout=so, stderr=subprocess.STDOUT if both else None)
        if so:
            so.close()
        if r.returncode:
            os.unlink(tpath)
            if stdout:
                sys.stdout.write(open(stdout).read())
            sys.exit(f'FAILED ({r.returncode}): {" ".join(cmd)}')
        with open(tpath, errors='replace') as f:
            for line in f:
                m = OPEN_RE.match(line)
                if not m:
                    continue
                call = m.group(2) or m.group(5)
                p = m.group(3) if m.group(3) is not None else m.group(6)
                p = p.encode().decode('unicode_escape') if '\\' in p else p
                if not p:
                    continue
                p = os.path.normpath(p if os.path.isabs(p) else os.path.join(ROOT, p))
                if call in ('open', 'openat', 'openat2', 'creat'):
                    seen[p] = 'read'
                else:
                    seen.setdefault(p, 'stat')
        os.unlink(tpath)
    return seen


def classify(paths, pack, before):
    """Turns looked-at paths into deps: repo files/dirs/missing, pack files that existed before the stage, the zips."""
    deps = {}
    pack = os.path.normpath(pack)
    for p, kind in paths.items():
        if IGNORE.search(p):
            continue
        if p == pack or p.startswith(pack + '/'):
            rel = os.path.relpath(p, pack)
            if rel == 'MANIFEST.txt':  # src/assets.cpp only checks it lists files (checksums unused; any code change
                deps[('pack', rel)] = 'e:f'   # there is caught by the src list), so new pack files don't count
            elif rel in before:        # read an input file the earlier stage made (its hash from before this stage)
                deps[('pack', rel)] = 'f:' + before[rel][2]
            continue
        if p == ROOT or p.startswith(ROOT + '/'):
            rel = os.path.relpath(p, ROOT)
            if rel == 'assets' or rel.startswith('assets/') or rel == '.':
                continue
            deps[('repo', rel)] = kind
        elif p in ZIPS:
            deps[('abs', p)] = 'read'
    out = []
    for (root, rel), st in sorted(deps.items()):
        if st in ('read', 'stat'):
            path = root_path(root, rel, pack)
            if st == 'stat' and os.path.isfile(path):
                st = 'read'   # a file only stat'ed still counts by content: Python checks a .py by stat, then runs its .pyc
            st = state_of(path, quick=root == 'abs', kind=st)
        out.append([root, rel, st])
    return out


def snapshot(pack, hashes=False):
    snap = {}
    for r, ds, fs in os.walk(pack):
        for f in fs:
            p = os.path.join(r, f)
            st = os.stat(p)
            snap[os.path.relpath(p, pack)] = (st.st_size, st.st_mtime_ns, sha_file(p) if hashes else '')
    return snap


# ---------------------------------------------------------------- store
def entries(stage, version=None):
    """Entries of a stage, newest first: the branch store v<N>/ and main's own store main-v<N>/ (see publish)."""
    if version:
        return _entries_in(os.path.join(STORE, version, stage))
    return sorted(_entries_in(os.path.join(STORE, f'v{VERSION}', stage)) +
                  _entries_in(os.path.join(STORE, f'main-v{VERSION}', stage)), key=lambda e: -e.get('time', 0))


def is_main_checkout():
    """HEAD is on the shared main and nothing is changed or added: what this builds is main's own pack."""
    try:
        _git('fetch', '-q', SHARED_REPO, '+main:refs/sharedpack/main')
        if subprocess.run(['git', '-C', ROOT, 'merge-base', '--is-ancestor', 'HEAD', 'refs/sharedpack/main']).returncode:
            return False
        dirty = [l for l in _git('status', '--porcelain', '--untracked-files=normal').splitlines() if not IGNORE.search(l)]
        return not dirty
    except subprocess.CalledProcessError:
        return False


def _entries_in(d):
    if not os.path.isdir(d):
        return []
    out = []
    for n in os.listdir(d):
        if n.endswith('.deps.json'):
            try:
                e = json.load(open(os.path.join(d, n)))
                e['_tar'] = os.path.join(d, n[:-len('.deps.json')] + '.tar.zst')
                e['_deps'] = os.path.join(d, n)
                out.append(e)
            except (OSError, ValueError):
                pass
    return sorted(out, key=lambda e: -e.get('time', 0))


def find(stage, pack, memo, skip_pack=False):
    for e in entries(stage):
        deps = [d for d in e['deps'] + e.get('src', []) if not (skip_pack and d[0] == 'pack')]
        bad = deps_match(deps, pack, memo)
        if bad is None:
            return e
    return None


def fetch(e, dest_dir):
    """Copies an entry's tar to local disk, checks it, unpacks it into dest_dir. False if it's broken or gone."""
    tmp = tempfile.mkdtemp(prefix='ghpack-get-')
    try:
        local = os.path.join(tmp, 'e.tar.zst')
        t0 = time.time()
        with open(local, 'wb') as o:
            for i in range(e.get('parts', 1)):
                with open(f'{e["_tar"]}.{i:03d}', 'rb') as f:
                    shutil.copyfileobj(f, o, 1 << 22)
        size = os.path.getsize(local)
        if size != e['tar_size'] or sha_file(local, 'sha256') != e['tar_sha256']:
            log(f'entry {os.path.basename(e["_tar"])} is incomplete, skipped')
            return False
        log(f'copied {size / 1e6:.0f} MB in {time.time() - t0:.0f} s')
        os.makedirs(dest_dir, exist_ok=True)
        subprocess.run(['tar', '-I', 'zstd -d -T0', '-xf', local, '-C', dest_dir], check=True)
        return True
    except (OSError, subprocess.CalledProcessError) as ex:
        log(f'could not use {e["_tar"]}: {ex}')
        return False
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def publish(stage, pack, files, deps, extra_meta):
    """Uploads files (relative to pack) as a new entry. Never overwrites a finished entry's deps.json."""
    key = entry_key(stage, deps)
    # main's own builds go to main-v<N>/: only the newest stays there, and the size cap and older sharedpack
    # versions (which only prune v<N>/ folders) never remove it, so branch builds can't push main's entry out
    on_main = is_main_checkout()
    d = os.path.join(STORE, f'main-v{VERSION}' if on_main else f'v{VERSION}', stage)
    os.makedirs(d, exist_ok=True)
    if os.path.exists(os.path.join(d, key + '.deps.json')):
        log(f'{stage} entry {key} already published')
        return
    tmp = tempfile.mkdtemp(prefix='ghpack-pub-')
    try:
        lst = os.path.join(tmp, 'files')
        with open(lst, 'w') as f:
            f.write('\n'.join(sorted(files)) + '\n')
        local = os.path.join(tmp, 'e.tar.zst')
        subprocess.run(['tar', '-I', 'zstd -3 -T0', '-cf', local, '-C', pack, '--no-recursion', '-T', lst], check=True)
        meta = dict(extra_meta, stage=stage, key=key, time=time.time(), tar_size=os.path.getsize(local),
                    tar_sha256=sha_file(local, 'sha256'), deps=deps,
                    commit=subprocess.run(['git', '-C', ROOT, 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip())
        rnd = ''.join(random.choice(string.ascii_lowercase) for _ in range(8))
        t0 = time.time()
        size = meta['tar_size']
        meta['parts'] = (size + CHUNK - 1) // CHUNK
        written = []
        try:
            with open(local, 'rb') as src:   # the project folder takes files up to 500 MB: store pieces
                for i in range(meta['parts']):
                    part = os.path.join(d, f'.{key}.{rnd}.part')
                    written.append(part)
                    with open(part, 'wb') as o:
                        o.write(src.read(CHUNK))
                    final = os.path.join(d, f'{key}.tar.zst.{i:03d}')
                    os.replace(part, final)
                    written.append(final)
            dpart = os.path.join(d, f'.{key}.{rnd}.deps')
            written.append(dpart)
            with open(dpart, 'w') as f:
                json.dump(meta, f)
            os.replace(dpart, os.path.join(d, key + '.deps.json'))
        except OSError:
            for w in written:   # never leave pieces behind (the project folder is size-limited)
                try:
                    os.unlink(w)
                except OSError:
                    pass
            raise
        log(f'published {stage} entry {key} ({meta["tar_size"] / 1e6:.0f} MB, {time.time() - t0:.0f} s upload)'
            + (' as main\'s' if on_main else ''))
        if on_main:
            for e in _entries_in(d)[1:]:
                _drop(e)
                log(f'pruned older main {stage} {e["key"]}')
    except (OSError, subprocess.CalledProcessError) as ex:
        log(f'publish failed (the pack here is still fine): {ex}')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------------------------------------------------------- one slow step inside build_assets.py
def cached_step(name, cmd, out):
    """Called by build_assets.py for its slow steps when GH_STEP_CACHE=1 (set by `get`): reuses an earlier run of
    the same step whose repo files and pack files read still match, else runs it traced and publishes it.
    Returns the step's stdout."""
    stage = 'step-' + name
    before = snapshot(out, hashes=True)
    memo = {}
    for e in ([] if os.environ.get('GH_STEP_REBUILD') == '1' else entries(stage)):
        if deps_match(e['deps'], out, memo) is None:
            log(f'{name}: cached entry {e["key"]} matches')
            if fetch(e, out):
                for rel in e.get('removed', []):
                    try:
                        os.unlink(os.path.join(out, rel))
                    except OSError:
                        pass
                return e.get('stdout', '')
    with tempfile.NamedTemporaryFile(prefix='ghpack-out-', delete=False) as t:
        opath = t.name
    seen = traced_run([cmd], out, dict(os.environ), stdout=opath)
    stdout = open(opath).read()
    os.unlink(opath)
    deps = classify(seen, out, before)
    after = snapshot(out)
    changed = [f for f, v in after.items() if f not in before or before[f][:2] != v[:2]]
    removed = sorted(set(before) - set(after))
    if os.environ.get('GH_STEP_PUBLISH', '1') == '1':
        publish(stage, out, changed, deps, {'removed': removed, 'stdout': stdout})
        prune(stage, KEEP, own=entry_key(stage, deps))
    return stdout


# ---------------------------------------------------------------- faces cache
def faces_cache_get(local):
    """Fills the local painted-faces cache from the shared one; returns the names the shared one already has."""
    lst = os.path.join(STORE, 'facecache.list')
    os.makedirs(local, exist_ok=True)
    try:
        lines = open(lst).read().split()
        parts, shared = int(lines[0]), set(lines[1:])
    except (OSError, ValueError, IndexError):
        return set()
    if shared - set(os.listdir(local)):
        t0 = time.time()
        for i in range(parts):
            subprocess.run(['tar', '-xf', os.path.join(STORE, f'facecache.tar.{i:03d}'), '-C', local, '--skip-old-files'],
                           check=False)
        log(f'faces cache: {len(os.listdir(local))} people from the shared cache ({time.time() - t0:.0f} s)')
    return shared


def faces_cache_put(local, shared):
    """Shares the local faces cache when it has people the shared one lacks (entries are content-addressed).
    Stored as whole tars of under CHUNK bytes each (people are never split), listed in facecache.list."""
    now = sorted(os.listdir(local))
    if not set(now) - shared:
        return
    tmp = tempfile.mkdtemp(prefix='ghpack-fc-')
    try:
        groups, cur, size = [], [], 0
        for n in now:
            sz = sum(os.path.getsize(os.path.join(r, f)) for r, _, fs in os.walk(os.path.join(local, n)) for f in fs)
            if cur and size + sz > CHUNK:
                groups.append(cur)
                cur, size = [], 0
            cur.append(n)
            size += sz
        groups.append(cur)
        os.makedirs(STORE, exist_ok=True)
        rnd = ''.join(random.choice(string.ascii_lowercase) for _ in range(8))
        for i, g in enumerate(groups):
            t = os.path.join(tmp, 'fc.tar')
            subprocess.run(['tar', '-cf', t, '-C', local, *g], check=True)
            part = os.path.join(STORE, f'.facecache.{rnd}.part')
            shutil.copyfile(t, part)
            os.replace(part, os.path.join(STORE, f'facecache.tar.{i:03d}'))
        with open(part + 'l', 'w') as f:
            f.write(f'{len(groups)}\n' + '\n'.join(now) + '\n')
        os.replace(part + "l", os.path.join(STORE, "facecache.list"))
        log(f'faces cache: shared {len(now)} people ({len(set(now) - shared)} new)')
    except (OSError, subprocess.CalledProcessError) as ex:
        log(f'faces cache upload failed: {ex}')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------------------------------------------------------- stages
def base_cmds(out):
    return [[sys.executable, '-I', os.path.join(HERE, 'build_assets.py'), '--zip', ZIPS[0], '--sounds', ZIPS[1], '--out', out]]


SHIP = ('bikes', 'cars', 'holiday', 'rigs', 'offroad', 'tractors')
TYPES = ['official'] + list(SHIP)   # the per-type vehicle stages (veh-<type>), merged in this order
MERGED = {'cars/index.json': 1, 'kinds/index.json': None}   # list files every type adds rows to (json indent)


def type_cmd(t, out, rm):
    if t == 'official':
        return ['sh', os.path.join(HERE, 'remodel', 'remodel_all.sh'), out, rm]
    return [sys.executable, '-I', os.path.join(HERE, 'carmodels', f'ship_{t}.py'), out, rm]


def vehicle_cmds(out, rm):
    return [type_cmd(t, out, rm) for t in TYPES] + [[rm, 'accessories', out]]


def entry_key(stage, deps):
    return hashlib.sha1(json.dumps([VERSION, stage, deps], sort_keys=True).encode()).hexdigest()[:20]


def check_steps():
    """The vehicle steps here must be the ones build_assets.py runs with --gh-remodel (same scripts, same order)."""
    src = open(os.path.join(HERE, 'build_assets.py')).read()
    theirs = re.findall(r"(remodel_all\.sh|ship_\w+\.py|'accessories')", src[src.index("step('Enhanced look of the official cars')"):])
    mine = ['remodel_all.sh'] + [f'ship_{s}.py' for s in SHIP] + ["'accessories'"]
    seen = []
    for t in theirs:
        if t not in seen:
            seen.append(t)
    if seen != mine:
        sys.exit(f'tools/build_assets.py runs {seen} after the base, tools/sharedpack.py runs {mine}: '
                 'update SHIP / TYPES in tools/sharedpack.py (and bump VERSION)')


SHARED_REPO = os.environ.get('GH_SHARED_REPO', '/mnt/project-files/gearhead-rebuild')
# Pack files the vehicle steps read come from these repo paths (data/parts -> parts/, data/kinds -> kinds/, the
# official cars from the game zip via build_assets.py and its converters).
VEHICLE_PACK_SOURCES = ('data/parts', 'data/kinds', 'tools/build_assets.py', 'tools/convert_', 'reference/')


def _git(*args, check=True):
    return subprocess.run(['git', '-C', ROOT, *args], capture_output=True, text=True, check=check).stdout


def branch_changes():
    """Files this checkout changes compared with the shared main: (merge-base..HEAD) + uncommitted + untracked."""
    _git('fetch', '-q', SHARED_REPO, '+main:refs/sharedpack/main')
    mb = _git('merge-base', 'HEAD', 'refs/sharedpack/main').strip()
    files = set(_git('diff', '--name-only', mb, 'HEAD').split())
    files |= set(_git('diff', '--name-only', 'HEAD').split())
    files |= set(_git('ls-files', '-o', '--exclude-standard').split())
    return {f for f in files if not IGNORE.search(f)}


def find_nearest(stage, out, memo, mine):
    """The newest `stage` entry built from a commit of main that this checkout contains, when everything that differs
    from it comes from main and nothing from this branch. Returns (entry, stale inputs) or (None, why)."""
    touched = sorted(f for f in mine if f.startswith(VEHICLE_PACK_SOURCES))
    why = []
    for e in entries(stage, f'main-v{VERSION}'):   # only builds of a clean main checkout (see publish)
        c = e.get('commit', '')
        if not c or subprocess.run(['git', '-C', ROOT, 'merge-base', '--is-ancestor', c, 'refs/sharedpack/main']).returncode \
                or subprocess.run(['git', '-C', ROOT, 'merge-base', '--is-ancestor', c, 'HEAD']).returncode:
            continue   # built on a branch, or not in this checkout
        stale = [d for d in e['deps'] if deps_match([d], out, memo) is not None]
        ours = sorted({d[1] for d in stale if d[0] == 'repo' and d[1] in mine})
        if any(d[0] == 'code' for d in stale):   # the remodel code differs: fine only if this branch changed none of it
            ours += sorted(set(e.get('src_files', ['src'])) & mine or ([] if e.get('src_files') else ['src/ (old entry)']))
        if ours:
            why.append(f'{e["key"]}: this branch changes {", ".join(ours[:5])}')
            continue
        if any(d[0] == 'pack' for d in stale) and touched:
            why.append(f'{e["key"]}: this branch changes {", ".join(touched[:5])} (vehicle inputs in the pack)')
            continue
        return e, sorted({d[1] for d in stale if d[0] not in ('pack', 'code')}) + \
            (['gh_remodel code'] if any(d[0] == 'code' for d in stale) else []) + \
            [f'pack:{d[1]}' for d in stale if d[0] == 'pack'][:3]
    return None, '; '.join(why) or f'no {stage} entry built from main'


def write_stamp(path, data):
    tmp = f'{path}.{os.getpid()}.tmp'   # atomic: a run that dies never leaves a half-written stamp
    with open(tmp, 'w') as f:
        json.dump(data, f)
    os.replace(tmp, path)


def _row_key(r):
    return ['id', r['id']] if isinstance(r, dict) and 'id' in r else ['v', json.dumps(r, sort_keys=True)]


def rows_delta(base, after):
    """What one type did to a list file (cars/index.json ...): rows it added or changed, and keys it removed."""
    bmap = {json.dumps(_row_key(r)): r for r in base}
    akeys = {json.dumps(_row_key(r)) for r in after}
    return {'set': [r for r in after if bmap.get(json.dumps(_row_key(r))) != r],
            'gone': [_row_key(r) for r in base if json.dumps(_row_key(r)) not in akeys]}


def apply_delta(acc, delta, t, taken):
    """Applies a type's rows delta to the merged list; two types setting the same row is an error."""
    setk = [json.dumps(_row_key(r)) for r in delta['set']]
    clash = [k for k in setk if k in taken]
    if clash:
        sys.exit(f'veh-{taken[clash[0]]} and veh-{t} both add row {clash[0]}: keep their save ids apart')
    taken.update({k: t for k in setk})
    drop = set(setk) | {json.dumps(k) for k in delta['gone']}
    return [r for r in acc if json.dumps(_row_key(r)) not in drop] + delta['set']


def scratch_copy(out, dest, before):
    """A copy of the base pack to run one type in: big files hard-linked (read only by the steps), every json/txt
    file a real copy (steps rewrite those in place). Checked after the run (base_untouched)."""
    subprocess.run(['cp', '-al', out, dest], check=True)
    for rel in before:
        if rel.endswith(('.json', '.txt')) or rel.startswith(('kinds/', 'parts/')):
            p = os.path.join(dest, rel)
            tmp = p + '.sp-copy'
            shutil.copy2(p, tmp)
            os.replace(tmp, p)


def base_untouched(out, before):
    for rel, (size, mtime, _) in before.items():
        try:
            st = os.stat(os.path.join(out, rel))
        except OSError:
            return rel
        if st.st_size != size or st.st_mtime_ns != mtime:
            return rel
    return None


def build_type(t, out, rm, before, work):
    """Runs one vehicle type on its own copy of the base pack. Returns (deps, changed files, removed, scratch dir)."""
    scr = os.path.join(work, t)
    scratch_copy(out, scr, before)
    logf = os.path.join(work, t + '.log')
    t0 = time.time()
    seen = traced_run([type_cmd(t, scr, rm)], scr, dict(os.environ), stdout=logf, both=True)
    deps = classify(seen, scr, before) + code_deps()
    after = snapshot(scr)
    changed = [f for f, v in after.items() if f not in before or before[f][:2] != v[:2]]
    removed = sorted(set(before) - set(after))
    rows = {}
    for rel in MERGED:
        if rel in changed:
            base_rows = json.load(open(os.path.join(out, rel))) if rel in before else []
            rows[rel] = rows_delta(base_rows, json.load(open(os.path.join(scr, rel))))
    changed = [f for f in changed if f not in MERGED]
    removed = [f for f in removed if f not in MERGED]
    log(f'veh-{t}: built in {time.time() - t0:.0f} s ({len(changed)} files)')
    return deps, changed, removed, scr, rows


def vehicles(a, out, rm):
    """The vehicle stages. Returns (non-pack deps of every stage, whether any stage came from --nearest)."""
    code_state()   # once, before the types run in parallel
    before = snapshot(out, hashes=True)
    memo = {}
    mine = branch_changes() if a.nearest else set()
    got, todo, stale_any = {}, [], False
    for t in TYPES:   # match every type against the base pack first (nothing merged yet)
        stage = 'veh-' + t
        e = None
        if not a.rebuild:
            for c in entries(stage):
                if deps_match(c['deps'], out, memo) is None:
                    e = c
                    log(f'{stage}: cached entry {e["key"]} (built from {e["commit"][:8]}) matches')
                    break
            if not e and a.nearest:
                e, stale = find_nearest(stage, out, memo, mine)
                if e:
                    stale_any = True
                    log(f'{stage}: --nearest uses {e["key"]} (built from main {e["commit"][:8]}); stale only in what main '
                        f'changed since: {", ".join(stale[:6])}' + (' ...' if len(stale) > 6 else ''))
                else:
                    log(f'{stage}: --nearest found nothing usable ({stale})')
        if e:
            got[t] = e
        else:
            todo.append(t)

    work = tempfile.mkdtemp(prefix='ghpack-veh-', dir=os.path.dirname(out))
    try:
        results = {}
        for t, e in got.items():   # cached: unpack each into its own folder
            d = os.path.join(work, 'c-' + t)
            if fetch(e, d):
                results[t] = (e['deps'], [os.path.relpath(os.path.join(r, f), d) for r, _, fs in os.walk(d) for f in fs],
                              e.get('removed', []), d, e, e.get('rows', {}))
            else:
                todo.append(t)
        if todo:
            todo = [t for t in TYPES if t in todo]
            jobs = max(1, min(a.jobs or os.cpu_count() or 1, len(todo)))
            log(f'vehicles: building {", ".join(todo)} ({jobs} at once)')
            import concurrent.futures as cf
            t0 = time.time()
            with cf.ThreadPoolExecutor(jobs) as ex:
                futs = {ex.submit(build_type, t, out, rm, before, work): t for t in todo}
                failed = []
                for f in cf.as_completed(futs):
                    t = futs[f]
                    try:
                        deps, changed, removed, scr, rows = f.result()
                        results[t] = (deps, changed, removed, scr, None, rows)
                    except BaseException as ex_:
                        failed.append(t)
                        lf = os.path.join(work, t + '.log')
                        tail = open(lf, errors='replace').read()[-3000:] if os.path.exists(lf) else ''
                        log(f'veh-{t}: FAILED ({ex_})\n{tail}')
            if failed:
                sys.exit(f'vehicle types failed: {", ".join(failed)}')
            log(f'vehicles: built {len(todo)} type(s) in {time.time() - t0:.0f} s')
        bad = base_untouched(out, before)
        if bad:
            sys.exit(f'a vehicle step changed the base pack file {bad} in place: add it to scratch_copy and rerun get')

        # merge in TYPES order: plain files must not clash; list files (MERGED) take each type's rows
        lists = {rel: json.load(open(os.path.join(out, rel))) for rel in MERGED if rel in before}
        taken, owner = {}, {}
        for t in TYPES:
            deps, changed, removed, d, e, rows = results[t]
            for rel, delta in rows.items():
                lists[rel] = apply_delta(lists.get(rel, []), delta, t, taken.setdefault(rel, {}))
            for rel in sorted(changed):
                src = os.path.join(d, rel)
                if rel in owner:
                    sys.exit(f'veh-{owner[rel]} and veh-{t} both write {rel}: run them as one stage')
                owner[rel] = t
                dst = os.path.join(out, rel)
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                if os.path.lexists(dst):
                    os.unlink(dst)   # never write through a hard link into another copy
                os.replace(src, dst)
            for rel in removed:
                _unlink(os.path.join(out, rel))
        for rel, rows in lists.items():
            if rows != (json.load(open(os.path.join(out, rel))) if os.path.exists(os.path.join(out, rel)) else None):
                with open(os.path.join(out, rel), 'w') as f:
                    json.dump(rows, f, indent=MERGED[rel])

        # publish what was built (from its scratch copy)
        if not a.no_publish:
            for t in todo:
                deps, changed, removed, d, _, rows = results[t]
                publish('veh-' + t, out, changed, deps, {'removed': removed, 'rows': rows, 'src_files': CODE.get('files', [])})
                prune('veh-' + t, a.keep, own=entry_key('veh-' + t, deps))
    finally:
        shutil.rmtree(work, ignore_errors=True)

    # accessories: on the merged pack (reads every vehicle)
    rdeps = [d for t in TYPES for d in results[t][0] if d[0] != 'pack']
    stage = 'veh-accessories'
    before2 = snapshot(out, hashes=True)
    memo = {}
    e = None if a.rebuild else next((c for c in entries(stage) if deps_match(c['deps'], out, memo) is None), None)
    if e and fetch(e, out):
        log(f'{stage}: cached entry {e["key"]} matches')
        for rel in e.get('removed', []):
            _unlink(os.path.join(out, rel))
        deps = e['deps']
    else:
        t0 = time.time()
        deps = classify(traced_run([[rm, 'accessories', out]], out, dict(os.environ)), out, before2) + code_deps()
        log(f'{stage}: built in {time.time() - t0:.0f} s')
        after = snapshot(out)
        changed = [f for f, v in after.items() if f not in before2 or before2[f][:2] != v[:2]]
        if not a.no_publish:
            publish(stage, out, changed, deps, {'removed': sorted(set(before2) - set(after)), 'src_files': CODE.get('files', [])})
            prune(stage, a.keep, own=entry_key(stage, deps))
    return rdeps + [d for d in deps if d[0] != 'pack'], stale_any


def cmd_get(a):
    check_steps()
    out = os.path.abspath(a.out)
    rm = os.path.abspath(a.gh_remodel)
    if not os.access(rm, os.X_OK):
        sys.exit(f'no gh_remodel at {rm} (build it: ninja -C <build> gh_remodel)')
    if not shutil.which('strace') or not shutil.which('zstd'):
        sys.exit('needs strace and zstd: apt-get install -y strace zstd')
    CODE['build'] = os.path.dirname(rm)
    t_start = time.time()
    stamp_path = out.rstrip('/') + '.sharedpack.json'
    binputs = base_input_hash()

    # Made by an earlier get from the same inputs? (base inputs, every repo file the vehicles read, the remodel code)
    try:
        stamp = json.load(open(stamp_path))
    except (OSError, ValueError):   # missing or unreadable (a run that died): treat as no stamp
        stamp = {}
    if os.path.exists(stamp_path):
        os.unlink(stamp_path)
    if not a.rebuild and not stamp.get('nearest') and stamp.get('version') == VERSION and stamp.get('base') == binputs \
            and os.path.isfile(os.path.join(out, 'MANIFEST.txt')) \
            and deps_match(stamp.get('vehicle_repo_deps', [['repo', '.', 'never']]), out, {}) is None:
        write_stamp(stamp_path, stamp)
        log(f'asset pack in {out} is already up to date')
        return

    # ---- base: always built here (about 75 s): its slow steps come from caches (faces, UI styles)
    fc = os.path.join(tempfile.gettempdir(), 'ghpack-facecache')
    shared_faces = faces_cache_get(fc)
    env = dict(os.environ, GH_FACES_CACHE=fc, GH_STEP_CACHE='1', GH_STEP_PUBLISH='0' if a.no_publish else '1')
    if a.rebuild:
        env['GH_STEP_REBUILD'] = '1'
    t0 = time.time()
    r = subprocess.run(base_cmds(out)[0], cwd=ROOT, env=env)
    if r.returncode:
        sys.exit('FAILED: tools/build_assets.py')
    log(f'base: built in {time.time() - t0:.0f} s')
    if not a.no_publish:
        faces_cache_put(fc, shared_faces)

    # ---- vehicles: one stage per type, each reused when every repo file, base file and code it uses still matches
    vdeps, stale = vehicles(a, out, rm)
    write_stamp(stamp_path, {'version': VERSION, 'base': binputs, 'time': time.time(), 'nearest': stale,
                             'vehicle_repo_deps': vdeps})
    log(f'asset pack ready in {out} ({time.time() - t_start:.0f} s)')


STAGES = ['step-skins'] + ['veh-' + t for t in TYPES] + ['veh-accessories']


def cmd_status(a):
    out = os.path.abspath(a.out)
    if a.gh_remodel:
        CODE['build'] = os.path.dirname(os.path.abspath(a.gh_remodel))
    memo = {}
    for stage in STAGES:
        for e in entries(stage):
            bad = deps_match(e['deps'], out, memo) if os.path.isdir(out) else 'no pack here'
            print(f'{stage:15} {e["key"]}  {time.strftime("%m-%d %H:%M", time.gmtime(e["time"]))} UTC  '
                  f'{e["tar_size"] / 1e6:6.0f} MB  from {e["commit"][:8]}  ' + ('MATCHES' if bad is None else f'differs: {bad}'))


def _unlink(p):
    try:
        os.unlink(p)
        return True
    except OSError:
        return False


def _drop(e):
    for p in [e['_deps']] + [f'{e["_tar"]}.{i:03d}' for i in range(e.get('parts', 1))]:
        _unlink(p)


def main_version():
    """VERSION of tools/sharedpack.py on the shared main (a branch may run a newer one before it merges)."""
    r = subprocess.run(['git', '-C', SHARED_REPO, 'show', 'main:tools/sharedpack.py'], capture_output=True, text=True)
    m = re.search(r'^VERSION = (\d+)', r.stdout, re.M)
    return int(m.group(1)) if m else VERSION


def main_entry(stage, version=None):
    """The newest entry built from a commit that is on the shared main (what --nearest and most threads use)."""
    for e in entries(stage, version):
        c = e.get('commit', '')
        if c and subprocess.run(['git', '-C', SHARED_REPO, 'merge-base', '--is-ancestor', c, 'main'],
                                capture_output=True).returncode == 0:
            return e
    return None


def prune(stage, keep, cap=CAP, own=None):
    """Keeps the store small, whatever other threads did:
    - this version's stage keeps its newest `keep` entries, plus the newest one built from main (main_entry);
    - every entry of a VERSION older than both this code's and main's goes (a branch with a newer VERSION
      doesn't wipe main's entries before it merges);
    - main-v<N>/ is never pruned for size; branch copies of its entries go;
    - leftover pieces with no deps.json and .part files older than 30 min go (an upload that died);
    - then the oldest entries of any version go until the whole store is under `cap` bytes."""
    mv = main_version()
    protect = main_entry(stage)
    for e in entries(stage, f'v{VERSION}')[keep:]:   # branch builds only: main-v<N>/ keeps its own newest (publish)
        if protect and e['key'] == protect['key']:
            continue
        _drop(e)
        log(f'pruned {stage} {e["key"]}')
    if not os.path.isdir(STORE):
        return
    now = time.time()
    for n in os.listdir(STORE):   # a faces cache upload that died
        if n.startswith('.') and now - os.path.getmtime(os.path.join(STORE, n)) > 1800 and _unlink(os.path.join(STORE, n)):
            log(f'pruned leftover {n}')
    for v in os.listdir(STORE):
        m = re.fullmatch(r'(?:main-)?v(\d+)', v)
        if not m:
            continue
        for st in os.listdir(os.path.join(STORE, v)):
            d = os.path.join(STORE, v, st)
            if not os.path.isdir(d):
                continue
            names = os.listdir(d)
            keys = {n[:-len('.deps.json')] for n in names if n.endswith('.deps.json')}
            for n in names:
                p = os.path.join(d, n)
                old = now - os.path.getmtime(p) > 1800
                if int(m.group(1)) < min(VERSION, mv) and not n.startswith('.'):   # main moved past it
                    if _unlink(p):
                        log(f'pruned old-version file {v}/{st}/{n}')
                elif old and (n.startswith('.') or n.split('.')[0] not in keys):
                    if _unlink(p):
                        log(f'pruned leftover {v}/{st}/{n}')
    allents = []
    for v in os.listdir(STORE):
        if re.fullmatch(r'v\d+', v):
            for st in os.listdir(os.path.join(STORE, v)):
                allents += entries(st, v)
    total = sum(os.path.getsize(os.path.join(r, f)) for r, _, fs in os.walk(STORE) for f in fs)
    # main-v<N>/ is never in allents (it is not a v<N> folder). A branch entry that main-v<N>/ already holds
    # (same key) goes first; then the oldest branch entries, sparing only the one this run just published.
    main_keys = {e['key'] for v in os.listdir(STORE) if v.startswith('main-v') for st in os.listdir(os.path.join(STORE, v))
                 for e in entries(st, v)}
    for e in [e for e in allents if e['key'] in main_keys]:
        _drop(e)
        total -= e.get('tar_size', 0)
        log(f'pruned {e["stage"]} {e["key"]} (main-v{VERSION} has it)')
    allents = [e for e in allents if e['key'] not in main_keys]
    keep_keys = {own} if own else set()
    for e in sorted(allents, key=lambda e: e.get('time', 0)):
        if total <= cap:
            break
        if e['key'] in keep_keys:
            continue
        _drop(e)
        total -= e.get('tar_size', 0)
        log(f'pruned {e["stage"]} {e["key"]} (store over {cap / 1e9:.1f} GB)')
    log(f'shared-pack store: {total / 1e9:.2f} GB')


def cmd_prune(a):
    for stage in STAGES:
        prune(stage, a.keep)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    g = sub.add_parser('get')
    g.add_argument('--gh-remodel', required=True)
    g.add_argument('--out', default=os.path.join(ROOT, 'assets', 'out'))
    g.add_argument('--no-publish', action='store_true')
    g.add_argument('--rebuild', action='store_true')
    g.add_argument('--nearest', action='store_true',
                   help="per vehicle type: if nothing matches exactly, reuse the newest one built from main when this "
                        "branch changes none of its inputs (stale only in main's newer changes to that type)")
    g.add_argument('--keep', type=int, default=KEEP)
    g.add_argument('--jobs', type=int, default=0, help='vehicle types built at once (default: the core count)')
    s = sub.add_parser('status')
    s.add_argument('--out', default=os.path.join(ROOT, 'assets', 'out'))
    s.add_argument('--gh-remodel', help='to check the remodel code fingerprint too')
    p = sub.add_parser('prune')
    p.add_argument('--keep', type=int, default=KEEP)
    a = ap.parse_args()
    {'get': cmd_get, 'status': cmd_status, 'prune': cmd_prune}[a.cmd](a)


if __name__ == '__main__':
    main()
