## AnitaMate redesign: completeness critique and synthesis

This was read-only. I changed nothing in either repo and wrote no scratch files. Repo is /Users/razvanmac/Repositories/Personal/anitamate, HEAD 9851a82, 5 commits. It has no CLAUDE.md.

### 1. Contradictions between the reports

1. **Can you pair a scale from the touch screen?** No.
   - The integrations report says to "pair it from the web or screen scale picker". That is wrong.
   - The screen report's screen list has no scale screen, and I confirmed it: there is no scan or connect logic in `src/display/ui/default/DefaultUI.cpp` or `eez/actions.cpp`.
   - Pairing only happens in the web UI (Settings > Bluetooth, via `/api/scales/*`). A scale picker on the screen would be a new feature.
2. **Serif or sans numerals.**
   - The task and the Crema report assume "serif-ish" Meraki numerals, and Crema uses FrauncesSoft.
   - The Meraki report saw only sans-serif type in public photos: a light-weight "18.3" and a bold "55".
   - The owner's own screenshots are the tie-breaker, and no agent has seen them (see section 3).
3. **Petals.**
   - The screen report plans "translucent cream petals" as pre-rendered alpha images.
   - The Meraki report says there is no public evidence of them and lists the petal artwork as brand-identifying, so we should not copy it.
   - Resolution: draw our own motif in the same spirit, not a copy.
4. **Side-arc colours.**
   - The Crema report suggests an ink indicator that turns good or bad (sage or brick) by state.
   - The screen report keeps temperature and pressure hues.
   - Without labels, the two arcs can only be told apart by side (left or right) and possibly by hue. Someone has to decide one colour rule per arc.
5. **Does Crema add scales the firmware lacks?** Only partly. The Crema report did not check whether GaggiMate already has BLE scales. The integrations report confirms it does:
   - The library is `esp-arduino-ble-scales` v1.0.7. I verified the tag and HEAD 4e214ca.
   - 12 plugins are registered in `src/display/plugins/BLEScalePlugin.cpp:64-75`.
   - Most of "scale support like Crema" is already there. What is actually missing is 5 Crema-only drivers and a hardened Eureka driver.
   - The integrations report's claim that Timemore Basic 3 is handled by dot.h is correct: `matchesBasic3Link` is in `.pio/libdeps/display/esp-arduino-ble-scales/src/scales/dot.h:56-71`.

### 2. Claims I re-checked

**Confirmed**
- `eez-ui/gaggimate.eez-project` has `"flowSupport": true`, and `src/display/ui/default/eez/ui.c:8` holds `assets[24504]`.
- `scripts/format.sh` does reformat the EEZ files. Its exclude is `! -path './src/display/ui/**/*'`, but `find src` produces paths without the leading `./`, so the exclude never matches.
- `theme_colors[3][9]` is at `screens.c:9068`. The screen-load crash guard is at `DefaultUI.cpp:682-687` (`scr_to_load != nullptr`).
- DefaultUI is only referenced from `src/display/core/Controller.{h,cpp}` and `sim/main.cpp`.
- `Controller.cpp:245-248`: AMOLED panels put the setpoints inside the arcs, LCD panels outside.
- `lv_conf.h` enables Montserrat 14/16/18/20/24/34, with `LV_FONT_FMT_TXT_LARGE 0` and `LV_USE_FONT_COMPRESSED 0`. `lv_font_conv` is not installed.
- **Big numeral fonts work without `LV_FONT_FMT_TXT_LARGE`.** In the small-font format (LVGL `lv_font_fmt_txt.h`) a glyph can be up to 255 px wide and tall, advance about 255 px, and the font up to 1 MB. So serif numerals up to roughly 200 px need no lv_conf change.
- **Web asset paths have no length limit.** `findWebAsset` in `WebUIPlugin.cpp` is a plain string compare. `/assets/*` gets `Cache-Control: immutable` and everything else gets `no-cache`. Self-hosted fonts should therefore go under `/assets/` with hashed names. The web report had this as UNVERIFIED.
- mDNS `_gaggimate._tcp` with TXT `type=espresso_machine` is at `mDNSPlugin.cpp:43-47`.
- The WebSocket limit is `DEFAULT_MAX_WS_CLIENTS 8` on ESP32 (`.pio/libdeps/display/ESPAsyncWebServer/src/AsyncWebSocket.h:46-52`).
- MQTT bugs: `MQTTPlugin.cpp:83-86` uses `p="text"` with `device_class="text"`, and the unique_ids (`boiler0Tmp`, `mode`) are not scoped to the device.
- Eureka tare: `eureka.cpp:72` sends `uint8_t payload[6] = {AA,02,31,31}` with `sizeof(payload)`, so 6 bytes. The parser clears the whole buffer after each read, so a fragmented or concatenated packet can misread.
- The sim excludes MQTT, HomeKit, mDNS and BLEScalePlugin (`platformio.ini:170+`), and `--screenshot` and `--ap` exist in `sim/main.cpp`. There is no `--screen` flag.
- Licences:
  - AnitaMate is CC BY-NC-SA 4.0 (`NOTICE`).
  - esp-arduino-ble-scales is MIT.
  - Crema's drivers are the owner's own code, written from Beanconqueror protocol facts, so porting them to C++ has no licence problem.

