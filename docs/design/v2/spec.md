# AnitaMate screen v3: "Copper, minimal" (revision 5 of the v2 Copper design; revision 3 replaced the cup with a full-screen circle field)

Status: proposal for the owner. Replaces the look of `docs/design/final/spec.md` (v1 "Manometer") on the round panel.
Prototype: `docs/design/v2/prototype/index.html`, one self-contained page with a live simulator, 53 states, a flow map, a Romanian summary of the owner's requests and the web-page note. Published as an artifact (private to the owner until shared): https://claude.ai/artifact/RWZX2hruGCocRFT6nzk2de. Where this text and the prototype disagree, this text wins. Every number below was read back from the prototype code.

The web UI (anitamate.local) is a separate pass. The owner's complaint that the settings page "is not centred and must work on mobile" is answered there; section 10 lists the layout rules and the prototype page shows the renders from that pass (`docs/design/impl/web-v2/settings-general-*.png`).

## v3 "Minimal" (revision 5; overrides sections 2 to 5 and 8 where they differ)

Owner feedback on revision 3 (verbatim): "Arata mai bine dar tot mi se pare cam incarcara interfata, as vrea ceva mai minimalist, nu asa mult text sau border pentru tot si asa gross, iar animatia de cand o cafea ii frumoasa dar merge cam sacadad, poate ceva mai smoth in miscare. Trebuie sa fie totul frumos de cand se da drumu la aparat pana sd opreste, sa vedem cand se încălzește, ca ii la temperatura ok sa facem o cafea sau intre cafele. Tot"

Read as: less text, no outlines around everything, nothing thick; the Bloom stays but must move smoothly; the whole day is one story (power on, heating, ready, between coffees, brewing, done, steam, cooling, sleep, off) and "is it ready?" must be visible from across the kitchen.

Revision 5 is revision 4 after two critiques (minimalism, lifecycle) and the on-device performance pass. The biggest changes: the Bloom is fill-only, the rim has no gauge marks, one disc in one place carries the whole lifecycle, and the prototype now animates at the cadence the T-RGB measured.

Kept from v2: the copper ground, cream type, the Bloom language, the thin unlabelled side arcs (left boiler, right pressure), Fraunces numerals with small units, the Bluetooth scale glyph (now only when something is wrong). Ripples and Orbit are retired: the owner chose Bloom.

Prototype source: `/private/tmp/claude-501/s/319674302753/scratchpad/v2/src.html` and `anim-bloom.js` (revision 4 backups `src_v3a.html`, `anim-bloom_v3a.js`), built by `build.py` into `docs/design/v2/prototype/index.html`. The page has "Ciclul complet" (the whole day in about 75 s), "Doar ecranul" (the device alone on black, no captions; also `?solo`) and "Ritmul plăcii" (device cadence, on by default; `?fluid` turns it off).

### v3.1 Tokens (minimal)

| Token | Value | Use |
|---|---|---|
| Hero | Fraunces Soft 120, baseline 272 | the one big number. Temperatures carry a degree ring r 5.5 (0.046 x size), 1.5 px, centre 0.655 x size above the baseline, 4 px right of the digits |
| Hero, travelling | the same at 55% cream | the boiler is heating or cooling (also steam heating). It turns 100% on arrival over 600 ms: the ready moment |
| Name | Nunito Regular 22, baseline 152 | profile name (ellipsis past 290 px) or the screen word |
| Line | Nunito Regular 20 latte, baseline 316 | "↑ 93°" / "↓ 93°" (arrow 20 px box, honey); ready: "36 g" (target); with something on the scale: the live weight in cream, one decimal, tap to tare |
| Top | Nunito Regular 18, baseline 80 | only when worth a glance: message, "Starts at 93°" (queued), first warning, else the last shot "• 27 s 36.2 g" on the ready screen |
| Pair | Fraunces 64, baseline 328 | brewing and done: "27 s │ 31.0 g", units Nunito 20 latte, divider 1.5 px cream 35% |
| Disc | centre (240, 394), drawn d 72, touch d 88 | the one action, on every screen, never moves (v3.3) |
| Sides | bare glyphs 26 px, 1.6 px, x 54 and 426, y 228, touch d 88 | ‹ › at 35% on ready only; − + on Adjust, Steam, Water, Grind |
| Handle | 28 x 2 px cream 45%, y 454 | back (or swipe up or down) |
| Arcs | r 228, 2 px, value only | left 130° to 230° = 20 to 160 °C; right 50° to -50° = 0 to 12 bar, opacity (bar - 0.3) / 0.5 |
| Strokes | 1.5 to 2 px | nothing thicker anywhere; no tracks, no ticks, no outlines around text or controls |
| Colour | cream, latte, honey, sage, coral, deep (1.1) | honey = "moving toward a target" (rising arc, arrow, queued core, searching glyph, warnings, Undo, cold shot) |

- Every word is Nunito Regular 400 (16, 18, 20, 22). Numerals Fraunces Soft 400 (120, 64, 36, 30). Nothing bold.
- The only hairline circles are the three menu buttons (d 124, 1.5 px cream 50%), Meraki's own grammar.
- Pressed state: a cream 14% disc or capsule while the finger is down (deep 14% on a solid disc).
- Bluetooth glyph: only when the scale is not connected (struck, latte), being searched for (honey, 1.6 s pulse) or lost mid-shot (struck, honey). Connected needs no glyph: "g" already says it.
- Removed in revision 5: petal outlines, the ghost destination bloom, the 12 o'clock window arc, side-arc tracks and target ticks, the pressure arc at 0 bar, arcs on menu, Adjust, Profiles, Info, update, tuning, welcome, link and mismatch errors, the ratio on Adjust, the "Save" word, "Updating", the profile page dots, Sleep on Info, the always-on Bluetooth glyph, the black overlay over text.

