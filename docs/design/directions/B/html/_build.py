#!/usr/bin/env python3
"""Direction B "Manometer": generates self-contained HTML mockups.

Run: python3 _build.py   (writes the .html files next to this script)
Every gauge is plain geometry (lines, arcs, circles) so it maps 1:1 to
LVGL lv_meter / lv_arc / lv_line and to SVG on the web.
"""
import math, os

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = "file:///Users/razvanmac/Repositories/Crema/crema/assets/fonts"

# ---------------------------------------------------------------- tokens
T = dict(
    paper="#F3ECE1",      # screen + page ground (cream enamel)
    porcelain="#FAF6EF",  # sheets / pressed web rows
    press="#E9DDCC",      # pressed fill of an outline control
    ink="#2B201A",        # primary text, major graduations
    roast="#5C473B",      # secondary text, pressure needle
    haze="#9C8D80",       # units, captions
    grad="#CDBFAE",       # minor graduations, separators
    gradMajor="#A99887",  # unlit major graduations
    faint="#DFD4C6",      # disabled scale (sensor error)
    caramel="#B07843",    # temperature needle + lit temperature ticks
    rust="#8E3E1E",       # setpoint index, primary control stroke, error mark
    cream="#F3E6D6",      # logo bean
    bezel="#121010",      # glass bezel outside the disc
)

LOGO = ('<svg viewBox="0 0 152 152" width="{s}" height="{s}"><circle cx="76" cy="76" r="76" fill="#121010"/>'
        '<circle cx="76" cy="76" r="66" fill="#8E3E1E"/><g transform="translate(76 76) rotate(25)">'
        '<ellipse rx="28" ry="42" fill="#F3E6D6"/><path d="M-6 -38 q21 38 -2 76" fill="none" stroke="#8E3E1E" '
        'stroke-width="5" stroke-linecap="round"/></g><path d="M24 98 A57 57 0 0 1 48 26" fill="none" '
        'stroke="#F3E6D6" stroke-opacity="0.75" stroke-width="3.5" stroke-linecap="round"/><path d="M128 54 '
        'A57 57 0 0 1 104 126" fill="none" stroke="#F3E6D6" stroke-opacity="0.75" stroke-width="3.5" '
        'stroke-linecap="round"/></svg>')

BASE_CSS = """
@font-face{font-family:"Fraunces Soft";src:url("%(F)s/FrauncesSoft-Regular.ttf")}
@font-face{font-family:"Nunito";font-weight:500;src:url("%(F)s/Nunito-Medium.ttf")}
@font-face{font-family:"Nunito";font-weight:600;src:url("%(F)s/Nunito-SemiBold.ttf")}
@font-face{font-family:"Nunito";font-weight:700;src:url("%(F)s/Nunito-Bold.ttf")}
:root{--paper:%(paper)s;--porcelain:%(porcelain)s;--press:%(press)s;--ink:%(ink)s;--roast:%(roast)s;--haze:%(haze)s;
--grad:%(grad)s;--caramel:%(caramel)s;--rust:%(rust)s;--bezel:%(bezel)s;
--serif:"Fraunces Soft",Georgia,serif;--sans:"Nunito",system-ui,sans-serif;
--ease-out:cubic-bezier(0.23,1,0.32,1)}
*{box-sizing:border-box}
html,body{margin:0}
body{font:500 16px/1.4 var(--sans);color:var(--ink);-webkit-font-smoothing:antialiased}
.fig{font-family:var(--serif);font-weight:400;letter-spacing:-.01em;white-space:nowrap;line-height:1}
.fig i{display:inline-block;width:.56em;text-align:center;font-style:normal}
.fig u{text-decoration:none;font-family:var(--sans);font-weight:600;color:var(--haze);font-size:.34em;
  letter-spacing:0;margin-left:.16em;font-size:max(.34em,12px)}
.fig .sep{display:inline-block;width:1.5px;height:.6em;background:var(--grad);margin:0 .34em;vertical-align:-.02em}
.serif{font-family:var(--serif);font-weight:400}
""" % dict(T, F=FONTS)


def fig(*parts):
    """fig(("32","s"),("36","g")) -> '32 s | 36 g' with fixed digit cells."""
    out = []
    for n, (num, unit) in enumerate(parts):
        if n:
            out.append('<b class="sep"></b>')
        s = "".join(f"<i>{c}</i>" if c.isdigit() else c for c in num)
        if unit:
            s += f"<u>{unit}</u>"
        out.append(s)
    return "".join(out)


