"""Car starts with the original's charm (Fett, 2026-12-12): two ways, for listening.
1 "keycrank": the game's own key click + crank (first 1.15 s of the Enhanced carstart.wav) runs into a real
  recording of that car's engine from the moment it catches.
2 "retuned": the game's own carstart.wav retuned per engine (slower/deeper for trucks and V8s, faster for
  the small four, rattlier for the diesel).
usage: make_charm_starts.py <freesound wav dir> <enhanced carstart.wav> <enhanced false1.wav> <out dir>
"""
import os, sys
import numpy as np, soundfile as sf
from scipy.signal import butter, sosfilt, resample
sys.path.insert(0, os.path.dirname(__file__))
SR = 48000
SRC, CARSTART, FALSE1, OUT = sys.argv[1:5]
os.makedirs(OUT, exist_ok=True)
cs, sr = sf.read(CARSTART); assert sr == SR
f1, sr = sf.read(FALSE1); assert sr == SR
CATCH = 1.45  # carstart: key click 0-0.08 s, starter cranking (getting louder from 1.15 s), first fire ~1.5 s

def load(i): return sf.read(os.path.join(SRC, f"{i}.wav"))[0]
def loud300(x):
    w = int(.3 * SR); c = np.concatenate([[0], np.cumsum(x ** 2)])
    return 10 * np.log10(((c[w:] - c[:-w]) / w).max() + 1e-12)
def limit(x, lim=0.89):
    k = lim * .7; y = x.copy(); o = np.abs(x) > k
    y[o] = np.sign(x[o]) * (k + (lim - k) * np.tanh((np.abs(x[o]) - k) / (lim - k))); return y
def fade(x, fi=0.0, fo=0.5):
    x = x.copy(); a, b = int(fi * SR), int(fo * SR)
    if a: x[:a] *= np.linspace(0, 1, a)
    x[-b:] *= np.linspace(1, 0, b) ** 1.5; return x
def level(x, db):
    for _ in range(5): x = limit(x * 10 ** ((db - loud300(x)) / 20))
    return x
CS_LEVEL = loud300(cs)  # the Enhanced carstart's own level

