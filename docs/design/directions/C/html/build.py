#!/usr/bin/env python3
"""Direction C "Bloom": generates self-contained HTML mockups (round screen + web).

Run: python3 build.py && ./render.sh
Every colour used on the round screen is RGB565-exact, so the mockup shows what the panel shows.
The bloom is drawn as opaque, pre-blended discs (no alpha), exactly as LVGL would draw it.
"""
import math, os

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = "file:///Users/razvanmac/Repositories/Crema/crema/assets/fonts"
LOGO = "file:///Users/razvanmac/Repositories/Personal/anitamate/docs/assets/anitamate-logo.svg"

# ---- tokens (RGB565-exact) -------------------------------------------------
PAPER = "#F7EFE7"
BLOOM = ["#F7EBDE", "#EFE3D6", "#EFDBC6", "#E7D3BD"]  # outer -> inner, caramel over paper at ~6/12/19/27 %
CORE = "#DEC7AD"     # 36 %, only at the very end of a shot / pressed states
TRACK = "#E7DBCE"    # hairline arc track, target ring
INK = "#292018"
ROAST = "#5A4939"
HAZE = "#9C8E7B"
CARAMEL = "#B5794A"
RUST = "#9C4521"
STILL = ["#F2ECE4", "#EAE3DA"]  # the bloom at rest after an error: caramel removed, ink at 4 / 8 %
BEZEL = "#141110"

FONT_CSS = f"""
@font-face{{font-family:FS;src:url({FONTS}/FrauncesSoft-Regular.ttf)}}
@font-face{{font-family:NU;font-weight:500;src:url({FONTS}/Nunito-Medium.ttf)}}
@font-face{{font-family:NU;font-weight:600;src:url({FONTS}/Nunito-SemiBold.ttf)}}
@font-face{{font-family:NU;font-weight:700;src:url({FONTS}/Nunito-Bold.ttf)}}
@font-face{{font-family:DS;src:url({FONTS}/DancingScript-Bold.ttf)}}
.fig{{font-family:FS;font-weight:400;letter-spacing:-.01em;white-space:nowrap;font-feature-settings:"lnum"}}
.fig i{{display:inline-block;width:.56em;text-align:center;font-style:normal}}
.fig i.n{{width:auto}}
.fig u{{text-decoration:none;font-family:NU;font-weight:600;font-size:.34em;letter-spacing:0;margin-left:.14em}}
.fig b{{font-weight:400;margin:0 .22em}}
"""


def fig(num, unit="", size=40, color=INK, ucolor=HAZE, cells=True):
    """Serif numeral, digits in fixed cells (Fraunces has no tabular figures), small sans unit."""
    out = []
    for ch in str(num):
        if ch.isdigit() and cells:
            out.append(f"<i>{ch}</i>")
        else:
            out.append(f'<i class="n">{ch}</i>')
    usize = max(14, round(size * .34))  # units never drop under 14 px
    u = f'<u style="color:{ucolor};font-size:{usize}px">{unit}</u>' if unit else ""
    return f'<span class="fig" style="font-size:{size}px;color:{color}">{"".join(out)}{u}</span>'


# ---- geometry --------------------------------------------------------------
C = 240


def pol(theta, r, cx=C, cy=C):
    """theta in degrees, clockwise from 12 o'clock."""
    a = math.radians(theta)
    return cx + r * math.sin(a), cy - r * math.cos(a)


def arc_path(t0, t1, r, cx=C, cy=C):
    x0, y0 = pol(t0, r, cx, cy)
    x1, y1 = pol(t1, r, cx, cy)
    large = 1 if abs(t1 - t0) > 180 else 0
    sweep = 1 if t1 > t0 else 0
    return f"M{x0:.2f} {y0:.2f} A{r} {r} 0 {large} {sweep} {x1:.2f} {y1:.2f}"


# Side arcs: left spans 215deg (bottom) -> 325deg (top); right 145deg (bottom) -> 35deg (top). 110deg each.
SPAN = 110
L0, R0 = 215, 145


def side_theta(side, frac):
    return L0 + SPAN * frac if side == "L" else R0 - SPAN * frac