# ---------------------------------------------------------------- gauge
def pt(cx, cy, r, a):
    a = math.radians(a)
    return cx + r * math.cos(a), cy + r * math.sin(a)


def line(cx, cy, r1, r2, a, col, w):
    x1, y1 = pt(cx, cy, r1, a)
    x2, y2 = pt(cx, cy, r2, a)
    return (f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" stroke="{col}" '
            f'stroke-width="{w}" stroke-linecap="round"/>')


TEMP = dict(lo=20, hi=140, a0=130, a1=230)      # left: bottom -> top
PRES = dict(lo=0, hi=12, a0=50, a1=-50)         # right: bottom -> top


def ang(scale, v):
    v = max(scale["lo"], min(scale["hi"], v))
    f = (v - scale["lo"]) / (scale["hi"] - scale["lo"])
    return scale["a0"] + f * (scale["a1"] - scale["a0"])


def side_scale(cx, cy, R, scale, value, setpoint, live, state="ok"):
    """One graduated side arc: 25 ticks, major every 4th, ticks lit up to the
    value in the quantity colour, a needle at the value, a rust index at the
    setpoint (outside the ticks). No labels."""
    out = []
    ro = R - 14            # tick outer radius
    for i in range(25):
        v = scale["lo"] + i * (scale["hi"] - scale["lo"]) / 24
        a = ang(scale, v)
        major = i % 4 == 0
        ri = ro - (16 if major else 8)
        if state == "error":
            col = T["faint"]
        elif value is not None and v <= value + 1e-6:
            col = live
        else:
            col = T["gradMajor"] if major else T["grad"]
        out.append(line(cx, cy, ri, ro, a, col, 2 if major else 1.5))
    if state != "error" and value is not None:
        rest = value <= scale["lo"] + 1e-6          # needle on its stop pin: drawn quiet
        out.append(line(cx, cy, R - 42, R - 11, ang(scale, value), T["gradMajor"] if rest else live, 2 if rest else 3))
    if state != "error" and setpoint is not None:
        out.append(line(cx, cy, R - 8, R - 3, ang(scale, setpoint), T["rust"], 4))
    return "".join(out)


def gauges(cx, cy, R, temp, temp_set, pres, pres_set=None, temp_state="ok"):
    return (side_scale(cx, cy, R, TEMP, temp, temp_set, T["caramel"], temp_state)
            + side_scale(cx, cy, R, PRES, pres, pres_set, T["roast"]))


# ---------------------------------------------------------------- glyphs (outline only)
def control(cx, cy, r, glyph, stroke=None, w=2):
    stroke = stroke or T["rust"]
    return (f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="{stroke}" stroke-width="{w}"/>'
            + glyph(cx, cy))


def g_play(cx, cy, s=1.0):
    # optical centre: shifted right by ~2px
    x = cx + 2 * s
    return (f'<path d="M{x-7*s:.1f} {cy-10*s:.1f} L{x+10*s:.1f} {cy:.1f} L{x-7*s:.1f} {cy+10*s:.1f} Z" fill="none" '
            f'stroke="{T["ink"]}" stroke-width="2" stroke-linejoin="round"/>')


def g_stop(cx, cy):
    return (f'<rect x="{cx-9}" y="{cy-9}" width="18" height="18" rx="2.5" fill="none" stroke="{T["ink"]}" '
            f'stroke-width="2"/>')


def g_check(cx, cy):
    return (f'<path d="M{cx-10} {cy+1} L{cx-3} {cy+8} L{cx+11} {cy-8}" fill="none" stroke="{T["ink"]}" '
            f'stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>')


def g_plus(cx, cy):
    return (f'<path d="M{cx-8} {cy} H{cx+8} M{cx} {cy-8} V{cy+8}" stroke="{T["ink"]}" stroke-width="2" '
            f'stroke-linecap="round"/>')


def g_minus(cx, cy):
    return f'<path d="M{cx-8} {cy} H{cx+8}" stroke="{T["ink"]}" stroke-width="2" stroke-linecap="round"/>'


def g_power(cx, cy):
    return (f'<path d="M{cx-6.5} {cy-5.5} A9 9 0 1 0 {cx+6.5} {cy-5.5}" fill="none" stroke="{T["roast"]}" '
            f'stroke-width="1.8" stroke-linecap="round"/><path d="M{cx} {cy-11} V{cy-2}" stroke="{T["roast"]}" '
            f'stroke-width="1.8" stroke-linecap="round"/>')


def g_restart(cx, cy):
    return (f'<path d="M{cx+9} {cy-4} A10 10 0 1 0 {cx+10} {cy+3}" fill="none" stroke="{T["ink"]}" '
            f'stroke-width="2" stroke-linecap="round"/><path d="M{cx+10} {cy-12} V{cy-4} H{cx+2}" fill="none" '
            f'stroke="{T["ink"]}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>')


