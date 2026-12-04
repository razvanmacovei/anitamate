#!/usr/bin/env python3
"""Web mockups for direction A, "Saucer". The cup is the same drawing as the device screen."""
import math, os, sys

OUT = sys.argv[1]
FONTS = "file:///Users/razvanmac/Repositories/Crema/crema/assets/fonts/"
LOGO = "file:///Users/razvanmac/Repositories/Personal/anitamate/docs/assets/anitamate-logo.svg"

T = dict(linen="#F0E8DD", saucer="#E8DED1", saucerLine="#DDD0C0", glaze="#FCF9F4", bowl="#F4ECE2",
         line="#E2D5C5", track="#E6DACC", ink="#2A201B", roast="#5E4B40", haze="#9A8A7E",
         caramel="#B4794A", rust="#8E3E1E", crema="#E8D5BC", tiger="#D9BD9A", edge="#C38F62", sage="#6F7F62")

def pt(r, deg, c=240.0):
    a = math.radians(deg)
    return c + r * math.cos(a), c + r * math.sin(a)

def arc_path(r, a1, a2):
    x1, y1 = pt(r, a1); x2, y2 = pt(r, a2)
    return f"M{x1:.2f} {y1:.2f} A{r} {r} 0 {1 if abs(a2-a1)>180 else 0} {1 if a2>a1 else 0} {x2:.2f} {y2:.2f}"

def side_arc(side, f, setf, color, w=5):
    a0, sgn = (130.0, 1) if side == "L" else (50.0, -1)
    s = f'<path d="{arc_path(223, a0, a0+sgn*100)}" stroke="{T["track"]}" stroke-width="2" fill="none" stroke-linecap="round"/>'
    if f > 0.004:
        s += f'<path d="{arc_path(223, a0, a0+sgn*100*f)}" stroke="{color}" stroke-width="{w}" fill="none" stroke-linecap="round"/>'
    at = a0 + sgn * 100 * setf
    x1, y1 = pt(213, at); x2, y2 = pt(233, at)
    s += f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" stroke="{T["ink"]}" stroke-width="2" stroke-linecap="round"/>'
    return s

def dotted_ring(r, n=64, dot=1.6):
    return "".join(f'<circle cx="{pt(r, i*360/n-90)[0]:.2f}" cy="{pt(r, i*360/n-90)[1]:.2f}" r="{dot}" fill="{T["haze"]}"/>' for i in range(n))

ft = lambda t: (t - 20) / 130
fp = lambda p: p / 12

def saucer_cup(px):
    """Cup (same geometry as the 480 screen) on a saucer. viewBox has room for the saucer."""
    return f"""<svg width="{px}" height="{px}" viewBox="-96 -96 672 672" style="display:block;overflow:visible">
<circle cx="240" cy="240" r="334" fill="{T["saucer"]}"/>
<circle cx="244" cy="248" r="241" fill="#E0D3C3"/>
<circle cx="240" cy="240" r="240" fill="{T["glaze"]}"/>
<circle cx="240" cy="240" r="205" fill="{T["bowl"]}" stroke="{T["line"]}" stroke-width="1.5"/>
{side_arc("L", ft(92.9), ft(93), T["caramel"])}
{side_arc("R", 0, fp(9), T["rust"])}
{dotted_ring(128)}
<text x="240" y="96" text-anchor="middle" font-family="Nu" font-weight="600" font-size="30" fill="{T["roast"]}">Classic</text>
<text x="240" y="272" text-anchor="middle" font-family="Fr" font-size="104" fill="{T["ink"]}" letter-spacing="-1">36<tspan font-family="Nu" font-weight="600" font-size="38" fill="{T["haze"]}" dx="4">g</tspan></text>
<text x="240" y="330" text-anchor="middle" font-family="Fr" font-size="36" fill="{T["roast"]}">93<tspan font-family="Nu" font-weight="600" font-size="18" fill="{T["haze"]}" dx="2">°C</tspan><tspan dx="26">30</tspan><tspan font-family="Nu" font-weight="600" font-size="18" fill="{T["haze"]}" dx="2">s</tspan></text>
<circle cx="240" cy="406" r="32" fill="none" stroke="{T["rust"]}" stroke-width="2"/>
<path d="M233 395 L250 406 L233 417 Z" fill="none" stroke="{T["rust"]}" stroke-width="2.2" stroke-linejoin="round"/>
</svg>"""

