"""Place sounds (N6, Fett's gap-check pick 2026-12-13): quiet background beds and rare one-shots per place, in the
original's sparse style. Beds are seamless loops (the tail crossfaded into the head) far under the action, like the
lot's own field1 (-51 dB RMS). One-shots are short and far off. All CC0 Freesound, cleaned and darkened so they sit
with the game's own sounds.
usage: make_place_sounds.py <freesound wav dir> <out dir>   (writes <out>/place/*.wav)
"""
import os, sys
import numpy as np, soundfile as sf, noisereduce as nr
from scipy.signal import butter, sosfilt
SR = 48000
SRC, OUT = sys.argv[1:3]
lp = lambda x, f: sosfilt(butter(2, f / (SR / 2), output="sos"), x)
hp = lambda x, f: sosfilt(butter(2, f / (SR / 2), "high", output="sos"), x)


def cut(i, a, b): return sf.read(os.path.join(SRC, f"{i}.wav"))[0][int(a * SR):int(b * SR)].copy()
def rms(x): return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)
def loud300(x):
    w = min(int(.3 * SR), len(x)); c = np.concatenate([[0], np.cumsum(x ** 2)])
    return 10 * np.log10(((c[w:] - c[:-w]) / w).max() + 1e-12)
def clean(x, p=0.7): return nr.reduce_noise(y=x, sr=SR, stationary=True, prop_decrease=p)
def fade(x, fi=0.01, fo=0.3):
    x = x.copy(); a, b = int(fi * SR), min(int(fo * SR), len(x) // 2)
    if a: x[:a] *= np.linspace(0, 1, a) ** 1.5
    if b: x[-b:] *= np.linspace(1, 0, b) ** 1.5
    return x
def peaksafe(x):
    p = np.abs(x).max(); return x * (0.84 / p) if p > 0.84 else x


def bed(seg, length, db, xf=1.5):
    """A seamless loop of `length` s from seg (needs length + xf s): the tail runs into the head."""
    n, m = int(length * SR), int(xf * SR)
    out = seg[:n].copy(); t = np.linspace(0, np.pi / 2, m)
    out[:m] = seg[:m] * np.sin(t) + seg[n:n + m] * np.cos(t)
    return peaksafe(out * 10 ** ((db - rms(out)) / 20))


def shot(x, db, fi=0.01, fo=0.3):
    return peaksafe(fade(x, fi, fo) * 10 ** ((db - loud300(fade(x, fi, fo))) / 20))


def far(x, top=3000, low=120): return lp(hp(clean(x), low), top)


def write(name, x):
    p = os.path.join(OUT, "place", name + ".wav"); os.makedirs(os.path.dirname(p), exist_ok=True)
    sf.write(p, np.clip(x, -1, 1), SR, subtype="PCM_16")
    print(f"{name:26} {len(x)/SR:5.2f}s rms {rms(x):6.1f} loud300 {loud300(x):6.1f}")


if __name__ == "__main__":
    # --- beds (loops) ---
    # rain on the shop roof (Fett 12-14: the first was hail-like; softer, steadier takes, he picks one; option A ships)
    write("bed_workshop_rain", bed(lp(clean(cut(451152, 4, 16), 0.3), 5000), 10, -47))
    write("opt/workshop_rain_b", bed(lp(clean(cut(429081, 10, 22), 0.4), 5000), 10, -47))
    write("opt/workshop_rain_c", bed(lp(clean(cut(107187, 20, 32), 0.3), 4500), 10, -47))
    write("bed_truckyard_road", bed(far(cut(208502, 3, 15), 3000, 60), 10, -52))           # the highway past the truck stop
    write("bed_lot_rain", bed(lp(clean(cut(555321, 6, 18), 0.4), 7000), 10, -47))         # light rain on the lot
    write("bed_lot_night", bed(lp(hp(cut(746365, 5, 17), 200), 7000), 10, -50))           # crickets after dark
    write("bed_junkyard", bed(lp(hp(cut(726314, 1, 13), 80), 4000), 10, -50))             # a light wind over the yard
    write("bed_truckyard", bed(far(cut(637514, 2, 14), 2500, 50), 10, -47))               # a big diesel idling far off
    # --- one-shots ---
    write("junkyard_a", shot(far(cut(54545, 0.35, 1.9)), -31))            # a dog behind the fence
    write("junkyard_b", shot(far(cut(189219, 1.85, 3.6), 5000), -30))     # the chain-link fence rattles
    write("junkyard_c", shot(far(cut(805902, 0.0, 2.0), 4000), -30))      # metal dropped on a pile
    write("junkyard_d", shot(far(cut(805905, 0.0, 2.3), 4000), -30))
    write("junkyard_e", shot(far(cut(529698, 30, 33.5), 2500), -32, 0.4, 0.8))   # the magnet crane at work
    write("auction_a", shot(lp(clean(cut(537150, 0.0, 1.2)), 5000), -39, 0.005, 0.2))  # a cough in the seats
    write("auction_b", shot(lp(clean(cut(565866, 0.2, 0.95)), 5000), -40, 0.005, 0.15))
    write("auction_c", shot(lp(clean(cut(590157, 0.0, 2.0)), 5000), -40, 0.02, 0.3))   # a chair creaks
    write("auction_d", shot(lp(clean(cut(590167, 0.0, 1.9)), 5000), -40, 0.02, 0.3))
    write("lotnight_a", shot(far(cut(784609, 0.0, 2.9), 4000, 150), -32, 0.05, 0.4))   # an owl
    write("truckyard_a", shot(far(cut(504865, 0.0, 3.0), 6000, 80), -28, 0.005, 0.8))  # air brakes
    # the truck stop (Fett 12-14: the whole set now, before the Truck Yard screen lands)
    write("truckyard_b", shot(far(cut(545032, 3.0, 8.5), 4000, 60), -34, 0.3, 1.5))      # a reefer unit kicks on
    write("truckyard_c", shot(far(cut(523413, 0.0, 3.4), 3500, 300), -36, 0.01, 0.5))    # a truck backing up
    write("truckyard_d", shot(far(cut(396492, 4.5, 6.8), 5000, 100), -34, 0.01, 0.4))    # the fuel nozzle clunks back
    write("truckyard_e", shot(lp(hp(clean(cut(52194, 21.0, 25.5)), 400), 2200), -40, 0.05, 0.6))  # a CB radio murmur
    write("truckyard_f", shot(far(cut(361823, 0.0, 2.34), 5000, 80), -31, 0.005, 0.2))   # a cab door shuts
    write("truckyard_g", shot(far(cut(451935, 2.5, 9.0), 3000, 50), -31, 0.2, 1.5))      # a rig pulls out
    write("holiday_christmas_a", shot(far(cut(802078, 4.0, 10.0), 4000, 200), -36, 0.5, 1.5))  # church bells far off
    # fireworks far off (Fett 12-14: no howling whistles, every take different): small pops, no whistles
    write("holiday_fireworks_a", shot(far(cut(453131, 4.0, 8.0), 2200, 80), -34, 0.02, 0.8))
    write("holiday_fireworks_b", shot(far(cut(453131, 25.0, 29.5), 2200, 80), -34, 0.02, 0.8))
    write("holiday_fireworks_c", shot(far(cut(453131, 62.0, 66.0), 2200, 80), -34, 0.02, 0.8))
    write("holiday_fireworks_d", shot(far(cut(434225, 3.0, 6.5), 2200, 80), -34, 0.02, 0.8))
