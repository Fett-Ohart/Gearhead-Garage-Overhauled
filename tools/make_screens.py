"""Build data/ui/screens.json from the buttons pulled out of the game code (data/ui/buttons_extracted.json,
made by tools/extract_ui.py) plus the names and actions below, worked out by looking at each button's art.

Hotspot buttons cut their rectangle out of the screen's UP / DN images; image buttons draw small images.
Button states follow the game: 0 = up (normal), 1 = down (pressed), 2 = disabled (screen's base image).
Actions: "goto:<screen>", "quit", or a name the engine does not handle yet (it logs it).
Usage: python3 -I make_screens.py <buttons_extracted.json> <screens.json>
"""
import json, sys

src, out = sys.argv[1], sys.argv[2]
raw = json.load(open(src))
G = 'gfx/Gfx24/'

# (function, member) -> (screen, id, label, action, group)
NAMES = {
    ('FUN_00414006', 'param_1+0x38'): ('workshop', 'show_condition', 'Show Condition', 'show_condition', None),
    ('FUN_00414006', 'param_1+0x98'): ('workshop', 'put_car_in_lot', 'Put Car In Lot', 'put_car_in_lot', None),
    ('FUN_00414006', 'param_1+0x1b8'): ('workshop', 'get_a_job', 'Get A Job', 'get_a_job', None),
    ('FUN_00414006', 'param_1+0x158'): ('workshop', 'auction_car', 'Auction Car', 'auction_car', None),
    ('FUN_00414006', 'param_1+0xf8'): ('workshop', 'catalog', 'Catalog', 'goto:catalog', None),
    ('FUN_00414b33', 'param_1+0x98'): ('workshop', 'go_carlot', 'Go To Car Lot', 'goto:carlot', None),
    ('FUN_00414b33', 'param_1+0xf8'): ('workshop', 'go_junkyard', 'Go To JunkYard', 'goto:junkyard', None),
    ('FUN_00414b33', 'param_1+0x38'): ('workshop', 'go_auction', 'Go To Auction', 'goto:auction', None),
    ('FUN_00414b33', 'param_1+0x158'): ('workshop', 'exit', 'Exit', 'goto:signin', None),
    ('FUN_004154d0', 'param_1+0x38'): ('workshop', 'view_complete', 'Complete', 'view_complete', 'view'),
    ('FUN_004154d0', 'param_1+0x98'): ('workshop', 'view_engine', 'Engine', 'view_engine', 'view'),
    ('FUN_004154d0', 'param_1+0xf8'): ('workshop', 'view_body', 'Body', 'view_body', 'view'),
    ('FUN_004154d0', 'param_1+0x158'): ('workshop', 'view_running_gear', 'Running Gear', 'view_running_gear', 'view'),
    ('FUN_0041cb1f', 'param_1+0x140'): ('workshop', 'impact_wrench', 'Impact Wrench', 'impact_wrench', None),
    ('FUN_0041cb1f', 'param_1+0x1a0'): ('workshop', 'body_paint', 'Body Paint', 'body_paint', None),
    ('FUN_0041cb1f', 'param_1+0x264'): ('workshop', 'model_in_photo', 'Model in Photo', 'model_in_photo', None),
    ('FUN_0041cb1f', 'param_1+0x2c4'): ('workshop', 'start_engine', 'Start Engine', 'start_engine', None),
    ('FUN_0041b4e1', 'param_1+0xf8'): ('workshop', 'bin_up', 'Parts Bin Up', 'bin_up', None),
    ('FUN_0041b4e1', 'param_1+0x158'): ('workshop', 'bin_down', 'Parts Bin Down', 'bin_down', None),
    ('FUN_0042880b', 'param_1+0x150'): ('carlot', 'back', 'Go Back To WorkShop', 'goto:workshop', None),
    ('FUN_0042880b', 'param_1+0x1b0'): ('carlot', 'prev_car', 'Previous Car', 'prev_car', None),
    ('FUN_0042880b', 'param_1+0x210'): ('carlot', 'next_car', 'Next Car', 'next_car', None),
    ('FUN_0042230a', 'param_1+0x40'): ('catalog', 'back', 'Go Back To WorkShop', 'goto:workshop', None),
    ('FUN_0042230a', 'param_1+0x100'): ('catalog', 'page_back', 'Turn Page Back', 'page_back', None),
    ('FUN_0042230a', 'param_1+0xa0'): ('catalog', 'page_next', 'Turn Page', 'page_next', None),
    ('FUN_00423713', 'param_1+0x158'): ('catalog', 'tab_decals', 'Decals', 'tab_decals', 'tab'),
    ('FUN_00423713', 'param_1+0x38'): ('catalog', 'tab_engine', 'Engine', 'tab_engine', 'tab'),
    ('FUN_00423713', 'param_1+0x98'): ('catalog', 'tab_body', 'Body', 'tab_body', 'tab'),
    ('FUN_00423713', 'param_1+0xf8'): ('catalog', 'tab_running_gear', 'Running Gear', 'tab_running_gear', 'tab'),
    ('FUN_0042bfcb', 'param_1+0x220'): ('junkyard', 'back', 'Go Back To WorkShop', 'goto:workshop', None),
    ('FUN_0042bfcb', 'param_1+0x280'): ('junkyard', 'prev_part', 'Previous Part', 'prev_part', None),
    ('FUN_0042bfcb', 'param_1+0x2e0'): ('junkyard', 'next_part', 'Next Part', 'next_part', None),
    ('FUN_0042bfcb', 'param_1+0x340'): ('junkyard', 'bin_up', 'Purchase Bin Up', 'bin_up', None),
    ('FUN_0042bfcb', 'param_1+0x3a0'): ('junkyard', 'bin_down', 'Purchase Bin Down', 'bin_down', None),
    ('FUN_0042bac8', 'param_1+0x38'): ('junkyard', 'area_engine', 'Engine', 'area_engine', 'area'),
    ('FUN_0042bac8', 'param_1+0x98'): ('junkyard', 'area_body', 'Body', 'area_body', 'area'),
    ('FUN_0042bac8', 'param_1+0xf8'): ('junkyard', 'area_running_gear', 'Running Gear', 'area_running_gear', 'area'),
    ('FUN_00423b6d', 'param_1+0x3c'): ('auction', 'back', 'Go Back To WorkShop', 'goto:workshop', None),
    ('FUN_00423b6d', 'param_1+0x9c'): ('auction', 'place_bid', 'Place Bid at this Asking Price', 'place_bid', None),
    ('FUN_00423b6d', 'param_1+0xfc'): ('auction', 'skip_car', 'Skip Car', 'skip_car', None),
    ('FUN_00459bb7', 'param_1+0x3c'): ('credits', 'back', 'Go Back To Sign In', 'goto:signin', None),
    ('FUN_0043090c', 'extraout_var+0x9c'): ('signin', 'credits', 'Credits', 'goto:credits', None),
    ('FUN_0043090c', 'iVar4+0x3c'): ('signin', 'exit', 'Exit', 'quit', None),
}