def side_arc(side, value=None, tick=None, color=CARAMEL, track=True, r=226, w=3, dashed=False,
             cx=C, cy=C, tw=2, rest=False):
    """value/tick are fractions 0..1 along the arc, measured from the bottom."""
    s = []
    if dashed:  # sensor gone: five short segments, no value
        for k in range(6):
            a = k / 6 + 0.02
            b = a + 1 / 6 - 0.06
            s.append(f'<path d="{arc_path(side_theta(side, a), side_theta(side, b), r, cx, cy)}" '
                     f'stroke="{color}" stroke-width="{tw}" fill="none" stroke-linecap="round"/>')
        return "".join(s)
    if track:
        s.append(f'<path d="{arc_path(side_theta(side, 0), side_theta(side, 1), r, cx, cy)}" '
                 f'stroke="{TRACK}" stroke-width="{tw}" fill="none" stroke-linecap="round"/>')
    if rest and tick is not None:  # stable: a short sliver sits on the setpoint
        s.append(f'<path d="{arc_path(side_theta(side, tick - .06), side_theta(side, tick + .06), r, cx, cy)}" '
                 f'stroke="{color}" stroke-width="{w}" fill="none" stroke-linecap="round"/>')
    elif value is not None and value > 0:
        s.append(f'<path d="{arc_path(side_theta(side, 0), side_theta(side, value), r, cx, cy)}" '
                 f'stroke="{color}" stroke-width="{w}" fill="none" stroke-linecap="round"/>')
    if tick is not None and not rest:
        th = side_theta(side, tick)
        x0, y0 = pol(th, r - 11, cx, cy)
        x1, y1 = pol(th, r + 6, cx, cy)
        s.append(f'<line x1="{x0:.2f}" y1="{y0:.2f}" x2="{x1:.2f}" y2="{y1:.2f}" stroke="{INK}" '
                 f'stroke-width="2" stroke-linecap="round"/>')
    return "".join(s)


def bloom(r, cx=C, cy=C, layers=4, colors=None, drift=(-2.0, -3.0), core=False):
    """Concentric flat discs. Each inner disc drifts a little towards the top-left light,
    so the bloom reads as a soft dome of crema rather than a target."""
    colors = colors or BLOOM
    fr = [1.0, 0.79, 0.61, 0.46, 0.33][:layers]
    s = []
    for i, f in enumerate(fr):
        col = colors[i] if i < len(colors) else colors[-1]
        s.append(f'<circle cx="{cx + drift[0] * i:.1f}" cy="{cy + drift[1] * i:.1f}" r="{r * f:.1f}" fill="{col}"/>')
    if core:
        s.append(f'<circle cx="{cx + drift[0] * 4:.1f}" cy="{cy + drift[1] * 4:.1f}" r="{r * .33:.1f}" fill="{CORE}"/>')
    return "".join(s)


def bloom_mark(cx, cy, k=1.0):
    """The motif at icon size: three crisp discs. Marks 'current' (mode, profile)."""
    return (f'<circle cx="{cx}" cy="{cy}" r="{11 * k:.1f}" fill="{BLOOM[2]}"/>'
            f'<circle cx="{cx - .6 * k:.1f}" cy="{cy - .8 * k:.1f}" r="{7 * k:.1f}" fill="{CORE}"/>'
            f'<circle cx="{cx - 1.2 * k:.1f}" cy="{cy - 1.6 * k:.1f}" r="{3.5 * k:.1f}" fill="{CARAMEL}"/>')


def ring(cx, cy, r, color=INK, w=2):
    return f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="{color}" stroke-width="{w}"/>'


def glyph_play(cx, cy, s=13, color=INK):
    # optically centred: nudged right by ~s/6
    x = cx + s / 6
    return (f'<path d="M{x - s * .55:.1f} {cy - s * .72:.1f} L{x + s * .75:.1f} {cy:.1f} L{x - s * .55:.1f} {cy + s * .72:.1f} Z" '
            f'fill="none" stroke="{color}" stroke-width="2" stroke-linejoin="round"/>')


def glyph_stop(cx, cy, s=10, color=INK):
    return f'<rect x="{cx - s}" y="{cy - s}" width="{2 * s}" height="{2 * s}" rx="3" fill="none" stroke="{color}" stroke-width="2"/>'


def glyph_check(cx, cy, color=INK):
    return (f'<path d="M{cx - 11} {cy + 1} L{cx - 3} {cy + 9} L{cx + 12} {cy - 8}" fill="none" stroke="{color}" '
            f'stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>')


def glyph_power(cx, cy, color=ROAST):
    return (f'<path d="{arc_path(35, 325, 9, cx, cy)}" fill="none" stroke="{color}" stroke-width="2" stroke-linecap="round"/>'
            f'<line x1="{cx}" y1="{cy - 13}" x2="{cx}" y2="{cy - 3}" stroke="{color}" stroke-width="2" stroke-linecap="round"/>')


def glyph_steam(cx, cy, color=INK):
    s = []
    for dx in (-8, 0, 8):
        x = cx + dx
        s.append(f'<path d="M{x} {cy + 11} c-5 -5 5 -8 0 -13 c-5 -5 5 -8 0 -12" fill="none" stroke="{color}" '
                 f'stroke-width="2" stroke-linecap="round"/>')
    return "".join(s)


