#!/usr/bin/env python3
# Achievement badges (Enhanced): round medals in the game's dialog colors, a rim by tier (bronze, silver, gold,
# Legend) and a dark mark in the middle. Writes gfx/badges/<id>.png (40x40, earned), <id>_off.png (gray, not yet
# earned), secret.png (??? for secret ones), and 4x copies under hd/ for the upscaled art.
# Usage: python3 tools/make_badges.py <out dir>
import math, os, sys
from PIL import Image, ImageDraw, ImageFont
S = 16; W = 40
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
COND = BOLD
root = sys.argv[1]
out = os.path.join(root, 'gfx', 'badges'); hd = os.path.join(root, 'hd', 'gfx', 'badges')
os.makedirs(out, exist_ok=True); os.makedirs(hd, exist_ok=True)
INK = (40, 30, 10)
RIMS = [((176, 106, 42), (226, 160, 92)), ((150, 150, 160), (226, 226, 234)), ((214, 160, 24), (255, 226, 110)),
        ((178, 34, 20), (255, 196, 60))]
# id: mark (text, or a drawing name), tier. Order and ids match src/achievements.cpp.
BADGES = [
    ('first_wrench', 'wrench', 0), ('open_for_business', '10', 0), ('regulars', '50', 1), ('lifer', '250', 2),
    ('grease_monkey', '⚙', 1), ('bolt_counter', 'bolt', 2), ('say_cheese', 'camera', 0), ('photo_wall', 'photos', 1),
    ('handy_now', '★', 0), ('expert_hands', '★★', 1), ('mekada', '♛', 2), ('chapter_one', 'I', 1),
    ('back_for_more', 'II', 0), ('barn_red', 'barn', 1), ('picketts_favourite', '♥', 1), ('pit_crew_legend', '⚑', 2),
    ('santas_helper', '❄', 1), ('every_last_job', '✔', 2), ('first_flip', '⇅', 0), ('five_figures', '10K', 0),
    ('six_figures', '100K', 2), ('big_spender', '$', 1), ('top_dollar', '♦', 1), ('auction_hawk', 'gavel', 1),
    ('bargain_hunter', '½', 0), ('full_lot', '12', 2), ('collector', '5', 1), ('one_of_each', '14', 2),
    ('junkyard_dog', '⚒', 1), ('barn_find', '♻', 1), ('like_new', '✦', 1), ('ground_up', '▲', 2),
    ('hoarder', '▦', 1), ('fresh_coat', 'drop', 0), ('two_tone', '◐', 0), ('finishing_school', '✺', 1),
    ('rainbow', 'rainbow', 1), ('rare_colours', '◆', 2), ('sticker_book', '✿', 1), ('rat_rod', '☠', 0),
    ('special_guest', '☆', 0), ('all_the_specials', '✪', 2), ('above_and_beyond', '✓', 0), ('clean_sheet', '✓10', 2),
    ('ahead_of_schedule', '»', 1), ('reward_car', 'key', 0), ('lucky_break', '☘', 1), ('designer', '✎', 0),
    ('model_maker', '✂', 1), ('road_test', '⚐', 1), ('private_seller', 'SOLD', 0), ('new_kid', '☺', 0), ('read_the_manual', '⚠', 0),
    ('night_owl', '☾', 0), ('doom_driver', '☢', 1), ('open_wheel', '◎', 1),
    ('first_bike_job', 'bike', 0), ('bare_frame_bike', 'frame', 2), ('loud_pipes', 'pipes', 0), ('two_wheel_collector', '5B', 1),
    ('track_day', 'flag', 1), ('kick_start', 'kick', 0), ('sidecar_sweethearts', '♥♥', 1), ('two_wheel_legend', 'III', 2),
    ('breaker_one_nine', '1-9', 0), ('road_trip_ready', 'RV', 1), ('best_of_show', 'cup', 1), ('home_on_the_road', 'mug', 1),
    ('king_of_the_road', 'V', 2),
    ('familiar_faces', 'faces', 1), ('turnaround', 'turn', 1), ('rush_hour', 'watch', 1), ('the_usual', 'mug', 0),
    ('finders_keepers', 'glass', 1), ('hard_bargain', 'tag', 1), ('word_of_mouth', 'talk', 0), ('holiday_spirit', 'gift', 1),
    ('know_everybody', 'book', 2), ('legends_mechanic', 'cup', 2), ('shafted_by_santa', 'IOU', 1),
    ('every_holiday', 'cal', 2),
    ('mud_season', 'splat', 0), ('pull_starter', 'pull', 0), ('kart_kid', 'kart', 1), ('beach_ready', 'sun', 1),
    ('winch_hero', 'hook', 0), ('trail_fleet', '4', 1), ('six_wheels', '6x4', 1), ('mud_season_champion', 'IV', 2),
    ('first_pull', 'hp', 0), ('three_hundred_club', '300', 1), ('big_rig_regular', '18', 1), ('every_wheel', '◎', 1),
    ('room_to_grow', '+1', 0), ('four_bay_garage', '4B', 2), ('clean_sweep', '12', 1), ('big_score', '$$$', 1), ('money_pit', '-$', 0),
    ('swap_meet', '⇄', 1), ('fair_trade', '$$', 0), ('phoenix', 'flame', 2), ('thanks_for_everything', '☺', 2),
    ('swap_meet', '⇄', 1), ('fair_trade', '$$', 0), ('phoenix', 'flame', 2),
    ('scavenger', '25', 1), ('crusher_fodder', 'hook', 0), ('knuckle_buster', '10', 1), ('rare_find', '◆', 1),
    ('show_and_shine', 'SHOW', 0), ('blue_ribbon', '1st', 1), ('grand_champion', 'cup', 1), ('trophy_case', '10', 2),
    ('show_sweep', '★★★', 2), ('judges_pet', '95', 1),
    ('good_ear', '♫', 0), ('master_diagnostician', 'Dx', 2), ('not_fooled', '?!', 1), ('root_cause', '↯', 1),
    ('no_comebacks', '25', 2), ('sherlock', '?', 2),
    ('full_spectrum', '27', 1), ('graveyard_shift', '☾', 1),  # paint badges that had no art yet
    ('plowed_ahead', 'barn', 0), ('field_day', '10T', 1), ('rain_check', '☂', 1), ('rusty_gold', 'key', 0),
    ('old_iron', 'OLD', 1), ('full_pull', 'FULL', 2), ('old_friend', '♥', 2), ('mower_madness', '#7', 1),  # farm tractors
    ('took_a_chance', 'GO', 1), ('family', 'FAM', 2),  # shop growth N10: rare hires
    ('absentee_owner', 'AWAY', 1), ('good_judge', '16', 1), ('caught_red_handed', '$?', 0),  # extra shops
    ('legend', '♛', 3),
]

