#!/usr/bin/env python3
"""Farm tractor engine starts (tractor thread, pick P2/P3): short takes cut from CC0 Freesound recordings, lightly
cleaned and set to the level of the game's own starts (3.5 s, catch ~1.3 s in, last 0.5 s fades, loud300 ~ -10, like the two-stroke starts: hotter squashes the pops).
  tractor_twin   old slow-firing two-cylinder "pop-pop" (kyles 637890, 637891)
  tractor_crank  hand crank turned over, then a slow single/twin catches (kyles 453333 crank + mike_stranks 407396)
  tractor_pony   small pony motor buzzes, then the big diesel catches (ursenfuns 440592 + radwoc 256808)
Sources and licenses: tools/sound/TRACTOR_SOURCES.md. Dyno pulls come after from make_dyno_pulls.py.
usage: make_tractor_sounds.py <dir with <id>.mp3 Freesound previews> <out dir (data/sound/engine)>"""
import os, subprocess, sys, wave
import numpy as np
import noisereduce as nr
from scipy.signal import butter, sosfilt
from scipy.ndimage import minimum_filter1d, uniform_filter1d

SR = 48000
DUR = 3.5
SRC, OUT = sys.argv[1:3]


def load(i):
    raw = subprocess.run(["ffmpeg", "-v", "quiet", "-i", os.path.join(SRC, f"{i}.mp3"), "-ac", "1", "-ar", str(SR),
                          "-f", "f32le", "-"], capture_output=True).stdout
    return np.frombuffer(raw, np.float32).astype(float)


def cut(x, a, b):
    return x[int(a * SR):int(b * SR)].copy()


def clean(x, noise):
    return nr.reduce_noise(y=x, sr=SR, y_noise=noise, prop_decrease=0.6, stationary=True)


def dark(x, hz=7000):
    return sosfilt(butter(2, hz, "low", fs=SR, output="sos"), x)


def hp(x, hz=35):
    return sosfilt(butter(2, hz, "high", fs=SR, output="sos"), x)


def fade(x, fin=0.01, fout=0.5):
    n = len(x); a = int(fin * SR); b = int(fout * SR)
    g = np.ones(n)
    g[:a] = np.linspace(0, 1, a)
    g[n - b:] *= np.linspace(1, 0, b) ** 1.5
    return x * g


def loud300(x):
    w = min(int(.3 * SR), len(x)); c = np.concatenate([[0], np.cumsum(x ** 2)])
    return 10 * np.log10(((c[w:] - c[:-w]) / w).max() + 1e-12)


def limit(x, ceil=10 ** (-1.5 / 20)):
    g = np.minimum(1.0, ceil / (np.abs(x) + 1e-12))
    g = uniform_filter1d(minimum_filter1d(g, int(0.01 * SR) * 2 + 1), int(0.005 * SR) + 1)
    return x * np.minimum(g, ceil / (np.abs(x) + 1e-12))


def at(x, db):
    for _ in range(5):
        x = limit(x * 10 ** ((db - loud300(x)) / 20))
    return x


def place(n, *layers):
    """Mix (start_seconds, clip, gain) layers into n samples."""
    y = np.zeros(n)
    for t, c, g in layers:
        s = int(t * SR); c = c[:max(0, n - s)]
        y[s:s + len(c)] += c * g
    return y


def ramp(c, a, b):
    """Gain envelope over a clip: linear from gain a to gain b."""
    return c * np.linspace(a, b, len(c))


def write(name, x):
    x = fade(x[:int(DUR * SR)])
    x = at(x, -10.0)
    pcm = (np.clip(x, -1, 1) * 32767).astype(np.int16)
    with wave.open(os.path.join(OUT, name), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
    print(f"{name}: {len(x) / SR:.2f}s loud300 {loud300(x):.1f} peak {20 * np.log10(np.abs(x).max()):.1f}")


N = int(DUR * SR)

# --- two-cylinder pop: the recordings' own cranks + catch; the faint cranking is lifted so it reads under the catch
a = load(637890)
a = clean(a, cut(a, 22.0, 23.5))
pre, run = cut(a, 11.0, 12.35), cut(a, 12.35, 12.35 + DUR)
write("tractor_twin_start_a.wav", dark(hp(np.concatenate([pre * 4.0, run]))))
b = load(637891)
b = clean(b, cut(b, 0.0, 0.5))
write("tractor_twin_start_b.wav", dark(hp(cut(b, 0.05, 0.05 + DUR + 0.2))))

# --- hand crank: two heaves on the crank, then the old engine pops into life
k = load(453333)
heave = fade(cut(k, 0.45, 1.3), 0.02, 0.15)
e = load(407396)
catch = cut(e, 0.15, 0.15 + DUR)
catch2 = cut(e, 5.0, 5.0 + DUR)
write("tractor_crank_start_a.wav", dark(hp(place(N, (0.0, heave, 0.22), (0.62, heave, 0.28), (1.3, catch, 1.0)))))
write("tractor_crank_start_b.wav", dark(hp(place(N, (0.05, heave, 0.25), (0.7, ramp(catch2, 0.15, 1.0)[:int(0.6 * SR)], 1.0),
                                                (1.3, catch2[int(0.6 * SR):], 1.0)))))

# --- pony motor: the little starting engine buzzes, the big diesel turns over and catches, the pony fades away
p = load(440592)
pony = cut(p, 0.2, 2.6)
d = load(256808)
diesel = cut(d, 0.55, 0.55 + DUR)
penv = np.concatenate([np.ones(int(1.0 * SR)), np.linspace(1, 0.25, len(pony) - int(1.0 * SR))])
write("tractor_pony_start_a.wav", dark(hp(place(N, (0.0, pony * penv, 0.12), (0.75, diesel, 1.0)))))
