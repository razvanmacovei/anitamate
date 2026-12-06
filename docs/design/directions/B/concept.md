# Direction B: Manometer

## Concept

The Lelit Anita already has one honest instrument on its face: the analog pressure gauge. Manometer makes the whole round screen that gauge's printed dial. The ground is cream enamel paper. The two side arcs are real gauge scales drawn in ink, with fine graduations and no labels: boiler temperature on the left, pressure on the right, both rising from the bottom like mercury. Graduations darken up to the live value in the quantity's colour (caramel for heat, roast for pressure), a short needle marks the exact reading, and a small rust index sits just outside the scale at the setpoint, like the red mark a technician paints on a gauge bezel. The numbers are set like a printed instrument: Fraunces Soft numerals in fixed digit cells, small Nunito units, and pairs split by a thin vertical rule ("32 s | 36 g"). The same idea runs through the rest of the product. The brew progress is a linear ruler, the menu is an index on a vertical scale, and the web shot chart is a recorder trace with ticked axes and no box. The only motif is the graduation itself: lines of two lengths at an even pitch. It is precise, mechanical and honest. Nothing is drawn that does not measure something.

## Tokens

### Palette

| Token | Hex | Role |
|---|---|---|
| paper | `#F3ECE1` | Screen and page ground (cream enamel). Not the AI default #F4F1EA. |
| porcelain | `#FAF6EF` | Web sheets and the pressed state of rows |
| press | `#E9DDCC` | Pressed fill inside an outline control (screen) |
| ink | `#2B201A` | Primary text, hero numerals, lit ruler ticks, control glyphs |
| roast | `#5C473B` | Secondary text, pressure needle and lit pressure ticks, chart pressure line |
| haze | `#9C8D80` | Units, captions, unselected modes. Never used for body text. |
| grad | `#CDBFAE` | Minor graduations, separators, unlit ruler |
| gradMajor | `#A99887` | Unlit major graduations, needle at rest, secondary control strokes |
| faint | `#DFD4C6` | A scale whose sensor has failed (drawn, but empty) |
| caramel | `#B07843` | Temperature needle and lit temperature ticks, chart temperature line |
| rust | `#8E3E1E` | The index colour: setpoint marks, the selected item, the primary control ring, error mark. Same value as the logo disc. |
| cream | `#F3E6D6` | Logo bean only |
| bezel | `#121010` | Outside the disc (mockups only; it is the glass bezel) |

Rules:
- Rust is scarce. It always means "the mark": where you want to be (setpoint), where you are (selected item, active nav), or what to press (primary control). Error uses rust too, and calmness comes from layout and copy, not a new alarm red.
- State is shown by the needle's position against the rust index, never by recolouring the arc. "Too cold" is the needle below the index. "Ready" is the needle on it.
- All colours are flat and opaque. Lit and unlit ticks are two flat colours, not one colour at two opacities, so RGB565 never blends or bands.

### Type

Fonts: Fraunces Soft Regular for numerals, titles and profile names. Nunito Medium 500 and SemiBold 600 for everything else. Numerals use fixed 0.56 em digit cells (no tabular figures in Fraunces), so live values never shiver. Units are Nunito SemiBold at 0.34 em in haze, minimum 12 px. A value pair is split by a 1.5 px rule 0.6 em tall in grad, with 0.34 em of space each side.

Round screen, 480 px:

| Style | Font | Size / line | Use |
|---|---|---|---|
| hero | Fraunces | 112 (single value), 92 (pair), drop to 80 if a pair holds a decimal over 99 | "36 g", "32 s \| 36 g" |
| clock | Fraunces | 96 | standby |
| display | Fraunces | 104 | steam temperature |
| selected | Fraunces | 36 | picker selection |
| title | Fraunces | 28 / 32 | profile name, error headline, "Steam" |
| menu | Fraunces | 44 primary, 30 others | menu index |
| secondary figure | Fraunces | 28 to 30 | "in 30 s at 93 °C", steam target |
| label | Nunito 600 | 20 / 24 | phase name, state ("Warming up") |
| body | Nunito 500 | 17 / 25 | error explanation |
| caption | Nunito 600 | 14 / 17 | "Hold to flush", "Stops at 40 g" |

