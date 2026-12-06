# AnitaMate final design: "Manometer", refined

Status: final, for implementation. Supersedes `docs/design/directions/*`.
Mockups: `docs/design/final/png/`. Source of every mockup: `docs/design/final/html/build.py` (run `python3 build.py && ./render.sh`). Where this text and a mockup disagree, this text wins.

## 0. Decision

**Winner: B "Manometer".** All three judges (UX 8/10, taste 7.5/10, feasibility 8/10) ranked it first, and I agree: it is the only direction whose motif comes from the product itself (the Anita's own pressure gauge), it keeps one consistent rule ("rust = the mark"), and it is the cheapest to draw on the T-RGB.

What was grafted, and from where:

| From | Graft | Why |
|---|---|---|
| A | Continuous thin side arcs (4 px value on a 2 px track, round caps) replace B's 25-tick graduations. Only 5 quiet printed graduations per side remain. The heavy diagonal end ticks are gone. | Honours the owner's "thin side lines" literally; removes the bezel clutter all three judges flagged. |
| A | Every control gets a hit area of at least 88 px (`lv_obj_set_ext_click_area`). Menu rows on a 60 px pitch. | Wet hands, 2.1" panel. |
| A | Calm standby: clock without a leading zero, one-colour colon, logo at the bottom, nothing else unless something is wrong. | Taste judge. |
| A | Scale status in the web header ("Precisa, 31.2 g"). | Scale is the owner's main accessory. |
| C | Rust dashed arc for a failed sensor. | Strongest "where is the fault" cue. |
| C | Live values at the arc ends on the web (desktop and phone). | Precision without labelling the arcs. |
| C | Live "This shot" chart on the web dashboard while brewing. | |
| C | Profile picker: one profile at a time with a one-line description and a caramel pressure curve. Merged with B's roller: the previous and next names stay visible and are tappable. | Best picker (taste, UX); buildable with fixed fonts (feasibility). |
| C | Flush is its own control and its own web mode. "Hold to flush" is gone. | Tap vs hold with wet fingers starts the wrong process. |

Fixes made inside B: every caption that drives an action is Nunito 600, 18 px or larger, in roast (haze is for units only); every error headline has a verb; the phone chart has both y axes; the brewing ruler is reduced to one lit line with three ticks so it no longer competes with the hero; pipes ("|") appear only in the live hero pair; the font set is cut to 7 LVGL fonts; the meter is a custom widget, not `lv_meter`.

Rejected on purpose:
- C's "arc shrinks to a sliver when stable" and "arc disappears when it has no news". The UX judge showed both make the arcs harder to learn. Instead both scales are always drawn as a track with graduations; the value arc is simply empty when the quantity is 0 or not relevant. That is still "news only" (nothing coloured is drawn) without frames that come and go.
- A's saucer and crema pool, A's pill button, C's bloom discs (all three judges).
- Dancing Script (third family, 81 KB). The wordmark is Fraunces Soft.

## 1. Concept

The Lelit Anita has one honest instrument on its face: the analog manometer. AnitaMate turns the round screen into that instrument's printed dial on cream enamel. Two thin arcs hug the left and right edges: boiler temperature on the left, pump pressure on the right, both rising from the bottom like mercury. They carry no labels; a short rust index across each arc marks where the machine wants to be, and the reading is simply "below the mark", "on the mark" or "past it". Between the arcs sits one calm number in Fraunces Soft with a small Nunito unit. The only motif is the instrument itself: a line of a fixed width, a few printed graduations, and a rust mark. Nothing is drawn that does not measure something. The same language carries over to the web, where the arcs frame the live numbers and the shot chart is a recorder trace with ticked axes and no box.

## 2. Design tokens

### 2.1 Palette

Every value is exactly representable in RGB565, so the panel shows what the mockups show. The web uses the same hex values.

| Token | Hex | RGB565 | Role |
|---|---|---|---|
| paper | `#F7EFE6` | `0xF77C` | Ground: screen background and web page. |
| porcelain | `#FBF8F2` | (web only) | Web: hovered list row, open sheet. |
| well | `#EDE5D9` | (web only) | Web: input fill, notes field. |
| press | `#E6DBCE` | `0xE6D9` | Pressed fill inside an outline control (screen and web). |
| ink | `#292019` | `0x2903` | Text, hero numerals, control glyphs, lit ruler, weight trace, QR modules. |
| roast | `#5A493A` | `0x5A47` | Secondary text, every action caption, pressure value arc, pressure trace. |
| haze | `#8C7D6B` | `0x8BED` | Units only (3.5:1 on paper). Never body text, never a caption that drives an action. |
| grad | `#CEBEAD` | `0xCDF5` | Arc tracks, unlit ruler, separators, disabled glyphs and rings. |
| scale | `#AD9A84` | `0xACD0` | Printed graduations, secondary control rings, pair separator, flow trace. |
| caramel | `#AD7942` | `0xABC8` | Temperature value arc, temperature trace, profile curve on the screen picker. |
| rust | `#8C3D21` | `0x89E4` | "The mark": setpoint index, selected item, primary control ring, active nav, fault dashes, warning glyphs. Same family as the logo disc. |
| cream | `#F7E7D6` | `0xF73A` | Logo bean only. |
| sage | `#6B7D63` | (web only) | Web: "connected" dot only. |

Rules:
1. Rust is scarce and always means "the mark": where you want to be, what is selected, what to press, what is broken. A fault is told apart from a setpoint by form (dashes, the "!" ring, a sentence), not by a second red.
2. State is shown by where the value arc ends relative to the rust index, never by recolouring the arc.
3. All colours are flat and opaque. No gradients, no shadows, no opacity layers on the panel. On the web, the only translucency allowed is the 35% underline colour of text links.
4. Contrast on paper: ink 14:1, roast 7.5:1, rust 6.6:1, haze 3.5:1, caramel 3.3:1 (used for strokes and large figures only).

### 2.2 Typography

Families: **Fraunces Soft Regular** (`FrauncesSoft-Regular.ttf`) for numerals, titles, profile names, menu words. **Nunito SemiBold 600** for every label on the panel; **Nunito Medium 500** and **SemiBold 600** on the web. No Bold, no italics, no all-caps, no letter-spaced eyebrows. Sentence case everywhere.

Numerals: Fraunces has no tabular figures, so every live digit sits in a fixed cell of 0.56 em (the "." and ":" in a 0.26 em cell). Units are a separate Nunito 600 label in haze, baseline aligned, 0.14 em gap.

#### Round screen (480 x 480, 2.1", about 228 ppi, read at about 50 cm)

| Token | Font | Size | Colour | Used for |
|---|---|---|---|---|
| `hero` | Fraunces, digits | 112 | ink | Single hero value: clock, brew target, setpoints, final yield. |
| `pair` | Fraunces, digits | 92 | ink | Live pair "32 s \| 36 g", chart-mode elapsed time. |
| `title` | Fraunces | 34 / line 38 | ink or roast | Screen titles, profile names, menu words, adjust values, error headline. |
| `figure` | Fraunces | 26 / line 30 | roast (ink for the live scale reading) | Secondary figures, ruler target, neighbour profile names, host name. |
| `state` | Nunito 600 | 22 / line 28 | roast | State lines ("Warming up, ready in about 4 min"), phase name, "Done". |
| `label` | Nunito 600 | 18 / line 24 | roast (ink when selected) | Action captions, body text, warnings, mode words, units of `figure`. |
| `unit` | Nunito 600 | 32 | haze | Units of `hero` and `pair` only (glyph subset). |

#### Web

| Token | Font | Desktop | Phone | Notes |
|---|---|---|---|---|
| live pair | Fraunces | 92 | 76 (single) / 56 (pair) | inside the instrument |
| arc-end value | Fraunces | 34 | 22 | at the top end of each arc |
| h1 | Fraunces | 40 (44 in the editor) | 36 | page title, profile name, tracking -0.01em |
| h2 | Fraunces | 26 | 22 | "This shot", "Last shot" |
| h3 | Fraunces | 21 | 21 | "Earlier", settings sections, settings index |
| list figure | Fraunces | 26 to 28 | 19 to 28 | history and profile figures |
| body | Nunito 500 | 16 / 1.5 | 16 / 1.5 | inputs never below 16 px on phones |
| label | Nunito 600 | 16 | 15 to 16 | nav, mode words, field names |
| caption | Nunito 600 | 14 / 1.35 | 14 | group names, dates, help text (500) |
| chart axis | Nunito 600 | 12 | 12 | axis numbers and phase names |
| unit | Nunito 600 | max(0.36 em, 12 px) | same | haze |
| wordmark | Fraunces | 25 | 22 | "AnitaMate" next to the 34 / 28 px logo |

### 2.3 Strokes, radii, sizes

| Element | Value |
|---|---|
| Side arc track | 2 px, grad, round caps |
| Side arc value | 4 px, caramel (temp) or roast (pressure), round caps. Widths differ by an even 2 px so LVGL can centre them. |
| Printed graduation | 2 px, scale, 8 px long, radial |
| Setpoint index | 4 px, rust, 22 px long, radial, crosses the arc |
| Fault dashes | 3 px, rust, butt caps |
| Primary control | circle d 76, 2 px rust ring, 2 px ink glyph |
| Secondary control | circle d 56, 1.5 px scale ring, 2 px ink glyph |
| Small control (power) | circle d 44, 1.5 px scale ring |
| Disabled control | ring and glyph in grad |
| Ruler | track 2 px grad, lit part 4 px ink, ticks 2 px scale 6 px long, target end 3 px rust 20 px tall, phase mark 2 px ink 6 px above |
| Pair separator | 2 px scale, 0.6 em tall, 0.32 em space each side |
| Selection index | 3 to 4 px rust, round caps, 16 to 30 px long |
| Radii (panel) | none except circles |
| Radii (web) | inputs 12, notes field 12, pills = height / 2, switch 14. Nothing else is rounded; no cards exist. |
| Glyphs | drawn line art, 2 px (1.7 to 1.8 for small status glyphs), round caps and joins. Play is shifted 2 px right for optical centring. |

### 2.4 Spacing and layout grid

4 px base. Scale: 4, 8, 12, 16, 24, 32, 48, 64.

Round screen anchors (y is the top of the text box unless "centre" is said; x is centred on 240 unless given):

| Slot | y | Notes |
|---|---|---|
| Status slot | 24 to 48 | warning and status glyphs, only when something is wrong |
| Title | 62 to 104 | `title` or `state` |
| Hero | top 124 to 144, visual centre about 196 | `hero` or `pair` |
| Secondary line | 246 to 290 | `figure` + `label` sentence, or state line |
| Scale line / ruler | 278 to 320 | |
| Control row | centre 372 to 392 | primary at x 240; secondaries at x 150 and 330 (156 / 324 when labelled with long words) |
| Caption row | 410 to 432 | under controls, `label` |
| Arc band | r 208 to 238 | nothing else may enter it |
| Content circle | r 200 | text must stay inside |

Web: page gutter 64 desktop, 22 to 24 phone. Max text column 640 (settings), 520 (forms on phone). Desktop dashboard is two columns: instrument centred at x 430, right column at x 852, width 500.

### 2.5 Motion

Emil's rules, adapted to a 10 fps-class software renderer. Frequency decides: the panel is used 50+ times a day, so almost nothing on it animates.

**Panel (LVGL)**

| What | Spec |
|---|---|
| Press | `LV_STATE_PRESSED`: bg colour press, opa cover, applied on pointer down. Transition in 0 ms, out 120 ms `lv_anim_path_ease_out`. No `transform_zoom` (needs an offscreen render). |
| Screen change | Instant (`lv_scr_load`, no anim). The arcs live on `lv_layer_top()` and never redraw on a screen change. Keep the existing "wait while a screen-load animation runs" guard. |
| Arc values | Exponential smoothing, tau 80 ms, recomputed at 10 Hz; redraw only when the end angle moves at least 0.25 deg (1 px at r 226). No easing, no overshoot. |
| Setpoint index | When the user changes a target: 200 ms `lv_anim_path_ease_out` on the index angle. When the profile changes: jump. |
| Live numerals | Update in place at 10 Hz. Never animated, never faded. |
| Ruler | Lit length follows weight (or time) directly, 1 px steps. |
| Shot complete | The stop glyph becomes a check, the title becomes "Done", the hero becomes the final yield. One frame, no flash. |
| Never | Loops, breathing, pulsing, blinking, spinners, fades of large areas, staggers. Heating is shown by the arc moving, not by motion. |
| Reduced motion | The panel has no motion to reduce. Standby dimming is backlight only. |

**Web**

| What | Spec |
|---|---|
| Easing tokens | `--ease-out: cubic-bezier(0.23, 1, 0.32, 1)`, `--ease-in-out: cubic-bezier(0.77, 0, 0.175, 1)`, `--ease-drawer: cubic-bezier(0.32, 0.72, 0, 1)` |
| Press | `:active { transform: scale(.97) }`, `transition: transform 160ms var(--ease-out)`. Feedback on pointer down. |
| Mode / nav / choice index | the rust index slides with `transform: translateX`, 220 ms `--ease-in-out`. |
| Route change | content opacity 0 to 1, 140 ms ease-out. No slide. |
| Modal (brew confirm, delete) | enter opacity 0 + scale .96 to 1, 200 ms ease-out; exit 140 ms ease-out. Centred. |
| Bottom sheet (phone pickers) | enter 320 ms `--ease-drawer`, exit 220 ms. |
| Tooltip on chart | 150 ms ease-out, fade only. |
| Live chart, arcs, numerals | no animation (`animation: false` in Chart.js). |
| Hover | only inside `@media (hover: hover) and (pointer: fine)`: row background porcelain, 150 ms ease. |
| Reduced motion | `prefers-reduced-motion: reduce`: no scale on press (opacity .7 instead), no index slide (jump), route change and modals use opacity only, 120 ms. |
| Never | `transition: all`, ease-in, scale(0) entrances, width/height/top animation, keyframes on retriggered elements. |

## 3. The side arcs

Coordinates on the 480 x 480 panel, centre (240, 240). Angles in degrees, 0 = 3 o'clock, increasing clockwise (LVGL convention, y down).

| Part | Left: boiler temperature | Right: pump pressure |
|---|---|---|
| Arc centreline radius | 226 | 226 |
| Bottom end (value = min) | 130 deg, point (94.7, 413.1) | 50 deg, point (385.3, 413.1) |
| Top end (value = max) | 230 deg, point (94.7, 66.9) | 310 deg (= -50), point (385.3, 66.9) |
| Sweep | 100 deg, clockwise from bottom to top | 100 deg, counter-clockwise from bottom to top |
| Range | 0 to 160 degC | 0 to 12 bar |
| Mapping | `a = 130 + 100 * clamp(T / 160, 0, 1)` | `a = 50 - 100 * clamp(P / 12, 0, 1)` |
| Resolution | 0.625 deg per degC, 2.5 px per degC | 8.33 deg per bar, 33 px per bar |
| Graduations | at 0, 40, 80, 120, 160 degC | at 0, 3, 6, 9, 12 bar |
| Value colour | caramel | roast |
| Setpoint | `boiler.target_temperature` | the active phase's target pressure (Brew, Status); none elsewhere |

Layers per arc, back to front:
1. Graduations: radial lines from r 209 to r 217, 2 px, scale.
2. Track: arc at r 226, 2 px, grad, round caps, full 100 deg.
3. Value: arc at r 226, 4 px, from the bottom end to `a(value)`, round caps. Not drawn when the value is at or below the minimum.
4. Setpoint index: radial line from r 214 to r 236, 4 px, rust, round caps, at `a(setpoint)`.

LVGL draw calls: left value `lv_draw_arc(240, 240, 226, 130, a, dsc)`; right value `lv_draw_arc(240, 240, 226, a, 50, dsc)` with `a` normalised to 0..359 (LVGL wraps when start > end).

States:

| State | Drawn | When |
|---|---|---|
| ok | all four layers | normal |
| idle | graduations + track only | no value to show: pressure outside Brew/Status, either arc on Welcome, both arcs when the controller is not connected or updating |
| error | graduations + 7 rust dashes, 3 px, each 100/13 = 7.7 deg long with equal gaps, starting at the bottom end. No track, value or index. | the sensor of that quantity has failed (runaway / probe lost for temperature; pressure sensor fault for pressure) |

Reading: below the index = not there yet (heating, pressure building); value end on the index = ready / on target; past the index = too hot / over target. Over-range values stop at the top end. No colour changes by state.

Build (feasibility judge): do not use `lv_arc` or `lv_meter` at 480 x 480. Write one custom widget `SideScale` per side, an `lv_obj` sized to the arc's bounding box (left: x 2 to 110, y 56 to 424; right: x 370 to 478, same y), clickable flag off, placed on `lv_layer_top()`. Its `LV_EVENT_DRAW_MAIN` callback draws all layers with `lv_draw_arc` / `lv_draw_line` using the off-object centre (240, 240). On a value change it invalidates only the bounding box of the changed sector (old end to new end, padded by 6 px); a full widget invalidate (about 40k px) is acceptable as a first version at 10 Hz. Fault dashes are drawn in the same callback. Raise `LV_CIRCLE_CACHE_SIZE` from 4 to 12 in `lv_conf.h`.

Accessibility (web): each arc SVG has `role="img"` and a translated `aria-label`, for example "Boiler 92.6 degrees, target 93".

## 4. Round screen spec

Global behaviour:
- Arcs persist on `lv_layer_top()` on every screen except Standby-dimmed (they stay, the backlight dims) and Welcome (idle).
- Gestures: swipe up anywhere on Brew, Status (after completion), Steam, Water, Grind, Info and Profiles opens the Menu (existing `action_on_screen_swipe`). On Profiles, swipe left = next profile, swipe right = previous (existing). The first three times the Brew screen is shown after a fresh install, the caption slot under the controls reads "Swipe up for the menu" for 4 s (replaces the old touch icon).
- Hit areas: primary controls `ext_click_area` 6 (76 + 12 = 88), secondary 16 (56 + 32), power 22, menu and picker rows are full-width 60 px tall objects. Text links ("Tare") get a 88 x 60 transparent hit object.
- Status slot (y 24 to 48, centred, 24 px glyphs, 16 px gap): shown only when something needs attention. Glyphs from the warnings widget: steam switch on, scale lost, scale battery low, flush recommended, water low, temperature unstable, cleaning due. Warning = roast, error = rust. Tap the slot = open the warnings list (same layout as the confirm overlay, with only Back). System glyphs on Standby/Info: no Wi-Fi, update available (Bluetooth glyph only while a scale is connecting).
- Fonts and colours are tokens from section 2. "label" = Nunito 600 18 roast, "state" = Nunito 600 22 roast.

### 4.1 Standby (`screen-01-standby.png`)

| Element | Position | Spec |
|---|---|---|
| Clock | top 132, centred | `hero` 112, ink, "7:42" (no leading zero; 24 h per setting). Hidden when there is no time (no Wi-Fi): the logo moves to the centre at 64 px. |
| State line | top 262 | `state`: "Warming up, ready in about 4 min" (ETA from heating rate; omit the ETA part when unknown), "Ready", or `system.error_label` text for system states (see 4.15). |
| Logo | centre (240, 396), 44 px | the AnitaMate logo image (rust disc, cream bean). |
| Status slot | y 24 to 48 | only when something is wrong. |
| Arcs | | temperature ok; pressure idle. |
| Touch | anywhere | `action_on_wakeup` (Brew screen + MODE_BREW). |
| Dimming | | after the standby timeout the backlight goes to standby brightness. Nothing else changes. |

### 4.2 Menu (`screen-02-menu.png`)

An index on a vertical scale.

| Element | Position | Spec |
|---|---|---|
| Index line | x 158, from the first to the last row centre | 2 px grad |
| Rows | first row centre y 116, pitch 60 | each row: a 12 px scale tick at x 158 to 170, word at x 188 in `title` 34 roast. The current mode (the screen you came from, Brew by default) is ink with a 30 px rust index from x 144 to 174, 4 px. |
| Items | | Brew, Steam, Water (hidden when `system.dual_boiler`), Grind (hidden unless `system.grind_available`), Profiles, Info. With 6 items the first centre moves to y 86. Row hit object: x 120 to 400, 60 px tall. |
| Power | centre (240, 424), d 44 | small control, power glyph; `action` standby. |
| Arcs | | temperature ok; pressure idle. |

### 4.3 Brew, ready (`screen-03-brew.png`)

| Element | Position | Spec |
|---|---|---|
| Profile name | top 66 | `title` 34 ink + 10 px chevron (roast) 8 px after the text. Max width 300, ellipsis. Tap row (x 90 to 390, y 56 to 112) = `onProfileSelect` (opens Profiles). |
| Hero | top 124 | `hero` 112: target weight "36" + unit "g" when the profile is volumetric and a scale is available; otherwise target time "30" + "s". |
| Secondary line | top 246 | `figure` 26 + `label`: "30 s at 93 °C" (time, or "about 36 g" when the hero is time, then the brew temperature). |
| Scale line | top 290 | scale glyph 20 px roast, live weight `figure` 26 ink "0.0 g", then "Tare" `label` underlined (1.5 px scale underline, offset 4). Tap "Tare" = tare (was long press on the mode switch). Hidden when no scale. Smart Dose: when `set_dose_available`, a 24 px glyph (cup = state 1, portafilter = 3, hand = 2) sits 16 px right of "Tare"; tap = `onSetDose`; disabled = grad. While Smart Dose waits for a weight the line reads "Place the cup on the scale" instead of blinking. |
| Flush | centre (150, 380), d 56 | secondary, flush glyph (group head with falling drops). Caption "Flush" at top 420. Tap = flush for the configured duration (`onFlush`); during the flush the glyph becomes stop and the caption "Stop". |
| Brew | centre (240, 380), d 76 | primary, play glyph. Tap = `onBrewStart`. No long press any more. No caption. |
| Adjust | centre (330, 380), d 56 | secondary, adjust glyph (two sliders). Caption "Adjust". Tap = `onProfileSettings` (enters adjust mode, 4.4). |
| Status slot | y 24 to 48 | active warnings. |
| Arcs | | temperature ok with index at the profile temperature; pressure ok, value empty, index at the profile's main pressure target (9 bar). |

### 4.4 Brew, adjust mode (`screen-04-brew-adjust.png`)

Shown when `ui_flags.brew_adjustments`.

| Element | Position | Spec |
|---|---|---|
| Title | top 62 | `state`: "Adjust " + profile name (ellipsis at 300). |
| Temperature row | centre y 150 | − at (112, 150), + at (368, 150), secondary d 56; value `title` 34 ink "93" + `label` unit "°C" centred. `onBrewTempLower/Raise`. |
| Target row | centre y 246 | same layout; weight "36.0 g" (`onBrewTime Raise/Lower` with the weight semantics) or time "30 s". |
| Stop by | top 282 | two words, `label`: "Stop by weight" and "by time", 40 px apart. Selected word ink with an 18 px rust index 4 px below; other word roast. Tap toggles volumetric (`onVolumetricClick`; choosing "by time" is the old `onVolumetricDelete`). Hidden when no scale. |
| Save | centre (156, 372), d 56 | secondary, save glyph, caption "Save" at top 410. `onProfileSave`. Disabled (grad) when `!selected_profile.dirty`. |
| Accept | centre (240, 372), d 76 | primary, check. `onProfileAccept` (use for this shot, leave adjust mode). |
| Save as new | centre (324, 372), d 56 | secondary, save-new glyph, caption "Save as new". `onProfileSaveAsNew`. Disabled when not dirty. |

### 4.5 Confirm-warnings overlay (`screen-05-brew-confirm.png`)

Shown on Brew when `ui_flags.brew_confirm_visible`. An opaque paper object covering the content area (not the arcs).

| Element | Position | Spec |
|---|---|---|
| Title | top 104 | `title` 34 ink: "Brew anyway?" |
| Warning rows | first top 190, pitch 44, x 118 | 24 px rust glyph, 12 px gap, sentence in `label` ink: "The water tank is low", "The scale is not connected", "The temperature is not stable yet", "Cleaning is due", "The steam switch is on", "The scale battery is low". Max 4 rows; more collapse into "and 2 more". |
| Back | centre (170, 380), d 56 | secondary, back chevron, caption "Back". `onWarningBack`. |
| Brew anyway | centre (310, 380), d 76 | primary, play, caption "Brew anyway". `onWarningIgnore`. |

### 4.6 Status, brewing (`screen-06-brewing.png`)

| Element | Position | Spec |
|---|---|---|
| Phase | top 78 | `state`: `brew_process_info.phase_name` (fallback: phase type, "Pre-infusion" or "Brew"). |
| Hero pair | top 140 | `pair` 92: elapsed time "32" + "s", 2 px scale separator, current weight "36" + "g" (integer while brewing). Without a scale: time alone in `hero` 112. If the pair is wider than 340 px (weight of 100 g or more) the weight drops its unit. |
| Ruler | y 284, x 120 to 360 | track 2 px grad; lit 4 px ink to `weight / target` (or `elapsed_percentage` for time targets); ticks at 25/50/75%, 6 px below; target end 3 px rust, 20 px tall; phase boundary mark 6 px above the line at the boundary's fraction. |
| Ruler target | left 378, top 272 | `figure` 26 roast "40 g" (or "30 s"). |
| Phase progress | top 316 | `label`: "Phase 2 of 2, 9 bar" (phase index, count, phase target). Hidden when complete. |
| Stop | centre (240, 392), d 76 | primary, stop glyph. `onBrewCancel`. |
| Arcs | | both ok; pressure index at the current phase target. |

### 4.7 Status, done (`screen-07-brew-done.png`)

When `brew_process_info.is_complete`.

| Element | Position | Spec |
|---|---|---|
| Title | top 78 | `state` "Done" |
| Hero | top 126 | `hero` 112: final weight with one decimal "40.2 g" (`current_volume`); without a scale the final time. |
| Ruler | y 284 | fully lit. |
| Summary | top 300 | `label` with `figure` numbers: "In 31 s, from 18.0 g, ratio 1 : 2.2". Dose part only when known. |
| Check | centre (240, 392), d 76 | primary, check. `onBrewCancel` (back to Brew). Swipe up also works. |
| Arcs | | temperature ok; pressure value empty, no index. |

### 4.8 Status, chart mode (`screen-08-brewing-chart.png`)

When `ui_flags.chart_mode` (setting "While brewing, show: Chart").

| Element | Position | Spec |
|---|---|---|
| Elapsed | top 58 | `pair` 92 "24" + `unit` "s" |
| Phase | top 152 | `label` phase name |
| Chart | plot x 104 to 376, y 190 to 298 | `lv_chart` (existing GM-254 drawing code), no box, no grid. Baseline 2 px grad; x ticks every 10 s (2 px scale, 6 px below); y ticks at 3/6/9/12 bar, 6 px, left. Series: pressure roast 2.5 px (0 to 12 bar), flow scale 2 px (0 to 4 g/s), weight ink 2.5 px (0 to target + 10%). Temperature is not plotted (the left arc shows it). x span: max(profile time, 36 s), grows when exceeded. |
| Legend | top 318 | three live figures, `figure` 26, 24 px apart: "8.9 bar" (roast), "2.1 g/s" (roast), "21.6 g" (ink). The units name the series; no swatches. Weight hidden without a scale. |
| Stop / check | centre (240, 400), d 68 | primary; stop while brewing, check when complete. |

### 4.9 Steam (`screen-09-steam.png`)

| Element | Position | Spec |
|---|---|---|
| Title | top 72 | `title` "Steam" |
| Hero | top 144 | `hero` 112: steam target "135" + "°C". Dual boiler with steam off: `title` 34 "Steam is off" in place of the hero, ± disabled. |
| − / + | centres (84, 200) and (396, 200), d 56 | secondary. `onSteamTempLower/Raise`. |
| State line | top 272 | `state`: "Heating, now 128 °C" / "Ready" / "Steaming". |
| Steam | centre (240, 384), d 76 | primary, three-strand glyph; while active the glyph is stop. Caption "Start steam" / "Stop steam" at top 428. `onSimpleProcessToggle`. Hidden per the existing rule (`!ui_flags.active && !system.dual_boiler`), caption slot then reads "Use the steam knob". |
| Arcs | | temperature ok with index at the steam target; pressure idle. |

### 4.10 Hot water (`screen-10-water.png`)

Same layout as Steam. Title "Hot water"; hero water target "90 °C"; state line "Heating, now 84 °C" / "Ready" / "Pouring"; primary play (stop while active), caption "Pour" / "Stop". `onSteamTempLower/Raise` (as today), `onSimpleProcessToggle`.

### 4.11 Grind (`screen-11-grind.png`)

| Element | Position | Spec |
|---|---|---|
| Title | top 62 | `title` "Grind" |
| Mode | top 108 | words "By weight" / "by time" (`label`), selected ink + 18 px rust index at y 138. Tap = `onVolumetricClick`. Shown only when a scale is available. |
| Hero | top 150 | `hero` 112: `grind_weight_target` "18.0 g" or `grind_time_target` "12.0 s". |
| − / + | centres (84, 206), (396, 206) | `onGrindTimeLower/Raise`. |
| Scale line | top 278 | as on Brew: glyph, live weight `figure` ink, "Tare" link (old long press = `onVolumetricHold`). |
| Start | centre (240, 384), d 76 | primary play / stop. `onGrindToggle`. |

### 4.12 Info (`screen-12-info.png`)

| Element | Position | Spec |
|---|---|---|
| Title | top 58 | `state`: "Scan to open AnitaMate" (Wi-Fi) or "Scan to join the AnitaMate Wi-Fi" (AP mode). |
| QR code | x 176 to 304, y 104 to 232 (128 px) | `lv_qrcode`, dark ink, light paper. Content as today (`updateAccessQrCode`). Hidden with no Wi-Fi and no AP; the title then reads "Not connected". |
| Host | top 270 | `figure` 26 ink "anitamate.local" (or IP) |
| Network | top 306 | `label`: SSID + ", " + IP |
| Versions | top 334 | `label`: "Version 1.6.2, controller 1.6.2" |
| Back | centre (240, 412), d 56 | secondary, back chevron. `onMenuClick`. |
| Status slot | y 24 to 48 | Wi-Fi, Bluetooth, update glyphs as today (here they are always shown, it is the info screen). |

### 4.13 Profile picker (`screen-13-profiles.png`)

One profile at a time, with its neighbours visible. Built from fixed labels (no `lv_roller`): five label objects re-texted on each step.

| Element | Position | Spec |
|---|---|---|
| Previous name | top 68 | `figure` 26 roast. Row hit x 90 to 390, y 56 to 112. Tap = `onPreviousProfile`. Empty when `!has_prev_profile`. |
| Selected name | top 122 | `title` 34 ink, ellipsis at 300 px. Reading window: two 22 px rust ticks, 4 px, at x 70 to 92 and 388 to 410, y 142. |
| Description | top 166 | `label` roast, one line, ellipsis at 320 px (profile description; hidden if empty). |
| Curve | x 150 to 330, y 206 to 262 | baseline 2 px grad; pressure curve 2.5 px caramel (phase targets over time, 0 to 10 bar scale). Pro profiles use their chart points (max 16). If `preview_profile.has_image`, tap the curve to swap it for the SD-card image, round, 112 px, centred at y 240 (`onProfileDetailToggle`); tap again to return. |
| Figures | top 278 | `figure` 26 roast with `label` units, 24 px apart: "93 °C", "36 g" (or "30 s"), "30 s". No separators. |
| Next name | top 326 | `figure` 26 roast. Tap = `onNextProfile`. |
| Select | centre (240, 412), d 64 | primary, check. `onProfileLoad`. |
| Gestures | | swipe left = next, swipe right = previous, swipe up = Menu (cancel). |
| Arcs | | temperature ok, index at the previewed profile's temperature; pressure idle. |

### 4.14 Welcome (`screen-14-welcome.png`)

| Element | Position | Spec |
|---|---|---|
| Logo | centre (240, 68), 52 px | |
| Title | top 104 | `title` "Welcome to AnitaMate" |
| Line | top 148 | `label` "Scan to set up Wi-Fi and your machine" |
| QR | x 184 to 296, y 186 to 298 | setup QR (`qrcodeWelcome`). |
| Continue | centre (240, 362), d 64 | primary, chevron right, caption "Continue" at top 432. `onWelcomeContinue`. Hidden when `system.error`; then `system.error_label` appears at top 330 in `state`. |
| Arcs | | both idle. |

### 4.15 Errors and system states

**Fault (`screen-15-error.png`)**: `SYSTEM_ERROR` such as temperature runaway or a lost probe.

| Element | Position | Spec |
|---|---|---|
| Mark | centre (240, 84) | rust ring r 15, 2 px, with "!" |
| Headline | top 118 | `title` 34 ink, two lines, always with a verb: "The temperature sensor stopped responding", "The boiler got too hot", "The pressure sensor stopped responding". |
| Body | top 214, x 92 to 388 | `label` roast, 3 lines max: what the machine did and what to do. "The heater is off, so nothing can overheat. Check the probe cable, then restart." |
| Code | top 300 | `label` roast "Error T1" |
| Restart | centre (240, 384), d 76 | primary, restart glyph, caption "Restart". Calls the existing restart action. |
| Arcs | | the failed quantity's arc is in the error state (rust dashes); the other arc is idle. |

**System states** (`screen-16-updating.png`): the Standby layout with the state line replaced. Triggered by the same events as today (`controller:error`, `protocol:mismatch`, `ota:update:start/end`, `autotune:start/result`, `isErrorState()`).

| State | State line (`state`) | Second line (`label`, top 330) | Ruler (y 298, x 140 to 340) | Arcs |
|---|---|---|---|---|
| Waiting for controller | "Waiting for the controller" | "Check the cable to the machine" | none | idle |
| Version mismatch | "The display and controller versions differ" | "Update both from the web app" | none | idle |
| Updating | "Updating the display, 64%" | "Keep the machine on" | lit to the progress | idle |
| Autotuning | "Tuning the heater" | "This takes about 10 minutes" | lit to progress when known | temperature ok |

## 5. Web spec

### 5.1 Language

The same instrument, given room. The page is paper; there are no cards, borders around content, shadows or gradients. Hierarchy comes from type size, Fraunces vs Nunito, and space. The side arcs frame the live numbers on the dashboard and carry their exact values at their top ends. Lists are typographic rows with a sparkline on a baseline and a rust index on the selected row. Charts are recorder traces: a time ruler at the bottom, ticked pressure axis on the left (bar, roast), ticked weight axis on the right (g, ink), phase names on the baseline, temperature as a thin caramel trace, no frame, no grid, and a legend written as a sentence whose coloured words toggle series ("Pressure in bar, left. Weight in grams, right. Temperature, 80 to 100 °C." plus "Flow" when shown; flow is a 2 px scale-colour trace, hidden by default).

Controls on the web:
- Icon actions are outline circles exactly as on the panel (primary rust ring, secondary scale ring).
- Text actions are outline pills: 44 px tall, 1.5 px ink border, radius 22, Nunito 600 16 ink. One per view at most (Save). Everything else is a text link: Nunito 600 15 roast, underline 1.5 px at 35% roast, offset 4. Destructive links are rust.
- Choices (modes, Simple/Pro, Progress/Chart) are words: selected ink with a 16 to 18 px rust index 8 px below, others roast. No segmented boxes.
- Inputs: well fill, radius 12, height 44, no border; focus ring 2 px caramel outside. Selects use the same field with a chevron. Switch 46 x 28: off grad, on ink, thumb porcelain.
- Steppers: two 36 px secondary circles around a Fraunces 28 figure.

### 5.2 App shell and navigation

- Desktop (min-width 900): header at y 34, 64 px gutters: logo 34 + wordmark (Fraunces 25) left; nav centred: Machine, Profiles, Shots, Settings (Nunito 600 16; active ink with a rust index 18 x 3 px 7 px below); right: scale status (glyph + "Precisa, 31.2 g", or "No scale" as a link to Settings > Scales) and water level ("Tank 70%", only with a level sensor). A sage 7 px dot before the scale name means connected; nothing is shown while the WebSocket is healthy, and "Reconnecting" in roast replaces the status when it is not.
- Phone: header 20 px from the top: logo 28 + wordmark 22 left, live scale weight right. Bottom nav: the same four words, 76 px band of paper (opaque, no shadow, no divider), safe-area padding. Content scrolls under the header normally.
- Shots holds three sub-views as words under the title: History, Analyzer, Statistics.
- Routes stay as they are (`/`, `/profiles`, `/profiles/:id`, `/history`, `/analyzer`, `/statistics`, `/settings/:tab?`, `/setup`, `/dashboard-settings`). Analyzer and Statistics keep their routes and appear in the Shots sub-nav.
- Mobile-native rules: `100dvh`, `env(safe-area-inset-*)`, inputs >= 16 px, `-webkit-tap-highlight-color: transparent`, `user-select: none` on controls, hover styles behind `(hover: hover) and (pointer: fine)`.

### 5.3 Dashboard (`web-dashboard-desktop.png`, `web-dashboard-phone.png`)

**Desktop (1440 x 900).**
- Instrument: arcs centred at (430, 520), R 300, strokes scaled 1.25 (value 5, track 2.5, index 5). Arc-end values: temperature right-aligned ending 20 px left of the top end of the left arc ("92.6 °C", Fraunces 34); pressure 22 px right of the top end of the right arc ("8.7 bar").
- Inside, top to bottom: mode words Brew, Steam, Water, Flush (y 316); profile name Fraunces 30 (y 378; with a chevron opening the favourites list as a popover when idle); phase line Nunito 600 16 (y 428, while brewing) or the targets sentence "36 g in 30 s at 93 °C" (idle); hero (y 468): live pair 92 while brewing, target figure when idle; ruler (y 608, x 280 to 580) with target figure; control row (y 704): Start (primary d 80), Flush and Adjust (secondary d 56 at +/- 110) when idle, Stop alone while brewing; caption under the primary ("Stop") Nunito 600 16.
- Right column (x 852, width 500): "This shot" (h2) with "Classic 9 bar, from 18.0 g" while brewing, or "Last shot" with the finished pair; recorder chart 470 x 240 with dual axes and the live end point (porcelain dot, 2 px ink ring) and a vertical "now" hairline; the legend sentence; "Earlier" (h3) with three rows: date (caption), figures "29 s  35.8 g" (Fraunces 26, no separator), profile name. Rows link to the shot in History.
- Favourites: when idle, the profile name opens a popover list of favourites (Fraunces 21 names, rust index on current), from its trigger, 180 ms ease-out.
- Adjust on the web: clicking a figure in the targets sentence makes it an inline stepper; Save / Save as new appear as a pill and link under the controls when dirty (same actions as the panel).
- Brew confirm: centred modal on paper, the panel's copy ("Brew anyway?", warning sentences, "Back" link, "Brew anyway" pill).
- MetricsGrid, MachineLevels, WaterLevel cards are dissolved: their values live in the arc-end values, the header status and the chart legend. `/dashboard-settings` keeps its options (which series are shown, chart or progress, favourites) as a plain form in the settings style.

**Phone (390 x 844, ready state).**
- Mode words at y 80 (Brew, Steam, Water, Flush), rust index under the current one.
- Instrument centred (195, 300), R 166, strokes 1.0. Arc-end values Fraunces 22 above the top ends.
- Inside: profile name Fraunces 23 + chevron (y 186; opens a bottom sheet with favourites and "All profiles"); hero target Fraunces 76 (y 232); targets line (y 318) "30 s at 93 °C"; control row y 384 to 388: Flush (secondary d 44, x 115), Start (primary d 64), Adjust (secondary d 44, x 275). All hit areas at least 48 css px (padding).
- State line under the instrument (y 448): "Ready, steady for 6 minutes" / "Heating, 78 of 93 °C" (Nunito 600 15 roast).
- "Last shot" (h3) + date, figures Fraunces 36 without separator, chart 282 x 96 with both y axes (bar left at 6/12, g right at 20/40) and a 0/10/20/30 s ruler.
- While brewing the hero becomes the live pair at 56 and the section becomes "This shot" with the live chart.

### 5.4 Profiles (`web-profiles-desktop.png`, `web-profiles-phone.png`)

**List** (phone full width, desktop left column x 82, width 400):
- Title "Profiles" (h1) + "New profile" link right.
- Groups by caption: Favourites, All profiles, Care (utility profiles). Rows: name Fraunces 22 ink (ellipsis), figures under it "93 °C  36 g  30 s" (Fraunces 19 roast, haze units, no separators), sparkline 86 x 34 right (1.8 px roast on a 1.5 px grad baseline). Selected / current profile: 4 x 22 px rust index 18 px left of the row.
- Row actions: tap = open editor (desktop: right pane; phone: `/profiles/:id`). Long press (phone) or a trailing "..." link on hover (desktop) reveals Favourite / Unfavourite, Duplicate, Export, Delete as text links. Drag reorder by pressing and holding the sparkline for 300 ms (sortablejs, handle = sparkline). Import / Visualizer upload / TCL convert live as links at the bottom of the list.

**Editor** (desktop right pane x 600, width 770; phone full page):
- Name h1 44 (inline editable; underline on focus); links Duplicate, Export, Delete (rust) top right.
- Description, Nunito 500 16 roast, inline editable.
- Recipe sentence (Nunito 500 19 roast with Fraunces 30 ink figures, each with a 1.5 px dashed scale underline meaning "editable"): "Brew at 93 °C, 18.0 g in, 36.0 g out, in about 30 s." Clicking a figure turns it into a stepper in place.
- Type choice Simple / Pro (words) when relevant ("Convert to Pro" link for simple profiles).
- Curve: pressure (or flow) over time, 690 x 200, time ruler in 1 s ticks, pressure axis 0 to 12; phase boundaries as dotted grad verticals; the selected phase segment and its points in rust 3.5 px; points are draggable (target value vertically, ramp length horizontally); "stops at 36 g" note at the stop point.
- Phase index under the curve: phase names as words (selected ink + rust index), "Add phase" link.
- Phase fields in two columns of rows (label + help left, control right): Pump (Pressure / Flow), Target (stepper), Ramp (stepper + ease choice in the help line), Stop when (figures), Limits (Maximum pressure / flow), Valve, Temperature override. Simple profiles show only Temperature, Pre-infusion, Target and Stop.
- Footer: Save pill + "Save as new" link + "Unsaved changes" caption, shown when dirty. Image upload is a link row under the description ("Add a picture"); the picture shows as a 96 px round image left of the name.

### 5.5 Shot history (`web-history-phone.png`)

- Title "Shots" (h1) and the sub-nav History / Analyzer / Statistics.
- Grouped by day (caption: "Today", "Yesterday", weekday, date). Row: "07:48, Classic 9 bar" caption, figures "28 s  36.4 g" Fraunces 28 (no separator), ink sparkline of the pressure trace right.
- Tap expands in place (height animates via `grid-template-rows: 0fr to 1fr`, 220 ms ease-out): recorder chart with both axes, summary sentence "From 18.0 g, ratio 1 : 2.0, peak 9.1 bar.", notes field (well, radius 12, 16 px, autosaves), links "Open in analyzer", "Export", "Delete" (rust, confirm modal). Only one row open at a time.
- Desktop: same list in a 640 px column, expanded row shows the chart at 600 x 220.
- Header links: "Rebuild history" and "Delete all" (rust) in Settings > System, not here.

### 5.6 Settings (`web-settings-desktop.png`)

- Desktop: left index as on the panel menu: a 2 px grad line at x 96, each tab a 10 px scale tick + Fraunces 21 roast word; the current tab Fraunces 26 ink with a 22 px rust index. Phone: the tab words become a horizontal scrolling word row under the title.
- Content column x 420, width 640. h1 = tab name; sections h3; rows: label (Nunito 600 16 ink) + optional help (Nunito 500 14 roast) left, control right, 14 px vertical padding, no dividers.
- Save: an opaque paper footer band at the bottom of the viewport with the "Save changes" pill and the restart note, shown only when the form is dirty. "Save & restart" replaces it when a restart is required.
- Tabs and their sections (all existing fields keep their names and validation from `settingsForm.js`):
  - **General**: Display (brightness main/standby, standby after, standby brightness timeout, enable standby display, while brewing show Progress / Chart, theme kept for the panel only if a dark variant ships); Machine on start (start in, startup profile, flush duration); Network and time (Wi-Fi SSID/password, AP password, hostname, 24-hour clock, time zone); Web (language, dashboard layout link to `/dashboard-settings`); Warnings (which warnings are shown and which ask for confirmation).
  - **Machine**: Machine configuration (machine profile apply), Heating and pump (PID values, steam PID, thermal feedforward, pump flow coefficients, max pump power, steam pump assist and cutoff, heater coordination), Sensors (pressure rating and offset, temperature offset), Hardware scale (load cell factors, sample rate, tare, calibrate), Physical buttons (momentary, brew/steam/water behaviour), Alba / dual boiler, External LED colours (idle, brew, finished, error as colour fields), Cleaning and maintenance (intervals).
  - **Calibration**: PID autotune (test duration, start; progress shows as the ruler; result sentence), Pump flow calibration (existing flow).
  - **Scales** (was Bluetooth): preferred scale source; "Scan" pill; found scales as rows (name Fraunces 21, model caption, capability caption, "Connect" link); known scale row with battery figure, "Forget" rust link; error banners become a roast sentence with a rust "!" glyph, no box.
  - **Plugins**: one section per plugin (Auto wakeup schedules, HomeKit with its QR image, Boiler refill, Smart Grind / Tasmota, Mahlkönig, Smart Dose, Home Assistant over MQTT); each section title row has its enable switch on the right; fields appear under it when enabled.
  - **System**: Version and updates (channel, update display / controller / headless / both, release notes list as typographic rows), Storage and memory (figures in Fraunces 26 with units: free heap, LittleFS, SD), Maintenance and support (download support data, rebuild shot history, export / import settings, run setup wizard, core dump).

### 5.7 Setup wizard

Single 520 px column centred, no header nav. Top: a ruler of four ticks (Wi-Fi, Machine, Plugins, Test) with words under the ticks, the current one ink with the rust index, done ones lit (4 px ink line up to the current tick). Each step: h1 question ("Which Wi-Fi should AnitaMate join?"), the fields as settings rows, primary pill "Continue" at the bottom left and "Back" link. Wi-Fi scan results are typographic rows with signal as 3 small bars in roast. The Test step shows the panel's arcs at R 140 live (temperature and pressure) plus a sentence per check, with a rust "!" for failures.

### 5.8 Shot Analyzer and Statistics: re-skin through tokens only

No JSX rewrite. Steps:
1. `src/ui/tokens.css` defines the CSS variables of section 2 (`--am-paper`, `--am-ink`, `--am-roast`, `--am-haze`, `--am-grad`, `--am-scale`, `--am-caramel`, `--am-rust`, `--am-well`, `--am-porcelain`, fonts, easing).
2. A single daisyUI theme "anitamate" mapped onto them: `--color-base-100: paper`, `--color-base-200: well`, `--color-base-300: grad`, `--color-base-content: ink`, `--color-primary: ink` (`primary-content: porcelain`), `--color-secondary: roast`, `--color-accent: rust`, `--color-neutral: roast`, `--color-info: roast`, `--color-success: sage`, `--color-warning: caramel`, `--color-error: rust`, `--radius-box: 0`, `--radius-field: 12px`, `--radius-selector: 14px`, `--border: 0`, `--depth: 0`, `--noise: 0`. The other four daisyUI themes are removed.
3. Global overrides in `style.css`: `.card, .card-body { background: transparent; box-shadow: none; border: 0 }`, `.btn { border-radius: 9999px; box-shadow: none }`, `.btn-primary { background: transparent; border: 1.5px solid var(--am-ink); color: var(--am-ink) }`, `.tab-active` gets the rust index (`::after`), `.badge` becomes caption text, `.table` rows lose zebra and borders, headings use Fraunces, body Nunito.
4. Chart.js defaults (one `applyChartTheme()` called at startup): font Nunito 600 12, colour roast; grid display false; axis border grad 1.5; ticks colour roast; series colours from the series map (pressure roast, weight ink, flow scale, temperature caramel, previous-shot ghost grad dashed); `animation: false` for live charts; tooltip background porcelain, ink text, no border, radius 8.
5. Numbers in tables get `font-variant-numeric: tabular-nums` (Nunito has tabular figures).

### 5.9 Web fonts

Self-hosted woff2 in `web/src/assets/fonts/`, `font-display: swap`, Latin subset U+0020-007E, U+00A0-00FF, U+0131, U+0152-0153, U+2018-201A, U+201C-201E, U+2022, U+2026, U+2039-203A, U+20AC, U+2212:
- Fraunces Soft Regular (static instance, from `FrauncesSoft-Regular.ttf`): about 35 to 45 KB.
- Nunito Medium 500: about 20 KB. Nunito SemiBold 600: about 20 KB.
- Total about 80 KB, loaded with `<link rel="preload">` for Fraunces and Nunito 600. ja and zh fall back to system fonts (`"Hiragino Sans", "PingFang SC", "Noto Sans CJK"`), numerals stay Fraunces.
- Generate with `pyftsubset <ttf> --unicodes=... --flavor=woff2 --layout-features='kern,liga,tnum'`.

## 6. LVGL fonts to compile

Seven fonts, 4 bpp, `lv_font_conv --bpp 4 --format lvgl --no-compress`. They replace all Montserrat sizes (about 160 KB freed).

| Name | Source | Size | Range | Est. flash |
|---|---|---|---|---|
| `am_fraunces_112` | FrauncesSoft-Regular | 112 | `0-9 . : -` (0x30-0x39, 0x2E, 0x3A, 0x2D) | 35 KB |
| `am_fraunces_92` | FrauncesSoft-Regular | 92 | same | 25 KB |
| `am_fraunces_34` | FrauncesSoft-Regular | 34 | 0x20-0x7E, 0xA0-0xFF, 0x2019, 0x2026 | 40 KB |
| `am_fraunces_26` | FrauncesSoft-Regular | 26 | same | 26 KB |
| `am_nunito_22` | Nunito-SemiBold | 22 | 0x20-0x7E, 0xA0-0xFF, 0x2019, 0x2026 | 22 KB |
| `am_nunito_18` | Nunito-SemiBold | 18 | same | 16 KB |
| `am_nunito_32u` | Nunito-SemiBold | 32 | `s g b a r C ° % /` (units only) | 5 KB |

About 170 KB in total. After conversion, post-process the two digit fonts (and the digits of `am_fraunces_34` / `_26`) so 0 to 9 share one advance width (0.56 em: 63 px at 112, 52 at 92, 19 at 34, 15 at 26) with each glyph centred in its cell (adjust `ofs_x`); "." and ":" get 0.26 em. Do not use one label per digit. `LV_FONT_DEFAULT` becomes `am_nunito_18`.

## 7. Implementation notes for the panel

- Folder `src/display/ui/anita/` as planned in research/screen.md: `theme.{h,cpp}` (tokens as `lv_color_hex`, styles: screen, title, figure, state, label, unit, ring_primary, ring_secondary, pressed), `widgets/SideScale`, `widgets/Ruler` (one draw callback), `widgets/Control` (circle `lv_obj` with border, glyph drawn in a DRAW_MAIN callback from line segments, `ext_click_area`), `widgets/Pair` (two hero labels + separator line + unit labels), `widgets/ProfileCurve` (`lv_line` with up to 16 points), screens per section 4.
- No translucent layers. No `transform_zoom`. No `lv_scr_load_anim` fades. Screen background = paper, so the disc is one layer.
- Hero labels have a fixed width (digit cells), so text changes never relayout siblings.
- Update cadence: active 10 Hz, idle 0.4 Hz (as today). Skip redraws when a label's text is unchanged.
- Measure with `LV_USE_PERF_MONITOR` on the T-RGB; target is no frame over 40 ms during a shot.

## 8. Critique pass (AI-slop checklist and judges), first render vs. final

| Before | After | Why |
|---|---|---|
| Adjust screen: "Save as new" caption clipped by the circle at x 380 | Secondary controls moved to x 156 / 324 and up to y 372; captions at y 410 | Clipping at the round edge |
| Swipe-up "handle" line at the bottom of several screens | Removed; first-run caption "Swipe up for the menu" instead | It was an accessory, and it collided with captions on Steam and Water |
| Brew-done hero "31 s \| 40.2 g" at 92 px ran within 20 px of the right graduations | Done shows the yield alone at 112 ("40.2 g"), time in the summary sentence | Calmer; the result is the yield; no near-collision |
| Brew-done pressure arc left a 0.4 bar sliver at the bottom right | Pressure value empty after the shot | A stray mark that read as a glitch (the taste judge's complaint about A) |
| Flush glyph read as a comb | Group head with two rows of falling drops | Recognisable at 56 px |
| Menu current item at Fraunces 40, adjust values at 44 | All `title` 34; current item marked by ink + rust index | Font budget: 2 Fraunces text sizes |
| Error body Nunito 500 19, error code in haze | Nunito 600 18 roast | Font budget; haze only for units |
| Chart-mode legend coloured by series including temperature | Pressure, flow, weight; the units name the series; temperature stays on the arc | Keeps the flow readout (feature parity) and avoids a colour-coded legend |
| Web: units at 0.36 em rendered at 8 to 9 px in lists | Units `max(0.36em, 12px)` | Legibility |
| Web: pipes in history rows, last-shot pair and profile figures | Spacing only; "\|" only in the live hero pair | Taste judge: pipe overuse |
| Web desktop: instrument high, bottom 180 px empty | Instrument centre moved to y 520, R 300 | Balance |
| Web desktop header said "Precisa, 0.0 g" during a 31.2 g shot | Header shows the live weight | Consistency |
| Profile editor: selected phase marked by a rust bar floating above the plot | The selected phase's curve segment and points are rust | The mark sits on the thing it marks |
| Phone dashboard: Flush / Adjust touched the arc's bottom graduation | Moved inward to x +/- 80 and up to y 384 | Overlap |
| Phone profiles: last row clipped under the nav | List trimmed for the mockup; in the product the list scrolls above the opaque nav | Clipped text looked broken |
| Settings: Save footer overlapped the last rows | Opaque paper footer band, shown only when dirty | Overlap |

Checklist result for the final set: no cards, no gradients, no shadows; no all-caps, eyebrows, middle-dot strings, arrows on buttons or numbered markers; one family pair with a clear split; the hero is the most obvious element on every screen; digits in fixed cells; every action caption at 18 px roast; every control hit area at least 88 px on the panel and 44 css px on the web; side arcs carry no text on the panel.

Open points for the owner:
- Haze units (3.5:1) on the real panel at an angle: if they fade, switch units to roast.
- The ruler on Brewing is deliberately quiet. If it reads too weak at arm's length, raise the lit line to 6 px before adding ticks.
- Picker neighbours are tap targets 56 px tall; verify with wet fingers.
- Panel strings are English only, as today. Translating them needs the Latin-1 fonts above (already covered) and a string table.
