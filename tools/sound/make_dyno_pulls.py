#!/usr/bin/env python3
"""Stand-in dyno pull sounds (Enhanced dyno, until Fett listens): for each engine group with a start take,
the running tail of <group>_start_a.wav looped and pitched up through a full-throttle pull, held, then let off,
with the dyno rollers' rising whine under it. Writes <group>_dyno_a.wav next to the starts.
usage: make_dyno_pulls.py [data/sound/engine]"""
import os, sys, wave
import numpy as np

DUR, IDLE, PULL, HOLD = 7.5, 0.9, 4.6, 0.4   # seconds: idle, the pull, a moment at the top, then let off

def load(path):
    with wave.open(path) as w:
        sr, ch, sw, n = w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes()
        raw = w.readframes(n)
    a = np.frombuffer(raw, dtype=np.int16 if sw == 2 else np.uint8).astype(np.float32)
    if sw == 1: a = (a - 128) * 256
    a = a.reshape(-1, ch).mean(axis=1) / 32768.0
    return a, sr

def pull(src, sr, top):
    tail = src[-int(sr * 0.9):-int(sr * 0.05)] if len(src) > sr else src
    L = len(tail)
    n = int(DUR * sr)
    t = np.arange(n) / sr
    # throttle 0..1: idle, eased pull, hold, let off
    thr = np.zeros(n)
    a = (t >= IDLE) & (t < IDLE + PULL)
    x = (t[a] - IDLE) / PULL
    thr[a] = x ** 0.8
    thr[(t >= IDLE + PULL) & (t < IDLE + PULL + HOLD)] = 1.0
    off = t >= IDLE + PULL + HOLD
    thr[off] = np.exp(-(t[off] - IDLE - PULL - HOLD) * 2.2)
    rate = 1.0 + (top - 1.0) * thr
    pos = np.cumsum(rate)
    # two read heads half a loop apart, cross-faded with a triangle so the loop seam never clicks
    def head(offset):
        p = (pos + offset) % L
        i = p.astype(int); f = p - i
        return tail[i] * (1 - f) + tail[(i + 1) % L] * f, p / L
    h1, w1 = head(0.0)
    h2, _ = head(L / 2)
    tri = 1 - np.abs(2 * w1 - 1)
    eng = h1 * tri + h2 * (1 - tri)
    eng *= 0.55 + 0.45 * thr
    # roller whine: a soft sine riding the road speed (lags the engine), plus a little hiss
    k = int(sr * 0.4); c = np.cumsum(np.concatenate([np.zeros(k), thr]))
    speed = (c[k:] - c[:-k]) / k  # the rollers lag the engine
    whine = 0.05 * speed * np.sin(2 * np.pi * np.cumsum(90 + 520 * speed) / sr)
    rng = np.random.default_rng(7)
    hiss = 0.02 * speed * np.convolve(rng.standard_normal(n), np.ones(12) / 12, mode='same')
    out = eng + whine + hiss
    fade = np.ones(n); k = int(sr * 0.25); fade[-k:] = np.linspace(1, 0, k); fade[:int(sr * 0.05)] = np.linspace(0, 1, int(sr * 0.05))
    out *= fade
    out /= max(1e-6, np.max(np.abs(out))) / 0.85
    return out

TOPS = {"small": 2.3, "family": 2.2, "v8": 2.1, "truck": 1.9, "diesel": 1.7, "buggy": 2.3, "race": 2.8,
        "inline4": 2.9, "ptwin": 2.4, "vtwin": 2.0, "twostroke": 2.8, "scooter": 2.2, "sleigh": 1.6,
        "tractor_twin": 1.6, "tractor_crank": 1.5, "tractor_pony": 1.6}

def main(d):
    for f in sorted(os.listdir(d)):
        if not f.endswith('_start_a.wav'): continue
        g = f[:-len('_start_a.wav')]
        src, sr = load(os.path.join(d, f))
        out = pull(src, sr, TOPS.get(g, 2.2))
        with wave.open(os.path.join(d, g + '_dyno_a.wav'), 'wb') as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr)
            w.writeframes((out * 32767).astype(np.int16).tobytes())
        print(g + '_dyno_a.wav')

if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..', 'data', 'sound', 'engine'))
