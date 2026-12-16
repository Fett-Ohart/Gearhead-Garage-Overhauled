"""Checks a car MAKE CAR wrote (userdata/custom/cars/<car>/): every bolt sits on its own part's surface, no part
floats (each part's box touches another part or the body shell), and the stock / aftermarket tally.
Usage: python3 -I check_car.py <car folder> [<car folder> ...]"""
import json
import os
import struct
import sys

import numpy as np


def load_gltf(folder):
    name = os.path.basename(os.path.normpath(folder))
    g = json.load(open(os.path.join(folder, name + ".gltf")))
    binp = open(os.path.join(folder, name + ".bin"), "rb").read()
    out = {}
    for node in g["nodes"]:
        if "mesh" not in node:
            continue
        mesh = g["meshes"][node["mesh"]]
        for prim in mesh["primitives"]:
            acc = g["accessors"][prim["attributes"]["POSITION"]]
            bv = g["bufferViews"][acc["bufferView"]]
            off = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
            n = acc["count"]
            pos = np.frombuffer(binp, dtype=np.float32, count=n * 3, offset=off).reshape(-1, 3)
            if "indices" in prim:
                ia = g["accessors"][prim["indices"]]
                ibv = g["bufferViews"][ia["bufferView"]]
                dt = {5123: np.uint16, 5125: np.uint32}[ia["componentType"]]
                idx = np.frombuffer(binp, dtype=dt, count=ia["count"], offset=ibv.get("byteOffset", 0) + ia.get("byteOffset", 0))
                tris = pos[idx].reshape(-1, 3, 3)
            else:
                tris = pos.reshape(-1, 3, 3)
            m = node.get("matrix")
            if m:
                M = np.array(m, dtype=np.float64).reshape(4, 4).T
                t = tris.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]
                tris = t.reshape(-1, 3, 3)
            out.setdefault(node.get("name", ""), []).append(tris.astype(np.float64))
    return {k: np.concatenate(v) for k, v in out.items()}


def dist_point_tris(q, T):
    a, b, c = T[:, 0], T[:, 1], T[:, 2]
    n = np.cross(b - a, c - a)
    n = n / (np.linalg.norm(n, axis=1)[:, None] + 1e-12)
    d = np.einsum("td,td->t", q - a, n)
    p = q - d[:, None] * n
    ins = (np.einsum("td,td->t", np.cross(b - a, p - a), n) >= 0) & (np.einsum("td,td->t", np.cross(c - b, p - b), n) >= 0) & \
          (np.einsum("td,td->t", np.cross(a - c, p - c), n) >= 0)

    def seg(u, v):
        uv = v - u
        t = np.clip(np.einsum("td,td->t", q - u, uv) / (np.einsum("td,td->t", uv, uv) + 1e-12), 0, 1)
        return np.linalg.norm(q - (u + t[:, None] * uv), axis=1)
    dist = np.where(ins, np.abs(d), np.minimum(np.minimum(seg(a, b), seg(b, c)), seg(c, a)))
    return float(dist.min())


def nearest_on_tris(q, T):
    """(closest point on the triangles T to q, that triangle's unit normal)."""
    a, b, c = T[:, 0], T[:, 1], T[:, 2]
    n = np.cross(b - a, c - a)
    n = n / (np.linalg.norm(n, axis=1)[:, None] + 1e-12)
    d = np.einsum("td,td->t", q - a, n)
    p = q - d[:, None] * n
    ins = (np.einsum("td,td->t", np.cross(b - a, p - a), n) >= 0) & (np.einsum("td,td->t", np.cross(c - b, p - b), n) >= 0) & \
          (np.einsum("td,td->t", np.cross(a - c, p - c), n) >= 0)
    best, bi, bd = None, -1, np.inf
    cand = np.where(ins, np.abs(d), np.inf)
    i = int(np.argmin(cand))
    if np.isfinite(cand[i]):
        best, bi, bd = p[i], i, cand[i]
    for u, v in ((a, b), (b, c), (c, a)):
        uv = v - u
        t = np.clip(np.einsum("td,td->t", q - u, uv) / (np.einsum("td,td->t", uv, uv) + 1e-12), 0, 1)
        e = u + t[:, None] * uv
        dd = np.linalg.norm(q - e, axis=1)
        j = int(np.argmin(dd))
        if dd[j] < bd:
            best, bi, bd = e[j], j, dd[j]
    return best, n[bi]


