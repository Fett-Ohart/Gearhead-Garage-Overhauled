"""Round 5 fixes from Fett's picks (2026-12-12 11:13 PM CT).
- Won't start, every car: "the second part doesn't match the beginning", so all three are the game's own false1
  now (clunk, then its own starter bursts), retimed and retuned a little.
- Air ratchet taking off A: brightened to match B.  Sticker B: the game's own sticker sound retuned.
- Far off: steam whistle dropped, hammering fades out smoothly.  Achievement: three new ideas.
usage: make_round5.py <freesound wav dir> <repo data/sound> <pack hd/sound/Sound16> <out dir>"""
import os, sys
import numpy as np, soundfile as sf
from scipy.signal import butter, sosfilt, resample
SRC = sys.argv[1]
sys.argv = [sys.argv[0]] + sys.argv[2:]
import match_takes as mt
import make_round3_extras as r3
r3.SRC = SRC
SR = mt.SR
f1 = mt.read(os.path.join(mt.OWN, "engine/false1.wav"))
F1 = mt.loud300(f1)

def nostart(rate=1.0, gap=0.0):
    head, rest = f1[:int(0.16 * SR)], f1[int(0.16 * SR):]
    rest = resample(rest, int(len(rest) / rate))
    out = np.concatenate([head, np.zeros(int(gap * SR)), rest])
    n = int(0.01 * SR); out[len(head):len(head) + n] *= np.linspace(0.6, 1, n)  # no tick at the join
    return mt.at(mt.fade(out[:int(1.8 * SR)], 0, 0.15), F1)

def brighten_to(x, ref):
    def cen(y):
        S = np.abs(np.fft.rfft(y)); f = np.fft.rfftfreq(len(y), 1 / SR); return (S * f).sum() / S.sum()
    hi = sosfilt(butter(1, 2500 / (SR / 2), "high", output="sos"), x)
    best = x
    for k in np.linspace(0, 2.0, 21):
        y = x + k * hi; best = y
        if cen(y) >= cen(ref): break
    return mt.at(best, mt.loud300(x))

if __name__ == "__main__":
    W = mt.write
    W("engine/any_false_a", nostart(0.95))
    W("engine/any_false_b", nostart(1.05, 0.05))
    W("engine/any_false_c", nostart(0.98, 0.12))
    a, _ = sf.read(os.path.join(mt.DATA, "variety/ratchet24_a.wav")); b, _ = sf.read(os.path.join(mt.DATA, "variety/ratchet24_b.wav"))
    W("variety/ratchet24_a", brighten_to(a, b))
    W("variety/zipper5_b", mt.retuned(r3.own("misc/zipper5"), 0.92, -0.2))
    h = r3.far(r3.cut(669696, 0.4, 3.4)); h[-int(1.2 * SR):] *= np.linspace(1, 0, int(1.2 * SR)) ** 2
    W("ambient/workshop_g", mt.at(mt.fade(h, 0.05, 0.05), -37.0))
    W("extra/achievement_torque", mt.at(mt.fade(r3.clean(r3.cut(524264, 0.15, 1.2)), 0.005, 0.15), -24.0))  # torque wrench clicks: done right
    W("extra/achievement_shopbell", mt.at(mt.fade(r3.clean(r3.cut(192761, 0.0, 0.95)), 0.002, 0.3), -21.0))
    W("extra/achievement_storebell", mt.at(mt.fade(r3.clean(r3.cut(696039, 0.0, 1.5)), 0.002, 0.5), -21.0))
