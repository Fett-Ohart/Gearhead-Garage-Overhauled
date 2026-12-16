"""Lands this clone's branch on the shared main, one thread at a time: no more "main moved" errors or lost merges.

Usage (from your clone, branch committed):
  python3 -I tools/land_main.py [--build <build dir>] [--test "<shell command>"] [--dry-run]

What it does:
  1. Takes the shared merge lock (gearhead-rebuild-builds/merge-lock/ in the project folder). Waits its turn while
     another thread lands (it says who). A lock older than 20 min with no heartbeat counts as dead.
  2. Under the lock: fetches the shared main, and merges it into your branch when your branch doesn't have it yet
     (plus any earlier landing a race dropped, from the landing log, last 7 days). On a merge conflict it stops (lock released,
     your branch as before the merge): merge main yourself, fix, commit, run again.
  3. After a merge: American spelling sweep (tools/american.py --apply, committed), then --build: ninja gearhead
     gh_remodel gh_tests in that build dir, then --test: your command (e.g. the unit tests). Any failure stops
     (lock released); fix, commit, run again.
  4. Lands: re-reads main fresh, moves it to your branch (git update-ref with the old value), refreshes the changed
     files in the shared working tree, and writes the landing log (landed/<time>-<sha>).
  5. Waits 15 s and checks main still contains your commit (the project folder can serve a stale main for a few
     seconds); if it doesn't, it lands again on top. Then releases the lock.
  6. With --build: main now equals your branch, so it runs `sharedpack.py get` in the background on a throwaway
     worktree of main with your gh_remodel, which publishes main's own shared pack entries (main-v<N>/): only the
     vehicle types your landing changed rebuild, and everyone's --nearest stays fresh. Keep working in your clone,
     but don't rebuild that build dir until the log says "refresh exit". --no-refresh-pack skips it.
Run it in the background if --test is long; others wait meanwhile, so keep --test to what you need (the 3-min
unit tests are fine, a 50-min asset pack rebuild isn't: do that before).

The landing log is also read by every later landing: a commit that a race (or an older way of merging) dropped
from main is merged back automatically. `--check` only lists landings missing from main, changing nothing; `--forget <sha>` drops one from the log.
"""
import argparse, os, random, socket, string, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SHARED = os.environ.get('GH_SHARED_REPO', '/mnt/project-files/gearhead-rebuild')
LOCKS = os.environ.get('GH_MERGE_LOCK', '/mnt/project-files/gearhead-rebuild-builds/merge-lock')
LOG = os.path.join(LOCKS, 'landed')
SETTLE = 12      # seconds to let other containers see a new lock file before trusting the listing
STALE = 20 * 60  # a lock with no heartbeat for this long is dead
VERIFY = 15
IGNORE_DIRTY = ('tools/__pycache__/',)


def log(msg):
    print(f'[land {time.strftime("%H:%M:%S")}] {msg}', flush=True)


def git(*a, cwd=ROOT, check=True):
    r = subprocess.run(['git', '-C', cwd, *a], capture_output=True, text=True)
    if check and r.returncode:
        sys.exit(f'git {" ".join(a)} failed:\n{r.stderr.strip()}')
    return r.stdout.strip()


def ok(*a, cwd=ROOT):
    return subprocess.run(['git', '-C', cwd, *a], capture_output=True).returncode == 0


def fresh_main():
    """main as the shared repo has it now (read the ref file and packed-refs directly, nothing cached by git)."""
    gd = os.path.join(SHARED, '.git')
    try:
        with open(os.path.join(gd, 'refs', 'heads', 'main')) as f:
            v = f.read().strip()
            if v:
                return v
    except OSError:
        pass
    return git('rev-parse', 'refs/heads/main', cwd=SHARED)


# ---------------------------------------------------------------- lock
class Lock:
    def __init__(self, who):
        os.makedirs(LOCKS, exist_ok=True)
        self.who = who
        self.name = None

    def _list(self):
        now = time.time()
        out = []
        for n in os.listdir(LOCKS):
            if not n.endswith('.lock'):
                continue
            p = os.path.join(LOCKS, n)
            try:
                age = now - os.path.getmtime(p)
            except OSError:
                continue
            if age > STALE:
                log(f'removing dead lock {n} (no heartbeat for {age / 60:.0f} min)')
                try:
                    os.unlink(p)
                except OSError:
                    pass
                continue
            out.append(n)
        return sorted(out)

    def acquire(self, max_wait=3 * 3600):
        t0 = time.time()
        said = None
        while True:
            tok = ''.join(random.choice(string.ascii_lowercase) for _ in range(6))
            self.name = f'{int(time.time() * 1000):015d}-{tok}.lock'
            with open(os.path.join(LOCKS, self.name), 'w') as f:
                f.write(self.who + '\n')
            time.sleep(SETTLE)
            ls = self._list()
            if ls and ls[0] == self.name:
                log(f'lock taken ({self.name})')
                return
            self.release(quiet=True)
            holder = ls[0] if ls else '?'
            try:
                who = open(os.path.join(LOCKS, holder)).read().strip()
            except OSError:
                who = holder
            if who != said:
                log(f'waiting: {who} is landing')
                said = who
            if time.time() - t0 > max_wait:
                sys.exit('gave up waiting for the merge lock')
            time.sleep(20 + random.random() * 20)

    def beat(self):
        if self.name:
            try:
                os.utime(os.path.join(LOCKS, self.name))
            except OSError:
                pass

    def release(self, quiet=False):
        if self.name:
            try:
                os.unlink(os.path.join(LOCKS, self.name))
            except OSError:
                pass
            if not quiet:
                log('lock released')
            self.name = None