def glyph_restart(cx, cy, color=INK, r=11):
    """Clockwise circular arrow, gap at the top, head at the upper-left end."""
    t0, t1 = 45, 315
    ex, ey = pol(t1, r, cx, cy)
    tx, ty = math.cos(math.radians(t1)), math.sin(math.radians(t1))  # travel direction
    head = []
    for rot in (32, -32):
        a = math.radians(rot)
        bx, by = -tx, -ty
        hx, hy = bx * math.cos(a) - by * math.sin(a), bx * math.sin(a) + by * math.cos(a)
        head.append((ex + 7 * hx, ey + 7 * hy))
    return (f'<path d="{arc_path(t0, t1, r, cx, cy)}" fill="none" stroke="{color}" stroke-width="2" stroke-linecap="round"/>'
            f'<path d="M{head[0][0]:.1f} {head[0][1]:.1f} L{ex:.1f} {ey:.1f} L{head[1][0]:.1f} {head[1][1]:.1f}" fill="none" '
            f'stroke="{color}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>')


def chevron(cx, cy, d="L", color=HAZE, s=9):
    k = -1 if d == "L" else 1
    return (f'<path d="M{cx - k * s * .5} {cy - s} L{cx + k * s * .5} {cy} L{cx - k * s * .5} {cy + s}" fill="none" '
            f'stroke="{color}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>')


def minus_plus(cx, cy, sign, color=ROAST):
    s = f'<line x1="{cx - 8}" y1="{cy}" x2="{cx + 8}" y2="{cy}" stroke="{color}" stroke-width="2" stroke-linecap="round"/>'
    if sign == "+":
        s += f'<line x1="{cx}" y1="{cy - 8}" x2="{cx}" y2="{cy + 8}" stroke="{color}" stroke-width="2" stroke-linecap="round"/>'
    return s


# ---- round screen page -----------------------------------------------------
def round_page(title, under, over, texts):
    """under: svg drawn below text (bloom); over: svg above text (arcs, controls)."""
    t = "\n".join(texts)
    return f"""<!DOCTYPE html><html><head><meta charset="utf-8"><title>{title}</title><style>
{FONT_CSS}
html,body{{margin:0;width:480px;height:480px;background:{BEZEL};overflow:hidden}}
.disc{{position:absolute;left:0;top:0;width:480px;height:480px;border-radius:50%;background:{PAPER};overflow:hidden;color:{INK};font-family:NU;font-weight:600}}
svg{{position:absolute;left:0;top:0}}
.t{{position:absolute;left:0;width:480px;text-align:center;line-height:1}}
</style></head><body><div class="disc">
<svg width="480" height="480" viewBox="0 0 480 480">{under}</svg>
{t}
<svg width="480" height="480" viewBox="0 0 480 480">{over}</svg>
</div></body></html>"""


def T(top, html, extra=""):
    return f'<div class="t" style="top:{top}px;{extra}">{html}</div>'


def temp_frac(t, lo=20, hi=110):
    return (t - lo) / (hi - lo)


def pres_frac(p, hi=12):
    return p / hi


screens = {}

# 1 standby: clock, logo, boiler warming towards setpoint. Bloom breathes (mid-breath here).
screens["screen-1-standby"] = round_page(
    "Standby",
    bloom(150, cy=226),
    side_arc("L", value=temp_frac(78), tick=temp_frac(93)),
    [
        T(46, f'<img src="{LOGO}" width="40" height="40" alt="">'),
        T(168, fig("07:42", size=104, color=INK)),
        T(300, fig("78°", size=34, color=ROAST)),
        T(342, '<span style="font-size:16px;color:%s">warming to 93°</span>' % HAZE),
    ],
)

# 2 menu: five words, the bloom mark sits beside the current mode.
menu_items = ["Brew", "Steam", "Water", "Profiles", "Settings"]
menu_y = [112, 162, 212, 262, 312]
menu_txt = []
for w, y in zip(menu_items, menu_y):
    col = INK if w == "Brew" else ROAST
    menu_txt.append(T(y, f'<span class="fig" style="font-size:33px;color:{col}">{w}</span>'))
menu_txt.append(T(436, f'<span style="font-size:15px;color:{HAZE}">Standby</span>'))
screens["screen-2-menu"] = round_page(
    "Menu",
    bloom_mark(183, 128),
    side_arc("L", tick=temp_frac(93), rest=True, track=False)
    + ring(240, 404, 22, ROAST, 2) + glyph_power(240, 405, ROAST),
    menu_txt,
)

# 3 brew ready
screens["screen-3-brew-ready"] = round_page(
    "Brew ready",
    bloom(152, cy=232),
    side_arc("L", value=temp_frac(93), tick=temp_frac(93))
    + side_arc("R", value=0, tick=pres_frac(9), color=ROAST)
    + ring(240, 394, 38, INK, 2) + glyph_play(240, 394, 13, INK),
    [
        T(98, f'<span class="fig" style="font-size:30px;color:{INK}">Slow bloom</span>'
              f'<svg width="14" height="10" style="position:relative;left:8px;top:-4px" viewBox="0 0 14 10">'
              f'<path d="M2 2 L7 7 L12 2" fill="none" stroke="{HAZE}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/></svg>'),
        T(170, fig("40", "g", size=104, color=INK)),
        T(294, fig("36", "s", size=30, color=ROAST) + '<span style="display:inline-block;width:26px"></span>'
               + fig("93°", size=30, color=ROAST)),
    ],
)

