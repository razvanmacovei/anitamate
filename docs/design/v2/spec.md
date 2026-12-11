# AnitaMate screen v3: "Copper, minimal" (revision 5 of the v2 Copper design; revision 3 replaced the cup with a full-screen circle field)

Status: proposal for the owner. Replaces the look of `docs/design/final/spec.md` (v1 "Manometer") on the round panel.
Prototype: `docs/design/v2/prototype/index.html`, one self-contained page with a live simulator, 63 states, a flow map, a Romanian summary of the owner's requests and the web-page note. Published as an artifact (private to the owner until shared): https://claude.ai/artifact/RWZX2hruGCocRFT6nzk2de. Where this text and the prototype disagree, this text wins. Every number below was read back from the prototype code.

The web UI (anitamate.local) is a separate pass. The owner's complaint that the settings page "is not centred and must work on mobile" is answered there; section 10 lists the layout rules and the prototype page shows the renders from that pass (`docs/design/impl/web-v2/settings-general-*.png`).

## v3 "Minimal" (revision 5; overrides sections 2 to 5 and 8 where they differ)

Owner feedback on revision 3 (verbatim): "Arata mai bine dar tot mi se pare cam incarcara interfata, as vrea ceva mai minimalist, nu asa mult text sau border pentru tot si asa gross, iar animatia de cand o cafea ii frumoasa dar merge cam sacadad, poate ceva mai smoth in miscare. Trebuie sa fie totul frumos de cand se da drumu la aparat pana sd opreste, sa vedem cand se încălzește, ca ii la temperatura ok sa facem o cafea sau intre cafele. Tot"

Read as: less text, no outlines around everything, nothing thick; the Bloom stays but must move smoothly; the whole day is one story (power on, heating, ready, between coffees, brewing, done, steam, cooling, sleep, off) and "is it ready?" must be visible from across the kitchen.

Round 6 (second owner message the same day) changes the power flow, adds the status row, makes the menu a mode switch, shows the live boiler on Steam, gates Start on the brew temperature after a shot and removes Undo. It is summarised in v3.9 and folded into the tables below; where an older line disagrees, v3.9 wins.

Round 7 (third owner message, 2026-12-06) makes the off clock an always-on display, makes ⏻ a quiet glass power button, removes the heating ring from the menu and puts the boiler on the left edge arc on every screen while the machine is on, with a setpoint tick. The review fix of the same round empties the glass disc while heating (no circle carries the heating any more) and aligns the arc scales with the web app. It is summarised in v3.10 and folded into the tables below; v3.10 wins over everything older.

Round 11 (owner, 2026-12-06) removes the disc from Steam and gives Done two discs (Again, Steam) and the handle. It is summarised in v3.11, which wins over everything older.

Round 12 adds a gear to the menu's bottom row and a Settings screen on the panel (screen rotation, brightness, always-on clock, 12 or 24 h clock, auto off). It is summarised in v3.12, which wins over everything older.

Revision 5 is revision 4 after two critiques (minimalism, lifecycle) and the on-device performance pass. The biggest changes: the Bloom is fill-only, the rim has no gauge marks, one disc in one place carries the whole lifecycle, and the prototype now animates at the cadence the T-RGB measured.

Kept from v2: the copper ground, cream type, the Bloom language, the thin unlabelled side arcs (left boiler, right pressure), Fraunces numerals with small units, the Bluetooth scale glyph (now only when something is wrong). Ripples and Orbit are retired: the owner chose Bloom.

Prototype source: `docs/design/v2/prototype/simulator.html`, edited directly (the Bloom module is inlined in it). The old scratchpad `src.html`, `anim-bloom.js` and `build.py` are gone; `index.html` is the older published build and is no longer regenerated. The page has "Ciclul complet" (the whole day in about 75 s), "Doar ecranul" (the device alone on black, no captions; also `?solo`) and "Ritmul plăcii" (device cadence, on by default; `?fluid` turns it off).

### v3.1 Tokens (minimal)

| Token | Value | Use |
|---|---|---|
| Hero | Fraunces Soft 120, baseline 272 | the one big number. Temperatures carry a degree ring r 5.5 (0.046 x size), 1.5 px, centre 0.655 x size above the baseline, 4 px right of the digits |
| Hero, travelling | the same at 55% cream | the boiler is heating or cooling (also steam heating). It turns 100% on arrival over 600 ms: the ready moment |
| Name | Nunito Regular 22, baseline 152 | profile name (ellipsis past 290 px) or the screen word |
| Line | Nunito Regular 20 latte, baseline 316 | "↑ 93°" / "↓ 93°" (arrow 20 px box, honey); ready: "36 g" (target); with something on the scale: the live weight in cream, one decimal, tap to tare |
| Status row | hairline glyphs 17 px, 1.5 px, centre y 42, 35 px apart, centred on x 240 | only what needs attention: Wi-Fi or the scale when down (struck, honey), searching or in setup; update when one is waiting; empty when all is well (v3.12) |
| Top | Nunito Regular 18, baseline 80 | only when worth a glance: message ("Ready at 93°", "Saved"), first warning, else the last shot "• 27 s 36.2 g" on the ready screen; on the menu the boiler line "58° ↑ 93°" or "• Ready" |
| Pair | Fraunces 64, baseline 328 | brewing and done: "27 s │ 31.0 g", units Nunito 20 latte, divider 1.5 px cream 35% |
| Disc | centre (240, 394), drawn d 72, touch d 88 | the one action, on every screen, never moves (v3.3) |
| Sides | bare glyphs 26 px, 1.6 px, x 54 and 426, y 228, touch d 88 | ‹ › at 35% on ready only; − + on Adjust, Steam, Water, Grind |
| Handle | 28 x 2 px cream 45%, y 454 | back (or swipe up or down) |
| Arcs | r 228, 2 px, no track, no labels | left 130° to 230°: the boiler, filled from the bottom (130°) to the live temperature, plus a setpoint tick (round 7, v3.10): 18 px across the arc (r 219 to 237), 1.5 px cream 85%. Scale fixed per mode, the same in the web app: Brew, Water, Grind and Turning off 20 to 140 °C, Steam (and the hot error) 20 to 170 °C, eased tau 0.35 s on a mode change. The tick is drawn over the fill Right 50° to -50° = 0 to 12 bar, opacity (bar - 0.3) / 0.5 |
| Strokes | 1.5 to 2 px | nothing thicker anywhere; no tracks, no ticks, no outlines around text or controls |
| Colour | cream, latte, honey, sage, coral, deep (1.1) | honey = "moving toward a target" (the left arc while it travels, arrow, searching glyph, setup mode, update waiting, warnings, cold shot); sage dot = "• Ready" |

