"""Santa's Sleigh start with the same shape as a car's (Fett, 2026-12-12): a "key" moment, a stir, then away.
Reins snap (leather belt snap) or Rudolph's nose lighting up (synth shimmer), reindeer stirring (snort, hooves,
a few loose bells), then the full sleigh bells. No-starts: a snap or snort and one tired jingle.
usage: make_santa_charm.py <freesound wav dir> <out dir>"""
import os, sys
import numpy as np, soundfile as sf
from scipy.signal import butter, sosfilt
SR = 48000; SRC, OUT = sys.argv[1:3]; os.makedirs(OUT, exist_ok=True)
def load(i): return sf.read(os.path.join(SRC, f"{i}.wav"))[0]
def cut(i, a, b): return load(i)[int(a * SR):int(b * SR)].copy()
def loud300(x):
    w = int(.3 * SR); x = np.pad(x, (0, max(0, w + 1 - len(x)))); c = np.concatenate([[0], np.cumsum(x ** 2)])
    return 10 * np.log10(((c[w:] - c[:-w]) / w).max() + 1e-12)
def at(x, db): return x * 10 ** ((db - loud300(x)) / 20)
def fade(x, fi=0.005, fo=0.3):
    x = x.copy(); a, b = int(fi * SR), min(int(fo * SR), len(x) // 2)
    if a: x[:a] *= np.linspace(0, 1, a)
    x[-b:] *= np.linspace(1, 0, b) ** 1.5; return x
def limit(x, lim=0.89):
    k = lim * .7; y = x.copy(); o = np.abs(x) > k
    y[o] = np.sign(x[o]) * (k + (lim - k) * np.tanh((np.abs(x[o]) - k) / (lim - k))); return y
def mix(total, *layers):
    out = np.zeros(int(total * SR))
    for t, x in layers:
        a = int(t * SR); n = min(len(x), len(out) - a); out[a:a + n] += x[:n]
    return out
def level(x, db):
    for _ in range(5): x = limit(x * 10 ** ((db - loud300(x)) / 20))
    return x
def nose(seed=1):
    """Rudolph's nose: a soft rising glassy shimmer with a warm hum under it (synth)."""
    rng = np.random.default_rng(seed); n = int(0.9 * SR); t = np.arange(n) / SR
    env = np.minimum(t / 0.25, 1) * np.exp(-np.maximum(t - 0.25, 0) * 4)
    y = np.zeros(n)
    for k, f in enumerate((1318.5, 1760, 2217.5, 2637)):  # E6 A6 C#7 E7, up like a light coming on
        on = 0.06 * k; e = np.clip((t - on) / 0.04, 0, 1) * np.exp(-np.maximum(t - on, 0) * 5)
        y += np.sin(2 * np.pi * f * t * (1 + 0.002 * np.sin(2 * np.pi * 6 * t))) * e * (0.6 - 0.1 * k)
    y += 0.25 * np.sin(2 * np.pi * 220 * t) * env
    return sosfilt(butter(2, 6000 / (SR / 2), output="sos"), y * (0.9 + 0.1 * rng.random()))
snap = lambda: fade(cut(389167, 0, 0.3), 0.001, 0.1)
snap2 = lambda: fade(cut(621939, 0, 0.5), 0.001, 0.15)
snort = lambda: fade(cut(475480, 0, 0.6), 0.005, 0.15)
hooves = lambda: fade(cut(571296, 2.0, 3.6), 0.1, 0.4)
loose = lambda: fade(cut(369506, 0, 0.9), 0.003, 0.3)       # one shake of the bells
bells = lambda a: fade(cut(478601, a, a + 2.6), 0.15, 0.6)  # the full sleigh bells
def write(name, x, db=-10.0):
    x = level(x, db); sf.write(os.path.join(OUT, name + ".wav"), np.clip(x, -1, 1), SR, subtype="PCM_16")
    print(f"{name:24} {len(x)/SR:4.2f}s loud300 {loud300(x):5.1f}")
if __name__ == "__main__":
    B = -10  # bells level (the earlier sleigh takes)
    write("santa_charm_a", mix(3.4, (0, at(snap(), B - 4)), (0.35, at(loose(), B - 8)), (0.8, at(bells(9.0), B))))
    write("santa_charm_b", mix(3.8, (0, at(nose(), B - 8)), (0.7, at(snap(), B - 4)), (1.1, at(bells(20.0), B))))
    write("santa_charm_c", mix(3.8, (0, at(snort(), B - 6)), (0.4, at(hooves(), B - 10)), (0.6, at(loose(), B - 9)), (1.2, at(bells(13.0), B))))
    write("santa_charm_d", mix(3.6, (0, at(nose(2), B - 8)), (0.6, at(snort(), B - 7)), (1.0, at(bells(2.0), B))))
    # no-starts, like false1's level
    write("santa_nostart_a", mix(1.4, (0, at(snap2(), -16)), (0.35, at(loose(), -24))), -19.8)
    write("santa_nostart_b", mix(1.4, (0, at(snort(), -18)), (0.45, at(loose(), -25))), -19.8)
    # round 2 (Fett 9:32 PM CT): smoother joins on b, no voices in c (the hooves clip had them), softer won't-go b
    lpf = lambda x, f: sosfilt(butter(2, f / (SR / 2), output="sos"), x)
    soft_bells = lambda a: fade(cut(478601, a - 0.4, a + 2.6), 0.5, 0.6)  # bells rise in under the snap
    write("santa_smooth_b", mix(3.9, (0, at(nose(), B - 8)), (0.55, at(lpf(snap(), 5000), B - 8)), (0.6, at(soft_bells(20.0), B))))
    write("santa_smooth_d", mix(3.7, (0, at(nose(2), B - 8)), (0.5, at(lpf(snort(), 4000), B - 9)), (0.55, at(soft_bells(2.0), B))))
    write("santa_smooth_c", mix(3.6, (0, at(lpf(snort(), 4000), B - 7)), (0.35, at(loose(), B - 10)), (0.6, at(soft_bells(13.0), B))))
    soft_snort = lambda: fade(lpf(cut(475480, 0, 0.586), 3500), 0.03, 0.25)
    write("santa_nostart_soft", mix(1.5, (0, at(soft_snort(), -19)), (0.35, at(fade(lpf(cut(369506, 0, 0.9), 5000), 0.05, 0.45), -26))), -20.5)
    # round 3 (Fett 10:09 PM CT): won't-go a bit longer, the bell slower, deeper, sadder
    from scipy.signal import resample
    def slow(x, rate): return resample(x, int(len(x) / rate))
    sad = fade(lpf(slow(cut(369506, 0, 0.9), 0.72), 4000), 0.06, 0.7)          # one tired, low jingle
    sad2 = fade(lpf(slow(cut(691326, 0, 1.2), 0.75), 3500), 0.05, 0.8)
    write("santa_nostart_sad_a", mix(2.2, (0, at(soft_snort(), -19)), (0.45, at(sad, -25))), -20.5)
    write("santa_nostart_sad_b", mix(2.4, (0, at(soft_snort(), -19)), (0.40, at(sad2, -25)), (1.1, at(sad * 0.5, -31))), -20.5)
