# AnitaMate screen v2: "Copper" (revision 2)

Status: proposal for the owner. Replaces the look of `docs/design/final/spec.md` (v1 "Manometer") on the round panel.
Prototype: `docs/design/v2/prototype/index.html`, one self-contained page with a live simulator, 50 states, a flow map, a Romanian summary of the owner's requests and the web-page note. Published as an artifact (private to the owner until shared): https://claude.ai/artifact/RWZX2hruGCocRFT6nzk2de. Where this text and the prototype disagree, this text wins. Every number below was read back from the prototype code.

The web UI (anitamate.local) is a separate pass. The owner's complaint that the settings page "is not centred and must work on mobile" is answered there; section 10 lists the layout rules and the prototype page shows the renders from that pass (`docs/design/impl/web-v2/settings-general-*.png`).

## 0. Owner requests and how they are answered

| Owner (Romanian, from his message) | v2 rev 2 |
|---|---|
| "nu îmi place că nu e totul centrat pe mijloc, pagina asta trebuie să fie ok și pe mobile" | The design page is one centred column at every width and stacks cleanly at 400 px. The web settings page gets a centred content block and a one-column phone layout (section 10). |
| "mai aproape de Meraki, cu acel background color cum au ei și cu scris deschis" | Copper disc, slightly darker rim, cream type and line work, one honey accent. Secondary colours lightened so they pass 4.5:1 at the centre of the disc. |
| "nu îmi place cum arată pagina de start, prea mică" | Standby: 120 px clock, state in words at 28 and 24 px, one 132 px filled circle "Heat up". Status icons are 30 px and mirrored around the centre. |
| "mai modern, dar în același stil artistic, simplu, clean" | Fraunces Soft numerals, Nunito words. 24 px for anything read at a glance, 20 px only on read-up-close screens. No boxes. |
| "ușor de înțeles pentru user cum și ce trebuie să apese" | Three control styles only (filled = main, outline = secondary, chevrons = browse). Every control is a word. At least 16 px between hit areas. Back is always top centre, in words. |
| "când se face cafea, animație cum e la aplicația Crema" | The Crema cup from above, now 248 px (saucer), fills by grams, with the stopwatch printed on the saucer. Runs at the device cadence (10 fps). |
| "să poți să schimbi profilele din ecran" | ‹ › and sideways swipe on Brew; the active profile is a pill on Home that opens the picker. Long names step down, never collide. |
| "icon mic de Bluetooth dacă cântarul e conectat sau nu" | On every screen with a status row (top right), and next to the phase name while brewing. Tappable: it starts a search. Lost mid-shot is handled. |
| "din astea mici de UI ce contează" | Ready message, queued start, tare flash on the number, undo after Save and after Sleep, steam turned off on leave with "Cooling to 93 °C", Restart gated after overheating, warnings open with one tap. |
| "un artifact cu tot UI-ul și toate flow-urile" | The prototype page, published as an artifact. |
| Kept from v1 | Thin left (temperature) and right (pressure) arcs, no labels. Big calm numerals with small units. |

Not copied from Meraki: the petal flower, logo and dot-dash mark, their icon set, the halftone texture, the triangle of three rings. The update pill is close to Meraki-3 on purpose (he asked for closer).

Not brought back from the Crema rejected list: no falling drops or splashes, no lines over the coffee, crema turns one way only, the first pool is round and centred, smooth bowl, no timer on the coffee, no SaaS boxes.

### 0.1 Review findings rejected, with the reason
- A second "Adjust" on Done: the bottom of the circle holds one 176 px pill at most; Adjust is one tap away on Brew.
- Window band and late zone in full colour: the elapsed arc that runs over them would no longer stand out. Instead the band is thin (5 px) and strong (85% / 80%, 3.0 and 3.2:1 on the saucer), the elapsed arc is thick (9 px) and full colour, and the hand grows inside the window.
- Stop at y 448, a 116 px Start at (240, 392) with a scale pill at y 318: those positions leave the 214 px safe radius or overlap each other. The positions below were checked for both.
- Chevrons next to the yield number: Flush and Adjust live there now.

## 1. Tokens

### 1.1 Palette

Contrast is given at the centre of the disc (`copper`, the lightest ground, where most text sits), at 60% radius (`ground`) and on `deep` (sheets).

| Token | Hex | RGB565 | copper / ground / deep | Role |
|---|---|---|---|---|
| copper | `#8C4A2C` | `0x8A45` | | Centre of the ground gradient |
| ground | `#84432A` | `0x8205` | | 60% radius; flat fallback colour |
| rim | `#6A3018` | `0x6983` | | Edge of the ground |
| deep | `#5A2813` | `0x5942` | | Sheets (opaque), text on cream fills, QR modules |
| cream | `#F6E8D8` | `0xF75B` | 5.6 / 6.2 / 10.0 | Primary text, numerals, rings, icons, arcs, filled controls |
| latte | `#F0DCC8` | `0xF6F9` | 5.0 / 5.6 / 9.0 | Secondary text: units, explanations |
| honey | `#F8D38A` | `0xFE91` | 4.7 / 5.2 / 8.4 | The one accent: targets, progress, messages, warnings, searching scale |
| sage | `#CDE3B2` | `0xCF16` | 4.9 / 5.4 / 8.7 | Shot time inside the window, "in the window" dot, chart window bar |
| coral | `#FFC3B0` | `0xFE16` | 4.4 / 4.9 / 7.8 | Shot time after the window, "slow" dot. Only at 24 px or larger |
| porcelain set | saucer `#fffdf9 #f6efe5 #e6dacb`, rim `#fffefb #f2eadf #dccebc`, bowl `#fdfaf5 #f3ece2 #e2d6c7 #c9b9a5` | | | Pre-rendered cup only |
| good | `#6C7C5F` | `0x6BEB` | on saucer 3.9 (85%: 3.0) | Window band, elapsed arc and hand inside the window |
| bad | `#A3584A` | `0xA2C9` | on saucer 4.5 (80%: 3.2) | Late zone, elapsed arc and hand after the window |
| ink | `#2B211C` | `0x2903` | on saucer 13.8 | Elapsed arc before the window (85%), timed-stop tick |
| roast | `#5B4A40` | `0x5A48` | on saucer 7.4 (70%: 3.5) | 5 s ticks, dotted target ring |
| coffee | `#6E3B1C` | `0x69C3` | | Pool base under the crema texture |