- Every word is Nunito Regular 400 (16, 18, 20, 22). Numerals Fraunces Soft 400 (120, 64, 36, 30). Nothing bold.
- The only hairline circles are the three menu buttons (d 124, 1.5 px; cream 40%, the current mode cream 90% with fill 8%; round 7: no progress ring), Meraki's own grammar.
- Pressed state: a cream 14% disc or capsule while the finger is down (deep 14% on a solid disc).
- Bluetooth glyph: in the status row (v3.9) with its state; during a shot, beside the phase word only when the scale is lost (struck, honey) or absent (struck, latte).
- Removed in revision 5: petal outlines, the ghost destination bloom, the 12 o'clock window arc, side-arc tracks and target ticks (the setpoint tick is back in round 7), the pressure arc at 0 bar, arcs on menu, Adjust, Profiles, Info (all back in round 7 while the machine is on), update, tuning, welcome, link and mismatch errors, the ratio on Adjust, the "Save" word, "Updating", the profile page dots, Sleep on Info, the always-on Bluetooth glyph, the black overlay over text.

### v3.2 The disc
One disc, same place, same size, on every screen; only its glyph and its fill change. Its layer never cross-fades with the words.

| Kind | Look | Means |
|---|---|---|
| Solid | cream 100%, glyph deep (2 px) | the next step: ▶ Start, ✓, ↻, ›, (i). Never ⏻ (round 7) |
| Glass, outlined square | cream 14%, a 10 px square outline in cream (1.8 px) | Stop (shot, flush, steam, water, grind). Owner 2026-12-05: a white Stop was too loud |
| Glass | cream 14%, glyph cream (1.8 px) | a quiet option: ⏻ power on (Standby awake, round 7: the solid one was "too white" and read as Start) and power back on (Turning off), shower head = flush to cool faster (cooling) |
| Glass, glyph 55% | | disabled: ↻ while "Too hot" (above 100°) |
| Glass, empty | cream 14%, no glyph, no core (round 7 fix; until then a solid core grew inside it with the temperature) | not ready yet (brew screen while heating and after a shot, Done while the boiler recovers, Steam, Water below its temperature). How far from ready is read only on the left arc, against its tick (owner: the heating must not show on a circle). Tap: nothing starts; the top line says "Ready at 93°" for 2.2 s (round 6: the queued shot is gone) |

Units: a unit is small Nunito on the numerals' baseline; a unit with a descender (g) is lifted by 0.24 of its size so nothing drops below the line (owner 2026-12-05).

Glyph boxes: play 30, stop 30, power 30 (round 7), stopLine 28, check, chevron, restart, info 28, flush 32. Centring (round 6, measured in a 480 px render): the play triangle is drawn as M7.8 5.8 v12.4 L18 12 z, filled and stroked 2.2 with round joins, with no extra x offset (revision 5 had +2 px in code on top of a path whose box was 2.5 grid units right: the glyph sat 5 px right of the disc centre). Now its box is 1 px right and its ink centroid 1 px left of centre. The chevron is centred on its box; ✓, ⏻, ■ and (i) measure within 1 px. Transitions: glyph cross-fade tau 0.05 s (about 150 ms), glass to solid tau 0.08 s, core radius tau 0.3 s, appear and leave: opacity and scale 0.92 to 1, tau 0.07 s. The ready moment adds one 600 ms swell of the disc to 108% (sin²).

