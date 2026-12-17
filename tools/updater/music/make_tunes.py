"""Original updater background tunes (code synthesis, no samples).

Each tune is a seamless loop. Output: mono 16-bit WAV 44.1 kHz at a quiet
background level (loudest 300 ms RMS about -30 dBFS before the in-app volume).
Usage: python3 make_tunes.py OUTDIR
"""
import sys, os, wave
import numpy as np

SR = 44100
OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)

NOTE = {n: i for i, n in enumerate("C C# D D# E F F# G G# A A# B".split())}


def hz(name):
    # "A4", "C#3"
    n, o = (name[:-1], int(name[-1]))
    return 440.0 * 2 ** ((NOTE[n] + 12 * (o + 1) - 69) / 12)


def env(n, a=0.005, d=0.1, s=0.6, r=0.05):
    t = np.arange(n) / SR
    e = np.ones(n) * s
    na, nd, nr = int(a * SR), int(d * SR), int(r * SR)
    na = max(1, min(na, n)); e[:na] = np.linspace(0, 1, na)
    if na < n:
        k = min(nd, n - na); e[na:na + k] = np.linspace(1, s, k)
    nr = min(nr, n); e[n - nr:] *= np.linspace(1, 0, nr)
    return e


def pulse(f, n, duty=0.5):
    ph = (np.arange(n) * f / SR) % 1.0
    x = np.where(ph < duty, 1.0, -1.0)
    # soften: one-pole lowpass so it reads "old sound card", not harsh
    return lp_fast(x, 3500)


def tri(f, n):
    ph = (np.arange(n) * f / SR) % 1.0
    return 4 * np.abs(ph - 0.5) - 1


def lp(x, fc):
    a = np.exp(-2 * np.pi * fc / SR)
    y = np.empty_like(x); acc = 0.0
    # vectorised-ish: use lfilter-free recursion in chunks
    for i in range(len(x)):
        acc = (1 - a) * x[i] + a * acc
        y[i] = acc
    return y


def lp_fast(x, fc):
    # FFT brickwall-ish soft lowpass (fast, good enough for whole tracks)
    X = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    X *= 1 / np.sqrt(1 + (f / fc) ** 4)
    return np.fft.irfft(X, len(x))


def noise(n, rng):
    return rng.uniform(-1, 1, n)


def ks(f, n, rng, damp=0.996):
    """Karplus-Strong pluck."""
    p = max(2, int(SR / f))
    buf = rng.uniform(-1, 1, p)
    out = np.empty(n)
    for i in range(n):
        out[i] = buf[i % p]
        buf[i % p] = damp * 0.5 * (buf[i % p] + buf[(i + 1) % p])
    return out


def fm_ep(f, n):
    """FM electric piano."""
    t = np.arange(n) / SR
    mi = 1.8 * np.exp(-t * 6)
    x = np.sin(2 * np.pi * f * t + mi * np.sin(2 * np.pi * f * t))
    x += 0.25 * np.sin(2 * np.pi * 2 * f * t) * np.exp(-t * 3)
    return x * np.exp(-t * 1.6)


def organ(f, n):
    t = np.arange(n) / SR
    vib = 1 + 0.004 * np.sin(2 * np.pi * 6 * t)
    x = sum(w * np.sin(2 * np.pi * f * m * vib * t) for m, w in ((0.5, .5), (1, 1), (2, .5), (3, .3), (4, .15)))
    return x / 2.4


def kick(n):
    t = np.arange(n) / SR
    f = 50 + 90 * np.exp(-t * 30)
    return np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 9)


def snare(n, rng, tone=180):
    t = np.arange(n) / SR
    return (0.6 * noise(n, rng) + 0.4 * np.sin(2 * np.pi * tone * t)) * np.exp(-t * 22)


def hat(n, rng, decay=60):
    t = np.arange(n) / SR
    x = noise(n, rng)
    x = x - lp_fast(x, 6000)
    return x * np.exp(-t * decay)


