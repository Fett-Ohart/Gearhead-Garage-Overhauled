"""One shared, prebuilt asset pack for every cloud thread: reuse it instead of building it again.

Usage (from your clone's root, after building gh_remodel for this checkout; needs strace + zstd):
  python3 -I tools/sharedpack.py get --gh-remodel <build>/gh_remodel [--out assets/out]
Then test as usual: GH_ASSETS=assets/out <build>/gh_tests. Run get again after merging main or changing pack inputs;
it only rebuilds what changed (and says "already up to date" when nothing did).

What it does:
  base      tools/build_assets.py, always run here (~75 s): its two slow steps come from shared caches,
            the painted faces (facecache.tar.*, content-addressed by make_faces.py) and the UI styles (step-skins).
  vehicles  remodel_all.sh, ship_bikes/cars/holiday/rigs/offroad/tractors.py, gh_remodel accessories (~17 min to build), reused from
            the shared cache when it matches.
A cached step was recorded under strace: its entry lists every repo file, folder listing and pack file it read (with
hashes) and the files it wrote. It is reused only when all of those still match this checkout (uncommitted edits
too), so a change anywhere the step looks rebuilds it, and a change anywhere else doesn't. gh_remodel's own C++ is
matched by tools/sharedpack_remodel_src.txt (the src files the vehicle steps run, from a coverage build; remake it
with `coverage-list --base <pack>` if MAKE CAR starts using other code). What had to be built is published.

Store: STORE (project folder), v<VERSION>/<stage>/<key>.tar.zst.NNN pieces (the folder takes files up to 500 MB)
+ <key>.deps.json written last with the tar's sha256, so a half-written entry is never used; no locks needed, two
threads building the same entry write the same thing. Only KEEP entries per stage are kept (the project folder has a
total size limit of about 10 GB): publishing prunes the older ones.

Other commands: status (entries and whether they match here), prune [--keep N], coverage-list --base <pack>;
get --no-publish (use the cache, upload nothing), get --rebuild (ignore the cache).
"""
import argparse, hashlib, json, os, random, re, shutil, string, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STORE = os.environ.get('GH_SHARED_PACK', '/mnt/project-files/gearhead-rebuild-builds/shared-pack')
ZIPS = ['/mnt/project-files/gearhead.zip', '/mnt/project-files/gearhead-sounds-ai.zip']
VERSION = 3   # bump when the entry format or the stage commands change
CHUNK = 400 * 1000 * 1000
CAP = int(2.8e9)   # the whole shared-pack folder (faces cache ~0.9 + main's skins and vehicles ~1.4 GB)
KEEP = 1   # entries kept per stage: the project folder has a total size limit (about 10 GB), keep one copy
SRC_LIST = os.path.join(HERE, 'sharedpack_remodel_src.txt')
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
            memo[k] = base_input_hash() if root == 'calc' else state_of(root_path(root, rel, pack), quick=root == 'abs', kind=kind)
        if memo[k] != st:
            return f'{root}:{rel}'
    return None


