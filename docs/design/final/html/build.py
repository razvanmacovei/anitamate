#!/usr/bin/env python3
"""AnitaMate final design ("Manometer", refined): generates every mockup as a
self-contained HTML page.  Run:  python3 build.py && ./render.sh

All geometry is the geometry in ../spec.md: arcs, lines, circles and labels
only, so every element maps 1:1 to LVGL 8.4 (custom side-scale widget,
lv_line, lv_label, lv_obj circles) and to SVG/CSS on the web.
"""
import math, os

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = "file:///Users/razvanmac/Repositories/Crema/crema/assets/fonts"

# ------------------------------------------------------------------ tokens
# Every value is RGB565-exact, so the mockups show what the panel shows.
T = dict(
    paper="#F7EFE6",      # ground (screen + web page)          565 0xF77C
    porcelain="#FBF8F2",  # web: raised sheet, hovered row
    well="#EDE5D9",       # web: input fill
    press="#E6DBCE",      # pressed fill of an outline control  565 0xE6D9
    ink="#292019",        # text, hero numerals, glyphs         565 0x2903
    roast="#5A493A",      # secondary text, pressure value arc  565 0x5A47
    haze="#8C7D6B",       # units only                          565 0x8BED
    grad="#CEBEAD",       # arc track, separators               565 0xCDF5
    scale="#AD9A84",      # printed graduations, secondary rings 565 0xACD0
    caramel="#AD7942",    # temperature value arc               565 0xABC8
    rust="#8C3D21",       # the mark: setpoint, selection, primary ring, fault
    cream="#F7E7D6",      # logo bean
    sage="#6B7D63",       # web: connected dot only
    bezel="#121010",      # outside the glass (mockups only)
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
:root{--paper:%(paper)s;--porcelain:%(porcelain)s;--well:%(well)s;--press:%(press)s;--ink:%(ink)s;--roast:%(roast)s;
--haze:%(haze)s;--grad:%(grad)s;--scale:%(scale)s;--caramel:%(caramel)s;--rust:%(rust)s;--sage:%(sage)s;--bezel:%(bezel)s;
--serif:"Fraunces Soft",Georgia,serif;--sans:"Nunito",system-ui,sans-serif;
--ease-out:cubic-bezier(0.23,1,0.32,1);--ease-in-out:cubic-bezier(0.77,0,0.175,1)}
*{box-sizing:border-box}
html,body{margin:0}
body{font:500 16px/1.45 var(--sans);color:var(--ink);-webkit-font-smoothing:antialiased}
.fig{font-family:var(--serif);font-weight:400;letter-spacing:-.01em;white-space:nowrap;line-height:1}
.fig i{display:inline-block;width:.56em;text-align:center;font-style:normal}
.fig i.p{width:.26em}
.fig u{text-decoration:none;font-family:var(--sans);font-weight:600;color:var(--haze);font-size:max(.36em,12px);letter-spacing:0;margin-left:.14em}
.fig .sep{display:inline-block;width:2px;height:.6em;background:var(--scale);margin:0 .32em;vertical-align:-.02em}
.serif{font-family:var(--serif);font-weight:400}
""" % dict(T, F=FONTS)


def fig(*parts, sep=True):
    """fig(("32","s"),("36","g")) -> 32 s | 36 g, digits in fixed cells."""
    out = []
    for n, (num, unit) in enumerate(parts):
        if n:
            out.append('<b class="sep"></b>' if sep else '<span style="display:inline-block;width:.7em"></span>')
        s = "".join(f"<i>{c}</i>" if c.isdigit() else (f'<i class="p">{c}</i>' if c in ".:" else c) for c in num)
        if unit:
            s += f"<u>{unit}</u>"
        out.append(s)
    return "".join(out)


# ------------------------------------------------------------------ geometry
def pt(cx, cy, r, a):
    a = math.radians(a)
    return cx + r * math.cos(a), cy + r * math.sin(a)


def line(cx, cy, r1, r2, a, col, w):
    x1, y1 = pt(cx, cy, r1, a)
    x2, y2 = pt(cx, cy, r2, a)
    return (f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" stroke="{col}" '
            f'stroke-width="{w}" stroke-linecap="round"/>')


def arc(cx, cy, r, a0, a1, col, w, cap="round"):
    """Arc drawn clockwise (screen coordinates, y down) from a0 to a1 degrees."""
    if a1 < a0:
        a0, a1 = a1, a0
    if a1 - a0 < 0.05:
        return ""
    x0, y0 = pt(cx, cy, r, a0)
    x1, y1 = pt(cx, cy, r, a1)
    large = 1 if a1 - a0 > 180 else 0
    return (f'<path d="M{x0:.2f} {y0:.2f} A{r} {r} 0 {large} 1 {x1:.2f} {y1:.2f}" fill="none" stroke="{col}" '
            f'stroke-width="{w}" stroke-linecap="{cap}"/>')


# Side scales.  0 deg = 3 o'clock, angles grow clockwise (LVGL convention).
TEMP = dict(lo=0, hi=160, a0=130, a1=230, majors=(0, 40, 80, 120, 160))   # left, bottom -> top
PRES = dict(lo=0, hi=12, a0=50, a1=-50, majors=(0, 3, 6, 9, 12))         # right, bottom -> top


def ang(sc, v):
    v = max(sc["lo"], min(sc["hi"], v))
    f = (v - sc["lo"]) / (sc["hi"] - sc["lo"])
    return sc["a0"] + f * (sc["a1"] - sc["a0"])


def side(cx, cy, R, sc, value, setpoint, col, state="ok", k=1.0):
    """One side scale: 2 px track, five printed graduations inside it, a 4 px
    value arc rising from the bottom, and the rust setpoint index crossing it.
    state: ok | idle (track only) | error (rust dashes, nothing else)."""
    out = []
    lo_a, hi_a = sc["a0"], sc["a1"]
    for m in sc["majors"]:
        a = ang(sc, m)
        out.append(line(cx, cy, R - 17 * k, R - 9 * k, a, T["scale"], 2 * k))
    if state == "error":
        n = 7
        span = hi_a - lo_a
        step = span / (2 * n - 1)
        for i in range(n):
            s0 = lo_a + 2 * i * step
            out.append(arc(cx, cy, R, s0, s0 + step, T["rust"], 3 * k, "butt"))
        return "".join(out)
    out.append(arc(cx, cy, R, lo_a, hi_a, T["grad"], 2 * k))
    if state == "ok" and value is not None and value > sc["lo"]:
        out.append(arc(cx, cy, R, lo_a, ang(sc, value), col, 4 * k))
    if state == "ok" and setpoint is not None:
        out.append(line(cx, cy, R - 12 * k, R + 10 * k, ang(sc, setpoint), T["rust"], 4 * k))
    return "".join(out)


def scales(cx, cy, R, temp=None, tset=None, pres=None, pset=None, tstate="ok", pstate="ok", k=1.0):
    return (side(cx, cy, R, TEMP, temp, tset, T["caramel"], tstate, k)
            + side(cx, cy, R, PRES, pres, pset, T["roast"], pstate, k))


# ------------------------------------------------------------------ glyphs (2 px line art)
def control(cx, cy, r, glyph, kind="primary", disabled=False):
    stroke = {"primary": T["rust"], "secondary": T["scale"], "quiet": T["grad"]}[kind]
    w = 2 if kind == "primary" else 1.5
    if disabled:
        stroke = T["grad"]
    g = glyph(cx, cy, T["grad"] if disabled else T["ink"])
    return f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="{stroke}" stroke-width="{w}"/>' + g


def P(d, col, w=2):
    return (f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" stroke-linecap="round" '
            f'stroke-linejoin="round"/>')


def g_play(cx, cy, c):
    x = cx + 2
    return P(f"M{x-7} {cy-10} L{x+10} {cy} L{x-7} {cy+10} Z", c)


def g_stop(cx, cy, c):
    return f'<rect x="{cx-9}" y="{cy-9}" width="18" height="18" rx="2.5" fill="none" stroke="{c}" stroke-width="2"/>'


def g_check(cx, cy, c):
    return P(f"M{cx-10} {cy+1} L{cx-3} {cy+8} L{cx+11} {cy-8}", c)


def g_plus(cx, cy, c):
    return P(f"M{cx-8} {cy} H{cx+8} M{cx} {cy-8} V{cy+8}", c)


def g_minus(cx, cy, c):
    return P(f"M{cx-8} {cy} H{cx+8}", c)


def g_power(cx, cy, c):
    return P(f"M{cx-6.5} {cy-5.5} A9 9 0 1 0 {cx+6.5} {cy-5.5} M{cx} {cy-11} V{cy-2}", c, 1.8)


def g_restart(cx, cy, c):
    return P(f"M{cx+9} {cy-4} A10 10 0 1 0 {cx+10} {cy+3} M{cx+10} {cy-12} V{cy-4} H{cx+2}", c)


def g_steam(cx, cy, c):
    return "".join(P(f"M{cx+dx} {cy+11} c-4 -4 4 -7 0 -11 c-4 -4 4 -7 0 -11", c) for dx in (-8, 0, 8))


def g_flush(cx, cy, c):
    # group head: a bar with three falling strokes
    return P(f"M{cx-11} {cy-9} H{cx+11} M{cx-6} {cy-3} V{cy} M{cx} {cy-3} V{cy} M{cx+6} {cy-3} V{cy} "
             f"M{cx-6} {cy+5} V{cy+8} M{cx} {cy+5} V{cy+8} M{cx+6} {cy+5} V{cy+8}", c)


def g_adjust(cx, cy, c):
    return (P(f"M{cx-11} {cy-5} H{cx+11} M{cx-11} {cy+5} H{cx+11}", c, 1.8)
            + f'<circle cx="{cx-4}" cy="{cy-5}" r="3.2" fill="{T["paper"]}" stroke="{c}" stroke-width="1.8"/>'
            + f'<circle cx="{cx+5}" cy="{cy+5}" r="3.2" fill="{T["paper"]}" stroke="{c}" stroke-width="1.8"/>')


def g_next(cx, cy, c):
    return P(f"M{cx-3} {cy-9} L{cx+5} {cy} L{cx-3} {cy+9}", c)


def g_back(cx, cy, c):
    return P(f"M{cx+3} {cy-9} L{cx-5} {cy} L{cx+3} {cy+9}", c)


def g_save(cx, cy, c):
    return P(f"M{cx} {cy-10} V{cy+4} M{cx-6} {cy-2} L{cx} {cy+4} L{cx+6} {cy-2} M{cx-10} {cy+10} H{cx+10}", c)


def g_savenew(cx, cy, c):
    return P(f"M{cx-9} {cy-4} H{cx+3} M{cx-3} {cy-10} V{cy+2} M{cx-10} {cy+10} H{cx+10} M{cx+6} {cy-10} V{cy+4}", c)


def g_chev_down(cx, cy, c, s=5):
    return P(f"M{cx-s} {cy-s/2} L{cx} {cy+s/2} L{cx+s} {cy-s/2}", c, 1.8)


def g_wifi(cx, cy, c):
    return (P(f"M{cx-9} {cy-3} A13 13 0 0 1 {cx+9} {cy-3} M{cx-5.5} {cy+1} A8 8 0 0 1 {cx+5.5} {cy+1}", c, 1.7)
            + f'<circle cx="{cx}" cy="{cy+5}" r="1.7" fill="{c}"/>')


def g_scale(cx, cy, c, w=1.7):
    return P(f"M{cx-10} {cy+6} H{cx+10} M{cx-7} {cy+6} L{cx-5} {cy-3} H{cx+5} L{cx+7} {cy+6} M{cx-3} {cy-6} H{cx+3}", c, w)


def g_cup(cx, cy, c):
    return P(f"M{cx-9} {cy-6} H{cx+7} V{cy+2} A6 6 0 0 1 {cx+1} {cy+8} H{cx-3} A6 6 0 0 1 {cx-9} {cy+2} Z "
             f"M{cx+7} {cy-3} A3.5 3.5 0 0 1 {cx+7} {cy+4}", c, 1.8)


def g_update(cx, cy, c):
    return P(f"M{cx} {cy-9} V{cy+3} M{cx-5} {cy-2} L{cx} {cy+3} L{cx+5} {cy-2} M{cx-8} {cy+8} H{cx+8}", c, 1.7)


def g_water(cx, cy, c):
    return P(f"M{cx} {cy-10} C{cx-6} {cy-2} {cx-8} {cy+2} {cx-8} {cy+4} A8 8 0 0 0 {cx+8} {cy+4} "
             f"C{cx+8} {cy+2} {cx+6} {cy-2} {cx} {cy-10} Z", c, 1.8)


def g_bang(cx, cy, c):
    return (f'<circle cx="{cx}" cy="{cy}" r="15" fill="none" stroke="{c}" stroke-width="2"/>'
            + P(f"M{cx} {cy-8} V{cy+1}", c, 2.2) + f'<circle cx="{cx}" cy="{cy+7}" r="1.7" fill="{c}"/>')


# ------------------------------------------------------------------ round screen page
SCREEN_CSS = """
body{width:480px;height:480px;background:var(--bezel);overflow:hidden}
.disc{position:absolute;left:0;top:0;width:480px;height:480px;border-radius:50%;background:var(--paper);overflow:hidden}
.disc svg.g{position:absolute;left:0;top:0}
.c{position:absolute;left:0;right:0;text-align:center}
.a{position:absolute}
.t34{font:400 34px/1.1 var(--serif);color:var(--ink)}
.t26{font:400 26px/1.15 var(--serif);color:var(--roast)}
.l22{font:600 22px/1.25 var(--sans);color:var(--roast)}
.l18{font:600 18px/1.35 var(--sans);color:var(--roast)}
.fig.x112{font-size:112px;color:var(--ink)} .fig.x112 u{font-size:32px}
.fig.x92{font-size:92px;color:var(--ink)} .fig.x92 u{font-size:32px}
.fig.x26{font-size:26px;color:var(--roast)} .fig.x26 u{font-size:18px}
.fig.x34{font-size:34px;color:var(--ink)} .fig.x34 u{font-size:18px}
.lnk{text-decoration:underline;text-decoration-thickness:1.5px;text-underline-offset:4px;text-decoration-color:var(--scale)}
"""


def screen(name, body, svg):
    html = f"""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><title>AnitaMate: {name}</title>
<style>{BASE_CSS}{SCREEN_CSS}</style></head><body><div class="disc">
<svg class="g" width="480" height="480" viewBox="0 0 480 480">{svg}</svg>
{body}
</div></body></html>"""
    with open(os.path.join(HERE, f"{name}.html"), "w") as f:
        f.write(html)


C, R = 240, 226
HANDLE = ""


def label_under(cx, y, text):
    return f'<div class="a l18" style="left:{cx-80}px;width:160px;top:{y}px;text-align:center">{text}</div>'


# 01 standby -----------------------------------------------------------
screen("screen-01-standby", f"""
<div class="c fig x112" style="top:132px">{fig(("7:42", ""))}</div>
<div class="c l22" style="top:262px">Warming up, ready in about 4 min</div>
<div class="c" style="top:374px">{LOGO.format(s=44)}</div>
""", scales(C, C, R, 78, 93, None, None, pstate="idle"))

# 02 menu --------------------------------------------------------------
items = [("Brew", True), ("Steam", False), ("Water", False), ("Profiles", False), ("Info", False)]
y0, pitch, xi = 116, 60, 158
msvg = [f'<line x1="{xi}" y1="{y0}" x2="{xi}" y2="{y0 + pitch*(len(items)-1)}" stroke="{T["grad"]}" stroke-width="2"/>']
mbody = []
for i, (w, cur) in enumerate(items):
    y = y0 + i * pitch
    if cur:
        msvg.append(f'<line x1="{xi-14}" y1="{y}" x2="{xi+16}" y2="{y}" stroke="{T["rust"]}" stroke-width="4" stroke-linecap="round"/>')
        mbody.append(f'<div class="a t34" style="left:{xi+30}px;top:{y-19}px">{w}</div>')
    else:
        msvg.append(f'<line x1="{xi}" y1="{y}" x2="{xi+12}" y2="{y}" stroke="{T["scale"]}" stroke-width="2" stroke-linecap="round"/>')
        mbody.append(f'<div class="a t34" style="left:{xi+30}px;top:{y-19}px;color:var(--roast)">{w}</div>')
screen("screen-02-menu", "".join(mbody), scales(C, C, R, 93, 93, None, None, pstate="idle")
       + "".join(msvg) + control(240, 424, 22, g_power, "secondary"))

# 03 brew ready --------------------------------------------------------
screen("screen-03-brew", f"""
<div class="c t34" style="top:66px">Classic 9 bar <svg width="18" height="14" style="vertical-align:4px">{g_chev_down(9, 7, T["roast"])}</svg></div>
<div class="c fig x112" style="top:124px">{fig(("36", "g"))}</div>
<div class="c l18" style="top:246px"><span class="fig x26">{fig(("30","s"))}</span> &nbsp;at&nbsp; <span class="fig x26">{fig(("93","°C"))}</span></div>
<div class="c l18" style="top:290px"><svg width="26" height="20" style="vertical-align:-3px;margin-right:6px">{g_scale(13, 10, T["roast"])}</svg><span class="fig x26" style="color:var(--ink)">{fig(("0.0","g"))}</span>&nbsp;&nbsp;&nbsp;<span class="lnk">Tare</span></div>
{label_under(150, 420, "Flush")}{label_under(330, 420, "Adjust")}
""", scales(C, C, R, 92.8, 93, None, 9) + control(240, 380, 38, g_play)
    + control(150, 380, 28, g_flush, "secondary") + control(330, 380, 28, g_adjust, "secondary") + HANDLE)

# 04 brew adjust -------------------------------------------------------
adj_svg = (control(112, 150, 28, g_minus, "secondary") + control(368, 150, 28, g_plus, "secondary")
           + control(112, 246, 28, g_minus, "secondary") + control(368, 246, 28, g_plus, "secondary")
           + f'<line x1="190" y1="316" x2="208" y2="316" stroke="{T["rust"]}" stroke-width="3" stroke-linecap="round"/>'
           + control(240, 372, 38, g_check) + control(156, 372, 28, g_save, "secondary")
           + control(324, 372, 28, g_savenew, "secondary"))
screen("screen-04-brew-adjust", f"""
<div class="c l22" style="top:62px">Adjust Classic 9 bar</div>
<div class="c fig x34" style="top:133px">{fig(("93","°C"))}</div>
<div class="c fig x34" style="top:229px">{fig(("36.0","g"))}</div>
<div class="c l18" style="top:282px"><span style="color:var(--ink)">Stop by weight</span>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<span>by time</span></div>
{label_under(156, 410, "Save")}{label_under(324, 410, "Save as new")}
""", scales(C, C, R, 92.8, 93, None, 9) + adj_svg)

# 05 brew confirm (warnings) -------------------------------------------
warn_rows = [(g_water, "The water tank is low"), (g_scale, "The scale is not connected")]
wr = "".join(f'<div class="a l18" style="left:118px;top:{190 + i*44}px;color:var(--ink)">'
             f'<svg width="28" height="24" style="vertical-align:-5px;margin-right:12px">{g(14, 12, T["rust"])}</svg>{t}</div>'
             for i, (g, t) in enumerate(warn_rows))
screen("screen-05-brew-confirm", f"""
<div class="c t34" style="top:104px">Brew anyway?</div>
{wr}
{label_under(170, 420, "Back")}{label_under(310, 420, "Brew anyway")}
""", scales(C, C, R, 92.8, 93, None, 9) + control(170, 380, 28, g_back, "secondary") + control(310, 380, 38, g_play))

# 06 brewing -----------------------------------------------------------
def ruler(x0, x1, y, frac, marks, phase=None, k=1.0):
    out = [f'<line x1="{x0}" y1="{y}" x2="{x1}" y2="{y}" stroke="{T["grad"]}" stroke-width="{2*k}" stroke-linecap="round"/>',
           f'<line x1="{x0}" y1="{y}" x2="{x0+(x1-x0)*frac:.1f}" y2="{y}" stroke="{T["ink"]}" stroke-width="{4*k}" stroke-linecap="round"/>']
    for m in marks:
        x = x0 + (x1 - x0) * m
        out.append(f'<line x1="{x:.1f}" y1="{y+6*k}" x2="{x:.1f}" y2="{y+12*k}" stroke="{T["scale"]}" stroke-width="{2*k}" stroke-linecap="round"/>')
    out.append(f'<line x1="{x1}" y1="{y-10*k}" x2="{x1}" y2="{y+10*k}" stroke="{T["rust"]}" stroke-width="{3*k}" stroke-linecap="round"/>')
    if phase is not None:
        x = x0 + (x1 - x0) * phase
        out.append(f'<line x1="{x:.1f}" y1="{y-10*k}" x2="{x:.1f}" y2="{y-4*k}" stroke="{T["ink"]}" stroke-width="{2*k}" stroke-linecap="round"/>')
    return "".join(out)


screen("screen-06-brewing", f"""
<div class="c l22" style="top:78px">Extraction</div>
<div class="c fig x92" style="top:140px">{fig(("32","s"),("36","g"))}</div>
<div class="a fig x26" style="left:378px;top:272px;color:var(--roast)">{fig(("40","g"))}</div>
<div class="c l18" style="top:316px">Phase 2 of 2, 9 bar</div>
""", scales(C, C, R, 92.4, 93, 8.8, 9) + ruler(120, 360, 284, 36 / 40, [0.25, 0.5, 0.75], 0.12)
    + control(240, 392, 38, g_stop) + HANDLE)

# 07 brew done ---------------------------------------------------------
screen("screen-07-brew-done", f"""
<div class="c l22" style="top:78px">Done</div>
<div class="c fig x112" style="top:126px">{fig(("40.2","g"))}</div>
<div class="c l18" style="top:300px">In <span class="fig x26">{fig(("31","s"))}</span>, from <span class="fig x26">{fig(("18.0","g"))}</span>, ratio 1 : 2.2</div>
""", scales(C, C, R, 92.6, 93, None, None) + ruler(120, 360, 284, 1.0, [0.25, 0.5, 0.75], 0.12)
    + control(240, 392, 38, g_check) + HANDLE)

# 08 brewing, chart mode ----------------------------------------------
def shot(tmax=28):
    P_, W_, F_, T_ = [], [], [], []
    for k in range(0, int(tmax * 10) + 1):
        t = k / 10
        if t < 2: p = 2.5 * t / 2
        elif t < 8: p = 2.5
        elif t < 11: p = 2.5 + 6.6 * (t - 8) / 3
        else: p = 9.1 - 1.2 * (t - 11) / 17
        p += 0.08 * math.sin(t * 2.3) * (t > 11)
        w = 0 if t < 9 else 36.4 * ((t - 9) / 19) ** 1.12
        fl = 0 if t < 8.5 else min(2.4, 0.6 + 1.9 * (1 - math.exp(-(t - 8.5) / 2.5)))
        tt = 93 - 0.7 * math.exp(-((t - 10) / 3) ** 2) + 0.05 * math.sin(t)
        P_.append((t, p)); W_.append((t, w)); F_.append((t, fl)); T_.append((t, tt))
    return P_, W_, F_, T_


def poly(pts, X, Y, col, wd, step=2):
    d = " ".join(f"{X(t):.1f},{Y(v):.1f}" for t, v in pts[::step])
    return (f'<polyline points="{d}" fill="none" stroke="{col}" stroke-width="{wd}" '
            f'stroke-linejoin="round" stroke-linecap="round"/>')


def mini_chart(x, y, w, h, upto, tmax=36):
    P_, W_, F_, T_ = shot(upto)
    X = lambda t: x + w * t / tmax
    out = [f'<line x1="{x}" y1="{y+h}" x2="{x+w}" y2="{y+h}" stroke="{T["grad"]}" stroke-width="2"/>']
    for s in range(0, tmax + 1, 10):
        out.append(f'<line x1="{X(s):.1f}" y1="{y+h+4}" x2="{X(s):.1f}" y2="{y+h+10}" stroke="{T["scale"]}" stroke-width="2" stroke-linecap="round"/>')
    for b in (3, 6, 9, 12):
        yy = y + h - h * b / 12
        out.append(f'<line x1="{x-10}" y1="{yy:.1f}" x2="{x-4}" y2="{yy:.1f}" stroke="{T["scale"]}" stroke-width="2" stroke-linecap="round"/>')
    out.append(poly(F_, X, lambda v: y + h - h * v / 4, T["scale"], 2))
    out.append(poly(W_, X, lambda v: y + h - h * v / 40, T["ink"], 2.5))
    out.append(poly(P_, X, lambda v: y + h - h * v / 12, T["roast"], 2.5))
    return "".join(out)


screen("screen-08-brewing-chart", f"""
<div class="c fig x92" style="top:58px">{fig(("24","s"))}</div>
<div class="c l18" style="top:152px">Extraction</div>
<div class="c l18" style="top:318px">
  <span class="fig x26" style="color:var(--roast)">{fig(("8.9","bar"))}</span>&nbsp;&nbsp;&nbsp;
  <span class="fig x26" style="color:var(--roast)">{fig(("2.1","g/s"))}</span>&nbsp;&nbsp;&nbsp;
  <span class="fig x26" style="color:var(--ink)">{fig(("21.6","g"))}</span></div>
""", scales(C, C, R, 92.2, 93, 8.9, 9) + mini_chart(104, 190, 272, 108, 24) + control(240, 400, 34, g_stop))

# 09 steam -------------------------------------------------------------
def setpoint_screen(name, title, hero, state_line, glyph, cap, temp, tset, extra_body="", extra_svg=""):
    screen(name, f"""
<div class="c t34" style="top:72px">{title}</div>
{extra_body}
<div class="c fig x112" style="top:144px">{hero}</div>
<div class="c l22" style="top:272px">{state_line}</div>
{label_under(240, 428, cap)}
""", scales(C, C, R, temp, tset, None, None, pstate="idle") + control(84, 200, 28, g_minus, "secondary")
           + control(396, 200, 28, g_plus, "secondary") + control(240, 384, 38, glyph) + extra_svg)


setpoint_screen("screen-09-steam", "Steam", fig(("135", "°C")), "Heating, now 128 °C", g_steam, "Start steam", 128, 135)
setpoint_screen("screen-10-water", "Hot water", fig(("90", "°C")), "Ready", g_play, "Pour", 90.2, 90)

# 11 grind -------------------------------------------------------------
screen("screen-11-grind", f"""
<div class="c t34" style="top:62px">Grind</div>
<div class="c l18" style="top:108px"><span style="color:var(--ink)">By weight</span>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;by time</div>
<div class="c fig x112" style="top:150px">{fig(("18.0", "g"))}</div>
<div class="c l18" style="top:278px"><svg width="26" height="20" style="vertical-align:-3px;margin-right:6px">{g_scale(13, 10, T["roast"])}</svg><span class="fig x26" style="color:var(--ink)">{fig(("0.4","g"))}</span>&nbsp;&nbsp;&nbsp;<span class="lnk">Tare</span></div>
""", scales(C, C, R, 93, 93, None, None, pstate="idle")
    + f'<line x1="189" y1="138" x2="207" y2="138" stroke="{T["rust"]}" stroke-width="3" stroke-linecap="round"/>'
    + control(84, 206, 28, g_minus, "secondary") + control(396, 206, 28, g_plus, "secondary")
    + control(240, 384, 38, g_play) + HANDLE)

# 12 info --------------------------------------------------------------
def qr(x, y, size, seed=7):
    n = 25
    m = size / n
    import random
    rnd = random.Random(seed)
    cells = []
    def finder(cx, cy):
        for i in range(7):
            for j in range(7):
                if i in (0, 6) or j in (0, 6) or (2 <= i <= 4 and 2 <= j <= 4):
                    cells.append((cx + i, cy + j))
    finder(0, 0); finder(n - 7, 0); finder(0, n - 7)
    for i in range(n):
        for j in range(n):
            if (i < 8 and j < 8) or (i > n - 9 and j < 8) or (i < 8 and j > n - 9):
                continue
            if rnd.random() < 0.47:
                cells.append((i, j))
    return "".join(f'<rect x="{x+i*m:.2f}" y="{y+j*m:.2f}" width="{m+0.3:.2f}" height="{m+0.3:.2f}" fill="{T["ink"]}"/>' for i, j in cells)


screen("screen-12-info", f"""
<div class="c l22" style="top:58px">Scan to open AnitaMate</div>
<div class="c fig x26" style="top:270px;color:var(--ink)">anitamate.local</div>
<div class="c l18" style="top:306px">Home Wi-Fi, 192.168.1.42</div>
<div class="c l18" style="top:334px">Version 1.6.2, controller 1.6.2</div>
""", scales(C, C, R, 93, 93, None, None, pstate="idle") + qr(176, 104, 128) + control(240, 412, 28, g_back, "secondary"))

# 13 profile picker ----------------------------------------------------
def curve(x, y, w, h, pts, col, wd=2.5, base=True):
    out = []
    if base:
        out.append(f'<line x1="{x}" y1="{y+h}" x2="{x+w}" y2="{y+h}" stroke="{T["grad"]}" stroke-width="2"/>')
    d = " ".join(f"{x + w*px:.1f},{y + h - h*py/10:.1f}" for px, py in pts)
    out.append(f'<polyline points="{d}" fill="none" stroke="{col}" stroke-width="{wd}" stroke-linejoin="round" stroke-linecap="round"/>')
    return "".join(out)


CLASSIC = [(0, 0), (0.07, 2.5), (0.24, 2.5), (0.33, 9), (1, 8)]
screen("screen-13-profiles", f"""
<div class="c t26" style="top:68px;color:var(--roast)">Turbo shot</div>
<div class="c t34" style="top:122px">Classic 9 bar</div>
<div class="c l18" style="top:166px">Short soak, then a steady 9 bar</div>
<div class="c l18" style="top:278px"><span class="fig x26">{fig(("93","°C"))}</span>&nbsp;&nbsp;&nbsp;&nbsp;<span class="fig x26">{fig(("36","g"))}</span>&nbsp;&nbsp;&nbsp;&nbsp;<span class="fig x26">{fig(("30","s"))}</span></div>
<div class="c t26" style="top:326px;color:var(--roast)">Blooming espresso</div>
""", scales(C, C, R, 93, 93, None, None, pstate="idle")
    + f'<line x1="70" y1="142" x2="92" y2="142" stroke="{T["rust"]}" stroke-width="4" stroke-linecap="round"/>'
    + f'<line x1="388" y1="142" x2="410" y2="142" stroke="{T["rust"]}" stroke-width="4" stroke-linecap="round"/>'
    + curve(150, 206, 180, 56, CLASSIC, T["caramel"])
    + control(240, 412, 32, g_check))

# 14 welcome -----------------------------------------------------------
screen("screen-14-welcome", f"""
<div class="c" style="top:42px">{LOGO.format(s=52)}</div>
<div class="c t34" style="top:104px">Welcome to AnitaMate</div>
<div class="c l18" style="top:148px">Scan to set up Wi-Fi and your machine</div>
{label_under(240, 432, "Continue")}
""", qr(184, 186, 112, seed=3) + control(240, 362, 32, g_next) + scales(C, C, R, None, None, None, None, "idle", "idle"))

# 15 error -------------------------------------------------------------
screen("screen-15-error", f"""
<div class="c t34" style="top:118px">The temperature sensor<br>stopped responding</div>
<div class="c l18" style="top:214px;left:92px;right:92px">The heater is off, so nothing can overheat. Check the probe cable, then restart.</div>
<div class="c l18" style="top:300px">Error T1</div>
{label_under(240, 428, "Restart")}
""", scales(C, C, R, None, None, None, None, tstate="error", pstate="idle") + g_bang(240, 84, T["rust"])
    + control(240, 384, 38, g_restart))

# 16 system state (waiting / updating) ---------------------------------
screen("screen-16-updating", f"""
<div class="c fig x112" style="top:118px">{fig(("7:42", ""))}</div>
<div class="c l22" style="top:246px">Updating the display, 64%</div>
<div class="c l18" style="top:330px">Keep the machine on</div>
""", scales(C, C, R, None, None, None, None, "idle", "idle") + ruler(140, 340, 298, 0.64, [0.25, 0.5, 0.75]))

# ================================================================== WEB
WEB_CSS = """
body{background:var(--paper)}
a{color:inherit;text-decoration:none}
.nav a{font:600 16px/1 var(--sans);color:var(--roast);position:relative;padding:8px 0}
.nav a.on{color:var(--ink)}
.nav a.on::after{content:"";position:absolute;left:50%;bottom:-7px;width:18px;height:3px;margin-left:-9px;border-radius:2px;background:var(--rust)}
.mode{font:600 16px/1 var(--sans);color:var(--roast);position:relative;padding:6px 0}
.mode.on{color:var(--ink)}
.mode.on::after{content:"";position:absolute;left:50%;bottom:-8px;width:16px;height:3px;margin-left:-8px;border-radius:2px;background:var(--rust)}
.cap{font:600 14px/1.35 var(--sans);color:var(--roast)}
.sent{font:500 16px/1.5 var(--sans);color:var(--roast)}
.h1{font:400 40px/1.05 var(--serif);color:var(--ink);letter-spacing:-.01em}
.h2{font:400 26px/1.1 var(--serif);color:var(--ink)}
.h3{font:400 21px/1.2 var(--serif);color:var(--ink)}
.lnk{font:600 15px/1 var(--sans);color:var(--roast);text-decoration:underline;text-decoration-color:rgba(90,73,58,.35);text-underline-offset:4px;text-decoration-thickness:1.5px}
.pill{display:inline-flex;align-items:center;height:44px;padding:0 22px;border-radius:22px;border:1.5px solid var(--ink);font:600 16px/1 var(--sans);color:var(--ink);background:none}
.ctl{cursor:pointer;transition:transform 160ms var(--ease-out)}
.ctl:active{transform:scale(.97)}
.field{height:44px;border-radius:12px;background:var(--well);padding:0 14px;display:flex;align-items:center;font:500 16px/1 var(--sans);color:var(--ink)}
.sw{width:46px;height:28px;border-radius:14px;background:var(--grad);position:relative;flex:none}
.sw::after{content:"";position:absolute;top:3px;left:3px;width:22px;height:22px;border-radius:11px;background:var(--porcelain)}
.sw.on{background:var(--ink)} .sw.on::after{left:21px}
.dot{display:inline-block;width:7px;height:7px;border-radius:4px;background:var(--sage);vertical-align:1px}
"""


def web(name, w, h, body, extra_css=""):
    html = f"""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>AnitaMate: {name}</title><style>{BASE_CSS}{WEB_CSS}{extra_css}</style></head>
<body style="width:{w}px;min-height:{h}px;position:relative;overflow:hidden">{body}</body></html>"""
    with open(os.path.join(HERE, f"{name}.html"), "w") as f:
        f.write(html)


def chart(x, y, w, h, upto=28, tmax=30, small=False, live=False):
    """Recorder chart: time ruler, pressure axis left (bar), weight axis right (g),
    phase names, temperature trace.  No box, no grid."""
    P_, W_, F_, T_ = shot(upto)
    X = lambda t: x + w * t / tmax
    out = [f'<line x1="{x}" y1="{y+h}" x2="{x+w}" y2="{y+h}" stroke="{T["grad"]}" stroke-width="1.5"/>']
    for s in range(0, tmax + 1, 5 if small else 1):
        major = s % 5 == 0
        out.append(f'<line x1="{X(s):.1f}" y1="{y+h}" x2="{X(s):.1f}" y2="{y+h+(8 if major else 4)}" '
                   f'stroke="{T["scale"] if major else T["grad"]}" stroke-width="{1.5 if major else 1}"/>')
        if s % 10 == 0:
            out.append(f'<text x="{X(s):.1f}" y="{y+h+24}" text-anchor="middle" font-family="Nunito" font-weight="600" '
                       f'font-size="12" fill="{T["roast"]}">{s}{" s" if s + 10 > tmax else ""}</text>')
    bstep, gstep = (6, 20) if small else (3, 10)
    for b in range(0, 13, 1 if not small else 3):
        yy = y + h - h * b / 12
        major = b % bstep == 0
        out.append(f'<line x1="{x-(8 if major else 4)}" y1="{yy:.1f}" x2="{x}" y2="{yy:.1f}" '
                   f'stroke="{T["scale"] if major else T["grad"]}" stroke-width="{1.5 if major else 1}"/>')
        if major and b:
            out.append(f'<text x="{x-13}" y="{yy+4:.1f}" text-anchor="end" font-family="Nunito" font-weight="600" '
                       f'font-size="12" fill="{T["roast"]}">{b}</text>')
    for g in range(0, 41, 5 if not small else 10):
        yy = y + h - h * g / 40
        major = g % gstep == 0
        out.append(f'<line x1="{x+w}" y1="{yy:.1f}" x2="{x+w+(8 if major else 4)}" y2="{yy:.1f}" '
                   f'stroke="{T["scale"] if major else T["grad"]}" stroke-width="{1.5 if major else 1}"/>')
        if major and g:
            out.append(f'<text x="{x+w+13}" y="{yy+4:.1f}" font-family="Nunito" font-weight="600" '
                       f'font-size="12" fill="{T["ink"]}">{g}</text>')
    out.append(f'<text x="{x-28}" y="{y-10}" font-family="Nunito" font-weight="600" font-size="12" fill="{T["roast"]}">bar</text>')
    out.append(f'<text x="{x+w+13}" y="{y-10}" font-family="Nunito" font-weight="600" font-size="12" fill="{T["ink"]}">g</text>')
    out.append(f'<line x1="{X(8):.1f}" y1="{y+h-10}" x2="{X(8):.1f}" y2="{y+h}" stroke="{T["ink"]}" stroke-width="1.5"/>')
    if not small:
        out.append(f'<text x="{X(4):.1f}" y="{y+h-16}" text-anchor="middle" font-family="Nunito" font-weight="600" font-size="12" fill="{T["roast"]}">Pre-infusion</text>')
        out.append(f'<text x="{X(17):.1f}" y="{y+h-16}" text-anchor="middle" font-family="Nunito" font-weight="600" font-size="12" fill="{T["roast"]}">Extraction</text>')
    out.append(poly(T_, X, lambda v: y + h - h * (v - 80) / 20, T["caramel"], 1.5))
    out.append(poly(W_, X, lambda v: y + h - h * v / 40, T["ink"], 2))
    out.append(poly(P_, X, lambda v: y + h - h * v / 12, T["roast"], 2))
    if live:
        ex, ey = X(upto), y + h - h * W_[-1][1] / 40
        out.append(f'<line x1="{X(upto):.1f}" y1="{y}" x2="{X(upto):.1f}" y2="{y+h}" stroke="{T["grad"]}" stroke-width="1"/>')
        out.append(f'<circle cx="{ex:.1f}" cy="{ey:.1f}" r="4" fill="{T["paper"]}" stroke="{T["ink"]}" stroke-width="2"/>')
    return "".join(out)


NAV = ["Machine", "Profiles", "Shots", "Settings"]


def header(active, w=1440, scale="0.0 g"):
    nav = "".join(f'<a class="{"on" if t == active else ""}" href="#">{t}</a>' for t in NAV)
    return (f'<header style="position:absolute;left:64px;right:64px;top:34px;display:flex;align-items:center;justify-content:space-between">'
            f'<div style="display:flex;align-items:center;gap:12px;width:300px">{LOGO.format(s=34)}<span class="serif" style="font-size:25px">AnitaMate</span></div>'
            f'<nav class="nav" style="display:flex;gap:40px">{nav}</nav>'
            f'<div class="cap" style="width:300px;text-align:right;display:flex;justify-content:flex-end;gap:22px;align-items:center">'
            f'<span><svg width="24" height="18" style="vertical-align:-4px;margin-right:4px">{g_scale(12, 9, T["roast"], 1.6)}</svg>Precisa, {scale}</span>'
            f'<span>Tank 70%</span></div></header>')


hist = [("Today, 07:48", ("28", "s"), ("36.4", "g"), "Classic 9 bar"),
        ("Yesterday, 18:02", ("29", "s"), ("35.8", "g"), "Classic 9 bar"),
        ("Yesterday, 07:51", ("31", "s"), ("38.0", "g"), "Turbo shot")]
hist_rows = "".join(
    f'<div style="display:grid;grid-template-columns:170px 190px 1fr;align-items:baseline;padding:9px 0">'
    f'<span class="cap">{d}</span><span class="fig" style="font-size:26px">{fig(a, b, sep=False)}</span>'
    f'<span class="sent" style="font-size:15px">{p}</span></div>' for d, a, b, p in hist)


def web_control(cx, cy, r, glyph, kind="primary"):
    return control(cx, cy, r, glyph, kind)


# desktop dashboard, mid-shot -----------------------------------------
ICX, ICY, IR = 430, 520, 300
k = 1.25
t_end = pt(ICX, ICY, IR, 230)
p_end = pt(ICX, ICY, IR, -50)
inst = (scales(ICX, ICY, IR, 92.6, 93, 8.7, 9, k=k)
        + ruler(ICX - 150, ICX + 150, 608, 31.2 / 36, [0.25, 0.5, 0.75], 0.1, k=1)
        + control(ICX, 704, 40, g_stop))
web("web-dashboard-desktop", 1440, 900, f"""
{header("Machine", scale="31.2 g")}
<svg style="position:absolute;left:0;top:0" width="1440" height="900">{inst}</svg>
<div class="fig" style="position:absolute;left:{t_end[0]-190:.0f}px;width:170px;text-align:right;top:{t_end[1]-34:.0f}px;font-size:34px;color:var(--ink)">{fig(("92.6","°C"))}</div>
<div class="fig" style="position:absolute;left:{p_end[0]+22:.0f}px;top:{p_end[1]-34:.0f}px;font-size:34px;color:var(--ink)">{fig(("8.7","bar"))}</div>
<div style="position:absolute;left:{ICX-200}px;width:400px;top:316px;display:flex;justify-content:center;gap:34px">
  <span class="mode on">Brew</span><span class="mode">Steam</span><span class="mode">Water</span><span class="mode">Flush</span></div>
<div style="position:absolute;left:{ICX-220}px;width:440px;top:378px;text-align:center">
  <span class="serif" style="font-size:30px">Classic 9 bar</span></div>
<div class="cap" style="position:absolute;left:{ICX-200}px;width:400px;top:428px;text-align:center;font-size:16px">Extraction, 9 bar</div>
<div class="fig" style="position:absolute;left:{ICX-260}px;width:520px;top:468px;text-align:center;font-size:92px">{fig(("24","s"),("31.2","g"))}</div>
<div class="fig" style="position:absolute;left:{ICX+160}px;top:594px;font-size:26px;color:var(--roast)">{fig(("36","g"))}</div>
<div class="cap" style="position:absolute;left:{ICX-200}px;width:400px;top:760px;text-align:center;font-size:16px">Stop</div>

<section style="position:absolute;left:852px;width:500px;top:176px">
  <div style="display:flex;align-items:baseline;justify-content:space-between">
    <span class="h2">This shot</span><span class="cap">Classic 9 bar, from 18.0 g</span></div>
  <svg width="560" height="300" style="display:block;margin:26px 0 0 -36px">{chart(36, 22, 470, 240, upto=24, tmax=36, live=True)}</svg>
  <div class="cap" style="margin-top:-4px;font-weight:500;font-size:15px"><span style="color:var(--roast);font-weight:600">Pressure</span> in bar, left. <span style="color:var(--ink);font-weight:600">Weight</span> in grams, right. <span style="color:var(--caramel);font-weight:600">Temperature</span>, 80 to 100 °C.</div>
  <div style="margin-top:40px"><div class="h3" style="margin-bottom:6px">Earlier</div>{hist_rows}</div>
</section>
""")

# phone dashboard, ready -----------------------------------------------
PCX, PCY, PR = 195, 300, 166
pk = 1.0
pt_end = pt(PCX, PCY, PR, 230)
pp_end = pt(PCX, PCY, PR, -50)
PHONE_CSS = """
.bar{position:absolute;left:0;right:0;bottom:0;height:76px;padding:0 30px 22px;display:flex;justify-content:space-between;align-items:center;background:var(--paper)}
.bar a{font-size:15px}
"""


def phone_header():
    return (f'<header style="position:absolute;left:22px;right:22px;top:20px;display:flex;align-items:center;justify-content:space-between">'
            f'<div style="display:flex;align-items:center;gap:10px">{LOGO.format(s=28)}<span class="serif" style="font-size:22px">AnitaMate</span></div>'
            f'<span class="cap"><svg width="22" height="18" style="vertical-align:-4px;margin-right:3px">{g_scale(11, 9, T["roast"], 1.6)}</svg>0.0 g</span></header>')


def phone_nav(active):
    return '<nav class="nav bar">' + ''.join(
        f'<a class="{"on" if t == active else ""}" href="#">{t}</a>' for t in NAV) + '</nav>'


pinst = (scales(PCX, PCY, PR, 92.9, 93, None, 9, k=pk) + control(PCX, 388, 32, g_play)
         + control(PCX - 80, 384, 22, g_flush, "secondary") + control(PCX + 80, 384, 22, g_adjust, "secondary"))
web("web-dashboard-phone", 390, 844, f"""
{phone_header()}
<div style="position:absolute;left:0;right:0;top:80px;display:flex;justify-content:center;gap:28px">
  <span class="mode on">Brew</span><span class="mode">Steam</span><span class="mode">Water</span><span class="mode">Flush</span></div>
<svg style="position:absolute;left:0;top:0" width="390" height="844">{pinst}</svg>
<div class="fig" style="position:absolute;left:{pt_end[0]-98:.0f}px;width:90px;text-align:right;top:{pt_end[1]-30:.0f}px;font-size:22px">{fig(("92.9","°C"))}</div>
<div class="fig" style="position:absolute;left:{pp_end[0]+8:.0f}px;top:{pp_end[1]-30:.0f}px;font-size:22px">{fig(("0.0","bar"))}</div>
<div style="position:absolute;left:0;right:0;top:186px;text-align:center"><span class="serif" style="font-size:23px">Classic 9 bar</span>
  <svg width="16" height="12" style="margin-left:4px">{g_chev_down(8, 6, T["roast"])}</svg></div>
<div class="fig" style="position:absolute;left:0;right:0;top:232px;text-align:center;font-size:76px">{fig(("36","g"))}</div>
<div class="sent" style="position:absolute;left:0;right:0;top:318px;text-align:center;font-weight:600"><span class="fig" style="font-size:22px;color:var(--roast)">{fig(("30","s"))}</span>&nbsp; at &nbsp;<span class="fig" style="font-size:22px;color:var(--roast)">{fig(("93","°C"))}</span></div>
<div class="cap" style="position:absolute;left:0;right:0;top:448px;text-align:center;font-size:15px">Ready, steady for 6 minutes</div>
<section style="position:absolute;left:24px;right:24px;top:500px">
  <div style="display:flex;align-items:baseline;justify-content:space-between"><span class="h3">Last shot</span><span class="cap">Today, 07:48</span></div>
  <div class="fig" style="font-size:36px;margin-top:10px">{fig(("28","s"),("36.4","g"), sep=False)}</div>
  <svg width="342" height="150" style="display:block;margin-top:10px">{chart(30, 16, 282, 96, upto=28, tmax=30, small=True)}</svg>
</section>
{phone_nav("Machine")}
""", PHONE_CSS)


# profiles ----------------------------------------------------------------
SHAPES = {
    "classic": [(0, 0), (6, 2.5), (20, 2.5), (28, 9), (84, 8)],
    "turbo": [(0, 0), (8, 6), (84, 5.6)],
    "bloom": [(0, 0), (6, 2.5), (14, 2.5), (18, 0.4), (40, 0.4), (48, 8.5), (84, 6)],
    "lever": [(0, 0), (10, 3), (24, 3), (30, 9), (84, 4)],
    "allonge": [(0, 0), (10, 5.5), (84, 5)],
    "flat6": [(0, 0), (8, 6), (84, 6)],
    "descale": [(0, 0), (8, 3), (24, 3), (28, 0), (48, 0), (52, 3), (84, 3)],
}


def trace(kind, col=None):
    pts = " ".join(f"{x:.0f},{30 - v * 2.5:.1f}" for x, v in SHAPES[kind])
    return (f'<svg width="86" height="34" viewBox="-1 0 86 34"><line x1="0" y1="31" x2="84" y2="31" stroke="{T["grad"]}" stroke-width="1.5"/>'
            f'<polyline points="{pts}" fill="none" stroke="{col or T["roast"]}" stroke-width="1.8" stroke-linejoin="round" stroke-linecap="round"/></svg>')


def spec3(t, g, s, size=19):
    return (f'<span class="fig" style="font-size:{size}px;color:var(--roast)">{fig((t, "°C"), (g, "g"), (s, "s"), sep=False)}</span>')


def prow(name, specs, kind, sel=False, fav=False):
    idx = (f'<span style="position:absolute;left:-18px;top:16px;width:4px;height:22px;border-radius:2px;background:var(--rust)"></span>' if sel else "")
    return (f'<div style="position:relative;display:flex;align-items:center;justify-content:space-between;padding:12px 0">{idx}'
            f'<div style="min-width:0"><div class="serif" style="font-size:22px;line-height:1.2;color:var(--ink);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:220px">{name}</div>'
            f'<div style="margin-top:3px">{specs}</div></div>{trace(kind)}</div>')


def plist(phone=False):
    return f"""
  <div class="cap" style="margin-bottom:2px">Favourites</div>
  {prow("Classic 9 bar", spec3("93", "36", "30"), "classic", True)}
  {prow("Turbo shot", spec3("92", "45", "15"), "turbo")}
  {prow("Blooming espresso", spec3("94", "40", "42"), "bloom")}
  <div class="cap" style="margin:22px 0 2px">All profiles</div>
  {prow("Londinium lever, long soak and a slow decline", spec3("93", "36", "35"), "lever")}
  {prow("Allongé", spec3("94", "90", "40"), "allonge")}
  {"" if phone else prow("Flat 6 bar", spec3("93", "38", "32"), "flat6")}
  <div class="cap" style="margin:22px 0 2px">Care</div>
  {prow("Backflush", '<span class="cap" style="font-weight:500">5 cycles, about 2 min</span>', "descale")}"""


web("web-profiles-phone", 390, 844, f"""
{phone_header()}
<div style="position:absolute;left:24px;right:24px;top:84px;display:flex;align-items:baseline;justify-content:space-between">
  <span class="h1" style="font-size:36px">Profiles</span><a class="lnk" href="#">New profile</a></div>
<section style="position:absolute;left:36px;right:22px;top:150px">{plist(True)}</section>
{phone_nav("Profiles")}
""", PHONE_CSS)


# desktop profile editor (master-detail) -----------------------------------
def big_curve(x, y, w, h):
    # pressure over time for Classic 9 bar with phases; time 0..36 s
    pts = [(0, 0), (2, 2.5), (8, 2.5), (11, 9), (36, 8)]
    X = lambda t: x + w * t / 36
    Y = lambda b: y + h - h * b / 12
    out = [f'<line x1="{x}" y1="{y+h}" x2="{x+w}" y2="{y+h}" stroke="{T["grad"]}" stroke-width="1.5"/>']
    for s in range(0, 37, 1):
        major = s % 5 == 0
        out.append(f'<line x1="{X(s):.1f}" y1="{y+h}" x2="{X(s):.1f}" y2="{y+h+(8 if major else 4)}" stroke="{T["scale"] if major else T["grad"]}" stroke-width="{1.5 if major else 1}"/>')
        if s % 10 == 0:
            out.append(f'<text x="{X(s):.1f}" y="{y+h+24}" text-anchor="middle" font-family="Nunito" font-weight="600" font-size="12" fill="{T["roast"]}">{s} s</text>')
    for b in range(0, 13, 3):
        out.append(f'<line x1="{x-8}" y1="{Y(b):.1f}" x2="{x}" y2="{Y(b):.1f}" stroke="{T["scale"]}" stroke-width="1.5"/>')
        if b:
            out.append(f'<text x="{x-13}" y="{Y(b)+4:.1f}" text-anchor="end" font-family="Nunito" font-weight="600" font-size="12" fill="{T["roast"]}">{b}</text>')
    out.append(f'<text x="{x-13}" y="{y-10}" text-anchor="end" font-family="Nunito" font-weight="600" font-size="12" fill="{T["roast"]}">bar</text>')
    # selected phase band edges (phase 3, extraction 11..36): drawn as rust ticks above
    for t in (8, 11):
        out.append(f'<line x1="{X(t):.1f}" y1="{y}" x2="{X(t):.1f}" y2="{y+h}" stroke="{T["grad"]}" stroke-width="1" stroke-dasharray="2 5"/>')
    d = " ".join(f"{X(t):.1f},{Y(b):.1f}" for t, b in pts)
    out.append(f'<polyline points="{d}" fill="none" stroke="{T["roast"]}" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round"/>')
    out.append(f'<polyline points="{X(11):.1f},{Y(9):.1f} {X(36):.1f},{Y(8):.1f}" fill="none" stroke="{T["rust"]}" stroke-width="3.5" stroke-linecap="round"/>')
    for t, b in pts[1:]:
        sel = t >= 11
        out.append(f'<circle cx="{X(t):.1f}" cy="{Y(b):.1f}" r="{6 if sel else 5}" fill="{T["paper"]}" stroke="{T["rust"] if sel else T["roast"]}" stroke-width="2"/>')
    # weight stop marker
    out.append(f'<text x="{X(36)-2:.1f}" y="{Y(8)-14:.1f}" text-anchor="end" font-family="Nunito" font-weight="600" font-size="13" fill="{T["ink"]}">stops at 36 g</text>')
    return "".join(out)


def frow(label, help_, ctl):
    return (f'<div style="display:flex;justify-content:space-between;align-items:center;padding:14px 0;gap:24px">'
            f'<div><div style="font:600 16px/1.3 var(--sans);color:var(--ink)">{label}</div>'
            f'{f"<div class=cap style=font-weight:500>{help_}</div>" if help_ else ""}</div>{ctl}</div>')


def stepper(v, unit):
    return (f'<div style="display:flex;align-items:center;gap:14px">'
            f'<svg width="36" height="36">{control(18, 18, 17, g_minus, "secondary")}</svg>'
            f'<span class="fig" style="font-size:28px;min-width:92px;text-align:center">{fig((v, unit))}</span>'
            f'<svg width="36" height="36">{control(18, 18, 17, g_plus, "secondary")}</svg></div>')


def choice(opts, on):
    return ('<div style="display:flex;gap:22px">' + "".join(
        f'<span class="mode{" on" if o == on else ""}">{o}</span>' for o in opts) + '</div>')


recipe = (f'<div class="sent" style="font-size:19px;line-height:2;color:var(--roast)">Brew at '
          f'<span class="fig ed" style="font-size:30px;color:var(--ink)">{fig(("93","°C"))}</span>, '
          f'<span class="fig ed" style="font-size:30px;color:var(--ink)">{fig(("18.0","g"))}</span> in, '
          f'<span class="fig ed" style="font-size:30px;color:var(--ink)">{fig(("36.0","g"))}</span> out, '
          f'in about <span class="fig ed" style="font-size:30px;color:var(--ink)">{fig(("30","s"))}</span>.</div>')
web("web-profiles-desktop", 1440, 900, f"""
{header("Profiles")}
<section style="position:absolute;left:82px;width:400px;top:120px">
  <div style="display:flex;align-items:baseline;justify-content:space-between;margin-bottom:22px">
    <span class="h1">Profiles</span><a class="lnk" href="#">New profile</a></div>
  {plist()}
</section>
<section style="position:absolute;left:600px;width:770px;top:120px">
  <div style="display:flex;align-items:baseline;justify-content:space-between">
    <span class="h1" style="font-size:44px">Classic 9 bar</span>
    <span style="display:flex;gap:22px;align-items:baseline"><a class="lnk" href="#">Duplicate</a><a class="lnk" href="#">Export</a><a class="lnk" style="color:var(--rust)" href="#">Delete</a></span></div>
  <div class="sent" style="margin-top:8px">Short soak, then a steady 9 bar</div>
  <div style="margin-top:22px">{recipe}</div>
  <svg width="800" height="270" style="display:block;margin:26px 0 0 -40px">{big_curve(40, 26, 690, 200)}</svg>
  <div style="display:flex;gap:30px;align-items:baseline;margin-top:6px">
    <span class="mode">Soak</span><span class="mode">Ramp</span><span class="mode on">Extraction</span><a class="lnk" href="#">Add phase</a></div>
  <div style="display:grid;grid-template-columns:1fr 1fr;column-gap:56px;margin-top:20px">
    <div>{frow("Pump", "Hold a pressure, or a flow", choice(["Pressure", "Flow"], "Pressure"))}
         {frow("Target", "", stepper("9.0", "bar"))}</div>
    <div>{frow("Ramp", "From the soak, ease out", stepper("3", "s"))}
         {frow("Stop when", "Whichever comes first", '<span class="fig" style="font-size:24px">' + fig(("36","g"),("25","s"), sep=False) + '</span>')}</div>
  </div>
  <div style="display:flex;gap:22px;align-items:center;margin-top:18px">
    <span class="pill ctl">Save</span><a class="lnk" href="#">Save as new</a><span class="cap" style="font-weight:500">Unsaved changes</span></div>
</section>
""", ".ed{border-bottom:1.5px dashed var(--scale);padding-bottom:1px}")

# settings desktop ---------------------------------------------------------
tabs = ["General", "Machine", "Calibration", "Scales", "Plugins", "System"]
tab_html = "".join(
    (f'<div style="position:relative;padding:12px 0 12px 26px;font:{"400 26px" if t == "General" else "400 21px"}/1.1 var(--serif);color:var(--{"ink" if t == "General" else "roast"})">'
     + (f'<span style="position:absolute;left:-10px;top:50%;width:22px;height:3px;margin-top:-1px;border-radius:2px;background:var(--rust)"></span>' if t == "General"
        else f'<span style="position:absolute;left:0;top:50%;width:10px;height:2px;background:var(--scale)"></span>')
     + f'{t}</div>') for t in tabs)


def sec(title, rows):
    return f'<div style="margin-bottom:24px"><div class="h3" style="margin-bottom:4px">{title}</div>{rows}</div>'


web("web-settings-desktop", 1440, 900, f"""
{header("Settings")}
<nav style="position:absolute;left:96px;top:140px;width:220px">
  <div style="position:absolute;left:0;top:22px;bottom:22px;width:2px;background:var(--grad)"></div>{tab_html}</nav>
<section style="position:absolute;left:420px;width:640px;top:120px">
  <span class="h1">General</span>
  <div style="margin-top:22px">
  {sec("Display", frow("Brightness", "Main and standby", '<div style="display:flex;gap:12px"><div class="field" style="width:84px">16</div><div class="field" style="width:84px">2</div></div>')
      + frow("Standby after", "No activity on the machine", '<div class="field" style="width:184px">15 min</div>')
      + frow("While brewing, show", "", choice(["Progress", "Chart"], "Progress")))}
  {sec("Machine on start", frow("Start in", "", choice(["Brew", "Standby"], "Brew"))
      + frow("Startup profile", "", '<div class="field" style="width:240px;justify-content:space-between">Classic 9 bar <svg width="14" height="10">' + g_chev_down(7, 5, T["roast"]) + '</svg></div>')
      + frow("Flush for", "When you tap Flush", '<div class="field" style="width:184px">5 s</div>'))}
  {sec("Network and time", frow("Hostname", "", '<div class="field" style="width:240px">anitamate</div>')
      )}
  </div>
</section>
<div style="position:absolute;left:0;right:0;top:812px;bottom:0;background:var(--paper)"></div>
<div style="position:absolute;left:420px;width:640px;top:826px;display:flex;align-items:center;gap:20px">
  <span class="pill ctl">Save changes</span><span class="cap" style="font-weight:500">Wi-Fi and time zone changes restart the machine.</span></div>
""")

# history phone ------------------------------------------------------------
def hrow(time_, prof, a, b, kind, expanded=False):
    base = (f'<div style="display:flex;align-items:center;justify-content:space-between;padding:12px 0">'
            f'<div><div class="cap" style="font-weight:500">{time_}, {prof}</div>'
            f'<div class="fig" style="font-size:28px;margin-top:4px">{fig(a, b, sep=False)}</div></div>{trace(kind, T["ink"])}</div>')
    if not expanded:
        return base
    return (base + f'<svg width="342" height="150" style="display:block;margin:4px 0 0 0">{chart(30, 16, 282, 96, upto=28, tmax=30, small=True)}</svg>'
            + '<div class="sent" style="font-size:15px;margin-top:2px">From <b class="fig" style="font-weight:400;font-size:20px;color:var(--ink)">'
            + fig(("18.0", "g")) + '</b>, ratio 1 : 2.0, peak 9.1 bar.</div>'
            + '<div style="margin-top:12px;padding:12px 14px;border-radius:12px;background:var(--well);font:500 16px/1.4 var(--sans);color:var(--ink)">A touch sour. Grind one step finer.</div>'
            + '<div style="display:flex;gap:22px;margin:14px 0 10px"><a class="lnk" href="#">Open in analyzer</a><a class="lnk" href="#">Export</a><a class="lnk" style="color:var(--rust)" href="#">Delete</a></div>')


web("web-history-phone", 390, 844, f"""
{phone_header()}
<div style="position:absolute;left:24px;right:24px;top:84px">
  <span class="h1" style="font-size:36px">Shots</span>
  <div style="display:flex;gap:26px;margin-top:18px">{choice(["History", "Analyzer", "Statistics"], "History")}</div></div>
<section style="position:absolute;left:24px;right:24px;top:196px">
  <div class="cap" style="margin-bottom:0">Today</div>
  {hrow("07:48", "Classic 9 bar", ("28","s"), ("36.4","g"), "classic", True)}
  <div class="cap" style="margin:16px 0 0">Yesterday</div>
  {hrow("18:02", "Classic 9 bar", ("29","s"), ("35.8","g"), "classic")}
</section>
{phone_nav("Shots")}
""", PHONE_CSS)

print("ok")
