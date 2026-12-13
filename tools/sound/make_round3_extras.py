"""Round 3 extras from Fett's picks (2026-12-12 10:16 PM CT): a third cash register and sticker take, sold bell
takes without the background noise, achievement options, more far-off workshop sounds, a cleaner Model Creator
"piece added". All cleaned (noise reduction) and tone-matched like match_takes.py.
usage: make_round3_extras.py <freesound wav dir> <repo data/sound> <pack hd/sound/Sound16> <out dir>"""
import os, sys
import numpy as np, soundfile as sf, noisereduce as nr
from scipy.signal import butter, sosfilt
SRC = sys.argv[1]
sys.argv = [sys.argv[0]] + sys.argv[2:]
import match_takes as mt
SR = mt.SR
lp = lambda x, f: sosfilt(butter(2, f / (SR / 2), output="sos"), x)
hp = lambda x, f: sosfilt(butter(2, f / (SR / 2), "high", output="sos"), x)
def cut(i, a, b): return mt.read(os.path.join(SRC, f"{i}.wav"))[int(a * SR):int(b * SR)]
def clean(x, p=0.8): return nr.reduce_noise(y=x, sr=SR, stationary=True, prop_decrease=p)
def own(rel): return mt.read(os.path.join(mt.OWN, rel + ".wav"))
def far(x):  # heard from inside the workshop: dull and small
    return lp(hp(clean(x), 150), 2500)

if __name__ == "__main__":
    W = mt.write
    W("variety/cashreg_b", mt.matched(cut(475915, 4.2, 6.0), own("misc/cashreg")))
    W("variety/zipper5_b", mt.matched(cut(582469, 0.0, 1.2), own("misc/zipper5")))
    # sold bell: one ding, the background noise taken out (the old take had a hum under it)
    W("extra/sold_bell_a", mt.at(mt.fade(clean(cut(532751, 0.0, 1.6)), 0.001, 0.4), -22.0))   # hotel bell
    W("extra/sold_bell_b", mt.at(mt.fade(clean(cut(221515, 0.0, 1.6)), 0.001, 0.4), -22.0))   # service bell
    W("extra/sold_bell_c", mt.at(mt.fade(clean(cut(685111, 0.75, 2.3)), 0.001, 0.4), -22.0))  # desk bell
    # achievement: something different but fitting
    W("extra/achievement_horn", mt.at(mt.fade(clean(cut(479994, 0.15, 1.0)), 0.005, 0.2), -20.0))   # old car horn toot
    W("extra/achievement_ahooga", mt.at(mt.fade(clean(cut(480002, 0.45, 1.95)), 0.005, 0.3), -20.0))  # a-ooga horn
    W("extra/achievement_anvil", mt.at(mt.fade(clean(cut(784152, 0.0, 1.1)), 0.001, 0.4), -21.0))  # wrench on steel, rings
    W("extra/achievement_desk", mt.at(mt.fade(clean(cut(685111, 0.75, 2.25)), 0.001, 0.4), -20.0))  # counter bell
    # far off, outside the workshop
    W("ambient/workshop_e", mt.at(mt.fade(far(cut(846266, 0.0, 3.0)), 0.3, 0.8), -37.0))   # train horn
    W("ambient/workshop_f", mt.at(mt.fade(far(cut(438775, 1.0, 3.5)), 0.2, 0.8), -38.0))   # steam whistle
    W("ambient/workshop_g", mt.at(mt.fade(far(cut(392481, 6.0, 9.0)), 0.8, 0.8), -38.0))   # plane going over
    W("ambient/workshop_h", mt.at(mt.fade(far(cut(669696, 0.4, 3.4)), 0.05, 0.6), -37.0))  # someone hammering
    # Model Creator "piece added": same colour as "piece removed"
    rem, _ = sf.read(os.path.join(mt.DATA, "extra", "modeler_remove.wav"))
    add, _ = sf.read(os.path.join(mt.DATA, "extra", "modeler_add.wav"))
    W("extra/modeler_add", mt.at(mt.fade(mt.eq_match(clean(add, 0.6), rem), 0.001, 0.05), -24.0))
