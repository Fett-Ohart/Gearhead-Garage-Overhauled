"""Random clicks for bug scans: python3 -I tools/monkey_clicks.py SEED COUNT -> a --clicks list that signs in
row 0, then mostly hits real buttons, pop-up box buttons, the 3D view and parts-bin drags."""
import json, random, sys
seed = int(sys.argv[1]); n = int(sys.argv[2])
r = random.Random(seed)
d = json.load(open(__import__('os').path.join(__import__('os').path.dirname(__file__), '..', 'data', 'ui', 'screens.json')))
spots = []
for name, sc in d['screens'].items():
    for b in sc['buttons']:
        if 'rect' in b:
            x1, y1, x2, y2 = b['rect']; spots.append(((x1 + x2) // 2, (y1 + y2) // 2))
        else:
            spots.append((b['pos'][0] + 10, b['pos'][1] + 8))
dialog = [(260, 300), (370, 300), (260, 365), (320, 365), (380, 365), (320, 300)]
c = ['300,172', '1,1', '1,1']
for i in range(n):
    k = r.random()
    if k < 0.45: x, y = r.choice(spots)
    elif k < 0.65: x, y = r.choice(dialog)
    elif k < 0.85: x, y = r.randrange(10, 380), r.randrange(90, 340)
    elif k < 0.93:
        c.append('%d,%d>%d,%d' % (r.randrange(10, 380), r.randrange(372, 470), r.randrange(10, 500), r.randrange(90, 470))); continue
    else: x, y = r.randrange(640), r.randrange(480)
    c.append('%d,%d' % (x, y))
print(';'.join(c))