# 4 brewing: bloom grows towards the target ring (36 of 40 g)
prog = 36 / 40
RMAX = 140
screens["screen-4-brewing"] = round_page(
    "Brewing",
    bloom(RMAX * (0.38 + 0.62 * prog), cy=228)
    + f'<circle cx="240" cy="228" r="{RMAX}" fill="none" stroke="{TRACK}" stroke-width="2" stroke-dasharray="1 7" stroke-linecap="round"/>',
    side_arc("L", value=temp_frac(92.6), tick=temp_frac(93))
    + side_arc("R", value=pres_frac(8.7), tick=pres_frac(9), color=ROAST)
    + ring(240, 410, 32, RUST, 2) + glyph_stop(240, 410, 9, RUST),
    [
        T(112, f'<span style="font-size:20px;color:{ROAST}">Extraction</span>'),
        T(186, fig("32", "s", size=76, color=INK) + f'<span class="fig" style="font-size:40px;color:{CARAMEL};margin:0 18px;position:relative;top:-10px">·</span>'
               + fig("36", "g", size=76, color=INK)),
        T(290, f'<span style="font-size:16px;color:{HAZE}">of 40 g</span>'),
    ],
)

# 5 steam: hero is the live boiler temperature, setpoint adjusted below; bloom breathes while heating
screens["screen-5-steam"] = round_page(
    "Steam",
    bloom(150, cy=222),
    side_arc("L", value=(128 - 100) / 50, tick=(135 - 100) / 50)
    + ring(168, 314, 22, ROAST) + minus_plus(168, 314, "-")
    + ring(312, 314, 22, ROAST) + minus_plus(312, 314, "+")
    + ring(240, 408, 32, INK) + glyph_steam(240, 410),
    [
        T(100, f'<span style="font-size:20px;color:{ROAST}">Steam</span>'),
        T(156, fig("128°", size=104, color=INK)),
        T(298, fig("135°", size=32, color=ROAST)),
    ],
)

# 6 profile picker: no news, so no arcs and no bloom. Only the profile.
curve = [(0, 0), (8, 3), (14, 3), (18, 9), (40, 9), (48, 7.5), (60, 6)]
pts = " ".join(f"{120 + t / 60 * 240:.1f},{276 - p / 9 * 58:.1f}" for t, p in curve)
dots = "".join(
    f'<circle cx="{240 + (k - 3) * 14}" cy="74" r="{3.5 if k == 2 else 2.5}" fill="{CARAMEL if k == 2 else TRACK}"/>'
    for k in range(7))
screens["screen-6-profiles"] = round_page(
    "Profiles",
    f'<line x1="120" y1="277" x2="360" y2="277" stroke="{TRACK}" stroke-width="2" stroke-linecap="round"/>'
    + f'<polyline points="{pts}" fill="none" stroke="{CARAMEL}" stroke-width="3" stroke-linejoin="round" stroke-linecap="round"/>',
    dots + chevron(34, 240, "L") + chevron(446, 240, "R")
    + ring(240, 404, 32, INK) + glyph_check(240, 404),
    [
        T(124, f'<span class="fig" style="font-size:40px;color:{INK}">Slow bloom</span>'),
        T(174, f'<span style="font-size:16px;color:{HAZE}">Pressure rises after a long soak</span>'),
        T(304, fig("93°", size=28, color=ROAST) + '<span style="display:inline-block;width:22px"></span>'
               + fig("40", "g", size=28, color=ROAST) + '<span style="display:inline-block;width:22px"></span>'
               + fig("36", "s", size=28, color=ROAST)),
    ],
)

# 7 error: the bloom stops and loses its colour; the left arc breaks into rust dashes.
screens["screen-7-error"] = round_page(
    "Temperature sensor",
    bloom(150, cy=226, layers=2, colors=STILL, drift=(0, 0)),
    side_arc("L", color=RUST, dashed=True)
    + ring(240, 368, 30, INK) + glyph_restart(240, 369),
    [
        T(132, f'<span class="fig" style="font-size:34px;color:{INK}">Temperature sensor</span>'),
        T(184, f'<div style="width:300px;margin:0 auto;font-weight:500;font-size:19px;line-height:27px;color:{ROAST}">'
               'The boiler probe stopped answering, so heating is paused. Check its cable, then restart.</div>'),
        T(410, f'<span style="font-size:15px;color:{HAZE}">Restart</span>'),
    ],
)

for name, html in screens.items():
    with open(os.path.join(HERE, name + ".html"), "w") as f:
        f.write(html)
print("round screens:", len(screens))


