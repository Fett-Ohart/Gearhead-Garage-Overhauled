"""Rig, camper and RV sounds (semis/campers/RVs part 6): short takes cut from CC0 Freesound recordings, cleaned
(light noise reduction, darker top) and set to the level of the game sound each stands next to.
usage: make_rig_sounds.py <dir with <id>.mp3 previews> <pack hd/sound/Sound16> <out dir>"""
import os, subprocess, sys
import numpy as np, soundfile as sf, noisereduce as nr
from scipy.signal import butter, sosfilt
from scipy.ndimage import minimum_filter1d, uniform_filter1d

SR = 48000
SRC, OWN, OUT = sys.argv[1:4]


def load(p):
    if p.endswith(".wav"):
        x, sr = sf.read(p)
        x = x.mean(1) if x.ndim > 1 else x
        if sr != SR:
            from scipy.signal import resample
            x = resample(x, int(len(x) * SR / sr))
        return x
    raw = subprocess.run(["ffmpeg", "-v", "quiet", "-i", p, "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"],
                         capture_output=True).stdout
    return np.frombuffer(raw, np.float32).astype(float)


def loud300(x):
    w = min(int(.3 * SR), len(x)); c = np.concatenate([[0], np.cumsum(x ** 2)])
    return 10 * np.log10(((c[w:] - c[:-w]) / w).max() + 1e-12)


def clean_limit(x, ceil=10 ** (-1.5 / 20)):
    g = np.minimum(1.0, ceil / (np.abs(x) + 1e-12))
    g = uniform_filter1d(minimum_filter1d(g, int(0.01 * SR) * 2 + 1), int(0.005 * SR) + 1)
    return x * np.minimum(g, ceil / (np.abs(x) + 1e-12))


def at(x, db):
    for _ in range(4):
        x = clean_limit(x * 10 ** ((db - loud300(x)) / 20))
    return x


def cut(sid, t0, t1, fi=0.004, fo=0.25, hp=60, lp=9000, nrp=0.5, rate=1.0):
    x = load(os.path.join(SRC, f"{sid}.mp3"))
    if rate != 1.0:  # retune by resampling (pitch and speed together)
        n = int(len(x) / rate); x = np.interp(np.linspace(0, len(x) - 1, n), np.arange(len(x)), x)
    y = x[int(t0 * SR):int(t1 * SR)].copy()
    if nrp > 0:
        y = nr.reduce_noise(y=y, sr=SR, stationary=True, prop_decrease=nrp)
    y = sosfilt(butter(2, hp, "hp", fs=SR, output="sos"), y)
    y = sosfilt(butter(2, lp, "lp", fs=SR, output="sos"), y)
    a, b = int(fi * SR), min(int(fo * SR), len(y) // 2)
    if a: y[:a] *= np.linspace(0, 1, a)
    if b: y[-b:] *= np.linspace(1, 0, b) ** 1.5
    return y


def own(rel):
    return loud300(load(os.path.join(OWN, rel)))


AIR, HORN, KLUNK, RATCHET, SPRAY = own("air/air7.wav"), own("misc/carstart.wav") - 3, own("klunk/klunk13.wav"), \
    own("ratchet/ratchet24.wav"), own("air/spray.wav")

# name -> (level, [(source id, t0, t1, kwargs)]); only Fett's keeps (pick page, Dec 13 7:40 PM CT). Air brake round 2
# takes wait on a new pick: SRC2 sources (second folder, argv[4]) are the new searches.
TAKES = {
    "air_brake": (AIR, [("s2/801435", 0.95, 2.3, {"lp": 12000, "fo": 0.45, "nrp": 0.3}),
                        ("s2/825462", 3.9, 4.95, {"lp": 11000, "fo": 0.5}),
                        ("s2/607820", 2.95, 4.3, {"lp": 11000, "fo": 0.6, "nrp": 0.75}),
                        ("mix", 0, 0, {}), ("synth", 0, 0, {})]),
    "air_dryer": (AIR - 2, [(504865, 0.05, 0.75, {"fo": 0.3}), (457294, 0.02, 0.8, {"fo": 0.35, "rate": 1.1})]),
    "air_horn": (HORN - 6, [(652998, 0.0, 1.6, {"fo": 0.3, "nrp": 0.3}), (652996, 0.0, 1.5, {"fo": 0.35, "nrp": 0.3}),
                            (131930, 0.25, 2.1, {"fo": 0.3, "nrp": 0.3})]),   # Fett: too loud, 6 dB down
    "screen_door": (KLUNK, [(452594, 0.5, 1.6, {}), (452594, 3.35, 4.4, {}), (322191, 3.75, 4.9, {})]),
    "jack_crank": (RATCHET, [(854140, 13.0, 14.8, {}), (591528, 0.0, 1.6, {"rate": 0.9})]),
    "propane": (SPRAY, [(525273, 0.7, 2.0, {}), (751151, 0.55, 2.0, {}), (218840, 0.0, 1.4, {})]),
}


def synth_psst(seed, dur=1.15):
    """A truck's parking-brake release: a hard broadband hiss, fast attack, falling pitch, long-ish tail."""
    rng = np.random.default_rng(seed)
    n = int(dur * SR); t = np.arange(n) / SR
    x = rng.standard_normal(n)
    env = np.minimum(1, t / 0.012) * np.exp(-np.maximum(0, t - 0.08) / 0.32)
    lo = sosfilt(butter(2, [1800, 9500], "bandpass", fs=SR, output="sos"), x)
    hi = sosfilt(butter(2, 5000, "hp", fs=SR, output="sos"), x) * np.exp(-t / 0.18)
    body = sosfilt(butter(2, [300, 900], "bandpass", fs=SR, output="sos"), x) * np.exp(-t / 0.06) * 0.8
    y = (lo + 0.5 * hi + body) * env
    b = int(0.3 * SR); y[-b:] *= np.linspace(1, 0, b) ** 1.5
    return y


def take(sid, t0, t1, kw):
    if sid == "synth":
        return synth_psst(7)
    if sid == "mix":  # the cement mixer's psst with a synthetic tail under it (fuller, longer release)
        a = cut("s2/825462", 3.9, 4.95, lp=11000, fo=0.5)
        b = synth_psst(11, 1.05) * 0.6
        n = max(len(a), len(b)); y = np.zeros(n); y[:len(a)] += a / (np.abs(a).max() + 1e-9); y[:len(b)] += b / (np.abs(b).max() + 1e-9) * 0.5
        return y
    return cut(sid, t0, t1, **kw)


os.makedirs(OUT, exist_ok=True)
for name, (lvl, takes) in TAKES.items():
    for k, (sid, t0, t1, kw) in enumerate(takes):
        y = at(take(sid, t0, t1, kw), lvl)
        p = os.path.join(OUT, f"{name}_{'abcdefgh'[k]}.wav")
        sf.write(p, y.astype(np.float32), SR, subtype="PCM_16")
        print(f"{os.path.basename(p):18s} {len(y) / SR:4.2f}s loud300 {loud300(y):6.1f} peak {20 * np.log10(np.abs(y).max()):5.1f} (src {sid})")
print("levels: air", round(AIR, 1), "horn", round(HORN, 1), "klunk", round(KLUNK, 1), "ratchet", round(RATCHET, 1), "spray", round(SPRAY, 1))