**Missed by all reports**
- **There is a headless build.** `env:display-headless` and `env:display-headless-8m` use `-DGAGGIMATE_HEADLESS`, drop `display/ui/`, and still embed the web UI.
  - The 8m variant uses the `seeed_xiao_esp32s3` board (8 MB flash, presumably `default_8MB.csv` with an app slot of about 3.34 MB).
  - Nobody has built or measured headless firmware, so it is unknown how much room the web UI has there. The "2.5 MB headroom" applies to the 16 MB LilyGo only.
  - The new screen UI must live under `src/display/ui/` so the headless filter keeps excluding it.
- **HA testing without hardware.** The sim serves `/ws` on localhost:8080, so the HA integration can probably be tested against the sim through manual host entry. Not verified.

### 3. Missing information that blocks design or planning

1. **The owner's reference screenshots (Images #2-#4) have not been seen by any agent**, and they are not anywhere on disk (I searched both repos and Crema's docs). The petals, the "32 s | 36 g" readout, the side arcs and the numeral style all come only from those images. The owner should drop them into the repo, for example at `docs/design/reference/`, before any design direction is built.
2. Which panel the owner actually has: LilyGo T-RGB LCD, AMOLED or Waveshare. This decides the setpoint inside/outside behaviour, how colours render, and the performance budget.
3. Which scale(s) he owns. The Crema ledger suggests a Eureka Precisa, which is the only driver live-tested in Crema. That tells us which driver to harden first.
4. His Home Assistant setup: HACS with zeroconf on the same L2 network, or an MQTT broker.
5. Web scope:
   - Does "rewrite completely" include the Shot Analyzer (about 25k lines) and Statistics (about 7.5k lines), or is a token reskin enough?
   - Is the Capacitor app (`web/src/app/*`) in use? It has no iOS or Android directories.
6. Upstream policy: does he want to keep pulling GaggiMate changes into the UI? A rewrite makes upstream UI patches unmergeable.
7. Size baseline: firmware.bin size for the headless builds and the CI release build.
8. Night use: is a white or latte screen acceptable at night, or should standby be dark?

### 4. Top risks

1. **EEZ lock-in.** Structural edits to `screens.c` go out of sync with the flow bytecode blob, and EEZ Studio is not installed. A Meraki-style redesign therefore means a hand-written LVGL UI, which is a large parity job: about 10 screens, the confirm overlay, hold-to-flush, Smart Dose, dual boiler, grind, the AP-mode QR code, Welcome, the OTA/autotune/error to Standby path, and chart mode.
2. **Rendering on the panel.**
   - The panel is RGB565 with `LV_DITHER_GRADIENT 0`, so subtle latte gradients or vignettes will band. Use flat colours or pre-dithered images.
   - Translucent petal layers are blended in software with no GPU. Today's 500x500 meters already invalidate large areas, which gives a working baseline for the arcs, but the petals are new cost. FPS has to be measured on hardware.
3. **Breaking Home Assistant.** The HA integration depends on the `/ws` message names and the short `evt:status` keys. The web rewrite must not touch `web/src/services/ApiService.js` or the firmware WS contract.
4. **Upstream sync.** Rewritten files will conflict on every sync. They need to be listed in `.upstream-ignore` with a manual port log.
5. **Owner taste.** Without his screenshots, any direction is a guess. Use 3 named directions, render them, and let him pick.
6. **Firmware size.** The web bundle grows (fonts, new pages) inside the 8 MB headless slot, which has not been measured.

### 5. Recommended path