# =========================================================================
# Web (Preact + Tailwind later; plain HTML/CSS/SVG here, same tokens)
# =========================================================================
WEB_CSS = FONT_CSS + f"""
:root{{--paper:{PAPER};--ink:{INK};--roast:{ROAST};--haze:{HAZE};--caramel:{CARAMEL};--rust:{RUST};--track:{TRACK};
  --b1:{BLOOM[0]};--b2:{BLOOM[1]};--b3:{BLOOM[2]};--b4:{BLOOM[3]};--core:{CORE};
  --ease-out:cubic-bezier(0.23,1,0.32,1)}}
*{{box-sizing:border-box}}
html,body{{margin:0;background:var(--paper);color:var(--ink);font:500 16px/1.45 NU,system-ui,sans-serif;-webkit-font-smoothing:antialiased}}
a{{color:inherit;text-decoration:none}}
button{{font:inherit;color:inherit;background:none;border:0;padding:0;cursor:pointer;transition:transform 160ms var(--ease-out)}}
button:active{{transform:scale(.97)}}
.brand{{display:flex;align-items:center;gap:10px}}
.brand span{{font-family:DS;font-size:27px;color:var(--roast);line-height:1}}
.nav{{display:flex;gap:30px}}
.nav a{{position:relative;font-weight:600;font-size:15px;color:var(--haze);padding:6px 0 10px}}
.nav a.on{{color:var(--ink)}}
.nav a.on::after{{content:"";position:absolute;left:50%;bottom:0;width:6px;height:6px;margin-left:-3px;border-radius:50%;background:var(--caramel)}}
.seg{{display:flex;gap:26px}}
.seg button{{position:relative;font-weight:600;font-size:15px;color:var(--haze);padding:6px 0 12px}}
.seg button.on{{color:var(--ink)}}
.seg button.on::after{{content:"";position:absolute;left:50%;bottom:0;width:6px;height:6px;margin-left:-3px;border-radius:50%;background:var(--caramel)}}
h1,h2{{font-family:FS;font-weight:400;margin:0;letter-spacing:-.01em;line-height:1.1}}
.cap{{font-size:13px;color:var(--haze);font-weight:600}}
.link{{font-weight:600;font-size:14.5px;color:var(--roast);text-decoration:underline;text-decoration-color:rgba(90,73,57,.3);text-underline-offset:4px}}
.circle{{display:inline-grid;place-items:center;border-radius:50%;border:2px solid var(--ink)}}
.circle.rust{{border-color:var(--rust)}}
"""


def web_page(title, body, extra_css=""):
    return f"""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="{PAPER}"><title>{title}</title><style>{WEB_CSS}{extra_css}</style></head>
<body>{body}</body></html>"""


def instrument(size, r_arc, temp, ttarget, pres, ptarget, inner_html, bloom_r, cy_off=0, target_ring=None,
               readouts=True, stroke=3):
    """The round screen, re-drawn as an SVG instrument for the web. Same arcs, same bloom."""
    c = size / 2
    cy = c + cy_off
    svg = bloom(bloom_r, cx=c, cy=cy)
    if target_ring:
        svg += (f'<circle cx="{c}" cy="{cy}" r="{target_ring}" fill="none" stroke="{TRACK}" stroke-width="2" '
                f'stroke-dasharray="1 7" stroke-linecap="round"/>')
    over = side_arc("L", value=temp_frac(temp), tick=temp_frac(ttarget), r=r_arc, cx=c, cy=c, w=stroke)
    over += side_arc("R", value=pres_frac(pres) if pres else 0, tick=pres_frac(ptarget), r=r_arc, cx=c, cy=c,
                     color=ROAST, w=stroke)
    ro = ""
    if readouts:
        lx, ly = pol(side_theta("L", temp_frac(temp)), r_arc + 16, c, c)
        rx, ry = pol(side_theta("R", pres_frac(pres) if pres else 0), r_arc + 16, c, c)
        ro = (f'<div style="position:absolute;right:{size - lx:.0f}px;top:{ly - 12:.0f}px">{fig(f"{temp:.1f}°", size=20, color=ROAST)}</div>'
              f'<div style="position:absolute;left:{rx:.0f}px;top:{ry - 12:.0f}px">{fig(f"{pres:.1f}", "bar", size=20, color=ROAST)}</div>')
    return (f'<div style="position:relative;width:{size}px;height:{size}px">'
            f'<svg width="{size}" height="{size}" style="position:absolute;inset:0;overflow:visible">{svg}</svg>'
            f'<div style="position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;text-align:center;line-height:1">{inner_html}</div>'
            f'<svg width="{size}" height="{size}" style="position:absolute;inset:0;overflow:visible">{over}</svg>{ro}</div>')


def sparkline(points, w, h, color=CARAMEL, sw=1.6, tmax=None, vmax=None):
    tmax = tmax or max(t for t, _ in points)
    vmax = vmax or max(v for _, v in points)
    pts = " ".join(f"{t / tmax * (w - 2) + 1:.1f},{h - 1 - v / vmax * (h - 4):.1f}" for t, v in points)
    return (f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}"><polyline points="{pts}" fill="none" stroke="{color}" '
            f'stroke-width="{sw}" stroke-linejoin="round" stroke-linecap="round"/></svg>')


