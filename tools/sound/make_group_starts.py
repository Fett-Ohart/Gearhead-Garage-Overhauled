"""Engine sounds by GROUP (Fett, 2026-12-12 9:32 PM CT: "a group for certain types", tuned slightly for variety).
Each group's start is the game's own Enhanced carstart.wav retuned (key click and crank stay); the game nudges
pitch a little more every time it plays one. Won't-starts: the game's own clunk, a deeper one for big engines,
and the clunk running into a real starter that won't catch.
usage: make_group_starts.py <freesound wav dir> <enhanced carstart.wav> <enhanced false1.wav> <out dir>
"""
import os, sys
import numpy as np, soundfile as sf
from scipy.signal import butter, sosfilt, resample
sys.path.insert(0, os.path.dirname(__file__))
import make_charm_starts as cm  # load/loud300/limit/fade/level/eq_match (reads the same 4 arguments)
from make_group_takes import clean_limit  # no soft clipping (sets cm.limit too)

SR = cm.SR
OUT = sys.argv[4]
cs, f1 = cm.cs, cm.f1
lp = lambda x, f: sosfilt(butter(2, f / (SR / 2), output="sos"), x)
hp = lambda x, f: sosfilt(butter(2, f / (SR / 2), "high", output="sos"), x)


def retune(rate, bass=0.0, clatter=0.0, thin=0.0, top=None, total=5.0):
    """rate < 1 = slower and deeper. bass: low boost. clatter: a soft diesel knock after the catch.
    thin: take some low end away (air-cooled buggy). top: gentle low-pass (Hz) to take the edge off."""
    y = resample(cs, int(len(cs) / rate))
    if bass: y = y + bass * lp(y, 180)
    if thin: y = y - thin * lp(y, 160)
    if clatter:  # smooth, low knock (the first try's bright square-wave clatter read as "crunchy")
        n = len(y); t = np.arange(n) / SR
        rng = np.random.default_rng(7)
        knock = sosfilt(butter(2, [500 / (SR / 2), 1600 / (SR / 2)], "band", output="sos"), rng.standard_normal(n))
        pulse = np.maximum(np.sin(2 * np.pi * 9.5 * t), 0) ** 3 * np.clip((t - cm.CATCH / rate - 0.1) * 3, 0, 1)
        env = lp(np.abs(y), 15)
        y = y + clatter * knock * pulse * env * 3
    if top: y = lp(y, top)
    return cm.level(cm.fade(y[:int(total * SR)], 0, 0.8), -6.0)


def sputter(a, crank=1.3):
    """The game's clunk, then (overlapping, not cut) a real starter turning that won't catch."""
    head = f1[:int(0.30 * SR)].copy()
    head[int(0.12 * SR):] *= np.linspace(1, 0, len(head) - int(0.12 * SR)) ** 2  # let the clunk ring out
    rec = cm.load(216531)[int((a - 0.1) * SR):int((a + crank) * SR)]
    rec = hp(lp(rec, 8000), 40)
    rec = cm.eq_match(rec, f1[int(0.15 * SR):], max_db=6)
    rec = rec * 10 ** ((cm.loud300(f1[int(0.15 * SR):]) - cm.loud300(rec)) / 20)
    n = int(0.10 * SR); rec[:n] *= np.linspace(0, 1, n) ** 1.5
    out = np.zeros(int(0.12 * SR) + len(rec)); out[:len(head)] += head; out[int(0.12 * SR):] += rec
    return cm.level(cm.fade(out, 0, 0.35), cm.loud300(f1))


def write(name, x):
    sf.write(os.path.join(OUT, name + ".wav"), np.clip(x, -1, 1), SR, subtype="PCM_16")
    print(f"{name:22} {len(x)/SR:4.2f}s loud300 {cm.loud300(x):5.1f}")


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    write("small_start_a", retune(1.18))                       # kept by Fett (Escort way 2)
    write("family_start_a", retune(1.05, bass=0.3))
    write("v8_start_a", retune(0.90, bass=0.8))                # kept by Fett (Mustang way 2)
    write("truck_start_a", retune(0.85, bass=1.0, top=9000))
    write("diesel_start_a", retune(0.82, bass=0.6, clatter=0.10, top=7000))
    write("buggy_start_a", retune(1.30, thin=0.5))
    write("race_start_a", retune(1.45, top=10000))
    write("big_false_a", cm.level(cm.fade(resample(f1, int(len(f1) / 0.85)), 0, 0.2), cm.loud300(f1)))
    write("any_false_a", sputter(1.0))
    write("any_false_b", sputter(6.75))
    write("any_false_c", sputter(14.3, crank=1.1))