**Touch screen**
- **Optional step 0 (cheap, interim).** Recolour the existing Light theme row in `theme_colors` (`screens.c:9068`) and the chart colours (`DefaultUI.cpp:72-84`) to Crema latte tokens.
  - This is a cosmetic hand edit, like logo commit 2a492e3.
  - It is not verified whether the copy of the colours inside the flow blob also matters.
- **Main path: a hand-written LVGL UI, replacing EEZ.**
  - Put it in `src/display/ui/anita/`:
    - `AnitaUI` with the same public surface as DefaultUI
    - a `ViewModel` filled by the existing `update*` logic
    - `theme`
    - `widgets/SideArcs`: thin `lv_arc` arcs on `lv_layer_top()`, temperature on the left, pressure on the right, no labels, a setpoint dot, smoothing but no decorative animation
    - `widgets/BigNumeral`: fixed digit cells
    - one file per screen
  - Put a small `UI` interface between it and `src/display/core/Controller.h` and `sim/main.cpp`, so DefaultUI stays buildable until parity is reached.
  - Add a sim-only `--screen <id>` flag for deterministic screenshots at 480x480 with the round mask.
  - Fonts: FrauncesSoft numerals at about 96-120 px and Nunito labels, both from `/Users/razvanmac/Repositories/Crema/crema/assets/fonts/` via lv_font_conv. Drop the Montserrat sizes no longer used.
  - Only after parity: delete `ui/default/eez` and `eez-ui/`, and add them to `.upstream-ignore`.
  - Design workflow: concept, then 3 named directions as sim renders, the owner picks, then critique and refine.

**Web**
- **Keep as they are:** the services, hooks, utils and parsers listed in the web report, the build and embed pipeline, Lingui catalogs and the Capacitor config.
- **Rewrite:**
  - the shell, Navigation and primitives
  - Dashboard with SVG SideArc and BigNumeral
  - Profiles
  - Settings
  - History
  - the Setup wizard
- **Analyzer and Statistics:** reskin through tokens unless the owner insists on a rewrite.
- **Tokens and styling:**
  - Tokens go in `web/src/ui/tokens.css` and are mapped through Tailwind 4 `@theme`.
  - Keep daisyUI during the migration and remove it at the end.
  - Self-host a subset Fraunces woff2 under `/assets/`.
- **Tooling:**
  - Make the dev proxy target configurable in `web/vite.config.js`.
  - Add `"test": "node --test test/"`.
- **Size check:** compare `web_ui.bin` against the 792 KB baseline, and measure the headless-8m firmware size.

**Home Assistant**
- Use the upstream HACS integration (github.com/gaggimate/ha-integration) over `/ws`. It needs no firmware change: zeroconf finds `_gaggimate._tcp`, or enter `anitamate.local` manually.
- Test against the sim first, then on the device.
- Freeze the WS contract with a test against `docs/websocket-api.yaml`.
- The MQTT plugin needs a decision: fix it (sensor platform, MAC-scoped ids, reconnect, birth message, LWT, more entities) or hide it.

**Scales**
- Fork `esp-arduino-ble-scales` (MIT) or vendor it into `lib/`, and change `platformio.ini:69` to point at the fork.
- Harden Eureka:
  - 4-byte tare
  - check the 0xAA header and parse each notification on its own
  - stop feeding FFF2 into the weight buffer
  - case-insensitive name match
  - timer stop and reset (0x34 and 0x35)
- Port the Crema-only drivers from `/Users/razvanmac/Repositories/Crema/crema/src/scales/drivers.ts`: Jimmy, Skale, WeighMaster, Lefu, Smartchef.
- Optionally add a scale picker screen on the display (new feature).
- Restyle the web Bluetooth settings tab.

### 6. Decisions the owner must make

1. Provide the reference screenshots, and choose serif (Fraunces) or light sans numerals.
2. Petals: our own motif, or none.
3. Colour rule for the side arcs: per-quantity hues (caramel and roast) or state colours (ink, sage, brick). Also whether weight or brew progress gets its own arc or ring.
4. Which value is the hero numeral during a shot: weight or time.
5. Light only, or a dark night or standby variant.
6. Accept the hand-written LVGL rewrite, dropping EEZ and upstream UI syncs.
7. Web scope: full rewrite of Analyzer and Statistics, or reskin.
8. Keep or drop the Capacitor app.
9. Home Assistant: the HACS integration only, or also a fixed MQTT plugin. Optionally an AnitaMate-branded fork of the integration.
10. Which scales to support or harden first, and whether to add a scale picker on the display.
11. Whether the headless builds matter, since they constrain web bundle size.