SLOW_BLOOM = [(0, 0), (8, 3), (14, 3), (18, 9), (40, 9), (48, 7.5), (60, 6)]


def live_chart(w, h, t_now=32, t_max=40):
    """Pressure (roast) and flow (caramel) for the running shot. Hairline guides, no box."""
    padl, padr, padb, padt = 30, 34, 22, 8
    iw, ih = w - padl - padr, h - padb - padt
    def X(t): return padl + t / t_max * iw
    def Yp(p): return padt + ih - p / 12 * ih
    def Yf(f): return padt + ih - f / 4 * ih
    pres = [(0, 0), (2, 2.4), (8, 3.0), (13, 3.1), (16, 6.5), (19, 8.9), (24, 9.0), (28, 8.8), (32, 8.7)]
    flow = [(0, 0), (3, 3.2), (6, 1.6), (9, .6), (13, .3), (16, .8), (20, 1.9), (24, 2.2), (28, 2.3), (32, 2.35)]
    def path(pts, Y):
        return " ".join(f"{X(t):.1f},{Y(v):.1f}" for t, v in pts)
    g = ""
    for p in (0, 3, 6, 9, 12):
        y = Yp(p)
        g += (f'<line x1="{padl}" y1="{y:.1f}" x2="{w - padr}" y2="{y:.1f}" stroke="{TRACK}" stroke-width="{1.2 if p == 0 else .8}"/>'
              f'<text x="{padl - 10}" y="{y + 4:.1f}" text-anchor="end" font-family="NU" font-weight="600" font-size="11" fill="{HAZE}">{p}</text>')
    for fl in (0, 1, 2, 3, 4):
        g += f'<text x="{w - padr + 10}" y="{Yf(fl) + 4:.1f}" font-family="NU" font-weight="600" font-size="11" fill="{CARAMEL}">{fl}</text>'
    for t in range(0, t_max + 1, 10):
        g += f'<text x="{X(t):.1f}" y="{h - 4}" text-anchor="middle" font-family="NU" font-weight="600" font-size="11" fill="{HAZE}">{t} s</text>'
    # ghost of the target profile
    ghost = [(0, 0), (8, 3), (14, 3), (18, 9), (40, 9)]
    g += f'<polyline points="{path(ghost, Yp)}" fill="none" stroke="{HAZE}" stroke-opacity=".5" stroke-width="1.4" stroke-dasharray="1 5" stroke-linecap="round"/>'
    g += f'<polyline points="{path(flow, Yf)}" fill="none" stroke="{CARAMEL}" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round"/>'
    g += f'<polyline points="{path(pres, Yp)}" fill="none" stroke="{ROAST}" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round"/>'
    g += f'<circle cx="{X(32):.1f}" cy="{Yp(8.7):.1f}" r="4" fill="{PAPER}" stroke="{ROAST}" stroke-width="2"/>'
    return f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{g}</svg>'


def header(active, compact=False):
    items = ["Machine", "Profiles", "History", "Settings"]
    nav = "".join(f'<a class="{"on" if i == active else ""}" href="#">{i}</a>' for i in items)
    logo_sz = 26 if compact else 30
    brand = f'<a class="brand" href="#"><img src="{LOGO}" width="{logo_sz}" height="{logo_sz}" alt=""><span>AnitaMate</span></a>'
    return brand, nav


# ---- desktop dashboard (brewing) -----------------------------------------
inner = (f'<div style="font-weight:600;font-size:18px;color:{ROAST};margin-bottom:26px">Extraction</div>'
         f'<div>{fig("32", "s", size=92)}<span class="fig" style="font-size:44px;color:{CARAMEL};margin:0 20px;position:relative;top:-14px">·</span>{fig("36", "g", size=92)}</div>'
         f'<div style="font-weight:600;font-size:15px;color:{HAZE};margin-top:22px">of 40 g</div>')