def g_steam(cx, cy):
    p = []
    for dx in (-8, 0, 8):
        x = cx + dx
        p.append(f'<path d="M{x} {cy+11} c-4 -4 4 -7 0 -11 c-4 -4 4 -7 0 -11" fill="none" '
                 f'stroke="{T["ink"]}" stroke-width="2" stroke-linecap="round"/>')
    return "".join(p)


def g_chev_down(cx, cy, col=None):
    col = col or T["haze"]
    return (f'<path d="M{cx-5} {cy-2.5} L{cx} {cy+2.5} L{cx+5} {cy-2.5}" fill="none" stroke="{col}" '
            f'stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/>')


def g_wifi(cx, cy, col):
    return (f'<path d="M{cx-9} {cy-3} A13 13 0 0 1 {cx+9} {cy-3} M{cx-5.5} {cy+1} A8 8 0 0 1 {cx+5.5} {cy+1}" '
            f'fill="none" stroke="{col}" stroke-width="1.6" stroke-linecap="round"/>'
            f'<circle cx="{cx}" cy="{cy+5}" r="1.6" fill="{col}"/>')


def g_scale(cx, cy, col):
    return (f'<path d="M{cx-9} {cy+5} H{cx+9} M{cx-6} {cy+5} L{cx-4} {cy-4} H{cx+4} L{cx+6} {cy+5}" fill="none" '
            f'stroke="{col}" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/>')


# ---------------------------------------------------------------- round screen page
SCREEN_CSS = """
body{width:480px;height:480px;background:var(--bezel);overflow:hidden}
.disc{position:absolute;left:0;top:0;width:480px;height:480px;border-radius:50%;background:var(--paper);overflow:hidden}
.disc svg.g{position:absolute;left:0;top:0}
.c{position:absolute;left:0;right:0;text-align:center}
.lbl{font:600 20px/1.2 var(--sans);color:var(--roast)}
.cap{font:600 14px/1.2 var(--sans);color:var(--haze)}
.body{font:500 17px/1.45 var(--sans);color:var(--roast)}
.title{font:400 28px/1.15 var(--serif);color:var(--ink)}
.sent{font:600 17px/1.3 var(--sans);color:var(--haze)}
.sent .fig{font-size:28px;color:var(--roast)}
"""


def screen(name, body, svg):
    html = f"""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><title>B Manometer: {name}</title>
<style>{BASE_CSS}{SCREEN_CSS}</style></head><body><div class="disc">
<svg class="g" width="480" height="480" viewBox="0 0 480 480">{svg}</svg>
{body}
</div></body></html>"""
    with open(os.path.join(HERE, f"{name}.html"), "w") as f:
        f.write(html)


C = 240

# 1 standby -----------------------------------------------------------
screen("screen-1-standby", f"""
<div class="c" style="top:52px">{LOGO.format(s=44)}</div>
<div class="c fig" style="top:132px;font-size:96px;color:var(--ink)"><i>0</i><i>7</i><span style="color:var(--haze);margin:0 .02em">:</span><i>4</i><i>2</i></div>
<div class="c lbl" style="top:262px">Warming up</div>
<div class="c sent" style="top:292px;font-size:15px"><span class="fig" style="font-size:22px">{fig(("78","°C"))}</span>&nbsp; of 93, ready in about 4 min</div>
""", gauges(C, C, 240, 78, 93, 0) + g_wifi(222, 404, T["haze"]) + g_scale(258, 404, T["grad"]))

# 2 menu --------------------------------------------------------------
items = [("Brew", 44, "ink", 120), ("Steam", 30, "roast", 190), ("Water", 30, "roast", 246),
         ("Profiles", 30, "roast", 302), ("Settings", 30, "roast", 358)]
menu_svg = [f'<line x1="166" y1="{items[0][3]}" x2="166" y2="{items[-1][3]}" stroke="{T["grad"]}" stroke-width="1.5"/>']
menu_body = []
for i, (w, size, col, y) in enumerate(items):
    if i == 0:
        menu_svg.append(f'<line x1="150" y1="{y}" x2="180" y2="{y}" stroke="{T["rust"]}" stroke-width="3" stroke-linecap="round"/>')
    else:
        menu_svg.append(f'<line x1="166" y1="{y}" x2="178" y2="{y}" stroke="{T["gradMajor"]}" stroke-width="1.5" stroke-linecap="round"/>')
    menu_body.append(f'<div style="position:absolute;left:196px;top:{y - size*0.62:.0f}px;font:400 {size}px/1 var(--serif);color:var(--{col})">{w}</div>')
