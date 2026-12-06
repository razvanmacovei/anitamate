#!/usr/bin/env python3
"""Generate the round-screen mockups for direction A, "Saucer"."""
import math, os, sys

OUT = sys.argv[1]
FONTS = "file:///Users/razvanmac/Repositories/Crema/crema/assets/fonts/"
LOGO = "file:///Users/razvanmac/Repositories/Personal/anitamate/docs/assets/anitamate-logo.svg"

# ---- tokens -------------------------------------------------------------
T = dict(
    bezel="#15110F",
    glaze="#FCF9F4",     # cup rim (outer band)
    bowl="#F4ECE2",      # cup interior, the screen background
    line="#E2D5C5",      # glaze line between rim and bowl
    track="#E6DACC",     # empty arc track
    ink="#2A201B",
    roast="#5E4B40",
    haze="#9A8A7E",
    hush="#BDAEA1",      # very quiet text (script hint), flat, no alpha
    caramel="#B4794A",   # temperature
    rust="#8E3E1E",      # pressure, primary control stroke
    crema="#E8D5BC",     # crema pool fill
    tiger="#D9BD9A",     # rings inside the pool
    edge="#C38F62",      # pool edge ring
    sage="#6F7F62",
    brick="#A5523F",
)

C = 240.0
R_ARC = 223.0
R_GLAZE = 205.0
SPAN = 100.0  # degrees per side arc

def pt(r, deg):
    a = math.radians(deg)
    return C + r * math.cos(a), C + r * math.sin(a)

def arc_path(r, a1, a2):
    x1, y1 = pt(r, a1)
    x2, y2 = pt(r, a2)
    sweep = 1 if a2 > a1 else 0
    large = 1 if abs(a2 - a1) > 180 else 0
    return f"M{x1:.2f} {y1:.2f} A{r} {r} 0 {large} {sweep} {x2:.2f} {y2:.2f}"

def frac_t(t):   # 20..150 degC
    return max(0.0, min(1.0, (t - 20) / 130))

def frac_p(p):   # 0..12 bar
    return max(0.0, min(1.0, p / 12))

