"""Model Creator starters for tractors (the NEW list's "Tractor: Row-crop", "Utility", "Garden" and "Puller" rows),
stock machines with no upgrades, written as data/kinds/tractor*.model.json.
Run: python3 -I tractor_starters.py <data/kinds dir>"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tractorkit as T  # noqa: E402

GRAY = (0.58, 0.60, 0.60)


def rowcrop():
    m = T.tractor("Row-crop", front="narrow")
    T.tractor_rules(m)
    return m


def utility():
    m = T.tractor("Utility", front="wide", paint=GRAY, engine_color=GRAY, rim_color=(0.85, 0.2, 0.1), axr=-42, axf=72, Rr=38, wr=15,
                  rim_r=24, Rf=19, wf=7, rim_f=10, track_r=44, track_f=36, hood_top=74, hood_w=13, hood_x0=6, hood_x1=94, nose="square",
                  seat_y=80, fenders="small", side_panels=False, lugs=16)
    T.tractor_rules(m)
    return m


def garden():
    m = T.tractor("Garden", front="wide", paint=(0.95, 0.95, 0.92), engine_color=(0.20, 0.20, 0.21), rim_color=(0.95, 0.78, 0.12),
                  nose="square", stack=False, side_panels=True, fenders="small", lugs=22, Rr=38, wr=20, rim_r=20, track_r=46,
                  sound="scooter")
    T.scale_model(m, 0.52)
    T.tractor_rules(m)
    return m


def puller():
    m = T.tractor("Puller", front="wide", engine_color=(0.12, 0.12, 0.13), rim_color=(0.12, 0.12, 0.13), fenders="small", lugs=12,
                  pull=True, Rr=50, wr=24, rim_r=31, track_r=56, sound="v8_classic")
    T.up_front_weights(m, 8)
    T.up_pull_hitch(m)
    T.tractor_rules(m)
    return m


def starters():
    return {"tractor.model.json": rowcrop(), "tractor_utility.model.json": utility(), "tractor_garden.model.json": garden(),
            "tractor_puller.model.json": puller()}


if __name__ == "__main__":
    out = sys.argv[1]
    for f, m in starters().items():
        m.save(os.path.join(out, f))
        print(f, len(m.pieces), "pieces", len(m.rules), "parts")
