# Direction A: Saucer

## Concept

The round display is an espresso cup seen from above. Its outer band is the glazed rim. The two side arcs sit in that glaze like a painted line: caramel on the left for boiler temperature, rust on the right for pressure. Both rise from the bottom like liquid in a glass, carry no labels, and show the setpoint as one short ink tick across the line. Inside the rim is the bowl, a flat latte surface that holds one thing at a time: the clock, a menu of words, the next shot, or the shot itself. When a shot starts, a crema pool opens in the centre and grows with the weight in the cup. It is a flat cream disc with a firmer caramel edge and one inner "tiger" ring, and it grows toward a dotted ring that marks the target. Progress needs no bar: when the crema meets the dots, the shot is done. On the web the same cup, drawn from the same geometry, sits on a latte saucer, and the precise numbers that the device leaves out are set beside the arcs on the saucer. Warm, ceramic and quiet. No boxes, no gradients, and no petals.

## Palette

Every colour is flat and opaque. Nothing on the device needs alpha blending except glyph anti-aliasing.

| Token | Hex | RGB565 | Role |
|---|---|---|---|
| bezel | `#15110F` | 0x1081 | outside the disc (mockups only; the panel's own black) |
| glaze | `#FCF9F4` | 0xFFDE | cup rim band, r 205 to 240 |
| bowl | `#F4ECE2` | 0xF77C | screen background inside the rim |
| line | `#E2D5C5` | 0xE6B8 | glaze line between rim and bowl, 1.5 px |
| track | `#E6DACC` | 0xE6D9 | empty arc track, vapour rings |
| ink | `#2A201B` | 0x2903 | numerals, titles, setpoint ticks, stop glyph |
| roast | `#5E4B40` | 0x5A48 | labels, secondary figures, inactive menu words |
| haze | `#9A8A7E` | 0x9C4F | units, captions, dotted target ring, neighbouring list items |
| caramel | `#B4794A` | 0xB3C9 | temperature arc, selection "bean", unit separator dot |
| rust | `#8E3E1E` | 0x89E3 | pressure arc, primary control stroke (start, confirm, restart). Same rust as the logo disc |
| crema | `#E8D5BC` | 0xEEB7 | crema pool fill |
| tiger | `#D9BD9A` | 0xDDF3 | inner ring of the pool |
| edge | `#C38F62` | 0xC46C | pool edge, 3 px |
| sage | `#6F7F62` | 0x6BEC | "connected" LED on the web only |
| brick | `#A5523F` | 0xA287 | faults only: the faulty quantity's arc turns into brick dots |

Web adds `linen #F0E8DD` (page), `saucer #E8DED1` (saucer disc) and one cup shadow disc `#E0D3C3`, offset 4/8 px. The shadow is a flat offset disc, not a blur, so it stays a flat colour on both targets.

## Type

Fraunces Soft Regular for every numeral and for titles; Nunito for labels and body text. Units are always Nunito SemiBold in haze, baseline-lifted. Digits sit in fixed 0.56 em cells (0.28 em for "." and ":") so live values never shift.

### 480 px round screen

| Style | Font | Size | Used for |
|---|---|---|---|
| clock | Fraunces | 120 | standby |
| hero | Fraunces | 104 | target weight, steam temperature |
| hero-live | Fraunces | 70 | "32 s · 36 g" during a shot (must fit inside the pool) |
| title | Fraunces | 42 / 40 | selected profile, selected menu word |
| word | Fraunces | 32 | menu words, error title (30) |
| figure-s | Fraunces | 24 to 30 | secondary figures (93 °C, 30 s) |
| neighbour | Fraunces | 24, haze | previous and next profile in the picker |
| label | Nunito SemiBold | 20 to 22 | phase name, profile name, button text |
| body | Nunito Medium | 18 / 1.4 | error explanation, "Warming up" |
| caption | Nunito Medium | 15 | error code |
| unit (hero) | Nunito SemiBold | 0.36 em | "g", "s", "°C" next to hero numerals |
| unit (small) | Nunito SemiBold | 0.52 em, min 14 px | units next to small figures |

LVGL fonts to generate with lv_font_conv, 4 bpp: Fraunces digits+".:°" at 120, 104, 70 and 30; Fraunces full ASCII at 42, 32 and 24; Nunito SemiBold full ASCII at 22 and 20 (plus 38 and 14 digits-free units "gs°Cbar"); Nunito Medium at 18 and 15.

### Web

| Style | Font | Size |
|---|---|---|
| page title | Fraunces | 34 / 1.1, -0.015 em |
| section | Fraunces | 22 (19 for groups on phone) |
| hero figure | Fraunces | 50 desktop, 44 phone |
| readout | Fraunces | 42 desktop, 32 phone |
| list figure / name | Fraunces | 28 / 21 |
| nav and links | Nunito SemiBold | 15.5 |
| body | Nunito Medium | 15.5 to 16 |
| caption | Nunito Medium | 13 to 13.5, haze |

## Strokes

| Element | Width |
|---|---|
| side arc value | 5 px, round caps |
| side arc track | 2 px |
| setpoint tick | 2 px, 20 px long, radial, ink |
| glaze line | 1.5 px |
| control circle | 2 px (64 px diameter; 88 px touch target via ext click area) |
| secondary control (+/-) | 1.5 px circle, 44 px |
| glyph strokes | 2 to 2.4 px, round joins |
| crema edge / tiger ring | 3 px / 1.5 px |
| dotted target ring | 64 dots, r 1.6 px, at r 128 |
| chart lines (web) | weight 2.2 px ink, pressure 2 px rust, hairlines 0.7 px |

## Geometry (480 screen)

- Centre 240/240. Rim band r 205 to 240. Arcs on r 223, each spans 100 degrees, centred on 9 and 3 o'clock, filling from the bottom up.
- Temperature scale 20 to 150 °C over the arc, so 93 °C sits a little above the middle and the steam setpoint 135 °C near the top. Pressure 0 to 12 bar, so 9 bar sits at three quarters.
- Content stays inside r 200. Top label baseline about y 90; primary control centred at y 406.
- Target ring r 128. Pool radius = 128 × sqrt(weight / target), so pool area tracks weight.

## Spacing

4-based scale: 4, 8, 12, 16, 24, 32, 48, 64. On the screen, a vertical rhythm of 60 px between menu words; 24 px between a figure and its row neighbour. On the web: gutter 22 (phone) / 56 (desktop), section gap 32 to 40, list rows 11 px vertical padding with no dividers.

## Motion

| What | Value |
|---|---|
| press | scale 0.97 (LVGL transform_zoom 248), 150 ms ease-out |
| screen change | 180 ms opacity on the content group only; the rim and arcs never move (they live on lv_layer_top) |
| side arcs | track the value directly, first-order smoothing τ 120 ms, no tweening, no pulse |
| crema pool | radius follows weight, τ 200 ms; updated at 10 Hz, 1 px steps |
| shot complete | edge ring 3 to 5 px over 400 ms ease-out, once (rare moment, delight allowed) |
| selection bean | scale 0.4 to 1 + opacity, 220 ms ease-out |
| web curves | ease-out `cubic-bezier(0.23,1,0.32,1)`, drawer `cubic-bezier(0.32,0.72,0,1)`; reduced motion swaps scale for opacity |

Never animated: the clock, live numerals, menu entry, list rows.

## Screens produced

- `png/screen-1-standby.png`: clock, "Warming up", logo at the bottom of the bowl. Left arc at 81 °C below its 93 °C tick.
- `png/screen-2-menu.png`: five words, the current one larger in ink with a caramel bean; power control at the bottom.
- `png/screen-3-brew-ready.png`: profile name with a chevron (tap to change), target 36 g, 93 °C and 30 s, dotted target ring, start control.
- `png/screen-4-brewing.png`: phase name, "32 s · 36 g" on the crema pool at 90 % of target, stop control.
- `png/screen-5-steam.png`: 131 °C live, target 135 °C with minus and plus, dashed vapour rings in place of crema.
- `png/screen-6-profiles.png`: previous and next names in haze, current name with bean, its figures and its pressure curve, confirm control.
- `png/screen-7-error.png`: plain-language title and explanation, Restart pill, code. The left arc turns into brick dots, so the arc itself shows which part is affected.
- `png/web-dashboard-desktop.png`, `png/web-dashboard-phone.png`, `png/web-profiles-phone.png`.

The generators that write the HTML are kept next to it (`html/gen_screens.py`, `html/gen_web.py`, `html/render.sh`).

## Self-critique (AI-slop checklist, research/emil.md) and the refinement pass

| Before | After | Why |
|---|---|---|
| Last-shot block had a four-column "Profile / Dose / Ratio / Peak" stat strip | One sentence: "Classic, from 18.0 g of coffee, peaking at 9.1 bar" | Item 3: the stat strip was the stock dashboard pattern |
| Last-shot hero at 62 px competed with the cup's 36 g | 50 px | Item 11: the cup is the hero on the dashboard |
| Saucer had an inner hairline ring | Removed | "Remove one accessory" |
| Profile-picker curve sat on a baseline that touched the next name | Curve alone | Accessory, and crowding |
| Two inner tiger rings ran through the live digits | One ring near the pool edge | Legibility of the hero |
| Units next to small figures were 11 px | 0.52 em, 14 px minimum | Unreadable at arm's length |
| Phone pages overflowed (headless minimum width) | Fixed 390 px layout | Item 25 |

Still open, judged honestly:
- The middle-dot separator appears only in "32 s · 36 g", because the brief asks for that form. Nowhere else.
- The cup-on-saucer image is close to Crema's own dial. That gives the two products a family resemblance, but Crema rejected crema *textures*, rotating crema and a cup-on-saucer *app icon*. The pool here is flat, does not rotate and is not an icon, but the owner should confirm that it does not cross that line.
- The haze text colour on the bowl is about 3.2:1. It is used only for units, captions and neighbouring items, never for something that must be read to act.