screen("screen-2-menu", f"""
<div class="c cap" style="top:54px">07:42</div>
{''.join(menu_body)}
""", gauges(C, C, 240, 93, 93, 0) + "".join(menu_svg) + control(240, 420, 20, g_power, T["grad"], 1.5))

# 3 brew ready --------------------------------------------------------
screen("screen-3-brew-ready", f"""
<div class="c title" style="top:74px">Classic 9 bar</div>
<div class="c fig" style="top:142px;font-size:112px">{fig(("36","g"))}</div>
<div class="c sent" style="top:262px">in <span class="fig">{fig(("30","s"))}</span>&nbsp; at <span class="fig">{fig(("93","°C"))}</span></div>
<div class="c cap" style="top:432px">Hold to flush</div>
""", gauges(C, C, 240, 93, 93, 0, 9) + g_chev_down(240, 120) + control(240, 380, 38, g_play))

# 4 brewing -----------------------------------------------------------
ruler = []
x0, x1, yb = 128, 352, 300
for i in range(21):
    x = x0 + (x1 - x0) * i / 20
    lit = i / 20 <= 36 / 40 + 1e-6
    major = i % 5 == 0
    ruler.append(f'<line x1="{x:.1f}" y1="{yb}" x2="{x:.1f}" y2="{yb + (10 if major else 6)}" '
                 f'stroke="{T["ink"] if lit else (T["gradMajor"] if major else T["grad"])}" '
                 f'stroke-width="{2 if major else 1.5}" stroke-linecap="round"/>')
ruler.append(f'<line x1="{x0}" y1="{yb}" x2="{x1}" y2="{yb}" stroke="{T["grad"]}" stroke-width="1.5"/>')
ruler.append(f'<line x1="{x0}" y1="{yb}" x2="{x0 + (x1-x0)*0.9:.1f}" y2="{yb}" stroke="{T["ink"]}" stroke-width="2"/>')
# phase boundary (pre-infusion -> extraction) as a taller mark above the rule
pb = x0 + (x1 - x0) * 0.08
ruler.append(f'<line x1="{pb:.1f}" y1="{yb-8}" x2="{pb:.1f}" y2="{yb}" stroke="{T["ink"]}" stroke-width="1.5" stroke-linecap="round"/>')
screen("screen-4-brewing", f"""
<div class="c lbl" style="top:92px">Extraction</div>
<div class="c fig" style="top:160px;font-size:92px">{fig(("32","s"),("36","g"))}</div>
<div class="cap" style="position:absolute;left:{x1+10}px;top:{yb-9}px">40</div>
<div class="c cap" style="top:432px">Stops at 40 g</div>
""", gauges(C, C, 240, 92.6, 93, 8.8, 9) + "".join(ruler) + control(240, 380, 38, g_stop))

# 5 steam -------------------------------------------------------------
screen("screen-5-steam", f"""
<div class="c title" style="top:74px">Steam</div>
<div class="c fig" style="top:138px;font-size:104px">{fig(("128","°C"))}</div>
<div class="c fig" style="top:262px;font-size:30px;color:var(--roast)">{fig(("135","°C"))}</div>
<div class="c cap" style="top:432px">Start steam</div>
""", gauges(C, C, 240, 128, 135, 0) + control(150, 276, 24, g_minus, T["gradMajor"], 1.5)
    + control(330, 276, 24, g_plus, T["gradMajor"], 1.5) + control(240, 380, 38, g_steam))

# 6 profile picker ----------------------------------------------------
rows = [("Blooming", 20, "#C2B4A5", 96), ("Turbo shot", 24, T["haze"], 138),
        ("Classic 9 bar", 36, T["ink"], 192), ("Londinium lever", 24, T["haze"], 286), ("Allongé", 20, "#C2B4A5", 326)]
rb = []
for n, s, col, y in rows:
    rb.append(f'<div class="c" style="top:{y - s*0.6:.0f}px;font:400 {s}px/1.2 var(--serif);color:{col}">{n}</div>')
screen("screen-6-profiles", f"""
<div class="c cap" style="top:48px">Profiles</div>
{''.join(rb)}
<div class="c sent" style="top:226px;font-size:14px"><span class="fig" style="font-size:20px">{fig(("93","°C"),("36","g"),("30","s"))}</span></div>
""", gauges(C, C, 240, 93, 93, 0)
    + f'<line x1="62" y1="200" x2="84" y2="200" stroke="{T["ink"]}" stroke-width="2" stroke-linecap="round"/>'
    + f'<line x1="396" y1="200" x2="418" y2="200" stroke="{T["ink"]}" stroke-width="2" stroke-linecap="round"/>'
    + control(240, 396, 32, g_check))