Rules
1. Cream draws, latte explains, honey marks. Honey never decorates.
2. Green and red appear only in the shot (saucer, time figure, verdict dot, chart window), never on buttons. Every colour signal has a second cue: the hand grows inside the window, the verdict is in words.
3. Three control styles: a filled cream circle or pill is the screen's main action (at most one per screen); a 2 px (pills) or 2.5 px (rings) cream outline is a secondary action; ‹ › chevrons browse. No underlined words, no tappable dots.

### 1.2 Ground
Pre-dithered 480 x 480 RGB565 image `img_ground` (460,800 bytes): radial gradient centred at (240, 221), radius 278, `copper` at 0, `ground` at 0.6, `rim` at 1.0, blue-noise dither of plus or minus 1 LSB, 7% grain. Option for flash: generate it once at boot into PSRAM with the same formula and dither (about 50 ms). Fallback: flat `ground`.

### 1.3 Typography
Fraunces Soft Regular for numerals and profile names, Nunito SemiBold 600 for every word. Live numbers in fixed cells: digit 0.56 em, "." and ":" 0.27 em. Units are a separate latte Nunito label, baseline aligned.

Minimums: 24 px for anything read at a glance or pressed; 20 px only on Info, Profiles specs, chart labels and the update screen.

| Token | Font | Size | Used for |
|---|---|---|---|
| `hero` | Fraunces, `0-9 : . -` space | 120 | Clock, brew target, setpoints, countdown, grind value (can go negative) |
| `pair` | Fraunces, `0-9 .` space | 64 | Live "28 s \| 31.2 g" on Brewing and Done |
| `title` | Fraunces, Latin + Romanian | 40 | Profile names, "AnitaMate", percent |
| `title_s` | Fraunces, Latin + Romanian | 32 | Profile names that do not fit at 40 |
| `unit` | Nunito, `g s ° C ~` | 32 | Units of `hero`; "~" before estimated grams |
| `head` | Nunito, Latin + Romanian | 28 | Screen titles, state words, words inside main circles |
| `label` | Nunito, Latin + Romanian, `° −` | 24 | Every pressable word, message line, state lines, units of `pair` |
| `small` | Nunito, Latin + Romanian, `°` | 20 | Info lines, Profiles specs, chart legend and labels |

Long profile names: 40 px if the name fits the slot, else 32 px, else 32 px cut with "…". Slot width: 272 px on Brew (between the chevrons), 320 px on Profiles. In LVGL: measure with `lv_txt_get_size`, switch font, then `LV_LABEL_LONG_DOT` with a fixed width.

### 1.4 Strokes, sizes, spacing

| Thing | Value |
|---|---|
| Side arc track | 2 px, cream 22% |
| Side arc value | 4 px, round caps; cream, honey while the boiler is moving to a new target or above 150 °C |
| Setpoint index | 3.5 px honey radial tick, r 218 to 238 |
| Control ring | 2.5 px cream; pressed: cream 16% fill |
| Outline pill | 2 px cream; pressed: cream 16% fill |
| Filled control | cream; pressed: deep 12% over it |
| Progress rings | 3 px honey on a 3 px cream 14% track, round caps, start at 12 o'clock, clockwise |
| Icons | own 24-grid line set, 2.2 to 2.8 px strokes at 22 to 64 px, round caps; drawn as vectors (v1 `Glyphs`) |
| Hit areas | at least 48 px in both directions, at least 16 px between neighbouring hit areas |
| Safe radius | content inside r 214; side arcs own the ring 222 to 240 between 130° and 230° (left) and -50° to 50° (right) |

Angles: 0° is 3 o'clock, positive is clockwise, as in LVGL.

## 2. Persistent parts

### 2.1 Side arcs
- Radius 228, centre (240, 240). Left (temperature) 130° (empty, bottom) to 230° (full, top), 20 to 160 °C. Right (pressure) 50° to -50°, 0 to 12 bar. Value rises from the bottom. No labels, no graduations.
- Honey index on the left at the active target (brew, steam, water). On the right on Brew, Adjust, Profiles, Brewing, Done and Flush at the profile's highest pressure (during a shot: the current phase target).
- Warming and cooling are shown here: while the boiler moves to its target the left value arc is honey and travels to the index. This is the signature of the screen; there is no ring around a button for it. When it arrives the message line says "Ready, 93 °C" for 3 s.
- Standby: layer at 55% opacity, no indices. Hidden on Update, Welcome and under sheets. Sensor fault: left arc as honey dashes (4 on, 10 off).
- Implementation: keep v1 `SideScale` (custom DRAW_MAIN, `lv_draw_arc`, sector invalidation, 80 ms value smoothing), recoloured, with graduations turned off. Multiply its draw opacity by `lv_obj_get_style_opa_recursive()` so the Standby 55% applies.

