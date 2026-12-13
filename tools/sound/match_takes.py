"""Make new variety takes sound like the same recording quality as the game's own (Fett, 2026-12-12 10:18 PM CT:
"the quality is worse than the own"). The game's own sounds play as their AI-cleaned copies (part 5.8), so every
new take gets the same kind of cleanup (noise reduction) and then the tone colour of the sound it stands in for
(smoothed EQ match), at that sound's level. Takes Fett wanted "similar in design to the own" are made from the
game's own sound itself, retuned a little.
usage: match_takes.py <repo data/sound> <pack hd/sound/Sound16> <out dir>
"""
import os, sys
import numpy as np, soundfile as sf, noisereduce as nr
from scipy.signal import butter, sosfilt, resample
from scipy.ndimage import minimum_filter1d, uniform_filter1d

SR = 48000
DATA, OWN, OUT = sys.argv[1:4]


def loud300(x):
    w = min(int(.3 * SR), len(x)); c = np.concatenate([[0], np.cumsum(x ** 2)])
    return 10 * np.log10(((c[w:] - c[:-w]) / w).max() + 1e-12)


def clean_limit(x, ceil=10 ** (-1.5 / 20)):
    g = np.minimum(1.0, ceil / (np.abs(x) + 1e-12))
    g = uniform_filter1d(minimum_filter1d(g, int(0.01 * SR) * 2 + 1), int(0.005 * SR) + 1)
    return x * np.minimum(g, ceil / (np.abs(x) + 1e-12))


def at(x, db):
    for _ in range(3): x = clean_limit(x * 10 ** ((db - loud300(x)) / 20))
    return x


def eq_match(x, ref, max_db=6, nf=2048):
    def spec(y):
        y = np.pad(y, (0, max(0, nf * 2 - len(y))))
        fr = [np.abs(np.fft.rfft(y[i:i + nf] * np.hanning(nf))) for i in range(0, len(y) - nf + 1, nf // 4)]
        return np.mean(fr, 0) + 1e-9
    r = spec(ref) / spec(x); f = np.fft.rfftfreq(nf, 1 / SR)
    sm = np.array([np.exp(np.mean(np.log(r[(f >= fc / 1.15) & (f <= fc * 1.15)] + 1e-12))) if fc > 30 else 1.0 for fc in f])
    sm = np.clip(sm, 10 ** (-max_db / 20), 10 ** (max_db / 20))
    h = np.fft.irfft(sm); h = np.roll(h, nf // 2) * np.hanning(nf)
    return np.convolve(x, h, "same")


def fade(x, fi=0.002, fo=0.05):
    x = x.copy(); a, b = int(fi * SR), min(int(fo * SR), len(x) // 2)
    if a: x[:a] *= np.linspace(0, 1, a)
    if b: x[-b:] *= np.linspace(1, 0, b) ** 1.5
    return x


def read(p):
    x, sr = sf.read(p)
    if x.ndim > 1: x = x.mean(1)
    return resample(x, int(len(x) * SR / sr)) if sr != SR else x


def matched(take, own):
    x = nr.reduce_noise(y=take, sr=SR, stationary=True, prop_decrease=0.7)
    return at(fade(eq_match(x, own)), loud300(own))


def retuned(own, rate, tilt=0.0):
    """The game's own sound a little faster/higher (rate > 1) or slower/lower, with a slight tone tilt."""
    y = resample(own, int(len(own) / rate))
    if tilt: y = y + tilt * sosfilt(butter(1, 2500 / (SR / 2), "high", output="sos"), y)
    return at(fade(y, 0.001, 0.03), loud300(own))


def write(name, x):
    p = os.path.join(OUT, name + ".wav"); os.makedirs(os.path.dirname(p), exist_ok=True)
    sf.write(p, np.clip(x, -1, 1), SR, subtype="PCM_16")
    print(f"{name:24} {len(x)/SR:4.2f}s loud300 {loud300(x):6.1f}")


OWN_OF = {"ratchet23": "ratchet/ratchet23", "ratchet24": "ratchet/ratchet24", "klunk13": "klunk/klunk13",
          "klunk14": "klunk/klunk14", "crow1": "ambient/crow1", "crow2": "ambient/crow2",
          "cashreg": "misc/cashreg", "zipper5": "misc/zipper5", "cardepart": "ambient/cardepart",
          "footstep1": "misc/footstep1", "rattle12": "rattle/rattle12"}

if __name__ == "__main__":
    own = {k: read(os.path.join(OWN, v + ".wav")) for k, v in OWN_OF.items()}
    # kept takes, cleaned and tone-matched (Fett's picks: klunk own+B+C, crows own+A+B, cars passing all)
    for name in ("ratchet23_a", "ratchet23_b", "ratchet24_a", "ratchet24_b", "klunk13_b", "klunk14_a",
                 "crow1_a", "crow1_b", "cashreg_a", "zipper5_a", "cardepart_a", "cardepart_b", "cardepart_c"):
        stem = name.rsplit("_", 1)[0]
        write("variety/" + name, matched(read(os.path.join(DATA, "variety", name + ".wav")), own[stem]))
    # "new ones don't sound like footsteps" / "similar design to the own": the game's own, retuned
    write("variety/footstep1_a", retuned(own["footstep1"], 0.93, -0.3))
    write("variety/footstep1_b", retuned(own["footstep1"], 1.07, 0.2))
    write("variety/rattle12_a", retuned(own["rattle12"], 0.92, -0.2))
    write("variety/rattle12_b", retuned(own["rattle12"], 1.08, 0.2))