def snap_made(folder, reach=15.0, tol=0.9):
    """After MAKE CAR: a bolt a little off its part's made mesh (rounded edges, a round piece's real curve) moves onto
    the nearest point of it, 0.3 out (the model-side snap fixes the big misses first). Bolts farther than reach stay (a real placement bug: check() reports it).
    Rewrites car.json; returns how many moved."""
    meshes = load_gltf(folder)
    path = os.path.join(folder, "car.json")
    car = json.load(open(path))
    moved = 0
    for rec in car["parts"]:
        r = {e["tag"]: e["value"] for e in rec["record"] if e["tag"] != 313}
        T = meshes.get(r.get(304))
        if T is None:
            continue
        for e in rec["record"]:
            if e["tag"] != 313:
                continue
            q = np.array(e["value"]["floats"], float)
            d = dist_point_tris(q, T)
            if tol < d <= reach:
                p, n = nearest_on_tris(q, T)
                if np.dot(q - p, n) < 0:
                    n = -n
                e["value"]["floats"] = [round(float(v), 2) for v in p + n * 0.3]
                moved += 1
    if moved:
        json.dump(car, open(path, "w"), indent=1)
    return moved


def check(folder, quiet=False):
    meshes = load_gltf(folder)
    car = json.load(open(os.path.join(folder, "car.json")))
    problems = []
    stock = custom = sbolts = cbolts = 0
    boxes = {k: (v.reshape(-1, 3).min(0), v.reshape(-1, 3).max(0)) for k, v in meshes.items()}
    parts = []
    for rec in car["parts"]:
        r = {e["tag"]: e["value"] for e in rec["record"] if e["tag"] != 313}
        bolts = [e["value"]["floats"] for e in rec["record"] if e["tag"] == 313]
        name, mesh, cust = r[301], r[304], bool(r[302])
        parts.append((name, mesh, cust))
        if cust:
            custom += 1
            cbolts += len(bolts)
        else:
            stock += 1
            sbolts += len(bolts)
        T = meshes.get(mesh)
        if T is None:
            problems.append(f"{name}: no mesh {mesh}")
            continue
        for b in bolts:
            d = dist_point_tris(np.array(b, float), T)
            if d > 1.2:
                problems.append(f"{name}: bolt {b} is {d:.1f} off its part")
    # floating: a part's box must touch (within 1.5) the box of another part or the shell, and then a real surface
    for name, mesh, cust in parts:
        lo, hi = boxes[mesh]
        touching = False
        for other, (olo, ohi) in boxes.items():
            if other == mesh:
                continue
            if np.all(lo - 1.5 <= ohi) and np.all(olo - 1.5 <= hi):
                # surfaces near: some vertex of this part within 2 of the other's triangles (sampled)
                if near(meshes[mesh], meshes[other], lo, hi, olo, ohi):
                    touching = True
                    break
        if not touching:
            problems.append(f"{name}: floats (touches nothing)")
    problems += rules_check(car)
    tris = sum(len(v) for v in meshes.values())
    if not quiet:
        print(f"{car['name']}: {tris} triangles, stock {stock} parts / {sbolts} bolts, aftermarket {custom} parts / {cbolts} bolts")
        for p in problems:
            print("  PROBLEM", p)
    return dict(name=car["name"], tris=tris, stock=stock, sbolts=sbolts, custom=custom, cbolts=cbolts, problems=problems)