### 2.2 Status row
- Wi-Fi 30 px at (156, 54); scale 30 px at (324, 54). Mirrored around x 240. Stroke 2.2 px.
- Wi-Fi: cream connected, honey setup mode, latte 50% plus slash when off.
- Scale: cream connected; honey, stepped pulse while searching; latte 50% plus slash when not connected or not found. No battery glyph: a battery under 20% becomes the warning "Scale battery 12%"; the level is on Info.
- The scale glyph is a button (hit r 30): not connected or not found starts a search ("Looking for your scale", then "Scale connected" or, after 30 s, "Not found. Retry"); connected shows "Scale connected, battery 72%" for 3 s.
- Centre: the clock on Home (24 px, baseline 63); a back pill elsewhere: "‹ Home" or "‹ Brew", centre (240, 46), height 44, width text + 48, 2 px cream outline, chevron 18 px at left + 21. Hit area: pill plus 12 px each side, y 8 to 80.

### 2.3 Message line (baseline 92, `label` 24 honey, centred)
Priority: a transient message; then warnings; then a persistent note.
- Transient, 3 s: "Ready, 93 °C", "Scale connected", "Scale off", "Turbo shot selected", "Changes dropped", "Steam off, cooling to 93 °C", "Ground 18.0 g", "Heater tuned, values saved", "Profile restored". With an action, ending in a honey chevron: "Saved. Undo" (5 s), "Heater off. Tap to undo" (10 s).
- Warnings: honey alert 22 px, then "Water tank low", "Scale battery 12%", or "2 warnings", then a chevron. Tapping opens the warnings sheet (3.4).
- Persistent note on Brew: "Changed for this shot" while an Adjust override is active.

## 3. Screens (480 x 480; y values are text baselines unless "centre")

### 3.1 Standby
| Element | Geometry | Notes |
|---|---|---|
| Status, message | 2.2, 2.3 | |
| Clock | `hero` 120, baseline 214 | |
| State | `head` 28, baseline 262 | "Heater off" |
| Detail | `label` 24 latte, baseline 296 | "Boiler 41 °C" |
| Heat up | filled circle centre (240, 378), d 132; power icon 30 at y 356; "Heat up" `head` 28 at 400 | heater on, then Brew (open decision 1) |
| Arcs | 55% | the left arc shows the boiler cooling |

A tap anywhere else, or any swipe, only wakes the backlight (dims after the "Dim after" setting, 60 s by default). Only Heat up turns the heater on, so wiping the glass cannot heat the boiler.

### 3.2 Home
| Element | Geometry | Notes |
|---|---|---|
| Status | Wi-Fi, clock, scale | |
| Brew | filled circle centre (240, 190), d 140; cup-from-above icon 64 at y 175; "Brew" 28 at 238 | the main action; the icon ties to the shot animation |
| Steam | ring centre (96, 236), d 116; milk-jug icon 52 at y 222; "Steam" 24 at 272 | |
| Water | ring centre (384, 236), d 116; drop icon 52; "Water" 24 at 272 | |
| State | `label` 24 at 318 | latte "Ready to brew"; honey "Warming up, 78 of 93 °C" or "Cooling to 93 °C, 124 now" |
| Profile | outline pill centre (240, 356), h 48, width name + 104; profile icon, name 24, small chevron | opens Profiles; back returns to Home |
| Bottom | outline pills h 44 at y 420, w 108: "Info" at x 240, or "Grind" at 180 and "Info" at 300 | Grind only with a grinder |

Sleep moved to Info (one stray tap at the bottom edge no longer throws away a warm-up).

### 3.3 Brew
| Element | Geometry | Notes |
|---|---|---|
| Status | back pill "‹ Home" | |
| Message | 2.3 | |
| Profile name | `title` 40 / `title_s` 32 / ellipsis, slot 272, baseline 134; hit name + 24 x 50 | tap opens Profiles |
| Chevrons | 30 px, 3 px stroke, centres (80, 122) and (400, 122), hit r 38 | previous / next favourite, wraps |
| Flush | ring centre (84, 216), d 100, "Flush" 24 | |
| Adjust | ring centre (396, 216), d 100, "Adjust" 24 | |
| Target | `hero` 120 yield + "g" `unit`, baseline 244 | |
| Details | `label` 24 latte, baseline 288 | "18 g in, 30 s, 93 °C" (so 36 g reads as what comes out of 18 g); honey state line while warming or cooling; honey "Starts by itself at 93 °C" when queued |
| Scale | pill centre (240, 320), h 40 | connected: outline pill "0.0 g \| Tare", tap tares, the number flashes honey with a check for 600 ms; searching: honey glyph and "Looking for your scale", not a button; not connected: outline pill with crossed glyph "Find scale"; not found: "Not found. Retry" |
| Start | filled circle centre (240, 406), d 100, "Start" 28 | queued: "Cancel" 24 and a honey progress ring r 58 |

Start decides:
- boiler on target and water fine: Brewing.
- boiler warming or cooling, or water low: the Before you brew sheet. "No scale" never gates (it is already visible on Brew; the shot stops by time).

Profile switch (swipe or chevrons) drops an active override and says "Changes dropped".