def spark(pts, w=84, h=34, color=None, sw=1.6, tmax=None, vmax=10):
    color = color or T["ink"]
    tmax = tmax or pts[-1][0]
    p = " ".join(f"{x/tmax*(w-2)+1:.1f},{h-2-(v/vmax)*(h-4):.1f}" for x, v in pts)
    return f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}"><polyline points="{p}" fill="none" stroke="{color}" stroke-width="{sw}" stroke-linejoin="round" stroke-linecap="round"/></svg>'

def chart(w, h, show_axis=True):
    """Last shot: pressure (rust) and weight (ink) over time. Hairlines only, no frame."""
    padl, padr, padt, padb = (30 if show_axis else 2), 8, 10, 22
    iw, ih = w - padl - padr, h - padt - padb
    tmax = 30
    X = lambda t: padl + t / tmax * iw
    Yp = lambda p: padt + ih - p / 12 * ih
    Yw = lambda g: padt + ih - g / 48 * ih
    pres = [(0, 0), (1, 2.6), (6, 3), (8, 7.5), (10, 9.1), (20, 9), (25, 7.8), (28, 6.4)]
    wt = [(0, 0), (6, 0), (8, 0.8), (10, 3.2), (14, 9.6), (18, 16.4), (22, 23.8), (26, 31.6), (28, 36.4)]
    def smooth(pp, f):
        return " ".join(f"{X(t):.1f},{f(v):.1f}" for t, v in pp)
    s = f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}" style="display:block;overflow:visible">'
    for p in (0, 3, 6, 9, 12):
        y = Yp(p)
        s += f'<line x1="{padl}" x2="{w-padr}" y1="{y:.1f}" y2="{y:.1f}" stroke="{T["roast"]}" stroke-opacity="{0.35 if p==0 else 0.12}" stroke-width="{1 if p==0 else 0.7}"/>'
        if show_axis:
            s += f'<text x="{padl-8}" y="{y+4:.1f}" text-anchor="end" font-family="Nu" font-weight="500" font-size="11" fill="{T["haze"]}">{p}</text>'
    for t in (0, 10, 20, 30):
        s += f'<circle cx="{X(t):.1f}" cy="{h-9}" r="1.3" fill="{T["haze"]}"/>'
        if show_axis and t:
            s += f'<text x="{X(t)-4:.1f}" text-anchor="end" y="{h-5}" font-family="Nu" font-weight="500" font-size="11" fill="{T["haze"]}">{t} s</text>'
    s += f'<polyline points="{smooth(pres, Yp)}" fill="none" stroke="{T["rust"]}" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>'
    s += f'<polyline points="{smooth(wt, Yw)}" fill="none" stroke="{T["ink"]}" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round"/>'
    s += f'<circle cx="{X(28):.1f}" cy="{Yw(36.4):.1f}" r="4" fill="{T["glaze"]}" stroke="{T["ink"]}" stroke-width="2"/>'
    s += '</svg>'
    return s