def rules_check(car):
    """The workshop rules as autocar.cpp runs them: the stock car fills, every part comes off, and every
    aftermarket part goes on once what it swaps with is off."""
    P = {}
    for rec in car["parts"]:
        r = {e["tag"]: e["value"] for e in rec["record"] if e["tag"] != 313}
        ints = lambda v: v.get("ints", []) if isinstance(v, dict) else []
        P[r[300]] = dict(name=r[301], custom=bool(r[302]), attach=ints(r[307]), remove=ints(r[308]), mutex=r[309] or 0,
                         amea=bool(r.get(310)))
    out = []

    def conflict(fit, i):
        return [f for f in fit if P[f]["mutex"] & P[i]["mutex"]] if P[i]["mutex"] else []

    def met(fit, i, d):
        # PD_AMEA (tag 310): an attach dependency is also met by a fitted part sharing its mutex bits (a wheel on the
        # stock brake or on the big brake that swaps it)
        return d in fit or (P[i]["amea"] and P[d]["mutex"] and any(P[f]["mutex"] & P[d]["mutex"] for f in fit))

    def can_attach(fit, i):
        return i not in fit and not conflict(fit, i) and all(met(fit, i, d) for d in P[i]["attach"])

    def blockers(fit, i):
        b = [d for d in P[i]["remove"] if d in fit]
        for d in P[i]["remove"]:
            b += [c for c in conflict(fit, d) if c not in b]
        return b

    def remove(fit, i, depth=0):
        if i not in fit:
            return True
        if depth > 60:
            return False
        for b in blockers(fit, i):
            if b != i and not remove(fit, b, depth + 1):
                return False
        if blockers(fit, i):
            return False
        # parts that need this one fitted come off first too (they'd be left hanging)
        fit.discard(i)
        return True
    def put_on(fit, i, depth=0):
        # a part that needs another aftermarket part (Raised Nose Cone on the Raised Front Fuse, Santa's boosters
        # on the Super Sled) goes on after that one: clear what clashes, fit the chain under it, then the part
        if i in fit:
            return True
        if depth > 60 or not all(remove(fit, c) for c in list(conflict(fit, i))):
            return False
        for d in P[i]["attach"]:
            if not met(fit, i, d) and not put_on(fit, d, depth + 1):
                return False
        if not can_attach(fit, i):
            return False
        fit.add(i)
        return True
    fit = set()
    added = True
    while added:
        added = False
        for i, p in P.items():
            if not p["custom"] and can_attach(fit, i):
                fit.add(i)
                added = True
    for i, p in P.items():
        if not p["custom"] and i not in fit:
            out.append(f"{p['name']}: not on the stock car (rules)")
    stock = set(fit)
    for i, p in P.items():
        if not p["custom"] and not remove(set(stock), i):
            out.append(f"{p['name']}: can't be taken off (rules)")
        if p["custom"] and not put_on(set(stock), i):
            out.append(f"{p['name']}: can't be fitted (rules)")
    return out


def near(A, B, lo, hi, olo, ohi, tol=2.0):
    """Some point of A's surface within tol of B's (vertices and triangle centers, both ways)."""
    for X, Y, ylo, yhi in ((A, B, olo, ohi), (B, A, lo, hi)):
        P = np.concatenate([X.reshape(-1, 3), X.mean(1)])
        P = P[(P >= ylo - tol).all(1) & (P <= yhi + tol).all(1)]
        if len(P) == 0:
            continue
        Yb = Y.reshape(-1, 3)
        Ty = Y[((Y.max(1) >= P.min(0) - tol).all(1)) & ((Y.min(1) <= P.max(0) + tol).all(1))]
        if len(Ty) == 0:
            continue
        for q in P[:: max(1, len(P) // 300)]:
            if dist_point_tris(q, Ty) <= tol:
                return True
    return False


def inside(p, lo, hi):
    return bool(np.all(p >= lo) and np.all(p <= hi))


if __name__ == "__main__":
    bad = 0
    for f in sys.argv[1:]:
        bad += len(check(f)["problems"])
    sys.exit(1 if bad else 0)
