# Direction C: Bloom

## Concept

When hot water first reaches the puck, the coffee blooms: a soft dome of crema rises, spreads and settles. Bloom builds the whole interface from that one moment. The screen is mostly empty warm paper. At its centre sits a single caramel bloom, made of four or five flat discs, each a little deeper in colour than the one outside it. Each inner disc drifts a few pixels towards the top-left light, so the shape reads as a dome rather than a target. The bloom is the only motif and it always means something. It breathes slowly while the boiler heats, it is still when the machine is ready, it grows towards a dotted target ring as the cup fills, and it goes grey and stops when something is wrong. The thin side arcs follow the same rule. They are hairlines that only appear when they have news: the left arc (boiler temperature, caramel, with an ink setpoint tick) shows while the boiler heats or during a shot, and shrinks to a short caramel sliver on the tick once the temperature is stable. The right arc (pressure, roast) only shows while the pump can run. Numbers are set large and calm in Fraunces Soft with small Nunito units. Every control is a 2 px outlined circle with a line glyph. Rust appears in one place only: the thing that needs you now (stop, a fault).

## Palette (all values are RGB565-exact, so the mockups show what the panel will show)

| Token | Hex | Role |
|---|---|---|
| paper | `#F7EFE7` | Background of the round screen and the web page. Latte-white, warmer than the generic #F4F1EA |
| bloom-1 | `#F7EBDE` | Outer bloom disc (caramel over paper at about 6 %) |
| bloom-2 | `#EFE3D6` | Bloom disc 2 (about 12 %) |
| bloom-3 | `#EFDBC6` | Bloom disc 3 (about 19 %), outer disc of the bloom mark |
| bloom-4 | `#E7D3BD` | Inner bloom disc (about 27 %). Hero numerals sit on it |
| core | `#DEC7AD` | Bloom core. Only used in the bloom mark and in pressed states |
| track | `#E7DBCE` | Arc tracks, the target ring, chart guides, hairline baselines |
| ink | `#292018` | Hero numerals, primary text, control strokes, setpoint tick |
| roast | `#5A4939` | Secondary numerals, labels, the pressure arc, the pressure line in charts |
| haze | `#9C8E7B` | Units, captions, inactive words, chevrons |
| caramel | `#B5794A` | Temperature arc, flow line, "current" dot, ratio figure |
| rust | `#9C4521` | Attention only: the stop control while brewing, a broken sensor arc |
| still-1 / still-2 | `#F2ECE4` / `#EAE3DA` | The bloom with its colour removed, after a fault |
| bezel | `#141110` | Mask outside the 480 px disc (mockups only) |

Rules: no gradients anywhere. The bloom discs are opaque colours that were blended in advance, never translucent layers. Rust and caramel never share a control.

## Type

Families: **Fraunces Soft Regular** for numerals, profile names and headings. **Nunito** SemiBold 600 for labels, Medium 500 for body text. **Dancing Script Bold** for the web wordmark only, as in Crema. Fraunces has no tabular figures, so every live digit sits in a fixed 0.56 em cell (on LVGL: a digits-only font with a fixed advance, or one label per digit). Units are Nunito 600 at 0.34 of the numeral size, never smaller than 14 px, baseline-aligned, coloured haze. Sentence case everywhere and no all-caps.

### Round screen (480 px, about 2.8 in, about 170 ppi)

| Style | Font | Size | Colour | Used for |
|---|---|---|---|---|
| clock | Fraunces | 104 | ink | Standby clock |
| hero | Fraunces | 104 (one value) / 76 (two values, "32 s · 36 g") | ink | Target weight, live temperature, shot time and weight |
| title | Fraunces | 40 / 34 / 30 | ink | Profile name in the picker / error title / profile name on Brew |
| menu | Fraunces | 33 | ink (current), roast (others) | Menu words |
| secondary figure | Fraunces | 28 to 34 | roast | Targets under the hero, the steam setpoint, warming temperature |
| label | Nunito 600 | 20 | roast | Phase name, screen name (Steam) |
| body | Nunito 500 | 19 / 27 | roast | Error explanation, at most 300 px wide |
| caption | Nunito 600 | 15 / 16 | haze | "of 40 g", "warming to 93°", control captions |
| unit | Nunito 600 | 0.34 em, at least 14 | haze | s, g, bar |

### Web

| Style | Font | Desktop | Phone | Notes |
|---|---|---|---|---|
| instrument hero | Fraunces | 92 | 80 | inside the SVG instrument |
| h1 | Fraunces | 46 | 36 | profile name, page title. Tracking -0.01em |
| h2 | Fraunces | 22 | 20 / 21 | section heading ("This shot", "Last shot", groups) |
| figure | Fraunces | 28 to 30 | 18 to 26 | stats, with digit cells |
| body | Nunito 500 | 16 / 1.45 | 16 | inputs at least 16 px on phones |
| label | Nunito 600 | 15 | 14.5 to 16 | row names, mode words, nav |
| caption | Nunito 600 | 13 | 13 | chart keys and axes (11 in the chart) |
| wordmark | Dancing Script | 27 | 27 | with the 30 / 26 px logo |

