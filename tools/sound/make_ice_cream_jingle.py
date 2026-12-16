"""The ice-cream truck's jingle horn (holiday vehicle V3, holiday thread): three short original tunes on a music-box
chime, a glockenspiel or a steam calliope through a tinny roof loudspeaker, like the trucks that crawl through a neighborhood in July.
Synthesized only (no recordings, no borrowed melodies). Written to data/sound/extra/ice_cream_jingle_a..h.wav (the SHIP takes), which
build_assets copies into the pack (hd/sound/extra/); main.cpp plays one when the truck starts or drives out.
usage: make_ice_cream_jingle.py [out dir] [--all]   (--all: every voice for the listening page)"""
import os, sys
import numpy as np
import wave
from scipy.signal import butter, sosfilt

SR = 48000
OUT = sys.argv[1] if len(sys.argv) > 1 and not sys.argv[1].startswith('--') else os.path.join(os.path.dirname(__file__), '..', '..', 'data', 'sound', 'extra')

# note names to semitones from A4
NAMES = {'C': -9, 'D': -7, 'E': -5, 'F': -4, 'G': -2, 'A': 0, 'B': 2}


def hz(n):
    """'C5', 'F#4', 'Bb4' -> Hz."""
    s = NAMES[n[0]] + (1 if '#' in n else -1 if 'b' in n[1:] else 0)
    return 440.0 * 2 ** ((s + 12 * (int(n[-1]) - 4)) / 12)


def chime(f, dur, rng):
    """A music-box tine: bright attack, inharmonic partials that die fast, a long ringing fundamental."""
    t = np.arange(int((dur + 0.9) * SR)) / SR
    x = np.zeros_like(t)
    for mult, amp, decay in ((1.0, 1.0, 2.2), (2.0, 0.35, 4.5), (3.01, 0.22, 7.0), (5.43, 0.04, 14.0)):
        x += amp * np.sin(2 * np.pi * f * mult * t + rng.uniform(0, 6.28)) * np.exp(-decay * t)
    x *= 1 - np.exp(-t * 300)                  # a soft pluck, no click
    return x


# three original little tunes: (note, beats); "-" is a rest. 0.19 s a beat, a sing-song July feel
TUNES = {
    'a': [('G4', 1), ('C5', 1), ('E5', 1), ('C5', 1), ('D5', 1), ('B4', 1), ('G4', 2), ('A4', 1), ('C5', 1), ('F5', 1),
          ('E5', 1), ('D5', 1), ('B4', 1), ('C5', 3)],
    'b': [('E5', 1), ('E5', 1), ('G5', 1), ('E5', 1), ('C5', 1), ('D5', 1), ('E5', 2), ('-', 1), ('D5', 1), ('D5', 1),
          ('F5', 1), ('D5', 1), ('B4', 1), ('G4', 1), ('C5', 3)],
    'c': [('C5', 1), ('G4', 1), ('A4', 1), ('B4', 1), ('C5', 1), ('E5', 1), ('D5', 2), ('C5', 1), ('A4', 1), ('B4', 1),
          ('G4', 1), ('F4', 1), ('A4', 1), ('G4', 1), ('C5', 3)],
}
BEAT = 0.19


def glock(f, dur, rng):
    """A clean glockenspiel bar: bright, short, almost pure."""
    t = np.arange(int((dur + 0.7) * SR)) / SR
    x = np.sin(2 * np.pi * f * t) * np.exp(-3.0 * t) + 0.3 * np.sin(2 * np.pi * f * 2.76 * t) * np.exp(-9 * t)
    return x * (1 - np.exp(-t * 1500))


def vibes(f, dur, rng):
    """A vibraphone: soft mallet, a slow motor tremolo."""
    t = np.arange(int((dur + 1.0) * SR)) / SR
    x = (np.sin(2 * np.pi * f * t) + 0.18 * np.sin(2 * np.pi * f * 4.0 * t) * np.exp(-6 * t)) * np.exp(-1.4 * t)
    return x * (1 + 0.35 * np.sin(2 * np.pi * 6.0 * t)) * (1 - np.exp(-t * 400))


def calliope(f, dur, rng):
    """A steam calliope pipe: held for the note, breathy, wide vibrato."""
    n = int((dur * 0.92 + 0.06) * SR)
    t = np.arange(n) / SR
    ph = 2 * np.pi * f * t + 0.9 * np.sin(2 * np.pi * 6.5 * t) * 0.012 * f / 6.5
    x = np.sin(ph) + 0.45 * np.sin(2 * ph) + 0.25 * np.sin(3 * ph) + 0.12 * np.sin(5 * ph)
    x += rng.normal(0, 0.015, n)
    env = np.minimum(1, t / 0.025) * np.minimum(1, (t[-1] - t + 1e-9) / 0.05)
    return x * env * 0.7