def eq_match(x, ref, max_db=12):
    """Give x the average tone colour of ref (one mic colour, so the join isn't heard): smoothed spectrum ratio as a FIR."""
    nf = 4096
    def spec(y):
        fr = [np.abs(np.fft.rfft(y[i:i + nf] * np.hanning(nf))) for i in range(0, len(y) - nf, nf // 2)]
        return np.mean(fr, 0) + 1e-9
    r = spec(ref) / spec(x)
    f = np.fft.rfftfreq(nf, 1 / SR)
    sm = np.array([np.exp(np.mean(np.log(r[(f >= fc / 1.12) & (f <= fc * 1.12)] + 1e-12))) if fc > 20 else 1.0 for fc in f])
    sm = np.clip(sm, 10 ** (-max_db / 20), 10 ** (max_db / 20))
    h = np.fft.irfft(sm); h = np.roll(h, nf // 2) * np.hanning(nf)
    y = np.convolve(x, h, "same")
    return y

def keycrank(rec_id, catch_at, total=5.0, xf=0.10, match=True):
    head = cs[:int((CATCH + xf) * SR)].copy()
    rec = load(rec_id)[int((catch_at - xf) * SR):]
    rec = sosfilt(butter(2, 30 / (SR / 2), "high", output="sos"), rec)
    rec = sosfilt(butter(1, 9000 / (SR / 2), output="sos"), rec)
    if match:  # colour of the game's own running engine (carstart after the catch)
        rec = eq_match(rec[:int((total - CATCH + 0.3) * SR)], cs[int(1.6 * SR):int(4.5 * SR)])
    rec = rec[:int((total - CATCH) * SR)] * 10 ** ((CS_LEVEL - loud300(rec[:int(3 * SR)])) / 20)
    n = int(xf * SR); t = np.linspace(0, np.pi / 2, n)
    out = np.concatenate([head[:-n], head[-n:] * np.cos(t) + rec[:n] * np.sin(t), rec[n:]])
    return level(fade(out, 0, 0.6), -6.0)

def retune(rate, bass=0.0, grit=0.0, seed=0, total=5.0):
    """rate < 1 = slower and deeper. bass: low-shelf boost amount. grit: diesel-like clatter (after the catch only)."""
    y = resample(cs, int(len(cs) / rate))
    if bass:
        lo = sosfilt(butter(2, 180 / (SR / 2), output="sos"), y); y = y + bass * lo
    if grit:
        rng = np.random.default_rng(seed); n = len(y); t = np.arange(n) / SR
        clat = sosfilt(butter(2, [1800 / (SR / 2), 4500 / (SR / 2)], "band", output="sos"), rng.standard_normal(n))
        pulse = (0.5 + 0.5 * np.sign(np.sin(2 * np.pi * 11 * t))) * np.clip((t - CATCH / rate) * 4, 0, 1)
        env = np.abs(sosfilt(butter(1, 20 / (SR / 2), output="sos"), np.abs(y)))
        y = y + grit * clat * pulse * env * 3
    y = y[:int(total * SR)]
    return level(fade(y, 0, 0.6), -6.0)

def write(name, x):
    sf.write(os.path.join(OUT, name + ".wav"), np.clip(x, -1, 1), SR, subtype="PCM_16")
    print(f"{name:28} {len(x)/SR:4.2f}s loud300 {loud300(x):5.1f}")

def sleigh(i, a, b, lv=-10.0):
    x = load(i)[int(a * SR):int(b * SR)]
    return level(fade(x, 0.02, 0.6), lv)

if __name__ == "__main__":
    # 1: game's key + crank into the car's own engine
    write("mustang_keycrank_a", keycrank(146832, 2.15))   # hot-rod V8
    write("mustang_keycrank_b", keycrank(873856, 6.45))   # Cadillac V8
    write("f350_keycrank_a", keycrank(443319, 0.55))      # diesel
    write("f350_keycrank_b", keycrank(435656, 0.12))      # big Ford diesel truck
    write("escort_keycrank_a", keycrank(141530, 0.22))    # small four
    write("escort_keycrank_b", keycrank(141534, 0.31))
    write("escort_keycrank_c", keycrank(487553, 1.1))     # Honda four, softer
    # no-starts: the game's own clunk (false1, first 0.12 s), then another starter that won't catch
    for name, i, a in (("nostart_clunk_a", 216531, 1.0), ("nostart_clunk_b", 437995, 0.6)):
        head = f1[:int(0.14 * SR)]
        rec = load(i)[int(a * SR):int((a + 1.5) * SR)]
        rec = eq_match(rec, f1[int(0.15 * SR):]) * 10 ** ((loud300(f1[int(0.15 * SR):]) - loud300(rec)) / 20)
        n = int(0.03 * SR); t = np.linspace(0, np.pi / 2, n)
        out = np.concatenate([head[:-n], head[-n:] * np.cos(t) + rec[:n] * np.sin(t), rec[n:]])
        write(name, level(fade(out, 0, 0.25), loud300(f1)))
    write("nostart_retuned_deep", level(fade(resample(f1, int(len(f1) / 0.85)), 0, 0.2), loud300(f1)))
    # 2: the game's own start retuned
    write("mustang_retuned", retune(0.90, bass=0.8))
    write("f350_retuned", retune(0.80, bass=0.6, grit=0.25, seed=3))
    write("escort_retuned", retune(1.18))
    # more Santa sleigh takes
    write("sleigh_start_c", sleigh(478601, 2.0, 4.5))
    write("sleigh_start_d", sleigh(478601, 20.0, 22.5))
    write("sleigh_start_e", sleigh(235465, 1.0, 3.5))
