"""Workshop tabs renamed per vehicle type (data/kinds "tabs", round-2 pick E1) drawn in every UI style.

Classic art: the word is put together from the letters already on the tabs (COMPLETE, ENGINE, BODY,
RUNNING GEAR) in the up and down pictures, so only A B C D E G I L M N O P R T U Y can be used.
UI styles: each style draws the tab fresh with its own tab() (as make_skins.py does for COMPLETE, ENGINE...)
on the style's own workshop picture, so a renamed tab looks exactly like its neighbors.

Writes <pack>/gfx/Gfx24/tabs/<slot>_<word>_{up,dn}.png (tab size; slot engine, body or gear; word in lower
case, spaces as _), the same at 4x in hd/ when the pack has hd art, and at 4x in skins/<style>/.
make_skins.py calls this at the end; build_assets.py runs make_skins.
Usage: python3 -I tools/skins/make_kind_tabs.py <pack>
"""
import json, os, sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import styles  # noqa: E402

S = 4
SLOTS = ['engine', 'body', 'gear']
TAB_R = styles.TAB_R[1:]  # engine, body, running gear (x, y, w, h)


def tab_words(pack):
    """{slot: set(words)} from the pack's vehicle types."""
    kd = os.path.join(pack, 'kinds')
    words = {s: set() for s in SLOTS}
    if not os.path.isdir(kd):
        return words
    for f in sorted(os.listdir(kd)):
        if not f.endswith('.json') or f.endswith('.model.json') or f == 'index.json':
            continue
        try:
            j = json.load(open(os.path.join(kd, f)))
        except ValueError:
            continue
        for s in SLOTS:
            w = (j.get('tabs') or {}).get(s, '') if isinstance(j, dict) else ''
            if w:
                words[s].add(w)
    return words


# One copy of each letter: its dark columns in the down picture (make_interior_tab.letters()).
LETTERS = {'C': (9, 20), 'O': (24, 35), 'M': (39, 55), 'P': (60, 71), 'L': (74, 82), 'T': (99, 105),
           'E': (147, 156), 'N': (159, 170), 'G': (175, 186), 'I': (190, 194), 'B': (251, 263), 'D': (283, 294),
           'Y': (299, 308), 'R': (337, 348), 'U': (353, 364), 'A': (471, 482)}
BAND = (52, 71)          # the letter rows
STRIP = {139: (142, 4), 244: (247, 3), 330: (435, 8)}  # clean plate between frame and first letter
PAD, SPACE, GAP, FRAME = 1, 8, 4, 6


def word_ok(word):
    return bool(word) and all(c == ' ' or c.upper() in LETTERS for c in word)


def layout(word, width):
    """[(src_x, w, x)] letters of word centered in a tab width wide; gaps shrink to fit. None if it can't."""
    if not word_ok(word):
        return None
    ws = [None if c == ' ' else LETTERS[c.upper()][1] - LETTERS[c.upper()][0] + 2 * PAD for c in word]
    gaps = sum(1 for i in range(len(word) - 1) if word[i] != ' ' and word[i + 1] != ' ')
    letters = sum(w for w in ws if w)
    room = width - 2 * FRAME
    gap = GAP
    while gap > 1 and letters + word.count(' ') * SPACE + gaps * gap > room:
        gap -= 1
    total = letters + word.count(' ') * SPACE + gaps * gap
    if total > room:
        return None
    out, x = [], (width - total) // 2
    for i, c in enumerate(word):
        if c == ' ':
            x += SPACE
            continue
        out.append((LETTERS[c.upper()][0] - PAD, ws[i], x))
        x += ws[i]
        if i + 1 < len(word) and word[i + 1] != ' ':
            x += gap
    return out


def classic(pack, slot_i, word, k, sub):
    """The classic tab (both states) at scale k from the pack's up/down art; None if the word can't be made."""
    d = os.path.join(pack, sub, 'gfx/Gfx24') if sub else os.path.join(pack, 'gfx/Gfx24')
    x0, y0, w, h = TAB_R[slot_i]
    glyphs = layout(word, w)
    if glyphs is None:
        return None
    sx, sw = STRIP[x0]
    out = {}
    for state, name in (('up', 'workshopup.png'), ('dn', 'workshopdn.png')):
        art = Image.open(os.path.join(d, name)).convert('RGBA')
        img = art.crop((x0 * k, y0 * k, (x0 + w) * k, (y0 + h) * k))
        strip = art.crop((sx * k, BAND[0] * k, (sx + sw) * k, BAND[1] * k))
        for x in range(4, w - 4, sw):  # wipe the old word with clean plate
            cw = min(sw, w - 4 - x)
            img.paste(strip.crop((0, 0, cw * k, strip.height)), (x * k, (BAND[0] - y0) * k))
        for src_x, gw, x in glyphs:
            img.paste(art.crop((src_x * k, BAND[0] * k, (src_x + gw) * k, BAND[1] * k)), (x * k, (BAND[0] - y0) * k))
        out[state] = img
    return out


def file_name(slot, word, state):
    return 'gfx/Gfx24/tabs/%s_%s_%s.png' % (slot, word.lower().replace(' ', '_'), state)


def make(pack):
    words = tab_words(pack)
    if not any(words.values()):
        return 'renamed tabs: none'
    made = 0
    for i, slot in enumerate(SLOTS):
        for word in sorted(words[slot]):
            for k, sub in ((1, ''), (4, 'hd')):
                if sub and not os.path.exists(os.path.join(pack, 'hd/gfx/Gfx24/workshopup.png')):
                    continue
                pics = classic(pack, i, word, k, sub)
                if pics is None:
                    sys.exit('tab word %r (%s) uses a letter the tabs do not have or is too long' % (word, slot))
                for state, img in pics.items():
                    out = os.path.join(pack, sub, file_name(slot, word, state))
                    os.makedirs(os.path.dirname(out), exist_ok=True)
                    img.save(out)
                    made += 1
    for st in styles.ALL:
        sdir = os.path.join(pack, 'skins', st.id)
        bg_path = os.path.join(sdir, 'gfx/Gfx24/workshop.png')
        if not os.path.exists(bg_path):
            continue
        bg = Image.open(bg_path).convert('RGBA')
        moves = (getattr(st, 'layout', None) or {}).get('workshop', {}).get('moves', [])
        for i, slot in enumerate(SLOTS):
            r = TAB_R[i]
            for kind, fr, to in moves:  # a style with its own layout puts the tab elsewhere
                if kind == 'tab' and tuple(fr) == tuple(r):
                    r = to
            x0, y0, w, h = (int(v * S) for v in r)
            size = (TAB_R[i][2] * S, TAB_R[i][3] * S)  # the classic tab's size at 4x (the game wants that)
            for word in sorted(words[slot]):
                for state, pressed in (('up', False), ('dn', True)):
                    img = bg.crop((x0, y0, x0 + w, y0 + h))
                    st.tab(img, ImageDraw.Draw(img), (0, 0, w, h), word, pressed)
                    if img.size != size:
                        img = img.resize(size, Image.LANCZOS)
                    out = os.path.join(sdir, file_name(slot, word, state))
                    os.makedirs(os.path.dirname(out), exist_ok=True)
                    img.save(out)
                    made += 1
    return 'renamed tabs: %d pictures' % made


if __name__ == '__main__':
    print(make(sys.argv[1]))