# The base stage isn't traced (its slow steps are, one by one, see cached_step): it matches on every repo file
# outside these, plus the game zips. It is cheap to rebuild once faces and UI styles come from their caches.
BASE_SKIP = ['tools/sharedpack.py', 'tools/sharedpack_remodel_src.txt', 'src', 'tests', 'docs', 'shaders', 'third_party', 'cmake', 'tools/carmodels', 'tools/remodel', 'assets',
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


def remodel_src_deps():
    """gh_remodel is a compiled program, so strace can't see its sources: match the listed src files instead."""
    if not os.path.exists(SRC_LIST):
        sys.exit(f'missing {SRC_LIST}')
    out = []
    for line in open(SRC_LIST):
        line = line.strip()
        if line and not line.startswith('#'):
            out.append(['repo', line, state_of(os.path.join(ROOT, line))])
    return out


# ---------------------------------------------------------------- tracing
OPEN_RE = re.compile(r'^(\d+)\s+(\w+)\((?:AT_FDCWD|\d+<[^>]*>|-?\d+), "((?:[^"\\]|\\.)*)"|^(\d+)\s+(\w+)\("((?:[^"\\]|\\.)*)"')


def traced_run(cmds, pack, env, stdout=None):
    """Runs each command under strace; returns {absolute path: 'read' | 'stat'} for everything they looked at."""
    seen = {}   # path -> 'read' (opened) or 'stat' (only looked up)
    for cmd in cmds:
        with tempfile.NamedTemporaryFile(prefix='ghpack-trace-', delete=False) as t:
            tpath = t.name
        log('run ' + ' '.join(os.path.relpath(c, ROOT) if c.startswith(ROOT) else c for c in cmd))
        so = open(stdout, 'w') if stdout else None
        r = subprocess.run(['strace', '-f', '-qq', '-e', 'trace=%file', '-e', 'signal=none', '-s', '4096', '-o', tpath, *cmd],
                           cwd=ROOT, env=env, stdout=so)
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


def vehicle_cmds(out, rm):
    cm = os.path.join(HERE, 'carmodels')
    return ([['sh', os.path.join(HERE, 'remodel', 'remodel_all.sh'), out, rm]] +
            [[sys.executable, '-I', os.path.join(cm, f'ship_{s}.py'), out, rm] for s in ('bikes', 'cars', 'holiday', 'rigs', 'offroad', 'tractors')] +
            [[rm, 'accessories', out]])


def entry_key(stage, deps):
    return hashlib.sha1(json.dumps([VERSION, stage, deps], sort_keys=True).encode()).hexdigest()[:20]


def check_steps():
    """The vehicle steps here must be the ones build_assets.py runs with --gh-remodel (same scripts, same order)."""
    src = open(os.path.join(HERE, 'build_assets.py')).read()
    theirs = re.findall(r"(remodel_all\.sh|ship_\w+\.py|'accessories')", src[src.index("step('Enhanced look of the official cars')"):])
    mine = ['remodel_all.sh'] + [f'ship_{s}.py' for s in ('bikes', 'cars', 'holiday', 'rigs', 'offroad', 'tractors')] + ["'accessories'"]
    seen = []
    for t in theirs:
        if t not in seen:
            seen.append(t)
    if seen != mine:
        sys.exit(f'tools/build_assets.py runs {seen} after the base, tools/sharedpack.py runs {mine}: '
                 'update vehicle_cmds() in tools/sharedpack.py (and bump VERSION)')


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


def find_nearest(out, memo):
    """The newest vehicles entry built from a commit of main that this checkout contains, when everything that
    differs from it comes from main and nothing from this branch. Returns (entry, stale repo files) or (None, why)."""
    mine = branch_changes()
    touched = sorted(f for f in mine if f.startswith(VEHICLE_PACK_SOURCES))
    why = []
    for e in entries('vehicles', f'main-v{VERSION}'):   # only builds of a clean main checkout (see publish)
        c = e.get('commit', '')
        if not c or subprocess.run(['git', '-C', ROOT, 'merge-base', '--is-ancestor', c, 'refs/sharedpack/main']).returncode \
                or subprocess.run(['git', '-C', ROOT, 'merge-base', '--is-ancestor', c, 'HEAD']).returncode:
            continue   # built on a branch, or not in this checkout
        stale = [d for d in e['deps'] + e.get('src', []) if deps_match([d], out, memo) is not None]
        ours = sorted({d[1] for d in stale if d[0] == 'repo' and d[1] in mine})
        if ours:
            why.append(f'{e["key"]}: this branch changes {", ".join(ours[:5])}')
            continue
        if any(d[0] == 'pack' for d in stale) and touched:
            why.append(f'{e["key"]}: this branch changes {", ".join(touched[:5])} (vehicle inputs in the pack)')
            continue
        return e, sorted({d[1] for d in stale if d[0] != 'pack'}) + [f'pack:{d[1]}' for d in stale if d[0] == 'pack'][:3]
    return None, '; '.join(why) or 'no vehicles entry built from main'


def write_stamp(path, data):
    tmp = f'{path}.{os.getpid()}.tmp'   # atomic: a run that dies never leaves a half-written stamp
    with open(tmp, 'w') as f:
        json.dump(data, f)
    os.replace(tmp, path)


def cmd_get(a):
    check_steps()
    out = os.path.abspath(a.out)
    rm = os.path.abspath(a.gh_remodel)
    if not os.access(rm, os.X_OK):
        sys.exit(f'no gh_remodel at {rm} (build it: ninja -C <build> gh_remodel)')
    if not shutil.which('strace') or not shutil.which('zstd'):
        sys.exit('needs strace and zstd: apt-get install -y strace zstd')
    t_start = time.time()
    stamp_path = out.rstrip('/') + '.sharedpack.json'
    rsrc = remodel_src_deps()
    binputs = base_input_hash()

    # Made by an earlier get from the same inputs? (base inputs, and every repo/src file the vehicles read)
    try:
        stamp = json.load(open(stamp_path))
    except (OSError, ValueError):   # missing or unreadable (a run that died): treat as no stamp
        stamp = {}
    if os.path.exists(stamp_path):
        os.unlink(stamp_path)
    if not a.rebuild and not stamp.get('nearest') and stamp.get('base') == binputs and os.path.isfile(os.path.join(out, 'MANIFEST.txt')) \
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

    # ---- vehicles: reused when every repo file, src file and base file they read still matches
    before = snapshot(out, hashes=True)
    memo = {}
    veh = None
    if not a.rebuild:
        for e in entries('vehicles'):
            if deps_match(e['deps'] + e.get('src', []), out, memo) is None:
                veh = e
                break
    stale = None
    if not veh and getattr(a, 'nearest', False) and not a.rebuild:
        veh, stale = find_nearest(out, memo)
        if veh:
            log(f'vehicles: --nearest uses entry {veh["key"]} (built from main {veh["commit"][:8]}); it is stale only in '
                f'what main changed since, not in anything of this branch: {", ".join(stale[:8])}'
                + (' ...' if len(stale) > 8 else ''))
            log('  (tests about those newer vehicle changes may fail here; they are main\'s, not this branch\'s)')
        else:
            log(f'vehicles: --nearest found nothing usable ({stale})')
            stale = None
    if veh:
        if not stale:
            log(f'vehicles: cached entry {veh["key"]} (built from {veh["commit"][:8]}) matches')
        if fetch(veh, out):
            for rel in veh.get('removed', []):
                try:
                    os.unlink(os.path.join(out, rel))
                except OSError:
                    pass
            deps = veh['deps']
        else:   # the base is still untouched: build on it
            veh = None
    if not veh:
        log('vehicles: building (no cached entry matches; about 17 min)')
        t0 = time.time()
        deps = classify(traced_run(vehicle_cmds(out, rm), out, dict(os.environ)), out, before)
        log(f'vehicles: built in {time.time() - t0:.0f} s')
        after = snapshot(out)
        changed = [f for f, v in after.items() if f not in before or before[f][:2] != v[:2]]
        removed = sorted(set(before) - set(after))
        if not a.no_publish:
            publish('vehicles', out, changed, deps, {'removed': removed, 'src': rsrc})
            prune('vehicles', a.keep, own=entry_key('vehicles', deps))
    write_stamp(stamp_path, {'base': binputs, 'time': time.time(), 'nearest': bool(stale),
                   'vehicle_repo_deps': [d for d in deps if d[0] != 'pack'] + (veh.get('src', rsrc) if stale and veh else rsrc)})
    log(f'asset pack ready in {out} ({time.time() - t_start:.0f} s)')


def cmd_status(a):
    out = os.path.abspath(a.out)
    memo = {}
    for stage in ('step-skins', 'vehicles'):
        for e in entries(stage):
            bad = deps_match(e['deps'] + e.get('src', []), out, memo) if os.path.isdir(out) else 'no pack here'
            print(f'{stage:9} {e["key"]}  {time.strftime("%m-%d %H:%M", time.gmtime(e["time"]))} UTC  '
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
    for stage in ('step-skins', 'vehicles'):
        prune(stage, a.keep)


def cmd_coverage_list(a):
    """Remakes SRC_LIST: build gh_remodel with coverage, run the vehicle steps on a base pack, then list the src files
    that ran plus their headers. Usage: coverage-list --base <pack after build_assets.py> (takes ~40 min)."""
    import glob
    cov = tempfile.mkdtemp(prefix='ghpack-cov-')
    subprocess.run(['cmake', '-S', ROOT, '-B', cov, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
                    '-DCMAKE_CXX_FLAGS=--coverage -fprofile-update=atomic', '-DCMAKE_EXE_LINKER_FLAGS=--coverage'], check=True)
    subprocess.run(['ninja', '-C', cov, 'gh_remodel'], check=True)
    work = os.path.join(cov, 'pack')
    shutil.copytree(a.base, work)
    for c in vehicle_cmds(work, os.path.join(cov, 'gh_remodel')):
        subprocess.run(c, cwd=ROOT, check=True)
    ran = set()
    for g in glob.glob(os.path.join(cov, '**', '*.gcda'), recursive=True):
        r = subprocess.run(['gcov', '-n', '-o', os.path.dirname(g), g], capture_output=True, text=True, cwd=cov)
        for m in re.finditer(r"File '([^']+)'\nLines executed:([\d.]+)%", r.stdout):
            if float(m.group(2)) > 0 and m.group(1).startswith(ROOT + '/'):
                ran.add(os.path.relpath(m.group(1), ROOT))
    files = set(ran)
    for f in ran:
        if f.endswith('.cpp'):
            obj = os.path.join('CMakeFiles', 'gh_remodel.dir', f + '.o')
            r = subprocess.run(['ninja', '-C', cov, '-t', 'deps', obj], capture_output=True, text=True)
            files |= {os.path.relpath(x, ROOT) for x in r.stdout.split() if x.startswith(ROOT + '/')}
    head = [l for l in open(SRC_LIST) if l.startswith('#')] if os.path.exists(SRC_LIST) else []
    with open(SRC_LIST, 'w') as o:
        o.write(''.join(head) + '\n'.join(sorted(files)) + '\n')
    log(f'{SRC_LIST}: {len(files)} files')
    shutil.rmtree(cov, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    g = sub.add_parser('get')
    g.add_argument('--gh-remodel', required=True)
    g.add_argument('--out', default=os.path.join(ROOT, 'assets', 'out'))
    g.add_argument('--no-publish', action='store_true')
    g.add_argument('--rebuild', action='store_true')
    g.add_argument('--nearest', action='store_true',
                   help="if nothing matches exactly, reuse the newest vehicles built from main when this branch "
                        "changes none of their inputs (no 20-60 min rebuild; stale only in main's newer vehicle changes)")
    g.add_argument('--keep', type=int, default=KEEP)
    s = sub.add_parser('status')
    s.add_argument('--out', default=os.path.join(ROOT, 'assets', 'out'))
    p = sub.add_parser('prune')
    p.add_argument('--keep', type=int, default=KEEP)
    c = sub.add_parser('coverage-list')
    c.add_argument('--base', required=True)
    a = ap.parse_args()
    {'get': cmd_get, 'status': cmd_status, 'prune': cmd_prune, 'coverage-list': cmd_coverage_list}[a.cmd](a)


if __name__ == '__main__':
    main()