CSS = f"""
@font-face{{font-family:Fr;src:url({FONTS}FrauncesSoft-Regular.ttf)}}
@font-face{{font-family:Nu;font-weight:500;src:url({FONTS}Nunito-Medium.ttf)}}
@font-face{{font-family:Nu;font-weight:600;src:url({FONTS}Nunito-SemiBold.ttf)}}
@font-face{{font-family:Nu;font-weight:700;src:url({FONTS}Nunito-Bold.ttf)}}
:root{{--linen:{T["linen"]};--ink:{T["ink"]};--roast:{T["roast"]};--haze:{T["haze"]};--caramel:{T["caramel"]};--rust:{T["rust"]};--sage:{T["sage"]};
  --ease-out:cubic-bezier(0.23,1,0.32,1)}}
*{{box-sizing:border-box;-webkit-tap-highlight-color:transparent}}
html,body{{margin:0;background:var(--linen);color:var(--ink);font:500 16px/1.45 Nu,system-ui,sans-serif;-webkit-font-smoothing:antialiased}}
button{{font:inherit;color:inherit;border:0;background:none;padding:0;cursor:pointer;user-select:none;touch-action:manipulation;transition:transform 160ms var(--ease-out),color 200ms ease}}
button:active{{transform:scale(.97)}}
:focus-visible{{outline:2px solid var(--caramel);outline-offset:4px;border-radius:10px}}
.fig{{font-family:Fr;letter-spacing:-.01em;white-space:nowrap;font-weight:400}}
.fig i{{display:inline-block;width:.56em;text-align:center;font-style:normal}}
.fig i.n{{width:.28em}}
.fig u{{text-decoration:none;font-family:Nu;font-weight:600;color:var(--haze);font-size:.36em;letter-spacing:0;margin-left:.12em;vertical-align:.18em}}
.fig.s u{{font-size:.5em;vertical-align:.08em}}
.fig b{{font-family:Nu;font-weight:700;color:var(--caramel);font-size:.55em;margin:0 .3em;vertical-align:.12em}}
.brand{{display:flex;align-items:center;gap:10px;font-family:Fr;font-size:23px;color:var(--ink)}}
.brand img{{width:30px;height:30px}}
.seg{{display:flex;gap:26px}}
.seg button{{position:relative;padding:8px 0 12px;font-weight:600;font-size:15.5px;color:var(--haze)}}
.seg button::after{{content:"";position:absolute;left:50%;bottom:0;width:10px;height:7px;margin-left:-5px;border-radius:50%;background:var(--caramel);transform:scale(.4);opacity:0;transition:transform 220ms var(--ease-out),opacity 220ms var(--ease-out)}}
.seg button[aria-pressed=true]{{color:var(--ink)}}
.seg button[aria-pressed=true]::after{{transform:scale(1);opacity:1}}
.led{{display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--sage);box-shadow:0 0 0 4px rgba(111,127,98,.16);margin-right:9px;vertical-align:1px}}
.status{{font-weight:600;font-size:14.5px;color:var(--roast);white-space:nowrap}}
.status small{{font-weight:500;color:var(--haze);font-size:14px;margin-left:16px}}
h2{{margin:0;font-family:Fr;font-weight:400;font-size:22px;letter-spacing:-.01em}}
.cap{{font-size:13.5px;color:var(--haze)}}
.read .fig{{display:block;line-height:1}}
.read .cap{{display:block;margin-top:6px}}
.stats{{display:flex;gap:40px;margin-top:18px}}
.stats dt{{font-size:13px;color:var(--haze)}}
.stats dd{{margin:2px 0 0;font-size:26px;line-height:1.1}}
.key{{font-size:13px;color:var(--haze)}}
.key i{{display:inline-block;width:14px;height:2px;border-radius:2px;vertical-align:middle;margin:0 6px 3px 14px}}
.shots{{list-style:none;margin:8px 0 0;padding:0}}
.shot{{display:grid;grid-template-columns:76px 1fr 84px;align-items:center;gap:14px;width:100%;padding:11px 0;text-align:left}}
.shot .fig{{font-size:28px;line-height:1}}
.shot b{{display:block;font-weight:600;font-size:15px;color:var(--ink)}}
.shot small{{display:block;color:var(--haze);font-size:13px}}
.link{{font-weight:600;font-size:15px;color:var(--roast);text-decoration:underline;text-decoration-color:rgba(94,75,64,.35);text-underline-offset:3px}}
"""

def fig(s, unit=None):
    o = "".join(f"<i>{c}</i>" if c.isdigit() else (f'<i class="n">{c}</i>' if c in ".:" else c) for c in s)
    return o + (f"<u>{unit}</u>" if unit else "")

def nav(sel):
    return '<nav class="seg">' + "".join(f'<button aria-pressed="{str(w==sel).lower()}">{w}</button>' for w in ("Brew", "Profiles", "History", "Settings")) + "</nav>"

def write(name, body, extra_css=""):
    with open(os.path.join(OUT, name + ".html"), "w") as f:
        f.write(f'<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><title>AnitaMate</title><style>{CSS}{extra_css}</style></head><body>{body}</body></html>')

EARLIER = [("27", "s", "Classic", "Yesterday, 18:04", [(0,0),(6,3),(9,9),(20,9),(27,6.5)]),
           ("31", "s", "Blooming 1:2.5", "Yesterday, 7:12", [(0,0),(4,3),(12,3),(15,8.5),(31,6)]),
           ("24", "s", "Turbo shot", "Tuesday, 7:40", [(0,0),(3,6),(24,6)])]

def shots_html():
    return '<ul class="shots">' + "".join(
        f'<li><button class="shot"><span class="fig s">{fig(t, u)}</span><span><b>{n}</b><small>{d}</small></span>{spark(p, tmax=32)}</button></li>'
        for t, u, n, d, p in EARLIER) + "</ul>"