# 7 error -------------------------------------------------------------
err_mark = (f'<circle cx="240" cy="96" r="15" fill="none" stroke="{T["rust"]}" stroke-width="2"/>'
            f'<path d="M240 88 V97" stroke="{T["rust"]}" stroke-width="2.2" stroke-linecap="round"/>'
            f'<circle cx="240" cy="103" r="1.6" fill="{T["rust"]}"/>')
screen("screen-7-error", f"""
<div class="c title" style="top:132px">Temperature sensor<br>is not responding</div>
<div class="c body" style="top:222px;left:84px;right:84px">The heater is off, so nothing<br>can overheat. Check the probe<br>cable, then restart.</div>
<div class="c cap" style="top:432px">Restart</div>
""", gauges(C, C, 240, None, None, 0, temp_state="error") + err_mark + control(240, 380, 38, g_restart))


# ---------------------------------------------------------------- web
WEB_CSS = """
body{background:var(--paper)}
a{color:inherit;text-decoration:none}
.nav a{font:600 16px/1 var(--sans);color:var(--roast);position:relative;padding:8px 0}
.nav a.on{color:var(--ink)}
.nav a.on::after{content:"";position:absolute;left:50%;bottom:-6px;width:16px;height:2.5px;margin-left:-8px;border-radius:2px;background:var(--rust)}
.mode{font:600 16px/1 var(--sans);color:var(--haze);position:relative;padding:6px 0}
.mode.on{color:var(--ink)}
.mode.on::after{content:"";position:absolute;left:50%;bottom:-8px;width:14px;height:2.5px;margin-left:-7px;border-radius:2px;background:var(--rust)}
.cap{font:600 14px/1.3 var(--sans);color:var(--haze)}
.sent{font:500 16px/1.45 var(--sans);color:var(--roast)}
.sent .fig{font-size:1.45em;color:var(--ink)}
.h2{font:400 28px/1.1 var(--serif);color:var(--ink)}
.link{font:600 15px/1 var(--sans);color:var(--roast);text-decoration:underline;text-decoration-color:rgba(92,71,59,.35);text-underline-offset:4px}
.ctl{cursor:pointer;transition:transform 160ms var(--ease-out)}
.ctl:active{transform:scale(.97)}
"""


def web(name, w, h, body, extra_css=""):
    html = f"""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>B Manometer: {name}</title><style>{BASE_CSS}{WEB_CSS}{extra_css}</style></head>
<body style="width:{w}px;min-height:{h}px;position:relative;overflow:hidden">{body}</body></html>"""
    with open(os.path.join(HERE, f"{name}.html"), "w") as f:
        f.write(html)


# shot data (28 s)
def shot():
    P, W, Tt = [], [], []
    for k in range(0, 281):
        t = k / 10
        if t < 2: p = 2.5 * t / 2
        elif t < 8: p = 2.5
        elif t < 11: p = 2.5 + 6.6 * (t - 8) / 3
        else: p = 9.1 - 1.2 * (t - 11) / 17
        p += 0.08 * math.sin(t * 2.3) * (t > 11)
        w = 0 if t < 9 else 36.4 * ((t - 9) / 19) ** 1.12
        tt = 93 - 0.7 * math.exp(-((t - 10) / 3) ** 2) + 0.05 * math.sin(t)
        P.append((t, p)); W.append((t, w)); Tt.append((t, tt))
    return P, W, Tt