### 3.4 Sheets: Before you brew, Warnings
Opaque `deep` disc (the Brew screen is hidden, nothing draws underneath), side arcs hidden. Back pill "‹ Brew" at the top. Title `head` 28 at 124. Up to 3 rows from 180, pitch 46: honey alert 24 and a cream sentence 24, the block left-aligned and centred as a whole.
- Temperature only ("Boiler at 78 of 93 °C" or "Boiler cooling, 124 °C"): filled "Start at 93 °C" centre (240, 334), 244 x 58, `head` 28 (queues the shot, which starts by itself on target; tap Start again to cancel); outline "Brew now" centre (240, 416), 156 x 50.
- Water low (with or without temperature): latte "Fill the tank, then tap Start" at 300 and one outline pill "Brew anyway" centre (240, 388), 186 x 52. No filled control: the safe choice is the back pill.
- Warnings sheet: same frame, title "Warning" or "Warnings", no buttons.

### 3.5 Adjust
| Element | Geometry |
|---|---|
| Back | "‹ Brew"; drops the edits and shows "Changes dropped" if something changed. Vertical swipe is off on this screen |
| Choice | "Temp Dose Yield Time" `label` 24, baseline 118, 12 px padding, 10 px gaps; the selected word in a 2 px outline pill (h 38); others latte |
| Value | `hero` 120 + unit, baseline 232 |
| Steppers | rings d 64 at (124, 272) and (356, 272), 28 px minus and plus, hit r 40 |
| Helper | `label` 24 latte at 280, at most 140 px: "Ratio 1:2.0", "Window 25 to 32 s", "Boiler 93 °C" |
| Save to profile | outline pill centre (240, 340), 204 x 46; then Brew with "Saved. Undo" for 5 s |
| Use for this shot | filled pill centre (240, 410), 228 x 54; then Brew with the note "Changed for this shot" |

Steps: temp 1 °C (80 to 100), dose 0.5 g (7 to 25), yield 1 g (10 to 80), time 1 s (5 to 90).

### 3.6 Profiles
Back pill returns to the opener ("‹ Home" or "‹ Brew"). Counter `label` 24 at 94: latte "3 of 4", honey "1 of 4, in use". Art disc centre (240, 210), r 82: the SD image clipped to the circle, or the profile's pressure curve on deep 35%. Chevrons (72, 210) and (408, 210), wrap. Name fit to 320 px at 340. Specs `small` latte at 372. "Use" filled pill centre (240, 422), 124 x 52, `head` 28: selects and goes to Brew with "<name> selected".

### 3.7 Brewing (the cup)
| Element | Geometry | Notes |
|---|---|---|
| Phase | `label` 24, baseline 62, followed 8 px later by the scale glyph 24 px | "Preinfusion", "Extraction", "Last drops". Glyph cream (scale in use), latte crossed (no scale), honey crossed with honey "Scale lost" replacing the phase name (lost mid-shot) |
| Saucer | centre (240, 202), Rs 124 | pre-rendered porcelain and shadow |
| Stopwatch | track Rg = Rc + 9 = 94.6; 0 s at 12 o'clock, clockwise; span max(40, window end x 1.2 rounded up to 10 s) | window band 5 px good 85%; late zone (same length) 5 px bad 80%; 5 s ticks Rc+15 to Rc+23, 2 px roast 70%; no 1 s ticks |
| Elapsed | arcs on Rg | before the window 2.5 px ink 85%; inside 9 px good; after 9 px bad. Hand r 5.5 before the window, r 8 inside and after (zone colour, 2 px `#fbf7f1` ring) |
| Timed stop | 3 px ink tick from Rc+11 to Rc+27 at the profile time | only when the shot stops by time (no scale, or lost) |
| Cup | rim Rc = 0.69 Rs = 85.6; bowl Ri = Rc - 7 = 78.6 | pre-rendered |
| Target ring | dots 2.5 px, pitch 6, roast 70%, at r(target) | |
| Coffee | pool centred, radius r(w) | 4.2 |
| Live pair | `pair` 64, baseline 382; divider 2 px cream 45% at x 226 from y 338 to 384; seconds right-aligned to x 226 - 18 - "s" - 5; grams from x 244 | seconds turn sage in the window, coral after. Estimated weight: latte "~" 32 and whole grams ("~31 g") |
| Stop | filled pill centre (240, 428), 144 x 52, 16 px square and "Stop" `head` 28; hit +8 x, +10 y | the main action |
| Cup | tap toggles the chart | swipe left and right too. No dots |

Scale lost during a shot: the shot continues and stops at the profile time; the phase line becomes "Scale lost" in honey with the crossed honey glyph; the weight switches to the controller's volumetric estimate (continuous, no jump); the timed-stop tick appears; Done says "Timed stop".

### 3.8 Shot chart (same screen, second page)
Legend at 90 (`small` 20, cream words with line swatches). Plot x 96 to 400, y 104 to 300: gridlines at 3, 6, 9 bar cream 12%, baseline cream 35%, the window as a 5 px sage bar on the baseline, the target weight as a honey 60% dotted line with "36 g", "9 bar" right-aligned at x 88. Traces: pressure cream 2.6 px (0 to 12 bar), weight honey 2.6 px (0 to 1.6 x target), flow cream 55% 1.8 px (0 to 5 g/s), temperature latte 1.6 px dashed 4/5 (40 to 100 °C). Time labels at 322. Sage and coral stay reserved for the verdict. Implementation: v1 `ShotChart` is a custom DRAW_MAIN widget (not `lv_chart`); add the temperature series and the window bar; add `temperature` to `ShotSample` (about 2 KB of PSRAM per shot).

### 3.9 Done
Top line at 62: a 7 px dot (sage in the window, latte fast, coral slow) and the verdict in cream 24: "In the window, 1:2.0", "Fast, 1:2.4", "Slow, 1:1.8", "Timed stop, 1:2.0", "Stopped early" (under 3 g). The cup stays full, the crema stops turning, the live pair keeps the final values. "Next shot" filled pill centre (240, 428), 176 x 52, `head` 28, back to Brew. Chart by swipe or by tapping the cup. Back to Brew by itself after 60 s.