## Strokes

| Element | Width | Colour |
|---|---|---|
| Side arc value | 3 px, round caps (2.5 on the phone instrument) | caramel (temperature), roast (pressure) |
| Side arc track | 2 px, round caps | track |
| Setpoint tick | 2 px, 17 px long (11 inside, 6 outside the arc), radial | ink |
| Stable mark | 3 px sliver, ±6.6° around the setpoint (no tick) | caramel |
| Fault arc | 2 px, six dashes | rust |
| Control circles | 2 px, no fill. Primary d = 64 to 76, secondary d = 44 | ink / roast / rust |
| Glyphs | 2 px, round joins, optically centred (play nudged right by 1/6 of its size) | same as the circle |
| Target ring | 2 px, dotted (1 on, 7 off) | track |
| Chart lines | 2.2 px live, 1.6 px sparklines, guides 0.8 px | roast, caramel, track |

## Geometry and spacing (round screen)

- Centre (240, 240). Side arcs at r = 226 (inside the 240 edge, clear of the bezel lip). Left arc runs 215° to 325° and right arc 145° to 35°, both 110°, measured clockwise from 12 o'clock and filling from the bottom up.
- Arc scales: temperature 20 to 110 °C for brew (100 to 150 °C on Steam), pressure 0 to 12 bar.
- Content stays inside r = 200. Primary control centre at y = 394 to 410 (r 154 to 170 from the centre), so it never touches the arcs.
- Bloom: outer radius 150 at rest. Disc radii are 1, 0.79, 0.61, 0.46 (and 0.33) of it, so the steps widen towards the edge like a ripple. Each inner disc drifts (-2, -3) px.
- During a shot: r = Rmax × (0.38 + 0.62 × weight / target), Rmax = 140, centred at y = 228. The dotted target ring sits at Rmax.
- Spacing scale: 4, 8, 12, 16, 24, 32, 48, 64. Web gutters are 22 on phones and 64 on desktop. Gap between web sections: 34 to 38.

## Motion

| What | How | Why |
|---|---|---|
| Heating breath | Outer bloom radius ±6 px with a 4.8 s sine period (inner discs ±4, ±3, ±2). Changes in 1 px steps only, so it costs about 2 to 3 redraws a second. Stops when the temperature is within ±0.5 °C for 10 s | State: "not ready yet", without a word |
| Shot growth | Radius follows the weight directly with exponential smoothing (τ = 120 ms) and redraws only on a 1 px change. Linear, not eased | It is functional data, not decoration |
| Shot complete | Bloom eases to its final radius and the core disc appears, 400 ms ease-out. Once per shot, so a small delight is allowed | Rare event |
| Arc appears | End angle grows from the bottom to the value in 240 ms ease-out (`lv_anim_path_ease_out`). No fade, because a fade would need alpha blending | It shows where the arc comes from |
| Arc value | Tracks the sensor with τ = 150 ms smoothing and no easing | Live data |
| Arc to stable mark | The arc shrinks to the sliver in 300 ms ease-in-out | One calm change of state |
| Press | Circle fills with core for 120 ms. Web: scale 0.97, 160 ms `cubic-bezier(0.23,1,0.32,1)` | Feedback on pointer-down |
| Screen change | No slide and no full-screen fade (both cost a full-screen blend). The bloom object is re-parented onto the next screen, so it stays put while the words around it change | Continuity without CPU cost |
| Fault | Breathing stops, the discs swap to the still colours in one frame, and the arc breaks into dashes. Nothing blinks | Calm, not alarming |
| Web reduced motion | No breath (static bloom), crossfades instead of scale | `prefers-reduced-motion` |

## Behaviour rules

1. The bloom only moves when something is happening: heating (breath), a shot (growth), finishing (settle). Otherwise it is still.
2. An arc is drawn only when it has news. Temperature: a full arc while heating, cooling or brewing, a caramel sliver on the setpoint when stable, rust dashes when the sensor is lost, nothing at all on browsing screens (profile picker). Pressure: shown on Brew and during a shot, hidden elsewhere.
3. Out of range is shown by where the value sits against the tick, never by colour. Colour changes only for a fault.
4. One hero value per screen. During a shot it is "time · weight" with the weight carrying the target. Without a scale the hero is time alone.
5. The web never adds text labels to the arcs. It puts the live value, with its unit, just outside the end of each arc on desktop, and on the phone as a small row below the instrument.

## Self-critique (AI-slop checklist, research/emil.md section 4) and the refinement pass