def chart(x, y, w, h, small=False):
    P, W, Tt = shot()
    tmax = 30
    X = lambda t: x + w * t / tmax
    out = []
    # time ruler along the bottom: 1 s minor, 5 s major, labels every 10 s
    out.append(f'<line x1="{x}" y1="{y+h}" x2="{x+w}" y2="{y+h}" stroke="{T["grad"]}" stroke-width="1.5"/>')
    step = 1 if not small else 5
    for s in range(0, tmax + 1, step):
        major = s % 5 == 0
        out.append(f'<line x1="{X(s):.1f}" y1="{y+h}" x2="{X(s):.1f}" y2="{y+h+(9 if major else 5)}" '
                   f'stroke="{T["gradMajor"] if major else T["grad"]}" stroke-width="{1.5 if major else 1}"/>')
        if s % 10 == 0:
            out.append(f'<text x="{X(s):.1f}" y="{y+h+26}" text-anchor="middle" font-family="Nunito" font-weight="600" '
                       f'font-size="12" fill="{T["haze"]}">{s}{" s" if s == tmax and not small else ""}</text>')
    # pressure scale ticks on the left (0..12 bar), weight on the right (0..40 g)
    if not small:
        for b in range(0, 13):
            yy = y + h - h * b / 12
            major = b % 3 == 0
            out.append(f'<line x1="{x-(9 if major else 5)}" y1="{yy:.1f}" x2="{x}" y2="{yy:.1f}" '
                       f'stroke="{T["gradMajor"] if major else T["grad"]}" stroke-width="{1.5 if major else 1}"/>')
            if major and b:
                out.append(f'<text x="{x-16}" y="{yy+4:.1f}" text-anchor="end" font-family="Nunito" font-weight="600" '
                           f'font-size="12" fill="{T["roast"]}">{b}</text>')
        for g in range(0, 41, 5):
            yy = y + h - h * g / 40
            major = g % 10 == 0
            out.append(f'<line x1="{x+w}" y1="{yy:.1f}" x2="{x+w+(9 if major else 5)}" y2="{yy:.1f}" '
                       f'stroke="{T["gradMajor"] if major else T["grad"]}" stroke-width="{1.5 if major else 1}"/>')
            if major and g:
                out.append(f'<text x="{x+w+16}" y="{yy+4:.1f}" font-family="Nunito" font-weight="600" '
                           f'font-size="12" fill="{T["ink"]}">{g}</text>')
    # phase boundary
    out.append(f'<line x1="{X(8):.1f}" y1="{y+h-10}" x2="{X(8):.1f}" y2="{y+h}" stroke="{T["ink"]}" stroke-width="1.5"/>')
    if not small:
        out.append(f'<text x="{X(4):.1f}" y="{y+h-16}" text-anchor="middle" font-family="Nunito" font-weight="600" font-size="12" fill="{T["haze"]}">Pre-infusion</text>')
        out.append(f'<text x="{X(19):.1f}" y="{y+h-16}" text-anchor="middle" font-family="Nunito" font-weight="600" font-size="12" fill="{T["haze"]}">Extraction</text>')

    def poly(pts, fy, col, wd, dash=""):
        d = " ".join(f"{X(t):.1f},{fy(v):.1f}" for t, v in pts[::2])
        return (f'<polyline points="{d}" fill="none" stroke="{col}" stroke-width="{wd}" '
                f'stroke-linejoin="round" stroke-linecap="round" {dash}/>')
    out.append(poly(Tt, lambda v: y + h - h * (v - 80) / 20, T["caramel"], 1.5))
    out.append(poly(W, lambda v: y + h - h * v / 40, T["ink"], 2))
    out.append(poly(P, lambda v: y + h - h * v / 12, T["roast"], 2, 'stroke-dasharray="0.1 4.2"' if False else ""))
    # end points
    out.append(f'<circle cx="{X(28):.1f}" cy="{y+h-h*36.4/40:.1f}" r="3.5" fill="{T["paper"]}" stroke="{T["ink"]}" stroke-width="2"/>')
    return "".join(out)


def instrument(cx, cy, R, temp, tset, pres):
    return gauges(cx, cy, R, temp, tset, pres, 9)


nav = ''.join(f'<a class="{"on" if i == 0 else ""}" href="#">{t}</a>' for i, t in enumerate(["Machine", "Profiles", "Shots", "Settings"]))
hist = [("Yesterday, 18:02", ("29", "s"), ("35.8", "g"), "Classic 9 bar"),
        ("Yesterday, 07:51", ("31", "s"), ("38.0", "g"), "Turbo shot"),
        ("Tuesday, 07:44", ("27", "s"), ("36.1", "g"), "Classic 9 bar")]
hist_rows = "".join(
    f'<div style="display:grid;grid-template-columns:170px 200px 1fr;align-items:baseline;padding:10px 0">'
    f'<span class="cap">{d}</span><span class="fig" style="font-size:26px">{fig(a, b)}</span>'
    f'<span class="sent" style="font-size:15px">{p}</span></div>' for d, a, b, p in hist)