| Screen | Disc |
|---|---|
| Heating, and after a shot until the boiler is back in the band | glass, empty (act: hint) |
| Ready, between, resting | solid ▶ |
| Cooling after steam | glass, flush glyph (act: flush; returns here, cools 5x faster) |
| Brewing | glass, outlined square (Stop) |
| Done | nothing for 1.5 s (so a late Stop tap never starts a new shot); then the empty glass disc while the boiler recovers, solid ▶ once it is within 1.5° of the target; a tap elsewhere dismisses |
| Standby (awake) | glass ⏻ (power on; round 7, never the solid disc on the standby screen); hidden on the always-on clock |
| Turning off | glass ⏻ (power back on, a quiet option while it cools) |
| Steam | empty glass while heating (tap: "Ready at 135°"); none at the steam temperature: steaming is the machine's knob, and no tap can end Steam mode by accident. Back to Brew is the menu |
| Water | empty glass (hint) while the boiler is below the water temperature; then solid ▶ (hotter is allowed: pouring cools it) / glass ■ while pouring |
| Grind | solid ▶ / glass ■ |
| Flush | glass, outlined square (Stop) |
| Adjust, Profiles | solid ✓ (Adjust: save to the profile; "Saved" on the top line for 2.5 s, no Undo) |
| Welcome | solid › |
| Errors | Too hot: glass ↻ at 55% until below 100°, then solid. Link (after 60 s) and sensor: solid ↻. Mismatch: solid (i). Connecting: none |
| Menu, Info, update, tuning | none (tuning keeps a bare ×) |

### v3.3 The day, state by state

The Bloom is one object all day: one openness p (0 = bud, reach 64 px; 1 = reach 212 px), one turn, one strength, one canvas. Resting flower P_REST = 0.36 (reach 136 px). Quiet screens use fill 6% per petal with the hero hollow; the shot uses fill 10% with the pair and phase scrims; the two blend (tau 0.35 s).

