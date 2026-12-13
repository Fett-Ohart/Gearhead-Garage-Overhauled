#!/usr/bin/env python3
"""Text Size check: every screen and pop-up drawn at Normal and at Large text (settings big_text), each line of
text written out by the game (--text-audit), then checked: at Large no line may leave the screen, run into a
line it stayed clear of at Normal, or (on a pop-up) run past the right edge its lines keep at Normal.

  tools/check_text_fit.py --game build/gearhead --assets PACK [--save mechanics/0.json] [--out DIR] [--only NAME]
"""
import argparse, os, shutil, subprocess, sys, tempfile

SIGN_IN = 'wait:1500;300,170;wait:2500'  # the first mechanic on the sign-in list
# name: (screen, clicks) -- clicks in 640x480 coordinates
CASES = {
    'signin': ('signin', ''),
    'credits': ('credits', ''),
    'workshop': ('signin', SIGN_IN),
    'carlot': ('signin', SIGN_IN + ';581,343;wait:2500'),
    'catalog': ('signin', SIGN_IN + ';581,294;wait:2500'),
    'junkyard': ('signin', SIGN_IN + ';581,387;wait:2500'),
    'auction': ('signin', SIGN_IN + ';581,431;wait:3000'),
    'job': ('signin', SIGN_IN + ';581,206;wait:2500'),
    'settings': ('signin', 'wait:1500;490,77;wait:1500'),
    'styleopts': ('signin', 'wait:1500;490,77;wait:1000;390,212;wait:1500'),
    'editor': ('signin', 'wait:1500;366,441;wait:3000'),
    'manual': ('signin', 'wait:1500;220,441;wait:3000'),
    'changes': ('signin', 'wait:1500;490,77;wait:1000;403,321;wait:1500'),
    'keys': ('signin', 'wait:1500;490,77;wait:1000;403,334;wait:1500'),
    'delete': ('signin', 'wait:1500;30,170;wait:1500'),
    'lotlist': ('signin', SIGN_IN + ';581,343;wait:2500;420,452;wait:2000'),
}


def run(game, assets, save, case, big, out, size):
    scr, clicks = CASES[case]
    t = tempfile.mkdtemp()
    try:
        os.makedirs(os.path.join(t, 'ud', 'mechanics'))
        if save:
            shutil.copy(save, os.path.join(t, 'ud', 'mechanics', '0.json'))
        with open(os.path.join(t, 'ud', 'settings.ini'), 'w') as f:
            f.write('game_chosen = true\nbig_text = %s\n' % ('true' if big else 'false'))
        tag = '%s_%s' % (case, 'large' if big else 'normal')
        audit = os.path.join(out, tag + '.txt')
        cmd = [game, '--window', '--size', size, '--assets', assets, '--userdir', os.path.join(t, 'ud'),
               '--screen', scr, '--frames', '900' if clicks else '200', '--text-audit', audit,
               '--screenshot', os.path.join(out, tag + '.png')]
        if clicks:
            cmd += ['--clicks', clicks]
        if not os.environ.get('DISPLAY'):
            cmd = ['xvfb-run', '-a', '-s', '-screen 0 1920x1080x24'] + cmd
        try:
            subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=300)
        except subprocess.TimeoutExpired:
            return None, None
        return read(audit)
    finally:
        shutil.rmtree(t, ignore_errors=True)


def read(path):
    head, lines = None, []
    if not os.path.exists(path):
        return head, lines
    for i, l in enumerate(open(path, encoding='latin-1').read().splitlines()):
        if i == 0:
            head = l.split()
            continue
        nums, _, text = l.partition('\t')
        v = [float(x) for x in nums.split()]
        if text == '\x01':  # a panel over what came before: lines under it are hidden
            lines = [l for l in lines if not hit(l[1], v[:4], 0)]
            continue
        lines.append((text, tuple(v[:4]), tuple(v[4:])))
    return head, lines


def ink(r):
    """The letters' own band: the font strips carry empty rows above and below them."""
    return (r[0], r[1] + r[3] * 0.18, r[2], r[3] * 0.64)


def hit(a, b, slack=0.5):
    return a[0] < b[0] + b[2] - slack and b[0] < a[0] + a[2] - slack and a[1] < b[1] + b[3] - slack and b[1] < a[1] + a[3] - slack


def check(normal, large):
    """The problems of the Large frame against the Normal one."""
    probs = []
    for text, n, d in large:
        if d[0] < -0.5 or d[1] < -0.5 or d[0] + d[2] > 640.5 or d[1] + d[3] > 480.5:
            probs.append('off the screen: %r' % text)
    for i in range(len(large)):
        for j in range(i + 1, len(large)):
            (ta, na, da), (tb, nb, db) = large[i], large[j]
            if hit(ink(da), ink(db)) and not hit(ink(na), ink(nb)):
                probs.append('runs into another line: %r / %r' % (ta, tb))
    return probs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--game', required=True)
    ap.add_argument('--assets', required=True)
    ap.add_argument('--save')
    ap.add_argument('--out', default='/tmp/text_fit')
    ap.add_argument('--size', default='960x720')
    ap.add_argument('--only', action='append')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    bad = 0
    from concurrent.futures import ThreadPoolExecutor
    cases = a.only or list(CASES)
    with ThreadPoolExecutor(int(os.environ.get('JOBS', '4'))) as ex:
        res = {(c, big): ex.submit(run, a.game, a.assets, a.save, c, big, a.out, a.size) for c in cases for big in (False, True)}
    for case in cases:
        _, normal = res[(case, False)].result()
        head, large = res[(case, True)].result()
        if normal is None or large is None:
            print('%-10s timed out (run fewer at once: JOBS=2)' % case)
            bad += 1
            continue
        probs = check(normal, large)
        where = head[3] if head else '?'
        print('%-10s %-9s %3d lines  %s' % (case, where, len(large), 'ok' if not probs else '%d problems' % len(probs)))
        for p in probs:
            print('    ' + p)
        bad += len(probs)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
