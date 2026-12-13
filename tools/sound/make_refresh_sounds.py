"""Sound refresh (Enhanced mode): variety takes, new-feature and ambience sounds.

All cut from real CC0 recordings (Freesound HQ previews, listed in data/sound/SOURCES.md), except the starter
clicks, which are synthesized. Usage:
    python3 make_refresh_sounds.py <source dir with <freesound id>.wav, 48 kHz mono> <out dir, e.g. data/sound>
Writes <out>/<dir>/<name>.wav: 16-bit mono WAV, 48 kHz. Levels follow the game's own sounds (loudest 300 ms
RMS): engine starts -6 dBFS like carstart.wav, no-starts like false1/false2, variety takes like the sound
they stand in for. tools/build_assets.py copies <out> to the pack's hd/sound/, so they play in Enhanced only.
"""
import os
import sys

import numpy as np
import noisereduce as nr
import soundfile as sf
from scipy.signal import butter, sosfilt

SR = 48000
SRC, OUT = sys.argv[1], sys.argv[2]
ONLY = set(sys.argv[3:])


def load(i):
    x, sr = sf.read(os.path.join(SRC, f"{i}.wav"))
    assert sr == SR, i
    return x


def cut(i, a, b=None):
    x = load(i) if not isinstance(i, np.ndarray) else i
    return x[int(a * SR):(int(b * SR) if b is not None else None)].copy()


def onset(i, dur, pre=0.02, start=0.0):
    """dur seconds from the first moment the sound rises within 24 dB of its peak (after start)."""
    x = cut(i, start)
    w = int(0.01 * SR)
    r = np.sqrt(np.convolve(x ** 2, np.ones(w) / w, "same"))
    k = int(np.argmax(r > r.max() * 10 ** (-24 / 20)))
    a = max(0, k - int(pre * SR))
    return x[a:a + int(dur * SR)].copy()


def splice(parts, xf=0.25):
    out = parts[0]
    n = int(xf * SR)
    t = np.linspace(0, np.pi / 2, n)
    for p in parts[1:]:
        out = np.concatenate([out[:-n], out[-n:] * np.cos(t) + p[:n] * np.sin(t), p[n:]])
    return out


def denoise(x, noise=None, amount=0.75):
    return nr.reduce_noise(y=x, sr=SR, y_noise=noise, stationary=noise is not None, prop_decrease=amount)


def lowpass(x, hz, order=2):
    return sosfilt(butter(order, hz / (SR / 2), output="sos"), x)


def loud300(x):
    win = int(0.3 * SR)
    if len(x) <= win:
        return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)
    c = np.concatenate([[0], np.cumsum(x ** 2)])
    return 10 * np.log10(((c[win:] - c[:-win]) / win).max() + 1e-12)


def limit(x, lim=0.89):
    k = lim * 0.7
    y = x.copy()
    o = np.abs(x) > k
    y[o] = np.sign(x[o]) * (k + (lim - k) * np.tanh((np.abs(x[o]) - k) / (lim - k)))
    return y