# ---------------------------------------------------------------- landing log
def landed(days=7):
    """[(file name, sha)] of the landings of the last `days` days (oldest first)."""
    try:
        names = sorted(n for n in os.listdir(LOG) if not n.startswith('.') and '-' in n)
    except OSError:
        return []
    cut = time.time() - days * 86400
    return [(n, n.split('-', 1)[1]) for n in names if n.split('-', 1)[0].isdigit() and int(n.split('-', 1)[0]) >= cut]


def write_landed(sha, who):
    os.makedirs(LOG, exist_ok=True)
    tmp = os.path.join(LOG, f'.{sha}.tmp')
    with open(tmp, 'w') as f:
        f.write(f'{who}\n')
    os.replace(tmp, os.path.join(LOG, f'{int(time.time())}-{sha}'))


def missing_landings(main):
    """Landed commits that main (a sha) doesn't contain: dropped by a race. Checked in the shared repo."""
    return [sha for _, sha in landed() if ok('cat-file', '-e', sha + '^{commit}', cwd=SHARED)
            and not ok('merge-base', '--is-ancestor', sha, main, cwd=SHARED)]


def forget(sha):
    """Takes a landing out of the log (when main dropped it on purpose)."""
    for n, s in landed(days=3650):
        if s.startswith(sha):
            os.replace(os.path.join(LOG, n), os.path.join(LOG, '.forgotten-' + n))
            log(f'forgot landing {n}')


# ---------------------------------------------------------------- steps
def run(cmd, what):
    log(f'{what}: {cmd if isinstance(cmd, str) else " ".join(cmd)}')
    return subprocess.run(cmd, cwd=ROOT, shell=isinstance(cmd, str)).returncode == 0


def dirty():
    return [l for l in git('status', '--porcelain', '--untracked-files=no').splitlines()
            if not any(x in l for x in IGNORE_DIRTY)]


def fetch_main():
    git('fetch', '-q', SHARED, '+main:refs/land/main')
    return git('rev-parse', 'refs/land/main')


def merge_in(a, lock):
    """Brings main (and any dropped landing) into the branch. True if it merged something."""
    main = fetch_main()
    want = [main] if not ok('merge-base', '--is-ancestor', main, 'HEAD') else []
    lost = missing_landings(main)
    if lost:
        log(f'main is missing {len(lost)} earlier landing(s) ({", ".join(s[:8] for s in lost)}): merging them back')
        git('fetch', '-q', SHARED, *lost, check=False)
    want += [s for s in lost if not ok('merge-base', '--is-ancestor', s, 'HEAD')]
    if not want:
        return False
    before = git('rev-parse', 'HEAD')
    for w in want:
        what = 'shared main' if w == main else f'dropped landing {w[:8]}'
        r = subprocess.run(['git', '-C', ROOT, 'merge', '--no-edit', '-m', f'Merge {what} into {git("symbolic-ref", "--short", "HEAD")}', w],
                           capture_output=True, text=True)
        if r.returncode:
            subprocess.run(['git', '-C', ROOT, 'merge', '--abort'], capture_output=True)
            git('reset', '-q', '--hard', before)
            lock.release()
            sys.exit(f'merge conflict merging {w[:8]} (main): your branch is back as it was. Merge main yourself '
                     f'(git fetch {SHARED} main && git merge FETCH_HEAD), fix, commit, run land_main.py again.\n{r.stdout[-2000:]}')
        lock.beat()
    log(f'merged main {main[:8]} into the branch')
    am = os.path.join(HERE, 'american.py')
    if os.path.exists(am):
        subprocess.run([sys.executable, '-I', am, '.', '--apply'], cwd=ROOT, capture_output=True)
        if dirty():
            git('commit', '-q', '-am', 'American spelling sweep after merging main')
            log('committed the American spelling sweep')
    if a.build and not run(['ninja', '-C', a.build, 'gearhead', 'gh_remodel', 'gh_tests'], 'build check'):
        lock.release()
        sys.exit('build failed after merging main: fix, commit, run land_main.py again')
    lock.beat()
    if a.test and not run(a.test, 'test'):
        lock.release()
        sys.exit('--test failed after merging main: fix, commit, run land_main.py again')
    lock.beat()
    return True


