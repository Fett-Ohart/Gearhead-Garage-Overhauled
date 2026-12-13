"""Random clicks for bug scans: python3 -I tools/monkey_clicks.py SEED COUNT -> a --clicks list that signs in
row 0, then mostly hits real buttons, pop-up box buttons, the 3D view and parts-bin drags.
Add "menu" as a third argument to also press Esc and hit the Esc menu and settings panel."""
import json, random, sys
seed = int(sys.argv[1]); n = int(sys.argv[2]); menu = len(sys.argv) > 3 and sys.argv[3] == 'menu'
r = random.Random(seed)
d = json.load(open(__import__('os').path.join(__import__('os').path.dirname(__file__), '..', 'data', 'ui', 'screens.json')))
spots = []
for name, sc in d['screens'].items():
    for b in sc['buttons']:
        if 'rect' in b:
            x1, y1, x2, y2 = b['rect']; spots.append(((x1 + x2) // 2, (y1 + y2) // 2))
        else:
            spots.append((b['pos'][0] + 10, b['pos'][1] + 8))
spots += [(320, 462), (574, 453)]  # Enhanced: For Sale on the lot, Inspect at the auction
dialog = [(260, 300), (370, 300), (260, 365), (320, 365), (380, 365), (320, 300)]
c = ['300,172', '1,1', '1,1']
# Esc menu buttons (both looks) and settings panel arrows/values and OK.
menu_spots = [(320, 211), (320, 247), (320, 245), (320, 249), (492, 77)]
for row in range(14):  # settings panel rows (panel at y 61)
    menu_spots += [(327, 110 + 19 * row), (410, 110 + 19 * row)]
menu_spots += [(320, 394)]
for row in range(8):   # Changes list lines, its scroll arrows
    menu_spots += [(250, 110 + 19 * row)]
menu_spots += [(473, 110), (473, 243)]
# Garage Records page: its bookmarks, photos, page arrows (and the Records menu button).
menu_spots += [(150, 63), (274, 63), (398, 63), (150, 140), (320, 140), (490, 140), (320, 280), (220, 357), (420, 357), (320, 287)]
# Shop Manual (M key): chapter tabs, TURN PAGE, Find, Back, Mark Page, Close, page rows, the picture and clip.
menu_spots += [(33, 175), (33, 285), (33, 395), (607, 175), (607, 285), (607, 395), (82, 442), (554, 442),
               (285, 461), (396, 461), (480, 461), (415, 64), (150, 150), (150, 200), (400, 250), (180, 330), (440, 300)]
for i in range(n):
    if menu and r.random() < 0.25:
        if r.random() < 0.3: c.append('key:' + r.choice(['Escape', 'Escape', 'Up', 'Down', 'Left', 'Right', 'Return', 'R', 'Tab', 'M', 'M', 'PageDown']))
        else: c.append('%d,%d' % r.choice(menu_spots))
        continue
    k = r.random()
    if k < 0.45: x, y = r.choice(spots)
    elif k < 0.65: x, y = r.choice(dialog)
    elif k < 0.85: x, y = r.randrange(10, 380), r.randrange(90, 340)
    elif k < 0.93:
        c.append('%d,%d>%d,%d' % (r.randrange(10, 380), r.randrange(372, 470), r.randrange(10, 500), r.randrange(90, 470))); continue
    else: x, y = r.randrange(640), r.randrange(480)
    c.append('%d,%d' % (x, y))
print(';'.join(c))
