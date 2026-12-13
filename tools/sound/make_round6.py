"""Round 6 candidates from Fett's picks (2026-12-12 11:23 PM CT): won't-starts that sound DIFFERENT from the game's
(variety), still in its colour and level; air ratchet "taking off" A redone; a sticker B that is a different sound.
usage: make_round6.py <freesound dir 1> <freesound dir 2> <repo data/sound> <pack hd/sound/Sound16> <out dir>"""
import os, sys
import numpy as np
D1, D2 = sys.argv[1:3]
sys.argv = [sys.argv[0]] + sys.argv[3:]
import match_takes as mt
SR = mt.SR
def cut(i, a, b):
    d = D1 if os.path.exists(os.path.join(D1, f"{i}.wav")) else D2
    return mt.read(os.path.join(d, f"{i}.wav"))[int(a * SR):int(b * SR)]
def own(rel): return mt.read(os.path.join(mt.OWN, rel + ".wav"))
def strong(take, ref, fo=0.25):
    import noisereduce as nr
    x = nr.reduce_noise(y=take, sr=SR, stationary=True, prop_decrease=0.75)
    return mt.at(mt.fade(mt.eq_match(x, ref, max_db=10), 0.01, fo), mt.loud300(ref))

if __name__ == "__main__":
    W = mt.write
    f1 = own("engine/false1")
    for k, (i, a, b) in zip("abcde", [(32416, 0.4, 2.0), (437995, 0.4, 2.1), (481705, 1.0, 2.8), (511685, 0.15, 1.9), (216531, 2.0, 3.7)]):
        W(f"engine/nostart_{k}", strong(cut(i, a, b), f1))
    r24 = own("ratchet/ratchet24")
    W("variety/ratchet24_a1", mt.retuned(r24, 0.93, -0.2))
    W("variety/ratchet24_a2", strong(cut(383887, 0.65, 1.35), r24, 0.08))
    W("variety/ratchet24_a3", strong(cut(386313, 0.0, 0.65), r24, 0.08))
    z = own("misc/zipper5")
    W("variety/zipper5_b1", strong(cut(590411, 0.0, 0.45), z, 0.08))
    W("variety/zipper5_b2", strong(cut(245197, 0.0, 0.45), z, 0.08))
    W("variety/zipper5_b3", strong(cut(369915, 0.05, 0.7), z, 0.1))
