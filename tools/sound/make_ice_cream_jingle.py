"""The ice-cream truck's jingle horn (holiday vehicle V3, holiday thread): three short original tunes, each played on
a music-box chime through a tinny roof loudspeaker, like the trucks that crawl through a neighborhood in July.
Synthesized only (no recordings, no borrowed melodies). Written to data/sound/extra/ice_cream_jingle_a..c.wav, which
build_assets copies into the pack (hd/sound/extra/); main.cpp plays one when the truck starts or drives out.
usage: make_ice_cream_jingle.py [out dir]"""
import os, sys
import numpy as np
import wave
from scipy.signal import butter, sosfilt

SR = 48000
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..', 'data', 'sound', 'extra')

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
    for mult, amp, decay in ((1.0, 1.0, 2.2), (2.0, 0.35, 4.5), (3.01, 0.22, 7.0), (5.43, 0.12, 11.0), (8.9, 0.05, 18.0)):
        x += amp * np.sin(2 * np.pi * f * mult * t + rng.uniform(0, 6.28)) * np.exp(-decay * t)
    x *= 1 - np.exp(-t * 900)                  # a soft pluck, no click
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


def tune(notes, seed):
    rng = np.random.default_rng(seed)
    total = sum(b for _, b in notes) * BEAT + 1.2
    out = np.zeros(int(total * SR))
    t = 0.0
    for n, b in notes:
        if n != '-':
            f = hz(n) * 2 ** (rng.normal(0, 0.004))       # a hair out of tune, like a worn music box
            x = chime(f, b * BEAT, rng) * rng.uniform(0.85, 1.0)
            low = chime(f / 2, b * BEAT, rng) * 0.25         # an octave under, softer (two combs in the box)
            a = int((t + rng.normal(0, 0.004)) * SR)
            a = max(a, 0)
            for y in (x, low):
                k = min(len(y), len(out) - a)
                out[a:a + k] += y[:k]
        t += b * BEAT
    # the roof loudspeaker: band-limited, a little overdriven, a hint of wobble from the truck's old amp
    out = sosfilt(butter(2, [420, 4200], btype='band', fs=SR, output='sos'), out)
    tt = np.arange(len(out)) / SR
    out *= 1 + 0.06 * np.sin(2 * np.pi * 5.2 * tt)
    out = np.tanh(out * 2.2 / max(np.abs(out).max(), 1e-9)) / np.tanh(2.2)
    # a short slapback off the houses across the street
    d = int(0.085 * SR)
    out[d:] += 0.22 * out[:-d]
    fade = int(0.35 * SR)
    out[-fade:] *= np.linspace(1, 0, fade) ** 1.5
    return out / np.abs(out).max() * 0.6                 # about the level of the original beep


def main():
    os.makedirs(OUT, exist_ok=True)
    for i, (k, notes) in enumerate(sorted(TUNES.items())):
        x = (np.clip(tune(notes, 31 + i), -1, 1) * 32767).astype('<i2')
        with wave.open(os.path.join(OUT, f'ice_cream_jingle_{k}.wav'), 'wb') as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(x.tobytes())
        print('ice_cream_jingle_' + k)


if __name__ == '__main__':
    main()