### v3.2 The disc
One disc, same place, same size, on every screen; only its glyph and its fill change. Its layer never cross-fades with the words.

| Kind | Look | Means |
|---|---|---|
| Solid | cream 100%, glyph deep (2 px) | the next step: ▶ Start, ✓, ↻, ›, (i) |
| Glass, outlined square | cream 14%, a 10 px square outline in cream (1.8 px) | Stop (shot, flush, steam, water, grind). Owner 2026-12-05: a white Stop was too loud |
| Glass | cream 14%, glyph cream (1.8 px) | not ready yet, but you can act: ⏻ heat up (Standby), shower head = flush to cool faster (cooling) |
| Glass, glyph 55% | | disabled: ↻ while "Too hot" (above 100°) |
| Glass with core | cream 14% plus a solid cream core at 50%, radius 36 x h, h = (T - 20) / (target - 20) | heating progress. Tap: the shot is queued, the core turns honey 75% and the top line says "Starts at 93°"; tap again cancels |

Units: a unit is small Nunito on the numerals' baseline; a unit with a descender (g) is lifted by 0.24 of its size so nothing drops below the line (owner 2026-12-05).

Glyph boxes: play 30, stop 30, stopLine 28, check, chevron, restart, power, info 28, flush 32. Transitions: glyph cross-fade tau 0.05 s (about 150 ms), glass to solid tau 0.08 s, core radius tau 0.3 s, appear and leave: opacity and scale 0.92 to 1, tau 0.07 s. The ready moment adds one 600 ms swell of the disc to 108% (sin²).

| Screen | Disc |
|---|---|
| Heating | glass with core (act: queue) |
| Ready, between, resting | solid ▶ |
| Cooling after steam | glass, flush glyph (act: flush; returns here, cools 5x faster) |
| Brewing | solid ■ |
| Done | solid ▶ from 1.5 s after Done (so a late Stop tap never starts a new shot); tap starts the next shot, a tap elsewhere dismisses |
| Standby (awake) | glass ⏻; hidden when dim |
| Steam, Water, Grind | solid ▶ / ■ |
| Flush | solid ■ |
| Adjust, Profiles | solid ✓ (Adjust: save to the profile, Undo 5 s on the top line) |
| Welcome | solid › |
| Errors | Too hot: glass ↻ at 55% until below 100°, then solid. Link (after 60 s) and sensor: solid ↻. Mismatch: solid (i). Connecting: none |
| Menu, Info, update, tuning | none (tuning keeps a bare ×) |

### v3.3 The day, state by state

The Bloom is one object all day: one openness p (0 = bud, reach 64 px; 1 = reach 212 px), one turn, one strength, one canvas. Resting flower P_REST = 0.36 (reach 136 px). Quiet screens use fill 6% per petal with the hero hollow; the shot uses fill 10% with the pair and phase scrims; the two blend (tau 0.35 s).

| State | Words | Bloom | Disc | Left arc | Leaves by |
|---|---|---|---|---|---|
| Off | none | none | none | none | power switch (or a tap): Boot |
| Boot | "AnitaMate" Fraunces 30 at 384, fades in 900 ms after 500 ms | bud fades in from black (tau 0.55 s), breathing, turning | none | none | 2.4 s: Heating |
| Heating | name; hero = boiler at 55%; "↑ 93°" | p = 0.36 x h^(1/0.7): reach grows linearly with temperature from the bud to the resting flower; breathes 6% over 4 s; turns 1.2°/s | glass, core = h | honey | target - 1.5°: Ready moment |
| Ready moment | hero snaps to the target and brightens 55% to 100% (600 ms); the line becomes "36 g" (500 ms) | one swell: +6% size, +40% strength, sin² over 1.4 s; the turn eases out (tau 0.8 s) | core completes, glass turns solid, ▶ fades in, disc swells once | honey melts to cream (900 ms) | a queued shot starts 0.9 s after arrival |
| Ready, between coffees | name, hero, "36 g", ‹ › at 35%, handle; last shot on top | still, p 0.36 | ▶ | cream | Start; 5 min untouched: Resting; 15 min: Standby |
| Resting | hero "93°" at 60%, clock "7:42" in the line at 60%; nothing else | still, under a 35% black layer that covers only the ground and the bloom | ▶, solid, live on the first tap | 50% | Start starts; any other touch wakes |
| Brewing | phase word at 72 ("Cold 78°" in honey if started more than 3° below target; "Scale lost" in honey); pair; glyph only without a scale | closes from where it is to the bud in 450 ms (ease-in-out, same turn), then p = grams / target; breathes during preinfusion; turns 1.2°/s | ■ | cream; pressure arc on the right | Stop or target weight: Done |
| Done | dot and one word at 72 (Good, Fast, Slow, Short, Timed, Cold); pair | the turn eases out (tau 0.4 s) | ▶ after 1.5 s | | tap elsewhere or 30 s: Ready, the bloom closes from p 1 to 0.36 in 1.2 s (ease-in-out). Swipe left: chart |
| Steam | "Steam"; idle: setpoint latte 75% with − +; on: live temperature at 55% with "↑ 135°", 100% at target | heating bud while on | ▶ / ■ | honey while heating | handle or swipe: steam off, Cooling |
| Cooling | name; hero = boiler at 55%; "↓ 93°" | p 0.36 to 0.42 (at most +6% reach), breathing, settles as it cools | glass flush | honey | target: Ready moment |
| Standby | clock 120; awake: "41°" and the glass ⏻; after 8 s: clock only at 60%, ground under 50% black | the flower closes and fades (p 0, strength 0) | glass ⏻, hidden when dim | none | a touch wakes; ⏻ heats: Heating. Never dims while Undo is live |
| Water, Grind, Flush | word, hero, mode words (Grind), − + when idle, handle | none | ▶ / ■ | Water and Flush only | handle or swipe: menu; Flush returns where it came from |
| Errors | one glyph, one line | none | per v3.2 | Too hot and sensor only | |
| Update, tuning | label at 152, translucent pill with % in Fraunces 36 | none | none | none | Boot or Ready |