### 3.10 Flush
"Flushing" 28 at 112. Countdown ring r 96 centre (240, 226), honey, 5 s. Seconds `hero` + "s" at 266. "Rinsing the group head" 24 latte at 356. Stop pill as on Brewing.

### 3.11 Steam and Hot water
Back "‹ Home". Title 28 at 130 ("Steam", "Hot water"). Setpoint `hero` + "°C" at 232 (while pouring: elapsed "0:12"). Steppers (124, 272) and (356, 272), disabled at 25% while pouring. Helper 24 latte at 280: "Target" ("Pouring" while pouring). State 24 at 330: Steam latte "Heats the boiler for the wand", honey "Heating, 118 of 135 °C", cream "Ready, open the steam knob"; Water latte "Hold a jug under the wand", cream "Pouring at 90 °C". Main circle centre (240, 406), d 100: filled "Heat" / "Pour", outline "Stop" when active; honey progress ring r 58 while steam heats.

Leaving Steam turns steam off ("Steam off, cooling to 93 °C"); Home and Brew then show "Cooling to 93 °C, 124 now" and Start goes through Before you brew. The machine's steam switch still turns steam on from any normal screen.

### 3.12 Grind (only with a grinder)
Back "‹ Home". Choice "By weight" / "By time" at 118 (as Adjust). Value `hero` at 232 ("18.0 g", "12.5 s"; live while grinding). Steppers as 3.11 (0.5 steps, disabled while grinding). Helper "Target" / "Grinding". Line at 330: "Zeroes itself when you start", "Zeroed, weighing", "No scale, grind by time", "Grinds for the set time". Main circle (240, 406), d 100: filled "Grind", outline "Stop" with a honey ring r 58. The scale is zeroed automatically at Grind, so there is no Tare here. Stops at the target and says "Ground 18.0 g".

### 3.13 Info
Back "‹ Home". QR plate centre (240, 164), 132 px, radius 14 (`lv_qrcode` inside a cream object). Connected: "Scan to open AnitaMate" 24 at 262, "anitamate.local" 28 at 298, `small` latte "Home Wi-Fi, 192.168.1.42" 328, "Display 1.7.0, controller 1.7.0" 354, "Scale Eureka Precisa, battery 72%" or "No scale connected" 380. Setup mode: Wi-Fi QR, "Scan to join the setup Wi-Fi", "AnitaMate-Setup", "Then open 4.3.2.1 to choose / your home network". "Sleep" outline pill with power icon, centre (240, 428), 132 x 48: heater off, Standby, message "Heater off. Tap to undo" for 10 s.

### 3.14 Welcome (first run)
"Welcome to" 24 latte at 86, "AnitaMate" `title` at 130, Wi-Fi QR centre (240, 226), 128 px, "Scan to set up Wi-Fi" 24 at 322, `small` latte "or join AnitaMate-Setup" 350 and "You can do this later in Info" 376, "Continue" filled pill centre (240, 428), 172 x 50. No status row, no arcs.

### 3.15 Problems
Icon: honey alert 72 px centre (240, 136); for "connecting", a 3 px honey 80° arc on a cream 14% ring r 34, stepping 14° per 100 ms tick. Headline `head` 28 at 222. Body 24 latte at 262, 292, 322.

| Case | Headline | Body | Action |
|---|---|---|---|
| Runaway temperature | Let it cool down | The boiler went past 160 °C, so the heater is off. Leave the machine off for 10 minutes. | Honey line at 362 "152 °C now, restart below 100"; "Restart" pill centre (240, 418), 150 x 54, disabled (outline cream 30%, text 40%) until the boiler is under 100 °C, then filled with "Cool enough, restart now" |
| Controller link lost | Connecting to the machine | Check the cable between the display and the controller. This screen closes by itself. | none; after 60 s: body "Still no answer from the controller. Check the cable, then restart." and a filled "Restart" at (240, 412) |
| Version mismatch | Update the controller | Display 1.7.0 and controller 1.6.2 do not match. Update both from anitamate.local. | "Show address" (opens Info) |
| Sensor fault | Check the temperature sensor | The boiler reads no temperature, so the heater is off. Check the sensor plug, then restart. | "Restart"; if the sensor still reads nothing the screen comes back |

### 3.16 Software update and heater tuning
Meraki-like pill centre (240, 240), 312 x 84, radius 42, track deep 35%, fill cream 30% from the left (min width 84), outline cream 55% 2 px, percent `title` 40 at 254. Update: "Software update" 28 at 156, "Updating, keep the machine on" 24 latte 330, "1.6.2 to 1.7.0" 20 latte 362, arcs hidden. Tuning: "Tuning the heater" 28 at 150, "About 4 min left" 24 latte 326, "Keep the portafilter in, do not brew" 20 latte 358, "Cancel" outline pill (240, 420) 150 x 52, arcs live.

## 4. Motion and the frame model

Rules (Emil): ease-out for what enters, under 300 ms, no motion on frequent edits, live data drawn directly, feedback on pointer down, smooth or not at all.