ICX, ICY, IR = 440, 500, 290
web("web-dashboard-desktop", 1440, 900, f"""
<header style="position:absolute;left:64px;right:64px;top:36px;display:flex;align-items:center;justify-content:space-between">
  <div style="display:flex;align-items:center;gap:12px">{LOGO.format(s=34)}<span class="serif" style="font-size:25px">AnitaMate</span></div>
  <nav class="nav" style="display:flex;gap:40px">{nav}</nav>
  <span class="cap">anitamate.local</span>
</header>
<svg style="position:absolute;left:0;top:0" width="1440" height="900">{instrument(ICX, ICY, IR, 92.9, 93, 0)}
  {control(ICX, 662, 40, lambda a, b: g_play(a, b, 1.05))}</svg>
<div style="position:absolute;left:{ICX-200}px;width:400px;top:268px;display:flex;justify-content:center;gap:34px">
  <span class="mode on">Brew</span><span class="mode">Steam</span><span class="mode">Water</span></div>
<div style="position:absolute;left:{ICX-200}px;width:400px;top:328px;text-align:center">
  <span class="serif" style="font-size:30px">Classic 9 bar</span>
  <svg width="16" height="12" style="margin-left:6px">{g_chev_down(8, 6)}</svg>
  <div class="sent" style="margin-top:2px">36 g in 30 s at 93 °C</div></div>
<div class="fig" style="position:absolute;left:{ICX-260}px;width:520px;top:436px;text-align:center;font-size:82px">{fig(("92.9","°C"),("0.0","bar"))}</div>
<div class="cap" style="position:absolute;left:{ICX-200}px;width:400px;top:548px;text-align:center">Ready, steady for 6 minutes</div>
<div class="cap" style="position:absolute;left:{ICX-200}px;width:400px;top:716px;text-align:center">Brew, or hold to flush</div>

<section style="position:absolute;left:836px;width:520px;top:166px">
  <div style="display:flex;align-items:baseline;justify-content:space-between">
    <span class="h2">Last shot</span><span class="cap">Today, 07:48, Classic 9 bar</span></div>
  <div class="fig" style="font-size:60px;margin-top:20px">{fig(("28","s"),("36.4","g"))}</div>
  <div class="sent" style="margin-top:12px">From 18.2 g, ratio 1 : 2.0, peak 9.1 bar</div>
  <svg width="580" height="262" style="display:block;margin:24px 0 0 -40px">{chart(40, 14, 490, 200)}</svg>
  <div class="cap" style="margin-top:-2px"><span style="color:var(--roast)">Pressure</span> in bar, left. <span style="color:var(--ink)">Weight</span> in grams, right. <span style="color:var(--caramel)">Temperature</span>, 80 to 100 °C.</div>
  <div style="margin-top:34px"><div class="cap" style="color:var(--roast);margin-bottom:4px">Earlier</div>{hist_rows}</div>
</section>
""")

# phone dashboard ----------------------------------------------------
PCX, PCY, PR = 195, 282, 168
pnav = ''.join(f'<a class="{"on" if i == k else ""}" href="#">{t}</a>' for i, t in enumerate(["Machine", "Profiles", "Shots", "Settings"]) for k in [0])
PHONE_CSS = """
.bar{position:absolute;left:0;right:0;bottom:0;height:72px;padding:0 28px 18px;display:flex;justify-content:space-between;align-items:center;background:var(--paper)}
.bar a{font-size:15px}
"""


def phone_header():
    return (f'<header style="position:absolute;left:22px;right:22px;top:20px;display:flex;align-items:center;justify-content:space-between">'
            f'<div style="display:flex;align-items:center;gap:10px">{LOGO.format(s=28)}<span class="serif" style="font-size:22px">AnitaMate</span></div>'
            f'<svg width="22" height="20">{g_wifi(11, 9, T["roast"])}</svg></header>')


def phone_nav(active):
    return '<nav class="nav bar">' + ''.join(
        f'<a class="{"on" if t == active else ""}" href="#">{t}</a>' for t in ["Machine", "Profiles", "Shots", "Settings"]) + '</nav>'