Dimming darkens only the ground and the bloom; words stay cream at 60%, the Start disc stays solid. "Off" is a separate black layer over everything (tau 0.55 s on power on and off).

### v3.4 Navigation and behaviour
- The coffee screen is first; the menu (Brew, Steam, Water in hairline circles, the clock, then flush, (i), moon) is one swipe up or down or a tap on the handle away. Grind joins the glyph row when a grinder is configured.
- Sleep is the moon in the menu (Undo 10 s). Info no longer carries a power glyph; ⏻ means only "heat up".
- Profiles: ‹ › or swipe left and right (name slides 22 px, 260 ms ease-out); tap the name for the list (art, name, "36 g in 30 s", ✓; no page dots).
- Adjust: tap "36 g". Temp, Dose, Yield, Time as bare words, − +, ✓ saves into the profile with Undo. The per-shot override is gone (open decision 2).
- Scale: when the scale reads above 0.3 g, the line shows the live weight; a tap tares (the line shows "0.0 g" for 1.4 s, then the target). Tare also happens at Start. Firmware: if the weight jumps by more than 20 g within the first 3 s of a shot, re-tare (a cup placed after Start).
- The brew switch works at any temperature; a cold start is named, not blocked.
- Screen changes: the old words fade out (120 ms, ease-out), then the new words fade in (200 ms, ease-out), never both at once. Ground, arcs, disc and bloom never fade.

### v3.5 The Bloom, final recipe
Source of truth: `anim-bloom.js` (`paintBloom`) and, on the device, `src/display/ui/anita/widgets/BloomField.cpp`.

| Parameter | Value |
|---|---|
| Petals | 7 circles, fill only, cream `#F6E8D8` at 10% each while brewing (7 overlaps = 52%), 6% on the quiet screens |
| Heart | a second 7-circle rosette, R 84, half open, turning -0.6x, fill 6% x min(1, 1.6 p) x (fill / 10%). Optional on the device (saves 2 to 3 ms per frame) |
| Reach | 64 + 148 x p^0.7 px from (240, 240). p = grams / target while brewing. At the target the petals reach r 212, inside the side arcs (r 228); required by the renderer: at r 240 the field repaints under the arcs every frame (81 to 97 ms frames) |
| Shape | petal offset k = 0.24 + 0.50 p of the petal radius; before the target the petals spiral (offset, size, angle lag scaled by (1 - p)^1.5: 50%, 12%, 0.4 rad) and align into an even rosette only at the target |
| Turn | 1.2°/s all day (0.06° per frame at 20 fps); angular velocity eases with tau 0.8 s, and 0.4 s after Stop |
| Breath | 6% of reach over 4 s: the bud while heating and booting, the puck during preinfusion (fades out as the first 5% of the target lands) |
| Grams | critically damped toward the 100 ms reading, tau 0.18 s; numbers still change only on the 100 ms tick (seconds at 1 Hz) |
| Scrims (destination-out on the petals only) | quiet screens: (240, 250) 139 x 96 at 60%. Brewing: (240, 304) 200 x 84 at 55% behind the pair, (240, 64) 124 x 30 at 60% behind the phase word. Soft radial falloff, no hard edge |
| Removed | petal edges, heart edges, the ghost destination, the 12 o'clock window arc. Time is read from the seconds numeral (cream, sage in the window, coral after) and from Done's dot and word |
| Transitions | Start: p tweens from its current value to the shot's p over 450 ms ease-in-out, keeping the turn. Done to Ready: 1.2 s ease-in-out to 0.36. Everywhere else p follows its target with tau 0.7 s, strength tau 0.5 s |
| Reduced motion | no turn, no breath, no swell; growth stays |