### 4.1 Frame model (as the code works today)
- LVGL refreshes on every `AnitaUI::loop` (`LV_DISP_DEF_REFR_PERIOD` 10 ms), so anything invalidated is redrawn at up to about 100 Hz.
- The view model updates every 100 ms while brewing, steaming, pouring or grinding, and every 2.5 s when idle (`RERENDER_INTERVAL_IDLE`). Change: 250 ms on Brew while a scale is connected (live "0.0 g") and while the boiler is warming or cooling (arc and state line).
- The panel runs in partial mode with two full-frame PSRAM draw buffers and a PSRAM framebuffer (`direct_mode` false); pclk 7 MHz, about 23.5 Hz, no vsync. Large blends are expensive and tear.

### 4.2 Animations

| What | Trigger | Animation | LVGL |
|---|---|---|---|
| Press | pointer down | fill change only (cream 16% or deep 12%), instant on press, 120 ms ease-out on release | `bg_opa` in the PRESSED state with a 120 ms transition, as v1 `PRESS_PROPS`. No `transform_zoom`: in 8.4 it creates a transform layer per press and softens the text |
| Screen change | navigation | new content fades in 150 ms; arcs and status do not move | one persistent root screen with `img_ground` as its background; each "screen" is a child container; delete the old container, build the new one, animate only its `opa` (non-layered). No `lv_scr_load_anim` (full-frame fades, tearing, and the auto-delete crash v1 avoids) |
| Profile switch | swipe or chevron | name, target and details slide 26 px from the swipe side and fade in, 200 ms ease-out | one container, `translate_x` and `opa` |
| Sheets | Before you brew, Warnings | opaque disc appears at once, its content fades in 150 ms | the sheet covers the disc, so nothing underneath redraws |
| Searching scale | scale state "search" | stepped opacity 40, 60, 80, 100, 80, 60% every 250 ms | `lv_timer` 250 ms, no free-running `lv_anim` |
| Connecting | link lost | 80° arc steps 14° per 100 ms | ProgressRing whose start angle moves on a 100 ms `lv_timer` |
| Warming | boiler moving | left arc value follows the data, honey until on target; "Ready, 93 °C" 3 s | SideScale |
| Tare | tap the scale pill | number honey with a check, 600 ms | label style swap and a one-shot timer |
| Crema | coffee flowing (flow over 0.15 g/s) | turns one way, 0.69° per 100 ms tick (under 1 px at the pool edge) | see 4.3 |
| Pool | each tick | radius from the weight, direct | see 4.3 |
| Stopwatch | each tick | elapsed arc and hand; colour and hand size switch at the window edges | see 4.3 |

### 4.3 The cup in LVGL
Everything on the Brewing screen moves only on the 100 ms data tick. No `lv_anim` runs on this screen.