def side_arc(side, f, setf, color, state="ok"):
    """side: 'L' rises bottom->top on the left (130..230 deg); 'R' on the right (50..-50)."""
    if side == "L":
        a0, a1 = 130.0, 230.0
        av = a0 + SPAN * f
        at = a0 + SPAN * setf if setf is not None else None
    else:
        a0, a1 = 50.0, -50.0
        av = a0 - SPAN * f
        at = a0 - SPAN * setf if setf is not None else None
    s = []
    if state == "fault":
        s.append(f'<path d="{arc_path(R_ARC, a0, a1)}" stroke="{T["brick"]}" stroke-width="3" fill="none" stroke-linecap="round" stroke-dasharray="0.1 9"/>')
    else:
        s.append(f'<path d="{arc_path(R_ARC, a0, a1)}" stroke="{T["track"]}" stroke-width="2" fill="none" stroke-linecap="round"/>')
        if f > 0.004:
            s.append(f'<path d="{arc_path(R_ARC, a0, av)}" stroke="{color}" stroke-width="5" fill="none" stroke-linecap="round"/>')
    if at is not None:
        x1, y1 = pt(R_ARC - 10, at)
        x2, y2 = pt(R_ARC + 10, at)
        tick = T["haze"] if state == "fault" else T["ink"]
        s.append(f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" stroke="{tick}" stroke-width="2" stroke-linecap="round"/>')
    return "\n".join(s)

def cup():
    return (f'<rect width="480" height="480" fill="{T["bezel"]}"/>'
            f'<circle cx="240" cy="240" r="240" fill="{T["glaze"]}"/>'
            f'<circle cx="240" cy="240" r="{R_GLAZE}" fill="{T["bowl"]}"/>'
            f'<circle cx="240" cy="240" r="{R_GLAZE}" fill="none" stroke="{T["line"]}" stroke-width="1.5"/>')

def dotted_ring(r, color=None, n=64, dot=1.6):
    color = color or T["haze"]
    out = []
    for i in range(n):
        x, y = pt(r, i * 360.0 / n - 90)
        out.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{dot}" fill="{color}"/>')
    return "\n".join(out)

def crema_pool(r):
    """The motif: a flat crema disc, two tiger rings, a firmer edge. All opaque, no gradients."""
    return (f'<circle cx="240" cy="240" r="{r:.1f}" fill="{T["crema"]}"/>'
            f'<circle cx="240" cy="240" r="{r-11:.1f}" fill="none" stroke="{T["tiger"]}" stroke-width="1.5"/>'
            f'<circle cx="240" cy="240" r="{r:.1f}" fill="none" stroke="{T["edge"]}" stroke-width="3"/>')

def control(cy, kind, color=None, d=64):
    color = color or T["rust"]
    r = d / 2
    g = ""
    if kind == "play":
        g = f'<path d="M{233} {cy-11} L{250} {cy} L{233} {cy+11} Z" fill="none" stroke="{color}" stroke-width="2.2" stroke-linejoin="round"/>'
    elif kind == "stop":
        g = f'<rect x="{240-8}" y="{cy-8}" width="16" height="16" rx="3" fill="{T["ink"]}"/>'
    elif kind == "check":
        g = f'<path d="M{229} {cy+1} L{237} {cy+9} L{252} {cy-8}" fill="none" stroke="{color}" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"/>'
    elif kind == "power":
        g = (f'<path d="{arc_path(9, -60, 240)}" transform="translate(0 {cy-240})" fill="none" stroke="{color}" stroke-width="2" stroke-linecap="round"/>'
             f'<line x1="240" y1="{cy-13}" x2="240" y2="{cy-3}" stroke="{color}" stroke-width="2" stroke-linecap="round"/>')
    return f'<circle cx="240" cy="{cy}" r="{r}" fill="none" stroke="{color}" stroke-width="2"/>' + g

CSS = f"""
@font-face{{font-family:Fr;src:url({FONTS}FrauncesSoft-Regular.ttf)}}
@font-face{{font-family:Nu;font-weight:500;src:url({FONTS}Nunito-Medium.ttf)}}
@font-face{{font-family:Nu;font-weight:600;src:url({FONTS}Nunito-SemiBold.ttf)}}
@font-face{{font-family:Nu;font-weight:700;src:url({FONTS}Nunito-Bold.ttf)}}
@font-face{{font-family:Ds;src:url({FONTS}DancingScript-Bold.ttf)}}
html,body{{margin:0;width:480px;height:480px;background:{T["bezel"]};overflow:hidden}}
.disc{{position:relative;width:480px;height:480px;clip-path:circle(240px at 240px 240px);background:{T["bezel"]}}}
svg{{position:absolute;inset:0}}
.t{{position:absolute;left:0;width:480px;text-align:center;line-height:1;white-space:nowrap}}
.fig{{font-family:Fr;color:{T["ink"]};letter-spacing:-.01em}}
.fig i{{display:inline-block;width:.56em;text-align:center;font-style:normal}}
.fig i.n{{width:.3em}}
.fig u{{text-decoration:none;font-family:Nu;font-weight:600;color:{T["haze"]};font-size:.36em;letter-spacing:0;margin-left:.12em;vertical-align:.18em}}
.fig.s u{{font-size:.52em;vertical-align:.12em;margin-left:.08em}}
.fig b{{font-weight:700;color:{T["caramel"]};font-family:Nu;font-size:.6em;margin:0 .3em 0 .35em;vertical-align:.12em}}
.lab{{font-family:Nu;font-weight:600;font-size:20px;color:{T["roast"]}}}
.body{{font-family:Nu;font-weight:500;font-size:18px;line-height:1.4;color:{T["roast"]};white-space:normal}}
.word{{font-family:Fr;font-size:34px;color:{T["roast"]}}}
"""

def fig(s, unit=None):
    out = []
    for ch in s:
        if ch.isdigit():
            out.append(f"<i>{ch}</i>")
        elif ch in ".:":
            out.append(f'<i class="n">{ch}</i>')
        else:
            out.append(ch)
    u = f"<u>{unit}</u>" if unit else ""
    return "".join(out) + u

def page(name, svg, html):
    doc = f"""<!DOCTYPE html><html><head><meta charset="utf-8"><title>{name}</title><style>{CSS}</style></head>
<body><div class="disc"><svg width="480" height="480" viewBox="0 0 480 480">{svg}</svg>{html}</div></body></html>"""
    with open(os.path.join(OUT, name + ".html"), "w") as f:
        f.write(doc)

def text(y, cls, inner, size=None, color=None, extra=""):
    st = f"top:{y}px;"
    if size: st += f"font-size:{size}px;"
    if color: st += f"color:{color};"
    return f'<div class="t {cls}" style="{st}{extra}">{inner}</div>'

# arcs used on most screens: machine idle at temperature
ARCS_READY = side_arc("L", frac_t(93.0), frac_t(93), T["caramel"]) + side_arc("R", 0, frac_p(9), T["rust"])

# 1 standby -----------------------------------------------------------------
svg = cup() + side_arc("L", frac_t(81), frac_t(93), T["caramel"]) + side_arc("R", 0, frac_p(9), T["rust"])
html = (text(150, "fig", fig("7:42"), 120)
      + text(290, "lab", "Warming up", 19, T["haze"], "font-weight:500")
      + f'<img src="{LOGO}" style="position:absolute;left:218px;top:362px;width:44px;height:44px">')
page("screen-1-standby", svg, html)

# 2 menu --------------------------------------------------------------------
items = ["Brew", "Steam", "Water", "Profiles", "Settings"]
svg = cup() + ARCS_READY + control(414, "power", T["roast"], 46)
html = ""
y0 = 74
for i, w in enumerate(items):
    y = y0 + i * 60
    if i == 0:
        html += text(y, "word", w, 40, T["ink"])
        html += f'<div style="position:absolute;left:235px;top:{y+48}px;width:10px;height:7px;border-radius:50%;background:{T["caramel"]}"></div>'
    else:
        html += text(y + 4, "word", w, 32)
page("screen-2-menu", svg, html)

# 3 brew ready --------------------------------------------------------------
svg = cup() + ARCS_READY + dotted_ring(128) + control(406, "play")
html = (text(70, "lab", 'Classic <svg width="12" height="8" viewBox="0 0 12 8" style="vertical-align:3px;margin-left:4px"><path d="M1 1.5 L6 6.5 L11 1.5" fill="none" stroke="#5E4B40" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/></svg>', 22)
      + text(178, "fig", fig("36", "g"), 104)
      + text(298, "fig s", fig("93", "°C") + '<span style="display:inline-block;width:30px"></span>' + fig("30", "s"), 30, T["roast"]))
page("screen-3-brew-ready", svg, html)

# 4 brewing -----------------------------------------------------------------
prog = 36 / 40
svg = (cup() + side_arc("L", frac_t(92.4), frac_t(93), T["caramel"]) + side_arc("R", frac_p(8.7), frac_p(9), T["rust"])
       + dotted_ring(128) + crema_pool(128 * math.sqrt(prog)) + control(406, "stop", T["ink"]))
html = (text(70, "lab", "Extraction", 22)
      + text(204, "fig", fig("32", "s") + "<b>·</b>" + fig("36", "g"), 70))
page("screen-4-brewing", svg, html)

# 5 steam -------------------------------------------------------------------
vapour = "".join(f'<circle cx="240" cy="240" r="{r}" fill="none" stroke="#D8C8B5" stroke-width="1.5" stroke-dasharray="2 7" stroke-linecap="round"/>' for r in (96, 128))
svg = (cup() + side_arc("L", frac_t(131), frac_t(135), T["caramel"]) + side_arc("R", frac_p(1.3), None, T["rust"])
       + vapour + control(406, "stop", T["ink"]))
minus = f'<svg style="position:absolute;left:150px;top:290px" width="44" height="44"><circle cx="22" cy="22" r="21" fill="none" stroke="{T["roast"]}" stroke-width="1.5"/><line x1="15" y1="22" x2="29" y2="22" stroke="{T["roast"]}" stroke-width="2" stroke-linecap="round"/></svg>'
plus = f'<svg style="position:absolute;left:286px;top:290px" width="44" height="44"><circle cx="22" cy="22" r="21" fill="none" stroke="{T["roast"]}" stroke-width="1.5"/><line x1="15" y1="22" x2="29" y2="22" stroke="{T["roast"]}" stroke-width="2" stroke-linecap="round"/><line x1="22" y1="15" x2="22" y2="29" stroke="{T["roast"]}" stroke-width="2" stroke-linecap="round"/></svg>'
html = (text(70, "lab", "Steaming", 22)
      + text(160, "fig", fig("131", "°C"), 104)
      + text(300, "fig s", fig("135", "°C"), 26, T["roast"])
      + minus + plus)
page("screen-5-steam", svg, html)

# 6 profile picker -----------------------------------------------------------
# pressure curve preview for "Classic": preinfusion 3 bar, ramp, 9 bar, decline
pts = [(0, 3), (6, 3), (9, 9), (22, 9), (30, 6)]
x0, w, yb, h = 150, 180, 316, 40
poly = " ".join(f"{x0 + px/30*w:.1f},{yb - pv/9*h:.1f}" for px, pv in pts)
spark = f'<polyline points="{poly}" fill="none" stroke="{T["ink"]}" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>'
# no baseline: the curve alone is enough
svg = cup() + ARCS_READY + spark + control(406, "check")
html = (text(84, "word", "Turbo shot", 24, T["haze"])
      + text(158, "word", "Classic", 42, T["ink"])
      + f'<div style="position:absolute;left:235px;top:{208}px;width:10px;height:7px;border-radius:50%;background:{T["caramel"]}"></div>'
      + text(228, "fig s", fig("93", "°C") + '<span style="display:inline-block;width:18px"></span>' + fig("30", "s") + '<span style="display:inline-block;width:18px"></span>' + fig("36", "g"), 24, T["roast"])
      + text(338, "word", "Blooming", 24, T["haze"]))
page("screen-6-profiles", svg, html)

# 7 error -------------------------------------------------------------------
svg = cup() + side_arc("L", 0, frac_t(93), T["caramel"], state="fault") + side_arc("R", 0, frac_p(9), T["rust"])
pill = f'<svg style="position:absolute;left:170px;top:322px" width="140" height="56"><rect x="1" y="1" width="138" height="54" rx="27" fill="none" stroke="{T["rust"]}" stroke-width="2"/></svg>'
html = (text(116, "word", "Temperature sensor<br>isn’t answering", 30, T["ink"], "line-height:1.15")
      + text(212, "body", "Heating is paused, so nothing<br>overheats. Check the sensor plug,<br>then restart.", 18)
      + pill + text(339, "lab", "Restart", 20, T["rust"])
      + text(400, "lab", "Code T1", 15, T["haze"], "font-weight:500"))
page("screen-7-error", svg, html)
print("ok")