def chip(f, dur, rng):
    """An 8-bit square wave, the arcade take."""
    n = int(dur * 0.85 * SR)
    t = np.arange(n) / SR
    x = np.tanh(2.5 * np.sin(2 * np.pi * f * t)) * 0.5   # a rounded square, not a buzz
    return x * np.minimum(1, (t[-1] - t + 1e-9) / 0.02)


VOICES = {'musicbox': chime, 'glock': glock, 'vibes': vibes, 'calliope': calliope, 'chip': chip, 'worn': chime,
          'sleigh': chime}


def tune(notes, seed, voice='musicbox'):
    rng = np.random.default_rng(seed)
    play = VOICES[voice]
    total = sum(b for _, b in notes) * BEAT + 1.2
    out = np.zeros(int(total * SR))
    t = 0.0
    for n, b in notes:
        if n != '-':
            f = hz(n) * 2 ** (rng.normal(0, 0.004))       # a hair out of tune, like a worn music box
            if voice == 'worn':
                f *= 2 ** (rng.normal(0, 0.02))               # a tired music box, badly out of tune
            x = play(f, b * BEAT, rng) * rng.uniform(0.85, 1.0)
            low = play(f / 2, b * BEAT, rng) * (0.25 if voice in ('musicbox', 'worn', 'sleigh') else 0)
            a = int((t + rng.normal(0, 0.004)) * SR)
            a = max(a, 0)
            for y in (x, low):
                k = min(len(y), len(out) - a)
                out[a:a + k] += y[:k]
        t += b * BEAT
    tt = np.arange(len(out)) / SR
    if voice == 'sleigh':  # (quieter bells)                                 # sleigh bells shaken on every beat (the Christmas take)
        for i in range(int(sum(b for _, b in notes))):
            a = int(i * BEAT * SR)
            n = int(0.16 * SR)
            k = min(n, len(out) - a)
            nz = rng.normal(0, 1, n) * np.exp(-np.arange(n) / SR * 30)
            nz = sosfilt(butter(2, [5000, 11000], btype='band', fs=SR, output='sos'), nz)
            out[a:a + k] += nz[:k] * (0.15 if i % 2 == 0 else 0.09)
    # the roof loudspeaker: band-limited, a little overdriven, a hint of wobble from the truck's old amp
    # (Fett: the first takes were very loud and harsh) a gentle speaker: barely any drive, the top rolled off
    drive = {'worn': 1.2}.get(voice, 0.5)
    band = [450, 2600] if voice == 'worn' else [250, 3000]
    out = sosfilt(butter(2, band, btype='band', fs=SR, output='sos'), out)
    wob = 0.18 if voice == 'worn' else 0.06
    out *= 1 + wob * np.sin(2 * np.pi * (1.3 if voice == 'worn' else 5.2) * tt)
    out = np.tanh(out * drive / max(np.abs(out).max(), 1e-9)) / np.tanh(drive)
    if voice == 'worn':                                   # crackle from a cracked speaker cone
        out += (rng.random(len(out)) < 0.0004) * rng.normal(0, 0.05, len(out))
    # a short slapback off the houses across the street
    d = int(0.085 * SR)
    out[d:] += 0.22 * out[:-d]
    fade = int(0.35 * SR)
    out[-fade:] *= np.linspace(1, 0, fade) ** 1.5
    out = sosfilt(butter(2, 3500, fs=SR, output='sos'), out)   # one more soft roll-off
    return level(out, LOUD)


LOUD = -26.0   # loudest 300 ms, dBFS: a little under the other new-feature sounds (sold bell -22, achievement -24)


def level(x, db):
    w = int(0.3 * SR)
    c = np.concatenate([[0], np.cumsum(x ** 2)])
    now = 10 * np.log10(((c[w:] - c[:-w]) / w).max() + 1e-12)
    x = x * 10 ** ((db - now) / 20)
    return np.clip(x, -0.5, 0.5)


def write(path, x):
    x = (np.clip(x, -1, 1) * 32767).astype('<i2')
    with wave.open(path, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(x.tobytes())


# the takes the game plays, in order a..h (Fett's Keep picks on the listening page, Dec 16)
SHIP = [('musicbox', 'a'), ('musicbox', 'b'), ('musicbox', 'c'), ('glock', 'b'), ('glock', 'c'),
        ('calliope', 'a'), ('calliope', 'b'), ('calliope', 'c')]


def main():
    os.makedirs(OUT, exist_ok=True)
    seed = {k: 31 + i for i, k in enumerate(sorted(TUNES))}
    if '--all' in sys.argv:   # every voice x tune, for the listening page: <out>/<voice>_<tune>.wav
        takes = [(v, k, f'{v}_{k}') for v in VOICES for k in sorted(TUNES)]
    else:
        takes = [(v, k, 'ice_cream_jingle_' + 'abcdefgh'[i]) for i, (v, k) in enumerate(SHIP)]
    for voice, k, name in takes:
        write(os.path.join(OUT, name + '.wav'), tune(TUNES[k], seed[k], voice))
        print(name)


if __name__ == '__main__':
    main()