def brush(n, rng):
    t = np.arange(n) / SR
    return lp_fast(noise(n, rng), 5000) * np.exp(-t * 14) * 0.5


class Track:
    def __init__(self, bpm, bars, beats=4):
        self.spb = 60 / bpm
        self.n = int(round(bars * beats * self.spb * SR))
        self.buf = np.zeros(self.n + SR * 3)

    def at(self, beat):
        return int(round(beat * self.spb * SR))

    def add(self, beat, x, g=1.0):
        i = self.at(beat)
        self.buf[i:i + len(x)] += g * x

    def dur(self, beats):
        return int(beats * self.spb * SR)

    def loop(self):
        # fold the tail past the loop point back to the start -> seamless loop
        y = self.buf[:self.n].copy()
        tail = self.buf[self.n:]
        y[:len(tail)] += tail[:len(y)]
        return y


def echo(x, ms, fb=0.3, mix=0.25):
    d = int(ms / 1000 * SR)
    y = x.copy()
    for k in range(1, 5):
        y[d * k:] += x[:len(x) - d * k] * (fb ** k) * mix / fb
    # circular so the loop stays seamless
    return y


def room(x, mix=0.18):
    y = x.copy()
    for ms, g in ((29, .5), (37, .45), (43, .4), (53, .35), (71, .3)):
        d = int(ms / 1000 * SR)
        y += mix * g * np.roll(lp_fast(x, 4000), d)
    return y


def chord(root, kind):
    iv = {"maj": (0, 4, 7), "min": (0, 3, 7), "7": (0, 4, 7, 10), "m7": (0, 3, 7, 10),
          "maj7": (0, 4, 7, 11), "6": (0, 4, 7, 9), "9": (0, 4, 10, 14)}[kind]
    f0 = hz(root)
    return [f0 * 2 ** (i / 12) for i in iv]