def finish(x, level, fade_in=0.03, fade_out=0.5, top=9000):
    x = sosfilt(butter(2, 30 / (SR / 2), "high", output="sos"), x)
    x = lowpass(x, top, 1)
    fi, fo = int(fade_in * SR), min(int(fade_out * SR), len(x) // 2)
    x[:fi] *= np.linspace(0, 1, fi)
    x[-fo:] *= np.linspace(1, 0, fo) ** 1.5
    for _ in range(5):
        x = limit(x * 10 ** ((level - loud300(x)) / 20))
    return x


def click(seed, n_clicks=1, gap=0.07):
    """Starter solenoid: a dull metal tick with a short ring (synth; no clean CC0 recording found)."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int((0.25 + gap * n_clicks) * SR))
    for k in range(n_clicks):
        n = int(0.12 * SR)
        t = np.arange(n) / SR
        env = np.exp(-t * (60 + 20 * rng.random()))
        tone = sum(np.sin(2 * np.pi * f * (1 + 0.01 * rng.standard_normal()) * t) * a
                   for f, a in ((380, 1.0), (1130, 0.5), (2450, 0.25)))
        body = (tone + 0.8 * rng.standard_normal(n) * np.exp(-t * 300)) * env * (0.7 + 0.3 * rng.random())
        a = int((0.01 + k * gap * (0.8 + 0.4 * rng.random())) * SR)
        out[a:a + n] += body[:len(out) - a]
    return lowpass(out, 5000)


# name -> (level dBFS, fade_out s, recipe)
E = -6.0  # engine starts, like carstart.wav (-5.5)
R = {}
def add(path, level, fn, fade_out=0.5, fade_in=0.03, top=9000):
    R[path] = (level, fade_out, fade_in, top, fn)




# Engine starts moved to tools/sound/make_group_starts.py (one retune of the game's own start per group,
# Fett 2026-12-12) and make_santa_charm.py (sleigh).

# Round 3 (Fett, 2026-12-12 late): the variety takes and extras in data/sound were then cleaned and tone-matched
# by match_takes.py and make_round3_extras.py; run those after this script.

# --- C: variety takes (play now and then instead of the original; level of the original's Enhanced version) ---
add("variety/ratchet23_a", -17.2, lambda: cut(386327, 0.0, 0.45), 0.08, 0.004)
add("variety/ratchet23_b", -17.2, lambda: cut(386319, 0.0, 0.5), 0.08, 0.004)
add("variety/ratchet24_a", -16.6, lambda: cut(644986, 0.0, 0.75), 0.08, 0.004)
add("variety/ratchet24_b", -16.6, lambda: cut(386315, 0.0, 0.6), 0.08, 0.004)
add("variety/klunk13_a", -19.4, lambda: onset(512475, 0.6), 0.15, 0.002)
add("variety/klunk13_b", -19.4, lambda: onset(96137, 0.5), 0.15, 0.002)
add("variety/klunk14_a", -18.3, lambda: onset(94129, 0.4), 0.1, 0.002)
add("variety/footstep1_a", -45.8, lambda: cut(531692, 1.15, 1.65), 0.1, 0.005)
add("variety/footstep1_b", -45.8, lambda: cut(531692, 2.15, 2.65), 0.1, 0.005)
add("variety/cashreg_a", -18.6, lambda: cut(584168, 1.4, 3.6), 0.4, 0.005)
add("variety/rattle12_a", -19.5, lambda: onset(418487, 0.7), 0.15, 0.002)
add("variety/rattle12_b", -19.5, lambda: onset(59323, 0.7), 0.15, 0.002)

# --- F: more life in the car lot (variety for the crows and passing cars) and the workshop ---
add("variety/crow1_a", -21.8, lambda: onset(75162, 4.0), 0.4)
add("variety/crow1_b", -21.8, lambda: onset(56234, 4.5), 0.4)
add("variety/crow2_a", -21.8, lambda: onset(66763, 2.1), 0.3)
add("variety/crow2_b", -23.0, lambda: onset(361470, 0.45), 0.1, 0.005)
add("variety/cardepart_a", -26.0, lambda: cut(171447, 0.0, 5.4), 1.0, 0.8)
add("variety/cardepart_b", -26.0, lambda: cut(465397, 0.0, 9.9), 1.5, 1.0)
add("variety/cardepart_c", -26.0, lambda: cut(237337, 2.0, 11.0), 1.5, 1.0)
W = -36.0  # workshop: far away, under the music
add("ambient/workshop_a", W, lambda: lowpass(onset(54545, 4.0), 3500), 0.8, 0.2)         # a dog down the road
add("ambient/workshop_b", W, lambda: lowpass(onset(581478, 2.5), 3500), 0.6, 0.1)        # dogs, far off
add("ambient/workshop_c", W - 2, lambda: lowpass(onset(182502, 4.5), 6000), 0.8, 0.3)    # birds outside
add("ambient/workshop_d", W, lambda: lowpass(cut(553150, 1.3, 4.4), 3500), 0.8, 0.4)       # a horn down the street

# --- E: sounds for new features ---
add("extra/achievement", -20.0, lambda: onset(465381, 2.2), 0.6, 0.003)                  # the old gas station bell: ding-ding
add("extra/modeler_add", -24.0, lambda: onset(94130, 0.3), 0.08, 0.002)                  # a piece clunks into place
add("extra/gavel_a", -18.0, lambda: onset(618138, 0.7), 0.3, 0.002)                     # auction: the hammer falls
add("extra/gavel_b", -18.0, lambda: onset(618138, 0.7, start=0.6), 0.3, 0.002)
add("extra/sold_bell", -22.0, lambda: onset(486090, 1.5, start=6.9), 0.6, 0.003)        # auction: a bell for "sold"
add("extra/bid_paddle", -28.0, lambda: onset(566188, 0.45), 0.1, 0.003)                  # auction: a bidder lifts a card
add("extra/modeler_remove", -26.0, lambda: onset(706840, 0.5), 0.15, 0.002)              # a piece comes off
add("variety/zipper5_a", -20.6, lambda: onset(618541, 1.1), 0.25, 0.01)                   # sticker peeled and pressed on (beside zipper5)


# Short like the original's sounds (Fett, 2026-12-12): carstart.wav is 5 s, false1.wav 1.6 s, most others under 1 s.
MAXLEN = [("engine/sleigh_start", 2.5), ("engine/hybrid", 2.5), ("_start_", 5.0), ("_rough_", 5.0), ("_false_", 1.8),
          ("variety/cashreg", 1.8), ("variety/crow", 3.5), ("ambient/", 3.0), ("extra/achievement", 1.5)]


def main():
    for path, (level, fo, fi, top, fn) in R.items():
        if ONLY and not any(o in path for o in ONLY):
            continue
        x = fn()
        cap = next((c for k, c in MAXLEN if k in path), None)
        if cap and len(x) > cap * SR:
            x, fo = x[:int(cap * SR)], max(fo, 0.5 if cap >= 3 else 0.25)
        x = finish(x, level, fi, fo, top)
        dst = os.path.join(OUT, path + ".wav")
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        sf.write(dst, np.clip(x, -1, 1), SR, subtype="PCM_16")
        print(f"{path:32} {len(x) / SR:5.2f}s loud300 {loud300(x):6.1f} peak {20 * np.log10(np.abs(x).max() + 1e-12):5.1f}")


if __name__ == "__main__":
    main()