Pre-rendered (flash, generated by a script from the prototype's drawing code, dithered like the ground so the bowl gradient does not band in RGB565):
- `img_cup_base`, 290 x 290 RGB565 at (99, 64): the ground crop under the cup (same pixels as `img_ground`, no seam), saucer shadow (dx 4, dy 7, blur 7), saucer, cup rim and shadow, bowl. 168 KB.
- `img_crema`, 160 x 160 RGB565 (the circle of radius Ri rotates inside it). 51 KB. Copied to internal RAM at shot start; drawn with `lv_img_set_antialias(false)` (nearest sampling is invisible on a noise texture and much cheaper).
- `img_gloss`, A8, pre-rotated, three sizes (small, medium, large pool). About 3 KB.

Per shot (at Start): copy `img_cup_base` into a PSRAM `lv_canvas` (LV_USE_CANVAS is on) and draw the static stopwatch into it once: window band, late zone, 5 s ticks, dotted target ring, timed-stop tick.

Per tick:
1. Elapsed arcs and hand, drawn by a small custom widget (`ProgressRing` style, invalidating only the changed sector).
2. Pool: a container centred at (240, 202), `radius LV_RADIUS_CIRCLE`, `clip_corner true`, `bg_color coffee`, size 2 r(w). Children: `img_crema` (angle += 0.69° while flowing), a dark layer `#261107` at 75% x max(0, 1 - w / (0.28 x target)), the crema edge (2 px `#E8BA80` 70% border and a 3 px `#461C06` 42% inner ring), `img_gloss` when r is over 30.
3. Wet ring when r > 0.56 Ri: circle r + 3.5, `#784828` 10%, behind the pool.
4. Live pair labels (fixed cells, so only changed digits invalidate).

Pool radius (from Crema): capacity = target / 0.266, so the target lands at about 84% of the bowl. For q = min(1, w / capacity) solve h^2 (3 - h) / 2 = q (64-entry table), r = sqrt(2h - h^2) x Ri; under 4 g, r = r x (w / 4)^0.35 so the first pool is a small round centred disc. Without a scale, w is the controller's volumetric estimate.

Budget per tick, estimated, to be measured with `LV_USE_PERF_MONITOR`: pool 3 to 6 ms, pair about 3 ms, arc sectors about 1 ms, plus the flush copy. If the rotated pool does not stay under 15 ms on the T-RGB, the crema stays at angle 0 (a plain copy); the shot animation does not depend on the rotation (open decision 5).

## 5. Interaction model
- Tap: feedback on pointer down, action on release; a drag over 16 px cancels the press.
- Swipe (over 40 px): left and right on Brew change the profile (wraps); on Profiles browse; on Brewing and Done switch cup and chart. Up or down goes back on Brew, Steam, Water, Grind, Info and Profiles (to the opener). Not on Adjust (edits would be lost), not during a shot, not on sheets. On Standby a swipe only wakes the screen.
- Back is always visible at top centre, in words. No hidden long presses.
- Physical switches: the brew switch starts a shot from any normal screen (no gate) and stops it while brewing; the steam switch opens Steam with steam on.
- Automatic: 15 min without a touch goes to Standby (heater off); Done returns to Brew after 60 s; steam turns off after 5 min unused; a queued shot starts on target; faults, updates and tuning take over and hand back to Standby.
- Empty states: no scale (Find scale pill, crossed glyph, shot stops by time with "~" grams); no Wi-Fi (crossed icon, Info shows the setup QR); no grinder (no Grind on Home); no SD image (pressure curve); one favourite (chevrons hidden).

## 6. Flow table

| Screen | Element | Gesture | Result |
|---|---|---|---|
| Standby | Heat up | Tap | Heater on, Brew |
| Standby | anywhere else | Tap / Swipe | Backlight on only |
| Standby | "Heater off. Tap to undo" (10 s after Sleep) | Tap | Heater on, Home |
| Standby | brew switch | Switch | Brewing |
| Home | Brew / Steam / Water | Tap | Brew / Steam / Hot water |
| Home | profile pill | Tap | Profiles (back returns to Home) |
| Home | Grind / Info | Tap | Grind / Info |
| Home, Brew, others | scale glyph | Tap | Search for the scale, or show its battery |
| Home | steam switch | Switch | Steam, on |
| Any normal screen | 15 min without a touch | Auto | Standby |
| Brew | ‹ › or swipe left/right | Tap / Swipe | Previous / next favourite; an override is dropped with "Changes dropped" |
| Brew | profile name | Tap | Profiles (back returns to Brew) |
| Brew | Start, on target, water fine | Tap | Brewing |
| Brew | Start while warming, cooling or water low | Tap | Before you brew |
| Brew | Start while queued ("Cancel") | Tap | Queue cancelled |
| Brew | Flush / Adjust | Tap | Flush (5 s) / Adjust |
| Brew | scale pill | Tap | Tare (connected) or Find scale |
| Brew | warning line | Tap | Warnings sheet |
| Brew | ‹ Home, or swipe up/down | Tap / Swipe | Home |
| Before you brew | Start at 93 °C | Tap | Brew, queued; starts by itself on target |
| Before you brew | Brew now / Brew anyway | Tap | Brewing |
| Before you brew, Warnings | ‹ Brew | Tap | Brew |
| Adjust | Temp, Dose, Yield, Time / − + | Tap | Select / change by one step |
| Adjust | Use for this shot | Tap | Brew, "Changed for this shot" |
| Adjust | Save to profile | Tap | Brew, "Saved. Undo" for 5 s |
| Adjust | ‹ Brew | Tap | Brew, edits dropped ("Changes dropped" if any) |
| Profiles | ‹ › or swipe | Tap / Swipe | Browse (wraps) |
| Profiles | Use | Tap | Brew, "<name> selected" |
| Profiles | back pill, or swipe up/down | Tap / Swipe | The opener (Home or Brew) |
| Brewing | Stop | Tap | Pump stops, "Last drops", then Done |
| Brewing | target weight, or profile time without a scale | Auto | Done (when the drips settle) |
| Brewing | scale disconnects | Auto | "Scale lost", estimate, stops by time |
| Brewing | the cup, or swipe left/right | Tap / Swipe | Chart / cup |
| Brewing | brew switch off | Switch | Done |
| Done | Next shot | Tap | Brew |
| Done | the cup, or swipe | Tap / Swipe | Chart / cup |
| Done | 60 s without a touch | Auto | Brew |
| Flush | Stop, or 5 s | Tap / Auto | Brew |
| Steam | − + / Heat, Stop | Tap | Target ±1 °C / steam on, off |
| Steam | ‹ Home, or swipe up/down | Tap / Swipe | Steam off, Home, "Steam off, cooling to 93 °C" |
| Steam | 5 min unused after ready | Auto | Steam off, Home |
| Hot water | − + ; Pour / Stop | Tap | Target ±1 °C ; pump on, off |
| Grind | By weight / By time ; − + ; Grind / Stop | Tap | Mode ; target ±0.5 ; start (zeroes the scale) / stop |
| Grind | target reached | Auto | Stops, "Ground 18.0 g" |
| Info | Sleep | Tap | Heater off, Standby with undo |
| Steam, Water, Grind, Info | ‹ Home, or swipe up/down | Tap / Swipe | Home |
| Welcome | Continue | Tap | Standby |
| Problem | Restart (hot: only under 100 °C) / Show address | Tap | Standby / Info |
| Problem, link lost | 60 s without an answer | Auto | Restart offered |
| Problem | cleared | Auto | Standby |
| Update | finished | Auto | Restart, Standby |
| Heater tuning | Cancel / finished | Tap / Auto | Standby, "Heater tuned, values saved" |

## 7. Implementation notes for `src/display/ui/anita/`

### 7.1 Widgets compiled out
`LV_USE_ARC`, `LV_USE_SPINNER` and `LV_USE_CHART` are `LV_LEGACY_UI_ONLY` (0 in the Anita build, saves about 94 KB). Nothing in this spec uses them:
- Side arcs: v1 `SideScale` (custom draw).
- New `ProgressRing` widget (track, value, round caps, sector invalidation): warming queue ring, steam and grind rings, flush countdown, connecting arc, stopwatch elapsed arcs.
- Chart: v1 `ShotChart` (custom draw).

### 7.2 Profile switching on Brew (fixes a real ordering bug)
Today `onProfileSelect` calls `ProfileManager::selectProfile`, which fires "profiles:profile:select", `reloadProfiles()`, and `AnitaUI::loopProfiles` rebuilds the list with the selected profile first. After every swipe the order changes, wrap-around breaks, Settings is written and every favourite is read from LittleFS again. Change:
- Keep a stable order: favourites in their saved order; the selected profile at its own place (appended if it is not a favourite). Track the current profile by id.
- Show the swiped-to profile at once from the cached `favoritedProfiles`.
- Call `selectProfile` once, 600 ms after the last swipe, or on Start.
- Skip the reload when the select event came from this screen.

### 7.3 Reuse, change, drop
- Keep and recolour: `SideArcs`/`SideScale`, `Numeral`/`Pair` (fixed cells, baseline units), `ShotRecorder` (+ temperature), `ShotChart` (+ temperature, window bar, legend), `Glyphs` (vector icons, add cup-from-above and milk jug), `AnitaUI` state machine, the SD image task, Actions.
- Change: `theme.cpp` tokens (rings must be transparent on the ground, not filled with PAPER); `ActionCircle` (filled variant, no zoom, hit areas); `StatusSlot` (Wi-Fi states, three scale states, tappable); `ProfilesScreen` (bake the SD image edge against the `img_ground` crop at the art disc, 164 x 164 at (158, 128), or keep it ARGB; stable order); `MenuScreen` becomes Home; `StatusScreen` becomes the cup page plus the chart page.
- Drop: `Ruler` (the cup replaces it); Montserrat 14 to 34 once nothing uses them; `TextLink` (no underlined words any more).
- New: `CupView` (canvas base, pool container, crema image, elapsed widget), `ProgressRing`, sheet container, `ScalePill`, the persistent root with the ground image.

### 7.4 Fonts (`lv_font_conv`, 4 bpp, no compression, one `.c` per size)
Latin + Romanian range: 0x20 to 0x7E, 0xA0 to 0xFF, 0x102, 0x103, 0x15E, 0x15F, 0x162, 0x163, 0x218 to 0x21B, 0x2019, 0x2026, plus 0x2212 on `label`. Set `fallback` from `title_s` to `label` for anything missing.

| Font | Size | Range | Estimate |
|---|---|---|---|
| FrauncesSoft-Regular | 120 | `0-9 : . -` space | 46 KB |
| FrauncesSoft-Regular | 64 | `0-9 .` space | 14 KB |
| FrauncesSoft-Regular | 40 | Latin + Romanian, `%` | 38 KB |
| FrauncesSoft-Regular | 32 | Latin + Romanian | 26 KB |
| Nunito-SemiBold | 32 | `g s ° C ~` | 3 KB |
| Nunito-SemiBold | 28 | Latin + Romanian | 30 KB |
| Nunito-SemiBold | 24 | Latin + Romanian, `−` | 24 KB |
| Nunito-SemiBold | 20 | Latin + Romanian | 19 KB |

About 200 KB.

### 7.5 Budget
Images: `img_ground` 460.8 KB (or 0 if generated at boot), `img_cup_base` 168 KB, `img_crema` 51 KB, `img_gloss` 3 KB; icons are vectors. Fonts about 200 KB. Firmware is 3.59 MB today in a 6.25 MB slot; v2 ends around 4.4 MB. PSRAM: cup canvas 168 KB, SD profile image up to 89 KB. Internal RAM: the 51 KB crema copy during a shot only.

## 8. Open decisions for the owner
1. Heat up on Standby goes straight to Brew (prototype, 2 taps to coffee) or to Home.
2. Ground: pre-dithered gradient (prototype) or flat colour.
3. Numerals: Fraunces Soft (prototype, matches Crema) or a modern grotesk.
4. Saucer: cream porcelain (prototype) or cream line work only on copper.
5. Crema rotation: keep it only if it stays smooth at 10 fps on the T-RGB; otherwise the cup only fills.
6. Scale lost during a shot: continue by time (prototype) or stop at once.
7. Sleep only on Info (prototype) or also on Home with undo.
8. Done returns to Brew after 60 s.
9. Back gesture: swipe up or down (prototype) or only up, as in GaggiMate today.

## 9. Romanian summary (rezumat)
- Centrat și pe mobil: pagina de design e o coloană centrată; pagina de setări web se repară în lucrul pe web (secțiunea 10).
- Meraki: disc cupru, scris crem, un singur accent miere; culorile secundare trec de 4,5:1 și în centrul discului.
- Pagina de start: ceas de 120 px, starea în cuvinte, un cerc „Heat up” de 132 px; o atingere în altă parte doar aprinde ecranul.
- Simplu și clar: trei feluri de butoane (plin, contur, săgeți), fiecare cu un cuvânt, cel puțin 16 px între ele.
- Animația ca în Crema: ceașca văzută de sus, 248 px, se umple după grame, cronometrul pe farfurioară; 10 cadre pe secundă, ca pe aparat.
- Profile: ‹ › și swipe pe Brew, pastila cu profilul pe Home, nume lungi micșorate fără să atingă săgețile.
- Bluetooth: iconiță de 30 px sus, lângă numele fazei în timpul shot-ului; o atingi ca să cauți cântarul; cântar pierdut: estimare „~” și oprire după timp.
- Detalii: „Ready, 93 °C”, „Start at 93 °C”, Tare pe cifră, Undo după Save și Sleep, aburul se oprește la ieșire, Restart după supraîncălzire abia sub 100 °C.
- Deciziile deschise sunt în secțiunea 8 și pe pagină.

## 10. Web settings page (separate pass, rules only)
- All content sits in one centred block with a max width (settings menu 232 px plus a 640 px column); on very wide screens the margins grow equally on both sides.
- The top navigation is centred; under 600 px it moves to a bottom bar with four words.
- Under 600 px the settings menu becomes a row of tabs and every setting is one column with the label above the field.