# ---- desktop dashboard -------------------------------------------------------
desk_css = """
.top{display:grid;grid-template-columns:1fr auto 1fr;align-items:center;padding:26px 56px 0}
.top .status{justify-self:end}
.main{display:grid;grid-template-columns:800px 1fr;gap:64px;padding:0 56px}
.stage{position:relative;height:790px}
.cup{position:absolute;left:132px;top:40px}
.rl{position:absolute;left:0;top:282px;width:118px;text-align:right}
.rr{position:absolute;left:688px;top:282px;width:118px}
.read .fig{font-size:42px}
.modes{position:absolute;left:0;right:0;top:616px;display:flex;justify-content:center}
.side{padding-top:64px;width:462px}
.hero{font-size:50px;line-height:1;margin-top:14px}
.recipe{margin:12px 0 0;font-size:15.5px;color:var(--roast)}
.recipe .fig{font-size:21px;color:var(--ink)}\n.recipe .fig u{font-size:.66em}
.chart{margin-top:30px}
.earlier{margin-top:38px}
"""
desk = f"""
<header class="top"><div class="brand"><img src="{LOGO}" alt="">AnitaMate</div>{nav("Brew")}
<div class="status"><span class="led"></span>Anita is ready<small>Precisa, 0.0 g</small></div></header>
<main class="main">
 <section class="stage">
  <div class="read rl"><span class="fig s" style="color:var(--ink)">{fig("92.9", "°")}</span><span class="cap">of 93°C</span></div>
  <div class="cup">{saucer_cup(540)}</div>
  <div class="read rr"><span class="fig" style="color:var(--ink)">{fig("0.0")}<u>bar</u></span><span class="cap">of 9 bar</span></div>
  <div class="modes"><nav class="seg"><button aria-pressed="true">Brew</button><button aria-pressed="false">Steam</button><button aria-pressed="false">Water</button><button aria-pressed="false">Flush</button></nav></div>
 </section>
 <section class="side">
  <div style="display:flex;justify-content:space-between;align-items:baseline"><h2>Last shot</h2><span class="cap">Today, 7:31</span></div>
  <div class="fig hero">{fig("28", "s")}<b>·</b>{fig("36.4", "g")}</div>
  <p class="recipe">Classic, from <span class="fig s">{fig("18.0", "g")}</span> of coffee, peaking at <span class="fig s">{fig("9.1", "bar")}</span></p>
  <div class="chart">{chart(462, 170)}</div>
  <div class="key" style="margin-top:6px"><i style="background:var(--rust);margin-left:30px"></i>Pressure, bar<i style="background:var(--ink)"></i>Weight</div>
  <div class="earlier"><div style="display:flex;justify-content:space-between;align-items:baseline"><h2>Earlier</h2><button class="link">All shots</button></div>{shots_html()}</div>
 </section>
</main>"""
write("web-dashboard-desktop", desk, desk_css)

# ---- phone dashboard ---------------------------------------------------------
phone_css = """
html,body{width:390px;overflow-x:hidden}body{min-height:100dvh}
.top{display:flex;justify-content:space-between;align-items:center;padding:calc(env(safe-area-inset-top) + 18px) 22px 0}
.brand{font-size:21px}.brand img{width:26px;height:26px}
.cup{display:flex;justify-content:center;margin-top:4px}
.reads{display:flex;justify-content:space-between;padding:0 24px;margin-top:-6px}
.read .fig{font-size:32px}
.modes{display:flex;justify-content:center;margin-top:14px}
.last{padding:0 22px;margin-top:26px}
.hero{font-size:44px;line-height:1;margin-top:10px}
.tabs{position:fixed;left:0;width:390px;bottom:0;display:flex;justify-content:center;padding:6px 0 calc(env(safe-area-inset-bottom) + 18px);background:var(--linen)}
.tabs .seg{gap:30px}
"""
phone = f"""
<header class="top"><div class="brand"><img src="{LOGO}" alt="">AnitaMate</div><div class="status"><span class="led"></span>Ready</div></header>
<div class="cup">{saucer_cup(344)}</div>
<div class="reads"><div class="read"><span class="fig s">{fig("92.9", "°")}</span><span class="cap">of 93°C</span></div>
<div class="read" style="text-align:right"><span class="fig">{fig("0.0")}<u>bar</u></span><span class="cap">of 9 bar</span></div></div>
<div class="modes"><nav class="seg"><button aria-pressed="true">Brew</button><button aria-pressed="false">Steam</button><button aria-pressed="false">Water</button><button aria-pressed="false">Flush</button></nav></div>
<section class="last"><div style="display:flex;justify-content:space-between;align-items:baseline"><h2>Last shot</h2><span class="cap">Today, 7:31, Classic</span></div>
<div class="fig hero">{fig("28", "s")}<b>·</b>{fig("36.4", "g")}</div>
<div style="margin-top:14px">{chart(346, 96, show_axis=False)}</div></section>
<div class="tabs">{nav("Brew")}</div>"""
write("web-dashboard-phone", phone, phone_css)