inst = instrument(560, 272, 92.6, 93, 8.7, 9, inner, bloom_r=170 * (0.38 + 0.62 * 36 / 40), target_ring=170)
brand, nav = header("Machine")
phases = [("Soak", 8, True), ("Bloom", 6, True), ("Extraction", None, False)]
desktop = web_page("AnitaMate", f"""
<div style="max-width:1440px;height:900px;margin:0 auto;padding:30px 64px 0;display:flex;flex-direction:column">
  <header style="display:flex;align-items:center;justify-content:space-between">
    {brand}<nav class="nav">{nav}</nav>
    <div style="width:146px"></div>
  </header>
  <main style="flex:1;display:grid;grid-template-columns:640px 1fr;gap:72px;align-items:center;padding-bottom:40px">
    <section style="display:flex;flex-direction:column;align-items:center;gap:22px">
      {inst}
      <button class="circle rust" style="width:68px;height:68px" aria-label="Stop">
        <svg width="22" height="22" viewBox="0 0 22 22"><rect x="2" y="2" width="18" height="18" rx="3" fill="none" stroke="{RUST}" stroke-width="2"/></svg></button>
    </section>
    <section style="display:flex;flex-direction:column;gap:38px;max-width:620px">
      <div class="seg"><button class="on">Brew</button><button>Steam</button><button>Water</button><button>Flush</button></div>
      <div>
        <h1 style="font-size:46px">Slow bloom</h1>
        <div style="display:flex;align-items:baseline;gap:28px;margin-top:12px">
          {fig("93°", size=28, color=ROAST)}{fig("40", "g", size=28, color=ROAST)}{fig("36", "s", size=28, color=ROAST)}
          <a class="link" href="#" style="margin-left:auto">Change profile</a></div>
      </div>
      <div>
        <div style="display:flex;justify-content:space-between;align-items:baseline"><h2 style="font-size:22px">This shot</h2>
          <div class="cap" style="display:flex;gap:18px;align-items:center">
            <span><i style="display:inline-block;width:14px;height:2px;background:{ROAST};vertical-align:middle;margin-right:7px"></i>pressure, bar</span>
            <span><i style="display:inline-block;width:14px;height:2px;background:{CARAMEL};vertical-align:middle;margin-right:7px"></i>flow, g/s</span>
            <span><i style="display:inline-block;width:14px;border-top:2px dotted {HAZE};vertical-align:middle;margin-right:7px"></i>profile</span></div></div>
        <div style="margin-top:14px">{live_chart(620, 190)}</div>
      </div>
      <div>
        <div style="display:flex;justify-content:space-between;align-items:baseline"><h2 style="font-size:22px">Last shot</h2><a class="link" href="#">History</a></div>
        <div style="display:grid;grid-template-columns:1fr 120px;align-items:center;gap:20px;margin-top:14px">
          <div>
            <div style="font-weight:600;font-size:15px">Slow bloom <span style="color:{HAZE};font-weight:500;margin-left:10px">yesterday at 08:14</span></div>
            <div style="display:flex;gap:30px;margin-top:6px;align-items:baseline">{fig("35", "s", size=30)}{fig("40.2", "g", size=30)}{fig("1:2.2", size=30, color=CARAMEL)}</div>
          </div>
          {sparkline(SLOW_BLOOM[:-1] + [(44, 8.2), (50, 7)], 120, 44)}
        </div>
      </div>
    </section>
  </main>
</div>""")

# ---- phone dashboard (ready) ---------------------------------------------
inner_p = (f'<div style="display:flex;align-items:center;gap:6px"><span class="fig" style="font-size:24px">Slow bloom</span>'
           f'<svg width="12" height="8" viewBox="0 0 14 10"><path d="M2 2 L7 7 L12 2" fill="none" stroke="{HAZE}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/></svg></div>'
           f'<div style="margin:18px 0 14px">{fig("40", "g", size=80)}</div>'
           f'<div style="display:flex;gap:22px">{fig("36", "s", size=22, color=ROAST)}{fig("93°", size=22, color=ROAST)}</div>')
inst_p = instrument(330, 158, 93.0, 93, 0, 9, inner_p, bloom_r=112, readouts=False, stroke=2.5)
brand, nav = header("Machine", compact=True)
tabs = "".join(f'<a class="{"on" if i == "Machine" else ""}" href="#">{i}</a>' for i in ["Machine", "Profiles", "History", "Settings"])
PHONE_CSS = f"""
.ph{{width:390px;min-height:844px;margin:0;padding:18px 22px 0;position:relative}}
.tabs{{position:fixed;left:0;width:390px;bottom:0;height:78px;padding:12px 0 calc(env(safe-area-inset-bottom) + 18px);display:flex;justify-content:space-around;background:{PAPER};box-shadow:0 -18px 28px -22px rgba(41,32,24,.18)}}
.tabs a{{position:relative;font-weight:600;font-size:14px;color:{HAZE};padding:6px 4px 12px}}
.tabs a.on{{color:{INK}}}
.tabs a.on::after{{content:"";position:absolute;left:50%;bottom:0;width:6px;height:6px;margin-left:-3px;border-radius:50%;background:{CARAMEL}}}
"""
phone = web_page("AnitaMate", f"""
<div class="ph">
  <header style="display:flex;align-items:center;justify-content:space-between">{brand}
    <div class="cap" style="display:flex;align-items:center;gap:8px"><i style="width:7px;height:7px;border-radius:50%;background:{CARAMEL};display:inline-block"></i>Ready</div></header>
  <div class="seg" style="justify-content:center;margin-top:20px"><button class="on">Brew</button><button>Steam</button><button>Water</button><button>Flush</button></div>
  <div style="display:flex;justify-content:center;margin-top:6px">{inst_p}</div>
  <div style="display:flex;justify-content:space-between;margin:-6px 4px 0">{fig("93.0°", size=18, color=ROAST)}{fig("0.0", "bar", size=18, color=HAZE, ucolor=HAZE)}</div>
  <div style="display:flex;flex-direction:column;align-items:center;gap:10px;margin-top:8px">
    <button class="circle" style="width:76px;height:76px" aria-label="Brew">
      <svg width="26" height="26" viewBox="0 0 26 26">{glyph_play(13, 13, 11)}</svg></button>
    <span class="cap">Hold to flush</span></div>
  <div style="margin-top:34px">
    <div style="display:flex;justify-content:space-between;align-items:baseline"><h2 style="font-size:21px">Last shot</h2><a class="link" href="#">History</a></div>
    <div style="display:grid;grid-template-columns:1fr 84px;align-items:center;gap:14px;margin-top:10px">
      <div><div style="font-weight:600;font-size:14.5px">Slow bloom <span style="color:{HAZE};font-weight:500;margin-left:6px">yesterday, 08:14</span></div>
      <div style="display:flex;gap:20px;margin-top:4px;align-items:baseline">{fig("35", "s", size=26)}{fig("40.2", "g", size=26)}{fig("1:2.2", size=26, color=CARAMEL)}</div></div>
      {sparkline(SLOW_BLOOM[:-1] + [(44, 8.2), (50, 7)], 84, 34)}
    </div>
  </div>
  <nav class="tabs">{tabs}</nav>
</div>""", PHONE_CSS)