def k(v): return v * S * W / 100.0  # 100-unit box -> canvas pixels

def medal(rim, disc, ink):
    im = Image.new('RGBA', (W * S, W * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    def circ(r, fill): d.ellipse([k(50 - r), k(50 - r), k(50 + r), k(50 + r)], fill=fill)
    circ(49, INK)
    dark, light = rim
    for i in range(24):  # rim shading: light top-left to dark bottom-right
        t = i / 23; c = tuple(int(light[j] * (1 - t) + dark[j] * t) for j in range(3))
        r = 46 - i * 0.12; off = (t - 0.5) * 3
        d.ellipse([k(50 - r + off), k(50 - r + off), k(50 + r + off), k(50 + r + off)], fill=c)
    circ(38, INK)
    dd, dl = disc
    for i in range(16):
        t = i / 15; c = tuple(int(dl[j] * (1 - t) + dd[j] * t) for j in range(3)); r = 36.5 - i * 0.9
        d.ellipse([k(50 - r - 2 + t * 2), k(50 - r - 2 + t * 2), k(50 + r - 2 + t * 2), k(50 + r - 2 + t * 2)], fill=c)
    return im, d

def text_mark(d, s, ink):
    size = {1: 46, 2: 34, 3: 26}.get(len(s), 21)
    f = ImageFont.truetype(COND if len(s) > 2 else BOLD, int(k(size)))
    bb = d.textbbox((0, 0), s, font=f)
    x = (W * S - (bb[2] - bb[0])) / 2 - bb[0]; y = (W * S - (bb[3] - bb[1])) / 2 - bb[1]
    d.text((x, y), s, font=f, fill=ink)

def draw_mark(d, m, ink):
    P = lambda pts: [(k(x), k(y)) for x, y in pts]
    if m == 'wrench':
        d.line(P([(34, 66), (62, 38)]), fill=ink, width=int(k(9)))
        d.ellipse([k(55), k(25), k(75), k(45)], fill=ink); d.polygon(P([(62, 26), (70, 34), (78, 26), (70, 22)]), fill=(0, 0, 0, 0))
        d.ellipse([k(27), k(59), k(39), k(71)], fill=ink)
    elif m == 'bolt':
        d.polygon(P([(50, 26), (70, 38), (70, 62), (50, 74), (30, 62), (30, 38)]), fill=ink)
        d.ellipse([k(42), k(42), k(58), k(58)], fill=(0, 0, 0, 0))
    elif m == 'camera':
        d.rounded_rectangle([k(28), k(38), k(72), k(68)], radius=k(4), fill=ink); d.rectangle([k(40), k(32), k(56), k(40)], fill=ink)
        return 'lens'
    elif m == 'photos':
        d.rectangle([k(34), k(30), k(70), k(58)], outline=ink, width=int(k(5)))
        d.rectangle([k(28), k(40), k(64), k(70)], fill=ink)
    elif m == 'barn':
        d.polygon(P([(28, 46), (50, 28), (72, 46), (72, 72), (28, 72)]), fill=ink)
        d.rectangle([k(42), k(52), k(58), k(72)], fill=(0, 0, 0, 0))
    elif m == 'gavel':
        d.line(P([(32, 68), (56, 44)]), fill=ink, width=int(k(7)))
        d.polygon(P([(48, 28), (70, 50), (62, 58), (40, 36)]), fill=ink); d.rectangle([k(28), k(70), k(56), k(75)], fill=ink)
    elif m == 'drop':
        d.polygon(P([(50, 24), (66, 52), (34, 52)]), fill=ink); d.ellipse([k(33), k(40), k(67), k(74)], fill=ink)
    elif m == 'rainbow':
        for r, w in ((24, 5), (16, 5), (8, 5)):
            d.arc([k(50 - r), k(58 - r), k(50 + r), k(58 + r)], 180, 360, fill=ink, width=int(k(w)))
    elif m == 'key':
        d.ellipse([k(26), k(36), k(48), k(58)], fill=ink); d.ellipse([k(32), k(42), k(42), k(52)], fill=(0, 0, 0, 0))
        d.rectangle([k(46), k(44), k(74), k(50)], fill=ink); d.rectangle([k(64), k(50), k(68), k(58)], fill=ink)
        d.rectangle([k(70), k(50), k(74), k(56)], fill=ink)
    elif m == 'bike':
        for x in (34, 66):
            d.ellipse([k(x - 13), k(46), k(x + 13), k(72)], outline=ink, width=int(k(5)))
        d.line(P([(34, 59), (46, 46), (60, 46), (66, 59)]), fill=ink, width=int(k(5))); d.line(P([(60, 46), (63, 34)]), fill=ink, width=int(k(5)))
    elif m == 'frame':
        d.line(P([(32, 66), (44, 40), (66, 40), (70, 66), (50, 66), (44, 40)]), fill=ink, width=int(k(5)))
        d.line(P([(66, 40), (70, 30)]), fill=ink, width=int(k(5)))
    elif m == 'pipes':
        for y in (40, 56):
            d.line(P([(28, y), (64, y - 6)]), fill=ink, width=int(k(7))); d.polygon(P([(62, y - 11), (74, y - 13), (74, y + 1), (62, y - 1)]), fill=ink)
    elif m == 'flag':
        d.rectangle([k(32), k(28), k(36), k(74)], fill=ink)
        for i in range(4):
            for j in range(3):
                if (i + j) % 2 == 0: d.rectangle([k(36 + i * 8), k(28 + j * 8), k(44 + i * 8), k(36 + j * 8)], fill=ink)
        d.rectangle([k(36), k(28), k(68), k(52)], outline=ink, width=int(k(2)))
    elif m == 'kick':
        d.line(P([(40, 30), (40, 54), (64, 70)]), fill=ink, width=int(k(7))); d.rectangle([k(60), k(66), k(74), k(74)], fill=ink)
        d.ellipse([k(32), k(24), k(48), k(40)], fill=ink)
    elif m == 'flame':  # Phoenix: a flame rising with spread wings
        d.polygon(P([(50, 20), (60, 38), (64, 54), (58, 70), (50, 76), (42, 70), (36, 54), (40, 38)]), fill=ink)
        d.polygon(P([(42, 52), (24, 36), (28, 50), (20, 46), (30, 62), (40, 64)]), fill=ink)
        d.polygon(P([(58, 52), (76, 36), (72, 50), (80, 46), (70, 62), (60, 64)]), fill=ink)
        d.polygon(P([(50, 44), (55, 56), (50, 68), (45, 56)]), fill=(0, 0, 0, 0))
    elif m == 'splat':
        pts = []
        for i in range(18):
            a = 2 * math.pi * i / 18; r = 22 if i % 2 == 0 else 13
            pts.append((50 + r * math.cos(a), 50 + r * math.sin(a)))
        d.polygon(P(pts), fill=ink)
        for x, y, r in ((74, 30, 3), (26, 70, 3.5), (72, 70, 2.5)): d.ellipse([k(x - r), k(y - r), k(x + r), k(y + r)], fill=ink)
    elif m == 'pull':
        d.ellipse([k(28), k(40), k(56), k(68)], outline=ink, width=int(k(6))); d.ellipse([k(38), k(50), k(46), k(58)], fill=ink)
        d.line(P([(42, 54), (62, 36), (68, 30)]), fill=ink, width=int(k(3))); d.rounded_rectangle([k(62), k(22), k(78), k(30)], radius=k(3), fill=ink)
    elif m == 'kart':
        for x in (32, 68): d.ellipse([k(x - 9), k(56), k(x + 9), k(74)], fill=ink)
        d.line(P([(24, 58), (76, 58)]), fill=ink, width=int(k(5))); d.rectangle([k(42), k(42), k(56), k(58)], fill=ink)
        d.ellipse([k(44), k(28), k(56), k(40)], fill=ink); d.line(P([(58, 46), (66, 40)]), fill=ink, width=int(k(3)))
    elif m == 'sun':
        d.ellipse([k(38), k(38), k(62), k(62)], fill=ink)
        for i in range(10):
            a = 2 * math.pi * i / 10
            d.line(P([(50 + 17 * math.cos(a), 50 + 17 * math.sin(a)), (50 + 25 * math.cos(a), 50 + 25 * math.sin(a))]), fill=ink, width=int(k(4)))
    elif m == 'hook':
        d.rectangle([k(46), k(24), k(54), k(46)], fill=ink); d.ellipse([k(43), k(20), k(57), k(32)], outline=ink, width=int(k(3)))
        d.arc([k(36), k(40), k(64), k(70)], 0, 200, fill=ink, width=int(k(7))); d.polygon(P([(64, 55), (70, 44), (58, 47)]), fill=ink)
    elif m == 'faces':
        for x, y, r in ((38, 44, 9), (62, 44, 9)):
            d.ellipse([k(x - r), k(y - r), k(x + r), k(y + r)], fill=ink)
            d.chord([k(x - 15), k(y + 12), k(x + 15), k(y + 40)], 180, 360, fill=ink)
    elif m == 'turn':
        d.arc([k(28), k(28), k(72), k(72)], 200, 520 - 40, fill=ink, width=int(k(7)))
        d.polygon(P([(62, 24), (76, 36), (60, 42)]), fill=ink)
    elif m == 'watch':
        d.ellipse([k(28), k(32), k(72), k(76)], outline=ink, width=int(k(6))); d.rectangle([k(45), k(22), k(55), k(30)], fill=ink)
        d.line(P([(50, 54), (50, 40)]), fill=ink, width=int(k(5))); d.line(P([(50, 54), (60, 60)]), fill=ink, width=int(k(5)))
    elif m == 'mug':
        d.rectangle([k(30), k(38), k(60), k(72)], fill=ink); d.arc([k(52), k(44), k(72), k(64)], 270, 90, fill=ink, width=int(k(5)))
        for x in (38, 50):
            d.arc([k(x - 4), k(22), k(x + 4), k(34)], 90, 270, fill=ink, width=int(k(3)))
    elif m == 'glass':
        d.ellipse([k(28), k(28), k(60), k(60)], outline=ink, width=int(k(7))); d.line(P([(56, 56), (72, 72)]), fill=ink, width=int(k(9)))
    elif m == 'tag':
        d.polygon(P([(28, 50), (46, 30), (72, 30), (72, 70), (46, 70)]), fill=ink); d.ellipse([k(36), k(46), k(44), k(54)], fill=(0, 0, 0, 0))
    elif m == 'talk':
        d.rounded_rectangle([k(26), k(30), k(70), k(60)], radius=k(9), fill=ink); d.polygon(P([(36, 56), (34, 72), (48, 58)]), fill=ink)
        for x in (38, 48, 58):
            d.ellipse([k(x - 3), k(42), k(x + 3), k(48)], fill=(0, 0, 0, 0))
    elif m == 'cal':  # a calendar page with a star on it
        d.rectangle([k(28), k(30), k(72), k(72)], fill=ink); d.rectangle([k(32), k(42), k(68), k(68)], fill=(0, 0, 0, 0))
        for x in (38, 62):
            d.rectangle([k(x - 3), k(24), k(x + 3), k(36)], fill=ink)
        pts = [(50 + (10 if i % 2 == 0 else 4.2) * math.sin(i * math.pi / 5), 55 - (10 if i % 2 == 0 else 4.2) * math.cos(i * math.pi / 5)) for i in range(10)]
        d.polygon(P(pts), fill=ink)
    elif m == 'gift':
        d.rectangle([k(30), k(44), k(70), k(72)], fill=ink); d.rectangle([k(27), k(36), k(73), k(44)], fill=ink)
        d.rectangle([k(47), k(36), k(53), k(72)], fill=(0, 0, 0, 0))
        d.ellipse([k(38), k(26), k(50), k(36)], outline=ink, width=int(k(4))); d.ellipse([k(50), k(26), k(62), k(36)], outline=ink, width=int(k(4)))
    elif m == 'book':
        d.polygon(P([(26, 34), (48, 30), (50, 72), (26, 68)]), fill=ink); d.polygon(P([(74, 34), (52, 30), (50, 72), (74, 68)]), fill=ink)
    elif m == 'cup':
        d.chord([k(32), k(14), k(68), k(58)], 0, 180, fill=ink); d.rectangle([k(47), k(56), k(53), k(66)], fill=ink)
        d.rectangle([k(38), k(66), k(62), k(72)], fill=ink)
        d.arc([k(22), k(36), k(38), k(52)], 90, 270, fill=ink, width=int(k(4))); d.arc([k(62), k(36), k(78), k(52)], 270, 90, fill=ink, width=int(k(4)))
    else:
        text_mark(d, m, ink)

def make(mark, tier, earned):
    if earned:
        im, d = medal(RIMS[tier], ((214, 150, 30), (246, 196, 64)), INK); ink = INK
    else:
        im, d = medal(((96, 96, 96), (150, 150, 150)), ((112, 108, 100), (140, 136, 128)), INK); ink = (70, 66, 60)
    # marks are drawn on their own layer, so cut-outs (bolt hole, barn door) show the disc beneath
    layer = Image.new('RGBA', im.size, (0, 0, 0, 0)); ld = ImageDraw.Draw(layer)
    extra = draw_mark(ld, mark, ink + (255,))
    if extra == 'lens':
        ld.ellipse([k(39), k(42), k(61), k(64)], fill=(0, 0, 0, 0)); ld.ellipse([k(44), k(47), k(56), k(59)], fill=ink + (255,))
    im.alpha_composite(layer)
    return im

def save(im, name):
    im.resize((W, W), Image.LANCZOS).save(f'{out}/{name}.png')
    im.resize((W * 4, W * 4), Image.LANCZOS).save(f'{hd}/{name}.png')

for bid, mark, tier in BADGES:
    save(make(mark, tier, True), bid)
    save(make(mark, tier, False), bid + '_off')
save(make('?', 0, False), 'secret')
print(f'{len(BADGES)} badges')
