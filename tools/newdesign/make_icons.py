"""New Design icons (Enhanced, Layout: New Design): drawn here as SVG, saved as 128 px PNGs in data/ui/nd/icons.

Each icon takes its subject from the original game's tool or place art (the impact wrench, the paint can, the key,
the junk bin...) but is drawn fresh in the New Design's warm kit: mustard gold with a dark ink outline, a little red
and steel gray. Run: python3 -I tools/newdesign/make_icons.py   (needs cairosvg)
"""
import os
import cairosvg

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'data', 'ui', 'nd', 'icons')
G, D, R, S, W, C = '#E9B53B', '#2A2118', '#C8372D', '#9AA3AB', '#F4EBD6', '#6B4A2B'  # gold ink red steel paper brown
K = f'stroke="{D}" stroke-width="5" stroke-linejoin="round" stroke-linecap="round"'

ICONS = {
    # the original's air impact wrench: body, square drive, trigger and air hose
    'impact_wrench': f'''<rect x="30" y="34" width="52" height="34" rx="10" fill="{G}" {K}/>
        <rect x="82" y="42" width="18" height="18" rx="3" fill="{S}" {K}/><rect x="100" y="46" width="10" height="10" fill="{S}" {K}/>
        <path d="M40 68 L34 104 L56 104 L60 68 Z" fill="{G}" {K}/><path d="M60 74 q8 6 2 14" fill="none" {K}/>
        <path d="M44 104 q-6 14 -22 14" fill="none" stroke="{R}" stroke-width="7" stroke-linecap="round"/>''',
    # the original's Body Paint spray can
    'paint': f'''<rect x="38" y="40" width="44" height="72" rx="8" fill="{R}" {K}/><rect x="38" y="62" width="44" height="22" fill="{G}" {K}/>
        <rect x="52" y="22" width="16" height="18" rx="3" fill="{S}" {K}/><path d="M68 28 h18" {K}/>
        <circle cx="96" cy="20" r="3" fill="{R}"/><circle cx="104" cy="30" r="3" fill="{R}"/><circle cx="100" cy="12" r="2.5" fill="{R}"/>''',
    'camera': f'''<rect x="16" y="40" width="96" height="62" rx="10" fill="{G}" {K}/><rect x="44" y="28" width="34" height="16" rx="4" fill="{G}" {K}/>
        <circle cx="64" cy="71" r="21" fill="{D}"/><circle cx="64" cy="71" r="13" fill="{S}" {K}/><rect x="90" y="48" width="12" height="8" fill="{W}"/>''',
    # Model in Photo: a framed snapshot of a hill and sky
    'photo': f'''<rect x="22" y="20" width="84" height="88" rx="6" fill="{W}" {K}/><rect x="32" y="30" width="64" height="56" fill="#7FB6DD"/>
        <path d="M32 86 L54 58 L70 74 L80 64 L96 86 Z" fill="#4F8A3B"/><circle cx="82" cy="44" r="7" fill="{G}"/>
        <rect x="32" y="30" width="64" height="56" fill="none" {K}/>''',
    # Start Engine: the ignition key
    'key': f'''<circle cx="40" cy="64" r="24" fill="{G}" {K}/><circle cx="40" cy="64" r="8" fill="{D}"/>
        <path d="M64 58 H112 V70 H104 V80 H94 V70 H86 V80 H76 V70 H64 Z" fill="{S}" {K}/>''',
    # Dyno: a gauge with the needle up
    'dyno': f'''<circle cx="64" cy="66" r="44" fill="{W}" {K}/><path d="M30 66 A34 34 0 0 1 98 66" fill="none" stroke="{D}" stroke-width="4" stroke-dasharray="4 7"/>
        <path d="M80 44 A34 34 0 0 1 98 66" fill="none" stroke="{R}" stroke-width="6"/>
        <path d="M64 66 L88 38" stroke="{R}" stroke-width="6" stroke-linecap="round"/><circle cx="64" cy="66" r="7" fill="{D}"/>
        <text x="64" y="96" font-family="sans-serif" font-weight="bold" font-size="17" text-anchor="middle" fill="{D}">HP</text>''',
    'map': f'''<path d="M14 32 L46 22 L82 34 L114 24 V96 L82 106 L46 94 L14 104 Z" fill="{W}" {K}/>
        <path d="M46 22 V94 M82 34 V106" stroke="{D}" stroke-width="3"/><path d="M24 80 q20 -20 40 -6 t40 -30" fill="none" stroke="{G}" stroke-width="6"/>
        <circle cx="96" cy="50" r="7" fill="{R}" {K}/>''',
    # Repair: the original's gloved hand with a wrench
    'repair': f'''<path d="M30 92 L76 46" stroke="{D}" stroke-width="16" stroke-linecap="round"/><path d="M30 92 L76 46" stroke="{S}" stroke-width="8" stroke-linecap="round"/>
        <path d="M70 30 a20 20 0 1 0 28 28 l-10 -4 l-2 -10 l-6 -6 l-10 -2 Z" fill="{S}" {K}/>
        <path d="M20 88 q-4 16 10 22 l26 6 q8 -2 6 -10 l-4 -14 l-14 -12 Z" fill="{G}" {K}/>''',
    # Scrap: the original's yellow "Junk" bin
    'scrap': f'''<path d="M28 36 L100 36 L92 112 L36 112 Z" fill="{G}" {K}/><rect x="22" y="26" width="84" height="12" rx="3" fill="{G}" {K}/>
        <path d="M50 50 V100 M64 50 V100 M78 50 V100" stroke="{C}" stroke-width="5"/>
        <text x="64" y="82" font-family="serif" font-weight="bold" font-size="24" text-anchor="middle" fill="{D}" transform="rotate(-8 64 76)">Junk</text>''',
    # Sell pile: a crate with a price tag
    'sellpile': f'''<rect x="22" y="56" width="84" height="52" fill="{G}" {K}/><path d="M22 74 H106 M22 92 H106" stroke="{C}" stroke-width="4"/>
        <path d="M50 30 L92 30 L102 44 L92 58 L50 58 Z" fill="{W}" {K}/><text x="74" y="52" font-family="sans-serif" font-weight="bold" font-size="22" text-anchor="middle" fill="#2E7D32">$</text>''',
    # StoreRoom: a shelf box
    'store': f'''<path d="M20 50 L64 30 L108 50 L108 98 L64 118 L20 98 Z" fill="{G}" {K}/><path d="M20 50 L64 70 L108 50 M64 70 V118" fill="none" {K}/>
        <path d="M42 40 L86 60" stroke="{C}" stroke-width="6"/>''',
    'carlot': f'''<path d="M14 84 V70 q0 -8 8 -10 l14 -4 l14 -16 h34 l16 16 l12 4 q8 2 8 10 v14 Z" fill="{G}" {K}/>
        <path d="M52 44 h30 l10 12 h-48 Z" fill="#9FD6E6" {K}/><circle cx="38" cy="86" r="11" fill="{D}"/><circle cx="92" cy="86" r="11" fill="{D}"/>
        <circle cx="38" cy="86" r="4" fill="{S}"/><circle cx="92" cy="86" r="4" fill="{S}"/>''',
    'junkyard': f'''<ellipse cx="64" cy="96" rx="40" ry="14" fill="{D}"/><ellipse cx="64" cy="92" rx="40" ry="14" fill="#3A3A3A" {K}/>
        <ellipse cx="64" cy="66" rx="36" ry="13" fill="#3A3A3A" {K}/><ellipse cx="64" cy="42" rx="32" ry="12" fill="#3A3A3A" {K}/>
        <ellipse cx="64" cy="42" rx="14" ry="5" fill="{S}"/><ellipse cx="64" cy="66" rx="16" ry="5" fill="{S}"/><ellipse cx="64" cy="92" rx="18" ry="6" fill="{S}"/>''',
    'auction': f'''<rect x="26" y="34" width="54" height="24" rx="6" fill="{G}" {K}/><path d="M54 58 L96 104" stroke="{C}" stroke-width="12" stroke-linecap="round"/>
        <path d="M54 58 L96 104" stroke="{D}" stroke-width="3" stroke-linecap="round" opacity="0.4"/><rect x="16" y="106" width="56" height="10" rx="3" fill="{C}" {K}/>''',
    'catalog': f'''<path d="M18 30 q24 -10 46 4 v80 q-22 -14 -46 -4 Z" fill="{R}" {K}/><path d="M110 30 q-24 -10 -46 4 v80 q22 -14 46 -4 Z" fill="{R}" {K}/>
        <path d="M28 46 q14 -4 26 2 M28 62 q14 -4 26 2 M74 48 q14 -6 26 -2 M74 64 q14 -6 26 -2" fill="none" stroke="{W}" stroke-width="4"/>''',
    'signout': f'''<rect x="30" y="16" width="56" height="98" rx="4" fill="{C}" {K}/><circle cx="74" cy="66" r="5" fill="{G}" {K}/>
        <path d="M84 64 H118 M104 50 L118 64 L104 78" fill="none" stroke="{R}" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/>''',
    'condition': f'''<path d="M12 64 q52 -56 104 0 q-52 56 -104 0 Z" fill="{W}" {K}/><circle cx="64" cy="64" r="22" fill="{G}" {K}/><circle cx="64" cy="64" r="9" fill="{D}"/>''',
    'job': f'''<rect x="26" y="20" width="76" height="96" rx="6" fill="{C}" {K}/><rect x="36" y="32" width="56" height="76" fill="{W}"/>
        <rect x="46" y="14" width="36" height="14" rx="4" fill="{S}" {K}/><path d="M44 52 H84 M44 66 H84 M44 80 H72" stroke="{D}" stroke-width="4"/>''',
    'getjob': f'''<path d="M20 100 V54 L64 24 L108 54 V100 Z" fill="{G}" {K}/><rect x="48" y="66" width="32" height="34" fill="{D}"/>
        <path d="M86 18 v24 M74 30 h24" stroke="{R}" stroke-width="8" stroke-linecap="round"/>''',
    'lot_put': f'''<rect x="18" y="64" width="92" height="44" rx="4" fill="#6A6F75" {K}/><path d="M64 70 V100" stroke="{G}" stroke-width="4" stroke-dasharray="8 6"/>
        <path d="M64 16 V52 M48 38 L64 54 L80 38" fill="none" stroke="{G}" stroke-width="10" stroke-linecap="round" stroke-linejoin="round"/>''',
    'interior': f'''<path d="M40 18 h30 q8 0 8 8 v54 h-46 v-54 q0 -8 8 -8 Z" fill="{R}" {K}/><path d="M28 80 h62 q10 0 10 10 v8 h-80 v-10 q0 -8 8 -8 Z" fill="{R}" {K}/>
        <path d="M36 98 v18 M88 98 v18" {K}/>''',
    'lights': f'''<path d="M64 14 a30 30 0 0 1 18 54 v12 h-36 v-12 a30 30 0 0 1 18 -54 Z" fill="{G}" {K}/><rect x="46" y="80" width="36" height="20" rx="3" fill="{S}" {K}/>
        <path d="M14 44 h12 M102 44 h12 M24 14 l10 10 M104 14 l-10 10" stroke="{R}" stroke-width="6" stroke-linecap="round"/>''',
    'office': f'''<rect x="18" y="20" width="92" height="66" rx="6" fill="#D9CFB4" {K}/><rect x="28" y="30" width="72" height="46" fill="#2F6F8F"/>
        <rect x="52" y="86" width="24" height="12" fill="#D9CFB4" {K}/><rect x="30" y="98" width="68" height="12" rx="3" fill="#D9CFB4" {K}/>''',
    'crew': f'''<circle cx="44" cy="40" r="16" fill="{G}" {K}/><path d="M16 108 q0 -40 28 -40 q28 0 28 40 Z" fill="{C}" {K}/>
        <circle cx="86" cy="46" r="14" fill="{G}" {K}/><path d="M64 108 q2 -34 22 -34 q24 0 26 34 Z" fill="{S}" {K}/>''',
    'stock': f'''<rect x="24" y="16" width="80" height="100" rx="6" fill="{C}" {K}/><rect x="32" y="30" width="64" height="80" fill="{W}"/>
        <rect x="48" y="10" width="32" height="14" rx="3" fill="{S}" {K}/><path d="M40 48 l6 6 l10 -12 M40 72 l6 6 l10 -12 M62 50 H88 M62 74 H88 M40 96 H88" fill="none" stroke="{D}" stroke-width="4"/>''',
    'lift': f'''<rect x="16" y="20" width="12" height="96" fill="{S}" {K}/><rect x="100" y="20" width="12" height="96" fill="{S}" {K}/>
        <rect x="28" y="58" width="72" height="10" fill="{G}" {K}/><path d="M64 26 V46 M54 36 L64 24 L74 36" fill="none" stroke="{R}" stroke-width="6" stroke-linecap="round"/>''',
    'next': f'''<path d="M22 64 H96 M72 38 L100 64 L72 90" fill="none" stroke="{G}" stroke-width="16" stroke-linecap="round" stroke-linejoin="round"/>''',
    'bid': f'''<path d="M30 112 V58 q0 -8 8 -8 h8 V20 q0 -8 8 -8 q8 0 8 8 v30 h30 q10 0 10 10 v28 q0 24 -24 24 Z" fill="{G}" {K}/>
        <rect x="58" y="20" width="56" height="36" rx="4" fill="{W}" {K}/><text x="86" y="46" font-family="sans-serif" font-weight="bold" font-size="20" text-anchor="middle" fill="{D}">25</text>''',
    'skip': f'''<path d="M24 34 L64 64 L24 94 Z M64 34 L104 64 L64 94 Z" fill="{G}" {K}/>''',
    'inspect': f'''<circle cx="54" cy="54" r="30" fill="#BFE3EE" {K}/><path d="M76 76 L108 108" stroke="{C}" stroke-width="16" stroke-linecap="round"/>''',
    'wishlist': f'''<path d="M64 14 L78 46 L112 48 L86 70 L94 104 L64 86 L34 104 L42 70 L16 48 L50 46 Z" fill="{G}" {K}/>''',
    'workshop': f'''<path d="M14 58 L64 22 L114 58 V112 H14 Z" fill="{R}" {K}/><rect x="34" y="62" width="60" height="50" fill="#8C939A" {K}/>
        <path d="M34 74 H94 M34 86 H94 M34 98 H94" stroke="{D}" stroke-width="3"/>''',
    'truckyard': f'''<rect x="10" y="40" width="70" height="46" fill="{W}" {K}/><path d="M80 52 h18 l16 18 v16 h-34 Z" fill="{R}" {K}/>
        <circle cx="30" cy="92" r="9" fill="{D}"/><circle cx="96" cy="92" r="9" fill="{D}"/><circle cx="54" cy="92" r="9" fill="{D}"/>''',
    'storeroom': f'''<rect x="14" y="18" width="100" height="94" fill="{C}" {K}/><path d="M14 50 H114 M14 82 H114" {K}/>
        <rect x="24" y="30" width="22" height="20" fill="{G}" {K}/><rect x="58" y="62" width="30" height="20" fill="{S}" {K}/><circle cx="96" cy="40" r="9" fill="{D}"/>''',
}


def main():
    os.makedirs(OUT, exist_ok=True)
    for name, body in ICONS.items():
        svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 128 128">{body}</svg>'
        cairosvg.svg2png(bytestring=svg.encode(), write_to=os.path.join(OUT, name + '.png'), output_width=128, output_height=128)
    print(f'{len(ICONS)} icons in {os.path.relpath(OUT, ROOT)}')


if __name__ == '__main__':
    main()