SCREENS = {
    'signin': {'background': 'signin.png'},
    'credits': {'background': 'creditsup.png', 'up': 'creditsup.png', 'dn': 'creditsdn.png'},
    'workshop': {'background': 'workshop.png', 'up': 'workshopup.png', 'dn': 'workshopdn.png'},
    'carlot': {'background': 'carlot.png', 'up': 'carlot.png', 'dn': 'carlotdn.png'},
    'catalog': {'background': 'catalog.png', 'up': 'catalogup.png', 'dn': 'catalogdn.png'},
    'junkyard': {'background': 'junkyardup.png', 'up': 'junkyardup.png', 'dn': 'junkyarddn.png'},
    'auction': {'background': 'auction.png', 'up': 'auctionup.png', 'dn': 'auctiondn.png'},
}
# 3D view windows (x, y, w, h): the flat areas of each screen's art where the game draws its 3D scene.
VIEW3D = {
    'workshop': [5, 85, 380, 257],
    'carlot': [83, 97, 465, 288],
    'junkyard': [51, 95, 418, 252],  # the black window above the Purchase Bin
    'auction': [12, 95, 500, 190],   # the dark stage above the seats
}
# 3D backdrop scenes (scenes/<name>/, from Scenes.dat) shown behind the car.
SCENE3D = {
    'carlot': 'carlot',
    'auction': 'auction',  # the stage behind the car (its seats are in the screen art)
    'junkyard': 'jyengine',  # shelves; the engine shelf first, the area buttons switch to jybody / jyrgear
}



def img(name):
    """Overlays/SignIn/CreditsUP.tga -> gfx/Gfx24/overlays/signin/creditsup.png"""
    return G + name.lower().rsplit('.', 1)[0] + '.png'


screens = {k: {kk: G + vv for kk, vv in v.items()} | {'buttons': []} for k, v in SCREENS.items()}
for k, r in VIEW3D.items():
    screens[k]['view3d'] = r