| State | Words | Bloom | Disc | Left arc | Leaves by |
|---|---|---|---|---|---|
| Off | none | none | none | none | power switch (or a tap): Boot |
| Boot (mains switch) | "AnitaMate" Fraunces 30 at 384, fades in 900 ms after 500 ms | bud fades in from black (tau 0.55 s), breathing, turning | none | none | 2.4 s: Standby, awake (GaggiMate's Startup mode default: Standby) |
| Standby, asleep (always-on clock, round 7) | the clock, Fraunces 92 at baseline 272, cream 42%; the date ("Sun 6 Dec") Nunito 18 latte 30% at 316; ground under 82% black; redrawn once a minute; the group shifts by at most 4 px every 3 min; never times out | none | none | none | a touch: awake |
| Standby, awake | status row (acts in place only: Wi-Fi off reconnects, the scale searches; nothing leads into the machine's screens); the clock grows to 120 and turns 100%, the date to 75% (wk eases 0 to 1, tau 0.16 s) | none | glass ⏻ | none | ⏻: power on, Menu heating in Brew mode; 8 s untouched: asleep |
| Menu, heating | status row; "58° ↑ 93°" at 80; the current mode's circle: fill cream 8%, word cream, ring cream 90% (round 7: no progress ring) | none | none | honey, rising to the tick | at the target: "• Ready" ("• Steam ready", "• Water ready" away from Brew), the arc meets the tick and turns cream |
| Heating | name; hero = boiler at 55%; "↑ 93°" | p = 0.36 x h^(1/0.7): reach grows linearly with temperature from the bud to the resting flower; breathes 6% over 4 s; turns 1.2°/s | glass, empty (the progress is on the arc) | honey | target - 1.5°: Ready moment |
| Ready moment | hero snaps to the target and brightens 55% to 100% (600 ms); the line becomes "36 g" (500 ms) | one swell: +6% size, +40% strength, sin² over 1.4 s; the turn eases out (tau 0.8 s) | glass turns solid, ▶ fades in, disc swells once | honey melts to cream (900 ms) | Start becomes live (▶) |
| Ready, between coffees | name, hero, "36 g", ‹ › at 35%, handle; last shot on top | still, p 0.36 | ▶ | cream | Start; 5 min untouched: Resting; 15 min: Turning off |
| Resting | hero "93°" at 60%, clock "7:42" in the line at 60%; nothing else | still, under a 35% black layer that covers only the ground and the bloom | ▶, solid, live on the first tap | 50% | Start starts; any other touch wakes |
| Brewing | phase word at 72 ("Cold 78°" in honey if started more than 3° below target, which the device no longer allows: only a remote start can do it; "Scale lost" in honey); pair; glyph only without a scale | closes from where it is to the bud in 450 ms (ease-in-out, same turn), then p = grams / target; breathes during preinfusion; turns 1.2°/s | ■ | cream; pressure arc on the right | Stop or target weight: Done |
| Done | dot and one word at 72 (Good, Fast, Slow, Short, Timed, Cold); pair; while the boiler recovers "87° ↑ 93°" (16 px) at 46, above the word | the turn eases out (tau 0.4 s) | nothing for 1.5 s; then empty glass until within 1.5° of the target, then ▶ | honey below the tick while recovering, cream at it | tap elsewhere or 30 s: Ready, the bloom closes from p 1 to 0.36 in 1.2 s (ease-in-out). Swipe left: chart |
| Steam (mode) | status row; top line (hint, warnings); "Steam"; hero = live boiler, 55% while heating with "↑ 135°", from the ready moment it snaps to the target (as Brew) at 100% with "• Ready" (sage dot); − + change the target | heating bud, then still | glass with core, then none | honey while heating | handle or swipe: Menu (still in Steam mode); Brew in the menu: Brew mode, Cooling |
| After a shot | the brew screen: hero = live boiler at 55%, "↑ 93°" | resting flower | glass, empty | honey | back within 1.5°: the ready moment, ▶ |
| Turning off | status row; "Turning off" at 152; hero = live boiler at 55%; "↓ 50°" | closes with the temperature, p = 0.36 x k^(1/0.7), k = (T - 50) / (target - 50); fades out over the last 10° | glass ⏻ | honey, falling to the tick at 50° | below 50°: Standby, asleep (the always-on clock) |
| Cooling | name; hero = boiler at 55%; "↓ 93°" | p 0.36 to 0.42 (at most +6% reach), breathing, settles as it cools | glass flush | honey | target: Ready moment |
| Water, Grind, Flush | word, hero, mode words (Grind), − + when idle, handle; Water as Steam (live boiler, snaps to the target when ready) | none | Water: empty glass below its temperature, then ▶ / ■; Grind ▶ / ■; Flush ■ | Water and Flush only | handle or swipe: menu; Flush returns where it came from |
| Errors | one glyph, one line | none | per v3.2 | Too hot and sensor only | |
| Update, tuning | label at 152, translucent pill with % in Fraunces 36 | none | none | none | Boot or Ready |

Dimming darkens only the ground and the bloom; words stay cream at 60%, the Start disc stays solid. "Off" is a separate black layer over everything (tau 0.55 s on power on and off).

### v3.4 Navigation and behaviour
- Round 6: the menu is the hub once the machine is on. Power on lands on the menu; Brew, Steam and Water switch the machine's mode and open their screen; the coffee screen's handle (or a swipe up or down) goes back to the menu, and a swipe on the menu opens the current mode's screen. The menu: the status row, the boiler line at 80, Brew, Steam, Water in hairline circles, the clock at 398, then flush, (i), ⏻. Grind joins the glyph row when a grinder is configured.
- ⏻ in the menu turns the machine off (replaces the moon and its Undo). ⏻ elsewhere means only "power on" (Standby awake, Turning off).
- Profiles: ‹ › or swipe left and right (name slides 22 px, 260 ms ease-out); tap the name for the list (art, name, "36 g in 30 s", ✓; no page dots).
- Adjust: tap "36 g". Temp, Dose, Yield, Time as bare words, − +, ✓ saves into the profile ("Saved", no Undo). The per-shot override is gone.
- Scale: when the scale reads above 0.3 g, the line shows the live weight; a tap tares (the line shows "0.0 g" for 1.4 s, then the target). Tare also happens at Start. Firmware: if the weight jumps by more than 20 g within the first 3 s of a shot, re-tare (a cup placed after Start).
- Start exists only within 1.5° of the brew temperature, also for the next shot after Done (round 6). The brew switch on the machine obeys the same rule: in Brew mode within the band it starts a shot; otherwise the pump stays off and the top line says "Ready at 93°" (or "Brew mode first" in Steam or Water mode; from a screen without a top line it opens the coffee screen or the menu to say it). A shot started remotely (web, Home Assistant) below the band is still named "Cold 78°" (open decision 8). Hot water pours only once the boiler is at least at the water temperature.
- Info returns to the screen it was opened from. With the machine off (Standby, Turning off) the status row never navigates, so the menu cannot be reached without ⏻. The steam switch is the same mode switch as the menu's Steam circle; off again, the machine goes back to Brew mode.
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
- 3.1 to 3.16 layouts: replaced by v3.1 to v3.4. Their behaviour (scale lost estimates, Restart below 100°) stays.
- 3.7: Ripples and Orbit retired; 3.7.1 Bloom replaced by v3.5 (no edges, no ghost, no window arc, rim 212, new scrims); 3.7.5 ambient motif replaced by v3.3.
- 4.1 to 4.3 cadences and the scratchpad recipe `anim-bloom-lvgl.md` (10 fps, "do not raise it", old scrims): replaced by v3.5 and v3.6.

### v3.8 Open decisions (replace section 8)
Settled in round 6: the heating tap no longer queues a shot (it only hints); the brew switch is gated like Start; Adjust ✓ saves into the profile without Undo; the menu is the hub after power on; Steam at temperature has no disc.
1. Turning off: back to the clock below 50° (prototype), or at once.
2. Steam ready: no disc, the user leaves through the menu (prototype, after review: a solid ✓ that ended Steam mode was one tap from cooling the boiler before steaming), or a quieter shortcut back to Brew on the Steam screen.
3. Mains switch: boots to the clock (prototype, Startup mode Standby) or straight to the menu, heating.
4. Times: Resting after 5 min, automatic power off after 15 min, Done back after 30 s.
5. Numerals: Fraunces Soft (prototype) or a thin sans closer to Meraki.
6. A "Calm screen" setting: no breath, no turn, growth only.
7. A Home Assistant (MQTT) glyph in the status row when configured (GaggiMate had none).
8. A remote start (web, Home Assistant) below the brew band: blocked like the device (rule 6), or allowed and named "Cold" (prototype).

### v3.9 Round 6 (owner, 2026-12-05, second message)
Owner, verbatim: "in standby trebuie sa arate ceasul, dupa daca ii dai un touch, de deschide ecranul mai mare si apare butonul de oprneste aparat, apare Meniu, aparatul intepe sa se incalzeaza default in brew mode, user selecteaza brew si face cafea, din meniu prinpial sa poata sa inchida aparul si dupa el incepe sa se raceasa si sa se opreasca". With it: the play triangle is not centred; "why does Undo exist?"; the status icons GaggiMate had; the menu switches the machine's mode; Steam must show the real boiler and say when it is ready; after a coffee, Start only once the boiler is back at temperature.

1. **Power flow.** Standby asleep: the clock only (Fraunces 92, 55%, ground under 50% black), no temperature, no disc. A touch: the clock grows to 120 and brightens (wk 0 to 1, tau 0.16 s), the status row and the solid ⏻ appear; 8 s untouched, asleep again. ⏻: the machine turns on in Brew mode and the menu opens, heating. Brew: the coffee screen. ⏻ in the menu: Turning off (heater off, the boiler cools, the bloom closes with it); below 50° the clock, asleep. The mains switch boots to Standby awake. 15 min untouched: Turning off.
2. **Machine mode.** `mode` is brew, steam or water while the machine is on; the target is the profile temperature, the steam temperature (135) or the water temperature (90), as `Controller::getTargetTemp()`. The menu's circles call setMode and open the screen, as GaggiMate's mode switch. The current mode's circle is marked (fill cream 8%, word cream) and its ring is the boiler's progress.
3. **Steam.** Hero = live boiler (55% travelling, 100% at target), line "↑ 135°" then "• Ready" (the device's `steamReady` when within 5° could drive it; the prototype uses the 1.5° band of the other modes). − + change the target. At temperature the hero snaps to the target and the disc goes away (no ✓: it ended Steam mode in one tap); the top line shows the hint while heating. Water follows the same grammar with its ▶ / ■ pour, ▶ only once the boiler is at least at the water temperature. The menu says "• Steam ready" or "• Water ready" away from Brew.
4. **Second shot.** The simulator now drops the boiler during a shot by 7 x (1 - e^(-grams / 22))° (about 6° at 36 g) and climbs back slowly: heating rate 2.2°/s x clamp((target - T) / 16, 0.12, 1), so roughly 10 s from 87° to the band at normal speed. Done and the coffee screen show the glass disc with core until the ready moment (the core empties to the dip and refills, and Done shows "87° ↑ 93°" above its word); Start never exists below the band, and the brew switch obeys the same rule. The heating tap only hints "Ready at 93°".
5. **Status row.** GaggiMate's EEZ screens (standbyIcons on Standby, Info and Welcome, statusIcons on the menu) showed Wi-Fi (`system.wifi`), Bluetooth (`system.bluetooth`, the controller link) and refresh (`system.update_available`) as 20 px icons at y 30, each only when true; the brew screen also had a scale icon (`system.bluetooth_scales`). AnitaMate: a centred row at y 42 (the round panel is 238 px wide there), 17 px hairlines 1.5 px, 35 px apart: Wi-Fi and scale always with their state, update only when waiting. Connected cream 50%; not connected latte 30% with a slash; searching honey with a 1.6 s pulse (30% to 80%); setup mode and update waiting honey. Tap: Wi-Fi off reconnects, Wi-Fi on or setup opens Info; scale off searches, scale on shows its battery; update opens Info ("1.7.0, update 1.8.0 ready"). On Standby and Turning off the row acts in place only (reconnect, search): it never opens Info there, so the machine cannot be reached without ⏻; Info returns to where it was opened. Shown on brew (not resting), menu, Standby awake, Steam, Water, Flush, Grind, Info and Turning off; not while brewing, Done, Adjust or Profiles. The controller link keeps its own "Connecting" screen. The Bluetooth glyph beside "36 g" is gone.
6. **Undo removed** everywhere (Adjust save, Sleep). Adjust ✓ saves; the top line says "Saved".
7. **Presets added:** standby-awake, home-heating, home-steam, home-update, shutdown, heating-hint, after-shot, done-recovering, ready-wifi-off, ready-wifi-search, and after review home-steam-ready, water-heating. Removed: standby-dim (now "standby" is asleep), standby-undo, heating-queued, steam-heating (now "steam" is heating). Page toggles: Wi-Fi "Se conectează", Update "Disponibil".
8. **Firmware notes.** `deactivateStandby()` already sets MODE_BREW; the menu needs `setMode(MODE_STEAM / MODE_WATER / MODE_BREW)` on its circles and `activateStandby()` behind ⏻, then a display-side "turning off" state that ends at 50°. Start gating: `controller->getWarnings().isTemperatureStable()` or the 1.5° band. Status row inputs: `WiFi.status()`, `apActive`, `isScaleSourceHealthy(...)` plus the BLE scale plugin's scanning state, `updateAvailable`.
9. **Review fixes (same round).** The status row on Standby and Turning off acts in place only, Info returns to its opener (the clock if the machine is off), and the menu shows the bare temperature with no arrow and an empty ring if it is ever drawn with the heater off. Standby awake's ⏻ is solid (the one next step). Steam at temperature: no ✓ (it ended Steam mode in one tap); hero snaps to the target as on Brew; the hint now shows on Steam and Water (top line added). The brew switch follows rule 6. Done shows "87° ↑ 93°" while recovering and its core refills from the dip. The menu's ready word names the mode away from Brew. Water ▶ waits for the water temperature.

### v3.10 Round 7 (owner, 2026-12-06)
Owner, verbatim: "Mai sint cateva detalii mici de fixat dar in rest mergem pe directia buna. In primil rand dacs se poate ca ceasul cand ii aparul inchis sa foe ca un fel de all is on dosplay cun ii la iphone, nu trevuie multe fps, stii ce zic? Daca nu se poate ii ok cum ii acum. Dupa la touch buton de trebuie sa fie din aia dd turn on, acum ii start ca la brew ai ii prea alb, dupa temperatura cim se incarca apare pe cercul de la brew, trebuie sa fie marginea stanga mereu. Indicatorul de temperatura de pd margina mereu tevuie sa fie acolo, trebuie sa arata si nivelul setat la care trevuie sa ajunga si valoarea reala. Indicatorul gen are o linie unde trebuie sa ajunga la 93 la brew sau 123 la steam sau cat ii setat, stii ce zic ?"

1. **Always-on clock.** Possible on the T-RGB, so done. With the machine off the screen never goes dark and never times out: the ground sinks under an 82% black layer, the clock is Fraunces 92 in cream at 42% (baseline 272), the date sits under it ("Sun 6 Dec", Nunito 18 latte 30%, baseline 316). Nothing else: no status row, no disc, no arc (the machine is off, the boiler has no setpoint). The picture changes only when the minute changes. A touch wakes it as before (clock 120 at 100%, date 75%, status row, glass ⏻; 8 s back). Firmware: backlight at the minimum PWM that stays readable (try 4 to 8% duty; the IPS backlight is the whole power cost, not the pixels), redraw once per minute from an `lv_timer` (no bloom, no 20 fps loop, LVGL refresh period can rise to 1 s), keep touch polling for the wake. The panel is an IPS LCD (no OLED burn-in), but the prototype still moves the clock and date by at most 4 px every 3 minutes (8 offsets), which costs nothing.
2. **Power button.** On the woken clock ⏻ is the glass disc (cream 14%) with the power glyph in cream (1.8 px, 30 px box), the same as while turning off. The solid cream disc never appears on the standby screen; it stays for ▶, ✓, ↻, ›, (i).
3. **No heating ring in the menu.** The current mode's circle is marked only (ring cream 90%, fill 8%, word cream). The boiler's progress is the left arc.
4. **Left arc on every machine-on screen, with the setpoint.** Shown on the menu, brew (heating, ready, between, resting at 50%), brewing, Done, Steam, Water, Flush, Grind, Adjust, Profiles, Info (when the machine is on), cooling and Turning off; plus the hot and sensor errors as before. Hidden on Off, Boot, Standby (asleep and awake), Welcome, Update and tuning. It shows:
   - the value: from 130° (bottom) to the live temperature, 2 px; honey while the boiler travels (heating, recovering after a shot on Done and on the brew screen, cooling, turning off), cream at the target (the honey melts over 900 ms at the ready moment);
   - the setpoint: a hairline across the arc, 18 px (r 219 to 237), 1.5 px cream 85%, at `setTarget()` (the profile's 93° in Brew, the steam target in Steam, moving with − +, the water target in Water) and at 50° while turning off. No tick in an error;
   - a scale fixed per mode so the tick never wanders: Brew and Water 20 to 140 °C (93° at 61% of the arc, so a boiler at 135° after steam still fits above it), Steam and the hot error 20 to 170 °C (135° at 77%, 123° at 69%; the steam target can go up to 165 in the web settings, so it always fits). The web app uses the same scales (`web/src/pages/Home/boilerArc.js`), so the tick sits in the same place on the panel and in the browser. The tick is drawn over the fill in both. On a mode change the scale eases (tau 0.35 s), so fill and tick glide to their new places.
   Heating: the honey climbs toward the tick; at the target it meets the tick and turns cream; above the target (back to Brew after steam) the fill runs past the tick and falls toward it. No labels. Measured clearance: no text on any of the 63 states comes within 13 px of the tick band (r 219 to 237); the nearest is the chart's "bar" label. The right (pressure) arc is unchanged.
5. **Presets added:** home-cooling (menu, back to Brew after steam, 128° above the tick), steam-123 (Steam heating with a 123° target). Changed: standby is the always-on clock, standby-awake shows the glass ⏻, home-heating shows the arc instead of the ring, cooling shows the fill past the tick, shutdown shows the tick at 50°.
6. **Firmware notes.** `FastArc` for the left arc gets a second object: a 2-point line at the setpoint angle, recomputed only when the target or the mode changes. Angle = 130 + 100 x clamp((T - 20) / (hi - 20)), hi = 170 in Steam and the hot error, else 140. Show the arc whenever the heater is on (plus Turning off); the menu and the other overlay screens need it added to their protected-area rectangles (it stays outside r 219). The always-on clock is a separate low-power screen state of `StandbyScreen`: dim backlight, minute timer, no BloomField task.
7. **Review fixes (same round).** (a) The glass disc on the brew screen, Done, Steam and Water no longer fills with the heating: the owner's "pe cercul de la brew" covers this disc as much as the menu ring, so no circle carries the heating now; the disc is empty glass until the target, then ▶. The bloom still opens with the temperature (it is the flower, not a progress circle). (b) Scales aligned with the web app: Steam 20 to 170 (was 160, which clipped targets above 160), Brew and the rest 20 to 140 (the web had 130, which pegged 135 after steam at the top). (c) On Done while the boiler recovers, the fill is honey (it was cream), matching "89° ↑ 93°" above it. (d) The tick is drawn over the fill on both.
8. **Open (for the owner).** The always-on clock has no temperature; a very dim arc while the boiler is still warm after power off is possible but not drawn.

### v3.11 Round 11 (owner, 2026-12-06)
Two changes, the same on the panel, the prototype and the web app; v3.11 wins over everything older, including "one disc, never moves" in v3.1 and v3.2.

1. **Steam has no disc.** Steam has nothing to start (the knob on the machine does the work), so the empty glass disc that sat under the temperature while the boiler heated is gone; at the target there was already none. Kept: − + at the sides (80%), the live temperature as the hero, "↑ 135°" then "• Ready", the left edge arc with its tick, and the handle. A dual boiler machine has no Steam screen (its Steam circle in the menu switches the steam heater) and is unchanged.
2. **Done has two discs and the handle.** After a shot (not a flush) the screen keeps the verdict ("• Good"), the pair "29 s | 36.2 g", the 1.5 s pause before any disc, "a tap elsewhere goes back to Brew" and the 30 s auto-return. The one disc becomes two on the disc row, same y (394) and size (72, touch 88), centres x 186 and x 294 (108 apart), no labels under them:
   - left, **Again**: exactly the old disc. Solid ▶ when the boiler is back in the ready band (starts a shot); glass with a dimmed ▶ while it recovers (a tap only says "Ready at 93°" on the top line).
   - right, **Steam**: a glass disc with the menu's Steam glyph (the jug, 32 px box, 1.8 px cream). A tap does what the menu's Steam circle does: the machine switches to Steam mode and the Steam screen opens. The web sends the existing `req:process:clear` then `req:change-mode` with mode 2 (on a dual boiler that becomes the steam heater toggle, as in the menu); no new messages, the /ws and REST contracts are unchanged.
   - the **handle** (the short hairline at 454), as on every other screen: finishes the shot and opens the menu, the mode stays Brew. A swipe up or down does the same on the panel.

### v3.12 Round 12 (2026-12-11)
A Settings screen on the panel, opened from a new gear in the menu. The firmware is built to the same numbers; v3.12 wins over everything older.

1. **Menu bottom row.** At y 436, in order: flush, grind (only when a grinder is set up), info, **gear**, power. Glyphs 25 px latte, 1.6 px, touch circles d 60, centred on x 240; pitch 64 px for four glyphs, 54 px for five. The gear is drawn in the same 24-unit line set: an outline with 8 teeth (outer r 9.5, root r 7.2) and a centre circle r 3. A tap opens Settings; power keeps its long press.
2. **Settings screen.** One setting per page, no disc, no status row, the left edge arc as on any screen while the machine is on.
   - Name: Nunito 20 latte, centred, baseline 176. Value: Nunito 30 cream, centred, baseline 240.
   - Number pages: − and + glyphs 28 px latte at x 150 and x 330, centred on y 228, touch d 64. Toggle pages have no − +: a tap on the value (touch 240 x 80 centred on 240, 228) cycles it, with "Tap to change" in Nunito 16 latte at 70%, baseline 278.
   - Page dots centred on y 318: d 6, 16 px apart, current cream 100%, the others cream 35%.
   - ‹ › at the sides exactly as on the profile picker (26 px latte at 80%, x 54 and 426, y 228, touch d 88); they and a swipe left or right step the pages, wrapping round. A swipe up or down or the handle (y 454) goes back to the menu.
3. **Pages, in order.**
   1. **Screen**: "Normal" / "Upside down" (toggle). Upside down turns the whole picture and the touch 180°, on every screen.
   2. **Brightness**: backlight level 1 to 16, shown as round(level x 100 / 16) + " %"; − + step 1, clamped; default 16 ("100 %").
   3. **Always-on clock**: "On" / "Off" (toggle). Off: the asleep standby screen is black (no clock, no date) until a touch wakes it.
   4. **Clock**: "24 h" / "12 h" (toggle). Every clock follows it (the menu's clock line, standby).
   5. **Turn off after**: Never, 15 min, 30 min, 1 h, 2 h; − + step through them and clamp at the ends (no wrap); default 15 min. Never disables the untouched auto off.
4. **Panel.** The panel saves the pages through the same settings as the web app (`displayRotated`, `mainBrightness`, `standbyBrightness` 0 or 8, `clock24hFormat`, `standbyTimeout`) and applies them at once. Rotation costs nothing when upright: LVGL keeps drawing straight into the panel's frame buffer. Upside down, LVGL draws into a full-size shadow buffer and the flush copies the rows it touched, reversed, into the panel's buffer; touch is mirrored by LVGL, and the Bloom leaves its direct delta writes and invalidates through LVGL. The web app has the same switch under Settings > General > Display.
5. **Prototype.** The settings are kept in localStorage (`anitamate.panel`). Upside down is a CSS rotate(180deg) on the round screen element; the pointer is mapped back into the screen's own coordinates, so taps and swipes keep their meaning. Brightness is a CSS brightness filter from 0.4 at level 1 to 1 at level 16. Presets added: settings, settings-brightness, settings-aod, settings-clock, settings-off.
6. **Error popup.** Errors open a round popup over whatever screen is shown (firmware: `widgets/ErrorPopup.cpp`, fed by `AnitaUI::collectErrors` and the power action).
   - Backdrop: black 55% over the whole screen. It swallows every tap and swipe; nothing under it reacts.
   - Sheet: a circle d 380 centred on (240,240), filled DEEP, fully opaque, with a 1 px cream hairline at 18%.
   - Alert glyph (the existing alert icon) 34 px honey, centred on (240,148).
   - Title: Nunito 22 cream, centred, baseline 212. Message: Nunito 18 latte, centred, wrapped at 290 px, top at y 232, 4 px extra line spacing, up to 3 lines.
   - Close: an X glyph 22 px cream (1.7 px) at (240,352) inside a 52 px circle with a 1 px cream hairline at 40%; pressed fill cream 14%; touch area extended by 10 px. A tap closes the popup; if more errors are queued the next one shows. The queue holds 4 at most, the same title only once; when it is full the oldest waiting one makes room and the shown one stays. A new error wakes the screen.
   - Errors (title / message):
     - Machine not connected / The screen can't reach the controller. Check the cable and that the machine is switched on. (power tapped on the woken clock while the controller is not connected; the machine does not turn on)
     - Machine not ready / The controller is still starting. Try again in a moment. (power tapped while connected but not ready)
     - Water tank empty / Fill the tank before you brew.
     - Flush first / Run some water through the group before the shot.
     - Check the switch / The brew switch is on. Turn it off, then start from the screen.
     - Scale not connected / Wake the scale and tap its icon at the top, or brew by time.
     - Scale battery low / Charge the scale soon.
     - Temperature not steady / Wait a moment for the boiler to settle.
     - Time to clean / Backflush or descale the machine.
     - No scale found / Wake the scale, keep it close, and tap the scale icon again.
     - Heater tuning failed / The old settings are kept. Try again with the machine cold.
   - The seven warnings (water to clean) pop up when a warning set to "error" level appears; No scale found after a scale search that found nothing; Heater tuning failed after a failed autotune.
   - Prototype: a "Controller" toggle (Conectat / Neconectat) under the machine toggles; with it off, power on the woken clock opens Machine not connected. Presets in the new "Erori" group: error-popup (Machine not connected over the woken clock), error-not-ready, error-water (over the ready brew screen), error-flush, error-switch, error-scale, error-batt, error-temp, error-clean, error-noscale, error-tune, and error-queue (Water tank empty then Flush first; X shows the second).

7. **Panel look (owner, on the panel).** The ground is one solid copper, #8A3212, deeper and more saturated than the web's gradient: the T-RGB's IPS shows mid copper paler than a computer screen, and a slow gradient in RGB565 showed rings. The Bloom appears only during a shot (Extraction, Done); the heating bud on Brew and Steam is gone. The always-on clock sits on black (only the time and the date). The ground keeps an 8-phase ordered dither on the RGB565 rounding. The panel runs at a 12 MHz pixel clock (40 Hz; 7 MHz gave a flickering 23.5 Hz) and LVGL draws into a shadow buffer that is copied onto the panel when a refresh is done, so no half-drawn picture is ever scanned out.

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
- Radius 228, centre (240, 240). Left (temperature) 130° (empty, bottom) to 230° (full, top), 20 to 140 °C in Brew, Water and Grind, 20 to 170 °C in Steam (round 7, v3.10). Right (pressure) 50° to -50°, 0 to 12 bar. Value rises from the bottom. No labels, no graduations.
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
- Runda 6: în standby e doar ceasul, mic și stins. O atingere îl face mare și aduce cercul ⏻; ⏻ pornește aparatul în meniu, încălzind în modul Brew. Brew, Steam și Water schimbă modul aparatului; cercul modului curent e marcat și arată încălzirea. ⏻ din meniu oprește aparatul: cifra coboară, floarea se închide, sub 50° rămâne ceasul.
- Runda 6: sus, un rând mic de iconițe, ca în GaggiMate: Wi-Fi și cântarul mereu (conectat, tăiat, pulsând cât caută), săgeata de update doar când există; cât aparatul e oprit, iconițele doar se reconectează sau caută, nu duc nicăieri. Undo a dispărut. Triunghiul din Start e centrat (era cu 5 px la dreapta). La abur cifra mare e boilerul, live, cu „↑ 135°” și apoi „• Ready”, fără niciun cerc de apăsat. După o cafea, ▶ revine doar când boilerul e iar la 93°; pe Done scrie sus „87° ↑ 93°”; atingerea cercului cât nu e gata arată doar „Ready at 93°”, iar comutatorul brew respectă aceeași regulă. Cercul ⏻ de pe ceasul treaz e plin.
- v3 (revizia 5): și mai puțin. Floarea nu mai are contururi, doar cercuri pline translucide; fără floarea-fantomă, fără arcul de sus, fără șine și semne pe margine. Arcul de presiune apare doar cât curge apa. Bluetooth apare doar când e o problemă.
- v3: un singur cerc, în același loc pe toate ecranele (72 px). Plin = apasă aici; de sticlă = încă nu e gata. Cât se încălzește, cercul se umple din centru; la 93° devine plin cu ▶, cifra se aprinde și floarea se umflă o dată. O atingere cât se încălzește arată doar „Ready at 93°” (runda 6; înainte programa cafeaua).
- v3: toată ziua: mugur la pornire; floarea se deschide odată cu temperatura; între cafele stă deschisă; în repaus se stinge doar fundalul și Start merge din prima; la Start se strânge în mugur și se deschide după grame; după Done se închide la loc; la răcirea după abur cercul e un duș (flush); oprirea din meniu (⏻, runda 6) o închide de tot.
- v3: animația pe placă: înainte 8 cadre pe secundă (floarea 4); acum 20, apoi lin spre 15 când floarea acoperă aproape tot ecranul, 12 după Stop, cu procesorul sub 60%. Petalele se opresc la 212 px, înăuntrul arcelor. Simulatorul arată exact acest ritm.
- v3: Adjust salvează în profil (fără Undo, runda 6); oprirea e în meniu; cântarul arată greutatea când pui ceva pe el (o atingere face tara). Ripples și Orbit au ieșit.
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
