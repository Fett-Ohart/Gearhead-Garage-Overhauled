"""Engine start takes per GROUP, each modelled on a real car (Fett, 2026-12-12 9:38 PM CT: "find a couple sounds
from cars in those groups that we like ... implement that in the tuning"). Every take is the game's own Enhanced
carstart.wav retuned (key click and crank stay, no join), and after the catch it takes on the colour (EQ) and the
rhythm (idle lope) of one real recording. The game nudges the pitch a little each time it plays a take.
Lengths/levels from Fett's notes on the bike sounds: starts 3.5 s, matched by loudness (LUFS) to the game's own
(Enhanced carstart -15.8 LUFS, false1 -23.0 LUFS).
usage: make_group_takes.py <freesound wav dir> <enhanced carstart.wav> <enhanced false1.wav> <out dir>
"""
import os, sys
import numpy as np, soundfile as sf, pyloudnorm as pyln
from scipy.signal import butter, sosfilt, resample
sys.path.insert(0, os.path.dirname(__file__))
import make_charm_starts as cm

SR = cm.SR
OUT = sys.argv[4]
cs, f1 = cm.cs, cm.f1
METER = pyln.Meter(SR)
START_LUFS, FALSE_LUFS = -15.8, -23.0
lp = lambda x, f: sosfilt(butter(2, f / (SR / 2), output="sos"), x)


def clean_limit(x, ceil=10 ** (-1.5 / 20), hold=0.02, smooth=0.01):
    """Look-ahead gain limiter: turns the whole sound down a little around a peak instead of bending the
    waveform (the first takes used a soft clipper, which put 3-5 % of samples through it: Fett heard it as
    harsh "peaking")."""
    from scipy.ndimage import minimum_filter1d, uniform_filter1d
    g = np.minimum(1.0, ceil / (np.abs(x) + 1e-12))
    g = minimum_filter1d(g, int(hold * SR) * 2 + 1)
    g = uniform_filter1d(g, int(smooth * SR) + 1)
    return x * np.minimum(g, ceil / (np.abs(x) + 1e-12))


cm.limit = clean_limit  # make_charm_starts.level() and everything built on it use the clean limiter too


def lufs(x, db):
    """Ear-weighted level like the game's own, peaks kept under -1.5 dBFS without distortion."""
    for _ in range(4):
        x = clean_limit(x * 10 ** ((db - METER.integrated_loudness(x)) / 20))
    return x


def body(rate, bass):
    y = resample(cs, int(len(cs) / rate))
    return y + bass * lp(y, 180) if bass else y


def modelled(rate, bass, rec_id, run_a, run_b, lope=0.6, total=3.5, top=None):
    y = body(rate, bass)
    catch = int((cm.CATCH / rate + 0.25) * SR)
    rec = cm.load(rec_id)[int(run_a * SR):int(run_b * SR)]
    tail = cm.eq_match(y[catch:], rec, max_db=6)
    env = lp(np.abs(rec), 25); env = np.clip(env / (env.mean() + 1e-9), 0.5, 1.6)  # the car's idle lope
    env = np.resize(env, len(tail))
    tail = tail * (1 + lope * (env - 1))
    n = int(0.35 * SR); w = np.linspace(0, 1, n)  # the same sound both sides, so this is not heard as a join
    tail[:n] = y[catch:catch + n] * (1 - w) + tail[:n] * w
    out = np.concatenate([y[:catch], tail])[:int(total * SR)]
    if top: out = lp(out, top)
    return lufs(cm.fade(out, 0, 0.6), START_LUFS)


def plain(rate, bass, total=3.5):
    return lufs(cm.fade(body(rate, bass)[:int(total * SR)], 0, 0.6), START_LUFS)


# group: (rate, bass, [(take, recording id, running from, to, what it is)])
GROUPS = {
    "small": (1.18, 0.0, [("b", 141534, 2.2, 5.2, "small four"), ("c", 487553, 4.0, 7.0, "Honda four"),
                          ("d", 321673, 6.6, 9.6, "Camry")]),
    "family": (1.05, 0.3, [("a", 250009, 4.5, 7.5, "old six"), ("b", 404430, 4.0, 7.0, "V6"),
                           ("c", 425158, 3.5, 6.5, "family car")]),
    "v8": (0.90, 0.8, [("b", 146832, 4.5, 7.5, "hot-rod V8"), ("c", 873856, 8.0, 11.0, "Cadillac V8"),
                       ("d", 205510, 3.5, 6.5, "Mustang GT")]),
    "truck": (0.85, 1.0, [("a", 521857, 4.5, 7.5, "Ford stake-bed"), ("b", 438083, 6.0, 9.0, "old truck"),
                          ("c", 610776, 4.5, 7.5, "Silverado 5.3")]),
    "diesel": (0.82, 0.6, [("a", 443319, 1.5, 4.5, "diesel"), ("b", 435656, 4.0, 7.0, "Ford diesel truck"),
                           ("c", 57939, 6.0, 9.0, "BMW diesel")]),
    "buggy": (1.30, 0.0, [("a", 579211, 4.0, 7.0, "1970 VW bug")]),
    "race": (1.45, 0.0, [("a", 185150, 4.5, 7.5, "vintage racer"), ("b", 472610, 4.0, 7.0, "vintage racer, revs")]),
}


def write(name, x):
    sf.write(os.path.join(OUT, name + ".wav"), np.clip(x, -1, 1), SR, subtype="PCM_16")
    print(f"{name:20} {len(x)/SR:4.2f}s {METER.integrated_loudness(x):6.1f} LUFS peak {20*np.log10(np.abs(x).max()):5.1f}")


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    write("small_start_a", plain(1.18, 0.0))   # Fett's keep (Escort, way 2)
    write("v8_start_a", plain(0.90, 0.8))      # Fett's keep (Mustang, way 2)
    for g, (rate, bass, takes) in GROUPS.items():
        for t, rid, a, b, _ in takes:
            write(f"{g}_start_{t}", modelled(rate, bass, rid, a, b, top=7000 if g in ("diesel", "small", "family") else 8000))
    # won't-starts at the game's false1 loudness
    for n in ("any_false_a", "any_false_b", "any_false_c", "big_false_a"):
        x, _ = sf.read(os.path.join(sys.argv[5] if len(sys.argv) > 5 else OUT, n + ".wav"))
        write(n, lufs(x, FALSE_LUFS))