def land(new, old):
    """Moves shared main old -> new and refreshes the files that changed in its working tree."""
    git('fetch', '-q', ROOT, f'+{git("symbolic-ref", "HEAD")}:refs/land/incoming', cwd=SHARED)
    if git('rev-parse', 'refs/land/incoming', cwd=SHARED) != new:
        sys.exit('shared repo did not get the branch commit')
    if not ok('merge-base', '--is-ancestor', old, new, cwd=SHARED):
        return False
    r = subprocess.run(['git', '-C', SHARED, 'update-ref', '-m', 'land_main', 'refs/heads/main', new, old],
                       capture_output=True, text=True)
    git('update-ref', '-d', 'refs/land/incoming', cwd=SHARED, check=False)
    if r.returncode:
        return False
    changed = git('diff', '--name-status', '--no-renames', old, new, cwd=SHARED).splitlines()
    gone = [l.split('\t', 1)[1] for l in changed if l.startswith('D')]
    keep = [l.split('\t', 1)[1] for l in changed if not l.startswith('D')]
    git('read-tree', 'HEAD', cwd=SHARED)
    for i in range(0, len(keep), 200):
        git('checkout', 'HEAD', '--', *keep[i:i + 200], cwd=SHARED, check=False)
    for f in gone:
        try:
            os.unlink(os.path.join(SHARED, f))
        except OSError:
            pass
    return True


def refresh_pack(a, sha):
    """Main now equals this branch, so this clone's gh_remodel is main's: build main's asset pack in a throwaway
    worktree of main (your clone stays free to work in) and publish main's own shared entries (main-v<N>/), so
    --nearest and exact matches stay fresh. Runs in the background; only the stages whose inputs changed rebuild."""
    if not run(['ninja', '-C', a.build, 'gh_remodel'], 'build gh_remodel for main'):
        log('could not build gh_remodel: main\'s shared pack not refreshed')
        return
    wt = f'/tmp/ghpack-main-{sha[:8]}'
    if os.path.exists(wt):
        log(f'{wt} exists: a refresh for this commit is already running')
        return
    git('worktree', 'add', '-q', '--detach', wt, sha)
    lf = wt + '.log'
    script = (f'cd {wt} && {sys.executable} -I tools/sharedpack.py get --gh-remodel {os.path.join(a.build, "gh_remodel")} '
              f'--out {wt}/assets/out; echo "refresh exit $?"; cd {ROOT} && git worktree remove --force {wt}')
    with open(lf, 'w') as f:
        subprocess.Popen(['sh', '-c', script], stdout=f, stderr=subprocess.STDOUT, start_new_session=True)
    log(f'refreshing main\'s shared asset pack in the background (log: {lf}); don\'t rebuild {a.build} until it says done')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', help='build dir: after a merge, check gearhead, gh_remodel and gh_tests still build')
    ap.add_argument('--test', help='shell command run after a merge (from the clone root), e.g. the unit tests')
    ap.add_argument('--no-refresh-pack', action='store_true',
                    help="with --build, don't refresh main's shared asset pack entries after landing")
    ap.add_argument('--dry-run', action='store_true', help='take the lock, merge and check, but do not move main')
    ap.add_argument('--check', action='store_true', help='only list landings that main is missing')
    ap.add_argument('--forget', metavar='SHA', help='take a landing out of the log (main dropped it on purpose)')
    a = ap.parse_args()
    if a.build:
        a.build = os.path.abspath(a.build)
    subprocess.run(['git', 'config', '--global', '--add', 'safe.directory', '*'])
    if a.forget:
        forget(a.forget)
        return
    if a.check:
        lost = missing_landings(fresh_main())
        print('main has every landing' if not lost else 'main is missing: ' + ' '.join(lost))
        return
    branch = git('symbolic-ref', '--short', 'HEAD')
    if branch == 'main':
        sys.exit('run it on your branch, not on main')
    if dirty():
        sys.exit('commit your changes first:\n' + '\n'.join(dirty()))
    who = f'{branch} ({socket.gethostname()}, {time.strftime("%H:%M UTC", time.gmtime())})'
    lock = Lock(who)
    lock.acquire()
    try:
        for attempt in range(5):
            merge_in(a, lock)
            new = git('rev-parse', 'HEAD')
            old = fresh_main()
            if not ok('cat-file', '-e', old + '^{commit}'):
                git('fetch', '-q', SHARED, '+main:refs/land/main')
            if old != git('rev-parse', 'refs/land/main') or not ok('merge-base', '--is-ancestor', old, new):
                log(f'main moved to {old[:8]} while merging (someone landed without the lock): merging again')
                continue
            if old == new:
                log('main already has this branch: nothing to land')
                return
            if a.dry_run:
                log(f'dry run: would move main {old[:8]} -> {new[:8]}')
                return
            if not land(new, old):
                log('main moved at the last moment: merging again')
                continue
            write_landed(new, who)
            log(f'main moved {old[:8]} -> {new[:8]}; checking it sticks ({VERIFY} s)')
            time.sleep(VERIFY)
            now = fresh_main()
            if ok('merge-base', '--is-ancestor', new, now, cwd=SHARED):
                log(f'landed: main is {now[:8]}')
                lock.release()
                if a.build and not a.no_refresh_pack:
                    refresh_pack(a, new)
                return
            log(f'main is {now[:8]} and lost this landing (a race): landing again on top')
        sys.exit('could not land after 5 tries: ask in the thread')
    finally:
        lock.release()


if __name__ == '__main__':
    main()