for k, s in SCENE3D.items():
    screens[k]['scene'] = s
    screens[k]['sky'] = 'scenes/clouds.jpg'  # the original draws Scenes\\Clouds.jpg behind every 3D scene
for b in raw:
    key = (b['function'], b['member'])
    if key not in NAMES:
        continue
    scr, bid, label, action, group = NAMES[key]
    e = {'id': bid, 'label': label, 'action': action}
    if group:
        e['group'] = group
    if b['kind'] == 'hotspot':
        e['rect'] = b['rect']
    else:
        e['pos'] = b['pos']
        e['images'] = [img(n) for n in b['images']]
    e['source'] = f"{b['function']} {b['member']}"
    screens[scr]['buttons'].append(e)

# Mechanic rows on the sign-in screen: New / Delete at x 86 / 11 on each of the 10 rows, from y 162 every
# 24 (FUN_004318d7, called from FUN_0043090c). The engine enables them from the saved mechanics.
for row in range(10):
    y = 162 + row * 24
    screens['signin']['buttons'].append({'id': f'new_mechanic_{row}', 'label': 'New', 'action': f'new_mechanic:{row}',
        'pos': [86, y], 'disabled': row > 0,
        'images': [img('Overlays/SignIn/NewUP.tga'), img('Overlays/SignIn/NewDN.tga'), img('Overlays/SignIn/NewDIS.tga')],
        'source': 'FUN_004318d7 this+0x130'})
    screens['signin']['buttons'].append({'id': f'delete_mechanic_{row}', 'label': 'Delete',
        'action': f'delete_mechanic:{row}', 'pos': [11, y], 'disabled': True,
        'images': [img('Overlays/SignIn/DeleteUP.tga'), img('Overlays/SignIn/DeleteDN.tga'), img('Overlays/SignIn/DeleteDIS.tga')],
        'source': 'FUN_004318d7 this+0xd0'})

# Camera (FUN_0041cb1f param_1+0x200): an image button in Body Paint's place (same rect), shown on the
# Complete tab instead of Body Paint. The engine shows / hides the tool buttons per tab (FUN_0041cd57).
screens['workshop']['buttons'].append({'id': 'camera', 'label': 'Camera', 'action': 'camera', 'pos': [401, 165],
    'images': [img('Overlays/CameraUP.tga'), img('Overlays/CameraDN.tga'), img('Overlays/CameraUP.tga')],
    'source': 'FUN_0041cb1f param_1+0x200'})

# Buttons with their own click sound instead of the default button10 (the sound member, button + 0x28, set
# in the screen's set-up function: FUN_004154d0 view tabs, FUN_00414006 / FUN_0041cb1f workshop, FUN_00423713 /
# FUN_0042230a catalog).
S = 'sound/Sound16/'
BUTTON_SOUNDS = {
    ('workshop', 'view_complete'): S + 'lock/lock10.wav',
    ('workshop', 'view_engine'): S + 'klunk/klunk14.wav',
    ('workshop', 'view_body'): S + 'button/button3.wav',
    ('workshop', 'view_running_gear'): S + 'klunk/klunk13.wav',
    ('workshop', 'show_condition'): S + 'misc/condition1.wav',
    ('workshop', 'impact_wrench'): S + 'misc/condition2.wav',
    ('workshop', 'body_paint'): S + 'misc/condition2.wav',
    ('workshop', 'camera'): S + 'misc/condition2.wav',
    ('workshop', 'catalog'): S + 'catalog/catalog13.wav',
    ('catalog', 'tab_engine'): S + 'catalog/catalog9.wav',
    ('catalog', 'tab_body'): S + 'catalog/catalog9.wav',
    ('catalog', 'tab_running_gear'): S + 'catalog/catalog9.wav',
    ('catalog', 'tab_decals'): S + 'catalog/catalog9.wav',
    ('catalog', 'page_next'): S + 'catalog/catalog19.wav',
}
for (scr, bid), snd in BUTTON_SOUNDS.items():
    hit = [b for b in screens[scr]['buttons'] if b['id'] == bid]
    assert len(hit) == 1, (scr, bid)
    hit[0]['sound'] = snd

missing = set(NAMES) - {(b['function'], b['member']) for b in raw}
assert not missing, missing
doc = {'start': 'signin', 'click_sound': 'sound/Sound16/button/button10.wav', 'screens': screens}
json.dump(doc, open(out, 'w'), indent=1)
print(sum(len(s['buttons']) for s in screens.values()), 'buttons on', len(screens), 'screens')