LVGL fonts to generate with lv_font_conv, 4 bpp: Fraunces 112 and 92 (digits, ".", ":", estimated 40 to 60 KB together), Fraunces 28 to 36 (ASCII plus Latin-1, about 25 KB each, 2 sizes), Nunito 600 at 14 and 20, Nunito 500 at 17. Units are drawn in their own label so the numeral fonts stay digits-only.

Web:

| Style | Font | Desktop | Phone |
|---|---|---|---|
| live pair | Fraunces | 82 | 46 |
| last shot pair | Fraunces | 60 | 38 |
| page title | Fraunces | 36 | 36 |
| section | Fraunces | 28 | 22 |
| profile name | Fraunces | 30 (instrument), 22 (list) | 22 |
| history figure | Fraunces | 26 | 22 |
| nav, modes | Nunito 600 | 16 | 15 |
| body / sentence | Nunito 500 | 16 / 23 | 14 to 16 |
| caption | Nunito 600 | 14 / 18 | 13 to 14 |
| chart axis | Nunito 600 | 12 | 12 |

Sentence case everywhere. No all-caps, no letter-spaced eyebrows, no middle-dot strings.

### Gauge geometry (480 px disc, centre 240,240; scales with R on the web)

| Part | Value |
|---|---|
| Left scale (temperature) | 20 to 140 °C, from 130° (bottom) to 230° (top), 100° sweep |
| Right scale (pressure) | 0 to 12 bar, from 50° (bottom) to -50° (top), 100° sweep |
| Graduations | 25 per side, major every 4th (every 20 °C, every 2 bar) |
| Tick radii | outer R-14; minor 8 px long, 1.5 px; major 16 px long, 2 px; round caps |
| Needle | R-42 to R-11, 3 px, quantity colour. At rest on the stop pin: 2 px, gradMajor |
| Setpoint index | R-8 to R-3, 4 px, rust, round caps |
| Brew ruler | 224 px long, 21 ticks hanging below a 1.5 px rule, major every 5th (10 px), lit ticks ink, phase boundary as an 8 px tick above the rule |

### Strokes

| Use | Width |
|---|---|
| Minor graduation, separators, rules | 1.5 |
| Major graduation, control glyphs, primary control ring | 2 |
| Secondary control ring (-, +, power) | 1.5 in gradMajor |
| Needle | 3 |
| Index (setpoint, selection, nav) | 3 to 4, always rust |
| Web chart lines | pressure 2, weight 2, temperature 1.5 |

Controls are outline circles only: primary 76 px (r 38) with a rust ring and an ink glyph, secondary 48 px with a gradMajor ring. Glyphs are drawn, not icon-font: play (optically shifted 2 px right), stop square with 2.5 px corners, check, plus, minus, power, restart, three steam strands.

### Spacing

4 px base. Scale: 4, 8, 12, 16, 24, 32, 48, 72. On the round screen, content stays inside the scales: the usable column is about 340 px wide at the centre and narrows with the circle; nothing sits closer than 44 px to the disc edge at its height except the scales. Fixed vertical anchors: title row 74 to 104, hero centre 200, secondary row 262 to 300, primary control centre 380, caption 432.

### Motion

| What | Value |
|---|---|
| Needle and lit ticks | Track the value. Exponential smoothing, tau 80 ms, no easing curve and no overshoot: an instrument does not bounce. |
| Setpoint index | Moves with ease-out 200 ms when the target changes, so the change is visible. |
| Press on an outline control | Fill to press colour on pointer down, 100 ms; release fades in 150 ms. On the web, scale 0.97 with cubic-bezier(0.23, 1, 0.32, 1), 160 ms; reduced motion uses opacity 0.7. |
| Screen change | No slide, no zoom. The scales stay put on lv_layer_top; only the centre content crossfades, 160 ms ease-out (web), or switches instantly on the panel if the crossfade costs frames. |
| Shot start | The hero pair appears with opacity 0 to 1, 200 ms. Digits then update in place. |
| Target reached | The lit ruler reaches its end; the stop ring briefly fills with press colour, 300 ms. No flashing, no colour alarms. |
| Never | Decorative loops, breathing rings, spinning motifs, staggered list entrances, animated gradients. |