web("web-dashboard-phone", 390, 844, f"""
{phone_header()}
<div style="position:absolute;left:0;right:0;top:78px;display:flex;justify-content:center;gap:30px">
  <span class="mode on">Brew</span><span class="mode">Steam</span><span class="mode">Water</span></div>
<svg style="position:absolute;left:0;top:0" width="390" height="844">{instrument(PCX, PCY, PR, 92.9, 93, 0)}
  {control(PCX, 384, 30, g_play)}</svg>
<div style="position:absolute;left:0;right:0;top:168px;text-align:center"><span class="serif" style="font-size:22px">Classic 9 bar</span>
  <svg width="14" height="10" style="margin-left:4px">{g_chev_down(7, 5)}</svg>
  <div class="cap" style="color:var(--roast)">36 g in 30 s at 93 °C</div></div>
<div class="fig" style="position:absolute;left:0;right:0;top:250px;text-align:center;font-size:46px">{fig(("92.9","°C"),("0.0","bar"))}</div>
<div class="cap" style="position:absolute;left:0;right:0;top:306px;text-align:center">Ready</div>
<div class="cap" style="position:absolute;left:0;right:0;top:426px;text-align:center">Brew, or hold to flush</div>
<section style="position:absolute;left:24px;right:24px;top:490px">
  <div style="display:flex;align-items:baseline;justify-content:space-between"><span class="h2" style="font-size:22px">Last shot</span><span class="cap">Today, 07:48</span></div>
  <div class="fig" style="font-size:38px;margin-top:12px">{fig(("28","s"),("36.4","g"))}</div>
  <div class="sent" style="font-size:14px;margin-top:6px">From 18.2 g, ratio 1 : 2.0, peak 9.1 bar</div>
  <svg width="342" height="128" style="display:block;margin-top:14px">{chart(10, 6, 322, 86, small=True)}</svg>
</section>
{phone_nav("Machine")}
""", PHONE_CSS)

# phone profiles list ------------------------------------------------
def trace(kind):
    shapes = {
        "classic": [(0, 0), (6, 2.5), (20, 2.5), (28, 9), (84, 8)],
        "turbo": [(0, 0), (8, 6), (84, 5.6)],
        "bloom": [(0, 0), (6, 2.5), (14, 2.5), (18, 0.4), (40, 0.4), (48, 8.5), (84, 6)],
        "lever": [(0, 0), (10, 3), (24, 3), (30, 9), (84, 4)],
        "allonge": [(0, 0), (10, 5.5), (84, 5)],
        "flat6": [(0, 0), (8, 6), (84, 6)],
        "flush": [(0, 0), (4, 1.5), (84, 1.5)],
        "descale": [(0, 0), (8, 3), (24, 3), (28, 0), (48, 0), (52, 3), (84, 3)],
    }
    pts = " ".join(f"{x:.0f},{30 - v * 2.5:.1f}" for x, v in shapes[kind])
    ticks = "".join(f'<line x1="{x}" y1="31" x2="{x}" y2="{35 if x % 42 == 0 else 33}" stroke="{T["grad"]}" stroke-width="1"/>' for x in range(0, 85, 14))
    return (f'<svg width="86" height="36" viewBox="-1 0 86 36"><line x1="0" y1="31" x2="84" y2="31" stroke="{T["grad"]}" stroke-width="1"/>'
            f'{ticks}<polyline points="{pts}" fill="none" stroke="{T["roast"]}" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round"/></svg>')


def prow(name, spec, kind, sel=False):
    idx = (f'<span style="position:absolute;left:-16px;top:13px;width:3px;height:20px;border-radius:2px;background:var(--rust)"></span>' if sel else "")
    return (f'<div style="position:relative;display:flex;align-items:center;justify-content:space-between;padding:12px 0">{idx}'
            f'<div><div class="serif" style="font-size:22px;line-height:1.2;color:var(--ink)">{name}</div>'
            f'<div class="sent" style="font-size:14px;margin-top:2px">{spec}</div></div>{trace(kind)}</div>')


def spec(t, g, s):
    return f'<span class="fig" style="font-size:19px;color:var(--roast)">{fig((t, "°C"), (g, "g"), (s, "s"))}</span>'


web("web-profiles-phone", 390, 844, f"""
{phone_header()}
<div style="position:absolute;left:24px;right:24px;top:84px;display:flex;align-items:baseline;justify-content:space-between">
  <span class="serif" style="font-size:36px">Profiles</span><a class="link" href="#">New profile</a></div>
<section style="position:absolute;left:36px;right:22px;top:152px">
  <div class="cap" style="color:var(--roast);margin-bottom:2px">Favourites</div>
  {prow("Classic 9 bar", spec("93", "36", "30"), "classic", True)}
  {prow("Turbo shot", spec("92", "45", "15"), "turbo")}
  {prow("Blooming espresso", spec("94", "40", "42"), "bloom")}
  <div class="cap" style="color:var(--roast);margin:22px 0 2px">All profiles</div>
  {prow("Londinium lever", spec("93", "36", "35"), "lever")}
  {prow("Allongé", spec("94", "90", "40"), "allonge")}
  {prow("Flat 6 bar", spec("93", "38", "32"), "flat6")}
  <div class="cap" style="color:var(--roast);margin:22px 0 2px">Care</div>
  {prow("Backflush", '<span class="cap">5 cycles, about 2 min</span>', "descale")}
</section>
{phone_nav("Profiles")}
""", PHONE_CSS)

print("ok")
