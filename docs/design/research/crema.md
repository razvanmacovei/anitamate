I extracted the Crema design system and the Bluetooth scale stack. I modified no files and wrote nothing to the scratchpad.

Crema root: /Users/razvanmac/Repositories/Crema/crema. Main sources:
- CLAUDE.md
- src/theme/tokens.json and src/theme/index.ts
- tailwind.config.js (reads tokens.json)
- src/components/{dial/dial-canvas.tsx, dial/geometry.ts, charts/canvas.tsx, charts/layout.ts, figure.tsx, tap.tsx, button.tsx, choice.tsx, grain.native.tsx, wordmark.tsx, opening.tsx}
- src/screens/home/{sections.tsx, layout.ts}
- docs/prototype/index.html (the approved web prototype, 879 lines, plain CSS and Canvas2D)
- src/scales/*
- docs/LEDGER.md, docs/SCALE_TEST.md, docs/eureka-test.md

# 1. Design tokens

## Palette
From src/theme/tokens.json. Only the light palette ships; a dark one is defined but unused.

| Token | Light | Dark | Role |
|---|---|---|---|
| linen | #f1ebe3 | #1a1411 | page background, input fills, stepper buttons |
| porcelain | #fbf8f3 | #231b17 | sheet/panel surface, text on ink buttons |
| ink | #2b211c | #f4ebe0 | primary text, filled CTA, flow line, neutral stopwatch hand |
| roast | #5b4a40 | #d4c3b3 | secondary text, labels, wordmark colour, tick marks (at alpha) |
| haze | #9a8d82 | #9a8d82 | captions, units, unselected choices, chart labels |
| caramel | #a77b55 | #c79a6c | accent: selected "bean", focus ring, brew-mode breathing ring, recipe ratio colon |
| brand | #3a2a22 | #3a2a22 | espresso: launch screen and app icon background |
| brandInk | #fff8ee | #fff8ee | cream text on brand |
| mist | #e7ded3 | #33291f | pressed fills, tags, sheet grabber, bar-track background |
| good | #6c7c5f | #93a685 | sage green: inside the time window, connected LED |
| warn | #b0864c | #cfa468 | amber: connecting LED (blinking) |
| bad | #a3584a | #c9806f | brick red: past the window, flow spikes |
| espresso | #231a15 | #f6ede2 | dark advice card |
| espressoLift | #3a2b23 | #ffffff | advice card gradient start |
| cream | #f6ede2 | #231a15 | text on dark card |
| creamSoft | #dccbb7 | #4a3a30 | secondary text on dark card |

Extra literals used in code:
- Saucer: #f7f2ea; gradient #fffdf9 to #f6efe5 to #e9dfd2.
- Cup rim: #f4ede3; gradient #fffefb, #f2eadf, #dccebc.
- Bowl: #fdfaf5, #f3ece2, #e2d6c7, #c9b9a5.
- Coffee base: #6e3b1c.
- Hand stroke: #fbf7f1.
- Switch off-track: #dccfc0.
- Note box: #f3e6cf. Success box: #e6ecdf with text #3f4c37.
- Prototype theme-color: #f6f1ea.
- Prototype body background: radial #fbf7f1 at the top left, fading into #ece3d8 and linen.

## Typography
- **Numerals and headings:** Fraunces, soft cut (FrauncesSoft-Regular.ttf). On the web prototype: `font-variation-settings: "SOFT" 100, "WONK" 0, "opsz" 72`, weight 380, letter-spacing -0.01em.
- **Fixed digit cells:** each digit sits in a fixed 0.56em cell so live values never shiver. Fraunces has no tabular figures. See figure.tsx and `.fig i{width:.56em}`.
- **Units:** the rounded sans at 0.36em of the number, colour haze, small left margin, lifted about 0.2em.
- **Body:** SF Rounded (`ui-rounded`) on iOS, Nunito (Medium 500, SemiBold 600, Bold 700) elsewhere. Canvas drawings use Nunito-Medium.
- **Wordmark:** Dancing Script Bold, 40 px, colour roast. Thickened by four copies offset ±0.55·(size/32) px.

| Style | Size / line height | Font and weight | Notes |
|---|---|---|---|
| title | 32/36 | serif | -0.5 tracking |
| heading | 22/28 | serif | -0.2 tracking |
| body | 16/23 | sans medium | |
| bodyStrong | 16/23 | sans semibold | |
| label | 15/20 | sans semibold | roast |
| secondary | 15/21 | sans medium | roast |
| caption | 13/18 | sans medium | haze |
| live weight | 86 (clamp 64 to 86, 19vw) | serif | 60 in the short layout |
| time | 26 | serif | colour roast, then good inside the window, bad after |
| stats and recipe figures | 30 | serif | |
| review score | 96 | serif | line-height .78 |
| header links | 14.5 | sans semibold | |
| "Tap to brew" | 0.085 × dial size | Dancing Script | roast at 32% opacity, centred in the empty cup |

## Spacing and radii
- Gutter: 22.
- Spacing scale: xs 4, sm 8, md 12, lg 16, xl 24, xxl 32, xxxl 52.
- Sheet padding: 24. Section top margin: 52 in the prototype.
- Max column: 520. Max dial: 420 (460 in wide), minimum 200.
- Radii: sm 14, md 16, lg 26 (advice card), sheet 30 (top corners), full 9999 (pills).

## Shadows
- CTA: `0 14px 30px -16px rgba(43,33,28,.6)`.
- Sheet: `0 -20px 60px -30px rgba(43,33,28,.35)`.
- Advice card: `0 24px 40px -24px rgba(43,33,28,.7)`.
- Saucer: dx 6, dy 16, blur 17, rgba(60,40,28,.20).
- Cup rim: dx 7, dy 11, blur 11, rgba(60,38,24,.26).
- Hand dot: dy 2, blur 3, rgba(43,33,28,.35).
- Light comes from the top left everywhere.

## Paper grain
- An overlay over the whole screen at opacity 0.07: fractal noise, baseFrequency 0.9, 2 octaves, tinted warm brown.
- Colour matrix: `0 0 0 0 .3 / 0 0 0 0 .22 / 0 0 0 0 .16 / 0 0 0 .9 0`.
- The web version uses multiply blend.

## Motion
The owner's rule: "Motion follows Emil Kowalski's rules (ease-out, press scale .97, respect reduced motion)".

| Element | Value |
|---|---|
| Durations (tokens) | press 150, base 200, slow 400 ms |
| Main curve (EASE_OUT) | cubic-bezier(0.23, 1, 0.32, 1) |
| Drawer curve | cubic-bezier(0.32, 0.72, 0, 1) |
| Press feedback | scale 0.97, 150 to 160 ms ease-out; dial 0.985, CTA 0.98; with reduced motion, opacity 0.7 instead |
| Choice "bean" | scale 0.4 to 1 and opacity, 220 ms ease-out |
| Hint text swap | fade plus blur(2px), 180 ms |
| Sheet | opens 500 ms, closes 300 ms, drawer curve; backdrop rgba(43,33,28,.28) |
| Toast | 400 ms |
| Time colour change | 300 ms |
| Breathing ring | caramel, opacity 0.2 + 0.3·(0.5 + 0.5·sin(t·2.2)); fixed 0.35 with reduced motion |
| Weight smoothing | exponential, τ = 60 ms |
| Opening wordmark | written in 800 ms with bezier(.45,.05,.35,1), hold 250 ms, settle 550 ms |

With reduced motion, sheets fade instead of sliding, the LED stops blinking and press scale is off.

## Rejected by the owner (quoted from CLAUDE.md)
> "**Rejected, do not bring back:** falling drops or splash effects, lines drawn over the coffee, crema rotating in two directions, an irregular starting puddle, a stepped cup bottom, the timer drawn on top of the coffee, borders and boxes that make it look like a SaaS dashboard."

Also rejected:
- Latte-art patterns, crema textures and milk-foam shapes behind the opening ("plain colour only").
- The cup-on-saucer app icon and crema-texture backgrounds.
- Analytics and usage tracking.

The prototype states the principle: "No boxes, no borders: hierarchy comes from type, space and light."

# 2. Signature visuals

## Dial: a cup on a saucer, seen from above
Files: src/components/dial/geometry.ts and dial-canvas.tsx. The prototype is the reference.

**Geometry**, for a canvas of size S:
- rSaucer = S/2 − 22
- rCup = 0.69·rSaucer
- rBowl = rCup − 7.5
- rTrack (stopwatch track) = rCup + 11
- Ticks run from rCup+19 to rCup+24 (minor) or rCup+28 (major).
- Numerals sit midway between the tick ends and the saucer edge.
- The centre is offset (−4, −6) so the shadow has room at the bottom right.
- The canvas bleeds 72 px on every side so the shadow fades out instead of being cut off.

**Layers, back to front:**
1. Saucer: shadow, then the diagonal cream gradient, then a conical vignette (warm brown 10% at the cup edge, white 70% highlight at the outer rim).
2. Stopwatch printed on the saucer:
   - Good window: arc of width 7, rgba(108,124,95,.30).
   - Late zone: same length as the window, rgba(163,88,74,.16).
   - Minor ticks: 1 px, roast at 20%. Major ticks: 1.4 px, roast at 55%.
   - Espresso: one tick per second, major every 5 s, numerals every 10 s. Filter: ticks every 5 s, labels every 60 s as m:ss.
   - Numerals: Nunito, 0.03·S, roast at 62%.
3. Brew-mode breathing ring: caramel, width 7.
4. Elapsed time:
   - Before the window: a thin 2 px arc in ink at 82%.
   - Inside the window: a thick (7) arc in good.
   - After the window: a thick arc in bad.
   - The hand is a 5.5 r dot in ink, good or bad, with a #fbf7f1 2 px stroke and a soft shadow.
   - A pulsing caramel halo marks the "stop now" cue.
   - 0 s is at twelve o'clock and the ring turns clockwise.
5. Cup rim: shadow plus diagonal gradient.
6. Bowl: off-centre conical gradient (light far side, shaded near side), an edge darkening and a faint warm centre.
7. Target ring: a dotted circle (dash 1.2 on, 7 off), 1.2 px, roast at 22%, at the radius where the target weight will reach.
8. Coffee, clipped to the bowl:
   - A pool that grows from the centre. The radius comes from a hemispherical bowl model: filled fraction h²(3−h)/2, radius √(2h−h²)·rBowl. Capacity = target/0.266, so the target lands at about 84% of the rim. Under 4 g the pool shrinks by a power of 0.35.
   - Fill colour: base #6e3b1c, then the crema texture (one slow rotation, only while pouring), warm and dark patches drifting slowly, and a dark overlay at 75% for the first 28% of the target.
   - Edge: a crema ring (light, a reddish band just inside, light at the rim), a top-left rim shade, and a gloss ellipse once the radius is over 30.
9. Readout below the dial: the weight figure, then the time figure. No labels; the time colour carries the state.

## Stopwatch colours
"The ring around the cup is a stopwatch printed on the saucer: neutral before the window, **green** inside it, **red** after." The time text below uses the same three colours: roast, good, bad.

## Charts: flow only
Files: charts/canvas.tsx and layout.ts.
- One line of flow in g/s. No box and no frame.
- Padding: left 30, right 8, top 10, bottom 20. Height 150 live, 170 in the review.
- Horizontal hairlines: the baseline at 1 px, roast 35%; the others at 0.6 px, roast 12%. Values on the left, the unit at the top left, Nunito 11, haze at 90%.
- Time axis: dots with labels (10 s steps for espresso, m:ss every 60 s for filter). Minimum x span 40 s or 240 s.
- Curve: quadratic midpoint smoothing, stroke 2.2 in ink, round caps.
- Area: gradient from rgba(120,80,48,.26) to 0.
- Good window: caramel vertical band, 16% to 3%.
- Previous shot ("ghost"): dotted, haze at 55%.
- Spikes: red 3 px dots along the top.
- End point: porcelain dot with an ink ring; a faint 9 px halo while live.
- Sparkline in list rows: 84×34, stroke 1.6, area at 12%.

## Other controls
- **Choice:** words only. The chosen word turns ink, the others stay haze, and a 9×6 caramel "coffee bean" oval sits under the chosen one. No track, no box.
- **Buttons:**
  - One filled ink pill (radius 99, padding 16, porcelain text).
  - Other actions are underlined text links in roast, underline at 35%.
- **Switch:** 50×30. Off track #dccfc0, on track ink, thumb porcelain.
- **Stepper:** 40 px round linen buttons.
- **Text inputs:** linen fill, radius 14, no border; mist on focus.
- **LED:** a 7 px dot. Grey #c4b6a7 idle; good with a 4 px halo when connected; warn and blinking while connecting.
- **Advice card:** the only dark surface. Radial gradient from #3a2b23 to #231a15, radius 26.

## How the Meraki look was translated
The owner's words: "light 'milk and latte' palette, calm and artistic, inspired by the Meraki machine's round display". In practice:
- The round display became the saucer and cup.
- Meraki's side indicator arcs became a single stopwatch track around the cup, coloured by time state rather than labelled.
- The big centred numeral is the Fraunces weight.
- Labels are left out: state is carried by colour, position and a faint script hint.

The code does not use Meraki's own colours. The rust and caramel role is played by caramel #a77b55 and brand #3a2a22. The code has no thin left and right side arcs for temperature or pressure; those would be new work for AnitaMate.

## Suggested translation to LVGL 480×480 round (my inference)
- Background: linen #f1ebe3, or the saucer gradient as a full-screen disc. LVGL cannot do the fractal-noise grain cheaply, so drop it or use a pre-baked image.
- Side indicators:
  - Two lv_arc gauges on the left and right edges, each spanning about 100°.
  - Track: roast at about 15 to 20% opacity, 6 to 7 px.
  - Indicator: ink, switching to good or bad by state.
  - The target shown as a short caramel tick, with no text.
  - This matches the stopwatch-ring language.
- Centre: a Fraunces figure rendered with lv_font_conv at about 86 to 120 px, digits only, in fixed-width cells; units in Nunito at 0.36× in haze.
- Time and state: shown by text colour only.
- Shadows: soft lv_obj shadows (offset x 6, y 16, spread 0, about 20% warm brown).
- Motion: about 150 to 200 ms ease-out animations (LVGL `lv_anim_path_ease_out`); press scale 0.97 via transform_zoom 248/256.
- No bordered cards.

## Web UI
The prototype CSS (docs/prototype/index.html) can be reused almost verbatim:
- The `:root` variables.
- `.fig`, `.seg` (bean toggle), `.sw` (switch), `.cta`, `.sheet`/`.panel`, the grain `::before` overlay.
- The `prefers-reduced-motion` block.
- The fonts load from Google Fonts. Fraunces needs the variable axes for SOFT. On an ESP32 the fonts would have to be self-hosted or subset, and their size matters for embedding (unverified).

# 3. Bluetooth scales

The protocol facts come from Beanconqueror (GPL-3). CLAUDE.md says the code was "written fresh from those facts. Do not copy their code."

CLAUDE.md also says: "**No driver has been tested on real hardware yet.**" That is stale for the Eureka, which was tested live on 23 Nov (docs/LEDGER.md line 332). Every other driver is untested.

## Driver table
Source: src/scales/drivers.ts. UUIDs are 16-bit on the Bluetooth base UUID unless written in full. "tx none" means a weight-only scale with no commands.

| id | Name match (regex, case-insensitive) | Service | rx (notify) | tx (write) | Parse | Commands |
|---|---|---|---|---|---|---|
| eureka | `^(cfs-9002\|lsj-001)` | FFF0 | FFF1 | FFF2, without response | below | tare AA 02 31 31; stop AA 02 34 34; reset AA 02 35 35 |
| acaia | `^(acaia\|lunar\|pyxis\|proch\|pearl\|cinco)` | 1820 (Pyxis: 49535343-fe7d-4ae5-8fa9-9fafd205e455) | 2A80 (Pyxis: 49535343-1e4d-4bd9-ba61-23c647249616) | 2A80 (Pyxis: 49535343-8841-43f4-a8d4-ecbe34729bb3) | Acaia codec | tare, start, stop, reset (codec) |
| decent | `^decent` | FFF0 | FFF4 | 36F5, each command sent twice 200 ms apart | len ≥ 4 and d[1] is CE or CA: int16 BE at byte 2 /10 | below |
| espressi | `^espressiscale` | FFF0 | FFF4 | 36F5, sent twice | same as Decent | same as Decent, no init, no heartbeat |
| felicita | `felicita` | FFE0 | FFE1 | FFE1 | 18 bytes; bytes 3..8 ASCII digits /100; byte 2 = 0x2D means negative | tare 54, start 52, stop 53, reset 43 |
| bookoo | `bookoo_sc` | 0FFE | FF11 | FF12 | 20 bytes; 24-bit BE in bytes 7..9 /100; byte 6 = 45 means negative | tare 03 0A 01 00 00 08; start 03 0A 04 00 00 0A; stop 03 0A 05 00 00 0D; reset 03 0A 06 00 00 0C |
| tmbasic (Timemore Basic 3) | `basic ?3\|timemore.*basic` | FFF0 | FFF1 | FFF2, without response | Timemore frames, below | frames below |
| timemore (Black Mirror 2) | `timemore scale` | 181D | 2A9D | 553f4e49-bf21-4468-9c6c-0e4fb5b17697 | int16 LE at byte 1 /10 | tare 00, start 08, stop 09, reset 0A |
| varia (AKU, AKU Mini) | `varia aku\|aku mini` | FFF0 | FFF1 | FFF2, without response | d[1] = 1; ((d3&0x0F)<<16 \| d4<<8 \| d5) /100; d3&0x10 means negative | tare FA 82 01 01 82; start FA 88 01 01 88; stop FA 89 01 01 89; reset FA 8A 01 01 89 (last byte 89 as in the code, possibly a typo) |
| difluid (Microbalance) | `microbalance\|mb ti` | 00EE | AA01 | AA01 | len ≥ 19 and d[3] = 0: int32 BE at byte 5 /10 | init DF DF 01 04 01 00 C4 then DF DF 01 00 01 01 C1; tare DF DF 03 02 01 01 C5; start DF DF 03 02 01 00 C4; stop DF DF 03 01 01 00 C3 |
| jimmy (Hiroia) | `^hiroia` | 06c31822-8682-4744-9211-febc93e3bece | …1824 | …1823, sent twice | w = 256·d5 + d4, minus 65536 if d6 = 255; if d0 > 8 then (w/1000)·28.3495 (oz mode), else w/10 | tare 07 00 |
| skale (Atomax Skale 2) | `^skale` | FF08 | EF81 | EF80, sent twice | int16 LE at byte 1 /10 | init ED, EC, 03; tare 10 |
| weighmaster (incl. MantaBrew) | `weighmaster\|mantabrew` | FFF0 | FFF4 | FFF1, without response | d0 = 1, d1 = 2; 24-bit BE in bytes 4..6 /10; d3&0x10 means negative | tare 02; start 52 0B 01 00 00 00 00; stop 52 0B 00 …; reset 52 0B 02 … |
| futula (LFSmart) | `lfsmart scale\|lefu` | FFF0 | FFF4 | FFF1 | ((d4<<8)\|d3) /10; d5 > 0 means negative | init fd000400000000000000f9; tare fd320000000000000000cf |
| smartchef | `smartchef` | FFF0 | FFF1 | none | len > 8: (d5<<8 + d6) /10; d3 > 10 means negative | none |
| blackcoffee | `blackcoffee\|my_scale` | FFB0 | FFB2 | none | first 7 bytes as hex; nibbles 7..13 = milligrams; nibble 4 = 8 or c means negative | none |
| weighmybru (DIY) | `weighmybru` | Nordic UART 6e400001-b5a3-f393-e0a9-e50e24dcca9e | 6e400004 | 6e400003 | float32 LE at byte 0 | tare 03 0A 01 01 00; start 03 0A 02 01 00; stop 03 0A 03 01 00; reset 03 0A 04 01 00 |

That is 17 drivers.

**Decent details:**
- Commands are the bytes plus an XOR of all of them.
- Init: 03 0A 01 01 00 00 plus XOR.
- Heartbeat every 2 s: 03 0A 03 FF FF 00 0A.
- Tare: 03 0F FD [counter] 00 01 plus XOR. The counter increments per connection.
- Start: 03 0B 03 00 00 00 plus XOR. Stop: 03 0B 00 …. Reset: 03 0B 02 ….

**Timemore Basic 3 frames:**
- Layout: A5 5A, op, id, 16-bit length (big-endian), payload, then CRC-16/MODBUS (poly 0xA001, init 0xFFFF, written big-endian).
- Init: frame(3,6,[0]) then frame(3,8,[1,0]).
- Weight: frames with op 1 or 2, id 1 and length ≥ 8 carry an int32 BE at payload offset 0, /10. One notification may hold several frames; the last weight frame wins.
- Tare: frame(3,0x0D). Start, stop, reset: frame(3,2,[1]), [2], [3].

**Capability text** shown in the scale list: no tare gives "Weight only, zeroing happens in the app"; tare without start gives "Weight and tare"; otherwise "Weight, tare and timer".

## Acaia codec
Files: src/scales/acaia.ts and the openAcaia part of session.ts.
- **Frame:** EF DD, type, payload, then two checksum bytes: the sum of even-index payload bytes &255 and the sum of odd-index bytes &255.
- **Ident (type 11):** 15 bytes of 0x2D, or the ASCII "012345678901234" for Pyxis.
- **Notification request (type 12):** payload [9, 0,1,1,2,2,5,3,4].
- **Heartbeat:** type 0, payload [2,0].
- **Commands:** tare type 4 [0]; start type 13 [0,0]; stop type 13 [0,2]; reset type 13 [0,1].
- **Session sequence:** subscribe, send ident, wait 300 ms, send the notification request. Then every 2.5 s send the heartbeat; Pyxis also gets ident again.
- **Pyxis detection:** the 1820 service is absent and the 49535343 service is present. Pyxis writes with response; the others write without.
- **Decoder:**
  - Reassembles a stream: find EF DD; the frame ends at start + buf[start+3] + 5.
  - Only type 12 frames are read. Kind = byte 4, payload from byte 5.
  - Kind 5: weight. Kind 11 with payload[2] = 5: weight at payload+3. Kind 8 with payload[1] = 5: weight at payload+2.
  - Weight = (p1<<8 | p0) / 10^p4, negative if p5 & 2.
  - The buffer is dropped if it grows past 256 bytes.

## Eureka Precisa
Live-tested on 23 Nov 2026 on firmware 4.0.6, maker Best Core, model BC-BLE-1.0. Sources: docs/LEDGER.md line 332 and the comment in drivers.ts.
- **Advertises** as CFS-9002 or LSJ-001.
- **Notify FFF1:** 11 bytes.
  - Byte 3 = 1 while the timer runs. Byte 4 = timer seconds.
  - Byte 6 = sign (non-zero means negative). Bytes 7 and 8 = weight in tenths of a gram, little-endian. Readings matched the scale's display (64.8 g).
  - Last byte = checksum, the sum of bytes 2 to 9 per CLAUDE.md. The driver does not check it, and checks no header byte either.
- **Write FFF2** without response:
  - Works: tare AA 02 31 31.
  - Works: reset AA 02 35 35 zeroes the timer.
  - Works: stop AA 02 34 34 stops and zeroes it.
  - Ignored: start AA 02 33 33, "with or without response and in other forms". So the driver has no start command. The timer can only be started with the scale's own button; the app keeps its own clock.
  - Do nothing: 0x30, 0x37, 0x38.
  - Caution: AA 02 32 32 turns the scale off.
- **Session behaviour:** writes are serialised with a 200 ms gap after each one. On 18 Nov the scale beeped but did not act when commands were sent back to back; the gap is the suspected fix, not proven.

## Transport abstraction
- **src/scales/transport.ts** defines two interfaces:
  - `BleTransport`: watchAvailability, requestPermission, scan, connect.
  - `BleConnection`: services, characteristics, read, subscribe (returns an unsubscribe function), write(service, char, bytes, withResponse), disconnect, onLost.
- **ble.native.ts** is the only file that knows the library (react-native-ble-manager). It passes UUIDs to the library in short form for iOS.
- **ble.ts** is the web/Jest stub and reports 'unsupported'.
- **scanner.ts** waits for Bluetooth to become ready before it scans. It stops when Bluetooth goes off and restarts when it comes back.
- **session.ts** (`openScale`) has two paths:
  - Generic: subscribe to rx, parse, send init packets 150 ms apart, heartbeat every 2 s, sendTwice support, a serialised write queue with a 200 ms gap.
  - Acaia: the custom session described above.
- **bytes.ts** has helpers: uuid expansion, xor, crc16 (MODBUS), hex conversion, DataView.
- **Tests:** drivers.test.ts and scanner.test.ts.

## Reusable for ESP32 C++ vs phone-only
- **Reusable as a reference spec (port by hand to C++, e.g. NimBLE):**
  - All of drivers.ts: names, UUIDs, parse rules, command bytes, init, heartbeat, sendTwice, write mode.
  - All of acaia.ts.
  - The bytes.ts helpers.
  - The generic and Acaia session logic in session.ts: init order and delays, 2 s and 2.5 s heartbeats, the 200 ms command gap, Pyxis detection.
  - The Eureka live-test facts.
  - These files are pure TypeScript with no React or native imports, so they map directly to a table-driven C++ driver set.
  - drivers.test.ts packet fixtures could become C++ unit-test vectors (I did not read that file's fixtures in detail).
- **Phone-only:** ble.native.ts (react-native-ble-manager), the Android permission flow, scanner.ts's availability handling (an ESP32 has no permission model), and the shot engine and UI in src/state, src/core and src/screens.

**Licence caveat:** the facts trace back to Beanconqueror (GPL-3). Crema's policy is to re-implement from the facts only, not to copy code. GaggiMate's licence compatibility was not checked.

**Not checked in this pass:**
- Whether GaggiMate already ships its own BLE scale support. I believe it does, but did not look in the anitamate repo.
- The fixtures in drivers.test.ts.
- src/core (shot engine and stop-point learning), which may be worth porting for an auto-stop.