def finish(name, x, target_db=-30.0):
    x = x - np.mean(x)
    w = int(0.3 * SR)
    rms = max(np.sqrt(np.mean(x[i:i + w] ** 2)) for i in range(0, len(x) - w, w // 2))
    x *= 10 ** (target_db / 20) / rms
    pk = np.max(np.abs(x))
    if pk > 0.89:
        x = np.tanh(x / 0.89) * 0.89
    s = (np.clip(x, -1, 1) * 32767).astype(np.int16)
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as f:
        f.setnchannels(1); f.setsampwidth(2); f.setframerate(SR); f.writeframes(s.tobytes())
    print(name, round(len(x) / SR, 1), "s")


# ---- T1 Tracker garage: 1990s tracker/sound-card rock-lite, 112 bpm -------
def t1():
    rng = np.random.default_rng(101)
    T = Track(112, 16)
    prog = ["A2", "A2", "D3", "D3", "G2", "G2", "D3", "E3"] * 2
    for bar, r in enumerate(prog):
        f = hz(r)
        for e in range(8):
            ff = f * (2 if e % 4 == 3 else 1)
            T.add(bar * 4 + e * .5, pulse(ff, T.dur(.45), .25) * env(T.dur(.45), d=.08, s=.4), .30)
        for b in range(4):
            T.add(bar * 4 + b, kick(T.dur(.5)), .55 if b % 2 == 0 else 0)
            if b % 2 == 1: T.add(bar * 4 + b, snare(T.dur(.4), rng), .30)
            T.add(bar * 4 + b + .5, hat(T.dur(.2), rng), .12)
            T.add(bar * 4 + b, hat(T.dur(.1), rng, 120), .08)
    mel = [("E4", 1), ("G4", .5), ("A4", 1.5), ("C5", 1), ("A4", 1), ("G4", 1), ("E4", 1), ("D4", 1),
           ("E4", 2), ("G4", 1), ("A4", 1), ("B4", 1.5), ("A4", .5), ("G4", 2),
           ("E4", 1), ("G4", .5), ("A4", 1.5), ("C5", 1), ("D5", 1), ("C5", 1), ("A4", 1), ("G4", 1),
           ("A4", 3), (None, 1)]
    beat = 0
    for rep in range(2):
        b = rep * 32
        for nme, d in mel:
            if nme:
                n = T.dur(d * .95)
                x = pulse(hz(nme), n, .5) * env(n, a=.01, d=.2, s=.5, r=.08)
                x *= 1 + .1 * np.sin(2 * np.pi * 5.5 * np.arange(n) / SR)
                T.add(b + 0, np.zeros(1))
                T.add(b, x, .16 if rep == 0 else .13)
            b += d
    return echo(T.loop(), 268, .35, .3)


# ---- T2 Chip jingle: 3-voice chiptune, 132 bpm -----------------------------
def t2():
    rng = np.random.default_rng(202)
    T = Track(132, 16)
    prog = [("C3", "maj"), ("A2", "min"), ("F2", "maj"), ("G2", "maj")] * 4
    for bar, (r, k) in enumerate(prog):
        cs = chord(r, k)
        for e in range(8):  # arpeggio
            f = cs[e % 3] * 4
            n = T.dur(.5)
            T.add(bar * 4 + e * .5, pulse(f, n, .125) * env(n, d=.12, s=.2), .07)
        for b in range(4):
            n = T.dur(.5)
            T.add(bar * 4 + b, tri(cs[0] * (1 if b % 2 == 0 else 2), n) * env(n, d=.2, s=.7), .32)
            T.add(bar * 4 + b + .5, hat(T.dur(.1), rng, 150), .10)
            if b % 2 == 1: T.add(bar * 4 + b, hat(T.dur(.25), rng, 25), .18)
    mel = "G4 E4 G4 C5 B4 . A4 . | A4 C5 E5 D5 C5 . A4 . | F4 A4 C5 F5 E5 . D5 C5 | D5 . B4 . G4 . . . |" \
          "G4 E4 G4 C5 B4 . A4 . | A4 C5 E5 G5 E5 . C5 . | F5 E5 D5 C5 A4 . C5 . | D5 . E5 . C5 . . . |"
    toks = [t for t in mel.replace("|", " ").split()]
    for rep in range(2):
        for i, tk in enumerate(toks):
            if tk == ".": continue
            j = i + 1; d = .5
            while j < len(toks) and toks[j] == ".": d += .5; j += 1
            n = T.dur(d * .9)
            T.add(rep * 32 + i * .5, pulse(hz(tk), n, .5) * env(n, d=.1, s=.55, r=.04), .12)
    return echo(T.loop(), 340, .3, .2)


# ---- T3 Shop radio lounge: FM e-piano, walking bass, brushes, 92 bpm -------
def t3():
    rng = np.random.default_rng(303)
    T = Track(92, 8)
    prog = [("D3", "m7"), ("G2", "9"), ("C3", "maj7"), ("A2", "7")] * 2
    walk = {"D3": ["D2", "F2", "A2", "C3"], "G2": ["G1", "B1", "D2", "F2"],
            "C3": ["C2", "E2", "G2", "B1"], "A2": ["A1", "C#2", "E2", "G2"]}
    for bar, (r, k) in enumerate(prog):
        cs = chord(r, k)
        for hit in (0, 2.5) if bar % 2 == 0 else (0, 1.5, 3):
            n = T.dur(2.2)
            for i, f in enumerate(cs):
                T.add(bar * 4 + hit + i * .012, fm_ep(f * 2, n), .09)
        for b, nm in enumerate(walk[r]):
            n = T.dur(.95)
            t = np.arange(n) / SR
            x = (np.sin(2 * np.pi * hz(nm) * t) + .3 * np.sin(4 * np.pi * hz(nm) * t)) * np.exp(-t * 3)
            T.add(bar * 4 + b, x * env(n, a=.01, s=1, r=.05), .40)
            T.add(bar * 4 + b, brush(T.dur(.9), rng), .22)
            T.add(bar * 4 + b + .66, brush(T.dur(.3), rng), .10)
            if b % 2 == 1: T.add(bar * 4 + b, hat(T.dur(.3), rng, 40), .07)
    return room(T.loop(), .22)


# ---- T4 Surf twang: plucked guitar w/ tremolo, 60s car-culture, 150 bpm ----
def t4():
    rng = np.random.default_rng(404)
    T = Track(150, 16)
    prog = ["E2", "E2", "A2", "A2", "B2", "A2", "E2", "B2"] * 2
    for bar, r in enumerate(prog):
        f = hz(r)
        for e in range(8):
            ff = f * (1, 1, 2, 1, 1.5, 1, 2, 1.5)[e]
            n = T.dur(.5)
            T.add(bar * 4 + e * .5, ks(ff, n, rng, .994) * env(n, a=.002, d=.05, s=.9, r=.03), .30)
        for b in range(4):
            T.add(bar * 4 + b, kick(T.dur(.4)), .35 if b in (0, 2) else 0)
            if b in (1, 3): T.add(bar * 4 + b, snare(T.dur(.3), rng, 200), .20)
            T.add(bar * 4 + b + .5, hat(T.dur(.15), rng), .08)
    lead = "B3 . E4 G4 B4 . A4 G4 | E4 . . . . . . . | A4 . C#5 . E5 . C#5 A4 | B4 . . . G#4 . . . |" \
           "B3 . E4 G4 B4 . A4 G4 | E4 . . . G4 . A4 . | B4 A4 G#4 F#4 E4 . F#4 . | E4 . . . . . . . |"
    toks = lead.replace("|", " ").split()
    for rep in range(2):
        for i, tk in enumerate(toks):
            if tk == ".": continue
            j = i + 1; d = .5
            while j < len(toks) and toks[j] == ".": d += .5; j += 1
            n = T.dur(d + .3)
            x = ks(hz(tk), n, rng, .9985)
            x *= 1 - .45 * (0.5 + 0.5 * np.sin(2 * np.pi * 7 * np.arange(n) / SR))  # tremolo bar feel
            T.add(rep * 32 + i * .5, x, .26)
    return room(echo(T.loop(), 200, .3, .25), .25)


# ---- T5 Blues shuffle: organ + shuffle bass, 12-bar in A, 96 bpm ----------
def t5():
    rng = np.random.default_rng(505)
    T = Track(96, 12)
    roots = ["A2", "D3", "A2", "A2", "D3", "D3", "A2", "A2", "E3", "D3", "A2", "E3"]
    sw = 2 / 3
    for bar, r in enumerate(roots):
        f = hz(r)
        cs = chord(r, "7")
        for b in range(4):
            for off, g in ((0, 1), (sw, .7)):
                n = T.dur(.3)
                fb = f / 2 * (1, 1.5, 1.68, 1.5)[b] if off == 0 else f / 2 * (1.26, 1.5, 1.68, 1.5)[b]
                t = np.arange(n) / SR
                x = np.sin(2 * np.pi * fb * t) + .4 * np.sin(4 * np.pi * fb * t)
                T.add(bar * 4 + b + off, x * env(n, a=.005, d=.1, s=.6, r=.04), .26 * g)
            T.add(bar * 4 + b, brush(T.dur(.6), rng), .22)
            T.add(bar * 4 + b + sw, hat(T.dur(.12), rng, 80), .09)
            if b % 2 == 1: T.add(bar * 4 + b, snare(T.dur(.25), rng, 170), .16)
            else: T.add(bar * 4 + b, kick(T.dur(.4)), .35)
        n = T.dur(1.8)
        for hit in (0 + sw, 2 + sw):
            x = sum(organ(c * 2, n) for c in cs[1:]) * env(n, a=.02, d=.2, s=.7, r=.2)
            T.add(bar * 4 + hit, x, .06)
    return room(T.loop(), .2)


for name, fn in (("t1_tracker_garage", t1), ("t2_chip_jingle", t2), ("t3_shop_radio", t3),
                 ("t4_surf_twang", t4), ("t5_blues_shuffle", t5)):
    finish(name, fn())