# ---- phone profiles ----------------------------------------------------------
prof_css = """
html,body{width:390px;overflow-x:hidden}body{min-height:100dvh;padding-bottom:90px}
.head{display:flex;justify-content:space-between;align-items:center;padding:calc(env(safe-area-inset-top) + 22px) 22px 0}
.head h1{margin:0;font-family:Fr;font-weight:400;font-size:34px;letter-spacing:-.015em;line-height:1.1}
.group{padding:0 22px;margin-top:30px}
.group h2{font-size:19px;color:var(--roast)}
.group h2 span{font-family:Nu;font-weight:600;font-size:13px;color:var(--haze);margin-left:8px}
.rows{list-style:none;margin:6px 0 0;padding:0}
.row{display:grid;grid-template-columns:20px minmax(0,1fr) 84px;align-items:center;gap:12px;width:100%;padding:11px 0;text-align:left}
.row b{display:block;font-family:Fr;font-weight:400;font-size:21px;line-height:1.2;color:var(--ink);overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.row small{display:block;font-size:13.5px;color:var(--haze);margin-top:2px;white-space:nowrap}
.row small em{font-style:normal;margin-right:12px}
.mark{width:14px;height:14px;border-radius:50%;background:#E8D5BC;box-shadow:inset 0 0 0 2px #C38F62}
.tabs{position:fixed;left:0;width:390px;bottom:0;display:flex;justify-content:center;padding:6px 0 calc(env(safe-area-inset-bottom) + 18px);background:var(--linen)}
.tabs .seg{gap:30px}
"""
def prow(name, meta, pts, sel=False, note=None):
    m = '<span class="mark" title="Selected"></span>' if sel else "<span></span>"
    meta_html = "".join(f"<em>{x}</em>" for x in meta) if meta else note
    sp = spark(pts, tmax=40) if pts else '<span class="cap" style="text-align:right">Utility</span>'
    return f'<li><button class="row">{m}<span style="min-width:0"><b>{name}</b><small>{meta_html}</small></span>{sp}</button></li>'

fav = [("Classic", ["93°C", "30 s", "36 g"], [(0,0),(6,3),(9,9),(22,9),(30,6)], True),
       ("Turbo shot", ["92°C", "15 s", "45 g"], [(0,0),(3,6),(15,6)], False),
       ("Blooming 1:2.5", ["94°C", "38 s", "45 g"], [(0,0),(4,3),(14,3),(18,8.5),(38,6)], False)]
allp = [("Lever, 6 bar decline", ["91°C", "34 s", "38 g"], [(0,0),(8,2),(12,6),(34,3)]),
        ("Ristretto", ["93°C", "22 s", "24 g"], [(0,0),(5,3),(8,9),(22,9)]),
        ("Ethiopia Guji, long bloom with a slow ramp", ["95°C", "40 s", "50 g"], [(0,0),(4,3),(20,3),(28,7),(40,7)]),
        ("Allongé", ["94°C", "36 s", "90 g"], [(0,0),(3,4),(36,4)])]
body = f"""
<header class="head"><h1>Profiles</h1><div style="display:flex;gap:20px"><button class="link">Import</button><button class="link">New</button></div></header>
<section class="group"><h2>Favourites<span>3</span></h2><ul class="rows">{"".join(prow(n, m, p, s) for n, m, p, s in fav)}</ul></section>
<section class="group"><h2>All profiles<span>11</span></h2><ul class="rows">{"".join(prow(n, m, p) for n, m, p in allp)}{prow("Descale", None, None, note="Runs 12 minutes, water only")}</ul></section>
<div class="tabs">{nav("Profiles")}</div>"""
write("web-profiles-phone", body, prof_css)
print("ok")
