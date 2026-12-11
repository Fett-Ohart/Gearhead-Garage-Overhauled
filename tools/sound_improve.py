"""Sound clean-up and classic upscaling for the sound trial (phase 5).
  clean:   gentle spectral noise reduction (noisereduce, stationary hiss taken from the quietest parts)
  classic: 44.1 kHz with a harmonic exciter that adds a quiet, made-up top octave from the existing highs
Usage: python3 -I tools/sound_improve.py <mode: clean|classic|both> <in.wav> <out.wav>
AI upscaling (AudioSR) runs on a GPU PC; its output can be compared with these."""
import sys
import numpy as np
import soundfile as sf
from scipy import signal


def load(path):
    x, sr = sf.read(path, dtype='float32', always_2d=True)
    return x, sr


def clean(x, sr):
    import noisereduce as nr
    out = np.empty_like(x)
    for c in range(x.shape[1]):
        out[:, c] = nr.reduce_noise(y=x[:, c], sr=sr, stationary=True, prop_decrease=0.6, n_fft=1024)
    # Soften clicks: a 3-sample median only where a sample jumps far from both neighbours.
    for c in range(out.shape[1]):
        y = out[:, c]
        med = signal.medfilt(y, 3)
        jump = np.abs(y - med) > 0.25
        y[jump] = med[jump]
    return out


def classic(x, sr, target=44100):
    y = signal.resample_poly(x, target, sr, axis=0).astype('float32')
    nyq_old = sr / 2
    # Highs that exist (top octave of the old range) -> rectify to make harmonics -> keep only above the old limit.
    b, a = signal.butter(4, [nyq_old * 0.5 / (target / 2), nyq_old * 0.98 / (target / 2)], 'band')
    hi = signal.filtfilt(b, a, y, axis=0)
    harm = np.abs(hi) - np.mean(np.abs(hi), axis=0)
    b2, a2 = signal.butter(6, nyq_old * 1.02 / (target / 2), 'high')
    harm = signal.filtfilt(b2, a2, harm, axis=0)
    return y + harm * 0.6, target


def main(mode, src, dst):
    x, sr = load(src)
    if mode in ('clean', 'both'):
        x = clean(x, sr)
    if mode in ('classic', 'both'):
        x, sr = classic(x, sr)
    peak = float(np.max(np.abs(x))) if x.size else 0
    if peak > 0.99:
        x = x * (0.99 / peak)
    sf.write(dst, x, sr, subtype='PCM_16')


if __name__ == '__main__':
    main(*sys.argv[1:4])