| Before | After | Why |
|---|---|---|
| The setpoint tick and the stable sliver crossed on the menu and read as an "x" glyph | Stable state draws only the caramel sliver, with no tick | Two marks at one spot looked like an icon, not a gauge (check 11) |
| Units at 0.34 em became 10 px on secondary figures | Units never go under 14 px | Legibility at arm's length (check 25) |
| The profile was 36 g on one screen and 40 g on another | One profile everywhere: Slow bloom, 93°, 40 g, 36 s. The shot is at 32 s, 36 g of 40 g | No fake-looking data (check 14) |
| Flow was drawn on the pressure axis without a scale | Second axis in caramel (0 to 4 g/s), aligned to the same guides | A chart that misleads is worse than none |
| "Brew" appeared twice on the phone (nav tab and mode word) | The nav tab is now "Machine" | One name for one thing |
| Bloom disc 3 (`#EFDBCE`) turned pink after RGB565 rounding | `#EFDBC6` | The hue stays caramel on the real panel |
| Desktop header carried "• anitamate.local" | Removed. Connection state only appears when it is lost (the "news" rule) | Remove one accessory |
| Menu bloom mark rendered as a blurry blob | A crisp three-disc bloom mark (r 11 / 7 / 3.5) | The motif at icon size has to be sharp |
| Phone mockup clipped by Chrome's 500 px minimum window | Phone page laid out at a fixed 390 px from the left | Rendering fix |

Checks that pass: no cards, borders or boxes (1); no gradients (2); no all-caps, no arrows on buttons, no monospace (4); no accented headline word (8); every visible label carries meaning, and the arcs have none (9); the hero is always the largest thing (11); spacing is on the 4-based scale (12); digit cells stop jitter (21); one motif and one accent rule, so a similar prompt would not land here (13).

Known weak spots, left open for the owner:
- The menu is a plain word list. It is calm and avoids Meraki's triangle of rings, but it is the least "designed" screen. It could become a vertical wheel with the bloom behind the centred word.
- The desktop right column (name, figures, chart, last shot) is close to a standard dashboard order. Its saving grace is the lack of boxes and that the instrument leads.
- Concentric discs can read as a target at a glance. The top-left drift and the widening steps keep this down, but it needs a look on the real panel.

## LVGL 8.4 feasibility and CPU cost

- **Bloom:** 4 or 5 `lv_obj` circles (`LV_RADIUS_CIRCLE`, opaque `bg_color`, `bg_opa = LV_OPA_COVER`, no border, no shadow). Because the colours are blended in advance, LVGL never alpha-blends them. Each is an opaque fill with anti-aliased edges. Overdraw is the sum of the disc areas, about 2.2 times the outer disc. At r = 150 that is about 155 k px, roughly a third of the screen. A full bloom redraw, with the hero digits on top, should take about 10 to 20 ms on an ESP32-S3 writing to a PSRAM framebuffer. This is an estimate and needs measuring with `LV_USE_PERF_MONITOR`.
- **Breathing cost:** a changed radius invalidates the disc's whole bounding box, so every breath step is a full bloom redraw. Changing only on 1 px steps limits that to about 12 redraws per 4.8 s cycle, about 2.5 per second. That is roughly 5 % of one core (estimate). Do not drive it every 16 ms. Breath only runs while heating, and never during a shot.
- **Shot growth:** about 80 px of growth in 30 s means about 3 redraws a second, plus the numerals that change anyway.
- **Side arcs:** `lv_arc` with the knob removed, `arc_rounded`, the background arc as the track. LVGL 8's `lv_arc_set_value` invalidates only the changed sector. The tick is an `lv_line` with 2 points. The stable sliver is the same arc with `start/end` set around the setpoint. The fault dashes are six small `lv_arc` objects. All are cheap.
- **Dotted target ring:** LVGL 8 cannot dash an arc. Draw it as 45 dots of 2 px in a `LV_EVENT_DRAW_POST` callback on the bloom parent (`lv_draw_rect` with a circle radius), or as one A4 ring image recoloured to track (about 40 KB). Both are only redrawn with the bloom.
- **Controls:** `lv_obj` circles with a 2 px border, transparent background and line glyphs, either as `lv_line` paths or as A4 icon images (about 1.6 KB each, as the current icons are). Press state: `bg_color = core`, `bg_opa = COVER`. No `transform_zoom`, so no layer render.
- **Things this direction deliberately avoids:** `opa` below COVER on large objects, screen fade or slide animations, shadows, and gradients. These are where software blending gets expensive and where RGB565 bands.
- **Fonts** (lv_font_conv, 4 bpp, estimates): Fraunces 104 digits plus `: ° .` about 40 KB; Fraunces 76 digits about 25 KB; Fraunces 28 to 40 with Latin about 30 to 45 KB each (consider 3 sizes: 40, 33, 30); Nunito 600 at 15, 16, 20 and Nunito 500 at 19 with Latin about 15 to 20 KB each. That is about 250 KB in total, against about 2.5 MB of app-partition headroom, and the Montserrat sizes this replaces free about 100 KB.
- **Standby dimming** is the panel backlight, not an overlay, so it is free.

## Files

- HTML sources: `docs/design/directions/C/html/` (generated by `build.py`, rendered by `render.sh`)
- PNGs: `docs/design/directions/C/png/`
