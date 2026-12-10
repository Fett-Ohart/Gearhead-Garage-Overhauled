"""Quick flat-shaded preview of a converted car (.gltf) from three angles. Usage: python3 -I preview_gltf.py <file.gltf> <out.png>"""
import json, os, struct, sys
import numpy as np
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
g = json.load(open(sys.argv[1])); binp = os.path.join(os.path.dirname(sys.argv[1]), g['buffers'][0]['uri'])
buf = open(binp, 'rb').read()
def acc(i):
    a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]
    n = {'VEC2': 2, 'VEC3': 3}[a['type']]
    return np.frombuffer(buf, '<f4', a['count'] * n, v['byteOffset']).reshape(-1, n)
tris, cols = [], []
for node in g['nodes']:
    for p in g['meshes'][node['mesh']]['primitives']:
        pos = acc(p['attributes']['POSITION'])
        if 'matrix' in node:
            M = np.array(node['matrix']).reshape(4, 4)   # column-major -> rows are columns
            pos = pos @ M[:3, :3] + M[3, :3]
        c = g['materials'][p['material']]['pbrMetallicRoughness']['baseColorFactor'][:3] if 'material' in p else [.7, .7, .7]
        if 'baseColorTexture' in g['materials'][p.get('material', 0)]['pbrMetallicRoughness']:
            c = [.55, .55, .6]
        for t in pos.reshape(-1, 3, 3):
            tris.append(t); cols.append(c)
tris = np.array(tris); light = np.array([0.4, 0.8, 0.45]); light /= np.linalg.norm(light)
n = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0]); n /= (np.linalg.norm(n, axis=1)[:, None] + 1e-9)
shade = 0.35 + 0.65 * np.abs(n @ light)
fc = np.clip(np.array(cols) * shade[:, None], 0, 1)
lo, hi = tris.reshape(-1, 3).min(0), tris.reshape(-1, 3).max(0); mid = (lo + hi) / 2; r = (hi - lo).max() / 2
fig = plt.figure(figsize=(15, 5))
for k, (el, az) in enumerate([(20, -60), (0, -90), (90, -90)]):
    ax = fig.add_subplot(1, 3, k + 1, projection='3d')
    ax.add_collection3d(Poly3DCollection(tris[:, :, [0, 2, 1]], facecolors=fc, edgecolors='none'))
    ax.set_xlim(mid[0] - r, mid[0] + r); ax.set_ylim(mid[2] - r, mid[2] + r); ax.set_zlim(mid[1] - r, mid[1] + r)
    ax.view_init(el, az); ax.set_axis_off()
fig.suptitle(g['scenes'][0]['name']); plt.tight_layout(); plt.savefig(sys.argv[2], dpi=80)
