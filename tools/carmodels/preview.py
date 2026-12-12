"""Quick preview pictures of model-creator files (same shapes as src/modeler.cpp), flat-shaded, painter's order.
Usage: python3 -I preview.py out.png model.json [model.json ...]"""
import json
import math
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

PAINT = (0.62, 0.10, 0.10)


def rot(p):
    ax, ay, az = (math.radians(a) for a in p["rot"])
    cx, sx, cy, sy, cz, sz = math.cos(ax), math.sin(ax), math.cos(ay), math.sin(ay), math.cos(az), math.sin(az)
    Rx = np.array([[1, 0, 0], [0, cx, -sx], [0, sx, cx]])
    Ry = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]])
    Rz = np.array([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]])
    return Ry @ Rx @ Rz


def box():
    h = 0.5
    q = [[(h, -h, -h), (h, h, -h), (h, h, h), (h, -h, h)], [(-h, -h, h), (-h, h, h), (-h, h, -h), (-h, -h, -h)],
         [(-h, h, -h), (-h, h, h), (h, h, h), (h, h, -h)], [(-h, -h, h), (-h, -h, -h), (h, -h, -h), (h, -h, h)],
         [(-h, -h, h), (h, -h, h), (h, h, h), (-h, h, h)], [(h, -h, -h), (-h, -h, -h), (-h, h, -h), (h, h, -h)]]
    return q


def wedge():
    h = 0.5
    return [[(-h, -h, h), (-h, h, h), (-h, h, -h), (-h, -h, -h)], [(-h, -h, h), (-h, -h, -h), (h, -h, -h), (h, -h, h)],
            [(-h, h, -h), (-h, h, h), (h, -h, h), (h, -h, -h)], [(-h, -h, h), (h, -h, h), (-h, h, h)],
            [(-h, -h, -h), (-h, h, -h), (h, -h, -h)]]


def cyl(axis, r=0.5, ln=1.0, seg=20, side=True):
    h = ln / 2
    P = (lambda a, t: (math.cos(a) * r, t, math.sin(a) * r)) if axis == 1 else (lambda a, t: (math.cos(a) * r, math.sin(a) * r, t))
    polys = []
    if side:
        for i in range(seg):
            a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
            polys.append([P(a0, -h), P(a1, -h), P(a1, h), P(a0, h)])
    polys.append([P(2 * math.pi * i / seg, h) for i in range(seg)])
    polys.append([P(2 * math.pi * i / seg, -h) for i in range(seg)])
    return polys


def ball(seg=12, rings=8):
    polys = []
    for j in range(rings):
        for i in range(seg):
            def P(i, j):
                th, ph = math.pi * j / rings, 2 * math.pi * i / seg
                return (0.5 * math.sin(th) * math.cos(ph), 0.5 * math.cos(th), 0.5 * math.sin(th) * math.sin(ph))
            polys.append([P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1)])
    return polys


def piece_polys(p):
    shape = p["shape"]
    col = PAINT if p["paint"] else tuple(p["color"])
    out = []
    if shape == "Box": parts = [(box(), col)]
    elif shape == "Wedge": parts = [(wedge(), col)]
    elif shape == "Round": parts = [(cyl(1), col)]
    elif shape == "Ball": parts = [(ball(), col)]
    else:
        hub = (0.78, 0.78, 0.80) if (not p["paint"] and abs(p["color"][0] - 0.7) < 1e-3 and abs(p["color"][1] - 0.7) < 1e-3) else col
        parts = [(cyl(2, seg=24), (0.09, 0.09, 0.10)), (cyl(2, 0.3, 1.04, 16, False), hub)]
    R = rot(p)
    S = np.array(p["size"])
    T = np.array(p["pos"])
    for polys, c in parts:
        for poly in polys:
            v = np.array(poly) * S
            out.append(((R @ v.T).T + T, c, p["finish"]))
    return out


def render(doc, yaw, pitch=22, size=(520, 330), scale=1.25):
    polys = []
    for p in doc["pieces"]:
        polys += piece_polys(p)
    ya, pa = math.radians(yaw), math.radians(pitch)
    Ry = np.array([[math.cos(ya), 0, math.sin(ya)], [0, 1, 0], [-math.sin(ya), 0, math.cos(ya)]])
    Rx = np.array([[1, 0, 0], [0, math.cos(pa), -math.sin(pa)], [0, math.sin(pa), math.cos(pa)]])
    V = Rx @ Ry
    light = np.array([0.4, 0.8, 0.45]); light /= np.linalg.norm(light)
    Wd, Hd = size[0] * 2, size[1] * 2  # 2x supersampling
    color = np.zeros((Hd, Wd, 3)); color[:] = (236, 238, 246)
    depth = np.full((Hd, Wd), -1e9)
    cx, cy = Wd / 2, Hd * 0.58
    k = scale * 2
    for pts, c, fin in polys:
        if len(pts) < 3: continue
        cam = (V @ np.asarray(pts).T).T
        sx = cx + cam[:, 0] * k
        sy = cy - cam[:, 1] * k
        for t in range(1, len(pts) - 1):
            i0, i1, i2 = 0, t, t + 1
            n = np.cross(pts[i1] - pts[i0], pts[i2] - pts[i0])
            ln = np.linalg.norm(n)
            if ln < 1e-9: continue
            n = n / ln
            shade = 0.42 + 0.58 * abs(float(n @ light))
            col = np.clip(np.array(c) * shade * 255 * (1.08 if fin == 4 else 1), 0, 255)
            x = np.array([sx[i0], sx[i1], sx[i2]]); y = np.array([sy[i0], sy[i1], sy[i2]]); z = np.array([cam[i0, 2], cam[i1, 2], cam[i2, 2]])
            x0, x1 = int(max(0, np.floor(x.min()))), int(min(Wd - 1, np.ceil(x.max())))
            y0, y1 = int(max(0, np.floor(y.min()))), int(min(Hd - 1, np.ceil(y.max())))
            if x1 < x0 or y1 < y0: continue
            area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
            if abs(area) < 1e-6: continue
            X, Y = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
            w0 = ((x[1] - X) * (y[2] - Y) - (x[2] - X) * (y[1] - Y)) / area
            w1 = ((x[2] - X) * (y[0] - Y) - (x[0] - X) * (y[2] - Y)) / area
            w2 = 1 - w0 - w1
            inside = (w0 >= -1e-4) & (w1 >= -1e-4) & (w2 >= -1e-4)
            zz = w0 * z[0] + w1 * z[1] + w2 * z[2]
            sub = depth[y0:y1 + 1, x0:x1 + 1]
            m = inside & (zz > sub + 1e-3)
            sub[m] = zz[m]
            color[y0:y1 + 1, x0:x1 + 1][m] = col
    img = Image.fromarray(color.astype(np.uint8)).resize(size, Image.LANCZOS)
    return img


if __name__ == "__main__":
    out = sys.argv[1]
    docs = [json.load(open(f)) for f in sys.argv[2:]]
    W, H = 520, 330
    sheet = Image.new("RGB", (2 * W, len(docs) * (H + 26)), (255, 255, 255))
    d = ImageDraw.Draw(sheet)
    for i, doc in enumerate(docs):
        y = i * (H + 26)
        d.text((10, y + 6), doc["name"] + f"  ({len(doc['pieces'])} pieces)", fill=(20, 20, 30))
        sheet.paste(render(doc, -35), (0, y + 24))
        sheet.paste(render(doc, 145), (W, y + 24))
    sheet.save(out)