# ---- phone profiles list -------------------------------------------------
PROFILES = [
    ("Favourites", [
        ("Slow bloom", 93, 40, 36, SLOW_BLOOM, True),
        ("Classic nine", 93, 36, 28, [(0, 0), (4, 9), (28, 9)], False),
        ("Turbo", 90, 45, 15, [(0, 0), (2, 6), (15, 6)], False),
    ]),
    ("All profiles", [
        ("Lever decline for light roasts, long soak", 94, 40, 42, [(0, 0), (10, 2), (14, 9), (22, 9), (42, 4)], False),
        ("Londinium", 92, 38, 34, [(0, 0), (8, 3), (12, 9.5), (34, 5)], False),
        ("Allongé", 95, 90, 40, [(0, 0), (3, 6), (40, 6)], False),
    ]),
]
rows = []
for group, items in PROFILES:
    rows.append(f'<h2 style="font-size:20px;margin:30px 0 4px;color:{ROAST}">{group}</h2>')
    for name, t, g, sec, curve_, sel in items:
        mark = (f'<svg width="22" height="22" viewBox="0 0 22 22">{bloom_mark(11, 11, .9)}</svg>' if sel else '')
        stats = (fig(f"{t}°", size=18, color=ROAST) + (fig(str(g), "g", size=18, color=ROAST) if g else "")
                 + fig(str(sec), "s", size=18, color=ROAST))
        rows.append(f"""<button class="row{' sel' if sel else ''}">
  <span class="mk">{mark}</span>
  <span class="tx"><b>{name}</b><span class="st">{stats}</span></span>
  {sparkline(curve_, 72, 30, color=CARAMEL if sel else HAZE)}</button>""")
PROF_CSS = PHONE_CSS + f"""
.row{{display:grid;grid-template-columns:22px 1fr 72px;gap:12px;align-items:center;width:100%;text-align:left;padding:13px 0}}
.row .tx{{min-width:0}}
.row b{{display:block;font-weight:600;font-size:16px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}}
.row .st{{display:flex;gap:16px;margin-top:3px;align-items:baseline}}
.row.sel b{{color:{INK}}}
"""
brand, nav = header("Profiles", compact=True)
tabs_p = "".join(f'<a class="{"on" if i == "Profiles" else ""}" href="#">{i}</a>' for i in ["Machine", "Profiles", "History", "Settings"])
profiles = web_page("Profiles", f"""
<div class="ph" style="padding-bottom:100px">
  <header style="display:flex;align-items:center;justify-content:space-between">{brand}
    <div class="cap" style="display:flex;align-items:center;gap:8px"><i style="width:7px;height:7px;border-radius:50%;background:{CARAMEL};display:inline-block"></i>Ready</div></header>
  <div style="display:flex;align-items:center;justify-content:space-between;margin-top:30px">
    <h1 style="font-size:36px">Profiles</h1>
    <button class="circle" style="width:42px;height:42px;border-color:{ROAST}" aria-label="New profile">
      <svg width="18" height="18" viewBox="0 0 18 18"><path d="M9 3v12M3 9h12" stroke="{ROAST}" stroke-width="2" stroke-linecap="round"/></svg></button>
  </div>
  <div class="seg" style="margin-top:14px"><button class="on">Espresso</button><button>Utility</button><button>Imported</button></div>
  {''.join(rows)}
  <div style="display:flex;gap:26px;margin-top:22px"><a class="link" href="#">Import</a><a class="link" href="#">Reorder</a></div>
  <nav class="tabs">{tabs_p}</nav>
</div>""", PROF_CSS)

for name, html in [("web-dashboard-desktop", desktop), ("web-dashboard-phone", phone), ("web-profiles-phone", profiles)]:
    with open(os.path.join(HERE, name + ".html"), "w") as f:
        f.write(html)
print("web pages: 3")