Device overlay positions changed by revision 5 (update the bench's sprite and protected-area rectangles): the pair baseline moves from 352 to 328, Stop moves from (240, 418) d 72 to (240, 394) d 72, the phase word stays at 72, the window arc is gone, the side arcs lose their tracks and ticks (`ANITA_NO_GRADUATIONS` becomes the default).

### v3.6 Smooth motion: measured cadence
Measured on the T-RGB (ESP32-S3 240 MHz, IDF 4.4.7, LVGL 8.4, Wi-Fi, BLE and web running), full 36 s shot, adaptive governor (busy time at or under 55%, floor 12 fps):

| Shot time (s) | 0-8 | 8-12 | 12-17 | 17-22 | 22-25 | 25-29.3 | 29.3-32 (after Stop) | 32-36 |
|---|---|---|---|---|---|---|---|---|
| Field fps | 19.8 | 19.3 | 18.4 | 17.2 | 15.3 | 14.7 | 11.1 | still |
| CPU core 1 | 18% | 32% | 46% | 53% | 53% | 59% | 62% | 4% |

Before the performance pass: 8 fps overall, the field about 4 fps, 46% CPU. The recipe that got there: LVGL direct mode on the panel frame buffer, the BloomField delta renderer (only pixels whose coverage changed), overlay sprites for the words and Stop, FastArc for the arcs, `LV_INV_BUF_SIZE` 96, rim 212, no graduations. 0 wrong pixels in 26 on-device checks against a full render.

The prototype animates at exactly this cadence by default ("Ritmul plăcii"): the page presents only on a 23.5 Hz grid (the panel's scan-out), the bloom is re-rendered on its own timer at 20 fps easing to 15 fps as p goes from 0.25 to 0.7, 12 fps after Stop, 20 fps for the heating bud, and each picture is sampled at its own frame time (so the 20-on-23.5 beat is visible as on the panel). Turning it off shows 60 fps for comparison.

Remaining device work, in order:
1. Present on the panel's vsync or bounce-buffer callback when integrating, so frames never tear across moving circles (direct mode today is a single buffer without vsync).
2. Keep the governor gradual (it already is: 20, 19, 18, 17, 15); never switch cadence in one step mid-shot.
3. Shorten the post-Stop settle: the turn now eases out with tau 0.4 s (was 0.8 s).
4. The first full repaint on screen entry costs 100 to 130 ms; it is hidden by the 120 ms word fade-out.
5. Check the internal heap after integration (BloomField uses about 18 KB; the LUT can move to PSRAM).

Rejected from the critiques, with the reason:
- "Stop the turn above p 0.6 or drop it on the device": measured, the turn costs about 10% and the governor holds 15 fps or more with it; it is what makes the bloom read as alive.
- "Show the live temperature as the hero on Steam and Water while idle": there the − + sit beside the hero, so the hero must be the value they change. Running, the hero becomes the live value and the target moves to the line.
- "Step the presentation to 11.75 fps so every frame lasts two refreshes": 20 fps with sub-pixel motion (at most 0.7 px per frame) reads smoother than an even 11.75; the beat costs one repeated refresh about 3.5 times a second.
- "Text that stays in the same slot changes in place": the sequential fade already removes the double exposure; per-element diffing is left for the firmware, where labels are reused anyway.

### v3.7 Superseded in sections 2 to 5
- 1.3 and 1.4: SemiBold labels, 24 to 28 px words, outline pills and circles, 2.5 px strokes, 4 px arcs.
- 2.1 side arcs: tracks, target ticks and graduations are gone (v3.1).
- 2.2 status row and 2.3 message line: replaced by the top line.
- 3.1 to 3.16 layouts: replaced by v3.1 to v3.4. Their behaviour (scale lost estimates, Restart below 100°, undo timers) stays.
- 3.7: Ripples and Orbit retired; 3.7.1 Bloom replaced by v3.5 (no edges, no ghost, no window arc, rim 212, new scrims); 3.7.5 ambient motif replaced by v3.3.
- 4.1 to 4.3 cadences and the scratchpad recipe `anim-bloom-lvgl.md` (10 fps, "do not raise it", old scrims): replaced by v3.5 and v3.6.

### v3.8 Open decisions (replace section 8)
1. While heating, a tap on the disc queues the shot to start at the target (prototype), or the disc only shows progress.
2. Adjust: ✓ saves into the profile with Undo (prototype), or changes only the next shot.
3. First screen: the coffee screen with the menu one swipe away (prototype), or Meraki's three-circle menu first.
4. Times: Resting after 5 min, Sleep after 15 min, Done back after 30 s.
5. Numerals: Fraunces Soft (prototype) or a thin sans closer to Meraki.
6. A "Calm screen" setting: no breath, no turn, growth only.

## 0. Owner requests and how they are answered

| Owner (Romanian, from his message) | v2 rev 2 |
|---|---|
| "nu îmi place că nu e totul centrat pe mijloc, pagina asta trebuie să fie ok și pe mobile" | The design page is one centred column at every width and stacks cleanly at 400 px. The web settings page gets a centred content block and a one-column phone layout (section 10). |
| "mai aproape de Meraki, cu acel background color cum au ei și cu scris deschis" | Copper disc, slightly darker rim, cream type and line work, one honey accent. Secondary colours lightened so they pass 4.5:1 at the centre of the disc. |
| "nu îmi place cum arată pagina de start, prea mică" | Standby: 120 px clock, state in words at 28 and 24 px, one 132 px filled circle "Heat up". Status icons are 30 px and mirrored around the centre. |
| "mai modern, dar în același stil artistic, simplu, clean" | Fraunces Soft numerals, Nunito words. 24 px for anything read at a glance, 20 px only on read-up-close screens. No boxes. |
| "ușor de înțeles pentru user cum și ce trebuie să apese" | Three control styles only (filled = main, outline = secondary, chevrons = browse). Every control is a word. At least 16 px between hit areas. Back is always top centre, in words. |
| "când se face cafea, animație cum e la aplicația Crema" | Answered in rev 2 with the Crema cup from above; replaced in rev 3 (next row). From Crema we keep the Fraunces numerals and the rule that the animation carries weight and time, not decoration. |
| "nu îmi place, ce ii cu cana asta în mijloc? trebuie o animație cu cercuri albe cum ii la Meraki dar ceva frumos, care să vină peste tot UI" (rev 3) | The cup is gone from Brewing, Done, no scale, scale lost and the chart page. A full-screen field of translucent cream circles sits behind the unchanged overlay (3.7). Three variants are in the prototype for the owner to choose: Bloom (recommended), Ripples, Orbit. Each shows weight toward target and the time window without labels, at the cadence measured on the T-RGB. The same circles appear quietly on Standby (still) and on Home and Brew while warming (breathing bud). |
| "să poți să schimbi profilele din ecran" | ‹ › and sideways swipe on Brew; the active profile is a pill on Home that opens the picker. Long names step down, never collide. |
| "icon mic de Bluetooth dacă cântarul e conectat sau nu" | On every screen with a status row (top right), and next to the phase name while brewing. Tappable: it starts a search. Lost mid-shot is handled. |
| "din astea mici de UI ce contează" | Ready message, queued start, tare flash on the number, undo after Save and after Sleep, steam turned off on leave with "Cooling to 93 °C", Restart gated after overheating, warnings open with one tap. |
| "un artifact cu tot UI-ul și toate flow-urile" | The prototype page, published as an artifact. |
| Kept from v1 | Thin left (temperature) and right (pressure) arcs, no labels. Big calm numerals with small units. |

Not copied from Meraki: the 8-petal flower (equal circles through the centre turning as one; Bloom has 7 spiralled petals that align only at the target, Ripples and Orbit are different forms), logo and dot-dash mark, their icon set, the halftone texture, the triangle of three rings. The update pill is close to Meraki-3 on purpose (he asked for closer).

No SaaS boxes, no falling drops or splashes.

### 0.1 Review findings rejected, with the reason
- A second "Adjust" on Done: the bottom of the circle holds one 176 px pill at most; Adjust is one tap away on Brew.
- Running the field at 10 or 60 fps on the device: measured on the T-RGB, no variant holds 10 fps redrawing the whole disc (PSRAM writes about 29 MB/s, about 40 ms of fixed cost per full frame). Each variant runs at the cadence that measured smooth (3.7).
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
| field cream | `#F6E8D8` at 2.6 to 24% | | | The circles of the brewing field and the ambient motif (3.7). Always translucent, never under text without the scrim |
| amber | `#F2B874` | | | Orbit only: field tint after the window |

The rev 2 cup colours (porcelain set, good, bad, ink, roast, coffee) are retired with the cup.

Rules
1. Cream draws, latte explains, honey marks. Honey never decorates.
2. Green and red appear only in the shot (field time cue, time figure, verdict dot, chart window), never on buttons. Every colour signal has a second cue: the seconds figure changes colour too, the verdict is in words, and each field shows the window by position as well as colour.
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
| Brew | filled circle centre (240, 190), d 140; cup-from-above icon 64 at y 175; "Brew" 28 at 238 | the main action; while the boiler warms, the ambient bud (3.7.5) breathes behind it |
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

### 3.7 Brewing (the circle field)
The overlay is unchanged from rev 2; only the cup is replaced. Back to front: ground, the field (one full-screen object), side arcs, phase line, live pair, Stop.

| Element | Geometry | Notes |
|---|---|---|
| Phase | `label` 24, baseline 62, followed 8 px later by the scale glyph 24 px | "Preinfusion", "Extraction", "Last drops". Glyph cream (scale in use), latte crossed (no scale), honey crossed with honey "Scale lost" replacing the phase name (lost mid-shot) |
| Field | full 480 x 480, behind everything | the selected variant (3.7.1 to 3.7.3). Inputs: shot time, grams (the controller's volumetric estimate without a scale), target, window start and end, flow, phase, stop time |
| Scrims | soft ellipses behind the pair and the top line | they thin the field's light only, never darken the copper. Pair: at least 3:1 at every cream pixel in the brightest frame (Bloom 3.3:1 minimum, 5.0:1 median; Orbit 4.7 to 5.3:1) |
| Live pair | `pair` 64, baseline 382; divider 2 px cream 45% at x 226 from y 338 to 384; seconds right-aligned to x 226 - 18 - "s" - 5; grams from x 244 | seconds turn sage in the window, coral after. Estimated weight: latte "~" 32 and whole grams ("~31 g") |
| Stop | filled pill centre (240, 428), 144 x 52, 16 px square and "Stop" `head` 28; hit +8 x, +10 y | the main action |
| Field hit area | circle centre (240, 220), r 150 | tap toggles the chart; swipe left and right too. No dots |

Scale lost during a shot: the shot continues and stops at the profile time; the phase line becomes "Scale lost" in honey with the crossed honey glyph; the weight switches to the controller's volumetric estimate (continuous, no jump, so the field does not jump either); Done says "Timed stop".

Measured on the T-RGB (ESP32-S3 240 MHz, IDF 4.4, partial mode, two full-frame PSRAM draw buffers, memcpy flush, Wi-Fi, BLE and the web server running, real SideArcs and pair on top). Frame = data tick to end of flush. Raw logs in the benchmark run (bench1 to bench4). Renderer files built with `-O3 -ffast-math`.

| Variant | Device recipe | avg / p95 ms | fps drawn | late ticks | core 1 at peak |
|---|---|---|---|---|---|
| Bloom (recommended) | 8 fps ticks, field redrawn every 2nd tick (4 fps) | 59.0 / 109.6 | 7.7 | 0 | 46%, only in the last ~10 s; near 0 after Stop |
| Ripples | 8 fps ticks, at most 4 drops, field every 2nd tick (4 fps) | 60.7 / 102.5 | 7.9 | 0 | 48% for the whole shot, from second 0 |
| Orbit, 15 circles | 10 fps ticks, field 5 fps | 66.9 / 146.7 | 8.7 | 39 of 138 | 59%, borderline |
| Orbit, 8 circles | 10 fps ticks, field 5 fps | 44.4 / 88.9 | 9.1 | 0 | 41%, but no longer fills the screen |

As written by the design pass (field on every 100 ms tick) all three were too slow: Bloom 98.9 ms average (9.0 fps, 75 of 141 ticks late), Ripples 121.9 ms (8.1 fps, 99% CPU), Orbit 122.0 ms (7.6 fps). 21 plain `lv_obj` circles for Bloom: 254.6 ms (3.9 fps). Internal-RAM strip buffers made every variant worse (side arcs redraw per strip; only about 54 KB internal RAM is free with Wi-Fi and BLE). The prototype redraws the field at the same cadence as the recipe (Bloom and Ripples every 250 ms, Orbit every 200 ms).

#### 3.7.1 Bloom
- 7 cream circles ("petals"), fill 9% each, edge 1.5 px at 16%; overlaps build a bright heart. A second 7-circle rosette (the heart, R 84, half open) turns the other way at 0.6x, fill 6% x p.
- Weight: p = grams / target. Reach = 64 + 176 x p^0.7 px from (240, 240): a closed bud at 0 g, the petals touch the rim at the target. Petal offset k = 0.24 + 0.50 p of the petal radius. Before the target the petals are spiralled (offset, size and angle lag scaled by (1 - p)^1.5: 50%, 12%, 0.4 rad); they line up into an even rosette only at the target.
- The destination: the fully open bloom as 1.25 px lines at 10%, not turning, visible from second 0 so the whole disc is in play during preinfusion; it fades in 8 steps as the bloom arrives.
- Time window: a short arc at 12 o'clock, r 228, 246° to 294° (track cream 22%, 2 px, like the side arcs). It fills from the centre outwards until the window opens (fill = t / window start), is sage inside the window and coral after it, and freezes at the stop.
- Motion: turns 1.2°/s (36° per shot). After Stop the turn eases out (tau 0.8 s). Preinfusion: the closed bud breathes 8% over 4 s, fading out as the first grams land. Reduced motion (and the proposed "Calm screen" setting): no turn and no breath; growth stays.
- Scrims: ellipse (240, 362) 170 x 58 at 78%, ellipse (240, 55) 140 x 30 at 70%, applied to the petals only.
- LVGL: one full-screen `lv_obj`, first child of the root, custom `LV_EVENT_DRAW_MAIN` with a scanline span renderer into `draw_ctx->buf` (21 circles, 112 fixed crossing slots per row kept in last row's order, exact horizontal anti-aliasing on crossing pixels); `COVER_CHECK` sets `info->res = LV_COVER_RES_COVER` directly. The window arc is `lv_draw_arc` in the same callback. Colours from a 32 x 256 RGB565 LUT (16 KB internal RAM) and a 480 x 480 byte map in PSRAM (230 KB: gradient level, scrim level, checker phase); checker dither, because plain truncation turns the copper green. Invalidation: petal and heart bounding box joined with last frame's; full disc only on the outline's 8 fade steps; the 12 o'clock band when the arc changes; nothing once settled. Fallbacks: field at 5 fps once p > 0.6, drop the heart rosette (14 circles), compute the ground per row instead of the map.
- Sources: `anim-bloom.js` (prototype), `anim-bloom-lvgl.cpp` and `anim-bloom-lvgl.md` (recipe), bench copy `src/display/ui/anita/bench/BloomAnim.cpp`.

#### 3.7.2 Ripples
- Water from above. Each drop is a cream disc (24% at full strength) with a 1.6 px crest (55%), born at (240, 214) at r 5 and growing to r 272 (past the rim) over 4.6 s, eased out, fading as it goes; wide discs drift up to 18 px off centre into crescents.
- Flow: drops per second = 0.35 + 0.55 x flow, capped at 2.2; strength plus or minus 20% per drop (same integer hash as the C++). Before the first drip, one faint ring every 2.2 s. Device: at most 4 drops alive (the prototype keeps 8).
- Weight: a brighter cream pool (14%, 20% when done) with a 2.5 px rim at 90%, area following grams / target (r = 112 x sqrt(p)); it meets the thin goal ring (r 112, 2 px, 30%) at the target.
- Time: a clock on the goal ring, clockwise from 12 o'clock over max(40, window end x 1.2 rounded up to 10 s): window band sage 55% 4 px, late zone coral 40%; the trace is cream 3 px before the window, sage 6 px inside, coral 6 px after; a 6.5 px dot marks now.
- Done: drops stop, the last rings travel out, one slow wide ring leaves the pool edge (3.6 s), then nothing moves.
- Scrim: ellipse (240, 400) 170 x 85 at 82%, as an attenuation of the water's light (never a copper patch). Reduced motion: three still rings (r 150, 196, 242); pool and clock carry the information.
- LVGL: a 480 x 480 `water` object with a custom draw (every element has an opacity weight so overlaps add; covered runs are 2 writes into a per-row difference array, 1 to 3 edge pixels anti-aliased; scrim as an attenuation table; 2 x 2 dither), plus a 237 x 237 `clock` object with 5 `lv_draw_arc` and a dot (`lv_arc` is compiled out). Redraw area is the full screen for the whole shot because the outer disc is wider than the screen. The device ground on this screen is flat `#84432A` unless the 16-band option in the md is used.
- Sources: `anim-ripples.js`, `anim-ripples-lvgl.cpp`, `anim-ripples-lvgl.md`, bench copy `RipplesAnim.cpp`.

#### 3.7.3 Orbit
- 15 cream circles in three rosettes around (240, 220): 3 inner (offset 0.13 E, radius 0.34 E), 5 middle (0.36 E, 0.36 E), 7 outer (0.64 E, 0.38 E). Inner turns clockwise, middle counter-clockwise at 0.62x, outer clockwise at 0.40x; 3, 5 and 7 share no factor, so the lenses never quite repeat. 1.4 px rim on every circle.
- Weight: envelope E = 46 + 216 x p^0.9 px and alpha (0.07 + 0.09 p); at the target the outer circles pass the rim, so a full screen means the cup is at target.
- Time: tint. Cream before the window; on entry it steps to light honey over 1 s and deepens to full honey by the window end; after it, amber `#F2B874` over 3 s. The seconds figure keeps sage and coral as the second cue.
- Flow: spin rate 0.35 + 0.65 x min(1, flow / 2.2) while the pump runs; after Stop it slows with the drips and rests below 0.05 g/s. Each rosette breathes 5% on its own phase.
- Scrims: separable soft caps, pair (240, 362) 300 x 120 at 88%, top line (240, 50) 300 x 100 at 85%, plateau 0.2, falloff 0.4. Reduced motion: rosettes still.
- LVGL: `CremaField` (namespace `anita`), one 480 x 480 object at index 0 that covers the screen and paints ground and circles in one pass; per-row solid spans in two writes, square-root-free edges, a LUT for the summed light, two ordered dithers; bounding box invalidation only; about 7 KB internal RAM. To keep all 15 circles smooth it needs the "compute each run once" optimisation in its md first.
- Sources: `anim-orbit.js`, `anim-orbit-lvgl/CremaField.h/.cpp`, `anim-orbit-lvgl.md`, bench copies `OrbitAnim.cpp`, `OrbitField.h`.

#### 3.7.4 Recommendation
Bloom. It is the closest to the request (cream circles filling the disc, a slowly turning flower), it shows the target most legibly (petals at the rim, aligned only at the target), it is the cheapest on average (about 29 ms per frame in the first 8 s, near 0 after Stop) and the only full-screen design with 0 late ticks at its recipe. Ripples costs 48% of core 1 for the whole shot; Orbit is smooth only with 8 circles, which stop filling the screen.

#### 3.7.5 The circles elsewhere (ambient motif, same variant as the shot)
- Standby: the variant's fully open form, still, fill 2.6%, lines 8.5%. On the device it is baked into the Standby ground image, so it costs nothing at run time.
- Home and Brew while the boiler warms or a queued start waits: a bud whose size follows heat progress (p = 0.1 + 0.45 x (temp - 20) / (target - 20)), breathing 5% over 4 s, stepped at 4 fps, fill 4.5%, lines 12%. Redraw only the bud's bounding box. It is removed when the boiler is ready. Reduced motion: no breath.
- Chart page: the field keeps running at 28% opacity behind the chart (device: draw the field with the scrim at full strength over the plot rectangle, or freeze it while the chart is open).
- Not on Adjust, Profiles, sheets, Steam, Water, Grind, Info, problems or updates: those screens are read up close or carry many controls.

### 3.8 Shot chart (same screen, second page)
Legend at 90 (`small` 20, cream words with line swatches). Plot x 96 to 400, y 104 to 300: gridlines at 3, 6, 9 bar cream 12%, baseline cream 35%, the window as a 5 px sage bar on the baseline, the target weight as a honey 60% dotted line with "36 g", "9 bar" right-aligned at x 88. Traces: pressure cream 2.6 px (0 to 12 bar), weight honey 2.6 px (0 to 1.6 x target), flow cream 55% 1.8 px (0 to 5 g/s), temperature latte 1.6 px dashed 4/5 (40 to 100 °C). Time labels at 322. Sage and coral stay reserved for the verdict. Implementation: v1 `ShotChart` is a custom DRAW_MAIN widget (not `lv_chart`); add the temperature series and the window bar; add `temperature` to `ShotSample` (about 2 KB of PSRAM per shot).

### 3.9 Done
Top line at 62: a 7 px dot (sage in the window, latte fast, coral slow) and the verdict in cream 24: "In the window, 1:2.0", "Fast, 1:2.4", "Slow, 1:1.8", "Timed stop, 1:2.0", "Stopped early" (under 3 g). The field settles (Bloom eases its turn to a stop, Ripples sends one last ring, Orbit slows with the drips) and then nothing redraws; the live pair keeps the final values. "Next shot" filled pill centre (240, 428), 176 x 52, `head` 28, back to Brew. Chart by swipe or by tapping the field. Back to Brew by itself after 60 s.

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
| Brewing field | each field step | the selected variant, driven by data only (3.7); field 4 fps (Bloom, Ripples) or 5 fps (Orbit) | see 4.3 |
| Ambient bud | boiler warming on Home or Brew | breathes 5% over 4 s, 4 fps steps | bounding box only |

### 4.3 The field in LVGL
Everything on the Brewing screen moves only on the data tick; no `lv_anim` runs on this screen. The field is one custom-drawn object (per variant in 3.7.1 to 3.7.3), the first child of the persistent root, so the overlay widgets are unchanged. Rules that apply to every variant:
- The object reports `LV_COVER_RES_COVER` by setting `info->res` directly in `LV_EVENT_COVER_CHECK` (`lv_event_set_cover_res` cannot override the base class answer; without this the root ground is painted under it every frame).
- Invalidate only the union of this step's and last step's bounding boxes. Set label text only when it changes, so ticks where only the overlay changes stay cheap (they still cost 27 to 38 ms because the field is repainted under the changed labels and arcs).
- No image rotation, no zoom, no runtime gradients; dither every blend to RGB565.
- Field cadence per 3.7; overlay on the 8 fps (Bloom, Ripples) or 10 fps (Orbit) tick.
- Bench: `env:display-anim-bench` (`-DANITA_ANIM_BENCH`; `PLATFORMIO_BUILD_FLAGS=-DANIM_BENCH_FAST` for O3) under `src/display/ui/anita/bench/`, excluded from `env:display` and `env:display-sim`.
- Next lever if more headroom is needed: render straight into the panel's framebuffers (removes the 24 ms PSRAM copy per full frame). It needs Arduino 3 / IDF 5 (`esp_lcd_rgb_panel_get_frame_buffer`, `num_fbs`): an architecture decision for the owner.

## 5. Interaction model
- Tap: feedback on pointer down, action on release; a drag over 16 px cancels the press.
- Swipe (over 40 px): left and right on Brew change the profile (wraps); on Profiles browse; on Brewing and Done switch field and chart. Up or down goes back on Brew, Steam, Water, Grind, Info and Profiles (to the opener). Not on Adjust (edits would be lost), not during a shot, not on sheets. On Standby a swipe only wakes the screen.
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
| Brewing | the field, or swipe left/right | Tap / Swipe | Chart / field |
| Brewing | brew switch off | Switch | Done |
| Done | Next shot | Tap | Brew |
| Done | the field, or swipe | Tap / Swipe | Chart / field |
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
- Change: `theme.cpp` tokens (rings must be transparent on the ground, not filled with PAPER); `ActionCircle` (filled variant, no zoom, hit areas); `StatusSlot` (Wi-Fi states, three scale states, tappable); `ProfilesScreen` (bake the SD image edge against the `img_ground` crop at the art disc, 164 x 164 at (158, 128), or keep it ARGB; stable order); `MenuScreen` becomes Home; `StatusScreen` becomes the field page plus the chart page.
- Drop: `Ruler` (the field replaces it); Montserrat 14 to 34 once nothing uses them; `TextLink` (no underlined words any more).
- New: the brewing field widget of the chosen variant (`BloomField`, `RipplesField` or `CremaField`), `ProgressRing`, sheet container, `ScalePill`, the persistent root with the ground image.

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
Images: `img_ground` 460.8 KB (or 0 if generated at boot), a Standby ground variant with the still motif baked in (same size as `img_ground`, or generated at boot); Bloom adds a 230 KB PSRAM map and a 16 KB internal LUT, Orbit about 7 KB internal RAM; icons are vectors. Fonts about 200 KB. Firmware is 3.59 MB today in a 6.25 MB slot; v2 ends around 4.4 MB. PSRAM: SD profile image up to 89 KB, plus the field tables above. The cup canvas (168 KB) and the crema copy (51 KB) are gone.

## 8. Open decisions for the owner
1. Heat up on Standby goes straight to Brew (prototype, 2 taps to coffee) or to Home.
2. Ground: pre-dithered gradient (prototype) or flat colour.
3. Numerals: Fraunces Soft (prototype, matches Crema) or a modern grotesk.
4. Brewing field: Bloom (recommended), Ripples or Orbit (3.7.4).
5. A "Calm screen" setting on the device (no turn, no breath; growth stays), the device's version of reduced motion.
6. Scale lost during a shot: continue by time (prototype) or stop at once.
7. Sleep only on Info (prototype) or also on Home with undo.
8. Done returns to Brew after 60 s.
9. Back gesture: swipe up or down (prototype) or only up, as in GaggiMate today.

## 9. Romanian summary (rezumat)
- v3 (revizia 5): și mai puțin. Floarea nu mai are contururi, doar cercuri pline translucide; fără floarea-fantomă, fără arcul de sus, fără șine și semne pe margine. Arcul de presiune apare doar cât curge apa. Bluetooth apare doar când e o problemă.
- v3: un singur cerc, în același loc pe toate ecranele (72 px). Plin = apasă aici; de sticlă = încă nu e gata. Cât se încălzește, cercul se umple din centru; la 93° devine plin cu ▶, cifra se aprinde și floarea se umflă o dată. O atingere cât se încălzește pornește cafeaua singură la 93°.
- v3: toată ziua: mugur la pornire; floarea se deschide odată cu temperatura; între cafele stă deschisă; în repaus se stinge doar fundalul și Start merge din prima; la Start se strânge în mugur și se deschide după grame; după Done se închide la loc; la răcirea după abur cercul e un duș (flush); Sleep (luna din meniu) o închide de tot; oprit e negru.
- v3: animația pe placă: înainte 8 cadre pe secundă (floarea 4); acum 20, apoi lin spre 15 când floarea acoperă aproape tot ecranul, 12 după Stop, cu procesorul sub 60%. Petalele se opresc la 212 px, înăuntrul arcelor. Simulatorul arată exact acest ritm.
- v3: Adjust salvează în profil cu Undo; Sleep e în meniu; cântarul arată greutatea când pui ceva pe el (atingi: tare). Ripples și Orbit au ieșit.
- Mai jos, rezumatul reviziei 3 (unele detalii de aspect sunt înlocuite de v3):
- Centrat și pe mobil: pagina de design e o coloană centrată; pagina de setări web se repară în lucrul pe web (secțiunea 10).
- Meraki: disc cupru, scris crem, un singur accent miere; culorile secundare trec de 4,5:1 și în centrul discului.
- Pagina de start: ceas de 120 px, starea în cuvinte, un cerc „Heat up” de 132 px; o atingere în altă parte doar aprinde ecranul.
- Simplu și clar: trei feluri de butoane (plin, contur, săgeți), fiecare cu un cuvânt, cel puțin 16 px între ele.
- Animația shot-ului: ceașca a fost scoasă. Pe tot discul, cercuri crem translucide, ca la Meraki dar ale noastre, în trei variante de ales (Bloom recomandată, Ripples, Orbit); fiecare arată greutatea față de țintă și fereastra de timp fără etichete, la ritmul măsurat pe placa reală. Aceleași cercuri apar discret pe Standby (nemișcate) și pe Home și Brew cât se încălzește boilerul (un mugur care respiră).
- Profile: ‹ › și swipe pe Brew, pastila cu profilul pe Home, nume lungi micșorate fără să atingă săgețile.
- Bluetooth: iconiță de 30 px sus, lângă numele fazei în timpul shot-ului; o atingi ca să cauți cântarul; cântar pierdut: estimare „~” și oprire după timp.
- Detalii: „Ready, 93 °C”, „Start at 93 °C”, Tare pe cifră, Undo după Save și Sleep, aburul se oprește la ieșire, Restart după supraîncălzire abia sub 100 °C.
- Deciziile deschise sunt în secțiunea 8 și pe pagină.

## 10. Web settings page (separate pass, rules only)
- All content sits in one centred block with a max width (settings menu 232 px plus a 640 px column); on very wide screens the margins grow equally on both sides.
- The top navigation is centred; under 600 px it moves to a bottom bar with four words.
- Under 600 px the settings menu becomes a row of tabs and every setting is one column with the label above the field.
